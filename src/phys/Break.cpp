// =============================================================================
//  Break.cpp - see the header.
//
//  Everything about one thing is worked out in the prop's own axes: a blow is
//  carried into them and its answer back out, so a fence a kilometre from the
//  origin breaks exactly as one at the origin does.
// =============================================================================
#include "Break.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#if __has_include("Hull.h")
#include "Hull.h"
#define PM_BREAK_COMPOUND 1
#else
#define PM_BREAK_COMPOUND 0
#endif

namespace pm {
namespace {

const float kCell = 4.0f;                   // m, the map of planted things
const int   kWindow = 32, kWindowAll = 64;  // pieces taken into one net: for a blow, for a steady load
const int   kWindowAt = 10;                 // and for a blow at what stands: the far ones have no time to help
const int   kSides = 16, kFront = 12;       // who has a hand in one blow, and how many of them at first hand
const int   kTouches = 160;
const int   kWorks = 20;                    // blows worked out in one step before the rest just gives
const int   kPatience = 12;                 // steps a thing waits to be weighed while blows fall
const float kSlow = 0.25f;                  // m/s: anything slower is a load and not a blow
const float kFast = 10.0f;                  // m/s: slower than this is a push, and goes through all of it
const float kHeavy = 1.0f / 200.0f;         // 1/kg: lighter than 200 kg is stopped by a fence, and does not tear through
const float kSlip = 8.0e-3f;                // m a nail gives before it holds the most it can
const int   kTag = 0x42524B;                // our joints, in Joint::user

// N/m of a body-sized lump of it pressed locally: what decides how high the
// force climbs before the blow is spent.
float crush(PhysMat m) {
    switch (m) {
    case PhysMat::Flesh: case PhysMat::Foam: case PhysMat::Cloth: return 2.0e4f;
    case PhysMat::Cardboard: case PhysMat::Paper: case PhysMat::Foliage: return 3.0e4f;
    case PhysMat::Snow: return 5.0e4f;
    case PhysMat::Rubber: return 1.0e5f;
    case PhysMat::Plastic: case PhysMat::Sand: return 3.0e5f;
    case PhysMat::Dirt: case PhysMat::Grass: return 6.0e5f;
    case PhysMat::SheetSteel: case PhysMat::Default: return 1.0e6f;       // a car's front: 300 kN at 30 km/h
    case PhysMat::Wood: case PhysMat::Plank: case PhysMat::Chipboard: return 2.0e6f;
    default: return 2.0e7f;
    }
}

// Pa, for how far a board or a pane bends before it goes.
float young(BreakStyle s) {
    return s == BreakStyle::Splinter ? 1.0e10f : s == BreakStyle::Crumble ? 2.0e10f : 7.0e10f;
}

Vec3 mulSym(const Vec3& d, const Vec3& p, const Vec3& v) {      // xx yy zz, xy xz yz
    return Vec3(d.x * v.x + p.x * v.y + p.y * v.z, p.x * v.x + d.y * v.y + p.z * v.z, p.y * v.x + p.z * v.y + d.z * v.z);
}
Vec3 mulRows(const Vec3 m[3], const Vec3& v) { return Vec3(dot(m[0], v), dot(m[1], v), dot(m[2], v)); }

// The inverse of a tensor given by its principal moments and axes, as rows.
void inverseRows(const Vec3& inv, const Quat& q, Vec3 r[3]) {
    const Vec3 c[3] = { rotate(q, Vec3(1, 0, 0)), rotate(q, Vec3(0, 1, 0)), rotate(q, Vec3(0, 0, 1)) };
    const float d[3] = { inv.x, inv.y, inv.z };
    r[0] = r[1] = r[2] = Vec3();
    for (int k = 0; k < 3; ++k) {
        r[0] += c[k] * (d[k] * c[k].x);
        r[1] += c[k] * (d[k] * c[k].y);
        r[2] += c[k] * (d[k] * c[k].z);
    }
}

float at3(const Vec3& v, int i) { return i == 0 ? v.x : i == 1 ? v.y : v.z; }
Vec3  unit3(int i) { return Vec3(i == 0 ? 1.0f : 0.0f, i == 1 ? 1.0f : 0.0f, i == 2 ? 1.0f : 0.0f); }
Vec3  absRot(const Quat& q, const Vec3& h) {
    const Vec3 x = rotate(q, Vec3(h.x, 0, 0)), y = rotate(q, Vec3(0, h.y, 0)), z = rotate(q, Vec3(0, 0, h.z));
    return Vec3(std::fabs(x.x) + std::fabs(y.x) + std::fabs(z.x), std::fabs(x.y) + std::fabs(y.y) + std::fabs(z.y),
                std::fabs(x.z) + std::fabs(y.z) + std::fabs(z.z));
}
bool apart(const Vec3& alo, const Vec3& ahi, const Vec3& blo, const Vec3& bhi) {
    return alo.x > bhi.x || ahi.x < blo.x || alo.y > bhi.y || ahi.y < blo.y || alo.z > bhi.z || ahi.z < blo.z;
}
int64_t cellKey(int x, int z) { return ((int64_t)x << 32) ^ (int64_t)(uint32_t)z; }
int     cellOf(float v) { return (int)std::floor(v / kCell); }

uint32_t mix(uint32_t h) { h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; return h ^ (h >> 16); }

} // namespace

// =========================================================== the description
void BreakWorld::finishBond(Bond& b, const PropBond& p, const Built& w) {
    const PhysMaterial& ma = physMaterial(w.pieces[(size_t)p.a].mat);
    const PhysMaterial& mb = p.b < 0 ? ma : physMaterial(w.pieces[(size_t)p.b].mat);
    const float wide = std::sqrt(std::max(p.area, 1.0e-8f));
    b.a = p.a; b.b = p.b; b.at = p.at; b.n = p.normal; b.area = p.area; b.hangs = p.hangs;
    b.T = p.tension > 0.0f ? p.tension : std::max(std::min(ma.strength, mb.strength) * p.area, 1.0f);
    b.S = p.shear > 0.0f ? p.shear : 0.7f * b.T;
    b.M = p.moment > 0.0f ? p.moment : b.T * wide / 6.0f;
    b.E = p.energy > 0.0f ? p.energy : std::max(std::min(ma.breakEnergy, mb.breakEnergy) * p.area, 0.01f);
    b.W = 0.4f * b.S * wide;
    // Before it starts to come out a fixing gives like a spring, for about a
    // tenth of the way it takes to come out altogether: a post in earth 3
    // degrees, mortar a tenth of a millimetre. Nails slip much further, 3 to
    // 5 mm at the most they hold, and that is what lets a crate take a fall:
    // the corner gives, and forty nails have a share of it before one is out.
    const float part = b.hangs ? 0.4f : 0.1f, most = b.hangs ? kSlip : 5.0e-3f;
    const float gn = clampf(part * b.E / b.T, 1.0e-4f, most), gt = clampf(part * b.E / b.S, 1.0e-4f, most);
    const float ga = clampf(part * b.E / b.M, 2.0e-4f / wide, b.hangs ? 0.2f : 0.06f);
    b.kn = b.T / gn; b.kt = b.S / gt; b.kb = b.M / ga; b.kw = b.W / ga;
}

// To the last number: an edited def under an old name is another thing.
static bool sameShapes(const std::vector<PropShape>& a, const std::vector<PropShape>& b) {
    auto eq = [](const Vec3& u, const Vec3& v) { return u.x == v.x && u.y == v.y && u.z == v.z; };
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        const PropShape &s = a[i], &t = b[i];
        if (s.kind != t.kind || !eq(s.c, t.c) || !eq(s.half, t.half) || s.radius != t.radius || s.points.size() != t.points.size() ||
            s.q.x != t.q.x || s.q.y != t.q.y || s.q.z != t.q.z || s.q.w != t.q.w) return false;
        for (size_t k = 0; k < s.points.size(); ++k) if (!eq(s.points[k], t.points[k])) return false;
    }
    return true;
}
static bool sameDef(const PropDef& a, const PropDef& b) {
    if (a.name != b.name || a.pieces.size() != b.pieces.size() || a.bonds.size() != b.bonds.size() || a.hollow != b.hollow || a.leak != b.leak || !sameShapes(a.shell, b.shell)) return false;
    for (size_t i = 0; i < a.pieces.size(); ++i) {
        const PropPiece &p = a.pieces[i], &q = b.pieces[i];
        if (p.material != q.material || p.mass != q.mass || p.laminated != q.laminated || p.name != q.name || !sameShapes(p.shapes, q.shapes)) return false;
    }
    for (size_t i = 0; i < a.bonds.size(); ++i) {
        const PropBond &p = a.bonds[i], &q = b.bonds[i];
        if (p.a != q.a || p.b != q.b || p.area != q.area || p.tension != q.tension || p.shear != q.shear || p.moment != q.moment || p.energy != q.energy ||
            p.hangs != q.hangs || lengthSq(p.at - q.at) > 0.0f || lengthSq(p.normal - q.normal) > 0.0f) return false;
    }
    return true;
}
static bool fine(const Vec3& v, float most = 1.0e6f) { return std::fabs(v.x) <= most && std::fabs(v.y) <= most && std::fabs(v.z) <= most; }
static bool fine(const Quat& q) { const float s = q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w; return s > 1.0e-6f && s < 1.0e6f; }
// What the solver could choke on: a number that is none, a piece without weight.
static bool usable(const PropDef& d) {
    if (d.pieces.empty()) return false;
    for (const PropPiece& p : d.pieces) {
        for (const PropShape& s : p.shapes) {
            if (!fine(s.c, 1.0e4f) || !fine(s.half, 1.0e3f) || !fine(s.q) || !(std::fabs(s.radius) <= 1.0e3f)) return false;
            if (s.kind == PropShapeKind::Box && !(std::min(s.half.x, std::min(s.half.y, s.half.z)) > 1.0e-4f)) return false;
            if ((s.kind == PropShapeKind::Sphere || s.kind == PropShapeKind::Capsule) && !(s.radius > 1.0e-4f && s.half.y >= 0.0f)) return false;
            for (const Vec3& v : s.points) if (!fine(v, 1.0e4f)) return false;
        }
        const float m = p.shapes.empty() ? 0.0f : pieceMass(p).mass;
        if (!(m > 1.0e-6f && m < 1.0e9f)) return false;
    }
    const int n = (int)d.pieces.size();
    for (const PropBond& b : d.bonds)
        if (b.a < 0 || b.a >= n || b.b < -1 || b.b >= n || b.a == b.b || !fine(b.at, 1.0e4f) || !fine(b.normal) || !(b.area > 0.0f && b.area < 1.0e4f) ||
            !(b.tension >= 0.0f && b.shear >= 0.0f && b.moment >= 0.0f && b.energy >= 0.0f) || !(b.tension + b.shear + b.moment + b.energy < 1.0e12f)) return false;
    return true;
}

float BreakWorld::moverMass(int body) const {
    const float m = massOf ? massOf(body) : 80.0f;
    return m > 0.01f && m < 1.0e7f ? m : 80.0f;
}

int BreakWorld::kindOf(const PropDef& def) {
    for (size_t i = 0; i < m_kinds.size(); ++i) if (sameDef(m_kinds[i]->def, def)) return (int)i;
    m_kinds.push_back(std::make_unique<Kind>());
    Kind& k = *m_kinds.back();
    k.def = def;
    k.lo = Vec3(1e30f);
    k.hi = Vec3(-1e30f);
    k.least = 1e30f;
    for (size_t i = 0; i < def.pieces.size(); ++i) {
        const PropPiece& s = def.pieces[i];
        Piece p;
        p.def = (int)i;
        p.mat = s.material;
        p.laminated = s.laminated;
        p.m = pieceMass(s);
        p.one = s.shapes.size() == 1 && (s.shapes[0].kind == PropShapeKind::Box || s.shapes[0].kind == PropShapeKind::Hull);
        p.lo = Vec3(1e30f);
        p.hi = Vec3(-1e30f);
        float big = -1.0f;
        for (const PropShape& h : s.shapes) {
            Vec3 c, half;
            Quat q;
            propShapeBox(h, c, q, half);
            const Vec3 e = absRot(q, half);
            p.lo = minV(p.lo, c - e);
            p.hi = maxV(p.hi, c + e);
            const float v = half.x * half.y * half.z;
            if (v > big) { big = v; p.c = c; p.q = q; p.half = half; }
        }
        k.lo = minV(k.lo, p.lo);
        k.hi = maxV(k.hi, p.hi);
        k.least = std::min(k.least, least(p));
        k.fresh.pieces.push_back(p);
    }
    for (const PropBond& b : def.bonds) {
        Bond o;
        finishBond(o, b, k.fresh);
        k.least = std::min(k.least, o.hangs ? 0.3f * o.E : o.E);
        k.fresh.bonds.push_back(o);
    }
    return (int)m_kinds.size() - 1;
}

BreakWorld::Built& BreakWorld::mine(Thing& t) {
    if (!t.own) {
        t.own = std::make_unique<Built>(m_kinds[(size_t)t.kind]->fresh);
        // In the def every piece is planted; a loose thing's are in its lump.
        const int l = t.lumps.empty() ? (int)kPlanted : t.lumps[0];
        for (Piece& p : t.own->pieces) p.lump = l;
    }
    return *t.own;
}

// J it takes to go through the piece the short way; nothing cheaper breaks it.
float BreakWorld::least(const Piece& p) {
    const BreakStyle s = shatterStyle(p.half, p.mat);
    if (!p.one || p.tiny || p.cracked || s == BreakStyle::None || s == BreakStyle::Tear) return 1e30f;
    return 4.0f * p.half.x * p.half.y * p.half.z / std::max(p.half.x, std::max(p.half.y, p.half.z)) * physMaterial(p.mat).breakEnergy;
}

int BreakWorld::cutPiece(Built& w, const Cut& cut) {
    Shattered s;
    ShatterBlow blow = cut.blow;
    {
        const Piece& p = w.pieces[(size_t)cut.piece];
        blow.laminated = p.laminated;
        blow.at = rotate(conjugate(p.q), cut.blow.at - p.c);
        blow.dir = rotate(conjugate(p.q), cut.blow.dir);
        shatterBox(p.half, p.mat, blow, s);
    }
    const Piece p = w.pieces[(size_t)cut.piece];
    if (s.shards.empty()) {
        if (s.web.empty()) return -1;
        std::vector<Vec3> web;
        for (const Vec3& v : s.web) web.push_back(p.c + rotate(p.q, v));
        Piece& o = w.pieces[(size_t)cut.piece];
        // Two panes of 3 mm on 0.76 mm of PVB stop a 2.3 kg ball let fall from
        // 3.7 m, which is how windscreens are tested.
        if (!o.cracked) o.film = 80.0f;
        o.cracked = true;
        if (o.web < 0) { o.web = (int)w.webs.size(); w.webs.emplace_back(); }
        std::vector<Vec3>& all = w.webs[(size_t)o.web];
        all.insert(all.end(), web.begin(), web.end());
        return -1;
    }
    const int first = (int)w.pieces.size();
    float volume = 0.0f;
    for (const Shard& h : s.shards) volume += h.volume;
    const float density = p.m.mass / std::max(volume, 1.0e-9f);         // so that the parts weigh what the whole did
    const BreakStyle style = shatterStyle(p.half, p.mat);
    for (Shard& h : s.shards) {
        Piece n;
        n.lump = p.lump;
        n.mat = p.mat;
        n.tiny = h.tiny;
        n.grain = s.crumb;
        n.left = p.left;
        Vec3 lo(1e30f), hi(-1e30f);
        for (const Vec3& v : h.corners) { lo = minV(lo, v); hi = maxV(hi, v); }
        for (Vec3& v : h.corners) v = p.c + rotate(p.q, v);
        for (Vec3& v : h.outline) v = p.c + rotate(p.q, v);
        n.m = shardMass(h, density);
        const Vec3 half = (hi - lo) * 0.5f;
        if (style == BreakStyle::Splinter) {
            // A length of board is a board still, and may snap again.
            n.c = p.c + rotate(p.q, (lo + hi) * 0.5f);
            n.q = p.q;
            n.half = half;
            n.one = !n.tiny && h.volume > 0.75f * 8.0f * half.x * half.y * half.z;
        } else {
            // The box that weighs and turns as the shard does.
            Quat q;
            Vec3 I;
            massAxes(n.m, q, I);
            const float k = 1.5f / std::max(n.m.mass, 1.0e-9f);
            n.half = Vec3(std::sqrt(std::max(k * (I.y + I.z - I.x), 1.0e-6f)), std::sqrt(std::max(k * (I.x + I.z - I.y), 1.0e-6f)),
                          std::sqrt(std::max(k * (I.x + I.y - I.z), 1.0e-6f)));
            n.c = n.m.com;
            n.q = q;
        }
        const Vec3 e = absRot(n.q, n.half);
        n.lo = n.c - e;
        n.hi = n.c + e;
        n.shard = (int)w.shards.size();
        w.shards.push_back(std::move(h));
        w.pieces.push_back(n);
    }
    // Thrown apart from the middle of the piece, slowly: what the cracks did
    // not use. The kicks add up to nothing.
    float spread = 0.0f;
    for (size_t i = (size_t)first; i < w.pieces.size(); ++i) spread += w.pieces[i].m.mass * lengthSq(w.pieces[i].m.com - p.m.com);
    const float speed = std::min(0.12f * std::sqrt(2.0f * cut.blow.energy / std::max(p.m.mass, 0.05f)), 2.5f);
    if (spread > 1.0e-9f)
        for (size_t i = (size_t)first; i < w.pieces.size(); ++i)
            w.pieces[i].kick = p.kick + (w.pieces[i].m.com - p.m.com) * (speed * std::sqrt(p.m.mass / spread));

    // A nail goes with the part it is in. Tempered crumbs keep hold of nothing.
    for (Bond& b : w.bonds) {
        if (b.state == Broken || (b.a != cut.piece && b.b != cut.piece)) continue;
        int best = -1;
        float in = 1e30f;
        for (size_t i = (size_t)first; i < w.pieces.size(); ++i) {
            if (w.pieces[i].tiny || style == BreakStyle::Dice) continue;
            const Shard& h = w.shards[(size_t)w.pieces[i].shard];
            float out = -1e30f;
            for (const std::vector<int>& f : h.faces) {
                Vec3 n;                                 // of a loop that may be hollow: Newell
                for (size_t k = 0; k < f.size(); ++k) n += cross(h.corners[(size_t)f[k]], h.corners[(size_t)f[(k + 1) % f.size()]]);
                n = normalizeSafe(n, Vec3());
                out = std::max(out, dot(b.at - h.corners[(size_t)f[0]], n));
            }
            if (out < in) { in = out; best = (int)i; }
        }
        if (best < 0 || in > 0.03f) { b.state = Broken; continue; }
        (b.a == cut.piece ? b.a : b.b) = best;
    }
    w.pieces[(size_t)cut.piece].lump = kGone;
    return first;
}

// ================================================================ the scenery
void BreakWorld::init(PhysWorld& world, StaticWorld& statics) {
    shutdown();
    m_world = &world;
    m_static = &statics;
    world.addHook(this);
    // Room for the usual, so that a step does not go asking for memory.
    m_units.reserve(1024); m_heap.reserve(1024);
    m_near.reserve(1024);
    m_sides.reserve((size_t)kSides * 2); m_touch.reserve((size_t)kTouches);
    m_ga.reserve(64); m_gb.reserve(64); m_found.reserve(512); m_todo.reserve(512);
    for (std::vector<int>* v : { &m_nodeOf, &m_nodes, &m_order, &m_bondAt, &m_bondList, &m_linkBond, &m_loadOf, &m_loadHead, &m_root }) v->reserve(512);
    m_links.reserve(512); m_forces.reserve(512); m_loads.reserve(1024);
    m_f.reserve((size_t)kWindowAll * 6); m_x.reserve((size_t)kWindowAll * 6);
}

void BreakWorld::shutdown() {
    if (!m_world) return;
    for (size_t i = 0; i < m_things.size(); ++i)
        if (m_things[i].live) remove((m_things[i].gen << 16) | (uint32_t)(i + 1));
    m_world->removeHook(this);
    m_world = nullptr;
    m_static = nullptr;
    m_kinds.clear(); m_things.clear(); m_freeThings.clear(); m_lumps.clear(); m_freeLumps.clear();
    m_ofBody.clear(); m_shapeThing.clear(); m_shapePiece.clear(); m_map.clear();
    m_asked.clear(); m_hung.clear();
    m_live = 0;
    events.clear();
}

int BreakWorld::find(uint32_t id) const {
    const int i = (int)(id & 0xFFFFu) - 1;
    return i >= 0 && i < (int)m_things.size() && m_things[(size_t)i].live && m_things[(size_t)i].gen == id >> 16 ? i : -1;
}

