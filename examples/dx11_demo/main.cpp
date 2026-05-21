#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cwchar>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <d3d11.h>
#include <tchar.h>
#include <windows.h>
#include <windowsx.h>

#include <fluent_imgui/fluent_imgui.hpp>
#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>
#include <misc/cpp/imgui_stdlib.h>

#ifndef FLUENT_IMGUI_FONT_AWESOME_PATH
#define FLUENT_IMGUI_FONT_AWESOME_PATH ""
#endif

namespace {

constexpr int WindowWidth = 1280;
constexpr int WindowHeight = 720;
constexpr float TitleBarHeight = 34.0F;
constexpr float SidebarWidth = 240.0F;
constexpr float ContentX = 252.0F;
constexpr float ContentY = 46.0F;
constexpr float ContentW = 1016.0F;
constexpr float Gap = 8.0F;
constexpr float Radius = 5.0F;
constexpr float HoverSpeed = 18.0F;
constexpr float PressSpeed = 28.0F;
constexpr float SelectedSpeed = 14.0F;
constexpr float ValueSpeed = 16.0F;
constexpr float EnterSpeed = 18.0F;

HWND g_hwnd = nullptr;
ID3D11Device* g_device = nullptr;
ID3D11DeviceContext* g_device_context = nullptr;
IDXGISwapChain* g_swap_chain = nullptr;
ID3D11RenderTargetView* g_render_target_view = nullptr;

void LoadDemoFonts();
bool CreateDeviceD3D(HWND hwnd);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();
LRESULT WINAPI WndProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

struct DemoFonts {
    ImFont* regular = nullptr;
    ImFont* bold = nullptr;
    ImFont* small_font = nullptr;
    ImFont* logo = nullptr;
    ImFont* icon = nullptr;
    ImFont* icon_large = nullptr;
};

DemoFonts g_fonts;

struct Palette {
    ImU32 bg = IM_COL32(45, 45, 45, 255);
    ImU32 top = IM_COL32(38, 38, 38, 255);
    ImU32 sidebar = IM_COL32(38, 38, 38, 255);
    ImU32 card = IM_COL32(58, 58, 58, 255);
    ImU32 card_hover = IM_COL32(75, 75, 75, 255);
    ImU32 field = IM_COL32(82, 82, 82, 255);
    ImU32 field_dark = IM_COL32(70, 70, 70, 255);
    ImU32 line = IM_COL32(78, 78, 78, 255);
    ImU32 text = IM_COL32(245, 245, 245, 255);
    ImU32 muted = IM_COL32(166, 166, 166, 255);
    ImU32 disabled = IM_COL32(104, 104, 104, 255);
    ImU32 accent = IM_COL32(255, 105, 0, 255);
    ImU32 accent_dim = IM_COL32(145, 75, 28, 255);
    ImU32 white = IM_COL32(255, 255, 255, 255);
    ImU32 green = IM_COL32(16, 137, 28, 255);
    ImU32 warning = IM_COL32(176, 108, 0, 255);
    ImU32 red = IM_COL32(211, 47, 35, 255);
    ImU32 blue = IM_COL32(0, 120, 212, 255);
    ImU32 purple = IM_COL32(116, 77, 169, 255);
    ImU32 pink = IM_COL32(227, 0, 140, 255);
    ImU32 yellow = IM_COL32(247, 191, 55, 255);
    ImU32 teal = IM_COL32(0, 178, 148, 255);
};

Palette g;
ImVec2 g_page_offset(0.0F, 0.0F);
float g_page_alpha = 1.0F;

struct DemoState {
    fluent_imgui::Context context;
    fluent_imgui::SettingsStore settings;
    int page = 0;
    int rendered_page = 0;
    int page_generation = 0;
    int startup_page = -1;
    bool notifications = true;
    bool autosave = false;
    bool dark_mode = true;
    bool dialog_open = false;
    bool toast_visible = false;
    float toast_age = 0.0F;
    fluent_imgui::ToastType toast_type = fluent_imgui::ToastType::Success;
    std::string toast_title = "操作成功完成！";
    std::string toast_message = "Toast 消息弹窗示例。";
    std::string open_combo;
    bool info_success_open = true;
    bool info_warning_open = true;
    bool info_error_open = true;
    bool info_long_open = true;
    int standalone_combo = 0;
    int combo_language = 0;
    int combo_theme = 0;
    int combo_font_size = 0;
    int radio_size = 0;
    int active_tab = 0;
    int mail_tab = 0;
    int profile_tab = 0;
    int age = 25;
    int standalone_int = 42;
    int quality = 50;
    float standalone_float = 3.14F;
    float price = 99.99F;
    float volume = 0.7F;
    float brightness = 0.5F;
    float progress = 0.6F;
    std::string username;
    std::string email;
};

struct Rect {
    float x = 0.0F;
    float y = 0.0F;
    float w = 0.0F;
    float h = 0.0F;

