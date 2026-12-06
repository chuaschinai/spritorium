#pragma once

#include <vector>
#include <unordered_map>
#include <string>

#include <glad/glad.h>
#include <SDL3/SDL_video.h>

#include "core/io.hpp"
#include "task.hpp"
#include "core/shader.hpp"
#include "editor/view.hpp"
#include "tools/tool_manager.hpp"
#include "tools/tool_base.hpp"
#include "manager_application_close_request.hpp"


namespace editor { struct ViewContext; }

inline constexpr const char* AppVersion = "0.1.0";

using CanvasContext = SpriteContext;

namespace app
{

    struct AppState
    {
        AppState()
            : gl_context(nullptr)
            , window(nullptr)
            , is_running(true)
            , demo_window(false)
            , selected_view(-1)
            , uncapped_framerate(false)
            , request_close_application(false)
            , modal_save_before_close(false)
            , current_drawing_view(nullptr)
        {};

        spto::TaskManager task;
        std::unordered_map<std::string, std::unique_ptr<gl::Shader>> shaders;
        std::vector<editor::RefSprite> sprites;
        std::vector<std::unique_ptr<editor::ViewContext>> views;
        std::unique_ptr<ToolManager> tools;
        SDL_GLContext gl_context;
        SDL_Window* window;
        ImGuiWindow* current_drawing_view;
        ManagerApplicationCloseRequest app_close_request;

        CanvasContext canvas_context;

        int selected_view;
        bool is_running;
        bool demo_window;
        bool uncapped_framerate;
        bool request_close_application;
        bool modal_save_before_close;

        template <typename T, typename... Args>
        void create_task(Args&&... args) { task.push(std::make_unique<T>(std::forward<Args>(args)...)); }
        void process_tasks() { task.process(); }

        gl::Shader& find_shader(const std::string& name);
        void load_shader_from_data(const std::string& shader_name, std::string_view fragment, std::string_view vertex = gl::vert_default());

        editor::RefSprite get_current_sprite();
        editor::RefSprite create_sprite(const std::string& name, int width, int height);
        editor::RefSprite create_sprite_from_bitmaps(const std::string& name, const std::vector<Bitmap>& bitmaps);
        editor::RefSprite create_sprite_from_document_record(const io::DocumentRecord& r, const std::string& filepath = "");

        editor::ViewContext* get_view_by_id(int id);
        editor::ViewContext* get_current_view();
        void select_view(int id);
    };
};

inline app::AppState g_ctx;