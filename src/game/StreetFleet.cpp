// StreetFleet.cpp - see the header.
#include "StreetFleet.h"
#include "CarBody.h"
#include "../render/MeshReduce.h"
#include "../anim/Seated.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <mutex>

namespace pm {
namespace {

const Vec3 kWhite(.80f, .79f, .76f), kBlack(.018f, .019f, .022f), kSilver(.50f, .52f, .55f), kGraphite(.10f, .11f, .12f), kNavy(.02f, .045f, .16f),
           kRed(.52f, .03f, .028f), kWine(.20f, .02f, .03f), kGreen(.03f, .12f, .07f), kSand(.47f, .38f, .26f), kSky(.33f, .54f, .63f), kCab(.93f, .53f, .02f),
           kOwn(-1, 0, 0);          // the colour it is shown in everywhere else

// `common`: how many of them there are against the others. A street is grey saloons with a
// yellow cab in four; something out of a poster passes once in a while and is looked after.
struct Slot { NyCarId id; CarKind kind; NyCarSort sort; int year; float common; Vec3 paint[4]; };
const Slot kSlots[] = {
    { NyCarId::Pip,        CarKind::Hatchback, NyCarSort::Small,   1968,  3.0f, { kOwn, kWhite, kRed, kSand } },
    { NyCarId::Minnow,     CarKind::HotHatch,  NyCarSort::Small,   2014,  5.0f, { kSilver, kOwn, kWhite, kGraphite } },
    { NyCarId::Wisp,       CarKind::EV,        NyCarSort::Saloon,  2021,  7.0f, { kWhite, kOwn, kGraphite, kSilver } },
    { NyCarId::Errand,     CarKind::Kairo,     NyCarSort::Sports,  1992,  1.2f, { kOwn, kBlack, kWhite, kSilver } },
    { NyCarId::Halden,     CarKind::Sedan,     NyCarSort::Saloon,  2015, 12.0f, { kBlack, kSilver, kWhite, kNavy } },
    { NyCarId::Civility,   CarKind::Wagon,     NyCarSort::Estate,  2017,  9.0f, { kGraphite, kSilver, kOwn, kWhite } },
    { NyCarId::Cordelia,   CarKind::Comet,     NyCarSort::Coupe,   1970,  1.6f, { kOwn, kRed, kBlack, kGreen } },
    { NyCarId::Baronet,    CarKind::Rally,     NyCarSort::Saloon,  2005,  4.0f, { kOwn, kSilver, kWhite, kBlack } },
    { NyCarId::Homestead,  CarKind::Luft75,    NyCarSort::Coupe,   1975,  1.2f, { kOwn, kRed, kSand, kSilver } },
    { NyCarId::Outfield,   CarKind::Flux,      NyCarSort::Saloon,  2020,  5.0f, { kGraphite, kWhite, kOwn, kNavy } },
    { NyCarId::Evensong,   CarKind::Riviera,   NyCarSort::Open,    1986,   .5f, { kOwn, kOwn, kBlack, kWhite } },
    { NyCarId::Quillon,    CarKind::Stallion,  NyCarSort::Coupe,   2016,  4.0f, { kOwn, kBlack, kRed, kWhite } },
    { NyCarId::Razorbill,  CarKind::Cuneo,     NyCarSort::Sports,  1985,   .4f, { kOwn, kWhite, kBlack, kOwn } },
    { NyCarId::Cormorant,  CarKind::Sports,    NyCarSort::Sports,  2013,   .6f, { kOwn, kRed, kBlack, kSilver } },
    { NyCarId::Promenade,  CarKind::Muscle,    NyCarSort::Coupe,   2015,  3.0f, { kOwn, kBlack, kGraphite, kSilver } },
    { NyCarId::Skylight,   CarKind::Sora,      NyCarSort::Sports,  1992,   .8f, { kOwn, kBlack, kSilver, kWhite } },
    { NyCarId::Moonliner,  CarKind::Falke,     NyCarSort::Sports,  2017,  1.6f, { kSilver, kOwn, kBlack, kWhite } },
    { NyCarId::Tamarack,   CarKind::Summit,    NyCarSort::Tall,    2019, 10.0f, { kWhite, kGraphite, kOwn, kSilver } },
    { NyCarId::Escarpment, CarKind::SUV,       NyCarSort::Tall,    1983,  3.5f, { kOwn, kGreen, kWhite, kNavy } },
    { NyCarId::Drover,     CarKind::Shiden,    NyCarSort::Sports,  1999,  1.2f, { kOwn, kSilver, kWhite, kGraphite } },
    { NyCarId::Haymaker,   CarKind::Vector,    NyCarSort::Pickup,  2023,  1.6f, { kOwn, kOwn, kOwn, kGraphite } },
    { NyCarId::Stevedore,  CarKind::Saetta,    NyCarSort::Sports,  2008,   .5f, { kOwn, kGraphite, kWhite, kOwn } },
    { NyCarId::Packhorse,  CarKind::Van,       NyCarSort::Van,     2012,  9.0f, { kWhite, kWhite, kSilver, kNavy } },
    { NyCarId::Longshore,  CarKind::Tempesta,  NyCarSort::Sports,  2015,   .4f, { kOwn, kWhite, kGraphite, kOwn } },
    { NyCarId::Tallboy,    CarKind::BoxTruck,  NyCarSort::Lorry,   2009,  4.0f, { kWhite, kOwn, kSand, kSilver } },
    { NyCarId::Breadbox,   CarKind::Vortice,   NyCarSort::Sports,  2012,   .3f, { kOwn, kBlack, kWhite, kOwn } },
    { NyCarId::Lollop,     CarKind::Fiamma,    NyCarSort::Sports,  2016,   .3f, { kOwn, kBlack, kOwn, kSilver } },
    { NyCarId::Fareway,    CarKind::Sedan,     NyCarSort::Cab,     2015,  4.0f, { kCab, kCab, kCab, kCab } },
    { NyCarId::Embassy,    CarKind::Regent,    NyCarSort::Special, 2012,  1.4f, { kBlack, kOwn, kWhite, kGraphite } },
    { NyCarId::Requiem,    CarKind::Meridian,  NyCarSort::Sports,  1995,   .3f, { kOwn, kGraphite, kSilver, kOwn } },
    { NyCarId::Trestle,    CarKind::Monarque,  NyCarSort::Sports,  2017,   .3f, { kOwn, kBlack, kWhite, kGraphite } },
    { NyCarId::Spare,      CarKind::Arco,      NyCarSort::Sports,  2021,   .3f, { kOwn, kBlack, kSilver, kOwn } },
};
static_assert(sizeof(kSlots) / sizeof(kSlots[0]) == (size_t)kNyCars, "every place in the street has a car");

// Measured from the models by tests/street_fleet.cpp -sizes, in the axes of the physics: from the
// centre of mass, y from the road. The test says when a model has outgrown its line.
const StreetSize kSizes[(int)CarKind::Count] = {
#include "StreetFleetSizes.inl"
};

struct Fleet {
    std::string root;
    NyCarInfo info[kNyCars];
    Vec3 origin[kNyCars];
    std::shared_ptr<const NyCarModel> coarse[kNyCars][kNyCarLods][kNyCarLooks];     // the two coarser ones are kept: the snow asks for them again
    std::mutex lock[kNyCars];
};
std::unique_ptr<Fleet> g_fleet;

void append(SimpleMeshData& to, const SimpleMeshData& from) {
    const uint32_t base = (uint32_t)to.verts.size();
    to.verts.insert(to.verts.end(), from.verts.begin(), from.verts.end());
    for (uint32_t i : from.idx) to.idx.push_back(base + i);
}
void move(SimpleMeshData& m, const Vec3& by) { for (SimpleVertex& v : m.verts) v.pos += by; }
void finish(SimpleMeshData& m, float code) { for (SimpleVertex& v : m.verts) { v.uv[0] = code; v.uv[1] = 0; } }
bool enamel(const SimpleVertex& v) { return v.uv[0] == -1.f || v.uv[0] == -13.f; }

// The triangles of one kind out of a mesh of several.
template <class Pick> SimpleMeshData only(const SimpleMeshData& m, Pick pick) {
    SimpleMeshData o;
    std::vector<uint32_t> to(m.verts.size(), UINT32_MAX);
    for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
        if (!pick(m.verts[m.idx[i]])) continue;
        for (size_t k = 0; k < 3; ++k) {
            uint32_t& t = to[m.idx[i + k]];
            if (t == UINT32_MAX) { t = (uint32_t)o.verts.size(); o.verts.push_back(m.verts[m.idx[i + k]]); }
            o.idx.push_back(t);
        }
    }
    return o;
}

// What is left in the frame when a pane is gone: teeth along its edge.
SimpleMeshData teeth(const SimpleMeshData& pane) {
    SimpleMeshData o;
    std::vector<std::pair<uint32_t, uint32_t>> edge;
    auto same = [&](uint32_t a, uint32_t b) { return lengthSq(pane.verts[a].pos - pane.verts[b].pos) < 1e-8f; };
    Vec3 mid(0);
    for (const SimpleVertex& v : pane.verts) mid += v.pos / (float)pane.verts.size();
    for (size_t i = 0; i + 2 < pane.idx.size(); i += 3) for (size_t k = 0; k < 3; ++k) edge.push_back({ pane.idx[i + k], pane.idx[i + (k + 1) % 3] });
    if (edge.size() > 4000) return o;
    uint32_t dice = 77;
    for (size_t i = 0; i < edge.size(); ++i) {
        bool inner = false;
        for (size_t j = 0; j < edge.size() && !inner; ++j) inner = j != i && same(edge[i].first, edge[j].second) && same(edge[i].second, edge[j].first);
        if (inner) continue;
        const SimpleVertex a = pane.verts[edge[i].first], b = pane.verts[edge[i].second];
        dice = dice * 1664525u + 1013904223u;
        const float in = .03f + .10f * (float)(dice >> 24) / 255.0f, along = .25f + .5f * (float)(dice >> 16 & 255) / 255.0f;
        SimpleVertex c = a;
        c.pos = lerp(a.pos, b.pos, along);
        c.pos += normalizeSafe(mid - c.pos, Vec3(0)) * std::min(in, .4f * length(mid - c.pos));
        const uint32_t at = (uint32_t)o.verts.size();
        o.verts.push_back(a); o.verts.push_back(b); o.verts.push_back(c);
        o.idx.insert(o.idx.end(), { at, at + 1, at + 2 });
    }
    return o;
}

void box(SimpleMeshData& m, const Vec3& at, const Vec3& half, const Vec3& col, float code) {
    for (int a = 0; a < 3; ++a) for (int e = -1; e <= 1; e += 2) {
        Vec3 n(0), u(0), v(0);
        (&n.x)[a] = (float)e; (&u.x)[(a + 1) % 3] = 1; (&v.x)[(a + 2) % 3] = (float)e;
        const uint32_t base = (uint32_t)m.verts.size();
        for (int k = 0; k < 4; ++k) {
            SimpleVertex w;
            const Vec3 d = n + u * (k == 1 || k == 2 ? 1.0f : -1.0f) + v * (k >= 2 ? 1.0f : -1.0f);
            w.pos = at + Vec3(d.x * half.x, d.y * half.y, d.z * half.z);
            w.nrm = n; w.col = col; w.uv[0] = code;
            m.verts.push_back(w);
        }
        m.idx.insert(m.idx.end(), { base, base + 1, base + 2, base, base + 2, base + 3 });
    }
}

// Driven all winter: the lower half of the body has the road on it.
void soil(SimpleMeshData& m, float high) {
    for (SimpleVertex& v : m.verts) {
        const float low = saturate(1 - v.pos.y / (.55f * high)), k = .10f + .52f * low * low;
        v.col = lerp(v.col, Vec3(.20f, .18f, .155f), k * .6f) * (1 - .25f * k);
    }
}

// The street version of the car, moved to where a NyCarModel has its origin.
NyCarModel nearest(int slot, const std::string& root) {
    const Slot& s = kSlots[slot];
    const ChassisSpec ch = carChassis(s.kind);
    const Vec3 by = g_fleet->origin[slot] * -1.0f;
    CarBody::CityModel c;
    CarBody::buildCityModel(s.kind, ch, Vec3(1, 1, 1), false, c, root);
    NyCarModel m;
    m.id = (NyCarId)slot;
    SimpleMeshData skin = std::move(c.shell);
    for (const SimpleMeshData& p : c.panel) append(skin, p);
    m.paint = only(skin, enamel);
    m.trim = only(skin, [](const SimpleVertex& v) { return !enamel(v); });
    finish(c.cabin, 0);
    append(m.trim, c.cabin);
    for (const SimpleMeshData& p : c.glass) append(c.metal, p);
    finish(c.metal, 0);
    m.gloss = std::move(c.metal);
    for (int i = 0; i < LampCount; ++i) append(m.gloss, c.lamp[i]);
    const NyCarPane pane[GlassCount] = { NyCarPane::Screen, NyCarPane::Rear, NyCarPane::Left, NyCarPane::Right };
    for (int i = 0; i < GlassCount; ++i) m.pane[(int)pane[i]] = std::move(c.clear[i]);
    for (size_t i = 0; i + 2 < c.fixedGlass.idx.size(); i += 3) {                    // the rest of the windows goes with the side it is on
        const SimpleVertex& a = c.fixedGlass.verts[c.fixedGlass.idx[i]];
        SimpleMeshData& to = m.pane[(int)(a.pos.x < 0 ? NyCarPane::Left : NyCarPane::Right)];
        for (size_t k = 0; k < 3; ++k) { to.idx.push_back((uint32_t)to.verts.size()); to.verts.push_back(c.fixedGlass.verts[c.fixedGlass.idx[i + k]]); }
    }
    if (s.sort == NyCarSort::Cab) {                                                  // its light, and the chequers along the doors
        const float top = g_fleet->info[slot].high, z = .5f * (g_fleet->info[slot].cabF + g_fleet->info[slot].cabR) + .25f;
        const Vec3 up = g_fleet->origin[slot];
        box(m.trim, Vec3(0, top + .035f, z) + up, Vec3(.30f, .075f, .075f), Vec3(.86f, .84f, .76f), -2);
        box(m.trim, Vec3(0, top - .045f, z) + up, Vec3(.24f, .02f, .06f), Vec3(.03f, .03f, .03f), -2);
    }

    SimpleMeshData wheel;
    CarBody::buildCityWheel(ch.tyre.radius, ch.tyre.width, false, wheel, s.kind);
    const float toRear = clampf(ch.frontWeight, .2f, .8f) * ch.wheelbase, toFront = ch.wheelbase - toRear;
    for (int i = 0; i < 4; ++i) {
        m.wheelAt[i] = Vec3((wheelIsLeft(i) ? -.5f : .5f) * (wheelIsFront(i) ? ch.trackFront : ch.trackRear), ch.tyre.radius - ch.cgHeight, wheelIsFront(i) ? toFront : -toRear);
        SimpleMeshData w = wheel;
        move(w, m.wheelAt[i]);
        append(m.wheels, w);
        if (commercialCab(s.kind) && !wheelIsFront(i)) {                             // twins behind; the inner one is never seen to turn
            move(w, Vec3((wheelIsLeft(i) ? 1.0f : -1.0f) * (ch.tyre.width + .016f), 0, 0));
            append(m.trim, w);
        }
        m.wheelAt[i] += by;
    }
    m.wheel = std::move(wheel);

    auto lit = [&](NyCarLamp l, int a, int b, float out) {
        SimpleMeshData& to = m.lit[(int)l];
        append(to, c.lamp[a]);
        append(to, c.lamp[b]);
        for (SimpleVertex& v : to.verts) { v.pos += v.nrm * out; v.col = Vec3(std::max({ v.col.x, v.col.y, v.col.z })); }
        move(to, by);
    };
    lit(NyCarLamp::Head, LampHeadL, LampHeadR, .002f);
    lit(NyCarLamp::Tail, LampTailL, LampTailR, .002f);
    lit(NyCarLamp::Stop, LampTailL, LampTailR, .004f);
    lit(NyCarLamp::TurnLeft, LampHeadL, LampTailL, .006f);
    lit(NyCarLamp::TurnRight, LampHeadR, LampTailR, .006f);
    auto middle = [&](const SimpleMeshData& p) { Vec3 lo(1e9f), hi(-1e9f); for (const SimpleVertex& v : p.verts) { lo = minV(lo, v.pos); hi = maxV(hi, v.pos); } return p.verts.empty() ? Vec3(0) : (lo + hi) * .5f + by; };
    m.headAt[0] = middle(c.lamp[LampHeadL]); m.headAt[1] = middle(c.lamp[LampHeadR]);
    m.tailAt[0] = middle(c.lamp[LampTailL]); m.tailAt[1] = middle(c.lamp[LampTailR]);

    if (s.kind != CarKind::Vector) for (SimpleMeshData* p : { &m.paint, &m.trim }) mendNormals(*p);     // that one is made of flat sheets
    for (SimpleMeshData* p : { &m.paint, &m.trim, &m.gloss, &m.wheels }) move(*p, by);
    for (SimpleMeshData& p : m.pane) move(p, by);
    for (int i = 0; i < kNyCarPanes; ++i) m.shard[i] = teeth(m.pane[i]);

    // Under the wiper: a third of the way up the glass before the passenger.
    const SimpleMeshData& w = m.pane[(int)NyCarPane::Screen];
    float lo = 1e9f, hi = -1e9f;
    for (const SimpleVertex& v : w.verts) { lo = std::min(lo, v.pos.y); hi = std::max(hi, v.pos.y); }
    const Vec3 from(.24f, lerpf(lo, hi, .28f), 20);
    m.ticketAt = Vec3(.24f, lerpf(lo, hi, .28f), .25f * g_fleet->info[slot].len); m.ticketUp = Vec3(0, .5f, -.85f);
    float best = -1e9f;
    for (size_t i = 0; i + 2 < w.idx.size(); i += 3) {
        const Vec3 &a = w.verts[w.idx[i]].pos, &b = w.verts[w.idx[i + 1]].pos, &d = w.verts[w.idx[i + 2]].pos;
        const float area = (b.x - a.x) * (d.y - a.y) - (d.x - a.x) * (b.y - a.y);
        if (std::fabs(area) < 1e-7f) continue;
        const float u = ((from.x - a.x) * (d.y - a.y) - (d.x - a.x) * (from.y - a.y)) / area, v = ((b.x - a.x) * (from.y - a.y) - (from.x - a.x) * (b.y - a.y)) / area;
        if (u < -1e-3f || v < -1e-3f || u + v > 1.001f) continue;
        const float z = a.z + (b.z - a.z) * u + (d.z - a.z) * v;
        if (z <= best) continue;
        best = z;
        Vec3 n = normalizeSafe(cross(b - a, d - a), Vec3(0, 0, 1));
        if (n.z < 0) n = n * -1.0f;
        m.ticketAt = Vec3(from.x, from.y, z) + n * .012f;
        m.ticketUp = normalizeSafe(cross(n, Vec3(1, 0, 0)), Vec3(0, 1, 0));
        if (m.ticketUp.y < 0) m.ticketUp = m.ticketUp * -1.0f;
    }
    const Cockpit pit = cockpitFor(ch.cgHeight, ch.cabinClearance(), ch.bodyWidth, true, ch.cabForward);
    m.seat = pit.hip + by;
    m.rim = pit.wheelHub + by;
    return m;
}

// A wheel for across the street: the tyre whole and round, the rim as wedges of light and dark.
SimpleMeshData plainWheel(const SimpleMeshData& fine, float r, float wide, int n, bool both) {
    Vec3 light(0);
    int k = 0;
    for (const SimpleVertex& v : fine.verts) if (std::max({ v.col.x, v.col.y, v.col.z }) > .22f && std::sqrt(v.pos.y * v.pos.y + v.pos.z * v.pos.z) < .7f * r) { light += v.col; ++k; }
    light = k ? light / (float)k : Vec3(.42f, .43f, .45f);
    const Vec3 rubber(.030f, .030f, .032f);
    SimpleMeshData m;
    auto at = [&](int i, float q, float x, const Vec3& nrm, const Vec3& col, float code) {
        const float t = TWO_PI * (float)i / (float)n;
        SimpleVertex v;
        v.pos = Vec3(x, r * q * std::cos(t), r * q * std::sin(t));
        v.nrm = normalize(lengthSq(nrm) > 0 ? nrm : Vec3(0, std::cos(t), std::sin(t)));
        v.col = col; v.uv[0] = code;
        m.verts.push_back(v);
        return (uint32_t)m.verts.size() - 1;
    };
    auto quad = [&](uint32_t p, uint32_t q, uint32_t s, uint32_t t, bool turn) {
        if (turn) m.idx.insert(m.idx.end(), { p, s, q, p, t, s }); else m.idx.insert(m.idx.end(), { p, q, s, p, s, t });
    };
    const float x = .5f * wide;
    for (int i = 0; i < n; ++i) {
        const Vec3 out(0);
        quad(at(i, 1, -x, out, rubber, 0), at(i, 1, x, out, rubber, 0), at(i + 1, 1, x, out, rubber, 0), at(i + 1, 1, -x, out, rubber, 0), true);
        for (float e : { -1.0f, 1.0f }) {
            const Vec3 side(e, 0, 0);
            quad(at(i, 1, e * x, side, rubber, 0), at(i, .70f, e * x, side, rubber, 0), at(i + 1, .70f, e * x, side, rubber, 0), at(i + 1, 1, e * x, side, rubber, 0), e > 0);
            if (!both && e < 0) continue;
            const Vec3 col = n >= 10 && i % 2 ? light * .22f : n >= 10 ? light : light * .62f;
            const uint32_t p = at(i, .70f, e * (x - .015f), side, col, -2), q = at(i + 1, .70f, e * (x - .015f), side, col, -2), o = at(i, .02f, e * (x - .015f), side, col, -2);
            if (e > 0) m.idx.insert(m.idx.end(), { o, p, q }); else m.idx.insert(m.idx.end(), { o, q, p });
        }
    }
    return m;
}

// The same from across the street and from down the block. No interior: its windows are dark.
// Paint, trim and glass are folded as one skin, so that no slits open between them.
NyCarModel further(const NyCarModel& f, int lod) {
    static const struct { int skin; float small, weld; int round; } how[2] = { { 2300, .10f, .014f, 16 }, { 460, .40f, .045f, 8 } };
    const auto& h = how[lod - 1];
    const NyCarInfo& n = nyCarInfo(f.id);
    NyCarModel m;
    m.id = f.id; m.lod = lod;
    SimpleMeshData skin = f.paint, part = only(f.trim, [](const SimpleVertex& v) { return v.uv[0] != 0; });
    for (SimpleVertex& v : part.verts) v.uv[1] = 0;
    append(skin, part);
    part = f.gloss;
    for (SimpleVertex& v : part.verts) v.uv[1] = 1;                                  // to be told apart again
    append(skin, part);
    part = SimpleMeshData();
    for (const SimpleMeshData& p : f.pane) append(part, p);
    for (SimpleVertex& v : part.verts) { v.col = Vec3(.020f, .024f, .027f); v.uv[0] = -14.f; v.uv[1] = 1; }
    append(skin, part);
    const bool tall = n.sort == NyCarSort::Lorry;                                      // a wall that size is seen from the end of the street
    skin = reduceMesh(skin, { tall ? h.skin * 8 / 5 : h.skin, h.small, tall ? h.weld * .4f : h.weld });
    m.paint = only(skin, enamel);
    for (SimpleVertex& v : m.paint.verts) v.uv[1] = v.pos.y;
    m.trim = only(skin, [](const SimpleVertex& v) { return !enamel(v) && v.uv[1] < .5f; });
    m.gloss = only(skin, [](const SimpleVertex& v) { return !enamel(v) && v.uv[1] >= .5f; });
    // What one would see through a slit is the dark inside, not the street behind.
    const Vec3 dark(.012f, .012f, .013f);
    const float low = .62f * n.wheel, belt = n.belt - .10f;
    box(m.trim, Vec3(0, .5f * (low + belt), .5f * (n.axleF + n.axleR)), Vec3(.5f * n.wide - .24f, .5f * (belt - low), .5f * (n.axleF - n.axleR) - n.wheel - .06f), dark, -15.f);
    if (n.high > n.belt + .3f) box(m.trim, Vec3(0, belt + .29f * (n.high - belt), .5f * (n.cabF + n.cabR)), Vec3(.5f * n.wide - .44f, .29f * (n.high - belt), std::max(.5f * (n.cabF - n.cabR) - .45f, .05f)), dark, -15.f);

    m.wheel = plainWheel(f.wheel, n.wheel, carChassis(streetFleetKind(f.id)).tyre.width, h.round, lod == 1);
    for (int i = 0; i < 4; ++i) {
        m.wheelAt[i] = f.wheelAt[i];
        SimpleMeshData w = m.wheel;
        if (lod == 2 && wheelIsLeft(i)) for (SimpleVertex& v : w.verts) { v.pos.x = -v.pos.x; v.pos.z = -v.pos.z; v.nrm.x = -v.nrm.x; v.nrm.z = -v.nrm.z; }
        move(w, m.wheelAt[i]);
        append(m.wheels, w);
    }
    if (lod == 1) for (int i = 0; i < kNyCarLamps; ++i) m.lit[i] = reduceMesh(f.lit[i], { 60, .03f });
    else m.wheel = SimpleMeshData();
    for (int i = 0; i < 2; ++i) { m.headAt[i] = f.headAt[i]; m.tailAt[i] = f.tailAt[i]; }
    m.ticketAt = f.ticketAt; m.ticketUp = f.ticketUp;
    return m;
}

NyCarModel make(NyCarId id, int lod, int look) {
    const int slot = (int)id;
    std::lock_guard<std::mutex> hold(g_fleet->lock[slot]);
    auto& kept = g_fleet->coarse[slot];
    if (lod > 0 && kept[lod][look]) return *kept[lod][look];
    NyCarModel m = nearest(slot, g_fleet->root);
    const float high = g_fleet->info[slot].high;
    if (!kept[1][0]) for (int l = 1; l < kNyCarLods; ++l) for (int k = 0; k < kNyCarLooks; ++k) {
        NyCarModel q = further(m, l);
        q.look = k;
        if (k) for (SimpleMeshData* p : { &q.paint, &q.trim, &q.wheels, &q.wheel }) soil(*p, high);
        kept[l][k] = std::make_shared<const NyCarModel>(std::move(q));
    }
    if (lod > 0) return *kept[lod][look];
    m.look = look;
    if (look) for (SimpleMeshData* p : { &m.paint, &m.trim, &m.wheels }) soil(*p, high);
    return m;
}
const NyCarInfo& info(NyCarId id) { return g_fleet->info[(size_t)id]; }
} // namespace

