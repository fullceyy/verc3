#include "CompositePass.h"
#include "GBuffer.h"

using namespace VerceRender;

CompositePass::CompositePass(int pWidth, int pHeight)
: mFinal({GL_TEXTURE_2D, GL_RGBA8, pWidth, pHeight, 1}, "Final"),
mFbo(pWidth, pHeight),
mShader("Shaders/fullscreen.vert", "Shaders/composite.frag")
{
    mFbo.Attach(GL_COLOR_ATTACHMENT0, mFinal.GetId());
    mFbo.SetDrawBuffers();
    mFbo.Validate();

    mShader.IntUniform("uSceneColor", 0);
    mShader.IntUniform("uNormal", 1);
    mShader.IntUniform("uDepth", 2);
    mShader.IntUniform("uPlanar", 3);
    mShader.IntUniform("uCube", 4);
    mShader.IntUniform("uSSR", 5);
}

void CompositePass::Run(const CompositeInputs& pIn, const GBuffer& pGBuffer, GLuint pEmptyVao)
{
    mFbo.Bind();

    pGBuffer.GetColor().Bind(0);
    pGBuffer.GetNormal().Bind(1);
    pGBuffer.GetDepth().Bind(2);
    // Only the active source is sampled (uSource is uniform, so the branch is uniform control flow).
    glBindTextureUnit(3, pIn.mPlanar ? pIn.mPlanar->GetId() : 0);
    glBindTextureUnit(4, pIn.mCube ? pIn.mCube->GetId() : 0);
    glBindTextureUnit(5, pIn.mSSR ? pIn.mSSR->GetId() : 0);

    mShader.IntUniform("uSource", static_cast<int>(pIn.mSource));
    mShader.IntUniform("uDebugView", static_cast<int>(pIn.mDebugView));
    mShader.Vec4Uniform("uMirrorPlane", glm::vec4(pIn.mMirrorPlane.mN, pIn.mMirrorPlane.mD));
    mShader.FloatUniform("uExposure", pIn.mExposure);

    mShader.Bind();
    glBindVertexArray(pEmptyVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);

    for(GLuint unit = 3; unit <= 5; unit++) // the reflection targets are rendered into next frame
        glBindTextureUnit(unit, 0);
}
