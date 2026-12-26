#include "StreetGame.h"
#include <algorithm>
#include <cmath>
#include "../render/MeshBuilder.h"
#include "../world/CityRender.h"
#include "../world/LandHeight.h"
#include "../world/NewYorkRender.h"
#include "../world/NyEventThings.h"
#include "../world/NyRelief.h"
#include "../world/Roads.h"

namespace pm {
namespace {
constexpr float kJetFull = 150.0f, kJetFades = 20.0f, kJetHigh = 9.5f;     // s, s, m
constexpr int   kPapersMost = 60;
float rnd(uint32_t& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s >> 8) * (1.0f / 16777216.0f); }
float part(double v) { return (float)(v - std::floor(v)); }
void addBox(SimpleMeshData& m, const Vec3& c, const Vec3& half, const Vec3& col) {
    SimpleMeshData b;
    MeshBuilder::buildBox(half, col, b);
    const uint32_t base = (uint32_t)m.verts.size();
    for (SimpleVertex v : b.verts) { v.pos += c; m.verts.push_back(v); }
    for (uint32_t i : b.idx) m.idx.push_back(base + i);
}
void append(SimpleMeshData& to, const SimpleMeshData& from) {
    const uint32_t base = (uint32_t)to.verts.size();
    to.verts.insert(to.verts.end(), from.verts.begin(), from.verts.end());
    for (uint32_t i : from.idx) to.idx.push_back(base + i);
}
} // namespace

void StreetGame::init(const NewYork& city, RoadNet& roads, const NyDetail& detail, NewYorkRender& near_, CityRender& lamps,
                      const SurfaceTexture* metal, StaticWorld::HeightFn ground, void* user) {
    release();
    m_roads = &roads; m_near = &near_; m_lamps = &lamps; m_metal = metal;
    std::vector<StreetThing> all;
    for (const NyBlock* b : city.allBlocks()) {
        for (const CityFixture& f : b->fixtures)
            if (f.kind == FixtureKind::Hydrant || f.kind == FixtureKind::Bin)
                all.push_back({ f.kind == FixtureKind::Hydrant ? StreetKind::Hydrant : StreetKind::Bin, NyRelief::lifted(f.base), std::atan2(f.out.x, f.out.z), 1.0f });
        for (const CityLamp& l : b->lamps)
            all.push_back({ l.pos.y < 5.0f ? StreetKind::Lantern : StreetKind::Lamp, Vec3(l.pos.x, Land::streetAt(l.pos.x, l.pos.z), l.pos.z), 0.0f, l.pos.y });
    }
    for (int i = 0; i < roads.headCount(); ++i) all.push_back({ StreetKind::Signal, roads.headFoot(i), roads.headYaw(i), 3.55f });
    for (StreetThing t : detail.things) { t.foot = NyRelief::lifted(t.foot); all.push_back(t); }       // the plan is flat, the ground is not
    m_hit.init(std::move(all), ground, user);
    m_hit.onChange = [this](int i, bool down) {
        const StreetThing& t = m_hit.thing(i);
        if (t.kind == StreetKind::Signal) m_roads->setHeadDown(t.foot, down);
        else {
            m_near->hide(t.foot, down);
            if (t.kind == StreetKind::Lamp || t.kind == StreetKind::Lantern) m_lamps->hide(t.foot, down);
        }
        if (t.kind == StreetKind::Hydrant) {
            m_jets.erase(std::remove_if(m_jets.begin(), m_jets.end(), [&](const Jet& j) { return sameFoot(j.foot, t.foot); }), m_jets.end());
            if (down) m_jets.push_back({ t.foot, 0.0f });
        }
        if (down && t.kind == StreetKind::Bin)
            for (int k = 0; k < 16 && (int)m_papers.size() < kPapersMost; ++k) {
                Paper p;
                const float a = TWO_PI * rnd(m_rng);
                p.pos = t.foot + Vec3(0.2f * std::cos(a), 0.7f + 0.3f * rnd(m_rng), 0.2f * std::sin(a));
                p.vel = Vec3(std::cos(a) * 1.6f, 1.5f + 2.5f * rnd(m_rng), std::sin(a) * 1.6f);
                p.spin = 4.0f + 8.0f * rnd(m_rng); p.turn = TWO_PI * rnd(m_rng);
                m_papers.push_back(p);
            }
        if (down && (t.kind == StreetKind::Signal || t.kind == StreetKind::Lamp || t.kind == StreetKind::Lantern))
            m_flash.push_back({ t.foot + Vec3(0, 0.25f, 0), 0.35f });
        if (onChange) onChange(i, down);
    };
    m_ready = true;
}

