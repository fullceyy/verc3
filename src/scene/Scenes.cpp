#include "Scenes.h"
#include "Primitives.h"

#include "Exception.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

using namespace VerceScene;

namespace
{

// Poly Haven "floor_tiles_06" (CC0), diffuse map. The quad's UVs repeat it every kTileMetres.
constexpr const char* kFloorTexture = "Floor/textures/floor_tiles_06_diff_4k.jpg";
constexpr float kTileMetres = 2.f;

const glm::vec3 kStone {.78f, .74f, .66f};

// Floor quad of half extent pHalf with the tiled texture; MakeFloorQuad's UVs span [0, t] over 2*pHalf.
std::size_t AddTiledFloor(Scene& pScene, const std::filesystem::path& pAssetRoot, float pHalf, float pReflectivity)
{
    VerceGL::FMesh* quad = pScene.AddMesh(VerceScene::MakeFloorQuad(pHalf, 2.f * pHalf / kTileMetres));
    return pScene.Add({.mName = "floor", .mMesh = quad, .mAlbedoMap = pScene.LoadTexture(pAssetRoot / kFloorTexture),
                       .mReflectivity = pReflectivity, .mPlanarReceiver = true});
}

}

const char* VerceScene::SceneName(SceneId pScene)
{
    return pScene == SceneId::Sponza ? "sponza" : "classic";
}

void ReflectorRef::SetReflectivity(Scene& pScene, float pReflectivity) const
{
    if(mModel)
        mModel->SetMaterialReflectivity(mMaterial, pReflectivity);
    else if(mItem != Scene::kNoItem)
        pScene.Item(mItem).mReflectivity = pReflectivity;
}

glm::mat4 OrbitRig::PillarTransform(float pAngle) const
{
    const glm::vec3 p {mSphereCentre.x + mPillarOrbitRadius * std::cos(pAngle), mPillarCentreY, mSphereCentre.z + mPillarOrbitRadius * std::sin(pAngle)};
    return Translate(p);
}

void OrbitRig::Animate(Scene& pScene, double pSceneTime, bool pOrbits) const
{
    pScene.Item(mPillar).mTransform = PillarTransform(pOrbits ? static_cast<float>(pSceneTime) * mOrbitSpeed : 0.f);
}

SceneContent VerceScene::BuildSponza(Scene& pScene, const std::filesystem::path& pAssetRoot)
{
    // The OBJ is in centimetres; its ground floor is one flat quad pair at y = -2.5062.
    constexpr float kScale = .01f;
    constexpr float kFloorY = -2.5062f;

    SceneContent out;

    VerceScene::Model& sponza = pScene.LoadModel(pAssetRoot / "sponza/sponza.obj");
    const glm::mat4 transform = glm::translate(glm::mat4(1.f), {0.f, -kFloorY * kScale, 0.f}) * glm::scale(glm::mat4(1.f), glm::vec3(kScale));
    const std::size_t building = pScene.Add({.mName = "sponza", .mModel = &sponza, .mTransform = transform});

    // The "floor" material covers the ground floor (on the mirror plane) and the gallery floor one
    // storey up (reflective for SSR; the planar composite only accepts pixels on the plane).
    const int floor = sponza.FindMaterial("floor");
    if(floor < 0)
        throw VerceBase::Exception("sponza.obj has no material called 'floor'");
    out.mFloor = {.mItem = building, .mModel = &sponza, .mMaterial = floor};
    out.mFloor.SetReflectivity(pScene, .5f);
    pScene.SetMirrorPlane({{0.f, 1.f, 0.f}, 0.f});

    // The atrium is open between the column rows: x in [-10, 9], z in [-2, 1.4] at ground level.
    OrbitRig rig;
    rig.mSphereCentre = {-.5f, 1.4f, -.3f};
    rig.mSphereRadius = .6f;
    rig.mPillarOrbitRadius = 1.25f;
    rig.mPillarCentreY = 1.2f;

    VerceGL::FMesh* sphere = pScene.AddMesh(VerceScene::MakeSphere(rig.mSphereRadius, 48, 96));
    rig.mSphere = pScene.Add({.mName = "sphere", .mMesh = sphere, .mTransform = Translate(rig.mSphereCentre), .mAlbedo = glm::vec3(.6f)});

    VerceGL::FMesh* pillar = pScene.AddMesh(VerceScene::MakeBox({.15f, rig.mPillarCentreY, .15f}));
    rig.mPillar = pScene.Add({.mName = "pillar", .mMesh = pillar, .mTransform = rig.PillarTransform(0.f), .mAlbedo = {.85f, .12f, .08f}});
    out.mRig = rig;

    // The sun through the open roof. The renderer has no shadows, so the arcades are lit as well.
    pScene.SetLight({.mPosition = glm::vec4(glm::normalize(glm::vec3(.25f, 1.f, .35f)), 0.f),
                     .mColor = {1.f, .95f, .85f}, .mIntensity = 1.6f, .mAmbient = .22f});

    out.mPoses =
    {
        {"atrium",  {-11.f, 1.7f, -.3f}, {0.f, 1.4f, -.3f}},
        {"grazing", {-5.5f, .35f, .6f},  {-.5f, .9f, -.3f}},
        {"sphere",  {-2.6f, 1.5f, .9f},  {-.5f, 1.4f, -.3f}},
        {"above",   {4.f, 6.5f, -.3f},   {-.5f, .5f, -.3f}},
    };
    return out;
}

