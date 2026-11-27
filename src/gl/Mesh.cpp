#include "Mesh.h"

#include <cstddef>

using namespace VerceGL;

FMesh::FMesh(const std::vector<Vertex> pV, const std::vector<std::uint32_t> pI, std::uint8_t pMaterialIndex)
// : handle_(1), vbo_(pV), ibo_(pI), mMaterialIndex(pMaterialIndex)
: handle_(0u, [](auto b){ glDeleteVertexArrays(1, &b); }), vbo_(pV), ibo_(pI), mMaterialIndex(pMaterialIndex)
{
    // GLuint handle_ = handle_.GetId();
    glCreateVertexArrays(1, &handle_); CHECKGLERROR;
    glVertexArrayVertexBuffer(handle_, 0, vbo_.GetId(), 0, sizeof(Vertex)); CHECKGLERROR;

    unsigned int attr_and_bind_idx {0};
    // Pos
    glVertexArrayAttribFormat(handle_, attr_and_bind_idx, 3, GL_FLOAT, GL_FALSE, 0);
    glVertexArrayAttribBinding(handle_, attr_and_bind_idx, 0);
    glEnableVertexArrayAttrib(handle_, attr_and_bind_idx);

    attr_and_bind_idx += 1;
    // Normal
    glVertexArrayAttribFormat(handle_, attr_and_bind_idx, 3, GL_FLOAT, GL_FALSE, offsetof(Vertex, mNormal));
    glVertexArrayAttribBinding(handle_, attr_and_bind_idx, 0);
    glEnableVertexArrayAttrib(handle_, attr_and_bind_idx);

    attr_and_bind_idx += 1;
    // UV
    glVertexArrayAttribFormat(handle_, attr_and_bind_idx, 2, GL_FLOAT, GL_FALSE, offsetof(Vertex, mTexCoord));
    glVertexArrayAttribBinding(handle_, attr_and_bind_idx, 0);
    glEnableVertexArrayAttrib(handle_, attr_and_bind_idx);

    attr_and_bind_idx += 1;
    // Tangent
    glVertexArrayAttribFormat(handle_, attr_and_bind_idx, 3, GL_FLOAT, GL_FALSE, offsetof(Vertex, mTangent));
    glVertexArrayAttribBinding(handle_, attr_and_bind_idx, 0);
    glEnableVertexArrayAttrib(handle_, attr_and_bind_idx);

    attr_and_bind_idx += 1;
    // Bitangent
    glVertexArrayAttribFormat(handle_, attr_and_bind_idx, 3, GL_FLOAT, GL_FALSE, offsetof(Vertex, mBitangent));
    glVertexArrayAttribBinding(handle_, attr_and_bind_idx, 0);
    glEnableVertexArrayAttrib(handle_, attr_and_bind_idx);

    glVertexArrayElementBuffer(handle_, ibo_.GetId());
}

void FMesh::Render() const
{
    // glBindVertexArray(handle_.GetId());
    glBindVertexArray(handle_);

    if(ibo_.GetCount() > 0)
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(ibo_.GetCount()), GL_UNSIGNED_INT, 0);
    else
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vbo_.GetCount()));

    glBindVertexArray(0);
}
