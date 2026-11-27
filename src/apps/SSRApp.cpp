// Screen-space reflections. Every reflective pixel marches its reflection ray through the depth buffer
// and takes the colour of the first surface it hits. Anything not on screen (the sky above the frame,
// the tops of columns, the backs of objects) cannot be reflected: those pixels keep their unreflected colour.
//   sponza  (default): the atrium floor of Crytek Sponza, view for view comparable with the planar
//                      application, plus the sphere: SSR works on any surface, not just one plane.
//   classic          : the open-air nave of the planar application.

#include "AppBase.h"
#include "SSRPass.h"

#include "imgui.h"

using namespace VerceRender;
using namespace VerceScene;


class SSRApp final : public AppBase
{
private:
    SceneContent mContent;
    SSRPass mSSR;
    float mFloorReflectivity = .5f;
    float mSphereReflectivity = .9f;
    bool mPillarOrbits = true;

    void Update(double pSceneTime) override
    {
        mContent.mFloor.SetReflectivity(mScene, mFloorReflectivity);
        if(mContent.mRig)
        {
            mContent.mRig->Animate(mScene, pSceneTime, mPillarOrbits);
            mScene.Item(mContent.mRig->mSphere).mReflectivity = mSphereReflectivity;
        }
    }

    void AfterGeometry(const FrameContext&) override
    {
        mSSR.Trace(mGBuffer, mEmptyVao);
    }

    void SetupComposite(CompositeInputs& pIn) override
    {
        pIn.mSource = ReflectionSource::SSR;
        pIn.mSSR = &mSSR.GetOutput();
    }

    void DrawTechniqueUI() override
    {
        if(ImGui::CollapsingHeader("Screen-space reflection", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::SliderFloat("Floor reflectivity", &mFloorReflectivity, 0.f, 1.f);
            if(mContent.mRig)
            {
                ImGui::SliderFloat("Sphere reflectivity", &mSphereReflectivity, 0.f, 1.f);
                ImGui::Checkbox("Pillar orbits the sphere", &mPillarOrbits);
            }
            ImGui::TextDisabled("View-space march, 192 steps, 40 m, 0.05 m thickness");
        }
    }

    [[nodiscard]] const char* TechniqueName() const override { return "Screen-space reflection"; }
    [[nodiscard]] std::size_t TechniqueTargetBytes() const override { return mSSR.ByteSize(); }
    [[nodiscard]] std::string TechniqueTargets() const override
    {
        return std::format("trace result {} x {} RGBA16F", mConfig.mRenderWidth, mConfig.mRenderHeight);
    }
public:
    explicit SSRApp(const AppConfig& pConfig = {})
    : AppBase(pConfig, "Screen-space reflection"),
    mContent(pConfig.mScene == SceneId::Sponza ? BuildSponza(mScene, pConfig.mAssetRoot) : BuildCathedral(mScene, pConfig.mAssetRoot)),
    mSSR(pConfig.mRenderWidth, pConfig.mRenderHeight)
    {
        mPoses = mContent.mPoses;
        FinishSetup();
    }
};

int main(int argc, char** argv)
{
    return RunApp<SSRApp>(argc, argv);
}
