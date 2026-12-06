#pragma once

#include <cstdint>

#include "types.hpp"

namespace pixel
{

    enum class ComposeOp
    {
        SrcOver,
        SrcOut
    };

    inline RGBA composite_src_over(RGBA dst, RGBA src) {
        float src_r = src[0] / 255.0f;
        float src_g = src[1] / 255.0f;
        float src_b = src[2] / 255.0f;
        float src_a = src[3] / 255.0f;

        float dst_r = dst[0] / 255.0f;
        float dst_g = dst[1] / 255.0f;
        float dst_b = dst[2] / 255.0f;
        float dst_a = dst[3] / 255.0f;

        float ma = (1.0f - src_a); // minus alpha

        float oa = (src_a + dst_a * ma); // out alpha
        if (oa <= 0.0f) {
            return C_BLANK;
        }
        float inv_oa = 1.0f / oa;

        return RGBA(
            (uint8_t)(((src_a * src_r + dst_a * dst_r * ma) * inv_oa) * 255.0f + 0.5f),
            (uint8_t)(((src_a * src_g + dst_a * dst_g * ma) * inv_oa) * 255.0f + 0.5f),
            (uint8_t)(((src_a * src_b + dst_a * dst_b * ma) * inv_oa) * 255.0f + 0.5f),
            (uint8_t)(oa * 255.0f + 0.5f)
        );
    }

    inline RGBA composite_src_out(RGBA dst, RGBA src) {
        float src_r = src[0] / 255.0f;
        float src_g = src[1] / 255.0f;
        float src_b = src[2] / 255.0f;
        float src_a = src[3] / 255.0f;

        float dst_r = dst[0] / 255.0f;
        float dst_g = dst[1] / 255.0f;
        float dst_b = dst[2] / 255.0f;
        float dst_a = dst[3] / 255.0f;

        float fa = (1.0f - dst_a);

        return RGBA(
            (uint8_t)((src_a * src_r * fa) * 255.0f + 0.5f),
            (uint8_t)((src_a * src_g * fa) * 255.0f + 0.5f),
            (uint8_t)((src_a * src_b * fa) * 255.0f + 0.5f),
            (uint8_t)((src_a * fa) * 255.0f + 0.5f)
        );
    }

    // inline void Composite_Atop(uint8_t* dst, RGBA src) {
    //     float src_f[4];
    //     src.ToFloat4(src_f);
        
    //     float as = src_f[3];
    //     float ab = dst[3] / 255.0f;
    //     float ma = (1.0f - as); // minus alpha

    //     dst[0] = (as * src_f[0] * ab + ab * dst[0] * ma) * 255.0f;
    //     dst[1] = (as * src_f[1] * ab + ab * dst[1] * ma) * 255.0f;
    //     dst[2] = (as * src_f[2] * ab + ab * dst[2] * ma) * 255.0f;
    //     dst[3] = (as * ab + ab * ma) * 255.0f;
    // }

    inline RGBA make_compose(RGBA dst, RGBA src, ComposeOp comp) {
        switch (comp) {
            case ComposeOp::SrcOver: return composite_src_over(dst, src);
            case ComposeOp::SrcOut: return composite_src_out(dst, src);
        }

        return dst;
    }

}