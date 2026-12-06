#include "pixel.hpp"

#include <cmath>
#include <cassert>

#include "composite.hpp"
#include "core/bitmap.hpp"
#include "core/composite.hpp"

static bool point_in_rectangle(int px, int py, int width, int height) {
    return (px >= 0 && px < width && py >= 0 && py < height);
}

void pixel::make_pixel(Bitmap* target, const Vec2& pos, RGBA color)
{
    if (!point_in_rectangle(pos.x, pos.y, target->size.x, target->size.y))
        return;

    uint32_t* const pixels = target->get_data();

    int index = (pos.y * target->size.x + pos.x);

    assert(index < (target->size.x * target->size.y) && "Index pixel out of bound");

    pixel_filter(&pixels[index], color, PixelFilterOp::Passthrough);
}

void pixel::make_pixel_brush(Bitmap* target, const Vec2& pos, Bitmap* brush, RGBA color)
{
    uint32_t* const pixels = target->get_data();

    for (int by = 0; by < brush->size.y; ++by)
    {
        for (int bx = 0; bx < brush->size.x; ++bx)
        {
            const Vec2 b_pos(bx, by);
            if (brush->get_color(b_pos) == C_BLANK)
                continue;

            const Vec2 n_pos = pos + b_pos;
            if (!point_in_rectangle(n_pos.x, n_pos.y, target->size.x, target->size.y))
                continue;

            const int index = (n_pos.y * target->size.x + n_pos.x);

            pixel_filter(&pixels[index], color, PixelFilterOp::Passthrough);
        }
    }
}

void pixel::make_line(Bitmap* target, Bitmap* brush, Vec2 p_a, const Vec2& p_b, RGBA color)
{
    int dx = std::abs(p_b.x - p_a.x);
    int sx = p_a.x < p_b.x ? 1 : -1;
    int dy = -std::abs(p_b.y - p_a.y);
    int sy = p_a.y < p_b.y ? 1 : -1;
    int err = dx + dy;
    int e2;

    const Vec2 offset = brush->size / 2;

    uint32_t* const pixels = target->pixels.data();
    while (1)
    {
        make_pixel_brush(target, p_a - offset, brush, color);

        if (p_a.x == p_b.x && p_a.y == p_b.y) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; p_a.x += sx; }
        if (e2 <= dx) { err += dx; p_a.y += sy; }
    }
}

static void make_rectangle_lined(Bitmap* target, Bitmap* brush, const Vec2& p_a, const Vec2& p_b, RGBA color)
{
    const Vec2 r_up(p_b.x, p_a.y);
    const Vec2 l_down(p_a.x, p_b.y);
    pixel::make_line(target, brush, p_a, r_up, color);
    pixel::make_line(target, brush, r_up, p_b, color);
    pixel::make_line(target, brush, l_down, p_b, color);
    pixel::make_line(target, brush, p_a, l_down, color);
}

static void make_rectangle_filled(Bitmap* target, const Vec2& p_a, const Vec2& p_b, RGBA color)
{
    int w = p_b.x - p_a.x;
    int h = p_b.y - p_a.y;

    uint32_t* pixels = target->pixels.data();
    for (int y = 0; y < h; ++y)
    {
        int py = p_a.y + y;
        if (py < 0 || py > target->size.y - 1)
            continue;

        for (int x = 0; x < w; ++x)
        {
            int px = p_a.x + x;
            if (px < 0 || px > target->size.x - 1)
                continue;

            int index = (py * target->size.x + px);
            pixel::pixel_filter(&pixels[index], color, PixelFilterOp::Passthrough);
        }
    }
}

void pixel::make_rectangle(Bitmap* target, Bitmap* brush, const Vec2& p_a, const Vec2& p_b, RGBA color, bool filled)
{
    const Vec2 n_a = vec2_min(p_a, p_b);
    Vec2 n_b = vec2_max(p_a, p_b);

    if (filled)
    {
        make_rectangle_filled(target, n_a, n_b, color);
    }

    n_b -= 1;
    make_rectangle_lined(target, brush, n_a, n_b, color);
}

void pixel::make_ellipse(Bitmap* target, Bitmap* brush, Vec2 p_a, Vec2 p_b, RGBA color, bool filled)
{   
    int a = abs(p_b.x-p_a.x), b = abs(p_b.y-p_a.y), b1 = b&1;
    long dx = 4*(1-a)*b*b, dy = 4*(b1+1)*a*a;
    long err = dx+dy+b1*a*a, e2;

    if (p_a.x > p_b.x) { p_a.x = p_b.x; p_b.x += a; }
    if (p_a.y > p_b.y) p_a.y = p_b.y; 
    p_a.y += (b+1)/2; p_b.y = p_a.y-b1;   
    a *= 8*a; b1 = 8*b*b;

    auto plot_span = [&](int xa, int xb, int y)
    {
        if (filled)
        {
            for (int x = xa; x <= xb; x++)
                make_pixel_brush(target, Vec2(x, y), brush, color);
        } 
        else {
            make_pixel_brush(target, Vec2(xa, y), brush, color); // left quadrant
            make_pixel_brush(target, Vec2(xb, y), brush, color); // right quadrant
        }
    };

    do {
        plot_span(p_a.x, p_b.x, p_a.y); // bottom quadrant
        plot_span(p_a.x, p_b.x, p_b.y); // top quadrant
        e2 = 2*err;
        if (e2 <= dy) { p_a.y++; p_b.y--; err += dy += a; }
        if (e2 >= dx || 2*err > dy) { p_a.x++; p_b.x--; err += dx += b1; }
    } while (p_a.x <= p_b.x);

    while (p_a.y - p_b.y < b)
    {
        plot_span(p_a.x-1, p_b.x+1, p_a.y);
        plot_span(p_a.x-1, p_b.x+1, p_b.y);
        p_a.y++; p_b.y--;
    }
}

void pixel::make_fill(Bitmap* target, RGBA color)
{
    uint32_t* const pixels = target->get_data();

    for (int i = 0; i < target->get_area(); ++i)
        pixels[i] = color;
}

void pixel::make_merge(Bitmap* target, Bitmap* source, PixelFilterOp filter_op)
{
    /// TODO: impl area
    /// FIX: if source has different size from target
    for (int y = 0; y < target->size.y; ++y)
    {
        for (int x = 0; x < target->size.x; ++x)
        {
            const Vec2 pos(x, y);

            uint32_t source_color = source->get_color(pos);
            if (source_color == C_BLANK) { continue; }
        
            uint32_t target_color = target->get_color(pos);
            uint32_t composed = make_compose(target_color, source_color, ComposeOp::SrcOver);
            pixel_filter(&source_color, composed, filter_op);
            make_pixel(target, pos, source_color);
        }
    }
}

void pixel::make_replace(Bitmap* target, const Vec2& pos, Bitmap* source, PixelFilterOp filter_op)
{
    for (int y = 0; y < source->size.y; ++y)
    {
        for (int x = 0; x < source->size.x; ++x)
        {
            const Vec2 ps_pos(x, y);
            const Vec2 pt_pos = pos + ps_pos;
            make_pixel(target, pt_pos, source->get_color(ps_pos));
        }
    }
}

void pixel::pixel_filter(uint32_t* dst, uint32_t src, PixelFilterOp filter_op) {
    switch (filter_op) {
        case PixelFilterOp::None:
        case PixelFilterOp::Passthrough: *dst = src; break;
        case PixelFilterOp::WhiteErase: *dst = C_BLANK; break;
    }
}