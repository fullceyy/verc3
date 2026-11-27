#include "AppBase.h"

#include "imgui.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <format>
#include <fstream>
#include <numeric>
#include <string_view>

using namespace VerceRender;
using namespace VerceScene;


namespace
{

// Window = render resolution scaled to fit the monitor; rendering itself always happens at the
// requested resolution (off-screen) and is blitted to the window.
glm::ivec2 WindowSize(int pW, int pH)
{
    float scale = 1.f;
    if(const GLFWvidmode* mode = glfwGetVideoMode(glfwGetPrimaryMonitor()))
        scale = std::min({1.f, .9f * static_cast<float>(mode->width) / static_cast<float>(pW),
                               .85f * static_cast<float>(mode->height) / static_cast<float>(pH)});
    return {std::max(1, static_cast<int>(static_cast<float>(pW) * scale)), std::max(1, static_cast<int>(static_cast<float>(pH) * scale))};
}

template<class T>
T ParseNumber(std::string_view pOption, std::string_view pText, T pMin, T pMax)
{
    T value {};
    const auto [end, error] = std::from_chars(pText.data(), pText.data() + pText.size(), value);
    if(error != std::errc {} || end != pText.data() + pText.size() || value < pMin || value > pMax)
        throw VerceBase::Exception(std::format("{}: '{}' is not a number in [{}, {}]", pOption, pText, pMin, pMax));
    return value;
}

// Uniform Catmull-Rom through p1..p2 (p0, p3 are the neighbours); passes through the key points.
glm::vec3 CatmullRom(const glm::vec3& p0, const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3, float t)
{
    const float t2 = t * t, t3 = t2 * t;
    return .5f * ((2.f * p1) + (p2 - p0) * t + (2.f * p0 - 5.f * p1 + 4.f * p2 - p3) * t2 + (3.f * p1 - p0 - 3.f * p2 + p3) * t3);
}

}

AppConfig ParseArgs(int pArgc, char** pArgv)
{
    AppConfig config;
    for(int i = 1; i < pArgc; i++)
    {
        const std::string_view arg = pArgv[i];
        const auto hasValue = [&] { return i + 1 < pArgc && pArgv[i + 1][0] != '-'; };
        const auto value = [&]() -> std::string_view
        {
            if(i + 1 >= pArgc)
                throw VerceBase::Exception(std::format("{} needs a value", arg));
            return pArgv[++i];
        };

        if(arg == "--help" || arg == "-h")
            config.mHelp = true;
        else if(arg == "--scene")
        {
            const std::string_view scene = value();
            if(scene == "sponza")
                config.mScene = VerceScene::SceneId::Sponza;
            else if(scene == "classic")
                config.mScene = VerceScene::SceneId::Classic;
            else
                throw VerceBase::Exception(std::format("--scene: unknown scene '{}' (sponza, classic)", scene));
        }
        else if(arg == "--benchmark")
        {
            config.mBenchmark = true;
            if(hasValue())
                config.mBenchmarkSeconds = ParseNumber<double>(arg, value(), 1.0, 600.0);
        }
        else if(arg == "--out")
            config.mBenchmarkDir = value();
        else if(arg == "--screenshot")
            config.mScreenshot = value();
        else if(arg == "--pose")
            config.mPose = ParseNumber<std::size_t>(arg, value(), 1, 9) - 1;
        else if(arg == "--debug-view")
            config.mDebugView = ParseNumber<int>(arg, value(), 0, static_cast<int>(VerceRender::DebugView::Count) - 1);
        else if(arg == "--width")
            config.mRenderWidth = ParseNumber<int>(arg, value(), 16, 7680);
        else if(arg == "--height")
            config.mRenderHeight = ParseNumber<int>(arg, value(), 16, 4320);
        else if(arg == "--cube-size")
            config.mCubeSize = ParseNumber<int>(arg, value(), 16, 4096);
        else if(arg == "--static-probe")
            config.mStaticProbe = true;
        else
            throw VerceBase::Exception(std::format("unknown argument '{}'", arg));
    }
    return config;
}

