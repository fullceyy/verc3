// SSR tracer helpers. Include after common.glsl.

layout(location = 0) out vec4 oReflection;  // rgb hit colour, a confidence (0 = miss)

uniform sampler2D uDepth;       // 0  G-buffer depth
uniform sampler2D uNormal;      // 1  view normal + reflectivity
uniform sampler2D uSceneColor;  // 2  lit colour of the current frame (single bounce)

// Fixed parameters (common defaults, not exposed in the UI).
const float kMaxDistance = 40.0;    // view-space metres a ray may travel (Sponza's atrium is 27 m long)
const float kThickness = 0.05;      // assumed depth of every surface (metres): a refined hit counts if 0 < ray - scene < thickness
const float kEdgeFade = 0.08;       // fraction of the screen over which hits fade out at the borders

struct Surface
{
    bool valid;
    vec3 P;         // view-space position
    vec3 N;         // view-space normal
    vec3 R;         // view-space reflection direction
};

Surface FetchSurface()
{
    Surface s;
    ivec2 px = ivec2(gl_FragCoord.xy);
    vec4 nr = texelFetch(uNormal, px, 0);
    float d = texelFetch(uDepth, px, 0).r;
    s.valid = nr.w > 0.0 && d < 1.0;
    s.P = ViewPosFromDepth(gl_FragCoord.xy * uRenderSize.zw, d);
    s.N = normalize(nr.xyz);
    s.R = normalize(reflect(normalize(s.P), s.N));
    return s;
}

// Jimenez 2014 interleaved gradient noise: cheap per-pixel start offset (turns banding into noise).
float InterleavedGradientNoise(vec2 p)
{
    return fract(52.9829189 * fract(dot(p, vec2(0.06711056, 0.00583715))));
}

bool OnScreen(vec2 uv)
{
    return all(greaterThanEqual(uv, vec2(0.0))) && all(lessThan(uv, vec2(1.0)));
}

// Confidence = product of the standard SSR fades:
//   screen edge   - data near the border is about to leave the screen (pops when the camera moves),
//   distance      - long rays are less reliable and would end abruptly at kMaxDistance,
//   toward camera - rays pointing back at the eye mostly hit back faces SSR cannot see.
float Confidence(vec2 hitUV, float travelled, vec3 R)
{
    vec2 e = smoothstep(vec2(0.0), vec2(kEdgeFade), hitUV) * (1.0 - smoothstep(vec2(1.0 - kEdgeFade), vec2(1.0), hitUV));
    float edge = e.x * e.y;
    float dist = 1.0 - smoothstep(0.75 * kMaxDistance, kMaxDistance, travelled);
    float facing = 1.0 - smoothstep(0.0, 0.5, R.z);
    return edge * dist * facing;
}

void WriteHit(vec2 uv, float confidence)
{
    oReflection = vec4(textureLod(uSceneColor, uv, 0.0).rgb, confidence);
}

void WriteMiss()
{
    oReflection = vec4(0.0);
}

float SceneDistanceAt(vec2 uv)
{
    return LinearizeDepth(texelFetch(uDepth, ivec2(uv * uRenderSize.xy), 0).r);
}