    [[nodiscard]] ImVec2 Min() const { return ImVec2(x, y); }
    [[nodiscard]] ImVec2 Max() const { return ImVec2(x + w, y + h); }
};

struct NavItemDef {
    const char* label;
    const char* icon;
    int page;
    float y;
};

ImDrawList* Draw()
{
    return ImGui::GetWindowDrawList();
}

ImFont* Font(ImFont* font)
{
    return font != nullptr ? font : ImGui::GetFont();
}

ImVec2 ApplyOffset(ImVec2 pos)
{
    return ImVec2(pos.x + g_page_offset.x, pos.y + g_page_offset.y);
}

Rect ApplyOffset(Rect r)
{
    r.x += g_page_offset.x;
    r.y += g_page_offset.y;
    return r;
}

ImU32 ApplyAlpha(ImU32 color, float alpha = 1.0F)
{
    const int r = static_cast<int>((color >> IM_COL32_R_SHIFT) & 0xff);
    const int g_value = static_cast<int>((color >> IM_COL32_G_SHIFT) & 0xff);
    const int b = static_cast<int>((color >> IM_COL32_B_SHIFT) & 0xff);
    const int a = static_cast<int>(std::clamp(((color >> IM_COL32_A_SHIFT) & 0xff) * alpha * g_page_alpha, 0.0F, 255.0F));
    return IM_COL32(r, g_value, b, a);
}

ImU32 MixColor(ImU32 a, ImU32 b, float t)
{
    t = std::clamp(t, 0.0F, 1.0F);
    const float ar = static_cast<float>((a >> IM_COL32_R_SHIFT) & 0xff);
    const float ag = static_cast<float>((a >> IM_COL32_G_SHIFT) & 0xff);
    const float ab = static_cast<float>((a >> IM_COL32_B_SHIFT) & 0xff);
    const float aa = static_cast<float>((a >> IM_COL32_A_SHIFT) & 0xff);
    const float br = static_cast<float>((b >> IM_COL32_R_SHIFT) & 0xff);
    const float bg = static_cast<float>((b >> IM_COL32_G_SHIFT) & 0xff);
    const float bb = static_cast<float>((b >> IM_COL32_B_SHIFT) & 0xff);
    const float ba = static_cast<float>((b >> IM_COL32_A_SHIFT) & 0xff);
    return IM_COL32(
        static_cast<int>(ar + (br - ar) * t),
        static_cast<int>(ag + (bg - ag) * t),
        static_cast<int>(ab + (bb - ab) * t),
        static_cast<int>(aa + (ba - aa) * t)
    );
}

ImU32 Lighten(ImU32 color, float amount)
{
    return MixColor(color, g.white, amount);
}

float Motion(DemoState& state, const char* id, unsigned int salt, float target, float speed)
{
    ImGui::PushID(id);
    const ImGuiID base = ImGui::GetID("##motion");
    ImGui::PopID();
    return state.context.Animations().Progress(base ^ (salt * 0x9e3779b9U), std::clamp(target, 0.0F, 1.0F), speed);
}

void Text(ImFont* font, float size, ImVec2 pos, ImU32 color, const char* text)
{
    Draw()->AddText(Font(font), size, ApplyOffset(pos), ApplyAlpha(color), text);
}

float TextWidth(ImFont* font, float size, const char* text)
{
    return Font(font)->CalcTextSizeA(size, FLT_MAX, 0.0F, text).x;
}

struct Interaction {
    bool clicked = false;
    bool hovered = false;
    bool active = false;
    float hover = 0.0F;
    float press = 0.0F;
};

Interaction Interact(DemoState& state, const char* id, Rect rect, bool enabled = true)
{
    rect = ApplyOffset(rect);
    ImGui::SetCursorScreenPos(rect.Min());
    ImGui::PushID(id);
    const ImGuiID motion_id = ImGui::GetID("##interaction");
    const bool clicked = enabled && ImGui::InvisibleButton("##hit", ImVec2(rect.w, rect.h));
    const bool hovered = enabled && ImGui::IsItemHovered();
    const bool active = enabled && ImGui::IsItemActive();
    ImGui::PopID();
    Interaction out;
    out.clicked = clicked;
    out.hovered = hovered;
    out.active = active;
    out.hover = state.context.Animations().Value(motion_id ^ 0x51f0a11U, hovered, HoverSpeed);
    out.press = state.context.Animations().Value(motion_id ^ 0x71e55edU, active, PressSpeed);
    return out;
}

void Card(Rect r, float radius = Radius)
{
    r = ApplyOffset(r);
    Draw()->AddRectFilled(r.Min(), r.Max(), ApplyAlpha(g.card), radius);
}

void Divider(float x1, float y, float x2)
{
    Draw()->AddLine(ApplyOffset(ImVec2(x1, y)), ApplyOffset(ImVec2(x2, y)), ApplyAlpha(g.line), 1.0F);
}

void CircleIcon(ImVec2 center, float radius, const char* icon, ImU32 icon_color = 0)
{
    center = ApplyOffset(center);
    Draw()->AddCircleFilled(center, radius, ApplyAlpha(IM_COL32(76, 76, 76, 255)), 24);
    Draw()->AddText(Font(g_fonts.icon), 15.0F, ImVec2(center.x - 7.0F, center.y - 8.0F), ApplyAlpha(icon_color != 0 ? icon_color : g.accent), icon);
}

void DrawTopBar(DemoState& state)
{
    Draw()->AddRectFilled(ImVec2(0.0F, 0.0F), ImVec2(WindowWidth, TitleBarHeight), g.top);
    Text(g_fonts.icon, 16.0F, ImVec2(10.0F, 9.0F), g.accent, fluent_imgui::icons::Bolt);
    Text(g_fonts.bold, 13.0F, ImVec2(39.0F, 10.0F), g.text, "ChapFluent UI 组件演示");

    Draw()->AddCircleFilled(ImVec2(1119.0F, 16.0F), 6.0F, g.accent, 20);
    Text(g_fonts.icon, 15.0F, ImVec2(1159.0F, 8.0F), g.text, fluent_imgui::icons::Moon);

    const Interaction min_hit = Interact(state, "title_min", Rect{1197.0F, 4.0F, 34.0F, 24.0F});
    if (min_hit.hover > 0.01F) {
        Draw()->AddRectFilled(ImVec2(1197.0F, 4.0F + min_hit.press), ImVec2(1231.0F, 28.0F + min_hit.press), MixColor(g.top, g.card, min_hit.hover), 4.0F);
    }
    if (min_hit.clicked) {
        ShowWindow(g_hwnd, SW_MINIMIZE);
    }
    Draw()->AddText(ImVec2(1205.0F, 8.0F + min_hit.press), MixColor(g.text, g.accent, min_hit.hover * 0.35F), "-");

    const Interaction close_hit = Interact(state, "title_close", Rect{1240.0F, 4.0F, 30.0F, 24.0F});
    if (close_hit.hover > 0.01F) {
        Draw()->AddRectFilled(ImVec2(1240.0F, 4.0F + close_hit.press), ImVec2(1270.0F, 28.0F + close_hit.press), MixColor(g.top, g.red, close_hit.hover * 0.75F), 4.0F);
    }
    if (close_hit.clicked) {
        PostMessage(g_hwnd, WM_CLOSE, 0, 0);
    }
    Text(g_fonts.bold, 17.0F, ImVec2(1250.0F, 6.0F + close_hit.press), g.text, "×");

    const Interaction theme_hit = Interact(state, "theme_dot", Rect{1150.0F, 3.0F, 36.0F, 25.0F});
    if (theme_hit.clicked) {
        state.dark_mode = !state.dark_mode;
    }
    if (theme_hit.hover > 0.01F) {
        Draw()->AddCircle(ImVec2(1166.0F, 15.0F), 13.0F, MixColor(g.text, g.accent, theme_hit.hover), 24);
    }
}

void DrawLogo()
{
    Text(g_fonts.logo, 25.0F, ImVec2(14.0F, 59.0F), g.accent, "CH");
    Text(g_fonts.icon_large, 30.0F, ImVec2(49.0F, 53.0F), g.accent, fluent_imgui::icons::Bolt);
    Text(g_fonts.logo, 25.0F, ImVec2(86.0F, 59.0F), g.white, "APPFLUENT");
}

void DrawNavItem(DemoState& state, const NavItemDef& item)
{
    const Rect r{4.0F, item.y, 232.0F, 50.0F};
    const Interaction interaction = Interact(state, item.label, r);
    const bool selected = state.page == item.page;
    if (interaction.clicked && !selected) {
        state.page = item.page;
        state.open_combo.clear();
    }
    const float selected_t = Motion(state, item.label, 3U, selected ? 1.0F : 0.0F, SelectedSpeed);
    const float bg_t = (std::max)(selected_t, interaction.hover * 0.65F);
    if (bg_t > 0.01F) {
        Draw()->AddRectFilled(r.Min(), r.Max(), MixColor(IM_COL32(38, 38, 38, 255), IM_COL32(58, 58, 58, 255), bg_t), 4.0F);
    }
    if (selected_t > 0.01F) {
        const float h = 30.0F * selected_t;
        Draw()->AddRectFilled(ImVec2(r.x, r.y + 25.0F - h * 0.5F), ImVec2(r.x + 4.0F, r.y + 25.0F + h * 0.5F), ApplyAlpha(g.accent), 2.0F);
    }
    const ImU32 color = MixColor(g.text, g.accent, (std::max)(selected_t, interaction.hover * 0.25F));
    Text(g_fonts.icon, 16.0F, ImVec2(16.0F, item.y + 17.0F), color, item.icon);
    Text(g_fonts.bold, 13.0F, ImVec2(52.0F, item.y + 17.0F), color, item.label);
}

void DrawSidebar(DemoState& state)
{
    Draw()->AddRectFilled(ImVec2(0.0F, 34.0F), ImVec2(SidebarWidth, WindowHeight), g.sidebar);
    DrawLogo();

    const std::array<NavItemDef, 8> primary = {{
        {"主页", fluent_imgui::icons::Home, 0, 113.0F},
        {"表单", fluent_imgui::icons::ToggleOn, 1, 163.0F},
        {"按钮", fluent_imgui::icons::Square, 2, 213.0F},
        {"布局", fluent_imgui::icons::Columns, 3, 263.0F},
        {"卡片", fluent_imgui::icons::Sliders, 4, 313.0F},
        {"标签", fluent_imgui::icons::Folder, 5, 363.0F},
        {"窗口", fluent_imgui::icons::Window, 6, 413.0F},
        {"其他", fluent_imgui::icons::Spinner, 7, 463.0F},
    }};
    for (const NavItemDef& item : primary) {
        DrawNavItem(state, item);
    }

    Draw()->AddLine(ImVec2(16.0F, 518.0F), ImVec2(224.0F, 518.0F), g.accent_dim, 1.0F);

    const std::array<NavItemDef, 2> secondary = {{
        {"颜色", fluent_imgui::icons::CircleHalfStroke, 8, 523.0F},
        {"图标", fluent_imgui::icons::Square, 9, 573.0F},
    }};
    for (const NavItemDef& item : secondary) {
        DrawNavItem(state, item);
    }

    DrawNavItem(state, {"设置", fluent_imgui::icons::Gear, 10, 663.0F});
}

void DrawFrame(DemoState& state)
{
    Draw()->AddRectFilled(ImVec2(0.0F, 0.0F), ImVec2(WindowWidth, WindowHeight), g.bg);
    DrawTopBar(state);
    DrawSidebar(state);
}

void Panel(Rect r, const char* title)
{
    Card(r);
    if (title != nullptr && title[0] != '\0') {
        Text(g_fonts.bold, 13.0F, ImVec2(r.x + 12.0F, r.y + 10.0F), g.text, title);
        Divider(r.x + 12.0F, r.y + 33.0F, r.x + r.w - 12.0F);
    }
}

void MetricCard(Rect r, const char* icon, const char* title, const char* value)
{
    Card(r);
    CircleIcon(ImVec2(r.x + 32.0F, r.y + 31.0F), 17.0F, icon);
    Text(g_fonts.bold, 13.0F, ImVec2(r.x + 60.0F, r.y + 16.0F), g.text, title);
    Text(g_fonts.bold, 12.0F, ImVec2(r.x + 60.0F, r.y + 37.0F), g.muted, value);
}

void BulletLine(float x, float y, const char* icon, const char* text, ImU32 color = 0)
{
    Text(g_fonts.icon, 15.0F, ImVec2(x, y), color != 0 ? color : g.white, icon);
    Text(g_fonts.bold, 13.0F, ImVec2(x + 23.0F, y), g.text, text);
}

bool DemoButton(DemoState& state, const char* id, Rect r, const char* label, ImU32 color, const char* icon = nullptr, float font_size = 13.0F)
{
    const Interaction interaction = Interact(state, id, r);
    r = ApplyOffset(r);
    const float y = interaction.press;
    const ImU32 fill = MixColor(MixColor(color, g.white, interaction.hover * 0.10F), IM_COL32(0, 0, 0, 255), interaction.press * 0.08F);
    Draw()->AddRectFilled(ImVec2(r.x, r.y + y), ImVec2(r.x + r.w, r.y + r.h + y), ApplyAlpha(fill), 5.0F);
    if (interaction.hover > 0.01F) {
        Draw()->AddRect(ImVec2(r.x, r.y + y), ImVec2(r.x + r.w, r.y + r.h + y), ApplyAlpha(Lighten(color, 0.25F), interaction.hover * 0.55F), 5.0F);
    }

    float label_width = TextWidth(g_fonts.bold, font_size, label);
    float icon_width = 0.0F;
    if (icon != nullptr) {
        icon_width = 20.0F;
    }
    float x = r.x + (r.w - label_width - icon_width) * 0.5F;
    if (icon != nullptr) {
        Draw()->AddText(Font(g_fonts.icon), 15.0F, ImVec2(x, r.y + y + (r.h - 15.0F) * 0.5F), ApplyAlpha(g.white), icon);
        x += icon_width;
    }
    Draw()->AddText(Font(g_fonts.bold), font_size, ImVec2(x, r.y + y + (r.h - font_size) * 0.5F - 1.0F), ApplyAlpha(g.white), label);
    return interaction.clicked;
}

bool ToggleControl(DemoState& state, const char* id, Rect r, bool& value)
{
    const Interaction interaction = Interact(state, id, r);
    if (interaction.clicked) {
        value = !value;
    }
    const float value_t = Motion(state, id, 4U, value ? 1.0F : 0.0F, ValueSpeed);
    r = ApplyOffset(r);
    const ImU32 bg = MixColor(MixColor(g.field, g.card_hover, interaction.hover * 0.22F), Lighten(g.accent, interaction.hover * 0.06F), value_t);
    Draw()->AddRectFilled(r.Min(), r.Max(), ApplyAlpha(bg), r.h * 0.5F);
    const float knob_x = r.x + r.h * 0.5F + (r.w - r.h) * value_t;
    const ImU32 knob = MixColor(g.muted, IM_COL32(35, 35, 35, 255), value_t);
    Draw()->AddCircleFilled(ImVec2(knob_x, r.y + r.h * 0.5F), r.h * 0.5F - 5.0F + interaction.press, ApplyAlpha(knob), 24);
    return interaction.clicked;
}

void Field(Rect r, const char* value)
{
    r = ApplyOffset(r);
    Draw()->AddRectFilled(r.Min(), r.Max(), ApplyAlpha(g.field), 4.0F);
    Draw()->AddText(Font(g_fonts.bold), 13.0F, ImVec2(r.x + 10.0F, r.y + 8.0F), ApplyAlpha(g.text), value);
}

std::string FormatInt(int value)
{
    return std::to_string(value);
}

std::string FormatFloat(float value, const char* format)
{
    char buffer[64]{};
    std::snprintf(buffer, sizeof(buffer), format, value);
    return buffer;
}

bool InputField(DemoState& state, const char* id, Rect r, std::string& value)
{
    r = ApplyOffset(r);
    Draw()->AddRectFilled(r.Min(), r.Max(), ApplyAlpha(g.field), 4.0F);

    ImGui::SetCursorScreenPos(ImVec2(r.x, r.y));
    ImGui::PushID(id);
    ImGui::SetNextItemWidth(r.w);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(9.0F, 5.0F));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, IM_COL32(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, IM_COL32(0, 0, 0, 0));
    ImGui::PushStyleColor(ImGuiCol_Text, g.text);
    const bool changed = ImGui::InputText("##input", &value);
    ImGui::PopStyleColor(4);
    ImGui::PopStyleVar();
    const bool hovered = ImGui::IsItemHovered();
    const bool focused = ImGui::IsItemActive();
    ImGui::PopID();
    const float focus_t = Motion(state, id, 8U, focused ? 1.0F : 0.0F, HoverSpeed);
    const float hover_t = Motion(state, id, 11U, hovered ? 1.0F : 0.0F, HoverSpeed);
    Draw()->AddRect(r.Min(), r.Max(), ApplyAlpha(MixColor(g.line, g.accent, (std::max)(focus_t, hover_t * 0.45F)), 0.35F + focus_t * 0.65F), 4.0F);
    return changed;
}

