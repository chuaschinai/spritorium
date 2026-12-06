#version 330 core

in vec2 TexCoord;
out vec4 FragColor;

uniform vec2 uResolution;
uniform vec2 uBeginPosition;
uniform vec2 uEndPosition;
uniform sampler2D uBrushTex;
uniform vec2 uBrushSize;
uniform vec3 uBrushColor;

float BrushMask(vec2 p)
{
    vec2 odd = mod(uBrushSize, vec2(2.0));
    vec2 half_size = floor(uBrushSize / 2.0);
    vec2 tex_coord = p + half_size;

    if (tex_coord.x < 0.0 || tex_coord.y < 0.0 || tex_coord.x >= uBrushSize.x || tex_coord.y >= uBrushSize.y)
    {
        return 0.0;
    }

    vec4 brush_pixel = texelFetch(uBrushTex, ivec2(tex_coord), 0);
    return brush_pixel.a;
}

float DrawBrushLine(vec2 p, vec2 p0, vec2 p1)
{
    vec2 d = p1 - p0;
    float steps = max(abs(d.x), abs(d.y));

    if (steps == 0.0) return BrushMask(p - p0);

    vec2 dir = d / steps;

    float center_step = round(dot(p - p0, d) / dot(d, d) * steps);

    float radius = ceil(max(uBrushSize.x, uBrushSize.y) * 0.5) + 1.0;

    float start_step = max(0.0, center_step - radius);
    float end_step = min(steps, center_step + radius);

    float final_mask = 0.0;

    for (float s = start_step; s <= end_step; s += 1.0)
    {
        vec2 stamp_pos = floor(p0 + dir * s + 0.5);
        final_mask = max(final_mask, BrushMask(p - stamp_pos));
    }

    return final_mask;
}

void main()
{
    vec2 pixel_pos = floor(TexCoord * uResolution);
    float mask = DrawBrushLine(pixel_pos, uBeginPosition, uEndPosition);

    FragColor = vec4(uBrushColor, mask);
}