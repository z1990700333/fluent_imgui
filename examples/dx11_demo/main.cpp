#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <cwchar>
#include <filesystem>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <d3d11.h>
#include <tchar.h>
#include <windows.h>
#include <windowsx.h>

#include <fluent_imgui/fluent_imgui.hpp>
#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>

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

struct DemoState {
    fluent_imgui::SettingsStore settings;
    int page = 0;
    int startup_page = -1;
    bool notifications = true;
    bool autosave = false;
    bool dark_mode = true;
    bool dialog_open = false;
    bool toast_visible = false;
    float toast_age = 0.0F;
    int combo_language = 0;
    int combo_theme = 0;
    int radio_size = 0;
    int active_tab = 0;
    int mail_tab = 0;
    int age = 25;
    int quality = 50;
    float volume = 0.7F;
    float brightness = 0.5F;
    float progress = 0.6F;
    std::string username = "";
    std::string email = "";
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

void Text(ImFont* font, float size, ImVec2 pos, ImU32 color, const char* text)
{
    Draw()->AddText(Font(font), size, pos, color, text);
}

float TextWidth(ImFont* font, float size, const char* text)
{
    return Font(font)->CalcTextSizeA(size, FLT_MAX, 0.0F, text).x;
}

bool HitButton(const char* id, Rect rect)
{
    ImGui::SetCursorScreenPos(rect.Min());
    ImGui::PushID(id);
    const bool clicked = ImGui::InvisibleButton("##hit", ImVec2(rect.w, rect.h));
    ImGui::PopID();
    return clicked;
}

bool Hovered()
{
    return ImGui::IsItemHovered();
}

void Card(Rect r, float radius = Radius)
{
    Draw()->AddRectFilled(r.Min(), r.Max(), g.card, radius);
}

void Divider(float x1, float y, float x2)
{
    Draw()->AddLine(ImVec2(x1, y), ImVec2(x2, y), g.line, 1.0F);
}

void CircleIcon(ImVec2 center, float radius, const char* icon, ImU32 icon_color = 0)
{
    Draw()->AddCircleFilled(center, radius, IM_COL32(76, 76, 76, 255), 24);
    Text(g_fonts.icon, 15.0F, ImVec2(center.x - 7.0F, center.y - 8.0F), icon_color != 0 ? icon_color : g.accent, icon);
}

void DrawTopBar(DemoState& state)
{
    Draw()->AddRectFilled(ImVec2(0.0F, 0.0F), ImVec2(WindowWidth, TitleBarHeight), g.top);
    Text(g_fonts.icon, 16.0F, ImVec2(10.0F, 9.0F), g.accent, fluent_imgui::icons::Bolt);
    Text(g_fonts.bold, 13.0F, ImVec2(39.0F, 10.0F), g.text, "ChapFluent UI 组件演示");

    Draw()->AddCircleFilled(ImVec2(1119.0F, 16.0F), 6.0F, g.accent, 20);
    Text(g_fonts.icon, 15.0F, ImVec2(1159.0F, 8.0F), g.text, fluent_imgui::icons::Moon);

    if (HitButton("title_min", Rect{1197.0F, 4.0F, 34.0F, 24.0F})) {
        ShowWindow(g_hwnd, SW_MINIMIZE);
    }
    Draw()->AddText(ImVec2(1205.0F, 8.0F), g.text, "-");

    if (HitButton("title_close", Rect{1240.0F, 4.0F, 30.0F, 24.0F})) {
        PostMessage(g_hwnd, WM_CLOSE, 0, 0);
    }
    Text(g_fonts.bold, 17.0F, ImVec2(1250.0F, 6.0F), g.text, "×");

    if (HitButton("theme_dot", Rect{1150.0F, 3.0F, 36.0F, 25.0F})) {
        state.dark_mode = !state.dark_mode;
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
    const bool clicked = HitButton(item.label, r);
    const bool selected = state.page == item.page;
    const bool hovered = Hovered();
    if (clicked) {
        state.page = item.page;
    }
    if (selected || hovered) {
        Draw()->AddRectFilled(r.Min(), r.Max(), selected ? IM_COL32(58, 58, 58, 255) : IM_COL32(48, 48, 48, 255), 4.0F);
    }
    if (selected) {
        Draw()->AddRectFilled(ImVec2(r.x, r.y + 10.0F), ImVec2(r.x + 4.0F, r.y + 40.0F), g.accent, 2.0F);
    }
    const ImU32 color = selected ? g.accent : g.text;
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

bool DemoButton(const char* id, Rect r, const char* label, ImU32 color, const char* icon = nullptr, float font_size = 13.0F)
{
    const bool clicked = HitButton(id, r);
    const bool hovered = Hovered();
    Draw()->AddRectFilled(r.Min(), r.Max(), hovered ? IM_COL32(255, 122, 31, 255) : color, 5.0F);

    float label_width = TextWidth(g_fonts.bold, font_size, label);
    float icon_width = 0.0F;
    if (icon != nullptr) {
        icon_width = 20.0F;
    }
    float x = r.x + (r.w - label_width - icon_width) * 0.5F;
    if (icon != nullptr) {
        Text(g_fonts.icon, 15.0F, ImVec2(x, r.y + (r.h - 15.0F) * 0.5F), g.white, icon);
        x += icon_width;
    }
    Text(g_fonts.bold, font_size, ImVec2(x, r.y + (r.h - font_size) * 0.5F - 1.0F), g.white, label);
    return clicked;
}

bool ToggleControl(const char* id, Rect r, bool& value)
{
    const bool clicked = HitButton(id, r);
    if (clicked) {
        value = !value;
    }
    Draw()->AddRectFilled(r.Min(), r.Max(), value ? g.accent : g.field, r.h * 0.5F);
    const float knob_x = value ? r.x + r.w - r.h * 0.5F : r.x + r.h * 0.5F;
    Draw()->AddCircleFilled(ImVec2(knob_x, r.y + r.h * 0.5F), r.h * 0.5F - 5.0F, value ? IM_COL32(35, 35, 35, 255) : g.muted, 24);
    return clicked;
}

void Field(Rect r, const char* value)
{
    Draw()->AddRectFilled(r.Min(), r.Max(), g.field, 4.0F);
    Text(g_fonts.bold, 13.0F, ImVec2(r.x + 10.0F, r.y + 8.0F), g.text, value);
}

bool ComboControl(const char* id, Rect r, const char* value)
{
    const bool clicked = HitButton(id, r);
    Draw()->AddRectFilled(r.Min(), r.Max(), g.field, 4.0F);
    Text(g_fonts.bold, 13.0F, ImVec2(r.x + 10.0F, r.y + 8.0F), g.text, value);
    const ImVec2 p1(r.x + r.w - 18.0F, r.y + 13.0F);
    Draw()->AddTriangleFilled(p1, ImVec2(p1.x + 12.0F, p1.y), ImVec2(p1.x + 6.0F, p1.y + 7.0F), g.muted);
    return clicked;
}

void SliderTrack(Rect r, float value, ImU32 color = 0, bool thick = false)
{
    const float h = thick ? 10.0F : 4.0F;
    const float y = r.y + (r.h - h) * 0.5F;
    Draw()->AddRectFilled(ImVec2(r.x, y), ImVec2(r.x + r.w, y + h), g.field, h * 0.5F);
    Draw()->AddRectFilled(ImVec2(r.x, y), ImVec2(r.x + r.w * std::clamp(value, 0.0F, 1.0F), y + h), color != 0 ? color : g.accent, h * 0.5F);
    Draw()->AddCircleFilled(ImVec2(r.x + r.w * std::clamp(value, 0.0F, 1.0F), r.y + r.h * 0.5F), thick ? 6.0F : 9.0F, color != 0 ? color : g.accent, 24);
}

bool SliderControl(const char* id, Rect r, float& value)
{
    const bool active = HitButton(id, r);
    if (ImGui::IsItemActive() && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        value = std::clamp((ImGui::GetIO().MousePos.x - r.x) / r.w, 0.0F, 1.0F);
    }
    SliderTrack(r, value);
    return active;
}

void StepButtons(Rect r)
{
    const float half = (r.w - 2.0F) * 0.5F;
    Draw()->AddRectFilled(ImVec2(r.x, r.y), ImVec2(r.x + half, r.y + r.h), g.field, 4.0F);
    Draw()->AddRectFilled(ImVec2(r.x + half + 2.0F, r.y), ImVec2(r.x + r.w, r.y + r.h), g.field, 4.0F);
    Text(g_fonts.bold, 14.0F, ImVec2(r.x + half * 0.5F - 3.0F, r.y + 6.0F), g.text, "-");
    Text(g_fonts.bold, 14.0F, ImVec2(r.x + half + 2.0F + half * 0.5F - 3.0F, r.y + 6.0F), g.text, "+");
}

void InfoBar(Rect r, const char* icon, const char* text, ImU32 color, bool close = false)
{
    Draw()->AddRectFilled(r.Min(), r.Max(), IM_COL32(
        static_cast<int>(((color >> IM_COL32_R_SHIFT) & 0xff) * 0.18F + 48),
        static_cast<int>(((color >> IM_COL32_G_SHIFT) & 0xff) * 0.18F + 48),
        static_cast<int>(((color >> IM_COL32_B_SHIFT) & 0xff) * 0.18F + 48),
        255), 4.0F);
    Draw()->AddRectFilled(r.Min(), ImVec2(r.x + 4.0F, r.y + r.h), color, 3.0F);
    Text(g_fonts.icon, 15.0F, ImVec2(r.x + 15.0F, r.y + 13.0F), color, icon);
    Text(g_fonts.bold, 13.0F, ImVec2(r.x + 42.0F, r.y + 13.0F), g.text, text);
    if (close) {
        Text(g_fonts.bold, 13.0F, ImVec2(r.x + r.w - 24.0F, r.y + 13.0F), g.muted, "X");
    }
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
    ToggleControl("standalone_toggle", Rect{264.0F, 117.0F, 40.0F, 22.0F}, state.notifications);
    Field(Rect{312.0F, 114.0F, 160.0F, 28.0F}, "Hello");
    Field(Rect{480.0F, 114.0F, 110.0F, 28.0F}, "42");
    StepButtons(Rect{593.0F, 114.0F, 46.0F, 28.0F});
    Field(Rect{648.0F, 114.0F, 108.0F, 28.0F}, "3.14");
    StepButtons(Rect{760.0F, 114.0F, 46.0F, 28.0F});
    ComboControl("standalone_combo", Rect{264.0F, 148.0F, 160.0F, 28.0F}, "选项A");
    SliderTrack(Rect{442.0F, 151.0F, 88.0F, 22.0F}, 0.5F);
    StepButtons(Rect{545.0F, 148.0F, 46.0F, 28.0F});
    SliderTrack(Rect{610.0F, 151.0F, 88.0F, 22.0F}, 0.5F);
    StepButtons(Rect{713.0F, 148.0F, 46.0F, 28.0F});
    DemoButton("small_size", Rect{768.0F, 148.0F, 50.0F, 28.0F}, "小", g.accent);
    DemoButton("medium_size", Rect{818.0F, 148.0F, 50.0F, 28.0F}, "中", g.field);
    DemoButton("large_size", Rect{868.0F, 148.0F, 50.0F, 28.0F}, "大", g.field);

    Panel(Rect{252.0F, 210.0F, 504.0F, 182.0F}, "开关控件 (Toggle)");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 257.0F), g.text, "启用通知");
    ToggleControl("notify", Rect{705.0F, 254.0F, 39.0F, 21.0F}, state.notifications);
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 292.0F), g.text, "自动保存");
    ToggleControl("autosave", Rect{705.0F, 288.0F, 39.0F, 21.0F}, state.autosave);
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 328.0F), g.text, "深色模式");
    ToggleControl("dark", Rect{705.0F, 322.0F, 39.0F, 21.0F}, state.dark_mode);
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 363.0F), g.text, "Toggle 带有平滑动画效果");

    Panel(Rect{764.0F, 210.0F, 504.0F, 153.0F}, "下拉框 (Combo)");
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 258.0F), g.text, "语言");
    ComboControl("lang", Rect{1096.0F, 250.0F, 160.0F, 28.0F}, "简体中文");
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 293.0F), g.text, "主题");
    ComboControl("theme", Rect{1096.0F, 284.0F, 160.0F, 28.0F}, "深色");
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 328.0F), g.text, "字号");
    ComboControl("font_size", Rect{1096.0F, 318.0F, 160.0F, 28.0F}, "14px");

    Panel(Rect{252.0F, 404.0F, 504.0F, 119.0F}, "文本输入框 (Input Text)");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 452.0F), g.text, "用户名");
    Field(Rect{584.0F, 444.0F, 160.0F, 28.0F}, "");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 487.0F), g.text, "邮箱");
    Field(Rect{584.0F, 478.0F, 160.0F, 28.0F}, "");

    Panel(Rect{764.0F, 375.0F, 504.0F, 148.0F}, "滑块 (带+/-按钮)");
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 424.0F), g.text, "音量 (0-1)");
    Text(g_fonts.bold, 13.0F, ImVec2(1160.0F, 407.0F), g.text, "0.7");
    SliderControl("volume", Rect{1106.0F, 421.0F, 88.0F, 20.0F}, state.volume);
    StepButtons(Rect{1208.0F, 416.0F, 46.0F, 28.0F});
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 459.0F), g.text, "质量 (0-100)");
    Text(g_fonts.bold, 13.0F, ImVec2(1165.0F, 442.0F), g.text, "50");
    SliderTrack(Rect{1106.0F, 456.0F, 88.0F, 20.0F}, 0.5F);
    StepButtons(Rect{1208.0F, 451.0F, 46.0F, 28.0F});
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 494.0F), g.text, "step 参数控制每次增减量");

    Panel(Rect{252.0F, 536.0F, 504.0F, 148.0F}, "数值输入 (带+/-按钮)");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 586.0F), g.text, "年龄 (0-120)");
    Field(Rect{584.0F, 576.0F, 108.0F, 28.0F}, "25");
    StepButtons(Rect{697.0F, 576.0F, 46.0F, 28.0F});
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 621.0F), g.text, "价格 (0-9999)");
    Field(Rect{584.0F, 610.0F, 108.0F, 28.0F}, "99.99");
    StepButtons(Rect{697.0F, 610.0F, 46.0F, 28.0F});
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 656.0F), g.text, "点击 +/- 按钮调整数值");

    Panel(Rect{764.0F, 536.0F, 504.0F, 148.0F}, "滑块 (无按钮)");
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 585.0F), g.text, "亮度");
    Text(g_fonts.bold, 13.0F, ImVec2(1165.0F, 568.0F), g.text, "0.5");
    SliderControl("brightness", Rect{1106.0F, 582.0F, 139.0F, 20.0F}, state.brightness);
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 621.0F), g.text, "等级");
    Text(g_fonts.bold, 13.0F, ImVec2(1168.0F, 604.0F), g.text, "5");
    SliderTrack(Rect{1106.0F, 618.0F, 139.0F, 20.0F}, 0.5F);
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 656.0F), g.text, "show_buttons = false 隐藏按钮");
}