void BreakWorld::plant(int ti, int piece) {
    Thing& t = m_things[(size_t)ti];
    const Piece& p = built(t).pieces[(size_t)piece];
    auto keep = [&](int s) {
        t.shapes.push_back({ piece, s, m_static->shape(s).lo, m_static->shape(s).hi });
        if (m_shapeThing.size() <= (size_t)s) { m_shapeThing.resize((size_t)s + 64, -1); m_shapePiece.resize((size_t)s + 64, -1); }
        m_shapeThing[(size_t)s] = ti;
        m_shapePiece[(size_t)s] = piece;
        m_rebuild = true;
    };
    auto box = [&](const Vec3& c, const Quat& q, const Vec3& h) {
        const Quat w = normalize(t.rot * q);
        keep(std::fabs(w.w) > 0.9999999f ? m_static->addBox(t.pos + rotate(t.rot, c), h, (uint8_t)p.mat, t.user)
                                         : m_static->addOBox(t.pos + rotate(t.rot, c), h, w, (uint8_t)p.mat, t.user));
    };
    if (p.def < 0) { box(p.c, p.q, p.half); return; }
    for (const PropShape& s : m_kinds[(size_t)t.kind]->def.pieces[(size_t)p.def].shapes) {
        if (s.kind == PropShapeKind::Sphere || s.kind == PropShapeKind::Capsule) {
            const Vec3 e = s.kind == PropShapeKind::Capsule ? rotate(s.q, Vec3(0, s.half.y, 0)) : Vec3();
            keep(m_static->addCapsule(t.pos + rotate(t.rot, s.c - e), t.pos + rotate(t.rot, s.c + e), s.radius, (uint8_t)p.mat, t.user));
        } else {
            Vec3 c, h;
            Quat q;
            propShapeBox(s, c, q, h);
            box(c, q, h);
        }
    }
}

void BreakWorld::unplant(int ti, int piece) {
    Thing& t = m_things[(size_t)ti];
    for (size_t i = 0; i < t.shapes.size();) {
        if (t.shapes[i].piece != piece) { ++i; continue; }
        const int s = t.shapes[i].shape;
        const Vec3 lo = t.shapes[i].lo, hi = t.shapes[i].hi;
        if (still(t.shapes[i])) m_static->disable(s);
        if (m_shapeThing[(size_t)s] == ti) m_shapeThing[(size_t)s] = -1;
        t.shapes[i] = t.shapes.back();
        t.shapes.pop_back();
        wakeNear(lo, hi);
    }
}

// The world's cell may have been streamed out from under it and the place in
// the list given to somebody else's wall.
bool BreakWorld::still(const Shape& s) const {
    const StaticShape& w = m_static->shape(s.shape);
    return m_static->enabled(s.shape) && lengthSq(w.lo - s.lo) == 0.0f && lengthSq(w.hi - s.hi) == 0.0f;
}

// What slept on it, or against it, finds out that it is gone.
void BreakWorld::wakeNear(const Vec3& lo, const Vec3& hi) {
    RigidSet& rs = m_world->rigids();
    for (int i = 0; i < rs.bodyCount(); ++i) {
        const RigidBody& b = rs.body(i);
        if (!b.alive || b.awake || b.kinematic) continue;
        const Vec3 r(length(b.half) + b.radius + 0.03f);
        if (!apart(b.x - r, b.x + r, lo, hi)) rs.wakeGroup(b.group);
    }
}

void BreakWorld::enter(int ti) {
    const Thing& t = m_things[(size_t)ti];
    for (int x = cellOf(t.lo.x); x <= cellOf(t.hi.x); ++x)
        for (int z = cellOf(t.lo.z); z <= cellOf(t.hi.z); ++z) m_map[cellKey(x, z)].push_back(ti);
}
void BreakWorld::leave(int ti) {
    const Thing& t = m_things[(size_t)ti];
    for (int x = cellOf(t.lo.x); x <= cellOf(t.hi.x); ++x)
        for (int z = cellOf(t.lo.z); z <= cellOf(t.hi.z); ++z) {
            std::vector<int>& c = m_map[cellKey(x, z)];
            c.erase(std::remove(c.begin(), c.end(), ti), c.end());
        }
}

uint32_t BreakWorld::add(const PropDef& def, const Vec3& pos, const Quat& rot, int user) {
    if (!m_world || !fine(pos) || !fine(rot) || !usable(def)) return 0;
    int ti;
    if (!m_freeThings.empty()) { ti = m_freeThings.back(); m_freeThings.pop_back(); }
    else {
        if (m_things.size() >= 0xFFFEu) return 0;
        ti = (int)m_things.size();
        m_things.emplace_back();
    }
    const int kind = kindOf(def);
    Thing& t = m_things[(size_t)ti];
    const uint32_t gen = (t.gen + 1) & 0xFFFFu;
    t = Thing();
    t.gen = gen ? gen : 1;
    t.live = true;
    t.kind = kind;
    t.user = user;
    t.pos = pos;
    t.rot = normalize(rot);
    const Kind& k = *m_kinds[(size_t)kind];
    for (const Bond& b : k.fresh.bonds) t.planted |= b.b < 0;
    if (t.planted) {
        const Vec3 c = t.pos + rotate(t.rot, (k.lo + k.hi) * 0.5f), e = absRot(t.rot, (k.hi - k.lo) * 0.5f);
        t.lo = c - e;
        t.hi = c + e;
        for (size_t p = 0; p < k.fresh.pieces.size(); ++p) plant(ti, (int)p);
        enter(ti);
        // Whether it can carry itself: found out once for a kind that stands upright.
        weighSoon(ti, true);
    } else {
        const int li = newLump();
        if (li < 0) { t.live = false; m_freeThings.push_back(ti); return 0; }
        for (size_t p = 0; p < k.fresh.pieces.size(); ++p) m_lumps[(size_t)li].pieces.push_back((int)p);
        t.lumps.push_back(li);
        setUp(li, ti, t.pos, t.rot);
        makeBodies(li, Vec3(), Vec3());
    }
    return (t.gen << 16) | (uint32_t)(ti + 1);
}

uint32_t BreakWorld::adopt(const PropDef& def, int body, const Vec3& bodyPos, const Quat& bodyRot, int user) {
    if (!m_world || body < 0 || body >= m_world->rigids().bodyCount() || !m_world->rigids().body(body).alive || !fine(bodyPos) || !fine(bodyRot)) return 0;
    PropDef d = def;                                    // whatever held it to the ground does not any more
    d.bonds.erase(std::remove_if(d.bonds.begin(), d.bonds.end(), [](const PropBond& b) { return b.b < 0; }), d.bonds.end());
    const RigidBody& b = m_world->rigids().body(body);
    const Quat R = normalize(b.q * bodyRot);
    const uint32_t id = add(d, b.x + rotate(b.q, bodyPos), R, user);
    const int ti = find(id);
    if (ti < 0) return 0;
    const int li = m_things[(size_t)ti].lumps[0];
    killBodies(li);
    Lump& l = m_lumps[(size_t)li];
    l.foreign = true;
    l.bodies.assign(1, body);
    l.bq.assign(1, normalize(conjugate(bodyRot)));
    l.bc.assign(1, rotate(l.bq[0], bodyPos) * -1.0f);
    if (m_ofBody.size() <= (size_t)body) m_ofBody.resize((size_t)body + 64, -1);
    m_ofBody[(size_t)body] = li;
    return id;
}

void BreakWorld::remove(uint32_t id) {
    const int ti = find(id);
    if (ti < 0) return;
    Thing& t = m_things[(size_t)ti];
    const std::vector<int> lumps = t.lumps;
    for (int l : lumps) freeLump(l, true);
    const Built& w = built(t);
    if (t.planted) {
        for (size_t p = 0; p < w.pieces.size(); ++p) unplant(ti, (int)p);
        leave(ti);
    }
    t.live = false;
    t.own.reset();
    m_freeThings.push_back(ti);
}

bool BreakWorld::broken(uint32_t id) const {
    const int ti = find(id);
    if (ti < 0 || !m_things[(size_t)ti].own) return false;
    const Built& w = *m_things[(size_t)ti].own;
    for (const Bond& b : w.bonds) if (b.state != Whole) return true;
    for (const Piece& p : w.pieces) if (p.cracked || p.lump == kGone) return true;
    return false;
}
int BreakWorld::user(uint32_t id) const { const int i = find(id); return i < 0 ? -1 : m_things[(size_t)i].user; }

uint32_t BreakWorld::ofShape(int shape, int* piece) const {
    if (shape < 0 || shape >= (int)m_shapeThing.size() || m_shapeThing[(size_t)shape] < 0) return 0;
    const int ti = m_shapeThing[(size_t)shape];
    bool ours = false;
    for (const Shape& s : m_things[(size_t)ti].shapes) if (s.shape == shape) { ours = still(s); break; }
    if (!ours) return 0;
    if (piece) *piece = m_shapePiece[(size_t)shape];
    return (m_things[(size_t)ti].gen << 16) | (uint32_t)(ti + 1);
}
uint32_t BreakWorld::ofBody(int body) const {
    if (body < 0 || body >= (int)m_ofBody.size() || m_ofBody[(size_t)body] < 0) return 0;
    const int ti = m_lumps[(size_t)m_ofBody[(size_t)body]].thing;
    return (m_things[(size_t)ti].gen << 16) | (uint32_t)(ti + 1);
}

// ================================================================ loose lumps
// The next few functions are all there is between a lump and the rigid solver.
// With Hull.h a lump is one body of many shapes, shards as they are. Without
// it, it is a box a shape, welded, and after every step put back exactly as
// one rigid thing with the momentum they have between them.

int BreakWorld::evict() {
    // The least missed first: crumbs, then small stuff, then whatever has lain
    // there longest. Never a thing that is still whole.
    int best = -1;
    float score = 0.0f;
    for (size_t i = 0; i < m_lumps.size(); ++i) {
        const Lump& l = m_lumps[i];
        if (!l.live || l.whole) continue;
        const float s = (l.tiny ? 1000.0f : 0.0f) + (lumpAwake((int)i) ? 0.0f : 200.0f) + std::min(l.lying, 100.0f) + 10.0f / (0.1f + l.m.mass);
        if (s > score) { score = s; best = (int)i; }
    }
    return best;
}

int BreakWorld::newLump() {
    if (m_live >= pool) {
        const int e = evict();
        if (e < 0) return -1;
        freeLump(e, true);
    }
    int li;
    if (!m_freeLumps.empty()) { li = m_freeLumps.back(); m_freeLumps.pop_back(); }
    else { li = (int)m_lumps.size(); m_lumps.emplace_back(); }
    Lump& l = m_lumps[(size_t)li];
    l.live = true;
    l.serial = ++m_serial;
    l.pieces.clear();
    l.whole = l.breakable = l.tiny = l.foreign = false;
    l.awakeFor = l.lying = 0.0f;
    l.stood = Stood();
    l.quiet = 0;
    l.laid = false;
    l.fade = -1.0f;
    l.apart = 0.0f;
    l.lies = false;
    ++m_live;
    return li;
}

void BreakWorld::freeLump(int li, bool gone) {
    Lump& l = m_lumps[(size_t)li];
    if (!l.live) return;
    Thing& t = m_things[(size_t)l.thing];
    dropHinges(l.thing, li);
    if (gone && !l.bodies.empty()) {
        const Vec3 c = l.P + rotate(l.R, l.m.com), r(l.reach + 0.03f);
        killBodies(li);
        wakeNear(c - r, c + r);
        if (t.own) for (int p : l.pieces) t.own->pieces[(size_t)p].lump = kGone;
    } else {
        killBodies(li);
    }
    t.lumps.erase(std::remove(t.lumps.begin(), t.lumps.end(), li), t.lumps.end());
    l.live = false;
    m_freeLumps.push_back(li);
    --m_live;
}

void BreakWorld::setUp(int li, int ti, const Vec3& P, const Quat& R) {
    Lump& l = m_lumps[(size_t)li];
    const Thing& t = m_things[(size_t)ti];
    const Built& w = built(t);
    l.thing = ti;
    l.P = P;
    l.R = R;
    l.m = SolidMass();
    l.tiny = true;
    l.least = 1e30f;
    for (int i : l.pieces) {
        const Piece& p = w.pieces[(size_t)i];
        l.m = massAdd(l.m, p.m);
        l.tiny &= p.tiny;
        l.least = std::min(l.least, least(p));
    }
    if (l.pieces.size() > 1)
        for (const Bond& b : w.bonds)
            if (b.state == Whole && (!t.own || w.pieces[(size_t)b.a].lump == li)) l.least = std::min(l.least, b.E * b.left * (b.hangs ? 0.3f : 1.0f));
    l.breakable = l.least < 1e29f;
    massAxes(l.m, l.axes, l.I);
    l.reach = 0.0f;
    l.lo = Vec3(1e30f);
    l.hi = Vec3(-1e30f);
    for (int i : l.pieces) {
        const Piece& p = w.pieces[(size_t)i];
        l.lo = minV(l.lo, p.lo);
        l.hi = maxV(l.hi, p.hi);
        for (int k = 0; k < 8; ++k)
            l.reach = std::max(l.reach, length(Vec3(k & 1 ? p.hi.x : p.lo.x, k & 2 ? p.hi.y : p.lo.y, k & 4 ? p.hi.z : p.lo.z) - l.m.com));
    }
    l.whole = l.pieces.size() == m_kinds[(size_t)t.kind]->def.pieces.size() && (!t.own || t.cuts.empty());
}

void BreakWorld::makeBodies(int li, const Vec3& v, const Vec3& w) {
    Lump& l = m_lumps[(size_t)li];
    const Thing& t = m_things[(size_t)l.thing];
    const PropDef& def = m_kinds[(size_t)t.kind]->def;
    const Built& bt = built(t);
    RigidSet& rs = m_world->rigids();
    l.bodies.clear(); l.bc.clear(); l.bq.clear();

    int heavy = l.pieces[0];
    for (int p : l.pieces) if (bt.pieces[(size_t)p].m.mass > bt.pieces[(size_t)heavy].m.mass) heavy = p;
    const PhysMat mat = bt.pieces[(size_t)heavy].mat;
    auto dress = [&](RigidBody& b) {
        const PhysMaterial& m = physMaterial(mat);
        b.material = (uint8_t)mat;
        b.friction = m.friction;
        // A bundle of planks does not bounce like one plank.
        b.bounce = l.pieces.size() > 1 ? 0.3f : 0.6f;
        b.rolling = m.rolling;
        b.user = -1;
    };
    // The whole lump's inertia in the axes of a body that is all of it.
    auto weigh = [&](RigidBody& b, const Vec3& c, const Quat& q) {
        const Vec3 d = c - l.m.com;
        Vec3 i;
        for (int k = 0; k < 3; ++k) {
            const Vec3 a = rotate(q, unit3(k));
            const float at = dot(a, mulSym(l.m.I, l.m.P, a)) + l.m.mass * (dot(d, d) - sq(dot(d, a)));
            // Nothing turns more easily than a ball 5 cm across: a sliver on
            // edge would spin up from the rounding of its own contacts.
            (k == 0 ? i.x : k == 1 ? i.y : i.z) = 1.0f / std::max(at, l.m.mass * 2.5e-4f);
        }
        b.invMass = 1.0f / std::max(l.m.mass, 1.0e-4f);
        b.invI = i;
    };
    auto enterBody = [&](RigidBody& b, const Vec3& c, const Quat& q) {
        b.v = v + cross(w, b.x - (l.P + rotate(l.R, l.m.com)));
        b.w = w;
        const int i = rs.addBody(b);
        l.bodies.push_back(i);
        l.bc.push_back(c);
        l.bq.push_back(q);
        if (m_ofBody.size() <= (size_t)i) m_ofBody.resize((size_t)i + 64, -1);
        m_ofBody[(size_t)i] = li;
        return i;
    };

    std::vector<PropShape> shapes;
    std::vector<float> mass;
    std::vector<int> of;
    auto put = [&](const PropShape& s, float m, int piece) { shapes.push_back(s); mass.push_back(m); of.push_back(piece); };
    if (l.whole && !def.shell.empty()) {
        float all = 0.0f;
        for (const PropShape& s : def.shell) all += propShapeVolume(s);
        for (const PropShape& s : def.shell) put(s, l.m.mass * propShapeVolume(s) / all, -1);
    } else {
        for (int pi : l.pieces) {
            const Piece& p = bt.pieces[(size_t)pi];
            if (p.def < 0) {
                PropShape s;
                s.c = p.c; s.q = p.q; s.half = p.half;
                if (p.one) {
                    // Only as far as it is whole across: with its splinters in,
                    // the parts of a snapped board would begin centimetres
                    // inside each other, and be squeezed instead of let go.
                    const int k = p.half.x >= p.half.y && p.half.x >= p.half.z ? 0 : p.half.y >= p.half.z ? 1 : 2;
                    float& h = k == 0 ? s.half.x : k == 1 ? s.half.y : s.half.z;
                    const Vec3 e = rotate(p.q, unit3(k));
                    float lo = -h, hi = h;
                    for (const Vec3& c : bt.shards[(size_t)p.shard].corners) {
                        const float at = dot(c - p.c, e);
                        if (at < -0.5f * h) lo = std::max(lo, at);
                        else if (at > 0.5f * h) hi = std::min(hi, at);
                    }
                    s.c += e * (0.5f * (lo + hi));
                    h = 0.5f * (hi - lo);
                }
                if (PM_BREAK_COMPOUND && !p.one) {      // a length of board is a box still, and that costs less
                    s.kind = PropShapeKind::Hull;
                    s.points = bt.shards[(size_t)p.shard].corners;
                    s.c = p.m.com;
                    s.q = Quat::identity();
                    for (Vec3& c : s.points) c -= s.c;
                }
                put(s, p.m.mass, pi);
                continue;
            }
            const std::vector<PropShape>& list = def.pieces[(size_t)p.def].shapes;
            float all = 0.0f;
            for (const PropShape& s : list) all += propShapeVolume(s);
            for (const PropShape& s : list) put(s, p.m.mass * propShapeVolume(s) / all, pi);
        }
    }
#if PM_BREAK_COMPOUND
    {
        std::vector<ShapeIn> in(shapes.size());
        for (size_t i = 0; i < shapes.size(); ++i) {
            in[i].shape = &shapes[i];
            in[i].material = of[i] < 0 ? mat : bt.pieces[(size_t)of[i]].mat;
            in[i].mass = mass[i];
            in[i].piece = of[i];
        }
        RigidBody b;
        if (makeBody(in.data(), (int)in.size(), l.P, l.R, b)) {
            dress(b);
            const Quat q = conjugate(b.modelQ);
            const Vec3 c = rotate(q, b.modelAt) * -1.0f;
            weigh(b, c, q);
            enterBody(b, c, q);
            return;
        }
        // A sliver too thin to be a hull: the box that stands for it.
        const Piece& p = bt.pieces[(size_t)heavy];
        shapes.resize(1); mass.assign(1, l.m.mass);
        shapes[0] = PropShape();
        shapes[0].c = p.c; shapes[0].q = p.q; shapes[0].half = p.half;
    }
#endif
    // Heaviest first: the others are welded to it.
    std::vector<int> order(shapes.size());
    for (size_t i = 0; i < order.size(); ++i) order[i] = (int)i;
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return mass[(size_t)a] > mass[(size_t)b]; });
    for (int i : order) {
        const PropShape& s = shapes[(size_t)i];
        RigidBody b;
        Vec3 c = s.c;
        Quat q = s.q;
        if (s.kind == PropShapeKind::Sphere) { b.shape = RigidShapeKind::Sphere; b.radius = s.radius; b.half = Vec3(s.radius); }
        else if (s.kind == PropShapeKind::Capsule) { b.shape = RigidShapeKind::Capsule; b.radius = s.radius; b.half = Vec3(0, s.half.y, 0); }
        else { b.shape = RigidShapeKind::Box; b.radius = 0.0f; propShapeBox(s, c, q, b.half); }
        rigidSetMass(b, std::max(mass[(size_t)i], 1.0e-4f));
        dress(b);
        if (shapes.size() == 1) weigh(b, c, q);
        b.x = l.P + rotate(l.R, c);
        b.q = normalize(l.R * q);
        b.group = l.bodies.empty() ? -1 : rs.body(l.bodies[0]).group;
        const int bi = enterBody(b, c, q);
        if (l.bodies.size() == 1) continue;
        const RigidBody& root = rs.body(l.bodies[0]);
        const RigidBody& self = rs.body(bi);
        Joint j;
        j.a = bi;
        j.b = l.bodies[0];
        j.kind = JointKind::Fixed;
        j.pb = rotate(conjugate(root.q), self.x - root.x);
        j.fb = normalize(conjugate(root.q) * self.q);
        j.user = kTag;
        rs.addJoint(j);
    }
}

void BreakWorld::killBodies(int li) {
    Lump& l = m_lumps[(size_t)li];
    RigidSet& rs = m_world->rigids();
    if (l.foreign && !l.bodies.empty()) {
        const int b = l.bodies[0];
        const Thing& t = m_things[(size_t)l.thing];
        m_ofBody[(size_t)b] = -1;
        if (onTake) onTake((t.gen << 16) | (uint32_t)(l.thing + 1), b);
        else rs.removeBody(b);
        l.bodies.clear();
        l.foreign = false;
        return;
    }
    if (l.bodies.empty()) return;
    for (int b : l.bodies) { rs.removeBody(b); m_ofBody[(size_t)b] = -1; }
    l.bodies.clear();
}

bool BreakWorld::lumpAwake(int li) const {
    const Lump& l = m_lumps[(size_t)li];
    return !l.bodies.empty() && m_world->rigids().body(l.bodies[0]).awake;
}

void BreakWorld::readPose(int li) {
    Lump& l = m_lumps[(size_t)li];
    const RigidBody& b = m_world->rigids().body(l.bodies[0]);
    l.R = normalize(b.q * conjugate(l.bq[0]));
    l.P = b.x - rotate(l.R, l.bc[0]);
}

