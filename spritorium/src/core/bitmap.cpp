#include "bitmap.hpp"

#include <iostream>

#include <stb_image.h>
#include <stb_image_write.h>

#include "core/utils.hpp"

Bitmap::Bitmap(const Vec2& size, const std::vector<uint32_t>& pixels)
    : size(size)
    , pixels(std::move(pixels))
{}

Bitmap::Bitmap(const Vec2& size)
    : Bitmap(size, std::vector<uint32_t>(size.get_area(), 0))
{}

Bitmap::Bitmap(const std::string& filepath)
{
    Vec2 new_size;
    void* data = stbi_load(filepath.c_str(), &new_size.x, &new_size.y, nullptr, 4);
    if (!data) {
        std::cerr << "(Bitmap)[stbi_load] failed load image: " << stbi_failure_reason() << "\n";
        return;
    }

    size = new_size;

    int index = new_size.x * new_size.y;
    uint32_t* ptr = static_cast<uint32_t*>(data);
    pixels.assign(ptr, ptr + index);
    
    stbi_image_free(data);
}

void Bitmap::load(const std::string& path)
{

}

void Bitmap::save(const std::string& path)
{
    std::string extension = util::get_extension_from_path(path);

    // if (extension == ".bmp")
    // {
    //     stbi_write_bmp(filepath.c_str(), size.x, size.y, 4, get_data());
    // }
    // else if (extension == ".jpg" || extension == ".jpeg")
    // {
    //     stbi_write_jpg(filepath.c_str(), size.x, size.y, 4, get_data(), 100);
    // }
    // else if (extension == ".png")
    // {
    //     stbi_write_png(filepath.c_str(), size.x, size.y, 4, get_data(), size.x * 4);
    // }

    // if (const char* failure = stbi_failure_reason())
    // {
    //     spdlog::error("[Bitmap] (::save) failed save image: {}", failure);
    //     return;
    // }

    // spdlog::info("[Bitmap] (::save) saved with success: {}", filepath);
}

Bitmap Bitmap::crop(Vec4 r) const
{
    if (r.x < 0) r.x = 0;
    if (r.y < 0) r.y = 0;
    if (r.z > size.x) r.z = size.x;
    if (r.w > size.y) r.w = size.y;

    int w = r.get_width();
    int h = r.get_height();

    Bitmap part(Vec2(w, h));

    for (int y = 0; y < h; ++y)
    {
        for (int x = 0; x < w; ++x)
        {
            int index = (y * w + x);
            part.pixels[index] = pixels[(r.y + y) * size.x + (r.x + x)];
        }
    }
    
    return part;
}