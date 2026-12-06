#include "application.hpp"

#include <chrono>

#include <SDL3/SDL_init.h>
#include <SDL3/SDL_dialog.h>
#include <SDL3/SDL_timer.h>

#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_opengl3.h>

#include <stb_image.h>

#include "core/types.hpp"
#include "core/gl.hpp"
#include "core/shader.hpp"
#include "core/io.hpp"
#include "logger.hpp"
#include "app/task.hpp"
#include "app/app_state.hpp"
#include "app/im_state.hpp"
#include "system/dialog.hpp"
#include "tools/tool_manager.hpp"
#include "editor/view.hpp"

Application::Application()
{
    logger_init();

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        throw std::runtime_error(
            std::string("SDL_Init failed: ") + SDL_GetError()
        );
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);

    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    g_ctx.window = SDL_CreateWindow("Spritorium", 1366, 768, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!g_ctx.window)
    {
        SDL_Quit();
        throw std::runtime_error(
            std::string("SDL_CreateWindow failed: ") + SDL_GetError()
        );
    }

    g_ctx.gl_context = SDL_GL_CreateContext(g_ctx.window);
    if (!g_ctx.gl_context)
    {
        SDL_DestroyWindow(g_ctx.window);
        SDL_Quit();
        throw std::runtime_error(
            std::string("SDL_GL_CreateContext failed: ") + SDL_GetError()
        );
    }

    SDL_GL_MakeCurrent(g_ctx.window, g_ctx.gl_context);
    SDL_GL_SetSwapInterval(0);

    SDL_SetWindowPosition(g_ctx.window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    SDL_ShowWindow(g_ctx.window);

    if (!gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress))
    {
        SDL_GL_DestroyContext(g_ctx.gl_context);
        SDL_DestroyWindow(g_ctx.window);
        SDL_Quit();
        
        throw std::runtime_error(
            std::string("gladLoaderGLLoader failed")
        );
    }

    gl::setup_open_gl_debugging();
    gl::g_quad.reset(gl::init_quad());

    g_im = std::make_unique<ImState>(g_ctx.window, g_ctx.gl_context);

    g_ctx.tools = std::make_unique<ToolManager>();

    g_ctx.load_shader_from_data("blit", gl::frag_blit());
    g_ctx.load_shader_from_data("subwhite", gl::frag_subwhite());
    g_ctx.load_shader_from_data("composite", gl::frag_composite());
    g_ctx.load_shader_from_data("canvas", gl::frag_canvas());
    g_ctx.load_shader_from_data("blit_brush", gl::frag_blit_brush());

#ifdef DEBUG
    const int w = 128;
    const int h = 128;
    const auto canvas = g_ctx.create_sprite("Example", w, h);
    const auto layer = canvas->create_layer();
    for (int y = 0; y < h; ++y)
    {
        for (int x = 0; x < w; ++x)
        {
            uint8_t r = (uint8_t)(x^y);
            uint8_t g = (uint8_t)(y);
            uint8_t b = (uint8_t)(x);
            layer->set_pixel(x, y, { r, g, b });
        }
    }
#endif
}

void Application::begin()
{
    fps_start = std::chrono::high_resolution_clock::now();
}

void Application::end()
{
    if (g_ctx.uncapped_framerate) { return; }

    const auto fps_end = std::chrono::high_resolution_clock::now();
    const std::chrono::duration<double, std::milli> elapsed { fps_end - fps_start };

    if (elapsed < fps_target) {
        const auto remaining { fps_target - elapsed };
        SDL_DelayPrecise(std::chrono::duration_cast<std::chrono::nanoseconds>(remaining).count());
    }
}

