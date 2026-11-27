#include "SSRPass.h"

using namespace VerceRender;

SSRPass::SSRPass(int pWidth, int pHeight)
: mOutput({GL_TEXTURE_2D, GL_RGBA16F, pWidth, pHeight, 1}, "SSR.Output"),
mFbo(pWidth, pHeight),
mShader("Shaders/fullscreen.vert", "Shaders/ssr_linear.frag")
{
    mFbo.Attach(GL_COLOR_ATTACHMENT0, mOutput.GetId());
    mFbo.SetDrawBuffers();
    mFbo.Validate();

    mShader.IntUniform("uDepth", 0);
    mShader.IntUniform("uNormal", 1);
    mShader.IntUniform("uSceneColor", 2);
}

void SSRPass::Trace(const GBuffer& pGBuffer, GLuint pEmptyVao)
{
    mFbo.Bind();
    const glm::vec4 zero(0.f);
    glClearNamedFramebufferfv(mFbo.GetId(), GL_COLOR, 0, &zero[0]);

    pGBuffer.GetDepth().Bind(0);
    pGBuffer.GetNormal().Bind(1);
    pGBuffer.GetColor().Bind(2);

    mShader.Bind();
    glBindVertexArray(pEmptyVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);
}