void PrintUsage(const char* pExecutable)
{
    std::println("usage: {} [options]\n"
                 "  --scene sponza|classic   scene to load (default: sponza)\n"
                 "  --benchmark [seconds]    run the benchmark (default 10 s), write the report, exit\n"
                 "  --out <directory>        where benchmark reports go (default: Benchmarks)\n"
                 "  --screenshot <file.bmp>  save the image of one pose and exit\n"
                 "  --pose <n>               pose for --screenshot, 1-based (default: 1)\n"
                 "  --debug-view <n>         0 final, 1 lit only, 2 reflection only, 3 reflectivity mask, 4 normals\n"
                 "  --width <px> --height <px>   render resolution (default: 1600 x 900)\n"
                 "  --cube-size <px>         cube-map face size (default: 512)\n"
                 "  --static-probe           cube-map application: baked probe instead of a dynamic one",
                 pExecutable);
}

AppBase::AppBase(const AppConfig& pConfig, const std::string& pTitle)
: mConfig(pConfig),
mWindow(static_cast<std::uint32_t>(WindowSize(pConfig.mRenderWidth, pConfig.mRenderHeight).x),
        static_cast<std::uint32_t>(WindowSize(pConfig.mRenderWidth, pConfig.mRenderHeight).y),
        std::format("{} ({}x{})", pTitle, pConfig.mRenderWidth, pConfig.mRenderHeight)),
mEmptyVao(0u, [](auto b) { glDeleteVertexArrays(1, &b); }),
mSceneShader("Shaders/scene.vert", "Shaders/scene.frag"),
mGBuffer(pConfig.mRenderWidth, pConfig.mRenderHeight),
mComposite(pConfig.mRenderWidth, pConfig.mRenderHeight)
{
    mDebugView = static_cast<DebugView>(pConfig.mDebugView);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);    // filter across cube faces (no seams at face edges)
    glDisable(GL_CULL_FACE);                    // thin walls + mirrored winding; see PlanarReflection::Render
    glfwSwapInterval(mConfig.mVsync ? 1 : 0);
    glCreateVertexArrays(1, &mEmptyVao);

    InstallCallbacks();
    mImGui = std::make_unique<VercePlat::ImGuiWindow>(mWindow.Get()); // after our callbacks: the backend chains to them

    std::println("GL_RENDERER: {}\nGL_VERSION: {}", reinterpret_cast<const char*>(glGetString(GL_RENDERER)),
                 reinterpret_cast<const char*>(glGetString(GL_VERSION)));
}

void AppBase::FinishSetup()
{
    mScene.ApplyLighting(mSceneShader);
    if(!mPoses.empty())
        ApplyPose(0);
}

