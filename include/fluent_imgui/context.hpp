#pragma once

#include "fluent_imgui/animation.hpp"
#include "fluent_imgui/theme.hpp"
#include "fluent_imgui/toast.hpp"

namespace fluent_imgui {

struct ContextConfig {
    ThemeMode mode = ThemeMode::Dark;
    AccentColor accent = AccentColor::Orange;
    float dpi_scale = 1.0F;
    bool apply_style = true;
};

class Context {
public:
    explicit Context(ContextConfig config = {});

    void BeginFrame(float delta_time_seconds = -1.0F);
    void EndFrame();

    [[nodiscard]] ThemeManager& Themes() noexcept;
    [[nodiscard]] const ThemeManager& Themes() const noexcept;
    [[nodiscard]] AnimationStore& Animations() noexcept;
    [[nodiscard]] const AnimationStore& Animations() const noexcept;
    [[nodiscard]] ToastManager& Toasts() noexcept;
    [[nodiscard]] const ToastManager& Toasts() const noexcept;

private:
    ThemeManager themes_;
    AnimationStore animations_;
    ToastManager toasts_;
    bool apply_style_ = true;
};

} // namespace fluent_imgui