void StreetGame::release() {
    m_hit.shutdown();
    for (auto& l : m_looks) l->mesh.release();
    m_looks.clear();
    m_sheet.release(); m_stump.release();
    m_jets.clear(); m_papers.clear(); m_flash.clear();
    m_ready = false;
}

float StreetGame::power(const Jet& j) {
    return j.age < 0.25f ? j.age * 4.0f : j.age < kJetFull ? 1.0f : saturate(1.0f - (j.age - kJetFull) / kJetFades);
}

StreetPush StreetGame::update(float dt, const StreetCar* car, const Vec3& eye, const Vec3& look, const Vec3& wind) {
    StreetPush out;
    if (!m_ready) return out;
    m_time += dt;
    out = m_hit.update(dt, car, eye, look);
    if (car && out.energy > 0.0f) {                      // on the bodywork, not at the foot of the post
        const Vec3 l = rotate(conjugate(car->rot), out.at - car->center);
        out.at = car->center + rotate(car->rot, Vec3(clampf(l.x, -car->half.x, car->half.x), clampf(l.y, -0.3f * car->half.y, 0.2f * car->half.y), clampf(l.z, -car->half.z, car->half.z)));
    }
    if (car && out.any)                                  // what was in the bin goes with whoever hit it
        for (Paper& p : m_papers) if (p.age <= 0.0f) p.vel += car->vel * (0.25f + 0.35f * rnd(m_rng));
    for (Jet& j : m_jets) j.age += dt;
    for (Flash& f : m_flash) f.left -= dt;
    m_flash.erase(std::remove_if(m_flash.begin(), m_flash.end(), [](const Flash& f) { return f.left <= 0.0f; }), m_flash.end());
    for (Paper& p : m_papers) {
        p.age += dt;
        if (p.lies) continue;
        const Vec3 rel = p.vel - wind * 0.5f;
        p.vel += (Vec3(0, -9.81f, 0) - rel * std::min(1.6f + 1.2f * length(rel), 0.8f / dt)) * dt;
        p.vel += Vec3(std::sin(p.turn * 0.7f), 0, std::cos(p.turn * 0.9f)) * (2.0f * dt);
        p.pos += p.vel * dt;
        p.turn += p.spin * dt;
        const float floor = m_hit.groundAt(p.pos.x, p.pos.z) + 0.02f;
        if (p.pos.y < floor) { p.pos.y = floor; p.lies = true; }
    }
    m_papers.erase(std::remove_if(m_papers.begin(), m_papers.end(), [&](const Paper& p) { return p.age > 90.0f || lengthXZ(p.pos - eye) > 120.0f; }), m_papers.end());
    return out;
}

bool StreetGame::dark(const Vec3& lamp) const {
    for (int i : m_hit.fallen()) {
        const StreetThing& t = m_hit.thing(i);
        if ((t.kind == StreetKind::Lamp || t.kind == StreetKind::Lantern) && sameFoot(t.foot, lamp)) return true;
    }
    return false;
}

