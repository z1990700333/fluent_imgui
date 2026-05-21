#include "fluent_imgui/widgets.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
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

float MotionStep(float current, float target, float speed)
{
    const float dt = ImGui::GetCurrentContext() != nullptr ? std::clamp(ImGui::GetIO().DeltaTime, 0.0F, 0.25F) : 1.0F / 60.0F;
    if (speed <= 0.0F || dt <= 0.0F) {
        return target;
    }
    const float t = 1.0F - std::exp(-speed * dt);
    return current + (target - current) * std::clamp(t, 0.0F, 1.0F);
}

ImGuiID MotionKey(ImGuiID id, ImGuiID salt)
{
    return id ^ (salt * 0x9e3779b9U);
}

float MotionValue(ImGuiID id, ImGuiID salt, float target, float speed)
{
    ImGuiStorage* storage = ImGui::GetStateStorage();
    const ImGuiID key = MotionKey(id, salt);
    const float current = storage->GetFloat(key, target);
    const float next = MotionStep(current, std::clamp(target, 0.0F, 1.0F), speed);
    storage->SetFloat(key, next);
    return next;
}

ImVec2 ResolveItemSize(const char* label, const ImVec2& size)
{
    const ImGuiStyle& style = ImGui::GetStyle();
    const ImVec2 label_size = ImGui::CalcTextSize(label, nullptr, true);
    return ImVec2(
        size.x > 0.0F ? size.x : label_size.x + style.FramePadding.x * 2.0F,
        size.y > 0.0F ? size.y : ImGui::GetFrameHeight()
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

ImVec4 ButtonTextColor(ButtonVariant variant)
{
    return variant == ButtonVariant::Neutral ? ImGui::GetStyleColorVec4(ImGuiCol_Text) : ImVec4(1.0F, 1.0F, 1.0F, 1.0F);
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
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const ImVec2 item_size = ResolveItemSize(label, size);
    const ImGuiID id = ImGui::GetID(label);
    const bool clicked = ImGui::InvisibleButton(label, item_size);
    const bool hovered = ImGui::IsItemHovered();
    const bool active = ImGui::IsItemActive();

    const float hover_t = MotionValue(id, 1U, hovered ? 1.0F : 0.0F, 18.0F);
    const float press_t = MotionValue(id, 2U, active ? 1.0F : 0.0F, 28.0F);
    const ImVec2 offset(0.0F, press_t);
    const ImVec4 base = VariantColor(variant);
    const ImVec4 bg = Mix(Mix(base, ImVec4(1.0F, 1.0F, 1.0F, base.w), 0.10F * hover_t), ImVec4(0.0F, 0.0F, 0.0F, base.w), 0.08F * press_t);
    const ImVec4 text = Mix(ButtonTextColor(variant), ImVec4(1.0F, 1.0F, 1.0F, 1.0F), 0.12F * hover_t);

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    const float rounding = ImGui::GetStyle().FrameRounding;
    const ImVec2 button_min(pos.x + offset.x, pos.y + offset.y);
    const ImVec2 button_max(pos.x + item_size.x + offset.x, pos.y + item_size.y + offset.y);
    draw_list->AddRectFilled(button_min, button_max, ImGui::GetColorU32(bg), rounding);
    if (variant == ButtonVariant::Neutral || hover_t > 0.01F) {
        draw_list->AddRect(button_min, button_max, ImGui::GetColorU32(WithAlpha(ImGui::GetStyleColorVec4(ImGuiCol_Border), 0.35F + hover_t * 0.35F)), rounding);
    }

    const ImVec2 label_size = ImGui::CalcTextSize(label, nullptr, true);
    const ImVec2 text_pos(pos.x + (item_size.x - label_size.x) * 0.5F, pos.y + (item_size.y - label_size.y) * 0.5F);
    draw_list->AddText(ImVec2(text_pos.x + offset.x, text_pos.y + offset.y), ImGui::GetColorU32(text), label);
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
    const ImGuiID id = ImGui::GetID("##toggle");
    const bool clicked = ImGui::InvisibleButton("##toggle", ImVec2(width, height));
    if (clicked) {
        *value = !*value;
    }

    const bool hovered = ImGui::IsItemHovered();
    const bool active = ImGui::IsItemActive();
    const float value_t = MotionValue(id, 1U, *value ? 1.0F : 0.0F, 16.0F);
    const float hover_t = MotionValue(id, 2U, hovered ? 1.0F : 0.0F, 18.0F);
    const float press_t = MotionValue(id, 3U, active ? 1.0F : 0.0F, 28.0F);
    const ImVec4 off_color = Mix(ImGui::GetStyleColorVec4(ImGuiCol_FrameBg), ImGui::GetStyleColorVec4(ImGuiCol_FrameBgHovered), hover_t);
    const ImVec4 on_color = Mix(ImGui::GetStyleColorVec4(ImGuiCol_Button), ImGui::GetStyleColorVec4(ImGuiCol_ButtonHovered), hover_t);
    const ImU32 bg = ImGui::GetColorU32(Mix(off_color, on_color, value_t));
    const ImU32 knob = ImGui::GetColorU32(Mix(ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled), ImGui::GetStyleColorVec4(ImGuiCol_Text), 0.75F + 0.25F * value_t));
    const float radius = height * 0.5F;
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddRectFilled(pos, ImVec2(pos.x + width, pos.y + height), bg, radius);
    const float knob_radius = radius - 4.0F + press_t;
    const float knob_x = pos.x + radius + (width - height) * value_t;
    draw_list->AddCircleFilled(ImVec2(knob_x, pos.y + radius), knob_radius, knob);

    ImGui::PopID();
    return clicked;
}

bool InputText(const char* label, std::string* value, ImGuiInputTextFlags flags)
{
    if (value == nullptr) {
        return false;
    }
    const ImGuiID id = ImGui::GetID(label);
    const float focus_t = MotionValue(id, 1U, ImGui::IsItemActive() ? 1.0F : 0.0F, 18.0F);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, Mix(ImGui::GetStyleColorVec4(ImGuiCol_FrameBg), ImGui::GetStyleColorVec4(ImGuiCol_FrameBgActive), focus_t * 0.35F));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, Mix(ImGui::GetStyleColorVec4(ImGuiCol_FrameBgHovered), ImGui::GetStyleColorVec4(ImGuiCol_FrameBgActive), 0.18F));
    ImGui::PushStyleColor(ImGuiCol_Border, Mix(ImGui::GetStyleColorVec4(ImGuiCol_Border), ImGui::GetStyleColorVec4(ImGuiCol_Button), focus_t));
    const bool changed = ImGui::InputText(label, value, flags);
    const bool focused = ImGui::IsItemActive();
    MotionValue(id, 1U, focused ? 1.0F : 0.0F, 18.0F);
    ImGui::PopStyleColor(3);
    return changed;
}

