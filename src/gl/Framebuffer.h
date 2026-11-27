#pragma once

#include <glad/gl.h>
#include "UniqueResource.h"
#include "Exception.h"

#include <vector>
#include <utility>

namespace VerceGL
{

//  - AttachLayer() for cube-map faces (layer = face index 0..5),
//  - SetSize() for render targets whose viewport differs from the creation size (mip/face rendering).
class Framebuffer
{
private:
    // GLuint mId {};
    VerceBase::UniqueResource<GLuint> handle_;
    GLsizei mWidth {}, mHeight {};
    std::vector<GLenum> mColorAttachments;

    void Release()
    {
        mColorAttachments.clear();
        // glDeleteFramebuffers(1, &mId);
    }
public:
    ~Framebuffer() { Release(); } // rework if UR is used.

    Framebuffer(int pWidth, int pHeight)
    : handle_(0u, [](auto b){ glDeleteFramebuffers(1, &b); }),
    mWidth(static_cast<GLsizei>(pWidth)), mHeight(static_cast<GLsizei>(pHeight))
    {
        // glCreateFramebuffers(1, &mId);
        glCreateFramebuffers(1, &handle_);
    }

    Framebuffer(const Framebuffer&) = delete;
    Framebuffer& operator=(const Framebuffer&) = delete;

    // Framebuffer(Framebuffer&& other) noexcept
    // : mId(std::exchange(other.mId, 0)),
    // mWidth(other.mWidth),
    // mHeight(other.mHeight),
    // mColorAttachments(std::move(other.mColorAttachments)) {}
    Framebuffer(Framebuffer&& other) noexcept
    : handle_(std::move(other.handle_)),
    mWidth(other.mWidth),
    mHeight(other.mHeight),
    mColorAttachments(std::move(other.mColorAttachments)) {}

    // Framebuffer& operator=(Framebuffer&& other) noexcept
    // {
    //     if(this != &other)
    //     {
    //         Release();
    //         mId = std::exchange(other.mId, 0);
    //         mWidth = other.mWidth;
    //         mHeight = other.mHeight;
    //         mColorAttachments = std::move(other.mColorAttachments);
    //         other.mColorAttachments.clear();
    //     }
    //     return *this;
    // }

    Framebuffer& operator=(Framebuffer&& other) noexcept
    {
        if(this != &other)
        {
            Release();
            handle_ = std::move(other.handle_); // release does not have to call deletion as move operator does it anyway.
            mWidth = other.mWidth;
            mHeight = other.mHeight;
            mColorAttachments = std::move(other.mColorAttachments);
            other.mColorAttachments.clear();
        }
        return *this;
    }

    void Bind() const;
    void Unbind() const;
    void Attach(GLenum pAttachmentTarget, GLuint pRenderTextureId, GLint level = 0);
    void AttachLayer(GLenum pAttachmentTarget, GLuint pRenderTextureId, GLint pLevel, GLint pLayer);
    void SetDrawBuffers();
    void Validate() const;
    void SetSize(GLsizei pWidth, GLsizei pHeight) { mWidth = pWidth; mHeight = pHeight; }

    [[nodiscard("Framebuffer ID discarded!")]] inline GLuint GetId() const { return mId; }
    [[nodiscard]] inline GLsizei GetWidth() const { return mWidth; }
    [[nodiscard]] inline GLsizei GetHeight() const { return mHeight; }
};

}
