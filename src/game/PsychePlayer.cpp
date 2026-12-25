// PsychePlayer.cpp - what he does near them: a gun in the hand, a shoulder, a stare, standing
// in the way. And what they do when they see him again.
#include "Psyche.h"
#include <algorithm>
#include <cmath>

namespace pm {
using A = PsyAct;
using T = PsyTrait;
using W = PsyWhat;

void Psyche::own(PsySelf& s, PsyWhat w, float size) {
    if (!s.there) return;
    const double rest = w == W::Rush ? 40.0 : w == W::Stare || w == W::Block ? 25.0 : w == W::Threat ? 1.5 : 2.5;
    if (m_f.seconds - s.at[(int)w] < rest) return;
    PsyNotice n;
    n.what = w; n.pos = m_f.player; n.size = size; n.sure = 0.97f; n.seen = true; n.player = true; n.away = s.away; n.at = m_f.seconds;
    ++counts.notices;
    hear(s, n, w == W::Bump || w == W::Threat ? 0.10f + 0.15f * s.roll() : 0.3f + 0.4f * s.roll());
}

void Psyche::player(float dt) {
    const PsyFeed& f = m_f;
    const Vec3 v(f.velocity.x, 0, f.velocity.z), look = normalizeSafe(Vec3(f.look.x, 0, f.look.z), Vec3(0, 0, 1));
    const float speed = length(v);
    // ---- the gun ----
    if (f.afoot && f.armed) {
        PsyScene* e = m_gun ? scene(m_gun) : nullptr;
        if (!e) { happened(W::Gun, f.player, f.aiming ? 1.0f : 0.6f, true); m_gun = m_scene; e = scene(m_gun); }
        if (e) { e->pos = f.player; e->last = f.seconds; e->live = true; e->size = f.aiming ? 1.0f : 0.6f; }
    } else m_gun = 0;
    if (f.afoot && f.armed && f.aiming) {
        PsySelf* in = nullptr; float best = 0.0f;
        for (PsySelf* s : m_near) {
            if (s->away > 16.0f) break;
            const Vec3 to = s->body.pos - f.player;
            const float d = std::max(lengthXZ(to), 0.1f), c = (to.x * look.x + to.z * look.z) / d;
            if (c < std::cos(std::atan2(0.42f, d) + 0.015f)) continue;
            const float w = c * 2.0f - 0.04f * d;
            if (w > best) { best = w; in = s; }
        }
        if (in && !(in->act == A::HandsUp || in->act == A::Beg || in->act == A::Flee || in->act == A::Resist)) own(*in, W::Threat, 1.0f);
    }
    if (!f.afoot) return;
    // ---- shoulders, looks, being in the way ----
    for (PsySelf* s : m_near) {
        if (s->away > 7.0f) break;
        const Vec3 to = s->body.pos - f.player;
        const float d = std::max(s->away, 0.05f);
        if (std::fabs(to.y) > 1.2f) continue;
        const float closing = (v.x * to.x + v.z * to.z) / d;
        if (d < 0.62f && closing > 0.9f && f.seconds - m_bumpAt > 0.5) { m_bumpAt = f.seconds; own(*s, W::Bump, clampf(closing / 4.0f, 0.3f, 1.2f)); }
        else if (speed > 4.8f && d < 2.4f && closing > 1.0f && s->roll() < 4.0f * dt) own(*s, W::Rush, 0.6f);
        const float facing = (to.x * look.x + to.z * look.z) / d;
        if (speed < 0.3f && d < 4.0f && facing > std::cos(0.16f) && !f.armed) s->stared += dt; else s->stared = std::max(s->stared - 2.0f * dt, 0.0f);
        if (s->stared > 3.0f) { s->stared = -6.0f; own(*s, W::Stare, 0.5f); }
        const Vec3 ahead(std::sin(s->body.yaw), 0, std::cos(s->body.yaw));
        if (s->body.walks && s->body.speed < 0.25f && speed < 0.3f && d < 1.3f && -(to.x * ahead.x + to.z * ahead.z) / d > 0.8f) s->blocked += dt; else s->blocked = std::max(s->blocked - dt, 0.0f);
        if (s->blocked > 1.6f) { s->blocked = -8.0f; own(*s, W::Block, 0.5f); }
    }
}

// They see him, and it comes back to them.
void Psyche::meeting(PsySelf& s) {
    for (const PsyScene& e : m_scenes) if (e.live && e.player && e.what != W::Gun) return;                       // not in the middle of it
    if (!m_f.afoot || s.away > 9.0f || s.body.busy > 1 || m_f.seconds - s.metAt < 100.0) return;
    const Vec3 to = m_f.player - s.body.pos;
    if (std::fabs(wrapPi(std::atan2(to.x, to.z) - s.body.yaw)) > 1.2f || std::fabs(to.y) > 2.0f) return;
    PsyNotice n;
    n.pos = m_f.player; n.player = true; n.seen = true; n.away = s.away; n.at = m_f.seconds; n.sure = 0.9f; n.size = 0.6f;
    // A picture in the papers is not a memory, but it will do.
    if (m_f.known > 0.25f && std::fabs(s.regard) < 0.25f) {
        if (s.roll() > 0.35f * m_f.known * (0.3f + s.trait(T::Curious))) { s.metAt = m_f.seconds - 90.0; return; }
        s.metAt = m_f.seconds; n.what = W::Famous;
        hear(s, n, 0.4f);
        return;
    }
    if (std::fabs(s.regard) < 0.16f) return;
    s.metAt = m_f.seconds;
    n.what = W::Greeted;
    if (s.regard > 0.0f) { begin(s, A::Greet, n, "has not forgotten what he did for them"); return; }
    n.what = W::Insulted;
    s.fear = saturate(s.fear - 0.35f * s.regard * s.trait(T::Nervy) * 2.0f);
    const float face = s.trait(T::Bold) + 0.6f * s.trait(T::Hot) - s.trait(T::Nervy) - 0.6f * s.fear;
    if (m_f.armed || face < 0.1f) begin(s, A::Avoid, n, "remembers him, and not fondly");
    else if (face > 0.75f) begin(s, A::Scold, n, "has waited for this");
    else begin(s, A::Snub, n, "remembers him");
}

} // namespace pm
