#include "Engine.h"

namespace pm {

// ---------------------------------------------------------------------------
const char* engineName(EngineKind k) {
    static const char* names[] = { "InlineFour", "HotHatch", "V6Turbo",
                                   "V8Muscle", "Diesel", "Motorcycle",
                                   "Electric" };
    int i = (int)k;
    return (i >= 0 && i < (int)EngineKind::Count) ? names[i] : "?";
}

// ------------------------------------------------------------ the curve -----
float TorqueCurve::eval(float rpm) const {
    if (pts.empty()) return 0.0f;
    if (rpm <= pts.front().rpm) return pts.front().value;
    if (rpm >= pts.back().rpm)  return pts.back().value;
    for (size_t i = 1; i < pts.size(); ++i) {
        if (rpm <= pts[i].rpm) {
            float t = invlerp(pts[i - 1].rpm, pts[i].rpm, rpm);
            return lerpf(pts[i - 1].value, pts[i].value, smoothstep01(t));
        }
    }
    return pts.back().value;
}

// A plausible WOT curve out of nothing but the four rpm numbers. Torque climbs
// off idle, peaks where the spec says it does, is still worth 0.86 at peak
// power (that is what makes the power peak land there) and falls off a cliff
// past the limiter so an over-rev is always punished.
static TorqueCurve makeCurve(const EngineSpec& s) {
    const float idle = s.idleRpm > 50.0f ? s.idleRpm : s.peakTorqueRpm * 0.12f;
    const float pt   = std::max(s.peakTorqueRpm, idle * 1.4f);
    const float pp   = std::max(s.peakPowerRpm, pt * 1.05f);
    const float lim  = std::max(s.limiterRpm, pp * 1.04f);

    TorqueCurve c;
    c.pts.push_back({ 0.0f,                    0.40f });
    c.pts.push_back({ idle,                    0.62f });
    c.pts.push_back({ lerpf(idle, pt, 0.55f),  0.90f });
    c.pts.push_back({ pt,                      1.00f });
    c.pts.push_back({ pp,                      0.86f });
    c.pts.push_back({ lim,                     0.66f });
    c.pts.push_back({ lim * 1.14f,             0.34f });
    return c;
}

// --------------------------------------------------------------- specs ------
EngineSpec engineSpec(EngineKind k) {
    EngineSpec s;
    s.kind = k;
    switch (k) {
    case EngineKind::InlineFour:
        // 2.0 NA, 200 Nm / ~111 kW. The reference engine, all defaults.
        s.name = "2.0 I4";
        break;

    case EngineKind::HotHatch:
        s.name = "2.0 turbo";
        s.idleRpm = 800.0f;   s.peakTorqueRpm = 2600.0f; s.peakPowerRpm = 5600.0f;
        s.redlineRpm = 6200.0f; s.limiterRpm = 6500.0f;
        s.peakTorque = 190.0f; s.inertia = 0.20f;
        s.frictionPerRad = 0.014f; s.pumpingNm = 42.0f;
        s.boostMax = 1.00f;   s.boostTorque = 0.85f;
        s.spoolRpm = 2100.0f; s.spoolFullRpm = 3400.0f;
        s.spoolTime = 0.45f;  s.blowoffTime = 0.10f;
        s.bsfc = 0.000000082f;
        break;

    case EngineKind::V6Turbo:
        s.name = "3.0 V6 twin turbo";
        s.cylinders = 6; s.layout = EngineLayout::V;
        s.idleRpm = 760.0f;   s.peakTorqueRpm = 3000.0f; s.peakPowerRpm = 6000.0f;
        s.redlineRpm = 6700.0f; s.limiterRpm = 7000.0f;
        s.peakTorque = 230.0f; s.inertia = 0.26f;
        s.frictionNm = 12.0f; s.frictionPerRad = 0.020f; s.pumpingNm = 62.0f;
        s.boostMax = 1.10f;   s.boostTorque = 0.80f;
        s.spoolRpm = 1900.0f; s.spoolFullRpm = 3600.0f;
        s.spoolTime = 0.38f;  s.blowoffTime = 0.10f;
        s.bsfc = 0.000000084f;
        break;

    case EngineKind::V8Muscle:
        s.name = "6.2 V8";
        s.cylinders = 8; s.layout = EngineLayout::CrossV8;
        s.idleRpm = 700.0f;   s.stallRpm = 280.0f;
        s.peakTorqueRpm = 4600.0f; s.peakPowerRpm = 5900.0f;
        s.redlineRpm = 6100.0f; s.limiterRpm = 6400.0f;
        s.peakTorque = 600.0f; s.inertia = 0.42f;
        s.frictionNm = 16.0f; s.frictionPerRad = 0.020f; s.pumpingNm = 80.0f;
        s.starterTorque = 260.0f; s.starterRpm = 360.0f; s.crankTime = 0.55f;
        s.overrunPop = 0.55f;
        s.bsfc = 0.000000092f; s.idleFlow = 0.00026f;
        break;

    case EngineKind::Diesel:
        s.name = "2.0 TDI";
        s.idleRpm = 750.0f;   s.stallRpm = 330.0f;
        s.peakTorqueRpm = 1900.0f; s.peakPowerRpm = 3400.0f;
        s.redlineRpm = 4200.0f; s.limiterRpm = 4600.0f;
        s.peakTorque = 400.0f; s.inertia = 0.34f;
        s.frictionNm = 14.0f; s.frictionPerRad = 0.014f;
        s.pumpingNm = 28.0f;                         // no butterfly, but 18:1
        s.throttleLag = 9.0f;                        // turbo lag dominates
        s.lowEndFill = 0.0f;                         // fuel proportional
        s.starterTorque = 280.0f; s.starterRpm = 430.0f;
        s.overrunPop = 0.0f;
        s.boostMax = 1.20f;   s.boostTorque = 0.55f;
        s.spoolRpm = 1300.0f; s.spoolFullRpm = 2200.0f;
        s.spoolTime = 0.60f;  s.blowoffTime = 0.20f;
        s.coldTorque = 0.80f; s.warmupRate = 0.030f; // diesels warm up slowly
        s.bsfc = 0.000000058f; s.fuelDensity = 0.835f;
        break;

    case EngineKind::Motorcycle:
        s.name = "600 inline four";
        s.idleRpm = 1300.0f;  s.stallRpm = 600.0f;
        s.peakTorqueRpm = 9500.0f; s.peakPowerRpm = 11500.0f;
        s.redlineRpm = 12500.0f; s.limiterRpm = 13000.0f;
        s.peakTorque = 78.0f; s.inertia = 0.055f;
        s.frictionNm = 3.0f;  s.frictionPerRad = 0.006f; s.pumpingNm = 10.0f;
        s.throttleLag = 26.0f;
        s.starterTorque = 55.0f; s.starterRpm = 820.0f; s.crankTime = 0.30f;
        s.cutTime = 0.035f;   s.cutResume = 400.0f; s.overrunPop = 0.65f;
        s.bsfc = 0.000000088f; s.idleFlow = 0.00008f;
        break;

    case EngineKind::Electric:
        // Flat torque to the base speed, then constant power. No idle, no
        // stall, no heat model worth the name and no fuel - an EV's energy is
        // metered in kWh somewhere else, so fuelUsed() stays at zero here.
        s.name = "permanent magnet motor";
        s.cylinders = 0; s.layout = EngineLayout::None;
        s.idleRpm = 0.0f;     s.stallRpm = 0.0f;
        s.peakTorqueRpm = 4200.0f; s.peakPowerRpm = 4200.0f;
        s.redlineRpm = 13000.0f; s.limiterRpm = 15000.0f;
        s.peakTorque = 320.0f; s.inertia = 0.09f;
        s.frictionNm = 2.0f;  s.frictionPerRad = 0.006f;
        s.pumpingNm = 6.0f;                          // stands in for iron losses
        s.throttleLag = 40.0f; s.lowEndFill = 0.0f;  // torque follows current
        s.starterTorque = 0.0f; s.crankTime = 0.0f;
        s.overrunPop = 0.0f;  s.coldTorque = 1.0f;
        s.bsfc = 0.0f;        s.idleFlow = 0.0f;
        s.regenTorque = 0.38f;                   // one-pedal deceleration
        s.curve.pts = { {0.0f, 1.0f}, {4200.0f, 1.0f}, {6000.0f, 0.70f},
                        {9000.0f, 0.47f}, {12000.0f, 0.35f}, {15000.0f, 0.28f} };
        break;

    default: break;
    }
    return s;
}

// --------------------------------------------------------------- layout -----
const char* engineLayoutName(EngineLayout l) {
    static const char* const n[] = { "inline", "v", "cross_v8", "v_twin", "none" };
    static_assert(sizeof n / sizeof n[0] == (size_t)EngineLayout::Count, "a name for each");
    return (size_t)l < (size_t)EngineLayout::Count ? n[(size_t)l] : "?";
}

EngineFiring engineFiring(const EngineSpec& s) {
    EngineFiring f;
    if (s.layout == EngineLayout::None) return f;
    f.count = std::min(std::max(s.cylinders, 1), kMaxCylinders);
    for (int i = 0; i < f.count; ++i) {
        f.at[i] = 720.0f * (float)i / (float)f.count;
        f.bank[i] = s.layout == EngineLayout::V ? (uint8_t)(i & 1) : (uint8_t)0;
    }
    if (s.layout == EngineLayout::VTwin && f.count == 2) { f.at[1] = 315.0f; f.bank[1] = 1; }
    if (s.layout == EngineLayout::CrossV8 && f.count == 8) {
        // 1-8-7-2-6-5-4-3, odd ones on the left.
        static const uint8_t side[8] = { 0, 1, 0, 1, 1, 0, 1, 0 };
        for (int i = 0; i < 8; ++i) f.bank[i] = side[i];
    }
    return f;
}

// --------------------------------------------------------------- setup ------
void Engine::init(const EngineSpec& s, bool running) {
    m_spec  = s;
    m_curve = s.curve.empty() ? makeCurve(s) : s.curve;

    const bool ev = (s.kind == EngineKind::Electric);
    m_ignition = true;
    m_running  = running || ev;
    m_omega    = m_running ? rpmToRad(s.idleRpm) : 0.0f;
    m_torque = 0.0f; m_throttle = 0.0f; m_butterfly = 0.0f; m_gov = 0.0f;
    m_pedal = 0.0f; m_idleTrim = 0.0f; m_boost = 0.0f;
    m_coolant  = running ? s.coolantRunC : s.ambientC;
    m_loadNorm = 0.0f;
    m_fuelUsed = 0.0f; m_fuelFlow = 0.0f;
    m_cutTimer = 0.0f; m_crankTimer = 0.0f; m_stallTimer = 0.0f;
    m_starterOn = false; m_autoStarter = false;
    m_care = EngineCare();
    m_seized = m_saving = false;
    m_bearing = m_coolant;
    m_audio = EngineAudio();
}

void Engine::retune(const EngineSpec& s) {
    m_spec  = s;
    m_curve = s.curve.empty() ? makeCurve(s) : s.curve;
    m_boost = std::min(m_boost, s.boostMax);
}

void Engine::mend() {
    const float used = m_fuelUsed;
    init(EngineSpec(m_spec), true);
    m_fuelUsed = used;
}

void Engine::seize() {
    m_seized = true;
    stall();
    m_starterOn = m_autoStarter = false;
}

void Engine::putHeat(float coolantC, float bearingC, bool seized, bool running) {
    m_coolant = coolantC;
    m_bearing = bearingC;
    m_seized = seized;
    m_running = running && !seized;
    m_omega = m_running ? std::max(m_omega, rpmToRad(m_spec.idleRpm)) : 0.0f;
}

void Engine::setIgnition(bool on) {
    m_ignition = on;
    if (!on) {
        m_running = false;
        m_starterOn = m_autoStarter = false;
        m_idleTrim = 0.0f;
    } else if (m_spec.kind == EngineKind::Electric && !m_seized) {
        m_running = true;
    }
}

void Engine::crank() {
    m_ignition = true;
    if (m_running || m_seized || !m_care.starter) return;
    m_starterOn = m_autoStarter = true;
    m_crankTimer = 0.0f;
}

void Engine::stall() {
    m_running = false;
    m_idleTrim = 0.0f;
    m_crankTimer = 0.0f;
    m_stallTimer = 0.0f;
}

float Engine::rnd01() {
    m_rng ^= m_rng << 13; m_rng ^= m_rng >> 17; m_rng ^= m_rng << 5;
    return (float)(m_rng >> 8) * (1.0f / 16777216.0f);
}

float Engine::curveAt(float rpm) const { return m_curve.eval(rpm); }

// How warm it is, 0 = stone cold, 1 = at the thermostat.
static float warmFrac(const EngineSpec& s, float coolant) {
    return invlerp(s.ambientC, s.coolantRunC - 12.0f, coolant);
}

// Cold oil is thicker. The viscous term is the one that cares; dry rubbing
// is almost the same hot or cold. Square so the last few degrees of warmup
// drop the drag the way a real sump does once the oil is actually moving.
static float oilMul(const EngineSpec& s, float coolant) {
    const float cold = 1.0f - warmFrac(s, coolant);
    return 1.0f + 1.8f * cold * cold;
}

// ------------------------------------------------------------- torque -------
float Engine::wotTorque(float rpm) const {
    float boostMul = 1.0f + m_boost * m_spec.boostTorque;
    float coldMul  = lerpf(m_spec.coldTorque, 1.0f, warmFrac(m_spec, m_coolant));
    // Past the thermostat the radiator is losing: ignition is pulled and the
    // torque fades instead of the motor cooking itself with a flat curve.
    float hot    = saturate((m_coolant - m_spec.coolantRunC) / 22.0f);
    float hotMul = lerpf(1.0f, m_spec.hotTorque, hot);
    return m_spec.peakTorque * curveAt(rpm) * boostMul * coldMul * hotMul;
}

// How much of the wide open torque a given throttle opening actually makes. A
// quarter throttle at 800 rpm is most of the air the engine can swallow anyway,
// which is the whole reason a car can be driven away from rest at all; at the
// limiter the plate is the only thing that matters and this collapses to 1:1.
float Engine::cylinderFill(float rpm, float throttle) const {
    float rpmN = saturate(rpm / std::max(m_spec.limiterRpm, 1.0f));
    return saturate(throttle * (1.0f + m_spec.lowEndFill * (1.0f - rpmN)));
}

// The valves open at the top of the compression stroke: every stroke is a
// brake, so it grows with the revs and is gone before the idle governor would
// have to fight it.
float Engine::engineBrakeTorque(float rpm) const {
    if (m_spec.brakeTorque <= 0.0f || m_brakeLever <= 0.0f || m_pedal > 0.05f) return 0.0f;
    return m_spec.brakeTorque * m_brakeLever * clampf(rpm / std::max(m_spec.redlineRpm, 1.0f), 0.0f, 1.2f) *
           saturate((rpm - m_spec.idleRpm * 1.25f) / 200.0f);
}

float Engine::brakingTorque(float rpm) const {
    // Same losses prepare() subtracts at this rpm, so a HUD or an AI that
    // asks "how hard will it pull back" matches the crank this frame.
    float w = rpmToRad(rpm);
    float moving = saturate(w * 0.5f);
    float fill = cylinderFill(rpm, m_throttle);
    float fric = m_spec.frictionNm * moving + m_spec.frictionPerRad * w *
                 oilMul(m_spec, m_coolant);
    float pump = m_spec.pumpingNm * saturate(rpm / std::max(m_spec.redlineRpm, 1.0f)) *
                 (1.0f - fill) * moving;
    float regen = 0.0f;
    if (m_spec.kind == EngineKind::Electric && m_spec.regenTorque > 0.0f &&
        m_pedal < 0.08f && rpm > 60.0f) {
        regen = m_spec.peakTorque * m_spec.regenTorque *
                (1.0f - saturate(m_pedal / 0.08f)) * saturate(rpm / 900.0f);
    }
    return -(fric + pump + regen + engineBrakeTorque(rpm));
}

float Engine::peakOutputKW() const {
    float mul = 1.0f + m_spec.boostMax * m_spec.boostTorque;
    float best = 0.0f;
    for (float r = std::max(m_spec.idleRpm, 500.0f); r <= m_spec.limiterRpm; r += 50.0f)
        best = std::max(best, powerKW(m_spec.peakTorque * curveAt(r) * mul, r));
    return best;
}

// -------------------------------------------------------------- idle --------
// Feed forward + PI. The feed forward is the throttle that exactly pays for the
// engine's own losses at the idle target, so the PI only ever has to trim -
// which means the same gains work for a 600 Nm V8 and for a 600cc bike.
float Engine::governedThrottle(float pedal, float dt) {
    if (!m_running || m_spec.kind == EngineKind::Electric || m_spec.idleRpm <= 0.0f) {
        m_idleTrim = 0.0f;
        return 0.0f;
    }
    float cold   = 1.0f - warmFrac(m_spec, m_coolant);
    float target = m_spec.idleRpm + m_spec.coldIdleRpm * cold;
    float r      = rpm();

    // Well above idle the governor has no business being awake - that is what
    // keeps a lift at 4000 rpm from hanging the revs.
    if (r > target + 500.0f) {
        m_idleTrim = damp(m_idleTrim, 0.0f, 2.0f, dt);
        return 0.0f;
    }

    float loss = m_spec.frictionNm +
                 m_spec.frictionPerRad * rpmToRad(target) * oilMul(m_spec, m_coolant) +
                 m_spec.pumpingNm * saturate(target / m_spec.redlineRpm);
    float cap  = wotTorque(target);
    // The feed forward is a cylinder fill; hand back the throttle that buys it.
    float fill = cap > 1.0f ? saturate(loss / cap) : 0.20f;
    float rpmN = saturate(target / std::max(m_spec.limiterRpm, 1.0f));
    float ff   = fill / (1.0f + m_spec.lowEndFill * (1.0f - rpmN));

    float err = target - r;
    m_idleTrim = clampf(m_idleTrim + err * m_spec.idleI * dt,
                        -m_spec.idleTrimMax, m_spec.idleTrimMax);

    float out = ff + err * m_spec.idleP + m_idleTrim;
    return saturate(out) * (1.0f - saturate(pedal * 3.0f));
}

// -------------------------------------------------------------- turbo -------
void Engine::updateTurbo(float dt, float pedal) {
    if (m_spec.boostMax <= 0.0f) { m_boost = 0.0f; return; }

    float spool  = invlerp(m_spec.spoolRpm, m_spec.spoolFullRpm, rpm());
    // Exhaust mass flow, not the plate: a cracked throttle at 4000 rpm still
    // spins a turbo, a wide-open one at idle does not. The butterfly is
    // already inside cylinderFill.
    float exhaust = cylinderFill(rpm(), m_butterfly) * spool;
    float demand = saturate(m_butterfly * 1.15f);
    float target = (m_running && m_cutTimer <= 0.0f)
                 ? m_spec.boostMax * exhaust : 0.0f;

    // Anti-lag: keep the turbine lit off the throttle so the next stab of
    // pedal is not waiting on the spool. Street cars leave antiLag at 0 and
    // just dump the pressure; a rally map holds most of it and pops.
    if (m_spec.antiLag > 0.0f && m_running && m_cutTimer <= 0.0f &&
        rpm() > m_spec.spoolRpm * 0.85f) {
        float hold = m_spec.boostMax * spool * saturate(m_spec.antiLag);
        if (demand < 0.25f) target = std::max(target, hold * 0.88f);
    }

    bool  rising = target > m_boost;
    float tau    = std::max(rising ? m_spec.spoolTime : m_spec.blowoffTime, 0.01f);
    // Coming down with anti-lag still in is not a dump-valve event.
    if (m_spec.antiLag > 0.20f && demand < 0.25f)
        tau = std::max(tau, m_spec.spoolTime * 0.55f);
    float before = m_boost;
    m_boost = damp(m_boost, target, 1.0f / tau, dt);

    // Dump valve: the driver lifted with pressure still in the pipes, and
    // nothing is holding that pressure in (no anti-lag).
    if (m_spec.antiLag < 0.15f &&
        m_pedal - pedal > 0.25f && before > 0.25f * m_spec.boostMax) {
        m_audio.blowoff = true;
        ++m_audio.dumps;
    }
}

// ------------------------------------------------------------ thermal -------
// The balance an engine keeps with its radiator holed or its pump stopped. A
// good quarter of what the fuel holds ends in the walls; the radiator was
// sized to carry that away flat out; what is left of it carries its share, and
// the air round the block very little.
void Engine::updateHeat(float dt) {
    const bool  ev = m_spec.kind == EngineKind::Electric;
    const float flatOut = peakOutputKW() * 1000.0f;
    const float in = !m_running ? 0.0f : ev ? 0.08f * std::fabs(m_torque) * m_omega : 0.28f * 43.0e6f * m_fuelFlow;
    const float most = ev ? 0.08f * flatOut : 0.28f * 43.0e6f * m_spec.bsfc * flatOut;
    const float perK = 1.2f * most / std::max(m_spec.coolantRunC - m_spec.ambientC, 1.0f);
    const float over = m_coolant - m_spec.ambientC;
    const float open = saturate((m_coolant - m_spec.coolantRunC + 8.0f) / 8.0f);   // the thermostat
    const float out = (m_care.cooling * perK * open + 12.0f) * over;
    // The share the radiator carries is stiff against so little metal.
    m_coolant += (in - out) * dt / (m_care.heatMass + (m_care.cooling * perK * open + 12.0f) * dt);
    if (ev) {
        if (m_coolant > m_spec.coolantRunC + 50.0f) m_saving = true;
        else if (m_coolant < m_spec.coolantRunC + 10.0f) m_saving = false;
    } else if (m_coolant > m_spec.coolantRunC + 110.0f) {
        seize();                             // the pistons have grown into the bores
    }
}

// Without pressure the crank rubs on its shells: several times the friction,
// all of it into a few kilos of metal, and the hotter they are the harder they
// rub. Idling that takes minutes, at speed under one.
void Engine::updateBearings(float dt) {
    const float dry = 1.0f - m_care.oil;
    if (dry <= 0.0f || m_spec.kind == EngineKind::Electric) { m_bearing = m_coolant; return; }
    const float over = std::max(m_bearing - m_coolant, 0.0f);
    const float rub = (m_spec.frictionNm + m_spec.frictionPerRad * m_omega) * m_omega;
    const float shells = 0.17f * m_care.heatMass;
    const float smeared = std::max(m_bearing - m_spec.coolantRunC, 0.0f) / 40.0f;
    m_bearing += (6.0f * dry * rub * (1.0f + smeared) / shells - over / 60.0f) * dt;
    if (m_bearing > m_spec.coolantRunC + 140.0f) seize();
}

void Engine::updateThermal(float dt) {
    updateBearings(dt);
    if (m_care.cooling < 1.0f) { updateHeat(dt); return; }
    float rest = m_running ? m_spec.coolantRunC : m_spec.ambientC;
    float rate = m_spec.warmupRate *
                 (m_running ? (0.35f + 0.50f * m_loadNorm) : 0.25f);
    // A 0-100 must not cook the motor - that is eight seconds. Heat soak is
    // a long-pull thing: about 0.18 C/s at WOT, so half a minute past the
    // thermostat is when the ignition pull actually shows up.
    if (m_running && m_loadNorm > 0.50f)
        m_coolant += (m_loadNorm - 0.42f) * 0.31f * dt;
    else
        m_coolant = damp(m_coolant, rest, rate, dt);
    m_coolant = clampf(m_coolant, m_spec.ambientC - 4.0f, m_spec.coolantRunC + 26.0f);
}

// ------------------------------------------------------------ limiter -------
void Engine::updateLimiter(float dt) {
    bool petrol = m_spec.kind != EngineKind::Electric &&
                  m_spec.kind != EngineKind::Diesel;
    if (m_cutTimer > 0.0f) {
        m_cutTimer -= dt;
        if (rpm() < m_spec.limiterRpm - m_spec.cutResume) m_cutTimer = 0.0f;
        m_audio.limiter = m_cutTimer > 0.0f;
    } else if (m_running && rpm() >= m_spec.limiterRpm) {
        m_cutTimer = m_spec.cutTime;
        m_audio.limiter = true;
        m_audio.backfire = petrol && m_spec.overrunPop > 0.0f;
        m_audio.pops += m_audio.backfire;
    }
}

// --------------------------------------------------------- per frame --------
void Engine::prepare(float dt, float pedal) {
    pedal = saturate(pedal);
    m_audio.backfire = m_audio.blowoff = m_audio.limiter = false;

    updateLimiter(dt);
    updateThermal(dt);

    // The butterfly cannot snap open; the governor can only ever add to it.
    m_butterfly = damp(m_butterfly, pedal, m_spec.throttleLag, dt);
    m_gov       = governedThrottle(pedal, dt);
    m_throttle  = saturate(std::max(m_butterfly, m_gov));

    updateTurbo(dt, pedal);

    const float r    = rpm();
    const bool  ev   = m_spec.kind == EngineKind::Electric;
    const bool  fed  = m_care.fed && !m_saving;
    const bool  fires= m_running && m_ignition && m_cutTimer <= 0.0f && fed;
    m_audio.firing = fires;

    // Losses. Both fade out near zero speed so a stopped engine sits still
    // instead of buzzing against the integrator.
    const float fill = cylinderFill(r, m_throttle);

    float moving  = saturate(m_omega * 0.5f);
    float fric    = (m_spec.frictionNm * moving +
                     m_spec.frictionPerRad * m_omega * oilMul(m_spec, m_coolant));
    float pump    = m_spec.pumpingNm * saturate(r / m_spec.redlineRpm) *
                    (1.0f - fill) * moving;

    float T = fires ? wotTorque(r) * fill : 0.0f;
    T -= fric + pump;
    if (m_care.oil < 1.0f) T -= 2.0f * (1.0f - m_care.oil) * fric;
    if (m_seized) T = -4.0f * m_spec.peakTorque * saturate(m_omega * 0.1f);

    if (m_spec.brakeTorque > 0.0f) {
        m_pedal = pedal;
        T -= engineBrakeTorque(r);
    }

    // One-pedal regen: the motor becomes a generator the moment the current
    // demand drops. It has to fade out near rest or the car creeps backwards
    // after it has already stopped.
    if (ev && m_running && m_ignition && fed && m_spec.regenTorque > 0.0f) {
        float coast = saturate(1.0f - m_throttle * 1.55f);
        float roll  = saturate((r - 60.0f) / 420.0f);
        T -= m_spec.peakTorque * m_spec.regenTorque * coast * roll;
    }

    // Starter motor: strong while barely turning, gone by cranking speed.
    if (!m_running && m_starterOn && m_ignition && !ev) {
        if (m_care.starter && !m_seized) T += m_spec.starterTorque * saturate(1.0f - r / std::max(m_spec.starterRpm, 1.0f));
        m_crankTimer += dt;
        if (m_crankTimer >= m_spec.crankTime && r > m_spec.starterRpm * 0.55f && fed) {
            m_running = true;
            m_crankTimer = 0.0f;
            // It caught: the first firing strokes throw it clear of stalling.
            m_omega = std::max(m_omega, rpmToRad(m_spec.stallRpm * 1.35f));
            if (m_autoStarter) m_starterOn = m_autoStarter = false;
        }
    } else if (m_running) {
        m_crankTimer = 0.0f;
    }

    m_torque = T;
    m_pedal  = pedal;
}

float Engine::integrate(float dt, float load) {
    float net = m_torque - load;
    m_omega += net / std::max(m_spec.inertia, 1.0e-4f) * dt;

    if (m_omega < 0.0f) m_omega = 0.0f;
    float ceiling = rpmToRad(m_spec.limiterRpm * 1.25f);   // valves meet pistons
    if (m_omega > ceiling) m_omega = ceiling;

    postStep(dt, load);
    return rpm();
}

void Engine::setSpeed(float dt, float omega) {
    m_omega = clampf(omega, 0.0f, rpmToRad(m_spec.limiterRpm * 1.25f));
    // With the clutch locked the driveline dictates the speed, so whatever the
    // crank is making is by definition what the driveline is taking.
    postStep(dt, m_torque);
}

void Engine::postStep(float dt, float load) {
    const float r  = rpm();
    const bool  ev = m_spec.kind == EngineKind::Electric;

    if (m_running && !ev && m_spec.stallRpm > 0.0f && r < m_spec.stallRpm) {
        m_stallTimer += dt;
        if (m_stallTimer >= std::max(m_spec.stallHold, 0.0f)) stall();
    } else {
        m_stallTimer = 0.0f;
    }
    if (!m_ignition) m_running = false;

    // Load for the audio / the thermal model: what fraction of what it could
    // be making is actually being dragged out of it.
    float cap = std::max(wotTorque(std::max(r, m_spec.idleRpm)), 1.0f);
    m_loadNorm = saturate(load / cap);

    // Fuel. Burning work plus the idle trickle - except when the injectors
    // really are shut. A limiter cut is one case; deceleration cutoff is the
    // other: closed throttle, above idle, wheels driving the crank. Anti-lag
    // is the exception that still dumps fuel into a hot exhaust on purpose.
    const float idleTarget = m_spec.idleRpm +
        m_spec.coldIdleRpm * (1.0f - warmFrac(m_spec, m_coolant));
    const bool coasting = !ev && m_throttle < 0.07f &&
                          r > idleTarget + 400.0f && load < -8.0f;
    const bool dfco = coasting && m_spec.antiLag < 0.15f;
    bool fires = m_running && m_ignition && m_cutTimer <= 0.0f && !dfco && m_care.fed;
    if (fires && m_spec.bsfc > 0.0f) {
        float work = std::max(wotTorque(r) * cylinderFill(r, m_throttle), 0.0f) *
                     m_omega * dt;
        float kg   = m_spec.bsfc * work + m_spec.idleFlow * dt;
        if (coasting && m_spec.antiLag > 0.15f)
            kg += m_spec.idleFlow * (1.0f + 4.0f * m_spec.antiLag) * dt;
        m_fuelUsed += kg;
        m_fuelFlow  = dt > 0.0f ? kg / dt : 0.0f;
    } else {
        m_fuelFlow = 0.0f;
    }

    // Unburnt fuel popping in a hot exhaust: closed throttle and high revs. The
    // wheels need not drive the engine: lifting is when the box changes up, and
    // with the clutch open it spits just as well.
    if (m_running && m_spec.overrunPop > 0.0f && m_cutTimer <= 0.0f &&
        m_throttle < 0.08f && r > 0.5f * m_spec.limiterRpm) {
        if (rnd01() < m_spec.overrunPop * dt * 4.0f) {
            m_audio.backfire = true;
            ++m_audio.pops;
        }
    }

    m_audio.rpm      = r;
    m_audio.rpmNorm  = invlerp(m_spec.idleRpm, m_spec.limiterRpm, r);
    m_audio.load     = m_loadNorm;
    m_audio.throttle = m_throttle;
    m_audio.drag     = saturate(-load / cap);
    m_audio.boost    = m_spec.boostMax > 0.0f ? saturate(m_boost / m_spec.boostMax) : 0.0f;
    m_audio.cranking = cranking();
}

float Engine::update(float dt, float throttle, float load) {
    prepare(dt, throttle);
    return integrate(dt, load);
}

} // namespace pm
