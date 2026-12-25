// The last night of the year, the dragon, the march round the green, the crew with its
// ladder, and what falls, sprays and steams by itself.
#include "NySeasonsLifeStage.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace seasonlife {
namespace {
const SeasonThing kParty[5] = { SeasonThing::PartyHat, SeasonThing::StarGlasses, SeasonThing::PartyHat, SeasonThing::Crown, SeasonThing::BobbleHat };
}

void lastNight(LifeStage& st, float ball) {
    if (ball < 0) return;
    const SeasonSquare& q = st.squares().mast;
    const Vec3          foot = st.squares().ball;
    const bool          eve = st.yday == 364, after = st.yday == 0;
    // Twice a second the lamps change places; still at the bottom it burns all one way.
    const bool turn = std::fmod(st.t * 1.6, 2.0) < 1.0;
    if (lengthXZ(foot - st.f.eye) < 900.0f) {
        st.thing(turn ? SeasonThing::BallGold : SeasonThing::BallCool, foot + Vec3(0, ball, 0), .35f * (float)std::fmod(st.t, 400.0));
        st.thing(SeasonThing::BallLatch, foot + Vec3(0, ball + 1.6f, 0));
        st.light(foot + Vec3(0, ball, 0), turn ? Vec3(1, .75f, .4f) : Vec3(.6f, .8f, 1), 60.0f, 45.0f);
    }
    if (!st.close(q.at, 140.0f)) return;
    const uint32_t base = 0x9EA20000u;
    const float    late = eve ? saturate((st.hour - 17.0f) / 5.5f) : after && st.hour < 1.5f ? 1.0f - .5f * saturate(st.hour - .5f) : 0.0f;
    const bool     struck = after && st.hour < 1.5f, last = eve && st.hour > 23.5f;
    const Vec3     look = foot + Vec3(0, ball, 0);
    // The crowd: rows between the barriers, a shoulder apart, the front fills first.
    const float hx = q.hx - .8f, hz = q.hz - .9f;
    const int   nx = (int)(2 * hx / 1.15f), nz = (int)(2 * hz / 1.10f);
    const Vec3  to0 = look - q.at;
    const float face = std::atan2(to0.x, to0.z);
    for (int z = 0; z < nz; ++z) for (int x = 0; x < nx; ++x) {
        const uint32_t id = mix(base + (uint32_t)z * 64u, 1u + (uint32_t)x);
        Vec3 at = q.p(-hx + 1.15f * ((float)x + .5f + .24f * both(id, 1)), 0, -hz + 1.10f * ((float)z + .5f + .24f * both(id, 2)));
        if (!st.here(id, at, unit(id, 3) < .16f + .60f * late && late > 0, 1.0f) || !st.fits(id, at, .24f)) continue;
        const bool    kid = unit(id, 4) < .10f;
        SeasonPerson& m = kid ? st.child(id, at, face + .45f * both(id, 5)) : st.person(id, at, face + .45f * both(id, 5));
        m.aim = Vec3(0, 12.0f, 9.0f);
        m.talk = (uint8_t)SeasonSet::YearEnd;
        m.dress = SeasonDress::Thick;
        const float w = unit(id, 6);
        if (struck || (last && st.hour > 23.93f)) {
            if (w < .30f) m.pose = SeasonPose::Splash;
            else if (w < .50f) { m.pose = SeasonPose::Blow; m.hand = SeasonThing::Horn; }
            else if (w < .68f) { m.pose = SeasonPose::WaveUp; m.hand = SeasonThing::Sparkler; }
            else m.body.act = w < .85f ? FolkAct::Clap : FolkAct::Dance;
        } else if (last) { if (w < .5f) m.pose = SeasonPose::Point; else m.body.act = w < .8f ? FolkAct::Photo : FolkAct::Gaze; }
        else if (w < .16f) { m.pose = SeasonPose::Hold; m.hand = SeasonThing::Mug; }
        else if (w < .24f) { m.pose = SeasonPose::Blow; m.hand = SeasonThing::Horn; }
        else if (w < .30f) { m.pose = SeasonPose::HoldUp; m.hand = SeasonThing::Balloon;
        } else
            m.body.act = w < .50f   ? FolkAct::Talk
                         : w < .62f ? FolkAct::Phone
                         : w < .74f ? FolkAct::Gaze
                         : w < .84f ? FolkAct::ArmsFolded
                                    : FolkAct::Pockets;
        if (unit(id, 7) < .55f) m.hat = kParty[mix(id, 8) % 5u];
    }
    if (late > 0) st.noise(CityVoiceKind::Murmur, q.at, .5f + .5f * late, base + 1u);
    if (struck) {
        st.noise(CityVoiceKind::HourBell, foot, .9f, base + 2u);
        for (int k = 0; k < 9; ++k)
            st.drift(k & 1 ? SeasonThing::RedScrap : SeasonThing::Snowflake,
                     q.p(((float)(k % 3) - 1) * q.hx * .7f, 0, ((float)(k / 3) - 1) * q.hz * .7f), 4.5f, 16.0f, 9, 1.5f, base + 30u + (uint32_t)k);
        // Over the roof, one after another for as long as the first hour lasts.
        const float    every = .85f;
        const uint32_t n0 = (uint32_t)std::fmod(st.t / every, 100000.0);
        for (uint32_t k = 0; k < 4 && st.hour < 1.0f; ++k) {
            const uint32_t n = n0 - k, h = mix(base, n);
            const float    a = (float)(std::fmod(st.t / every, 100000.0) - (double)n) * every;
            if (a > 2.3f) continue;
            const Vec3 at = foot + Vec3(26.0f * both(h, 1), 38.0f + 14.0f * unit(h, 2), 18.0f * both(h, 3));
            static const EventThing early[4] = { EventThing::BurstGold, EventThing::BurstRed, EventThing::BurstBlue, EventThing::BurstGreen },
                                    late_[4] = { EventThing::BurstGoldLate, EventThing::BurstRedLate, EventThing::BurstBlueLate,
                                                 EventThing::BurstGreenLate };
            st.piece(a < .9f ? early[h & 3u] : late_[h & 3u], at - Vec3(0, .7f * a * a, 0), 6 * unit(h, 4),
                     (11.0f + 5.0f * unit(h, 5)) * (1.0f - std::exp(-3.0f * a)) + .3f);
            st.out.bangs.push_back({ at, .8f + .5f * unit(h, 6), a, base + 64u + n });
        }
    }
}

