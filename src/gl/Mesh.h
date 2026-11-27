#pragma once
#include <cstdint>
#include <vector>
#include <glm/glm.hpp>

#include "GLErrors.h"
#include "UniqueResource.h"
#include "Vertex.h"
#include <glad/gl.h>

namespace VerceGL
{

class GLVertexBuffer
{
private:
    VerceBase::UniqueResource<GLuint> handle_;

    std::vector<Vertex> mVertices;
public:
    ~GLVertexBuffer() = default;

    GLVertexBuffer(const std::vector<Vertex>& pVertices)
    : mVertices(pVertices), handle_(0u, [](auto b) { glDeleteBuffers(1, &b); })
    {
        glCreateBuffers(1, &handle_); CHECKGLERROR;
        glNamedBufferStorage(handle_, static_cast<GLsizeiptr>(mVertices.size() * sizeof(Vertex)), mVertices.data(), 0); CHECKGLERROR;
    }

    inline auto GetId() const -> GLuint { return handle_; }
    inline auto GetCount() const -> size_t { return mVertices.size(); }
};

class GLIndexBuffer
{
private:
    VerceBase::UniqueResource<GLuint> handle_;

    std::vector<std::uint32_t> mIndices;
public:
    ~GLIndexBuffer() = default;

    GLIndexBuffer(const std::vector<std::uint32_t>& pIndices)
    : mIndices(pIndices), handle_(0u, [](auto b) { glDeleteBuffers(1, &b); })
    {
        glCreateBuffers(1, &handle_); CHECKGLERROR;
        glNamedBufferStorage(handle_, static_cast<GLsizeiptr>(mIndices.size() * sizeof(std::uint32_t)), mIndices.data(), 0); CHECKGLERROR;
    }

    inline auto GetId() const -> GLuint { return handle_; }
    inline auto GetCount() const -> size_t { return mIndices.size(); }
};

class FMesh final
{
private:
    VerceBase::UniqueResource<GLuint> handle_;
    GLVertexBuffer vbo_;
    GLIndexBuffer ibo_;

    std::uint8_t mMaterialIndex;
public:
    ~FMesh() = default;

    FMesh(const FMesh&) = delete;
    FMesh& operator=(const FMesh&) = delete;

    FMesh(const std::vector<Vertex> pV, const std::vector<std::uint32_t> pI, std::uint8_t pMaterialIndex);
    auto Render() const -> void;

    inline auto GetMaterialIndex() const -> unsigned int { return static_cast<unsigned int>(mMaterialIndex); }

    inline auto GetVertexCount()  const -> size_t { return vbo_.GetCount(); }
    inline auto GetIndicesCount() const -> size_t { return ibo_.GetCount(); }
};

}
