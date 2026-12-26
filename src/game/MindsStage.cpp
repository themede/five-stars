#include "MindsStage.h"
#include "FolkBody.h"
#include "../world/NewYork.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::unit;

std::unique_ptr<NyMover> MindsStage::makeThings() {
    auto t = std::make_unique<MindsThings>();
    m_things = t.get();
    return t;
}

float MindsStage::Ground::under(float x, float z, float near_) const {
    // relief: how the hill lies there; what is asked of the tops is asked on the plan.
    const float lie = clampf(hill.x * (x - at.x) + hill.z * (z - at.z), -0.20f, 0.20f);
    if (level || !tops) return flat + lie;
    const float up = land + lie;
    near_ -= up;
    // The step itself where there is one near the slope they climb; else the slope: the block
    // of a stoop is one great step, and those one sees are inside it.
    const float mean = flat - land + clampf(slope.x * (x - at.x) + slope.z * (z - at.z), -0.40f, 0.40f);
    float y = 0.0f;
    const bool ground = !tops->noGround(x, z, near_) && near_ > -0.36f;
    if (!tops->below(x, z, mean + 0.17f, y)) y = ground ? 0.0f : -99.0f;
    else if (ground) y = std::max(y, 0.0f);
    return (std::fabs(y - mean) < 0.20f ? y : mean) + up;
}

void MindsStage::begin(const Vec3& eye, double seconds, float dt) {
    m_eye = eye; m_dt = dt; m_t = (float)std::fmod(seconds, 36000.0);
    ++m_frame;
    m_dogs.clear();
    if (m_things) m_things->clear();
    m_by.clear();
    if (m_minds) for (const MindBody& b : m_minds->bodies()) m_by[b.key] = &b;
}

MindsStage::Actor& MindsStage::play(const MindBody& b, bool due) {
    std::unique_ptr<Actor>& one = m_actors[b.key];
    if (!one) one = std::make_unique<Actor>();
    Actor& a = *one;
    if (a.life != b.life) { a.figure.forget(); a.dog.on = false; a.posed = false; a.owed = 0.0f; a.life = b.life; }
    a.frame = m_frame;
    Ground g;
    g.tops = m_tops; g.level = !b.steps; g.flat = b.pos.y; g.at = b.pos; g.slope = b.slope; g.land = b.land; g.hill = b.hill;
    // Far off, or behind the back, the feet wait for the next picture and catch up then.
    a.owed = std::min(a.owed + m_dt, 0.25f);
    if (due || !a.posed || b.away < 30.0f) {
        const int n = 1 + (int)(a.owed / 0.055f);
        for (int i = 0; i < n; ++i) a.figure.step(a.owed / (float)n, b, g);
        a.owed = 0.0f;
    }
    if (b.dog) a.dog.step(m_dt, b.seed, m_t, b); else a.dog.on = false;
    if (due || !a.posed) {
        MindMate mate;
        const auto o = b.mate ? m_by.find(b.mate) : m_by.end();
        if (o != m_by.end()) { mate.on = true; mate.pos = o->second->pos; mate.yaw = o->second->yaw; mate.scale = o->second->scale; }
        MindBody c = b;
        // A hand held out to nobody is let go of.
        if (!mate.on && (c.gesture == MindGesture::HoldHand || c.gesture == MindGesture::Shake || c.gesture == MindGesture::Hug)) c.gesture = MindGesture::None;
        a.figure.pose(c, mate, m_t, a.pose, a.place);
        a.posed = true;
    }
    if (m_things && length(b.pos - m_eye) < 90.0f) things(b, a);
    return a;
}

void MindsStage::end() {
    for (auto i = m_actors.begin(); i != m_actors.end();) if (i->second->frame != m_frame) i = m_actors.erase(i); else ++i;
}

