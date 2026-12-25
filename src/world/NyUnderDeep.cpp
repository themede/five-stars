// NyUnderDeep.cpp - the thirteen deep stations of the two lines that go under the
// river: a platform between two tubes, fifteen metres down, and from its end a long
// shaft with a stair in the middle and a moving stair on either side.
//
// They were built in one decade by one board, so the bones are the same everywhere;
// what is laid over them is not. Each has a roof, a kind of light and something on
// the walls across the track that belongs to the place above it, so that a rider who
// looks up from a paper knows where he is before he has found the name.
#include "NyUnder.h"
#include "NySubwayKit.h"
#include <algorithm>
#include <cmath>

namespace pm { namespace nysub {
using namespace nymesh;

Shaft shaftOf(int id) {
    const Station& t = stationAt(id);
    Shaft q;
    if (t.layout != Layout::Deep) return q;
    const Rect2 box = boxOf(id);
    const float m = middle(t.line, t.mid), e = (float)t.end;
    const int rises = (int)std::lround((kHallY - t.platformY()) / 0.178f);
    q.any = true; q.station = id; q.mid = m; q.rises = rises; q.dir = -t.end;
    q.foot = (t.end > 0 ? box.s1 : box.s0) + e * 1.3f;
    q.top = q.foot + e * kDeepRun * (float)(rises - 1);
    q.wall = (t.end > 0 ? box.s1 : box.s0) + e * kShaft;
    q.yTop = kHallY; q.yBot = t.platformY();
    return q;
}

std::pair<float, float> platformMiddles(int id) {
    const Platform p = platformsOf(id)[0];
    return { 0.5f * (p.r.a0 + p.r.a1), p.edges & 2 ? 1.0f : -1.0f };
}

namespace {
enum class Roof : int { Ribs = 0, Vault, Coffers, Timber, Stripes, Night, Panels, Sky };
enum class Motif : int { Enamel = 0, Star, Porthole, Rope, Tree, Bulbs, Steel, Fan, Kiln, Moon, Hedge, Globe, Meadow };
struct Character { Roof roof; Motif motif; bool columns; const char* mural; };
const Character kCharacter[13] = {
    { Roof::Ribs,    Motif::Enamel,   false, "Enamel by the mile: the board bought it cheap" },
    { Roof::Vault,   Motif::Star,     false, "Two hundred stars, one for each man who dug here" },
    { Roof::Coffers, Motif::Porthole, true,  "Portholes: the river is behind that wall, and leans on it" },
    { Roof::Timber,  Motif::Rope,     false, "A rope as long as the walk that made it" },
    { Roof::Vault,   Motif::Tree,     false, "Lindens of glass for a parkway that lost its own" },
    { Roof::Stripes, Motif::Bulbs,    false, "Four thousand bulbs, and one man to change them" },
    { Roof::Coffers, Motif::Steel,    true,  "The end of the line, and the start of another" },
    { Roof::Vault,   Motif::Fan,      false, "Fans in plaster, after a theatre that burned" },
    { Roof::Ribs,    Motif::Kiln,     false, "The kilns, lit from behind by a forty watt fire" },
    { Roof::Night,   Motif::Moon,     false, "The sky as it stood the night they broke through" },
    { Roof::Coffers, Motif::Hedge,    true,  "Hawthorn in flower, tile by tile" },
    { Roof::Panels,  Motif::Globe,    true,  "The fair of tomorrow, some time ago" },
    { Roof::Sky,     Motif::Meadow,   false, "Grass, and weather that never comes to anything" } };

class Deep {
public:
    Deep(Kit& kit, int station) : k(kit), id(station), t(stationAt(station)), l(lookOf(station)), c(kCharacter[(station - 17) % 13]), w(wayOf(t.line)),
        box(boxOf(station)), y(t.platformY()), m(middle(t.line, t.mid)), isle(platformsOf(station)[0].r) {}

    void run() {
        shell();
        platform();
        roof();
        for (int i = 0; i < kBays; ++i) {
            const float s = lerpf(box.s0, box.s1, ((float)i + 0.5f) / (float)kBays);
            for (int side : { -1, 1 }) wallBay(side, s, i);
            middleBay(s, i);
        }
        signs();
        shaft();
        k.room(w, box, t.rail - 0.4f, y + kCrown + 0.2f, 0.20f, 0.88f, t.name);
        if (t.host < 0) k.out.labels.push_back({ t.name, Vec3(t.avenue, 0, t.cross), 2 });
    }

private:
    static constexpr int kBays = 20;
    static constexpr float kSpring = 3.5f, kCrown = 5.3f;    // over the platform: where the roof leaves the wall, and its top
    bool vaulted() const { return c.roof != Roof::Coffers && c.roof != Roof::Panels; }
    Vec3 roofAt(float u, float s) const {                    // u from 0 at one wall to 1 at the other
        const float a = lerpf(-t.wall, t.wall, u);
        if (!vaulted()) return w.p(m + a, y + kSpring + 0.45f, s);
        return w.p(m + a, y + kSpring + (kCrown - kSpring) * std::sqrt(std::max(1.0f - sq(a / t.wall), 0.0f)), s);
    }

