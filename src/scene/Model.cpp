#include "Model.h"
#include "Exception.h"

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <assimp/material.h>

#include <set>

namespace
{
constexpr unsigned kAssimpLoadFlags = aiProcess_Triangulate | aiProcess_GenSmoothNormals
                                    | aiProcess_FlipUVs | aiProcess_JoinIdenticalVertices;
}

using namespace VerceScene;
using namespace VerceGL;

Model::~Model()
{
    for(auto& mesh : mMeshes)
        delete mesh;
}

void Model::Load()
{
    Assimp::Importer Importer;
    const aiScene* scene = Importer.ReadFile(mPath, kAssimpLoadFlags);

    if(!scene || !scene->mRootNode || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE)
        throw VerceBase::Exception("Assimp failed to load " + mPath + "': " + Importer.GetErrorString());

    mDir = mPath.substr(0, mPath.find_last_of('/'));

    std::println("Materials: {}", scene->mNumMaterials);
    mMaterials.reserve(scene->mNumMaterials);

    for(auto i = 0u; i < scene->mNumMaterials; i++)
    {
        aiMaterial* mat = scene->mMaterials[i];
        mMaterials.push_back(ProcessMaterial(mat));
    }

    ProcessNode(scene->mRootNode, scene);

    std::println("Meshes loaded: {}", mMeshes.size());
    std::println("Materials loaded: {}", mMaterials.size());
}

void Model::ProcessNode(aiNode* pNode, const aiScene* pScene)
{
    for(unsigned int i = 0; i < pNode->mNumMeshes; i++)
    {
        aiMesh* mesh = pScene->mMeshes[pNode->mMeshes[i]];
        mMeshes.push_back(ProcessMesh(mesh, pScene));
    }

    for(unsigned int i = 0; i < pNode->mNumChildren; i++)
        ProcessNode(pNode->mChildren[i], pScene);
}

FMesh* Model::ProcessMesh(aiMesh* pMesh, const aiScene*)
{
    std::vector<Vertex> vertices;
    vertices.reserve(pMesh->mNumVertices);

    std::vector<std::uint32_t> indices;
    indices.reserve(pMesh->mNumFaces * 3);

    for(auto i = 0u; i < pMesh->mNumVertices; i++)
    {
        Vertex v;

        v.mPos = glm::vec3(pMesh->mVertices[i].x, pMesh->mVertices[i].y, pMesh->mVertices[i].z);

        if(pMesh->HasNormals())
            v.mNormal = glm::vec3(pMesh->mNormals[i].x, pMesh->mNormals[i].y, pMesh->mNormals[i].z);

        if(pMesh->HasTextureCoords(0))
            v.mTexCoord = glm::vec2(pMesh->mTextureCoords[0][i].x, pMesh->mTextureCoords[0][i].y);

        if(pMesh->HasTangentsAndBitangents())
        {
            v.mTangent = glm::vec3(pMesh->mTangents[i].x, pMesh->mTangents[i].y, pMesh->mTangents[i].z);
            v.mBitangent = glm::vec3(pMesh->mBitangents[i].x, pMesh->mBitangents[i].y, pMesh->mBitangents[i].z);
        }

        vertices.push_back(v);
    }

    for(auto i = 0u; i < pMesh->mNumFaces; i++)
    {
        const aiFace& face = pMesh->mFaces[i];
        for(unsigned int j = 0; j < face.mNumIndices; ++j)
        {
            indices.push_back(face.mIndices[j]);
            // Bounds over face-referenced vertices only (decision log 10.24: erato.obj has a stray vertex).
            mBounds.mMax = glm::max(mBounds.mMax, vertices[face.mIndices[j]].mPos);
            mBounds.mMin = glm::min(mBounds.mMin, vertices[face.mIndices[j]].mPos);
        }
    }

    return new FMesh {vertices, indices, static_cast<std::uint8_t>(pMesh->mMaterialIndex)};
}

Material Model::ProcessMaterial(aiMaterial* pMaterial)
{
    aiColor4D diffuseColor;

    if(pMaterial->Get(AI_MATKEY_COLOR_DIFFUSE, diffuseColor) != AI_SUCCESS)
        diffuseColor = aiColor4D {1.f, 1.f, 1.f, 1.f};

    Material mat {glm::vec3(diffuseColor.r, diffuseColor.g, diffuseColor.b)};

    aiString name;
    if(pMaterial->Get(AI_MATKEY_NAME, name) == AI_SUCCESS)
        mat.SetName(name.C_Str());

    if(pMaterial->GetTextureCount(aiTextureType_DIFFUSE) > 0)
    {
        aiString path;

        if(pMaterial->GetTexture(aiTextureType_DIFFUSE, 0, &path) == AI_SUCCESS)
        {
            std::string resolvedPath = mDir + "/" + path.C_Str();
            mat.SetAlbedoMap(std::make_shared<Texture>(resolvedPath));
        }
    }

    return mat;
}

int Model::FindMaterial(const std::string& pName) const
{
    for(std::size_t i = 0; i < mMaterials.size(); i++)
        if(mMaterials[i].GetName() == pName)
            return static_cast<int>(i);
    return -1;
}

void Model::SetMaterialReflectivity(int pMaterial, float pReflectivity)
{
    if(pMaterial >= 0 && static_cast<std::size_t>(pMaterial) < mMaterials.size())
        mMaterials[static_cast<std::size_t>(pMaterial)].SetReflectivity(pReflectivity);
}

void Model::Render(Shader& pShader, float pItemReflectivity)
{
    for(auto* mesh : mMeshes)
    {
        const Material& mat = mMaterials[mesh->GetMaterialIndex()];

        pShader.Vec3Uniform("uMaterial.albedo", mat.GetAlbedoValue());
        pShader.FloatUniform("uMaterial.roughness", mat.GetRoughness());
        pShader.FloatUniform("uMaterial.metallic", mat.GetMetallicness());
        pShader.FloatUniform("uReflectivity", mat.GetReflectivity() >= 0.f ? mat.GetReflectivity() : pItemReflectivity);

        if(mat.GetAlbedoMap())
        {
            mat.GetAlbedoMap()->Bind(0);
            pShader.IntUniform("uAlbedoMap", 0);
            pShader.IntUniform("uHasAlbedoMap", 1);
        }
        else
        {
            pShader.IntUniform("uHasAlbedoMap", 0);
        }

        mesh->Render();
    }
}

std::size_t Model::GetTriangleCount() const
{
    std::size_t total = 0;
    for(const auto* mesh : mMeshes)
        total += mesh->GetIndicesCount() / 3;
    return total;
}

std::size_t Model::GetGeometryBytes() const
{
    std::size_t total = 0;
    for(const auto* mesh : mMeshes)
        total += mesh->GetVertexCount() * sizeof(Vertex) + mesh->GetIndicesCount() * sizeof(std::uint32_t);
    return total;
}

std::size_t Model::GetTextureBytes() const
{
    std::set<const Texture*> seen; // materials may share a texture
    std::size_t total = 0;
    for(const auto& mat : mMaterials)
        if(const auto tex = mat.GetAlbedoMap(); tex && seen.insert(tex.get()).second)
            total += tex->ByteSize();
    return total;
}
