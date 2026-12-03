#include "nvn_gles.h"

#if defined(__ANDROID__)
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl32.h>
#include <android/log.h>
#define GLES_LOGI(...) __android_log_print(ANDROID_LOG_INFO,  "Super3D-GLES", __VA_ARGS__)
#define GLES_LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "Super3D-GLES", __VA_ARGS__)
#else
#include <cstdio>
#define GLES_LOGI(...) do { std::printf("[Super3D-GLES] " __VA_ARGS__); std::printf("\n"); } while (0)
#define GLES_LOGE(...) do { std::fprintf(stderr, "[Super3D-GLES] " __VA_ARGS__); std::fprintf(stderr, "\n"); } while (0)
#endif

#include <cstring>

namespace nx::nvn_gles {

namespace {
GlesCaps g_caps{};
bool     g_active = false;
int      g_width  = 1280;
int      g_height = 720;

#if defined(__ANDROID__)
EGLDisplay g_display = EGL_NO_DISPLAY;
EGLSurface g_surface = EGL_NO_SURFACE;
EGLContext g_context = EGL_NO_CONTEXT;
EGLConfig  g_config  = nullptr;

bool has_gl_ext(const char* ext) {
    GLint n = 0;
    glGetIntegerv(GL_NUM_EXTENSIONS, &n);
    for (GLint i = 0; i < n; ++i) {
        const char* s = reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS, i));
        if (s && std::strcmp(s, ext) == 0) return true;
    }
    return false;
}
#endif
} // namespace

bool init(void* native_window, int width, int height) {
    g_width  = width > 0 ? width : 1280;
    g_height = height > 0 ? height : 720;

#if defined(__ANDROID__)
    g_display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (g_display == EGL_NO_DISPLAY) {
        GLES_LOGE("eglGetDisplay failed");
        return false;
    }
    EGLint maj = 0, min = 0;
    if (!eglInitialize(g_display, &maj, &min)) {
        GLES_LOGE("eglInitialize failed");
        return false;
    }

    const EGLint cfg_attribs[] = {
        EGL_SURFACE_TYPE,    native_window ? EGL_WINDOW_BIT : EGL_PBUFFER_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_RED_SIZE,        8,
        EGL_GREEN_SIZE,      8,
        EGL_BLUE_SIZE,       8,
        EGL_ALPHA_SIZE,      8,
        EGL_DEPTH_SIZE,      24,
        EGL_NONE
    };
    EGLint num_cfg = 0;
    if (!eglChooseConfig(g_display, cfg_attribs, &g_config, 1, &num_cfg) || num_cfg == 0) {
        GLES_LOGE("eglChooseConfig failed for ES3");
        shutdown();
        return false;
    }

    // Try ES 3.2 first, fallback to ES 3.0
    const EGLint ctx32[] = { EGL_CONTEXT_MAJOR_VERSION, 3, EGL_CONTEXT_MINOR_VERSION, 2, EGL_NONE };
    const EGLint ctx30[] = { EGL_CONTEXT_MAJOR_VERSION, 3, EGL_CONTEXT_MINOR_VERSION, 0, EGL_NONE };
    g_context = eglCreateContext(g_display, g_config, EGL_NO_CONTEXT, ctx32);
    g_caps.es32 = (g_context != EGL_NO_CONTEXT);
    if (!g_context) {
        g_context = eglCreateContext(g_display, g_config, EGL_NO_CONTEXT, ctx30);
    }
    if (g_context == EGL_NO_CONTEXT) {
        GLES_LOGE("eglCreateContext failed");
        shutdown();
        return false;
    }

    if (native_window) {
        g_surface = eglCreateWindowSurface(g_display, g_config,
                                           reinterpret_cast<EGLNativeWindowType>(native_window), nullptr);
    } else {
        const EGLint pb[] = { EGL_WIDTH, 16, EGL_HEIGHT, 16, EGL_NONE };
        g_surface = eglCreatePbufferSurface(g_display, g_config, pb);
    }
    if (g_surface == EGL_NO_SURFACE) {
        GLES_LOGE("eglCreateWindowSurface/Pbuffer failed");
        shutdown();
        return false;
    }

    if (!eglMakeCurrent(g_display, g_surface, g_surface, g_context)) {
        GLES_LOGE("eglMakeCurrent failed");
        shutdown();
        return false;
    }

    // Disable vsync blocking if swap interval 0 is supported, or 1 for smooth pacing
    eglSwapInterval(g_display, 1);

    g_caps.available      = true;
    g_caps.renderer       = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    g_caps.vendor         = reinterpret_cast<const char*>(glGetString(GL_VENDOR));
    g_caps.version        = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    g_caps.astc_ldr       = has_gl_ext("GL_KHR_texture_compression_astc_ldr");
    g_caps.buffer_storage = has_gl_ext("GL_EXT_buffer_storage");
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &g_caps.max_tex_size);
    glGetIntegerv(GL_MAX_SAMPLES, &g_caps.max_samples);

    GLES_LOGI("Initialized %s (%s) | ES3.2=%d ASTC=%d",
              g_caps.renderer ? g_caps.renderer : "?",
              g_caps.version ? g_caps.version : "?",
              g_caps.es32 ? 1 : 0,
              g_caps.astc_ldr ? 1 : 0);

    g_active = true;
    return true;
#else
    (void)native_window;
    g_caps.available = false;
    g_active = false;
    return false;
#endif
}

void shutdown() {
#if defined(__ANDROID__)
    if (g_display != EGL_NO_DISPLAY) {
        eglMakeCurrent(g_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (g_surface != EGL_NO_SURFACE) eglDestroySurface(g_display, g_surface);
        if (g_context != EGL_NO_CONTEXT) eglDestroyContext(g_display, g_context);
        eglTerminate(g_display);
    }
    g_display = EGL_NO_DISPLAY;
    g_surface = EGL_NO_SURFACE;
    g_context = EGL_NO_CONTEXT;
#endif
    g_active = false;
}

void resize(int width, int height) {
    if (width > 0) g_width = width;
    if (height > 0) g_height = height;
#if defined(__ANDROID__)
    if (g_active) {
        glViewport(0, 0, g_width, g_height);
    }
#endif
}

void begin_frame(float clear_r, float clear_g, float clear_b) {
#if defined(__ANDROID__)
    if (!g_active) return;
    glViewport(0, 0, g_width, g_height);
    glClearColor(clear_r, clear_g, clear_b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
#else
    (void)clear_r; (void)clear_g; (void)clear_b;
#endif
}

void present() {
#if defined(__ANDROID__)
    if (g_active && g_display != EGL_NO_DISPLAY && g_surface != EGL_NO_SURFACE) {
        eglSwapBuffers(g_display, g_surface);
    }
#endif
}

const GlesCaps& get_caps() {
    return g_caps;
}

bool is_active() {
    return g_active;
}

} // namespace nx::nvn_gles
