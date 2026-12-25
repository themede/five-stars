// PsycheBody.cpp - twenty things two arms can say. Lengths are on the reference body: eyes 1.70 m
// up, shoulders 1.45, elbows 1.17, hips 0.93; x to the right, z ahead. Side 0 is the left.
#include "PsycheBody.h"
#include "ChatterBody.h"
#include "FolkBody.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::Body;
using folk::unit;
using folk::wander;
namespace {
constexpr float kIn = 0.30f, kOut = 0.35f;
float beat(float t, float hz) { return 0.5f - 0.5f * std::cos(TWO_PI * hz * t); }
// Up in `a` seconds, and it stays.
float up(float t, float a) { return smoothstep01(clampf(t / a, 0.0f, 1.0f)); }
}

void PsycheBody::lay(PsyHand h, float t, const FolkWho& who, const Vec3& target, FolkPose& io) {
    static const FolkFit none;
    const int items = io.items;
    Body b(io, t, who, none);
    io.items = items;                                                        // Body begins with empty hands; these are not
    const HumanRig& r = b.r;
    const int one = unit(who.seed, 511) < 0.14f ? 0 : 1;                     // the hand they write with
    const float e = Body::sign(one), tick = 0.010f * wander(t, who.seed + 512u, 0.9f);
    const Vec3 sh = b.at(r.upperarm[one]), head = b.at(r.head);
    const Quat hq = b.rot(r.head);
    // Everything hangs on the chest, so that it stays right on somebody who bends or walks.
    auto at = [&](float x, float y, float z) { return b.at(r.chest) + rotate(b.rot(r.chest), Vec3(x, y - 1.33f, z)); };
    auto both = [&](auto f) { for (int i = 0; i < 2; ++i) f(i, Body::sign(i)); };
    switch (h) {
    case PsyHand::Point: {
        Vec3 to = b.m(target) - sh; to.z = std::max(to.z, 0.35f * length(to));                       // nobody points behind the back
        const Vec3 u = normalizeSafe(to, Vec3(0, 0, 1));
        const float jab = 0.03f * beat(t, 1.1f);
        b.reach(one, sh + u * (0.50f + jab), u, Vec3(-e * 0.35f, -1.0f, 0.0f), Vec3(e * 0.7f, -1.0f, -0.2f));
        break;
    }
    case PsyHand::Wave: {
        const float w = std::sin(TWO_PI * 1.7f * t);
        b.reach(one, at(e * (0.33f + 0.06f * w), 1.66f, 0.20f), Vec3(e * (0.05f + 0.30f * w), 1.0f, 0.10f), Vec3(0, 0.05f, 1), Vec3(e * 0.8f, -1.0f, -0.2f));
        break;
    }
    case PsyHand::Beckon: {
        const float w = beat(t, 1.5f);
        b.reach(one, at(e * 0.24f, 1.30f + 0.06f * w, 0.38f - 0.10f * w), Vec3(-e * 0.1f, 0.35f + 0.6f * w, 0.9f - 0.9f * w), Vec3(0, 0.6f, -0.8f), b.easy(one));
        break;
    }
    case PsyHand::Shrug: {
        const float w = up(t, 0.35f) * (0.75f + 0.25f * beat(t, 0.45f));
        both([&](int i, float s) { b.reach(i, at(s * (0.30f + 0.07f * w), 1.02f + 0.10f * w, 0.24f), Vec3(s * 0.55f, 0.15f, 0.85f), Vec3(s * 0.1f, 1.0f, 0.15f), Vec3(s * 0.45f, -1.0f, -0.6f)); });
        break;
    }
    case PsyHand::Facepalm: {
        const Vec3 brow = head + rotate(hq, Vec3(e * 0.015f, 0.105f, 0.135f));
        b.reach(one, brow, rotate(hq, Vec3(-e * 0.75f, 0.65f, 0.0f)), rotate(hq, Vec3(0, 0, -1)), Vec3(e * 0.75f, -1.0f, 0.25f));
        break;
    }
    case PsyHand::Fist: {
        const float w = beat(t, 2.0f);
        b.reach(one, at(e * 0.27f, 1.52f + 0.09f * w, 0.32f + 0.06f * w), Vec3(-e * 0.1f, 1.0f, 0.35f - 0.35f * w), Vec3(-e, 0, 0.15f), Vec3(e * 0.8f, -1.0f, -0.1f));
        break;
    }
    case PsyHand::Calm: {
        // Both palms out and down: easy now.
        const float w = beat(t, 0.8f);
        both([&](int i, float s) { b.reach(i, at(s * 0.21f, 1.17f - 0.07f * w, 0.42f), Vec3(-s * 0.08f, 0.55f, 0.85f), Vec3(0, -0.75f, 0.65f), Vec3(s * 0.55f, -1.0f, -0.4f)); });
        break;
    }
    case PsyHand::Clap: {
        const float w = beat(t, 2.6f + 0.5f * unit(who.seed, 513));
        both([&](int i, float s) { b.reach(i, at(s * (0.022f + 0.085f * w), 1.24f + tick, 0.33f), Vec3(-s * 0.18f, 0.55f, 0.85f), Vec3(-s, 0.05f, 0), Vec3(s * 0.7f, -1.0f, -0.4f)); });
        break;
    }
    case PsyHand::HandsToMouth: {
        both([&](int i, float s) { b.reach(i, head + rotate(hq, Vec3(s * 0.035f, -0.005f + 0.006f * wander(t, who.seed + (uint32_t)i, 3.0f), 0.155f)), rotate(hq, Vec3(-s * 0.45f, 1.0f, 0.05f)), rotate(hq, Vec3(-s * 0.15f, 0, -1)), Vec3(s * 0.6f, -1.0f, 0.15f)); });
        break;
    }
    case PsyHand::Hips: b.hip(0); b.hip(1); break;
    case PsyHand::Watch: {
        // The left wrist comes up, the other hand pushes the sleeve back.
        b.reach(0, at(0.02f, 1.24f, 0.33f), Vec3(1.0f, 0.12f, 0.12f), Vec3(0, -0.8f, -0.6f), Vec3(-0.75f, -0.9f, -0.15f));
        if (t < 1.2f && unit(who.seed, 514) < 0.6f && items == 0) b.reach(1, at(-0.03f, 1.275f, 0.36f), Vec3(-1.0f, -0.05f, 0.05f), Vec3(0, -1, -0.1f), Vec3(0.75f, -0.9f, -0.15f));
        break;
    }
    case PsyHand::Yawn: {
        const float w = up(t, 0.55f) * (1.0f - up(t - 2.2f, 0.5f));
        b.reach(one, lerp(at(e * 0.22f, 1.10f, 0.25f), head + rotate(hq, Vec3(e * 0.01f, 0.015f, 0.150f)), w), rotate(hq, Vec3(-e * 0.8f, 0.6f, 0.05f)), rotate(hq, Vec3(0, 0, -1)), Vec3(e * 0.7f, -1.0f, 0.1f));
        break;
    }
    case PsyHand::Stretch: {
        const float w = up(t, 0.8f) * (1.0f - up(t - 2.8f, 0.6f));
        both([&](int i, float s) { b.reach(i, lerp(at(s * 0.30f, 1.05f, 0.18f), at(s * 0.30f, 1.93f, 0.02f), w), Vec3(s * 0.15f, lerpf(-0.4f, 1.0f, w), 0.1f), Vec3(-s * 0.3f, 0, 1), Vec3(s * 1.0f, -0.4f, -0.3f)); });
        break;
    }
    case PsyHand::Pray: {
        both([&](int i, float s) { b.reach(i, at(s * 0.014f, 1.29f + 0.4f * tick, 0.25f), Vec3(-s * 0.05f, 1.0f, 0.18f), Vec3(-s, 0, 0), Vec3(s * 0.85f, -0.85f, -0.1f)); });
        break;
    }
    case PsyHand::Scold: {
        const float w = beat(t, 2.4f);
        b.reach(one, at(e * 0.20f, 1.37f + 0.04f * w, 0.41f - 0.05f * w), Vec3(-e * 0.05f, 0.95f - 0.45f * w, 0.30f + 0.55f * w), Vec3(-e, 0, 0.1f), Vec3(e * 0.6f, -1.0f, -0.3f));
        if (unit(who.seed, 515) < 0.5f && items == 0) b.hip(1 - one);
        break;
    }
    case PsyHand::Salute:
        b.reach(1, head + rotate(hq, Vec3(0.105f, 0.125f, 0.115f)), rotate(hq, Vec3(-0.85f, 0.45f, 0.1f)), rotate(hq, Vec3(-0.15f, -0.75f, 0.45f)), Vec3(1.0f, -0.35f, 0.1f));
        break;
    case PsyHand::Chin: {
        b.reach(one, head + rotate(hq, Vec3(e * 0.012f, -0.075f, 0.135f)), rotate(hq, Vec3(-e * 0.55f, 0.8f, 0.05f)), rotate(hq, Vec3(-e * 0.2f, 0.25f, -1)), Vec3(e * 0.35f, -1.0f, 0.2f));
        if (items == 0) b.reach(1 - one, at(e * 0.13f, 1.10f, 0.22f), Vec3(e * 1.0f, 0.10f, 0.15f), Vec3(0, 0.3f, -1), Vec3(-e * 0.7f, -1.0f, -0.1f));
        break;
    }
    case PsyHand::Hug: {
        // An arm out to whoever stands there, round the shoulder if they are near enough.
        const float d = std::max(lengthXZ(target), 0.3f), far_ = b.m(clampf(d - 0.12f, 0.34f, 0.52f));
        const Vec3 u = normalizeSafe(Vec3(target.x, 0, std::max(target.z, 0.3f)), Vec3(0, 0, 1));
        b.reach(one, sh + u * far_ + Vec3(0, -0.03f + 0.02f * beat(t, 0.7f), 0), u, Vec3(0, -1.0f, 0.1f), Vec3(e * 0.8f, -0.8f, -0.2f));
        break;
    }
    case PsyHand::Cap: {
        // To the hair, and then the collar.
        const float w = up(t - 1.7f, 0.5f);
        b.reach(one, lerp(head + rotate(hq, Vec3(e * 0.095f, 0.115f, 0.06f + 0.03f * std::sin(3.0f * t))), at(e * 0.075f, 1.43f, 0.135f), w), lerp(rotate(hq, Vec3(-e * 0.25f, 0.9f, -0.35f)), Vec3(-e * 0.75f, 0.55f, 0.1f), w),
            lerp(rotate(hq, Vec3(-e, -0.1f, -0.1f)), Vec3(0, 0.1f, -1), w), Vec3(e * 0.95f, -0.75f, 0.05f));
        break;
    }
    default: break;
    }
}