// ---- the dragon -----------------------------------------------------------------------------------------------------
bool dragonDances(int yday, float hour) {
    return yday >= 30 && yday <= 48 && (yday == 34 || yday % 7 == 5 || yday % 7 == 6 || yday == 48) && hour >= 13.5f && hour < 21.0f;
}

namespace {
// An eight laid over the floor, measured once so that the bearers keep their distances.
struct Eight {
    static constexpr int N = 400;
    float ax = 0, az = 0, len = 0, at[N + 1] = {};
    Vec3  p(float u) const { return Vec3(ax * std::sin(u), 0, az * std::sin(2 * u)); }
    void  measure(float x, float z) {
        ax = x; az = z; at[0] = 0;
        for (int i = 1; i <= N; ++i) at[i] = at[i - 1] + length(p(TWO_PI * (float)i / N) - p(TWO_PI * (float)(i - 1) / N));
        len = at[N];
    }
    Vec3 go(float s, float& yaw) const {
        s -= len * std::floor(s / len);
        const int   i = std::max(1, (int)(std::upper_bound(at, at + N + 1, s) - at));
        const int   j = std::min(i, N);
        const float u = TWO_PI * ((float)(j - 1) + (s - at[j - 1]) / std::max(at[j] - at[j - 1], 1e-5f)) / N;
        const Vec3  d(ax * std::cos(u), 0, 2 * az * std::cos(2 * u));
        yaw = std::atan2(d.x, d.z);
        return p(u);
    }
};
const Eight& eight(const SeasonSquare& q) {
    static thread_local Eight e;
    const float x = q.hx - 1.5f, z = std::min(q.hz - 1.5f, .62f * x);
    if (e.ax != x || e.az != z) e.measure(x, z);
    return e;
}
constexpr float kApart = 1.12f, kPace = 1.45f;
Vec3 tipOver(const Vec3& at, double t, int i) {
    return at + Vec3(0, 2.18f + .26f * std::sin((float)std::fmod(t * 2.1, TWO_PI) - .75f * (float)i), 0);
}
}
// The i-th bearer, -1 the one with the pearl. In the world.
Vec3 dragonBearer(const SeasonSquare& q, double t, int i, float& yaw, float* travel) {
    const Eight& e = eight(q);
    const double s = t * kPace - (double)(kApart * (float)i) + (i < 0 ? 1.4 : 0.0);
    const Vec3   l = e.go((float)std::fmod(s + 1000.0 * e.len, (double)e.len), yaw);
    yaw += q.yaw;
    if (travel) *travel = (float)std::fmod(s + 1000.0 * e.len, 3600.0);
    return q.p(l.x, 0, l.z);
}

