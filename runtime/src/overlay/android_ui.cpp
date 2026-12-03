#include "nx/android_ui.h"
#include "nx/android_opt.h"
#include "imgui.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace nx::android_ui {

namespace {
bool          g_menu_open       = false;
bool          g_touch_enabled   = true;
float         g_touch_opacity   = 0.45f;
TouchPadState g_touch_state{};

ImVec4 col_accent()  { return ImVec4(0.90f, 0.05f, 0.12f, 1.00f); } // Super3D Crimson
ImVec4 col_gold()    { return ImVec4(1.00f, 0.80f, 0.00f, 1.00f); } // Star Gold
ImVec4 col_bg()      { return ImVec4(0.05f, 0.06f, 0.09f, 0.88f); } // Deep Obsidian Glass
ImVec4 col_card()    { return ImVec4(0.09f, 0.11f, 0.16f, 0.92f); }
} // namespace

void apply_theme() {
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding    = 14.0f;
    s.ChildRounding     = 12.0f;
    s.FrameRounding     = 10.0f;
    s.GrabRounding      = 10.0f;
    s.PopupRounding     = 12.0f;
    s.WindowBorderSize  = 1.0f;
    s.FrameBorderSize   = 0.0f;
    s.WindowPadding     = ImVec2(14.0f, 12.0f);
    s.FramePadding      = ImVec2(12.0f, 8.0f);
    s.ItemSpacing       = ImVec2(10.0f, 8.0f);

    ImVec4* c = s.Colors;
    c[ImGuiCol_WindowBg]        = col_bg();
    c[ImGuiCol_ChildBg]         = col_card();
    c[ImGuiCol_Border]          = ImVec4(1.0f, 1.0f, 1.0f, 0.10f);
    c[ImGuiCol_Text]            = ImVec4(0.95f, 0.96f, 0.98f, 1.00f);
    c[ImGuiCol_TextDisabled]    = ImVec4(0.55f, 0.58f, 0.65f, 1.00f);
    c[ImGuiCol_Button]          = ImVec4(0.16f, 0.19f, 0.27f, 0.90f);
    c[ImGuiCol_ButtonHovered]   = ImVec4(0.90f, 0.05f, 0.12f, 0.85f);
    c[ImGuiCol_ButtonActive]    = col_accent();
    c[ImGuiCol_FrameBg]         = ImVec4(0.13f, 0.15f, 0.22f, 0.90f);
    c[ImGuiCol_FrameBgHovered]  = ImVec4(0.20f, 0.23f, 0.32f, 0.95f);
    c[ImGuiCol_SliderGrab]      = col_gold();
    c[ImGuiCol_SliderGrabActive]= col_accent();
    c[ImGuiCol_CheckMark]       = col_gold();
    c[ImGuiCol_Header]          = ImVec4(0.90f, 0.05f, 0.12f, 0.40f);
    c[ImGuiCol_HeaderHovered]   = ImVec4(0.90f, 0.05f, 0.12f, 0.65f);
}

void set_menu_open(bool open) { g_menu_open = open; }
bool is_menu_open() { return g_menu_open; }
void set_touch_controls_enabled(bool enabled) { g_touch_enabled = enabled; }
bool is_touch_controls_enabled() { return g_touch_enabled; }
const TouchPadState& get_touch_state() { return g_touch_state; }

static void draw_touch_button(ImDrawList* dl, ImVec2 center, float radius, const char* label,
                              uint32_t bit, ImU32 base_col, ImU32 active_col) {
    ImGuiIO& io = ImGui::GetIO();
    bool pressed = false;
    if (io.MouseDown[0]) {
        float dx = io.MousePos.x - center.x;
        float dy = io.MousePos.y - center.y;
        if (dx * dx + dy * dy <= radius * radius * 1.25f) {
            pressed = true;
        }
    }
    if (pressed) g_touch_state.buttons |= bit;

    dl->AddCircleFilled(center, radius, pressed ? active_col : base_col, 24);
    dl->AddCircle(center, radius, IM_COL32(255, 255, 255, pressed ? 200 : 70), 24, 1.5f);
    ImVec2 ts = ImGui::CalcTextSize(label);
    dl->AddText(ImVec2(center.x - ts.x * 0.5f, center.y - ts.y * 0.5f),
                IM_COL32(255, 255, 255, pressed ? 255 : 210), label);
}

