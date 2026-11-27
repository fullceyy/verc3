#pragma once

#include "Framebuffer.h"
#include "RenderTexture.h"
#include "Shader.h"
#include "Scene.h"
#include "FrameUniforms.h"

#include <glm/glm.hpp>

namespace VerceRender
{

// Planar reflection by render-to-texture: the scene is drawn once more with the view mirrored
// about the plane and the near plane replaced by the mirror plane (oblique clipping), into a
// full-resolution target the composite samples at the receiver pixel's own screen position.
class PlanarReflection
{
private:
    VerceGL::RenderTexture mColor, mDepth;
    VerceGL::Framebuffer mFbo;
    glm::vec3 mBackground;
    float mClipBias = 0.f;
public:
    PlanarReflection(int pWidth, int pHeight, const glm::vec3& pBackground);

    // Reflection about n.x + d = 0:  x' = x - 2(n.x + d)n  ->  [I - 2nn^T | -2dn].  det = -1 (winding flips).
    static glm::mat4 MakeReflection(const VerceScene::Plane& pPlane);

    // Lengyel, "Oblique View Frustum Depth Projection and Clipping" (JGT 2005), GL clip z in [-1, 1].
    // pClipPlaneEye: plane in the eye space of the camera using pProj, with the eye on its negative side
    // (C.w < 0); points with C.x >= 0 are kept. Replaces row 3 so the near plane becomes C.
    static glm::mat4 MakeObliqueProjection(const glm::mat4& pProj, const glm::vec4& pClipPlaneEye);

    // Renders the mirrored scene. Returns false (target cleared) when the camera is behind the plane.
    bool Render(const VerceScene::Scene& pScene, VerceGL::Shader& pSceneShader, const FrameUniforms& pUniforms,
                const glm::mat4& pView, const glm::mat4& pProj, const glm::vec3& pEye) const;

    // Lifts the clip plane this far (metres) above the mirror. Needed when the mirror surface is drawn
    // in the mirror pass too (a floor that is part of a larger model): lying exactly on the clip plane,
    // it would otherwise survive clipping in some pixels and cover the reflection.
    void SetClipBias(float pBias) { mClipBias = pBias; }

    [[nodiscard]] const VerceGL::RenderTexture& GetColor() const { return mColor; }
    [[nodiscard]] std::size_t ByteSize() const { return mColor.ByteSize() + mDepth.ByteSize(); }
};

}
