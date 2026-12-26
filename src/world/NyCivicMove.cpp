// NyCivicMove.cpp - what moves by itself in the public buildings: the film at the Orbit,
// the curtain of the Meridian, fans, the revolving door of the Grayling, reels, light on
// the water of the baths. Every place is a function of the time and of nothing else.
//
// A model is drawn in a frame of its own: x to the right of who looks at it, y up, and
// z AWAY from him - a Face has its normal toward him, and the two together are a turn,
// not a mirror, only this way round.
#include "NyCivic.h"
#include "NyCivicThings.h"
#include <cmath>

namespace pm {
namespace {
using namespace nyciv;
using namespace nymesh;

const Face kOwn{ Vec3(0, 0, 0), Vec3(1, 0, 0), Vec3(0, 0, -1), 0 };

Mat4 axes(const Vec3& x, const Vec3& y, const Vec3& z, const Vec3& o) {
    Mat4 m;
    const Vec3* const row[4] = { &x, &y, &z, &o };
    for (int i = 0; i < 4; ++i) {
        m.m[i][0] = row[i]->x;
        m.m[i][1] = row[i]->y;
        m.m[i][2] = row[i]->z;
    }
    return m;
}
// A model set on a face at x, y, d, turned by a in the plane of the face, sx by sy as large.
Mat4 onFace(const Face& f, float x, float y, float d, float a = 0, float sx = 1, float sy = 1) {
    const float c = std::cos(a), s = std::sin(a);
    return axes((f.r * c + kUp * s) * sx, (kUp * c - f.r * s) * sy, f.n * -1.0f, f.at(x, y, d));
}
Face faceIn(const Plan& p, float u, float y, float v, float turn) { // as Works::stand has it: turn is the way the front looks
    const Vec3 n = turn == kToFront ? -p.in : turn == kToBack ? p.in : turn == kToRight ? p.r : -p.r;
    const Vec3 r = turn == kToFront ? p.r : turn == kToBack ? -p.r : turn == kToRight ? p.in : -p.in;
    return { p.at(u, y, v), r, n, 0 };
}
float frac(float x) { return x - std::floor(x); }
float ease(float x) {
    x = clampf(x, 0.0f, 1.0f);
    return x * x * (3 - 2 * x);
}
float spread(uint32_t i) {
    i = (i ^ (i >> 7)) * 0x9E3779B1u;
    i ^= i >> 15;
    i *= 0x85EBCA77u;
    return (float)((i ^ (i >> 13)) & 0xffffff) / 16777216.0f;
}

// ------------------------------------------------------------------ film ---
// The colours the picture is printed in.
enum Ink { Cream, Night, Blue, Sky, Red, Gold, Green, Inks };
const Vec3 kInk[Inks] = { { .82f, .76f, .60f }, { .015f, .02f, .06f }, { .05f, .16f, .62f }, { .20f, .48f, .74f }, { .78f, .10f, .05f },
    { .82f, .52f, .08f }, { .06f, .36f, .20f } };
enum Shape { Disc, Ring, Square, Wedge, Shapes };
// The shapes are cut as large as the screen and only ever drawn smaller: what is out of
// view is judged by the size a model was made in, not by the size it is drawn at.
const float kCut = 7.4f;

struct Reel { // the film while one frame of it is laid out
    std::vector<NyModel>& models;
    int first;
    Face f; // the middle of the screen
    float hx, hy;
    int layer = 0;
    // A shape that would run over the edge of the screen is drawn smaller: an iris, in effect.
    void put(Shape s, Ink ink, float x, float y, float r, float a = 0) {
        const float reach = s == Square ? 1.4143f : 1.0f;
        r = std::min(r, std::min(hx - std::fabs(x), hy - std::fabs(y)) / reach);
        if (r < .03f) return;
        models[(size_t)(first + (int)s * Inks + (int)ink)].at.push_back(onFace(f, x, y, next(), a, r / kCut, r / kCut));
    }
    // An upright strip, cut off at the edge of the picture.
    void strip(Ink ink, float x0, float x1, float y0, float y1) {
        x0 = std::max(x0, -hx);
        x1 = std::min(x1, hx);
        y0 = std::max(y0, -hy);
        y1 = std::min(y1, hy);
        if (x1 - x0 < .02f || y1 - y0 < .02f) return;
        models[(size_t)(first + (int)Square * Inks + (int)ink)].at.push_back(
                onFace(f, .5f * (x0 + x1), .5f * (y0 + y1), next(), 0, .5f * (x1 - x0) / kCut, .5f * (y1 - y0) / kCut));
    }
    float next() { return .008f + .0045f * (float)layer++; }
};

void circles(Reel& r, float t) { // discs that breathe, each a beat after its neighbour
    r.strip(Cream, -r.hx, r.hx, -r.hy, r.hy);
    r.layer = 1;
    for (int i = 0; i < 7; ++i)
        for (int k = 0; k < 3; ++k) {
            const float x = -6.0f + 2.0f * (float)i, y = -2.05f + 2.05f * (float)k,
                        b = .5f + .5f * std::sin(1.6f * t - .7f * (float)i - 1.1f * (float)k);
            r.layer = 1;
            r.put(Disc, (i + k) % 5 == 2 ? Red : (i + k) % 2 ? Blue : Sky, x, y, .35f + .58f * b);
            r.layer = 2;
            r.put(Disc, Cream, x + .25f * std::cos(1.6f * t + (float)i), y + .25f * std::sin(1.6f * t + (float)i), .22f * b);
        }
}
void pillars(Reel& r, float t) { // columns of colour rising and falling to a slow drum
    r.strip(Night, -r.hx, r.hx, -r.hy, r.hy);
    for (int i = 0; i < 18; ++i) {
        const float x = -r.hx + .4f + .805f * (float)i,
                    beat = std::fabs(std::sin(1.3f * t + .55f * (float)i)) * (.55f + .45f * std::sin(.37f * t + 1.9f * (float)i)),
                    h = .3f + 2.6f * std::fabs(beat);
        r.layer = 1;
        r.strip(i % 6 == 1 ? Red : i % 3 == 0 ? Gold : i % 2 ? Sky : Blue, x - .33f, x + .33f, -h, h);
        r.layer = 2;
        r.strip(Cream, x - .33f, x + .33f, h - .16f, h - .06f);
    }
}
void ripples(Reel& r, float t) { // rings out of the middle, a red point holding still
    r.strip(Blue, -r.hx, r.hx, -r.hy, r.hy);
    for (int i = 0; i < 3; ++i)
        for (int k = 0; k < 5; ++k) {
            const float g = frac(.14f * t + .2f * (float)k + .33f * (float)i);
            r.layer = 1 + k;
            r.put(Ring, k & 1 ? Cream : Sky, -4.3f + 4.3f * (float)i, i == 1 ? .4f : -.4f, .15f + 2.7f * g);
        }
    r.layer = 7;
    for (int i = 0; i < 3; ++i) {
        r.layer = 7;
        r.put(Disc, i == 1 ? Red : Gold, -4.3f + 4.3f * (float)i, i == 1 ? .4f : -.4f, .24f + .05f * std::sin(5 * t + (float)i));
    }
}
void planets(Reel& r, float t) { // a sun, what goes round it, and what goes round that
    r.strip(Night, -r.hx, r.hx, -r.hy, r.hy);
    for (uint32_t i = 0; i < 26; ++i) {
        r.layer = 1;
        r.put(Square, Cream, (2 * spread(i) - 1) * 7.0f, (2 * spread(i + 91) - 1) * 3.1f, .018f + .016f * std::fabs(std::sin(2 * t + (float)i)));
    }
    r.layer = 2;
    r.put(Disc, Gold, 0, 0, .74f);
    r.put(Disc, Red, 0, 0, .52f + .04f * std::sin(3 * t));
    static const Ink of[5] = { Sky, Red, Green, Cream, Blue };
    for (int i = 0; i < 5; ++i) {
        const float a = t * (.95f - .16f * (float)i) + 2.4f * (float)i, d = 1.45f + 1.08f * (float)i, x = d * std::cos(a), y = .42f * d * std::sin(a);
        r.layer = 4 + 2 * i;
        r.put(Disc, of[i], x, y, .20f + .06f * (float)((i * 2) % 3));
        if (i == 3) r.put(Ring, Gold, x, y, .55f);
        r.layer = 14;
        r.put(Disc, Cream, x + .48f * std::cos(3 * a), y + .30f * std::sin(3 * a), .07f);
    }
}
void squares(Reel& r, float t) { // a floor of tiles, each turning over in its turn
    r.strip(Gold, -r.hx, r.hx, -r.hy, r.hy);
    for (int i = 0; i < 9; ++i)
        for (int k = 0; k < 4; ++k) {
            const float x = -6.2f + 1.55f * (float)i, y = -2.35f + 1.56f * (float)k, go = frac(.11f * t - .05f * (float)(i + k)),
                        a = HALF_PI * ease(3 * go);
            r.layer = 1;
            r.put(Square, (i + k) & 1 ? Night : Red, x, y, .60f - .12f * std::sin(PI * ease(3 * go)), a);
            r.layer = 2;
            r.put((i * k) % 4 == 1 ? Disc : Wedge, (i + k) & 1 ? Cream : Gold, x, y, .42f, -2 * a + HALF_PI * (float)((i + 2 * k) % 4));
        }
}
void evening(Reel& r, float t) { // t 0..12: the sun goes into the sea and a sail goes by
    r.strip(Sky, -r.hx, r.hx, -.6f, r.hy);
    r.strip(Gold, -r.hx, r.hx, -.6f, 1.1f - .1f * t);
    r.layer = 3;
    r.put(Disc, Red, 2.6f, 1.7f - .28f * t, 1.05f);
    r.layer = 4;
    r.strip(Blue, -r.hx, r.hx, -r.hy, -.6f);
    for (int i = 0; i < 7; ++i)
        for (int k = 0; k < 8; ++k) {
            const float y = -.85f - .36f * (float)i, x = -7.6f + 2.0f * (float)k + .5f * std::sin(.8f * t + 1.3f * (float)i) + .9f * (float)(i & 1),
                        l = .35f + .10f * (float)i;
            r.layer = 5;
            r.strip(i < 3 && std::fabs(x - 2.6f) < 1.4f ? Gold : Sky, x - l, x + l, y - .035f, y + .035f);
        }
    const float x = -5.6f + .8f * t, y = -1.25f + .05f * std::sin(2 * t);
    r.layer = 6;
    r.put(Wedge, Cream, x, y + .1f, 1.35f, 0);
    r.put(Wedge, Red, x - .08f, y + .1f, .80f, HALF_PI);
    r.strip(Night, x - .85f, x + 1.15f, y - .22f, y + .04f);
}
void film(std::vector<NyModel>& models, int first, const Plan& p, double seconds) {
    const Sheet& s = kScreen;
    Reel r{ models, first, faceIn(p, .5f * (s.u0 + s.u1), .5f * (s.y0 + s.y1), s.v, kToFront), .5f * (s.u1 - s.u0), .5f * (s.y1 - s.y0) };
    const float t = (float)std::fmod(seconds, 78.0);
    if (t < 16)
        circles(r, t);
    else if (t < 30)
        pillars(r, t);
    else if (t < 42)
        ripples(r, t);
    else if (t < 56)
        planets(r, t);
    else if (t < 66)
        squares(r, t);
    else
        evening(r, t - 66);
    // Between two scenes a leaf of dark goes over the picture from both sides.
    static const float cut[7] = { 0, 16, 30, 42, 56, 66, 78 };
    float d = 9;
    for (float c : cut) d = std::min(d, std::fabs(t - c));
    if (d < .7f) {
        const float w = r.hx * (1 - ease(d / .7f));
        r.layer = 20;
        r.strip(Night, -r.hx, -r.hx + w, -r.hy, r.hy);
        r.strip(Night, r.hx - w, r.hx, -r.hy, r.hy);
    }
}

// ------------------------------------------------------------ the mover ---
struct Fan {
    Civic in;
    float u, y, v;
}; // where the ceiling is that it hangs from
const Fan kFans[] = {
    { Civic::Precinct, 17.1f, 4.6f, 4.2f },
    { Civic::Precinct, 17.1f, 4.0f, 19.1f },
    { Civic::Firehouse, 3.9f, 3.6f, 23.0f },
    { Civic::PostOffice, 6.15f, 5.8f, 5.9f },
    { Civic::PostOffice, 6.15f, 5.2f, 19.5f },
    { Civic::Hotel, 7.3f, 4.7f, 7.3f },
    { Civic::Hotel, 7.3f, 4.7f, 12.0f },
    { Civic::School, 5.5f, 3.9f, 6.3f },
    { Civic::School, 5.5f, 3.9f, 16.5f },
    { Civic::School, 22.9f, 3.9f, 6.1f },
    { Civic::Bath, 6.33f, 4.4f, 3.7f },
    { Civic::Hospital, 5.75f, 3.9f, 30.0f },
};
constexpr float kNear = 110.0f; // beyond this nothing in here is seen, not even through a door

struct CivicMover final : NyMover {
    int m_film = 0, m_curtain = 0, m_stem = 0, m_blades = 0, m_door = 0, m_reel = 0, m_glint = 0, m_ray = 0;
    std::vector<Plan> m_plans;

