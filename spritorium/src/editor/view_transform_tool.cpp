#include "view_transform_tool.hpp"

#include "core/utils.hpp"
#include "view.hpp"

namespace editor
{
    
    static constexpr float HandlerRadius { 12.0f };
    static constexpr float HandlerRadiusRotation { 16.0f };

    static bool RenderHandler(const char* str_id, const ImVec2& s_pos, float radius, float scale, int cursor, bool draw = true)
    {
        ImDrawList* drawlist = ImGui::GetWindowDrawList();;

        const ImVec2 window_pos = ImGui::GetWindowPos();

        const ImVec2 size(radius, radius);
        const ImVec2 half_align = size * 0.5f;
        
        ImGui::SetCursorPos(s_pos - window_pos - half_align);
        ImGui::InvisibleButton(str_id, size, ImGuiButtonFlags_AllowOverlap);
        const bool held = ImGui::IsItemActive();
        const bool hovered = ImGui::IsItemHovered();

        if (draw)
        {
            ImU32 color = ImColor(255, 255, 255, 255);
            
            if (hovered)
                color = ImGui::GetColorU32(ImGuiCol_ButtonHovered);

            if (held && ImGui::IsMouseDragging(ImGuiMouseButton_Left, 0.0f))
                color = ImGui::GetColorU32(ImGuiCol_ButtonActive);

            drawlist->AddCircleFilled(s_pos, radius * 0.5f, color);
            drawlist->AddCircle(s_pos, radius * 0.5f, ImColor(0, 0, 0, 255));
        }

        if (held || hovered)
            ImGui::SetMouseCursor(cursor);

        return held;
    }

    static ImVec2 ResizeKeepingAnchor(ImVec2& out_anchor, const ImVec2& dragged_old, const ImVec2& anchor, const ImVec2& old_center, const ImVec2& l_delta, float cos_a, float sin_a)
    {
        const ImVec2 f_anchor = old_center + ImRotate(anchor - old_center, cos_a, sin_a);
        const ImVec2 l_diff = (dragged_old - anchor) + l_delta;

        out_anchor = f_anchor - (l_diff - ImRotate(l_diff, cos_a, sin_a)) * 0.5f;

        const ImVec2 new_handler_pos = out_anchor + l_diff;

        return new_handler_pos;
    }

    ViewTransformTool::ViewTransformTool(ViewContext* view)
        : View(view)
        , Angle(0.0f)
        , IsActive(false)
        , IsApply(false)
        , Texture(1, 1) // FIX: remove
        , StartDrag(false)
        , Dragging(false)
    {}

    ViewTransformTool::~ViewTransformTool()
    {}

    void ViewTransformTool::SetPos(const ImVec2& pos)
    {
        ImVec2 size = GetSize();
        Bounds.Min = pos;
        Bounds.Max = pos + size;
    }

    void ViewTransformTool::SetSize(const ImVec2& size)
    {
        ImVec2 temp_min = Bounds.Min;
        Bounds.Min = ImMin(Bounds.Min, Bounds.Max);
        Bounds.Max = ImMax(temp_min, Bounds.Max + size);
    }

    void ViewTransformTool::Cancel()
    {
        const ImVec2 size = GetSize();
        Bounds.Min = InitialPosition;
        Bounds.Max = InitialPosition + size;

        // Apply();
    }

    // void ViewTransformTool::Apply()
    // {
    //     const ImRect normal_bounds = GetNormalBound();
    //     const ImVec2 size = normal_bounds.GetSize();
        
    //     std::vector<uint32_t> buffer = gl::FrameBufferGetPixels(
    //         FrameRender.ID,
    //         GL_COLOR_ATTACHMENT0,
    //         ToVec2(normal_bounds.Min),
    //         ToVec2(size)
    //     );
        
    //     int nx = static_cast<int>(normal_bounds.Min.x);
    //     int ny = static_cast<int>(normal_bounds.Min.y);
        
    //     const auto& active_layer = View->Sprite->GetActiveLayer();

    //     for (int y = 0; y < size.y; y++)
    //     {
    //         for (int x = 0; x < size.x; x++)
    //         {
    //             int idx = (y * size.x + x);

    //             uint8_t alpha = ColorGetAlpha(buffer[idx]);

    //             if (alpha == 0)
    //                 continue;

    //             active_layer->SetPixel(nx + x, ny + y, buffer[idx]);
    //         }
    //     }
    // }

