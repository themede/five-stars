// Sitting down: on benches, at tables, at a bar, on a step, in a train.
#include "FolkBody.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace folk {
namespace {

Body::Seat usual(const Body& b, float back = 0.14f, float slump = 0.10f) {
    Body::Seat s;
    s.back = back + 0.05f * unit(b.seed, 201);
    s.slump = slump;
    s.apart = 0.05f + 0.13f * unit(b.seed, 202);
    s.ahead = 0.10f * unit(b.seed, 203) - 0.02f;
    s.turn = 0.04f * drift(b.t, b.seed + 204, 13.0f, 2.0f);
    if (b.fit.sway > 0.0f) s.slump += 0.02f * b.fit.sway * wander(b.t, b.seed / 7 + 1, 0.4f);
    return s;
}

void look(Body& b, float reach = 0.6f, float down = 0.08f) {
    const float y = drift(b.t, b.seed + 210, 5.0f, 0.9f);
    b.head(reach * y * std::fabs(y), down + 0.10f * drift(b.t, b.seed + 211, 7.0f, 1.2f), 0.04f * drift(b.t, b.seed + 212, 9.0f, 2.0f));
}

// Where a table is: its top, on the reference body, and the edge ahead of the hips.
float top(const Body& b, float usual_ = 0.74f) { return b.m(b.fit.table > 0.0f ? b.fit.table : usual_); }
float edge(const Body& b) { return b.m(b.fit.tableAt); }

// A forearm on the table: the palm lies on it, or on the hand that is there already.
void rest(Body& b, int side, float x, float z, float lift = 0.0f, float in = 0.7f) {
    const float s = Body::sign(side);
    b.reach(side, Vec3(x, top(b) + 0.045f + lift, z), Vec3(-s * in, 0.0f, 1.0f), Vec3(0, -1, 0), Vec3(s * 0.75f, -0.8f, -0.35f));
}

void sit(Body& b) {
    b.sit(usual(b));
    look(b);
    const float fold = (b.seed & 4u) ? 1.0f : 0.0f;
    if (fold > 0.0f) {                                    // hands together between the knees
        for (int i = 0; i < 2; ++i) {
            const float s = Body::sign(i);
            const Vec3 k = lerp(b.at(b.r.thigh[0]), b.at(b.r.thigh[1]), 0.5f) + Vec3(s * 0.022f, 0.105f + 0.022f * (float)i, 0.215f);
            b.reach(i, k, Vec3(-s * 0.75f, -0.15f, 0.7f), Vec3(-s * 0.35f, -1.0f, 0.0f), Vec3(s * 0.9f, -0.6f, -0.6f));
        }
    } else { b.lap(0); b.lap(1, 0.52f); }
}

// One knee over the other; the free foot has a life of its own.
void crossLegs(Body& b, Body::Seat& s) {
    const int over = (int)(b.seed >> 6 & 1u), under = 1 - over;
    const float e = Body::sign(over);
    s.legs = false;
    b.sit(s);
    const Vec3 hip = b.at(b.r.thigh[under]);
    b.leg(under, Vec3(-e * 0.055f, b.m(b.fit.rest) + b.r.ankleHeight, b.hipZ + 0.37f), 0.0f, -e * 0.10f, Vec3(0.0f, 1.0f, 0.45f));
    const Vec3 knee = b.at(b.r.calf[under]);
    const float swing = 0.03f * wander(b.t, b.seed + 215, 0.55f);
    // The upper shin hangs down the outside of the lower one.
    const Vec3 ankle(-e * 0.150f, std::max(knee.y - 0.255f, hip.y - 0.30f), knee.z + 0.185f + swing);
    b.legFree(over, ankle, Vec3(e * 0.10f, 1.0f, 0.55f), 0.10f + 2.0f * swing);
}

void sitCrossed(Body& b) {
    Body::Seat s = usual(b, 0.18f, 0.08f);
    crossLegs(b, s);
    look(b, 0.7f);
    const int over = (int)(b.seed >> 6 & 1u);
    b.lap(over, 0.66f, 0.0f);
    const Vec3 k = b.at(b.r.thigh[over]) + (b.at(b.r.calf[over]) - b.at(b.r.thigh[over])) * 0.60f;
    const float e = Body::sign(1 - over);
    b.reach(1 - over, k + Vec3(e * 0.055f, 0.120f, -0.045f), Vec3(-e * 0.9f, -0.05f, 0.45f), Vec3(0, -1, 0), Vec3(e * 0.85f, -0.5f, -0.6f));
}

void sitPhone(Body& b) {
    b.sit(usual(b, 0.08f, 0.26f));
    const float up = spell(b.t, b.seed + 220, 21.0f, 0.12f, 0.6f);
    const int side = (b.seed & 6u) ? 1 : 0;
    const float s = Body::sign(side);
    const Vec3 lap = b.at(b.r.pelvis);
    const Vec3 p(s * 0.050f, lap.y + 0.265f + 0.005f * wander(b.t, b.seed + 221, 0.35f), b.hipZ + 0.315f);
    b.lookAt(p, 1.0f - up, 0.5f * both(b.seed, 222), 0.05f);
    b.reach(side, p, Vec3(-s * 0.55f, 0.45f, 0.70f), normalize(b.eyes() - p), b.easy(side));
    b.inHand(FolkProp::Phone, side, 0.85f, Vec3(0, 0.02f, 0.012f));
    b.lap(1 - side, 0.55f, 0.03f);
}

void sitPaper(Body& b) {
    Body::Seat s = usual(b, 0.16f, 0.08f);
    if (b.seed & 1u) crossLegs(b, s); else b.sit(s);
    const float low = spell(b.t, b.seed + 225, 27.0f, 0.12f, 0.9f), line = wander(b.t, b.seed + 226, 0.15f);
    const float base = b.at(b.r.pelvis).y;
    const Vec3 c(0.0f, base + 0.375f - 0.07f * low, b.hipZ + 0.385f);
    const Quat q = Quat::rotX(0.55f + 0.2f * low);
    b.lookAt(c + Vec3(0.12f * line, 0.04f, 0), 1.0f - low, 0.5f * both(b.seed, 227), 0.0f);
    const Vec3 l(-0.285f, -0.06f, -0.004f), g(0.285f, -0.06f, -0.004f), up = rotate(q, Vec3(0, 1, 0));
    b.item(FolkProp::Paper, c, q, 3, l, g);
    b.grip(0, b.on(c, q, l), up, b.easy(0)); b.grip(1, b.on(c, q, g), up, b.easy(1));
}

void sitBook(Body& b) {
    b.sit(usual(b, 0.10f, 0.20f));
    const float base = b.at(b.r.pelvis).y, line = wander(b.t, b.seed + 230, 0.21f);
    const Vec3 c(0.0f, base + 0.245f, b.hipZ + 0.300f);
    const Quat q = Quat::rotX(0.80f);
    b.lookAt(c + Vec3(0.05f * line, 0, 0));
    const Vec3 l(-0.120f, -0.03f, -0.012f), g(0.120f, -0.03f, -0.012f), up = rotate(q, Vec3(0, 1, 0));
    b.item(FolkProp::Book, c, q, 3, l, g);
    b.grip(0, b.on(c, q, l), up, b.easy(0)); b.grip(1, b.on(c, q, g), up, b.easy(1));
}

// To the one beside, or across the table: hands off the lap for the best part of it.
void sitTalk(Body& b) {
    const uint32_t p = b.who.pair ? b.who.pair : b.seed;
    const float turn = 0.5f + 0.5f * clampf(3.0f * drift(b.t, p + 90, 5.5f, 0.8f), -1.0f, 1.0f), say = b.who.role ? 1.0f - turn : turn;
    const bool across = b.fit.table > 0.0f && b.fit.table < 0.90f;
    const float to = across ? 0.0f : b.who.role ? -1.0f : 1.0f;            // role 0 has the other on the right
    Body::Seat s = usual(b, across ? 0.02f : 0.10f, across ? 0.16f : 0.08f);
    s.turn = 0.14f * to;
    b.sit(s);
    const float nod = (1.0f - say) * spell(b.t, b.seed + 91, 3.7f, 0.35f, 0.25f) * std::sin(b.t * 9.0f);
    b.head(0.80f * to + 0.10f * drift(b.t, b.seed + 92, 4.0f, 0.8f), 0.05f + 0.07f * nod, 0.05f * wander(b.t, b.seed + 93, 0.2f));
    for (int i = 0; i < 2; ++i) {
        const float e = Body::sign(i);
        const uint32_t h = b.seed + 240u + 7u * (uint32_t)i;
        const float big = say * smoothstep01(0.5f + 0.9f * drift(b.t, h, 2.4f, 0.55f)), beat = 0.03f * std::sin(b.t * 7.5f + 2.0f * unit(h)) * big;
        const float low = across ? top(b) + 0.045f : b.at(b.r.thigh[i]).y + 0.100f, z = across ? edge(b) + 0.11f : b.hipZ + 0.24f;
        const Vec3 down(e * (across ? 0.13f : 0.125f), low, z), up(e * 0.19f, low + 0.17f + beat, z + 0.05f);
        b.reach(i, lerp(down, up, big), lerp(Vec3(-e * 0.6f, 0, 1), Vec3(-e * 0.1f, 0.35f + 4.0f * beat, 1.0f), big), lerp(Vec3(0, -1, 0), Vec3(-e, 0.4f, 0), big), Vec3(e * 0.8f, -0.8f, -0.5f));
    }
}

void sitTable(Body& b) {
    b.sit(usual(b, 0.0f, 0.18f));
    look(b, 0.7f, 0.05f);
    const float z = edge(b) + 0.12f;
    rest(b, 0, 0.055f, z);
    rest(b, 1, -0.045f, z + 0.045f, 0.035f);
}

// A fork goes from the plate to the mouth and stops on the way to talk.
void sitEat(Body& b) {
    const float cycle = wrap01(b.t / (5.2f + 1.5f * unit(b.seed, 245)) + unit(b.seed, 246));
    const float up = smoothstep01((cycle - 0.30f) / 0.16f) * smoothstep01((0.74f - cycle) / 0.18f);
    Body::Seat s = usual(b, -0.02f, 0.20f + 0.06f * up);
    b.sit(s);
    const float y = top(b), z = edge(b) + 0.15f;
    const Vec3 plate(0.0f, y, z);
    b.lookAt(plate, 0.75f * (1.0f - 0.6f * up), 0.35f * drift(b.t, b.seed + 247, 6.0f, 1.0f), 0.18f);
    const float poke = 0.012f * std::sin(b.t * 6.0f) * (1.0f - up) * smoothstep01((0.28f - cycle) / 0.1f);
    const Vec3 tine = lerp(plate + Vec3(0.02f, 0.030f + poke, 0.01f), b.mouth() + Vec3(0, -0.005f, 0.012f), up);
    // The handle's way from the tines; the hand is most of its length along.
    const Vec3 back = normalize(lerp(Vec3(0.62f, 0.62f, -0.48f), Vec3(0.80f, -0.35f, 0.48f), up));
    const Vec3 hand = tine + back * b.m(0.135f);
    b.grip(1, hand, -back, Vec3(0.9f, -0.7f + 0.3f * up, -0.2f));
    b.item(FolkProp::Fork, b.palm(1), upAlong(-back), 2);
    b.item(FolkProp::Plate, plate, Quat::identity());
    rest(b, 0, -0.165f, z - 0.02f, 0.0f, 0.55f);
}

void sitDrink(Body& b) {
    const float sip = spell(b.t, b.seed + 250, 12.0f, 0.24f, 0.9f);
    b.sit(usual(b, 0.02f, 0.14f));
    b.head(0.6f * drift(b.t, b.seed + 210, 5.0f, 0.9f) * (1.0f - sip), 0.06f - 0.15f * sip);
    const float y = top(b), z = edge(b) + 0.13f;
    const Vec3 down(0.12f, y + b.m(0.055f), z), lips = b.mouth() + Vec3(0.004f, -0.035f, 0.050f);
    const Vec3 way = lerp(down, lips, sip) + Vec3(0.05f, 0, 0.05f) * (4.0f * sip * (1.0f - sip));
    b.grip(1, way, normalize(lerp(Vec3(0, 1, 0), Vec3(0, 0.80f, -0.60f), sip)), Vec3(0.9f, -0.8f, -0.2f));
    b.inHand(FolkProp::Mug, 1);
    rest(b, 0, -0.09f, z);
}

// A big book flat on a library table; a finger goes down the page.
void sitRead(Body& b) {
    const float think = spell(b.t, b.seed + 255, 26.0f, 0.15f, 1.0f), line = wrap01(b.t / 7.0f + unit(b.seed, 256));
    b.sit(usual(b, -0.02f, 0.30f));
    const float y = top(b), z = edge(b) + 0.17f;
    const Vec3 book(0.0f, y, z);
    b.item(FolkProp::BookFlat, book, Quat::identity());
    b.lookAt(book + Vec3(0.03f, 0, 0.05f), 1.0f - think, 0.5f * both(b.seed, 257), -0.05f);
    // One hand holds the page, one goes along the lines - or both go under the chin.
    const Vec3 finger(0.095f + 0.05f * std::sin(b.t * 1.1f), y + 0.062f, z + 0.06f - 0.12f * smoothstep01(line) * smoothstep01((1.0f - line) * 8.0f));
    b.reach(1, finger, Vec3(-0.35f, -0.12f, 1.0f), Vec3(-0.1f, -1, 0), Vec3(0.8f, -0.8f, -0.3f));
    if (b.seed & 8u) {
        const Vec3 temple = b.at(b.r.head) + rotate(b.rot(b.r.head), Vec3(-0.095f, 0.015f, 0.055f));
        b.reach(0, temple, Vec3(0.10f, 1.0f, -0.10f), Vec3(1.0f, 0.1f, -0.15f), Vec3(-0.35f, -1.0f, 0.25f));
    } else rest(b, 0, -0.17f, z - 0.03f, 0.018f, 0.45f);
}

void sitType(Body& b) {
    const float think = spell(b.t, b.seed + 260, 15.0f, 0.22f, 0.5f);
    b.sit(usual(b, 0.0f, 0.12f));
    const float y = top(b), z = edge(b) + 0.13f;
    b.lookAt(Vec3(0.05f * drift(b.t, b.seed + 261, 2.0f, 0.5f), y + 0.20f, z + 0.42f), 0.9f - 0.5f * think, 0.6f * both(b.seed, 262), -0.05f);
    for (int i = 0; i < 2; ++i) {
        const float s = Body::sign(i), k = sq(std::sin(b.t * (9.0f + (float)i) + 2.0f * wander(b.t, b.seed + 263u + (uint32_t)i, 0.7f))) * (1.0f - think);
        b.reach(i, Vec3(s * (0.085f + 0.025f * wander(b.t, b.seed + 265u + (uint32_t)i, 0.8f)), y + 0.075f - 0.012f * k, z - 0.03f), Vec3(-s * 0.18f, -0.18f, 1.0f), Vec3(0, -1, -0.1f), Vec3(s * 0.55f, -1.0f, -0.4f));
    }
}

// A bar: elbows on the counter, a glass between them.
void sitStool(Body& b) {
    const float sip = spell(b.t, b.seed + 270, 16.0f, 0.18f, 0.9f);
    Body::Seat s = usual(b, -0.05f, 0.24f - 0.10f * sip);
    b.sit(s);
    const float y = top(b, 1.05f), z = edge(b) + 0.14f;
    const float yaw = 0.75f * drift(b.t, b.seed + 271, 6.0f, 1.0f);
    b.head(yaw * (1.0f - sip), 0.14f - 0.24f * sip);
    const Vec3 down(0.11f, y + b.m(0.06f), z), lips = b.mouth() + Vec3(0.004f, -0.035f, 0.052f);
    b.grip(1, lerp(down, lips, sip), normalize(lerp(Vec3(0, 1, 0), Vec3(0, 0.80f, -0.60f), sip)), Vec3(1.0f, -0.6f, -0.2f));
    b.inHand(FolkProp::Glass, 1);
    b.reach(0, Vec3(-0.08f, y + 0.045f, z), Vec3(0.9f, 0, 0.7f), Vec3(0, -1, 0), Vec3(-1.0f, -0.5f, -0.2f));
}

// On a step the knees are high and the elbows are on them.
void sitSteps(Body& b) {
    Body::Seat s;
    s.back = -0.02f; s.slump = 0.42f; s.apart = 0.20f; s.ahead = 0.03f + 0.05f * unit(b.seed, 275);
    b.sit(s);
    look(b, 0.8f, 0.06f);
    for (int i = 0; i < 2; ++i) {
        const float e = Body::sign(i);
        const Vec3 k = lerp(b.at(b.r.thigh[i]), b.at(b.r.calf[i]), 0.86f);
        b.reach(i, Vec3(e * 0.030f, k.y + 0.045f + 0.025f * (float)i, k.z + 0.105f), Vec3(-e * 0.65f, -0.35f, 0.7f), Vec3(-e * 0.3f, -1.0f, 0), Vec3(e * 1.0f, -0.25f, -0.3f));
    }
}

void sitDoze(Body& b) {
    Body::Seat s = usual(b, 0.20f, 0.16f);
    b.sit(s);
    // Down, down, and a start.
    const float u = wrap01(b.t / 11.0f + unit(b.seed, 280)), sink = smoothstep01(u / 0.75f) * (1.0f - smoothstep01((u - 0.94f) / 0.04f));
    b.head(0.10f * both(b.seed, 281), 0.18f + 0.50f * sink, 0.16f * both(b.seed, 282) * sink);
    for (int i = 0; i < 2; ++i) b.lap(i, 0.45f + 0.08f * (float)i, 0.05f);
}

} // namespace

bool poseSit(Body& b, FolkAct a) {
    switch (a) {
    case FolkAct::Sit:        sit(b); return true;
    case FolkAct::SitCrossed: sitCrossed(b); return true;
    case FolkAct::SitPhone:   sitPhone(b); return true;
    case FolkAct::SitPaper:   sitPaper(b); return true;
    case FolkAct::SitBook:    sitBook(b); return true;
    case FolkAct::SitTalk:    sitTalk(b); return true;
    case FolkAct::SitTable:   sitTable(b); return true;
    case FolkAct::SitEat:     sitEat(b); return true;
    case FolkAct::SitDrink:   sitDrink(b); return true;
    case FolkAct::SitRead:    sitRead(b); return true;
    case FolkAct::SitType:    sitType(b); return true;
    case FolkAct::SitStool:   sitStool(b); return true;
    case FolkAct::SitSteps:   sitSteps(b); return true;
    case FolkAct::SitDoze:    sitDoze(b); return true;
    default: return false;
    }
}

} // namespace folk
} // namespace pm