bool    streetFleetOn() { return g_fleet != nullptr; }
CarKind streetFleetKind(NyCarId id) { return kSlots[(size_t)id].kind; }
int streetFleetSlot(int row) { return (int)kSlots[row].id; }
Vec3    streetFleetOrigin(NyCarId id) { return g_fleet ? g_fleet->origin[(size_t)id] : Vec3(0); }

StreetSize streetFleetMeasure(CarKind kind, const std::string& root) {
    const ChassisSpec s = carChassis(kind);
    CarBody::CityModel m;
    CarBody::buildCityModel(kind, s, Vec3(1, 1, 1), false, m, root);
    struct Box { Vec3 lo = Vec3(1e9f), hi = Vec3(-1e9f); void add(const SimpleMeshData& d) { for (const SimpleVertex& v : d.verts) { lo = minV(lo, v.pos); hi = maxV(hi, v.pos); } } };
    Box all, screen, rear, side;
    all.add(m.shell);
    for (int i = 0; i < PanelCount; ++i) if (i != PanelMirrorL && i != PanelMirrorR) all.add(m.panel[i]);
    screen.add(m.clear[GlassWindscreen]); rear.add(m.clear[GlassRear]); side.add(m.clear[GlassSideL]);
    StreetSize z;
    z.front = all.hi.z; z.rear = all.lo.z; z.wide = 2 * std::min(all.hi.x, .5f * s.bodyWidth + .05f); z.high = all.hi.y + s.cgHeight;
    z.belt = (side.hi.y > side.lo.y ? side.lo.y : screen.lo.y) + s.cgHeight + .06f;
    z.cabF = .5f * (screen.lo.z + screen.hi.z);
    // A van's rear windows stand in its tail doors, and some cars have none to speak of.
    z.cabR = rear.hi.z > rear.lo.z ? lerpf(rear.lo.z, rear.hi.z, .4f) : z.rear + .12f * (z.front - z.rear);
    if (commercialCab(kind)) z.cabR = z.rear + .05f;                                 // the load stands as high as the cab
    return z;
}
StreetSize streetFleetSize(CarKind kind) { return kSizes[(int)kind]; }

