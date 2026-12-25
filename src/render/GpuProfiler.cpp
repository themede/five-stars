#include "GpuProfiler.h"
#include "../gpu/Gfx.h"
#include <chrono>
#include <cstdio>
#include <cwchar>

namespace pm {

const char* gpuPassName(GpuPass p) {
    switch (p) {
        case GpuPass::Sky:          return "sky+ibl";
        case GpuPass::Shadow:       return "cascades";
        case GpuPass::SpotShadow:   return "spot shadows";
        case GpuPass::PointShadow:  return "point shadows";
        case GpuPass::Prepass:      return "prepass";
        case GpuPass::Rays:         return "rays";
        case GpuPass::RayBuild:     return "ray scene";
        case GpuPass::AO:           return "ao+contact";
        case GpuPass::Scene:        return "scene";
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

static double nowMs() {
    using namespace std::chrono;
    return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
}

void GpuProfiler::init(gpu::Device* dev) {
    const wchar_t* cmd = GetCommandLineW();
    if (dev && cmd && wcsstr(cmd, L"-gpulog") && dev->enableStamps()) m_dev = dev;
}

void GpuProfiler::shutdown() {
    if (m_dev && m_samples) writeLog();
    m_dev = nullptr;
}

// A stamp and what starts at it. The frame number tells which list it is in: a
// flush in the middle of a frame starts a new one, and that is all right.
void GpuProfiler::mark(int pass) {
    const uint64_t n = m_dev->frameNumber();
    Frame& f = m_frames[n % kRing];
    if (f.number != n) { f.number = n; f.pass.clear(); }
    if (m_dev->stamp()) f.pass.push_back(pass);
}

void GpuProfiler::begin(GpuPass p) {
    if (!m_dev) return;
    const double t = nowMs();
    if (m_now >= 0) m_cpuAcc[m_now] += (float)(t - m_cpuMark);
    m_cpuMark = t;
    const Frame& f = m_frames[m_dev->frameNumber() % kRing];
    const bool going = f.number == m_dev->frameNumber() && !f.pass.empty() && f.pass.back() == (int)p;
    m_now = (int)p;
    if (!going) mark((int)p);            // the next cascade is still the same pass
}

void GpuProfiler::endFrame() {
    if (!m_dev || m_now < 0) return;
    m_cpuAcc[m_now] += (float)(nowMs() - m_cpuMark);
    m_now = -1;
    mark(-1);
    ++m_frameNo;

    const float k = m_frameNo < 30 ? 1.0f : 0.05f;
    float total = 0.0f;
    for (int i = 0; i < (int)GpuPass::Count; ++i) {
        m_avgCpu[i] += (m_cpuAcc[i] - m_avgCpu[i]) * k;
        total += m_cpuAcc[i];
        m_cpuAcc[i] = 0.0f;
    }
    m_avgCpuTotal += (total - m_avgCpuTotal) * k;
    collect();
    if (m_frameNo % 120 == 0) writeLog();
}

void GpuProfiler::collect() {
    uint64_t number = 0;
    std::vector<double> ns;
    if (!m_dev->readStamps(number, ns)) return;
    const Frame& f = m_frames[number % kRing];
    // Overwritten already, or half a frame that a flush cut off.
    if (f.number != number || f.pass.size() != ns.size() || ns.size() < 2 || f.pass.back() != -1) return;

    float acc[(int)GpuPass::Count] = {}, total = 0.0f;
    for (size_t i = 0; i + 1 < ns.size(); ++i) {
        if (f.pass[i] < 0 || ns[i + 1] < ns[i]) continue;
        const float ms = (float)((ns[i + 1] - ns[i]) * 1e-6);
        acc[f.pass[i]] += ms;
        total += ms;
    }
    ++m_samples;
    const float k = m_samples < 30 ? 1.0f : 0.05f;
    for (int i = 0; i < (int)GpuPass::Count; ++i) m_avgGpu[i] += (acc[i] - m_avgGpu[i]) * k;
    m_avgGpuTotal += (total - m_avgGpuTotal) * k;
}

std::string GpuProfiler::report() const {
    std::string s;
    char line[96];
    snprintf(line, sizeof(line), "%-14s %8s %8s\n", "pass", "gpu ms", "cpu ms");
    s += line;
    for (int i = 0; i < (int)GpuPass::Count; ++i) {
        snprintf(line, sizeof(line), "%-14s %8.3f %8.3f\n", gpuPassName((GpuPass)i), m_avgGpu[i], m_avgCpu[i]);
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