    void shell() {
        const float bed = t.rail - 0.30f, top = y + kSpring + (vaulted() ? 0.0f : 0.45f);
        for (int e : { 0, 1 }) {
            Wall q{ true, e ? box.a1 : box.a0 - 0.3f, 0.3f, box.s0, box.s1, bed, top, l.tile, l.tile, e ? 1 : 2, c.motif == Motif::Kiln ? S::Brick : S::Plaster, {} };
            k.wall(w, q);
        }
        k.deck(w, box, bed - 0.3f, bed, {}, ink::soot * 0.9f, ink::soot, Top, S::Stone, false);
        k.solid(w, box.a0 - 0.3f, bed - 0.3f, box.s0, box.a1 + 0.3f, t.rail - kBed, box.s1);
        const std::vector<int> on = onLine(t.line);
        for (int e : { -1, 1 }) {
            const float s = e > 0 ? box.s1 : box.s0;
            const bool closed = id == (e < 0 ? on.front() : on.back()), stair = e == t.end;
            Wall q{ false, e > 0 ? s : s - 0.3f, 0.3f, box.a0, box.a1, bed, top, l.tile * 0.8f, l.tile * 0.8f, 3, S::Plaster, {} };
            if (!closed) {                               // a mouth for both tubes, or one each side of the stair
                const float high = t.rail + kClear;
                if (stair) { q.gaps.push_back({ box.a0, m - 2.0f, bed, high }); q.gaps.push_back({ m + 2.0f, box.a1, bed, high }); }
                else q.gaps.push_back({ box.a0, box.a1, bed, high });
            }
            if (stair) q.gaps.push_back({ m - 1.7f, m + 1.7f, y, y + 2.75f });
            k.wall(w, q);
            // From the wall's top to the curve of the roof.
            const float f = s - (float)e * 0.002f;
            if (vaulted()) for (int i = 0; i < 16; ++i) {
                const float u = (float)i / 16.0f, v = (float)(i + 1) / 16.0f;
                const Vec3 a = roofAt(u, f), b = roofAt(v, f), a0(a.x, y + kSpring - 0.01f, a.z), b0(b.x, y + kSpring - 0.01f, b.z);
                if (a.y - a0.y < 0.02f) tri(k.mesh(Shell, S::Plaster, a), w.along() * (float)-e, a0, b0, b, l.tile * 0.8f);
                else if (b.y - b0.y < 0.02f) tri(k.mesh(Shell, S::Plaster, a), w.along() * (float)-e, a0, b0, a, l.tile * 0.8f);
                else facing(k.mesh(Shell, S::Plaster, a), w.along() * (float)-e, a0, b0, b, a, l.tile * 0.8f);
            }
        }
    }

    void platform() {
        const int n = (int)std::ceil((isle.s1 - isle.s0) / 5.0f);
        for (int i = 0; i < n; ++i) {
            const float s0 = lerpf(isle.s0, isle.s1, (float)i / (float)n), s1 = lerpf(isle.s0, isle.s1, (float)(i + 1) / (float)n);
            k.box(Shell, S::Pavement, w, isle.a0, y - 0.2f, s0, isle.a1, y, s1, l.floor, Top);
            for (int e : { 0, 1 }) {
                const float a = e ? isle.a1 : isle.a0, in = e ? -1.0f : 1.0f;
                k.box(Shell, S::Stone, w, a, y - 0.22f, s0, a + in * 0.35f, y, s1, ink::concrete, (e ? A1 : A0) | Low);
                k.box(Shell, S::Stone, w, a + in * 0.35f, t.rail - 0.3f, s0, a + in * 0.40f, y - 0.22f, s1, ink::soot, e ? A1 : A0);
                k.box(Base, S::Plaster, w, a + in * 0.03f, y, s0, a + in * 0.50f, y + 0.012f, s1, ink::yellow, Top);
                k.box(Fine, S::Pavement, w, a + in * 0.50f, y, s0, a + in * 0.62f, y + 0.010f, s1, l.band, Top);
                for (float s = s0 + 0.15f; s < s1; s += 0.31f) for (float d : { 0.16f, 0.34f }) k.box(Close, S::Plaster, w, a + in * (d - 0.045f), y, s, a + in * (d + 0.045f), y + 0.022f, s + 0.09f, ink::yellow * 1.15f, Top);
            }
            for (int j = -1; j <= 1; ++j) k.box(Close, S::Pavement, w, m + 1.1f * (float)j - 0.02f, y, s0, m + 1.1f * (float)j + 0.02f, y + 0.007f, s1, l.floor * 0.6f, Top);
            k.box(Close, S::Pavement, w, isle.a0 + 0.65f, y, s0 - 0.02f, isle.a1 - 0.65f, y + 0.006f, s0 + 0.02f, l.floor * 0.6f, Top);
        }
        k.solid(w, isle.a0, t.rail - 0.6f, isle.s0, isle.a1, y, isle.s1);
        // The end away from the stairs: a gate, and seven steps to the track.
        const int e = -t.end;
        const float f = (float)e, s = e > 0 ? isle.s1 : isle.s0;
        k.box(Base, S::Stone, w, isle.a0, t.rail - 0.3f, s, isle.a1, y, s, ink::concrete * 0.8f, e > 0 ? S1 : S0);
        const Flight down{ m - 0.6f, m + 0.6f, s, y, t.rail - kBed, kTread, 0, e, 7 };
        stepsDown(k, w, down, { ink::concrete, ink::concrete * 0.7f, ink::yellow * 0.8f, S::Stone, false }, t.rail - 0.6f);
        for (float a : { m - 0.6f, m + 0.6f }) handrail(k, w, down, a, ink::steel);
        railing(k, w.p(isle.a0 + 0.12f, y, s - f * 0.12f), w.p(m - 0.65f, y, s - f * 0.12f), 1.1f, 0.16f, ink::yellow * 0.8f, true);
        railing(k, w.p(m + 0.65f, y, s - f * 0.12f), w.p(isle.a1 - 0.12f, y, s - f * 0.12f), 1.1f, 0.16f, ink::yellow * 0.8f, true);
        const Panel q = panelOn(w, false, s - f * 0.17f, -e, m + 1.8f, y + 0.72f);
        board(k.mesh(Fine, S::Metal, q.o), q, -0.42f, -0.17f, 0.42f, 0.17f, 0, 0.015f, ink::red);
        paintWord(k.mesh(Close, S::Metal, q.o), q, "STAFF ONLY", 0, 0, 0.10f, 0.02f, ink::white);
        const Panel g = panelOn(w, false, e > 0 ? box.s1 : box.s0, -e, m, y);
        k.place(NyUse::Look, w.p(m + 1.6f, y, s - f * 1.4f), std::atan2(-g.n.x, -g.n.z), c.mural, 1.3f);
    }