SceneContent VerceScene::BuildCathedral(Scene& pScene, const std::filesystem::path& pAssetRoot)
{
    constexpr float kFloorHalf = 16.f;
    constexpr float kNaveHalfWidth = 3.f;          // pillar rows at x = +-3
    constexpr float kPillarSpacing = 4.f;
    constexpr int kPillarsPerRow = 4;              // z = 6, 2, -2, -6
    constexpr float kPedestalZ = -10.f;
    constexpr glm::vec3 kPedestalHalf {1.f, .6f, 1.f};

    SceneContent out;
    out.mFloor = {.mItem = AddTiledFloor(pScene, pAssetRoot, kFloorHalf, .5f)};
    pScene.SetMirrorPlane({{0.f, 1.f, 0.f}, 0.f});

    // Pillars: plinth, shaft, capital (5.8 m tall).
    VerceGL::FMesh* plinth = pScene.AddMesh(VerceScene::MakeBox({.45f, .15f, .45f}));
    VerceGL::FMesh* shaft = pScene.AddMesh(VerceScene::MakeBox({.3f, 2.6f, .3f}));
    for(int side = -1; side <= 1; side += 2)
        for(int i = 0; i < kPillarsPerRow; i++)
        {
            const float x = static_cast<float>(side) * kNaveHalfWidth;
            const float z = 6.f - kPillarSpacing * static_cast<float>(i);
            pScene.Add({.mName = "pillar_plinth",  .mMesh = plinth, .mTransform = Translate({x, .15f, z}), .mAlbedo = kStone});
            pScene.Add({.mName = "pillar_shaft",   .mMesh = shaft,  .mTransform = Translate({x, 2.9f, z}), .mAlbedo = kStone});
            pScene.Add({.mName = "pillar_capital", .mMesh = plinth, .mTransform = Translate({x, 5.65f, z}), .mAlbedo = kStone});
        }

    // Pedestal (a box) with the statue standing on its top face.
    VerceGL::FMesh* pedestal = pScene.AddMesh(VerceScene::MakeBox(kPedestalHalf));
    pScene.Add({.mName = "pedestal", .mMesh = pedestal, .mTransform = Translate({0.f, kPedestalHalf.y, kPedestalZ}), .mAlbedo = kStone * .9f});

    VerceScene::Model& erato = pScene.LoadModel(pAssetRoot / "erato/erato.obj");
    pScene.Add({.mName = "erato", .mModel = &erato, .mTransform = PlaceOn(erato.GetAABB(), 2.2f, {0.f, 2.f * kPedestalHalf.y, kPedestalZ})});

    // Open air: a sun, no falloff.
    pScene.SetLight({.mPosition = glm::vec4(glm::normalize(glm::vec3(.4f, 1.f, .6f)), 0.f),
                     .mColor = {1.f, .95f, .85f}, .mIntensity = 2.2f, .mAmbient = .18f});

    out.mPoses =
    {
        {"nave",    {0.f, 1.7f, 11.f},  {0.f, 1.8f, -10.f}},
        {"grazing", {1.5f, .45f, 8.f},  {-.3f, 1.2f, -10.f}},
        {"aisle",   {-6.5f, 2.5f, 3.f}, {0.f, 1.f, -6.f}},
    };
    return out;
}

