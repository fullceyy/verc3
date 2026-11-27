#include "Benchmark.h"
#include "Exception.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <format>
#include <fstream>
#include <numeric>

namespace
{

constexpr double kMiB = 1024.0 * 1024.0;

double Mean(const std::vector<double>& pValues)
{
    return pValues.empty() ? 0.0 : std::accumulate(pValues.begin(), pValues.end(), 0.0) / static_cast<double>(pValues.size());
}

// pSorted ascending, pFraction in [0, 1]; nearest rank.
double Percentile(const std::vector<double>& pSorted, double pFraction)
{
    const auto last = static_cast<double>(pSorted.size() - 1);
    return pSorted[static_cast<std::size_t>(std::clamp(pFraction * last + .5, 0.0, last))];
}

double Fps(double pFrameMs)
{
    return pFrameMs > 0.0 ? 1000.0 / pFrameMs : 0.0;
}

// "Cube-map reflection" -> "cube-map-reflection"
std::string Slug(const std::string& pText)
{
    std::string out;
    for(const char c : pText)
    {
        if(std::isalnum(static_cast<unsigned char>(c)))
            out += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        else if(!out.empty() && out.back() != '-')
            out += '-';
    }
    while(!out.empty() && out.back() == '-')
        out.pop_back();
    return out;
}

}

void Benchmark::Reset()
{
    mFrameMs.clear();
    mGpuMs.clear();
    mPeakMemory = {};
}

void Benchmark::AddMemory(const VerceGL::GpuMemoryInfo& pInfo)
{
    if(pInfo.mProcessValid)
    {
        mPeakMemory.mProcessValid = true;
        mPeakMemory.mProcessDedicated = std::max(mPeakMemory.mProcessDedicated, pInfo.mProcessDedicated);
        mPeakMemory.mProcessShared = std::max(mPeakMemory.mProcessShared, pInfo.mProcessShared);
    }
    if(pInfo.mDeviceValid)
    {
        mPeakMemory.mDeviceValid = true;
        mPeakMemory.mDeviceTotal = pInfo.mDeviceTotal;
        mPeakMemory.mDeviceUsed = std::max(mPeakMemory.mDeviceUsed, pInfo.mDeviceUsed);
    }
}