void streetFleet(const std::string& root) {
    if (g_fleet) return;
    auto f = std::make_unique<Fleet>();
    f->root = root;
    for (int i = 0; i < kNyCars; ++i) {
        const Slot& s = kSlots[i];
        const ChassisSpec c = carChassis(s.kind);
        const float toRear = clampf(c.frontWeight, .2f, .8f) * c.wheelbase, toFront = c.wheelbase - toRear;
        const StreetSize& o = kSizes[(int)s.kind];
        const float mid = .5f * (o.front + o.rear);
        NyCarInfo& n = f->info[i];
        n.make = n.name = carName(s.kind);
        n.year = s.year; n.sort = s.sort;
        n.len = o.front - o.rear; n.wide = o.wide; n.high = o.high;
        n.axleF = toFront - mid; n.axleR = -toRear - mid;
        n.wheel = c.tyre.radius; n.track = .5f * c.trackFront; n.mass = c.mass; n.common = s.common;
        n.belt = o.belt; n.cabF = o.cabF - mid; n.cabR = o.cabR - mid;
        for (int k = 0; k < 4; ++k) n.paint[k] = s.paint[k].x < 0 ? carPaint(s.kind) : s.paint[k];
        f->origin[i] = Vec3(0, -c.cgHeight, mid);
    }
    g_fleet = std::move(f);
    setNyCars(&info, &make);
}

} // namespace pm
