#include "fluent_imgui/toast.hpp"

#include <algorithm>
#include <cmath>

namespace fluent_imgui {
namespace {

SystemColor ToSystemColor(ToastType type)
{
    switch (type) {
    case ToastType::Success:
        return SystemColor::Success;
    case ToastType::Warning:
        return SystemColor::Warning;
    case ToastType::Error:
        return SystemColor::Error;
    case ToastType::Info:
    default:
        return SystemColor::Info;
    }
}

float EaseOutCubic(float value)
{
    const float t = std::clamp(value, 0.0F, 1.0F);
    return 1.0F - std::pow(1.0F - t, 3.0F);
}

} // namespace

void ToastManager::Show(ToastType type, std::string title, std::string message, float duration_seconds)
{
    Toast toast;
    toast.type = type;
    toast.title = std::move(title);
    toast.message = std::move(message);
    toast.duration_seconds = std::max(0.5F, duration_seconds);
    toasts_.push_back(std::move(toast));
}

void ToastManager::Tick(float delta_time_seconds)
{
    for (Toast& toast : toasts_) {
        toast.age_seconds += std::max(0.0F, delta_time_seconds);
    }

    std::erase_if(toasts_, [](const Toast& toast) {
        return toast.age_seconds >= toast.duration_seconds;
    });
}

void ToastManager::Render(const Theme& theme, const ImVec2& anchor)
{
    if (ImGui::GetCurrentContext() == nullptr || toasts_.empty()) {
        return;
    }

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImVec2 position = viewport->WorkPos;
    position.x += anchor.x < 0.0F ? viewport->WorkSize.x + anchor.x : anchor.x;
    position.y += anchor.y < 0.0F ? viewport->WorkSize.y + anchor.y : anchor.y;

    float y_offset = 0.0F;
    for (std::size_t i = 0; i < toasts_.size(); ++i) {
        const Toast& toast = toasts_[i];
        const float remaining = std::max(0.0F, toast.duration_seconds - toast.age_seconds);
        const float in_t = EaseOutCubic(toast.age_seconds / 0.18F);
        const float out_t = std::clamp(remaining / 0.18F, 0.0F, 1.0F);
        const float fade = std::min(in_t, out_t);
        const float slide = (1.0F - in_t) * 18.0F;
        const ImVec2 toast_pos(position.x + (anchor.x < 0.0F ? slide : -slide), position.y + y_offset);

        ImGui::SetNextWindowPos(toast_pos, ImGuiCond_Always, ImVec2(anchor.x < 0.0F ? 1.0F : 0.0F, 0.0F));
        ImGui::SetNextWindowSize(ImVec2(360.0F * theme.dpi_scale, 0.0F), ImGuiCond_Always);
        ImGui::SetNextWindowBgAlpha(0.94F * fade);

        const ImGuiWindowFlags flags =
            ImGuiWindowFlags_NoDecoration |
            ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoFocusOnAppearing |
            ImGuiWindowFlags_NoNav |
            ImGuiWindowFlags_NoMove;

        const ImU32 stripe = theme.Color(ToSystemColor(toast.type), fade);
        const std::string window_name = "##fluent_imgui_toast_" + std::to_string(i);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0F, 12.0F));
        if (ImGui::Begin(window_name.c_str(), nullptr, flags)) {
            const ImVec2 min = ImGui::GetWindowPos();
            const ImVec2 max(min.x + 4.0F, min.y + ImGui::GetWindowHeight());
            ImGui::GetWindowDrawList()->AddRectFilled(min, max, stripe, theme.rounding);
            ImGui::Indent(8.0F);
            ImGui::TextUnformatted(toast.title.c_str());
            if (!toast.message.empty()) {
                ImGui::TextWrapped("%s", toast.message.c_str());
            }
            ImGui::Unindent(8.0F);
            y_offset += ImGui::GetWindowHeight() + 8.0F;
        }
        ImGui::End();
        ImGui::PopStyleVar();
    }
}

void ToastManager::Clear()
{
    toasts_.clear();
}

std::size_t ToastManager::Count() const noexcept
{
    return toasts_.size();
}

bool ToastManager::Empty() const noexcept
{
    return toasts_.empty();
}

} // namespace fluent_imgui
