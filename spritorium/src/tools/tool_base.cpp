#include "tool_base.hpp"

Vec4 ToolBase::calc_area_with_brush(const Brush& brush)
{
    if (brush.size == Vec2(1, 1))
    {
        if (area.x < 0) { area.x = 0; }
        if (area.y < 0) { area.y = 0; }
        return Vec4(area.x, area.y, area.z + 1, area.w + 1);
    }

    const Vec2 m(brush.size.x % 2, brush.size.y % 2);

    area.x = std::max(std::min(area.x, area.x - brush.offset.x), 0);
    area.y = std::max(std::min(area.y, area.y - brush.offset.y), 0);
    area.z = std::min(std::max(area.z, area.z + brush.offset.x + m.x), max_size.x);
    area.w = std::min(std::max(area.w, area.w + brush.offset.y + m.y), max_size.y);

    return area;
}

void ToolBase::start_point(const Vec2& size)
{
    area.x = size.x; area.y = size.y;
    area.z = area.w = 0;
    max_size = size;
}

void ToolBase::add_point(const Vec2& pos, const Brush& brush)
{
    area.x = std::min(area.x, pos.x);
    area.y = std::min(area.y, pos.y);
    area.z = std::max(area.z, pos.x);
    area.w = std::max(area.w, pos.y);

    if (area.x < 0) area.x = 0;
    if (area.y < 0) area.y = 0;
    if (area.z > max_size.x) area.z = max_size.x;
    if (area.w > max_size.y) area.w = max_size.y;
}