std::string Benchmark::Report(const BenchmarkInfo& pInfo) const
{
    if(mFrameMs.empty())
        return {};

    std::vector<double> sorted = mFrameMs;
    std::ranges::sort(sorted);
    const double totalMs = std::accumulate(sorted.begin(), sorted.end(), 0.0);
    const double fastest = sorted.front(), slowest = sorted.back();

    // "1 % low": the average frame rate over the slowest 1 % of the frames. Unlike the single slowest
    // frame it is not decided by one hiccup of the operating system.
    const std::size_t worstCount = std::max<std::size_t>(1, sorted.size() / 100);
    const double worstMean = std::accumulate(sorted.end() - static_cast<std::ptrdiff_t>(worstCount), sorted.end(), 0.0) / static_cast<double>(worstCount);

    const std::string technique = pInfo.mVariant.empty() ? pInfo.mTechnique : std::format("{} ({})", pInfo.mTechnique, pInfo.mVariant);
    const auto now = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());

    std::string out;
    const auto line = [&out]<class... TArgs>(std::format_string<TArgs...> pFormat, TArgs&&... pArgs)
    {
        out += std::format(pFormat, std::forward<TArgs>(pArgs)...);
        out += '\n';
    };

    line("Reflection benchmark");
    line("====================");
    line("Technique          : {}", technique);
    line("Scene              : {} ({} triangles per scene pass)", pInfo.mScene, pInfo.mTriangles);
    line("Date (UTC)         : {:%Y-%m-%d %H:%M:%S}", now);
    line("GPU                : {}", pInfo.mRenderer);
    line("OpenGL             : {}", pInfo.mGLVersion);
    line("Render resolution  : {} x {}", pInfo.mWidth, pInfo.mHeight);
    line("Run                : {:.2f} s recorded after {:.1f} s warm-up, {} frames, VSync off, fixed camera path",
         totalMs / 1000.0, pInfo.mWarmupSeconds, sorted.size());
    line("");

    line("Frame rate");
    line("  Average FPS      : {:9.1f}", Fps(totalMs / static_cast<double>(sorted.size())));
    line("  Peak FPS         : {:9.1f}   (fastest frame, {:.3f} ms)", Fps(fastest), fastest);
    line("  Low FPS          : {:9.1f}   (slowest frame, {:.3f} ms)", Fps(slowest), slowest);
    line("  1% low FPS       : {:9.1f}   (mean of the slowest 1% of frames, {:.3f} ms)", Fps(worstMean), worstMean);
    line("");

    line("Render time (ms)          average     median        min        max");
    line("  Frame (CPU clock)    {:10.3f} {:10.3f} {:10.3f} {:10.3f}", Mean(sorted), Percentile(sorted, .5), fastest, slowest);
    if(!mGpuMs.empty())
    {
        std::vector<double> total;
        total.reserve(mGpuMs.size());
        for(const StageTimes& t : mGpuMs)
            total.push_back(std::accumulate(t.begin(), t.end(), 0.0));
        std::ranges::sort(total);
        line("  GPU, all stages      {:10.3f} {:10.3f} {:10.3f} {:10.3f}", Mean(total), Percentile(total, .5), total.front(), total.back());

        for(std::size_t s = 0; s < static_cast<std::size_t>(kFrameStages); s++)
        {
            std::vector<double> stage;
            stage.reserve(mGpuMs.size());
            for(const StageTimes& t : mGpuMs)
                stage.push_back(t[s]);
            std::ranges::sort(stage);
            line("    {:<19}{:10.3f} {:10.3f} {:10.3f} {:10.3f}", kFrameStageLabels[s], Mean(stage), Percentile(stage, .5), stage.front(), stage.back());
        }
    }
    else
    {
        line("  GPU, all stages      not available (no timer query results)");
    }
    line("  Frame = one iteration of the main loop, including the blit to the window and the buffer swap.");
    line("  GPU   = GL_TIME_ELAPSED timer queries around the render stages only.");
    line("");

    line("VRAM usage");
    if(mPeakMemory.mProcessValid)
    {
        line("  Process, dedicated : {:9.1f} MiB   (peak; Windows counter 'GPU Process Memory')", static_cast<double>(mPeakMemory.mProcessDedicated) / kMiB);
        line("  Process, shared    : {:9.1f} MiB   (peak)", static_cast<double>(mPeakMemory.mProcessShared) / kMiB);
    }
    else
    {
        line("  Process            : not available (Windows GPU performance counters could not be read)");
    }
    if(mPeakMemory.mDeviceValid)
        line("  Graphics card      : {:9.1f} MiB used of {:.1f} MiB   (peak, all processes; GL_NVX_gpu_memory_info)",
             static_cast<double>(mPeakMemory.mDeviceUsed) / kMiB, static_cast<double>(mPeakMemory.mDeviceTotal) / kMiB);
    else
        line("  Graphics card      : not available (driver has no GL_NVX_gpu_memory_info)");
    line("  Computed from the texture and buffer sizes the application allocates:");
    line("    Technique targets: {:9.1f} MiB   ({})", static_cast<double>(pInfo.mTechniqueTargetBytes) / kMiB,
         pInfo.mTechniqueTargets.empty() ? "none" : pInfo.mTechniqueTargets);
    line("    Shared targets   : {:9.1f} MiB   (G-buffer and composite target, the same for every technique)", static_cast<double>(pInfo.mSharedTargetBytes) / kMiB);
    line("    Scene textures   : {:9.1f} MiB", static_cast<double>(pInfo.mSceneTextureBytes) / kMiB);
    line("    Scene geometry   : {:9.1f} MiB", static_cast<double>(pInfo.mGeometryBytes) / kMiB);
    return out;
}

std::filesystem::path Benchmark::Write(const BenchmarkInfo& pInfo, const std::filesystem::path& pDirectory) const
{
    std::string name = Slug(pInfo.mTechnique);
    if(!pInfo.mVariant.empty())
        name += "_" + Slug(pInfo.mVariant);
    name += "_" + Slug(pInfo.mScene) + ".txt";

    std::filesystem::create_directories(pDirectory);
    const std::filesystem::path path = pDirectory / name;
    std::ofstream file(path, std::ios::trunc);
    if(!file)
        throw VerceBase::Exception("Couldn't write benchmark report " + path.generic_string());
    file << Report(pInfo);
    return path;
}