void RenderButtons(DemoState& state)
{
    Panel(Rect{252.0F, 46.0F, 504.0F, 155.0F}, "默认按钮");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 91.0F), g.text, "使用主题 accent 颜色");
    DemoButton("default", Rect{264.0F, 114.0F, 50.0F, 32.0F}, "默认", g.accent);
    DemoButton("save", Rect{322.0F, 114.0F, 100.0F, 32.0F}, "保存", g.accent, fluent_imgui::icons::Save);
    DemoButton("download", Rect{430.0F, 114.0F, 100.0F, 32.0F}, "下载", g.accent, fluent_imgui::icons::Download);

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
            DemoButton(("icon" + std::to_string(idx)).c_str(), Rect{776.0F + col * 108.0F, 114.0F + row * 38.0F, 100.0F, 32.0F}, icon_buttons[idx].second, g.accent, icon_buttons[idx].first);
        }
    }

    Panel(Rect{252.0F, 213.0F, 504.0F, 94.0F}, "彩色按钮");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 247.0F), g.text, "传入 color 参数自定义颜色");
    DemoButton("green", Rect{264.0F, 267.0F, 100.0F, 32.0F}, "确认", g.green, fluent_imgui::icons::Check);
    DemoButton("warn", Rect{372.0F, 267.0F, 100.0F, 32.0F}, "警告", g.warning, fluent_imgui::icons::Warning);
    DemoButton("danger", Rect{480.0F, 267.0F, 100.0F, 32.0F}, "删除", g.red, fluent_imgui::icons::Trash);

    Panel(Rect{252.0F, 319.0F, 504.0F, 120.0F}, "调色板按钮");
    const std::array<std::pair<const char*, ImU32>, 8> colors = {{
        {"红色", IM_COL32(232, 17, 35, 255)}, {"橙色", g.accent}, {"黄色", g.yellow}, {"绿色", g.green},
        {"青色", g.teal}, {"蓝色", g.blue}, {"紫色", g.purple}, {"粉色", g.pink},
    }};
    for (int i = 0; i < 8; ++i) {
        const int row = i / 4;
        const int col = i % 4;
        DemoButton(("palette_btn" + std::to_string(i)).c_str(), Rect{264.0F + col * 88.0F, 345.0F + row * 34.0F, 80.0F, 29.0F}, colors[i].first, colors[i].second);
    }

    Panel(Rect{764.0F, 213.0F, 504.0F, 100.0F}, "不同尺寸");
    DemoButton("small_button", Rect{776.0F, 254.0F, 80.0F, 28.0F}, "小按钮", g.accent);
    DemoButton("medium_button", Rect{864.0F, 254.0F, 100.0F, 32.0F}, "中按钮", g.accent);
    DemoButton("large_button", Rect{972.0F, 254.0F, 120.0F, 40.0F}, "大按钮", g.accent);

    Panel(Rect{764.0F, 324.0F, 504.0F, 176.0F}, "按钮布局");
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 369.0F), g.text, "使用 get_col_width() 计算按钮宽度");
    if (DemoButton("send", Rect{776.0F, 392.0F, 480.0F, 28.0F}, "发送消息", g.accent, fluent_imgui::icons::PaperPlane)) {
        state.toast_visible = true;
        state.toast_age = 0.0F;
    }
    DemoButton("confirm_wide", Rect{776.0F, 426.0F, 236.0F, 28.0F}, "确认", g.purple, fluent_imgui::icons::Check);
    DemoButton("cancel_wide", Rect{1020.0F, 426.0F, 236.0F, 28.0F}, "取消", g.accent, fluent_imgui::icons::Xmark);
    DemoButton("save_small", Rect{776.0F, 460.0F, 156.0F, 28.0F}, "保存", g.green, fluent_imgui::icons::Save);
    DemoButton("edit_small", Rect{940.0F, 460.0F, 156.0F, 28.0F}, "编辑", g.blue, fluent_imgui::icons::Edit);
    DemoButton("delete_small", Rect{1103.0F, 460.0F, 153.0F, 28.0F}, "删除", g.red, fluent_imgui::icons::Trash);

    Panel(Rect{252.0F, 451.0F, 504.0F, 149.0F}, "消息弹窗 (Toast)");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 496.0F), g.text, "点击按钮显示不同类型的消息");
    DemoButton("toast_info", Rect{264.0F, 506.0F, 100.0F, 32.0F}, "信息", g.accent, fluent_imgui::icons::Info);
    DemoButton("toast_success", Rect{372.0F, 506.0F, 100.0F, 32.0F}, "成功", g.green, fluent_imgui::icons::Check);
    DemoButton("toast_warn", Rect{480.0F, 506.0F, 100.0F, 32.0F}, "警告", g.warning, fluent_imgui::icons::Warning);
    DemoButton("toast_error", Rect{588.0F, 506.0F, 100.0F, 32.0F}, "错误", g.red, fluent_imgui::icons::Xmark);
    DemoButton("toast_long", Rect{264.0F, 552.0F, 100.0F, 32.0F}, "长文本", g.accent, fluent_imgui::icons::Bars);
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

