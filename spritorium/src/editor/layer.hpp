#pragma once

#include <cstdint>
#include <vector>
#include <string>

#include <glad/glad.h>

#include "core/gl.hpp"
#include "core/types.hpp"
#include "core/bitmap.hpp"
#include "dirty_rect.hpp"

namespace editor
{

    struct LayerContext
    {
        std::string name;
        Vec2 size;
        Bitmap image;
        gl::Texture texture;
        DirtyRect dirty;
        int id;
        bool is_hidden;

        LayerContext(const std::string& name, const Vec2& size);
        ~LayerContext();

        uint32_t get_texture() const { return texture.id; }
        uint32_t* get_pixels() { return image.pixels.data(); }
        RGBA get_pixel(int x, int y) const;
        void set_pixel(int x, int y, RGBA color);
        void update_texture();
    };

}