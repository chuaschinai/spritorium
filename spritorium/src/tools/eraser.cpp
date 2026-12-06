#include "tool_base.hpp"

#include "core/gfx.hpp"

namespace tool
{

    void Eraser::mouse_released(SpriteContext& ctx, const KeyState& key, RGBA& color)
    {
        const auto sprite = ctx.sprite.lock();
        if (!sprite) { return; }

        // swap braided area
        if (area.x > area.z) { std::swap(area.x, area.z); }
        if (area.y > area.w) { std::swap(area.y, area.w); }

        if (!rects_overlaps(area, Vec4(Vec2(), sprite->size)))
        {
            return;
        }

        const Vec4 rect = calc_area_with_brush(*ctx.current_brush);

        Bitmap* const image = &sprite->get_active_layer()->image;
        Bitmap prev_image = image->crop(rect);

        gfx::merge_layer(sprite->get_active_layer(), sprite->get_scratch_layer(), PixelFilterOp::WhiteErase);
        gfx::draw_fill(sprite->get_scratch_layer(), C_BLANK);

        Bitmap next_image = image->crop(rect);
        sprite->history.commit(std::make_unique<editor::CommandSpriteDraw>(
            sprite.get(),
            sprite->get_active_layer()->id,
            Vec2(rect.x, rect.y),
            prev_image,
            next_image
        ));
    }

    void Eraser::mouse_down(SpriteContext& ctx, const KeyState& key, RGBA& color)
    {
        const auto sprite = ctx.sprite.lock();
        if (!sprite) { return; }

        if (key.shift)
        {
            gfx::draw_fill(sprite->get_scratch_layer(), C_BLANK);
        }

        gfx::draw_line(sprite->get_scratch_layer(), &ctx.current_brush->image, mouse_start, ctx.mouse, C_WHITE);

        if (!key.shift)
        {
            mouse_start = ctx.mouse;
        }
        
        add_point(ctx.mouse, *ctx.current_brush);
    }

}