void AppBase::InstallCallbacks()
{
    GLFWwindow* w = mWindow.Get();
    glfwSetWindowUserPointer(w, this);

    glfwSetKeyCallback(w, [](GLFWwindow* pW, int key, int, int action, int)
    {
        auto* app = static_cast<AppBase*>(glfwGetWindowUserPointer(pW));
        if(ImGui::GetCurrentContext() && ImGui::GetIO().WantCaptureKeyboard)
            return;
        const bool pressed = action != GLFW_RELEASE;
        auto& m = app->mCameraPositioner.movement_;
        switch(key)
        {
            case GLFW_KEY_ESCAPE:       if(pressed) glfwSetWindowShouldClose(pW, GLFW_TRUE); break;
            case GLFW_KEY_W:            m.mFrw   = pressed; break;
            case GLFW_KEY_S:            m.mBkw   = pressed; break;
            case GLFW_KEY_A:            m.mLeft  = pressed; break;
            case GLFW_KEY_D:            m.mRight = pressed; break;
            case GLFW_KEY_SPACE:        m.mUp    = pressed; break;
            case GLFW_KEY_LEFT_CONTROL: m.mDown  = pressed; break;
            case GLFW_KEY_LEFT_SHIFT:   m.mFast  = pressed; break;
            case GLFW_KEY_F1:           if(action == GLFW_PRESS) app->mShowUI = !app->mShowUI; break;
            case GLFW_KEY_P:
                if(action == GLFW_PRESS)
                {
                    const glm::vec3 p = app->mCameraPositioner.GetPosition();
                    const glm::vec3 t = p + app->mCameraPositioner.GetForward() * 3.f;
                    std::println("pose: {{\"name\", {{{:.3f}f, {:.3f}f, {:.3f}f}}, {{{:.3f}f, {:.3f}f, {:.3f}f}}}},", p.x, p.y, p.z, t.x, t.y, t.z);
                }
                break;
            default:
                if(action == GLFW_PRESS && key >= GLFW_KEY_1 && key <= GLFW_KEY_9)
                {
                    const auto index = static_cast<std::size_t>(key - GLFW_KEY_1);
                    if(index < app->mPoses.size())
                        app->ApplyPose(index);
                }
                break;
        }
    });

    glfwSetCursorPosCallback(w, [](GLFWwindow* pW, double x, double y)
    {
        auto* app = static_cast<AppBase*>(glfwGetWindowUserPointer(pW));
        int width, height;
        glfwGetWindowSize(pW, &width, &height); // cursor positions are in screen coordinates, not pixels
        app->mMouse.mPos = {static_cast<float>(x / width), static_cast<float>(y / height)};
    });

    glfwSetMouseButtonCallback(w, [](GLFWwindow* pW, int button, int action, int)
    {
        auto* app = static_cast<AppBase*>(glfwGetWindowUserPointer(pW));
        if(button != GLFW_MOUSE_BUTTON_LEFT)
            return;
        if(action == GLFW_PRESS && ImGui::GetCurrentContext() && ImGui::GetIO().WantCaptureMouse)
            return;
        app->mMouse.mPressedLeft = action == GLFW_PRESS;
    });
}

glm::mat4 AppBase::Projection() const
{
    const float aspect = static_cast<float>(mConfig.mRenderWidth) / static_cast<float>(mConfig.mRenderHeight);
    return glm::perspective(glm::radians(kFovY), aspect, kNear, kFar);
}

void AppBase::ApplyPose(std::size_t pIndex)
{
    const CameraPose& p = mPoses[pIndex];
    mCameraPositioner.SetLookAt(p.mPosition, p.mTarget);
    mCameraPositioner.ResetMouseRotation(mMouse.mPos);
}

void AppBase::RenderFrame()
{
    using enum FrameStage;
    const FrameContext frame {mCamera.GetViewMatrix(), Projection(), mCamera.GetPosition()};
    const float w = static_cast<float>(mConfig.mRenderWidth);
    const float h = static_cast<float>(mConfig.mRenderHeight);

    mUniforms.UploadFrame({frame.mView, frame.mProj, glm::inverse(frame.mView), glm::inverse(frame.mProj),
                           {w, h, 1.f / w, 1.f / h}, {kNear, kFar, static_cast<float>(mSceneTime), 0.f}});

    // 1. Technique pre-passes (the scene from other viewpoints).
    mGpuTimer.Begin(ReflectionPrePass);
    BeforeGeometry(frame);
    mGpuTimer.End();

    // 2. Geometry pass from the camera.
    mGpuTimer.Begin(Geometry);
    mGBuffer.BeginPass(kSkyColor);
    mUniforms.UploadPass(frame.mView, frame.mProj, frame.mEye);
    mSceneShader.Bind();
    mScene.Draw(mSceneShader, false);
    mGpuTimer.End();

    // 3. Screen-space passes.
    mGpuTimer.Begin(ScreenSpace);
    AfterGeometry(frame);
    mGpuTimer.End();

    // 4. Resolve.
    mGpuTimer.Begin(Composite);
    CompositeInputs in;
    SetupComposite(in);
    in.mDebugView = mDebugView;
    in.mExposure = mExposure;
    mComposite.Run(in, mGBuffer, mEmptyVao);
    mGpuTimer.End();

    mGpuTimer.EndFrame();
}

