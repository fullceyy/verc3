#include "Scene.h"
#include "Exception.h"

#include <glm/gtc/matrix_transform.hpp>

#include <limits>

using namespace VerceScene;

glm::mat4 VerceScene::Translate(const glm::vec3& pOffset)
{
    return glm::translate(glm::mat4(1.f), pOffset);
}

glm::mat4 VerceScene::PlaceOn(const VerceScene::AABB& pB, float pTargetHeight, const glm::vec3& pBase)
{
    constexpr float inf = std::numeric_limits<float>::infinity();
    if(pB.mMin == glm::vec3{inf} || pB.mMax == glm::vec3{-inf})
        throw VerceBase::Exception("Couldn't compute AABB bounds of the Model!");

    // p' = s*p + t
    const float s = pTargetHeight / (pB.mMax.y - pB.mMin.y);
    const glm::vec3 c = 0.5f * (pB.mMin + pB.mMax);
    const glm::vec3 t {pBase.x - s * c.x, pBase.y - s * pB.mMin.y, pBase.z - s * c.z};
    return glm::translate(glm::mat4(1.f), t) * glm::scale(glm::mat4(1.f), glm::vec3(s));
}

VerceScene::Model& Scene::LoadModel(const std::filesystem::path& pPath)
{
    auto& model = *mModels.emplace_back(std::make_unique<VerceScene::Model>(pPath.generic_string()));
    model.Load();
    return model;
}

VerceGL::Texture* Scene::LoadTexture(const std::filesystem::path& pPath)
{
    auto& texture = mTextures.emplace_back(std::make_unique<VerceGL::Texture>(pPath.generic_string()));
    if(texture->GetId() == 0)
        throw VerceBase::Exception("Couldn't load texture " + pPath.generic_string());
    return texture.get();
}

VerceGL::FMesh* Scene::AddMesh(std::unique_ptr<VerceGL::FMesh> pMesh)
{
    mMeshes.push_back(std::move(pMesh));
    return mMeshes.back().get();
}

std::size_t Scene::Add(DrawItem pItem)
{
    mItems.push_back(std::move(pItem));
    return mItems.size() - 1;
}

SceneStats Scene::GetStats() const
{
    SceneStats out;
    for(const auto& model : mModels)
    {
        out.mGeometryBytes += model->GetGeometryBytes();
        out.mTextureBytes += model->GetTextureBytes();
    }
    for(const auto& mesh : mMeshes)
        out.mGeometryBytes += mesh->GetVertexCount() * sizeof(VerceGL::Vertex) + mesh->GetIndicesCount() * sizeof(std::uint32_t);
    for(const auto& texture : mTextures)
        out.mTextureBytes += texture->ByteSize();
    for(const DrawItem& item : mItems)  // triangles drawn per scene pass (a mesh may be used by several items)
        out.mTriangles += item.mModel ? item.mModel->GetTriangleCount() : item.mMesh->GetIndicesCount() / 3;
    return out;
}

void Scene::ApplyLighting(VerceGL::Shader& pShader) const
{
    pShader.Vec4Uniform("uLight", mLight.mPosition);
    pShader.Vec3Uniform("uLightColor", mLight.mColor * mLight.mIntensity);
    pShader.FloatUniform("uAmbient", mLight.mAmbient);
}

void Scene::Draw(VerceGL::Shader& pShader, bool pSkipPlanarReceivers, std::size_t pExcludeItem) const
{
    for(std::size_t i = 0; i < mItems.size(); i++)
    {
        const DrawItem& item = mItems[i];
        if(pSkipPlanarReceivers && item.mPlanarReceiver) // the mirror never renders itself
            continue;
        if(i == pExcludeItem)
            continue;

        pShader.Mat4Uniform("uModel", item.mTransform);
        pShader.Mat3Uniform("uNormalMatrix", glm::transpose(glm::inverse(glm::mat3(item.mTransform))));
        pShader.Vec3Uniform("uTint", item.mTint);
        pShader.FloatUniform("uReflectivity", item.mReflectivity);
        pShader.IntUniform("uPattern", item.mPattern);

        if(item.mModel)
        {
            item.mModel->Render(pShader, item.mReflectivity);
        }
        else
        {
            pShader.Vec3Uniform("uMaterial.albedo", item.mAlbedo);
            if(item.mAlbedoMap)
            {
                item.mAlbedoMap->Bind(0);
                pShader.IntUniform("uAlbedoMap", 0);
            }
            pShader.IntUniform("uHasAlbedoMap", item.mAlbedoMap ? 1 : 0);
            item.mMesh->Render();
        }
    }
}
