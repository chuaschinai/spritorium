#include "tool_base.hpp"

namespace tool
{

    void Pipette::mouse_down(SpriteContext& ctx, const KeyState& key, RGBA& color)
    {
        const auto sprite = ctx.sprite.lock();

        if (!sprite || !ctx.hover) { return; }
        
        const size_t size = sprite->layers.size();

        for (int i = size - 1; i >= 0; --i)
        {
            const auto& layer = sprite->get_layer(i);
            const RGBA new_color = layer->get_pixel(ctx.mouse.x, ctx.mouse.y);

            if (new_color.a == 0)
            {
                if (i == 0) { color = C_BLANK; }
                continue;
            }

            color = new_color;
            break;
        }
    }

}