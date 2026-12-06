#include "view.hpp"

#include <algorithm>
#include <format>

#include <imgui_internal.h>

#include "core/utils.hpp"
#include "core/types.hpp"
#include "app/logger.hpp"
#include "app/app_state.hpp"
#include "app/im_state.hpp"

static int g_id_increment {};

namespace editor
{

    ViewContext::ViewContext(RefSprite& sprite)
        : sprite(sprite)
        , scale_index(3)
        , fbo_view_port(1, 1)
        , fbo_brush_preview(sprite->size.x, sprite->size.y)
        , id(g_id_increment++)
        , open(true)
        , hover_canvas(false)
        , request_close(false)
    {
        name = std::format("{}##{}", sprite->name, id);
    }

    ViewContext::~ViewContext()
    {
        spto::info("[ViewContext] {} destroyed!", name);
    }

    bool ViewContext::render()
    {
        ImDrawList* drawlist = ImGui::GetWindowDrawList();
        const ImGuiIO& io = ImGui::GetIO();
        const ImGuiStyle& style = ImGui::GetStyle();

        ImGuiWindow* window = my_im_gui_window = ImGui::GetCurrentWindow();
        window_hovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_RootAndChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
        hover_canvas = ImGui::IsMouseHoveringRect(window->ContentRegionRect.Min, window->ContentRegionRect.Max);
        avail = ImGui::GetContentRegionAvail();

        ImVec2 frame(fbo_view_port.width, fbo_view_port.height);
        if (avail != frame && avail.x >= 1.0f && avail.y >= 1.0f)
        {
            fbo_view_port.resize(to_vec2(avail));
        }

        frame_update();

        const ImVec2 screenpos = ImGui::GetCursorScreenPos();
        const ImVec2 cursor_start = ImGui::GetCursorPos();
        const ImVec2 canvas_size = to_im_vec2(sprite->size);
        
        ImGui::SetNextItemAllowOverlap();
        const bool interact = ImGui::InvisibleButton("##interact", avail, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonMiddle | ImGuiButtonFlags_PressedOnClick | ImGuiButtonFlags_AllowOverlap);
        const bool hover_view = ImGui::IsItemHovered();

        if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Middle))
        {
            offset += io.MouseDelta;
        }

        static const ImVec2 padding_bounds(32.0f, 32.0f);
        offset = ImClamp(offset, padding_bounds - canvas_size * get_scale(), avail - padding_bounds);

        ImVec2 texture_pos = screenpos + offset;
        const ImVec2 mouse_view = io.MousePos - texture_pos;
        mouse_canvas = ImFloor(mouse_view / get_scale());

        if (hover_view) {
            // zoom
            float wheel = io.MouseWheel;
            if (wheel != 0.0f) {
                float prev_scale = get_scale();

                int value = static_cast<int>(scale_index + wheel);
                scale_index = std::clamp(value, 0, static_cast<int>(g_scale_list.size()) - 1);
                
                const ImVec2 ratio = mouse_view / (canvas_size * prev_scale);
                offset += mouse_view - (canvas_size * get_scale()) * ratio;
                offset = ImFloor(offset);

                texture_pos = screenpos + offset;
            }
        }

        const ImGuiPlatformIO& platform_io = ImGui::GetPlatformIO();
        ImGui::PushClipRect(screenpos, screenpos + avail, false);
        {
            drawlist->AddCallback(platform_io.DrawCallback_SetSamplerNearest);

            drawlist->AddImageRounded(fbo_view_port.texture_id, screenpos, screenpos + ImVec2(fbo_view_port.width, fbo_view_port.height), ImVec2(), ImVec2(1.0f, 1.0f), ImColor(1.0f, 1.0f, 1.0f, 1.0f), 4.0f);

            drawlist->AddCallback(platform_io.DrawCallback_SetSamplerLinear);
        }
        ImGui::PopClipRect();

        // over view
        ImGui::SetCursorPos(cursor_start + style.FramePadding);

        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2());
        ImGui::BeginChild("overview", ImVec2(), ImGuiChildFlags_FrameStyle | ImGuiChildFlags_AlwaysAutoResize | ImGuiChildFlags_AutoResizeX | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar);
        ImGui::PopStyleVar();
        {
            const float max_width = ImGui::GetWindowWidth();

            if (ImGui::Button(ICON_FA_DOWN_LEFT_AND_UP_RIGHT_TO_CENTER, ImVec2(24.0f, 24.0f)))
            {
                center_canvas();
            }
            ImGui::SetItemTooltip("Centralize");
        }
        ImGui::EndChild();

        // ImGui::transform(&transform_controller);