void dragon(LifeStage& st, bool mine) {
    const SeasonSquare& q = st.squares().lunar;
    if (!st.close(q.at, 150.0f)) return;
    const uint32_t base = 0xD2A60000u;
    const bool now = dragonDances(st.yday, st.hour);
    st.ring(q, 1.0f, 30, base + 100u, now, (uint8_t)SeasonSet::Lunar);
    if (!st.here(base, q.at, now, q.hx + 1.0f)) return;
    Vec3 tip[kBearers];
    for (int i = -1; i < kBearers; ++i) {
        float yaw, travel;
        const Vec3 at = dragonBearer(q, st.t, i, yaw, &travel);
        const Vec3 up = tipOver(at, st.t, i) + Vec3(0, i < 0 ? .1f : 0.0f, 0);
        if (i >= 0) tip[i] = up;
        if (mine && i == kBearers - 2) {                     // the player has this pole: its bearer trots beside and claps
            const Vec3 side(std::cos(yaw), 0, -std::sin(yaw));
            SeasonPerson& p =
                st.person(base + 10u + (uint32_t)(i + 1), at + side * (.95f * smoothstep01(st.since())), yaw, SeasonPose::None, FolkAct::Clap);
            LifeStage::walks(p, travel, kPace);
            p.body.scale = 1.0f; p.cloak = SeasonThing::VoteSash;
            st.thing(SeasonThing::DragonPole,
                     matFromQuatPos(folk::upAlong(normalizeSafe(up - at - Vec3(0, 1.0f, 0), Vec3(0, 1, 0))), lerp(at + Vec3(0, 1.0f, 0), up, .17f)));
            continue;
        }
        SeasonPerson& p = st.person(base + 10u + (uint32_t)(i + 1), at, yaw, SeasonPose::Pole);
        LifeStage::walks(p, travel, kPace);
        p.hand = i < 0 ? SeasonThing::Pearl : SeasonThing::DragonPole;
        p.aim = up - at;
        p.body.scale = 1.0f;
        p.cloak = SeasonThing::VoteSash;
    }
    auto along = [](const Vec3& from, const Vec3& to, float stretch) {
        const Vec3 z = normalizeSafe(from - to, Vec3(0, 0, 1)), x = normalizeSafe(cross(Vec3(0, 1, 0), z), Vec3(1, 0, 0));
        Mat4 m = matFromQuatPos(quatFromBasis(x, cross(z, x), z), from);
        for (int j = 0; j < 3; ++j) m.m[2][j] *= stretch;
        return m;
    };
    // The head looks from side to side at whoever stands there.
    Mat4 head = along(tip[0] + (tip[0] - tip[1]) * .25f, tip[1], 1.0f);
    head = matFromQuatPos(Quat::rotY(.35f * std::sin((float)std::fmod(st.t * 1.3, TWO_PI))) *
                              Quat::rotZ(.18f * std::sin((float)std::fmod(st.t * 1.9, TWO_PI))),
                          Vec3()) *
           head;
    st.thing(SeasonThing::DragonHead, head);
    for (int i = 0; i + 1 < kBearers; ++i) st.thing(SeasonThing::DragonRib, along(tip[i], tip[i + 1], length(tip[i] - tip[i + 1]) * 1.02f));
    st.thing(SeasonThing::DragonTail, along(tip[kBearers - 1], tip[kBearers - 1] * 2.0f - tip[kBearers - 2], 1.0f));
    // A lion of two at the edge of the floor.
    for (int l = 0; l < 2; ++l) {
        const uint32_t id = base + 60u + 4u * (uint32_t)l;
        Vec3 at = q.p((l ? 1.0f : -1.0f) * (q.hx - .9f), 0, -(q.hz - .7f));
        if (!st.fits(id, at, .3f)) continue;
        const float yaw = q.yaw + (l ? -.7f : .7f) + .5f * std::sin((float)std::fmod(st.t * .8 + l, TWO_PI));
        SeasonPerson& a = st.person(id, at, yaw, SeasonPose::LionHead);
        a.body.act = FolkAct::Dance;
        st.person(id + 1u, at - Vec3(std::sin(yaw), 0, std::cos(yaw)) * 1.0f, yaw, SeasonPose::LionBack);
    }
    st.drift(SeasonThing::RedScrap, q.at, q.hx * .8f, 5.0f, 16, 1.1f, base + 7u);
    // Crackers on a string: a rattle, a flash, a little smoke, every twenty seconds.
    const float c = st.clock(20.0) * 20.0f;
    if (c < 5.0f) {
        const Vec3 at = q.p(q.hx * .92f, .8f, q.hz * .92f);
        for (int k = 0; k < 5; ++k)
            st.puff(at + Vec3(.4f * both(77, (uint32_t)k), .2f * (float)k + .3f * c, .4f * both(78, (uint32_t)k)), Vec3(.2f, .6f, 0), .5f + .3f * c,
                    .30f * (1 - c / 5), false, unit(79, (uint32_t)k));
        if (std::fmod(c, .22f) < .07f) { st.light(at, Vec3(1, .8f, .5f), 6.0f, 9.0f); st.piece(EventThing::ConfettiA, at, 9 * c, .6f); }
        st.noise(CityVoiceKind::Clatter, at, .8f, base + 8u);
    }
    st.noise(CityVoiceKind::Buckets, q.at, .8f, base + 9u);
}