const char* PsycheBody::name(PsyHand h) {
    static const char* const n[] = { "none", "point", "wave", "shrug", "facepalm", "fist", "calm", "clap", "hands to mouth", "hips", "watch", "yawn", "stretch", "pray", "beckon", "scold", "salute", "chin", "hug", "cap" };
    return h < PsyHand::Count ? n[(int)h] : "?";
}

void PsycheBody::update(Folk& folk, const Psyche& psyche, double seconds, float dt) {
    (void)seconds;
    for (auto& o : m_on) o.second.seen = false;
    if (psyche.bids().empty() && m_on.empty()) return;
    for (const auto& one : folk.people()) {
        Folk::Person& p = *one;
        const uint32_t key = p.key | m_salt;
        const PsyBid* b = psyche.bid(key);
        auto i = m_on.find(p.key);
        if (!b && i == m_on.end()) continue;
        // Past thirty metres a wave is still seen, a finger is not. Sitters, and those with an umbrella, a tray or a dog, have no hand free.
        const bool can = b && b->life == p.life && b->hand != PsyHand::None && p.away < 38.0f && !p.rides && !p.bones.empty() && !folkSits(p.act) && p.pose.items <= 0 && (p.act == FolkAct::Stand || p.walks) &&
            (!p.walks || p.carry == FolkCarry::Free) && b->what != PsyDo::Duck && b->what != PsyDo::HandsUp && b->what != PsyDo::Call && b->what != PsyDo::Film && b->what != PsyDo::HelpUp;
        if (!can && i == m_on.end()) continue;
        if (i == m_on.end()) { i = m_on.emplace(p.key, On()).first; i->second.life = p.life; }
        On& o = i->second;
        if (o.life != p.life) { m_on.erase(i); continue; }
        o.seen = true;
        if (can && o.hand != b->hand) {
            // From one gesture to the next through the arms hanging down.
            if (o.in > 0.02f && o.hand != PsyHand::None) o.in = std::max(o.in - dt / (0.6f * kOut), 0.0f); else { o.hand = b->hand; o.since = 0.0f; o.in = 0.0f; }
        } else o.in = can ? std::min(o.in + dt / kIn, 1.0f) : std::max(o.in - dt / kOut, 0.0f);
        o.since += dt;
        if (b) o.at = b->target;
        if (o.in <= 0.0f || o.hand == PsyHand::None || p.bones.empty()) continue;
        const Vec3 d = o.at - p.pos;
        const float c = std::cos(p.yaw), s = std::sin(p.yaw);
        m_work = p.pose;
        lay(o.hand, o.since, p.who, Vec3(d.x * c - d.z * s, d.y, d.x * s + d.z * c), m_work);
        const float k = smoothstep01(o.in);
        if (k < 1.0f) for (int n = 0; n < kHumanSkinBoneCount; ++n) {
            const size_t q = (size_t)n;
            m_work.pose.worldPos[q] = lerp(p.pose.pose.worldPos[q], m_work.pose.worldPos[q], k);
            m_work.pose.worldRot[q] = slerp(p.pose.pose.worldRot[q], m_work.pose.worldRot[q], k);
        }
        folkBones(m_work, m_mesh, p.place, p.bones.data());               // p.pose stays as it was: tomorrow's fade begins there
    }
    for (auto i = m_on.begin(); i != m_on.end();) { if (!i->second.seen || (i->second.in <= 0.0f && i->second.since > 0.1f)) i = m_on.erase(i); else ++i; }
}

} // namespace pm
