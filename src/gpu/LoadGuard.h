#pragma once
// =============================================================================
//  LoadGuard.h - a development build leaves the computer room to breathe.
//
//  Processor: the process runs on the lowest 60% of the cores, the same ones as
//  every build and test (tools/load/cap.ps1), so all of them together stay
//  under 75% of the machine.
//  Graphics card: the load of the WHOLE card is read from the driver (NVML,
//  NVIDIA only) twice a second, and the shortest time a
//  frame may take grows or shrinks until the card stays under 70%. Two games at
//  once both see the sum, so both slow down.
//
//  That costs frames, not correctness: -shot and -bench advance by a fixed
//  step. For measuring frame time set PM_FULL_LOAD=1, one run at a time;
//  PM_LOAD_LOG=1 writes what the guard sees and does to load_guard.log.
//  A packaged build (PM_PACKAGE, what players get) has none of this.
//  Header only: tests list Gfx.cpp by hand in their cl lines.
// =============================================================================
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>
#include <cstdio>

namespace pm { namespace gpu {

class LoadGuard {
public:
    static constexpr double kTarget = 63.0;   // aimed at, so that swings stay under 70

    ~LoadGuard() { if (m_timer) CloseHandle(m_timer); if (m_log) fclose(m_log); }

    void start() {
#ifndef PM_NO_LOAD_GUARD
        char v[8] = {};
        if (GetEnvironmentVariableA("PM_FULL_LOAD", v, sizeof(v)) > 0 && v[0] == '1') return;
        capCores();
        HMODULE lib = LoadLibraryExA("nvml.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!lib) return;
        auto init = (int (*)())GetProcAddress(lib, "nvmlInit_v2");
        auto byIndex = (int (*)(unsigned, void**))GetProcAddress(lib, "nvmlDeviceGetHandleByIndex_v2");
        m_read = (ReadFn)GetProcAddress(lib, "nvmlDeviceGetUtilizationRates");
        if (!init || !byIndex || !m_read || init() != 0 || byIndex(0, &m_card) != 0) return;
        m_timer = CreateWaitableTimerExW(nullptr, nullptr, 0x2 /* high resolution */, TIMER_ALL_ACCESS);
        m_on = m_timer != nullptr;
        if (GetEnvironmentVariableA("PM_LOAD_LOG", v, sizeof(v)) > 0 && v[0] == '1') fopen_s(&m_log, "load_guard.log", "w");
#endif
    }

    // After every frame handed to the card.
    void frame() {
        if (!m_on) return;
        const double t = now();
        if (m_from == 0.0) m_from = t;
        ++m_frames;
        if (t - m_asked >= 100.0) {
            Rates r = {};
            if (m_read(m_card, &r) == 0) { m_sum += r.gpu; ++m_reads; }
            m_asked = t;
        }
        // At this load a frame took `ms`, so the same work fills the target when
        // a frame lasts ms * load / target. That is a floor under the frame, not
        // a rest added to it: a frame the processor made slow costs nothing more,
        // and the quick ones after a hitch are held at once.
        if (t - m_from >= 500.0 && m_reads) {
            const double ms = (t - m_from) / m_frames;
            const double want = ms * m_sum / m_reads / kTarget;
            // A nearly idle card or a single long hitch says nothing about the work of a frame.
            if (want <= m_floor || (m_frames > 1 && m_sum / m_reads >= 0.4 * kTarget))
                m_floor = std::min(200.0, m_floor + (want > m_floor ? 0.5 : 0.25) * (want - m_floor));
            if (m_log) { fprintf(m_log, "%.1f s  card %.0f%%  frame %.1f ms  floor %.1f ms\n", t * 1e-3, m_sum / m_reads, ms, m_floor); fflush(m_log); }
            m_from = t; m_frames = 0; m_sum = 0.0; m_reads = 0;
        }
        const double rest = m_last + m_floor - now();
        if (rest > 0.05) {
            LARGE_INTEGER due; due.QuadPart = -(LONGLONG)(rest * 1e4);
            if (SetWaitableTimer(m_timer, &due, 0, nullptr, nullptr, FALSE)) WaitForSingleObject(m_timer, 400);
        }
        m_last = now();
    }

private:
    struct Rates { unsigned gpu, memory; };
    typedef int (*ReadFn)(void*, Rates*);

    static double now() {
        LARGE_INTEGER t, f; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t);
        return (double)t.QuadPart * 1000.0 / (double)f.QuadPart;
    }

    static void capCores() {
        DWORD_PTR mine = 0, all = 0;
        if (!GetProcessAffinityMask(GetCurrentProcess(), &mine, &all) || !all) return;
        int n = 0;
        for (DWORD_PTR m = all; m; m &= m - 1) ++n;
        const int keep = std::max(1, n * 6 / 10);
        DWORD_PTR low = 0, left = all;
        for (int i = 0; i < keep; ++i) { const DWORD_PTR b = left & (~left + 1); low |= b; left ^= b; }
        if (mine & low) SetProcessAffinityMask(GetCurrentProcess(), mine & low);
    }

    bool   m_on = false;
    ReadFn m_read = nullptr;
    void*  m_card = nullptr;
    HANDLE m_timer = nullptr;
    FILE*  m_log = nullptr;
    double m_from = 0.0, m_floor = 0.0, m_last = 0.0;
    double m_asked = 0.0, m_sum = 0.0;
    int    m_frames = 0, m_reads = 0;
};

}} // namespace pm::gpu
