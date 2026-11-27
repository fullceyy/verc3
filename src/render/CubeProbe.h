#pragma once

#include "Framebuffer.h"
#include "RenderTexture.h"
#include "Shader.h"
#include "Scene.h"
#include "FrameUniforms.h"

#include <glm/glm.hpp>

namespace VerceRender
{

enum class CubeUpdateMode : int
{
    Static,     // baked once (and on Invalidate()), never re-rendered: moving objects leave a stale image
    Dynamic     // all 6 faces re-rendered every frame
};

// An environment probe: the scene rendered from one point into a cube map (RGBA16F, full mip chain
// so the composite's per-pixel reflection direction minifies without aliasing).
// Placed at the centre of the reflecting object (classic environment mapping): the shaded point is
// never more than one radius from the capture point, so a direction-only lookup is close to exact.
class CubeProbe
{
private:
    VerceGL::RenderTexture mColor;     // GL_TEXTURE_CUBE_MAP
    VerceGL::RenderTexture mDepth;     // 2D, reused for every face
    VerceGL::Framebuffer mFbo;
    glm::vec3 mPosition;
    glm::vec3 mBackground;
    std::size_t mExcludeItem;           // the probe's own object: it must not capture itself
    bool mValid {};

    void RenderFace(const VerceScene::Scene& pScene, VerceGL::Shader& pSceneShader, const FrameUniforms& pUniforms, int pFace);
public:
    CubeProbe(int pFaceSize, const glm::vec3& pPosition, std::size_t pExcludeItem, const glm::vec3& pBackground);

    // Applies the update policy. Returns true if the faces were re-rendered.
    bool Update(const VerceScene::Scene& pScene, VerceGL::Shader& pSceneShader, const FrameUniforms& pUniforms, CubeUpdateMode pMode);

    void Invalidate() { mValid = false; }

    // Face orientation for GL cube maps (+X, -X, +Y, -Y, +Z, -Z): lookAt with these up vectors and a
    // 90-degree projection produces images in the orientation texture(samplerCube, dir) expects.
    static glm::mat4 FaceView(const glm::vec3& pPosition, int pFace);
    static glm::mat4 FaceProjection();

    [[nodiscard]] const VerceGL::RenderTexture& GetColor() const { return mColor; }
    [[nodiscard]] std::size_t ByteSize() const { return mColor.ByteSize() + mDepth.ByteSize(); }
};

}
