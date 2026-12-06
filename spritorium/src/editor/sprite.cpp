#include "sprite.hpp"

#include "core/shader.hpp"
#include "app/app_state.hpp"
#include "app/logger.hpp"
#include "layer.hpp"

namespace editor
{

    Sprite::Sprite(const std::string name, int width, int height)
        : name(name)
        , filepath("")
        , active_layer_index(0)
        , size(width, height)
        , is_unsaved_document(false)
        , scratch_layer(std::make_shared<LayerContext>("ScratchLayer", size))
    {
        for (int i = 0; i < MAX_RENDERERS; ++i)
        {
            renderers[i] = std::make_unique<gfx::FrameBuffer>(width, height);
        }
    };

    Sprite::~Sprite()
    {
        spto::info("[Sprite] {} destroyed", name);
    }

    RefLayer Sprite::create_layer(int pos)
    {
        static int layer_count = 0;
        
        std::string layer_name = "Layer " + std::to_string(layer_count++);

        auto new_layer = std::make_shared<LayerContext>(layer_name, size);
        
        std::vector<RefLayer> prev_list = layers;

        auto it = layers.begin();
        layers.insert(it + pos, new_layer);

        // disable commit for the first layer
        if (layers.size() > 1)
        {
            history.commit(std::make_unique<CommandLayerStateList>(this, prev_list, layers));
        }
        
        return new_layer;
    }

    RefLayer Sprite::create_layer_from_bitmap(const std::string& name_in, const Bitmap& image, bool is_hidden)
    {
        const auto layer = std::make_shared<LayerContext>(name_in, image.size);

        layer->image = image;
        layer->dirty.add_full();
        layer->is_hidden = is_hidden;

        layers.push_back(layer);

        return layer;
    }

    void Sprite::delete_layer(int index)
    {
        const int size = layers.size();
        if (size == 1)
        {
            return;
        }

        index = std::clamp(index, 0, size - 1);

        std::vector<RefLayer> prev_list = layers;

        auto it = layers.begin();
        layers.erase(it + index);

        active_layer_index = std::clamp(active_layer_index, 0, static_cast<int>(layers.size()) - 1);

        history.commit(std::make_unique<CommandLayerStateList>(this, prev_list, layers));
    }

    void Sprite::select_layer(int index)
    {
        history.commit(std::make_unique<CommandLayerSelection>(this, active_layer_index, index));
        
        active_layer_index = index;
    }

    RefLayer Sprite::get_layer_by_id(int id) const
    {
        const auto it = std::ranges::find_if(layers,
        [id](const auto& el)
        {
            return el->id == id;
        });

        if (it == layers.end())
        {
            return nullptr;
        }

        return *it;
    }

    // / Merge all layers in a Bitmap
    Bitmap Sprite::create_bitmap_from_layers(bool color_black_bg)
    {
        Bitmap image(size);
        
        if (color_black_bg)
        {
            pixel::make_fill(&image, C_BLACK);
        }

        for (const auto& layer : layers)
        {
            pixel::make_merge(&image, &layer->image, PixelFilterOp::None);
        }

        return image;
    }

    void Sprite::render_process()
    {
        scratch_layer->update_texture();

        const gl::Shader& blit = g_ctx.find_shader("blit");
        const gl::Shader& composite = g_ctx.find_shader("composite");
        const gl::Shader& subwhite = g_ctx.find_shader("subwhite");

        gfx::FrameBuffer* double_buffer[2]
        {
            renderers[static_cast<int>(RenderType::Aux0)].get(),
            renderers[static_cast<int>(RenderType::Aux1)].get()
        };

        const auto& scratch_renderer = get_renderer(RenderType::Scratch);
        const auto& canvas_renderer = get_renderer(RenderType::Canvas);

        bool has_visible_layer = false;
        int first_visible_layer = -1;
        
        for (int n = 0; n < layers.size(); ++n)
        {
            const auto& layer = layers[n];
            
            if (layer->is_hidden)
            {
                continue;
            }

            layer->update_texture();

            if (!has_visible_layer)
            {
                has_visible_layer = true;
                first_visible_layer = n;
            }
            
            uint32_t curr_tex = layer->get_texture();

            bool working_layer = (n == active_layer_index);
            if (working_layer)
            {
                gl::frame_buffer_bind(scratch_renderer.id);
                {
                    glViewport(0, 0, size.x, size.y);

                    if (g_ctx.tools->active_tool == ToolType::Eraser) {
                        subwhite.use();
                        subwhite.set_uniform1i("uTex0", 0);
                        subwhite.set_uniform1i("uTex1", 1);
                    }
                    else {
                        composite.use();
                        composite.set_uniform1i("uTex0", 0);
                        composite.set_uniform1i("uTex1", 1);
                    }

                    glActiveTexture(GL_TEXTURE0);
                    glBindTexture(GL_TEXTURE_2D, layer->get_texture());
                    glActiveTexture(GL_TEXTURE1);
                    glBindTexture(GL_TEXTURE_2D, get_scratch_layer()->get_texture());

                    gl::render_quad();
                }
                gl::frame_buffer_unbind();

                curr_tex = scratch_renderer.texture_id;
            }

            gl::frame_buffer_bind(double_buffer[0]->id);
            {
                glViewport(0, 0, size.x, size.y);

                if (n == first_visible_layer)
                {
                    blit.use();
                    blit.set_uniform1i("uTex0", 0);
                    glActiveTexture(GL_TEXTURE0);
                    glBindTexture(GL_TEXTURE_2D, curr_tex);
                }
                else {
                    composite.use();
                    composite.set_uniform1i("uTex0", 0);
                    composite.set_uniform1i("uTex1", 1);
                    glActiveTexture(GL_TEXTURE0);
                    glBindTexture(GL_TEXTURE_2D, double_buffer[1]->texture_id);
                    glActiveTexture(GL_TEXTURE1);
                    glBindTexture(GL_TEXTURE_2D, curr_tex);
                }

                gl::render_quad();
            }
            gl::frame_buffer_unbind();

            std::swap(double_buffer[0], double_buffer[1]);
        }

        gl::frame_buffer_bind(canvas_renderer.id);
        {
            glViewport(0, 0, size.x, size.y);

            if (!has_visible_layer)
            {
                glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
                glClear(GL_COLOR_BUFFER_BIT);
            }
            else
            {
                blit.use();
                blit.set_uniform1i("uTex0", 0);
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, double_buffer[1]->texture_id);

                gl::render_quad();
            }
        }
        gl::frame_buffer_unbind();
    }

}