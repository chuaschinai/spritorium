#pragma once

#include "core/types.hpp"

namespace editor
{
    struct DirtyRect
    {
        DirtyRect()
        {
            area.x = max_size.x;
            area.y = max_size.y;
        }
        
        DirtyRect(const Vec2& max_size) : max_size(max_size), is_dirty(false)
        {
            area.x = max_size.x;
            area.y = max_size.y;
        };

        void add_point(Vec2 pos)
        {
            if (pos.x > max_size.x) { pos.x = max_size.x; }
            if (pos.y > max_size.y) { pos.y = max_size.y; }

            area.x = std::min(area.x, pos.x);
            area.y = std::min(area.y, pos.y);
            area.z = std::max(area.z, pos.x + 1);
            area.w = std::max(area.w, pos.y + 1);

            is_dirty = true;
        }

        void add_area(const Vec4& area)
        {
            add_point(Vec2(area.x, area.y));
            add_point(Vec2(area.z, area.w));
        }

        void add_full()
        {
            area.x = area.y = 0;
            area.z = max_size.x; area.w = max_size.y;
            is_dirty = true;
        }

        void clear()
        {
            area.x = max_size.x; area.y = max_size.y;
            area.z = area.w = 0;
            is_dirty = false;
        }

        Vec4 area;
        Vec2 max_size;
        bool is_dirty;
    };

}