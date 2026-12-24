// =============================================================================
//  GpuProfiler.h - how long each pass takes, on the GPU and on the CPU.
//
//  Timestamps are written into a ring of frames and read back a few frames
//  later without ever waiting, so measuring costs nothing and stalls nothing.
//  A pass is whatever runs between two begin() calls; the same pass may come
//  round several times in a frame (four cascades, twenty-four cube faces) and
//  its intervals are added up.
//
//  `-gpulog` on the command line writes gpu_timings.txt into the working
//  directory every two seconds and once more on exit.
// =============================================================================
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d11.h>
#include <cstdint>
#include <string>

namespace pm {

enum class GpuPass : int {
    Sky = 0, Shadow, SpotShadow, PointShadow, Prepass, AO, Scene,
    Transparent, Taa, Reflections, MotionBlur, DepthOfField, Bloom, Composite, Overlay,
    Count
};
const char* gpuPassName(GpuPass p);

class GpuProfiler {
public:
    bool init(ID3D11Device* dev, ID3D11DeviceContext* ctx);
    void shutdown();

    void beginFrame();
    void begin(GpuPass p);      // ends whatever was running
    void endFrame();

    // Counted by the renderer, per pass.
    void countDraw(uint32_t triangles) {
        ++m_cur.draws[m_now];
        m_cur.tris[m_now] += triangles;
    }
    void countCulled(uint32_t n = 1) { m_cur.culled[m_now] += n; }

    // Smoothed milliseconds. Zero until the first frame has come back.
    float gpuMs(GpuPass p) const { return m_avgGpu[(int)p]; }
    float cpuMs(GpuPass p) const { return m_avgCpu[(int)p]; }
    float gpuTotalMs() const { return m_avgGpuTotal; }
    float cpuTotalMs() const { return m_avgCpuTotal; }
    uint32_t draws(GpuPass p)  const { return m_last.draws[(int)p]; }
    uint32_t tris(GpuPass p)   const { return m_last.tris[(int)p]; }
    uint32_t culled(GpuPass p) const { return m_last.culled[(int)p]; }

    // One line per pass, for a log or a panel.
    std::string report() const;
    void setLog(bool on) { m_log = on; }

private:
    static const int kFrames = 5;
    static const int kMarks  = 96;

    struct Counters {
        uint32_t draws[(int)GpuPass::Count]  = {};
        uint32_t tris[(int)GpuPass::Count]   = {};
        uint32_t culled[(int)GpuPass::Count] = {};
    };
    struct Frame {
        ID3D11Query* disjoint = nullptr;
        ID3D11Query* stamps[kMarks] = {};
        int          pass[kMarks] = {};
        int          count = 0;
        bool         pending = false;
    };

    void collect();
    void writeLog() const;

    ID3D11Device*        m_dev = nullptr;
    ID3D11DeviceContext* m_ctx = nullptr;
    Frame    m_frames[kFrames];
    int      m_write = 0;
    bool     m_open = false;
    int      m_now = 0;
    Counters m_cur, m_last;

    LARGE_INTEGER m_freq = {}, m_cpuStart = {}, m_cpuFrame = {};
    float  m_cpuAcc[(int)GpuPass::Count] = {};
    float  m_avgGpu[(int)GpuPass::Count] = {};
    float  m_avgCpu[(int)GpuPass::Count] = {};
    float  m_avgGpuTotal = 0.0f, m_avgCpuTotal = 0.0f;
    uint64_t m_frameNo = 0, m_samples = 0;
    bool   m_log = false;
};

} // namespace pm
