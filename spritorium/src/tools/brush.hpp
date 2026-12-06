#pragma once

#include <memory>
#include <vector>
#include <cstdint>

#include "core/gl.hpp"
#include "core/bitmap.hpp"
#include "core/pixel.hpp"

struct Brush
{
    Vec2 size;
    Vec2 offset;
    Bitmap image;
    gl::Texture texture;

    Brush(int width, int height)
        : image(Vec2(width, height))
        , texture(width, height)
        , size(width, height)
        , offset(width / 2, height / 2)
    {}

    uint32_t get_texture() const { return texture.id; }
};

inline std::unique_ptr<Brush> create_brush_square(int size, uint32_t color)
{
    std::unique_ptr<Brush> brush = std::make_unique<Brush>(size, size);

    Bitmap pixel(Vec2(1, 1), { 1 });

    pixel::make_rectangle(&brush->image, &pixel, Vec2(), Vec2(size, size), color, true);

    gl::texture_update(brush->texture, brush->image.pixels, 0, 0, size, size);

    return brush;
}

inline std::unique_ptr<Brush> create_brush_circle(int size, uint32_t color)
{
    if (size == 1)
    {
        return create_brush_square(size, color);
    }

    std::unique_ptr<Brush> brush = std::make_unique<Brush>(size, size);

    Bitmap pixel(Vec2(1, 1), { 1 });

    pixel::make_ellipse(&brush->image, &pixel, Vec2(), Vec2(size-1, size-1), color, true);

    gl::texture_update(brush->texture, brush->image.pixels, 0, 0, size, size);

    return brush;
}