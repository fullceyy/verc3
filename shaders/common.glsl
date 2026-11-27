// Shared declarations; included right after #version (Graphics::Shader expands #include).
// Conventions: GL right-handed view space (camera looks down -Z), clip z in [-1, 1],
// default glDepthRange (window depth d in [0, 1]), glm::perspective projection.

layout(std140, binding = 0) uniform PassCamera
{
    mat4 uView;
    mat4 uProj;
    vec4 uEyePos;       // xyz: eye for view-dependent shading (mirrored eye in the planar pass, probe centre in cube passes)
};

layout(std140, binding = 1) uniform FrameData
{
    mat4 uMainView;
    mat4 uMainProj;
    mat4 uMainInvView;
    mat4 uMainInvProj;
    vec4 uRenderSize;   // w, h, 1/w, 1/h
    vec4 uNearFar;      // near, far, scene time, 0
};

// Window depth -> positive view-space distance (= -z_view).
// glm::perspective: z_ndc = (f+n)/(f-n) + 2fn / ((f-n) z_view)  =>  -z_view = 2fn / ((f+n) - z_ndc (f-n)).
float LinearizeDepth(float d)
{
    float zNdc = d * 2.0 - 1.0;
    float n = uNearFar.x, f = uNearFar.y;
    return 2.0 * n * f / (f + n - zNdc * (f - n));
}

// Screen UV (0..1) + window depth -> main-camera view-space position.
vec3 ViewPosFromDepth(vec2 uv, float d)
{
    vec4 clip = vec4(uv * 2.0 - 1.0, d * 2.0 - 1.0, 1.0);
    vec4 v = uMainInvProj * clip;
    return v.xyz / v.w;
}

// Main-camera view-space position -> (screen UV, window depth).
vec3 ProjectToScreen(vec3 viewPos)
{
    vec4 c = uMainProj * vec4(viewPos, 1.0);
    vec3 ndc = c.xyz / c.w;
    return ndc * 0.5 + 0.5;
}