void BreakWorld::velocity(int li, Vec3& v, Vec3& w) const {
    const Lump& l = m_lumps[(size_t)li];
    const RigidBody& b = m_world->rigids().body(l.bodies[0]);
    w = b.w;
    v = b.v + cross(b.w, l.P + rotate(l.R, l.m.com) - b.x);
}

void BreakWorld::setVelocity(int li, const Vec3& v, const Vec3& w) {
    const Lump& l = m_lumps[(size_t)li];
    RigidSet& rs = m_world->rigids();
    const Vec3 X = l.P + rotate(l.R, l.m.com);
    for (int i : l.bodies) {
        RigidBody& b = rs.body(i);
        if (!b.awake) rs.wakeGroup(b.group);
        b.v = v + cross(w, b.x - X);
        b.w = w;
    }
}

void BreakWorld::moveLump(int li, const Vec3& by) {
    Lump& l = m_lumps[(size_t)li];
    for (int i : l.bodies) m_world->rigids().body(i).x += by;
    l.P += by;
}

void BreakWorld::hold(int li) {
    Lump& l = m_lumps[(size_t)li];
    if (l.bodies.size() < 2) return;
    RigidSet& rs = m_world->rigids();
    float M = 0.0f;
    Vec3 X, V, L;
    for (int i : l.bodies) { const RigidBody& b = rs.body(i); const float m = b.mass(); M += m; X += b.x * m; V += b.v * m; }
    X = X / M;
    V = V / M;
    for (int i : l.bodies) {
        const RigidBody& b = rs.body(i);
        L += cross(b.x - X, b.v - V) * b.mass();
        const Vec3 s = rotate(conjugate(b.q), b.w);
        L += rotate(b.q, Vec3(s.x / b.invI.x, s.y / b.invI.y, s.z / b.invI.z));
    }
    // The spin of the bodies as they are, not as the lump is on paper: boxes
    // stand for shards here, and to divide by an inertia a tenth too small is
    // to spin it up by a tenth every step.
    Vec3 J0, J1, J2;                                    // rows
    for (int i : l.bodies) {
        const RigidBody& b = rs.body(i);
        const Vec3 r = b.x - X;
        const float m = b.mass(), rr = dot(r, r);
        J0 += Vec3(rr - r.x * r.x, -r.x * r.y, -r.x * r.z) * m;
        J1 += Vec3(-r.y * r.x, rr - r.y * r.y, -r.y * r.z) * m;
        J2 += Vec3(-r.z * r.x, -r.z * r.y, rr - r.z * r.z) * m;
        for (int k = 0; k < 3; ++k) {
            const Vec3 a = rotate(b.q, unit3(k)), s = a * (1.0f / (k == 0 ? b.invI.x : k == 1 ? b.invI.y : b.invI.z));
            J0 += s * a.x; J1 += s * a.y; J2 += s * a.z;
        }
    }
    const Vec3 c0 = cross(J1, J2), c1 = cross(J2, J0), c2 = cross(J0, J1);
    const float det = dot(J0, c0);
    auto spinOf = [&](const Vec3& h) { return det > 0.0f ? (c0 * h.x + c1 * h.y + c2 * h.z) / det : Vec3(); };
    // How it lies is told by where all of them have got to, not by how the
    // first one has turned: a rail pushed straight up out of the ground turns
    // the panel and not itself.
    const RigidBody& root = rs.body(l.bodies[0]);
    l.R = normalize(root.q * conjugate(l.bq[0]));
    Vec3 D, mid;                                        // their centre of mass, prop axes
    for (size_t k = 0; k < l.bodies.size(); ++k) mid += l.bc[k] * (rs.body(l.bodies[k]).mass() / M);
    for (size_t k = 0; k < l.bodies.size(); ++k) {
        const RigidBody& b = rs.body(l.bodies[k]);
        const Vec3 r = rotate(l.R, l.bc[k] - mid);
        D += cross(r, b.x - X - r) * b.mass();
        const Quat d = b.q * conjugate(normalize(l.R * l.bq[k]));
        const Vec3 s = rotate(conjugate(b.q), Vec3(d.x, d.y, d.z) * (d.w < 0.0f ? -2.0f : 2.0f));
        D += rotate(b.q, Vec3(s.x / b.invI.x, s.y / b.invI.y, s.z / b.invI.z));
    }
    const Vec3 turn = spinOf(D);
    const float a = length(turn);
    if (a > 1.0e-7f && a < 0.5f) l.R = normalize(Quat::axisAngle(turn / a, a) * l.R);
    l.P = X - rotate(l.R, mid);
    const Vec3 W = spinOf(L);
    for (size_t k = 0; k < l.bodies.size(); ++k) {
        RigidBody& b = rs.body(l.bodies[k]);
        b.x = l.P + rotate(l.R, l.bc[k]);
        b.q = normalize(l.R * l.bq[k]);
        b.v = V + cross(W, b.x - X);
        b.w = W;
    }
}

int BreakWorld::bodyForPiece(int li, int piece) const {
    const Lump& l = m_lumps[(size_t)li];
    if (l.bodies.size() == 1) return l.bodies[0];
    const Vec3 c = built(m_things[(size_t)l.thing]).pieces[(size_t)piece].m.com;
    int best = 0;
    for (size_t k = 1; k < l.bodies.size(); ++k)
        if (lengthSq(l.bc[k] - c) < lengthSq(l.bc[(size_t)best] - c)) best = (int)k;
    return l.bodies[(size_t)best];
}

void BreakWorld::bodyGeos(int body, const Vec3& P, const Quat& R, std::vector<Geo>& out) const {
    const RigidBody& b = m_world->rigids().body(body);
    const Quat iR = conjugate(R);
    const Vec3 x = rotate(iR, b.x - P);
    const Quat q = normalize(iR * b.q);
    auto one = [&](RigidShapeKind kind, const Vec3& c, const Quat& t, const Vec3& half, float r) {
        Geo g;
        if (kind == RigidShapeKind::Box) g.box = boxPose(c, t, half);
        else {
            const Vec3 e = kind == RigidShapeKind::Capsule ? rotate(t, Vec3(0, half.y, 0)) : Vec3();
            g.cap = true;
            g.a0 = c - e; g.a1 = c + e; g.r = r;
        }
        out.push_back(g);
    };
#if PM_BREAK_COMPOUND
    if (b.shape == RigidShapeKind::Compound) {
        for (const RigidShape& s : b.shapes->list) {
            const Vec3 c = x + rotate(q, s.c);
            const Quat t = normalize(q * s.q);
            if (s.kind == RigidShapeKind::Hull)
                one(RigidShapeKind::Box, c + rotate(t, (s.hull->lo + s.hull->hi) * 0.5f), t, (s.hull->hi - s.hull->lo) * 0.5f, 0.0f);
            else one(s.kind, c, t, s.half, s.radius);
        }
        return;
    }
#endif
    one(b.shape, x, q, b.half, b.radius);
}

// =========================================================== who is with whom
void BreakWorld::dropHinges(int ti, int li) {
    Thing& t = m_things[(size_t)ti];
    RigidSet& rs = m_world->rigids();
    for (size_t i = 0; i < t.hinges.size();) {
        Hinge& h = t.hinges[i];
        if (h.la != li && h.lb != li) { ++i; continue; }
        rs.removeJoint(h.joint);
        h = t.hinges.back();
        t.hinges.pop_back();
    }
}

// A heap that has done nothing brisk for a while goes to sleep as one, even if
// some nail in it is still at odds with the ground: by itself no part of it
// could, the next one would wake it.
// Come to rest with a corner in the ground, pressed there by what lies on it:
// taken out of it, once, now that nobody pushes back.
void BreakWorld::lay(int li) {
    Lump& l = m_lumps[(size_t)li];
    l.laid = true;
    if (l.foreign || !m_static->hasGround()) return;
    const Thing& t = m_things[(size_t)l.thing];
    const Built& w = built(t);
    float deep = 0.0f;
    auto at = [&](const Vec3& p) {
        const Vec3 x = l.P + rotate(l.R, p);
        deep = std::max(deep, m_static->groundAt(x.x, x.z) - x.y);
    };
    for (int pi : l.pieces) {
        const Piece& p = w.pieces[(size_t)pi];
        const Vec3 c = l.P + rotate(l.R, (p.lo + p.hi) * 0.5f), e = absRot(l.R, (p.hi - p.lo) * 0.5f);
        if (c.y - e.y > m_static->groundAt(c.x, c.z)) continue;
        if (p.shard >= 0) { for (const Vec3& v : w.shards[(size_t)p.shard].corners) at(v); continue; }
        m_gb.clear();
        pieceGeos(t, p, m_gb);
        const Vec3 up = rotate(conjugate(l.R), Vec3(0, 1, 0));
        for (const Geo& g : m_gb) {
            if (g.cap) { at(g.a0 - up * g.r); at(g.a1 - up * g.r); }
            else for (int k = 0; k < 8; ++k)
                at(g.box.c + g.box.ax[0] * (k & 1 ? g.box.h[0] : -g.box.h[0]) + g.box.ax[1] * (k & 2 ? g.box.h[1] : -g.box.h[1]) + g.box.ax[2] * (k & 4 ? g.box.h[2] : -g.box.h[2]));
        }
    }
    if (deep > 0.002f && deep < 0.10f) moveLump(li, Vec3(0, deep, 0));
}
void BreakWorld::settleDown() {
    RigidSet& rs = m_world->rigids();
    m_heap.clear();
    m_heapOf.assign((size_t)rs.groupCount(), -1);
    bool any = false;
    for (int i = 0; i < rs.bodyCount(); ++i) {
        const RigidBody& b = rs.body(i);
        if (!b.alive || (!b.awake && !b.kinematic)) continue;
        int& h = m_heapOf[(size_t)b.group];
        if (h < 0) {
            h = (int)m_heap.size();
            Heap n;
            n.up = h;
            n.group = b.group;
            n.calm = true;
            rs.groupBounds(b.group, 0.03f, n.lo, n.hi);
            // What flies is not at rest, however slow it is at the top.
            n.borne = b.kinematic || (m_static->hasGround() && n.lo.y < m_static->groundAt(0.5f * (n.lo.x + n.hi.x), 0.5f * (n.lo.z + n.hi.z)) + 0.02f);
            if (!n.borne) {
                m_found.clear();
                m_static->query(n.lo, n.hi, m_found);
                n.borne = !m_found.empty();
            }
            m_heap.push_back(n);
        }
        if (b.kinematic) {                              // a lift, somebody walking: what rides on it rides
            if (lengthSq(b.v) + lengthSq(b.w) > 1.0e-6f) m_heap[(size_t)h].still = m_heap[(size_t)h].calm = false;
            continue;
        }
        const int li = i < (int)m_ofBody.size() ? m_ofBody[(size_t)i] : -1;
        const Lump* l = li < 0 || m_lumps[(size_t)li].foreign ? nullptr : &m_lumps[(size_t)li];
        const bool calm = l && !l->whole ? l->awakeFor > 2.0f * calmAfter && length(b.v) < 0.1f : b.still >= rs.sleepTime;
        if (!l && !calm) m_heap[(size_t)h].still = false;
        m_heap[(size_t)h].m += b.mass();
        const Vec3 wl = rotate(conjugate(b.q), b.w);
        m_heap[(size_t)h].e += 0.5f * (b.mass() * lengthSq(b.v) + sq(wl.x) / b.invI.x + sq(wl.y) / b.invI.y + sq(wl.z) / b.invI.z);

        m_heap[(size_t)h].calm &= calm;
        any |= l != nullptr;
    }
    if (!any) return;
    std::sort(m_heap.begin(), m_heap.end(), [](const Heap& a, const Heap& b) { return a.lo.x < b.lo.x || (a.lo.x == b.lo.x && a.group < b.group); });
    const int n = (int)m_heap.size();
    for (int i = 0; i < n; ++i) m_heap[(size_t)i].up = i;
    auto top = [&](int i) { while (m_heap[(size_t)i].up != i) i = m_heap[(size_t)i].up = m_heap[(size_t)m_heap[(size_t)i].up].up; return i; };
    for (int i = 0; i < n; ++i)
        for (int k = i + 1; k < n && m_heap[(size_t)k].lo.x <= m_heap[(size_t)i].hi.x; ++k)
            if (!apart(m_heap[(size_t)i].lo, m_heap[(size_t)i].hi, m_heap[(size_t)k].lo, m_heap[(size_t)k].hi)) {
                const int a = top(i), b = top(k);
                if (a == b) continue;
                Heap& A = m_heap[(size_t)a];
                Heap& B = m_heap[(size_t)b];
                A.up = b;
                B.calm &= A.calm;
                B.still &= A.still;
                B.borne |= A.borne;
                B.m += A.m;
                B.e += A.e;
            }
    // A splinter caught under a panel is wrung round for ever by what presses
    // it and carries the panel along. A heap is at rest when all of it
    // together has no more in it than its weight at 10 cm/s, for a second.
    for (int i = 0; i < n; ++i) m_heapOf[(size_t)m_heap[(size_t)i].group] = i;
    for (int i = 0; i < n; ++i) m_heap[(size_t)i].rest = m_heap[(size_t)i].up == i && m_heap[(size_t)i].still && m_heap[(size_t)i].e < 0.005f * m_heap[(size_t)i].m;
    for (size_t i = 0; i < m_lumps.size(); ++i) {
        Lump& l = m_lumps[i];
        if (!l.live || l.foreign || !lumpAwake((int)i)) continue;
        Heap& h = m_heap[(size_t)top(m_heapOf[(size_t)rs.body(l.bodies[0]).group])];
        l.quiet = h.rest && h.borne ? l.quiet + 1 : 0;
        l.lies = h.still && h.borne;
        h.quiet = std::min(h.quiet, l.quiet);
    }
    for (int i = 0; i < n; ++i) {
        const Heap& h = m_heap[(size_t)top(i)];
        if (h.borne && (h.calm || (h.rest && h.quiet >= 8 && h.quiet < 1 << 20))) rs.sleepGroup(m_heap[(size_t)i].group);
    }
}

void BreakWorld::hang(int ti) {
    Thing& t = m_things[(size_t)ti];
    if (!t.own) return;
    Built& w = *t.own;
    RigidSet& rs = m_world->rigids();
    for (size_t bi = 0; bi < w.bonds.size(); ++bi) {
        Bond& b = w.bonds[bi];
        if (b.state != Bent) continue;
        int pa = b.a, pb = b.b;
        int la = w.pieces[(size_t)pa].lump, lb = pb < 0 ? (int)kPlanted : w.pieces[(size_t)pb].lump;
        if (la == kGone || lb == kGone) { b.state = Broken; continue; }
        if (la == lb) continue;                         // held some other way as well
        bool have = false;
        for (const Hinge& h : t.hinges) have |= h.bond == (int)bi;
        if (have) continue;
        if (la < 0) { std::swap(la, lb); std::swap(pa, pb); }
        Joint j;
        j.a = bodyForPiece(la, pa);
        j.kind = JointKind::Ball;
        const Vec3 at = m_lumps[(size_t)la].P + rotate(m_lumps[(size_t)la].R, b.at);
        const RigidBody& A = rs.body(j.a);
        j.pa = rotate(conjugate(A.q), at - A.x);
        if (lb >= 0) {
            j.b = bodyForPiece(lb, pb);
            const RigidBody& B = rs.body(j.b);
            j.pb = rotate(conjugate(B.q), m_lumps[(size_t)lb].P + rotate(m_lumps[(size_t)lb].R, b.at) - B.x);
        } else {
            j.pb = t.pos + rotate(t.rot, b.at);
        }
        // A bent nail does not turn freely: it goes on bending.
        j.motor = true;
        j.motorCompliance = 1.0e6f;
        j.maxTorque = 0.3f * b.M * b.left;
        j.motorDamping = 2.0f * j.maxTorque;
        j.breakForce = std::max(b.T * b.left, 5.0f);
        j.apart = true;                                 // they go on hitting each other
        j.user = kTag;
        Hinge h;
        h.bond = (int)bi;
        h.la = la;
        h.lb = lb;
        h.joint = rs.addJoint(j);
        t.hinges.push_back(h);
        if (!t.hung) { t.hung = true; m_hung.push_back(ti); }
    }
}

void BreakWorld::regroup(int ti, int li) {
    Thing& t = m_things[(size_t)ti];
    Built& w = mine(t);
    const int n = (int)w.pieces.size();
    std::vector<int>& up = m_root;
    up.resize((size_t)n + 1);
    for (int i = 0; i <= n; ++i) up[(size_t)i] = i;
    auto root = [&](int i) { while (up[(size_t)i] != i) i = up[(size_t)i] = up[(size_t)up[(size_t)i]]; return i; };
    for (const Bond& b : w.bonds) {
        if (b.state != Whole || w.pieces[(size_t)b.a].lump != li) continue;
        up[(size_t)root(b.a)] = root(b.b < 0 ? n : b.b);
    }

    Vec3 P = t.pos, v, s, X;
    Quat R = t.rot;
    std::vector<int> pieces;
    if (li >= 0) {
        readPose(li);
        const Lump& l = m_lumps[(size_t)li];
        velocity(li, v, s);
        P = l.P;
        R = l.R;
        X = P + rotate(R, l.m.com);
        freeLump(li, false);
    }
    for (int i = 0; i < n; ++i) if (w.pieces[(size_t)i].lump == li) pieces.push_back(i);
    std::vector<std::pair<int, int>> sorted;            // by root, then by number: the same every time
    for (int i : pieces) {
        const int r = root(i);
        if (li < 0 && r == root(n)) continue;
        sorted.push_back({ r, i });
    }
    std::sort(sorted.begin(), sorted.end());
    for (size_t a = 0; a < sorted.size();) {
        size_t e = a;
        while (e < sorted.size() && sorted[e].first == sorted[a].first) ++e;
        const int nl = newLump();
        for (size_t k = a; k < e; ++k) {
            const int p = sorted[k].second;
            if (li < 0) unplant(ti, p);
            w.pieces[(size_t)p].lump = nl < 0 ? (int)kGone : nl;
            if (nl >= 0) m_lumps[(size_t)nl].pieces.push_back(p);
        }
        a = e;
        if (nl < 0) continue;
        t.lumps.push_back(nl);
        setUp(nl, ti, P, R);
        const Lump& l = m_lumps[(size_t)nl];
        Vec3 kick;
        for (int p : l.pieces) { kick += w.pieces[(size_t)p].kick * w.pieces[(size_t)p].m.mass; w.pieces[(size_t)p].kick = Vec3(); }
        const Vec3 at = P + rotate(R, l.m.com);
        makeBodies(nl, v + cross(s, at - X) + rotate(R, kick / l.m.mass), s);
    }
    if (li < 0) {
        // What hung from a piece that has just come off hangs from that piece
        // now, not from the spot in the air where it was.
        for (size_t i = 0; i < t.hinges.size();) {
            const Hinge h = t.hinges[i];
            const Bond& b = w.bonds[(size_t)h.bond];
            const bool stands = b.b < 0 || w.pieces[(size_t)b.a].lump == kPlanted || w.pieces[(size_t)b.b].lump == kPlanted;
            if (h.lb >= 0 || (stands && b.state == Bent)) { ++i; continue; }
            m_world->rigids().removeJoint(h.joint);
            t.hinges[i] = t.hinges.back();
            t.hinges.pop_back();
        }
        // What stays up has to do it with fewer nails than before.
        weighSoon(ti);
        for (size_t i = 0; i < w.pieces.size(); ++i) {
            Piece& p = w.pieces[i];
            if (p.lump != kPlanted) continue;
            p.kick = Vec3();
            // A splinter still on its nail is scenery like the rest.
            bool stands = p.def >= 0;
            for (const Shape& o : t.shapes) stands |= o.piece == (int)i;
            if (!stands) plant(ti, (int)i);
        }
    }
    hang(ti);
}

void BreakWorld::weighSoon(int ti, bool fresh) {
    Thing& t = m_things[(size_t)ti];
    t.fresh = fresh;
    if (t.asked || !t.planted) return;
    t.asked = true;
    m_asked.push_back(ti);
}

// ===================================================================== a blow
// Only what is awake: the world wakes a sleeper the step before anything gets
// to it.
void BreakWorld::listUnits() {
    if (m_listed) return;
    m_units.clear();
    m_listed = true;
    RigidSet& rs = m_world->rigids();
    const float dt = m_world->stepDt;
    for (int i = 0; i < rs.bodyCount(); ++i) {
        const RigidBody& b = rs.body(i);
        if (!b.alive || !b.awake) continue;
        Unit u;
        u.lump = i < (int)m_ofBody.size() ? m_ofBody[(size_t)i] : -1;
        if (u.lump >= 0) {
            const Lump& l = m_lumps[(size_t)u.lump];
            if (l.bodies[0] != i) continue;
            Vec3 w;
            velocity(u.lump, u.v, w);
            const Vec3 c = l.P + rotate(l.R, (l.lo + l.hi) * 0.5f);
            u.im = 1.0f / l.m.mass;
            u.rim = length(w) * l.reach;
            u.speed = length(u.v) + u.rim;
            const Vec3 r = absRot(l.R, (l.hi - l.lo) * 0.5f) + Vec3(u.speed * dt * 1.3f + 0.01f);
            u.lo = c - r;
            u.hi = c + r;
        } else {
            u.body = i;
            const Vec3 h = b.shape == RigidShapeKind::Sphere ? Vec3(b.radius)
                         : b.shape == RigidShapeKind::Capsule ? absRot(b.q, Vec3(0, b.half.y, 0)) + Vec3(b.radius) : absRot(b.q, b.half);
            u.im = b.invMass > 0.0f ? b.invMass : 1.0f / moverMass(i);
            u.v = b.v;
            u.rim = length(b.w) * length(h);
            u.speed = length(b.v) + u.rim;
            const Vec3 r = h + Vec3(u.speed * dt * 1.3f + 0.01f);
            u.lo = b.x - r;
            u.hi = b.x + r;
        }
        m_units.push_back(u);
    }
    std::sort(m_units.begin(), m_units.end(), [](const Unit& a, const Unit& b) { return a.lo.x < b.lo.x; });
}

