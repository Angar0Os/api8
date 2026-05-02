#version 450 core

in vec2 vPos;

out vec4 FragColor;

uniform sampler2D tex0;
uniform bool      useTex0;
uniform vec3      outputColor;

void main()
{
    vec2 uv = vPos * 0.5 + 0.5;

    vec4 texColor = useTex0 ? texture(tex0, uv) : vec4(1.0);

    FragColor = vec4(outputColor, 1.0) * texColor;
}