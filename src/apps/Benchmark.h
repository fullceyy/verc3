#pragma once

#include "GpuTimer.h"
#include "GpuMemory.h"

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

// Everything the report states about the run besides the measurements.
struct BenchmarkInfo
{
    std::string mTechnique;         // "Cube-map reflection"
    std::string mVariant;           // "dynamic probe", may be empty
    std::string mScene;             // "sponza"
    std::string mRenderer;          // GL_RENDERER
    std::string mGLVersion;
    int mWidth = 0, mHeight = 0;    // render resolution
    double mWarmupSeconds = 0.0;

    std::size_t mTriangles = 0;             // per scene pass
    std::size_t mGeometryBytes = 0;
    std::size_t mSceneTextureBytes = 0;
    std::size_t mSharedTargetBytes = 0;     // G-buffer + composite target, the same for every technique
    std::size_t mTechniqueTargetBytes = 0;  // render targets only this technique needs
    std::string mTechniqueTargets;          // what they are, e.g. "cube map 6 x 512^2 RGBA16F + mips, depth"
};

// Collects the samples of one benchmark run and writes the report.
//   frame time : CPU wall clock from one frame start to the next (includes present and buffer swap)
//   GPU time   : GL timer queries around the render stages (excludes the blit to the window and the UI)
//   memory     : GpuMemoryProbe samples; the peak is reported
class Benchmark
{
private:
    std::vector<double> mFrameMs;
    std::vector<StageTimes> mGpuMs;
    VerceGL::GpuMemoryInfo mPeakMemory;
public:
    void Reset();

    void AddFrame(double pFrameMs) { mFrameMs.push_back(pFrameMs); }
    void AddGpuTimes(const StageTimes& pTimes) { mGpuMs.push_back(pTimes); }
    void AddMemory(const VerceGL::GpuMemoryInfo& pInfo);

    [[nodiscard]] std::size_t FrameCount() const { return mFrameMs.size(); }

    // Builds the report text. Empty if no frame was recorded.
    [[nodiscard]] std::string Report(const BenchmarkInfo& pInfo) const;

    // Writes Report() to <pDirectory>/<technique>[_<variant>]_<scene>.txt and returns the path.
    std::filesystem::path Write(const BenchmarkInfo& pInfo, const std::filesystem::path& pDirectory) const;
};