#ifdef DEBUG
        char debug_info[128];
        ImFormatString(debug_info, 128, "Offset (%.2f, %0.2f)", offset.x, offset.y);
        drawlist->AddText(screenpos + ImVec2(style.WindowPadding.x, avail.y - style.WindowPadding.y * 2 - style.WindowPadding.y), C_WHITE, debug_info);
#endif

        // perform once
        if (ImGui::IsWindowAppearing())
        {
            center_canvas();
            ImGui::SetWindowDock(ImGui::FindWindowByName(get_name()), g_im->dock_central_id, ImGuiCond_Once);
        }

        return interact;
    }

    void ViewContext::center_canvas()
    {
        const ImVec2 size = to_im_vec2(sprite->size);
        int index = 0;
        for (int i = 0; i < g_scale_list.size(); ++i) {
            ImVec2 size_zoomed = size * g_scale_list[i];
            if (size_zoomed.x > avail.x || size_zoomed.y > avail.y) {
                index = ImClamp(i - 1, 0, static_cast<int>(g_scale_list.size()) - 1);
                break;
            }
        }
        
        scale_index = index;
        const ImVec2 new_size = size * get_scale();
        offset = (avail - new_size) / 2.0f;
        offset = ImFloor(offset);
    }

    void ViewContext::frame_update()
    {
        const gl::Shader& s = g_ctx.find_shader("canvas");
        const gl::Shader& bb = g_ctx.find_shader("blit_brush");

        auto* brush = g_ctx.tools->current_brush.get();

        //     gl::frame_buffer_bind(fbo_brush_preview.id);
        //     {
        //         glViewport(0, 0, sprite->size.x, sprite->size.y);
        //         // glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        //         // glClear(GL_COLOR_BUFFER_BIT);

        //         bb.use();
        //         bb.set_uniform2f("uResolution", sprite->size.x, sprite->size.y);
        //         bb.set_uniform2f("uBeginPosition", g_ctx.canvas_context.Preview.BeginPosition.x, g_ctx.canvas_context.Preview.BeginPosition.y);
        //         bb.set_uniform2f("uEndPosition", g_ctx.canvas_context.Preview.EndPosition.x, g_ctx.canvas_context.Preview.EndPosition.y);
                
        //         bb.set_uniform1i("uBrushTex", 0);
        //         bb.set_uniform2f("uBrushSize", brush->size.x, brush->size.y);
        //         bb.set_uniform3f("uBrushColor", g_ctx.tools->color.r/255.0f, g_ctx.tools->color.g/255.0f, g_ctx.tools->color.b/255.0f);

        //         glActiveTexture(GL_TEXTURE0);
        //         glBindTexture(GL_TEXTURE_2D, brush->get_texture());

        //         gl::render_quad();
        //     }
        //     gl::frame_buffer_unbind();

        gl::frame_buffer_bind(fbo_view_port.id);
        {
            glViewport(0, 0, fbo_view_port.width, fbo_view_port.height);

            s.use();
            s.set_uniform1i("uTex0", 0);
            s.set_uniform1f("uScale", get_scale());
            s.set_uniform2f("uTexSize", sprite->size.x, sprite->size.y);
            s.set_uniform2f("uResolution", fbo_view_port.width, fbo_view_port.height);
            s.set_uniform2f("uPos", offset.x, offset.y);

            s.set_uniform1f("uBillboardSize", 16.0f);
            s.set_uniform3f("uBillboardColor", 0.25f, 0.25f, 0.25f);

            s.set_uniform1i("uTexBrush", 1);
            s.set_uniform2f("uBrushSize", brush->size.x, brush->size.y);
            s.set_uniform2f("uBrushPos", mouse_canvas.x, mouse_canvas.y);
            s.set_uniform2f("uBrushAlignment", brush->offset.x, brush->offset.y);

            // s.set_uniform1i("uBrushPreviewActive", g_ctx.canvas_context.Preview.Active);
            // s.set_uniform1i("uBrushPreviewTex", 2);
            // s.set_uniform2f("uBrushPreviewSize", fbo_brush_preview.width, fbo_brush_preview.height);

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, sprite->get_renderer(RenderType::Canvas).texture_id);
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, brush->get_texture());
            // glActiveTexture(GL_TEXTURE2);
            // glBindTexture(GL_TEXTURE_2D, fbo_brush_preview.texture_id);

            gl::render_quad();
        }
        gl::frame_buffer_unbind();
    }
}