void Application::run()
{
    begin();

    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        ImGui_ImplSDL3_ProcessEvent(&event);
        switch (event.type)
        {
            case SDL_EVENT_QUIT:
                g_ctx.app_close_request.request_close = true;
                if (g_ctx.sprites.empty())
                {
                    g_ctx.is_running = false;
                }
                else
                {
                    for (const auto& view : g_ctx.views)
                    {
                        g_ctx.app_close_request.add_view_id_to_close(view->id);
                    }
                }
            break;
            case SDL_EVENT_WINDOW_RESIZED:
            {
                int w, h;
                SDL_GetWindowSize(g_ctx.window, &w, &h);
                glViewport(0, 0, w, h);
            } break;
        }
    }
    
    g_im->render_new_frame();

    /*
     * ImGui Default Windows
     */
    g_im->render_main_menu();
    g_im->render_sub_menu();
    g_im->render_footer();
    g_im->render_tool_menu();
    g_im->render_layers();
    g_im->render_color_picker();
    g_im->render_debug();
    g_im->render_modal_create_new_canvas();
    g_im->render_modal_save_before_close();
    g_im->render_modal_export_image();

    if (g_ctx.demo_window)
    {
        ImGui::ShowDemoWindow(&g_ctx.demo_window);
    }

    static ImGuiIO& io = ImGui::GetIO();

    // Pending close views
    if (!g_ctx.app_close_request.is_empty())
    {
        const int view_id = g_ctx.app_close_request.get_top_id();

        if (const auto& view = g_ctx.get_view_by_id(view_id))
        {
            if (!view->sprite->is_unsaved_document)
            {
                g_ctx.create_task<spto::TaskDestroyView>(view_id);
                g_ctx.create_task<spto::TaskDestroyDocument>(view->sprite);
                g_ctx.app_close_request.pending_view_ids_to_close.pop_back();
                g_im->modal_open_save_before_close = false;
            }
            else
            {
                g_im->modal_open_save_before_close = true;
            }
        }
    }
    else
    {
        g_im->modal_open_save_before_close = false;
        if (g_ctx.app_close_request.request_close)
        {
            g_ctx.is_running = false;
        }
    }

    // Render views/documents
    for (const auto& view : g_ctx.views) 
    {
        const auto& dc = view->sprite;

        dc->render_process();

        const int flags = (dc->is_unsaved_document ? ImGuiWindowFlags_UnsavedDocument : 0) | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar;
        if (!ImGui::Begin(view->get_name(), &view->open, flags))
        {
            ImGui::End();
            continue;
        }

        if (!view->open)
        {
            if (dc->is_unsaved_document)
            {
                g_ctx.app_close_request.add_view_id_to_close(view->id);
                view->open = true;
            }
            else
            {
                g_ctx.create_task<spto::TaskDestroyView>(view->id);
                g_ctx.create_task<spto::TaskDestroyDocument>(view->sprite);
            }
        }
                
        const bool interact = view->render();
        
        if (interact)
        {
            g_ctx.select_view(view->id);
        }

        ImGui::End();
    }

    // CTRL + S (quick save)
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S) && !g_ctx.sprites.empty())
    {
        auto sprite = g_ctx.get_current_sprite();

        if (sprite->filepath.empty())
        {
            auto ptr = std::make_unique<editor::RefSprite>(sprite);

            dl::DialogFileSaveContext ctx
            {
                .userdata = ptr.release(),
                .success = [](const std::string& filepath, const std::string&, void* userdata)
                {
                    editor::RefSprite* sprite = static_cast<editor::RefSprite*>(userdata);
                    g_ctx.create_task<spto::TaskSaveDocument>(*sprite, filepath);
                    delete sprite;
                },
                .filters = {{"Spritorium Files", "spto"}}
            };

            dl::file_save(ctx);
        }
        else
        {
            if (io::write_document_on_disk(sprite->filepath, sprite))
            {
                sprite->is_unsaved_document = false;
            }
        }
    }

    if (const editor::ViewContext* active_view = g_ctx.get_current_view())
    {
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Z))
        {
            active_view->sprite->history.undo();
        }
        
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Y))
        {
            active_view->sprite->history.redo();
        }

        g_ctx.canvas_context.sprite = active_view->sprite;
        g_ctx.canvas_context.mouse = Vec2(active_view->mouse_canvas.x, active_view->mouse_canvas.y);
        g_ctx.canvas_context.is_mouse_move = (io.MouseDelta.x != 0 || io.MouseDelta.y);
        g_ctx.canvas_context.hover = active_view->hover_canvas;
        g_ctx.canvas_context.current_brush = g_ctx.tools->current_brush.get();

        // static SpriteContext ctx {};
        // ctx.sprite = active_view->sprite;
        // ctx.mouse = Vec2(active_view->mouse_canvas.x, active_view->mouse_canvas.y);
        // ctx.is_mouse_move = (io.MouseDelta.x != 0 || io.MouseDelta.y);
        // ctx.hover = active_view->hover_canvas;
        // ctx.current_brush = g_ctx.tools->current_brush.get();

        static KeyState key {};
        key.shift = io.KeyShift;
        key.ctrl = io.KeyCtrl;

        auto* tool = g_ctx.tools->get_active_tool();
        assert(tool && "GetActiveTool returning invalid pointer data!");

        ImGuiContext* imctx = ImGui::GetCurrentContext();

        if (imctx->HoveredWindow == active_view->my_im_gui_window)
        {
            if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            {
                tool->mouse_pressed(g_ctx.canvas_context, key, g_ctx.tools->color);
                g_ctx.current_drawing_view = active_view->my_im_gui_window;
            }
        }
        
        if (g_ctx.current_drawing_view == active_view->my_im_gui_window)
        {
            if (imctx->ActiveIdWindow == active_view->my_im_gui_window)
            {
                if (ImGui::IsMouseDown(ImGuiMouseButton_Left))
                {
                    tool->mouse_down(g_ctx.canvas_context, key, g_ctx.tools->color);
                }
            }
            
            if (ImGui::IsMouseReleased(ImGuiMouseButton_Left))
            {
                tool->mouse_released(g_ctx.canvas_context, key, g_ctx.tools->color);
                g_ctx.current_drawing_view = nullptr;
                active_view->sprite->is_unsaved_document = true;
            }
        }

    }

    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    g_im->render_frame();

    g_ctx.process_tasks();

    SDL_GL_SwapWindow(g_ctx.window);

    end();
}

Application::~Application()
{
    g_ctx.views.clear();
    g_ctx.sprites.clear();
    g_ctx.shaders.clear();
    g_ctx.tools.reset();

    if (ImGui::GetCurrentContext())
    {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();
    }

    if (g_ctx.gl_context)
    {
        SDL_GL_DestroyContext(g_ctx.gl_context);
    }

    if (g_ctx.window)
    {
        SDL_DestroyWindow(g_ctx.window);
    }
    
    SDL_Quit();
}