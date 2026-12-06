#include "tool_base.hpp"

#include <algorithm>

#include "core/gfx.hpp"

namespace tool
{

    void Rectangle::mouse_pressed(SpriteContext& ctx, const KeyState& key, RGBA& color)
    {
        const auto sprite = ctx.sprite.lock();
        if (!sprite) { return; }

        mouse_start = ctx.mouse;

        area.x = mouse_start.x;
        area.y = mouse_start.y;
        max_size = sprite->size;
    }

    void Rectangle::mouse_released(SpriteContext& ctx, const KeyState& key, RGBA& color)
    {
        const auto sprite = ctx.sprite.lock();
        if (!sprite) { return; }

        // swap braided area
        if (area.x > area.z) { std::swap(area.x, area.z); }
        if (area.y > area.w) { std::swap(area.y, area.w); }

        const Vec4 rect = calc_area_with_brush(*ctx.current_brush);

        if (!rects_overlaps(rect, Vec4(Vec2(), sprite->size)))
        {
            return;
        }

        Bitmap* const image = &sprite->get_active_layer()->image;
        const Bitmap prev_image = image->crop(rect);

        gfx::merge_layer(sprite->get_active_layer(), sprite->get_scratch_layer(), PixelFilterOp::None);
        gfx::draw_fill(sprite->get_scratch_layer(), C_BLANK);

        const Bitmap next_image = image->crop(rect);
        sprite->history.commit(std::make_unique<editor::CommandSpriteDraw>(
            sprite.get(),
            sprite->get_active_layer()->id,
            Vec2(rect.x, rect.y),
            prev_image,
            next_image
        ));
    }

    void Rectangle::mouse_down(SpriteContext& ctx, const KeyState& key, RGBA& color)
    {
        const auto sprite = ctx.sprite.lock();
        if (!sprite) { return; }

        gfx::draw_fill(sprite->get_scratch_layer(), C_BLANK);

        const Vec2 d = ctx.mouse - mouse_start;

        Vec2 p_a = vec2_min(mouse_start, ctx.mouse);
        Vec2 p_b = vec2_max(mouse_start, ctx.mouse);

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

        p_b += Vec2(1, 1);

        gfx::draw_rectangle(sprite->get_scratch_layer(), &ctx.current_brush->image, p_a, p_b, color, key.ctrl);

        area.z = ctx.mouse.x;
        area.w = ctx.mouse.y;
    }

}