#pragma once

#include <cstdint>

namespace nx::android_opt {

enum class PerfPreset : int {
    UltraLowRam = 0, // 2-3 GB RAM phones: 30 FPS, 0.55x-0.75x DRS, 224 MB tex budget, minimal post-FX
    Battery30   = 1, // 30 FPS locked, 0.65x-0.85x DRS, half-res shadows, low thermal
    Balanced    = 2, // 45-60 FPS, 0.70x-0.95x DRS, imperceptible quality reduction
    MaxPerf     = 3, // 60+ FPS unlocked, 0.80x-1.00x DRS
};

enum class GfxBackend : int {
    Auto   = 0, // Try Vulkan 1.1+, fallback to OpenGL ES 3.2
    Vulkan = 1,
    GLES   = 2,
};

struct QualityConfig {
    PerfPreset preset          = PerfPreset::Balanced;
    GfxBackend backend         = GfxBackend::Auto;
    int        target_fps      = 60;
    bool       dynamic_res     = true;
    float      min_scale       = 0.55f;
    float      max_scale       = 0.90f;
    float      current_scale   = 0.75f;
    float      shadow_scale    = 0.50f; // Half-res shadows (imperceptible on mobile screens)
    float      lod_bias        = 0.65f; // Slight mip/LOD bias to save bandwidth
    bool       reduce_postfx   = true;  // Skip heavy DOF/SSAO, keep crisp color
    uint32_t   tex_budget_mb   = 320;   // LRU texture cache cap in MB
    bool       aggressive_trim = true;  // Purge freed heap pages back to OS
};

struct DeviceInfo {
    uint64_t total_ram_mb = 0;
    uint64_t avail_ram_mb = 0;
    int      cpu_cores    = 4;
    bool     is_low_end   = false;
};

// Initialize optimization subsystem, detect hardware, and apply best default preset.
void init();

// Query detected hardware info.
const DeviceInfo& get_device_info();

// Get / set active quality configuration.
QualityConfig& get_config();
void apply_preset(PerfPreset preset);

// Update Dynamic Resolution Scaling based on last frame time (in milliseconds).
// Returns the updated internal resolution scale [min_scale, max_scale].
float update_drs(float frame_time_ms);

// Trim C/C++ heap memory back to the OS (especially effective on Android Bionic/scudo).
void trim_memory();

} // namespace nx::android_opt