int BreakWorld::sideOf(int unit, const Vec3& P, const Quat& R) {
    for (size_t i = 2; i < m_sides.size(); ++i) if (m_sides[i].unit == unit) return (int)i;
    if ((int)m_sides.size() >= kSides) return -1;
    const Unit& u = m_units[(size_t)unit];
    const Quat iR = conjugate(R);
    Side s;
    s.unit = unit;
    if (u.lump >= 0) {
        const Lump& l = m_lumps[(size_t)u.lump];
        velocity(u.lump, s.v, s.w);
        s.x = rotate(iR, l.P + rotate(l.R, l.m.com) - P);
        s.im = 1.0f / l.m.mass;
        inverseRows(Vec3(1.0f / l.I.x, 1.0f / l.I.y, 1.0f / l.I.z), normalize(iR * l.R * l.axes), s.ii);
        s.k = crush((PhysMat)m_world->rigids().body(l.bodies[0]).material);
    } else {
        const RigidBody& b = m_world->rigids().body(u.body);
        s.v = b.v;
        s.w = b.w;
        s.x = rotate(iR, b.x - P);
        s.im = b.invMass > 0.0f ? b.invMass : 1.0f / moverMass(u.body);
        if (b.invMass > 0.0f) inverseRows(b.invI, normalize(iR * b.q), s.ii);
        s.k = crush((PhysMat)b.material);
        // Somebody walking is as soft as a boxer's glove, not as his capsule.
        if (b.invMass <= 0.0f && s.im > 1.0f / 200.0f) s.k = std::min(s.k, 3.0e4f);
    }
    s.v = rotate(iR, s.v);
    s.w = rotate(iR, s.w);
    m_sides.push_back(s);
    return (int)m_sides.size() - 1;
}

void BreakWorld::pieceGeos(const Thing& t, const Piece& p, std::vector<Geo>& out) const {
    if (p.def < 0) {
        Geo g;
        g.box = boxPose(p.c, p.q, p.half);
        out.push_back(g);
        return;
    }
    for (const PropShape& s : m_kinds[(size_t)t.kind]->def.pieces[(size_t)p.def].shapes) {
        Geo g;
        if (s.kind == PropShapeKind::Sphere || s.kind == PropShapeKind::Capsule) {
            const Vec3 e = s.kind == PropShapeKind::Capsule ? rotate(s.q, Vec3(0, s.half.y, 0)) : Vec3();
            g.cap = true;
            g.a0 = s.c - e; g.a1 = s.c + e; g.r = s.radius;
        } else {
            Vec3 c, h;
            Quat q;
            propShapeBox(s, c, q, h);
            g.box = boxPose(c, q, h);
        }
        out.push_back(g);
    }
}

void BreakWorld::Geo::bounds(Vec3& lo, Vec3& hi) const {
    if (cap) { lo = minV(a0, a1) - Vec3(r); hi = maxV(a0, a1) + Vec3(r); return; }
    Vec3 e;
    for (int k = 0; k < 3; ++k) e += Vec3(std::fabs(box.ax[k].x), std::fabs(box.ax[k].y), std::fabs(box.ax[k].z)) * box.h[k];
    lo = box.c - e;
    hi = box.c + e;
}

// Every pair of shapes of the two; s pushes o. Points that will not meet
// within the step are left out.
void BreakWorld::meetTouch(int s, int o, int piece, const Geo* a, int na, const Geo* b, int nb, float dt, float mu) {
    const Side S = m_sides[(size_t)s], O = m_sides[(size_t)o];
    const float margin = 0.005f + (length(S.v - O.v) + (length(S.w) + length(O.w)) * 1.0f) * dt * 1.3f;
    // A panel is dozens of boards, and all but one or two are nowhere near.
    Vec3 all0(1e30f), all1(-1e30f);
    for (int j = 0; j < nb; ++j) {
        Vec3 lo, hi;
        b[j].bounds(lo, hi);
        all0 = minV(all0, lo - Vec3(margin));
        all1 = maxV(all1, hi + Vec3(margin));
    }
    for (int i = 0; i < na; ++i) {
        Vec3 lo, hi;
        a[i].bounds(lo, hi);
        if (apart(lo, hi, all0, all1)) continue;
        for (int j = 0; j < nb; ++j) {
            Vec3 n[4], pa[4], pb[4];
            int k = 0;
            const Geo& A = a[i];
            const Geo& B = b[j];
            if (nb > 1) {
                Vec3 blo, bhi;
                B.bounds(blo, bhi);
                if (apart(lo - Vec3(margin), hi + Vec3(margin), blo, bhi)) continue;
            }
            if (!A.cap && !B.cap) {
                k = collideBoxBox(A.box, B.box, margin, n[0], pa, pb);
                n[1] = n[2] = n[3] = n[0];
            } else if (A.cap && B.cap) k = collideCapsuleCapsule(A.a0, A.a1, A.r, B.a0, B.a1, B.r, margin, n, pa, pb);
            else if (A.cap) k = collideCapsuleBox(A.a0, A.a1, A.r, B.box, margin, n, pa, pb);
            else {
                k = collideCapsuleBox(B.a0, B.a1, B.r, A.box, margin, n, pb, pa);
                for (int q = 0; q < k; ++q) n[q] = n[q] * -1.0f;
            }
            for (int q = 0; q < k && (int)m_touch.size() < kTouches; ++q) {
                Touch t;
                t.s = s; t.o = o; t.piece = piece; t.mu = mu;
                t.at = (pa[q] + pb[q]) * 0.5f;
                t.n = n[q] * -1.0f;
                const float close = dot(S.v + cross(S.w, t.at - S.x) - O.v - cross(O.w, t.at - O.x), t.n);
                if (dot(pa[q] - pb[q], n[q]) > std::max(close, 0.0f) * dt * 1.25f + 0.004f) continue;
                m_touch.push_back(t);
            }
        }
    }
}

// J two of them can have to spare for each other, at the most.
float BreakWorld::energy(const Unit& a, const Unit& b) { return 0.5f * sq(length(a.v - b.v) + a.rim + b.rim) / (a.im + b.im); }

bool BreakWorld::gather(const Target& g, Mode mode, float dt) {
    const Thing& t = m_things[(size_t)g.thing];
    const Built& w = built(t);
    const bool loose = g.lump >= 0;
    Vec3 P = t.pos, lo = t.lo, hi = t.hi;
    Quat R = t.rot;
    m_sides.clear();
    m_touch.clear();
    m_sides.emplace_back();                             // the scenery
    m_sides.emplace_back();                             // the target
    if (loose) {
        const Lump& l = m_lumps[(size_t)g.lump];
        P = l.P;
        R = l.R;
        Side& s = m_sides[1];
        velocity(g.lump, s.v, s.w);
        const Quat iR = conjugate(R);
        const Vec3 c = P + rotate(R, (l.lo + l.hi) * 0.5f), r = absRot(R, (l.hi - l.lo) * 0.5f) + Vec3((length(s.v) + length(s.w) * l.reach) * dt * 1.3f + 0.01f);
        lo = c - r;
        hi = c + r;
        s.v = rotate(iR, s.v);
        s.w = rotate(iR, s.w);
        s.x = l.m.com;
        s.im = 1.0f / l.m.mass;
        inverseRows(Vec3(1.0f / l.I.x, 1.0f / l.I.y, 1.0f / l.I.z), l.axes, s.ii);
    }
    const Quat iR = conjugate(R);
    listUnits();

    const int np = loose ? (int)m_lumps[(size_t)g.lump].pieces.size() : (int)w.pieces.size();
    auto pieceAt = [&](int k) { return loose ? m_lumps[(size_t)g.lump].pieces[(size_t)k] : k; };
    // One of the others against every piece it could reach.
    auto against = [&](int side, const Vec3& wlo, const Vec3& whi) {
        const Vec3 c = rotate(iR, (wlo + whi) * 0.5f - P), e = absRot(iR, (whi - wlo) * 0.5f);
        for (int k = 0; k < np; ++k) {
            const int pi = pieceAt(k);
            const Piece& p = w.pieces[(size_t)pi];
            if ((t.own ? p.lump : g.lump) != g.lump || apart(p.lo, p.hi, c - e, c + e)) continue;
            m_gb.clear();
            pieceGeos(t, p, m_gb);
            meetTouch(side, 1, pi, m_ga.data(), (int)m_ga.size(), m_gb.data(), (int)m_gb.size(), dt, 0.45f);
        }
    };
    auto geosOf = [&](int unit, std::vector<Geo>& out) {
        out.clear();
        const Unit& u = m_units[(size_t)unit];
        if (u.lump >= 0) for (int b : m_lumps[(size_t)u.lump].bodies) bodyGeos(b, P, R, out);
        else bodyGeos(u.body, P, R, out);
    };

    for (size_t i = 0; i < m_given.size(); ++i) {
        const Given& a = m_given[i];
        if (a.point && (a.piece < 0 || (t.own ? w.pieces[(size_t)a.piece].lump : g.lump) != g.lump)) continue;
        if ((int)m_sides.size() >= kSides + (int)m_given.size()) break;
        Side s;
        s.given = (int)i;
        s.im = 1.0f / a.m.mass;
        s.v = rotate(iR, a.m.v);
        s.w = rotate(iR, a.m.w);
        s.x = rotate(iR, a.m.x - P);
        s.k = a.point ? a.m.inertia.x : crush(a.m.mat);
        if (!a.point) inverseRows(Vec3(1.0f / a.m.inertia.x, 1.0f / a.m.inertia.y, 1.0f / a.m.inertia.z), normalize(iR * a.m.q), s.ii);
        m_sides.push_back(s);
        const int si = (int)m_sides.size() - 1;
        if (a.point) {
            Touch h;
            h.s = si;
            h.piece = a.piece;
            h.at = rotate(iR, a.at - P);
            h.n = rotate(iR, a.dir);
            m_touch.push_back(h);
        } else {
            m_ga.clear();
            Geo b;
            b.box = boxPose(s.x + rotate(iR, rotate(a.m.q, a.m.c)), normalize(iR * a.m.q), a.m.half);
            m_ga.push_back(b);
            const Vec3 e = absRot(a.m.q, a.m.half) + Vec3((length(a.m.v) + length(a.m.w) * length(a.m.half)) * dt * 1.3f + 0.01f);
            const Vec3 c = a.m.x + rotate(a.m.q, a.m.c);
            against(si, c - e, c + e);
        }
    }
    // Those with the most in them first: in a heap of bricks there is no room
    // for all, and the one that must not be left out is the car.
    auto strongest = [&](const Vec3& nlo, const Vec3& nhi) {
        m_near.clear();
        for (int u = 0; u < (int)m_units.size(); ++u) {
            const Unit& a = m_units[(size_t)u];
            if (a.lo.x > nhi.x) break;
            if ((a.lump < 0 || a.lump != g.lump) && !apart(a.lo, a.hi, nlo, nhi)) m_near.push_back({ sq(a.speed) / a.im, u });
        }
        std::sort(m_near.begin(), m_near.end(), [](const std::pair<float, int>& a, const std::pair<float, int>& b) { return a.first > b.first || (a.first == b.first && a.second < b.second); });
    };
    strongest(lo, hi);
    for (const auto& near : m_near) {
        if ((int)m_sides.size() >= kFront + (int)m_given.size()) break;
        const int u = near.second;
        const Unit& a = m_units[(size_t)u];
        geosOf(u, m_ga);
        const size_t had = m_touch.size();
        const int s = sideOf(u, P, R);
        if (s < 0) break;
        against(s, a.lo, a.hi);
        if (m_touch.size() == had && s == (int)m_sides.size() - 1) m_sides.pop_back();
    }
    const bool met = !m_touch.empty();
    if (mode == Mode::Blow && !met && !loose) return false;
    const float least = loose ? m_lumps[(size_t)g.lump].least : m_kinds[(size_t)t.kind]->least * (t.own ? 0.3f : 1.0f);
    // Who is behind those: a car pushing a board pushing a rail.
    const bool plain = mode == Mode::Blow && np == 1;    // one board by itself: what is behind the car does not matter
    for (size_t i = 2; !plain && i < m_sides.size() && (int)m_sides.size() < kSides; ++i) {
        const int ui = m_sides[i].unit;
        if (ui < 0) continue;
        const Vec3 ulo = m_units[(size_t)ui].lo, uhi = m_units[(size_t)ui].hi;
        strongest(ulo, uhi);
        geosOf(ui, m_gb);
        for (const auto& near : m_near) {
            const int u = near.second;
            if (u == ui) continue;
            if (mode == Mode::Blow && energy(m_units[(size_t)u], m_units[(size_t)ui]) < least) continue;
            bool earlier = false;
            for (size_t k = 2; k < i; ++k) earlier |= m_sides[k].unit == u;
            if (earlier) continue;
            const size_t had = m_touch.size();
            const int s = sideOf(u, P, R);
            if (s < 0) break;
            geosOf(u, m_ga);
            meetTouch(s, (int)i, -1, m_ga.data(), (int)m_ga.size(), m_gb.data(), (int)m_gb.size(), dt, 0.45f);
            if (m_touch.size() == had && s == (int)m_sides.size() - 1) m_sides.pop_back();
        }
    }
    if (!loose && mode != Mode::Weight) return met;

    // What it hangs by, or what hangs on it.
    for (const Hinge& h : t.hinges) {
        const bool here = h.la == g.lump, there = h.lb == g.lump;
        if (!here && !there) continue;
        const Bond& b = w.bonds[(size_t)h.bond];
        const int other = here ? h.lb : h.la;
        int s = 0;
        if (other >= 0) {
            s = -1;
            for (int u = 0; u < (int)m_units.size(); ++u) if (m_units[(size_t)u].lump == other) { s = sideOf(u, P, R); break; }
            if (s < 0) continue;
        }
        for (int k = 0; k < 3 && (int)m_touch.size() < kTouches; ++k) {
            Touch c;
            c.s = s;
            c.piece = w.pieces[(size_t)b.a].lump == g.lump ? b.a : b.b;
            c.both = true;
            c.mu = 0.0f;
            c.at = b.at;
            c.n = unit3(k);
            m_touch.push_back(c);
        }
    }
    if (!loose) return !m_touch.empty() || mode == Mode::Weight;

    // What it is thrown against or stands on.
    m_found.clear();
    m_static->query(lo, hi, m_found);
    for (int si : m_found) {
        const StaticShape& s = m_static->shape(si);
        const Vec3 c = rotate(iR, (s.lo + s.hi) * 0.5f - P), e = absRot(iR, (s.hi - s.lo) * 0.5f);
        m_ga.clear();
        Geo a;
        Vec3 tri[3];
        const bool flat = s.kind == StaticKind::Tri;
        if (flat) { tri[0] = rotate(iR, s.c - P); tri[1] = rotate(iR, s.h - P); tri[2] = rotate(iR, s.t - P); }
        else if (s.kind == StaticKind::Capsule) { a.cap = true; a.a0 = rotate(iR, s.c - P); a.a1 = rotate(iR, s.h - P); a.r = s.r; }
        else a.box = boxPose(rotate(iR, s.c - P), normalize(s.kind == StaticKind::OBox ? iR * s.q : iR), s.h);
        m_ga.push_back(a);
        const float room = (length(m_sides[1].v) + length(m_sides[1].w) * m_lumps[(size_t)g.lump].reach) * dt * 1.3f + 0.005f;
        for (int k = 0; k < np; ++k) {
            const int pi = pieceAt(k);
            const Piece& p = w.pieces[(size_t)pi];
            if (apart(p.lo - Vec3(room), p.hi + Vec3(room), c - e, c + e)) continue;
            m_gb.clear();
            pieceGeos(t, p, m_gb);
            if (!flat) { meetTouch(0, 1, pi, m_ga.data(), 1, m_gb.data(), (int)m_gb.size(), dt, 0.5f); continue; }
            for (const Geo& b : m_gb) {
                Vec3 n[4], pa[4], pb[4];
                int cnt;
                if (b.cap) cnt = collideCapsuleTri(b.a0, b.a1, b.r, tri, s.r, room, n, pa, pb);
                else { cnt = collideBoxTri(b.box, tri, s.r, room, n[0], pa, pb); n[1] = n[2] = n[3] = n[0]; }
                for (int q = 0; q < cnt && (int)m_touch.size() < kTouches; ++q) {
                    Touch h;
                    h.piece = pi;
                    h.at = (pa[q] + pb[q]) * 0.5f;
                    h.n = n[q];
                    m_touch.push_back(h);
                }
            }
        }
    }
    if (m_static->hasGround()) {
        const Vec3 up = rotate(iR, Vec3(0, 1, 0));
        const Side& T = m_sides[1];
        for (int k = 0; k < np; ++k) {
            const int pi = pieceAt(k);
            const Piece& p = w.pieces[(size_t)pi];
            const Vec3 mid = P + rotate(R, (p.lo + p.hi) * 0.5f);
            const float r = length(p.hi - p.lo) * 0.5f + length(T.v) * dt * 1.3f + 0.02f;
            if (mid.y - r > m_static->groundAt(mid.x, mid.z)) continue;
            m_gb.clear();
            pieceGeos(t, p, m_gb);
            for (const Geo& b : m_gb) {
                const int corners = b.cap ? 2 : 8;
                for (int c = 0; c < corners && (int)m_touch.size() < kTouches; ++c) {
                    const Vec3 at = b.cap ? (c ? b.a1 : b.a0) - up * b.r
                                          : b.box.c + b.box.ax[0] * (c & 1 ? b.box.h[0] : -b.box.h[0]) +
                                            b.box.ax[1] * (c & 2 ? b.box.h[1] : -b.box.h[1]) + b.box.ax[2] * (c & 4 ? b.box.h[2] : -b.box.h[2]);
                    const Vec3 world = P + rotate(R, at);
                    const float gap = world.y - m_static->groundAt(world.x, world.z);
                    const float close = -dot(T.v + cross(T.w, at - T.x), up);
                    if (gap > std::max(close, 0.0f) * dt * 1.25f + 0.004f) continue;
                    Touch h;
                    h.piece = pi;
                    h.at = at;
                    h.n = up;
                    m_touch.push_back(h);
                }
            }
        }
    }
    return !m_touch.empty();
}

