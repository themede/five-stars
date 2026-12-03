// =============================================================================
//  Wasted.h - what happens when the body runs out of blood.
//
//  Health already goes to zero. Nothing used to happen next. The legs kept
//  healing four points a second, F9 was the only way back, and a fight that
//  actually won against the player was a number on the title bar. A town
//  that can hurt you has to also know what it does when it wins.
//
//  This is that missing machine. It is not the police (src/game/Wanted.h
//  is heat and stars). It is the hospital:
//
//      Alive     health > 0, cash is yours, the pad is a clinic
//      Banner    WASTED is held on the glass, the fade comes in
//      Warp      one consume: a pose on the hospital pad and a bill
//      Recover   short lock so you do not shoot the nurse
//
//  The hospital is a pose, not a building. Main teleports. Standing on the
//  pad and pressing E is the voluntary version of the same bill: a patch-up
//  you walked to, instead of one you woke up into.
//
//  Units: metres, seconds, integer dollars. Same LH coords as the rest.
//  Drawing goes through DevUI so the overlay pass is the only one.
// =============================================================================
#pragma once
#include <cstdint>
#include "../core/Math.h"

namespace pm {

class DevUI;

enum class WastedPhase : int { Alive = 0, Banner, Warp, Recover };

const char* wastedPhaseName(WastedPhase p);

struct WastedConfig {
    float bannerHold  = 2.55f;   // seconds the word stays up
    float fadeInFrom  = 0.70f;   // when the glass starts going black
    float recoverHold = 1.35f;   // lock after the teleport
    float padRadius   = 3.2f;    // XZ disc the clinic owns
    int   startCash   = 750;
    int   minBill     = 40;      // hospital never sends a smaller invoice
    float billFrac    = 0.10f;   // ... unless you are poorer than that
};

// Pose the caller applies. `eject` means the cut started in a seat.
struct WastedWarp {
    Vec3  pos;
    float yaw   = 0.0f;
    int   bill  = 0;
    bool  eject = false;
};

// How much the desk asks for a forced visit. A tenth of what you are
// carrying, floored at `minBill`, and never more than you have.
int hospitalBill(int cash, const WastedConfig& cfg);

// Walk-in price: eighty dollars for an empty bar, nothing for a full one.
int treatCost(float health);

class Wasted {
public:
    WastedConfig cfg;

    void init(const Vec3& hospital, float yaw = 0.0f, int cash = -1);
    void reset();                   // cancel a cut; the wallet stays

    void setHospital(const Vec3& p, float yaw = 0.0f);
    const Vec3& hospital() const { return m_hospital; }
    float hospitalYaw() const { return m_hospitalYaw; }

    // The car seat is the caller's fact. Stored so a warp can ask for an eject.
    void setDriving(bool on) { m_driving = on; }

    // One frame. Health is observed here: crossing through zero starts the cut.
    // `pos` is the body, so the pad test and the prompt have somewhere to look.
    void update(float dt, float health, const Vec3& pos);

    // True once, the frame the banner finishes. Applies the bill.
    bool consumeWarp(WastedWarp& out);

    // Walk-in. False if you are mid-cut, off the pad, already full, or broke.
    bool treat(float& health);

    bool  nearPad() const { return nearPad(m_pos); }
    bool  nearPad(const Vec3& p) const;

    WastedPhase phase() const { return m_phase; }
    bool  alive() const { return m_phase == WastedPhase::Alive; }
    bool  locked() const { return m_phase != WastedPhase::Alive; }
    bool  canHeal() const { return m_phase == WastedPhase::Alive; }
    bool  wasting() const {
        return m_phase == WastedPhase::Banner || m_phase == WastedPhase::Warp;
    }

    float fade() const { return m_fade; }
    float hold() const { return m_t; }
    int   cash() const { return m_cash; }
    int   lastBill() const { return m_lastBill; }
    float billFlash() const { return m_billFlash; }

    void setCash(int n);
    void give(int n);
    bool pay(int n);

    // "E  treatment $40", or "CITY HOSPITAL" when you are already well.
    const char* prompt() const { return m_prompt; }

    void draw(DevUI& ui, float screenW, float screenH) const;

private:
    void beginCut();
    void fillWarp();
    void charge(int bill);
    void refreshPrompt(float health);

    WastedPhase m_phase = WastedPhase::Alive;
    Vec3  m_hospital;
    float m_hospitalYaw = 0.0f;
    Vec3  m_pos;
    float m_t = 0.0f;
    float m_fade = 0.0f;
    int   m_cash = 750;
    int   m_pendingBill = 0;
    int   m_lastBill = 0;
    float m_billFlash = 0.0f;
    bool  m_driving = false;
    bool  m_eject = false;
    bool  m_billed = false;
    WastedWarp m_ready;
    char  m_prompt[40] = {};
};

} // namespace pm