bool ComboControl(DemoState& state, const char* id, Rect r, std::span<const char* const> items, int& current)
{
    if (items.empty()) {
        return false;
    }
    current = std::clamp(current, 0, static_cast<int>(items.size()) - 1);
    const Rect logical_r = r;
    const Interaction interaction = Interact(state, id, logical_r);
    if (interaction.clicked) {
        state.open_combo = state.open_combo == id ? std::string{} : std::string{id};
    }
    const bool open = state.open_combo == id;
    const float open_t = Motion(state, id, 9U, open ? 1.0F : 0.0F, EnterSpeed);
    r = ApplyOffset(logical_r);
    Draw()->AddRectFilled(r.Min(), r.Max(), ApplyAlpha(MixColor(g.field, g.card_hover, interaction.hover * 0.22F + open_t * 0.18F)), 4.0F);
    Draw()->AddRect(r.Min(), r.Max(), ApplyAlpha(MixColor(g.line, g.accent, open_t), 0.4F + open_t * 0.45F), 4.0F);
    Draw()->AddText(Font(g_fonts.bold), 13.0F, ImVec2(r.x + 10.0F, r.y + 8.0F), ApplyAlpha(g.text), items[static_cast<std::size_t>(current)]);
    const float arrow = open_t;
    const ImVec2 center(r.x + r.w - 12.0F, r.y + 14.0F);
    Draw()->AddTriangleFilled(
        ImVec2(center.x - 6.0F, center.y - 2.0F + 5.0F * arrow),
        ImVec2(center.x + 6.0F, center.y - 2.0F + 5.0F * arrow),
        ImVec2(center.x, center.y + 5.0F - 10.0F * arrow),
        ApplyAlpha(MixColor(g.muted, g.text, open_t))
    );

    bool changed = false;
    bool mouse_in_popup = false;
    if (open_t > 0.01F) {
        const float item_h = 28.0F;
        const Rect popup{logical_r.x, logical_r.y + logical_r.h + 4.0F, logical_r.w, item_h * static_cast<float>(items.size())};
        const Rect popup_draw = ApplyOffset(popup);
        mouse_in_popup = ImGui::IsMouseHoveringRect(popup_draw.Min(), popup_draw.Max());
        Draw()->AddRectFilled(popup_draw.Min(), popup_draw.Max(), ApplyAlpha(IM_COL32(66, 66, 66, 255), open_t), 4.0F);
        Draw()->AddRect(popup_draw.Min(), popup_draw.Max(), ApplyAlpha(g.line, open_t), 4.0F);
        for (int i = 0; i < static_cast<int>(items.size()); ++i) {
            Rect item_r{popup.x, popup.y + item_h * i, popup.w, item_h};
            const std::string item_id = std::string{id} + "_item_" + std::to_string(i);
            const Interaction item = Interact(state, item_id.c_str(), item_r);
            if (item.clicked) {
                current = i;
                state.open_combo.clear();
                changed = true;
            }
            const float selected_t = Motion(state, item_id.c_str(), 10U, current == i ? 1.0F : 0.0F, SelectedSpeed);
            item_r = ApplyOffset(item_r);
            const float row_t = (std::max)(item.hover * 0.65F, selected_t * 0.75F);
            if (row_t > 0.01F) {
                Draw()->AddRectFilled(item_r.Min(), item_r.Max(), ApplyAlpha(MixColor(IM_COL32(66, 66, 66, 255), g.accent, row_t * 0.25F), open_t), 3.0F);
            }
            Draw()->AddText(Font(g_fonts.bold), 13.0F, ImVec2(item_r.x + 10.0F, item_r.y + 7.0F), ApplyAlpha(MixColor(g.muted, g.text, (std::max)(selected_t, item.hover)), open_t), items[static_cast<std::size_t>(i)]);
        }
    }
    if (open && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::IsMouseHoveringRect(r.Min(), r.Max()) && !mouse_in_popup) {
        state.open_combo.clear();
    }
    return changed;
}

template <std::size_t N>
bool ComboControl(DemoState& state, const char* id, Rect r, const std::array<const char*, N>& items, int& current)
{
    return ComboControl(state, id, r, std::span<const char* const>(items.data(), items.size()), current);
}

void SliderTrack(DemoState& state, const char* id, Rect r, float value, ImU32 color = 0, bool thick = false)
{
    const float display_value = Motion(state, id, 12U, std::clamp(value, 0.0F, 1.0F), ValueSpeed);
    r = ApplyOffset(r);
    const float h = thick ? 10.0F : 4.0F;
    const float y = r.y + (r.h - h) * 0.5F;
    Draw()->AddRectFilled(ImVec2(r.x, y), ImVec2(r.x + r.w, y + h), ApplyAlpha(g.field), h * 0.5F);
    Draw()->AddRectFilled(ImVec2(r.x, y), ImVec2(r.x + r.w * display_value, y + h), ApplyAlpha(color != 0 ? color : g.accent), h * 0.5F);
    Draw()->AddCircleFilled(ImVec2(r.x + r.w * display_value, r.y + r.h * 0.5F), thick ? 6.0F : 9.0F, ApplyAlpha(color != 0 ? color : g.accent), 24);
}

bool SliderControl(DemoState& state, const char* id, Rect r, float& value)
{
    const Interaction interaction = Interact(state, id, r);
    if (ImGui::IsItemActive() && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        const Rect screen_r = ApplyOffset(r);
        value = std::clamp((ImGui::GetIO().MousePos.x - screen_r.x) / screen_r.w, 0.0F, 1.0F);
    }
    SliderTrack(state, id, r, value);
    if (interaction.hover > 0.01F || interaction.press > 0.01F) {
        const Rect screen_r = ApplyOffset(r);
        const float display_value = Motion(state, id, 12U, std::clamp(value, 0.0F, 1.0F), ValueSpeed);
        Draw()->AddCircleFilled(ImVec2(screen_r.x + screen_r.w * display_value, screen_r.y + screen_r.h * 0.5F), 9.0F + interaction.press * 1.5F, ApplyAlpha(Lighten(g.accent, interaction.hover * 0.15F)), 24);
    }
    return interaction.active;
}

int StepButtons(DemoState& state, const char* id, Rect r)
{
    const float half = (r.w - 2.0F) * 0.5F;
    const std::string minus_id = std::string{id} + "_minus";
    const std::string plus_id = std::string{id} + "_plus";
    const Interaction minus = Interact(state, minus_id.c_str(), Rect{r.x, r.y, half, r.h});
    const Interaction plus = Interact(state, plus_id.c_str(), Rect{r.x + half + 2.0F, r.y, half, r.h});
    const Rect draw_r = ApplyOffset(r);
    Draw()->AddRectFilled(ImVec2(draw_r.x, draw_r.y + minus.press), ImVec2(draw_r.x + half, draw_r.y + draw_r.h + minus.press), ApplyAlpha(MixColor(g.field, g.card_hover, minus.hover * 0.28F)), 4.0F);
    Draw()->AddRectFilled(ImVec2(draw_r.x + half + 2.0F, draw_r.y + plus.press), ImVec2(draw_r.x + draw_r.w, draw_r.y + draw_r.h + plus.press), ApplyAlpha(MixColor(g.field, g.card_hover, plus.hover * 0.28F)), 4.0F);
    Draw()->AddText(Font(g_fonts.bold), 14.0F, ImVec2(draw_r.x + half * 0.5F - 3.0F, draw_r.y + 6.0F + minus.press), ApplyAlpha(MixColor(g.text, g.accent, minus.hover)), "-");
    Draw()->AddText(Font(g_fonts.bold), 14.0F, ImVec2(draw_r.x + half + 2.0F + half * 0.5F - 3.0F, draw_r.y + 6.0F + plus.press), ApplyAlpha(MixColor(g.text, g.accent, plus.hover)), "+");
    if (minus.clicked) {
        return -1;
    }
    if (plus.clicked) {
        return 1;
    }
    return 0;
}

void InfoBar(DemoState& state, const char* id, Rect r, const char* icon, const char* text, ImU32 color, bool* open = nullptr)
{
    const bool visible = open == nullptr || *open;
    const float visible_t = Motion(state, id, 13U, visible ? 1.0F : 0.0F, EnterSpeed);
    if (visible_t <= 0.01F) {
        return;
    }
    const Interaction interaction = Interact(state, id, r, visible);
    r = ApplyOffset(r);
    Draw()->AddRectFilled(r.Min(), r.Max(), ApplyAlpha(IM_COL32(
        static_cast<int>(((color >> IM_COL32_R_SHIFT) & 0xff) * (0.18F + interaction.hover * 0.03F) + 48),
        static_cast<int>(((color >> IM_COL32_G_SHIFT) & 0xff) * (0.18F + interaction.hover * 0.03F) + 48),
        static_cast<int>(((color >> IM_COL32_B_SHIFT) & 0xff) * (0.18F + interaction.hover * 0.03F) + 48),
        255), visible_t), 4.0F);
    Draw()->AddRectFilled(r.Min(), ImVec2(r.x + 4.0F, r.y + r.h), ApplyAlpha(color, visible_t), 3.0F);
    Draw()->AddText(Font(g_fonts.icon), 15.0F, ImVec2(r.x + 15.0F, r.y + 13.0F), ApplyAlpha(color, visible_t), icon);
    Draw()->AddText(Font(g_fonts.bold), 13.0F, ImVec2(r.x + 42.0F, r.y + 13.0F), ApplyAlpha(g.text, visible_t), text);
    if (open != nullptr) {
        const std::string close_id = std::string{id} + "_close";
        const Interaction close_hit = Interact(state, close_id.c_str(), Rect{r.x - g_page_offset.x + r.w - 35.0F, r.y - g_page_offset.y + 7.0F, 28.0F, 26.0F}, visible);
        if (close_hit.clicked) {
            *open = false;
        }
        Draw()->AddText(Font(g_fonts.bold), 13.0F, ImVec2(r.x + r.w - 24.0F, r.y + 13.0F + close_hit.press), ApplyAlpha(MixColor(g.muted, g.text, close_hit.hover), visible_t), "X");
    }
}

ImU32 ToastColor(fluent_imgui::ToastType type)
{
    switch (type) {
    case fluent_imgui::ToastType::Success:
        return g.green;
    case fluent_imgui::ToastType::Warning:
        return g.warning;
    case fluent_imgui::ToastType::Error:
        return g.red;
    case fluent_imgui::ToastType::Info:
    default:
        return g.blue;
    }
}

const char* ToastIcon(fluent_imgui::ToastType type)
{
    switch (type) {
    case fluent_imgui::ToastType::Success:
        return fluent_imgui::icons::Check;
    case fluent_imgui::ToastType::Warning:
        return fluent_imgui::icons::Warning;
    case fluent_imgui::ToastType::Error:
        return fluent_imgui::icons::Xmark;
    case fluent_imgui::ToastType::Info:
    default:
        return fluent_imgui::icons::Info;
    }
}

void ShowToast(DemoState& state, fluent_imgui::ToastType type, std::string title, std::string message)
{
    state.toast_visible = true;
    state.toast_age = 0.0F;
    state.toast_type = type;
    state.toast_title = std::move(title);
    state.toast_message = std::move(message);
}

