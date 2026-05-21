#pragma once

#include <functional>

#include <imgui.h>

namespace fluent_imgui {

struct PanelOptions {
    float height = 0.0F;
    bool border = false;
    ImGuiWindowFlags flags = ImGuiWindowFlags_None;
};

bool BeginPanel(const char* title, PanelOptions options = {});
void EndPanel();

bool BeginSidebar(const char* id, float width);
void EndSidebar();

bool NavItem(const char* label, const char* icon, bool selected, const ImVec2& size = ImVec2(0.0F, 42.0F));

bool BeginResponsiveColumns(const char* id, int count, float spacing = 8.0F);
void NextColumn();
void EndResponsiveColumns();

void SettingRow(
    const char* icon,
    const char* title,
    const char* subtitle,
    const std::function<void()>& trailing = {}
);

} // namespace fluent_imgui
