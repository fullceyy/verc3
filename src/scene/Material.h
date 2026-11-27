#pragma once

#include <glm/glm.hpp>
#include <memory>
#include <string>

#include "Texture.h"

namespace VerceScene
{

// Material answers an important question, how does the surface
// of the model interact with sources of light.
// Material may contain a base color, roughness value, or shininess value
// it may also point to a texture in the files of the model.
class Material
{
private:
    glm::vec3 mAlbedo;
    float mRoughness;
    float mMetallicness;

    std::shared_ptr<VerceGL::Texture> mAlbedoMap;
    std::shared_ptr<VerceGL::Texture> mNormalMap;
    std::shared_ptr<VerceGL::Texture> mHeightMap;

    std::string mName;
    float mReflectivity = -1.f;     // < 0: the draw item's reflectivity applies
public:
    Material(const glm::vec3& pDiffuseAlbedo = glm::vec3(.5f, .5f, .5f), float pRoughness = .15f, float pMetallicness = .9f)
    : mAlbedo(pDiffuseAlbedo), mRoughness(pRoughness), mMetallicness(pMetallicness)
    {
    }

    void SetAlbedoMap(std::shared_ptr<VerceGL::Texture> pTex) { mAlbedoMap = std::move(pTex); }
    void SetNormalMap(std::shared_ptr<VerceGL::Texture> pTex) { mNormalMap = std::move(pTex); }
    void SetHeightMap(std::shared_ptr<VerceGL::Texture> pTex) { mHeightMap = std::move(pTex); }

    void SetName(std::string pName) { mName = std::move(pName); }
    void SetReflectivity(float pReflectivity) { mReflectivity = pReflectivity; }

    const std::string& GetName() const { return mName; }
    inline float GetReflectivity() const { return mReflectivity; }

    auto GetAlbedoMap() const { return mAlbedoMap; }
    auto GetNormalMap() const { return mNormalMap; }
    auto GetHeightMap() const { return mHeightMap; }

    inline glm::vec3 GetAlbedoValue() const { return mAlbedo; }
    inline float GetRoughness() const { return mRoughness; }
    inline float GetMetallicness() const { return mMetallicness; }
};

}
