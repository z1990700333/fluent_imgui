#include "fluent_imgui/context.hpp"

#include <algorithm>

namespace fluent_imgui {

Context::Context(ContextConfig config)
    : themes_(Theme::Make(config.mode, config.accent, config.dpi_scale)),
      apply_style_(config.apply_style)
{
}

void Context::BeginFrame(float delta_time_seconds)
{
    if (delta_time_seconds < 0.0F && ImGui::GetCurrentContext() != nullptr) {
        delta_time_seconds = ImGui::GetIO().DeltaTime;
    }
    if (delta_time_seconds < 0.0F) {
        delta_time_seconds = 1.0F / 60.0F;
    }

    if (apply_style_) {
        themes_.Apply();
    }

    animations_.BeginFrame(std::clamp(delta_time_seconds, 0.0F, 0.25F));
    toasts_.Tick(std::clamp(delta_time_seconds, 0.0F, 0.25F));
}

void Context::EndFrame()
{
    animations_.EndFrame();
}

ThemeManager& Context::Themes() noexcept
{
    return themes_;
}

const ThemeManager& Context::Themes() const noexcept
{
    return themes_;
}

AnimationStore& Context::Animations() noexcept
{
    return animations_;
}

const AnimationStore& Context::Animations() const noexcept
{
    return animations_;
}

ToastManager& Context::Toasts() noexcept
{
    return toasts_;
}

const ToastManager& Context::Toasts() const noexcept
{
    return toasts_;
}

} // namespace fluent_imgui