bool Combo(const char* label, int* current_index, std::span<const std::string_view> items)
{
    if (current_index == nullptr || items.empty()) {
        return false;
    }

    *current_index = std::clamp(*current_index, 0, static_cast<int>(items.size()) - 1);
    bool changed = false;
    const ImGuiID id = ImGui::GetID(label);
    const std::string preview(items[static_cast<std::size_t>(*current_index)]);
    const float open_t = MotionValue(id, 1U, ImGui::IsPopupOpen(label) ? 1.0F : 0.0F, 18.0F);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, Mix(ImGui::GetStyleColorVec4(ImGuiCol_FrameBg), ImGui::GetStyleColorVec4(ImGuiCol_FrameBgHovered), open_t * 0.45F));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, Mix(ImGui::GetStyleColorVec4(ImGuiCol_HeaderHovered), ImGui::GetStyleColorVec4(ImGuiCol_ButtonHovered), 0.18F));
    if (ImGui::BeginCombo(label, preview.c_str())) {
        MotionValue(id, 1U, 1.0F, 18.0F);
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
    ImGui::PopStyleColor(2);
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
    const ImVec4 grab = ImGui::GetStyleColorVec4(ImGuiCol_SliderGrab);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, Mix(ImGui::GetStyleColorVec4(ImGuiCol_FrameBgHovered), grab, 0.12F));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, Mix(ImGui::GetStyleColorVec4(ImGuiCol_FrameBgActive), grab, 0.18F));
    ImGui::SetNextItemWidth(show_buttons ? -72.0F : 0.0F);
    changed |= ImGui::SliderFloat("##value", value, min, max, format);
    ImGui::PopStyleColor(3);
    if (show_buttons) {
        ImGui::SameLine();
        if (Button("-", ButtonVariant::Neutral, ImVec2(28.0F, 0.0F))) {
            *value = std::clamp(*value - step, min, max);
            changed = true;
        }
        ImGui::SameLine();
        if (Button("+", ButtonVariant::Neutral, ImVec2(28.0F, 0.0F))) {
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
    const ImVec4 grab = ImGui::GetStyleColorVec4(ImGuiCol_SliderGrab);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, Mix(ImGui::GetStyleColorVec4(ImGuiCol_FrameBgHovered), grab, 0.12F));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, Mix(ImGui::GetStyleColorVec4(ImGuiCol_FrameBgActive), grab, 0.18F));
    ImGui::SetNextItemWidth(show_buttons ? -72.0F : 0.0F);
    changed |= ImGui::SliderInt("##value", value, min, max, format);
    ImGui::PopStyleColor(3);
    if (show_buttons) {
        ImGui::SameLine();
        if (Button("-", ButtonVariant::Neutral, ImVec2(28.0F, 0.0F))) {
            *value = std::clamp(*value - step, min, max);
            changed = true;
        }
        ImGui::SameLine();
        if (Button("+", ButtonVariant::Neutral, ImVec2(28.0F, 0.0F))) {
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
    const float width = fill_width ? ImGui::GetContentRegionAvail().x / static_cast<float>(tabs.size()) : 0.0F;
    const float height = ImGui::GetFrameHeight();
    ImDrawList* draw_list = ImGui::GetWindowDrawList();

    for (std::size_t i = 0; i < tabs.size(); ++i) {
        if (i > 0) {
            ImGui::SameLine();
        }
        const bool selected = *active_index == static_cast<int>(i);
        const std::string tab(tabs[i]);
        const ImVec2 tab_size(width > 0.0F ? width : ImGui::CalcTextSize(tab.c_str()).x + ImGui::GetStyle().FramePadding.x * 2.0F, height);
        const ImVec2 pos = ImGui::GetCursorScreenPos();
        const ImGuiID tab_id = ImGui::GetID(tab.c_str());
        if (ImGui::InvisibleButton(tab.c_str(), tab_size)) {
            *active_index = static_cast<int>(i);
            changed = true;
        }
        const float hover_t = MotionValue(tab_id, 1U, ImGui::IsItemHovered() ? 1.0F : 0.0F, 18.0F);
        const float selected_t = MotionValue(tab_id, 2U, selected ? 1.0F : 0.0F, 14.0F);
        if (hover_t > 0.01F || selected_t > 0.01F) {
            draw_list->AddRectFilled(pos, ImVec2(pos.x + tab_size.x, pos.y + tab_size.y), ImGui::GetColorU32(WithAlpha(ImGui::GetStyleColorVec4(ImGuiCol_HeaderHovered), hover_t * 0.25F + selected_t * 0.16F)), ImGui::GetStyle().FrameRounding);
        }
        const ImVec2 label_size = ImGui::CalcTextSize(tab.c_str());
        const ImVec4 color = Mix(ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled), ImGui::GetStyleColorVec4(ImGuiCol_Text), std::max(hover_t * 0.45F, selected_t));
        draw_list->AddText(ImVec2(pos.x + (tab_size.x - label_size.x) * 0.5F, pos.y + (tab_size.y - label_size.y) * 0.5F), ImGui::GetColorU32(color), tab.c_str());
        if (selected_t > 0.01F) {
            const float line_width = tab_size.x * selected_t;
            const float line_x = pos.x + (tab_size.x - line_width) * 0.5F;
            draw_list->AddRectFilled(ImVec2(line_x, pos.y + tab_size.y - 3.0F), ImVec2(line_x + line_width, pos.y + tab_size.y), ImGui::GetColorU32(ImGuiCol_Button), 1.0F);
        }
    }
    ImGui::PopID();
    return changed;
}

