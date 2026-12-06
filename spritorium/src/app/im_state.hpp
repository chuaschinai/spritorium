#pragma once

#include <memory>

#include <imgui.h>

struct SDL_Window;

struct ImState
{
    ImGuiID dock_central_id;
    bool modal_open_create_new_canvas;
    bool modal_open_save_before_close;
    bool modal_open_export_image;

    ImState(SDL_Window* window, void* gl);

    void render_new_frame();
    void render_frame();
    void render_main_menu();
    void render_sub_menu();
    void render_footer();
    void render_tool_menu();
    void render_layers();
    void render_color_picker();
    void render_debug();
    void render_modal_create_new_canvas();
    void render_modal_save_before_close();
    void render_modal_export_image();

private:
    SDL_Window* window;
    void* gl_context;
};

inline std::unique_ptr<ImState> g_im;