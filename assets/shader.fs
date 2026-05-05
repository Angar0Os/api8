#version 450 core

in vec2 vPos;
out vec4 FragColor;

uniform float iTime;
uniform sampler2D tex0;
uniform bool      useTex0;
uniform vec3      outputColor;
uniform vec2      resolution;
uniform vec2      texSize;
uniform float     glitchIntensity;
uniform float     glitchBands;
uniform float     glitchAmplitude;
uniform float     glitchRgbForce;
uniform int       glitchBlocSize;
uniform float     bw;
uniform float     sceneBlend;

#define MAX_MARCHING_STEPS 100
#define EPSILON            0.001
#define FAR                100.0

float hash(float n)
{
    return fract(sin(n * 127.1) * 43758.5453);
}

vec3 hash3(vec2 p)
{
    float r = hash(p.x + p.y * 127.0);
    float g = hash(p.x + 311.0 * p.y);
    float b = hash(p.x + p.y * 719.0);
    return vec3(r, g, b);
}

vec3 applyCorrupt(vec2 uv_r, vec2 uv_g, vec2 uv_b, float t, float intensity)
{
    float r = texture(tex0, uv_r).r;
    float g = texture(tex0, uv_g).g;
    float b = texture(tex0, uv_b).b;
    vec3 color = vec3(r, g, b);

    vec2 bloc = floor(uv_g * float(glitchBlocSize));
    float seed_bloc = hash(bloc.x + bloc.y * 43.0 + floor(t * 15.0));

    if (seed_bloc > (1.0 - intensity * 0.6))
    {
        if (seed_bloc > 0.95)
            color = vec3(step(0.5, seed_bloc));
        else
            color = hash3(bloc);
    }

    return color;
}

vec2 applySlices(vec2 uv, float t, float intensity)
{
    float band  = floor(uv.y * glitchBands);
    float seed  = hash(band + floor(t * 12.0));

    if (seed > (1.0 - intensity))
        uv.x += (seed - 0.5) * glitchAmplitude;

    float bigBand = floor(uv.y * 6.0);
    float seed2   = hash(bigBand + floor(t * 3.0));

    if (seed2 > 0.8)
        uv.x += (seed2 - 0.5) * intensity * 0.3;

    return uv;
}

void applyRgbSplit(vec2 uv, float t, float intensity, out vec2 uv_r, out vec2 uv_g, out vec2 uv_b)
{
    float force = intensity * hash(floor(t * 20.0)) * glitchRgbForce;

    uv_r = uv + vec2( force,       0.0);
    uv_g = uv;
    uv_b = uv + vec2(-force * 0.7, force * 0.3);
}

float sdBox(vec3 p, vec3 b)
{
    vec3 q = abs(p) - b;
    return length(max(q, 0.0)) + min(max(q.x, max(q.y, q.z)), 0.0);
}

float map(vec3 p)
{
    return sdBox(p, vec3(0.5));
}

vec3 calcNormal(vec3 p)
{
    vec2 e = vec2(EPSILON, 0.0);
    return normalize(vec3(
        map(p + e.xyy) - map(p - e.xyy),
        map(p + e.yxy) - map(p - e.yxy),
        map(p + e.yyx) - map(p - e.yyx)
    ));
}

float rayMarch(vec3 ro, vec3 rd)
{
    float depth = 0.0;
    for (int i = 0; i < MAX_MARCHING_STEPS; i++)
    {
        float d = map(ro + rd * depth);
        depth += d;
        if (d < EPSILON || depth > FAR) break;
    }
    return depth;
}

vec3 renderScene(vec2 uv)
{
    vec2 ndc = uv * 2.0 - 1.0;
    ndc.x *= resolution.x / resolution.y;

    vec3 ro = vec3(4.0, 3.0, 4.0);
    vec3 target = vec3(0.0);

    vec3 forward = normalize(target - ro);
    vec3 right   = normalize(cross(vec3(0.0, 1.0, 0.0), forward));
    vec3 up      = cross(forward, right);

    vec3 rd = normalize(forward * 1.5 + right * ndc.x + up * ndc.y);

    float depth = rayMarch(ro, rd);
    if (depth >= FAR) return vec3(0.0);

    vec3 p    = ro + rd * depth;
    vec3 n    = calcNormal(p);
    vec3 lp   = vec3(2.0, 4.0, 3.0);
    vec3 L    = normalize(lp - p);
    float NoL = clamp(dot(n, L), 0.0, 1.0);

    return vec3(NoL);
}

void main()
{
    vec2 uv = vPos * 0.5 + 0.5;

    vec3 color;

    if (useTex0)
    {
        float windowRatio = resolution.x / resolution.y;
        float texRatio    = texSize.x / texSize.y;
        vec2 uvTex = uv;
        uvTex.x = (uvTex.x - 0.5) * (windowRatio / texRatio) + 0.5;
        uvTex = applySlices(uvTex, iTime, glitchIntensity);

        vec2 uv_r, uv_g, uv_b;
        applyRgbSplit(uvTex, iTime, glitchIntensity, uv_r, uv_g, uv_b);
        color = applyCorrupt(uv_r, uv_g, uv_b, iTime, glitchIntensity);
    }
    else
        color = outputColor;

    float luma = dot(color, vec3(0.299, 0.587, 0.114));
    color = mix(color, vec3(luma), bw);

    vec3 scene = renderScene(uv);
    color = mix(color, scene, sceneBlend);

    FragColor = vec4(color, 1.0);
}