void ProgressBar(float fraction, const ImVec2& size, const char* overlay)
{
    const float width = size.x > 0.0F ? size.x : ImGui::GetContentRegionAvail().x;
    const float height = size.y > 0.0F ? size.y : ImGui::GetFrameHeight();
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const ImGuiID id = ImGui::GetID(overlay != nullptr ? overlay : "##fluent_progress");
    ImGui::Dummy(ImVec2(width, height));
    const float value_t = MotionValue(id, 1U, std::clamp(fraction, 0.0F, 1.0F), 16.0F);
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddRectFilled(pos, ImVec2(pos.x + width, pos.y + height), ImGui::GetColorU32(ImGuiCol_FrameBg), height * 0.5F);
    draw_list->AddRectFilled(pos, ImVec2(pos.x + width * value_t, pos.y + height), ImGui::GetColorU32(ImGuiCol_Button), height * 0.5F);
    if (overlay != nullptr && overlay[0] != '\0') {
        const ImVec2 label_size = ImGui::CalcTextSize(overlay);
        draw_list->AddText(ImVec2(pos.x + (width - label_size.x) * 0.5F, pos.y + (height - label_size.y) * 0.5F), ImGui::GetColorU32(ImGuiCol_Text), overlay);
    }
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

    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const float width = ImGui::GetContentRegionAvail().x;
    constexpr float height = 44.0F;
    const ImGuiID id = ImGui::GetID(text);
    ImGui::InvisibleButton(text, ImVec2(width, height));
    const float hover_t = MotionValue(id, 1U, ImGui::IsItemHovered() ? 1.0F : 0.0F, 18.0F);
    const ImVec4 color = SystemColorValue(type);
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddRectFilled(pos, ImVec2(pos.x + width, pos.y + height), ImGui::GetColorU32(WithAlpha(Mix(ImGui::GetStyleColorVec4(ImGuiCol_FrameBg), color, 0.18F + hover_t * 0.05F), 1.0F)), ImGui::GetStyle().FrameRounding);
    draw_list->AddRectFilled(pos, ImVec2(pos.x + 4.0F, pos.y + height), ImGui::GetColorU32(color), ImGui::GetStyle().FrameRounding);
    draw_list->AddText(ImVec2(pos.x + 14.0F, pos.y + 14.0F), ImGui::GetColorU32(ImGuiCol_Text), text);
    if (open != nullptr) {
        ImGui::SetCursorScreenPos(ImVec2(pos.x + width - 34.0F, pos.y + 8.0F));
        if (Button("x", ButtonVariant::Neutral, ImVec2(26.0F, 26.0F))) {
            *open = false;
        }
        ImGui::SetCursorScreenPos(ImVec2(pos.x, pos.y + height + ImGui::GetStyle().ItemSpacing.y));
    }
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
    const ImGuiID motion_id = ImGui::GetID(id);
    const float open_t = MotionValue(motion_id, 1U, open != nullptr && *open ? 1.0F : 0.0F, 18.0F);
    ImGui::SetNextWindowBgAlpha(0.94F * std::clamp(open_t, 0.0F, 1.0F));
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
