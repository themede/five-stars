// =============================================================================
//  BodyHeat.h - the body as a heat engine, not a comfort slider.
//
//  Weather already has an air temperature, a wind, a wetness and a sun.
//  Water already has a temperature. Wind already has a chill. Character
//  already has effort. None of them knew what those numbers do to a person
//  who is made of water and has to keep 37 C in the middle.
//
//  This is that missing balance. Two nodes - core and skin - and the watts
//  that move between them and the world:
//
//    1. METABOLISM. Rest is ~1.2 W/kg. Walking, a punch, a sprint: the same
//       effort the legs already publish, turned into heat. Shivering is extra
//       heat the core buys when it is losing, and it costs the same muscles.
//    2. CLOTHES. Clo is insulation, not a costume. A coat is a resistor
//       between skin and air. In water the coat collapses and the resistor
//       almost goes away - that is why a soaked jacket does not save you.
//    3. CONVECTION AND RADIATION. Wind raises the film coefficient; still
//       air does not. The sun is a radiant load on the skin, shade kills it.
//    4. EVAPORATION. Sweat when the core is hot, and obligatory loss from
//       wet clothes in the rain. Humidity caps how much of that actually
//       leaves; a wet street in still air does not cool you the way a wind
//       does.
//    5. WATER. Immersion is a different medium. Water takes heat ~25x faster
//       than air at the same temperature, which is why the sea is the thing
//       that kills you, not the night on the beach.
//
//  The rest of the game only ever asks questions:
//      update()      - one frame of the balance, given the weather
//      coreC/skinC() - degrees Celsius
//      comfort()     - -1 cold .. +1 hot, 0 is a street at 18 C in a jacket
//      staminaMul()  - what the legs have left once the core is busy
//      dexterity()   - what the hands have left once the skin is cold
//
//  Nothing here draws, and nothing here knows what weather IS. Air, wind,
//  wetness, sun and immersion are numbers. Units: C, W, kg, m, s, m/s.
// =============================================================================
#pragma once
#include "../core/Math.h"
#include "Physique.h"

namespace pm {

// Everything outside the body that the balance reads. All of it optional -
// defaults are a still 18 C room, which is what a module test wants.
struct ThermalEnv {
    float airC     = 18.0f;     // dry-bulb, C
    float radiantC = 18.0f;     // mean radiant temperature, C
    float wind     = 0.20f;     // m/s of air past the skin
    float humidity = 0.50f;     // 0..1 relative
    float wetness  = 0.0f;      // 0..1, rain in the clothes
    float immersed = 0.0f;      // 0..1 of the skin in water
    float waterC   = 16.0f;     // C, only used while immersed
    float sun      = 0.0f;      // 0..1, clear noon is 1
    float shade    = 0.0f;      // 0..1, 1 = no solar load
    float fire     = 0.0f;      // 0..1, flame on the skin. Shade does not kill it.
};

// Street clothes are ~0.6 clo. A T-shirt is 0.3, a winter coat is 1.4.
struct ThermalClothing {
    float clo   = 0.60f;
    float cover = 0.85f;        // fraction of skin the cloth actually covers
};

// What one body is doing, in the same currency Character already has.
// gait 0 walk / 1 jog / 2 sprint, effort 0 fresh .. 1 empty (unused for
// power - the gait is the load; effort is how spent the legs already are).
struct ThermalWork {
    int   gait   = -1;          // -1 rest, 0 walk, 1 jog, 2 sprint
    float effort = 0.0f;        // 0..1, folds into stamina, not into watts
    float extraW = 0.0f;        // punches, carrying, anything else, watts
};

struct ThermalSettings {
    float basalWkg     = 1.25f;     // rest metabolism, W/kg
    float workWalk     = 85.0f;     // extra watts above basal
    float workJog      = 220.0f;
    float workSprint   = 520.0f;
    float shiverMaxW   = 150.0f;    // extra heat the core can buy
    float sweatMaxW    = 520.0f;    // evaporative ceiling, dry air
    float skinFrac     = 0.05f;     // skin's share of the heat capacity
    float heatCap      = 3470.0f;   // J/(kg K), tissue
    float cloToR       = 0.155f;    // m^2 K / W per clo
    float waterH       = 260.0f;    // W/m^2 K, forced convection in water
    float solarWm2     = 260.0f;    // absorbed solar at sun=1, shade=0
    float fireWm2      = 520.0f;    // absorbed flame at fire=1, not killed by shade
    float vasoMin      = 7.2f;      // W/m^2 K, core-skin conductance, cold
    float vasoSpan     = 16.0f;     // extra conductance when flushed
    float waterVaso    = 1.9f;      // immersion multiplies conductance (no shell)
};

class BodyHeat {
public:
    void init();
    void init(const Physique& p);
    void reset();                   // 37 / 33, dry, no shiver

    void setBody(float massKg, float heightM);
    void applyPhysique(const Physique& p);
    const Physique& physique() const { return m_phys; }

    void setClothing(const ThermalClothing& c) { m_clo = c; }
    const ThermalClothing& clothing() const { return m_clo; }

    void setWork(const ThermalWork& w) { m_work = w; }
    void setGait(int gait) {
        if (gait < 0)       m_work.gait = -1;
        else if (gait >= 2) m_work.gait = 2;
        else                m_work.gait = gait;
    }
    void setExtraWatts(float w) { m_work.extraW = std::max(0.0f, w); }

    // One step. `env` is the weather this frame. Safe at any dt; the nodes
    // are clamped so a 0.25 s hitch cannot cook or freeze the body.
    void update(float dt, const ThermalEnv& env);

    float coreC() const { return m_core; }
    float skinC() const { return m_skin; }

    // -1 shivering and miserable, 0 a jacket on an 18 C street, +1 sweating.
    float comfort() const;
    float shiver() const { return m_shiver; }
    float sweat()  const { return m_sweat; }
    float wetSkin() const { return m_wet; }

    bool hypothermic()  const { return m_core < 35.0f; }
    bool hyperthermic() const { return m_core > 38.5f; }
    bool collapsing()   const { return m_core < 32.0f || m_core > 40.0f; }

    // 1 = the legs are free. Drops as the core spends itself on heat or cold.
    float staminaMul() const;
    // 1 = full hands. Falls with skin temperature (fingers first).
    float dexterity() const;

    float metabolism() const { return m_met; }     // W, including shiver
    float heatLoss()   const { return m_loss; }    // W leaving the skin
    float area()       const { return m_area; }    // m^2, DuBois

    // Tests, and a load/save. Not a cheat - a body that just climbed out of
    // the sea starts colder than 37, and this is how the world says so.
    void setCoreC(float c);
    void setSkinC(float c);

    ThermalSettings settings;

private:
    void  refreshShape();
    float basalW() const;
    float workW() const;
    float filmH(float wind) const;

    Physique       m_phys;
    ThermalClothing m_clo;
    ThermalWork    m_work;

    float m_core = 37.0f;
    float m_skin = 33.0f;
    float m_shiver = 0.0f;
    float m_sweat  = 0.0f;
    float m_wet    = 0.06f;
    float m_met    = 0.0f;
    float m_loss   = 0.0f;
    float m_area   = 1.86f;
};

// Street defaults: 18 C, light breeze, half humidity, jacket.
ThermalEnv thermalStreet(float airC, float windMs, float rain = 0.0f,
                         float sun = 0.0f, float shade = 0.0f);

const char* thermalStateName(const BodyHeat& b);

} // namespace pm