    ImRect ViewTransformTool::GetNormalBound() const
    {
        const ImVec2 l_center = Bounds.GetCenter();

        const float cos_a = ImCos(Angle);
        const float sin_a = ImSin(Angle);

        ImVec2 l_corners[4] = {
            l_center + ImRotate(Bounds.Min - l_center, cos_a, sin_a),
            l_center + ImRotate(ImVec2(Bounds.Max.x, Bounds.Min.y) - l_center, cos_a, sin_a),
            l_center + ImRotate(Bounds.Max - l_center, cos_a, sin_a),
            l_center + ImRotate(ImVec2(Bounds.Min.x, Bounds.Max.y) - l_center, cos_a, sin_a),
        };

        ImRect normal_bound;

        normal_bound.Min = ImFloor(ImMin(l_corners[0], ImMin(l_corners[1], ImMin(l_corners[2], l_corners[3]))));
        normal_bound.Max = ImFloor(ImMax(l_corners[0], ImMax(l_corners[1], ImMax(l_corners[2], l_corners[3]))));

        return normal_bound;
    }

    void ViewTransformTool::InitFromBitmap(Bitmap image, const ImVec2& l_pos)
    {
        IsActive = true;
        Image = image;
        InitialPosition = l_pos;
        Bounds.Min = l_pos;
        Bounds.Max = l_pos + ToImVec2(image.Size);
        Angle = 0.0f;

        // TODO: use gl::Texture::Resize
        glBindTexture(GL_TEXTURE_2D, Texture.ID);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, image.Size.x, image.Size.y, 0, GL_RGBA, GL_UNSIGNED_BYTE, image.GetData());
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    void ViewTransformTool::Active(const ImVec2& pos, const ImVec2& size)
    {
        IsActive = true;
        Bounds.Min = pos;
        Bounds.Max = pos + size;
    }

