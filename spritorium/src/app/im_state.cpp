#include "im_state.hpp"

#include <filesystem>

#include <SDL3/SDL_video.h>
#include <SDL3/SDL_dialog.h>
#include <SDL3/SDL_events.h>

#include <stb_image_write.h>

#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_opengl3.h>
#include <IconsFontAwesome6.h>

#include "app/logger.hpp"
#include "app_state.hpp"
#include "core/io.hpp"
#include "core/utils.hpp"
#include "imgui_custom_widgets.hpp"
#include "imgui_styles.hpp"
#include "system/dialog.hpp"
#include "editor/sprite.hpp"
#include "editor/view.hpp"
#include "tools/tool_manager.hpp"

static ImGuiErrorRecoveryState g_imgui_error_state;

static bool g_open_window_debug { false };

static void no_window_menu_button()
{
    ImGuiWindowClass window_class;
    window_class.DockNodeFlagsOverrideSet = ImGuiDockNodeFlags_NoWindowMenuButton;
    ImGui::SetNextWindowClass(&window_class);
}

ImState::ImState(SDL_Window* window, void* gl_context)
    : window(window)
    , gl_context(gl_context)
    , modal_open_save_before_close(false)
    , modal_open_export_image(false)
{
    // imgui init
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigDockingWithShift = true;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.Fonts->AddFontFromFileTTF(util::file_from_resources_folder("Roboto-Medium.ttf").c_str(), 16.0f, nullptr);
    ImFontConfig config;
    config.SizePixels = 14.0f;
    config.MergeMode = true;
    io.Fonts->AddFontFromFileTTF(util::file_from_resources_folder("fa-solid-900.ttf").c_str(), 0.0f, &config);

    // ImGui::StyleColorsDark();
    // StyleGruvbox();

    ImGuiStyle& style = ImGui::GetStyle();
    float main_scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
    style.ScaleAllSizes(main_scale);
    style.FontScaleDpi = main_scale;
    style.DockingNodeHasCloseButton = false;

    ImGui_ImplSDL3_InitForOpenGL(window, gl_context);
    ImGui_ImplOpenGL3_Init("#version 330 core");

    spto::info("[ImGui] initialized with success");
}

void ImState::render_new_frame() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();

#ifdef DEBUG
    ImGui::ErrorRecoveryStoreState(&g_imgui_error_state);
#endif
    
    static bool once = false;

    dock_central_id = ImGui::GetID("Dockspace");
    
    ImGui::DockSpaceOverViewport(dock_central_id, ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);

    if (!once) {
        once = true;

        ImGui::DockBuilderRemoveNodeChildNodes(dock_central_id);
        ImGui::DockBuilderAddNode(dock_central_id, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(dock_central_id, ImGui::GetMainViewport()->Size);

        ImGuiID dock_top, dock_middle_left, dock_middle_right, dock_right_up;

        // tools
        ImGui::DockBuilderSplitNode(dock_central_id, ImGuiDir_Left, 0.0f, &dock_middle_left, &dock_central_id);
        ImGui::DockBuilderDockWindow("##Tools", dock_middle_left);
        ImGui::DockBuilderSetNodeSize(dock_middle_left, ImVec2(26.0f + ImGui::GetStyle().WindowPadding.x * 2, 1));
        if (ImGuiDockNode* node = ImGui::DockBuilderGetNode(dock_middle_left))
        {
            node->SetLocalFlags(
                node->LocalFlags
                | ImGuiDockNodeFlags_NoDockingSplit
                | ImGuiDockNodeFlags_NoDockingOverMe
                | ImGuiDockNodeFlags_NoResize
                | ImGuiDockNodeFlags_NoTabBar
            );
        }

        // layers
        ImGui::DockBuilderSplitNode(dock_central_id, ImGuiDir_Right, 0.25f, &dock_middle_right, &dock_central_id);
        ImGui::DockBuilderDockWindow("Layers", dock_middle_right);

        // color
        ImGui::DockBuilderSplitNode(dock_middle_right, ImGuiDir_Up, 0.4f, &dock_right_up, &dock_middle_right);
        ImGui::DockBuilderDockWindow("Color", dock_right_up);

        if (ImGuiDockNode* center_node = ImGui::DockBuilderGetNode(dock_central_id)) {
            center_node->SetLocalFlags(center_node->LocalFlags | ImGuiDockNodeFlags_CentralNode | ImGuiDockNodeFlags_NoWindowMenuButton);
        }

        ImGui::DockBuilderFinish(dock_central_id);
    }
}