void StreetGame::dress(EventScene& s) const {
    const double t = m_time;
    for (const Jet& j : m_jets) {
        const float f = power(j), h = kJetHigh * f;
        if (f < 0.02f) continue;
        // The column: thick and white at the pipe, wavering and coming apart at the top.
        Vec3 last = j.foot + Vec3(0, 0.05f, 0);
        for (int i = 1; i <= 6; ++i) {
            const float u = (float)i / 6.0f, w = 0.35f * u * u;
            const Vec3 p = j.foot + Vec3(w * (float)std::sin(t * 7.0 + 2.1 * i), h * u, w * (float)std::cos(t * 5.7 + 1.7 * i));
            s.things.push_back({ EventThing::Jet, eventSpan(last, p, (0.17f + 0.26f * u) * (0.5f + 0.5f * f)) });
            last = p;
        }
        for (int i = 0; i < 120; ++i) {                   // and down again all round
            const float n = (float)std::floor(t * 0.62 + i * 0.6180), u = part(t * 0.62 + i * 0.6180);
            const float a = TWO_PI * part((n * 7.0 + i) * 0.7548), r = (0.4f + 2.8f * part((n * 5.0 + i) * 0.5698)) * u;
            const Vec3 d(std::sin(a), 0, std::cos(a));
            s.puffs.push_back({ j.foot + d * r + Vec3(0, h * (1.02f - u * u) * (0.75f + 0.27f * part(i * 0.731)), 0), d * 1.5f + Vec3(0, -9.0f * u, 0),
                                0.30f + 0.75f * u, 0.095f * f * (1.0f - 0.45f * u), true, part(i * 0.17) });
        }
        for (int i = 0; i < 14; ++i) {
            const float u = part(t * 2.6 + i * 0.618), n = (float)std::floor(t * 2.6 + i * 0.618), a = TWO_PI * part((n * 3.0 + i) * 0.7548), r = 0.8f + 2.0f * part((n * 11.0 + i) * 0.5698);
            s.things.push_back({ EventThing::SplashRing, matScale(Vec3(0.10f + 0.16f * u)) * matTranslate(j.foot + Vec3(std::sin(a) * r, 0.02f, std::cos(a) * r)) });
        }
        EventNoise n;
        n.kind = CityVoiceKind::Steam; n.pos = j.foot + Vec3(0, 1, 0); n.gain = f;
        n.id = 0x08000000u ^ (uint32_t)(int)(j.foot.x * 10) * 7919u ^ (uint32_t)(int)(j.foot.z * 10);
        s.noise.push_back(n);
    }
    for (const Flash& f : m_flash) {
        if (part(f.left * 17.0) < 0.4f) continue;
        EventLight l;
        l.pos = f.pos; l.color = Vec3(0.65f, 0.8f, 1.0f); l.power = 260.0f * f.left; l.range = 9.0f;
        s.lights.push_back(l);
    }
}

// The thing in its own axes, its post first and then its head.
const StreetGame::Look& StreetGame::look(Renderer& gfx, const StreetThing& t) {
    for (const auto& l : m_looks) if (l->kind == t.kind && std::fabs(l->high - t.high) < 0.005f) return *l;
    CityBatches b;
    SimpleMeshData all;
    if (t.kind == StreetKind::Hydrant || t.kind == StreetKind::Bin)
        CityRender::bakeFixture(b, { t.kind == StreetKind::Hydrant ? FixtureKind::Hydrant : FixtureKind::Bin, Vec3(), Vec3(0, 0, 1), 0 });
    else if (t.kind == StreetKind::Lamp || t.kind == StreetKind::Lantern) {
        CityLamp l;
        l.pos = Vec3(0, t.high, 0);
        CityRender::bakeLantern(b, l);
        addBox(all, l.pos, Vec3(0.16f, 0.10f, 0.16f), Vec3(0.16f, 0.16f, 0.15f));        // its glass, out
    }
    append(all, b.iron);
    append(all, b.hardware);
    auto made = std::make_unique<Look>();
    made->kind = t.kind;
    made->high = t.high;
    std::vector<uint32_t> order;
    const float split = streetSplit(t);
    for (int part_ : { 0, 1 }) {
        for (size_t i = 0; i + 2 < all.idx.size(); i += 3) {
            const float low = std::min({ all.verts[all.idx[i]].pos.y, all.verts[all.idx[i + 1]].pos.y, all.verts[all.idx[i + 2]].pos.y });
            if ((split > 0.0f && low > split - 0.005f) == (part_ == 1)) order.insert(order.end(), all.idx.begin() + (std::ptrdiff_t)i, all.idx.begin() + (std::ptrdiff_t)i + 3);
        }
        if (!part_) made->split = (uint32_t)order.size();
    }
    made->mesh = gfx.createSimpleMesh(all.verts, order);
    m_looks.push_back(std::move(made));
    return *m_looks.back();
}

