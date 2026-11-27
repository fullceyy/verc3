#version 460 core
#include "common.glsl"

layout(location = 0) out vec4 oColor;

uniform sampler2D uSceneColor;  // 0  G-buffer lit colour (linear)
uniform sampler2D uNormal;      // 1  view normal + reflectivity
uniform sampler2D uDepth;       // 2
uniform sampler2D uPlanar;      // 3  planar reflection colour
uniform samplerCube uCube;      // 4  probe at the reflector's centre
uniform sampler2D uSSR;         // 5  rgb hit colour, a confidence

// Must match Renderer::ReflectionSource.
const int SRC_NONE = 0, SRC_PLANAR = 1, SRC_CUBE = 2, SRC_SSR = 3;
uniform int uSource;
uniform int uDebugView;         // Renderer::DebugView
uniform vec4 uMirrorPlane;      // n.xyz, d (world)
uniform float uExposure;

void main()
{
    ivec2 px = ivec2(gl_FragCoord.xy);
    vec2 uv = gl_FragCoord.xy * uRenderSize.zw;

    vec3 lit = texelFetch(uSceneColor, px, 0).rgb;
    vec4 nr = texelFetch(uNormal, px, 0);
    float depth = texelFetch(uDepth, px, 0).r;
    float reflectivity = depth < 1.0 ? nr.w : 0.0;

    // World-space position/normal/reflection vector from depth.
    vec3 Pv = ViewPosFromDepth(uv, depth);
    vec3 Pw = (uMainInvView * vec4(Pv, 1.0)).xyz;
    vec3 Nw = normalize(mat3(uMainInvView) * (dot(nr.xyz, nr.xyz) > 0.0 ? nr.xyz : vec3(0.0, 0.0, 1.0)));
    vec3 eye = uMainInvView[3].xyz;
    vec3 Rw = reflect(normalize(Pw - eye), Nw);

    vec3 refl = vec3(0.0);
    float weight = 0.0;
    if(uSource == SRC_PLANAR)
    {
        // Only geometry lying on the mirror plane receives the planar reflection.
        bool onPlane = abs(dot(uMirrorPlane.xyz, Pw) + uMirrorPlane.w) < 0.02 && dot(Nw, uMirrorPlane.xyz) > 0.99;
        refl = texture(uPlanar, uv).rgb;
        weight = onPlane ? 1.0 : 0.0;
    }
    else if(uSource == SRC_CUBE)
    {
        // Classic environment mapping: direction-only lookup, accurate because the probe sits at the
        // reflector's centre.
        refl = texture(uCube, Rw).rgb;
        weight = 1.0;
    }
    else if(uSource == SRC_SSR)
    {
        vec4 ssr = texelFetch(uSSR, px, 0);
        refl = ssr.rgb;
        weight = ssr.a;     // misses stay unreflected
    }

    float k = reflectivity * weight;
    vec3 color = k > 0.0 ? mix(lit, refl, k) : lit; // select, not mix: refl may be NaN where k == 0 (sky)

    bool raw = false;   // debug views that show data, not radiance
    switch(uDebugView)
    {
        case 1: color = lit; break;
        case 2: color = k > 0.0 ? refl * k : vec3(0.0); break;
        case 3: color = vec3(reflectivity); raw = true; break;
        case 4: color = nr.xyz * 0.5 + 0.5; raw = true; break;
        default: break;
    }

    if(!raw)
    {
        color = vec3(1.0) - exp(-color * uExposure);    // simple exposure tone map, identical for all techniques
        color = pow(color, vec3(1.0 / 2.2));            // gamma once, here
    }
    oColor = vec4(color, 1.0);
}