// ---- a march round the green: colours, votes, the pennant ------------------------------------------------------------------
void procession(LifeStage& st) {
    const int d = st.f.day;
    SeasonSet set = SeasonSet::Count;
    if (seasonShare(SeasonSet::Rainbow, d) >= 1.0f) set = SeasonSet::Rainbow;
    else if (seasonTitleYear(seasonYear(d)) && seasonShare(SeasonSet::Title, d) >= .9f) set = SeasonSet::Title;
    else if (seasonShare(SeasonSet::Election, d) >= 1.0f) set = SeasonSet::Election;
    if (set == SeasonSet::Count) return;
    for (int w = 0; w < 2; ++w) {
        const SeasonSquare& q = st.squares().rink[w];
        if (!q.good || !st.close(q.at, 120.0f)) continue;
        const uint32_t base = 0x3A2C0000u + 4096u * (uint32_t)w + 256u * (uint32_t)set;
        const Rounded  way{ q.hx + .55f, q.hz + .55f, 2.4f };
        const float    len = way.length(), pace = set == SeasonSet::Election ? .85f : 1.05f;
        const int      n = 22;
        const bool     want = st.between(12.0f, 20.0f) && st.f.rain < .4f;
        for (int i = 0; i < n; ++i) {
            const uint32_t id = mix(base, 1u + (uint32_t)i);
            const float    s = (float)std::fmod(st.t * pace + (double)(1.45f * (float)(i / 2)), (double)len);
            Vec3  p;
            float yaw;
            way.at(s, p, yaw);
            // Two abreast.
            const Vec3 at = q.p(p.x, 0, p.z) + Vec3(std::cos(yaw + q.yaw), 0, -std::sin(yaw + q.yaw)) * (i & 1 ? .38f : -.38f);
            // They come and go as one: a march with a gap in the middle is a queue.
            if (!st.here(base, q.at, want, way.hx + 1.5f)) break;
            SeasonPerson& m = st.person(id, at, yaw + q.yaw, SeasonPose::WaveUp);
            LifeStage::walks(m, (float)std::fmod(st.t * pace, 3600.0) + unit(id, 2), pace);
            m.talk = (uint8_t)set;
            const uint32_t h = mix(id, 3);
            if (set == SeasonSet::Rainbow) {
                if (i < 4) {
                    m.pose = SeasonPose::None;
                    m.body.pose = i < 2 ? EventPose::Drum : i == 2 ? EventPose::Trumpet : EventPose::Trombone;
                    m.body.settle = 1.0f;
                    m.cloak = SeasonThing::ColourCape;
                } else if (h % 5u == 0) {
                    m.pose = SeasonPose::HoldUp;
                    m.hand = SeasonThing::BalloonBunch;
                } else {
                    m.hand = h % 5u < 3u ? SeasonThing::ColourFlag : SeasonThing::PaperFan;
                    if (h % 7u < 3u) m.cloak = SeasonThing::ColourCape;
                    if (h % 11u < 3u) m.hat = SeasonThing::StarGlasses;
                }
            } else if (set == SeasonSet::Title) {
                m.hat = h % 4u ? SeasonThing::TeamCap : SeasonThing::Count; m.cloak = h % 3u ? SeasonThing::ScarfWorn : SeasonThing::Count;
                if (h % 5u == 1) {
                    m.pose = SeasonPose::Blow;
                    m.hand = SeasonThing::Horn;
                } else if (h % 5u < 4u) m.hand = SeasonThing::FoamHand;
                else m.pose = SeasonPose::HoldUp;
            } else {
                m.hand = i & 2 ? SeasonThing::PlacardOne : SeasonThing::PlacardTwo;
                m.pose = SeasonPose::HoldUp;
                if (i < 2) { m.pose = SeasonPose::Blow; m.hand = SeasonThing::Megaphone; }
                if (h % 3u == 0) m.cloak = SeasonThing::VoteSash;
            }
        }
        if (st.here(base, q.at, want, way.hx + 1.5f)) {
            st.noise(set == SeasonSet::Rainbow ? CityVoiceKind::Buckets : CityVoiceKind::Murmur, q.at, .8f, base + 700u);
            if (set == SeasonSet::Rainbow) st.drift(SeasonThing::PetalFalling, q.at, q.hx, 7.0f, 14, .9f, base + 701u);
        }
    }
}

