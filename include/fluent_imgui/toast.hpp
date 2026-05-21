#pragma once

#include <string>
#include <vector>

#include <imgui.h>

#include "fluent_imgui/theme.hpp"

namespace fluent_imgui {

enum class ToastType {
    Info,
    Success,
    Warning,
    Error
};

struct Toast {
    ToastType type = ToastType::Info;
    std::string title;
    std::string message;
    float duration_seconds = 3.0F;
    float age_seconds = 0.0F;
};

class ToastManager {
public:
    void Show(ToastType type, std::string title, std::string message = {}, float duration_seconds = 3.0F);
    void Tick(float delta_time_seconds);
    void Render(const Theme& theme, const ImVec2& anchor = ImVec2(-16.0F, 16.0F));
    void Clear();

    [[nodiscard]] std::size_t Count() const noexcept;
    [[nodiscard]] bool Empty() const noexcept;

private:
    std::vector<Toast> toasts_;
};

} // namespace fluent_imgui
