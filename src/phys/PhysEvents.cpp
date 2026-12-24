// =============================================================================
//  PhysEvents.cpp - from contacts to the few things worth hearing.
// =============================================================================
#include "PhysEvents.h"
#include <algorithm>
#include <cmath>

namespace pm {

static const size_t kMost = 64;             // events between two clear()s; the loudest stay
static const float  kForget = 0.06f;        // s, the ear's: 8 dB every tenth of a second or so
static const int    kRubSteps = 4;          // scraping is looked at 60 times a second
static const float  kRollLoss = 0.01f;      // of the weight, what rolling takes: steel on concrete

float physLoud(float joules) { return saturate((std::log10(std::max(joules, 1e-9f)) + 3.0f) / 6.0f); }

void PhysEvents::init(PropWorld& props, Buoyancy* water) {
    shutdown();
    m_props = &props;
    m_water = water;
    m_events.reserve(kMost);
    m_rubs.reserve(256);
    m_busy.reserve(512);
    props.phys().keepContacts = true;
    props.phys().addHook(this);
}

void PhysEvents::shutdown() {
    if (!m_props) return;
    m_props->phys().keepContacts = false;
    m_props->phys().removeHook(this);
    m_props = nullptr;
    m_events.clear();
    m_rubs.clear();
    m_sides.clear();
    m_busy.clear();
}

PhysEvents::Side& PhysEvents::side(PropHandle h) {
    Side& s = m_sides[(size_t)h.index];
    if (s.gen != h.gen && !s.listed) { s = Side(); s.gen = h.gen; }
    return s;
}

// The quietest makes room when there are too many: a pile coming down is
// heard by its big thuds.
void PhysEvents::push(const PhysEvent& e) {
    if (m_events.size() < kMost) { m_events.push_back(e); return; }
    size_t low = m_events.size();
    for (size_t i = 0; i < m_events.size(); ++i) {
        const PhysEventKind k = m_events[i].kind;
        if (k != PhysEventKind::Impact && k != PhysEventKind::Splash) continue;
        if (low == m_events.size() || m_events[i].energy < m_events[low].energy) low = i;
    }
    if (low < m_events.size() && ((e.kind != PhysEventKind::Impact && e.kind != PhysEventKind::Splash) || e.energy > m_events[low].energy))
        m_events[low] = e;
}

PhysMat PhysEvents::groundAt(const Vec3& p) const {
    SurfaceHit h;
    return m_props->phys().statics().sphereVsGround(p, 0.05f, 0.1f, h) ? (PhysMat)h.material : PhysMat::Default;
}

PhysMat PhysEvents::otherOf(const RigidContact& c, const Vec3& p) const {
    if (c.b >= 0) return (PhysMat)m_props->phys().rigids().body(c.b).material;
    return c.shape >= 0 ? (PhysMat)m_props->phys().statics().shape(c.shape).material : groundAt(p);
}

// All the points between the same two at once: a crate that lands flat makes
// one thud, not four.
void PhysEvents::impact(const RigidContact* c, int n) {
    const RigidSet& rs = m_props->phys().rigids();
    const RigidBody& a = rs.body(c->a);
    const RigidBody* b = c->b >= 0 ? &rs.body(c->b) : nullptr;
    float w = 0.0f, v = 0.0f, most = 0.0f;
    Vec3 p, nn;
    int main = 0;
    for (int i = 0; i < n; ++i)
        if (c[i].vn0 < 0.0f && c[i].maxLambdaN > most) { most = c[i].maxLambdaN; main = i; }
    // Each point that took a fair part counts the same: the solver goes round
    // four corners one after another, and the first gets the most.
    for (int i = 0; i < n; ++i) {
        if (c[i].vn0 >= 0.0f || c[i].maxLambdaN <= 0.1f * most) continue;
        w += 1.0f;
        v -= c[i].vn0;
        p += a.x + rotate(a.q, c[i].la);
        nn += c[i].n;
    }
    if (w <= 0.0f) return;
    p = p / w;
    nn = normalizeSafe(nn, Vec3(0, 1, 0));
    // The speed is the step's first; it met somewhere in the middle of it,
    // and fell until then.
    v = v / w - 0.5f * m_props->phys().stepDt * dot(m_props->phys().gravity, nn);
    if (v < leastSpeed) return;
    const float k = rigidInvMassAt(a, p - a.x, nn) + (b ? rigidInvMassAt(*b, p - b->x, nn) : 0.0f);
    const float E = k > 0.0f ? 0.5f * v * v / k : 0.0f;
    if (E < leastEnergy) return;

    PropHandle ha = m_props->ofBody(c->a), hb = b ? m_props->ofBody(c->b) : PropHandle();
    if (!m_props->alive(ha)) std::swap(ha, hb);
    if (!m_props->alive(ha)) return;
    // Drowned by what either of them did just now?
    const double now = m_props->phys().timeNow();
    Side* s[2] = { &side(ha), m_props->alive(hb) ? &side(hb) : nullptr };
    for (Side* o : s) {
        if (!o || o->when < 0.0) continue;
        const float ago = (float)(now - o->when), left = o->loud * std::exp(-ago / kForget);
        if (E < left || (ago < 0.03f && E < 3.0f * o->loud)) return;
    }
    for (Side* o : s) if (o) { o->loud = E; o->when = now; }
    PhysEvent e;
    e.prop = ha;
    e.other = hb;
    e.mat = m_props->material(ha);
    e.otherMat = m_props->ofBody(c->a) == ha ? otherOf(c[main], p) : (PhysMat)a.material;
    e.at = p;
    e.normal = m_props->ofBody(c->a) == ha ? nn : -nn;
    e.energy = E;
    e.speed = v;
    push(e);
}

void PhysEvents::rub(const RigidContact* c, int n, float dt) {
    const RigidSet& rs = m_props->phys().rigids();
    const RigidBody& a = rs.body(c->a);
    const RigidBody* b = c->b >= 0 ? &rs.body(c->b) : nullptr;
    const float per = (float)m_props->phys().rigidSubsteps / dt;        // impulse a sub step to newtons
    // Round, and its middle goes along while the point it stands on does not.
    const RigidBody* round = a.shape != RigidShapeKind::Box ? &a : b && b->shape != RigidShapeKind::Box ? b : nullptr;
    float slip[2] = {}, power[2] = {};
    Vec3 at[2];
    int main[2] = { 0, 0 };
    float best[2] = {};
    for (int i = 0; i < n; ++i) {
        if (c[i].maxLambdaN <= 0.0f) continue;
        const Vec3 p = a.x + rotate(a.q, c[i].la);
        Vec3 v = a.pointVel(p) - (b ? b->pointVel(p) : Vec3());
        v -= c[i].n * dot(v, c[i].n);
        const float s = length(v);
        float P = std::sqrt(c[i].jt1 * c[i].jt1 + c[i].jt2 * c[i].jt2) * per * s;
        int k = 0;
        float use = s;
        if (round) {
            const RigidBody* o = round == &a ? b : &a;
            Vec3 m = round->v - (o ? o->pointVel(p) : Vec3());
            m -= c[i].n * dot(m, c[i].n);
            const float go = length(m);
            // A share of its weight: what the ground gives a rolling thing
            // comes in taps, some steps all of it and some none.
            if (s < 0.3f * go) {
                k = 1;
                use = go;
                P = std::max(round->mass() * length(m_props->phys().gravity) * std::fabs(c[i].n.y) * go * kRollLoss - power[1], 0.0f);
            }
        }
        power[k] += P;
        slip[k] = std::max(slip[k], use);
        if (P >= best[k]) { best[k] = P; at[k] = p; main[k] = i; }
    }
    if (power[0] + power[1] <= 1e-4f) return;
    // The one that moves is the one that is heard.
    PropHandle h = m_props->ofBody(c->a);
    const PropHandle hb = b ? m_props->ofBody(c->b) : PropHandle();
    bool first = true;
    if (!m_props->alive(h) || (m_props->alive(hb) && lengthSq(b->v) > lengthSq(a.v))) { h = hb; first = false; }
    if (!m_props->alive(h)) return;
    Side& s = side(h);
    if (s.gen != h.gen) return;             // the last one in this slot still has a stop to send
    if (!s.listed) { s.listed = true; m_busy.push_back(h.index); }
    for (int k = 0; k < 2; ++k) {
        if (power[k] <= 0.0f) continue;
        Channel& ch = s.ch[k];
        if (power[k] >= ch.raw) { ch.at = at[k]; ch.other = first ? otherOf(c[main[k]], at[k]) : (PhysMat)a.material; }
        ch.raw += power[k];
        ch.rawV = std::max(ch.rawV, slip[k]);
    }
}

// Smoothed over a frame or two, with a start and a stop that do not chatter:
// on at one strength once it has lasted, off at a third of it.
void PhysEvents::settle(float dt) {
    const float ease = 1.0f - std::exp(-dt / 0.03f);
    m_rubs.clear();
    size_t keep = 0;
    for (size_t q = 0; q < m_busy.size(); ++q) {
        const int i = m_busy[q];
        Side& s = m_sides[(size_t)i];
        const PropHandle h = m_props->at(i);
        const bool gone = h.index < 0 || h.gen != s.gen;
        bool busy = false;
        for (int k = 0; k < 2; ++k) {
            Channel& ch = s.ch[k];
            ch.power += (ch.raw - ch.power) * ease;
            ch.speed += (ch.rawV - ch.speed) * ease;
            ch.raw = ch.rawV = 0.0f;
            const bool over = !gone && (ch.on ? ch.power > 0.007f && ch.speed > 0.03f : ch.power > 0.02f && ch.speed > 0.08f);
            ch.held = over != ch.on ? ch.held + dt : 0.0f;
            if (gone ? ch.on : ch.held > 0.06f) {
                ch.on = !ch.on;
                ch.held = 0.0f;
                PhysEvent e;
                e.kind = k ? (ch.on ? PhysEventKind::RollStart : PhysEventKind::RollStop) : (ch.on ? PhysEventKind::ScrapeStart : PhysEventKind::ScrapeStop);
                e.prop = { i, s.gen };
                if (!gone) e.mat = m_props->material(h);
                e.otherMat = ch.other;
                e.at = ch.at;
                e.speed = ch.speed;
                push(e);
            }
            if (ch.on) m_rubs.push_back({ h, k == 1, m_props->material(h), ch.other, ch.at, ch.speed, ch.power });
            busy = busy || ch.on || ch.power > 1e-4f;
        }
        if (busy && !gone) { m_busy[keep++] = i; continue; }
        s.listed = false;
        s.ch[0] = s.ch[1] = Channel();
    }
    m_busy.resize(keep);
}

void PhysEvents::afterStep(float dt) {
    if ((int)m_sides.size() < m_props->slots()) m_sides.resize((size_t)m_props->slots());
    const bool rubs = ++m_step % kRubSteps == 0;
    const std::vector<RigidContact>& all = m_props->phys().contacts();
    for (size_t i = 0; i < all.size();) {
        size_t j = i + 1;
        bool hard = all[i].vn0 < -leastSpeed;
        while (j < all.size() && all[j].a == all[i].a && all[j].b == all[i].b) hard = all[j++].vn0 < -leastSpeed || hard;
        if (hard) impact(&all[i], (int)(j - i));
        if (rubs) rub(&all[i], (int)(j - i), dt);
        i = j;
    }
    if (rubs) settle(dt * (float)kRubSteps);
    if (!m_water) return;
    for (const WaterHit& w : m_water->hits()) {
        PhysEvent e;
        e.kind = PhysEventKind::Splash;
        e.prop = w.prop;
        if (m_props->alive(w.prop)) e.mat = m_props->material(w.prop);
        e.at = w.at;
        e.energy = w.energy;
        e.speed = w.speed;
        push(e);
    }
    m_water->clearHits();
}

} // namespace pm