void TooltipBubble(DemoState& state, const char* id, Rect anchor, const char* text)
{
    const Rect hit = ApplyOffset(anchor);
    const bool hovered = ImGui::IsMouseHoveringRect(hit.Min(), hit.Max());
    const float visible_t = Motion(state, id, 15U, hovered ? 1.0F : 0.0F, EnterSpeed);
    if (visible_t <= 0.02F) {
        return;
    }
    const Rect tip = ApplyOffset(Rect{anchor.x, anchor.y - 42.0F - (1.0F - visible_t) * 5.0F, 220.0F, 34.0F});
    Draw()->AddRectFilled(tip.Min(), tip.Max(), ApplyAlpha(IM_COL32(34, 34, 34, 245), visible_t), 4.0F);
    Draw()->AddRect(tip.Min(), tip.Max(), ApplyAlpha(g.line, visible_t), 4.0F);
    Draw()->AddText(Font(g_fonts.bold), 12.0F, ImVec2(tip.x + 10.0F, tip.y + 10.0F), ApplyAlpha(g.text, visible_t), text);
}

void RenderHome(DemoState& state)
{
    (void)state;
    const float card_w = 248.0F;
    MetricCard(Rect{252.0F, 46.0F, card_w, 60.0F}, fluent_imgui::icons::Gauge, "帧率", "180 FPS");
    MetricCard(Rect{508.0F, 46.0F, card_w, 60.0F}, fluent_imgui::icons::Memory, "内存", "50.6 MB");
    MetricCard(Rect{764.0F, 46.0F, card_w, 60.0F}, fluent_imgui::icons::CircleHalfStroke, "主题", "深色模式");
    MetricCard(Rect{1020.0F, 46.0F, card_w, 60.0F}, fluent_imgui::icons::CodeBranch, "版本", "v1.0.0");

    Panel(Rect{252.0F, 122.0F, 1016.0F, 108.0F}, "");
    BulletLine(264.0F, 143.0F, fluent_imgui::icons::Bolt, "Fluent UI for ImGui");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 173.0F), g.muted, "基于 Dear ImGui 的现代化 WinUI3/Fluent Design 风格 UI 库");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 202.0F), g.text, "提供丰富的 UI 组件，帮助你快速构建美观的桌面应用程序界面。");

    Panel(Rect{252.0F, 246.0F, 333.0F, 162.0F}, "窗口与导航");
    BulletLine(264.0F, 290.0F, fluent_imgui::icons::Window, "自定义标题栏");
    BulletLine(264.0F, 312.0F, fluent_imgui::icons::Bars, "可折叠导航栏");
    BulletLine(264.0F, 334.0F, fluent_imgui::icons::WandMagicSparkles, "页面切换动画");
    BulletLine(264.0F, 356.0F, fluent_imgui::icons::Palette, "多主题色支持");
    BulletLine(264.0F, 378.0F, fluent_imgui::icons::Moon, "亮/暗模式切换");

    Panel(Rect{593.0F, 246.0F, 333.0F, 162.0F}, "表单控件");
    BulletLine(605.0F, 290.0F, fluent_imgui::icons::ToggleOn, "Toggle 开关");
    BulletLine(605.0F, 312.0F, fluent_imgui::icons::Keyboard, "Input 输入框");
    BulletLine(605.0F, 334.0F, fluent_imgui::icons::List, "Combo 下拉框");
    BulletLine(605.0F, 356.0F, fluent_imgui::icons::Sliders, "Slider 滑块");
    BulletLine(605.0F, 378.0F, fluent_imgui::icons::CircleDot, "Radio 单选组");

    Panel(Rect{934.0F, 246.0F, 333.0F, 162.0F}, "其他组件");
    BulletLine(946.0F, 290.0F, fluent_imgui::icons::Spinner, "Progress 进度条");
    BulletLine(946.0F, 312.0F, fluent_imgui::icons::Bell, "Toast 消息弹窗");
    BulletLine(946.0F, 334.0F, fluent_imgui::icons::Info, "InfoBar 信息栏");
    BulletLine(946.0F, 356.0F, fluent_imgui::icons::Comment, "Tooltip 工具提示");
    BulletLine(946.0F, 378.0F, fluent_imgui::icons::Window, "Dialog 对话框");
}

void RenderForms(DemoState& state)
{
    Panel(Rect{252.0F, 46.0F, 1016.0F, 147.0F}, "独立控件示例");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 91.0F), g.text, "不使用 begin_form_item，直接使用控件");
    ToggleControl(state, "standalone_toggle", Rect{264.0F, 117.0F, 40.0F, 22.0F}, state.notifications);
    Field(Rect{312.0F, 114.0F, 160.0F, 28.0F}, "Hello");
    Field(Rect{480.0F, 114.0F, 110.0F, 28.0F}, FormatInt(state.standalone_int).c_str());
    state.standalone_int = std::clamp(state.standalone_int + StepButtons(state, "standalone_int_step", Rect{593.0F, 114.0F, 46.0F, 28.0F}), 0, 999);
    Field(Rect{648.0F, 114.0F, 108.0F, 28.0F}, FormatFloat(state.standalone_float, "%.2f").c_str());
    state.standalone_float = std::clamp(state.standalone_float + static_cast<float>(StepButtons(state, "standalone_float_step", Rect{760.0F, 114.0F, 46.0F, 28.0F})) * 0.1F, 0.0F, 10.0F);
    const std::array<const char*, 3> standalone_items = {"选项A", "选项B", "选项C"};
    ComboControl(state, "standalone_combo", Rect{264.0F, 148.0F, 160.0F, 28.0F}, standalone_items, state.standalone_combo);
    SliderTrack(state, "standalone_slider_a", Rect{442.0F, 151.0F, 88.0F, 22.0F}, 0.5F);
    StepButtons(state, "standalone_slider_a_step", Rect{545.0F, 148.0F, 46.0F, 28.0F});
    SliderTrack(state, "standalone_slider_b", Rect{610.0F, 151.0F, 88.0F, 22.0F}, 0.5F);
    StepButtons(state, "standalone_slider_b_step", Rect{713.0F, 148.0F, 46.0F, 28.0F});
    DemoButton(state, "small_size", Rect{768.0F, 148.0F, 50.0F, 28.0F}, "小", g.accent);
    DemoButton(state, "medium_size", Rect{818.0F, 148.0F, 50.0F, 28.0F}, "中", g.field);
    DemoButton(state, "large_size", Rect{868.0F, 148.0F, 50.0F, 28.0F}, "大", g.field);

    Panel(Rect{252.0F, 210.0F, 504.0F, 182.0F}, "开关控件 (Toggle)");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 257.0F), g.text, "启用通知");
    ToggleControl(state, "notify", Rect{705.0F, 254.0F, 39.0F, 21.0F}, state.notifications);
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 292.0F), g.text, "自动保存");
    ToggleControl(state, "autosave", Rect{705.0F, 288.0F, 39.0F, 21.0F}, state.autosave);
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 328.0F), g.text, "深色模式");
    ToggleControl(state, "dark", Rect{705.0F, 322.0F, 39.0F, 21.0F}, state.dark_mode);
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 363.0F), g.text, "Toggle 带有平滑动画效果");

    Panel(Rect{764.0F, 210.0F, 504.0F, 153.0F}, "下拉框 (Combo)");
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 258.0F), g.text, "语言");
    const std::array<const char*, 3> language_items = {"简体中文", "English", "日本語"};
    ComboControl(state, "lang", Rect{1096.0F, 250.0F, 160.0F, 28.0F}, language_items, state.combo_language);
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 293.0F), g.text, "主题");
    const std::array<const char*, 3> theme_items = {"深色", "浅色", "跟随系统"};
    ComboControl(state, "theme", Rect{1096.0F, 284.0F, 160.0F, 28.0F}, theme_items, state.combo_theme);
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 328.0F), g.text, "字号");
    const std::array<const char*, 3> font_items = {"14px", "15px", "16px"};
    ComboControl(state, "font_size", Rect{1096.0F, 318.0F, 160.0F, 28.0F}, font_items, state.combo_font_size);

    Panel(Rect{252.0F, 404.0F, 504.0F, 119.0F}, "文本输入框 (Input Text)");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 452.0F), g.text, "用户名");
    InputField(state, "username", Rect{584.0F, 444.0F, 160.0F, 28.0F}, state.username);
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 487.0F), g.text, "邮箱");
    InputField(state, "email", Rect{584.0F, 478.0F, 160.0F, 28.0F}, state.email);

    Panel(Rect{764.0F, 375.0F, 504.0F, 148.0F}, "滑块 (带+/-按钮)");
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 424.0F), g.text, "音量 (0-1)");
    Text(g_fonts.bold, 13.0F, ImVec2(1160.0F, 407.0F), g.text, FormatFloat(state.volume, "%.1f").c_str());
    SliderControl(state, "volume", Rect{1106.0F, 421.0F, 88.0F, 20.0F}, state.volume);
    state.volume = std::clamp(state.volume + static_cast<float>(StepButtons(state, "volume_step", Rect{1208.0F, 416.0F, 46.0F, 28.0F})) * 0.05F, 0.0F, 1.0F);
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 459.0F), g.text, "质量 (0-100)");
    Text(g_fonts.bold, 13.0F, ImVec2(1165.0F, 442.0F), g.text, FormatInt(state.quality).c_str());
    SliderTrack(state, "quality_slider", Rect{1106.0F, 456.0F, 88.0F, 20.0F}, static_cast<float>(state.quality) / 100.0F);
    state.quality = std::clamp(state.quality + StepButtons(state, "quality_step", Rect{1208.0F, 451.0F, 46.0F, 28.0F}), 0, 100);
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 494.0F), g.text, "step 参数控制每次增减量");

    Panel(Rect{252.0F, 536.0F, 504.0F, 148.0F}, "数值输入 (带+/-按钮)");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 586.0F), g.text, "年龄 (0-120)");
    Field(Rect{584.0F, 576.0F, 108.0F, 28.0F}, FormatInt(state.age).c_str());
    state.age = std::clamp(state.age + StepButtons(state, "age_step", Rect{697.0F, 576.0F, 46.0F, 28.0F}), 0, 120);
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 621.0F), g.text, "价格 (0-9999)");
    Field(Rect{584.0F, 610.0F, 108.0F, 28.0F}, FormatFloat(state.price, "%.2f").c_str());
    state.price = std::clamp(state.price + static_cast<float>(StepButtons(state, "price_step", Rect{697.0F, 610.0F, 46.0F, 28.0F})) * 1.0F, 0.0F, 9999.0F);
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 656.0F), g.text, "点击 +/- 按钮调整数值");

    Panel(Rect{764.0F, 536.0F, 504.0F, 148.0F}, "滑块 (无按钮)");
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 585.0F), g.text, "亮度");
    Text(g_fonts.bold, 13.0F, ImVec2(1165.0F, 568.0F), g.text, FormatFloat(state.brightness, "%.1f").c_str());
    SliderControl(state, "brightness", Rect{1106.0F, 582.0F, 139.0F, 20.0F}, state.brightness);
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 621.0F), g.text, "等级");
    Text(g_fonts.bold, 13.0F, ImVec2(1168.0F, 604.0F), g.text, "5");
    SliderTrack(state, "level_slider", Rect{1106.0F, 618.0F, 139.0F, 20.0F}, 0.5F);
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 656.0F), g.text, "show_buttons = false 隐藏按钮");
}

