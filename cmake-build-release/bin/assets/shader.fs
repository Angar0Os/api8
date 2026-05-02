#version 450 core
in vec2 vPos;
out vec4 FragColor;

uniform vec3  outputColor;
uniform float alpha;
uniform vec3  debugColor;
uniform bool  useDebugColor;

void main()
{
    vec3 color = useDebugColor ? debugColor : outputColor;
    FragColor  = vec4(color, alpha);
}