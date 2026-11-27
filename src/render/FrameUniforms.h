#pragma once

// #include "GLBuffer.h"
#include "UniqueResource.h"
#include <glad/gl.h>

#include <glm/glm.hpp>

namespace VerceRender
{

// std140 mirrors of the blocks in Shaders/common.glsl. mat4 = 64 B, vec4 = 16 B, no padding needed.
struct PassCameraStd140
{
    glm::mat4 mView;
    glm::mat4 mProj;
    glm::vec4 mEyePos;      // xyz: eye used for view-dependent shading (mirrored eye in the planar pass)
};
static_assert(sizeof(PassCameraStd140) == 144);

struct FrameDataStd140
{
    glm::mat4 mView;        // main camera, used by the full-screen passes (SSR, composite)
    glm::mat4 mProj;
    glm::mat4 mInvView;
    glm::mat4 mInvProj;
    glm::vec4 mRenderSize;  // w, h, 1/w, 1/h
    glm::vec4 mNearFar;     // near, far, scene time, 0
};
static_assert(sizeof(FrameDataStd140) == 288);

inline constexpr GLuint kPassCameraBinding = 0;
inline constexpr GLuint kFrameDataBinding  = 1;

// Owns both uniform buffers and keeps them bound to their fixed binding points.
class FrameUniforms
{
private:
    VerceBase::UniqueResource<GLuint> mPass;
    VerceBase::UniqueResource<GLuint> mFrame;
public:
    FrameUniforms()
    : mPass(0u, [](auto b) { glDeleteBuffers(1, &b); }),
    mFrame(0u, [](auto b) { glDeleteBuffers(1, &b); })
    {
        glCreateBuffers(1, &mPass);
        glNamedBufferStorage(mPass, static_cast<GLsizeiptr>(sizeof(PassCameraStd140)), nullptr, GL_DYNAMIC_STORAGE_BIT);
        glBindBufferBase(GL_UNIFORM_BUFFER, kPassCameraBinding, mPass);
        
        glCreateBuffers(1, &mFrame);
        glNamedBufferStorage(mFrame, static_cast<GLsizeiptr>(sizeof(FrameDataStd140)), nullptr, GL_DYNAMIC_STORAGE_BIT);
        glBindBufferBase(GL_UNIFORM_BUFFER, kFrameDataBinding, mFrame);
    }

    void UploadPass(const glm::mat4& pView, const glm::mat4& pProj, const glm::vec3& pEye) const
    {
        const PassCameraStd140 data {pView, pProj, glm::vec4(pEye, 1.f)};
        glNamedBufferSubData(mPass, 0, sizeof(data), &data);
    }

    void UploadFrame(const FrameDataStd140& pData) const
    {
        glNamedBufferSubData(mFrame, 0, sizeof(pData), &pData);
    }
};

}
