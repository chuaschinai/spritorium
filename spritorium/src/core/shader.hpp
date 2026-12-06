#pragma once

#include <string_view>

#include <SDL3/SDL_video.h>
#include <glad/glad.h>
#include <imgui.h>

namespace gl
{

    inline std::string_view vert_default()
    {
        static const unsigned char data[] = {
            #include "default.vert.h"
        };
        return std::string_view(reinterpret_cast<const char*>(data), sizeof(data));
    }

    inline std::string_view frag_blit()
    {
        static const unsigned char data[] = {
            #include "blit.frag.h"
        };
        return std::string_view(reinterpret_cast<const char*>(data), sizeof(data));
    }

    inline std::string_view frag_subwhite()
    {
        static const unsigned char data[] = {
            #include "subwhite.frag.h"
        };
        return std::string_view(reinterpret_cast<const char*>(data), sizeof(data));
    }

    inline std::string_view frag_composite()
    {
        static const unsigned char data[] = {
            #include "composite.frag.h"
        };
        return std::string_view(reinterpret_cast<const char*>(data), sizeof(data));
    }

    inline std::string_view frag_canvas()
    {
        static const unsigned char data[] = {
            #include "canvas.frag.h"
        };
        return std::string_view(reinterpret_cast<const char*>(data), sizeof(data));
    }

    inline std::string_view frag_blit_brush()
    {
        static const unsigned char data[] = {
            #include "blit_brush.frag.h"
        };
        return std::string_view(reinterpret_cast<const char*>(data), sizeof(data));
    }

    class Shader
    {
        GLuint id;
    public:
        Shader(std::string_view vertex, std::string_view fragment);

        void use() const { glUseProgram(id); }
        void set_uniform1f(const char* loc, float v) const { glUniform1f(glGetUniformLocation(id, loc), v); };
        void set_uniform1i(const char* loc, int v) const { glUniform1i(glGetUniformLocation(id, loc), v); }
        void set_uniform2f(const char* loc, float x, float y) const { glUniform2f(glGetUniformLocation(id, loc), x, y); }
        void set_uniform3f(const char* loc, float x, float y, float z) const { glUniform3f(glGetUniformLocation(id, loc), x, y, z); }
    };

}