void ImState::render_frame() {
#ifdef DEBUG
    ImGui::ErrorRecoveryTryToRecoverState(&g_imgui_error_state);
#endif

    ImGui::Render();

    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

static int mdc_euclidean(int a, int b) { return (b == 0 ? a : mdc_euclidean(b, a % b)); }

static constexpr float menu_height = 32.0f;
void ImState::render_main_menu()
{
    ImGuiStyle& style = ImGui::GetStyle();

    if (ImGui::BeginMainMenuBar())
    {
        if (ImGui::BeginMenu("File"))
        {
            if (ImGui::MenuItem("New Canvas"))
            {
                modal_open_create_new_canvas = true;
            }

            if (ImGui::MenuItem("Open"))
            {
                dl::DialogFileOpenContext ctx
                {
                    .success = [](const std::vector<std::string>& filepaths, void* userdata)
                    {
                        for (const auto& path : filepaths)
                        {
                            const auto dc = io::read_document_from_disk(path);
                            if (std::holds_alternative<io::DocumentRecord>(dc))
                            {
                                g_ctx.create_task<spto::TaskLoadDocument>(
                                    std::get<io::DocumentRecord>(dc),
                                    path
                                );
                            }
                        }
                    },    
                    .location = std::filesystem::temp_directory_path().string(),
                    .filters = {{"Spritorium Files", "spto"}},
                    .allow_many = true,
                };

                dl::file_open(ctx);
            }
            
            if (ImGui::MenuItem("Import"))
            {
                dl::DialogFileOpenContext ctx
                {
                    .success = [](const std::vector<std::string>& filepaths, void* userdata)
                    {
                        for (const auto& path : filepaths)
                        {
                            std::string filename_width_ext = path.substr(path.find_last_of("\\") + 1);
                            std::string filename = filename_width_ext;
                            if (filename_width_ext != path)
                            {
                                filename = filename_width_ext.substr(0, filename_width_ext.find_last_of("."));
                            }
                            g_ctx.create_task<spto::TaskLoadImageFromDisk>(path, filename);
                        }
                    },    
                    .location = std::filesystem::temp_directory_path().string(),
                    .filters = {
                        { "PNG images", "png" },
                        { "JPEG images", "jpg;jpeg" },
                        { "Bitmap images", "bmp" },
                    },
                    .allow_many = true,
                };

                dl::file_open(ctx);
            }

            if (ImGui::MenuItem("Export", nullptr, false, !g_ctx.views.empty()))
            {
                modal_open_export_image = true;
            }

            ImGui::Separator();
            if (ImGui::MenuItem("Exit"))
            {
                SDL_Event e {};
                e.type = SDL_EVENT_QUIT;
                SDL_PushEvent(&e);
            }
            
#if DEBUG

            ImGui::Separator();
            if (ImGui::MenuItem("Demo Window", NULL, g_ctx.demo_window))
            {
                g_ctx.demo_window = !g_ctx.demo_window;
            }

            if (ImGui::MenuItem("Debug", nullptr, g_open_window_debug))
            {
                g_open_window_debug = !g_open_window_debug;
            }

#endif

            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }
    
}

void ImState::render_sub_menu()
{
    ImGuiStyle& style = ImGui::GetStyle();

    const float height_add = 12.0f;
    const float height = ImGui::GetFrameHeight() + style.DockingSeparatorSize * 2.0f + height_add;
    const int flags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings;
    
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(style.DockingSeparatorSize, style.DockingSeparatorSize));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImGui::GetColorU32(ImGuiCol_Border));
    const bool is_open = ImGui::BeginViewportSideBar("##SubMenu", nullptr, ImGuiDir_Up, height, flags);
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
   
    if (is_open)
    {
        ImDrawList* drawlist = ImGui::GetWindowDrawList();
        
        // fake bg
        const ImVec2 cursor_screen = ImGui::GetCursorScreenPos();
        const ImVec2 p_min = cursor_screen;
        const ImVec2 p_max = p_min + ImVec2(ImGui::GetContentRegionAvail().x, height - style.DockingSeparatorSize * 2.0f);
        drawlist->AddRectFilled(p_min, p_max, ImGui::GetColorU32(ImGuiCol_WindowBg), style.WindowRounding);

        const ImVec2 cursor = ImGui::GetCursorPos();
        ImGui::SetCursorPosX(cursor.x + style.WindowPadding.x);
        ImGui::SetCursorPosY(cursor.y + height_add / 2.0f);

        ImGui::Text("%s", get_name_from_tool_type(g_ctx.tools->active_tool));
        
        ImGui::SameLine();
        if (g_ctx.tools->active_tool != ToolType::Pipette && g_ctx.tools->active_tool != ToolType::Bucket)
        {
            
            if (ImGui::Button(g_ctx.tools->active_brush_shape == BrushShape::Square ? ICON_FA_SQUARE : ICON_FA_CIRCLE, ImVec2(22.0f, 22.0f)))
            {
                ImGui::OpenPopup("##SelectBrushShape");
            }

            if (ImGui::BeginPopup("##SelectBrushShape", ImGuiWindowFlags_NoMove))
            {
                if (ImGui::Button(ICON_FA_SQUARE))
                {
                    g_ctx.tools->set_brush_shape(BrushShape::Square);
                    ImGui::CloseCurrentPopup();
                }

                ImGui::SameLine();
                if (ImGui::Button(ICON_FA_CIRCLE))
                {
                    g_ctx.tools->set_brush_shape(BrushShape::Circle);
                    ImGui::CloseCurrentPopup();
                }

                ImGui::EndPopup();
            }

            ImGui::SameLine();
            ImGui::SetNextItemWidth(128.0f);
            if (ImGui::SliderInt("Size", &g_ctx.tools->brush_size, 1, 32, "%dpx"))
            {
                g_ctx.tools->brush_update();
            }
        }
    }

    ImGui::End();
}

