#pragma once

#include <string>

#include <imgui.h>
#include <imgui_internal.h>
#include <IconsFontAwesome6.h>

#include "core/gfx.hpp"
#include "sprite.hpp"
#include "app/imgui_custom_widgets.hpp"

namespace editor
{

    inline std::vector<float> g_scale_list = {
        0.25f, 0.33f, 0.50f, 1.00f, 2.00f, 3.000f,
        4.00f, 5.00f, 6.00f, 8.00f, 12.0f, 18.00f,
        28.0f, 38.0f, 50.0f, 70.0f, 90.0f, 128.0f
    };

    struct ViewContext
    {
        ImVec2 mouse_canvas;
        ImGuiWindow* my_im_gui_window;
        RefSprite sprite;
        std::string name;
        int id;
        bool open;
        bool hover_canvas;
        bool window_hovered;
        bool request_close;

        ImGui::TransformState transform_controller;

        ViewContext(RefSprite& sprite_doc);
        ~ViewContext();

        const char* get_name() const { return name.c_str(); }
        const float get_scale() const { return g_scale_list[scale_index]; }

        bool render();
        void center_canvas();

    private:
        ImVec2              avail;
        ImVec2              last_content_avail;
        ImVec2              offset;
        int                 scale_index;
        gfx::FrameBuffer    fbo_view_port;
        gfx::FrameBuffer    fbo_brush_preview;
        
        void frame_update();
    };

}