// One inelastic collision of everything that touches. First without the
// target - a board and the car behind it are one by the time they reach the
// rail - and then with it. What is left to break things with is the energy
// the second part alone would eat.
float BreakWorld::collide(const Target& g, float dt, float enough, bool again) {
    const Mode mode = g.mode;
    if (mode == Mode::Weight) {
        // The same sums give a steady load: everything falls for one step, and
        // what it takes to stop that, over the step, is the force.
        const Quat R = g.lump >= 0 ? m_lumps[(size_t)g.lump].R : m_things[(size_t)g.thing].rot;
        const Vec3 fall = rotate(conjugate(R), m_world->gravity) * dt;
        for (Side& s : m_sides) { s.w = Vec3(); s.v = s.im > 0.0f ? fall : Vec3(); }
    }
    for (Side& s : m_sides) { s.v0 = s.v; s.w0 = s.w; }
    for (Touch& t : m_touch) {
        const Side& a = m_sides[(size_t)t.s];
        const Side& b = m_sides[(size_t)t.o];
        t.t1 = normalize(cross(std::fabs(t.n.x) < 0.7f ? Vec3(1, 0, 0) : Vec3(0, 1, 0), t.n));
        t.t2 = cross(t.n, t.t1);
        for (int k = 0; k < 3; ++k) {
            const Vec3& d = k == 0 ? t.n : k == 1 ? t.t1 : t.t2;
            Touch::Row& r = t.row[k];
            r.la = cross(t.at - a.x, d);
            r.lb = cross(t.at - b.x, d);
            r.sa = mulRows(a.ii, r.la);
            r.sb = mulRows(b.ii, r.lb);
            const float i = a.im + b.im + dot(r.la, r.sa) + dot(r.lb, r.sb);
            r.m = i > 0.0f ? 1.0f / i : 0.0f;
        }
        t.jn = t.j1 = t.j2 = 0.0f;
    }
    // One direction of one touch; what it changed the impulse by.
    auto one = [&](Touch& t, int k, const Vec3& d, float& j, float lo, float hi) {
        Side& a = m_sides[(size_t)t.s];
        Side& b = m_sides[(size_t)t.o];
        const Touch::Row& r = t.row[k];
        const float want = clampf(j + (dot(a.v - b.v, d) + dot(a.w, r.la) - dot(b.w, r.lb)) * r.m, lo, hi), p = want - j;
        j = want;
        a.v -= d * (p * a.im);
        a.w -= r.sa * p;
        b.v += d * (p * b.im);
        b.w += r.sb * p;
        return std::fabs(p);
    };
    auto pass = [&](Touch& t) {
        const float c = one(t, 0, t.n, t.jn, t.both ? -1e30f : 0.0f, 1e30f);
        const float cap = t.mu * t.jn;
        if (cap > 0.0f || t.j1 != 0.0f || t.j2 != 0.0f) {
            one(t, 1, t.t1, t.j1, -cap, cap);
            one(t, 2, t.t2, t.j2, -cap, cap);
        }
        return c;
    };
    if (mode != Mode::Weight) {
        bool chain = false;
        for (const Touch& t : m_touch) chain |= t.o != 1;
        for (int it = 0; it < (chain ? 14 : 0); ++it) {
            float moved = 0.0f, all = 0.0f;
            for (Touch& t : m_touch) if (t.o != 1) { moved += pass(t); all += std::fabs(t.jn); }
            if (moved <= 0.02f * all) break;
        }
    }
    for (Side& s : m_sides) { s.v1 = s.v; s.w1 = s.w; }
    float most = 0.0f;                                  // each touch by itself
    for (Touch& t : m_touch) {
        const Side& a = m_sides[(size_t)t.s];
        const Side& b = m_sides[(size_t)t.o];
        t.v = dot(a.v - b.v, t.n) + dot(a.w, t.row[0].la) - dot(b.w, t.row[0].lb);
        if (t.o != 1) t.jn = t.j1 = t.j2 = 0.0f;
        else most += 0.5f * t.row[0].m * sq(t.both ? t.v : std::max(t.v, 0.0f));
    }
    if (mode != Mode::Weight && 2.0f * most < enough) return 0.0f;
    // One after another they would not share alike: the first of four corners
    // takes it all and the last what is left. So all at once to begin with,
    // each its part; from there the rounds below have little to move. And not
    // quite the same part, for no floor and no board is flat to a millimetre.
    int all_ = 0;
    for (size_t i = 0; i < m_touch.size(); ++i) {
        Touch& t = m_touch[i];
        all_ += t.o == 1;
        t.part = 0.7f + 0.6f * (float)(mix((uint32_t)i * 131u + (uint32_t)(t.piece + 1)) >> 24) / 255.0f;
    }
    for (int it = 0; it < (all_ > 1 ? (again ? 6 : 16) : 0); ++it) {
        for (Touch& t : m_touch) {
            if (t.o != 1) continue;
            const Side& a = m_sides[(size_t)t.s];
            const Side& b = m_sides[(size_t)t.o];
            const float want = t.jn + (dot(a.v - b.v, t.n) + dot(a.w, t.row[0].la) - dot(b.w, t.row[0].lb)) * t.row[0].m / (float)all_;
            t.dj = (t.both ? want - t.jn : std::max(want, 0.0f) - t.jn) * t.part;
        }
        for (Touch& t : m_touch) {
            if (t.o != 1) continue;
            Side& a = m_sides[(size_t)t.s];
            Side& b = m_sides[(size_t)t.o];
            t.jn += t.dj;
            a.v -= t.n * (t.dj * a.im);
            a.w -= t.row[0].sa * t.dj;
            b.v += t.n * (t.dj * b.im);
            b.w += t.row[0].sb * t.dj;
        }
    }
    const int rounds = mode == Mode::Weight ? 80 : 16;
    for (int it = 0; it < rounds; ++it) {
        float moved = 0.0f, all = 0.0f;
        for (Touch& t : m_touch) { moved += pass(t); all += std::fabs(t.jn); }
        if (moved < 5.0e-3f * all) break;
    }
    float e = 0.0f;
    for (const Touch& t : m_touch) if (t.o == 1) e += 0.5f * t.jn * t.v;
    return std::max(e, 0.0f);
}

// How a piece itself stands the load on it: bent as a beam, pressed through as
// a plate, or split between two jaws.
void BreakWorld::weakPiece(const Piece& p, int node, bool moves, const Vec3& a, const Vec3& al, Weak& best, float& give) const {
    if (!p.one || p.tiny || p.cracked) return;
    const BreakStyle style = shatterStyle(p.half, p.mat);
    if (style == BreakStyle::None || style == BreakStyle::Tear) return;
    const PhysMaterial& m = physMaterial(p.mat);
    const float strength = m.strength * p.left;
    const float h[3] = { p.half.x, p.half.y, p.half.z };
    int L = 0, D = 0;
    for (int i = 1; i < 3; ++i) { if (h[i] > h[L]) L = i; if (h[i] <= h[D]) D = i; }
    const int B = 3 - L - D;
    const Vec3 e = rotate(p.q, unit3(L)), eb = rotate(p.q, unit3(B)), ed = rotate(p.q, unit3(D));

    // What presses on it from outside, as one push.
    Vec3 pressed, where;
    float load = 0.0f;
    for (const Touch& t : m_touch) {
        if (t.o != 1 || t.piece < 0 || m_nodeOf[(size_t)t.piece] != node || t.both) continue;
        pressed += t.n * t.jn;
        where += t.at * t.jn;
        load += t.jn;
    }
    if (load > 0.0f) where = where / load;

    if (style == BreakStyle::Shatter || style == BreakStyle::Dice) {
        const float f = std::fabs(dot(pressed, ed)), t = 2.0f * h[D];
        if (f <= 0.0f) return;
        // A push on one spot of a plate held round its edge (Roark): the
        // stress under it is about twice the force over the thickness squared.
        const float s = strength * t * t / (2.1f * f);
        give += f * f * 0.127f * sq(2.0f * h[B]) / (young(style) * t * t * t);
        if (s < best.s) {
            best = Weak();
            best.s = s;
            best.piece = 0;
            best.at = where;
            best.dir = normalizeSafe(pressed, ed);
            best.need = 4.0f * h[B] * t * m.breakEnergy;
        }
        return;
    }
    if (style == BreakStyle::Crumble && load > 0.0f) {
        // Squeezed between the blow and what holds it, a block splits along
        // the line of the blow: the load over the smallest face that line lies in.
        const Vec3 d = normalizeSafe(pressed, ed);
        const float f = length(pressed);
        const float along[3] = { std::fabs(dot(d, rotate(p.q, unit3(0)))), std::fabs(dot(d, rotate(p.q, unit3(1)))), std::fabs(dot(d, rotate(p.q, unit3(2)))) };
        int k = 0;
        for (int i = 1; i < 3; ++i) if (along[i] > along[k]) k = i;
        const float face = 4.0f * h[k] * std::min(h[(k + 1) % 3], h[(k + 2) % 3]);
        const float s = strength * 1.57f * face / std::max(f, 1.0e-9f);
        if (s < best.s) {
            best = Weak();
            best.s = s;
            best.piece = 0;
            best.at = where;
            best.dir = d;
            best.need = face * m.breakEnergy;
        }
    }

    // As a beam: everything that acts on it, sorted along it, and the moment
    // in each cut from what is on one side of it.
    struct Pt { float s; Vec3 p, f, m; };
    Pt pt[72];
    int n = 0;
    float lo = 1e30f, hi = -1e30f;
    for (int i = m_loadOf[(size_t)node]; i >= 0 && n < 64; i = m_loads[(size_t)i].next) {
        const Load& l = m_loads[(size_t)i];
        const Vec3 r = l.p - p.c;
        pt[n++] = { clampf(dot(r, e), -h[L], h[L]), r, l.f, l.m };
        lo = std::min(lo, pt[n - 1].s);
        hi = std::max(hi, pt[n - 1].s);
    }
    if (moves)
        for (int k = 0; k < 6; ++k) {                   // its own weight in the shake, spread along it
            const float s = h[L] * (((float)k + 0.5f) / 3.0f - 1.0f);
            const Vec3 r = e * s + (p.m.com - p.c);
            pt[n++] = { s, r, (a + cross(al, p.c + r - p.m.com)) * (-p.m.mass / 6.0f), Vec3() };
        }
    if (n < 2) return;
    std::sort(pt, pt + n, [](const Pt& x, const Pt& y) { return x.s < y.s; });
    const float wb = 2.0f * h[B] * 4.0f * h[D] * h[D] / 6.0f, wd = 2.0f * h[D] * 4.0f * h[B] * h[B] / 6.0f, area = 4.0f * h[B] * h[D];
    Vec3 F, M;                                          // of what is to the left, about the middle
    float worst = 0.0f, at = 0.0f;
    const float edge = h[L] - std::max(0.03f, 1.5f * h[D]);
    for (int i = 0; i <= n; ++i) {
        const float s = i < n ? pt[i].s : h[L];
        if (i > 0 && std::fabs(s) < edge) {
            const Vec3 mo = M - cross(e * s, F);
            const float sig = std::fabs(dot(mo, eb)) / wb + std::fabs(dot(mo, ed)) / wd + std::max(-dot(F, e), 0.0f) / area;
            if (sig > worst) { worst = sig; at = s; }
        }
        if (i == n) break;
        F += pt[i].f;
        M += cross(pt[i].p, pt[i].f) + pt[i].m;
        if (std::fabs(s) < edge) {
            const Vec3 mo = M - cross(e * s, F);
            const float sig = std::fabs(dot(mo, eb)) / wb + std::fabs(dot(mo, ed)) / wd + std::max(-dot(F, e), 0.0f) / area;
            if (sig > worst) { worst = sig; at = s; }
        }
    }
    if (load > 0.0f && hi > lo) {
        const float span = hi - lo, I = 2.0f * h[B] * 8.0f * h[D] * h[D] * h[D] / 12.0f, f = std::fabs(dot(pressed, ed));
        give += f * f * span * span * span / (48.0f * young(style) * I);
    }
    if (worst <= 0.0f) return;
    const float s = strength / worst;
    if (s < best.s) {
        best = Weak();
        best.s = s;
        best.piece = 0;
        // Split where the load came from, or the thin way through.
        Vec3 dir = load > 0.0f ? normalizeSafe(pressed, ed) : ed;
        best.at = p.c + e * at - ed * (h[D] * signf(dot(dir, ed)));
        best.dir = dir;
        best.need = area * m.breakEnergy;
    }
}

float BreakWorld::settle(const Target& g, float share) {
    // The blow was worked out as if those behind had already leaned on those in
    // front, and they have not: against the speeds there are it may give
    // energy instead of taking it. No more of it than takes.
    double one = 0.0, two = 0.0;                        // J for a share k: one k + two k^2
    for (const Touch& t : m_touch) {
        const Side& s = m_sides[(size_t)t.s];
        const Side& o = m_sides[(size_t)t.o];
        const float J[3] = { t.jn, t.j1, t.j2 };
        for (int k = 0; k < 3; ++k) {
            if (J[k] == 0.0f) continue;
            const Vec3& d = k == 0 ? t.n : k == 1 ? t.t1 : t.t2;
            auto along = [&](const Vec3& v, const Vec3& w, const Vec3& vo, const Vec3& wo) { return dot(v - vo, d) + dot(w, t.row[k].la) - dot(wo, t.row[k].lb); };
            one -= J[k] * along(s.v0, s.w0, o.v0, o.w0);
            two -= 0.5 * J[k] * along(s.v - s.v1, s.w - s.w1, o.v - o.v1, o.w - o.w1);
        }
    }
    if (one >= 0.0) share = 0.0f;
    else if (two > 0.0) share = std::min(share, (float)(-one / two));
    const Quat R = g.lump >= 0 ? m_lumps[(size_t)g.lump].R : m_things[(size_t)g.thing].rot;
    RigidSet& rs = m_world->rigids();
    if (g.lump >= 0) {
        Vec3 v, w;
        velocity(g.lump, v, w);
        setVelocity(g.lump, v + rotate(R, m_sides[1].v - m_sides[1].v1) * share, w + rotate(R, m_sides[1].w - m_sides[1].w1) * share);
    }
    for (size_t i = 2; i < m_sides.size(); ++i) {
        const Side& s = m_sides[i];
        const Vec3 dv = rotate(R, s.v - s.v1) * share, dw = rotate(R, s.w - s.w1) * share;
        if (s.given >= 0) {
            m_given[(size_t)s.given].m.v += dv;
            m_given[(size_t)s.given].m.w += dw;
        } else if (m_units[(size_t)s.unit].lump >= 0) {
            Vec3 v, w;
            velocity(m_units[(size_t)s.unit].lump, v, w);
            setVelocity(m_units[(size_t)s.unit].lump, v + dv, w + dw);
        } else {
            RigidBody& b = rs.body(m_units[(size_t)s.unit].body);
            if (b.kinematic || b.invMass <= 0.0f) continue;
            if (!b.awake) rs.wakeGroup(b.group);
            b.v += dv;
            b.w += dw;
        }
    }
    return share;
}

uint32_t BreakWorld::idOf(int ti) const { return (m_things[(size_t)ti].gen << 16) | (uint32_t)(ti + 1); }

// Which bonds each piece has.
void BreakWorld::listBonds(const Built& w) {
    const size_t np = w.pieces.size();
    m_bondAt.assign(np + 1, 0);
    for (const Bond& b : w.bonds)
        if (b.state != Broken) { m_bondAt[(size_t)b.a + 1]++; if (b.b >= 0) m_bondAt[(size_t)b.b + 1]++; }
    for (size_t i = 0; i < np; ++i) m_bondAt[i + 1] += m_bondAt[i];
    m_bondList.resize((size_t)m_bondAt[np]);
    m_nodeOf.assign(m_bondAt.begin(), m_bondAt.end());
    for (size_t k = 0; k < w.bonds.size(); ++k) {
        const Bond& b = w.bonds[k];
        if (b.state == Broken) continue;
        m_bondList[(size_t)m_nodeOf[(size_t)b.a]++] = (int)k;
        if (b.b >= 0) m_bondList[(size_t)m_nodeOf[(size_t)b.b]++] = (int)k;
    }
}

// The pieces the load goes through, from where it lands outwards. The far end
// of a long fence is taken as standing still.
void BreakWorld::pickNodes(Job& j) {
    const Built& w = *j.w;
    const int np = (int)w.pieces.size(), most = !j.blow ? kWindowAll : j.fast <= 0.0f ? kWindow : kWindowAt;
    m_nodeOf.assign((size_t)np, -1);
    m_nodes.clear();
    auto take = [&](int p) {
        if (p < 0 || m_nodeOf[(size_t)p] >= 0 || !here(j, p) || (int)m_nodes.size() >= most) return;
        m_nodeOf[(size_t)p] = (int)m_nodes.size();
        m_nodes.push_back(p);
    };
    auto spread = [&](size_t from) {
        for (size_t k = from; k < m_nodes.size(); ++k) {
            const int p = m_nodes[k];
            for (int i = m_bondAt[(size_t)p]; i < m_bondAt[(size_t)p + 1]; ++i) {
                const Bond& b = w.bonds[(size_t)m_bondList[(size_t)i]];
                take(b.a == p ? b.b : b.a);
            }
        }
    };
    const int sore = m_things[(size_t)j.g.thing].sore;
    if (!m_extra.empty()) take(sore);                   // pull() put it there: what the rope is on
    for (const Touch& c : m_touch) if (c.o == 1 && c.piece >= 0 && c.jn != 0.0f) take(c.piece);
    if (!j.blow && sore < np) take(sore);
    spread(0);
    if (!j.blow) for (int p = 0; p < np; ++p) { const size_t had = m_nodes.size(); take(p); spread(had); }

    // The order is only a matter of what the sums cost. As found is good for a
    // wall, but boards on rails go first and the rails last: a board meets
    // nothing but its rails, and so leaves nothing between itself and the rest.
    const int nn = (int)m_nodes.size();
    j.first = 0;
    if (nn < 6) return;
    const int start = m_nodes[0];
    uint16_t deg[kWindowAll] = {};
    auto cost = [&]() {
        int first[kWindowAll], sum = 0;
        for (int k = 0; k < nn; ++k) {
            first[k] = k;
            const int p = m_nodes[(size_t)k];
            for (int i = m_bondAt[(size_t)p]; i < m_bondAt[(size_t)p + 1]; ++i) {
                const Bond& b = w.bonds[(size_t)m_bondList[(size_t)i]];
                const int o = b.a == p ? b.b : b.a, on = o >= 0 ? m_nodeOf[(size_t)o] : -1;
                if (on >= 0) { first[k] = std::min(first[k], on); ++deg[k]; }
            }
            for (int i = first[k]; i <= k; ++i) sum += i - std::max(first[k], first[i]) + 1;
        }
        return sum;
    };
    const int found = cost();
    int by[kWindowAll];
    for (int k = 0; k < nn; ++k) by[k] = deg[k] * kWindowAll + k;
    std::sort(by, by + nn);
    m_order.assign(m_nodes.begin(), m_nodes.end());
    auto put = [&](int k, int p) { m_nodes[(size_t)k] = p; m_nodeOf[(size_t)p] = k; };
    for (int k = 0; k < nn; ++k) put(k, m_order[(size_t)(by[k] % kWindowAll)]);
    if (cost() >= found) for (int k = 0; k < nn; ++k) put(k, m_order[(size_t)k]);
    j.first = m_nodeOf[(size_t)start];
}

void BreakWorld::addLoad(int node, const Vec3& at, const Vec3& f, const Vec3& mo) {
    Load l;
    l.p = at;
    l.f = f;
    l.m = mo;
    l.next = m_loadOf[(size_t)node];
    m_loadOf[(size_t)node] = (int)m_loads.size();
    m_loads.push_back(l);
}

// The load for a share of 1: what touches it, and its own inertia against
// being pushed as a whole.
void BreakWorld::loadNodes(Job& j, float dt) {
    const Built& w = *j.w;
    const int nn = (int)m_nodes.size();
    const float per = j.blow ? 1.0f : 1.0f / dt;
    m_f.assign((size_t)nn * 6, 0.0);
    m_loads.clear();
    m_loadOf.assign((size_t)nn, -1);
    auto put = [&](int node, const Vec3& at, const Vec3& f, const Vec3& mo) {
        const Vec3 m = cross(at - w.pieces[(size_t)m_nodes[(size_t)node]].m.com, f) + mo;
        double* o = &m_f[(size_t)node * 6];
        o[0] += f.x; o[1] += f.y; o[2] += f.z; o[3] += m.x; o[4] += m.y; o[5] += m.z;
    };
    Vec3 turn;
    j.sum = Vec3();
    float bySide[kSides * 2] = {};
    Vec3  lo(1e30f), hi(-1e30f);                        // round the spots it lands on
    for (const Touch& c : m_touch) {
        if (c.o != 1 || c.piece < 0) continue;
        const Vec3 f = (c.n * c.jn + c.t1 * c.j1 + c.t2 * c.j2) * per;
        j.sum += f;
        turn += cross(c.at - m_sides[1].x, f);
        const int node = m_nodeOf[(size_t)c.piece];
        if (node < 0) continue;
        put(node, c.at, f, Vec3());
        addLoad(node, c.at, f, Vec3());
        if (c.s < kSides * 2) bySide[c.s] += std::fabs(c.jn);
        if (c.s == 0 && c.jn > 0.0f) { lo = minV(lo, c.at); hi = maxV(hi, c.at); }
    }
    for (size_t i = 0; i + 1 < m_extra.size(); i += 2) {
        j.sum += m_extra[i];
        turn += cross(m_extra[i + 1] - m_sides[1].x, m_extra[i]);
        put(j.first, m_extra[i + 1], m_extra[i], Vec3());
        addLoad(j.first, m_extra[i + 1], m_extra[i], Vec3());
    }
    // J^2 / k: what the two surfaces themselves give.
    j.squeeze = 0.0f;
    for (size_t s = 0; s < m_sides.size() && s < (size_t)kSides * 2; ++s)
        j.squeeze += bySide[s] * bySide[s] * (1.0f / (s < 2 ? 2.0e7f : m_sides[s].k) + 1.0f / crush(w.pieces[(size_t)m_nodes[(size_t)j.first]].mat));
    const PhysMaterial& first = physMaterial(w.pieces[(size_t)m_nodes[(size_t)j.first]].mat);
    if (j.blow && bySide[0] > 0.0f && length(hi - lo) < 0.08f && (first.sound == MatSound::Wood || first.sound == MatSound::Cardboard)) {
        // On one corner it lands on next to nothing, and across the grain wood
        // is soft: a cube's corner pressed in by d is 2.6 d^2 wide there. As a
        // spring that takes the same energy: a crate from half a metre loses
        // two centimetres of its corner, and that is most of the fall.
        const float d = std::cbrt(3.0f * j.left / (2.6f * 0.1f * first.strength));
        j.squeeze += bySide[0] * bySide[0] * d * d / (2.0f * j.left);
    }
    j.acc = j.spin = Vec3();
    if (j.loose) {
        // Falling freely, its own weight bends nothing; held up, the push that
        // holds it is in `sum`, and this is the weight.
        j.acc = j.sum * m_sides[1].im;
        j.spin = mulRows(m_sides[1].ii, turn);
        for (int k = 0; k < nn; ++k) {
            const Piece& p = w.pieces[(size_t)m_nodes[(size_t)k]];
            put(k, p.m.com, (j.acc + cross(j.spin, p.m.com - m_sides[1].x)) * -p.m.mass, mulSym(p.m.I, p.m.P, j.spin) * -1.0f);
        }
    } else if (!j.blow) {
        const Vec3 pull = rotate(conjugate(j.R), m_world->gravity);
        for (int k = 0; k < nn; ++k) {
            const Piece& p = w.pieces[(size_t)m_nodes[(size_t)k]];
            put(k, p.m.com, pull * p.m.mass, Vec3());
            addLoad(k, p.m.com, pull * p.m.mass, Vec3());
        }
    }
    j.given = m_loads.size();
    m_loadHead.assign(m_loadOf.begin(), m_loadOf.end());
    j.root = -1;
    if (j.loose) {
        j.root = 0;
        for (int k = 1; k < nn; ++k)
            if (w.pieces[(size_t)m_nodes[(size_t)k]].m.mass > w.pieces[(size_t)m_nodes[(size_t)j.root]].m.mass) j.root = k;
    }
}

