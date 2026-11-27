#include "PlanarReflection.h"

using namespace VerceRender;
using namespace VerceScene;

namespace
{

float Sgn(float x) { return x > 0.f ? 1.f : (x < 0.f ? -1.f : 0.f); }

}

PlanarReflection::PlanarReflection(int pWidth, int pHeight, const glm::vec3& pBackground)
: mColor({GL_TEXTURE_2D, GL_RGBA16F, pWidth, pHeight, 1}, "Planar.Color"),
mDepth({GL_TEXTURE_2D, GL_DEPTH_COMPONENT32F, pWidth, pHeight, 1}, "Planar.Depth"),
mFbo(pWidth, pHeight),
mBackground(pBackground)
{
    mFbo.Attach(GL_COLOR_ATTACHMENT0, mColor.GetId());
    mFbo.Attach(GL_DEPTH_ATTACHMENT, mDepth.GetId());
    mFbo.SetDrawBuffers();
    mFbo.Validate();
}

glm::mat4 PlanarReflection::MakeReflection(const Plane& pPlane)
{
    const glm::vec3& n = pPlane.mN;
    const float d = pPlane.mD;
    glm::mat4 r(1.f); // glm: r[col][row]
    r[0][0] = 1 - 2*n.x*n.x; r[1][0] =   - 2*n.x*n.y; r[2][0] =   - 2*n.x*n.z; r[3][0] = -2*d*n.x;
    r[0][1] =   - 2*n.x*n.y; r[1][1] = 1 - 2*n.y*n.y; r[2][1] =   - 2*n.y*n.z; r[3][1] = -2*d*n.y;
    r[0][2] =   - 2*n.x*n.z; r[1][2] =   - 2*n.y*n.z; r[2][2] = 1 - 2*n.z*n.z; r[3][2] = -2*d*n.z;
    return r;
}

// Derivation (GL, clip z in [-1, 1]). With rows M1..M4 of the projection, a point is inside the
// near plane when (M4 + M3).v >= 0. We want that plane to be C, i.e. M3' = a*C - M4 for some a > 0.
// Choosing a so the far plane (M4 - M3') still bounds the original frustum's far corner
// Q = M^-1 (sgn Cx, sgn Cy, 1, 1) gives M4.Q - M3'.Q = 0  ->  a = 2 (M4.Q) / (C.Q) = 2 / (C.Q),
// because M Q = (sgn Cx, sgn Cy, 1, 1) has w = M4.Q = 1.
glm::mat4 PlanarReflection::MakeObliqueProjection(const glm::mat4& pProj, const glm::vec4& pClipPlaneEye)
{
    glm::mat4 p = pProj;
    const glm::vec4 q = glm::inverse(p) * glm::vec4(Sgn(pClipPlaneEye.x), Sgn(pClipPlaneEye.y), 1.f, 1.f);
    const glm::vec4 c = pClipPlaneEye * (2.f / glm::dot(pClipPlaneEye, q));
    for(int col = 0; col < 4; col++)
        p[col][2] = c[col] - p[col][3]; // row 3 := c - row 4
    return p;
}

bool PlanarReflection::Render(const Scene& pScene, VerceGL::Shader& pSceneShader, const FrameUniforms& pUniforms,
                              const glm::mat4& pView, const glm::mat4& pProj, const glm::vec3& pEye) const
{
    mFbo.Bind();
    const glm::vec4 background(mBackground, 1.f);
    const float one = 1.f;
    glClearNamedFramebufferfv(mFbo.GetId(), GL_COLOR, 0, &background[0]);
    glClearNamedFramebufferfv(mFbo.GetId(), GL_DEPTH, 0, &one);

    const Plane& plane = pScene.GetMirrorPlane();
    const glm::vec4 planeWorld(plane.mN, plane.mD);
    if(glm::dot(plane.mN, pEye) + plane.mD <= 0.f) // behind the mirror: nothing to reflect
        return false;

    // Mirror the world, then look at it with the real camera  ==  look at the real world from the mirrored camera.
    const glm::mat4 reflection = MakeReflection(plane);
    const glm::mat4 mirrorView = pView * reflection;

    // Oblique near plane = the mirror plane, so nothing below the floor leaks into the reflection.
    // Planes transform with the inverse transpose: C.(V' x) = P.x  ->  C = V'^-T P.
    // C.w = P.(mirrored eye) = -(n.eye + d) < 0, as Lengyel's method requires.
    const glm::vec4 clipEye = glm::transpose(glm::inverse(mirrorView)) * (planeWorld - glm::vec4(0.f, 0.f, 0.f, mClipBias));
    const glm::mat4 proj = MakeObliqueProjection(pProj, clipEye);

    // Specular is view dependent: the reflected image shows objects as seen from the mirrored eye.
    const glm::vec3 mirrorEye = glm::vec3(reflection * glm::vec4(pEye, 1.f));
    pUniforms.UploadPass(mirrorView, proj, mirrorEye);

    // det(reflection) = -1 flips winding; harmless while GL_CULL_FACE is off, else use glFrontFace(GL_CW) here.
    pSceneShader.Bind();
    pScene.Draw(pSceneShader, true);
    return true;
}
