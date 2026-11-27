#pragma once

#include "Model.h"
#include "Mesh.h"
#include "Shader.h"
#include "Texture.h"

#include <glm/glm.hpp>

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace VerceScene
{

// Plane n.x + d = 0, n unit length, "above" = the side the camera is expected on.
struct Plane
{
    glm::vec3 mN {0.f, 1.f, 0.f};
    float mD {0.f};
};

// A fixed viewpoint (UI pose buttons). GL right-handed, metres.
struct CameraPose
{
    std::string mName;
    glm::vec3 mPosition;
    glm::vec3 mTarget;
};

// One light per scene. w = 0: directional (xyz = unit direction towards the light, no falloff),
// w = 1: point light at xyz with inverse-square-like falloff.
struct SceneLight
{
    glm::vec4 mPosition {0.f, 1.f, 0.f, 0.f};
    glm::vec3 mColor {1.f, .96f, .9f};
    float mIntensity {1.f};
    float mAmbient {.1f};
};

// One drawable: either a loaded Model (materials from the file) or a primitive mesh (flat albedo,
// optionally multiplied by an albedo texture).
struct DrawItem
{
    std::string mName;
    VerceScene::Model* mModel = nullptr;
    VerceGL::FMesh* mMesh = nullptr;
    glm::mat4 mTransform {1.f};
    glm::vec3 mAlbedo {1.f};                // primitives only; models use their material
    glm::vec3 mTint {1.f};                  // multiplies albedo (models too)
    VerceGL::Texture* mAlbedoMap = nullptr;// primitives only (sRGB, sampled with the mesh UVs)
    float mReflectivity = 0.f;              // 0 = not a reflector; written to the G-buffer
    int mPattern = 0;                       // 0 = flat, 1 = world-space checker (makes stretching visible)
    bool mPlanarReceiver = false;           // the mirror surface itself: skipped in the mirror pass
};

// What the scene costs, for the benchmark report (nominal sizes, see Texture::ByteSize).
struct SceneStats
{
    std::size_t mTriangles {};
    std::size_t mGeometryBytes {};  // vertex + index buffers
    std::size_t mTextureBytes {};   // material and albedo textures incl. mips
};

glm::mat4 Translate(const glm::vec3& pOffset);

// Uniform scale to pTargetHeight, base centred on pBase (the model's lowest point lands at pBase.y).
glm::mat4 PlaceOn(const VerceScene::AABB& pBounds, float pTargetHeight, const glm::vec3& pBase);

// A plain container: owns models, meshes and textures, and draws its items with the scene shader.
// The content is built by the application (see Scenes.h).
class Scene
{
private:
    std::vector<std::unique_ptr<VerceScene::Model>> mModels;
    std::vector<std::unique_ptr<VerceGL::FMesh>> mMeshes;
    std::vector<std::unique_ptr<VerceGL::Texture>> mTextures;
    std::vector<DrawItem> mItems;

    Plane mMirrorPlane;
    SceneLight mLight;
public:
    static constexpr std::size_t kNoItem = static_cast<std::size_t>(-1);

    Scene() = default;
    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;

    VerceScene::Model& LoadModel(const std::filesystem::path& pPath);
    VerceGL::Texture* LoadTexture(const std::filesystem::path& pPath);
    VerceGL::FMesh* AddMesh(std::unique_ptr<VerceGL::FMesh> pMesh);
    std::size_t Add(DrawItem pItem);

    [[nodiscard]] DrawItem& Item(std::size_t pIndex) { return mItems[pIndex]; }
    [[nodiscard]] const DrawItem& Item(std::size_t pIndex) const { return mItems[pIndex]; }

    void SetLight(const SceneLight& pLight) { mLight = pLight; }
    void SetMirrorPlane(const Plane& pPlane) { mMirrorPlane = pPlane; }
    [[nodiscard]] const Plane& GetMirrorPlane() const { return mMirrorPlane; }

    [[nodiscard]] SceneStats GetStats() const;

    // Sets the per-program light uniforms; call once per program that draws the scene.
    void ApplyLighting(VerceGL::Shader& pShader) const;

    // The shader must be bound. pSkipPlanarReceivers: true for the planar mirror pass.
    // pExcludeItem: an item not to draw (an object-centred cube probe never captures its own object).
    void Draw(VerceGL::Shader& pShader, bool pSkipPlanarReceivers, std::size_t pExcludeItem = kNoItem) const;
};

}
