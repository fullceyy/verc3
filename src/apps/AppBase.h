#pragma once

#include "Window.h"
#include "Shader.h"
#include "Camera.h"
#include "ImGuiWindow.h"
#include "Exception.h"
#include "GpuMemory.h"

#include "FrameUniforms.h"
#include "Scene.h"
#include "Scenes.h"
#include "GBuffer.h"
#include "CompositePass.h"

#include "Benchmark.h"
#include "GpuTimer.h"

#include <filesystem>
#include <iostream>
#include <memory>
#include <print>
#include <string>
#include <vector>

struct AppConfig
{
    int mRenderWidth = 1600;
    int mRenderHeight = 900;
    bool mVsync = true;
    int mCubeSize = 512;
    std::filesystem::path mAssetRoot = "Assets";

    VerceScene::SceneId mScene = VerceScene::SceneId::Sponza;

    // --benchmark: run the benchmark right away, write the report and exit.
    bool mBenchmark = false;
    double mBenchmarkSeconds = 10.0;
    std::filesystem::path mBenchmarkDir = "Benchmarks";

    // --screenshot: render pose mPose, save the composite as a BMP and exit.
    std::filesystem::path mScreenshot;
    std::size_t mPose = 0;
    int mDebugView = 0;             // VerceRender::DebugView the application starts in

    bool mStaticProbe = false;      // cube-map application: start with the baked probe
    bool mHelp = false;
};

// Command line shared by the three applications; throws VerceBase::Exception on a bad argument.
AppConfig ParseArgs(int pArgc, char** pArgv);
void PrintUsage(const char* pExecutable);

// Everything the three reflection applications share: window, fly camera, ImGui, the scene shader,
// the G-buffer geometry pass, the composite and the benchmark. A frame is
//   BeforeGeometry()  technique pre-passes that render the scene from another viewpoint (planar, cube)
//   G-buffer          the scene from the camera: lit colour, normal + reflectivity, depth
//   AfterGeometry()   passes that work on the G-buffer (SSR)
//   composite         lit colour + reflection, tone map, gamma
// A derived application builds its scene in its constructor and then calls FinishSetup().
class AppBase
{
protected:
    struct FrameContext
    {
        glm::mat4 mView, mProj;
        glm::vec3 mEye;
    };
    
    struct MouseState { glm::vec2 mPos {0.f}; bool mPressedLeft = false; };

    AppConfig mConfig;
    VerceScene::CameraPositioner_FirstPerson mCameraPositioner;
    VerceScene::FinalCamera mCamera {mCameraPositioner};
    MouseState mMouse;

    // Declaration order matters, the window/GL context precedes every GL-owning member.
    VercePlat::Window mWindow;
    VerceBase::UniqueResource<GLuint> mEmptyVao;
    VerceRender::FrameUniforms mUniforms;
    VerceGL::Shader mSceneShader;
    VerceScene::Scene mScene;
    VerceRender::GBuffer mGBuffer;
    VerceRender::CompositePass mComposite;
    std::unique_ptr<VercePlat::ImGuiWindow> mImGui;

    std::vector<VerceScene::CameraPose> mPoses;
    double mSceneTime = 0.0;
    VerceRender::DebugView mDebugView = VerceRender::DebugView::Final;
    float mExposure = 1.f;

    static constexpr float kFovY = 60.f;    // vertical, degrees (Unity's camera FOV is vertical too)
    static constexpr float kNear = .1f;
    static constexpr float kFar = 100.f;

    AppBase(const AppConfig& pConfig, const std::string& pTitle);

    // Call at the end of the derived constructor, once the scene and poses exist.
    void FinishSetup();

    // Per-application hooks.
    virtual void Update(double /*pSceneTime*/) {}
    virtual void BeforeGeometry(const FrameContext& /*pFrame*/) {}
    virtual void AfterGeometry(const FrameContext& /*pFrame*/) {}
    virtual void SetupComposite(VerceRender::CompositeInputs& pInputs) = 0;
    virtual void DrawTechniqueUI() {}
    [[nodiscard]] virtual const char* TechniqueName() const = 0;

    // For the benchmark report: the technique's setting that matters for the numbers ("dynamic probe"),
    // and the render targets only this technique allocates.
    [[nodiscard]] virtual std::string BenchmarkVariant() const { return {}; }
    [[nodiscard]] virtual std::size_t TechniqueTargetBytes() const = 0;
    [[nodiscard]] virtual std::string TechniqueTargets() const = 0;

    [[nodiscard]] glm::mat4 Projection() const;
    void ApplyPose(std::size_t pIndex);
private:
    enum class BenchmarkPhase { Idle, Warmup, Recording };

    static constexpr double kBenchmarkWarmup = 2.0;    // seconds; caches, driver and the GPU counters settle

    bool mAnimate = true;
    bool mShowUI = true;
    double mFrameMsSmoothed = 0.0;      // CPU frame-to-frame time, exponential moving average
    double mGpuMsSmoothed = 0.0;        // GPU time of the render stages, same average

    VerceGL::GpuMemoryProbe mMemoryProbe;
    GpuTimer mGpuTimer;
    Benchmark mBenchmark;
    BenchmarkPhase mBenchmarkPhase = BenchmarkPhase::Idle;
    double mBenchmarkPhaseStart = 0.0;
    bool mBenchmarkSkipFrame = false;   // the next frame time belongs to a frame that is not recorded
    int mBenchmarkGpuLag = 0;           // timer results still belonging to warm-up frames
    float mBenchmarkSecondsUI = 10.f;
    std::string mBenchmarkStatus;

    void InstallCallbacks();
    void RenderFrame();
    void Present();
    void DrawUI();

    void StartBenchmark(double pSeconds);
    void StepBenchmark(double pNow, double pFrameSeconds);
    void FinishBenchmark();
    [[nodiscard]] VerceScene::CameraPose BenchmarkPathAt(double pFraction) const;

    void SaveScreenshot(const std::filesystem::path& pPath) const;
public:
    virtual ~AppBase() = default;

    AppBase(const AppBase&) = delete;
    AppBase& operator=(const AppBase&) = delete;

    void Run();
};

// Shared main(): command line, GLFW lifetime and error reporting around one application.
template<class TApp>
int RunApp(int pArgc, char** pArgv)
{
    AppConfig config;
    try
    {
        config = ParseArgs(pArgc, pArgv);
    }
    catch(const std::exception& err)
    {
        std::println(std::cerr, "{}", err.what());
        PrintUsage(pArgv[0]);
        return 2;
    }
    if(config.mHelp)
    {
        PrintUsage(pArgv[0]);
        return 0;
    }

    if(!glfwInit())
    {
        std::println(std::cerr, "glfwInit() failed");
        return 1;
    }
    int status = 0;
    try
    {
        TApp app(config);
        app.Run();
    }
    catch(const VerceBase::Exception& err)
    {
        std::println(std::cerr, "exception: {}", err);
        status = 1;
    }
    catch(const std::exception& err)
    {
        std::println(std::cerr, "exception: {}", err.what());
        status = 1;
    }
    glfwTerminate();
    return status;
}