    // ---- overhead ------------------------------------------------------------------
    void roof() {
        const int parts = vaulted() ? 16 : 4;
        const float len = (box.s1 - box.s0) / (float)kBays;
        for (int b = 0; b < kBays; ++b) {
            const float s0 = box.s0 + len * (float)b, s1 = s0 + len, mid = 0.5f * (s0 + s1);
            for (int i = 0; i < parts; ++i) {
                const float u0 = (float)i / (float)parts, u1 = (float)(i + 1) / (float)parts, um = 0.5f * (u0 + u1);
                const Vec3 p = roofAt(u0, s0), q = roofAt(u1, s0), r = roofAt(u1, s1), s = roofAt(u0, s1), n = w.p(m, y, mid) - roofAt(um, mid);
                Vec3 col = l.ceiling * (0.92f + 0.12f * hash01((uint32_t)(b * 41 + i)));
                if (c.roof == Roof::Stripes) col = (b & 1) ? Vec3(.50f, .06f, .05f) : Vec3(.66f, .60f, .48f);
                if (c.roof == Roof::Sky) col = lerp(Vec3(.30f, .46f, .62f), Vec3(.56f, .60f, .60f), sq(std::fabs(2.0f * um - 1.0f)));
                facing(k.mesh(Shell, c.motif == Motif::Kiln ? S::Brick : S::Plaster, p), n, p, q, r, s, col);
                if (!vaulted()) continue;
                const Vec3 in = normalize(n);
                rib(p, q, in, s0, b);
            }
            if (!vaulted()) flat(s0, s1, b);
            else if (c.roof == Roof::Night) stars(b, s0, len);
            else if (c.roof == Roof::Sky) clouds(b, s0, len);
            lights(mid, b);
        }
    }
    void rib(const Vec3& p, const Vec3& q, const Vec3& in, float, int bay) {
        const Vec3 L = w.along();
        auto band = [&](Layer lay, S skin, float half, float deep, const Vec3& col) {
            const Vec3 d = in * deep, z = L * half;
            SimpleMeshData& g = k.mesh(lay, skin, p);
            facing(g, in, p + d - z, q + d - z, q + d + z, p + d + z, col);
            for (float e : { -1.0f, 1.0f }) facing(g, L * e, p + z * e, q + z * e, q + z * e + d, p + z * e + d, col * 0.8f);
        };
        switch (c.roof) {
        case Roof::Ribs:    band(Base, S::Stone, 0.30f, 0.26f, ink::concrete * 1.2f); band(Fine, S::Metal, 0.05f, 0.30f, l.band); break;
        case Roof::Vault:   band(Base, S::Plaster, 0.22f, 0.12f, l.band); band(Fine, S::Plaster, 0.12f, 0.14f, l.accent); break;
        case Roof::Timber:  band(Base, S::Wood, 0.13f, 0.34f, Vec3(.30f, .19f, .10f)); if (bay & 1) band(Fine, S::Metal, 0.16f, 0.10f, ink::black); break;
        case Roof::Stripes: {
            band(Base, S::Metal, 0.05f, 0.09f, ink::brass);
            const Vec3 o = (p + q) * 0.5f + in * 0.14f;
            ball(k.glow(Fine, o), o, Vec3(0.055f, 0.055f, 0.055f), Vec3(1.0f, .80f, .50f), 4, 6);
            break;
        }
        case Roof::Night:   band(Fine, S::Metal, 0.025f, 0.04f, Vec3(.42f, .44f, .50f)); break;
        default: break;
        }
    }
    void flat(float s0, float s1, int b) {
        const float h = y + kSpring + 0.45f;
        k.box(Base, S::Plaster, w, m - t.wall, h - 0.35f, s0 - 0.18f, m + t.wall, h, s0 + 0.18f, l.ceiling * 0.8f, Low | S0 | S1);
        for (float a : { -4.4f, -2.2f, 0.0f, 2.2f, 4.4f }) k.box(Fine, S::Plaster, w, m + a - 0.12f, h - 0.24f, s0 + 0.18f, m + a + 0.12f, h, s1 - 0.18f, l.ceiling * 0.86f, Low | A0 | A1);
        if (c.roof != Roof::Panels) return;
        for (float a : { -1.1f, 1.1f }) {                    // a ceiling of light, a third of it dead
            const bool on = hash01((uint32_t)(b * 13 + (a > 0) + id)) > 0.3f;
            const Vec3 p = w.p(m + a, h - 0.10f, 0.5f * (s0 + s1)), A = w.across() * 0.92f, L = w.along() * (0.5f * (s1 - s0) - 0.26f);
            facing(on ? k.glow(Base, p) : k.mesh(Base, S::Plaster, p), Vec3(0, -1, 0), p - A - L, p + A - L, p + A + L, p - A + L, on ? Vec3(.52f, .52f, .48f) : Vec3(.44f, .44f, .42f));
        }
    }
    void stars(int b, float s0, float len) {
        for (int i = 0; i < 26; ++i) {
            const uint32_t q = (uint32_t)(b * 97 + i * 13 + 5);
            const float u = 0.12f + 0.76f * hash01(q), s = s0 + len * hash01(q + 1u), r = 0.012f + 0.022f * hash01(q + 2u) * hash01(q + 3u) + (i == 0 ? 0.02f : 0.0f);
            const Vec3 p = roofAt(u, s), n = normalize(w.p(m, y, s) - p), A = normalize(cross(w.along(), n)), o = p + n * 0.03f;
            const Vec3 col = i % 5 == 0 ? Vec3(1.0f, .80f, .56f) : Vec3(.74f, .84f, 1.0f);
            facing(k.glow(i < 5 ? Base : Fine, o), n, o - A * r, o - w.along() * r, o + A * r, o + w.along() * r, col);
        }
    }
    void clouds(int b, float s0, float len) {
        for (int i = 0; i < 2; ++i) {
            const uint32_t q = (uint32_t)(b * 31 + i * 7 + 3);
            const float u = 0.22f + 0.56f * hash01(q), s = s0 + len * hash01(q + 1u);
            for (int j = 0; j < 5; ++j) {
                const float v = u + 0.024f * (float)(j - 2), z = s + 0.42f * (float)(j - 2) * (hash01(q + 9u) - 0.2f), r = 0.26f + 0.22f * hash01(q + 20u + (uint32_t)j);
                const Vec3 p = roofAt(clampf(v, 0.05f, 0.95f), z), n = normalize(w.p(m, y, z) - p), A = normalize(cross(w.along(), n)), o = p + n * (0.045f + 0.004f * (float)j);
                for (int g = 0; g < 9; ++g) { const float a0 = TWO_PI * (float)g / 9.0f, a1 = TWO_PI * (float)(g + 1) / 9.0f; tri(k.mesh(Fine, S::Plaster, o), n, o, o + (A * std::cos(a0) + w.along() * std::sin(a0)) * r, o + (A * std::cos(a1) + w.along() * std::sin(a1)) * r, Vec3(.68f, .69f, .68f)); }
            }
        }
    }
    void lights(float s, int b) {
        const Vec3 white(1.0f, .95f, .84f), warm(1.0f, .82f, .56f);
        const bool soft = c.roof == Roof::Timber || c.roof == Roof::Stripes || c.motif == Motif::Kiln || c.motif == Motif::Fan;
        if (c.roof != Roof::Panels) {
            const float h = vaulted() ? y + 3.15f : y + kSpring - 0.05f, top = roofAt(0.5f, s).y;
            if (c.motif == Motif::Fan || c.roof == Roof::Timber) {       // globes on a yoke
                const Vec3 p = w.p(m, h + 0.1f, s);
                bar(k.mesh(Fine, S::Metal, p), p, Vec3(p.x, top, p.z), 0.018f, ink::brass * 0.7f);
                bar(k.mesh(Fine, S::Metal, p), p - w.across() * 0.7f, p + w.across() * 0.7f, 0.022f, ink::brass * 0.8f);
                for (float e : { -0.7f, 0.0f, 0.7f }) ball(k.glow(Base, p), p + w.across() * e - Vec3(0, 0.14f, 0), Vec3(0.13f, 0.13f, 0.13f), Vec3(1.0f, .86f, .60f), 6, 10);
            } else for (float a : { -0.9f, 0.9f }) {
                const Vec3 p = w.p(m + a, h, s);
                tubeLight(k, p, w.along(), 1.35f, soft ? Vec3(.95f, .80f, .56f) : ink::tube);
                for (float d : { -1.0f, 1.0f }) bar(k.mesh(Close, S::Metal, p), p + w.along() * d, Vec3(p.x, roofAt(0.5f + a / (2.0f * t.wall), s).y, p.z) + w.along() * d, 0.008f, ink::dark);
            }
        }
        if (b % 2 == 0) k.lamp(w.p(m, y + 2.85f, s), soft ? warm : white, 190.0f, 15.0f);
    }

