#pragma once

#include <glad/gl.h>

#include <array>
#include <optional>

// The stages of a frame that are timed on the GPU (see AppBase::RenderFrame).
enum class FrameStage : int
{
    ReflectionPrePass,  // planar mirror pass / cube probe faces
    Geometry,           // G-buffer pass from the camera
    ScreenSpace,        // SSR trace
    Composite,
    Count
};

inline constexpr int kFrameStages = static_cast<int>(FrameStage::Count);
inline constexpr const char* kFrameStageLabels[kFrameStages] =
{
    "Reflection pre-pass", "Geometry (G-buffer)", "Screen-space pass", "Composite"
};

using StageTimes = std::array<double, kFrameStages>;    // milliseconds

// GL_TIME_ELAPSED queries, one per stage. Reading a query result right away would make the CPU wait
// for the GPU and distort the frame time being measured, so results are collected kLatency frames
// later, when they are ready anyway.
class GpuTimer
{
public:
    static constexpr int kLatency = 4;  // frames between issuing a query and reading it
private:
    GLuint mQueries[kLatency][kFrameStages] {};
    bool mPending[kLatency] {};
    int mSlot = 0;
public:
    GpuTimer() { glCreateQueries(GL_TIME_ELAPSED, kLatency * kFrameStages, &mQueries[0][0]); }
    ~GpuTimer() { glDeleteQueries(kLatency * kFrameStages, &mQueries[0][0]); }

    GpuTimer(const GpuTimer&) = delete;
    GpuTimer& operator=(const GpuTimer&) = delete;

    // Call first in a frame. Returns the stage times of the frame rendered kLatency frames ago.
    std::optional<StageTimes> BeginFrame()
    {
        if(!mPending[mSlot])
            return std::nullopt;

        StageTimes out {};
        for(int s = 0; s < kFrameStages; s++)
        {
            GLuint64 ns = 0;
            glGetQueryObjectui64v(mQueries[mSlot][s], GL_QUERY_RESULT, &ns);
            out[static_cast<std::size_t>(s)] = static_cast<double>(ns) * 1e-6;
        }
        return out;
    }

    void Begin(FrameStage pStage) const { glBeginQuery(GL_TIME_ELAPSED, mQueries[mSlot][static_cast<int>(pStage)]); }
    void End() const { glEndQuery(GL_TIME_ELAPSED); }

    void EndFrame()
    {
        mPending[mSlot] = true;
        mSlot = (mSlot + 1) % kLatency;
    }
};
