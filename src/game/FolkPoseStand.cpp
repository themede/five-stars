// On their feet: waiting, talking, reading, holding on to something. Lengths are on
// the reference body: eyes 1.70 m up, shoulders 1.45, elbows 1.17, hips 0.93.
#include "FolkBody.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace folk {
namespace {

// The head of somebody with nothing to look at: here, there, down for a while.
void idleHead(Body& b, float reach = 0.55f, float down = 0.05f) {
    const float y = drift(b.t, b.seed + 40, 4.5f, 0.9f), p = drift(b.t, b.seed + 41, 6.0f, 1.2f);
    b.head(reach * y * std::fabs(y), down + 0.12f * p, 0.05f * drift(b.t, b.seed + 42, 9.0f, 2.0f));
}

// The usual body over the usual feet.
void upright(Body& b, float pitch = 0.03f, float shrug = 0.0f, float wide = 0.10f, float yaw = 0.0f) {
    const Body::Stance s = b.idle(wide);
    b.stand(s);
    b.spine(pitch, yaw + 0.05f * drift(b.t, b.seed + 43, 7.0f, 1.5f), -0.085f * s.weight, shrug);
}

void idleArm(Body& b, int side) {
    switch ((b.seed >> (4 + 3 * side)) % 5u) {
    case 0:  b.pocket(side); break;
    case 1:  b.hip(side); break;
    default: b.hang(side, 0.05f + 0.03f * wander(b.t, b.seed + 44u + (uint32_t)side, 0.13f), 0.11f, 0.24f); break;
    }
}

void stand(Body& b) {
    upright(b);
    idleHead(b);
    for (int i = 0; i < 2; ++i) b.hang(i, 0.05f + 0.03f * wander(b.t, b.seed + 44u + (uint32_t)i, 0.13f), 0.11f, 0.24f);
}

void armsFolded(Body& b) {
    upright(b, -0.02f, 0.05f);
    idleHead(b);
    // One forearm lies on the other. Which is on top is a habit for life.
    const int top = (int)(b.seed & 1u), low = 1 - top;
    const float s = Body::sign(top);
    b.reach(low, b.chest(Vec3(s * 0.135f, -0.175f, 0.150f)), Vec3(s, 0.10f, 0.05f), Vec3(s * 0.15f, 0.25f, -1.0f), Vec3(-s * 0.75f, -1.0f, 0.05f));
    b.reach(top, b.chest(Vec3(-s * 0.150f, -0.105f, 0.175f)), Vec3(-s, 0.18f, -0.10f), Vec3(-s * 0.1f, 0.05f, -1.0f), Vec3(s * 0.75f, -1.0f, 0.10f));
}

void pockets(Body& b) {
    upright(b, 0.05f, 0.03f);
    idleHead(b, 0.6f, 0.10f);
    b.pocket(0); b.pocket(1);
}

void onHips(Body& b) {
    upright(b, -0.02f, 0.0f, 0.13f);
    idleHead(b, 0.8f, 0.0f);
    const bool two = b.seed & 4u;
    b.hip(1);
    if (two) b.hip(0); else b.hang(0);
}

// The phone lies in the palm, its face to the eyes; the thumb is never quite still.
void phoneIn(Body& b, int side, const Vec3& where) {
    const float s = Body::sign(side);
    const Vec3 to = normalize(b.eyes() - where);
    b.reach(side, where, Vec3(-s * 0.62f, 0.55f, 0.55f), to, b.easy(side) + Vec3(0, 0, 0.25f));
    b.inHand(FolkProp::Phone, side, 0.85f, Vec3(0, 0.02f, 0.012f));
}

void phone(Body& b) {
    const int side = (b.seed & 6u) ? 1 : 0;
    const float s = Body::sign(side);
    upright(b, 0.10f);
    // Up from it now and then, to see that the world is still there.
    const float up = spell(b.t, b.seed + 50, 17.0f, 0.14f, 0.5f);
    const Vec3 p(s * 0.075f + 0.004f * wander(b.t, b.seed + 51, 0.4f), 1.265f + 0.006f * wander(b.t, b.seed + 52, 0.3f), 0.330f);
    b.lookAt(p, 1.0f - up, 0.5f * both(b.seed, 53), 0.02f);
    phoneIn(b, side, p);
    idleArm(b, 1 - side);
}

void call(Body& b) {
    const int side = (int)(b.seed >> 3 & 1u);
    const float s = Body::sign(side), talk = spell(b.t, b.seed + 55, 9.0f, 0.55f, 0.6f);
    upright(b, 0.02f, 0.02f, 0.09f, 0.25f * drift(b.t, b.seed + 56, 6.0f, 1.4f));
    b.head(0.35f * drift(b.t, b.seed + 57, 5.0f, 1.1f), 0.08f + 0.05f * talk * wander(b.t, b.seed, 0.9f), s * -0.10f);
    const Vec3 ear = b.at(b.r.head) + rotate(b.rot(b.r.head), Vec3(s * 0.098f, 0.010f, 0.045f));
    const Quat h = b.rot(b.r.head);
    b.reach(side, ear, rotate(h, Vec3(-s * 0.10f, 0.80f, -0.60f)), rotate(h, Vec3(-s, 0.0f, 0.10f)), Vec3(s * 0.55f, -1.0f, 0.90f));
    b.inHand(FolkProp::Phone, side, 1.35f, Vec3(0, -0.015f, 0.012f));
    // The other hand explains it to somebody who cannot see.
    const float g = talk * (0.5f + 0.5f * wander(b.t, b.seed + 58, 0.45f));
    const Vec3 rest(-s * 0.24f, 0.95f, 0.10f), say(-s * (0.24f + 0.06f * wander(b.t, b.seed + 59, 0.6f)), 1.17f, 0.30f);
    b.reach(1 - side, lerp(rest, say, g), Vec3(-s * 0.05f, lerpf(-1.0f, 0.35f, g), lerpf(0.3f, 1.0f, g)), Vec3(s, lerpf(0.0f, 0.8f, g), 0.0f), b.easy(1 - side));
}

void paper(Body& b) {
    upright(b, 0.02f);
    // A broadsheet held open: both thumbs up its sides. Every so often it is
    // lowered, for a look round.
    const float low = spell(b.t, b.seed + 60, 23.0f, 0.13f, 0.8f), line = wander(b.t, b.seed + 61, 0.17f);
    const Vec3 c(0.0f, 1.285f - 0.13f * low, 0.375f);
    const Quat q = Quat::rotX(0.42f + 0.25f * low + 0.02f * wander(b.t, b.seed + 62, 0.2f));
    b.lookAt(c + Vec3(0.12f * line, 0.05f, 0), 1.0f - low, 0.45f * both(b.seed, 63), 0.0f);
    const Vec3 l(-0.285f, -0.06f, -0.004f), g(0.285f, -0.06f, -0.004f);
    b.item(FolkProp::Paper, c, q, 3, l, g);
    const Vec3 up = rotate(q, Vec3(0, 1, 0));
    b.grip(0, b.on(c, q, l), up, b.easy(0)); b.grip(1, b.on(c, q, g), up, b.easy(1));
}

void cup(Body& b) {
    const int side = (b.seed & 6u) ? 1 : 0;
    const float s = Body::sign(side), sip = spell(b.t, b.seed + 65, 14.0f, 0.20f, 0.9f);
    upright(b, 0.03f - 0.06f * sip);
    const float y = drift(b.t, b.seed + 40, 4.5f, 0.9f);
    b.head(0.5f * y * (1.0f - sip), 0.04f - 0.16f * sip);
    const Vec3 lips = b.mouth() + Vec3(s * 0.004f, -0.045f, 0.050f);
    const Vec3 hold(s * 0.155f, 1.150f, 0.270f);
    const Vec3 axis = normalize(lerp(Vec3(0, 1, 0.05f), Vec3(0, 0.80f, -0.60f), sip));
    b.grip(side, lerp(hold, lips, sip), axis, b.easy(side) + Vec3(s * 0.4f * sip, 0.2f * sip, 0.3f));
    b.inHand(FolkProp::Cup, side, 0.0f, Vec3(0, 0, 0.0f));
    idleArm(b, 1 - side);
}

// Back to a wall, one sole up against it.
void lean(Body& b) {
    const int up = (int)(b.seed >> 5 & 1u), down = 1 - up;
    const float s = Body::sign(up), wall = -b.m(b.fit.wall);
    const float ay = b.r.ankleHeight;
    const Quat q = Quat::rotX(-0.13f) * Quat::rotZ(-0.05f * s);
    Vec3 h(-0.03f * s, 0, wall + 0.135f);
    const Vec3 foot(-s * 0.075f, ay, 0.0f), sole(s * 0.105f, 0.40f, wall + 0.105f);
    h.y = b.hipsOver(h, q, down ? sole : foot, down ? foot : sole, 0.985f);
    h.y = std::min(h.y, b.hipsOver(h, q, foot, foot, 0.985f));
    b.pelvis(h, q);
    b.leg(down, foot, 0.0f, -s * 0.16f, Vec3(-s * 0.16f, 0, 1));
    b.leg(up, sole, 1.05f, s * 0.12f, Vec3(s * 0.22f, 0.1f, 1));
    b.spine(0.08f, 0.0f, 0.05f * s);
    // Shoulder blades on the wall.
    idleHead(b, 0.7f, 0.10f);
    if (b.seed & 8u) { b.pocket(0); b.pocket(1); return; }
    if (b.seed & 16u) {
        const Vec3 p(0.05f, 1.22f, h.z + 0.30f);
        b.lookAt(p);
        phoneIn(b, 1, p);
        b.pocket(0);
        return;
    }
    const float g = Body::sign((int)(b.seed & 1u));
    const int top = (int)(b.seed & 1u);
    b.reach(1 - top, b.chest(Vec3(g * 0.135f, -0.175f, 0.150f)), Vec3(g, 0.10f, 0.05f), Vec3(g * 0.15f, 0.25f, -1.0f), Vec3(-g * 0.75f, -1.0f, 0.05f));
    b.reach(top, b.chest(Vec3(-g * 0.150f, -0.105f, 0.175f)), Vec3(-g, 0.18f, -0.10f), Vec3(-g * 0.1f, 0.05f, -1.0f), Vec3(g * 0.75f, -1.0f, 0.10f));
}

// Shopping: one bag, or one each side.
void bags(Body& b) {
    upright(b, 0.04f, -0.03f);
    idleHead(b, 0.7f);
    const bool two = b.seed & 4u;
    for (int i = 0; i < 2; ++i) {
        const float w = 0.02f * wander(b.t, b.seed + 70u + (uint32_t)i, 0.35f);
        if (i == 0 && !two) { idleArm(b, 0); continue; }
        b.reach(i, b.at(b.r.upperarm[i]) + Vec3(Body::sign(i) * 0.085f, -0.595f, 0.045f + w), Vec3(0, -1, 0.05f), Vec3(-Body::sign(i), 0, 0), b.easy(i));
        // It hangs, whatever the hand does.
        const Vec3 g = b.palm(i);
        FolkItem& it = b.item(i == 1 && !(b.seed & 64u) ? FolkProp::Case : FolkProp::Bag, g, Quat::rotX(-1.5f * w) * Quat::rotY(HALF_PI), 1 << i);
        it.grip[i] = it.pos;
    }
}

// Standing in a train. The feet are set, the rest gives.
void ride(Body& b, bool pole) {
    const float k = b.fit.sway, a = k * wander(b.t, b.seed / 7 + 1, 0.33f), c = k * wander(b.t, b.seed / 7 + 2, 0.47f);
    const int side = b.fit.hold.x < 0.0f ? 0 : 1;
    Body::Stance s = b.idle(0.15f);
    s.weight = 0.35f * s.weight + 0.5f * a; s.toe = 0.22f; s.drop = 0.012f; s.back = 0.02f * c;
    b.stand(s);
    b.spine(0.03f + 0.03f * c, 0.0f, -0.05f * s.weight + 0.03f * a);
    const Vec3 h = b.m(b.fit.hold);
    const float e = Body::sign(side);
    const bool reads = !pole && (b.seed & 3u) == 1u;
    if (reads) {
        const Vec3 p(-e * 0.085f, 1.24f, 0.32f);
        b.lookAt(p, 0.9f);
        phoneIn(b, 1 - side, p);
    } else {
        idleHead(b, 0.7f, 0.05f);
        idleArm(b, 1 - side);
    }
    if (pole) b.grip(side, h, Vec3(0, 1, 0), Vec3(e * 0.8f, -1.0f, -0.1f));
    else      b.grip(side, h, Vec3(-e, 0, 0.0f), Vec3(e * 0.9f, -0.6f, 0.35f));
}

// Where is it? The watch, then down the line, then the watch again.
void wait(Body& b) {
    const float watch = spell(b.t, b.seed + 75, 19.0f, 0.15f, 0.55f), peer = spell(b.t + 7.0f, b.seed + 75, 19.0f, 0.28f, 0.8f);
    const float way = (b.seed & 2u) ? 1.0f : -1.0f;
    Body::Stance s = b.idle(0.11f);
    s.weight = lerpf(s.weight, way * 0.7f, peer);
    b.stand(s);
    b.spine(0.03f + 0.10f * peer, 0.22f * way * peer, -0.08f * s.weight);
    const Vec3 wrist(-0.03f, 1.225f, 0.275f);
    const float y = drift(b.t, b.seed + 40, 4.5f, 0.9f);
    b.lookAt(wrist, watch, lerpf(0.4f * y, 1.05f * way, peer), 0.05f);
    if (watch > 0.001f) {
        // Up from the side in a curve round the ribs.
        const Vec3 down = b.at(b.r.upperarm[0]) + Vec3(-0.095f, -0.560f, 0.075f);
        const Vec3 at = lerp(down, wrist, watch) + Vec3(-0.10f, 0, 0.10f) * (4.0f * watch * (1.0f - watch) * 0.5f);
        b.reach(0, at, lerp(Vec3(0.05f, -1, 0.15f), Vec3(1.0f, 0.10f, 0.12f), watch), lerp(Vec3(1, 0, -0.3f), Vec3(0, -0.8f, -0.6f), watch), Vec3(-0.75f, -0.9f, -0.15f));
    } else {
        b.reach(0, b.at(b.r.upperarm[0]) + Vec3(-0.095f, -0.560f, 0.075f), Vec3(0.05f, -1, 0.15f), Vec3(1, 0, -0.3f), Vec3(-0.75f, -0.9f, -0.15f));
    }
    idleArm(b, 1);
}

// Before a picture, or a ceiling: hands behind the back.
void gaze(Body& b) {
    const float up = 0.10f + 0.16f * drift(b.t, b.seed + 80, 8.0f, 1.6f), tilt = 0.12f * drift(b.t, b.seed + 81, 11.0f, 1.4f);
    upright(b, -0.03f - 0.10f * saturate(up));
    b.head(0.30f * drift(b.t, b.seed + 82, 7.0f, 1.8f), -up, tilt);
    if (b.seed & 4u) {
        for (int i = 0; i < 2; ++i) {
            const float s = Body::sign(i);
            b.reach(i, b.at(b.r.pelvis) + Vec3(s * 0.025f, 0.005f + 0.035f * (float)i, -0.185f), Vec3(-s * 0.85f, -0.55f, 0.0f), Vec3(0, 0.1f, i ? -1.0f : 1.0f), Vec3(s * 1.0f, -0.1f, -0.7f));
        }
        return;
    }
    // Or a hand at the chin, its elbow in the other.
    b.reach(0, b.chest(Vec3(0.095f, -0.225f, 0.165f)), Vec3(1, 0.05f, 0.15f), Vec3(0.1f, 1.0f, -0.35f), Vec3(-0.75f, -1.0f, 0.05f));
    const Vec3 chin = b.at(b.r.head) + rotate(b.rot(b.r.head), Vec3(0.030f, -0.045f, 0.135f));
    b.reach(1, chin, Vec3(-0.45f, 0.85f, -0.10f), Vec3(-0.35f, 0.15f, -1.0f), Vec3(0.10f, -1.0f, 0.20f));
}

void photo(Body& b) {
    const float up = spell(b.t, b.seed + 85, 13.0f, 0.62f, 0.8f);
    upright(b, 0.02f - 0.05f * up);
    const float aim = 0.16f * drift(b.t, b.seed + 86, 6.0f, 1.8f);
    const Vec3 c = lerp(Vec3(0.02f, 1.24f, 0.30f), Vec3(0.02f, 1.640f, 0.37f), up);
    const Quat q = Quat::rotY(0.4f * aim) * Quat::rotX(lerpf(0.75f, -0.08f, up));
    b.lookAt(c, 0.85f, aim, -0.1f);
    const Vec3 l(-0.078f, 0, 0), g(0.078f, 0, 0);
    b.item(FolkProp::Camera, c, q, 3, l, g);
    const Vec3 top = rotate(q, Vec3(0, 1, 0));
    for (int i = 0; i < 2; ++i) b.grip(i, b.on(c, q, i ? g : l), top, Vec3(Body::sign(i) * 0.5f, -1.0f, 0.1f));
}

// Two people and one conversation: when one has the floor the other nods.
void talk(Body& b) {
    const uint32_t p = b.who.pair ? b.who.pair : b.seed;
    const float turn = 0.5f + 0.5f * clampf(3.0f * drift(b.t, p + 90, 5.5f, 0.8f), -1.0f, 1.0f);
    const float say = b.who.role ? 1.0f - turn : turn;
    upright(b, 0.03f + 0.03f * say);
    const float nod = (1.0f - say) * spell(b.t, b.seed + 91, 3.7f, 0.35f, 0.25f) * std::sin(b.t * 9.0f);
    b.head(0.12f * drift(b.t, b.seed + 92, 4.0f, 0.8f), 0.03f + 0.07f * nod + 0.04f * say * wander(b.t, b.seed, 0.8f), 0.06f * wander(b.t, b.seed + 93, 0.21f));
    for (int i = 0; i < 2; ++i) {
        const float s = Body::sign(i);
        const uint32_t h = b.seed + 94u + 7u * (uint32_t)i;
        // The words come in phrases and the hand beats them.
        const float big = say * (0.25f + 0.75f * smoothstep01(0.5f + 0.9f * drift(b.t, h, 2.6f, 0.55f))) * (i == (int)(b.seed & 1u) ? 1.0f : 0.55f);
        const float beat = 0.035f * std::sin(b.t * 7.5f + 2.0f * unit(h)) * big;
        const Vec3 rest = b.at(b.r.upperarm[i]) + Vec3(s * 0.085f, -0.545f, 0.105f);
        const Vec3 up(s * (0.20f + 0.07f * wander(b.t, h + 1, 0.4f)), 1.170f + beat, 0.310f + 0.04f * wander(b.t, h + 2, 0.5f));
        const float open = 0.5f + 0.5f * wander(b.t, h + 3, 0.35f);
        b.reach(i, lerp(rest, up, big), lerp(Vec3(0, -1, 0.25f), Vec3(-s * 0.15f, 0.30f + 5.0f * beat, 1.0f), big),
                lerp(Vec3(-s, 0, -0.35f), Vec3(-s, open, 0), big), b.easy(i));
    }
}

void clap(Body& b) {
    const float on = spell(b.t, b.seed + 100, 16.0f, 0.42f, 0.7f), beat = 0.5f - 0.5f * std::cos(TWO_PI * (2.3f + 0.5f * unit(b.seed, 101)) * b.t);
    upright(b);
    b.head(0.10f * drift(b.t, b.seed + 102, 5.0f, 1.0f), 0.04f + 0.03f * std::sin(b.t * 3.9f), 0.06f * std::sin(b.t * 1.95f));
    for (int i = 0; i < 2; ++i) {
        const float s = Body::sign(i);
        const Vec3 rest = Vec3(s * 0.055f, 0.985f, 0.205f), up(s * (0.012f + 0.085f * beat), 1.205f + 0.015f * (float)i, 0.300f);
        b.reach(i, lerp(rest, up, on), lerp(Vec3(-s * 0.55f, -0.80f, 0.35f), Vec3(-s * 0.10f, 0.55f, 0.8f), on), lerp(Vec3(-s * 0.2f, 0, -1), Vec3(-s, 0, 0), on), b.easy(i) + Vec3(s * 0.3f, 0, 0));
    }
}

// A head bowed over folded hands.
void bow(Body& b) {
    Body::Stance s = b.idle(0.08f);
    s.weight *= 0.3f;
    b.stand(s);
    b.spine(0.10f, 0, -0.03f * s.weight);
    b.head(0, 0.55f + 0.06f * drift(b.t, b.seed + 105, 12.0f, 3.0f));
    for (int i = 0; i < 2; ++i) {
        const float e = Body::sign(i);
        b.reach(i, Vec3(e * 0.020f, 1.015f + 0.02f * (float)i, 0.205f), Vec3(-e * 0.75f, -0.45f, 0.45f), Vec3(-e * 0.4f, 0.1f, -1.0f), Vec3(e * 0.9f, -1.0f, -0.5f));
    }
}

} // namespace

