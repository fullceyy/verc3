#pragma once
#include <limits>
#include <print>
#include <string>
#include <vector>
#include <glm/glm.hpp>

#include "Mesh.h"
#include "Shader.h"
#include "Material.h"

// Forward declarations: only pointers are used here, the full types live in Model.cpp
struct aiNode;
struct aiScene;
struct aiMesh;
struct aiMaterial;

namespace VerceScene
{

struct AABB { glm::vec3 mMin {std::numeric_limits<float>::infinity()}, mMax {-(std::numeric_limits<float>::infinity())}; };

class Model
{
private:
    std::vector<VerceGL::FMesh*> mMeshes;
    std::vector<Material> mMaterials;
    std::string mPath, mDir;

    AABB mBounds;
public:
    ~Model();

    Model(const std::string& pPath)
    : mPath(pPath)
    {
        std::println("Model store request, Path: '{}', Call Load() Afterwards!", pPath);
    }

    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;

    auto Load() -> void;

    // pItemReflectivity: written to uReflectivity unless the mesh's material carries its own value.
    auto Render(VerceGL::Shader& pShader, float pItemReflectivity = 0.f) -> void;

    // Index of the material called pName in the source file, -1 if there is none.
    [[nodiscard]] auto FindMaterial(const std::string& pName) const -> int;
    // One material of the model becomes a reflector (e.g. the floor of a building that is a single model).
    auto SetMaterialReflectivity(int pMaterial, float pReflectivity) -> void;

    [[nodiscard]] auto GetAABB() const -> const AABB& { return mBounds; }
    [[nodiscard]] auto GetTriangleCount() const -> std::size_t;
    [[nodiscard]] auto GetTextureBytes() const -> std::size_t;
    [[nodiscard]] auto GetGeometryBytes() const -> std::size_t;

private:
    void ProcessNode(aiNode* pNode, const aiScene* pScene);

    VerceGL::FMesh* ProcessMesh(aiMesh* pMesh, const aiScene* pScene);

    Material ProcessMaterial(aiMaterial* pMaterial);

};

}