    // ---- the walls across the tracks -----------------------------------------------------
    void wallBay(int side, float s, int i) {
        const float half = 0.5f * (box.s1 - box.s0) / (float)kBays;
        const Panel p = panelOn(w, true, side > 0 ? box.a1 : box.a0, -side, s, y);
        plate(k.mesh(Base, S::Plaster, p.o), p, -half, 2.62f, half, 2.98f, 0.012f, l.band);
        plate(k.mesh(Base, S::Stone, p.o), p, -half, -1.35f, half, -0.15f, 0.02f, ink::soot);
        SimpleMeshData& near_ = k.mesh(Close, S::Plaster, p.o);
        for (float h : { 2.58f, 2.98f }) plate(near_, p, -half, h, half, h + 0.035f, 0.016f, l.accent);
        for (float h = 0.2f; h < 2.5f; h += 0.38f) plate(near_, p, -half, h, half, h + 0.007f, 0.004f, l.tile * 0.72f);
        if (i % 4 == 1) { nameTablet(k, p.moved(0, 1.35f), t.name, l); return; }
        if (i % 4 == 3) { for (float x : { -1.25f, 1.25f }) poster(k, p.moved(x, 0.45f), i * 3 + side + id + (x > 0)); return; }
        motif(p, half, i + (side > 0 ? 100 : 0));
    }
    // One picture to a bay. Everything is a hand's breadth of tile or enamel on the wall.
    void motif(const Panel& p, float half, int n) {
        SimpleMeshData& a = k.mesh(Base, S::Plaster, p.o);
        SimpleMeshData& b = k.mesh(Fine, S::Plaster, p.o);
        const float z = 0.014f;
        switch (c.motif) {
        case Motif::Enamel:                              // three sheets, each hung a little out of line
            for (int j = 0; j < 3; ++j) {
                const float x = -1.5f + 1.5f * (float)j, d = 0.02f * (float)((n + j) % 3);
                board(k.mesh(Base, S::Metal, p.o), p, x - 0.70f, 0.30f + d, x + 0.70f, 2.40f + d, 0.0f, 0.045f, j == n % 3 ? l.band : l.tile * 0.9f);
                for (float e : { -0.62f, 0.62f }) for (float h : { 0.38f, 2.30f }) disc(k.mesh(Close, S::Metal, p.o), p, x + e, h + d, 0.018f, 0.048f, ink::steel, 6);
            }
            break;
        case Motif::Star:
            for (int j = 0; j < 9; ++j) {
                const float x = -half + 2.0f * half * hash01((uint32_t)(n * 17 + j)), h = 0.5f + 1.8f * hash01((uint32_t)(n * 19 + j)), r = 0.09f + 0.10f * hash01((uint32_t)(n * 23 + j));
                for (int g = 0; g < 4; ++g) { const float q = HALF_PI * (float)g; const float cx = std::cos(q), sx = std::sin(q); tri(b, p.n, p.at(x + cx * r, h + sx * r, z), p.at(x - sx * r * 0.3f + cx * 0.0f, h + cx * r * 0.3f, z), p.at(x + sx * r * 0.3f, h - cx * r * 0.3f, z), j % 3 ? l.accent : Vec3(.62f, .48f, .16f)); }
            }
            break;
        case Motif::Porthole:
            for (float x : { -1.3f, 1.3f }) {
                disc(k.mesh(Base, S::Metal, p.o), p, x, 1.35f, 0.62f, 0.020f, ink::brass * 0.9f, 20);
                disc(k.glow(Base, p.o), p, x, 1.35f, 0.50f, 0.026f, Vec3(.05f, .24f, .36f), 20);
                for (int j = 0; j < 8; ++j) { const float q = TWO_PI * (float)j / 8.0f; disc(k.mesh(Close, S::Metal, p.o), p, x + 0.56f * std::cos(q), 1.35f + 0.56f * std::sin(q), 0.03f, 0.03f, ink::steel, 6); }
                const float f = x + 0.3f * (hash01((uint32_t)n) - 0.5f), h = 1.25f + 0.2f * hash01((uint32_t)n + 3u);        // something swims by, and has for years
                tri(k.mesh(Fine, S::Plaster, p.o), p.n, p.at(f - 0.16f, h, 0.032f), p.at(f + 0.10f, h + 0.07f, 0.032f), p.at(f + 0.10f, h - 0.07f, 0.032f), Vec3(.02f, .05f, .07f));
                tri(k.mesh(Fine, S::Plaster, p.o), p.n, p.at(f + 0.08f, h, 0.032f), p.at(f + 0.20f, h + 0.08f, 0.032f), p.at(f + 0.20f, h - 0.08f, 0.032f), Vec3(.02f, .05f, .07f));
            }
            break;
        case Motif::Rope:                                // one line, looped from peg to peg the length of the wall
            for (int j = 0; j < 12; ++j) {
                const float u = (float)j / 12.0f, v = (float)(j + 1) / 12.0f;
                auto sag = [&](float q) { return 2.05f - 0.75f * std::sin(PI * std::fmod(q * 2.0f, 1.0f)); };
                bar(k.mesh(Fine, S::Wood, p.o), p.at(-half + 2 * half * u, sag(u), 0.07f), p.at(-half + 2 * half * v, sag(v - 1e-4f), 0.07f), 0.034f, Vec3(.46f, .35f, .19f));
            }
            for (float x : { -half + 0.02f, 0.0f }) board(k.mesh(Fine, S::Wood, p.o), p, x - 0.06f, 1.92f, x + 0.06f, 2.18f, 0, 0.12f, ink::wood * 0.7f);
            for (int j = 0; j < 4; ++j) disc(b, p, 0.9f, 0.75f, 0.42f - 0.1f * (float)j, z + 0.004f * (float)j, j & 1 ? Vec3(.16f, .11f, .07f) : Vec3(.46f, .35f, .19f), 16);
            break;
        case Motif::Tree:
            for (float x : { -1.25f, 1.25f }) {
                line(a, p, x, 0.2f, x, 1.5f, 0.07f, z, Vec3(.20f, .13f, .07f));
                for (int j = 0; j < 8; ++j) { const float q = hash01((uint32_t)(n * 11 + j)) * TWO_PI, r = 0.42f * std::sqrt(hash01((uint32_t)(n * 13 + j))); disc(a, p, x + r * std::cos(q) * 1.2f, 1.75f + r * std::sin(q), 0.30f, z + 0.002f * (float)(j + 1), Vec3(.10f, .30f, .10f) * (0.7f + 0.6f * hash01((uint32_t)(n + j * 5))), 9); }
            }
            break;
        case Motif::Bulbs:                               // an arch of light, as over the gate of the fair
            for (int j = 0; j <= 14; ++j) {
                const float q = PI * (float)j / 14.0f; const Vec3 o = p.at(-1.7f * std::cos(q), 0.5f + 1.75f * std::sin(q), 0.05f);
                ball(k.glow(Fine, p.o), o, Vec3(0.05f, 0.05f, 0.05f), j % 3 ? Vec3(1.0f, .82f, .5f) : Vec3(1.0f, .28f, .16f), 4, 6);
            }
            for (int j = 0; j < 8; ++j) { const float q = PI * (float)j / 8.0f, r = PI * (float)(j + 1) / 8.0f; tri(a, p.n, p.at(0, 0.5f, z), p.at(-1.6f * std::cos(q), 0.5f + 1.65f * std::sin(q), z), p.at(-1.6f * std::cos(r), 0.5f + 1.65f * std::sin(r), z), j & 1 ? Vec3(.50f, .06f, .05f) : Vec3(.64f, .58f, .46f)); }
            break;
        case Motif::Steel:
            for (int j = 0; j < 6; ++j) board(k.mesh(Base, S::Metal, p.o), p, -half + 0.06f, 0.30f + 0.36f * (float)j, half - 0.06f, 0.58f + 0.36f * (float)j, 0, 0.03f + 0.012f * (float)(j & 1), ink::steel * (1.1f + 0.12f * (float)((j + n) % 3)));
            break;
        case Motif::Fan:
            for (int j = 0; j < 9; ++j) { const float q = PI * (float)j / 9.0f, r = PI * (float)(j + 1) / 9.0f; tri(a, p.n, p.at(0, 0.45f, z), p.at(1.55f * std::cos(q), 0.45f + 1.85f * std::sin(q), z), p.at(1.55f * std::cos(r), 0.45f + 1.85f * std::sin(r), z), j & 1 ? l.band : l.accent); }
            disc(b, p, 0, 0.45f, 0.30f, 0.02f, l.tile, 16);
            break;
        case Motif::Kiln:
            for (float x : { -1.3f, 1.3f }) {            // a mouth, with the fire behind it
                plate(k.glow(Base, p.o), p, x - 0.42f, 0.45f, x + 0.42f, 1.35f, 0.012f, Vec3(.85f, .28f, .05f));
                disc(k.glow(Base, p.o), p, x, 1.35f, 0.42f, 0.011f, Vec3(.85f, .28f, .05f), 16);
                for (int j = 0; j < 9; ++j) { const float q = PI * ((float)j + 0.5f) / 9.0f; block(k.mesh(Fine, S::Brick, p.o), p.at(x + 0.55f * std::cos(q), 1.35f + 0.55f * std::sin(q), 0.05f), (p.r * std::cos(q) + Vec3(0, 1, 0) * std::sin(q)) * 0.12f, (Vec3(0, 1, 0) * std::cos(q) - p.r * std::sin(q)) * 0.08f, p.n * 0.05f, Vec3(.40f, .16f, .09f)); }
                for (int j = 0; j < 6; ++j) line(k.mesh(Fine, S::Metal, p.o), p, x - 0.36f + 0.145f * (float)j, 0.45f, x - 0.36f + 0.145f * (float)j, 1.68f, 0.014f, 0.03f, ink::black);
            }
            break;
        case Motif::Moon: {                              // a phase to each bay
            const float phase = std::cos(TWO_PI * (float)(n % 20) / 20.0f);
            disc(k.glow(Base, p.o), p, 0, 1.35f, 0.72f, 0.012f, Vec3(.42f, .43f, .38f), 26);
            const int sides = 14;                        // what the earth hides of it, as two ellipse halves
            for (int j = 0; j < sides; ++j) {
                const float q = -HALF_PI + PI * (float)j / (float)sides, r = -HALF_PI + PI * (float)(j + 1) / (float)sides;
                facing(k.mesh(Base, S::Plaster, p.o), p.n, p.at(-0.74f * std::cos(q), 1.35f + 0.74f * std::sin(q), 0.018f), p.at(phase * 0.74f * std::cos(q) + 0.001f, 1.35f + 0.74f * std::sin(q), 0.018f), p.at(phase * 0.74f * std::cos(r) + 0.001f, 1.35f + 0.74f * std::sin(r), 0.018f), p.at(-0.74f * std::cos(r), 1.35f + 0.74f * std::sin(r), 0.018f), l.tile * 0.9f);
            }
            break;
        }
        case Motif::Hedge:
            for (int j = 0; j < 22; ++j) { const float x = -half + 2 * half * hash01((uint32_t)(n * 29 + j)), h = 0.35f + 1.5f * hash01((uint32_t)(n * 31 + j)); disc(a, p, x, h, 0.20f, 0.010f + 0.0004f * (float)j, Vec3(.10f, .24f, .08f) * (0.7f + 0.7f * hash01((uint32_t)j)), 7); }
            for (int j = 0; j < 26; ++j) { const float x = -half + 2 * half * hash01((uint32_t)(n * 37 + j)), h = 0.35f + 1.6f * hash01((uint32_t)(n * 41 + j)); disc(b, p, x, h, 0.055f, 0.024f, j % 3 ? Vec3(.68f, .60f, .60f) : Vec3(.62f, .26f, .32f), 5); }
            break;
        case Motif::Globe:                               // meridians, parallels, three rings that go round it
            disc(a, p, 0, 1.38f, 0.92f, 0.010f, Vec3(.05f, .20f, .46f), 24);
            for (int j = -2; j <= 2; ++j) {
                const float x = 0.36f * (float)j, h = std::sqrt(std::max(sq(0.92f) - sq(x), 0.0f));
                line(b, p, x, 1.38f - h, x, 1.38f + h, 0.012f, 0.016f, ink::steel * 1.7f); line(b, p, -h, 1.38f + x, h, 1.38f + x, 0.012f, 0.017f, ink::steel * 1.7f);
            }
            for (int g = 0; g < 2; ++g) for (int j = 0; j < 16; ++j) {
                auto at = [&](int q) { const float u = TWO_PI * (float)q / 16.0f, tilt = g ? 0.5f : -0.4f; const float x = 1.35f * std::cos(u), h = 0.28f * std::sin(u); return Vec3(x * std::cos(tilt) - h * std::sin(tilt), 1.38f + x * std::sin(tilt) * 0.55f + h, 0); };
                const Vec3 u = at(j), v = at(j + 1);
                line(b, p, u.x, u.y, v.x, v.y, 0.02f, 0.022f, Vec3(.62f, .30f, .03f));
            }
            break;
        case Motif::Meadow:
            for (int j = 0; j < 34; ++j) {
                const float x = -half + 2 * half * ((float)j + hash01((uint32_t)(n * 43 + j))) / 34.0f, h = 0.5f + 0.9f * hash01((uint32_t)(n * 47 + j)), lean = 0.25f * (hash01((uint32_t)(n * 53 + j)) - 0.3f);
                tri(a, p.n, p.at(x - 0.045f, 0.05f, z), p.at(x + 0.045f, 0.05f, z), p.at(x + lean, h, z + 0.002f), Vec3(.14f, .32f, .09f) * (0.7f + 0.7f * hash01((uint32_t)j)));
                if (j % 5 == 0) disc(b, p, x + lean, h, 0.05f, z + 0.006f, j % 2 ? Vec3(.62f, .52f, .08f) : Vec3(.60f, .16f, .14f), 6);
            }
            break;
        }
    }

