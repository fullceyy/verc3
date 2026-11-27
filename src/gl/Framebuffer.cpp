#include "Framebuffer.h"

#include <algorithm>

using namespace VerceGL;

void Framebuffer::Bind() const
{
    glViewport(0, 0, mWidth, mHeight);
    glBindFramebuffer(GL_FRAMEBUFFER, mId);
}

void Framebuffer::Unbind() const
{
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

namespace
{

void RecordColorAttachment(std::vector<GLenum>& pAttachments, GLenum pAttachmentTarget)
{
    // SetDrawBuffers() routes fragment outputs to the colour attachments recorded here;
    // sorted so output location i maps to GL_COLOR_ATTACHMENTi when attachments are contiguous.
    const bool isColor = pAttachmentTarget >= GL_COLOR_ATTACHMENT0 && pAttachmentTarget <= GL_COLOR_ATTACHMENT31;
    if(isColor && std::ranges::find(pAttachments, pAttachmentTarget) == pAttachments.end())
    {
        pAttachments.push_back(pAttachmentTarget);
        std::ranges::sort(pAttachments);
    }
}

}

void Framebuffer::Attach(GLenum pAttachmentTarget, GLuint pRenderTextureId, GLint level)
{
    glNamedFramebufferTexture(mId, pAttachmentTarget, pRenderTextureId, level);
    RecordColorAttachment(mColorAttachments, pAttachmentTarget);
}

// For a cube map, layer = face index in the order +X, -X, +Y, -Y, +Z, -Z.
void Framebuffer::AttachLayer(GLenum pAttachmentTarget, GLuint pRenderTextureId, GLint pLevel, GLint pLayer)
{
    glNamedFramebufferTextureLayer(mId, pAttachmentTarget, pRenderTextureId, pLevel, pLayer);
    RecordColorAttachment(mColorAttachments, pAttachmentTarget);
}

void Framebuffer::SetDrawBuffers()
{
    if(!mColorAttachments.empty())
        glNamedFramebufferDrawBuffers(mId, static_cast<GLsizei>(mColorAttachments.size()), mColorAttachments.data());
    else
        glNamedFramebufferDrawBuffer(mId, GL_NONE);
}

void Framebuffer::Validate() const
{
    if(glCheckNamedFramebufferStatus(mId, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        throw VerceBase::Exception("Framebuffer::Validate() Framebuffer Status INCOMPLETE!");
}
