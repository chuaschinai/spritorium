#pragma once

#include <glad/glad.h>

#include "core/bitmap.hpp"
#include "core/types.hpp"
#include "core/pixel.hpp"

struct Bitmap;

namespace gfx
{

    struct FrameBuffer
    {
        FrameBuffer();
        FrameBuffer(int width, int height);
        ~FrameBuffer();

        void resize(const Vec2& size);

        GLuint id;
        GLuint texture_id;
        int width;
        int height;
    };

    void draw_line(editor::RefLayer layer, Bitmap* brush, const Vec2& p_a, const Vec2& p_b, RGBA color);

    void draw_rectangle(editor::RefLayer layer, Bitmap* brush, const Vec2& p_a, const Vec2& p_b, RGBA color, bool filled = false);

    void draw_ellipse(editor::RefLayer layer, Bitmap* brush, const Vec2& p_a, const Vec2& p_b, RGBA color, bool filled = false);

    void draw_flood_fill(editor::RefLayer layer, const Vec2& pos, RGBA color, int tolerance = 0);

    void draw_fill(editor::RefLayer layer, RGBA color);

    void merge_layer(editor::RefLayer layer_target, editor::RefLayer layer_source, PixelFilterOp filter_op);

}