// ---- those who hang it all up ------------------------------------------------------------------------------------------------
void crews(LifeStage& st) {
    const SeasonCrew& c = st.seasons.crew();
    if (c.place < 0) return;
    const uint32_t base = 0xC2E30000u;
    const Vec3     f(std::sin(c.yaw), 0, std::cos(c.yaw)), r(f.z, 0, -f.x);
    const SeasonSet set = st.seasons.places()[(size_t)c.place].set;
    if (c.walking) {
        // One with the ladder on the shoulder, the other with the coil.
        const float s = (float)std::fmod(st.t * 1.1, 3600.0);
        SeasonPerson& a = st.person(base, c.stand, c.yaw, SeasonPose::Shoulder);
        LifeStage::walks(a, s, 1.1f);
        a.hat = SeasonThing::TeamCap;
        SeasonPerson& b = st.person(base + 1u, c.stand - f * 1.7f + r * .5f, c.yaw, SeasonPose::Shoulder);
        LifeStage::walks(b, s + .6f, 1.1f);
        b.hand = SeasonThing::LightCoil;
        a.talk = b.talk = (uint8_t)set;
        const Vec3 at = c.stand + r * .30f + Vec3(0, 1.36f, 0) - f * 1.0f;
        st.thing(SeasonThing::Ladder, matFromQuatPos(quatFromBasis(Vec3(0, 1, 0), f, normalizeSafe(cross(Vec3(0, 1, 0), f), r)), at));
        return;
    }
    // The ladder's steps look away from the work; whoever is on it stands on the third.
    const float yaw = c.yaw + HALF_PI;                       // its +x side, the steps, is behind the climber
    st.thing(SeasonThing::Ladder, c.stand, yaw);
    st.solid(c.stand + Vec3(0, 1.0f, 0), Vec3(.40f, 1.0f, .40f));
    st.thing(SeasonThing::StringTangle, c.stand - r * 1.5f - f * .2f, c.yaw + .4f);
    const float in = std::min(1.0f, std::min(c.done, 1.0f - c.done) * 12.0f);
    SeasonPerson& a = st.person(base, c.stand - f * lerpf(.75f, .52f, in) + Vec3(0, .56f * smoothstep01(in), 0), c.yaw, SeasonPose::Climb);
    a.hat = SeasonThing::TeamCap;
    a.talk = (uint8_t)set;
    SeasonPerson& b = st.person(base + 1u, c.stand + r * .95f, c.yaw - HALF_PI, SeasonPose::Steady);
    b.talk = (uint8_t)set;
}