    // ---- down the middle of the platform ----------------------------------------------------
    void middleBay(float s, int i) {
        const float h = y + kSpring + 0.45f;
        if (c.columns) for (float e : { -1.85f, 1.85f }) {
            const float a = m + e, half = 0.5f * (box.s1 - box.s0) / (float)kBays, q = s - half;
            if (q < isle.s0 + 1.0f || q > isle.s1 - 1.0f) continue;
            const Vec3 at = w.p(a, y, q);
            if (c.motif == Motif::Globe || c.motif == Motif::Steel) {
                rod(k.mesh(Base, S::Metal, at), at, at + Vec3(0, h - y - 0.35f, 0), 0.17f, 0.17f, ink::steel * 1.4f, 12);
                for (float r : { 0.0f, 1.5f }) rod(k.mesh(Fine, S::Metal, at), at + Vec3(0, r, 0), at + Vec3(0, r + 0.14f, 0), 0.20f, 0.20f, l.band, 12);
            } else {
                k.box(Base, S::Plaster, w, a - 0.22f, y, q - 0.22f, a + 0.22f, h - 0.35f, q + 0.22f, l.tile, Round);
                for (float r : { 0.0f, 1.55f }) k.box(Fine, S::Plaster, w, a - 0.232f, y + r, q - 0.232f, a + 0.232f, y + r + 0.2f, q + 0.232f, r > 0 ? l.band : l.base, Whole);
            }
            k.solid(w, a - 0.2f, y, q - 0.2f, a + 0.2f, h - 0.35f, q + 0.2f, Surface::Stone);
        }
        if (s < isle.s0 + 4.0f || s > isle.s1 - 4.0f) return;
        const Vec3 at = w.p(m, y, s);
        switch (i % 5) {
        case 1: case 3:                                  // two benches, back to back
            for (float e : { -1.0f, 1.0f }) bench(k, w.p(m + e * 0.26f, y, s), w.across() * e, ink::wood * 1.1f, (i % 10 == 1) == (e > 0));
            break;
        case 2: {                                        // a board to read, with the map on one side
            for (float d : { -0.86f, 0.86f }) bar(k.mesh(Fine, S::Metal, at), w.p(m, y, s + d), w.p(m, y + 2.4f, s + d), 0.045f, l.steel);
            const Panel p = Panel::facing(w.p(m + 0.04f, y + 0.55f, s), w.across());
            const Panel q = Panel::facing(w.p(m - 0.04f, y + 0.55f, s), -w.across());
            systemMap(k, p, id);
            for (float x : { -0.42f }) poster(k, q.moved(x + 0.42f, 0.1f), i + id);
            k.solid(w, m - 0.08f, y, s - 0.9f, m + 0.08f, y + 2.4f, s + 0.9f, Surface::Metal);
            break;
        }
        case 4: litterBin(k, w.p(m, y, s + 1.2f), l.steel); break;
        default: break;
        }
    }

