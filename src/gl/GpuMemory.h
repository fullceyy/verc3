#pragma once

#include <cstdint>

namespace VerceGL
{

struct GpuMemoryInfo
{
    // This process only (what Task Manager's "Dedicated/Shared GPU memory" columns show).
    bool mProcessValid = false;
    std::uint64_t mProcessDedicated = 0;    // bytes of video memory
    std::uint64_t mProcessShared = 0;       // bytes of system memory used by the GPU

    // The whole graphics card, all processes (GL_NVX_gpu_memory_info, NVIDIA only).
    bool mDeviceValid = false;
    std::uint64_t mDeviceTotal = 0;
    std::uint64_t mDeviceUsed = 0;
};

// Video-memory usage, read from outside the renderer (OpenGL itself has no query for it):
//  - per process: the Windows performance counters "GPU Process Memory(pid_<id>_*)", vendor independent.
//    The system refreshes them about once a second.
//  - per device: GL_NVX_gpu_memory_info when the driver has it. Requires a current GL context.
class GpuMemoryProbe
{
private:
    void* mQuery = nullptr;
    void* mDedicated = nullptr;
    void* mShared = nullptr;
    bool mHasNvx = false;
public:
    GpuMemoryProbe();
    ~GpuMemoryProbe();

    GpuMemoryProbe(const GpuMemoryProbe&) = delete;
    GpuMemoryProbe& operator=(const GpuMemoryProbe&) = delete;

    // Costs a fraction of a millisecond to a few milliseconds: call a few times a second, not every frame.
    [[nodiscard]] GpuMemoryInfo Sample() const;
};

}
