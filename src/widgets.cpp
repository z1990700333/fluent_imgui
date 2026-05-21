#include "fluent_imgui/widgets.hpp"

#include <algorithm>
#include <cmath>
#include <string>

#include <misc/cpp/imgui_stdlib.h>

namespace fluent_imgui {
namespace {

ImVec4 WithAlpha(ImVec4 color, float alpha)
{
    color.w *= std::clamp(alpha, 0.0F, 1.0F);
    return color;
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

ImVec4 VariantColor(ButtonVariant variant)
{
    switch (variant) {
    case ButtonVariant::Neutral:
        return ImGui::GetStyleColorVec4(ImGuiCol_FrameBg);
    case ButtonVariant::Success:
        return ImVec4(0.06F, 0.54F, 0.22F, 1.0F);
    case ButtonVariant::Warning:
        return ImVec4(0.72F, 0.48F, 0.0F, 1.0F);
    case ButtonVariant::Danger:
        return ImVec4(0.82F, 0.18F, 0.15F, 1.0F);
    case ButtonVariant::Accent:
    case ButtonVariant::Primary:
    default:
        return ImGui::GetStyleColorVec4(ImGuiCol_Button);
    }
}

void PushButtonVariant(ButtonVariant variant)
{
    const ImVec4 base = VariantColor(variant);
    ImGui::PushStyleColor(ImGuiCol_Button, base);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Mix(base, ImVec4(1.0F, 1.0F, 1.0F, 1.0F), 0.16F));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, Mix(base, ImVec4(0.0F, 0.0F, 0.0F, 1.0F), 0.16F));
}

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

ImVec4 SystemColorValue(ToastType type)
{
    switch (ToSystemColor(type)) {
    case SystemColor::Success:
        return ImVec4(0.06F, 0.54F, 0.22F, 1.0F);
    case SystemColor::Warning:
        return ImVec4(0.72F, 0.48F, 0.0F, 1.0F);
    case SystemColor::Error:
        return ImVec4(0.82F, 0.18F, 0.15F, 1.0F);
    case SystemColor::Info:
    default:
        return ImVec4(0.0F, 0.47F, 0.83F, 1.0F);
    }
}

} // namespace

bool Button(const char* label, ButtonVariant variant, const ImVec2& size)
{
    PushButtonVariant(variant);
    const bool clicked = ImGui::Button(label, size);
    ImGui::PopStyleColor(3);
    return clicked;
}

bool IconButton(const char* icon, const char* label, ButtonVariant variant, const ImVec2& size)
{
    const std::string text = icon != nullptr && icon[0] != '\0'
        ? std::string(icon) + "  " + label
        : std::string(label);
    return Button(text.c_str(), variant, size);
}

bool Toggle(const char* label, bool* value)
{
    if (value == nullptr) {
        return false;
    }

    ImGui::PushID(label);
    ImGui::TextUnformatted(label);
    ImGui::SameLine();

    const float height = ImGui::GetFrameHeight();
    const float width = height * 1.8F;
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const bool clicked = ImGui::InvisibleButton("##toggle", ImVec2(width, height));
    if (clicked) {
        *value = !*value;
    }

    const bool hovered = ImGui::IsItemHovered();
    const ImVec4 off_color = ImGui::GetStyleColorVec4(hovered ? ImGuiCol_FrameBgHovered : ImGuiCol_FrameBg);
    const ImVec4 on_color = ImGui::GetStyleColorVec4(hovered ? ImGuiCol_ButtonHovered : ImGuiCol_Button);
    const ImU32 bg = ImGui::GetColorU32(*value ? on_color : off_color);
    const ImU32 knob = ImGui::GetColorU32(ImGuiCol_Text);
    const float radius = height * 0.5F;
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddRectFilled(pos, ImVec2(pos.x + width, pos.y + height), bg, radius);
    const float knob_radius = radius - 4.0F;
    const float knob_x = *value ? pos.x + width - radius : pos.x + radius;
    draw_list->AddCircleFilled(ImVec2(knob_x, pos.y + radius), knob_radius, knob);

    ImGui::PopID();
    return clicked;
}

