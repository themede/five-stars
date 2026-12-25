// =============================================================================
//  GpuProfiler.h - how long each pass takes, on the GPU and on the CPU.
//
//  Timestamps go into the frame's command buffer and are read when the device
//  comes round to that frame again, so measuring never waits for the GPU. A
//  pass is whatever runs between two begin() calls; the same pass may come
//  round several times in a frame (four cascades, twenty-four cube faces) and
//  its intervals are added up.
//
//  Off unless `-gpulog` is on the command line: a stamp has to close the
//  rendering in progress, which is cheap but not free. With it,
//  gpu_timings.txt is written into the working directory every 120 frames and
//  once more on exit.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace pm {
namespace gpu { class Device; }

enum class GpuPass : int {
    Sky = 0, Shadow, SpotShadow, PointShadow, Prepass, AO, Rays, RayBuild, Scene,
    Taa, Reflections, MotionBlur, DepthOfField, Bloom, Composite, Overlay,
    Count
};
const char* gpuPassName(GpuPass p);

class GpuProfiler {
public:
    void init(gpu::Device* dev);         // reads -gpulog
    void shutdown();                     // before the device goes

    bool on() const { return m_dev != nullptr; }
    void begin(GpuPass p);               // ends whatever was running
    void endFrame();                     // before present

    // Smoothed milliseconds. Zero until the first frame has come back.
    float gpuMs(GpuPass p) const { return m_avgGpu[(int)p]; }
    float cpuMs(GpuPass p) const { return m_avgCpu[(int)p]; }
    float gpuTotalMs() const { return m_avgGpuTotal; }
    float cpuTotalMs() const { return m_avgCpuTotal; }

    // One line per pass, for a log or a panel.
    std::string report() const;

private:
    static const int kRing = 4;          // more than the device keeps in flight
    struct Frame { uint64_t number = ~0ull; std::vector<int> pass; };

    void mark(int pass);
    void collect();
    void writeLog() const;

    gpu::Device* m_dev = nullptr;
    Frame  m_frames[kRing];
    int    m_now = -1;
    double m_cpuMark = 0.0;
    float  m_cpuAcc[(int)GpuPass::Count] = {};
    float  m_avgGpu[(int)GpuPass::Count] = {};
    float  m_avgCpu[(int)GpuPass::Count] = {};
    float  m_avgGpuTotal = 0.0f, m_avgCpuTotal = 0.0f;
    uint64_t m_frameNo = 0, m_samples = 0;
};

} // namespace pm
