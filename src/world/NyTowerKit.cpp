// See NyTowerKit.h: rooms, doors, windows and the mass they are taken out of. The core
// with its stairs and shafts is NyTowerCore.cpp.
#include "NyTowerKit.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm { namespace nytower {
using namespace nymesh;
namespace {
float plane(const Box3& b, int wall) { return wall == 0 ? b.v0 : wall == 1 ? b.u1 : wall == 2 ? b.v1 : b.u0; }
float lowOf(const Box3& b, int wall) { return wall & 1 ? b.v0 : b.u0; }
float highOf(const Box3& b, int wall) { return wall & 1 ? b.v1 : b.u1; }
float outward(int wall) { return wall == 1 || wall == 2 ? 1.0f : -1.0f; }
bool same(float a, float b) { return std::fabs(a - b) < .012f; }
uint32_t seedOf(int tower, int n) { return 7919u * (uint32_t)(tower + 1) ^ 104729u * (uint32_t)(n + 3); }
const TowerBody& bodyFor(const TowerAt& t, const TowerStoreyPlan& p) { return t.bodies[(size_t)std::max(p.body, 0)]; }
}

RoomLook look(const Vec3& wall, Ground g, const Vec3& fa, const Vec3& fb, TowerZone z) {
    RoomLook l;
    l.f = finish(wall, 0, kWalnut, g, fa, fb);
    l.f.dress.crown = 0;
    l.f.dress.skirt = .10f;
    l.f.dress.dadoCol = wall * .55f;
    l.zone = z;
    return l;
}

Storey::Storey(const TowerAt& tower, int number, TowerStorey& o)
    : out(o), t(tower), plan(towerPlans((int)tower.kind)[(size_t)number]), index((int)tower.kind), n(number), y(plan.y), top(plan.y + plan.high - kTowerSlab),
      g(seedOf((int)tower.kind, number)), w(NyVenue::Count, o.rooms, tower.plan, seedOf((int)tower.kind, number)), well(NyVenue::Count, o.wells, tower.plan, seedOf((int)tower.kind, number) + 5u) {
    const TowerBody& b = bodyFor(t, plan);
    U0 = b.u0 + kTowerSkin; U1 = b.u1 - kTowerSkin; V0 = b.v0 + kTowerSkin; V1 = b.v1 - kTowerSkin;
    const Vec3 c = towerCore(t);
    cu = c.x; cv = c.z;
    core0 = cv - towercore::kHalfV; core1 = cv + towercore::kHalfV;
    out.tower = index; out.number = n; out.y = y; out.high = plan.high;
    out.name = plan.name; out.tenant = plan.tenant; out.zone = plan.zone;
    if (plan.body < 0 || b.open || n == t.storeys()) return;   // the ground floor's windows are its front's
    for (int s = 0; s < 4; ++s)
        for (int i = 0; i < b.panes[s]; ++i) {
            const float m = b.pane(s, i), h = b.step * .39f, mid = y + .5f * b.step;
            m_windows.push_back({ s, m - b.half[s], m + b.half[s], mid - h, mid + h });
        }
}

int Storey::place(const Box3& b, const RoomLook& l, const char* name, bool isWell) {
    m_rooms.push_back({ b, l, name, {}, isWell });
    return w.space(b, l.f, name, l.ambient, l.muffle);
}
int Storey::room(float u0, float u1, float v0, float v1, const RoomLook& l, const char* name) {
    return place({ u0, u1, y, top - l.drop, v0, v1 }, l, name, false);
}

int Storey::corridors(const RoomLook& l, const char* name, float ends) {
    using namespace towercore;
    const bool joined = ends >= 0;
    const float a = cu - kHalfU - (joined ? ends + kHall : 0), b = cu + kHalfU + (joined ? ends + kHall : 0);
    const int front = room(a, b, core0 - kHall, core0, l, name);
    room(a, b, core1, core1 + kHall, l, name);
    if (joined) {
        const int left = room(a, a + kHall, core0, core1, l, name), right = room(b - kHall, b, core0, core1, l, name);
        const float high = top - l.drop - y;
        for (int side : { left, right }) {
            const Box3 r = box(side);
            opening(side, 0, r.u0, r.u1, high, Vec3());
            opening(side, 2, r.u0, r.u1, high, Vec3());
        }
    }
    return front;
}

