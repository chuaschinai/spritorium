#pragma once

#include <imgui.h>
#include <imgui_internal.h>

namespace ImGui
{

    inline bool ButtonIconSelected(const char* icon, bool selected, const char* tooltip = nullptr)
    {
        ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetColorU32(ImVec4()));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImGui::GetColorU32(ImGuiCol_HeaderActive));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::GetColorU32(ImGuiCol_HeaderHovered));

        if (selected)
        {
            ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetColorU32(ImGuiCol_HeaderActive));
        }

        const bool pressed = ImGui::Button(icon, ImVec2(26, 26));
        if (tooltip)
        {
            ImGui::SetItemTooltip("%s", tooltip);
        }

        if (selected)
        {
            ImGui::PopStyleColor();
        }
        
        ImGui::PopStyleColor(3);

        return pressed;
    }

    inline bool Dot(const char* str_id, float radius, const ImVec2& pos, const ImVec2& mouse_canvas, const ImVec2& mouse_canvas_prev, float scale, ImVec2* offset)
    {
        ImGuiWindow* window = GetCurrentWindow();

        const ImVec2 window_pos = GetWindowPos();

        const ImVec2 size(radius, radius);
        const ImVec2 half_align = size / 2.0f;
        ImU32 color = ImColor(255, 255, 255, 255);

        const ImVec2 screen_pos = pos + *offset * scale;

        SetCursorPos(screen_pos - window_pos - half_align);
        bool pressed = InvisibleButton(str_id, size);
        bool held = IsItemActive();

        if (IsItemHovered())
        {
            color = ImColor(100, 100, 255, 255);
        }

        if (held && IsMouseDragging(ImGuiMouseButton_Left, 0.0f))
        {
            *offset += (mouse_canvas - mouse_canvas_prev) / scale;
            color = ImColor(100, 100, 255, 255);
        }

        window->DrawList->AddCircleFilled(screen_pos, radius / 2.0f, color);
        window->DrawList->AddCircle(screen_pos, radius / 2.0f, 0);

        // window->DrawList->AddLine(pos, screen_pos, ImColor(255, 0, 0));

        return held;
    }

}