void RenderButtons(DemoState& state)
{
    Panel(Rect{252.0F, 46.0F, 504.0F, 155.0F}, "默认按钮");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 91.0F), g.text, "使用主题 accent 颜色");
    DemoButton(state, "default", Rect{264.0F, 114.0F, 50.0F, 32.0F}, "默认", g.accent);
    DemoButton(state, "save", Rect{322.0F, 114.0F, 100.0F, 32.0F}, "保存", g.accent, fluent_imgui::icons::Save);
    DemoButton(state, "download", Rect{430.0F, 114.0F, 100.0F, 32.0F}, "下载", g.accent, fluent_imgui::icons::Download);

    Panel(Rect{764.0F, 46.0F, 504.0F, 155.0F}, "图标按钮");
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 91.0F), g.text, "带图标的按钮");
    const std::array<std::pair<const char*, const char*>, 6> icon_buttons = {{
        {fluent_imgui::icons::Home, "主页"},
        {fluent_imgui::icons::Gear, "设置"},
        {fluent_imgui::icons::User, "用户"},
        {fluent_imgui::icons::Folder, "文件夹"},
        {fluent_imgui::icons::Search, "搜索"},
        {fluent_imgui::icons::Bell, "通知"},
    }};
    for (int row = 0; row < 2; ++row) {
        for (int col = 0; col < 3; ++col) {
            const int idx = row * 3 + col;
            DemoButton(state, ("icon" + std::to_string(idx)).c_str(), Rect{776.0F + col * 108.0F, 114.0F + row * 38.0F, 100.0F, 32.0F}, icon_buttons[idx].second, g.accent, icon_buttons[idx].first);
        }
    }

    Panel(Rect{252.0F, 213.0F, 504.0F, 94.0F}, "彩色按钮");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 247.0F), g.text, "传入 color 参数自定义颜色");
    DemoButton(state, "green", Rect{264.0F, 267.0F, 100.0F, 32.0F}, "确认", g.green, fluent_imgui::icons::Check);
    DemoButton(state, "warn", Rect{372.0F, 267.0F, 100.0F, 32.0F}, "警告", g.warning, fluent_imgui::icons::Warning);
    DemoButton(state, "danger", Rect{480.0F, 267.0F, 100.0F, 32.0F}, "删除", g.red, fluent_imgui::icons::Trash);

    Panel(Rect{252.0F, 319.0F, 504.0F, 120.0F}, "调色板按钮");
    const std::array<std::pair<const char*, ImU32>, 8> colors = {{
        {"红色", IM_COL32(232, 17, 35, 255)}, {"橙色", g.accent}, {"黄色", g.yellow}, {"绿色", g.green},
        {"青色", g.teal}, {"蓝色", g.blue}, {"紫色", g.purple}, {"粉色", g.pink},
    }};
    for (int i = 0; i < 8; ++i) {
        const int row = i / 4;
        const int col = i % 4;
        DemoButton(state, ("palette_btn" + std::to_string(i)).c_str(), Rect{264.0F + col * 88.0F, 345.0F + row * 34.0F, 80.0F, 29.0F}, colors[i].first, colors[i].second);
    }

    Panel(Rect{764.0F, 213.0F, 504.0F, 100.0F}, "不同尺寸");
    DemoButton(state, "small_button", Rect{776.0F, 254.0F, 80.0F, 28.0F}, "小按钮", g.accent);
    DemoButton(state, "medium_button", Rect{864.0F, 254.0F, 100.0F, 32.0F}, "中按钮", g.accent);
    DemoButton(state, "large_button", Rect{972.0F, 254.0F, 120.0F, 40.0F}, "大按钮", g.accent);

    Panel(Rect{764.0F, 324.0F, 504.0F, 176.0F}, "按钮布局");
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 369.0F), g.text, "使用 get_col_width() 计算按钮宽度");
    if (DemoButton(state, "send", Rect{776.0F, 392.0F, 480.0F, 28.0F}, "发送消息", g.accent, fluent_imgui::icons::PaperPlane)) {
        ShowToast(state, fluent_imgui::ToastType::Success, "消息已发送", "按钮布局触发的 Toast 动画。");
    }
    DemoButton(state, "confirm_wide", Rect{776.0F, 426.0F, 236.0F, 28.0F}, "确认", g.purple, fluent_imgui::icons::Check);
    DemoButton(state, "cancel_wide", Rect{1020.0F, 426.0F, 236.0F, 28.0F}, "取消", g.accent, fluent_imgui::icons::Xmark);
    DemoButton(state, "save_small", Rect{776.0F, 460.0F, 156.0F, 28.0F}, "保存", g.green, fluent_imgui::icons::Save);
    DemoButton(state, "edit_small", Rect{940.0F, 460.0F, 156.0F, 28.0F}, "编辑", g.blue, fluent_imgui::icons::Edit);
    DemoButton(state, "delete_small", Rect{1103.0F, 460.0F, 153.0F, 28.0F}, "删除", g.red, fluent_imgui::icons::Trash);

    Panel(Rect{252.0F, 451.0F, 504.0F, 149.0F}, "消息弹窗 (Toast)");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 496.0F), g.text, "点击按钮显示不同类型的消息");
    if (DemoButton(state, "toast_info", Rect{264.0F, 506.0F, 100.0F, 32.0F}, "信息", g.accent, fluent_imgui::icons::Info)) {
        ShowToast(state, fluent_imgui::ToastType::Info, "信息提示", "这是一条普通消息。");
    }
    if (DemoButton(state, "toast_success", Rect{372.0F, 506.0F, 100.0F, 32.0F}, "成功", g.green, fluent_imgui::icons::Check)) {
        ShowToast(state, fluent_imgui::ToastType::Success, "操作成功完成！", "Toast 消息弹窗示例。");
    }
    if (DemoButton(state, "toast_warn", Rect{480.0F, 506.0F, 100.0F, 32.0F}, "警告", g.warning, fluent_imgui::icons::Warning)) {
        ShowToast(state, fluent_imgui::ToastType::Warning, "请注意", "当前操作需要确认输入内容。");
    }
    if (DemoButton(state, "toast_error", Rect{588.0F, 506.0F, 100.0F, 32.0F}, "错误", g.red, fluent_imgui::icons::Xmark)) {
        ShowToast(state, fluent_imgui::ToastType::Error, "操作失败", "请稍后重试。");
    }
    if (DemoButton(state, "toast_long", Rect{264.0F, 552.0F, 100.0F, 32.0F}, "长文本", g.accent, fluent_imgui::icons::Bars)) {
        ShowToast(state, fluent_imgui::ToastType::Info, "这是一条较长的消息", "用于检查 Toast 的淡入、停留和退出动画。");
    }
}

void RenderLayout()
{
    Panel(Rect{252.0F, 46.0F, 1016.0F, 95.0F}, "单列布局 (1 Column)");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 95.0F), g.text, "这是一个占据整行宽度的面板");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 119.0F), g.text, "使用 begin_columns(1) 创建");

    Panel(Rect{252.0F, 157.0F, 504.0F, 97.0F}, "两列布局 - 左");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 206.0F), g.text, "左侧面板");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 230.0F), g.text, "50% 宽度");
    Panel(Rect{764.0F, 157.0F, 504.0F, 97.0F}, "两列布局 - 右");
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 206.0F), g.text, "右侧面板");
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 230.0F), g.text, "50% 宽度");

    Panel(Rect{252.0F, 270.0F, 333.0F, 74.0F}, "三列 - 1");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 318.0F), g.text, "第一列");
    Panel(Rect{593.0F, 270.0F, 333.0F, 74.0F}, "三列 - 2");
    Text(g_fonts.bold, 13.0F, ImVec2(605.0F, 318.0F), g.text, "第二列");
    Panel(Rect{934.0F, 270.0F, 333.0F, 74.0F}, "三列 - 3");
    Text(g_fonts.bold, 13.0F, ImVec2(946.0F, 318.0F), g.text, "第三列");

    Panel(Rect{252.0F, 360.0F, 504.0F, 161.0F}, "自动高度面板");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 408.0F), g.text, "面板高度根据内容自动调整");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 432.0F), g.text, "第二行");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 454.0F), g.text, "第三行");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 476.0F), g.text, "第四行");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 498.0F), g.text, "第五行");
    Panel(Rect{764.0F, 360.0F, 504.0F, 74.0F}, "较短内容");
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 408.0F), g.text, "只有一行内容");
    Panel(Rect{764.0F, 446.0F, 504.0F, 74.0F}, "无标题面板");
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 494.0F), g.text, "title 参数传 nullptr");

    Panel(Rect{252.0F, 536.0F, 504.0F, 153.0F}, "固定高度 150px");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 584.0F), g.text, "使用 begin_panel(title, height)");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 608.0F), g.text, "指定固定高度");
    Panel(Rect{764.0F, 536.0F, 504.0F, 153.0F}, "固定高度 150px");
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 584.0F), g.text, "两个面板高度一致");
}

void SettingRow(DemoState& state, const char* id, Rect r, const char* icon, const char* title, const char* subtitle, const char* value = nullptr)
{
    const Interaction interaction = Interact(state, id, r);
    const Rect draw_r = ApplyOffset(r);
    Draw()->AddRectFilled(draw_r.Min(), draw_r.Max(), ApplyAlpha(MixColor(g.card, g.card_hover, interaction.hover * 0.18F)), 5.0F);
    CircleIcon(ImVec2(r.x + 31.0F, r.y + 30.0F), 16.0F, icon, g.accent);
    Text(g_fonts.bold, 13.0F, ImVec2(r.x + 59.0F, r.y + 16.0F), MixColor(g.text, g.white, interaction.hover * 0.06F), title);
    if (subtitle != nullptr) {
        Text(g_fonts.bold, 12.0F, ImVec2(r.x + 59.0F, r.y + 36.0F), g.disabled, subtitle);
    }
    if (value != nullptr) {
        Field(Rect{r.x + r.w - 176.0F, r.y + 18.0F, 160.0F, 28.0F}, value);
    }
}