void SettingRow(Rect r, const char* icon, const char* title, const char* subtitle, const char* value = nullptr)
{
    Draw()->AddRectFilled(r.Min(), r.Max(), g.card, 5.0F);
    CircleIcon(ImVec2(r.x + 31.0F, r.y + 30.0F), 16.0F, icon, g.accent);
    Text(g_fonts.bold, 13.0F, ImVec2(r.x + 59.0F, r.y + 16.0F), g.text, title);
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

    SettingRow(Rect{252.0F, 132.0F, 1016.0F, 60.0F}, fluent_imgui::icons::Wifi, "Wi-Fi", "已连接到 MyNetwork");
    ToggleControl("wifi", Rect{1212.0F, 156.0F, 40.0F, 21.0F}, state.notifications);
    SettingRow(Rect{252.0F, 204.0F, 1016.0F, 60.0F}, fluent_imgui::icons::Signal, "蓝牙", "已关闭");
    ToggleControl("bluetooth", Rect{1212.0F, 228.0F, 40.0F, 21.0F}, state.autosave);
    SettingRow(Rect{252.0F, 276.0F, 1016.0F, 60.0F}, fluent_imgui::icons::Plane, "飞行模式", nullptr);
    ToggleControl("plane", Rect{1212.0F, 300.0F, 40.0F, 21.0F}, state.autosave);
    SettingRow(Rect{252.0F, 348.0F, 1016.0F, 60.0F}, fluent_imgui::icons::Display, "显示模式", "多显示器设置", "自动");
    SettingRow(Rect{252.0F, 420.0F, 1016.0F, 60.0F}, fluent_imgui::icons::Gear, "亮度", "调整屏幕亮度");
    Text(g_fonts.bold, 13.0F, ImVec2(1162.0F, 434.0F), g.text, "75");
    SliderTrack(Rect{1104.0F, 447.0F, 88.0F, 20.0F}, 0.75F);
    StepButtons(Rect{1208.0F, 440.0F, 46.0F, 28.0F});
    SettingRow(Rect{252.0F, 492.0F, 1016.0F, 60.0F}, fluent_imgui::icons::Trash, "清除缓存", "释放 256 MB 存储空间");
    DemoButton("clear_cache", Rect{1201.0F, 512.0F, 52.0F, 28.0F}, "清除", g.accent);
    SettingRow(Rect{252.0F, 564.0F, 1016.0F, 60.0F}, fluent_imgui::icons::Info, "关于", "版本 1.0.0");
    Text(g_fonts.bold, 28.0F, ImVec2(1238.0F, 580.0F), g.text, "›");
}

