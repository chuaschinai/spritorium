#pragma once

#include <imgui_internal.h>

#include "core/gl.hpp"
#include "core/gfx.hpp"
#include "core/bitmap.hpp"

namespace editor
{

    struct ViewContext;

    class ViewTransformTool
    {
        ImVec2 Handlers[4];
        ViewContext* View;
        Bitmap Image;
        gl::Texture Texture;
        gfx::FrameBuffer FrameRender;

        ImVec2 InitialPosition;
        ImVec2 DragOffset;
        bool StartDrag;
        bool Dragging;
        
    public:
        ImRect Bounds;
        float Angle;
        bool IsActive;
        bool IsApply;

        ViewTransformTool(ViewContext* view);
        ~ViewTransformTool();

        uint32_t GetTextureId() const { return Texture.ID; }
        ImVec2 GetSize() const { return ImMax(Bounds.Min, Bounds.Max) - ImMin(Bounds.Min, Bounds.Max); }
        ImVec2 GetCenter() const { return Bounds.Min + GetSize() * 0.5f; }
        void SetPos(const ImVec2& pos);
        void SetSize(const ImVec2& size);
        void Cancel();
        // void Apply();
        ImRect GetNormalBound() const;

        void InitFromBitmap(Bitmap image, const ImVec2& l_pos);
        void Active(const ImVec2& pos, const ImVec2& size);
        void Render();

    };

}