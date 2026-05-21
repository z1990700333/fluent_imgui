#pragma once

#include <array>
#include <string_view>

#include <imgui.h>

namespace fluent_imgui {

enum class ThemeMode {
    Dark,
    Light
};

enum class AccentColor {
    Orange,
    Blue,
    Green,
    Teal,
    Purple,
    Pink,
    Red
};

enum class SystemColor {
    Info,
    Success,
    Warning,
    Error
};

struct ThemePalette {
    ImVec4 window_bg{};
    ImVec4 sidebar_bg{};
    ImVec4 panel_bg{};
    ImVec4 panel_hover{};
    ImVec4 text_primary{};
    ImVec4 text_secondary{};
    ImVec4 text_disabled{};
    ImVec4 border{};
    ImVec4 accent{};
    ImVec4 accent_light{};
    ImVec4 accent_dark{};
    ImVec4 success{};
    ImVec4 warning{};
    ImVec4 error{};
    ImVec4 info{};
};

struct Theme {
    ThemeMode mode = ThemeMode::Dark;
    AccentColor accent = AccentColor::Orange;
    float dpi_scale = 1.0F;
    float rounding = 6.0F;
    ThemePalette palette{};

    static Theme Make(ThemeMode mode, AccentColor accent, float dpi_scale = 1.0F);
    void ApplyToImGuiStyle() const;

    [[nodiscard]] ImU32 Color(SystemColor color, float alpha = 1.0F) const;
    [[nodiscard]] ImU32 Accent(float alpha = 1.0F) const;
};

class ThemeManager {
public:
    explicit ThemeManager(Theme theme = Theme::Make(ThemeMode::Dark, AccentColor::Orange));

    void SetMode(ThemeMode mode);
    void SetAccent(AccentColor accent);
    void SetDpiScale(float dpi_scale);
    void SetTheme(Theme theme);
    void Apply() const;

    [[nodiscard]] const Theme& Current() const noexcept;
    [[nodiscard]] Theme& Current() noexcept;
    [[nodiscard]] ThemeMode Mode() const noexcept;
    [[nodiscard]] AccentColor AccentColorValue() const noexcept;
    [[nodiscard]] float DpiScale() const noexcept;

private:
    void Rebuild();

    Theme theme_;
};

std::string_view ToString(ThemeMode mode);
std::string_view ToString(AccentColor accent);
std::array<AccentColor, 7> AccentColors();

} // namespace fluent_imgui
