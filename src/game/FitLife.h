// =============================================================================
//  FitLife.h - the body of the player, from frame to frame: what main.cpp holds.
//
//      FitLife fit;  fit.start(spec);                  // once
//      fit.frame(dt, FitLife::now(...));               // every frame
//      if (fit.fresh) { fit.fresh = false; ... give fit.who.phys and fit.shape to all who keep a copy }
//      fit.skip(8, doing(Act::Sleep));                 // hours nobody plays
//      save.body = fit.text();   fit.read(save.body);  // one word in the save
//
//  All the rules are in Fitness.h; here is only the clock, the moment when the
//  body looks different enough to be made again, and the words of the save.
//  Wiring, line by line: docs/anatomy/fitness.md.
// =============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include "Fitness.h"

namespace pm {

struct FitLife {
    // Seconds of the body in a second of play: a day in 48 minutes. The sun of the
    // game stands still or runs as it likes; hunger does not follow it.
    static constexpr float kClock = 30.0f;
    static constexpr float kBusy = 0.25f;    // how much of being on the move counts: see now()
    static constexpr float kBreath = 0.03f;  // and of it for the heart: running to the shop makes no runner
    static constexpr float kShows = 0.02f;   // of the scale of FigureShape: less is not seen
    static constexpr float kCarries = 0.01f; // of the mass: less is not felt

    BodySpec    spec;
    FitBody     body;
    FitRules    rules{ kGamePace };
    Person      who;                         // who.phys: what everybody with setBody() gets
    FigureShape shape;                       // the picture that is worn now
    bool        fresh = true;                // who and shape are new: hand them on, then clear it
    // Until the game has food and beds the player eats what he spends and is
    // never short of sleep. With both in the game set it to false.
    bool        selfKept = true;

    void start(const BodySpec& s) { spec = s; body = fitFromSpec(spec); remake(); }
    void start(const BodySpec& s, const FigureShape& f) { spec = s; body = fitFromShape(spec, f); heartOf(body, nearestFigure(f)); remake(); }

    // What the player is doing. `effort` 0 .. 1: of the swimming, or of the blow.
    static Living now(float speed, bool sits, bool swims, float effort, bool climbs, bool fights) {
        Living l = sits ? doing(Act::Sit) : swims ? doing(Act::Swim, effort) : climbs ? doing(Act::Climb)
                 : fights ? doing(Act::Fight, effort) : moving(speed);
        // Eight minutes of jogging are four hours of the body's clock, and a player jogs
        // everywhere: counted in full he runs a marathon a day and wastes away.
        const float rest = doing(Act::Sit).work;
        l.work = rest + (l.work - rest) * kBusy;
        l.cardio *= kBreath;
        for (float& s : l.sets) s *= kBusy;
        return l;
    }
    Living kept(Living l) const {
        if (selfKept) {
            // Somebody lean who grows would pay for it with the last of his fat.
            const float lean = fatShare(body) < lerpf(0.08f, 0.16f, saturate(body.female)) ? 1.1f : 1.0f;
            l.kcal = std::max(l.kcal, lean * (float)(keepKcal(body, l.work) / 24.0));
            l.protein = std::max(l.protein, (float)(1.6 * massOf(body) / 24.0));
            l.sleep = std::max(l.sleep, 1.0f / 3.0f);
        }
        return l;
    }
    void frame(float dt, const Living& l) {
        live(body, (double)dt * kClock, kept(l), rules);
        changed();
    }
    void skip(double hours, const Living& l) { live(body, hours * 3600.0, kept(l), rules); changed(); }
    // For a rig that is still built by height alone: nobody measured the limbs. With
    // rig.build(who.plan) take who.phys. Else fists reckon with an arm 11 cm longer than drawn.
    Physique worn() const { Physique p = who.phys; p.arm = p.leg = p.shoulder = p.eye = 0; return p; }
    // Another figure at once: the sliders of the panel.
    void become(const FigureShape& f) {
        const float most = body.ceiling;
        const double course = body.course, owed = body.owed;
        body = fitFromShape(specOf(body, spec), f);
        heartOf(body, nearestFigure(f));
        body.course = course;
        body.owed = owed;
        if (most == kHelpedCeiling) beyondNature(body, true);      // the help stays, what another figure needed does not
        remake();
    }

    // Bought and taken: ten weeks of the body, seven of its days, five and a half hours of play.
    bool takeCourse() {
        const bool taken = pm::takeCourse(body);
        if (taken) remake();                               // a crash is over at once
        return taken;
    }

    // The kilograms move only when a step of ten minutes is full.
    void changed() {
        if (body.steps == m_seen) return;
        m_seen = body.steps;
        if (shapeStep(shapeOf(body), shape) >= kShows || std::fabs(massOf(body) / who.phys.mass - 1.0) >= kCarries ||
            std::fabs(forceOf(body) * skillOf(body) / m_force - 1) >= 0.04) remake();
    }
    void remake() { who = personOf(body, spec); shape = shapeOf(body); m_seen = body.steps; m_force = forceOf(body) * skillOf(body); fresh = true; }

    // How long the breath of a sprint lasts, over an ordinary one's: for Character::setStamina.
    float breath() const { return clampf(staminaOf(body) * (1.0f - 0.5f * tiredOf(body)), 0.4f, 1.8f); }
    // Health a second of play takes from somebody with nothing left to burn.
    float starving() const { return wastingAway(body) ? 5.0f * kClock / (float)kDay : 0.0f; }

    // The save: one word of letters and digits, fits a line of Save.cpp.
    static constexpr int kText = 2 * (kSpecBytes + kFitBytes);
    std::string text() const {
        uint8_t b[kSpecBytes + kFitBytes];
        packSpec(spec, b);
        packFit(body, b + kSpecBytes);
        std::string s;
        for (uint8_t x : b) { s += "0123456789abcdef"[x >> 4]; s += "0123456789abcdef"[x & 15]; }
        return s;
    }
    // False and nothing changed when the word is damaged, short or of another version.
    bool read(const std::string& s) {
        uint8_t b[kSpecBytes + kFitBytes];
        if (s.size() != (size_t)kText) return false;
        for (int i = 0; i < kText; ++i) {
            const char c = s[(size_t)i];
            const int v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
            if (v < 0) return false;
            b[i / 2] = (uint8_t)(i & 1 ? b[i / 2] | v : v << 4);
        }
        BodySpec w;
        FitBody f;
        if (!unpackSpec(b, kSpecBytes, w) || !unpackFit(b + kSpecBytes, kFitBytes, f)) return false;
        spec = w;
        body = f;
        remake();
        return true;
    }

private:
    uint32_t m_seen = 0;
    double m_force = 1;
};

} // namespace pm