// How near a bond is to giving under this, 1 = there; whether it would only
// bend; what giving takes.
float BreakWorld::strain(const Bond& b, const NetForce& f, bool& bends, float& need) {
    const float press = std::max(-f.pull, 0.0f);
    // Pressed together, a joint opens later and slides later: mortar from
    // where one edge is no longer pressed, nails from where only the other is.
    const float bend = std::max(f.bend - press * std::sqrt(b.area) * (b.hangs ? 0.4f : 1.0f / 6.0f), 0.0f) / b.M + f.twist / b.W;
    const float r = std::sqrt(sq(std::max(f.pull, 0.0f) / b.T + bend) + sq(std::max(f.shear - 0.5f * press, 0.0f) / b.S)) / b.left;
    bends = b.hangs && b.state == Whole && bend > 0.6f * r * b.left;
    need = b.E * b.left * (bends ? 0.3f : b.state == Bent ? 0.7f : 1.0f);
    return r;
}

// Solves the net and finds what gives first.
BreakWorld::Weak BreakWorld::weakest(Job& j) {
    const Built& w = *j.w;
    const int nn = (int)m_nodes.size();
    m_links.clear();
    m_linkBond.clear();
    for (int k = 0; k < nn; ++k) {
        const int p = m_nodes[(size_t)k];
        for (int i = m_bondAt[(size_t)p]; i < m_bondAt[(size_t)p + 1]; ++i) {
            const int bi = m_bondList[(size_t)i];
            const Bond& b = w.bonds[(size_t)bi];
            // Bent and leading out of the lump, it is a joint: it is among
            // the touches, not the springs.
            if (b.state == Broken || (b.state == Bent && (b.b < 0 ? j.loose : !here(j, b.a) || !here(j, b.b)))) continue;
            const int other = b.a == p ? b.b : b.a;
            const int on = other >= 0 ? m_nodeOf[(size_t)other] : -1;
            if (on >= 0 && on < k) continue;            // done from the other end
            NetLink l;
            l.a = k;
            l.b = on;
            l.ra = b.at - w.pieces[(size_t)p].m.com;
            if (on >= 0) l.rb = b.at - w.pieces[(size_t)other].m.com;
            l.n = b.a == p ? b.n : b.n * -1.0f;
            l.kn = b.kn; l.kt = b.kt;
            if (b.state == Whole) { l.kb = b.kb; l.kw = b.kw; }
            m_links.push_back(l);
            m_linkBond.push_back(bi);
        }
    }
    m_rest.clear();
    if (j.quick > 0.0f)
        for (int k = 0; k < nn; ++k) {
            const SolidMass& m = w.pieces[(size_t)m_nodes[(size_t)k]].m;
            const double q = (double)j.quick * j.quick;
            for (double i : { m.mass, m.mass, m.mass, m.I.x, m.I.y, m.I.z }) m_rest.push_back(i * q);
        }
    m_net.build(nn, m_links.data(), (int)m_links.size(), m_rest.empty() ? j.root : -1, m_rest.empty() ? nullptr : m_rest.data());
    m_x = m_f;
    m_net.solve(m_x);
    j.C = j.squeeze;
    for (size_t i = 0; i < m_x.size(); ++i) j.C += m_x[i] * m_f[i];

    // Bonds first, then what the bonds do to the pieces.
    m_loads.resize(j.given);
    m_loadOf.assign(m_loadHead.begin(), m_loadHead.end());
    m_forces.resize(m_links.size());
    Weak best;
    for (size_t i = 0; i < m_links.size(); ++i) {
        const NetLink& l = m_links[i];
        const NetForce f = m_net.force(l, m_x);
        m_forces[i] = f;
        const Bond& b = w.bonds[(size_t)m_linkBond[i]];
        addLoad(l.a, b.at, f.f, f.m);
        if (l.b >= 0) addLoad(l.b, b.at, f.f * -1.0f, f.m * -1.0f);
        bool bends;
        float need;
        const float r = strain(b, f, bends, need);
        if (r * best.s > 1.0f) {
            best = Weak();
            best.s = 1.0f / r;
            best.link = (int)i;
            best.bends = bends;
            best.need = need;
        }
    }
    float give = 0.0f;
    for (int k = 0; k < nn; ++k) {
        const float was = best.s;
        const Piece& p = w.pieces[(size_t)m_nodes[(size_t)k]];
        Vec3 a = j.loose ? j.acc + cross(j.spin, p.m.com - m_sides[1].x) : Vec3(), al = j.spin;
        if (j.quick > 0.0f) {
            const double* x = &m_x[(size_t)k * 6];
            const float q = j.quick * j.quick;
            a += Vec3((float)x[0], (float)x[1], (float)x[2]) * q;
            al += Vec3((float)x[3], (float)x[4], (float)x[5]) * q;
        }
        weakPiece(p, k, j.loose || j.quick > 0.0f, a, al, best, give);
        if (best.s < was) best.piece = m_nodes[(size_t)k];
    }
    j.C += give;
    return best;
}

// Bonds that give, and those as good as gone with them: nails share alike.
void BreakWorld::giveBonds(Job& j, const Weak& weak) {
    Thing& t = m_things[(size_t)j.g.thing];
    Built& o = *t.own;
    for (size_t i = 0; i < m_links.size(); ++i) {
        Bond& b = o.bonds[(size_t)m_linkBond[i]];
        bool bends;
        float need;
        const float r = strain(b, m_forces[i], bends, need);
        if ((int)i != weak.link) {
            if (r * weak.s < 0.92f || (j.blow && need > j.left)) continue;
            if (j.blow) { j.left -= need; j.used += need; }
        }
        b.state = bends ? Bent : Broken;
        BreakEvent ev;
        ev.id = idOf(j.g.thing);
        ev.dir = j.dir;
        ev.energy = need;
        ev.kind = bends ? BreakEvent::BondBent : BreakEvent::BondBroke;
        ev.mat = o.pieces[(size_t)b.a].mat;
        ev.at = j.P + rotate(j.R, b.at);
        ev.size = b.area;
        events.push_back(ev);
        t.sore = here(j, b.a) ? b.a : b.b;
    }
}

// A piece that breaks itself. True if it came apart.
bool BreakWorld::givePiece(Job& j, const Weak& weak) {
    Thing& t = m_things[(size_t)j.g.thing];
    Built& o = *t.own;
    Cut c;
    c.piece = weak.piece;
    c.blow.at = weak.at;
    c.blow.dir = weak.dir;
    c.blow.energy = j.blow ? std::max(j.left, weak.need) : weak.need;
    c.blow.seed = mix(m_seed++ * 2654435761u + (uint32_t)weak.piece);
    c.blow.most = std::max(4, std::min(shardsMost, 2 * (pool - m_live) + 4));
    BreakEvent ev;
    ev.id = idOf(j.g.thing);
    ev.piece = weak.piece;
    ev.mat = o.pieces[(size_t)weak.piece].mat;
    ev.at = j.P + rotate(j.R, weak.at);
    ev.dir = j.dir;
    ev.energy = weak.need;
    ev.size = weak.need / std::max(physMaterial(ev.mat).breakEnergy, 1.0e-3f);
    const int first = cutPiece(o, c);
    if (first < 0) {
        if (!o.pieces[(size_t)weak.piece].cracked) { o.pieces[(size_t)weak.piece].one = false; return false; }
        ev.kind = BreakEvent::PieceCracked;
    } else {
        ev.kind = BreakEvent::PieceBroke;
        if (!j.loose) unplant(j.g.thing, weak.piece);
        t.sore = first;
    }
    t.cuts.push_back(c);
    events.push_back(ev);
    return first >= 0;
}

// Marks what no longer holds to the ground (or, of a loose lump, to its
// first piece). True if there is any that was not marked before.
bool BreakWorld::cameAway(const Job& j) {
    const Built& w = *j.w;
    const int np = (int)w.pieces.size();
    m_off.resize((size_t)np, 0);
    m_root.resize((size_t)np + 1);
    for (int i = 0; i <= np; ++i) m_root[(size_t)i] = i;
    auto top = [&](int i) { while (m_root[(size_t)i] != i) i = m_root[(size_t)i] = m_root[(size_t)m_root[(size_t)i]]; return i; };
    for (const Bond& b : w.bonds)
        if (b.state == Whole && w.pieces[(size_t)b.a].lump == j.g.lump) m_root[(size_t)top(b.a)] = top(b.b < 0 ? np : b.b);
    int main = np;
    if (j.loose) for (main = 0; w.pieces[(size_t)main].lump != j.g.lump; ++main) {}
    main = top(main);
    bool any = false;
    for (int p = 0; p < np; ++p) {
        if (w.pieces[(size_t)p].lump != j.g.lump || m_off[(size_t)p] || top(p) == main) continue;
        m_off[(size_t)p] = 1;
        any = true;
    }
    return any;
}

// Nothing lands perfectly flat. A degree of tilt is a centimetre over a crate,
// which at 10 m/s is a millisecond, longer than the blow itself: the lower edge
// has had it before the rest is there. Slow, it all comes down together.
void BreakWorld::firstEdge(uint32_t seed) {
    const Side& b = m_sides[1];
    Vec3 n;
    float fast = 0.0f;
    int count = 0;
    for (const Touch& t : m_touch) {
        if (t.s != 0 || t.o != 1 || t.both) continue;
        const float v = -dot(b.v + cross(b.w, t.at - b.x), t.n);
        if (v > fast) { fast = v; n = t.n; }
        ++count;
    }
    if (count < 2 || fast < 3.0f) return;
    const float a = TWO_PI * (float)(mix(seed * 7919u + 13u) >> 16) / 65536.0f;
    const Vec3 u = normalize(cross(std::fabs(n.x) < 0.7f ? Vec3(1, 0, 0) : Vec3(0, 1, 0), n)), d = u * std::cos(a) + cross(n, u) * std::sin(a);
    float low = 1e30f;
    for (const Touch& t : m_touch) if (t.s == 0 && t.o == 1 && !t.both) low = std::min(low, dot(t.at, d));
    const float wide = fast * 0.0005f / 0.017f;
    size_t keep = 0;
    for (const Touch& t : m_touch) if (t.s != 0 || t.o != 1 || t.both || dot(t.at, d) <= low + wide) m_touch[keep++] = t;
    m_touch.resize(keep);
}

bool BreakWorld::work(const Target& g, float dt) {
    Thing& t = m_things[(size_t)g.thing];
    Job j;
    j.g = g;
    j.loose = g.lump >= 0;
    j.blow = g.mode != Mode::Weight;
    if (!t.live || (j.loose ? (!m_lumps[(size_t)g.lump].live || m_lumps[(size_t)g.lump].serial != g.serial) : !t.planted)) return false;
    ++m_stats.works;
    if (!gather(g, g.mode, dt) && m_extra.empty()) return false;
    if (!j.loose && g.mode == Mode::Blow && m_given.empty()) {
        // It stood this a moment ago, and it is the same pieces that are asked
        // again and no harder. Any other piece is news: what is not looked at
        // here is a wall to whoever runs into it.
        uint32_t key = 1;
        for (const Touch& c : m_touch) if (c.o == 1 && c.piece >= 0) key += (uint32_t)(c.piece + 1) * 2654435761u ^ (uint32_t)c.s;
        Stood& s = t.stood;
        m_muted = s.key == key && m_tick - s.tick <= 6 && s.ask <= 1.2f * s.e;
        s.key = key;
        if (m_muted) {
            // What the game moves does not slow down for it, and so would
            // strike the same blow for as long as it stands there.
            bool by = true;
            for (size_t i = 2; i < m_sides.size(); ++i) by &= m_sides[i].unit >= 0 && m_units[(size_t)m_sides[i].unit].body >= 0 && m_world->rigids().body(m_units[(size_t)m_sides[i].unit].body).kinematic;
            if (by) s.tick = m_tick;
            return false;
        }
    }
    j.w = &built(t);
    j.own = t.own != nullptr;
    j.P = j.loose ? m_lumps[(size_t)g.lump].P : t.pos;
    j.R = j.loose ? m_lumps[(size_t)g.lump].R : t.rot;
    m_off.assign(j.w->pieces.size(), 0);
    if (j.blow && j.loose) firstEdge(m_lumps[(size_t)g.lump].serial);

    bool changed = false, apart_ = false, bent = false;
    // Once round for every time part of it comes away: the rest is still in
    // the way of what hit it.
    for (int turn = 0; turn < 24; ++turn) {
        // A pane that is only held by its film stretches, and does it again
        // the next time, until the film is through.
        auto stretch = [&]() {
            for (const Touch& c : m_touch) {
                if (c.o != 1 || c.piece < 0 || c.jn <= 0.0f || j.w->pieces[(size_t)c.piece].film <= 0.0f || m_off[(size_t)c.piece]) continue;
                Piece& p = mine(t).pieces[(size_t)c.piece];
                const float e = std::min(p.film, j.left);
                p.film -= e;
                j.left -= e;
                j.used += e;
            }
        };
        const float least = 0.9f * (j.loose ? m_lumps[(size_t)g.lump].least : m_kinds[(size_t)t.kind]->least * (t.own ? 0.3f : 1.0f));
        const float E0 = collide(g, dt, least, turn > 0 && j.quick > 0.0f);
        j.left = E0;
        j.used = 0.0f;
        if (j.blow && E0 < least) break;
        j.dir = Vec3();
        if (g.mode == Mode::LetGo) {
            // Too much at once to work out. Whatever is in the way lets go,
            // for what that costs.
            Built& o = mine(t);
            j.w = &o;
            for (const Touch& c : m_touch) {
                if (c.o != 1 || c.jn <= 0.0f) continue;
                for (Bond& b : o.bonds)
                    if (b.state != Broken && (b.a == c.piece || b.b == c.piece)) { j.used += b.E * b.left; b.state = Broken; changed = true; }
            }
            // It is not worked out what held, so it may not cost what a wall would.
            j.used = std::min(j.used, 0.3f * E0);
            settle(g, 1.0f - std::sqrt(1.0f - j.used / E0));
            apart_ = changed;
            break;
        }
        listBonds(*j.w);
        j.fast = 0.0f;
        if (j.blow && !j.loose) for (const Touch& c : m_touch) if (c.o == 1 && c.jn > 0.0f && m_sides[(size_t)c.s].im < kHeavy) j.fast = std::max(j.fast, c.v);
        if (j.fast < kFast) j.fast = 0.0f;
        pickNodes(j);
        if (m_nodes.empty()) break;
        // A push has time to go through all of it and finds the weakest nails
        // there are, those by the posts: a whole bay goes flat. What comes at
        // 50 km/h has them out in half a millisecond, and the rest has not
        // moved by then: it tears where it is hit, a board at a time.
        if (j.fast > 0.0f) {
            float by = 0.0f, on = 0.0f;                 // kg; a boot is stopped by a door, a car is not
            int last = -1;
            for (const Touch& c : m_touch) {
                if (c.o != 1 || c.jn <= 0.0f) continue;
                if (c.s != last) by += m_sides[(size_t)c.s].im > 0.0f ? 1.0f / m_sides[(size_t)c.s].im : 1.0e6f;
                last = c.s;
            }
            for (int p : m_nodes) on += j.w->pieces[(size_t)p].m.mass;
            j.fast *= by / std::max(by + on, 1.0e-6f);
        }
        j.quick = turn == 0 ? j.fast / kSlip : std::min(j.quick, j.fast / kSlip);     // the clock runs on
        if (j.blow) stretch();
        loadNodes(j, dt);
        j.dir = rotate(j.R, normalizeSafe(j.sum, Vec3(0, 1, 0)));

        float X0 = 0.0f;
        bool parted = false, any = false;
        for (int round = 0; round < 64 && !parted; ++round) {
            if (!j.blow && m_extra.empty() && round == 2) break;        // the rest of it next step
            Weak weak = weakest(j);
            // What gives only after it has gone further has that much longer,
            // and by then the push has got further too.
            for (int longer = 0; longer < 4 && j.quick > 0.0f; ++longer) {
                const float v = j.fast, went = (float)(weak.s * j.C) / std::max(length(j.sum), 1.0e-9f);
                if ((weak.link >= 0 || weak.piece >= 0) && went * j.quick < 1.3f * v) break;
                j.quick = went * j.quick < 8.0f * v ? v / went : 0.125f * j.quick;
                weak = weakest(j);
            }
            if (weak.link < 0 && weak.piece < 0) break;
            if (!j.blow) {
                if (weak.s > 1.0f) break;               // it bears it
            } else {
                // X: how far everything has been pushed, times the force's
                // share. It climbs to where the weakest gives, and does not
                // fall back when that has given and the force has.
                const float X = (float)(weak.s * j.C);
                const float climb = X > X0 ? (float)((X * X - X0 * X0) / (2.0 * j.C)) : 0.0f;
                if (climb + weak.need > j.left) {
                    // Not enough. What came close is weaker for it.
                    const float peak = (float)(std::sqrt(X0 * X0 + 2.0 * j.C * std::min(j.left, climb)) / j.C), q = peak / weak.s;
                    if (q > 0.7f) {
                        Built& o = mine(t);
                        j.w = &o;
                        j.own = true;
                        const float worn = 1.0f - 0.35f * (std::min(q, 1.0f) - 0.7f) / 0.3f;
                        if (weak.link >= 0) o.bonds[(size_t)m_linkBond[(size_t)weak.link]].left *= worn;
                        else o.pieces[(size_t)weak.piece].left *= worn;
                    }
                    break;
                }
                j.left -= climb + weak.need;
                j.used += climb + weak.need;
                X0 = std::max(X0, X);
            }
            j.w = &mine(t);
            j.own = true;
            any = changed = true;
            if (weak.link >= 0) { giveBonds(j, weak); bent = true; }
            else if (!givePiece(j, weak)) { stretch(); continue; }
            parted = cameAway(j);
            if (weak.piece >= 0) parted = true;         // what touched it touches its parts now
        }
        const float share = j.blow && j.used > 0.0f ? settle(g, 1.0f - std::sqrt(std::max(0.0f, 1.0f - j.used / E0))) : 0.0f;
        if (j.blow && !changed && turn == 0) {
            BreakEvent ev;
            ev.id = idOf(g.thing);
            ev.kind = BreakEvent::Held;
            ev.mat = j.w->pieces[(size_t)m_nodes[(size_t)j.first]].mat;
            for (const Touch& c : m_touch) if (c.o == 1 && c.jn > 0.0f) { ev.at = j.P + rotate(j.R, c.at); break; }
            ev.dir = j.dir;
            ev.energy = E0;
            // Leaning on it is not a blow a step.
            if (m_tick - t.held > 60 || E0 > 2.0f * t.heldE) { events.push_back(ev); t.heldE = E0; t.held = m_tick; }
        }
        if (!m_given.empty()) { m_answer.broke |= any; m_answer.energy += j.used; }
        apart_ |= parted;
        if (!parted || j.loose) break;                  // loose, it is several things now, each with its own speed

        // The rest of the blow meets the rest of the thing.
        for (Side& s : m_sides) { s.v = s.v1 + (s.v - s.v1) * share; s.w = s.w1 + (s.w - s.w1) * share; }
        size_t keep = 0;
        bool on = false;
        for (Touch& c : m_touch) {
            if (c.o == 1) {
                if (j.w->pieces[(size_t)c.piece].lump == kGone) c.piece = partAt(*j.w, c.at, g.lump);
                if (c.piece < 0 || m_off[(size_t)c.piece]) continue;
                on = true;
            }
            m_touch[keep++] = c;
        }
        m_touch.resize(keep);
        if (!on && j.blow) break;
    }
    if (apart_) regroup(g.thing, g.lump);
    else if (bent) hang(g.thing);
    return changed;
}

// The fragment that is at a point now, of a piece that was.
int BreakWorld::partAt(const Built& w, const Vec3& at, int lump) const {
    int best = -1;
    float d = 0.02f;
    for (size_t i = 0; i < w.pieces.size(); ++i) {
        const Piece& p = w.pieces[i];
        if (p.def >= 0 || p.lump != lump || apart(p.lo, p.hi, at - Vec3(d), at + Vec3(d))) continue;
        Vec3 s, n;
        float off;
        pointVsBox(at, p.c, p.half, p.q, s, n, off);
        if (off < d) { d = off; best = (int)i; }
    }
    return best;
}

void BreakWorld::push(int ti, int li, Mode mode) {
    Target g;
    g.thing = ti;
    g.lump = li;
    g.serial = li >= 0 ? m_lumps[(size_t)li].serial : 0;
    g.mode = mode;
    for (const Target& o : m_todo) if (o.thing == ti && o.lump == li && o.serial == g.serial && o.mode == mode) return;
    m_todo.push_back(g);
}