bool InputText(const char* label, std::string* value, ImGuiInputTextFlags flags)
{
    if (value == nullptr) {
        return false;
    }
    return ImGui::InputText(label, value, flags);
}

bool Combo(const char* label, int* current_index, std::span<const std::string_view> items)
{
    if (current_index == nullptr || items.empty()) {
        return false;
    }

    *current_index = std::clamp(*current_index, 0, static_cast<int>(items.size()) - 1);
    bool changed = false;
    const std::string preview(items[static_cast<std::size_t>(*current_index)]);
    if (ImGui::BeginCombo(label, preview.c_str())) {
        for (std::size_t i = 0; i < items.size(); ++i) {
            const bool selected = *current_index == static_cast<int>(i);
            const std::string item(items[i]);
            if (ImGui::Selectable(item.c_str(), selected)) {
                *current_index = static_cast<int>(i);
                changed = true;
            }
            if (selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
    return changed;
}

bool SliderFloat(const char* label, float* value, float min, float max, const char* format, bool show_buttons, float step)
{
    if (value == nullptr) {
        return false;
    }

    bool changed = false;
    ImGui::PushID(label);
    ImGui::TextUnformatted(label);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(show_buttons ? -72.0F : 0.0F);
    changed |= ImGui::SliderFloat("##value", value, min, max, format);
    if (show_buttons) {
        ImGui::SameLine();
        if (ImGui::SmallButton("-")) {
            *value = std::clamp(*value - step, min, max);
            changed = true;
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("+")) {
            *value = std::clamp(*value + step, min, max);
            changed = true;
        }
    }
    ImGui::PopID();
    return changed;
}

bool SliderInt(const char* label, int* value, int min, int max, const char* format, bool show_buttons, int step)
{
    if (value == nullptr) {
        return false;
    }

    bool changed = false;
    ImGui::PushID(label);
    ImGui::TextUnformatted(label);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(show_buttons ? -72.0F : 0.0F);
    changed |= ImGui::SliderInt("##value", value, min, max, format);
    if (show_buttons) {
        ImGui::SameLine();
        if (ImGui::SmallButton("-")) {
            *value = std::clamp(*value - step, min, max);
            changed = true;
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("+")) {
            *value = std::clamp(*value + step, min, max);
            changed = true;
        }
    }
    ImGui::PopID();
    return changed;
}

bool StepperInt(const char* label, int* value, int step, int min, int max)
{
    if (value == nullptr) {
        return false;
    }
    bool changed = false;
    ImGui::PushID(label);
    ImGui::TextUnformatted(label);
    ImGui::SameLine();
    if (ImGui::SmallButton("-")) {
        *value = std::clamp(*value - step, min, max);
        changed = true;
    }
    ImGui::SameLine();
    ImGui::SetNextItemWidth(92.0F);
    changed |= ImGui::InputInt("##value", value);
    *value = std::clamp(*value, min, max);
    ImGui::SameLine();
    if (ImGui::SmallButton("+")) {
        *value = std::clamp(*value + step, min, max);
        changed = true;
    }
    ImGui::PopID();
    return changed;
}

bool StepperFloat(const char* label, float* value, float step, float min, float max, const char* format)
{
    if (value == nullptr) {
        return false;
    }
    bool changed = false;
    ImGui::PushID(label);
    ImGui::TextUnformatted(label);
    ImGui::SameLine();
    if (ImGui::SmallButton("-")) {
        *value = std::clamp(*value - step, min, max);
        changed = true;
    }
    ImGui::SameLine();
    ImGui::SetNextItemWidth(92.0F);
    changed |= ImGui::InputFloat("##value", value, step, step * 10.0F, format);
    *value = std::clamp(*value, min, max);
    ImGui::SameLine();
    if (ImGui::SmallButton("+")) {
        *value = std::clamp(*value + step, min, max);
        changed = true;
    }
    ImGui::PopID();
    return changed;
}

bool RadioGroup(const char* label, int* current_index, std::span<const std::string_view> items, bool horizontal)
{
    if (current_index == nullptr || items.empty()) {
        return false;
    }
    bool changed = false;
    ImGui::PushID(label);
    ImGui::TextUnformatted(label);
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (horizontal && i > 0) {
            ImGui::SameLine();
        }
        const std::string item(items[i]);
        if (ImGui::RadioButton(item.c_str(), *current_index == static_cast<int>(i))) {
            *current_index = static_cast<int>(i);
            changed = true;
        }
    }
    ImGui::PopID();
    return changed;
}

bool Tabs(const char* id, int* active_index, std::span<const std::string_view> tabs, bool fill_width)
{
    if (active_index == nullptr || tabs.empty()) {
        return false;
    }

    bool changed = false;
    ImGui::PushID(id);
    const float width = fill_width
        ? ImGui::GetContentRegionAvail().x / static_cast<float>(tabs.size())
        : 0.0F;

    for (std::size_t i = 0; i < tabs.size(); ++i) {
        if (i > 0) {
            ImGui::SameLine();
        }
        const bool selected = *active_index == static_cast<int>(i);
        if (selected) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_HeaderActive));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::GetStyleColorVec4(ImGuiCol_HeaderActive));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImGui::GetStyleColorVec4(ImGuiCol_HeaderActive));
        }
        const std::string tab(tabs[i]);
        if (ImGui::Button(tab.c_str(), ImVec2(width, 0.0F))) {
            *active_index = static_cast<int>(i);
            changed = true;
        }
        if (selected) {
            ImGui::PopStyleColor(3);
        }
    }
    ImGui::PopID();
    return changed;
}