void AppBase::Present()
{
    int fbW = 0, fbH = 0;
    glfwGetFramebufferSize(mWindow.Get(), &fbW, &fbH);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, fbW, fbH);
    glBlitNamedFramebuffer(mComposite.GetFramebuffer().GetId(), 0,
                           0, 0, mConfig.mRenderWidth, mConfig.mRenderHeight,
                           0, 0, fbW, fbH, GL_COLOR_BUFFER_BIT, GL_LINEAR);
}

void AppBase::DrawUI()
{
    mImGui->RenderStart();

    if(!mShowUI)
    {
        mImGui->RenderStop();
        return;
    }

    ImGui::SetNextWindowPos({10.f, 10.f}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize({360.f, 0.f}, ImGuiCond_FirstUseEver);
    ImGui::Begin(TechniqueName());
    ImGui::TextDisabled("WASD + Space/Ctrl move, drag to look, F1 hides");
    ImGui::Text("%.0f fps  (%.2f ms, GPU %.2f ms)", mFrameMsSmoothed > 0.0 ? 1000.0 / mFrameMsSmoothed : 0.0, mFrameMsSmoothed, mGpuMsSmoothed);
    ImGui::SameLine();
    if(ImGui::Checkbox("VSync", &mConfig.mVsync))
        glfwSwapInterval(mConfig.mVsync ? 1 : 0);

    DrawTechniqueUI();

    if(ImGui::CollapsingHeader("View", ImGuiTreeNodeFlags_DefaultOpen))
    {
        int view = static_cast<int>(mDebugView);
        if(ImGui::Combo("Debug view", &view, kDebugViewLabels, static_cast<int>(DebugView::Count)))
            mDebugView = static_cast<DebugView>(view);
        ImGui::SliderFloat("Exposure", &mExposure, .1f, 4.f);
        ImGui::Checkbox("Animate", &mAnimate);
        for(std::size_t i = 0; i < mPoses.size(); i++)
        {
            if(i > 0)
                ImGui::SameLine();
            if(ImGui::Button(std::format("{} ({})", mPoses[i].mName, i + 1).c_str()))
                ApplyPose(i);
        }
        ImGui::TextDisabled("P prints the current pose");
    }

    if(ImGui::CollapsingHeader("Benchmark", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::SliderFloat("Seconds", &mBenchmarkSecondsUI, 5.f, 60.f, "%.0f");
        if(ImGui::Button("Run benchmark"))
            StartBenchmark(static_cast<double>(mBenchmarkSecondsUI));
        ImGui::TextDisabled("Flies the camera through the poses with VSync off\nand writes peak/low FPS, render time and VRAM.");
        if(!mBenchmarkStatus.empty())
            ImGui::TextWrapped("%s", mBenchmarkStatus.c_str());
    }
    ImGui::End();
    mImGui->RenderStop();
}

// The benchmark's camera: a closed loop through the poses, in order, at constant time per segment.
CameraPose AppBase::BenchmarkPathAt(double pFraction) const
{
    const std::size_t n = mPoses.size();
    if(n == 1)
        return mPoses[0];

    const double scaled = (pFraction - std::floor(pFraction)) * static_cast<double>(n);
    const auto segment = std::min(static_cast<std::size_t>(scaled), n - 1);
    const auto t = static_cast<float>(scaled - static_cast<double>(segment));
    const CameraPose& p0 = mPoses[(segment + n - 1) % n];
    const CameraPose& p1 = mPoses[segment];
    const CameraPose& p2 = mPoses[(segment + 1) % n];
    const CameraPose& p3 = mPoses[(segment + 2) % n];
    return {"path", CatmullRom(p0.mPosition, p1.mPosition, p2.mPosition, p3.mPosition, t),
                    CatmullRom(p0.mTarget, p1.mTarget, p2.mTarget, p3.mTarget, t)};
}

void AppBase::StartBenchmark(double pSeconds)
{
    if(mPoses.empty() || mBenchmarkPhase != BenchmarkPhase::Idle)
        return;
    mConfig.mBenchmarkSeconds = pSeconds;
    mBenchmark.Reset();
    mBenchmarkPhase = BenchmarkPhase::Warmup;
    mBenchmarkPhaseStart = glfwGetTime();
    glfwSwapInterval(0);    // measure the renderer, not the display's refresh rate
    std::println("Benchmark: {:.1f} s warm-up, {:.1f} s recording...", kBenchmarkWarmup, pSeconds);
}

// Drives the camera and the scene time from the benchmark clock, so every technique renders the same
// views of the same animation, and records the time of the frame that just ended.
void AppBase::StepBenchmark(double pNow, double pFrameSeconds)
{
    double elapsed = pNow - mBenchmarkPhaseStart;

    if(mBenchmarkPhase == BenchmarkPhase::Warmup)
    {
        if(elapsed >= kBenchmarkWarmup)
        {
            // Memory is sampled here and after the last frame, never inside a recorded frame: reading
            // the counters takes long enough to show up as the slowest frame.
            mBenchmark.AddMemory(mMemoryProbe.Sample());
            mBenchmarkPhase = BenchmarkPhase::Recording;
            mBenchmarkPhaseStart = glfwGetTime();
            mBenchmarkSkipFrame = true;
            mBenchmarkGpuLag = GpuTimer::kLatency;
        }
        elapsed = 0.0;
    }
    else
    {
        if(mBenchmarkSkipFrame)
            mBenchmarkSkipFrame = false;
        else
            mBenchmark.AddFrame(pFrameSeconds * 1000.0);

        if(elapsed >= mConfig.mBenchmarkSeconds)
        {
            FinishBenchmark();
            return;
        }
    }

    const CameraPose pose = BenchmarkPathAt(elapsed / mConfig.mBenchmarkSeconds);
    mCameraPositioner.SetLookAt(pose.mPosition, pose.mTarget);
    mSceneTime = elapsed;
}

void AppBase::FinishBenchmark()
{
    mBenchmark.AddMemory(mMemoryProbe.Sample());
    mBenchmarkPhase = BenchmarkPhase::Idle;
    glfwSwapInterval(mConfig.mVsync ? 1 : 0);

    const SceneStats stats = mScene.GetStats();
    const BenchmarkInfo info
    {
        .mTechnique = TechniqueName(),
        .mVariant = BenchmarkVariant(),
        .mScene = SceneName(mConfig.mScene),
        .mRenderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER)),
        .mGLVersion = reinterpret_cast<const char*>(glGetString(GL_VERSION)),
        .mWidth = mConfig.mRenderWidth,
        .mHeight = mConfig.mRenderHeight,
        .mWarmupSeconds = kBenchmarkWarmup,
        .mTriangles = stats.mTriangles,
        .mGeometryBytes = stats.mGeometryBytes,
        .mSceneTextureBytes = stats.mTextureBytes,
        .mSharedTargetBytes = mGBuffer.ByteSize() + mComposite.ByteSize(),
        .mTechniqueTargetBytes = TechniqueTargetBytes(),
        .mTechniqueTargets = TechniqueTargets(),
    };

    try
    {
        const std::filesystem::path path = mBenchmark.Write(info, mConfig.mBenchmarkDir);
        std::println("{}\nBenchmark report written to {}", mBenchmark.Report(info), path.generic_string());
        mBenchmarkStatus = "Report: " + path.generic_string();
    }
    catch(const std::exception& err)
    {
        std::println(std::cerr, "{}", err.what());
        mBenchmarkStatus = err.what();
    }

    if(mConfig.mBenchmark)
        glfwSetWindowShouldClose(mWindow.Get(), GLFW_TRUE);
    else
        ApplyPose(0);
}

