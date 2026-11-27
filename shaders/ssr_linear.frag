#version 460 core
#include "common.glsl"
#include "ssr_common.glsl"

// SSR: view-space ray march.
// The ray P + tR is sampled at growing view-space steps (short near the surface, where contact
// reflections need precision, long far away); each sample is projected to the screen and compared
// with the depth buffer. Where the ray goes from in front of the visible surface to behind it, the
// crossing is located by binary search. It is a hit if the ray is then less than kThickness behind
// the surface (the depth buffer stores only the front face, so every surface is assumed this thick).
// Otherwise the ray did not pierce that surface but slipped behind its silhouette, and the march
// goes on: testing the thickness at the coarse sample instead paints an outline of every object
// onto whatever lies behind it.
// Weakness: view-space steps cover very different screen distances; screen-space DDA / Hi-Z
// traversal address this (out of scope).

const int kSteps = 192;
const int kRefineSteps = 8;
const float kStartOffset = 0.03;    // minimum metres along the ray before the first sample (no self-hit)

// > 0: the sample is behind the visible surface. False if the sample left the screen.
bool DepthDelta(vec3 Q, out vec2 uv, out float delta)
{
    uv = ProjectToScreen(Q).xy;
    if(!OnScreen(uv))
        return false;
    delta = -Q.z - SceneDistanceAt(uv);
    return true;
}

void main()
{
    Surface s = FetchSurface();
    if(!s.valid)
    {
        WriteMiss();
        return;
    }

    float jitter = InterleavedGradientNoise(gl_FragCoord.xy);

    // Depth is stored per texel. On a surface seen at a grazing angle one texel spans a large depth
    // range, so a ray that has barely left the surface still tests as "behind" it and would reflect
    // the surface onto itself. Start where the ray has risen above that error: the texel's footprint
    // on the surface (depth * angle of one pixel), divided by how steeply the ray leaves the surface.
    float pixelAngle = 2.0 / (uMainProj[1][1] * uRenderSize.y);
    float tStart = kStartOffset + 1.5 * -s.P.z * pixelAngle / max(dot(s.R, s.N), 0.02);

    float tPrev = 0.0;
    float deltaPrev = -1.0;                 // the ray starts in front of its own surface
    for(int i = 1; i <= kSteps; i++)
    {
        // Quadratic spacing: sample i sits at (i / kSteps)^2 of the way, jittered within its interval.
        float f = (float(i) - 1.0 + jitter) / float(kSteps);
        float t = tStart + kMaxDistance * f * f;
        vec3 Q = s.P + s.R * t;
        if(Q.z > -uNearFar.x)               // crossed the near plane (ray towards the camera)
            break;

        vec2 uv;
        float delta;
        if(!DepthDelta(Q, uv, delta))       // left the screen: no data (the main SSR limitation)
            break;

        if(delta > 0.0 && deltaPrev <= 0.0)
        {
            // Binary search on [tPrev (in front), t (behind)].
            float lo = tPrev, hi = t;
            vec2 uvHit = uv;
            float deltaHit = delta;
            for(int k = 0; k < kRefineSteps; k++)
            {
                float mid = 0.5 * (lo + hi);
                vec2 uvMid;
                float deltaMid;
                if(DepthDelta(s.P + s.R * mid, uvMid, deltaMid) && deltaMid > 0.0)
                {
                    hi = mid;
                    uvHit = uvMid;
                    deltaHit = deltaMid;
                }
                else
                {
                    lo = mid;
                }
            }

            // Depth is read per texel, so allow for the depth range one texel covers at this distance.
            if(deltaHit < kThickness + 0.005 * hi)
            {
                WriteHit(uvHit, Confidence(uvHit, hi, s.R));
                return;
            }
        }

        tPrev = t;
        deltaPrev = delta;
    }

    WriteMiss();
}