void ImState::render_footer()
{
    ImGuiViewportP* viewport = (ImGuiViewportP*)(void*)ImGui::GetMainViewport();

    float height = ImGui::GetFrameHeight();
    ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_MenuBar;
    if (!ImGui::BeginViewportSideBar("Footer", viewport, ImGuiDir_Down, height, window_flags))
    {
        ImGui::End();
        return;
    }

    ImGui::BeginMenuBar();

    const ImGuiStyle& style = ImGui::GetStyle();

    if (const auto* view = g_ctx.get_current_view())
    {
        ImGui::Text(ICON_FA_ARROW_POINTER " (%.0f, %.0f)", view->mouse_canvas.x, view->mouse_canvas.y);
        ImGui::Text(ICON_FA_MAGNIFYING_GLASS " %.2fx", view->get_scale());

        char str_ver[16];
        ImFormatString(str_ver, 16, "v%s", AppVersion);

        const float width = ImGui::GetWindowWidth();
        ImGui::SetCursorPosX(width - ImGui::CalcTextSize(str_ver).x - style.WindowPadding.x);
        ImGui::TextDisabled("%s", str_ver);
    }

    ImGui::EndMenuBar();

    ImGui::End();
}

void ImState::render_tool_menu() {
    auto& tools = g_ctx.tools;

    const ImGuiStyle& style = ImGui::GetStyle();

    ImGui::Begin("##Tools", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar);

    static const ImVec2 size(24.0f, 24.0f);

    if (ImGui::button_icon_selected(ICON_FA_PENCIL, tools->active_tool == ToolType::Pencil, "Pencil"))
    {
        tools->set_active(ToolType::Pencil);
    }

    if (ImGui::button_icon_selected(ICON_FA_ERASER, tools->active_tool == ToolType::Eraser, "Eraser"))
    {
        tools->set_active(ToolType::Eraser);
    }

    if (ImGui::button_icon_selected(ICON_FA_SQUARE_FULL, tools->active_tool == ToolType::Rectangle, "Rectangle"))
    {
        tools->set_active(ToolType::Rectangle);
    }

    if (ImGui::button_icon_selected(ICON_FA_CIRCLE, tools->active_tool == ToolType::Ellipse, "Ellipse"))
    {
        tools->set_active(ToolType::Ellipse);
    }

    if (ImGui::button_icon_selected(ICON_FA_EYE_DROPPER, tools->active_tool == ToolType::Pipette, "Pipette"))
    {
        tools->set_active(ToolType::Pipette);
    }

    if (ImGui::button_icon_selected(ICON_FA_BUCKET, tools->active_tool == ToolType::Bucket, "Bucket"))
    {
        tools->set_active(ToolType::Bucket);
    }

    ImGui::End();
}

