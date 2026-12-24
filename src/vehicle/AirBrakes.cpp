#include "AirBrakes.h"
#include <algorithm>
#include <cmath>

namespace pm {

namespace {
// Bar on the gauge.
const float kCutOut = 8.5f, kCutIn = 7.4f;    // the governor's
const float kFull = 7.0f;                     // what the brakes were sized to do their most at
const float kProtect = 5.5f;                  // the valve between the tanks shuts
const float kWarn = 4.14f;                    // 60 psi: 49 CFR 571.121 S5.1.5
// The springs begin to drag below 70 psi and are fully on by 45 (the air brake
// manual of Saskatchewan; the US drivers' manuals say 20 to 45).
const float kDrag = 4.83f, kClamped = 3.10f;
// The tanks hold twelve chamberfuls (571.121 S5.1.2.1), so filling the chambers
// spreads what was in them over thirteen.
const float kPerPush = 1.0f / 13.0f;
// 85 to 100 psi in 25 s with the engine at its rated speed (S5.1.1).
const float kCompressor = 1.034f / 25.0f;
// The three tanks and the bore of a hose.
const float kTankM3 = 0.035f, kHoseMm2 = 78.0f;

// How fast air leaves a tank through a hole, 1/s of its absolute pressure: it
// goes out at the speed of sound until nearly all is gone.
float bleed(float mm2) { return 0.7f * mm2 * 1.0e-6f * 198.5f / kTankM3; }
}

void AirBrakes::init(const Vehicle& car) {
    *this = AirBrakes();
    m_wheels = car.wheelCount();
    for (int i = 0; i < m_wheels; ++i) m_spring[i] = car.axleOf(i).hand > 0.0f;
    setPressure(kCutOut);
}

void AirBrakes::update(float dt, const Vehicle& car, float pedal) {
    pedal = saturate(pedal);
    const float push = std::max(pedal - m_pedal, 0.0f);
    m_pedal = pedal;

    float hole[Circuits];
    for (int c = 0; c < Circuits; ++c) hole[c] = m_hole[c];
    for (int i = 0; i < m_wheels; ++i) {
        if (!m_torn[i]) continue;
        hole[circuitOf(i)] += kHoseMm2 * pedal;        // full only while the pedal is down
        if (m_spring[i]) hole[Park] += kHoseMm2;
    }

    // One leaking tank draws on the others until the valve shuts; the springs'
    // own is behind a valve that lets nothing back.
    float low = kCutOut;
    for (int c = 0; c < Circuits; ++c) {
        float& p = m_bar[c];
        if (c != Park) p -= push * kPerPush * (p + 1.0f);
        p = std::max((p + 1.0f) * std::exp(-bleed(hole[c]) * dt) - 1.0f, 0.0f);
        low = std::min(low, p);
    }
    for (int c = 0; c < Park; ++c)
        if (m_bar[c] > low && m_bar[c] > kProtect) m_bar[c] = std::max(damp(m_bar[c], low, 2.0f, dt), kProtect);

    if (low >= kCutOut) m_filling = false;
    else if (low < kCutIn) m_filling = true;
    const Engine& e = car.pt().engine();
    if (!m_filling || !car.powered() || !e.running()) return;
    const float turn = e.rpm() / std::max(e.spec().redlineRpm, 1.0f);
    // What is torn takes all it is given; the valve then feeds the rest alone.
    for (int c = 0; c < Circuits; ++c)
        if (hole[c] <= 0.0f) m_bar[c] = std::min(m_bar[c] + kCompressor * turn * dt, kCutOut);
}

bool AirBrakes::warning() const { return std::min(m_bar[Front], m_bar[Rear]) < kWarn; }

float AirBrakes::springs() const { return saturate((kDrag - m_bar[Park]) / (kDrag - kClamped)); }

void AirBrakes::apply(ChassisFaults& f) const {
    for (int i = 0; i < m_wheels; ++i)
        f.brakeLine[i] = m_torn[i] ? 0.0f : saturate(m_bar[circuitOf(i)] / kFull);
    f.parking = springs();
}

void AirBrakes::save(std::vector<float>& out) const {
    for (float p : m_bar) out.push_back(p);
    for (float h : m_hole) out.push_back(h);
    out.push_back(m_pedal);
    out.push_back(m_filling ? 1.0f : 0.0f);
    for (int i = 0; i < m_wheels; ++i) out.push_back(m_torn[i] ? 1.0f : 0.0f);
}

bool AirBrakes::load(const float*& in, const float* end) {
    if (end - in < 2 * Circuits + 2 + m_wheels) return false;
    for (float& p : m_bar) p = *in++;
    for (float& h : m_hole) h = *in++;
    m_pedal = *in++;
    m_filling = *in++ != 0.0f;
    for (int i = 0; i < m_wheels; ++i) m_torn[i] = *in++ != 0.0f;
    return true;
}

} // namespace pm