bool poseStand(Body& b, FolkAct a) {
    switch (a) {
    case FolkAct::Stand:      stand(b); return true;
    case FolkAct::ArmsFolded: armsFolded(b); return true;
    case FolkAct::Pockets:    pockets(b); return true;
    case FolkAct::OnHips:     onHips(b); return true;
    case FolkAct::Phone:      phone(b); return true;
    case FolkAct::Call:       call(b); return true;
    case FolkAct::Paper:      paper(b); return true;
    case FolkAct::Cup:        cup(b); return true;
    case FolkAct::Lean:       lean(b); return true;
    case FolkAct::Bags:       bags(b); return true;
    case FolkAct::Strap:      ride(b, false); return true;
    case FolkAct::Pole:       ride(b, true); return true;
    case FolkAct::Wait:       wait(b); return true;
    case FolkAct::Gaze:       gaze(b); return true;
    case FolkAct::Photo:      photo(b); return true;
    case FolkAct::Talk:       talk(b); return true;
    case FolkAct::Clap:       clap(b); return true;
    case FolkAct::Bow:        bow(b); return true;
    default: return false;
    }
}

} // namespace folk

const char* folkActName(FolkAct a) {
    static const char* const n[kFolkActs] = {
        "stand", "arms folded", "pockets", "on hips", "phone", "call", "paper", "cup", "lean", "bags", "strap", "pole", "wait", "gaze", "photo", "talk", "clap", "bow",
        "sit", "sit crossed", "sit phone", "sit paper", "sit book", "sit talk", "sit table", "sit eat", "sit drink", "sit read", "sit type", "sit stool", "sit steps", "sit doze",
        "counter", "wipe", "till", "cook", "sweep", "tray", "barber", "shelf",
        "sax", "violin", "buckets", "guitar", "dance", "dribble", "stretch", "box", "kneel" };
    return n[(int)a];
}

} // namespace pm
