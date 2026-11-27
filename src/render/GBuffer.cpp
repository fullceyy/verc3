#include "GBuffer.h"

using namespace VerceRender;

GBuffer::GBuffer(int pWidth, int pHeight)
: mColor({GL_TEXTURE_2D, GL_RGBA16F, pWidth, pHeight, 1}, "GBuffer.Color"),
mNormal({GL_TEXTURE_2D, GL_RGBA16F, pWidth, pHeight, 1}, "GBuffer.NormalReflectivity"),
mDepth({GL_TEXTURE_2D, GL_DEPTH_COMPONENT32F, pWidth, pHeight, 1}, "GBuffer.Depth"),
mFbo(pWidth, pHeight)
{
    // Exact texel reads only: SSR uses texelFetch / textureLod at texel centres; no filtering across edges.
    for(GLuint id : {mNormal.GetId(), mDepth.GetId()})
    {
        glTextureParameteri(id, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTextureParameteri(id, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }

    mFbo.Attach(GL_COLOR_ATTACHMENT0, mColor.GetId());
    mFbo.Attach(GL_COLOR_ATTACHMENT1, mNormal.GetId());
    mFbo.Attach(GL_DEPTH_ATTACHMENT, mDepth.GetId());
    mFbo.SetDrawBuffers();
    mFbo.Validate();
}

void GBuffer::BeginPass(const glm::vec3& pBackground) const
{
    mFbo.Bind();
    const glm::vec4 background(pBackground, 1.f);
    const glm::vec4 zero(0.f);
    const float depth = 1.f;
    glClearNamedFramebufferfv(mFbo.GetId(), GL_COLOR, 0, &background[0]);
    glClearNamedFramebufferfv(mFbo.GetId(), GL_COLOR, 1, &zero[0]);
    glClearNamedFramebufferfv(mFbo.GetId(), GL_DEPTH, 0, &depth);
}
