#include "tool_base.hpp"

#include "core/gfx.hpp"

namespace tool
{

    void Ellipse::mouse_down(SpriteContext& ctx, const KeyState& key, RGBA& color)
    {
        const auto sprite = ctx.sprite.lock();
        if (!sprite) { return; }

        gfx::draw_fill(sprite->get_scratch_layer(), C_BLANK);

        const Vec2 d = ctx.mouse - mouse_start;
        
        const Vec2 offset = ctx.current_brush->size / 2;

        Vec2 p_a = vec2_min(mouse_start, ctx.mouse) - offset;
        Vec2 p_b = vec2_max(mouse_start, ctx.mouse) - offset;

        if (key.shift)
        {
            const int dx_abs = std::abs(d.x);
            const int dy_abs = std::abs(d.y);

            if (dx_abs < dy_abs)
            {
                if (d.y > 0)
                    p_b.y = p_a.y + dx_abs;
                else
                    p_a.y = p_b.y - dx_abs;
            }
            else {
                if (d.x > 0)
                    p_b.x = p_a.x + dy_abs;
                else
                    p_a.x = p_b.x - dy_abs;
            }
        }

        gfx::draw_ellipse(sprite->get_scratch_layer(), &ctx.current_brush->image, p_a, p_b, color, key.ctrl);

        area.z = ctx.mouse.x;
        area.w = ctx.mouse.y;
    }

}