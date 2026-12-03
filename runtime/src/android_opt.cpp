#include "nx/android_opt.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

#if defined(__ANDROID__) || defined(__linux__)
#include <malloc.h>
#include <unistd.h>
#endif

namespace nx::android_opt {

namespace {
DeviceInfo    g_device{};
QualityConfig g_config{};
float         g_ema_frame_ms = 16.67f;
int           g_drs_cooldown = 0;

void detect_device() {
#if defined(__ANDROID__) || defined(__linux__)
    g_device.cpu_cores = static_cast<int>(sysconf(_SC_NPROCESSORS_ONLN));
    if (g_device.cpu_cores <= 0) g_device.cpu_cores = 4;

    FILE* f = std::fopen("/proc/meminfo", "r");
    if (f) {
        char line[256];
        while (std::fgets(line, sizeof(line), f)) {
            unsigned long long kb = 0;
            if (std::sscanf(line, "MemTotal: %llu kB", &kb) == 1) {
                g_device.total_ram_mb = kb / 1024;
            } else if (std::sscanf(line, "MemAvailable: %llu kB", &kb) == 1) {
                g_device.avail_ram_mb = kb / 1024;
            }
        }
        std::fclose(f);
    }
#endif
    if (g_device.total_ram_mb == 0) g_device.total_ram_mb = 4096;
    g_device.is_low_end = (g_device.total_ram_mb <= 4096 || g_device.cpu_cores <= 4);
}
} // namespace

void init() {
    detect_device();

#if defined(__ANDROID__)
    // Tune Bionic/Scudo allocator to release unused pages promptly, keeping RAM low.
    mallopt(M_DECAY_TIME, 1);
#endif

    if (g_device.total_ram_mb <= 3200) {
        apply_preset(PerfPreset::UltraLowRam);
    } else if (g_device.is_low_end) {
        apply_preset(PerfPreset::Battery30);
    } else {
        apply_preset(PerfPreset::Balanced);
    }
}

const DeviceInfo& get_device_info() {
    return g_device;
}

QualityConfig& get_config() {
    return g_config;
}

void apply_preset(PerfPreset preset) {
    g_config.preset = preset;
    switch (preset) {
    case PerfPreset::UltraLowRam:
        g_config.target_fps      = 30;
        g_config.dynamic_res     = true;
        g_config.min_scale       = 0.50f;
        g_config.max_scale       = 0.75f;
        g_config.current_scale   = 0.60f;
        g_config.shadow_scale    = 0.35f;
        g_config.lod_bias        = 1.00f;
        g_config.reduce_postfx   = true;
        g_config.tex_budget_mb   = 224;
        g_config.aggressive_trim = true;
        break;
    case PerfPreset::Battery30:
        g_config.target_fps      = 30;
        g_config.dynamic_res     = true;
        g_config.min_scale       = 0.60f;
        g_config.max_scale       = 0.85f;
        g_config.current_scale   = 0.70f;
        g_config.shadow_scale    = 0.50f;
        g_config.lod_bias        = 0.75f;
        g_config.reduce_postfx   = true;
        g_config.tex_budget_mb   = 288;
        g_config.aggressive_trim = true;
        break;
    case PerfPreset::Balanced:
        g_config.target_fps      = 60;
        g_config.dynamic_res     = true;
        g_config.min_scale       = 0.65f;
        g_config.max_scale       = 0.95f;
        g_config.current_scale   = 0.80f;
        g_config.shadow_scale    = 0.50f;
        g_config.lod_bias        = 0.50f;
        g_config.reduce_postfx   = true;
        g_config.tex_budget_mb   = 384;
        g_config.aggressive_trim = true;
        break;
    case PerfPreset::MaxPerf:
        g_config.target_fps      = 120;
        g_config.dynamic_res     = true;
        g_config.min_scale       = 0.75f;
        g_config.max_scale       = 1.00f;
        g_config.current_scale   = 0.90f;
        g_config.shadow_scale    = 0.75f;
        g_config.lod_bias        = 0.25f;
        g_config.reduce_postfx   = false;
        g_config.tex_budget_mb   = 512;
        g_config.aggressive_trim = false;
        break;
    }
}

float update_drs(float frame_time_ms) {
    if (!g_config.dynamic_res) {
        return g_config.current_scale;
    }

    // Exponential moving average to smooth out single-frame spikes
    g_ema_frame_ms = g_ema_frame_ms * 0.85f + frame_time_ms * 0.15f;

    if (g_drs_cooldown > 0) {
        --g_drs_cooldown;
        return g_config.current_scale;
    }

    const float target_ms = 1000.0f / static_cast<float>(std::max(30, g_config.target_fps));
    const float upper_ms  = target_ms * 1.08f; // 8% over budget -> scale down
    const float lower_ms  = target_ms * 0.82f; // 18% under budget -> scale up

    if (g_ema_frame_ms > upper_ms && g_config.current_scale > g_config.min_scale) {
        g_config.current_scale = std::max(g_config.min_scale, g_config.current_scale - 0.05f);
        g_drs_cooldown = 15;
    } else if (g_ema_frame_ms < lower_ms && g_config.current_scale < g_config.max_scale) {
        g_config.current_scale = std::min(g_config.max_scale, g_config.current_scale + 0.025f);
        g_drs_cooldown = 30;
    }

    return g_config.current_scale;
}

void trim_memory() {
#if defined(__ANDROID__)
    mallopt(M_PURGE, 0);
#endif
}

} // namespace nx::android_opt
