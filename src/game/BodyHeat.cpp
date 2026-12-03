#include "BodyHeat.h"
#include <cmath>
#include <algorithm>

namespace pm {
namespace {

float duboisArea(float mass, float height) {
    mass = std::max(mass, 20.0f);
    height = std::max(height, 0.8f);
    return 0.20247f * std::pow(mass, 0.425f) * std::pow(height, 0.725f);
}

// Tetens, kPa. Fine from -10 C to 45 C, which is the whole range a body sees.
float psatKpa(float tC) {
    return 0.6108f * std::exp(17.27f * tC / (tC + 237.3f));
}

} // namespace

ThermalEnv thermalStreet(float airC, float windMs, float rain, float sun, float shade) {
    ThermalEnv e;
    e.airC = airC;
    e.radiantC = airC + sun * (1.0f - saturate(shade)) * 8.0f;
    e.wind = std::max(windMs, 0.0f);
    e.humidity = clampf(0.45f + rain * 0.40f, 0.15f, 0.98f);
    e.wetness = saturate(rain);
    e.sun = saturate(sun);
    e.shade = saturate(shade);
    return e;
}

const char* thermalStateName(const BodyHeat& b) {
    if (b.collapsing() && b.coreC() < 33.0f) return "severe-hypothermia";
    if (b.hypothermic())                     return "hypothermia";
    if (b.collapsing() && b.coreC() > 40.0f) return "heat-stroke";
    if (b.hyperthermic())                    return "heat-stress";
    if (b.shiver() > 0.35f)                  return "shivering";
    if (b.sweat() > 0.35f)                   return "sweating";
    if (b.comfort() < -0.35f)                return "cold";
    if (b.comfort() >  0.35f)                return "warm";
    return "neutral";
}

void BodyHeat::init() {
    m_phys = Physique();
    m_clo = ThermalClothing();
    m_work = ThermalWork();
    settings = ThermalSettings();
    refreshShape();
    reset();
}

void BodyHeat::init(const Physique& p) {
    init();
    applyPhysique(p);
}

void BodyHeat::reset() {
    m_core = 37.0f;
    m_skin = 33.0f;
    m_shiver = 0.0f;
    m_sweat = 0.0f;
    m_wet = 0.06f;
    m_met = basalW();
    m_loss = 0.0f;
}

void BodyHeat::setBody(float massKg, float heightM) {
    m_phys.mass = std::max(massKg, 20.0f);
    m_phys.height = std::max(heightM, 0.8f);
    refreshShape();
}

void BodyHeat::applyPhysique(const Physique& p) {
    m_phys = p;
    refreshShape();
}

void BodyHeat::refreshShape() {
    m_area = duboisArea(m_phys.mass, m_phys.height);
}

void BodyHeat::setCoreC(float c) { m_core = clampf(c, 26.0f, 43.0f); }
void BodyHeat::setSkinC(float c) { m_skin = clampf(c, 8.0f, 44.0f); }

float BodyHeat::basalW() const {
    return settings.basalWkg * std::max(m_phys.mass, 20.0f);
}

float BodyHeat::workW() const {
    // -1 is standing still. 0/1/2 match Character's walk / jog / sprint.
    float g = 0.0f;
    if      (m_work.gait == 0) g = settings.workWalk;
    else if (m_work.gait == 1) g = settings.workJog;
    else if (m_work.gait >= 2) g = settings.workSprint;
    // A spent body is not producing the same mechanical power - the heat
    // still comes, just less of it, because they have already slowed down.
    const float spent = 1.0f - 0.35f * saturate(m_work.effort);
    return g * spent + std::max(0.0f, m_work.extraW);
}

float BodyHeat::filmH(float wind) const {
    // Still air is natural convection. Wind adds the usual sqrt law.
    const float v = std::max(wind, 0.05f);
    return 3.6f + 5.5f * std::sqrt(v);
}

void BodyHeat::update(float dt, const ThermalEnv& env) {
    if (dt <= 0.0f) return;
    dt = std::min(dt, 0.25f);

    const float A = std::max(m_area, 0.6f);
    const float mass = std::max(m_phys.mass, 20.0f);
    const float C = settings.heatCap * mass;
    const float Ccore = C * (1.0f - settings.skinFrac);
    const float Cskin = C * settings.skinFrac;

    const float air = env.airC;
    // A flame is a radiant environment, not 18 C air with extra watts
    // glued on. Mean radiant temperature is what a body next to a fire
    // actually sees; shade does not hide it.
    const float rad = env.radiantC + saturate(env.fire) * 72.0f;
    const float wind = std::max(env.wind, 0.0f);
    const float RH = saturate(env.humidity);
    const float rainWet = saturate(env.wetness);
    const float swim = saturate(env.immersed);

    // ---- what the body is trying to do ------------------------------------
    m_shiver = saturate((36.55f - m_core) * 1.35f + (31.5f - m_skin) * 0.07f);
    m_sweat  = saturate((m_core - 37.04f) * 5.2f + (m_skin - 34.4f) * 0.18f);

    const float M = basalW() + workW() + m_shiver * settings.shiverMaxW;
    m_met = M;
    // Mechanical work leaves as motion, not heat. A sprint is ~20% efficient.
    const float Wmech = workW() * 0.20f;

    // ---- clothes. Water crushes the trapped air. Rain only soaks it. ------
    float clo = std::max(m_clo.clo, 0.02f);
    clo *= lerpf(1.0f, 0.18f, swim);
    clo *= lerpf(1.0f, 0.72f, rainWet * (1.0f - swim));
    const float Rcl = clo * settings.cloToR;
    const float fcl = 1.0f + 0.28f * clo;
    const float cover = saturate(m_clo.cover);

    const float hc = filmH(wind);
    const float hr = 4.6f;                              // linearised radiation
    const float h  = hc + hr;
    // Operative temperature: the one number a clothed body actually sees.
    const float Top = (hc * air + hr * rad) / std::max(h, 0.20f);

    // Series: skin -> clothing resistance -> film. Bare fraction skips Rcl.
    // Convective and radiant loss share this one path - counting them
    // separately double-counts the film and freezes a jacketed body at 20 C.
    const float ItotClo  = Rcl + 1.0f / std::max(fcl * h, 0.20f);
    const float ItotBare = 1.0f / std::max(h, 0.20f);
    const float Itot = lerpf(ItotBare, ItotClo, cover);
    const float Qdry = A * (m_skin - Top) / std::max(Itot, 0.02f);

    // Solar is a load on the projected area, killed by shade. Clothes steal
    // some of it; they do not zero it.
    const float solar = saturate(env.sun) * (1.0f - saturate(env.shade));
    const float Qsun  = solar * settings.solarWm2 * A * 0.40f
                      * (0.55f + 0.45f * (1.0f - cover));

    // A flame is a load on the skin, not a second sun. Shade is a roof;
    // it does not hide you from a fire you are standing in.
    const float Qfire = saturate(env.fire) * settings.fireWm2 * A * 0.42f
                      * (0.60f + 0.40f * (1.0f - cover));

    // ---- evaporation. Lewis relation, wettedness from sweat and rain. -----
    const float he = 16.5f * hc;
    const float dp = std::max(0.0f, psatKpa(m_skin) - RH * psatKpa(air));
    const float Emax = std::max(0.0f, he * A * dp);
    m_wet = saturate(0.06f + 0.94f * m_sweat + 0.70f * rainWet);
    // Clothes block vapour. A soaked coat does not - the water is already
    // on the outside.
    const float vapResist = lerpf(1.0f, 0.42f, cover * saturate(1.0f - rainWet));
    const float Qevap = std::min(Emax * m_wet * vapResist,
                                 settings.sweatMaxW * (0.25f + 0.75f * m_sweat)
                                 + rainWet * 90.0f);

    // Breathing is a small, reliable leak. ~1% of metabolism plus humidity.
    const float Qres = 0.0013f * M * (34.0f - RH * 20.0f);

    // ---- water. The sea does not care about your jacket. ------------------
    float Qwater = 0.0f;
    if (swim > 1.0e-4f) {
        const float hw = settings.waterH * (0.70f + 0.30f * std::sqrt(std::max(wind, 0.2f)));
        Qwater = swim * hw * A * (m_skin - env.waterC);
    }

    // ---- core <-> skin. Vasodilation when the core is hot. Immersion
    // strips the vasoconstricted shell: you cannot keep a warm core behind
    // cold skin when the whole body is in the sea.
    const float vaso = saturate((m_core - 36.75f) * 2.8f);
    const float kcs  = (settings.vasoMin + settings.vasoSpan * vaso) * A
                     * (1.0f + settings.waterVaso * swim);
    // A slice of the water loss bypasses the skin node (head, neck, groin).
    const float Qcs  = kcs * (m_core - m_skin) + 0.16f * Qwater;

    const float Qout = Qdry + Qevap + Qwater - Qsun - Qfire;
    m_loss = Qout;

    float dCore = (M - Wmech - Qcs - Qres) / Ccore;
    float dSkin = (Qcs - Qout) / Cskin;

    m_core = clampf(m_core + dCore * dt, 26.0f, 43.0f);
    m_skin = clampf(m_skin + dSkin * dt, 8.0f, 44.0f);
}

float BodyHeat::comfort() const {
    // A jacket on an 18-20 C street settles the skin near 31 C, not 34 -
    // that is the "nothing to notice" point this model actually lives at.
    const float skinErr = (m_skin - 31.2f) / 5.0f;
    const float coreErr = (m_core - 37.0f) / 1.15f;
    return clampf(0.62f * skinErr + 0.38f * coreErr, -1.0f, 1.0f);
}

float BodyHeat::staminaMul() const {
    const float cold = saturate((36.4f - m_core) / 4.2f);
    const float hot  = saturate((m_core - 37.9f) / 2.3f);
    const float shiverTax = 0.22f * m_shiver;
    const float sweatTax  = 0.12f * m_sweat;
    return clampf(1.0f - 0.58f * cold - 0.62f * hot - shiverTax - sweatTax,
                  0.18f, 1.0f);
}

float BodyHeat::dexterity() const {
    // Fingers follow the skin. Below ~20 C you cannot reload quickly.
    return saturate((m_skin - 16.0f) / 14.0f);
}

} // namespace pm
