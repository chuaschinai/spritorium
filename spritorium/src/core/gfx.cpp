#include "gfx.hpp"

#include "editor/layer.hpp" // IWYU pragma: keep
#include "app/logger.hpp"

static void init_frame_buffer(GLuint* id, GLuint* texture, int width, int height)
{
    GLuint fb_id, tex_id;
    glGenFramebuffers(1, &fb_id);
    glBindFramebuffer(GL_FRAMEBUFFER, fb_id);
    *id = fb_id;

    glGenTextures(1, &tex_id);
    glBindTexture(GL_TEXTURE_2D, tex_id);

    std::vector<uint8_t> zero(width * height * 4, 0);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, zero.data());

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex_id, 0);
    *texture = tex_id;

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        throw std::runtime_error(std::string("glCheckFramebufferStatus failed!"));
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

namespace gfx
{
    FrameBuffer::FrameBuffer()
        : width(1)
        , height(1)
    {
        init_frame_buffer(&id, &texture_id, 1, 1);
    }

    FrameBuffer::FrameBuffer(int width, int height)
        : width(width)
        , height(height)
    {
        init_frame_buffer(&id, &texture_id, width, height);
    }

    FrameBuffer::~FrameBuffer()
    {
        glDeleteTextures(1, &texture_id);
        glDeleteFramebuffers(1, &id);
    }

    void FrameBuffer::resize(const Vec2& size)
    {
        if (width == size.x && height == size.y)
        {
            return;
        }

        if (size.x < 1 || size.y < 1)
        {
            spto::warn("FrameBuffer try resize to negative value!");
            width = 1;
            height = 1;
        }
        else
        {
            width = size.x;
            height = size.y;
        }

        glBindTexture(GL_TEXTURE_2D, texture_id);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    static Vec4 calc_dirty_area(Bitmap* brush, const Vec2& p_a, const Vec2& p_b)
    {
        const Vec2 offset = brush->size / 2;

        return {
            std::min(p_a.x, p_b.x) - offset.x,
            std::min(p_a.y, p_b.y) - offset.y,
            std::max(p_a.x, p_b.x) + offset.x,
            std::max(p_a.y, p_b.y) + offset.y
        };
    }

    void draw_line(editor::RefLayer layer, Bitmap* brush, const Vec2& p_a, const Vec2& p_b, RGBA color)
    {
        pixel::make_line(&layer->image, brush, p_a, p_b, color);

        const Vec4 area = calc_dirty_area(brush, p_a, p_b);

        layer->dirty.add_area(area);
    }

    void draw_rectangle(editor::RefLayer layer, Bitmap* brush, const Vec2& p_a, const Vec2& p_b, RGBA color, bool filled)
    {
        pixel::make_rectangle(&layer->image, brush, p_a, p_b, color, false);
        
        if (filled)
        {
            const Vec2 offset = brush->size / 2;
            pixel::make_rectangle(&layer->image, brush, p_a + offset, p_b - offset, color, true);
        }

        const Vec4 area = calc_dirty_area(brush, p_a, p_b);

        layer->dirty.add_area(area);
    }

    void draw_ellipse(editor::RefLayer layer, Bitmap* brush, const Vec2& p_a, const Vec2& p_b, RGBA color, bool filled)
    {
        pixel::make_ellipse(&layer->image, brush, p_a, p_b, color, filled);

        const Vec4 area = calc_dirty_area(brush, p_a, p_b);

        layer->dirty.add_area(area);
    }

    void draw_flood_fill(editor::RefLayer layer, const Vec2& pos, RGBA color, int tolerance)
    {
        uint32_t oc = layer->get_pixel(pos.x, pos.y);
        if (oc == color){ return; }

        Vec2 op = pos;
        
        std::queue<Vec2> q;
        q.push(pos);

        const Vec4 area(0, 0, layer->size.x - 1, layer->size.y - 1);

        while (!q.empty())
        {
            const Vec2 p = q.front();
            q.pop();
            op = p;
            uint32_t pixel = layer->get_pixel(p.x, p.y);
            if (point_inside_rect(op, area) && pixel == oc)
            {
                layer->set_pixel(p.x, p.y, color);
                
                q.push({ p.x - 1, p.y });
                q.push({ p.x + 1, p.y });
                q.push({ p.x, p.y - 1 });
                q.push({ p.x, p.y + 1 });
            }
        }
    }

    void draw_fill(editor::RefLayer layer, RGBA color)
    {
        pixel::make_fill(&layer->image, color);
        layer->dirty.add_full();
    }

    void merge_layer(editor::RefLayer layer_target, editor::RefLayer layer_source, PixelFilterOp filter_op)
    {
        pixel::make_merge(&layer_target->image, &layer_source->image, filter_op);
        layer_target->dirty.add_full();
    }

}