    void signs() {
        const std::vector<int> on = onLine(t.line);
        const char *up = stationAt(on.back()).name, *down = stationAt(on.front()).name;
        const float h = y + 2.72f;
        for (float u : { -0.55f, 0.15f, 0.75f }) {
            const float s = t.mid + u * t.half;
            // Over each edge, where the train standing there is bound.
            for (int e : { -1, 1 }) hangingSign(k, panelOn(w, true, m + (float)e * 2.75f, -e, s, h), e > 0 ? up : down, e > 0 ? 0 : 2, marksOf(t), roofAt(0.5f + (float)e * 2.75f / (2.0f * t.wall), s).y);
        }
        const float s = t.end > 0 ? isle.s1 - 6.0f : isle.s0 + 6.0f;
        hangingSign(k, panelOn(w, false, s, -t.end, m, h), t.host >= 0 ? "EXIT AND TRANSFER" : "EXIT TO STREET", 1, t.host >= 0 ? marksOf(stationAt(t.host)) : 0, roofAt(0.5f, s).y);
        // Where the line goes from here, on the end wall.
        const Panel p = panelOn(w, false, t.end > 0 ? box.s1 : box.s0, -t.end, m, y + 3.05f);
        board(k.mesh(Fine, S::Metal, p.o), p, -2.0f, -0.16f, 2.0f, 0.24f, 0, 0.04f, ink::black);
        paintWord(k.mesh(Fine, S::Metal, p.o), p, t.name, 0, 0.04f, std::min(0.26f, 0.26f * 3.4f / wordWide(t.name, 0.26f)), 0.046f, ink::white);
    }

