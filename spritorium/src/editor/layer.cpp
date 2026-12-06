#include "layer.hpp"

#include <string>

#include "core/utils.hpp"
#include "app/logger.hpp"

namespace editor
{

    LayerContext::LayerContext(const std::string& name, const Vec2& size) 
        : id(spto::get_id())
        , name(name)
        , size(size)
        , image(size)
        , texture(size.x, size.y)
        , dirty(size)
        , is_hidden(false)
    {}

    LayerContext::~LayerContext()
    {
        spto::info("[Layer] {} destroyed", name);
    }

    RGBA LayerContext::get_pixel(int x, int y) const
    {
        if (x < 0 || x >= size.x || y < 0 || y >= size.y) return C_BLANK;
        return image.pixels[y * size.x + x];
    }

    void LayerContext::set_pixel(int x, int y, RGBA color)
    {
        image.pixels[(y * size.x + x)] = color;

        dirty.add_point(Vec2(x, y));
    }

    void LayerContext::update_texture()
    {
        if (!dirty.is_dirty) { return; }

        int x1 = std::min(dirty.area.x, dirty.area.z);
        int y1 = std::min(dirty.area.y, dirty.area.w);
        int x2 = std::max(dirty.area.x, dirty.area.z);
        int y2 = std::max(dirty.area.y, dirty.area.w);

        int w = x2 - x1;
        int h = y2 - y1;

        if (x1 < 0)
        {
            w += x1;
            x1 = 0;
        }

        if (y1 < 0)
        {
            h += y1;
            y1 = 0;
        }

        if (x1 + w > texture.width)
            w = texture.width - x1;

        if (y1 + h > texture.height)
            h = texture.height - y1;

        x1 = std::clamp(x1, 0, texture.width);
        y1 = std::clamp(y1, 0, texture.height);
        w  = std::clamp(w, 0, texture.width  - x1);
        h  = std::clamp(h, 0, texture.height - y1);

        if (w <= 0 || h <= 0)
        {
            dirty.clear();
            return;
        }

        gl::texture_update(texture, image.pixels, x1, y1, w, h);

        dirty.clear();
    };

}