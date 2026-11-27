#pragma once
#include <glad/gl.h>

#include <cstddef>
#include <glm/glm.hpp>

namespace VerceGL
{

struct Vertex
{
    glm::vec3 mPos {0.f};
    glm::vec3 mNormal {0.f};
    glm::vec2 mTexCoord {0.f};
    glm::vec3 mTangent {0.f};
    glm::vec3 mBitangent {0.f};

    static constexpr std::size_t mSize = 3 + 3 + 2 + 3 + 3;
};

}
