#pragma once

#include <imgui.h>
#include <imgui_internal.h>

namespace ImGui
{

    inline bool button_icon_selected(const char* icon, bool selected, const char* tooltip = nullptr)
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

    struct DotState
    {
        ImVec2 pos;
        ImVec2 offset;
        float radius { 16.0f };
        ImU32 color;
    };

    struct TransformState
    {
        ImVec2 pos;
        float scale;

        DotState dot;
    };

    inline void dot(const char* str_id, DotState* state)
    {
        IM_ASSERT(state != nullptr && "Invalid dot state");

        ImGuiWindow* window = GetCurrentWindow();
        if (window->SkipItems)
            return;

        ImGuiContext& imgui_ctx = *GImGui;

        ImU32 color = state->color;
        
        SetCursorPos(state->pos + state->offset);
        ImVec2 pos = ImGui::GetCursorScreenPos();
        SetNextItemAllowOverlap();
        Button(str_id, ImVec2(state->radius * 2, state->radius * 2));

        pos += GetItemRectSize() / 2.0f;

        if (IsItemActive() && IsMouseDragging(ImGuiMouseButton_Left))
        {
            state->offset += imgui_ctx.IO.MouseDelta;
            color = ImColor(255, 255, 0, 255);
        }

        window->DrawList->AddCircle(pos, state->radius, color);
    }

    inline void transform(TransformState* s)
    {
        IM_ASSERT(s != nullptr && "Invalid state");

        s->dot.pos = s->pos;

        dot("*", &s->dot);
    }

}