// 24-bit BMP of the composite target (render resolution, no UI). BMP rows run bottom-up, like GL's.
void AppBase::SaveScreenshot(const std::filesystem::path& pPath) const
{
    const int w = mConfig.mRenderWidth, h = mConfig.mRenderHeight;
    const std::size_t stride = (static_cast<std::size_t>(w) * 3 + 3) & ~std::size_t {3};
    std::vector<unsigned char> pixels(stride * static_cast<std::size_t>(h));

    glBindFramebuffer(GL_READ_FRAMEBUFFER, mComposite.GetFramebuffer().GetId());
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadPixels(0, 0, w, h, GL_BGR, GL_UNSIGNED_BYTE, pixels.data());
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);

    unsigned char header[54] {};
    const auto put32 = [&header](std::size_t pOffset, std::uint32_t pValue) { std::memcpy(header + pOffset, &pValue, 4); };
    header[0] = 'B'; header[1] = 'M';
    put32(2, static_cast<std::uint32_t>(sizeof(header) + pixels.size()));
    put32(10, sizeof(header));
    put32(14, 40);
    put32(18, static_cast<std::uint32_t>(w));
    put32(22, static_cast<std::uint32_t>(h));
    header[26] = 1; header[28] = 24;
    put32(34, static_cast<std::uint32_t>(pixels.size()));

    if(pPath.has_parent_path())
        std::filesystem::create_directories(pPath.parent_path());
    std::ofstream file(pPath, std::ios::binary | std::ios::trunc);
    if(!file)
        throw VerceBase::Exception("Couldn't write screenshot " + pPath.generic_string());
    file.write(reinterpret_cast<const char*>(header), sizeof(header));
    file.write(reinterpret_cast<const char*>(pixels.data()), static_cast<std::streamsize>(pixels.size()));
    std::println("Screenshot written to {}", pPath.generic_string());
}