float Storey::pier(int s, float at) const {
    const TowerBody& b = bodyFor(t, plan);
    if (plan.body < 0) return at;
    const float first = b.pane(s, 0) - .5f * b.pitch[s];
    return first + b.pitch[s] * std::round((at - first) / b.pitch[s]);
}
std::vector<Bay> Storey::bays(int s, float want, float from, float to) const {
    const float lo = s & 1 ? V0 : U0, hi = s & 1 ? V1 : U1;
    const float a = from <= lo + .3f ? lo : pier(s, from), b = to >= hi - .3f ? hi : pier(s, to);
    std::vector<Bay> all;
    if (b - a < 1.5f) return all;
    const int rooms_ = std::max(1, (int)std::lround((b - a) / want));
    const float pitch = plan.body < 0 ? 1.0f : bodyFor(t, plan).pitch[s];
    float last = a;
    for (int i = 1; i <= rooms_; ++i) {
        float cut = i == rooms_ ? b : pier(s, a + (b - a) * (float)i / (float)rooms_);
        if (i < rooms_ && (cut - last < 1.2f * pitch || b - cut < 1.2f * pitch)) continue;
        Bay q{};
        q.wall = s;
        q.a = last + (last > lo + .01f ? .5f * kPart : 0);
        q.b = cut - (cut < hi - .01f ? .5f * kPart : 0);
        q.first = -1;
        if (plan.body >= 0) {
            const TowerBody& body = bodyFor(t, plan);
            for (int k = 0; k < body.panes[s]; ++k) {
                const float m = body.pane(s, k);
                if (m - body.half[s] < q.a || m + body.half[s] > q.b) continue;
                if (q.first < 0) q.first = k;
                ++q.count;
            }
        }
        all.push_back(q);
        last = cut;
    }
    return all;
}
int Storey::roomOn(const Bay& b, float inner_, const RoomLook& l, const char* name) {
    switch (b.wall) {
    case 0:  return room(b.a, b.b, V0, inner_, l, name);
    case 1:  return room(inner_, U1, b.a, b.b, l, name);
    case 2:  return room(b.a, b.b, inner_, V1, l, name);
    default: return room(U0, inner_, b.a, b.b, l, name);
    }
}

// The box between a room's wall and whatever room lies behind it.
Box3 Storey::through(int r, int s, float a, float b, float y0, float y1) const {
    const Box3& me = box(r);
    const float from = plane(me, s), dir = outward(s), mid = .5f * (a + b);
    float gap = 1e9f;
    for (size_t i = 0; i < m_rooms.size(); ++i) {
        const Box3& o = m_rooms[i].b;
        if ((int)i == r || mid < lowOf(o, s) || mid > highOf(o, s)) continue;
        const float d = (plane(o, (s + 2) & 3) - from) * dir;
        if (d > -.01f && d < 1.2f) gap = std::min(gap, d);
    }
    if (gap > 2.0f) gap = kTowerSkin;                          // out of doors
    const float lo = std::min(from, from + dir * gap), hi = std::max(from, from + dir * gap);
    return s & 1 ? Box3{ lo, hi, y0, y1, a, b } : Box3{ a, b, y0, y1, lo, hi };
}
void Storey::opening(int r, int s, float a, float b, float high, const Vec3& casing_) {
    m_holes.push_back({ through(r, s, a, b, y, std::min(y + high, box(r).y1)), (s & 1) == 0, casing_, false, true, 0 });
}
void Storey::pane(int r, int s, float a, float b, float y0, float y1, const Vec3& frame, int bars) {
    m_holes.push_back({ through(r, s, a, b, y + y0, y + y1), (s & 1) == 0, frame, true, false, bars });
}
void Storey::hole(int r, const Box3& b) { m_rooms[(size_t)r].holes.push_back(b); m_carved.push_back(b); }

