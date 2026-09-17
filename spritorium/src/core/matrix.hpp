#pragma once

#include <cmath>

namespace gl
{

    struct Mat3
    {
        float m0 = 1.0f, m1 = 0.0f, m2 = 0.0f;
        float m3 = 0.0f, m4 = 1.0f, m5 = 0.0f;
        float m6 = 0.0f, m7 = 0.0f, m8 = 1.0f;
    };

    inline Mat3 operator*(const Mat3& lhs, const Mat3& rhs)
    {
        Mat3 M;
        M.m0 = lhs.m0*rhs.m0 + lhs.m3*rhs.m1 + lhs.m6*rhs.m2;
        M.m1 = lhs.m1*rhs.m0 + lhs.m4*rhs.m1 + lhs.m7*rhs.m2;
        M.m2 = lhs.m2*rhs.m0 + lhs.m5*rhs.m1 + lhs.m8*rhs.m2;
        M.m3 = lhs.m0*rhs.m3 + lhs.m3*rhs.m4 + lhs.m6*rhs.m5;
        M.m4 = lhs.m1*rhs.m3 + lhs.m4*rhs.m4 + lhs.m7*rhs.m5;
        M.m5 = lhs.m2*rhs.m3 + lhs.m5*rhs.m4 + lhs.m8*rhs.m5;
        M.m6 = lhs.m0*rhs.m6 + lhs.m3*rhs.m7 + lhs.m6*rhs.m8;
        M.m7 = lhs.m1*rhs.m6 + lhs.m4*rhs.m7 + lhs.m7*rhs.m8;
        M.m8 = lhs.m2*rhs.m6 + lhs.m5*rhs.m7 + lhs.m8*rhs.m8;
        return M;
    }

    inline Mat3 Translate(float x, float y) { return { .m6 = x, .m7 = y }; }

    inline Mat3 Scale(float x, float y) { return { .m0 = x, .m4 = y }; }

    inline Mat3 Rotate(float r)
    {
        float cos_a = std::cos(r);
        float sin_a = std::sin(r);

        return {
            .m0 = cos_a, .m1 = sin_a,
            .m3 = -sin_a, .m4 = cos_a
        };
    }

    inline Mat3 Ortho(float w, float h)
    {
        return {
            .m0 = 2.0f / w, .m4 = 2.0f / h, // because quad is from -1.0 to 1.0
            .m6 = -1.0f, .m7 = -1.0f
        };
    }

}