void ImState::render_layers()
{
    const auto* view = g_ctx.get_current_view();

    no_window_menu_button();

    ImGui::Begin("Layers");

    if (!view)
    {
        ImGui::Text("No view selected...");
        ImGui::End();
        return;
    }
    
    const auto sprite = view->sprite;

    const ImGuiStyle& style = ImGui::GetStyle();
    const ImGuiPlatformIO& platform_io = ImGui::GetPlatformIO();

    static const float title_height = ImGui::GetCursorPosY();
    static const float bottom_menu_height { ImGui::GetFrameHeightWithSpacing() };
    static const float thumb_size { 48.0f };
    const float avail_y = ImGui::GetContentRegionAvail().y;

    static char temp_name[64];

    ImGui::BeginChild("##container", ImVec2(0.0f, avail_y - bottom_menu_height - ImGui::GetCursorPosY() + title_height), ImGuiChildFlags_FrameStyle);

    for (int i = sprite->layers.size(); i-- > 0;)
    {        
        const auto& layer = sprite->layers.at(i);

        const ImVec2 prev_cursor = ImGui::GetCursorPos();
        const bool selected = (sprite->active_layer_index == i);

        ImGui::PushID(i);

        if (ImGui::Selectable("##selectable", selected, ImGuiSelectableFlags_AllowOverlap, ImVec2(0, thumb_size)))
        {
            sprite->select_layer(i);
        }

        // Open popup Layer Settings
        if (ImGui::IsItemActive() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && !ImGui::IsPopupOpen("Layer Settings"))
        {
            ImGui::OpenPopup("Layer Settings");
            ImFormatString(temp_name, 64, "%s", layer->name.c_str());
        }

        // Layer Settings popup
        if (ImGui::BeginPopup("Layer Settings"))
        {
            ImGui::SetNextItemWidth(192.0f);
            if (ImGui::InputText("Name", temp_name, 64))
            {
                layer->name = temp_name;
            }
            ImGui::Checkbox("Hidden", &layer->is_hidden);

            ImGui::Separator();
            if (ImGui::Button("Ok", ImVec2(ImGui::GetContentRegionAvail().x, 0.0f)))
            {
                ImGui::CloseCurrentPopup();
            }

            ImGui::EndPopup();
        }

        ImGui::PopID();

        if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_None))
        {
            ImGui::SetDragDropPayload("DND", &i, sizeof(int));

            ImGui::Text("%s", layer->name.c_str());

            ImGui::EndDragDropSource();
        }

        if (ImGui::BeginDragDropTarget())
        {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("DND"))
            {
                int payload_n = *(const int*)payload->Data;
                auto layer_payload = sprite->layers.at(payload_n);

                auto prev_list = sprite->layers;

                sprite->layers.erase(sprite->layers.begin() + payload_n);
                sprite->layers.insert(sprite->layers.begin() + i, layer_payload);
                sprite->is_unsaved_document = true;
                sprite->select_layer(i);

                sprite->history.commit(std::make_unique<editor::CommandLayerStateList>(sprite.get(), prev_list, sprite->layers));
            }

            ImGui::EndDragDropTarget();
        }

        ImGui::SameLine();
        ImGui::SetCursorPosX(prev_cursor.x + style.FramePadding.x);
        ImGui::SetCursorPosY(prev_cursor.y + thumb_size / 2.0f - 13.0f);
        
        ImGui::PushID(i);
        if (ImGui::button_icon_selected(layer->is_hidden ? ICON_FA_EYE_SLASH : ICON_FA_EYE, layer->is_hidden))
        {
            layer->is_hidden = !layer->is_hidden;
            sprite->is_unsaved_document = true;
        }
        ImGui::PopID(); 

        ImGui::SameLine();
        const ImVec2 p_min = ImGui::GetCursorScreenPos();

        ImGui::SetCursorPos(ImGui::GetCursorPos() + ImVec2(2.0f, 2.0f));
        ImGui::Image(layer->get_texture(), ImVec2(thumb_size - 4.0f, thumb_size - 4.0f));

        ImGui::GetWindowDrawList()->AddRect(p_min, p_min + ImVec2(thumb_size, thumb_size), ImColor(255, 255, 255, 40));
        
        ImGui::SameLine();
        ImGui::Text("%s", layer->name.c_str());
    }
    
    ImGui::EndChild();

    if (ImGui::Button("Create"))
    {
        sprite->create_layer(sprite->active_layer_index);
        sprite->is_unsaved_document = true;
    }
    
    ImGui::SameLine();
    if (ImGui::Button("Delete"))
    {
        sprite->delete_layer(sprite->active_layer_index);
        sprite->is_unsaved_document = true;
    }

    ImGui::End();
}