void Storey::door(int r, int s, float at_, const DoorSpec& d) {
    const Box3 o = through(r, s, at_ - .5f * d.wide, at_ + .5f * d.wide, y, y + d.high);
    m_holes.push_back({ o, (s & 1) == 0, d.casing, false, true, 0 });
    if (!d.leaf) return;
    TowerDoor q;
    q.wide = d.wide; q.high = d.high; q.look = d.look; q.locked = d.locked; q.room = r;
    q.zone = m_rooms[(size_t)r].look.zone;
    std::snprintf(q.label, sizeof q.label, "%s", d.label);
    // Hinged on the side with a wall to swing against, just inside the frame.
    const Box3& me = box(r);
    const bool atHigh = highOf(me, s) - at_ < at_ - lowOf(me, s);
    const float edge = atHigh ? at_ + .5f * d.wide : at_ - .5f * d.wide, in = plane(me, s) + outward(s) * std::min(.05f, .5f * (s & 1 ? o.u1 - o.u0 : o.v1 - o.v0));
    q.hinge = s & 1 ? w.h.at(in, y, edge) : w.h.at(edge, y, in);
    const float way = atHigh ? -1.0f : 1.0f;
    q.along = s & 1 ? t.plan.dir(0, 0, way) : t.plan.dir(way, 0, 0);
    q.into = s & 1 ? t.plan.dir(-outward(s), 0, 0) : t.plan.dir(0, 0, -outward(s));
    out.doors.push_back(q);
}

TowerSpot& Storey::spot(const Face& f, float x_, float d, FolkAct act_, TowerUse use, const char* what, bool back) {
    TowerSpot s;
    s.pos = f.at(x_, 0, d); s.pos.y = f.o.y;
    const Vec3 n_ = back ? -f.n : f.n;
    s.yaw = std::atan2(n_.x, n_.z);
    s.act = act_; s.use = use; s.what = what;
    const Vec3 p = t.inPlan(s.pos);
    s.room = roomOf(p.x, p.z);
    s.seed = (uint32_t)(g.f() * 16777215.0f) + 1u;
    out.spots.push_back(s);
    return out.spots.back();
}
TowerDo& Storey::act(const Face& f, float x_, float d, TowerAct a, const char* name, int id, float radius) {
    TowerDo q;
    q.act = a; q.id = id; q.radius = radius;
    q.pos = f.at(x_, 0, d); q.pos.y = f.o.y;
    q.yaw = std::atan2(-f.n.x, -f.n.z);
    const Vec3 p = t.inPlan(q.pos);
    q.room = roomOf(p.x, p.z);
    std::snprintf(q.name, sizeof q.name, "%s", name);
    out.dos.push_back(q);
    return out.dos.back();
}
int Storey::roomOf(float u, float v) const {
    int best = -1;
    float size = 1e9f;
    for (size_t i = 0; i < m_rooms.size(); ++i) {
        const Box3& b = m_rooms[i].b;
        if (u < b.u0 - .05f || u > b.u1 + .05f || v < b.v0 - .05f || v > b.v1 + .05f) continue;
        const float s = (b.u1 - b.u0) * (b.v1 - b.v0);
        if (s < size) { size = s; best = (int)i; }
    }
    return best;
}

void Storey::troughs(int r, float step, float power, bool alongU) {
    const Box3 b = box(r);
    const float du = b.u1 - b.u0, dv = b.v1 - b.v0;
    const int nu = std::max(1, (int)std::lround(du / (alongU ? step * 1.15f : step))), nv = std::max(1, (int)std::lround(dv / (alongU ? step : step * 1.15f)));
    // The engine lights with sixteen lamps at once: a large room gets few and strong ones.
    const int every = std::max(1, (int)std::lround(6.5f / step));
    for (int i = 0; i < nu; ++i) for (int k = 0; k < nv; ++k) {
        const bool lampHere = (i % every == every / 2 || nu <= every / 2) && (k % every == every / 2 || nv <= every / 2);
        const float len = std::min(1.35f, (alongU ? du : dv) - .5f);
        tubes(w, b.u0 + du * ((float)i + .5f) / (float)nu, b.y1, b.v0 + dv * ((float)k + .5f) / (float)nv, len, alongU, lampHere ? power * (every > 1 ? 2.1f : 1.0f) : 0);
    }
}
void Storey::spots(int r, float step, float power, const Vec3& col) {
    const Box3 b = box(r);
    const float du = b.u1 - b.u0, dv = b.v1 - b.v0;
    const int nu = std::max(1, (int)std::lround(du / step)), nv = std::max(1, (int)std::lround(dv / step));
    const int every = std::max(1, (int)std::lround(5.0f / step));
    for (int i = 0; i < nu; ++i) for (int k = 0; k < nv; ++k) {
        const bool lampHere = (i % every == every / 2 || nu <= every / 2) && (k % every == every / 2 || nv <= every / 2);
        downlight(w, b.u0 + du * ((float)i + .5f) / (float)nu, b.y1, b.v0 + dv * ((float)k + .5f) / (float)nv, lampHere ? power : 0, col);
    }
}

