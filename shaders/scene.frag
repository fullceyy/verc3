#version 460 core
#include "common.glsl"

// One shader for every scene pass. Targets with a single attachment (planar, cube faces) ignore location 1.
layout(location = 0) out vec4 oColor;       // linear lit colour, no reflection term
layout(location = 1) out vec4 oNormal;      // xyz view-space normal (main view), w reflectivity

in VS_OUT
{
    vec3 vPos;
    vec3 vNormal;
    vec2 vUV;
} fs_in;

struct Material
{
    vec3 albedo;
    float roughness;
    float metallic;
};

uniform Material uMaterial;
uniform sampler2D uAlbedoMap;   // unit 0
uniform bool uHasAlbedoMap;
uniform vec3 uTint;
uniform float uReflectivity;
uniform int uPattern;           // 0 flat, 1 checker

uniform vec4 uLight;           // w = 0: xyz = direction towards the light (sun), w = 1: xyz = point light position
uniform vec3 uLightColor;       // colour * intensity
uniform float uAmbient;

void main()
{
    vec3 albedo = uMaterial.albedo * uTint;
    if(uHasAlbedoMap)
    {
        vec4 texel = texture(uAlbedoMap, fs_in.vUV);
        if(texel.a < 0.5)       // cut-out materials (Sponza foliage: the mask is the alpha of the diffuse map)
            discard;
        albedo *= pow(texel.rgb, vec3(2.2)); // GL_RGBA8 storage holds sRGB-encoded texels
    }

    vec3 N = normalize(fs_in.vNormal);

    if(uPattern == 1)
    {
        // 0.5 m checker in the plane of the surface (the coordinate along the normal is constant
        // there and would flicker at exactly-integer wall positions).
        vec3 a = abs(N);
        vec2 q = a.x > 0.5 ? fs_in.vPos.yz : (a.y > 0.5 ? fs_in.vPos.xz : fs_in.vPos.xy);
        vec2 c = floor(q * 2.0);
        albedo *= mix(0.55, 1.0, mod(c.x + c.y, 2.0));
    }

    // Blinn-Phong, one light: a sun (no falloff) or a point light with inverse-square-like falloff.
    // Kept simple on purpose: identical in every pass, so only the reflection term differs between techniques.
    vec3 L;
    float atten = 1.0;
    if(uLight.w == 0.0)
    {
        L = normalize(uLight.xyz);
    }
    else
    {
        vec3 toLight = uLight.xyz - fs_in.vPos;
        float dist2 = dot(toLight, toLight);
        L = toLight * inversesqrt(dist2);
        atten = 1.0 / (1.0 + 0.35 * dist2);
    }
    vec3 V = normalize(uEyePos.xyz - fs_in.vPos);
    vec3 H = normalize(L + V);
    float NdotL = max(dot(N, L), 0.0);
    float spec = pow(max(dot(N, H), 0.0), 64.0) * 0.25;

    vec3 color = albedo * uAmbient + (albedo + vec3(spec)) * NdotL * uLightColor * atten;

    oColor = vec4(color, 1.0);
    oNormal = vec4(normalize(mat3(uView) * N), uReflectivity);
}