void ProgressBar(float fraction, const ImVec2& size, const char* overlay)
{
    ImGui::ProgressBar(std::clamp(fraction, 0.0F, 1.0F), size, overlay);
}

void IndeterminateProgressBar(const char* id, const ImVec2& size)
{
    ImGui::PushID(id);
    const float width = size.x > 0.0F ? size.x : ImGui::GetContentRegionAvail().x;
    const float height = size.y > 0.0F ? size.y : 4.0F;
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("##indeterminate", ImVec2(width, height));

    const float phase = static_cast<float>(std::fmod(ImGui::GetTime() * 0.65, 1.0));
    const float segment = width * 0.28F;
    const float x0 = pos.x + (width + segment) * phase - segment;
    const float x1 = std::min(pos.x + width, x0 + segment);
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddRectFilled(pos, ImVec2(pos.x + width, pos.y + height), ImGui::GetColorU32(ImGuiCol_FrameBg), height * 0.5F);
    draw_list->AddRectFilled(ImVec2(std::max(pos.x, x0), pos.y), ImVec2(x1, pos.y + height), ImGui::GetColorU32(ImGuiCol_Button), height * 0.5F);
    ImGui::PopID();
}

void InfoBar(const char* text, ToastType type, bool* open)
{
    if (open != nullptr && !*open) {
        return;
    }

    const ImVec4 color = SystemColorValue(type);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, WithAlpha(color, 0.18F));
    ImGui::PushStyleColor(ImGuiCol_Border, WithAlpha(color, 0.8F));
    ImGui::BeginChild(text, ImVec2(0.0F, 44.0F), true, ImGuiWindowFlags_NoScrollbar);
    ImGui::TextWrapped("%s", text);
    if (open != nullptr) {
        ImGui::SameLine();
        if (ImGui::SmallButton("x")) {
            *open = false;
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleColor(2);
}

void Tooltip(const char* text)
{
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort)) {
        ImGui::BeginTooltip();
        ImGui::TextWrapped("%s", text);
        ImGui::EndTooltip();
    }
}

bool BeginDialog(const char* id, const char* title, bool* open, const ImVec2& size)
{
    if (open != nullptr && *open) {
        ImGui::OpenPopup(id);
    }
    ImGui::SetNextWindowSize(size, ImGuiCond_Appearing);
    const bool visible = ImGui::BeginPopupModal(id, open, ImGuiWindowFlags_AlwaysAutoResize);
    if (visible) {
        if (title != nullptr && title[0] != '\0') {
            ImGui::TextUnformatted(title);
            ImGui::Separator();
        }
    }
    return visible;
}

void EndDialog()
{
    ImGui::EndPopup();
}

} // namespace fluent_imgui