void StreetGame::draw(Renderer& gfx, bool depthOnly, const Vec3& eye) {
    if (!m_ready || (m_hit.pieces().empty() && m_papers.empty())) return;
    if (!m_stump.vb) {
        SimpleMeshData m;
        addBox(m, Vec3(0, 0.02f, 0), Vec3(0.12f, 0.02f, 0.12f), Vec3(0.05f, 0.055f, 0.06f));
        for (int i = 0; i < 4; ++i) addBox(m, Vec3(i & 1 ? 0.09f : -0.09f, 0.05f, i & 2 ? 0.09f : -0.09f), Vec3(0.012f, 0.03f, 0.012f), Vec3(0.4f, 0.4f, 0.4f));
        m_stump = gfx.createSimpleMesh(m.verts, m.idx);
        SimpleMeshData s;
        addBox(s, Vec3(), Vec3(0.105f, 0.002f, 0.148f), Vec3(0.62f, 0.61f, 0.57f));
        m_sheet = gfx.createSimpleMesh(s.verts, s.idx);
    }
    auto metal = [&] {
        if (depthOnly) return;
        gfx.setMaterial(Materials::gunmetal());
        gfx.setSurface(m_metal);
    };
    for (const StreetPiece& p : m_hit.pieces()) {
        if (lengthXZ(p.pos - eye) > 200.0f) continue;
        const StreetThing& t = m_hit.thing(p.thing);
        if (t.kind == StreetKind::Signal) { m_roads->drawLooseSignal(gfx, p.piece, p.at, depthOnly); continue; }
        if (t.kind != StreetKind::Hydrant && t.kind != StreetKind::Bin && p.piece == 0) {
            // Out of the very mesh it was baked into: its own cloth, boards and colour.
            const Mat4 back = matTranslate(t.foot * -1.0f) * matFromQuatPos(Quat::rotY(-t.yaw), Vec3());
            m_near->drawOwned(gfx, t.foot, back * p.at, depthOnly);
        }
        if (t.kind == StreetKind::Cone || t.kind == StreetKind::Barrier) continue;
        const Look& l = look(gfx, t);
        const uint32_t from = p.piece ? l.split : 0, count = p.piece ? l.mesh.indexCount - l.split : l.split;
        if (!count) continue;
        metal();
        gfx.drawStatic(l.mesh.part(from, count), p.at, Vec3(1), depthOnly);
    }
    for (int i : m_hit.fallen()) {
        const StreetThing& t = m_hit.thing(i);
        if (t.kind == StreetKind::Bin || t.kind == StreetKind::Cone || t.kind == StreetKind::Barrier || lengthXZ(t.foot - eye) > 60.0f) continue;
        metal();
        gfx.drawStatic(m_stump, matFromQuatPos(Quat::rotY(t.yaw), t.foot), Vec3(1), depthOnly);
    }
    if (!depthOnly) { gfx.setMaterial(Materials::polymer()); gfx.setSurface(nullptr); }
    for (const Paper& p : m_papers) {
        const Quat q = p.lies ? Quat::rotY(p.turn) : Quat::rotY(p.turn * 0.6f) * Quat::rotX(p.turn);
        gfx.drawStatic(m_sheet, matFromQuatPos(q, p.pos), Vec3(1), depthOnly);
    }
    if (!depthOnly) gfx.setSurface(nullptr);
}