    int add(NyPart&& part, float range, bool lit) {
        part.range = range;
        part.clean = true;
        part.lit = lit;
        models.push_back({});
        models.back().part = std::move(part);
        return (int)models.size() - 1;
    }
    CivicMover() {
        for (int i = 0; i < (int)Civic::Count; ++i) m_plans.push_back(planOf((Civic)i));
        // The film: every shape once in every ink, a metre to the side.
        for (int s = 0; s < Shapes; ++s)
            for (int k = 0; k < Inks; ++k) {
                NyPart q;
                const Vec3 n = kOwn.n;
                const int seg = s == Wedge ? 9 : 34;
                if (s == Square)
                    panel(q.glow, kOwn, -kCut, kCut, -kCut, kCut, 0, kInk[k]);
                else
                    for (int i = 0; i < seg; ++i) {
                        const float whole = s == Wedge ? HALF_PI : TWO_PI, a = whole * (float)i / (float)seg, b = whole * (float)(i + 1) / (float)seg;
                        auto at = [&](float g, float r) { return Vec3(r * std::cos(g), r * std::sin(g), 0) * kCut; };
                        if (s == Ring)
                            facing(q.glow, n, at(a, .88f), at(b, .88f), at(b, 1), at(a, 1), kInk[k]);
                        else
                            tri(q.glow, n, Vec3(0, 0, 0), at(a, 1), at(b, 1), kInk[k]);
                    }
                const int m = add(std::move(q), 70, true);
                if (!s && !k) m_film = m;
            }
        { // Half of the front curtain, hanging from its outer edge.
            NyPart q;
            Mesh& m = q.of(K::Plaster);
            const Vec3 red(.40f, .035f, .055f), gold(.62f, .44f, .12f);
            const float w = .5f * (kHouseCurtain.u1 - kHouseCurtain.u0) + .05f, h = kHouseCurtain.y1 - kHouseCurtain.y0;
            curtain(m, kOwn, 0, w, .62f, h, 0, .10f, .47f, red, true);
            curtain(m, kOwn, 0, w, .34f, .62f, 0, .105f, .47f, gold, true);
            curtain(m, kOwn, 0, w, 0, .34f, 0, .10f, .47f, red * .8f, true);
            m_curtain = add(std::move(q), 70, false);
        }
        {
            NyPart q;
            Mesh& m = q.of(K::Metal);
            lathe(m, Vec3(0, 0, 0), { { 0, -.10f }, { .09f, -.09f }, { .10f, -.01f } }, kBrass, 11);
            rod(m, Vec3(0, -.52f, 0), Vec3(0, -.09f, 0), .018f, .018f, kBrass, 7);
            lathe(m, Vec3(0, 0, 0), { { 0, -.72f }, { .06f, -.71f }, { .13f, -.65f }, { .14f, -.56f }, { .05f, -.50f }, { 0, -.50f } }, kBrass * .8f,
                    13);
            m_stem = add(std::move(q), 40, false);
        }
        {
            NyPart q;
            Mesh &m = q.of(K::Metal), &o = q.of(K::Wood);
            for (int i = 0; i < 4; ++i) {
                const float a = HALF_PI * (float)i;
                const Vec3 d(std::cos(a), 0, std::sin(a)), s(-std::sin(a), 0, std::cos(a)), c(0, -.62f, 0);
                block(m, c + d * .20f, d * .10f, kUp * .008f, s * .025f, kBrass);
                block(o, c + d * .60f, d * .34f, normalize(kUp - s * .22f) * .007f, normalize(s + kUp * .22f) * .075f, kWalnut * 1.8f);
            }
            m_blades = add(std::move(q), 40, false);
        }
        { // Four wings on a post, each a frame with a bar to push.
            NyPart q;
            Mesh& m = q.of(K::Metal);
            rod(m, Vec3(0, .02f, 0), Vec3(0, 2.52f, 0), .045f, .045f, kBrass, 10);
            for (int i = 0; i < 4; ++i) {
                const float a = HALF_PI * (float)i;
                const Face f{ Vec3(0, 0, 0), Vec3(std::cos(a), 0, std::sin(a)), Vec3(std::sin(a), 0, -std::cos(a)), 0 };
                for (float x : { .09f, .86f }) crate(m, f, x, x + .07f, .06f, 2.46f, -.022f, .022f, kBrass, 0);
                for (float y : { .06f, 2.36f }) crate(m, f, .16f, .86f, y, y + .10f, -.020f, .020f, kBrass, 0);
                crate(q.of(K::Varnished), f, .16f, .86f, .16f, .62f, -.014f, .014f, kWalnut * 1.6f, 0);
                rod(m, f.at(.16f, 1.05f, .05f), f.at(.86f, 1.05f, .05f), .016f, .016f, kBrass * 1.2f, 7);
            }
            m_door = add(std::move(q), 60, false);
        }
        { // A reel, three holes in it: a disc would not be seen to turn.
            NyPart q;
            Mesh& m = q.of(K::Metal);
            for (int i = 0; i < 3; ++i) {
                const float a = TWO_PI * (float)i / 3.0f;
                const Vec3 d(std::cos(a), std::sin(a), 0), s(-std::sin(a), std::cos(a), 0);
                block(m, d * .52f, d * .44f, s * .11f, Vec3(0, 0, .03f), kChrome);
            }
            rod(m, Vec3(0, 0, -.06f), Vec3(0, 0, .02f), .20f, .20f, kChrome, 9);
            m_reel = add(std::move(q), 25, false);
        }
        for (int k = 0; k < 2; ++k) { // glints on the water, rays on the floor under it: thin leaves, seven to a patch
            NyPart q;
            const Vec3 c = k ? Vec3(.34f, .50f, .50f) : Vec3(.40f, .56f, .58f);
            const int seg = 6;
            for (uint32_t n = 0; n < 7; ++n) {
                const uint32_t id = n + 50u * (uint32_t)k;
                const float half = (k ? .20f : .12f) + .14f * spread(id), thin = (k ? .032f : .017f) * (.7f + .7f * spread(id + 9));
                const Vec3 mid(1.5f * spread(id + 20) - .75f, .0012f * (float)n, -.72f + .24f * (float)n);
                auto at = [&](float s, float e) { return mid + Vec3(half * s, 0, thin * (.35f * s * s + e * (1 - s * s))); }; // s along the leaf, e its two edges
                for (int i = 0; i < seg; ++i) {
                    const float s0 = -1 + 2.0f * (float)i / (float)seg, s1 = -1 + 2.0f * (float)(i + 1) / (float)seg;
                    if (i == 0) tri(q.glow, kUp, at(s0, 0), at(s1, 1), at(s1, -1), c);
                    else if (i == seg - 1) tri(q.glow, kUp, at(s0, 1), at(s1, 0), at(s0, -1), c);
                    else facing(q.glow, kUp, at(s0, 1), at(s1, 1), at(s1, -1), at(s0, -1), c);
                }
            }
            const int m = add(std::move(q), 55, true);
            (k ? m_ray : m_glint) = m;
        }
    }

