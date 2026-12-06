#pragma once

#include "types.hpp"

/* Bresenham algorithms
 * Reference: http://members.chello.at/easyfilter/bresenham.html
 */

struct Bitmap;

enum class PixelFilterOp {
    None,
    Passthrough,
    WhiteErase
};

namespace pixel
{

void make_pixel(Bitmap* target, const Vec2& pos, RGBA color);

void make_pixel_brush(Bitmap* target, const Vec2& pos, Bitmap* brush, RGBA color);

void make_line(Bitmap* target, Bitmap* brush, Vec2 p_a, const Vec2& p_b, RGBA color = C_WHITE);

void make_rectangle(Bitmap* target, Bitmap* brush, const Vec2& p_a, const Vec2& p_b, RGBA color = C_WHITE, bool filled = true);

void make_ellipse(Bitmap* target, Bitmap* brush, Vec2 p_a, Vec2 p_b, RGBA color, bool filled);

void make_fill(Bitmap* target, RGBA color);

void make_merge(Bitmap* target, Bitmap* source, PixelFilterOp filter_op);

void make_replace(Bitmap* target, const Vec2& pos, Bitmap* source, PixelFilterOp filter_op);

void pixel_filter(uint32_t* dst, uint32_t src, PixelFilterOp filter_op);

}