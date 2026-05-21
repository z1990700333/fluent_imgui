#include "fluent_imgui/layout.hpp"

#include <algorithm>
#include <string>

namespace fluent_imgui {

bool BeginPanel(const char* title, PanelOptions options)
{
    const ImGuiWindowFlags flags = options.flags | ImGuiWindowFlags_NoScrollbar;
    ImGuiChildFlags child_flags = ImGuiChildFlags_AlwaysUseWindowPadding;
    if (options.border) {
        child_flags |= ImGuiChildFlags_Borders;
    }
    if (options.height <= 0.0F) {
        child_flags |= ImGuiChildFlags_AutoResizeY;
    }
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetStyleColorVec4(ImGuiCol_PopupBg));
    const bool open = ImGui::BeginChild(title, ImVec2(0.0F, options.height), child_flags, flags);
    ImGui::TextUnformatted(title);
    ImGui::Separator();
    return open;
}

void EndPanel()
{
    ImGui::EndChild();
    ImGui::PopStyleColor();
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
    ImGui::PushID(label);
    const ImVec2 item_size(size.x <= 0.0F ? ImGui::GetContentRegionAvail().x : size.x, size.y);
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const bool clicked = ImGui::InvisibleButton("##nav_item", item_size);
    const bool hovered = ImGui::IsItemHovered();

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    const ImVec2 max(pos.x + item_size.x, pos.y + item_size.y);
    if (selected || hovered) {
        const ImU32 bg = ImGui::GetColorU32(selected ? ImGui::GetStyleColorVec4(ImGuiCol_FrameBg) : ImGui::GetStyleColorVec4(ImGuiCol_FrameBgHovered));
        draw_list->AddRectFilled(pos, max, bg, 4.0F);
    }
    if (selected) {
        draw_list->AddRectFilled(pos, ImVec2(pos.x + 4.0F, max.y), ImGui::GetColorU32(ImGuiCol_Button), 2.0F);
    }

    const ImU32 text_color = ImGui::GetColorU32(selected ? ImGuiCol_Button : ImGuiCol_Text);
    const float text_y = pos.y + (item_size.y - ImGui::GetTextLineHeight()) * 0.5F;
    float text_x = pos.x + 16.0F;
    if (icon != nullptr && icon[0] != '\0') {
        draw_list->AddText(ImVec2(text_x, text_y), text_color, icon);
        text_x += 36.0F;
    }
    draw_list->AddText(ImVec2(text_x, text_y), text_color, label);
    ImGui::PopID();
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
