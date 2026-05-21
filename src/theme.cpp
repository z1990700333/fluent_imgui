#include "fluent_imgui/theme.hpp"

#include <algorithm>

namespace fluent_imgui {
namespace {

constexpr ImVec4 Rgba(float r, float g, float b, float a = 1.0F)
{
    return ImVec4(r / 255.0F, g / 255.0F, b / 255.0F, a);
}

ImVec4 WithAlpha(ImVec4 color, float alpha)
{
    color.w *= std::clamp(alpha, 0.0F, 1.0F);
    return color;
}

ImVec4 AccentValue(AccentColor accent)
{
    switch (accent) {
    case AccentColor::Blue:
        return Rgba(0, 120, 212);
    case AccentColor::Green:
        return Rgba(16, 124, 16);
    case AccentColor::Teal:
        return Rgba(0, 178, 148);
    case AccentColor::Purple:
        return Rgba(116, 77, 169);
    case AccentColor::Pink:
        return Rgba(227, 0, 140);
    case AccentColor::Red:
        return Rgba(232, 17, 35);
    case AccentColor::Orange:
    default:
        return Rgba(255, 105, 0);
    }
}

ImVec4 Mix(ImVec4 a, ImVec4 b, float t)
{
    t = std::clamp(t, 0.0F, 1.0F);
    return ImVec4(
        a.x + (b.x - a.x) * t,
        a.y + (b.y - a.y) * t,
        a.z + (b.z - a.z) * t,
        a.w + (b.w - a.w) * t
    );
}

} // namespace

Theme Theme::Make(ThemeMode mode, AccentColor accent, float dpi_scale)
{
    Theme theme;
    theme.mode = mode;
    theme.accent = accent;
    theme.dpi_scale = std::clamp(dpi_scale, 0.5F, 3.0F);
    theme.rounding = 6.0F * theme.dpi_scale;

    const ImVec4 accent_color = AccentValue(accent);
    const bool dark = mode == ThemeMode::Dark;

    theme.palette.window_bg = dark ? Rgba(45, 45, 45) : Rgba(245, 245, 245);
    theme.palette.sidebar_bg = dark ? Rgba(36, 36, 36) : Rgba(234, 234, 234);
    theme.palette.panel_bg = dark ? Rgba(58, 58, 58) : Rgba(255, 255, 255);
    theme.palette.panel_hover = dark ? Rgba(72, 72, 72) : Rgba(240, 240, 240);
    theme.palette.text_primary = dark ? Rgba(245, 245, 245) : Rgba(24, 24, 24);
    theme.palette.text_secondary = dark ? Rgba(172, 172, 172) : Rgba(92, 92, 92);
    theme.palette.text_disabled = dark ? Rgba(105, 105, 105) : Rgba(154, 154, 154);
    theme.palette.border = dark ? Rgba(83, 83, 83) : Rgba(218, 218, 218);
    theme.palette.accent = accent_color;
    theme.palette.accent_light = Mix(accent_color, Rgba(255, 255, 255), 0.22F);
    theme.palette.accent_dark = Mix(accent_color, Rgba(0, 0, 0), 0.22F);
    theme.palette.success = Rgba(16, 137, 62);
    theme.palette.warning = Rgba(184, 124, 0);
    theme.palette.error = Rgba(211, 47, 47);
    theme.palette.info = Rgba(0, 120, 212);
    return theme;
}

void Theme::ApplyToImGuiStyle() const
{
    if (ImGui::GetCurrentContext() == nullptr) {
        return;
    }

    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowPadding = ImVec2(12.0F * dpi_scale, 12.0F * dpi_scale);
    style.FramePadding = ImVec2(10.0F * dpi_scale, 6.0F * dpi_scale);
    style.CellPadding = ImVec2(8.0F * dpi_scale, 6.0F * dpi_scale);
    style.ItemSpacing = ImVec2(8.0F * dpi_scale, 8.0F * dpi_scale);
    style.ItemInnerSpacing = ImVec2(8.0F * dpi_scale, 6.0F * dpi_scale);
    style.ScrollbarSize = 12.0F * dpi_scale;
    style.WindowRounding = 0.0F;
    style.ChildRounding = rounding;
    style.FrameRounding = rounding;
    style.PopupRounding = rounding;
    style.GrabRounding = rounding;
    style.TabRounding = rounding;
    style.WindowBorderSize = 0.0F;
    style.ChildBorderSize = 0.0F;
    style.FrameBorderSize = 0.0F;

    ImVec4* colors = style.Colors;
    colors[ImGuiCol_Text] = palette.text_primary;
    colors[ImGuiCol_TextDisabled] = palette.text_disabled;
    colors[ImGuiCol_WindowBg] = palette.window_bg;
    colors[ImGuiCol_ChildBg] = palette.window_bg;
    colors[ImGuiCol_PopupBg] = palette.panel_bg;
    colors[ImGuiCol_Border] = palette.border;
    colors[ImGuiCol_FrameBg] = mode == ThemeMode::Dark ? Rgba(80, 80, 80) : Rgba(235, 235, 235);
    colors[ImGuiCol_FrameBgHovered] = palette.panel_hover;
    colors[ImGuiCol_FrameBgActive] = WithAlpha(palette.accent, 0.35F);
    colors[ImGuiCol_TitleBg] = palette.sidebar_bg;
    colors[ImGuiCol_TitleBgActive] = palette.sidebar_bg;
    colors[ImGuiCol_CheckMark] = palette.accent;
    colors[ImGuiCol_SliderGrab] = palette.accent;
    colors[ImGuiCol_SliderGrabActive] = palette.accent_light;
    colors[ImGuiCol_Button] = palette.accent;
    colors[ImGuiCol_ButtonHovered] = palette.accent_light;
    colors[ImGuiCol_ButtonActive] = palette.accent_dark;
    colors[ImGuiCol_Header] = WithAlpha(palette.accent, 0.22F);
    colors[ImGuiCol_HeaderHovered] = WithAlpha(palette.accent, 0.35F);
    colors[ImGuiCol_HeaderActive] = WithAlpha(palette.accent, 0.45F);
    colors[ImGuiCol_Separator] = palette.border;
    colors[ImGuiCol_Tab] = palette.panel_bg;
    colors[ImGuiCol_TabHovered] = palette.panel_hover;
    colors[ImGuiCol_TabSelected] = WithAlpha(palette.accent, 0.45F);
    colors[ImGuiCol_NavHighlight] = palette.accent;
}

ImU32 Theme::Color(SystemColor color, float alpha) const
{
    switch (color) {
    case SystemColor::Success:
        return ImGui::ColorConvertFloat4ToU32(WithAlpha(palette.success, alpha));
    case SystemColor::Warning:
        return ImGui::ColorConvertFloat4ToU32(WithAlpha(palette.warning, alpha));
    case SystemColor::Error:
        return ImGui::ColorConvertFloat4ToU32(WithAlpha(palette.error, alpha));
    case SystemColor::Info:
    default:
        return ImGui::ColorConvertFloat4ToU32(WithAlpha(palette.info, alpha));
    }
}

ImU32 Theme::Accent(float alpha) const
{
    return ImGui::ColorConvertFloat4ToU32(WithAlpha(palette.accent, alpha));
}

ThemeManager::ThemeManager(Theme theme)
    : theme_(theme)
{
}

void ThemeManager::SetMode(ThemeMode mode)
{
    if (theme_.mode != mode) {
        theme_.mode = mode;
        Rebuild();
    }
}

void ThemeManager::SetAccent(AccentColor accent)
{
    if (theme_.accent != accent) {
        theme_.accent = accent;
        Rebuild();
    }
}

void ThemeManager::SetDpiScale(float dpi_scale)
{
    dpi_scale = std::clamp(dpi_scale, 0.5F, 3.0F);
    if (theme_.dpi_scale != dpi_scale) {
        theme_.dpi_scale = dpi_scale;
        Rebuild();
    }
}

void ThemeManager::SetTheme(Theme theme)
{
    theme_ = theme;
}

void ThemeManager::Apply() const
{
    theme_.ApplyToImGuiStyle();
}

const Theme& ThemeManager::Current() const noexcept
{
    return theme_;
}

Theme& ThemeManager::Current() noexcept
{
    return theme_;
}

ThemeMode ThemeManager::Mode() const noexcept
{
    return theme_.mode;
}

AccentColor ThemeManager::AccentColorValue() const noexcept
{
    return theme_.accent;
}

float ThemeManager::DpiScale() const noexcept
{
    return theme_.dpi_scale;
}

void ThemeManager::Rebuild()
{
    theme_ = Theme::Make(theme_.mode, theme_.accent, theme_.dpi_scale);
}

std::string_view ToString(ThemeMode mode)
{
    return mode == ThemeMode::Light ? "light" : "dark";
}

std::string_view ToString(AccentColor accent)
{
    switch (accent) {
    case AccentColor::Blue:
        return "blue";
    case AccentColor::Green:
        return "green";
    case AccentColor::Teal:
        return "teal";
    case AccentColor::Purple:
        return "purple";
    case AccentColor::Pink:
        return "pink";
    case AccentColor::Red:
        return "red";
    case AccentColor::Orange:
    default:
        return "orange";
    }
}

std::array<AccentColor, 7> AccentColors()
{
    return {
        AccentColor::Orange,
        AccentColor::Blue,
        AccentColor::Green,
        AccentColor::Teal,
        AccentColor::Purple,
        AccentColor::Pink,
        AccentColor::Red,
    };
}

} // namespace fluent_imgui