void RenderCards(DemoState& state)
{
    (void)state;
    Panel(Rect{252.0F, 46.0F, 1016.0F, 74.0F}, "设置卡片 - Builder API");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 95.0F), g.text, "使用 Builder API 构建设置卡片，支持任意表单单控件");

    SettingRow(state, "row_wifi", Rect{252.0F, 132.0F, 1016.0F, 60.0F}, fluent_imgui::icons::Wifi, "Wi-Fi", "已连接到 MyNetwork");
    ToggleControl(state, "wifi", Rect{1212.0F, 156.0F, 40.0F, 21.0F}, state.notifications);
    SettingRow(state, "row_bluetooth", Rect{252.0F, 204.0F, 1016.0F, 60.0F}, fluent_imgui::icons::Signal, "蓝牙", "已关闭");
    ToggleControl(state, "bluetooth", Rect{1212.0F, 228.0F, 40.0F, 21.0F}, state.autosave);
    SettingRow(state, "row_plane", Rect{252.0F, 276.0F, 1016.0F, 60.0F}, fluent_imgui::icons::Plane, "飞行模式", nullptr);
    ToggleControl(state, "plane", Rect{1212.0F, 300.0F, 40.0F, 21.0F}, state.autosave);
    SettingRow(state, "row_display", Rect{252.0F, 348.0F, 1016.0F, 60.0F}, fluent_imgui::icons::Display, "显示模式", "多显示器设置", "自动");
    SettingRow(state, "row_brightness", Rect{252.0F, 420.0F, 1016.0F, 60.0F}, fluent_imgui::icons::Gear, "亮度", "调整屏幕亮度");
    Text(g_fonts.bold, 13.0F, ImVec2(1162.0F, 434.0F), g.text, "75");
    SliderTrack(state, "card_brightness", Rect{1104.0F, 447.0F, 88.0F, 20.0F}, 0.75F);
    StepButtons(state, "card_brightness_step", Rect{1208.0F, 440.0F, 46.0F, 28.0F});
    SettingRow(state, "row_cache", Rect{252.0F, 492.0F, 1016.0F, 60.0F}, fluent_imgui::icons::Trash, "清除缓存", "释放 256 MB 存储空间");
    DemoButton(state, "clear_cache", Rect{1201.0F, 512.0F, 52.0F, 28.0F}, "清除", g.accent);
    SettingRow(state, "row_about", Rect{252.0F, 564.0F, 1016.0F, 60.0F}, fluent_imgui::icons::Info, "关于", "版本 1.0.0");
    Text(g_fonts.bold, 28.0F, ImVec2(1238.0F, 580.0F), g.text, "›");
}

void RenderTabs(DemoState& state)
{
    Panel(Rect{252.0F, 46.0F, 1016.0F, 122.0F}, "基础标签页 (fill_width = true, 默认)");
    const std::array<const char*, 3> tabs = {"首页", "消息", "设置"};
    for (int i = 0; i < 3; ++i) {
        Rect r{264.0F + i * 338.0F, 96.0F, 332.0F, 26.0F};
        const std::string id = "tab_top" + std::to_string(i);
        const Interaction interaction = Interact(state, id.c_str(), r);
        if (interaction.clicked) {
            state.active_tab = i;
        }
        const float selected_t = Motion(state, id.c_str(), 14U, state.active_tab == i ? 1.0F : 0.0F, SelectedSpeed);
        Text(g_fonts.bold, 13.0F, ImVec2(r.x + r.w * 0.5F - TextWidth(g_fonts.bold, 13.0F, tabs[i]) * 0.5F, r.y), MixColor(g.disabled, g.text, (std::max)(selected_t, interaction.hover * 0.45F)), tabs[i]);
        if (selected_t > 0.01F) {
            const Rect draw_r = ApplyOffset(r);
            const float line_w = r.w * selected_t;
            Draw()->AddRectFilled(ImVec2(draw_r.x + (r.w - line_w) * 0.5F, draw_r.y + 24.0F), ImVec2(draw_r.x + (r.w + line_w) * 0.5F, draw_r.y + 27.0F), ApplyAlpha(g.accent), 1.0F);
        }
    }
    const std::array<const char*, 3> active_text = {"这是首页内容", "这是消息内容", "这是设置内容"};
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 141.0F), g.text, active_text[static_cast<std::size_t>(state.active_tab)]);

    Panel(Rect{252.0F, 211.0F, 1016.0F, 90.0F}, "自适应宽度 (fill_width = false)");
    const std::array<const char*, 5> mail = {"全部", "未读", "已读", "草稿", "已发送"};
    float x = 264.0F;
    for (int i = 0; i < 5; ++i) {
        const float w = TextWidth(g_fonts.bold, 13.0F, mail[i]) + 40.0F;
        Rect r{x, 236.0F, w, 26.0F};
        const std::string id = "mail_tab" + std::to_string(i);
        const Interaction interaction = Interact(state, id.c_str(), r);
        if (interaction.clicked) {
            state.mail_tab = i;
        }
        const float selected_t = Motion(state, id.c_str(), 14U, state.mail_tab == i ? 1.0F : 0.0F, SelectedSpeed);
        Text(g_fonts.bold, 13.0F, ImVec2(r.x + 16.0F, r.y), MixColor(g.disabled, g.text, (std::max)(selected_t, interaction.hover * 0.45F)), mail[i]);
        if (selected_t > 0.01F) {
            const Rect draw_r = ApplyOffset(r);
            Draw()->AddRectFilled(ImVec2(draw_r.x, draw_r.y + 24.0F), ImVec2(draw_r.x + r.w * selected_t, draw_r.y + 27.0F), ApplyAlpha(g.accent), 1.0F);
        }
        x += w + 16.0F;
    }
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 276.0F), g.text, (std::string("当前选中： ") + mail[static_cast<std::size_t>(state.mail_tab)]).c_str());

    Panel(Rect{252.0F, 318.0F, 504.0F, 178.0F}, "标签页 + 内容切换");
    const std::array<const char*, 3> profile = {"个人信息", "账户安全", "通知设置"};
    for (int i = 0; i < 3; ++i) {
        Rect r{264.0F + i * 160.0F, 358.0F, 160.0F, 36.0F};
        const std::string id = "profile_tab" + std::to_string(i);
        const Interaction interaction = Interact(state, id.c_str(), r);
        if (interaction.clicked) {
            state.profile_tab = i;
        }
        const float selected_t = Motion(state, id.c_str(), 14U, state.profile_tab == i ? 1.0F : 0.0F, SelectedSpeed);
        const Rect draw_r = ApplyOffset(r);
        Draw()->AddRectFilled(draw_r.Min(), draw_r.Max(), ApplyAlpha(MixColor(i == 2 ? g.field : g.card, g.card_hover, interaction.hover * 0.18F)), 4.0F);
        Text(g_fonts.bold, 13.0F, ImVec2(r.x + 57.0F, r.y + 13.0F), MixColor(g.disabled, g.text, (std::max)(selected_t, interaction.hover * 0.35F)), profile[i]);
        if (selected_t > 0.01F) {
            Draw()->AddRectFilled(ImVec2(draw_r.x, draw_r.y + 34.0F), ImVec2(draw_r.x + draw_r.w * selected_t, draw_r.y + 37.0F), ApplyAlpha(g.accent), 1.0F);
        }
    }
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 430.0F), g.text, "用户名");
    Field(Rect{584.0F, 418.0F, 160.0F, 28.0F}, "用户名");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 463.0F), g.text, "邮箱");
    Field(Rect{584.0F, 452.0F, 160.0F, 28.0F}, "user@example.com");

    Panel(Rect{252.0F, 510.0F, 504.0F, 122.0F}, "自适应宽度标签页");
    const std::array<const char*, 4> periods = {"日", "周", "月", "年"};
    for (int i = 0; i < 4; ++i) {
        Text(g_fonts.bold, 13.0F, ImVec2(282.0F + i * 48.0F, 566.0F), i == 1 ? g.text : g.disabled, periods[i]);
    }
    Draw()->AddRectFilled(ApplyOffset(ImVec2(312.0F, 584.0F)), ApplyOffset(ImVec2(356.0F, 587.0F)), ApplyAlpha(g.accent), 1.0F);
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 604.0F), g.text, "fill_width = false 时根据文字宽度自适应");
}

void RenderOther(DemoState& state)
{
    Panel(Rect{252.0F, 46.0F, 504.0F, 265.0F}, "进度条");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 94.0F), g.text, "基本进度条");
    SliderTrack(state, "basic_progress", Rect{264.0F, 108.0F, 480.0F, 16.0F}, 0.65F, g.accent, true);
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 139.0F), g.text, "进度值");
    Text(g_fonts.bold, 13.0F, ImVec2(641.0F, 123.0F), g.text, "0.6");
    SliderControl(state, "other_progress", Rect{594.0F, 136.0F, 88.0F, 20.0F}, state.progress);
    state.progress = std::clamp(state.progress + static_cast<float>(StepButtons(state, "other_progress_step", Rect{697.0F, 131.0F, 46.0F, 28.0F})) * 0.05F, 0.0F, 1.0F);
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 177.0F), g.text, "不同颜色");
    SliderTrack(state, "green_progress", Rect{264.0F, 199.0F, 384.0F, 10.0F}, 0.80F, g.green, true);
    SliderTrack(state, "warning_progress", Rect{264.0F, 211.0F, 384.0F, 10.0F}, 0.50F, g.warning, true);
    SliderTrack(state, "red_progress", Rect{264.0F, 223.0F, 384.0F, 10.0F}, 0.30F, g.red, true);
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 247.0F), g.text, "不同高度");
    SliderTrack(state, "height_progress_a", Rect{264.0F, 269.0F, 480.0F, 10.0F}, 0.70F, g.accent, true);
    SliderTrack(state, "height_progress_b", Rect{264.0F, 283.0F, 480.0F, 14.0F}, 0.70F, g.accent, true);

    Panel(Rect{764.0F, 46.0F, 504.0F, 368.0F}, "信息栏");
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 94.0F), g.text, "内嵌在页面中的消息提示");
    InfoBar(state, "info_static", Rect{776.0F, 114.0F, 480.0F, 40.0F}, fluent_imgui::icons::Info, "这是一条信息提示,没有关闭", g.blue);
    InfoBar(state, "info_success", Rect{776.0F, 162.0F, 480.0F, 40.0F}, fluent_imgui::icons::Check, "操作成功完成！", g.green, &state.info_success_open);
    InfoBar(state, "info_warning", Rect{776.0F, 210.0F, 480.0F, 40.0F}, fluent_imgui::icons::Warning, "请注意检查输入内容", g.warning, &state.info_warning_open);
    InfoBar(state, "info_error", Rect{776.0F, 258.0F, 480.0F, 40.0F}, fluent_imgui::icons::Xmark, "操作失败，请重试", g.red, &state.info_error_open);
    InfoBar(state, "info_long", Rect{776.0F, 306.0F, 480.0F, 69.0F}, fluent_imgui::icons::Info, "这是一条很长的信息提示，用于演示自动换行功能。", g.blue, &state.info_long_open);
    if (DemoButton(state, "reset_infobar", Rect{776.0F, 388.0F, 102.0F, 28.0F}, "重置信息栏", g.accent)) {
        state.info_success_open = true;
        state.info_warning_open = true;
        state.info_error_open = true;
        state.info_long_open = true;
    }

    Panel(Rect{252.0F, 323.0F, 504.0F, 104.0F}, "加载中");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 371.0F), g.text, "不确定进度 (动画)");
    SliderTrack(state, "indeterminate_a", Rect{264.0F, 389.0F, 480.0F, 8.0F}, 0.10F + 0.16F * static_cast<float>(std::fmod(ImGui::GetTime() * 0.45, 1.0)), g.accent, true);
    SliderTrack(state, "indeterminate_b", Rect{264.0F, 407.0F, 480.0F, 6.0F}, 0.05F + 0.10F * static_cast<float>(std::fmod(ImGui::GetTime() * 0.65, 1.0)), g.purple, true);

    Panel(Rect{252.0F, 439.0F, 504.0F, 279.0F}, "文本");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 487.0F), g.text, "普通文本");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 512.0F), g.text, "自动换行示例：这是一段很长的文本，当文本超过容器宽度时会自动换行显示，不会超出边界。");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 555.0F), g.text, "Fluent UI 的文本组件支持中英文混排和自动换行功能。");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 585.0F), g.text, "彩色文本：");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 610.0F), g.green, "成功提示文本");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 632.0F), g.warning, "警告提示文本");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 654.0F), g.red, "错误提示文本");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 676.0F), g.blue, "信息提示文本");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 698.0F), g.purple, "紫色文本");

    Panel(Rect{764.0F, 446.0F, 504.0F, 142.0F}, "工具提示");
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 494.0F), g.text, "鼠标悬停在元素上显示提示");
    DemoButton(state, "tooltip_a", Rect{776.0F, 516.0F, 100.0F, 28.0F}, "悬停查看提示", g.accent);
    TooltipBubble(state, "tooltip_a_tip", Rect{776.0F, 516.0F, 100.0F, 28.0F}, "这是一个淡入的工具提示。");
    DemoButton(state, "tooltip_b", Rect{888.0F, 516.0F, 100.0F, 28.0F}, "另一个按钮", g.purple);
    TooltipBubble(state, "tooltip_b_tip", Rect{888.0F, 516.0F, 100.0F, 28.0F}, "按钮 hover 状态保持一致。");
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 565.0F), g.text, "悬停在这段文字上");
    TooltipBubble(state, "tooltip_text_tip", Rect{776.0F, 562.0F, 150.0F, 24.0F}, "文本区域也支持同样的提示层。");
}

