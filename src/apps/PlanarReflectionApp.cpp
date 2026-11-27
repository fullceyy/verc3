// Planar reflection. The floor is a mirror plane; the scene is rendered a second time with the camera
// mirrored about it and the near plane replaced by the floor (oblique clipping), and the floor samples
// that image.
//   sponza  (default): the atrium floor of Crytek Sponza mirrors the whole building. The sphere in the
//                      middle stays matte: a curved surface has no single mirror plane.
//   classic          : the open-air nave (tiled floor, pillar rows, Erato on a pedestal).

#include "AppBase.h"
#include "PlanarReflection.h"

#include "imgui.h"

using namespace VerceRender;
using namespace VerceScene;


class PlanarReflectionApp final : public AppBase
{
private:
    SceneContent mContent;
    PlanarReflection mPlanar;
    float mFloorReflectivity = .5f;
    bool mPillarOrbits = true;
    bool mHasReflection = false;

    void Update(double pSceneTime) override
    {
        mContent.mFloor.SetReflectivity(mScene, mFloorReflectivity);
        if(mContent.mRig)
            mContent.mRig->Animate(mScene, pSceneTime, mPillarOrbits);
    }

    void BeforeGeometry(const FrameContext& pFrame) override
    {
        mHasReflection = mPlanar.Render(mScene, mSceneShader, mUniforms, pFrame.mView, pFrame.mProj, pFrame.mEye);
    }

    void SetupComposite(CompositeInputs& pIn) override
    {
        pIn.mSource = mHasReflection ? ReflectionSource::Planar : ReflectionSource::None;
        pIn.mPlanar = &mPlanar.GetColor();
        pIn.mMirrorPlane = mScene.GetMirrorPlane();
    }

    void DrawTechniqueUI() override
    {
        if(ImGui::CollapsingHeader("Planar reflection", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::SliderFloat("Floor reflectivity", &mFloorReflectivity, 0.f, 1.f);
            if(mContent.mRig)
                ImGui::Checkbox("Pillar orbits the sphere", &mPillarOrbits);
            if(!mHasReflection)
                ImGui::TextColored({1.f, .6f, .2f, 1.f}, "Camera is below the mirror plane");
        }
    }

    [[nodiscard]] const char* TechniqueName() const override { return "Planar reflection"; }
    [[nodiscard]] std::size_t TechniqueTargetBytes() const override { return mPlanar.ByteSize(); }
    [[nodiscard]] std::string TechniqueTargets() const override
    {
        return std::format("mirror image {} x {} RGBA16F + depth D32F", mConfig.mRenderWidth, mConfig.mRenderHeight);
    }
public:
    explicit PlanarReflectionApp(const AppConfig& pConfig = {})
    : AppBase(pConfig, "Planar reflection"),
    mContent(pConfig.mScene == SceneId::Sponza ? BuildSponza(mScene, pConfig.mAssetRoot) : BuildCathedral(mScene, pConfig.mAssetRoot)),
    mPlanar(pConfig.mRenderWidth, pConfig.mRenderHeight, kSkyColor)
    {
        // Sponza's floor is part of the building and therefore drawn in the mirror pass as well.
        if(pConfig.mScene == SceneId::Sponza)
            mPlanar.SetClipBias(.01f);
        mPoses = mContent.mPoses;
        FinishSetup();
    }
};

int main(int argc, char** argv)
{
    return RunApp<PlanarReflectionApp>(argc, argv);
}
