#include "CubeProbe.h"

#include <glm/gtc/matrix_transform.hpp>

#include <array>

using namespace VerceRender;
using namespace VerceScene;

namespace
{

// GL cube-map face convention (spec table "Selection of cube map images"): for face +X the
// major axis is +x and the image's t axis points toward -y, hence the -Y up vectors.
const std::array<glm::vec3, 6> kFaceDir
{
    glm::vec3( 1, 0, 0), glm::vec3(-1, 0, 0), glm::vec3(0, 1, 0),
    glm::vec3( 0,-1, 0), glm::vec3( 0, 0, 1), glm::vec3(0, 0,-1)
};
const std::array<glm::vec3, 6> kFaceUp
{
    glm::vec3(0,-1, 0), glm::vec3(0,-1, 0), glm::vec3(0, 0, 1),
    glm::vec3(0, 0,-1), glm::vec3(0,-1, 0), glm::vec3(0,-1, 0)
};

}

CubeProbe::CubeProbe(int pFaceSize, const glm::vec3& pPosition, std::size_t pExcludeItem, const glm::vec3& pBackground)
: mColor({GL_TEXTURE_CUBE_MAP, GL_RGBA16F, pFaceSize, pFaceSize, 0}, "Probe.Color"),
mDepth({GL_TEXTURE_2D, GL_DEPTH_COMPONENT32F, pFaceSize, pFaceSize, 1}, "Probe.Depth"),
mFbo(pFaceSize, pFaceSize),
mPosition(pPosition),
mBackground(pBackground),
mExcludeItem(pExcludeItem)
{
    mFbo.AttachLayer(GL_COLOR_ATTACHMENT0, mColor.GetId(), 0, 0);
    mFbo.Attach(GL_DEPTH_ATTACHMENT, mDepth.GetId());
    mFbo.SetDrawBuffers();
    mFbo.Validate();
}

glm::mat4 CubeProbe::FaceView(const glm::vec3& pPosition, int pFace)
{
    return glm::lookAt(pPosition, pPosition + kFaceDir[pFace], kFaceUp[pFace]);
}

glm::mat4 CubeProbe::FaceProjection()
{
    return glm::perspective(glm::radians(90.f), 1.f, .05f, 100.f);
}

void CubeProbe::RenderFace(const Scene& pScene, VerceGL::Shader& pSceneShader, const FrameUniforms& pUniforms, int pFace)
{
    mFbo.AttachLayer(GL_COLOR_ATTACHMENT0, mColor.GetId(), 0, pFace);
    mFbo.Bind();
    const glm::vec4 background(mBackground, 1.f);
    const float one = 1.f;
    glClearNamedFramebufferfv(mFbo.GetId(), GL_COLOR, 0, &background[0]);
    glClearNamedFramebufferfv(mFbo.GetId(), GL_DEPTH, 0, &one);

    // Eye = probe centre: specular in the probe image is what a viewer at the probe would see.
    pUniforms.UploadPass(FaceView(mPosition, pFace), FaceProjection(), mPosition);
    pSceneShader.Bind();
    pScene.Draw(pSceneShader, false, mExcludeItem); // no recursion: other reflectors appear unreflected
}

bool CubeProbe::Update(const Scene& pScene, VerceGL::Shader& pSceneShader, const FrameUniforms& pUniforms, CubeUpdateMode pMode)
{
    if(mValid && pMode == CubeUpdateMode::Static)
        return false;

    for(int f = 0; f < 6; f++)
        RenderFace(pScene, pSceneShader, pUniforms, f);
    mColor.GenerateMips();
    mValid = true;
    return true;
}
