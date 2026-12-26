// The furniture as it stands: which model of a thing goes where this frame, and the
// few things among it that move by themselves.
#include "NyHomesKit.h"
#include <cstring>

namespace pm {
namespace {
using namespace nyhome;
constexpr float kSeen = 32.0f;                  // furniture is behind walls; from the street one sees none of it
const uint32_t kPhase = 7919u;
float hashf(uint32_t v) { v ^= v >> 15; v *= 0x2c1b3c6du; v ^= v >> 12; v *= 0x297a2d39u; v ^= v >> 15; return (float)(v >> 8) * (1.0f / 16777216.0f); }

int within(int thing) {                         // its place in its sort: what the drawing switches go by
    int n = 0;
    for (int i = 0; i < thing; ++i) n += homeThing(i).sort == homeThing(thing).sort;
    return n;
}
void tame(NyPart& p) {
    for (SimpleMeshData& m : p.skin) for (SimpleVertex& v : m.verts) {
        const float top = std::max({ v.col.x, v.col.y, v.col.z });
        if (top > .84f) v.col = v.col * (.84f / top);
        else if (top < .012f) v.col = v.col + Vec3(.010f, .010f, .010f);
    }
    for (SimpleVertex& v : p.glow.verts) { const float top = std::max({ v.col.x, v.col.y, v.col.z }); if (top > 1.0f) v.col = v.col * (1.0f / top); }
}
Mat4 frame(const Vec3& o, float yaw) { return matFromQuatPos(Quat::axisAngle(Vec3(0, 1, 0), yaw), o); }
Mat4 inSlot(const Mat4& at, const Vec3& p, float yaw = 0.0f) { return frame(p, yaw) * at; }
// Turned about its own z: clock hands and pendulums hang in the plane of the wall.
Mat4 swung(const Mat4& at, const Vec3& p, float a) { return matFromQuatPos(Quat::axisAngle(Vec3(0, 0, 1), a), p) * at; }

NyModel modelOf(NyPart&& p) { NyModel m; tame(p); p.range = kSeen; p.clean = true; m.part = std::move(p); return m; }

struct Known { int fish, train, record, clock, kitchen, lava, rocker; };
const Known& known() {
    static const Known k{ homeFind("Aquarium"), homeFind("Train set"), homeFind("Record player"), homeFind("Grandfather clock"), homeFind("Kitchen clock"), homeFind("Lava lamp"), homeFind("Gramophone") };
    return k;
}
}

void drawHomeThing(int thing, int look, NyPart& to, NyDetail& solids) {
    const HomeThing& t = homeThing(thing);
    const HomeLook& l = homeLook(t.coat, look);
    const Coat c{ l.a, l.b };
    const Pen p(to, solids, Frame{});
    const int n = within(thing);
    switch (t.sort) {
    case HomeSort::Beds:     drawBed(p, n, c); break;
    case HomeSort::Seats:    drawSeat(p, n, c); break;
    case HomeSort::Tables:   drawTable(p, n, c); break;
    case HomeSort::Storage:  drawStorage(p, n, c); break;
    case HomeSort::Lamps:    drawLamp(p, n, c); break;
    case HomeSort::Rugs:     drawRug(p, n, c); break;
    case HomeSort::Plants:   drawPlant(p, n, c); break;
    case HomeSort::Pictures: drawPicture(p, n, c); break;
    case HomeSort::Kitchen:  drawKitchen(p, n, c); break;
    case HomeSort::Music:    drawMusic(p, n, c); break;
    case HomeSort::Curios:   drawCurio(p, n, c); break;
    default:                 drawTrophy(p, n, c); break;
    }
    tame(to);
    layered(to);
}

namespace {
// Things made with their back at z = 0 that may also stand free, and the other way
// round: how far forward of the slot's point their own origin goes.
float forward(const HomeThing& t, const HomeSlot& s) {
    const bool drawnBacked = (t.slots & (1u << (int)HomeSlotKind::Bed | 1u << (int)HomeSlotKind::Sofa | 1u << (int)HomeSlotKind::Side | 1u << (int)HomeSlotKind::Wall | 1u << (int)HomeSlotKind::Top)) != 0
                          && std::strcmp(t.name, "Bowl of fruit") != 0;
    if (drawnBacked == homeSlotBacked(s.kind)) return 0.0f;
    return drawnBacked ? -.5f * t.d : .5f * t.d;
}
}

Mat4 homePlacedAt(const HomePlaced& p) {
    const HomePlan& plan = homePlan(p.home);
    const HomeSlot& s = plan.slots[(size_t)std::min(std::max(p.slot, 0), (int)plan.slots.size() - 1)];
    const HomeThing& t = homeThing(p.thing);
    float yaw = HALF_PI * (float)s.turn;
    // In a corner a thing turns to the middle of its room.
    if (s.kind == HomeSlotKind::Corner) {
        const HomeRoomPlan& r = plan.rooms[(size_t)s.room];
        const Vec3 to = (r.lo + r.hi) * .5f - s.at;
        const bool along = std::fabs(to.x) > std::fabs(to.z);
        yaw = along ? (to.x > 0 ? HALF_PI : -HALF_PI) : (to.z > 0 ? 0.0f : PI);
    }
    const Vec3 dir(std::sin(yaw), 0, std::cos(yaw));
    return frame(s.at + dir * forward(t, s), yaw);
}

void homePlacedSolids(const HomePlaced& p, std::vector<NewYork::Solid>& out) {
    // Each thing's boxes are drawn once, by the same pen that draws the thing.
    static const std::vector<std::vector<NewYork::Solid>> kOf = [] {
        std::vector<std::vector<NewYork::Solid>> all((size_t)homeThings());
        for (int i = 0; i < homeThings(); ++i) { NyPart part; NyDetail d; drawHomeThing(i, 0, part, d); all[(size_t)i] = d.solids; }
        return all;
    }();
    const Mat4 at = homePlacedAt(p);
    for (NewYork::Solid s : kOf[(size_t)std::min(std::max(p.thing, 0), homeThings() - 1)]) {
        s.center = transformPoint(at, s.center);
        if (std::fabs(at.m[0][0]) < .5f) std::swap(s.half.x, s.half.z);
        out.push_back(s);
    }
}

HomeFurniture::HomeFurniture() {
    for (int t = 0; t < homeThings(); ++t) {
        m_first.push_back((int)models.size());
        for (int l = 0; l < homeThing(t).looks(); ++l) { NyPart part; NyDetail d; drawHomeThing(t, l, part, d); models.push_back(modelOf(std::move(part))); }
    }
    NyDetail none;
    // Fish of three kinds, nose along +z.
    m_fish = (int)models.size();
    static const Vec3 kFin[3][2] = { { { .80f, .30f, .03f }, { .82f, .80f, .70f } }, { { .10f, .30f, .72f }, { .80f, .66f, .10f } }, { { .70f, .68f, .60f }, { .06f, .06f, .07f } } };
    for (int k = 0; k < 3; ++k) {
        NyPart part; Pen p(part, none, Frame{});
        const float l = k == 2 ? .030f : .024f, h = k == 2 ? .034f : .015f;
        p.ball(NySkin::Plaster, 0, 0, 0, .007f, h, l, kFin[k][0], 5, 7);
        p.sheet(p.of(NySkin::Plaster), Vec3(1, 0, 0), Vec3(0, 0, -l * .8f), Vec3(0, .016f, -l * 1.8f), Vec3(0, -.016f, -l * 1.8f), Vec3(0, 0, -l * .8f), kFin[k][1], true);
        p.sheet(p.of(NySkin::Plaster), Vec3(1, 0, 0), Vec3(0, h * .8f, l * .3f), Vec3(0, h * 1.6f, -l * .5f), Vec3(0, h * .7f, -l * .7f), Vec3(0, h * .7f, -l * .7f), kFin[k][1], true);
        for (float s : { -1.0f, 1.0f }) { p.ball(NySkin::Moulded, s * .0055f, h * .2f, l * .68f, .002f, .0025f, .0025f, ink::black, 2, 5); p.sheet(p.of(NySkin::Moulded), Vec3(s, 0, 0), Vec3(s * .0074f, -h * .85f, l * .10f), Vec3(s * .0074f, h * .85f, l * .10f), Vec3(s * .0074f, h * .8f, -l * .16f), Vec3(s * .0074f, -h * .8f, -l * .16f), kFin[k][1]); }
        models.push_back(modelOf(std::move(part)));
    }
    // An engine, and a carriage in two colours.
    m_train = (int)models.size();
    for (int k = 0; k < 3; ++k) {
        NyPart part; Pen p(part, none, Frame{});
        const Vec3 col = k ? (k == 1 ? ink::red * .9f : ink::cream) : ink::green * 1.4f;
        p.slab(NySkin::Enamel, -.013f, .013f, .010f, .016f, -.034f, .034f, ink::black, Whole);
        for (float s : { -1.0f, 1.0f }) for (float z : { -.022f, 0.0f, .022f }) p.pipe(p.of(NySkin::Ironwork), Vec3(s * .010f, .007f, z), Vec3(s * .0135f, .007f, z), .007f, .007f, k ? ink::iron : ink::red, 8);
        if (!k) {
            p.pipe(p.of(NySkin::Metal), Vec3(0, .027f, -.012f), Vec3(0, .027f, .032f), .0105f, .0105f, col, 9);
            p.slab(NySkin::Enamel, -.014f, .014f, .016f, .043f, -.034f, -.012f, col, Whole); p.slab(NySkin::Enamel, -.016f, .016f, .043f, .046f, -.037f, -.008f, ink::black, Whole);
            p.pipe(p.of(NySkin::Enamel), Vec3(0, .035f, .022f), Vec3(0, .050f, .022f), .0035f, .005f, ink::black, 7); p.ball(NySkin::Enamel, 0, .038f, .004f, .005f, .006f, .005f, ink::brass, 4, 6);
            p.disc(p.glow(), Vec3(0, .030f, .0325f), Vec3(0, 0, 1), .004f, ink::warm, 7);
        } else {
            p.slab(NySkin::Ironwork, -.014f, .014f, .016f, .042f, -.034f, .034f, col, Whole); p.slab(NySkin::Ironwork, -.0125f, .0125f, .042f, .046f, -.035f, .035f, ink::iron, Whole);
            for (float s : { -1.0f, 1.0f }) for (int i = 0; i < 5; ++i) p.sheet(p.glow(), Vec3(s, 0, 0), Vec3(s * .0145f, .028f, -.030f + .0125f * (float)i), Vec3(s * .0145f, .028f, -.022f + .0125f * (float)i), Vec3(s * .0145f, .037f, -.022f + .0125f * (float)i), Vec3(s * .0145f, .037f, -.030f + .0125f * (float)i), ink::warm);
        }
        models.push_back(modelOf(std::move(part)));
    }
    m_record = (int)models.size();
    {
        NyPart part; Pen p(part, none, Frame{});
        p.turnedOn(NySkin::Metal, 0, 0, 0, { { .118f, 0 }, { .118f, .002f }, { .040f, .002f } }, ink::black, 24); p.turnedOn(NySkin::Plaster, 0, .0005f, 0, { { .040f, .002f }, { .004f, .002f } }, ink::red, 14);
        p.floor(NySkin::Plaster, -.010f, .010f, .014f, .030f, .0036f, ink::cream);                 // so that one sees it turn
        for (int i = 0; i < 2; ++i) { const float a = PI * (float)i + .5f; for (int k = 0; k < 3; ++k) { const float r = .055f + .022f * (float)k; p.sheet(p.of(NySkin::Metal), Vec3(0, 1, 0), Vec3(r * std::sin(a), .0030f, r * std::cos(a)), Vec3(r * std::sin(a + .30f), .0030f, r * std::cos(a + .30f)), Vec3((r + .012f) * std::sin(a + .30f), .0030f, (r + .012f) * std::cos(a + .30f)), Vec3((r + .012f) * std::sin(a), .0030f, (r + .012f) * std::cos(a)), Vec3(.16f, .16f, .17f)); } }
        models.push_back(modelOf(std::move(part)));
    }
    m_hands = (int)models.size();
    for (int k = 0; k < 2; ++k) { NyPart part; Pen p(part, none, Frame{}); const float l = k ? .118f : .078f, w = k ? .0035f : .0055f; p.slab(NySkin::Enamel, -w, w, -.02f, l, 0, .0025f, ink::black, Whole); models.push_back(modelOf(std::move(part))); }
    m_pendulum = (int)models.size();
    { NyPart part; Pen p(part, none, Frame{}); bar(p, Vec3(0, 0, 0), Vec3(0, -.58f, 0), .003f, ink::brass); p.pipe(p.of(NySkin::Bronze), Vec3(0, -.60f, -.006f), Vec3(0, -.60f, .006f), .045f, .045f, ink::brass * 1.15f, 16); models.push_back(modelOf(std::move(part))); }
    m_lava = (int)models.size();
    for (int l = 0; l < kHomeLooks; ++l) { NyPart part; const Vec3 a = homeLook(HomeCoat::Paint, l).a; nymesh::ball(part.glow, Vec3(0, 0, 0), Vec3(1, 1, 1), a * (.95f / std::max({ a.x, a.y, a.z })), 7, 10); models.push_back(modelOf(std::move(part))); }
}

int HomeFurniture::model(int thing, int look) const {
    const int t = std::min(std::max(thing, 0), homeThings() - 1);
    return m_first[(size_t)t] + std::min(std::max(look, 0), homeThing(t).looks() - 1);
}

void HomeFurniture::update(double seconds, float hour, const Vec3& eye) {
    for (NyModel& m : models) m.at.clear();
    const Known& k = known();
    const float t = (float)std::fmod(seconds, 86400.0);
    for (int i = 0; i < (int)m_all.size(); ++i) {
        const HomePlaced& p = m_all[(size_t)i];
        const Mat4 at = homePlacedAt(p);
        if (length(Vec3(at.m[3][0], at.m[3][1], at.m[3][2]) - eye) > kSeen + 4.0f) continue;
        models[(size_t)model(p.thing, p.look)].at.push_back(at);
        if (p.thing == k.fish) {
            for (int f = 0; f < 7; ++f) {                          // each on a long loop of its own; it looks where it goes
                const float a = 6.2831853f * hashf((uint32_t)f * kPhase + 3u), s = .10f + .05f * hashf((uint32_t)f * kPhase + 5u);
                auto where = [&](float u) { return Vec3(.44f * std::sin(s * u + a), .99f + .045f * (float)(f - 3) * .9f + .02f * std::sin(.7f * u + a), .20f + .13f * std::sin(s * 1.62f * u + 2 * a)); };
                const Vec3 q = where(t), d = where(t + .2f) - q;
                models[(size_t)(m_fish + f % 3)].at.push_back(inSlot(at, q, std::atan2(d.x, d.z) + .16f * std::sin(9 * t + a)));
            }
        } else if (p.thing == k.train) {
            // The oval of the board (NyHomesPleasures.cpp): two straights and two half circles.
            const float r = .26f, half = .24f, round = 4 * half + TWO_PI * r;
            for (int c = 0; c < 4; ++c) {
                float s = std::fmod(.24f * t - .078f * (float)c + 40.0f * round, round);
                Vec3 q; float yaw;
                if (s < 2 * half) { q = Vec3(-half + s, 0, r); yaw = HALF_PI; }
                else if ((s -= 2 * half) < PI * r) { const float a = s / r; q = Vec3(half + r * std::sin(a), 0, r * std::cos(a)); yaw = HALF_PI + a; }
                else if ((s -= PI * r) < 2 * half) { q = Vec3(half - s, 0, -r); yaw = -HALF_PI; }
                else { s -= 2 * half; const float a = s / r; q = Vec3(-half - r * std::sin(a), 0, -r * std::cos(a)); yaw = -HALF_PI + a; }
                models[(size_t)(m_train + (c ? 1 + c % 2 : 0))].at.push_back(inSlot(at, q + Vec3(0, .7285f, 0), yaw));
            }
        } else if (p.thing == k.record) models[(size_t)m_record].at.push_back(inSlot(at, Vec3(-.045f, .1395f, .185f), playing == i ? 3.49f * t : .4f));
        else if (p.thing == k.rocker) models[(size_t)m_record].at.push_back(inSlot(at, Vec3(0, .1775f, .19f), playing == i ? 8.17f * t : .9f));
        else if (p.thing == k.clock || p.thing == k.kitchen) {
            const bool big = p.thing == k.clock;
            const float h = hour + (big ? 0.0f : 4.0f / 60.0f);    // the kitchen's is fast
            const Vec3 o = big ? Vec3(0, 1.63f, .2605f) : Vec3(0, .18f, .042f);
            models[(size_t)m_hands].at.push_back(swung(at, o, TWO_PI * h / 12.0f));
            models[(size_t)(m_hands + 1)].at.push_back(swung(at, o + Vec3(0, 0, .003f), TWO_PI * (h - std::floor(h))));
            if (big) models[(size_t)m_pendulum].at.push_back(swung(at, Vec3(0, 1.36f, .13f), .055f * std::sin(PI * t)));
        } else if (p.thing == k.lava) {
            for (int b = 0; b < 4; ++b) {
                const float u = .11f * t + 1.7f * (float)b, y = .235f + .078f * std::sin(u), w = .016f - .0032f * (float)b, n = .40f - .75f * (y - .13f);
                const Vec3 q(.010f * std::sin(1.3f * u + (float)b), y, .072f + .008f * std::cos(1.1f * u));
                models[(size_t)(m_lava + p.look)].at.push_back(matScale(Vec3(w * (1 + n * .3f), w * (1.25f + .3f * std::sin(2 * u)), w * (1 + n * .3f))) * inSlot(at, q));
            }
        }
    }
}

void HomeFurniture::lights(std::vector<CityLamp>& out) const {
    for (const HomePlaced& p : m_all) {
        const HomeThing& t = homeThing(p.thing);
        if (t.sort != HomeSort::Lamps) continue;
        const Mat4 at = homePlacedAt(p);
        CityLamp l;
        l.pos = transformPoint(at, Vec3(0, t.h * .82f, t.d > .2f && (t.slots & (1u << (int)HomeSlotKind::Corner)) ? 0.0f : .5f * t.d + .10f));
        l.color = t.coat == HomeCoat::Shade ? lerp(Vec3(1.0f, .72f, .42f), homeLook(t.coat, p.look).a, .25f) : t.coat == HomeCoat::Paint ? lerp(Vec3(1, .8f, .6f), homeLook(t.coat, p.look).a, .7f) : Vec3(1.0f, .74f, .45f);
        l.intensity = t.h > 1.0f ? 80.0f : 45.0f;
        l.range = t.h > 1.0f ? 6.5f : 4.5f;
        out.push_back(l);
    }
}

std::unique_ptr<HomeFurniture> makeNyHomes() { return std::make_unique<HomeFurniture>(); }

} // namespace pm