void ColorDot(float x, float y, ImU32 color, const char* label)
{
    Draw()->AddCircleFilled(ApplyOffset(ImVec2(x, y + 8.0F)), 8.0F, ApplyAlpha(color), 20);
    Text(g_fonts.bold, 13.0F, ImVec2(x + 22.0F, y), color, label);
}

void RenderColors(DemoState& state)
{
    (void)state;
    Panel(Rect{252.0F, 46.0F, 504.0F, 113.0F}, "颜色选择器");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 96.0F), g.text, "主题色");
    Draw()->AddRectFilled(ApplyOffset(ImVec2(718.0F, 87.0F)), ApplyOffset(ImVec2(741.0F, 110.0F)), ApplyAlpha(g.purple), 4.0F);
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 130.0F), g.text, "强调色");
    Draw()->AddRectFilled(ApplyOffset(ImVec2(718.0F, 120.0F)), ApplyOffset(ImVec2(741.0F, 143.0F)), ApplyAlpha(g.blue), 4.0F);

    Panel(Rect{764.0F, 46.0F, 504.0F, 118.0F}, "Accent Colors (当前主题)");
    ColorDot(784.0F, 89.0F, g.accent, "accent");
    ColorDot(784.0F, 112.0F, IM_COL32(255, 149, 79, 255), "accent_light");
    ColorDot(784.0F, 135.0F, IM_COL32(218, 88, 0, 255), "accent_dark");

    Panel(Rect{252.0F, 181.0F, 504.0F, 116.0F}, "Text Colors (当前主题)");
    ColorDot(272.0F, 224.0F, g.text, "text_primary");
    ColorDot(272.0F, 247.0F, g.muted, "text_secondary");
    ColorDot(272.0F, 270.0F, g.disabled, "text_disabled");

    Panel(Rect{764.0F, 181.0F, 504.0F, 116.0F}, "System Colors");
    ColorDot(784.0F, 224.0F, g.green, "success");
    ColorDot(784.0F, 247.0F, g.warning, "warning");
    ColorDot(784.0F, 270.0F, g.red, "error");

    Panel(Rect{252.0F, 314.0F, 1016.0F, 96.0F}, "Palette");
    ColorDot(272.0F, 356.0F, IM_COL32(232, 17, 35, 255), "red");
    ColorDot(354.0F, 356.0F, g.accent, "orange");
    ColorDot(458.0F, 356.0F, g.yellow, "yellow");
    ColorDot(560.0F, 356.0F, g.green, "green");
    ColorDot(656.0F, 356.0F, g.teal, "teal");
    ColorDot(272.0F, 379.0F, g.blue, "blue");
    ColorDot(360.0F, 379.0F, g.purple, "purple");
    ColorDot(462.0F, 379.0F, g.pink, "pink");
}

void RenderWindowPage(DemoState& state)
{
    Panel(Rect{252.0F, 46.0F, 1016.0F, 120.0F}, "窗口");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 96.0F), g.text, "自定义标题栏、窗口按钮、拖拽区域、固定 1280x720 客户端尺寸。");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 122.0F), g.muted, "此页为一致风格补齐页，当前没有对应参考截图。");
    if (DemoButton(state, "open_dialog", Rect{264.0F, 188.0F, 128.0F, 32.0F}, "打开对话框", g.accent, fluent_imgui::icons::Window)) {
        state.dialog_open = true;
    }
}

void RenderIconsPage()
{
    Panel(Rect{252.0F, 46.0F, 1016.0F, 220.0F}, "图标");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 96.0F), g.text, "Font Awesome Solid 图标已合并到 ImGui 字体图集。");
    const std::array<const char*, 18> icons = {
        fluent_imgui::icons::Home, fluent_imgui::icons::ToggleOn, fluent_imgui::icons::Square,
        fluent_imgui::icons::Columns, fluent_imgui::icons::Sliders, fluent_imgui::icons::Folder,
        fluent_imgui::icons::Window, fluent_imgui::icons::Palette, fluent_imgui::icons::Gear,
        fluent_imgui::icons::User, fluent_imgui::icons::Search, fluent_imgui::icons::Bell,
        fluent_imgui::icons::Check, fluent_imgui::icons::Xmark, fluent_imgui::icons::Trash,
        fluent_imgui::icons::Download, fluent_imgui::icons::Save, fluent_imgui::icons::Info,
    };
    for (int i = 0; i < static_cast<int>(icons.size()); ++i) {
        const float x = 272.0F + (i % 9) * 80.0F;
        const float y = 145.0F + (i / 9) * 48.0F;
        CircleIcon(ImVec2(x, y), 17.0F, icons[i], g.white);
    }
}

void RenderSettings(DemoState& state)
{
    Panel(Rect{252.0F, 46.0F, 1016.0F, 170.0F}, "设置");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 96.0F), g.text, "设置会保存到本地 JSON 文件。");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 126.0F), g.muted, fluent_imgui::DefaultDemoSettingsPath().string().c_str());
    if (DemoButton(state, "settings_save", Rect{264.0F, 160.0F, 100.0F, 32.0F}, "保存设置", g.accent, fluent_imgui::icons::Save)) {
        state.settings.SetInt("page", state.page);
        state.settings.Save(fluent_imgui::DefaultDemoSettingsPath());
        ShowToast(state, fluent_imgui::ToastType::Success, "设置已保存", "JSON 配置已写入本地目录。");
    }
}

void RenderToast(DemoState& state)
{
    if (!state.toast_visible) {
        return;
    }
    state.toast_age += ImGui::GetIO().DeltaTime;
    constexpr float duration = 3.0F;
    if (state.toast_age > duration + 0.18F) {
        state.toast_visible = false;
        return;
    }
    const float in_t = std::clamp(state.toast_age / 0.18F, 0.0F, 1.0F);
    const float out_t = std::clamp((duration + 0.18F - state.toast_age) / 0.18F, 0.0F, 1.0F);
    const float visible_t = (std::min)(in_t, out_t);
    Rect r{900.0F + (1.0F - in_t) * 24.0F, 620.0F, 348.0F, 56.0F};
    const ImU32 color = ToastColor(state.toast_type);
    Draw()->AddRectFilled(r.Min(), r.Max(), ApplyAlpha(IM_COL32(54, 54, 54, 245), visible_t), 5.0F);
    Draw()->AddRectFilled(r.Min(), ImVec2(r.x + 4.0F, r.y + r.h), ApplyAlpha(color, visible_t), 3.0F);
    Text(g_fonts.icon, 15.0F, ImVec2(r.x + 15.0F, r.y + 20.0F), color, ToastIcon(state.toast_type));
    Text(g_fonts.bold, 13.0F, ImVec2(r.x + 42.0F, r.y + 12.0F), g.text, state.toast_title.c_str());
    Text(g_fonts.bold, 12.0F, ImVec2(r.x + 42.0F, r.y + 32.0F), g.muted, state.toast_message.c_str());
    const Interaction close = Interact(state, "toast_close", Rect{r.x + r.w - 32.0F, r.y + 12.0F, 24.0F, 24.0F});
    if (close.clicked) {
        state.toast_age = duration;
    }
    Text(g_fonts.bold, 13.0F, ImVec2(r.x + r.w - 24.0F, r.y + 19.0F + close.press), MixColor(g.muted, g.text, close.hover), "X");
}

void RenderDialog(DemoState& state)
{
    const float visible_t = Motion(state, "demo_dialog", 16U, state.dialog_open ? 1.0F : 0.0F, EnterSpeed);
    if (visible_t <= 0.01F) {
        return;
    }
    Draw()->AddRectFilled(ImVec2(0.0F, 0.0F), ImVec2(WindowWidth, WindowHeight), IM_COL32(0, 0, 0, static_cast<int>(120.0F * visible_t)));
    const Rect r{448.0F, 240.0F + (1.0F - visible_t) * 10.0F, 384.0F, 196.0F};
    Draw()->AddRectFilled(r.Min(), r.Max(), ApplyAlpha(IM_COL32(58, 58, 58, 250), visible_t), 6.0F);
    Draw()->AddRect(r.Min(), r.Max(), ApplyAlpha(g.line, visible_t), 6.0F);
    Text(g_fonts.bold, 16.0F, ImVec2(r.x + 20.0F, r.y + 18.0F), g.text, "确认操作");
    Text(g_fonts.bold, 13.0F, ImVec2(r.x + 20.0F, r.y + 58.0F), g.muted, "这是一个带淡入和轻微位移的 Fluent 对话框。");
    Text(g_fonts.bold, 13.0F, ImVec2(r.x + 20.0F, r.y + 84.0F), g.text, "点击确认或取消会平滑关闭。");
    if (DemoButton(state, "dialog_ok", Rect{r.x + 176.0F, r.y + 144.0F, 88.0F, 32.0F}, "确认", g.accent, fluent_imgui::icons::Check)) {
        state.dialog_open = false;
        ShowToast(state, fluent_imgui::ToastType::Success, "已确认", "Dialog 操作完成。");
    }
    if (DemoButton(state, "dialog_cancel", Rect{r.x + 276.0F, r.y + 144.0F, 88.0F, 32.0F}, "取消", g.field, fluent_imgui::icons::Xmark)) {
        state.dialog_open = false;
    }
    const Interaction close = Interact(state, "dialog_close", Rect{r.x + r.w - 38.0F, r.y + 12.0F, 26.0F, 26.0F});
    if (close.clicked) {
        state.dialog_open = false;
    }
    Text(g_fonts.bold, 15.0F, ImVec2(r.x + r.w - 30.0F, r.y + 16.0F + close.press), MixColor(g.muted, g.text, close.hover), "X");
}