// What hangs from hands, stands before them and runs beside them.
void MindsStage::things(const MindBody& b, Actor& a) {
    const MindFigure& f = a.figure;
    const Quat turn = Quat::rotY(b.yaw);
    if (b.gesture == MindGesture::Pram) {
        const int kind = (int)(folk::mix(b.seed, 941) % 3u);
        // On stairs it lies as the stairs lie; two hold it, clear of the steps.
        Mat4 at = a.place;
        for (int i : { 0, 2 }) at.m[i][1] += b.hill.x * at.m[i][0] + b.hill.z * at.m[i][2];       // relief: all its wheels on the hill
        m_things->add((MindThing)((int)MindThing::Pram0 + kind), at);
    }
    if (b.dog && a.dog.on) {
        AnimalPose p;
        a.dog.pose(m_t, p);
        m_dogs.push_back(p);
        if (b.away < 40.0f) {
            const Vec3 hand = b.gesture == MindGesture::Lead && !f.hand[1] ? f.palm[0] : f.palm[1];
            mindLead(*m_things, hand, a.dog.collar(), 1.7f, b.pos.y, a.dog.pos.y);
        }
    }
    if (b.away > 60.0f) return;
    // Shopping, more of it from shop to shop: in whatever hand has nothing else to do.
    if (b.bags > 0 && b.gesture != MindGesture::Pram) {
        int left = std::min(b.bags, 4);
        for (int h : { 0, 1 }) {
            if (!f.hand[h] || (b.dog && h == 1) || left <= 0) continue;
            const bool both = h == 0 && left > 1 && (!f.hand[1] || left > 2);
            for (int k = 0; k < (both ? 2 : 1); ++k, --left) {
                const int kind = (int)(folk::mix(b.seed, 950u + (uint32_t)left) % 4u);
                const float swing = 0.10f * std::sin(m_t * 4.5f + (float)k + 6.0f * unit(b.seed, 951)) * saturate(b.speed);
                const Vec3 out_ = rotate(turn, Vec3((h ? 1.0f : -1.0f) * (0.015f + 0.05f * (float)k), 0.0f, -0.03f * (float)k));
                m_things->add((MindThing)((int)MindThing::Bag0 + kind), matFromQuatPos(turn * Quat::rotX(swing) * Quat::rotY(HALF_PI + 0.12f * (float)k), f.palm[h] + out_));
            }
        }
    }
    if (f.smokes >= 0) {
        const float s = f.smokes ? 1.0f : -1.0f;
        const Vec3 to = rotate(f.grip[f.smokes], normalize(Vec3(s * 0.45f, -0.55f, 0.75f)));
        const Vec3 at = f.palm[f.smokes] + rotate(f.grip[f.smokes], Vec3(0, -0.055f, 0.012f));
        const Vec3 x = normalizeSafe(cross(Vec3(0, 1, 0), to), Vec3(1, 0, 0));
        const Mat4 m = matFromQuatPos(quatFromBasis(x, cross(to, x), to), at);
        if (b.away < 24.0f) m_things->add(MindThing::Cigarette, m);
        if (f.ember > 0.5f || std::sin(m_t * 3.0f + (float)(b.seed & 7u)) > -0.3f) m_things->add(MindThing::Ember, m);
        if (f.puff >= 0.0f && b.away < 30.0f)
            for (int k = 0; k < 3; ++k) {
                // It goes out with some speed, slows down, rises and spreads until there is none.
                const float u = f.puff * 1.25f - 0.12f * (float)k;
                if (u <= 0.02f || u >= 1.0f) continue;
                const float big = (0.05f + 0.26f * u) * std::sin(PI * std::min(1.0f, u * 1.02f));
                const Vec3 p = f.mouth + rotate(turn, Vec3(0.05f * std::sin(5.0f * u + (float)k), 0.05f + 0.34f * u * u, 0.05f + 0.42f * (1.0f - std::exp(-2.6f * u))));
                const Quat q = Quat::rotY(m_t * 0.4f + (float)k) * Quat::rotZ(1.1f * (float)k);
                Mat4 s_ = matFromQuatPos(q, p);
                for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) s_.m[i][j] *= std::max(big * 0.55f, 0.004f);
                m_things->add(MindThing::Puff, s_);
            }
    }
}

} // namespace pm