// The openings of a room to the street, with what hangs in them.
void Storey::windows(size_t r, std::vector<Way>& ways) {
    const Made& me = m_rooms[r];
    const TowerBody& body = bodyFor(t, plan);
    NyPart& q = part((int)r);
    for (const Window& o : m_windows) {
        const float edge = o.wall == 0 ? body.v0 : o.wall == 1 ? body.u1 : o.wall == 2 ? body.v1 : body.u0;
        const float d = (edge - plane(me.b, o.wall)) * outward(o.wall);
        if (d < .05f || d > .6f || o.a < lowOf(me.b, o.wall) + .02f || o.b > highOf(me.b, o.wall) - .02f) continue;
        const float y0 = std::max(o.y0, me.b.y0 + .05f), y1 = std::min(o.y1, me.b.y1 - .03f);
        ways.push_back({ o.wall, o.a, o.b, y0, y1 });
        const Face f = inner(t.plan, me.b, o.wall);
        const float qa = along(me.b, o.wall, o.a), qb = along(me.b, o.wall, o.b), x0 = std::min(qa, qb), x1 = std::max(qa, qb), deep = d - .02f;
        reveal(q.of(K::Plaster), f, { x0, x1, y0, y1 }, deep, me.look.f.dress.wall * .95f, true);
        Mesh& m = q.of(K::Metal);
        // Steel sashes in the old towers, one tall light in the glass ones.
        const float in = -deep + .05f, e = .028f;
        for (float x_ : { x0, x1 - 2 * e }) panel(m, f, x_, x_ + 2 * e, y0, y1, in, me.look.frame);
        for (float h : { y0, y1 - 2 * e }) panel(m, f, x0, x1, h, h + 2 * e, in, me.look.frame);
        if (!t.glass) { const float h = y0 + .46f * (y1 - y0); bar(m, f, x0, x1, h - e, h + e, in - .03f, in + .01f, me.look.frame, kNoEnds); }
        const uint32_t h = (uint32_t)(o.a * 91.0f) * 2654435761u ^ (uint32_t)(n * 7919 + o.wall * 131);
        const float r01 = (float)(h >> 12 & 1023u) / 1023.0f;
        switch (me.look.blind) {
        case Blind::None: break;
        case Blind::Venetian: {
            const float low = y1 - (y1 - y0) * (r01 < .5f ? .16f : r01 < .85f ? .42f : .93f);
            const int slats = std::max(3, (int)((y1 - low) / .055f));
            const Vec3 a = f.r * (.5f * (x1 - x0) - .02f), c = f.at(.5f * (x0 + x1), 0, -.13f), tilt = f.n * .020f + kUp * .012f;
            for (int i = 0; i < slats; ++i) {
                const Vec3 p = c + kUp * (y1 - .04f - (y1 - low - .06f) * (float)i / (float)slats - f.o.y);
                facing(m, kUp, p - a - tilt, p + a - tilt, p + a + tilt, p - a + tilt, me.look.cloth);
                facing(m, -kUp, p - a - tilt, p + a - tilt, p + a + tilt, p - a + tilt, me.look.cloth * .9f);
            }
            bar(m, f, x0 + .02f, x1 - .02f, y1 - .045f, y1, -.16f, -.10f, me.look.cloth * .9f, 0);
            break;
        }
        case Blind::Roller: {
            const float low = y1 - (y1 - y0) * (.10f + .5f * r01 * r01);
            panel(q.of(K::Plaster), f, x0 + .02f, x1 - .02f, low, y1, -.12f, me.look.cloth);
            rod(m, f.at(x0 + .02f, y1 - .03f - f.o.y, -.12f), f.at(x1 - .02f, y1 - .03f - f.o.y, -.12f), .022f, .022f, kSteel, 6);
            break;
        }
        case Blind::Net:
        case Blind::Drapes: {
            const float drawn = me.look.blind == Blind::Net ? .10f : r01 > .8f ? .48f : .17f, wide = (x1 - x0) * drawn + .12f;
            Mesh& c = q.of(K::Plaster);
            const float foot = me.look.blind == Blind::Net ? y0 - f.o.y - .05f : me.b.y0 - f.o.y + .05f;
            curtain(c, f, x0 - .16f, x0 - .16f + wide, foot, y1 - f.o.y + .06f, .07f, .035f, .13f, me.look.cloth, true);
            curtain(c, f, x1 + .16f - wide, x1 + .16f, foot, y1 - f.o.y + .06f, .07f, .035f, .13f, me.look.cloth, true);
            rod(m, f.at(x0 - .22f, y1 - f.o.y + .07f, .07f), f.at(x1 + .22f, y1 - f.o.y + .07f, .07f), .014f, .014f, kBrass, 6);
            break;
        }
        case Blind::Paper:
            if (r01 < .6f) panel(q.of(K::Plaster), f, x0 + .03f, x1 - .03f, y0 + (y1 - y0) * (.5f * r01), y1, in + .02f, Vec3(.56f, .50f, .38f));
            break;
        }
    }
}

