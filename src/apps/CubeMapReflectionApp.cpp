// Cube-map (environment map) reflection: a floating silver sphere. A probe at the sphere's centre
// renders its surroundings into a cube map (without the sphere itself), and the sphere looks the
// reflection direction up in it.
//   Static probe : baked once. When the pillar orbits, the sphere keeps showing it where it was baked.
//   Dynamic probe: re-rendered every frame, so the reflection follows the pillar (6 extra scene renders).
// Scenes:
//   sponza  (default): the sphere floats in the atrium of Crytek Sponza and reflects the whole building.
//   classic          : a walled room with four differently coloured walls.

#include "AppBase.h"
#include "CubeProbe.h"

#include "imgui.h"

using namespace VerceRender;
using namespace VerceScene;


class CubeMapReflectionApp final : public AppBase
{
private:
    SceneContent mContent;
    CubeProbe mProbe;
    CubeUpdateMode mMode;
    bool mPillarOrbits = true;
    float mSphereReflectivity = .9f;

    void Update(double pSceneTime) override
    {
        mContent.mRig->Animate(mScene, pSceneTime, mPillarOrbits);
        mScene.Item(mContent.mRig->mSphere).mReflectivity = mSphereReflectivity;
    }

    void BeforeGeometry(const FrameContext&) override
    {
        mProbe.Update(mScene, mSceneShader, mUniforms, mMode);
    }

    void SetupComposite(CompositeInputs& pIn) override
    {
        pIn.mSource = ReflectionSource::Cube;
        pIn.mCube = &mProbe.GetColor();
    }

    void DrawTechniqueUI() override
    {
        if(ImGui::CollapsingHeader("Cube-map reflection", ImGuiTreeNodeFlags_DefaultOpen))
        {
            int mode = static_cast<int>(mMode);
            ImGui::RadioButton("Static probe (baked once)", &mode, static_cast<int>(CubeUpdateMode::Static));
            ImGui::RadioButton("Dynamic probe (every frame)", &mode, static_cast<int>(CubeUpdateMode::Dynamic));
            mMode = static_cast<CubeUpdateMode>(mode);

            if(mMode == CubeUpdateMode::Static && ImGui::Button("Re-bake static probe now"))
                mProbe.Invalidate();

            ImGui::Checkbox("Pillar orbits the sphere", &mPillarOrbits);
            ImGui::SliderFloat("Sphere reflectivity", &mSphereReflectivity, 0.f, 1.f);
        }
    }

    [[nodiscard]] const char* TechniqueName() const override { return "Cube-map reflection"; }
    [[nodiscard]] std::string BenchmarkVariant() const override
    {
        return mMode == CubeUpdateMode::Static ? "static probe" : "dynamic probe";
    }
    [[nodiscard]] std::size_t TechniqueTargetBytes() const override { return mProbe.ByteSize(); }
    [[nodiscard]] std::string TechniqueTargets() const override
    {
        return std::format("cube map 6 x {0} x {0} RGBA16F with mips + face depth D32F", mConfig.mCubeSize);
    }
public:
    explicit CubeMapReflectionApp(const AppConfig& pConfig = {})
    : AppBase(pConfig, "Cube-map reflection"),
    mContent(pConfig.mScene == SceneId::Sponza ? BuildSponza(mScene, pConfig.mAssetRoot) : BuildSphereRoom(mScene, pConfig.mAssetRoot)),
    mProbe(pConfig.mCubeSize, mContent.mRig.value().mSphereCentre, mContent.mRig.value().mSphere, kSkyColor),
    mMode(pConfig.mStaticProbe ? CubeUpdateMode::Static : CubeUpdateMode::Dynamic)
    {
        // Only the sphere reflects here: a direction-only lookup is wrong for a large flat floor.
        mContent.mFloor.SetReflectivity(mScene, 0.f);
        mPoses = mContent.mPoses;
        FinishSetup();
    }
};

int main(int argc, char** argv)
{
    return RunApp<CubeMapReflectionApp>(argc, argv);
}
