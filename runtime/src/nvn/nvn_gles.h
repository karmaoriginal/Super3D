#pragma once

#include <cstdint>

namespace nx::nvn_gles {

struct GlesCaps {
    bool        available       = false;
    bool        es32            = false;
    bool        astc_ldr        = false;
    bool        buffer_storage  = false;
    int         max_tex_size    = 4096;
    int         max_samples     = 4;
    const char* renderer        = "Unknown";
    const char* vendor          = "Unknown";
    const char* version         = "Unknown";
};

// Initialize EGL + OpenGL ES 3.2 context on an ANativeWindow* (or nullptr for surfaceless probe).
bool init(void* native_window, int width, int height);

// Shutdown EGL / GLES resources.
void shutdown();

// Resize swapchain / viewport.
void resize(int width, int height);

// Begin / end frame & present via eglSwapBuffers.
void begin_frame(float clear_r = 0.04f, float clear_g = 0.04f, float clear_b = 0.06f);
void present();

// Query detected GLES capabilities.
const GlesCaps& get_caps();

// Returns true if GLES backend is currently active.
bool is_active();

} // namespace nx::nvn_gles