void ImState::render_color_picker()
{ 
    no_window_menu_button();

    if (ImGui::Begin("Color"))
    {
        float col[4];
        g_ctx.tools->color.to_float4(col);
        if (ImGui::ColorPicker4("Color picker", col))
        {
            g_ctx.tools->set_brush_color(col);
        }
    }
    ImGui::End();
}

void ImState::render_debug()
{
    if (!g_open_window_debug) { return; }

    if (!ImGui::Begin("Debug", &g_open_window_debug))
    {
        ImGui::End();
        return;
    }

    ImGui::Checkbox("Uncapped Framerate", &g_ctx.uncapped_framerate);
    ImGui::Text("FPS: %.2f", ImGui::GetIO().Framerate);

    ImGui::SeparatorText("Application");
    ImGui::BulletText("PendingViewIdsToClose: %llu", g_ctx.app_close_request.pending_view_ids_to_close.size());
    ImGui::BulletText("Max History size: (%d)MB", MAX_MB_HISTORY_SIZE);

    ImGui::SeparatorText("Sprite Documents");
    ImGui::BulletText("Count: %llu", g_ctx.sprites.size());

    const auto dc = g_ctx.get_current_sprite();
    if (dc)
    {
        ImGui::BulletText("Active: %s", dc->name.c_str());
    }
    else {
        ImGui::BulletText("Active: (No view selected...)");
    }

    for (const auto& sprite : g_ctx.sprites)
    {
        if (ImGui::TreeNode(sprite->name.c_str()))
        {
            ImGui::BulletText("Filepath: %s", sprite->filepath.c_str());
            ImGui::BulletText("Size: %d, %d", sprite->size.x, sprite->size.y);
            ImGui::BulletText("Count layers: %llu", sprite->layers.size());
            ImGui::BulletText("History size: (%.2f)kB, (%.2f)MB", sprite->history.total_bytes / 1000, sprite->history.total_bytes / 1000000);

            uint32_t tex_canvas_id = sprite->get_renderer(editor::RenderType::Canvas).texture_id;
            ImGui::Text("Canvas %d", tex_canvas_id);
            ImGui::SameLine();
            ImGui::ImageWithBg(tex_canvas_id, ImVec2(64, 64), {}, {1,1}, {0.3, 0.3, 0.3, 0.3});

            uint32_t tex_layer_scratch_id = sprite->get_scratch_layer()->texture.id;
            ImGui::Text("ScratchLayer %d", tex_layer_scratch_id);
            ImGui::SameLine();
            ImGui::ImageWithBg(tex_layer_scratch_id, ImVec2(64, 64), {}, {1,1}, {0.3, 0.3, 0.3, 0.3});

            if (ImGui::TreeNode("Others Renderers"))
            {
                ImGui::Text("Scratch");
                ImGui::SameLine();
                ImGui::ImageWithBg(sprite->get_renderer(editor::RenderType::Scratch).texture_id, ImVec2(64, 64), {}, {1,1}, {0.3, 0.3, 0.3, 0.3});
                ImGui::Text("Aux0");
                ImGui::SameLine();
                ImGui::ImageWithBg(sprite->get_renderer(editor::RenderType::Aux0).texture_id, ImVec2(64, 64), {}, {1,1}, {0.3, 0.3, 0.3, 0.3});
                ImGui::Text("Aux1");
                ImGui::SameLine();
                ImGui::ImageWithBg(sprite->get_renderer(editor::RenderType::Aux1).texture_id, ImVec2(64, 64), {}, {1,1}, {0.3, 0.3, 0.3, 0.3});

                ImGui::TreePop();
            }

            ImGui::TreePop();
        }
    }

    ImGui::End();
}

