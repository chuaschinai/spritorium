#pragma once

#include <string>
#include <memory>
#include <vector>

#include "core/gfx.hpp"
#include "core/types.hpp"
#include "history.hpp"

namespace editor
{

    struct ViewContext;
    struct Sprite;

    using RefSprite = std::shared_ptr<Sprite>;

    enum class RenderType { Canvas, Scratch, Aux0, Aux1 };

    constexpr int MAX_RENDERERS { 5 };

    struct Sprite
    {
        Vec2 size;
        HistorySystem history;
        std::vector<RefLayer> layers;
        std::string name;
        std::string filepath;
        int active_layer_index;
        bool is_unsaved_document;

        Sprite(const std::string name, int width, int height);
        ~Sprite();

        RefLayer create_layer(int pos = 0);
        RefLayer create_layer_from_bitmap(const std::string& name_in, const Bitmap& image, bool is_hidden = false);
        void delete_layer(int index);
        void select_layer(int index);
        RefLayer get_layer(int index) const { return (index >= 0 && index < layers.size()) ? layers[index] : nullptr; }
        RefLayer get_active_layer() const { return get_layer(active_layer_index); }
        RefLayer get_layer_by_id(int id) const;

        Bitmap create_bitmap_from_layers(bool color_black_bg = false);
        // Bitmap* FlattenLayers();
        RefLayer get_scratch_layer() const { return scratch_layer; }
        gfx::FrameBuffer& get_renderer(RenderType type) const { return *renderers[static_cast<int>(type)].get(); }
        void render_process();

    private:
        std::unique_ptr<gfx::FrameBuffer> renderers[MAX_RENDERERS];
        RefLayer scratch_layer;
    };

}