SceneContent VerceScene::BuildSphereRoom(Scene& pScene, const std::filesystem::path& pAssetRoot)
{
    constexpr float kRoomHalf = 6.f;     // interior x, z in [-6, 6]
    constexpr float kRoomHeight = 4.f;
    constexpr float kWall = .1f;

    SceneContent out;
    OrbitRig rig;
    AddTiledFloor(pScene, pAssetRoot, kRoomHalf, 0.f); // the floor is not a reflector here: only the sphere is

    // Four walls, each its own colour with a checker, so it is obvious which one the sphere shows.
    VerceGL::FMesh* wallX = pScene.AddMesh(VerceScene::MakeBox({kWall * .5f, kRoomHeight * .5f, kRoomHalf + kWall}));
    VerceGL::FMesh* wallZ = pScene.AddMesh(VerceScene::MakeBox({kRoomHalf + kWall, kRoomHeight * .5f, kWall * .5f}));
    const float off = kRoomHalf + kWall * .5f, y = kRoomHeight * .5f;
    pScene.Add({.mName = "wall_north", .mMesh = wallZ, .mTransform = Translate({0.f, y, -off}), .mAlbedo = {.45f, .55f, .8f},  .mPattern = 1});
    pScene.Add({.mName = "wall_south", .mMesh = wallZ, .mTransform = Translate({0.f, y,  off}), .mAlbedo = {.8f, .45f, .4f},   .mPattern = 1});
    pScene.Add({.mName = "wall_west",  .mMesh = wallX, .mTransform = Translate({-off, y, 0.f}), .mAlbedo = {.45f, .75f, .45f}, .mPattern = 1});
    pScene.Add({.mName = "wall_east",  .mMesh = wallX, .mTransform = Translate({ off, y, 0.f}), .mAlbedo = {.8f, .75f, .55f},  .mPattern = 1});

    // A static landmark in a corner.
    VerceScene::Model& erato = pScene.LoadModel(pAssetRoot / "erato/erato.obj");
    pScene.Add({.mName = "erato", .mModel = &erato, .mTransform = PlaceOn(erato.GetAABB(), 2.f, {-4.f, 0.f, -4.f})});

    // The reflector: a floating silver sphere.
    VerceGL::FMesh* sphere = pScene.AddMesh(VerceScene::MakeSphere(rig.mSphereRadius, 48, 96));
    rig.mSphere = pScene.Add({.mName = "sphere", .mMesh = sphere, .mTransform = Translate(rig.mSphereCentre),
                              .mAlbedo = glm::vec3(.6f), .mReflectivity = .9f});

    // The dynamic object.
    VerceGL::FMesh* pillar = pScene.AddMesh(VerceScene::MakeBox({.3f, 1.6f, .3f}));
    rig.mPillar = pScene.Add({.mName = "pillar", .mMesh = pillar, .mTransform = rig.PillarTransform(0.f), .mAlbedo = {.85f, .12f, .08f}});
    out.mRig = rig;

    pScene.SetLight({.mPosition = {0.f, 3.8f, 2.5f, 1.f}, .mColor = {1.f, .96f, .9f}, .mIntensity = 7.f, .mAmbient = .08f});

    out.mPoses =
    {
        {"front", {0.f, 2.f, 5.5f},  {0.f, 1.8f, 0.f}},
        {"low",   {3.5f, .8f, 4.f},  {0.f, 1.8f, 0.f}},
        {"above", {0.f, 3.8f, 3.2f}, {0.f, 1.5f, 0.f}},
    };
    return out;
}