void Storey::draw(size_t r) {
    const Made& me = m_rooms[r];
    if (me.well) return;
    const Box3& b = me.b;
    std::vector<Way> ways;
    for (const Hole& o : m_holes)
        for (int i = 0; i < 4; ++i)
            if (same(plane(o.b, (i + 2) & 3), plane(b, i)) && ((i & 1) == 0) == o.alongU && highOf(o.b, i) > lowOf(b, i) + .01f && lowOf(o.b, i) < highOf(b, i) - .01f)
                ways.push_back({ i, std::max(lowOf(o.b, i), lowOf(b, i)), std::min(highOf(o.b, i), highOf(b, i)), std::max(o.b.y0, b.y0), std::min(o.b.y1, b.y1) });
    const size_t before = ways.size();
    windows(r, ways);
    NyPart& q = part((int)r);
    // walls() asks for the finish the Works keeps: bare() has been there.
    const Finish& f = w.at((int)r).f;
    Dress dress = f.dress;
    if (me.look.bare && dress.skin == K::Plaster) dress.skin = K::Pavement;      // poured, not plastered
    walls(w.h, q, b, ways, dress);
    const float du = b.u1 - b.u0, dv = b.v1 - b.v0;
    if (f.ground == Ground::Boards) {
        const bool longU = du > dv;
        const float across = longU ? dv : du;
        const int count = std::min(60, std::max(1, (int)std::lround(across / f.grain)));
        std::vector<NyRect> cut;
        for (const Box3& o : me.holes) cut.push_back({ o.u0, o.v0, o.u1, o.v1 });
        for (int i = 0; i < count; ++i) {
            const float a = across * (float)i / (float)count, c = across * (float)(i + 1) / (float)count;
            const NyRect one = longU ? NyRect{ b.u0, b.v0 + a, b.u1, b.v0 + c } : NyRect{ b.u0 + a, b.v0, b.u0 + c, b.v1 };
            const Vec3 col = lerp(f.fa, f.fb, g.f());
            for (const NyRect& e : nyWithout(one, cut)) flat(w.h, q.of(K::Wood), e.x0, e.x1, e.z0, e.z1, b.y0, true, col);
        }
    } else {
        const bool sheet_ = f.ground == Ground::Plain || f.ground == Ground::Carpet;
        // A floor of five hundred square metres is not laid in tiles of a hand's width.
        const float grain = sheet_ ? 8.0f : std::max(f.grain, std::sqrt(du * dv / 900.0f));
        tiles(w.h, q.of(f.ground == Ground::Plain ? K::Pavement : f.ground == Ground::Carpet ? K::Plaster : K::Stone), b, b.y0, grain, me.holes, [&](int i, int k, int, int) {
            return sheet_ ? f.fa * (.97f + .012f * (float)((i * 3 + k * 5) % 5)) : f.ground == Ground::Checks ? ((i + k) & 1 ? f.fb : f.fa) : f.fa * (((i * 7 + k * 5) % 9) * .02f + .92f);
        });
    }
    std::vector<NyRect> cut;
    for (const Box3& o : me.holes) cut.push_back({ o.u0, o.v0, o.u1, o.v1 });
    for (const NyRect& e : nyWithout({ b.u0, b.v0, b.u1, b.v1 }, cut)) flat(w.h, q.of(me.look.bare ? K::Pavement : K::Plaster), e.x0, e.x1, e.z0, e.z1, b.y1, false, me.look.bare ? kConcrete * .8f : f.ceiling);
    if (me.look.bare) {                                        // what a ceiling hides: beams, a duct, pipes
        const bool longU = du > dv;
        const float len = longU ? du : dv, wide = longU ? dv : du;
        for (float s = 2.2f; s < len - 1; s += 4.4f) {
            if (longU) beamAlong(w, b.u0 + s, b.v0, b.u0 + s, b.v1, b.y1, .22f, .20f, K::Pavement, kConcrete * .85f);
            else beamAlong(w, b.u0, b.v0 + s, b.u1, b.v0 + s, b.y1, .22f, .20f, K::Pavement, kConcrete * .85f);
        }
        if (wide > 3.5f && len > 5) {
            auto p = [&](float along_, float side, float down) { return longU ? w.h.at(b.u0 + along_, b.y1 - down, b.v0 + side) : w.h.at(b.u0 + side, b.y1 - down, b.v0 + along_); };
            duct(w, p(.3f, .28f * wide, .42f), p(len - .3f, .28f * wide, .42f), .17f, kSteel * .9f);
            pipeRun(w, { p(.2f, .8f * wide, .26f), p(len - .2f, .8f * wide, .26f) }, .035f, kRed);
        }
    } else if (du * dv > 7.0f)
        for (float u = b.u0 + std::min(1.7f, .5f * du); u < b.u1; u += 3.6f)
            for (float v = b.v0 + std::min(1.9f, .5f * dv); v < b.v1; v += 3.6f) {       // sprinklers
                const Vec3 p = w.h.at(u, b.y1, v);
                rod(q.of(K::Metal), p, p - kUp * .05f, .022f, .012f, kBrass, 5);
                out.sprinklers.push_back(p);
            }
    w.h.room(b, me.look.ambient, me.look.muffle, me.name.substr(0, 31).c_str());
    (void)before;
}