void RenderTabs(DemoState& state)
{
    Panel(Rect{252.0F, 46.0F, 1016.0F, 122.0F}, "基础标签页 (fill_width = true, 默认)");
    const std::array<const char*, 3> tabs = {"首页", "消息", "设置"};
    for (int i = 0; i < 3; ++i) {
        Rect r{264.0F + i * 338.0F, 96.0F, 332.0F, 26.0F};
        if (HitButton(("tab_top" + std::to_string(i)).c_str(), r)) {
            state.active_tab = i;
        }
        Text(g_fonts.bold, 13.0F, ImVec2(r.x + r.w * 0.5F - TextWidth(g_fonts.bold, 13.0F, tabs[i]) * 0.5F, r.y), state.active_tab == i ? g.text : g.disabled, tabs[i]);
        if (state.active_tab == i) {
            Draw()->AddRectFilled(ImVec2(r.x, r.y + 24.0F), ImVec2(r.x + r.w, r.y + 27.0F), g.accent, 1.0F);
        }
    }
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 141.0F), g.text, "这是首页内容");

    Panel(Rect{252.0F, 211.0F, 1016.0F, 90.0F}, "自适应宽度 (fill_width = false)");
    const std::array<const char*, 5> mail = {"全部", "未读", "已读", "草稿", "已发送"};
    float x = 264.0F;
    for (int i = 0; i < 5; ++i) {
        const float w = TextWidth(g_fonts.bold, 13.0F, mail[i]) + 40.0F;
        Rect r{x, 236.0F, w, 26.0F};
        if (HitButton(("mail_tab" + std::to_string(i)).c_str(), r)) {
            state.mail_tab = i;
        }
        Text(g_fonts.bold, 13.0F, ImVec2(r.x + 16.0F, r.y), state.mail_tab == i ? g.text : g.disabled, mail[i]);
        if (state.mail_tab == i) {
            Draw()->AddRectFilled(ImVec2(r.x, r.y + 24.0F), ImVec2(r.x + r.w, r.y + 27.0F), g.accent, 1.0F);
        }
        x += w + 16.0F;
    }
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 276.0F), g.text, "当前选中： 全部");

    Panel(Rect{252.0F, 318.0F, 504.0F, 178.0F}, "标签页 + 内容切换");
    const std::array<const char*, 3> profile = {"个人信息", "账户安全", "通知设置"};
    for (int i = 0; i < 3; ++i) {
        Rect r{264.0F + i * 160.0F, 358.0F, 160.0F, 36.0F};
        Draw()->AddRectFilled(r.Min(), r.Max(), i == 2 ? g.field : g.card, 4.0F);
        Text(g_fonts.bold, 13.0F, ImVec2(r.x + 57.0F, r.y + 13.0F), i == 0 ? g.text : g.disabled, profile[i]);
        if (i == 0) {
            Draw()->AddRectFilled(ImVec2(r.x, r.y + 34.0F), ImVec2(r.x + r.w, r.y + 37.0F), g.accent, 1.0F);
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
    Draw()->AddRectFilled(ImVec2(312.0F, 584.0F), ImVec2(356.0F, 587.0F), g.accent, 1.0F);
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 604.0F), g.text, "fill_width = false 时根据文字宽度自适应");
}

