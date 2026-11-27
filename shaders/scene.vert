#version 460 core
#include "common.glsl"

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;

uniform mat4 uModel;
uniform mat3 uNormalMatrix;     // transpose(inverse(mat3(uModel))), computed once per draw on the CPU

out VS_OUT
{
    vec3 vPos;      // world space, unreflected (lighting is evaluated on the real object in every pass)
    vec3 vNormal;
    vec2 vUV;
} vs_out;

void main()
{
    vec4 worldPos = uModel * vec4(aPos, 1.0);
    vs_out.vPos = worldPos.xyz;
    vs_out.vNormal = uNormalMatrix * aNormal;
    vs_out.vUV = aUV;

    // uView is the main view, view * reflection (planar pass) or a cube-face view.
    gl_Position = uProj * uView * worldPos;
}