void RenderPage(DemoState& state)
{
    if (state.rendered_page != state.page) {
        state.rendered_page = state.page;
        ++state.page_generation;
        state.open_combo.clear();
    }
    const std::string page_motion_id = "page_enter_" + std::to_string(state.page_generation);
    const float enter_t = Motion(state, page_motion_id.c_str(), 17U, 1.0F, EnterSpeed);
    g_page_offset = ImVec2(0.0F, (1.0F - enter_t) * 12.0F);
    g_page_alpha = 0.88F + enter_t * 0.12F;
    switch (state.page) {
    case 0:
        RenderHome(state);
        break;
    case 1:
        RenderForms(state);
        break;
    case 2:
        RenderButtons(state);
        break;
    case 3:
        RenderLayout();
        break;
    case 4:
        RenderCards(state);
        break;
    case 5:
        RenderTabs(state);
        break;
    case 6:
        RenderWindowPage(state);
        break;
    case 7:
        RenderOther(state);
        break;
    case 8:
        RenderColors(state);
        break;
    case 9:
        RenderIconsPage();
        break;
    case 10:
    default:
        RenderSettings(state);
        break;
    }
    g_page_offset = ImVec2(0.0F, 0.0F);
    g_page_alpha = 1.0F;
    RenderToast(state);
    RenderDialog(state);
}

void RenderDemo(DemoState& state)
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(ImVec2(WindowWidth, WindowHeight));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0F, 0.0F));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0F);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0F, 0.0F, 0.0F, 0.0F));
    ImGui::Begin(
        "chapfluent_demo_root",
        nullptr,
        ImGuiWindowFlags_NoDecoration |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoBringToFrontOnFocus
    );
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
    g_page_offset = ImVec2(0.0F, 0.0F);
    g_page_alpha = 1.0F;
    DrawFrame(state);
    RenderPage(state);
    ImGui::End();
}

int ParseStartupPage()
{
    const wchar_t* command = GetCommandLineW();
    const wchar_t* marker = wcsstr(command, L"--page=");
    if (marker == nullptr) {
        return -1;
    }
    marker += 7;
    int page = 0;
    while (*marker >= L'0' && *marker <= L'9') {
        page = page * 10 + (*marker - L'0');
        ++marker;
    }
    return std::clamp(page, 0, 10);
}

void LoadSettings(DemoState& state)
{
    state.settings.Load(fluent_imgui::DefaultDemoSettingsPath());
    state.page = state.settings.GetInt("page", 0);
    state.startup_page = ParseStartupPage();
    if (state.startup_page >= 0) {
        state.page = state.startup_page;
    }
    state.rendered_page = state.page;
}

void SaveSettings(DemoState& state)
{
    if (state.startup_page >= 0) {
        return;
    }
    state.settings.SetInt("page", state.page);
    state.settings.Save(fluent_imgui::DefaultDemoSettingsPath());
}

void LoadDemoFonts()
{
    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->Clear();

    const std::array<const char*, 5> regular_fonts = {
        "C:/Windows/Fonts/msyh.ttc",
        "C:/Windows/Fonts/msyh.ttf",
        "C:/Windows/Fonts/simhei.ttf",
        "C:/Windows/Fonts/simsun.ttc",
        "C:/Windows/Fonts/segoeui.ttf",
    };
    const std::array<const char*, 3> bold_fonts = {
        "C:/Windows/Fonts/msyhbd.ttc",
        "C:/Windows/Fonts/msyhbd.ttf",
        "C:/Windows/Fonts/simhei.ttf",
    };

    auto load_first = [&io](const auto& candidates, float size, const ImWchar* ranges) -> ImFont* {
        ImFontConfig config;
        config.OversampleH = 2;
        config.OversampleV = 2;
        config.RasterizerMultiply = 1.08F;
        for (const char* path : candidates) {
            if (std::filesystem::exists(path)) {
                if (ImFont* font = io.Fonts->AddFontFromFileTTF(path, size, &config, ranges)) {
                    return font;
                }
            }
        }
        return nullptr;
    };

    const ImWchar* cjk_ranges = io.Fonts->GetGlyphRangesChineseFull();
    g_fonts.regular = load_first(regular_fonts, 15.0F, cjk_ranges);
    g_fonts.bold = load_first(bold_fonts, 15.0F, cjk_ranges);
    g_fonts.small_font = load_first(regular_fonts, 13.0F, cjk_ranges);
    g_fonts.logo = load_first(bold_fonts, 26.0F, cjk_ranges);
    if (g_fonts.regular == nullptr) {
        g_fonts.regular = io.Fonts->AddFontDefault();
    }
    if (g_fonts.bold == nullptr) {
        g_fonts.bold = g_fonts.regular;
    }
    if (g_fonts.small_font == nullptr) {
        g_fonts.small_font = g_fonts.regular;
    }
    if (g_fonts.logo == nullptr) {
        g_fonts.logo = g_fonts.bold;
    }

    if constexpr (std::string_view(FLUENT_IMGUI_FONT_AWESOME_PATH).size() > 0) {
        if (std::filesystem::exists(FLUENT_IMGUI_FONT_AWESOME_PATH)) {
            static constexpr ImWchar icon_ranges[] = {0xf000, 0xf8ff, 0};
            ImFontConfig icon_config;
            icon_config.PixelSnapH = true;
            icon_config.GlyphMinAdvanceX = 16.0F;
            g_fonts.icon = io.Fonts->AddFontFromFileTTF(FLUENT_IMGUI_FONT_AWESOME_PATH, 16.0F, &icon_config, icon_ranges);
            g_fonts.icon_large = io.Fonts->AddFontFromFileTTF(FLUENT_IMGUI_FONT_AWESOME_PATH, 30.0F, &icon_config, icon_ranges);
        }
    }
    if (g_fonts.icon == nullptr) {
        g_fonts.icon = g_fonts.bold;
    }
    if (g_fonts.icon_large == nullptr) {
        g_fonts.icon_large = g_fonts.logo;
    }

    io.FontDefault = g_fonts.regular;
    io.Fonts->Build();
}

} // namespace

int APIENTRY WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int)
{
    WNDCLASSEX wc = {
        sizeof(WNDCLASSEX),
        CS_CLASSDC,
        WndProc,
        0L,
        0L,
        instance,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        _T("chapfluent_demo"),
        nullptr
    };
    RegisterClassEx(&wc);
    HWND hwnd = CreateWindow(
        wc.lpszClassName,
        _T("ChapFluent UI Demo"),
        WS_POPUP | WS_MINIMIZEBOX,
        100,
        100,
        WindowWidth,
        WindowHeight,
        nullptr,
        nullptr,
        instance,
        nullptr
    );
    g_hwnd = hwnd;

    if (!CreateDeviceD3D(hwnd)) {
        CleanupDeviceD3D();
        UnregisterClass(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;
    LoadDemoFonts();

    ImGuiStyle& style = ImGui::GetStyle();
    style.AntiAliasedFill = true;
    style.AntiAliasedLines = true;

    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_device, g_device_context);

    DemoState state;
    LoadSettings(state);

    bool done = false;
    while (!done) {
        MSG msg;
        while (PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            if (msg.message == WM_QUIT) {
                done = true;
            }
        }
        if (done) {
            break;
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        state.context.BeginFrame();
        ImGui::NewFrame();
        RenderDemo(state);

        ImGui::Render();
        state.context.EndFrame();
        const float clear_color[4] = {45.0F / 255.0F, 45.0F / 255.0F, 45.0F / 255.0F, 1.0F};
        g_device_context->OMSetRenderTargets(1, &g_render_target_view, nullptr);
        g_device_context->ClearRenderTargetView(g_render_target_view, clear_color);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        g_swap_chain->Present(1, 0);
    }

    SaveSettings(state);
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceD3D();
    DestroyWindow(hwnd);
    UnregisterClass(wc.lpszClassName, wc.hInstance);
    return 0;
}

namespace {

bool CreateDeviceD3D(HWND hwnd)
{
    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 2;
    sd.BufferDesc.Width = WindowWidth;
    sd.BufferDesc.Height = WindowHeight;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT create_device_flags = 0;
    D3D_FEATURE_LEVEL feature_level;
    const D3D_FEATURE_LEVEL feature_level_array[2] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0};
    HRESULT result = D3D11CreateDeviceAndSwapChain(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        create_device_flags,
        feature_level_array,
        2,
        D3D11_SDK_VERSION,
        &sd,
        &g_swap_chain,
        &g_device,
        &feature_level,
        &g_device_context
    );
    if (result == DXGI_ERROR_UNSUPPORTED) {
        result = D3D11CreateDeviceAndSwapChain(
            nullptr,
            D3D_DRIVER_TYPE_WARP,
            nullptr,
            create_device_flags,
            feature_level_array,
            2,
            D3D11_SDK_VERSION,
            &sd,
            &g_swap_chain,
            &g_device,
            &feature_level,
            &g_device_context
        );
    }
    if (result != S_OK) {
        return false;
    }

    CreateRenderTarget();
    return true;
}

void CleanupDeviceD3D()
{
    CleanupRenderTarget();
    if (g_swap_chain != nullptr) {
        g_swap_chain->Release();
        g_swap_chain = nullptr;
    }
    if (g_device_context != nullptr) {
        g_device_context->Release();
        g_device_context = nullptr;
    }
    if (g_device != nullptr) {
        g_device->Release();
        g_device = nullptr;
    }
}

void CreateRenderTarget()
{
    ID3D11Texture2D* back_buffer = nullptr;
    g_swap_chain->GetBuffer(0, IID_PPV_ARGS(&back_buffer));
    g_device->CreateRenderTargetView(back_buffer, nullptr, &g_render_target_view);
    back_buffer->Release();
}

void CleanupRenderTarget()
{
    if (g_render_target_view != nullptr) {
        g_render_target_view->Release();
        g_render_target_view = nullptr;
    }
}

} // namespace

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

namespace {

LRESULT WINAPI WndProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    if (::ImGui_ImplWin32_WndProcHandler(hwnd, msg, wparam, lparam)) {
        return true;
    }

    switch (msg) {
    case WM_NCHITTEST: {
        POINT cursor = {GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam)};
        ScreenToClient(hwnd, &cursor);
        if (cursor.y >= 0 && cursor.y < static_cast<LONG>(TitleBarHeight) && cursor.x < WindowWidth - 160) {
            return HTCAPTION;
        }
        return HTCLIENT;
    }
    case WM_SIZE:
        if (g_device != nullptr && wparam != SIZE_MINIMIZED) {
            CleanupRenderTarget();
            g_swap_chain->ResizeBuffers(0, LOWORD(lparam), HIWORD(lparam), DXGI_FORMAT_UNKNOWN, 0);
            CreateRenderTarget();
        }
        return 0;
    case WM_SYSCOMMAND:
        if ((wparam & 0xfff0) == SC_KEYMENU) {
            return 0;
        }
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }
    return DefWindowProc(hwnd, msg, wparam, lparam);
}

} // namespace