void RenderOther(DemoState& state)
{
    Panel(Rect{252.0F, 46.0F, 504.0F, 265.0F}, "进度条");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 94.0F), g.text, "基本进度条");
    SliderTrack(Rect{264.0F, 108.0F, 480.0F, 16.0F}, 0.65F, g.accent, true);
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 139.0F), g.text, "进度值");
    Text(g_fonts.bold, 13.0F, ImVec2(641.0F, 123.0F), g.text, "0.6");
    SliderControl("other_progress", Rect{594.0F, 136.0F, 88.0F, 20.0F}, state.progress);
    StepButtons(Rect{697.0F, 131.0F, 46.0F, 28.0F});
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 177.0F), g.text, "不同颜色");
    SliderTrack(Rect{264.0F, 199.0F, 384.0F, 10.0F}, 0.80F, g.green, true);
    SliderTrack(Rect{264.0F, 211.0F, 384.0F, 10.0F}, 0.50F, g.warning, true);
    SliderTrack(Rect{264.0F, 223.0F, 384.0F, 10.0F}, 0.30F, g.red, true);
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 247.0F), g.text, "不同高度");
    SliderTrack(Rect{264.0F, 269.0F, 480.0F, 10.0F}, 0.70F, g.accent, true);
    SliderTrack(Rect{264.0F, 283.0F, 480.0F, 14.0F}, 0.70F, g.accent, true);

    Panel(Rect{764.0F, 46.0F, 504.0F, 368.0F}, "信息栏");
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 94.0F), g.text, "内嵌在页面中的消息提示");
    InfoBar(Rect{776.0F, 114.0F, 480.0F, 40.0F}, fluent_imgui::icons::Info, "这是一条信息提示,没有关闭", g.blue);
    InfoBar(Rect{776.0F, 162.0F, 480.0F, 40.0F}, fluent_imgui::icons::Check, "操作成功完成！", g.green, true);
    InfoBar(Rect{776.0F, 210.0F, 480.0F, 40.0F}, fluent_imgui::icons::Warning, "请注意检查输入内容", g.warning, true);
    InfoBar(Rect{776.0F, 258.0F, 480.0F, 40.0F}, fluent_imgui::icons::Xmark, "操作失败，请重试", g.red, true);
    InfoBar(Rect{776.0F, 306.0F, 480.0F, 69.0F}, fluent_imgui::icons::Info, "这是一条很长的信息提示，用于演示自动换行功能。", g.blue, true);
    DemoButton("reset_infobar", Rect{776.0F, 388.0F, 102.0F, 28.0F}, "重置信息栏", g.accent);

    Panel(Rect{252.0F, 323.0F, 504.0F, 104.0F}, "加载中");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 371.0F), g.text, "不确定进度 (动画)");
    SliderTrack(Rect{264.0F, 389.0F, 480.0F, 8.0F}, 0.10F, g.accent, true);
    SliderTrack(Rect{264.0F, 407.0F, 480.0F, 6.0F}, 0.05F, g.purple, true);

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
    DemoButton("tooltip_a", Rect{776.0F, 516.0F, 100.0F, 28.0F}, "悬停查看提示", g.accent);
    DemoButton("tooltip_b", Rect{888.0F, 516.0F, 100.0F, 28.0F}, "另一个按钮", g.purple);
    Text(g_fonts.bold, 13.0F, ImVec2(776.0F, 565.0F), g.text, "悬停在这段文字上");
}

