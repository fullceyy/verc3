#pragma once

#include "Scene.h"

#include <filesystem>
#include <optional>
#include <vector>

namespace VerceScene
{

// Shared by every scene: the color seen where there is no geometry (the open sky). Every pass that
// renders the scene from another viewpoint (planar mirror, cube faces) clears to it as well, so a
// reflection of "nothing" matches what the camera itself sees.
inline constexpr glm::vec3 kSkyColor {.30f, .38f, .50f};

enum class SceneId : int
{
    Sponza,     // Crytek Sponza atrium
    Classic     // the small self-built scene of each application (nave / sphere room)
};

[[nodiscard]] const char* SceneName(SceneId pScene);

// The surface a technique makes reflective: a whole draw item, or one material of a model item
// (the Sponza floor is a material of the building, not an object of its own).
struct ReflectorRef
{
    std::size_t mItem = Scene::kNoItem;
    VerceScene::Model* mModel = nullptr;
    int mMaterial = -1;

    [[nodiscard]] bool Valid() const { return mItem != Scene::kNoItem || mModel != nullptr; }
    void SetReflectivity(Scene& pScene, float pReflectivity) const;
};

// A floating sphere (the cube-map reflector) and a red pillar that orbits it: the moving object that
// tells a static probe from a dynamic one, and shows that planar and SSR reflections are dynamic for free.
struct OrbitRig
{
    std::size_t mSphere {};
    std::size_t mPillar {};
    glm::vec3 mSphereCentre {0.f, 1.8f, 0.f};
    float mSphereRadius = 1.f;
    float mPillarOrbitRadius = 3.2f;
    float mPillarCentreY = 1.6f;
    float mOrbitSpeed = .6f;        // rad/s

    // Pillar transform at orbit angle pAngle (radians); angle 0 is the static position (+X side).
    [[nodiscard]] glm::mat4 PillarTransform(float pAngle) const;

    // Places the pillar for scene time pSceneTime (or at angle 0 when it does not orbit).
    void Animate(Scene& pScene, double pSceneTime, bool pOrbits) const;
};

// What a scene builder hands to the application.
struct SceneContent
{
    ReflectorRef mFloor;            // lies on the scene's mirror plane; invalid if the scene has no reflective floor
    std::optional<OrbitRig> mRig;
    std::vector<CameraPose> mPoses; // UI pose buttons; in order they are also the benchmark's camera path
};

// Crytek Sponza (Frank Meinl's model, McGuire archive version), scaled to metres with the ground
// floor on y = 0 (the mirror plane). The floor material is the planar/SSR reflector; the sphere and
// the orbiting pillar stand in the middle of the atrium. Used by all three applications, so their
// benchmarks draw exactly the same geometry.
SceneContent BuildSponza(Scene& pScene, const std::filesystem::path& pAssetRoot);

// Open-air nave: a tiled floor (the planar mirror, y = 0), two rows of stone pillars leading to a
// pedestal with the Erato statue on top. The classic scene of the planar and the SSR application.
SceneContent BuildCathedral(Scene& pScene, const std::filesystem::path& pAssetRoot);

// Walled room (open to the sky) with a floating silver sphere in the middle and a red pillar that
// either stands still or orbits the sphere. The classic scene of the cube-map application.
SceneContent BuildSphereRoom(Scene& pScene, const std::filesystem::path& pAssetRoot);

}
