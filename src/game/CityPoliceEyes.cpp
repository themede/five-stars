// Who sees the player, and how sure he is that it is him. See CityPoliceWorks.h.
//
// To see somebody is not to know him. Among ten others in the same street, with another
// coat on, by night in the rain, a man is a man; it takes a look, and the look takes time.
// `notice` is that time: it fills while the player is in the picture and runs out when not.
#include "CityPoliceWorks.h"
#include <algorithm>
#include <cmath>

namespace pm {

float PoliceWorks::sightRange(const PoliceMan& m) const {
    float r = level >= 3 ? 58.0f : 48.0f;
    // At night the lamps leave more than half of it, and he who carries a light sees by it.
    if (night() && you.y > -.6f && youRoom < 0) r *= .66f;
    r *= 1.0f - .30f * saturate(feed.rain) - .25f * saturate(feed.snow) - .45f * saturate(feed.fog);
    if (m.mounted) r *= 1.15f;                             // over everybody's heads
    if (m.role == PoliceRole::Civilian) r *= .7f;
    return r * (tuning ? tuning->eyes : 1.0f);
}
bool PoliceWorks::wouldKnow(float away) const {
    if (!look.any()) return true;
    if (feed.driving) return look.car && (look.paint == (feed.carPaint & 7)) && (look.plate == 0 || look.plate == feed.carPlate || away > 14.0f);
    return look.coat == -2 || look.coat == feed.coat;
}

void PoliceWorks::eyes() {
    seenNow = false;
    float nearest = 1e9f;
    int who = -1;
    const bool chasing = stance == PoliceStance::Hunt || stance == PoliceStance::Search;
    for (PoliceMan& m : men) {
        if (!m.up() || !policeOfficer(m.role) || m.leaving) { m.seeing = m.knows = false; continue; }
        const float away = lengthXZ(you - m.pos);
        // Those far off need not look often; those behind him look all the time.
        if ((m.lookIn -= kDt) <= 0.0f) {
            m.lookIn = away < 30.0f && chasing ? .067f : away < 60.0f ? .13f : .4f;
            const float range = sightRange(m);
            bool sees = false;
            if (away < range && std::fabs(you.y - m.pos.y) < 14.0f) {
                // The head turns with what he is doing: a man who searches looks about him.
                if (m.part == PolicePart::Comb || m.part == PolicePart::Exit || m.part == PolicePart::Ahead) m.lookYaw = 1.1f * std::sin((float)std::fmod(t, 600.0) * 1.3f + 6.0f * folk::unit(m.seed, 21));
                else m.lookYaw = 0.0f;
                const float off = std::fabs(wrapPi(policeYaw(m.pos, you) - m.yaw - m.lookYaw));
                const float cone = m.knows ? 2.4f : chasing ? 1.25f : 1.0f;
                sees = (away < 3.5f || off < cone) && ground.shown(m.eye(), you) > 0.0f;
            }
            m.seeing = sees;
        }
        // Shoulders between them.
        float hidden = 0.0f;
        if (m.seeing && away > 6.0f && !feed.driving) {
            const Vec3 d = (you - m.pos) * (1.0f / away);
            int between = 0;
            for (int i = 0; i < feed.peopleCount; ++i) {
                const Vec3 p = feed.people[i].pos - m.pos;
                const float along = dot(p, d);
                if (along > 1.0f && along < away - .3f && std::fabs(cross(d, p).y) < .55f) ++between;
            }
            // A man who runs through a crowd is seen by the crowd that jumps aside.
            const float calm = 1.0f - saturate((lengthXZ(youVel) - 1.9f) / 2.5f);
            hidden = saturate((.16f * (float)between + .055f * (float)youNear) * lerpf(.35f, 1.0f, calm));
        }
        const float range = sightRange(m);
        if (m.seeing) {
            float rate = m.knows ? 6.0f : lerpf(4.5f, .55f, saturate(away / range));
            rate *= 1.0f - .85f * hidden;
            if (!m.knows) {
                if (!wouldKnow(away)) rate *= look.face && away < 7.0f ? .35f : .07f;
                if (feed.driving && away > 10.0f) rate *= .8f;
                if (lengthXZ(youVel) > 3.0f && !feed.driving && chasing) rate *= 1.8f;      // the one who runs
                if (feed.armed) rate *= 2.0f;
            } else if (hidden > .75f && away > 9.0f) rate = -.9f;                             // he slips out of the eye
            m.notice = clampf(m.notice + rate * kDt, 0.0f, 1.0f);
        } else m.notice = std::max(0.0f, m.notice - kDt * (m.knows ? 1.1f : .5f));
        if (m.notice >= 1.0f) m.knows = true;
        if (m.notice <= 0.0f) m.knows = false;
        if (m.knows && m.seeing) {
            m.sawFor += kDt; m.blindFor = 0.0f;
            seenNow = true;
            if (away < nearest) { nearest = away; who = m.id; }
        } else { m.sawFor = 0.0f; m.blindFor += kDt; }
    }
    // Patrol cars look too, ahead and a little to the sides.
    if (chasing && !seenNow && (steps % 5) == 0) for (int i = 0; i < feed.carCount; ++i) {
        const PolicePatrol& c = feed.cars[i];
        if (c.kind != WagonKind::PoliceCar && c.kind != WagonKind::PoliceVan) continue;
        const float away = lengthXZ(you - c.pos);
        if (away > 34.0f || !wouldKnow(away) || std::fabs(wrapPi(policeYaw(c.pos, you) - c.yaw)) > 1.0f) continue;
        if (ground.shown(c.pos + Vec3(0, 1.3f, 0), you) > 0.0f && rnd() < .45f) { seenNow = true; nearest = away; break; }
    }
    if (copterSees) seenNow = true;
    if (seenNow && chasing) {
        last = you; lastVel = youVel; blind = 0.0f;
        // What he wears now is what they look for from now on.
        if (nearest < 32.0f || copterSees) {
            PoliceLook l = lookOf(nearest, feed.driving);
            l.sure = std::max(l.sure, .6f);
            look.learn(l);
        }
        if (who >= 0 && nearest < 9.0f) look.face = true;
    } else blind += kDt;
}

} // namespace pm
