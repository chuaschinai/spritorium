#version 330 core

layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aTexCoord;

out vec2 TexCoord;

uniform mat3 uMVP;

void main() {
    TexCoord = aTexCoord;
    vec3 pos = uMVP * vec3(aPos, 1.0);
    gl_Position = vec4(pos.xy, 0.0, 1.0);
}