bool StreetGame::stage(StreetKind k, const Vec3& from, const NewYork& city, const std::vector<Vec3>& cars, int pick, Vec3& foot, Vec3& way, Vec3& side) const {
    std::vector<std::pair<float, int>> near_;
    for (int i = 0; i < m_hit.count(); ++i) if (m_hit.thing(i).kind == k) near_.push_back({ lengthXZ(m_hit.thing(i).foot - from), i });
    std::sort(near_.begin(), near_.end());
    std::vector<NewYork::Solid> s;
    struct Place { float score; Vec3 foot, way, side; };
    std::vector<Place> found;
    for (size_t n = 0; n < near_.size() && n < 150; ++n) {
        const Vec3 at = m_hit.thing(near_[n].second).foot;
        city.solidsNear(Land::plan(at), 45.0f, s);
        for (const Vec3& c : cars) if (lengthXZ(c - at) < 45.0f) s.push_back({ Land::plan(c) + Vec3(0, 0.7f, 0), Vec3(1.7f, 0.7f, 1.7f) });
        for (const Vec3& d : { Vec3(0, 0, 1), Vec3(0, 0, -1), Vec3(1, 0, 0), Vec3(-1, 0, 0) }) {
            // How far it is clear behind and ahead, a car wide.
            float behind = 24.0f, ahead = 30.0f;                 // m
            const Vec3 r(d.z, 0, -d.x);
            for (const NewYork::Solid& b : s) {
                if (b.deck || b.center.y - b.half.y > 1.6f || b.center.y + b.half.y < 0.2f || b.thing) continue;
                const Vec3 c = b.center - at;
                if (std::fabs(dot(c, r)) > 1.3f + std::fabs(b.half.x * r.x) + std::fabs(b.half.z * r.z)) continue;
                const float z = dot(c, d), h = std::fabs(b.half.x * d.x) + std::fabs(b.half.z * d.z);
                if (z + h < 0) behind = std::min(behind, -z - h); else ahead = std::min(ahead, std::max(z - h, 0.0f));
            }
            if (behind < 12.5f || ahead < 8.0f) continue;
            Place here{ -1.0f, at, d, r };
            for (const float k : { 1.0f, -1.0f }) {              // nothing between the eye and the blow
                const Vec3 eye = at + r * (8.5f * k) + d * 5.0f;
                float open = 1.0f;
                for (const NewYork::Solid& b : s) {
                    if (b.center.y + b.half.y < 0.9f || b.center.y - b.half.y > 3.0f || b.thing) continue;
                    for (int q = 0; q <= 8; ++q) {
                        const Vec3 p = lerp(eye, at + d * 2.0f, (float)q / 9.0f) - b.center;
                        if (std::fabs(p.x) < b.half.x + 0.5f && std::fabs(p.z) < b.half.z + 0.5f) { open = q < 2 ? -1.0f : std::min(open, 0.0f); break; }
                    }
                    if (open < 0.0f) break;
                }
                if (open < 0.0f) continue;
                const float score = 1.0f + open * 12.0f + ahead * 0.5f + 40.0f - 0.04f * near_[n].first;
                if (score > here.score) { here.score = score; here.side = r * k; }
            }
            if (here.score > 0.0f) found.push_back(here);
        }
    }
    std::sort(found.begin(), found.end(), [](const Place& a, const Place& b) { return a.score > b.score; });
    if (pick < 0 || pick >= (int)found.size()) return false;
    foot = found[(size_t)pick].foot; way = found[(size_t)pick].way; side = found[(size_t)pick].side;
    return true;
}

} // namespace pm
