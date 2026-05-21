#include "fluent_imgui/layout.hpp"

#include <algorithm>
#include <string>

namespace fluent_imgui {
namespace {

ImVec4 SelectedColor(float alpha)
{
    ImVec4 color = ImGui::GetStyleColorVec4(ImGuiCol_Button);
    color.w = alpha;
    return color;
}

} // namespace

bool BeginPanel(const char* title, PanelOptions options)
{
    const ImGuiWindowFlags flags = options.flags | ImGuiWindowFlags_NoScrollbar;
    const bool open = ImGui::BeginChild(title, ImVec2(0.0F, options.height), options.border, flags);
    ImGui::TextUnformatted(title);
    ImGui::Separator();
    return open;
}

void EndPanel()
{
    ImGui::EndChild();
}

bool BeginSidebar(const char* id, float width)
{
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetStyleColorVec4(ImGuiCol_TitleBg));
    return ImGui::BeginChild(id, ImVec2(width, 0.0F), false, ImGuiWindowFlags_NoScrollbar);
}

void EndSidebar()
{
    ImGui::EndChild();
    ImGui::PopStyleColor();
}

bool NavItem(const char* label, const char* icon, bool selected, const ImVec2& size)
{
    const std::string text = icon != nullptr && icon[0] != '\0'
        ? std::string(icon) + "  " + label
        : std::string(label);

    if (selected) {
        ImGui::PushStyleColor(ImGuiCol_Header, SelectedColor(0.55F));
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, SelectedColor(0.65F));
        ImGui::PushStyleColor(ImGuiCol_HeaderActive, SelectedColor(0.75F));
    }

    const bool clicked = ImGui::Selectable(text.c_str(), selected, ImGuiSelectableFlags_None, size);

    if (selected) {
        ImGui::PopStyleColor(3);
    }
    return clicked;
}

bool BeginResponsiveColumns(const char* id, int count, float spacing)
{
    count = std::max(1, count);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(spacing, ImGui::GetStyle().ItemSpacing.y));
    ImGui::BeginGroup();
    ImGui::Columns(count, id, false);
    return true;
}

void NextColumn()
{
    ImGui::NextColumn();
}

void EndResponsiveColumns()
{
    ImGui::Columns(1);
    ImGui::EndGroup();
    ImGui::PopStyleVar();
}

void SettingRow(const char* icon, const char* title, const char* subtitle, const std::function<void()>& trailing)
{
    const float row_height = 52.0F;
    ImGui::BeginChild(title, ImVec2(0.0F, row_height), false, ImGuiWindowFlags_NoScrollbar);
    const ImVec2 start = ImGui::GetCursorScreenPos();
    const ImVec2 end(start.x + ImGui::GetContentRegionAvail().x, start.y + row_height - 6.0F);
    ImGui::GetWindowDrawList()->AddRectFilled(start, end, ImGui::GetColorU32(ImGuiCol_FrameBg), ImGui::GetStyle().FrameRounding);

    ImGui::SetCursorScreenPos(ImVec2(start.x + 12.0F, start.y + 10.0F));
    if (icon != nullptr && icon[0] != '\0') {
        ImGui::TextUnformatted(icon);
        ImGui::SameLine();
    }
    ImGui::BeginGroup();
    ImGui::TextUnformatted(title);
    if (subtitle != nullptr && subtitle[0] != '\0') {
        ImGui::TextDisabled("%s", subtitle);
    }
    ImGui::EndGroup();

    if (trailing) {
        ImGui::SameLine();
        const float right_edge = ImGui::GetWindowPos().x + ImGui::GetWindowWidth() - ImGui::GetStyle().WindowPadding.x;
        ImGui::SetCursorScreenPos(ImVec2(std::max(ImGui::GetCursorScreenPos().x, right_edge - 170.0F), start.y + 10.0F));
        trailing();
    }

    ImGui::EndChild();
}

} // namespace fluent_imgui