void render(float display_w, float display_h, float fps, float frame_ms, const char* backend_name) {
    auto& cfg = nx::android_opt::get_config();
    const auto& dev = nx::android_opt::get_device_info();

    // 1. Top-Left Floating Performance Pill
    ImGui::SetNextWindowPos(ImVec2(14.0f, 14.0f), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.75f);
    ImGuiWindowFlags pill_flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                                  ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing;
    if (ImGui::Begin("##Super3DPill", nullptr, pill_flags)) {
        ImVec4 fps_col = (fps >= 50.0f) ? ImVec4(0.25f, 0.92f, 0.45f, 1.0f)
                       : (fps >= 29.0f) ? col_gold()
                                        : col_accent();
        ImGui::TextColored(fps_col, "%.0f FPS", fps);
        ImGui::SameLine();
        ImGui::TextDisabled("(%.1f ms) | %s | %.0f%%", frame_ms,
                            backend_name ? backend_name : "VK", cfg.current_scale * 100.0f);
        ImGui::SameLine();
        if (ImGui::SmallButton(g_menu_open ? "Close" : "Menu")) {
            g_menu_open = !g_menu_open;
        }
    }
    ImGui::End();

    // 2. Quick-Settings Drawer
    if (g_menu_open) {
        const float w = std::min(420.0f, display_w - 28.0f);
        ImGui::SetNextWindowPos(ImVec2(14.0f, 62.0f), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(w, 0.0f), ImGuiCond_Always);
        if (ImGui::Begin("Super3D Android Settings", &g_menu_open,
                         ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize)) {
            ImGui::TextColored(col_gold(), "Device: %llu MB RAM | %d Cores",
                               static_cast<unsigned long long>(dev.total_ram_mb), dev.cpu_cores);
            ImGui::Separator();

            ImGui::Text("Performance Preset");
            const char* presets[] = { "Ultra Low RAM", "Battery 30 FPS", "Balanced 60 FPS", "Max Perf" };
            int p = static_cast<int>(cfg.preset);
            if (ImGui::Combo("##Preset", &p, presets, 4)) {
                nx::android_opt::apply_preset(static_cast<nx::android_opt::PerfPreset>(p));
            }

            ImGui::Text("Graphics Backend (Restart to apply)");
            const char* backends[] = { "Auto (Vulkan -> GLES)", "Vulkan", "OpenGL ES 3.2" };
            int b = static_cast<int>(cfg.backend);
            if (ImGui::Combo("##Backend", &b, backends, 3)) {
                cfg.backend = static_cast<nx::android_opt::GfxBackend>(b);
            }

            ImGui::Checkbox("Dynamic Resolution Scaling (DRS)", &cfg.dynamic_res);
            ImGui::SliderFloat("Internal Scale", &cfg.current_scale, 0.45f, 1.00f, "%.2fx");
            ImGui::Checkbox("Imperceptible Quality Reduction", &cfg.reduce_postfx);
            ImGui::Checkbox("On-Screen Touch Controls", &g_touch_enabled);
            if (g_touch_enabled) {
                ImGui::SliderFloat("Touch Opacity", &g_touch_opacity, 0.15f, 0.90f, "%.0f%%");
            }

            if (ImGui::Button("Trim RAM Now", ImVec2(-1.0f, 0.0f))) {
                nx::android_opt::trim_memory();
            }
        }
        ImGui::End();
    }

    // 3. Virtual Touch Controls
    g_touch_state.buttons = 0;
    g_touch_state.stick_x = 0.0f;
    g_touch_state.stick_y = 0.0f;

    if (g_touch_enabled && !g_menu_open) {
        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        const int alpha = static_cast<int>(g_touch_opacity * 255.0f);
        const ImU32 base_col   = IM_COL32(25, 30, 45, alpha);
        const ImU32 active_col = IM_COL32(230, 13, 30, std::min(255, alpha + 80));

        // Left Virtual Stick
        const float stick_r = std::min(display_w, display_h) * 0.11f;
        const ImVec2 stick_c(stick_r * 1.45f, display_h - stick_r * 1.45f);
        dl->AddCircleFilled(stick_c, stick_r, base_col, 32);
        dl->AddCircle(stick_c, stick_r, IM_COL32(255, 255, 255, 75), 32, 1.5f);

        ImGuiIO& io = ImGui::GetIO();
        ImVec2 knob = stick_c;
        if (io.MouseDown[0]) {
            float dx = io.MousePos.x - stick_c.x;
            float dy = io.MousePos.y - stick_c.y;
            float dist = std::sqrt(dx * dx + dy * dy);
            if (dist <= stick_r * 1.6f && dist > 1.0f) {
                float clamped = std::min(dist, stick_r);
                knob.x = stick_c.x + (dx / dist) * clamped;
                knob.y = stick_c.y + (dy / dist) * clamped;
                g_touch_state.stick_x = (dx / dist) * (clamped / stick_r);
                g_touch_state.stick_y = (dy / dist) * (clamped / stick_r);
            }
        }
        dl->AddCircleFilled(knob, stick_r * 0.42f, IM_COL32(255, 255, 255, std::min(255, alpha + 50)), 24);

        // Right ABXY Diamond
        const float btn_r = std::min(display_w, display_h) * 0.055f;
        const ImVec2 abxy_c(display_w - btn_r * 2.8f, display_h - btn_r * 2.6f);
        const float off = btn_r * 1.55f;
        draw_touch_button(dl, ImVec2(abxy_c.x + off, abxy_c.y), btn_r, "A", 1, base_col, active_col);
        draw_touch_button(dl, ImVec2(abxy_c.x, abxy_c.y + off), btn_r, "B", 2, base_col, active_col);
        draw_touch_button(dl, ImVec2(abxy_c.x, abxy_c.y - off), btn_r, "X", 4, base_col, active_col);
        draw_touch_button(dl, ImVec2(abxy_c.x - off, abxy_c.y), btn_r, "Y", 8, base_col, active_col);

        // Shoulder buttons L / R
        draw_touch_button(dl, ImVec2(btn_r * 1.5f, display_h * 0.28f), btn_r * 0.9f, "L", 16, base_col, active_col);
        draw_touch_button(dl, ImVec2(display_w - btn_r * 1.5f, display_h * 0.28f), btn_r * 0.9f, "R", 32, base_col, active_col);
    }
}

} // namespace nx::android_ui