void BreakWorld::drain(float dt) {
    for (int i = 0; i < (int)m_todo.size(); ++i) {
        Target g = m_todo[(size_t)i];
        // What stands is never left out: that would make a wall of it. What
        // is loose can wait, it gives way as it is.
        if (i >= kWorks && g.mode == Mode::Blow) {
            if (g.lump >= 0) continue;
            // A pane or a door is soon done, and has nothing to let go of.
            if (built(m_things[(size_t)g.thing]).pieces.size() > 8) g.mode = Mode::LetGo;
        }
        m_todo[(size_t)i].serial = ~0u;                 // it may come again
        const uint32_t before = m_serial;
        m_muted = false;
        if (!work(g, dt)) {
            if (m_muted) continue;
            const Thing& t = m_things[(size_t)g.thing];
            // Its own weight it bears, then so do all like it that stand upright.
            if (g.mode == Mode::Weight && g.lump < 0 && t.live && !t.own && rotate(t.rot, Vec3(0, 1, 0)).y > 0.999f) m_kinds[(size_t)t.kind]->borne = true;
            // It had it and it stood it: the same again does not count for a
            // few steps, only something harder.
            if (g.mode == Mode::Blow && !m_touch.empty() && (g.lump < 0 || g.serial == m_lumps[(size_t)g.lump].serial)) {
                Stood& s = g.lump < 0 ? m_things[(size_t)g.thing].stood : m_lumps[(size_t)g.lump].stood;
                s.e = s.ask;
                s.tick = m_tick;
            }
            continue;
        }
        m_listed = false;                               // who is where has changed
        const Thing& t = m_things[(size_t)g.thing];
        if (!t.live) continue;
        const Mode mode = g.mode == Mode::Weight ? Mode::Weight : Mode::Blow;
        if (mode == Mode::Blow) push(g.thing, -1, mode);
        else if (g.lump < 0) weighSoon(g.thing);        // what is left, in the next step
        if (mode == Mode::Blow)
            for (int l : t.lumps) if (m_lumps[(size_t)l].breakable && (m_lumps[(size_t)l].serial > before || l == g.lump)) push(g.thing, l, mode);
    }
    m_todo.clear();
}

void BreakWorld::lookRound() {
    // For steady loads: each of them four times a second, not all at once.
    auto lookAt = [&](const Unit& u) { return (m_tick + (u.lump >= 0 ? u.lump : u.body)) % 60 == 0; };
    listUnits();
    // In a heap everything is beside everything, and what drags along a wall
    // is at it every step: whether this blow is news.
    auto news = [&](Stood& s, float e) {
        if (s.asked != m_tick) { s.asked = m_tick; s.ask = 0.0f; }
        s.ask = std::max(s.ask, e);
        return m_tick - s.tick > 6 || e > 1.2f * s.e;
    };
    auto wants = [&](const Unit& u) { return u.lump >= 0 && m_lumps[(size_t)u.lump].breakable; };
    for (size_t i = 0; i < m_units.size(); ++i) {
        const Unit& u = m_units[i];
        const bool look = lookAt(u);
        const float e = 0.5f * sq(u.speed) / u.im;
        const bool fast = u.speed > kSlow && e > 0.02f;
        if (!m_map.empty() && (fast || look) && u.hi.x - u.lo.x < 60.0f && u.hi.z - u.lo.z < 60.0f)
            for (int x = cellOf(u.lo.x); x <= cellOf(u.hi.x); ++x)
                for (int z = cellOf(u.lo.z); z <= cellOf(u.hi.z); ++z) {
                    const auto c = m_map.find(cellKey(x, z));
                    if (c == m_map.end()) continue;
                    for (int ti : c->second) {
                        Thing& t = m_things[(size_t)ti];
                        if (apart(u.lo, u.hi, t.lo, t.hi)) continue;
                        if (fast && e > m_kinds[(size_t)t.kind]->least * (t.own ? 0.3f : 1.0f)) {
                            // Rubble leaning on a fence can be a wall to itself
                            // for a moment; a car or a ball never.
                            const bool rubble = u.lump >= 0 && u.im > 1.0f / 50.0f;
                            if (news(t.stood, e) || !rubble) push(ti, -1);
                        }
                        else if (look && m_tick - t.weighed > 60) weighSoon(ti);
                    }
                }
        if (!m_live) continue;
        for (size_t j = i + 1; j < m_units.size() && m_units[j].lo.x <= u.hi.x; ++j) {
            const Unit& o = m_units[j];
            const bool a = wants(u), b = wants(o);
            if ((!a && !b) || apart(u.lo, u.hi, o.lo, o.hi)) continue;
            const float both = energy(u, o);
            for (const Unit* x : { &u, &o }) {
                if (!(x == &u ? a : b)) continue;
                Lump& l = m_lumps[(size_t)x->lump];
                if (both > l.least) { if (news(l.stood, both)) push(l.thing, x->lump); }
                else if (x == &u ? look : lookAt(o)) push(l.thing, x->lump, Mode::Weight);
            }
        }
        // Thrown against the ground or a wall.
        if (!wants(u) || e < m_lumps[(size_t)u.lump].least) continue;
        bool near = m_static->hasGround() && u.lo.y < m_static->groundAt(0.5f * (u.lo.x + u.hi.x), 0.5f * (u.lo.z + u.hi.z)) + 0.02f;
        if (!near) {
            m_found.clear();
            m_static->query(u.lo, u.hi, m_found);
            near = !m_found.empty();
        }
        if (near && news(m_lumps[(size_t)u.lump].stood, e)) push(m_lumps[(size_t)u.lump].thing, u.lump);
    }
}