    void ViewTransformTool::Render()
    {
        ImDrawList* drawlist = ImGui::GetWindowDrawList();

        const float scale = View->GetScale();
        const ImVec2 l_sz = Bounds.GetSize();
        const ImVec2 l_center = Bounds.GetCenter();

        const float cos_a = ImCos(Angle);
        const float sin_a = ImSin(Angle);

        IsApply = false;

        // local-corners
        ImVec2 l_corners[8] = {
            // drag
            Bounds.Min, // lt
            ImVec2(Bounds.Max.x, Bounds.Min.y), // rt
            Bounds.Max, // rb
            ImVec2(Bounds.Min.x, Bounds.Max.y), // lb

            // rotation
            Bounds.Min + ImVec2(-HandlerRadius * ImSign(l_sz.x), -HandlerRadius * ImSign(l_sz.y)) / scale, // lt-rot
            ImVec2(Bounds.Max.x, Bounds.Min.y) + ImVec2(HandlerRadius * ImSign(l_sz.x), -HandlerRadius * ImSign(l_sz.y)) / scale, // rt-rot
            Bounds.Max + ImVec2(HandlerRadius * ImSign(l_sz.x), HandlerRadius * ImSign(l_sz.y)) / scale, // rb-rot
            ImVec2(Bounds.Min.x, Bounds.Max.y) + ImVec2(-HandlerRadius * ImSign(l_sz.x), HandlerRadius * ImSign(l_sz.y)) / scale // lb-rot
        };

        // screen-corners
        ImVec2 s_corners[IM_COUNTOF(l_corners)];
        for (int i = 0; i < IM_COUNTOF(l_corners); ++i)
        {
            s_corners[i] = View->ScreenCanvasPos + (l_center + ImRotate(l_corners[i] - l_center, cos_a, sin_a)) * scale;
        }

        // interact with resize corners
        const ImVec2 m_delta = View->MouseCanvas - View->MouseCanvasPrev;
        const ImVec2 l_delta = ImRotate(m_delta, cos_a, -sin_a);
        
        const ImVec2 dragged_old[4] = {
            Bounds.Min,
            ImVec2(Bounds.Max.x, Bounds.Min.y),
            Bounds.Max,
            ImVec2(Bounds.Min.x, Bounds.Max.y),
        };

        const ImVec2 anchors[4] = {
            Bounds.Max,
            ImVec2(Bounds.Min.x, Bounds.Max.y),
            Bounds.Min,
            ImVec2(Bounds.Max.x, Bounds.Min.y),
        };

        bool any_interact = false;

        // guide lines
        static const ImColor guide_line_color = ImColor(255, 255, 0, 100);
        drawlist->AddLine(s_corners[0], s_corners[1], guide_line_color);
        drawlist->AddLine(s_corners[1], s_corners[2], guide_line_color);
        drawlist->AddLine(s_corners[2], s_corners[3], guide_line_color);
        drawlist->AddLine(s_corners[3], s_corners[0], guide_line_color);

        // rotation corners
        for (int i = 4; i < IM_COUNTOF(s_corners); ++i)
        {
            ImGui::PushID(i);
            const bool interact = RenderHandler("", s_corners[i], HandlerRadiusRotation, scale, ImGuiMouseCursor_Hand, true);
            ImGui::PopID();

            if (!interact)
                continue;

            const ImVec2 l_handle_offset = l_corners[i] - l_center;
            const float l_handle_angle = ImAtan2(l_handle_offset.y, l_handle_offset.x);

            ImVec2 mouse_delta = View->MouseCanvas - l_center;
            float mouse_angle = ImAtan2(mouse_delta.y, mouse_delta.x);

            float new_angle = util::RadToDeg(mouse_angle - l_handle_angle);

            if (ImGui::IsKeyDown(ImGuiMod_Shift))
                new_angle = ImFloor(new_angle / 45.0f) * 45.0f;
            else
                new_angle = ImFloor(new_angle);

            Angle = util::DegToRad(new_angle);

            Bounds.Min = ImTrunc(Bounds.Min);
            Bounds.Max = ImTrunc(Bounds.Max);

            any_interact = true;
        }

        for (int i = 0; i < 4; ++i)
        {
            ImGui::PushID(i);
            const bool interact = RenderHandler("", s_corners[i], HandlerRadius, scale, ImGuiMouseCursor_Hand);
            ImGui::PopID();

            if (!interact)
                continue;

            any_interact = true;

            ImVec2 new_anchor;
            const ImVec2 new_dragged = ResizeKeepingAnchor(new_anchor, dragged_old[i], anchors[i], l_center, l_delta, cos_a, sin_a);

            const bool is_left = i == 0 || i == 3;
            const bool is_top = i < 2;

            Bounds.Min.x = is_left ? new_dragged.x : new_anchor.x;
            Bounds.Max.x = is_left ? new_anchor.x : new_dragged.x;
            Bounds.Min.y = is_top ? new_dragged.y : new_anchor.y;
            Bounds.Max.y = is_top ? new_anchor.y : new_dragged.y;
        }

        // transform translate
        const ImVec2 mouse_pos = ImGui::GetMousePos() - (View->ScreenCanvasPos + l_center * scale);
        const ImVec2 mouse_rotate = ImRotate(mouse_pos, cos_a, -sin_a);
        
        const bool mouse_collision_with_transform = (
            mouse_rotate.x >= -GetSize().x*scale*0.5 &&
            mouse_rotate.x <= +GetSize().x*scale*0.5 &&
            mouse_rotate.y >= -GetSize().y*scale*0.5 &&
            mouse_rotate.y <= +GetSize().y*scale*0.5
        );

        Dragging = false;

        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        {
            if (any_interact)
            {}
            else if (mouse_collision_with_transform)
            {
                StartDrag = true;
                DragOffset = View->MouseCanvas - ImMin(Bounds.Min, Bounds.Max);
            }
            else
            {
                IsActive = false;
                IsApply = true;
            }
        }

        if (StartDrag && ImGui::IsMouseDown(ImGuiMouseButton_Left))
        {
            Dragging = true;

            const ImVec2 size = GetSize();
            const ImVec2 d = View->MouseCanvas - DragOffset;

            float* b[4] = { &Bounds.Min.x, &Bounds.Min.y, &Bounds.Max.x, &Bounds.Max.y };

            if (*b[0] > *b[2])
                std::swap(b[0], b[2]);

            if (*b[1] > *b[3])
                std::swap(b[1], b[3]);

            *b[0] = d.x;
            *b[1] = d.y;
            *b[2] = d.x + size.x;
            *b[3] = d.y + size.y;
        } else StartDrag = false;

        /*
        * (DEBUG)
        */
        // const ImGuiPlatformIO& platform_io = ImGui::GetPlatformIO();
        // drawlist->AddCallback(platform_io.DrawCallback_SetSamplerNearest);
        // drawlist->AddImageQuad(Texture.ID, s_corners[0], s_corners[1], s_corners[2], s_corners[3]);
        // drawlist->AddCallback(platform_io.DrawCallback_SetSamplerLinear);

        // debug lines
        // drawlist->AddCircle(View->ScreenCanvasPos + l_center * scale, 4.0f, color_debug);
        // drawlist->AddLine(View->ScreenCanvasPos + l_center * scale, View->ScreenCanvasPos + l_center * scale + ImRotate(ImVec2(32.0f, 0.0f), cos_a, sin_a), color_debug);

        // normal bounds
        ImRect normal_bounds = GetNormalBound();
        // drawlist->AddRect(View->ScreenCanvasPos + normal_bounds.Min * scale, View->ScreenCanvasPos + normal_bounds.Max * scale, ImColor(255, 0, 0));

        char size[24];
        ImFormatString(size, 24, "(%.0f, %.0f) - deg: %.2f", l_sz.x, l_sz.y, util::RadToDeg(Angle));
        drawlist->AddText(View->ScreenCanvasPos + ImVec2(normal_bounds.Min.x, normal_bounds.Max.y) * scale, guide_line_color, size);

    }

}