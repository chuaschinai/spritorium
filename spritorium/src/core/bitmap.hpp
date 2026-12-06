#pragma once

#include <vector>
#include <string>
#include <cstdint>

#include "core/types.hpp"

inline constexpr int BPP { 4 };

struct Bitmap
{
    Bitmap() {};
    Bitmap(const Vec2& size, const std::vector<uint32_t>& pixels);
    Bitmap(const Vec2& size);
    Bitmap(const std::string& filepath);

    void load(const std::string& path);
    void save(const std::string& path);

    uint32_t get_color(const Vec2& pos) const
    {
        if (pos.x < 0 || pos.x >= size.x || pos.y < 0 || pos.y >= size.y) return 0;
        return pixels[pos.y * size.x + pos.x];
    }
    void set_pixel(const Vec2& pos, uint32_t color) { pixels[(pos.y * size.x + pos.x)] = color; }
    uint32_t* get_data() { return pixels.data(); }
    const int get_total_bytes() const { return size.x * size.y * sizeof(int); }
    const int get_area() { return size.get_area(); }
    Bitmap crop(Vec4 r) const;

    std::vector<uint32_t> pixels;
    Vec2 size;
};