    void water(const Plan& p, float t) {
        // Patches in rows, each wandering about its own place, growing and going out again.
        const Sheet& s = kPool;
        const float w = s.u1 - s.u0;
        for (int k = 0; k < 2; ++k) {
            const int rows = k ? 13 : 15, cols = 4;
            const float v0 = kPoolV0 + (k ? 2.6f : 1.2f), l = kPoolV1 - v0 - 1.0f;
            std::vector<Mat4>& to = models[(size_t)(k ? m_ray : m_glint)].at;
            for (int i = 0; i < rows; ++i)
                for (int j = 0; j < cols; ++j) {
                    const uint32_t id = (uint32_t)(i * 16 + j + k * 4096);
                    const float a = TWO_PI * spread(id), b = spread(id + 77), life = std::sin(t * (.6f + .4f * b) + a);
                    if (life < .08f) continue;
                    const float size = .45f + .55f * life, edge = 1.12f * size;
                    const float u = clampf(s.u0 + w * ((float)j + .5f) / (float)cols + .32f * std::sin(.31f * t + a), s.u0 + edge, s.u1 - edge);
                    const float v = v0 + l * ((float)i + .5f) / (float)rows + .24f * std::sin(.23f * t + 2 * a);
                    const float y = k ? s.y0 + .024f + .009f * (float)(j & 1) : s.y1 - .10f + .012f * std::sin(1.1f * t + .8f * v), turn = .25f * std::sin(.2f * t + 3 * a);
                    const Vec3 x = p.r * std::cos(turn) + p.in * std::sin(turn), z = p.in * std::cos(turn) - p.r * std::sin(turn);
                    to.push_back(axes(x * size, kUp, z * (size * life), p.at(u, y, v)));
                }
        }
    }

