// =============================================================================
//  FistCrime.h - whose fists it was.
//
//  The crowd has quarrels of its own, so a health bar that went down next to
//  the player says nothing about the player. Crowd::punches() names who threw
//  every blow of the frame; only the player's are a crime of his.
// =============================================================================
#pragma once
#include "Crowd.h"
#include "Wanted.h"

namespace pm {

// Call once a frame, after Crowd::resolveFight. One body is one crime a frame,
// however many hands reached it. Returns how many were reported.
inline int reportFists(Wanted& wanted, const Crowd& crowd, int player = 0) {
    const std::vector<PunchHit>& blows = crowd.punches();
    bool mine = false;
    for (const PunchHit& p : blows) mine = mine || (p.by == player && p.took > 0.0f);
    if (!mine) return 0;

    Witness ears[48];
    int nEar = 0;
    for (int i = 0; i < crowd.count() && nEar < 48; ++i) {
        if (crowd.actor(i).health <= 0.0f) continue;
        ears[nEar++].pos = crowd.actor(i).pos() + Vec3(0, 1.55f, 0);
    }

    int told = 0;
    for (int i = 0; i < crowd.count(); ++i) {
        const Actor& a = crowd.actor(i);
        float took = 0.0f;
        bool fatal = false;
        for (const PunchHit& p : blows) {
            if (p.by != player || p.entity != a.entity) continue;
            took += p.took;
            fatal = fatal || p.fatal;
        }
        if (took <= 0.5f) continue;             // a tap on the guard is not a crime
        bool cop = false;
        for (int c = 0; c < wanted.copCount(); ++c)
            cop = cop || lengthXZ(wanted.cop(c).pos - a.pos()) < 1.65f;
        const Crime crime = cop ? (fatal ? Crime::CopKill : Crime::CopHit)
                                : (fatal ? Crime::Murder : Crime::Assault);
        wanted.report(crime, a.pos(), ears, nEar);
        ++told;
    }
    return told;
}

} // namespace pm
