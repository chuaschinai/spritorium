#include "app_state.hpp"

#include <format>

#include <SDL3/SDL_dialog.h>

#include "editor/view.hpp"
#include "app/logger.hpp"

namespace app
{

    gl::Shader& AppState::find_shader(const std::string& name)
    {
        const auto it = g_ctx.shaders.find(name);
        if (it != g_ctx.shaders.end())
        {
            return *it->second.get();
        }
        
        spto::warn("[Shader] {} not found!", name);

        return *g_ctx.shaders.find("blit")->second;
    };

    void AppState::load_shader_from_data(const std::string& shader_name, std::string_view fragment, std::string_view vertex)
    {
        g_ctx.shaders.emplace(
            shader_name,
            std::make_unique<gl::Shader>(vertex, fragment)
        );
    }

    editor::ViewContext* AppState::get_view_by_id(int id)
    {
        const auto it = std::ranges::find(views, id, &editor::ViewContext::id);
        return (it != views.end() ? it->get() : nullptr);
    }

    editor::ViewContext* AppState::get_current_view()
    {
        if (g_ctx.views.empty() || g_ctx.selected_view == -1)
        {
            return nullptr;
        }

        return g_ctx.views[g_ctx.selected_view].get();
    }

    editor::RefSprite AppState::get_current_sprite()
    {
        if (g_ctx.sprites.empty() || g_ctx.selected_view == -1)
        {
            return nullptr;
        }

        return g_ctx.sprites[g_ctx.selected_view];
    }

    void AppState::select_view(int id)
    {
        const auto it_id = std::ranges::find(g_ctx.views, id, &editor::ViewContext::id);
        const auto it_pos = std::distance(g_ctx.views.begin(), it_id);
        g_ctx.selected_view = it_pos;
    }

    static std::string create_numbered_name(const std::string& name, const std::vector<editor::RefSprite>& sprites) {
        std::string new_name = name;

        int count = 0;
        for (const auto& sprite : sprites)
        {
            if (sprite->name == new_name)
                new_name = std::format("{} ({})", name, ++count);
        }

        return new_name;
    }

    editor::RefSprite AppState::create_sprite(const std::string& name, int width, int height) {
        const std::string new_name = create_numbered_name(name, g_ctx.sprites);
        
        auto sprite = std::make_shared<editor::Sprite>(new_name, width, height);
        g_ctx.sprites.push_back(sprite);
        g_ctx.views.emplace_back(std::make_unique<editor::ViewContext>(sprite));

        g_ctx.selected_view = g_ctx.views.size() - 1;

        return sprite;
    }

    /// TODO: implement all bitmaps
    editor::RefSprite AppState::create_sprite_from_bitmaps(const std::string& name, const std::vector<Bitmap>& bitmaps) {
        const Bitmap* b = &bitmaps[0];

        const auto sprite = create_sprite(name, b->size.x, b->size.y);
        const auto layer = sprite->create_layer_from_bitmap(name, *b);

        return sprite;
    }

    editor::RefSprite AppState::create_sprite_from_document_record(const io::DocumentRecord& r, const std::string& filepath)
    {
        const auto dc = create_sprite(r.Name, r.Size.x, r.Size.y);
        dc->filepath = filepath;

        for (const auto& l : r.Layers)
        {
            dc->create_layer_from_bitmap(l.Name, Bitmap(r.Size, l.Pixels), l.IsHidden);
        }

        return dc;
    }

};
