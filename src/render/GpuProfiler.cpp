#include "GpuProfiler.h"
#include <cstdio>
#include <cstring>

namespace pm {

template <class T> static void safeRelease(T*& p) { if (p) { p->Release(); p = nullptr; } }

const char* gpuPassName(GpuPass p) {
    switch (p) {
        case GpuPass::Sky:          return "sky+ibl";
        case GpuPass::Shadow:       return "cascades";
        case GpuPass::SpotShadow:   return "spot shadows";
        case GpuPass::PointShadow:  return "point shadows";
        case GpuPass::Prepass:      return "prepass";
        case GpuPass::AO:           return "ao+contact";
        case GpuPass::Scene:        return "scene";
        case GpuPass::Transparent:  return "transparent";
        case GpuPass::Taa:          return "resolve+taa";
        case GpuPass::Reflections:  return "ssr";
        case GpuPass::MotionBlur:   return "motion blur";
        case GpuPass::DepthOfField: return "dof";
        case GpuPass::Bloom:        return "meter+bloom";
        case GpuPass::Composite:    return "composite";
        case GpuPass::Overlay:      return "overlay";
        default:                    return "?";
    }
}

bool GpuProfiler::init(ID3D11Device* dev, ID3D11DeviceContext* ctx) {
    m_dev = dev; m_ctx = ctx;
    QueryPerformanceFrequency(&m_freq);
    const wchar_t* cmd = GetCommandLineW();
    m_log = cmd && wcsstr(cmd, L"-gpulog") != nullptr;
    for (Frame& f : m_frames) {
        D3D11_QUERY_DESC qd = {};
        qd.Query = D3D11_QUERY_TIMESTAMP_DISJOINT;
        if (FAILED(dev->CreateQuery(&qd, &f.disjoint))) return false;
        qd.Query = D3D11_QUERY_TIMESTAMP;
        for (ID3D11Query*& q : f.stamps)
            if (FAILED(dev->CreateQuery(&qd, &q))) return false;
    }
    return true;
}

void GpuProfiler::shutdown() {
    if (m_log) writeLog();
    for (Frame& f : m_frames) {
        safeRelease(f.disjoint);
        for (ID3D11Query*& q : f.stamps) safeRelease(q);
        f.pending = false;
    }
    m_dev = nullptr; m_ctx = nullptr;
    m_open = false;
}

void GpuProfiler::beginFrame() {
    if (!m_ctx || m_open) return;
    collect();
    Frame& f = m_frames[m_write];
    // Still in flight after a whole ring: this frame simply goes unmeasured.
    if (f.pending || !f.disjoint) return;
    f.count = 0;
    m_ctx->Begin(f.disjoint);
    m_open = true;
    m_cur = Counters();
    memset(m_cpuAcc, 0, sizeof(m_cpuAcc));
    QueryPerformanceCounter(&m_cpuFrame);
    m_cpuStart = m_cpuFrame;
}

void GpuProfiler::begin(GpuPass p) {
    if (!m_open) { beginFrame(); }
    if (!m_open) { m_now = (int)p; return; }

    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    Frame& f = m_frames[m_write];
    if (f.count > 0)
        m_cpuAcc[m_now] += (float)(t.QuadPart - m_cpuStart.QuadPart) * 1000.0f / (float)m_freq.QuadPart;
    m_cpuStart = t;
    // Same pass again (the next cascade): no new stamp, the interval goes on.
    if (f.count > 0 && f.pass[f.count - 1] == (int)p) { m_now = (int)p; return; }
    m_now = (int)p;
    if (f.count >= kMarks - 1) return;
    f.pass[f.count] = (int)p;
    m_ctx->End(f.stamps[f.count]);
    ++f.count;
}

void GpuProfiler::endFrame() {
    if (!m_open) return;
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    m_cpuAcc[m_now] += (float)(t.QuadPart - m_cpuStart.QuadPart) * 1000.0f / (float)m_freq.QuadPart;

    Frame& f = m_frames[m_write];
    f.pass[f.count] = -1;
    m_ctx->End(f.stamps[f.count]);
    ++f.count;
    m_ctx->End(f.disjoint);
    f.pending = true;
    m_open = false;
    m_write = (m_write + 1) % kFrames;
    ++m_frameNo;

    const float k = m_frameNo < 30 ? 1.0f : 0.05f;
    float total = 0.0f;
    for (int i = 0; i < (int)GpuPass::Count; ++i) {
        m_avgCpu[i] += (m_cpuAcc[i] - m_avgCpu[i]) * k;
        total += m_cpuAcc[i];
    }
    m_avgCpuTotal += (total - m_avgCpuTotal) * k;
    m_last = m_cur;

    if (m_log && m_frameNo % 120 == 0) writeLog();
}

void GpuProfiler::collect() {
    for (Frame& f : m_frames) {
        if (!f.pending) continue;
        D3D11_QUERY_DATA_TIMESTAMP_DISJOINT dj = {};
        if (m_ctx->GetData(f.disjoint, &dj, sizeof(dj), D3D11_ASYNC_GETDATA_DONOTFLUSH) != S_OK) continue;
        UINT64 t[kMarks] = {};
        bool ok = true;
        for (int i = 0; i < f.count && ok; ++i)
            ok = m_ctx->GetData(f.stamps[i], &t[i], sizeof(UINT64), D3D11_ASYNC_GETDATA_DONOTFLUSH) == S_OK;
        if (!ok) continue;
        f.pending = false;
        if (dj.Disjoint || dj.Frequency == 0 || f.count < 2) continue;

        float acc[(int)GpuPass::Count] = {};
        float total = 0.0f;
        for (int i = 0; i + 1 < f.count; ++i) {
            if (f.pass[i] < 0 || t[i + 1] < t[i]) continue;
            const float ms = (float)((double)(t[i + 1] - t[i]) * 1000.0 / (double)dj.Frequency);
            acc[f.pass[i]] += ms;
            total += ms;
        }
        ++m_samples;
        const float k = m_samples < 30 ? 1.0f : 0.05f;
        for (int i = 0; i < (int)GpuPass::Count; ++i) m_avgGpu[i] += (acc[i] - m_avgGpu[i]) * k;
        m_avgGpuTotal += (total - m_avgGpuTotal) * k;
    }
}

std::string GpuProfiler::report() const {
    std::string s;
    char line[160];
    snprintf(line, sizeof(line), "%-14s %8s %8s %7s %10s %7s\n", "pass", "gpu ms", "cpu ms", "draws", "triangles", "culled");
    s += line;
    for (int i = 0; i < (int)GpuPass::Count; ++i) {
        snprintf(line, sizeof(line), "%-14s %8.3f %8.3f %7u %10u %7u\n", gpuPassName((GpuPass)i),
                 m_avgGpu[i], m_avgCpu[i], m_last.draws[i], m_last.tris[i], m_last.culled[i]);
        s += line;
    }
    snprintf(line, sizeof(line), "%-14s %8.3f %8.3f\n", "total", m_avgGpuTotal, m_avgCpuTotal);
    s += line;
    return s;
}

void GpuProfiler::writeLog() const {
    FILE* f = nullptr;
    if (fopen_s(&f, "gpu_timings.txt", "wb") != 0 || !f) return;
    const std::string s = report();
    fwrite(s.data(), 1, s.size(), f);
    fclose(f);
}

} // namespace pm
