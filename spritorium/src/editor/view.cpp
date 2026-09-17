#include "view.hpp"

#include <algorithm>
#include <format>

#include <imgui_internal.h>

#include "core/utils.hpp"
#include "core/types.hpp"
#include "core/matrix.hpp"
#include "app/logger.hpp"
#include "app/app_state.hpp"
#include "app/im_state.hpp"

static int id_increment {};

namespace editor
{

    ViewContext::ViewContext(RefSprite& sprite)
        : Sprite(sprite)
        , ScaleIndex(3)
        , Frame0(1, 1)
        , Id(id_increment++)
        , Open(true)
        , HoverCanvas(false)
        , RequestClose(false)
        , IsStartedSelection(false)
        , Transform(this)
        , FrameTransform(Sprite->Size.x, Sprite->Size.y)
    {
        Name = std::format("{}##{}", sprite->Name, Id);
    }

    ViewContext::~ViewContext()
    {
        spto::Info("[ViewContext] {} destroyed!", Name);
    }

    bool ViewContext::Render()
    {
        ImDrawList* drawlist = ImGui::GetWindowDrawList();
        const ImGuiIO& io = ImGui::GetIO();
        const ImGuiStyle& style = ImGui::GetStyle();

        ImGuiWindow* window = MyImGuiWindow = ImGui::GetCurrentWindow();
        WindowHovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_RootAndChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
        HoverCanvas = ImGui::IsMouseHoveringRect(window->ContentRegionRect.Min, window->ContentRegionRect.Max);
        Avail = ImGui::GetContentRegionAvail();

        ImVec2 frame(Frame0.Width, Frame0.Height);
        if (Avail != frame && Avail.x >= 1.0f && Avail.y >= 1.0f)
        {
            Frame0.Resize(ToVec2(Avail));
        }

        FrameUpdate();

        const ImVec2 screenpos = ImGui::GetCursorScreenPos();
        const ImVec2 cursor_start = ImGui::GetCursorPos();
        const ImVec2 canvas_size = ToImVec2(Sprite->Size);
        
        ImGui::SetNextItemAllowOverlap();
        const bool interact = ImGui::InvisibleButton("##interact", Avail, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonMiddle | ImGuiButtonFlags_PressedOnClick | ImGuiButtonFlags_AllowOverlap);
        const bool hover_view = ImGui::IsItemHovered();

        if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Middle))
        {
            Offset += io.MouseDelta;
        }

        static const ImVec2 padding_bounds(32.0f, 32.0f);
        Offset = ImClamp(Offset, padding_bounds - canvas_size * GetScale(), Avail - padding_bounds);

        ImVec2 texture_pos = screenpos + Offset;
        const ImVec2 mouse_view = io.MousePos - texture_pos;
        MouseCanvasPrev = MouseCanvas;
        MouseCanvas = ImFloor(mouse_view / GetScale());

        if (hover_view) {
            // zoom
            float wheel = io.MouseWheel;
            if (wheel != 0.0f) {
                float prev_scale = GetScale();

                int value = static_cast<int>(ScaleIndex + wheel);
                ScaleIndex = std::clamp(value, 0, static_cast<int>(ScaleList.size()) - 1);
                
                const ImVec2 ratio = mouse_view / (canvas_size * prev_scale);
                Offset += mouse_view - (canvas_size * GetScale()) * ratio;
                Offset = ImFloor(Offset);

                texture_pos = screenpos + Offset;
            }
        }

        ScreenCanvasPos = texture_pos;

        const ImGuiPlatformIO& platform_io = ImGui::GetPlatformIO();
        ImGui::PushClipRect(screenpos, screenpos + Avail, false);
        {
            drawlist->AddCallback(platform_io.DrawCallback_SetSamplerNearest);

            drawlist->AddImageRounded(Frame0.TextureID, screenpos, screenpos + ImVec2(Frame0.Width, Frame0.Height), ImVec2(), ImVec2(1.0f, 1.0f), ImColor(1.0f, 1.0f, 1.0f, 1.0f), 4.0f);

            drawlist->AddCallback(platform_io.DrawCallback_SetSamplerLinear);
        }
        ImGui::PopClipRect();

        /*
        * Update view tools
        */
        ToolsUpdate(drawlist, hover_view);

        // over view
        ImGui::SetCursorPos(cursor_start + style.FramePadding);

        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2());
        ImGui::BeginChild("overview", ImVec2(), ImGuiChildFlags_FrameStyle | ImGuiChildFlags_AlwaysAutoResize | ImGuiChildFlags_AutoResizeX | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
        ImGui::PopStyleVar();
        {
            const float max_width = ImGui::GetWindowWidth();

            if (ImGui::Button(ICON_FA_DOWN_LEFT_AND_UP_RIGHT_TO_CENTER, ImVec2(24.0f, 24.0f)))
            {
                CenterCanvas();
            }
            ImGui::SetItemTooltip("Centralize");
        }
        ImGui::EndChild();

#ifdef DEBUG
        char debug_info[128];
        ImFormatString(debug_info, 128, "Offset (%.2f, %0.2f)", Offset.x, Offset.y);
        drawlist->AddText(screenpos + ImVec2(style.WindowPadding.x, Avail.y - style.WindowPadding.y * 2 - style.WindowPadding.y), C_WHITE, debug_info);
#endif

        // perform once
        if (ImGui::IsWindowAppearing())
        {
            CenterCanvas();
            ImGui::SetWindowDock(ImGui::FindWindowByName(GetName()), gIm->DockCentralId, ImGuiCond_Once);
        }

        return interact;
    }

    void ViewContext::CenterCanvas()
    {
        const ImVec2 size = ToImVec2(Sprite->Size);
        int index = 0;
        for (int i = 0; i < ScaleList.size(); ++i) {
            ImVec2 size_zoomed = size * ScaleList[i];
            if (size_zoomed.x > Avail.x || size_zoomed.y > Avail.y) {
                index = ImClamp(i - 1, 0, static_cast<int>(ScaleList.size()) - 1);
                break;
            }
        }
        
        ScaleIndex = index;
        const ImVec2 new_size = size * GetScale();
        Offset = (Avail - new_size) / 2.0f;
        Offset = ImFloor(Offset);
    }

    void ViewContext::FrameUpdate()
    {
        auto* brush = g.Tools->CurrentBrush.get();

        if (Transform.IsActive)
        {
            const gl::Shader& t = g.FindShader("transform");

            gl::FrameBufferBind(FrameTransform.ID);
            {
                glViewport(0, 0, FrameTransform.Width, FrameTransform.Height);
                glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
                glClear(GL_COLOR_BUFFER_BIT);

                const ImVec2 pos = Transform.Bounds.Min;
                const ImVec2 size = Transform.Bounds.GetSize();
                const ImVec2 h_size = size * 0.5;

                gl::Mat3 S = gl::Scale(h_size.x, h_size.y);
                gl::Mat3 R = gl::Rotate(Transform.Angle);
                gl::Mat3 T = gl::Translate(pos.x + h_size.x, pos.y + h_size.y);

                gl::Mat3 model = T * R * S;
                gl::Mat3 ortho = gl::Ortho(Sprite->Size.x, Sprite->Size.y);
                gl::Mat3 mvp = ortho * model;

                t.Use();
                t.SetUniformMatrix3fv("uMVP", &mvp.m0);
                t.SetUniform2f("uResolution", FrameTransform.Width, FrameTransform.Height);
                
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, Transform.GetTextureId());

                gl::RenderQuad();
            }
            gl::FrameBufferUnbind();
        }

        gl::FrameBufferBind(Frame0.ID);
        {
            const gl::Shader& s = g.FindShader("canvas");

            glViewport(0, 0, Frame0.Width, Frame0.Height);

            s.Use();
            s.SetUniform1i("uTex0", 0);
            s.SetUniform1f("uScale", GetScale());
            s.SetUniform2f("uTexSize", Sprite->Size.x, Sprite->Size.y);
            s.SetUniform2f("uResolution", Frame0.Width, Frame0.Height);
            s.SetUniform2f("uPos", Offset.x, Offset.y);

            s.SetUniform1f("uBillboardSize", 16.0f);
            s.SetUniform3f("uBillboardColor", 0.25f, 0.25f, 0.25f);

            s.SetUniform1i("uTexBrush", 1);
            s.SetUniform2f("uBrushSize", brush->Size.x, brush->Size.y);
            s.SetUniform2f("uBrushPos", MouseCanvas.x, MouseCanvas.y);
            s.SetUniform2f("uBrushAlignment", brush->Offset.x, brush->Offset.y);

            s.SetUniform1i("uTransformIsActive", Transform.IsActive ? 1 : 0);
            s.SetUniform1i("uTransformTexture", 2);

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, Sprite->GetRenderer(RenderType::Canvas).TextureID);
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, brush->GetTexture());

            if (Transform.IsActive)
            {
                glActiveTexture(GL_TEXTURE2);
                glBindTexture(GL_TEXTURE_2D, FrameTransform.TextureID);
            }

            gl::RenderQuad();
        }
        gl::FrameBufferUnbind();
    }

    void ViewContext::ToolsUpdate(ImDrawList* drawlist, bool hover_view)
    {
        const auto& active_tool = g.Tools->ActiveTool;

        if (active_tool == ToolType::Selection && hover_view)
        {
            if (!IsStartedSelection && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            {
                IsStartedSelection = true;
                StartSelection = MouseCanvas;
                spto::Info("ue");
            }

            if (IsStartedSelection && ImGui::IsMouseDown(ImGuiMouseButton_Left))
            {
                ImVec2 max = MouseCanvas;

                Selection.Min.x = StartSelection.x;
                if (StartSelection.x > max.x)
                {
                    Selection.Min.x += 1.0f;
                    Selection.Max.x = max.x;
                } else Selection.Max.x = max.x + 1.0f;

                Selection.Min.y = StartSelection.y;
                if (StartSelection.y > max.y)
                {
                    Selection.Min.y += 1.0f;
                    Selection.Max.y = max.y;
                } else Selection.Max.y = max.y + 1.0f;
            }

            if (IsStartedSelection && ImGui::IsMouseReleased(ImGuiMouseButton_Left))
            {
                IsStartedSelection = false;

                ImVec2 temp_min = Selection.Min;
                Selection.Min = ImMin(Selection.Min, Selection.Max);
                Selection.Max = ImMax(temp_min, Selection.Max);

                Selection.Min = ImClamp(Selection.Min, ImVec2(), ToImVec2(Sprite->Size) - ImVec2(1.0f, 1.0f));
                Selection.Max = ImClamp(Selection.Max, ImVec2(1.0f, 1.0f), ToImVec2(Sprite->Size));

                const auto active_layer = Sprite->GetActiveLayer();

                Vec2 s_min = ToVec2(Selection.Min);
                Vec2 s_max = ToVec2(Selection.Max);

                // create part of layer
                Bitmap prev_part = active_layer->Image.Crop(Vec4(s_min, s_max));
                
                // destroy part of layer
                auto pixel = Bitmap({1, 1}, { C_WHITE });
                gfx::DrawRectangle(active_layer, &pixel, s_min, s_max, C_BLANK, true);
                
                // Bitmap next_part = active_layer->Image.Crop(Vec4(s_min, s_max));
                // Sprite->History.Commit(std::make_unique<editor::Command_SpriteDraw>(
                //     Sprite.get(),
                //     active_layer->Id,
                //     s_min,
                //     prev_part,
                //     next_part
                // ));

                Sprite->History.Commit(std::make_unique<editor::Command_TransformCreate>(
                    Sprite.get(),
                    &Transform,
                    active_layer->Id,
                    s_min,
                    prev_part
                ));

                Transform.InitFromBitmap(prev_part, Selection.Min);

                g.Tools->SetActive(ToolType::Transform);
            }

            if (IsStartedSelection)
                drawlist->AddRect(ScreenCanvasPos + Selection.Min * GetScale(), ScreenCanvasPos + Selection.Max * GetScale(), ImColor(255, 0, 0));
        }

        if (Transform.IsActive)
        {
            Transform.Render();
        }

        if (active_tool == ToolType::Transform)
        {
            // cancel transform
            if (Transform.IsActive && ImGui::IsKeyPressed(ImGuiKey_Escape))
            {
                IsStartedSelection = false;
                Transform.IsActive = false;
                g.Tools->SetActive(ToolType::Selection);
            }

            if (Transform.IsApply)
            {
                IsStartedSelection = false;
                g.Tools->SetActive(ToolType::Selection);

                const ImRect normal_bounds = Transform.GetNormalBound();
                const ImVec2 size = normal_bounds.GetSize();
                
                std::vector<uint32_t> buffer = gl::FrameBufferGetPixels(
                    FrameTransform.ID,
                    GL_COLOR_ATTACHMENT0,
                    ToVec2(normal_bounds.Min),
                    ToVec2(size)
                );

                int nx = static_cast<int>(normal_bounds.Min.x);
                int ny = static_cast<int>(normal_bounds.Min.y);

                const auto active_layer = Sprite->GetActiveLayer();

                for (int y = 0; y < size.y; y++)
                {
                    for (int x = 0; x < size.x; x++)
                    {
                        int idx = (y * size.x + x);

                        uint8_t alpha = ColorGetAlpha(buffer[idx]);

                        if (alpha == 0)
                            continue;

                        active_layer->SetPixel(nx + x, ny + y, buffer[idx]);
                    }
                }

                // TODO: history here using active_layer->Dirty
            }
        }
    }
}