void ImState::render_modal_create_new_canvas()
{
    if (modal_open_create_new_canvas)
    {
        ImGui::OpenPopup("Create New Canvas");
    }

    ImGuiViewport* viewport = ImGui::GetMainViewport();
    const ImVec2 center = viewport->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

    if (ImGui::BeginPopupModal("Create New Canvas", &modal_open_create_new_canvas, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove))
    {
        static char name[256] = "Untitled";
        ImGui::InputText("Name", name, 256);
        
        static int size[2] { 64, 64 };
        int n = mdc_euclidean(size[0], size[1]);
        ImGui::Text("Aspect ratio (%d:%d)", size[0] / n, size[1] / n);

        if (ImGui::InputInt2("Size", size))
        {
            size[0] = ImClamp(size[0], 1, 2048);
            size[1] = ImClamp(size[1], 1, 2048);
        }

        ImGui::Separator();

        if (ImGui::Button("Create"))
        {
            g_ctx.create_sprite(name, size[0], size[1])->create_layer();
            modal_open_create_new_canvas = false;
        }

        ImGui::SameLine();
        if (ImGui::Button("Cancel"))
        {
            modal_open_create_new_canvas = false;
        }

        ImGui::EndPopup();
    }
}

void ImState::render_modal_save_before_close()
{
    if (g_ctx.views.empty() || g_ctx.app_close_request.is_empty())
    {
        modal_open_save_before_close = false;
    }

    if (modal_open_save_before_close && !ImGui::IsPopupOpen("Save before close?"))
    {
        ImGui::OpenPopup("Save before close?");
    }

    const ImVec2 viewport_size = ImGui::GetMainViewport()->Size;

    int flags = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove;

    if (!ImGui::BeginPopupModal("Save before close?", &modal_open_save_before_close, flags))
    {
        return;
    }

    const ImVec2 pos = ImVec2(viewport_size - ImGui::GetWindowSize()) / 2.0f;
    ImGui::SetWindowPos(pos);

    auto* const view = g_ctx.get_view_by_id(g_ctx.app_close_request.get_top_id());
    const auto& dc = view->sprite;

    ImGui::Text("Do you want to save before closing?");
    ImGui::BulletText("%s", dc->name.c_str());
    ImGui::Separator();

    if (!dc->filepath.empty())
    {
        if (ImGui::Button("Save", ImVec2(128.0f, 0.0f)))
        {
            g_ctx.create_task<spto::TaskSaveDocument>(view->sprite, dc->filepath);
        }
    }
    else
    {
        if (ImGui::Button("Save As", ImVec2(128.0f, 0.0f)))
        {
            dl::DialogFileSaveContext ctx
            {
                .userdata = view,
                .success = [](const std::string& filepath, const std::string&, void* userdata)
                {
                    editor::ViewContext* view = static_cast<editor::ViewContext*>(userdata);
                    g_ctx.create_task<spto::TaskSaveDocument>(view->sprite, filepath);
                },
                .filters = {{"Spritorium Files", "spto"}}
            };

            dl::file_save(ctx);
        }
    }
    
    ImGui::SameLine();
    if (ImGui::Button("Discard"))
    {
        view->request_close = true;
    }

    ImGui::SameLine();
    if (ImGui::Button("Cancel"))
    {
        g_ctx.app_close_request.cancel();
        ImGui::CloseCurrentPopup();
    }

    if (view->request_close)
    {
        g_ctx.app_close_request.pending_view_ids_to_close.pop_back();
        g_ctx.create_task<spto::TaskDestroyView>(view->id);
        g_ctx.create_task<spto::TaskDestroyDocument>(view->sprite);
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

void ImState::render_modal_export_image()
{
    auto* sprite = g_ctx.get_current_sprite().get();

    if (!sprite)
    {
        return;
    }

    static char folder[256];
    static char filename[64];
    static bool invalid_folder = false;

    if (modal_open_export_image && !ImGui::IsPopupOpen("Export Image"))
    {
        ImGui::OpenPopup("Export Image");
        std::snprintf(folder, 256, "%s", std::filesystem::temp_directory_path().string().c_str());
        std::snprintf(filename, 64, "%s", sprite->name.c_str());
    }

    ImGuiViewport* viewport = ImGui::GetMainViewport();
    const ImVec2 center = viewport->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

    if (!ImGui::BeginPopupModal("Export Image", &modal_open_export_image, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove))
    {
        return;
    }

    const ImGuiPlatformIO& platform_io = ImGui::GetPlatformIO();
    ImGui::GetWindowDrawList()->AddCallback(platform_io.DrawCallback_SetSamplerNearest);
    ImGui::Image(sprite->get_renderer(editor::RenderType::Canvas).texture_id, ImVec2(128, 128));
    ImGui::GetWindowDrawList()->AddCallback(platform_io.DrawCallback_SetSamplerLinear);
    ImGui::Text("Size (%d, %d)", sprite->size.x, sprite->size.y);

    static int v = 0;
    
    ImGui::Text("Format");
    ImGui::RadioButton("PNG", &v, 0); ImGui::SameLine();
    ImGui::RadioButton("JPG", &v, 1); ImGui::SameLine();
    ImGui::RadioButton("BMP", &v, 2);

    ImGui::Text("Filename");
    ImGui::SetNextItemWidth(300.0f);
    ImGui::InputText("##InputFilename", filename, 64);

    ImGui::Text("Filepath");
    ImGui::SetNextItemWidth(300.0f);
    if (ImGui::InputText("##InputFilepath", folder, 512))
    {
        invalid_folder = !std::filesystem::is_directory(folder);
    }

    ImGui::SameLine();
    if (ImGui::Button(ICON_FA_ELLIPSIS))
    {
        dl::DialogFolderSelectContext ctx
        {
            .userdata = folder,
            .success = [](const std::string& filepath, const std::string&, void* userdata)
            {
                auto strdata = static_cast<char*>(userdata);
                std::snprintf(strdata, 512, "%s", filepath.c_str());
            },
            .location = folder
        };

        dl::folder_open(ctx);
    }

    if (invalid_folder)
    {
        ImGui::TextColored(ImVec4(0.9f, 0.7f, 0.7f, 1.0f), "Invalid directory");
    }

    ImGui::Separator();
    if (ImGui::Button("Export", ImVec2(128.0f, 0.0f)))
    {
        char path[336];
        char filename_with_ext[80];
        switch (v)
        {
            case 0: std::snprintf(filename_with_ext, 64, "%s.%s", filename, "png"); break;
            case 1: std::snprintf(filename_with_ext, 64, "%s.%s", filename, "jpg"); break;
            case 2: std::snprintf(filename_with_ext, 64, "%s.%s", filename, "bmp"); break;
        }

        std::snprintf(path, 320, "%s\\%s", folder, filename_with_ext);
    
        if (std::filesystem::is_directory(folder))
        {
            bool enabled_black_bg = (v == 1);
            Bitmap image = sprite->create_bitmap_from_layers(enabled_black_bg);

            switch (v)
            {
                case 0: stbi_write_png(path, image.size.x, image.size.y, BPP, image.get_data(), image.size.x * BPP); break;
                case 1: stbi_write_jpg(path, image.size.x, image.size.y, BPP, image.get_data(), image.size.y * BPP); break;
                case 2: stbi_write_bmp(path, image.size.x, image.size.y, BPP, image.get_data()); break;
            }

            spto::info("[Export Image] Success: {}", path);
            invalid_folder = false;
        }
        else
        {
            spto::warn("[Export Image] Invalid directory: {}", folder);
            invalid_folder = true;
        }
    }

    ImGui::SameLine();
    if (ImGui::Button("Cancel"))
    {
        modal_open_export_image = false;
    }

    ImGui::EndPopup();
}