void ColorDot(float x, float y, ImU32 color, const char* label)
{
    Draw()->AddCircleFilled(ImVec2(x, y + 8.0F), 8.0F, color, 20);
    Text(g_fonts.bold, 13.0F, ImVec2(x + 22.0F, y), color, label);
}

void RenderColors(DemoState& state)
{
    (void)state;
    Panel(Rect{252.0F, 46.0F, 504.0F, 113.0F}, "颜色选择器");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 96.0F), g.text, "主题色");
    Draw()->AddRectFilled(ImVec2(718.0F, 87.0F), ImVec2(741.0F, 110.0F), g.purple, 4.0F);
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 130.0F), g.text, "强调色");
    Draw()->AddRectFilled(ImVec2(718.0F, 120.0F), ImVec2(741.0F, 143.0F), g.blue, 4.0F);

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

void RenderWindowPage()
{
    Panel(Rect{252.0F, 46.0F, 1016.0F, 120.0F}, "窗口");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 96.0F), g.text, "自定义标题栏、窗口按钮、拖拽区域、固定 1280x720 客户端尺寸。");
    Text(g_fonts.bold, 13.0F, ImVec2(264.0F, 122.0F), g.muted, "此页为一致风格补齐页，当前没有对应参考截图。");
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
    if (DemoButton("settings_save", Rect{264.0F, 160.0F, 100.0F, 32.0F}, "保存设置", g.accent, fluent_imgui::icons::Save)) {
        state.settings.SetInt("page", state.page);
        state.settings.Save(fluent_imgui::DefaultDemoSettingsPath());
        state.toast_visible = true;
        state.toast_age = 0.0F;
    }
}

void RenderToast(DemoState& state)
{
    if (!state.toast_visible) {
        return;
    }
    state.toast_age += ImGui::GetIO().DeltaTime;
    if (state.toast_age > 3.0F) {
        state.toast_visible = false;
        return;
    }
    Rect r{900.0F, 620.0F, 348.0F, 56.0F};
    Draw()->AddRectFilled(r.Min(), r.Max(), IM_COL32(54, 54, 54, 245), 5.0F);
    Draw()->AddRectFilled(r.Min(), ImVec2(r.x + 4.0F, r.y + r.h), g.green, 3.0F);
    Text(g_fonts.icon, 15.0F, ImVec2(r.x + 15.0F, r.y + 20.0F), g.green, fluent_imgui::icons::Check);
    Text(g_fonts.bold, 13.0F, ImVec2(r.x + 42.0F, r.y + 12.0F), g.text, "操作成功完成！");
    Text(g_fonts.bold, 12.0F, ImVec2(r.x + 42.0F, r.y + 32.0F), g.muted, "Toast 消息弹窗示例。");
}

void RenderPage(DemoState& state)
{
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
        RenderWindowPage();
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
    RenderToast(state);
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
        ImGui::NewFrame();
        RenderDemo(state);

        ImGui::Render();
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
