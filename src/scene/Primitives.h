#pragma once
#include "Mesh.h"

#include <glm/gtc/constants.hpp>

#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

namespace VerceScene
{

inline std::unique_ptr<VerceGL::FMesh> MakeFloorQuad(float pHalfExtent, float pUvTiling)
{
    const float h = pHalfExtent, t = pUvTiling;
    const glm::vec3 n {0.f, 1.f, 0.f}, tan {1.f, 0.f, 0.f}, bit {0.f, 0.f, 1.f};

    const std::vector<VerceGL::Vertex> vert
    {
        {{-h, 0.f, -h}, n, {0.f, 0.f}, tan, bit},
        {{-h, 0.f,  h}, n, {0.f, t  }, tan, bit},
        {{ h, 0.f,  h}, n, {t  , t  }, tan, bit},
        {{ h, 0.f, -h}, n, {t  , 0.f}, tan, bit},
    };

    const std::vector<std::uint32_t> ind {0, 1, 2, 0, 2, 3};

    return std::make_unique<VerceGL::FMesh>(vert, ind, std::uint8_t{0});
}

// Axis-aligned box centred at the origin, outward normals, 4 vertices per face (hard edges).
inline std::unique_ptr<VerceGL::FMesh> MakeBox(const glm::vec3& pHalf)
{
    std::vector<VerceGL::Vertex> vert;
    std::vector<std::uint32_t> ind;

    // Each face: normal n, and two in-plane axes u, v with cross(u, v) == n (CCW seen from outside).
    const auto face = [&](glm::vec3 n, glm::vec3 u, glm::vec3 v)
    {
        const auto base = static_cast<std::uint32_t>(vert.size());
        const glm::vec3 c = n * pHalf;
        const glm::vec3 du = u * pHalf, dv = v * pHalf;
        vert.push_back({c - du - dv, n, {0.f, 0.f}, u, v});
        vert.push_back({c + du - dv, n, {1.f, 0.f}, u, v});
        vert.push_back({c + du + dv, n, {1.f, 1.f}, u, v});
        vert.push_back({c - du + dv, n, {0.f, 1.f}, u, v});
        ind.insert(ind.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    };
    face({ 1, 0, 0}, { 0, 0,-1}, {0, 1, 0});
    face({-1, 0, 0}, { 0, 0, 1}, {0, 1, 0});
    face({ 0, 1, 0}, { 1, 0, 0}, {0, 0,-1});
    face({ 0,-1, 0}, { 1, 0, 0}, {0, 0, 1});
    face({ 0, 0, 1}, { 1, 0, 0}, {0, 1, 0});
    face({ 0, 0,-1}, {-1, 0, 0}, {0, 1, 0});

    return std::make_unique<VerceGL::FMesh>(vert, ind, std::uint8_t{0});
}

// UV sphere centred at the origin.
inline std::unique_ptr<VerceGL::FMesh> MakeSphere(float pRadius, int pStacks, int pSlices)
{
    std::vector<VerceGL::Vertex> vert;
    std::vector<std::uint32_t> ind;

    for(int i = 0; i <= pStacks; i++)
    {
        const float phi = glm::pi<float>() * static_cast<float>(i) / static_cast<float>(pStacks);
        for(int j = 0; j <= pSlices; j++)
        {
            const float theta = glm::two_pi<float>() * static_cast<float>(j) / static_cast<float>(pSlices);
            const glm::vec3 n {std::sin(phi) * std::cos(theta), std::cos(phi), std::sin(phi) * std::sin(theta)};
            const glm::vec3 tangent {-std::sin(theta), 0.f, std::cos(theta)};
            vert.push_back({n * pRadius, n, {static_cast<float>(j) / pSlices, static_cast<float>(i) / pStacks}, tangent, glm::cross(n, tangent)});
        }
    }
    const auto row = static_cast<std::uint32_t>(pSlices + 1);
    for(std::uint32_t i = 0; i < static_cast<std::uint32_t>(pStacks); i++)
        for(std::uint32_t j = 0; j < static_cast<std::uint32_t>(pSlices); j++)
        {
            const std::uint32_t a = i * row + j, b = a + row;
            ind.insert(ind.end(), {a, a + 1, b, b, a + 1, b + 1});
        }

    return std::make_unique<VerceGL::FMesh>(vert, ind, std::uint8_t{0});
}

}