// ================================================================== every step
void BreakWorld::beforeStep(float dt) {
    const auto t0 = std::chrono::steady_clock::now();
    m_time += dt;
    ++m_tick;
    m_stats.works = 0;
    m_listed = false;
    if (!m_map.empty() || m_live) {
        lookRound();
        // One a step is soon enough, and not while blows fall: whether the
        // rest stands by itself can wait a few hundredths.
        m_waited = m_todo.empty() || m_asked.empty() ? 0 : m_waited + 1;
        if (!m_asked.empty() && (m_todo.empty() || m_waited > kPatience)) {
            m_waited = 0;
            const int ti = m_asked.front();
            m_asked.erase(m_asked.begin());
            m_things[(size_t)ti].asked = false;
            Thing& t = m_things[(size_t)ti];
            const bool upright = rotate(t.rot, Vec3(0, 1, 0)).y > 0.999f;
            t.weighed = m_tick;
            if (t.live && !(t.fresh && upright && !t.own && m_kinds[(size_t)t.kind]->borne)) push(ti, -1, Mode::Weight);
        }
        drain(dt);
    }
    if (m_rebuild) { m_static->build(); m_rebuild = false; }
    m_stats.ms = (float)std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

void BreakWorld::afterStep(float dt) {
    const auto t0 = std::chrono::steady_clock::now();
    RigidSet& rs = m_world->rigids();
    m_stats.loose = m_live;
    m_stats.bodies = 0;
    for (size_t i = 0; i < m_lumps.size(); ++i) {
        Lump& l = m_lumps[i];
        if (!l.live) continue;
        if (l.foreign && !rs.body(l.bodies[0]).alive) {     // taken away without a word
            remove((m_things[(size_t)l.thing].gen << 16) | (uint32_t)(l.thing + 1));
            continue;
        }
        m_stats.bodies += (int)l.bodies.size();
        // Woken at once by a neighbour it goes on counting from where it was,
        // or a heap wakes itself for ever by turns.
        if (!lumpAwake((int)i)) {
            l.awakeFor = std::max(0.0f, l.awakeFor - dt);
            if (!l.laid) lay((int)i);
            continue;
        }
        l.laid = false;
        hold((int)i);
        readPose((int)i);
        Vec3 v, w;
        velocity((int)i, v, w);
        const float speed = length(v), rim = length(w) * l.reach;
        // Half a second of real movement and it counts from the start again; a
        // twitch of a heap that is settling does not.
        const bool brisk = speed > 1.0f || rim > 1.5f;
        l.awakeFor = brisk ? std::max(0.0f, l.awakeFor - 8.0f * dt) : l.awakeFor + dt;
        if (!l.foreign) {
            // A chip thrown off spins as fast as it flies, no faster, and air
            // is thick to something that light.
            float kv = 1.0f, kw = 1.0f;
            if (l.tiny) {
                kv = 1.0f - 0.4f * dt;
                kw = 1.0f - 2.0f * dt;
            }
            const float spin = length(w), most = l.tiny ? 40.0f : 90.0f;
            if (spin * kw > most) kw = most / spin;
            // Rocking on a splinter for ever is not what planks do, and a
            // splinter does not roll on for ever by itself.
            // Not what lies on something that moves or is pushed by it, and
            // what is still in one piece only as it rocks on the spot.
            if (l.awakeFor > calmAfter && !brisk && l.lies && (!l.whole || (speed < 0.1f && rim < 0.3f))) {
                const float k = std::exp((l.awakeFor > 2.0f * calmAfter && speed < 0.1f ? -120.0f : -6.0f) * dt);
                kv *= k;
                kw *= k;
            }
            if (kv < 1.0f || kw < 1.0f) setVelocity((int)i, v * kv, w * kw);
        }
        if ((m_tick + (int)i) % 8 == 0 && m_static->hasGround()) {
            const Vec3 c = l.P + rotate(l.R, l.m.com);
            const float g = m_static->groundAt(c.x, c.z);
            if (c.y < g - 0.01f) {
                moveLump((int)i, Vec3(0, g + 0.02f - c.y, 0));
                setVelocity((int)i, Vec3(v.x, std::max(v.y, 0.0f), v.z), w);
            }
        }
    }
    for (size_t k = 0; k < m_hung.size();) {
        const int ti = m_hung[k];
        Thing& t = m_things[(size_t)ti];
        // Who hangs from what still stands, directly or by another.
        for (const Hinge& h : t.hinges) {
            m_lumps[(size_t)h.la].held = false;
            if (h.lb >= 0) m_lumps[(size_t)h.lb].held = false;
        }
        for (bool more = true; more;) {
            more = false;
            for (const Hinge& h : t.hinges) {
                Lump& a = m_lumps[(size_t)h.la];
                const bool b = h.lb < 0 || m_lumps[(size_t)h.lb].held;
                if (a.held == b) continue;
                (a.held ? m_lumps[(size_t)h.lb] : a).held = true;
                more = true;
            }
        }
        for (size_t i = 0; t.live && i < t.hinges.size();) {
            const Hinge h = t.hinges[i];
            const Joint& j = rs.joint(h.joint);
            // Its two ends 2 cm apart, what is between them does not let it
            // close: that nail has been drawn.
            const Vec3 end = j.b >= 0 ? rs.body(j.b).toWorld(j.pb) : j.pb;
            // And bent nails between two things that both lie or fly loose are
            // done after a moment: only what hangs from something hangs on.
            t.hinges[i].age += dt;
            const bool idle = h.lb >= 0 && h.age > 0.6f && !m_lumps[(size_t)h.la].held && !m_lumps[(size_t)h.lb].held;
            if (!j.broken && !idle && lengthSq(rs.body(j.a).toWorld(j.pa) - end) < sq(0.02f)) { ++i; continue; }
            Bond& b = t.own->bonds[(size_t)h.bond];
            b.state = Broken;
            BreakEvent ev;
            ev.id = (t.gen << 16) | (uint32_t)(ti + 1);
            ev.kind = BreakEvent::BondBroke;
            ev.mat = t.own->pieces[(size_t)b.a].mat;
            ev.at = m_lumps[(size_t)h.la].P + rotate(m_lumps[(size_t)h.la].R, b.at);
            ev.size = b.area;
            events.push_back(ev);
            rs.removeJoint(h.joint);
            t.hinges[i] = t.hinges.back();
            t.hinges.pop_back();
            weighSoon(ti);
        }
        if (t.live && !t.hinges.empty()) { ++k; continue; }
        t.hung = false;
        m_hung[k] = m_hung.back();
        m_hung.pop_back();
    }
    if (m_tick % 30 == 0) settleDown();
    m_stats.things = (int)(m_things.size() - m_freeThings.size());
    m_stats.ms += (float)std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

// ============================================================= from the outside
int BreakWorld::nearest(const Vec3& at, float reach, int& piece, int& lump) const {
    int best = -1;
    float d = reach;
    auto look = [&](int ti, int li, const Vec3& P, const Quat& R) {
        const Thing& t = m_things[(size_t)ti];
        const Built& w = built(t);
        const Vec3 l = rotate(conjugate(R), at - P);
        const int n = li < 0 ? (int)w.pieces.size() : (int)m_lumps[(size_t)li].pieces.size();
        for (int k = 0; k < n; ++k) {
            const int pi = li < 0 ? k : m_lumps[(size_t)li].pieces[(size_t)k];
            const Piece& p = w.pieces[(size_t)pi];
            if ((t.own ? p.lump : li) != li || apart(p.lo, p.hi, l - Vec3(d), l + Vec3(d))) continue;
            if (p.def < 0) {
                Vec3 s, m;
                float far2;
                pointVsBox(l, p.c, p.half, p.q, s, m, far2);
                if (far2 < d) { d = far2; best = ti; piece = pi; lump = li; }
                continue;
            }
            for (const PropShape& s : m_kinds[(size_t)t.kind]->def.pieces[(size_t)p.def].shapes) {
                Vec3 c, h, u, m;
                Quat q;
                float off;
                propShapeBox(s, c, q, h);
                pointVsBox(l, c, h, q, u, m, off);
                if (off < d) { d = off; best = ti; piece = pi; lump = li; }
            }
        }
    };
    const auto c = m_map.find(cellKey(cellOf(at.x), cellOf(at.z)));
    if (c != m_map.end())
        for (int ti : c->second) if (m_things[(size_t)ti].planted) look(ti, kPlanted, m_things[(size_t)ti].pos, m_things[(size_t)ti].rot);
    for (size_t i = 0; i < m_lumps.size(); ++i) {
        const Lump& l = m_lumps[i];
        if (l.live && lengthSq(l.P + rotate(l.R, l.m.com) - at) < sq(l.reach + reach)) look(l.thing, (int)i, l.P, l.R);
    }
    return best;
}

// The given ones against a loose lump, as solids that do not bounce.
void BreakWorld::shove(int li, float dt) {
    Target g;
    g.thing = m_lumps[(size_t)li].thing;
    g.lump = li;
    if (!gather(g, Mode::Blow, dt)) return;
    m_touch.erase(std::remove_if(m_touch.begin(), m_touch.end(), [&](const Touch& t) { return t.o != 1 || m_sides[(size_t)t.s].given < 0; }), m_touch.end());
    if (m_touch.empty()) return;
    collide(g, dt, 0.0f, false);
    settle(g, 1.0f);
}

BreakAnswer BreakWorld::strike(const BreakBlow& b) {
    m_answer = BreakAnswer();
    m_answer.speedLeft = b.speed;
    if (!m_world || !fine(b.at) || !fine(b.dir, 1.0e3f) || lengthSq(b.dir) < 1.0e-8f || !(b.mass > 0.0f && b.mass < 1.0e7f) || !(b.speed > 0.0f && b.speed < 2.0e4f) || !(b.reach >= 0.0f)) return m_answer;
    const float dt = m_world->stepDt;
    const Vec3 dir = normalize(b.dir);
    int piece = -1, lump = -1;
    int ti = nearest(b.at, b.reach, piece, lump);
    if (ti < 0) return m_answer;
    m_answer.id = (m_things[(size_t)ti].gen << 16) | (uint32_t)(ti + 1);
    m_answer.piece = piece;
    if (b.mass < 0.05f && b.speed > 120.0f && pierce(b, dir, ti, lump, piece)) return m_answer;
    m_given.clear();
    Given a;
    a.point = true;
    a.at = b.at;
    a.dir = dir;
    a.m.x = b.at;
    a.m.mass = std::max(b.mass, 1.0e-4f);
    a.m.v = dir * b.speed;
    a.m.inertia = Vec3(b.stiffness > 1.0f && b.stiffness < 1.0e12f ? b.stiffness : 2.0e4f, 0, 0);
    m_given.push_back(a);
    Given& me = m_given[0];
    bool through = false;
    for (int k = 0; k < 16; ++k) {
        me.piece = piece;
        Target g;
        g.thing = ti;
        g.lump = lump;
        g.serial = lump >= 0 ? m_lumps[(size_t)lump].serial : 0;
        m_listed = false;
        if (!work(g, dt)) break;
        if (m_things[(size_t)ti].own->pieces[(size_t)piece].lump == kGone) { through = true; break; }     // that piece is out of its way
        if (dot(me.m.v, dir) < 0.1f) break;
        const int was = m_things[(size_t)ti].own->pieces[(size_t)piece].lump;
        if (was != lump) { lump = was; break; }         // it came off: now it is only shoved
    }
    if (!through) {
        // What is left goes into whatever it met.
        if (lump >= 0 && m_lumps[(size_t)lump].live) {
            me.piece = piece;
            m_listed = false;
            shove(lump, dt);
        } else {
            me.m.v = Vec3();
        }
    }
    m_answer.speedLeft = std::max(dot(me.m.v, dir), 0.0f);
    m_answer.impulse = (dir * b.speed - me.m.v) * me.m.mass;
    m_given.clear();
    m_listed = false;
    if (m_rebuild) { m_static->build(); m_rebuild = false; }
    return m_answer;
}

// A bullet makes a hole and goes on slower. What it hits stays what it was
// but for glass, which has no holes in it, and is worked out as any blow.
bool BreakWorld::pierce(const BreakBlow& b, const Vec3& dir, int ti, int lump, int piece) {
    Thing& t = m_things[(size_t)ti];
    const Piece& p = built(t).pieces[(size_t)piece];
    float hard;                                         // J a metre for a hole 8 mm wide
    switch (shatterStyle(p.half, p.mat)) {
    case BreakStyle::Shatter: case BreakStyle::Dice: return false;
    // An 8 g round at 850 m/s goes 0.7 m into pine, 7 cm into concrete, 15 cm into brick.
    case BreakStyle::Splinter: hard = 4.0e3f; break;
    case BreakStyle::Crumble: hard = p.mat == PhysMat::Brick ? 2.0e4f : 4.0e4f; break;
    default: hard = physMaterial(p.mat).density > 2000.0f ? 4.0e5f : 2.0e3f; break;
    }
    // How much of the piece is in its way.
    const Quat R = lump >= 0 ? m_lumps[(size_t)lump].R : t.rot;
    const Vec3 P = lump >= 0 ? m_lumps[(size_t)lump].P : t.pos;
    const Vec3 o = rotate(conjugate(p.q), rotate(conjugate(R), b.at - P) - p.c), d = rotate(conjugate(p.q), rotate(conjugate(R), dir));
    float in = -1e30f, out = 1e30f;
    const float ox[3] = { o.x, o.y, o.z }, dx[3] = { d.x, d.y, d.z }, h[3] = { p.half.x, p.half.y, p.half.z };
    for (int k = 0; k < 3; ++k) {
        if (std::fabs(dx[k]) < 1.0e-6f) continue;
        const float a = (-h[k] - ox[k]) / dx[k], c = (h[k] - ox[k]) / dx[k];
        in = std::max(in, std::min(a, c));
        out = std::min(out, std::max(a, c));
    }
    const float thick = clampf(out - in, 0.0f, 2.0f * length(p.half));
    const float E = 0.5f * b.mass * b.speed * b.speed, e = std::min(E, hard * std::max(thick, 0.002f));
    m_answer.energy = e;
    m_answer.speedLeft = std::sqrt(2.0f * (E - e) / b.mass);
    m_answer.impulse = dir * (b.mass * (b.speed - m_answer.speedLeft));
    BreakEvent ev;
    ev.kind = BreakEvent::Pierced;
    ev.mat = p.mat;
    ev.id = m_answer.id;
    ev.piece = piece;
    ev.at = b.at;
    ev.dir = dir;
    ev.energy = e;
    ev.size = 5.0e-5f;
    events.push_back(ev);
    if (lump >= 0) {
        const Lump& l = m_lumps[(size_t)lump];
        Vec3 v, w;
        velocity(lump, v, w);
        const Quat ax = normalize(l.R * l.axes);
        const Vec3 H = rotate(conjugate(ax), cross(b.at - (l.P + rotate(l.R, l.m.com)), m_answer.impulse));
        setVelocity(lump, v + m_answer.impulse / l.m.mass, w + rotate(ax, Vec3(H.x / l.I.x, H.y / l.I.y, H.z / l.I.z)));
    }
    return true;
}

bool BreakWorld::sweep(BreakMover& m, float dt) {
    m.push = Vec3();
    if (!m_world || !fine(m.x) || !fine(m.v, 1.0e4f) || !fine(m.w, 1.0e4f) || !fine(m.q) || !fine(m.c) || !fine(m.half, 1.0e3f) || !(m.mass > 0.0f && m.mass < 1.0e8f) ||
        !(std::min(m.inertia.x, std::min(m.inertia.y, m.inertia.z)) > 0.0f) || !(dt > 0.0f && dt < 1.0f)) return false;
    m_answer = BreakAnswer();
    m_given.clear();
    Given a;
    a.m = m;
    m_given.push_back(a);
    m_listed = false;
    const Vec3 c = m.x + rotate(m.q, m.c);
    const Vec3 e = absRot(m.q, m.half) + Vec3((length(m.v) + length(m.w) * length(m.half)) * dt * 1.3f + 0.01f);
    for (int x = cellOf(c.x - e.x); x <= cellOf(c.x + e.x); ++x)
        for (int z = cellOf(c.z - e.z); z <= cellOf(c.z + e.z); ++z) {
            const auto it = m_map.find(cellKey(x, z));
            if (it == m_map.end()) continue;
            for (int ti : it->second) if (!apart(c - e, c + e, m_things[(size_t)ti].lo, m_things[(size_t)ti].hi)) push(ti, -1);
        }
    auto close = [&](const Lump& l) {
        const Vec3 o = l.P + rotate(l.R, l.m.com), r(l.reach + 0.02f);
        return l.live && !apart(c - e, c + e, o - r, o + r);
    };
    for (size_t i = 0; i < m_lumps.size(); ++i) if (m_lumps[i].breakable && close(m_lumps[i])) push(m_lumps[i].thing, (int)i);
    drain(dt);
    for (size_t i = 0; i < m_lumps.size(); ++i) if (close(m_lumps[i])) shove((int)i, dt);
    m.v = m_given[0].m.v;
    m.w = m_given[0].m.w;
    // What still stands, and what is too heavy to be pushed aside in a step,
    // keeps it out.
    auto keepOut = [&](int ti, int li) {
        const Thing& t = m_things[(size_t)ti];
        const Built& w = built(t);
        const Vec3 P = li < 0 ? t.pos : m_lumps[(size_t)li].P;
        const Quat R = li < 0 ? t.rot : m_lumps[(size_t)li].R;
        for (const Piece& p : w.pieces) {
            if ((t.own ? p.lump : li) != li) continue;
            m_ga.clear();
            pieceGeos(t, p, m_ga);
            for (const Geo& g : m_ga) {
                if (g.cap) continue;
                BoxPose b = g.box;
                b.c = P + rotate(R, g.box.c);
                for (int k = 0; k < 3; ++k) b.ax[k] = rotate(R, g.box.ax[k]);
                Vec3 n, pa[4], pb[4];
                const int cnt = collideBoxBox(boxPose(c + m.push + m.v * dt, normalize(m.q), m.half), b, 0.0f, n, pa, pb);
                float deep = 0.0f;
                for (int q = 0; q < cnt; ++q) deep = std::max(deep, -dot(pa[q] - pb[q], n));
                if (deep <= 0.0f) continue;
                n = normalizeSafe(Vec3(n.x, 0.0f, n.z), Vec3());        // out to the side, not up on top of it
                Vec3 vt;
                if (li >= 0) { Vec3 v, o; velocity(li, v, o); vt = v; }
                const float in = -dot(m.v - vt, n);
                if (in > 0.0f) m.v += n * in;
                // A step's worth of way it did not have, and a fifth of what is left.
                m.push += n * std::min(std::max(deep - std::max(in, 0.0f) * dt, 0.0f) * 0.2f, 0.05f);
            }
        }
    };
    for (int x = cellOf(c.x - e.x); x <= cellOf(c.x + e.x); ++x)
        for (int z = cellOf(c.z - e.z); z <= cellOf(c.z + e.z); ++z) {
            const auto it = m_map.find(cellKey(x, z));
            if (it == m_map.end()) continue;
            for (int ti : it->second) if (!apart(c - e, c + e, m_things[(size_t)ti].lo, m_things[(size_t)ti].hi)) keepOut(ti, -1);
        }
    for (size_t i = 0; i < m_lumps.size(); ++i) if (close(m_lumps[i]) && m_lumps[i].m.mass > 0.5f * m.mass) keepOut(m_lumps[i].thing, (int)i);
    m_given.clear();
    m_listed = false;
    if (m_rebuild) { m_static->build(); m_rebuild = false; }
    return m_answer.broke;
}

int BreakWorld::blast(const Vec3& at, float impulse, float radius) {
    if (!m_world || !fine(at) || !(impulse > 0.0f && impulse < 1.0e7f) || !(radius > 0.0f)) return 0;
    const float dt = m_world->stepDt;
    int count = 0;
    std::vector<Target> all;
    for (size_t i = 0; i < m_things.size(); ++i) {
        const Thing& t = m_things[i];
        if (!t.live || !t.planted || lengthSq(maxV(t.lo, minV(at, t.hi)) - at) > radius * radius) continue;
        Target g;
        g.thing = (int)i;
        all.push_back(g);
    }
    for (size_t i = 0; i < m_lumps.size(); ++i) {
        const Lump& l = m_lumps[i];
        if (!l.live || length(l.P + rotate(l.R, l.m.com) - at) > radius + l.reach) continue;
        Target g;
        g.thing = l.thing;
        g.lump = (int)i;
        g.serial = l.serial;
        all.push_back(g);
    }
    struct Push { float d; int piece; Vec3 at, dir; float J; };
    auto pushes = [&](int ti, int li, std::vector<Push>& out) {
        out.clear();
        const Thing& t = m_things[(size_t)ti];
        const Built& w = built(t);
        const Vec3 P = li < 0 ? t.pos : m_lumps[(size_t)li].P;
        const Quat R = li < 0 ? t.rot : m_lumps[(size_t)li].R;
        const Vec3 o = rotate(conjugate(R), at - P);
        Vec3 lo(1e30f), hi(-1e30f);
        float faces = 0.0f;
        for (size_t k = 0; k < w.pieces.size(); ++k) {
            const Piece& p = w.pieces[k];
            if ((t.own ? p.lump : li) != li) continue;
            Vec3 d = p.m.com - o;
            const float r = std::max(length(d), 0.3f);
            if (r > radius) continue;
            d = normalizeSafe(d, Vec3(0, 1, 0));
            const Vec3 ld = rotate(conjugate(p.q), d);
            const float face = 4.0f * (std::fabs(ld.x) * p.half.y * p.half.z + std::fabs(ld.y) * p.half.x * p.half.z + std::fabs(ld.z) * p.half.x * p.half.y);
            out.push_back({ r, (int)k, P + rotate(R, p.m.com), rotate(R, d), impulse * face / (r * r) });
            lo = minV(lo, p.lo);
            hi = maxV(hi, p.hi);
            faces += face;
        }
        if (out.empty()) return;
        // What is behind other pieces does not get it as well: together no
        // more than their outline takes.
        const Vec3 h = (hi - lo) * 0.5f, d = normalizeSafe((lo + hi) * 0.5f - o, Vec3(0, 1, 0));
        const float outline = 4.0f * (std::fabs(d.x) * h.y * h.z + std::fabs(d.y) * h.x * h.z + std::fabs(d.z) * h.x * h.y);
        const float part = std::min(1.0f, outline / std::max(faces, 1.0e-6f));
        for (Push& p : out) p.J *= part;
        std::sort(out.begin(), out.end(), [](const Push& a, const Push& b) { return a.d < b.d || (a.d == b.d && a.piece < b.piece); });
    };
    std::vector<Push> list;
    std::vector<int> hit;
    for (const Target& g : all) {
        if (g.lump >= 0 && (!m_lumps[(size_t)g.lump].live || m_lumps[(size_t)g.lump].serial != g.serial)) continue;
        int li = g.lump;
        // Each piece as if struck by its own weight at the speed the wave
        // would give it; the thing is taken again as long as it goes on breaking.
        for (int round = 0; round < 6; ++round) {
            pushes(g.thing, li, list);
            m_given.clear();
            for (size_t k = 0; k < list.size() && k < (size_t)kSides; ++k) {
                Given a;
                a.point = true;
                a.piece = list[k].piece;
                a.at = list[k].at;
                a.dir = list[k].dir;
                a.m.x = a.at;
                a.m.mass = built(m_things[(size_t)g.thing]).pieces[(size_t)a.piece].m.mass;
                a.m.v = a.dir * (list[k].J / a.m.mass);
                a.m.inertia = Vec3(1.0e6f, 0, 0);
                m_given.push_back(a);
            }
            if (m_given.empty()) break;
            m_listed = false;
            Target now = g;
            if (!work(now, dt)) break;
            if (round == 0) ++count;
            if (li >= 0) break;                         // it is other lumps now: below
        }
    }
    m_given.clear();
    // And everything loose, new bits included, is thrown.
    for (size_t i = 0; i < m_lumps.size(); ++i) {
        const Lump& l = m_lumps[i];
        if (!l.live || length(l.P + rotate(l.R, l.m.com) - at) > radius + l.reach) continue;
        pushes(l.thing, (int)i, list);
        if (list.empty()) continue;
        Vec3 v, w, J, H;
        velocity((int)i, v, w);
        const Vec3 X = l.P + rotate(l.R, l.m.com);
        for (const Push& p : list) { J += p.dir * p.J; H += cross(p.at - X, p.dir * p.J); }
        const Quat ax = normalize(l.R * l.axes);
        const Vec3 h = rotate(conjugate(ax), H);
        setVelocity((int)i, clampLength(v + J / l.m.mass, 80.0f), clampLength(w + rotate(ax, Vec3(h.x / l.I.x, h.y / l.I.y, h.z / l.I.z)), 40.0f));
    }
    m_listed = false;
    if (m_rebuild) { m_static->build(); m_rebuild = false; }
    return count;
}

bool BreakWorld::pull(uint32_t id, const Vec3& at, const Vec3& force) {
    const int ti = find(id);
    if (ti < 0 || !fine(at) || !fine(force, 1.0e8f)) return false;
    int piece = -1, lump = -1;
    if (nearest(at, 0.1f, piece, lump) != ti) return false;
    Target g;
    g.thing = ti;
    g.lump = lump;
    g.serial = lump >= 0 ? m_lumps[(size_t)lump].serial : 0;
    g.mode = Mode::Weight;
    bool any = false;
    for (int k = 0; k < 12; ++k) {
        const Vec3 P = lump < 0 ? m_things[(size_t)ti].pos : m_lumps[(size_t)lump].P;
        const Quat R = lump < 0 ? m_things[(size_t)ti].rot : m_lumps[(size_t)lump].R;
        m_extra.assign({ rotate(conjugate(R), force), rotate(conjugate(R), at - P) });
        m_things[(size_t)ti].sore = piece;
        m_listed = false;
        if (!work(g, m_world->stepDt)) break;
        any = true;
        int p2 = -1, l2 = -1;
        if (nearest(at, 0.1f, p2, l2) != ti || l2 != lump) break;     // it came off
        piece = p2;
    }
    m_extra.clear();
    m_listed = false;
    if (m_rebuild) { m_static->build(); m_rebuild = false; }
    return any;
}

void BreakWorld::frame(float dt, const Vec3& eye, const Vec3& look) {
    for (size_t i = 0; i < m_lumps.size(); ++i) {
        Lump& l = m_lumps[i];
        if (!l.live || l.whole) continue;
        const Vec3 c = l.P + rotate(l.R, l.m.com), d = c - eye;
        const float away = length(d);
        // A clump of crumbs holds together until it lands.
        const Vec3 up = rotate(conjugate(l.R), Vec3(0, 1, 0)), h = (l.hi - l.lo) * 0.5f;
        const float low = l.P.y + dot(up, (l.hi + l.lo) * 0.5f) - std::fabs(up.x) * h.x - std::fabs(up.y) * h.y - std::fabs(up.z) * h.z;
        if (!lumpAwake((int)i)) l.apart = 1.0f;
        else if (l.apart > 0.0f || low < m_static->groundAt(c.x, c.z) + 0.02f) l.apart = std::min(1.0f, l.apart + dt / 0.15f);
        bool gone = away > farAway && (dot(d, look) < 0.5f * away || away > 3.0f * farAway);
        l.lying = lumpAwake((int)i) ? std::max(0.0f, l.lying - dt) : l.lying + dt;
        if (l.fade < 0.0f && l.tiny && l.lying > crumbLife) l.fade = 1.0f;
        if (l.fade >= 0.0f) {
            l.fade -= dt / std::max(fadeTime, 1.0e-3f);
            gone |= l.fade <= 0.0f;
        }
        if (!gone) continue;
        BreakEvent ev;
        ev.kind = BreakEvent::Gone;
        ev.id = (m_things[(size_t)l.thing].gen << 16) | (uint32_t)(l.thing + 1);
        ev.at = c;
        events.push_back(ev);
        freeLump((int)i, true);
    }
}

void BreakWorld::each(const std::function<void(const BreakView&)>& f, bool onlyBroken) const {
    for (size_t ti = 0; ti < m_things.size(); ++ti) {
        const Thing& t = m_things[ti];
        if (!t.live || (onlyBroken && !t.own && t.planted)) continue;
        const Built& w = built(t);
        const PropDef& def = m_kinds[(size_t)t.kind]->def;
        const int only = t.own ? 0 : t.lumps.empty() ? (int)kPlanted : t.lumps[0];
        for (size_t p = 0; p < w.pieces.size(); ++p) {
            const Piece& o = w.pieces[p];
            const int li = t.own ? o.lump : only;
            if (li == kGone) continue;
            BreakView v;
            v.id = (t.gen << 16) | (uint32_t)(ti + 1);
            v.piece = (int)p;
            v.user = t.user;
            v.mat = o.mat;
            v.grain = o.grain;
            if (o.def >= 0) v.whole = &def.pieces[(size_t)o.def];
            if (o.shard >= 0) v.shard = &w.shards[(size_t)o.shard];
            if (o.web >= 0) v.web = &w.webs[(size_t)o.web];
            v.loose = li >= 0;
            v.pos = t.pos;
            v.rot = t.rot;
            if (li >= 0) {
                const Lump& l = m_lumps[(size_t)li];
                v.pos = l.P;
                v.rot = l.R;
                if (l.fade >= 0.0f) v.show = saturate(l.fade);
                v.apart = l.apart;
            }
            f(v);
        }
    }
}

// ================================================================ saved games
namespace {
void say(std::string& s, const char* f, ...) {
    char b[512];
    va_list a;
    va_start(a, f);
    std::vsnprintf(b, sizeof b, f, a);
    va_end(a);
    s += b;
}
// Numbers and words off a line, one after another.
struct Line {
    const char* p;
    const char* end;
    bool ok = true;
    std::string word() {
        while (p < end && *p == ' ') ++p;
        const char* a = p;
        while (p < end && *p != ' ') ++p;
        if (a == p) ok = false;
        return std::string(a, p);
    }
    float num() {
        const std::string s = word();
        char* e = nullptr;
        const float v = std::strtof(s.c_str(), &e);
        if (!ok || e == s.c_str() || !std::isfinite(v)) { ok = false; return 0.0f; }
        return v;
    }
    int  whole() {
        const std::string s = word();
        char* e = nullptr;
        const long v = std::strtol(s.c_str(), &e, 10);
        if (!ok || e == s.c_str()) { ok = false; return 0; }
        return (int)v;
    }
    Vec3 vec() { const float x = num(), y = num(), z = num(); return Vec3(x, y, z); }
    Quat quat() { const float x = num(), y = num(), z = num(), w = num(); return normalize(Quat(x, y, z, w)); }
    bool more() { while (p < end && *p == ' ') ++p; return p < end; }
};
} // namespace

std::string BreakWorld::save(uint32_t id) const {
    std::string s;
    const int ti = find(id);
    if (ti < 0) return s;
    const Thing& t = m_things[(size_t)ti];
    say(s, "phys_break_state 1 %s\n", m_kinds[(size_t)t.kind]->def.name.c_str());
    for (const Cut& c : t.cuts)
        say(s, "cut %d %.9g %.9g %.9g %.9g %.9g %.9g %.9g %u %d\n", c.piece, c.blow.at.x, c.blow.at.y, c.blow.at.z, c.blow.dir.x, c.blow.dir.y,
            c.blow.dir.z, c.blow.energy, c.blow.seed, c.blow.most);
    if (t.own) {
        const Built& w = *t.own;
        for (size_t i = 0; i < w.bonds.size(); ++i)
            if (w.bonds[i].state != Whole || w.bonds[i].left < 1.0f) say(s, "bond %d %d %.9g\n", (int)i, (int)w.bonds[i].state, w.bonds[i].left);
        for (size_t i = 0; i < w.pieces.size(); ++i) {
            if (w.pieces[i].left < 1.0f) say(s, "worn %d %.9g\n", (int)i, w.pieces[i].left);
            if (w.pieces[i].cracked) say(s, "film %d %.9g\n", (int)i, w.pieces[i].film);
            if (w.pieces[i].lump == kGone) say(s, "gone %d\n", (int)i);
        }
    }
    for (int li : t.lumps) {
        const Lump& l = m_lumps[(size_t)li];
        Vec3 v, w;
        velocity(li, v, w);
        say(s, "lump %d %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g", lumpAwake(li) ? 1 : 0, l.P.x, l.P.y, l.P.z, l.R.x, l.R.y,
            l.R.z, l.R.w, v.x, v.y, v.z, w.x, w.y, w.z, l.lying);
        for (int p : l.pieces) say(s, " %d", p);
        s += "\n";
    }
    s += "end\n";
    return s;
}

bool BreakWorld::load(uint32_t id, const std::string& text) {
    const int ti = find(id);
    if (ti < 0) return false;
    Thing& t = m_things[(size_t)ti];
    const Kind& k = *m_kinds[(size_t)t.kind];
    // Everything is read before anything is touched: a bad save changes nothing.
    struct Was { bool awake; Vec3 P, v, w; Quat R; float lying; std::vector<int> pieces; };
    Built b = k.fresh;
    std::vector<Cut> cuts;
    std::vector<Was> lumps;
    std::vector<int> gone;
    bool head = false, done = false;
    for (size_t a = 0; a < text.size() && !done;) {
        size_t e = text.find('\n', a);
        if (e == std::string::npos) e = text.size();
        size_t z = e;
        if (z > a && text[z - 1] == '\r') --z;
        Line l{ text.data() + a, text.data() + z };
        a = e + 1;
        if (!l.more()) continue;
        const std::string w = l.word();
        if (!head) {
            if (w != "phys_break_state" || l.whole() != 1 || l.word() != k.def.name || !l.ok) return false;
            head = true;
        } else if (w == "cut") {
            Cut c;
            c.piece = l.whole();
            c.blow.at = l.vec();
            c.blow.dir = l.vec();
            c.blow.energy = l.num();
            c.blow.seed = (uint32_t)std::strtoul(l.word().c_str(), nullptr, 10);
            c.blow.most = l.whole();
            if (!l.ok || c.piece < 0 || c.piece >= (int)b.pieces.size() || c.blow.most < 1 || c.blow.most > 256) return false;
            cutPiece(b, c);
            cuts.push_back(c);
        } else if (w == "bond") {
            const int i = l.whole(), st = l.whole();
            const float left = l.num();
            if (!l.ok || i < 0 || i >= (int)b.bonds.size() || st < 0 || st > 2) return false;
            b.bonds[(size_t)i].state = (BondState)st;
            b.bonds[(size_t)i].left = clampf(left, 0.0f, 1.0f);
        } else if (w == "worn" || w == "gone" || w == "film") {
            const int i = l.whole();
            if (!l.ok || i < 0 || i >= (int)b.pieces.size()) return false;
            if (w == "worn") b.pieces[(size_t)i].left = clampf(l.num(), 0.0f, 1.0f);
            else if (w == "film") b.pieces[(size_t)i].film = clampf(l.num(), 0.0f, 1000.0f);
            else gone.push_back(i);
        } else if (w == "lump") {
            Was o;
            o.awake = l.whole() != 0;
            o.P = l.vec();
            o.R = l.quat();
            o.v = l.vec();
            o.w = l.vec();
            o.lying = l.num();
            while (l.ok && l.more()) {
                const int i = l.whole();
                if (i < 0 || i >= (int)b.pieces.size()) return false;
                o.pieces.push_back(i);
            }
            if (!l.ok || o.pieces.empty()) return false;
            lumps.push_back(o);
        } else if (w == "end") {
            done = true;
        } else {
            return false;
        }
    }
    if (!head || !done) return false;

    const std::vector<int> old = t.lumps;
    for (int l : old) freeLump(l, true);
    if (t.planted) for (size_t p = 0; p < built(t).pieces.size(); ++p) unplant(ti, (int)p);
    t.hinges.clear();
    t.own = std::make_unique<Built>(std::move(b));
    t.cuts = cuts;
    Built& w = *t.own;
    for (int i : gone) w.pieces[(size_t)i].lump = kGone;
    for (Piece& p : w.pieces) p.kick = Vec3();
    for (const Was& o : lumps) {
        const int li = newLump();
        for (int p : o.pieces) w.pieces[(size_t)p].lump = li < 0 ? (int)kGone : li;
        if (li < 0) continue;
        m_lumps[(size_t)li].pieces = o.pieces;
        t.lumps.push_back(li);
        setUp(li, ti, o.P, o.R);
        makeBodies(li, o.v, o.w);
        m_lumps[(size_t)li].lying = o.lying;
        if (!o.awake) m_world->rigids().sleepGroup(m_world->rigids().body(m_lumps[(size_t)li].bodies[0]).group);
    }
    for (size_t p = 0; p < w.pieces.size(); ++p)
        if (w.pieces[p].lump == kPlanted) {
            if (t.planted) plant(ti, (int)p);
            else w.pieces[p].lump = kGone;
        }
    hang(ti);
    if (t.cuts.empty() && gone.empty()) {
        bool same = true;
        for (const Bond& q : w.bonds) same &= q.state == Whole && q.left == 1.0f;
        for (const Piece& p : w.pieces) same &= p.left == 1.0f;
        if (same) t.own.reset();
    }
    if (m_rebuild) { m_static->build(); m_rebuild = false; }
    return true;
}

} // namespace pm
