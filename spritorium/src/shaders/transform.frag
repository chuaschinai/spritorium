#version 330 core

in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D uTex0;
uniform vec2 uResolution;

void main() {
    vec2 uv = TexCoord;
    FragColor = texture(uTex0, uv);
}