void Storey::close() {
    if (m_closed) return;
    m_closed = true;
    const TowerBody& body = bodyFor(t, plan);
    std::vector<Box3> voids = m_carved;
    for (const Made& r : m_rooms) voids.push_back(r.b);
    for (const Hole& o : m_holes) voids.push_back(o.b);
    // On the roof and on a storey that has no walls yet only the floor is solid; what stands on it says so itself.
    if (n == t.storeys()) mass(w.s, { body.u0, body.u1, y - kTowerSlab, y, body.v0, body.v1 }, voids, Surface::Stone);
    else if (body.open) {
        mass(w.s, { body.u0, body.u1, y - kTowerSlab, y, body.v0, body.v1 }, voids, Surface::Stone);
        mass(w.s, { cu - towercore::kHalfU, cu + towercore::kHalfU, y, top, core0, core1 }, voids, Surface::Stone);
    } else
        mass(w.s, { body.u0, body.u1, y - kTowerSlab, top, body.v0, body.v1 }, voids, Surface::Stone);
    if (plan.body > 0) {                                       // the ledge where the tower steps back
        const TowerBody& under = t.bodies[(size_t)plan.body - 1];
        if (std::fabs(under.y1 - y) < .05f) mass(w.s, { under.u0, under.u1, y - kTowerSlab, y, under.v0, under.v1 }, { { body.u0, body.u1, y - 1, y + 1, body.v0, body.v1 } }, Surface::Stone);
    }
    for (size_t i = 0; i < m_rooms.size(); ++i) draw(i);
    // Between the rooms: jambs, casings, glass. A casing stands before the panelling it cuts, or the two flicker.
    constexpr float kProud = .055f;
    for (const Hole& o : m_holes) {
        const Box3& b = o.b;
        const float deep = o.alongU ? b.v1 - b.v0 : b.u1 - b.u0;
        const bool cased = o.casing.x + o.casing.y + o.casing.z > 0;
        NyPart& q = w.h.form(.5f * (b.u0 + b.u1), .5f * (b.v0 + b.v1));
        Mesh& m = q.of(o.glazed ? K::Metal : cased ? K::Wood : K::Plaster);
        const Vec3 col = cased ? o.casing * .9f : kWhitewash * .9f;
        if (deep > .01f) {
            auto side = [&](const Vec3& to, float ua, float va, float ub, float vb) {
                facing(m, to, t.plan.at(ua, b.y0, va), t.plan.at(ub, b.y0, vb), t.plan.at(ub, b.y1, vb), t.plan.at(ua, b.y1, va), col);
            };
            if (o.alongU) { side(t.plan.r, b.u0, b.v0, b.u0, b.v1); side(-t.plan.r, b.u1, b.v0, b.u1, b.v1); }
            else          { side(t.plan.in, b.u0, b.v0, b.u1, b.v0); side(-t.plan.in, b.u0, b.v1, b.u1, b.v1); }
            flat(w.h, m, b.u0, b.u1, b.v0, b.v1, b.y1, false, col);
            flat(w.h, o.glazed ? m : q.of(K::Stone), b.u0, b.u1, b.v0, b.v1, b.y0, true, o.glazed ? col : kSlate * 1.6f);
        }
        if (o.glazed) {
            const float uc = .5f * (b.u0 + b.u1), vc = .5f * (b.v0 + b.v1), len = o.alongU ? b.u1 - b.u0 : b.v1 - b.v0;
            const int bars = o.bars > 0 ? o.bars : std::max(1, (int)std::lround(len / 1.3f));
            for (int i = 0; i <= bars; ++i) {
                const float c = clampf(len * (float)i / (float)bars, .025f, len - .025f);
                const Vec3 p = o.alongU ? w.h.at(b.u0 + c, 0, vc) : w.h.at(uc, 0, b.v0 + c);
                beam(m, p + kUp * b.y0, p + kUp * b.y1, .022f, o.casing);
            }
            w.s.solid(o.alongU ? b.u0 : uc - .035f, o.alongU ? b.u1 : uc + .035f, b.y0, b.y1, o.alongU ? vc - .035f : b.v0, o.alongU ? vc + .035f : b.v1, Surface::Glass);
        }
        if (!cased) continue;
        for (const Made& r : m_rooms) {
            if (r.well) continue;
            for (int i = 0; i < 4; ++i) {
                if (((i & 1) == 0) != o.alongU || !same(plane(b, (i + 2) & 3), plane(r.b, i))) continue;
                const float c = o.alongU ? .5f * (b.u0 + b.u1) : .5f * (b.v0 + b.v1);
                if (c < lowOf(r.b, i) || c > highOf(r.b, i)) continue;
                const Face f = inner(t.plan, r.b, i);
                const float xa = along(r.b, i, lowOf(b, i)), xb = along(r.b, i, highOf(b, i)), a = std::min(xa, xb), e = std::max(xa, xb), wide = .07f;
                bar(m, f, a - wide, a, b.y0, b.y1, 0, kProud, o.casing, kNoFoot | kNoTop);
                bar(m, f, e, e + wide, b.y0, b.y1, 0, kProud, o.casing, kNoFoot | kNoTop);
                bar(m, f, a - wide, e + wide, b.y1, b.y1 + wide, 0, kProud, o.casing);
                if (o.glazed) bar(m, f, a - wide, e + wide, b.y0 - wide, b.y0, 0, .04f, o.casing);
            }
        }
    }
    for (const Made& r : m_rooms) {
        TowerRoom q;
        const Vec3 a = t.plan.at(r.b.u0, r.b.y0, r.b.v0), c = t.plan.at(r.b.u1, r.b.y1, r.b.v1);
        q.lo = Vec3(std::min(a.x, c.x), r.b.y0, std::min(a.z, c.z));
        q.hi = Vec3(std::max(a.x, c.x), r.b.y1, std::max(a.z, c.z));
        q.zone = r.look.zone;
        q.windows = plan.body >= 0 && (r.b.u0 < U0 + .05f || r.b.u1 > U1 - .05f || r.b.v0 < V0 + .05f || r.b.v1 > V1 - .05f);
        std::snprintf(q.name, sizeof q.name, "%s", r.name.c_str());
        out.places.push_back(q);
    }
}

bool onGlass(const Storey& k, int room, int wall) {
    const Box3& b = k.box(room);
    switch (wall & 3) {
    case 0:  return b.v0 < k.V0 + .05f;
    case 1:  return b.u1 > k.U1 - .05f;
    case 2:  return b.v1 > k.V1 - .05f;
    default: return b.u0 < k.U0 + .05f;
    }
}

} // namespace nytower

int TowerStorey::roomAt(const Vec3& p) const {
    int best = -1;
    float size = 1e9f;
    for (size_t i = 0; i < places.size(); ++i) {
        const TowerRoom& r = places[i];
        if (!r.has(p, .08f)) continue;
        const float s = (r.hi.x - r.lo.x) * (r.hi.z - r.lo.z);
        if (s < size) { size = s; best = (int)i; }
    }
    return best;
}

} // namespace pm
