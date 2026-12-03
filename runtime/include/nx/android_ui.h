#pragma once

#include <cstdint>

namespace nx::android_ui {

struct TouchPadState {
    float    stick_x = 0.0f; // [-1, 1]
    float    stick_y = 0.0f; // [-1, 1]
    uint32_t buttons = 0;    // Bitmask: A=1, B=2, X=4, Y=8, L=16, R=32, ZL=64, ZR=128, PLUS=256, MINUS=512
};

// Apply the Super3D dark-glassmorphism ImGui theme.
void apply_theme();

// Render the top HUD pill, quick-settings drawer (when open), and virtual touch controls.
void render(float display_w, float display_h, float fps, float frame_ms, const char* backend_name);

// Toggle the quick-settings drawer.
void set_menu_open(bool open);
bool is_menu_open();

// Toggle on-screen virtual touch controls.
void set_touch_controls_enabled(bool enabled);
bool is_touch_controls_enabled();

// Read current virtual touch controller state.
const TouchPadState& get_touch_state();

} // namespace nx::android_ui