    // ---- the long way up -------------------------------------------------------------------
    void shaft() {
        const Shaft q = shaftOf(id);
        const float d = (float)q.dir, a0 = m - 1.7f, a1 = m + 1.7f, start = q.foot + d * 1.3f, gate = q.wall;     // start: the platform's end wall
        const float rise = (q.yTop - q.yBot) / (float)q.rises, high = kHallY + 2.6f, low = q.yBot + 2.75f;
        const float s0 = std::min(start, gate), s1 = std::max(start, gate);
        // Floor at the foot and at the head, the steps between: every one a box.
        k.box(Shell, S::Pavement, w, a0, q.yBot - 0.1f, std::min(start, q.foot), a1, q.yBot, std::max(start, q.foot), l.floor, Top);
        k.solid(w, a0, q.yBot - 0.4f, std::min(start, q.foot), a1, q.yBot, std::max(start, q.foot));
        k.box(Shell, S::Pavement, w, a0, q.yTop - 0.1f, std::min(q.top, gate), a1, q.yTop, std::max(q.top, gate), l.floor, Top);
        k.solid(w, a0, q.yTop - 0.4f, std::min(q.top, gate) - (gate < q.top ? 0.05f : 0.0f), a1, q.yTop, std::max(q.top, gate) + (gate > q.top ? 0.05f : 0.0f));      // under the hall's own a little: no seam
        const Vec3 tread = ink::concrete * 1.15f, riser = ink::concrete * 0.8f;
        for (int i = 1; i <= q.rises; ++i) {
            const float s = q.top + d * kDeepRun * (float)(i - 1), e = s + d * kDeepRun, h = q.yTop - rise * (float)i;
            SimpleMeshData& g = k.mesh(Base, S::Stone, w.p(m, h, s));
            facing(g, w.along() * d, w.p(m - kLane0, h, s), w.p(m + kLane0, h, s), w.p(m + kLane0, h + rise, s), w.p(m - kLane0, h + rise, s), riser);
            if (i == q.rises) break;
            facing(g, Vec3(0, 1, 0), w.p(m - kLane0, h, s), w.p(m + kLane0, h, s), w.p(m + kLane0, h, e), w.p(m - kLane0, h, e), tread * (0.93f + 0.07f * hash01((uint32_t)i * 7919u)));
            k.box(Close, S::Plaster, w, m - kLane0, h, e - d * 0.045f, m + kLane0, h + 0.004f, e, ink::yellow, Top);
            k.solid(w, a0, h - 0.55f, s - d * 0.01f, a1, h, e, Surface::Concrete);
        }
        // Walls: seen from inside, and low down also from the tubes on either side.
        for (int e : { 0, 1 }) {
            Wall v{ true, e ? a1 : a0 - 0.3f, 0.3f, s0, s1, q.yBot - 0.8f, high, l.tile, ink::soot * 1.4f, 3, S::Plaster, {} };
            if (!e) std::swap(v.low, v.high);
            k.wall(w, v);
        }
        const float slope = (high - low) / (q.top - start);
        auto roofY = [&](float s) { return d < 0 ? (s > q.top ? high : low + slope * (s - start)) : (s < q.top ? high : low + slope * (s - start)); };
        const int n = 10;
        for (int i = 0; i < n; ++i) {
            const float s = lerpf(start, q.top, (float)i / (float)n), e = lerpf(start, q.top, (float)(i + 1) / (float)n), mid = 0.5f * (s + e);
            facing(k.mesh(Shell, S::Plaster, w.p(m, roofY(s), s)), Vec3(0, -1, 0), w.p(a0, roofY(s), s), w.p(a1, roofY(s), s), w.p(a1, roofY(e), e), w.p(a0, roofY(e), e), l.ceiling);
            const float f0 = lerpf(q.yBot, q.yTop, clampf((s - q.foot) / (q.top - q.foot), 0.0f, 1.0f)), f1 = lerpf(q.yBot, q.yTop, clampf((e - q.foot) / (q.top - q.foot), 0.0f, 1.0f));
            for (int side : { 0, 1 }) {                  // cards one passes one after the other, and a band that goes down with the steps
                const float a = side ? a1 - 0.012f : a0 + 0.012f;
                const Vec3 o = w.across() * (side ? -1.0f : 1.0f);
                for (int j = 0; j < 2; ++j) { const float g = j ? 2.02f : 0.95f, z = j ? 0.16f : 0.06f; facing(k.mesh(Base, S::Plaster, w.p(a, f0, s)), o, w.p(a, f0 + g, s), w.p(a, f1 + g, e), w.p(a, f1 + g + z, e), w.p(a, f0 + g + z, s), j ? l.band : l.accent); }
                if (i == 0 || i == n - 1) continue;
                const Panel p = Panel::facing(w.p(side ? a1 : a0, 0.5f * (f0 + f1) + 1.18f, mid), o);
                static const Vec3 ground[5] = { { .60f, .42f, .12f }, { .08f, .20f, .40f }, { .46f, .08f, .07f }, { .10f, .32f, .28f }, { .56f, .54f, .48f } };
                static const char* const word[5] = { "GALE PIANOS", "DORSEY RYE", "THE COMET", "PINE SOAP", "STAND RIGHT" };
                const int v = (i * 2 + side + id) % 5;
                board(k.mesh(Fine, S::Plaster, p.o), p, -0.30f, 0.0f, 0.30f, 0.74f, 0, 0.02f, ground[v]);
                paintWord(k.mesh(Close, S::Plaster, p.o), p, word[v], 0, 0.55f, 0.52f / wordWide(word[v], 1.0f), 0.024f, v == 4 ? ink::black : ink::white);
                disc(k.mesh(Close, S::Plaster, p.o), p, 0, 0.27f, 0.15f, 0.023f, ground[(v + 2) % 5], 14);
            }
            if (i % 2 == 0) {
                const Vec3 p = w.p(m, roofY(mid) - 0.10f, mid);
                block(k.glow(Base, p), p, w.across() * 0.95f, Vec3(0, 0.03f, 0), w.along() * 0.08f, ink::tube);
                k.lamp(p - Vec3(0, 0.25f, 0), Vec3(1.0f, .95f, .84f), 120.0f, 11.0f);
            }
        }
        k.box(Shell, S::Plaster, w, a0, high, std::min(q.top, gate), a1, high + 0.3f, std::max(q.top, gate), l.ceiling, Low);
        // Balustrades: steel sides, black rubber, a brush at the foot of each.
        for (float e : { -1.0f, 1.0f }) for (float in : { kLane0 + 0.09f, 1.62f }) {
            const float a = m + e * in, half = in < 1.0f ? 0.09f : 0.08f;
            const int parts = 8;
            for (int i = -1; i <= parts; ++i) {          // level for a stride past the last step at each end
                auto at = [&](int j) { const float u = clampf((float)j / (float)parts, 0.0f, 1.0f), s = lerpf(q.top, q.foot, u) + (j < 0 ? -d * 0.75f : j > parts ? d * 0.75f : 0.0f); return w.p(a, lerpf(q.yTop, q.yBot, u), s); };
                const Vec3 p = at(i), r = at(i + 1), up(0, 1, 0), x = w.across() * half;
                SimpleMeshData& g = k.mesh(Fine, S::Metal, p);
                for (float z : { -1.0f, 1.0f }) facing(g, x * z, p + x * z - up * 0.25f, r + x * z - up * 0.25f, r + x * z + up * 0.88f, p + x * z + up * 0.88f, ink::steel * 1.25f);
                facing(g, up, p - x + up * 0.88f, r - x + up * 0.88f, r + x + up * 0.88f, p + x + up * 0.88f, ink::black);
                if (in > 1.0f) continue;
                const float lo = std::min(p.y, r.y), hi = std::max(p.y, r.y) + 0.9f;
                const Vec3 mid = (p + r) * 0.5f;
                k.out.solid(Vec3(mid.x, 0.5f * (lo + hi), mid.z), Vec3(std::fabs(x.x) + 0.5f * std::fabs(r.x - p.x), 0.5f * (hi - lo), std::fabs(x.z) + 0.5f * std::fabs(r.z - p.z)), Surface::Metal);
            }
        }
        // A comb where the steps come out of the floor, and one where they go in.
        for (float e : { -1.0f, 1.0f }) for (int j = 0; j < 2; ++j) {
            const float s = j ? q.foot : q.top, h = (j ? q.yBot : q.yTop) + 0.012f, f = j ? d : -d;
            k.box(Fine, S::Metal, w, m + e * (kLane0 + 0.18f), h - 0.01f, s - f * 0.04f, m + e * 1.54f, h, s + f * 0.75f, ink::steel * 1.1f, Whole);
            k.box(Close, S::Metal, w, m + e * (kLane0 + 0.18f), h, s - f * 0.04f, m + e * 1.54f, h + 0.004f, s + f * 0.05f, ink::yellow, Top);
        }
        const Rect2 all{ a0, s0, a1, s1 };
        k.room(w, all, q.yBot, high, 0.18f, 0.85f, t.host >= 0 ? "Moving stairs to the transfer" : "Moving stairs");
        // Through the hall's wall, and in the free part of it a word of warning.
        const Panel p = Panel::facing(w.p(m, high - 0.32f, gate - (float)t.end * 0.32f), w.along() * (float)-t.end);
        plate(k.mesh(Fine, S::Metal, p.o), p, -1.5f, -0.02f, 1.5f, 0.24f, 0.01f, ink::black);
        paintWord(k.mesh(Fine, S::Metal, p.o), p, t.host >= 0 ? "TRANSFER" : "STREET", 0, 0.11f, 0.16f, 0.016f, ink::white);
    }

    Kit& k;
    const int id;
    const Station& t;
    const Look& l;
    const Character& c;
    const Way w;
    const Rect2 box;
    const float y, m;                                    // the platform's height; its middle, across the line
    const Rect2 isle;
};
}

void layDeep(Kit& k, int station) { Deep(k, station).run(); }

}} // namespace pm::nysub