    void update(double seconds, float, const Vec3& eye) override {
        for (NyModel& m : models) m.at.clear();
        auto close = [&](Civic c) {
            const Plan& p = m_plans[(size_t)c];
            const Vec3 d = eye - p.at(.5f * p.w, 0, .5f * p.deep);
            return d.x * d.x + d.z * d.z < kNear * kNear;
        };
        const float turn = (float)std::fmod(seconds, 1200.0);
        if (close(Civic::Cinema)) {
            const Plan& p = m_plans[(size_t)Civic::Cinema];
            film(models, m_film, p, seconds);
            for (float u : { 11.6f, 14.2f, 16.8f })
                for (int k = 0; k < 2; ++k)
                    for (float e : { -1.0f, 1.0f }) {
                        if (u != 14.2f) continue; // one machine runs, one is being laced, one is cold
                        models[(size_t)m_reel].at.push_back(
                                onFace(faceIn(p, u + .092f * e, 5.1f + (k ? 1.80f : .60f), k ? 11.22f : 10.86f, e > 0 ? kToRight : kToLeft), 0, 0, 0,
                                        -e * 2.4f * turn, .28f, .28f));
                    }
        }
        if (close(Civic::Theatre)) {
            // Open for the performance, shut for the interval.
            const float c = (float)std::fmod(seconds, 150.0), open = ease((c - 26) / 7) - ease((c - 138) / 7), wide = 1 - .86f * open;
            const Sheet& s = kHouseCurtain;
            const Plan& p = m_plans[(size_t)Civic::Theatre];
            models[(size_t)m_curtain].at.push_back(onFace(faceIn(p, s.u0, s.y0, s.v, kToFront), 0, 0, 0, 0, wide));
            models[(size_t)m_curtain].at.push_back(onFace(faceIn(p, s.u1, s.y0, s.v + .02f, kToBack), 0, 0, 0, 0, wide));
        }
        for (const Fan& f : kFans)
            if (close(f.in)) {
                const Vec3 o = m_plans[(size_t)f.in].at(f.u, f.y, f.v);
                models[(size_t)m_stem].at.push_back(matFromQuatPos(Quat(), o));
                models[(size_t)m_blades].at.push_back(matFromQuatPos(Quat::axisAngle(kUp, 3.1f * turn + f.u), o));
            }
        if (close(Civic::Hotel)) { // somebody goes through every few seconds, and it runs down after him
            const float n = std::floor(turn / 9.0f), a = turn - 9 * n, push = 1 - std::exp(-.55f * a);
            models[(size_t)m_door].at.push_back(matFromQuatPos(
                    Quat::axisAngle(kUp, PI * (n + push) + .3f), m_plans[(size_t)Civic::Hotel].at(kRevolving.x, kRevolving.y, kRevolving.z)));
        }
        if (close(Civic::Studio)) { // the tape on the racks of the control room
            const Plan& p = m_plans[(size_t)Civic::Studio];
            for (int i = 0; i < 5; ++i)
                for (float e : { .22f, .56f }) {
                    const float run = std::fmod(turn + 40.0f * (float)i, 200.0f) < 150 ? 1.0f : 0.0f;
                    models[(size_t)m_reel].at.push_back(onFace(faceIn(p, 27.2f - .672f, .15f + 1.70f, 6.2f - .82f * (float)i - e, kToLeft), 0, 0, 0,
                            -run * 1.7f * turn - (float)i, .095f, .095f));
                }
        }
        if (close(Civic::Bath)) water(m_plans[(size_t)Civic::Bath], turn);
    }
};
}

std::unique_ptr<NyMover> makeNyCivic() { return std::make_unique<CivicMover>(); }

} // namespace pm
