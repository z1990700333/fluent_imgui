#pragma once

#include <span>
#include <string>
#include <string_view>

#include <imgui.h>

#include "fluent_imgui/toast.hpp"

namespace fluent_imgui {

enum class ButtonVariant {
    Primary,
    Neutral,
    Success,
    Warning,
    Danger,
    Accent
};

bool Button(const char* label, ButtonVariant variant = ButtonVariant::Primary, const ImVec2& size = ImVec2(0.0F, 0.0F));
bool IconButton(
    const char* icon,
    const char* label,
    ButtonVariant variant = ButtonVariant::Primary,
    const ImVec2& size = ImVec2(0.0F, 0.0F)
);
bool Toggle(const char* label, bool* value);
bool InputText(const char* label, std::string* value, ImGuiInputTextFlags flags = ImGuiInputTextFlags_None);
bool Combo(const char* label, int* current_index, std::span<const std::string_view> items);
bool SliderFloat(
    const char* label,
    float* value,
    float min,
    float max,
    const char* format = "%.3f",
    bool show_buttons = false,
    float step = 0.1F
);
bool SliderInt(
    const char* label,
    int* value,
    int min,
    int max,
    const char* format = "%d",
    bool show_buttons = false,
    int step = 1
);
bool StepperInt(const char* label, int* value, int step, int min, int max);
bool StepperFloat(const char* label, float* value, float step, float min, float max, const char* format = "%.2f");
bool RadioGroup(const char* label, int* current_index, std::span<const std::string_view> items, bool horizontal = true);
bool Tabs(const char* id, int* active_index, std::span<const std::string_view> tabs, bool fill_width = true);
void ProgressBar(float fraction, const ImVec2& size = ImVec2(0.0F, 0.0F), const char* overlay = nullptr);
void IndeterminateProgressBar(const char* id, const ImVec2& size = ImVec2(0.0F, 4.0F));
void InfoBar(const char* text, ToastType type = ToastType::Info, bool* open = nullptr);
void Tooltip(const char* text);
bool BeginDialog(const char* id, const char* title, bool* open, const ImVec2& size = ImVec2(420.0F, 0.0F));
void EndDialog();

} // namespace fluent_imgui