// ---- what needs nobody ----------------------------------------------------------------------------------------------------------
void weatherPlay(LifeStage& st) {
    const std::vector<SeasonPlace>& all = st.seasons.places();
    const float g = 40.0f;
    int trees = 0;
    for (float x = st.f.eye.x - g; x <= st.f.eye.x + g; x += g) for (float z = st.f.eye.z - g; z <= st.f.eye.z + g; z += g) {
        const std::vector<int>* cell = st.cell(x, z);
        if (!cell) continue;
        for (int i : *cell) {
            const SeasonPlace& p = all[(size_t)i];
            const float d = lengthXZ(p.pos - st.f.eye);
            const uint32_t id = mix((uint32_t)i, 5150);
            switch (p.item) {
            case SeasonItem::CrownBlossom: case SeasonItem::CrownLeaves: {
                if (d > 34.0f || trees >= 14 || !seasonUp(p.set, p.seed, st.f.day) || !st.seasons.isUp(i)) break;
                ++trees;
                const bool leaf = p.item == SeasonItem::CrownLeaves;
                st.drift(leaf ? SeasonThing::LeafFalling : SeasonThing::PetalFalling, p.pos, p.size.x * 1.15f, p.size.y * .8f, leaf ? 2 : 3,
                         leaf ? .75f : .55f, id);
                break;
            }
            case SeasonItem::HydrantOpen_: {
                if (d > 60.0f || !st.seasons.isUp(i)) break;
                // A fan of spray that falls four metres out, and the wet mist that hangs in it.
                for (int k = 0; k < 16; ++k) {
                    const uint32_t h = mix(id, (uint32_t)k);
                    const float    u = st.clock(.9, unit(h, 1)), a = .9f * both(h, 2), out_ = 3.6f * u;
                    const Vec3     at = p.p(out_ * std::sin(a), .55f + 2.0f * u - 2.4f * u * u, .3f + out_ * std::cos(a));
                    st.puff(at, p.fwd() * 2.5f, .22f + .55f * u, .26f * (1 - u) + .05f, true, unit(h, 3));
                }
                st.noise(CityVoiceKind::Lapping, p.p(0, .5f, 1), .8f, id);
                if (st.between(11, 20)) st.noise(CityVoiceKind::Playground, p.p(0, 1, 2), .5f, id + 1u);
                break;
            }
            case SeasonItem::SledTrack: {
                // Pulled up and down it: a grown-up in front, a child on the sledge.
                Vec3 mid = p.pos;
                if (d > 70.0f || !st.seasons.isUp(i) || !st.fits(id, mid, .4f) || unit(id, 1) > .8f) break;
                if (!st.here(id, p.pos, st.between(9.5f, 17.5f), p.size.z + 1.5f)) break;
                const Rounded way{ .85f, p.size.z + .4f, .8f };
                const float   s = (float)std::fmod(st.t * 1.25, (double)way.length());
                Vec3 a, b;
                float ya, yb;
                way.at(s, a, ya);
                way.at(s - 1.9f, b, yb);
                const Vec3 A = p.p(a.x, 0, a.z), B = p.p(b.x, 0, b.z), to = normalizeSafe(A - B, p.fwd());
                SeasonPerson& m = st.person(id + 1u, A, ya + p.yaw, SeasonPose::Tow);
                LifeStage::walks(m, (float)std::fmod(st.t * 1.25, 3600.0), 1.25f);
                const float yaw = std::atan2(to.x, to.z);
                st.thing(SeasonThing::SeatedSled, B, yaw);
                SeasonPerson& k = st.child(id + 2u, B, yaw, SeasonPose::Sled);
                k.hat = SeasonThing::BobbleHat;
                m.talk = k.talk = (uint8_t)SeasonSet::Snow;
                st.rope(A + Vec3(.1f, 1.25f, 0) + to * .1f, B + to * .55f + Vec3(0, .24f, 0));
                break;
            }
            case SeasonItem::Cauldron: case SeasonItem::GrillDrum: case SeasonItem::PieTable: case SeasonItem::SweetStall: {
                if (d > 45.0f || !st.seasons.isUp(i) || !st.between(10, 22)) break;
                const float top = p.item == SeasonItem::Cauldron ? .95f : p.item == SeasonItem::GrillDrum ? 1.0f : 1.0f;
                for (int k = 0; k < 4; ++k) {
                    const float u = st.clock(2.4, .25 * k + unit(id, 2));
                    st.puff(p.p(.25f * u, top + 1.1f * u, .1f * u), Vec3(.1f, .5f, 0), .18f + .6f * u, .20f * (1 - u), false, .2f * (float)k);
                }
                break;
            }
            default: break;
            }
        }
    }
    // A kite over the green on dry days of spring and of the hot months.
    const SeasonSquare& q = st.squares().rink[0];
    if (q.good && (seasonShare(SeasonSet::Blossom, st.f.day) > .5f || seasonShare(SeasonSet::Harbour, st.f.day) > .5f) && st.close(q.at, 110.0f))
        for (int k = 0; k < 2; ++k) {
            const uint32_t id = 0x21720000u + 8u * (uint32_t)k;
            Vec3 at = q.p((k ? .5f : -.4f) * q.hx, 0, (k ? -.3f : .3f) * q.hz);
            if (!st.here(id, at, st.between(10, 18.5f) && st.f.rain < .1f) || !st.fits(id, at)) continue;
            const float w = (float)std::fmod(st.t * .33 + k, TWO_PI), v = (float)std::fmod(st.t * .51 + 2.0 * k, TWO_PI);
            const Vec3 kite = at + Vec3(9.0f + 3.0f * std::sin(w), 17.0f + 2.0f * std::sin(v), 6.0f + 4.0f * std::cos(w)), to = kite - at;
            const float yaw = std::atan2(to.x, to.z);
            SeasonPerson& m = k ? st.child(id, at, yaw, SeasonPose::KiteString) : st.person(id, at, yaw, SeasonPose::KiteString);
            m.aim = Vec3(0, to.y, lengthXZ(to));
            m.talk = (uint8_t)SeasonSet::Blossom;
            st.thing(SeasonThing::Kite, matFromQuatPos(Quat::rotY(yaw) * Quat::rotX(-.6f) * Quat::rotZ(.25f * std::sin(2 * w)), kite));
            st.rope(at + Vec3(std::sin(yaw), 0, std::cos(yaw)) * .35f + Vec3(0, 1.45f * m.body.scale, 0), kite);
        }
}

} // namespace seasonlife
} // namespace pm
