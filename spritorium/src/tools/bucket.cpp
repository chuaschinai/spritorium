#include "tool_base.hpp"

namespace tool
{

    void Bucket::mouse_pressed(SpriteContext& ctx, const KeyState& key, RGBA& color)
    {
        const auto sprite = ctx.sprite.lock();

        if (!sprite || !ctx.hover) { return; }

        editor::RefLayer layer = sprite->get_active_layer();

        Bitmap copy = layer->image;
        
        /// TODO: DrawFlooFill returns the modified area directly
        gfx::draw_flood_fill(layer, ctx.mouse, color, 0);

        sprite->history.commit(std::make_unique<editor::CommandSpriteDraw>(
            sprite.get(),
            layer->id,
            Vec2(layer->dirty.area.x, layer->dirty.area.y),
            copy.crop(layer->dirty.area),
            layer->image.crop(layer->dirty.area)
        ));
    }

}