void AppBase::Run()
{
    if(!mConfig.mScreenshot.empty())
    {
        // A few frames, so a probe baked on the first one and the image on screen agree.
        if(!mPoses.empty())
            ApplyPose(std::min(mConfig.mPose, mPoses.size() - 1));
        for(int i = 0; i < 3; i++)
        {
            Update(mSceneTime);
            RenderFrame();
            Present();
            glfwSwapBuffers(mWindow.Get());
            glfwPollEvents();
        }
        SaveScreenshot(mConfig.mScreenshot);
        return;
    }

    if(mConfig.mBenchmark)
        StartBenchmark(mConfig.mBenchmarkSeconds);

    double last = glfwGetTime();

    while(!glfwWindowShouldClose(mWindow.Get()))
    {
        const double now = glfwGetTime();
        const double dt = now - last;
        last = now;
        mFrameMsSmoothed = mFrameMsSmoothed == 0.0 ? dt * 1000.0 : mFrameMsSmoothed * .95 + dt * 50.0; // 5 % new sample

        const bool benchmarking = mBenchmarkPhase != BenchmarkPhase::Idle;

        if(const auto gpu = mGpuTimer.BeginFrame())
        {
            const double total = std::accumulate(gpu->begin(), gpu->end(), 0.0);
            mGpuMsSmoothed = mGpuMsSmoothed == 0.0 ? total : mGpuMsSmoothed * .95 + total * .05;
            if(mBenchmarkPhase == BenchmarkPhase::Recording && mBenchmarkGpuLag-- <= 0)
                mBenchmark.AddGpuTimes(*gpu);
        }

        if(benchmarking)
        {
            StepBenchmark(now, dt);
        }
        else
        {
            mCameraPositioner.Update(dt, mMouse.mPos, mMouse.mPressedLeft);
            if(mAnimate)
                mSceneTime += dt;
        }
        Update(mSceneTime);

        RenderFrame();
        Present();
        if(!benchmarking)   // no UI in measured frames
            DrawUI();

        glfwSwapBuffers(mWindow.Get());
        glfwPollEvents();
    }
}
