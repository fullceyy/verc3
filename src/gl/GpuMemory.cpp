#include "GpuMemory.h"

#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
    #include <pdh.h>
    #include <pdhmsg.h>
#endif

#include <glad/gl.h>

#include <cstring>
#include <string>
#include <vector>

using namespace VerceGL;

namespace
{

// GL_NVX_gpu_memory_info (values in KiB).
constexpr GLenum kNvxTotalAvailable   = 0x9048;
constexpr GLenum kNvxCurrentAvailable = 0x9049;

bool HasExtension(const char* pName)
{
    GLint count = 0;
    glGetIntegerv(GL_NUM_EXTENSIONS, &count);
    for(GLint i = 0; i < count; i++)
        if(const auto* ext = reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS, static_cast<GLuint>(i))); ext && std::strcmp(ext, pName) == 0)
            return true;
    return false;
}

#ifdef _WIN32
// Sum over the counter's instances: one per graphics adapter the process has touched.
bool SumCounter(void* pCounter, std::uint64_t& pOut)
{
    DWORD bytes = 0, items = 0;
    if(PdhGetFormattedCounterArrayW(static_cast<PDH_HCOUNTER>(pCounter), PDH_FMT_LARGE, &bytes, &items, nullptr) != static_cast<PDH_STATUS>(PDH_MORE_DATA))
        return false;

    std::vector<unsigned char> buffer(bytes);
    auto* values = reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W*>(buffer.data());
    if(PdhGetFormattedCounterArrayW(static_cast<PDH_HCOUNTER>(pCounter), PDH_FMT_LARGE, &bytes, &items, values) != ERROR_SUCCESS)
        return false;

    pOut = 0;
    for(DWORD i = 0; i < items; i++)
        if(values[i].FmtValue.CStatus == PDH_CSTATUS_VALID_DATA || values[i].FmtValue.CStatus == PDH_CSTATUS_NEW_DATA)
            pOut += static_cast<std::uint64_t>(values[i].FmtValue.largeValue);
    return true;
}
#endif

}

GpuMemoryProbe::GpuMemoryProbe()
{
    mHasNvx = HasExtension("GL_NVX_gpu_memory_info");

#ifdef _WIN32
    PDH_HQUERY query = nullptr;
    if(PdhOpenQueryW(nullptr, 0, &query) != ERROR_SUCCESS)
        return;

    const std::wstring instance = L"\\GPU Process Memory(pid_" + std::to_wstring(GetCurrentProcessId()) + L"_*)\\";
    PDH_HCOUNTER dedicated = nullptr, shared = nullptr;
    if(PdhAddEnglishCounterW(query, (instance + L"Dedicated Usage").c_str(), 0, &dedicated) != ERROR_SUCCESS ||
       PdhAddEnglishCounterW(query, (instance + L"Shared Usage").c_str(), 0, &shared) != ERROR_SUCCESS)
    {
        PdhCloseQuery(query);
        return;
    }
    mQuery = query;
    mDedicated = dedicated;
    mShared = shared;
#endif
}

GpuMemoryProbe::~GpuMemoryProbe()
{
#ifdef _WIN32
    if(mQuery)
        PdhCloseQuery(static_cast<PDH_HQUERY>(mQuery));
#endif
}

GpuMemoryInfo GpuMemoryProbe::Sample() const
{
    GpuMemoryInfo info;

#ifdef _WIN32
    if(mQuery && PdhCollectQueryData(static_cast<PDH_HQUERY>(mQuery)) == ERROR_SUCCESS)
        info.mProcessValid = SumCounter(mDedicated, info.mProcessDedicated) && SumCounter(mShared, info.mProcessShared);
#endif

    if(mHasNvx)
    {
        GLint totalKb = 0, freeKb = 0;
        glGetIntegerv(kNvxTotalAvailable, &totalKb);
        glGetIntegerv(kNvxCurrentAvailable, &freeKb);
        if(totalKb > 0 && freeKb >= 0 && freeKb <= totalKb)
        {
            info.mDeviceValid = true;
            info.mDeviceTotal = static_cast<std::uint64_t>(totalKb) * 1024;
            info.mDeviceUsed = static_cast<std::uint64_t>(totalKb - freeKb) * 1024;
        }
    }
    return info;
}
