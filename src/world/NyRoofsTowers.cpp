// The tops of the towers. They are what the district is recognised by from the
// river and from the bridge, so these are drawn at any distance: large plain
// shapes, few triangles, and light where a floodlit crown would have it.
#include "NyRoofsItems.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyroof {
using namespace nymesh;

namespace {

const Vec3 kCopper(.16f, .34f, .27f), kLead(.20f, .22f, .24f), kGilt(.55f, .38f, .10f), kCove(1.0f, .74f, .42f);

const Vec3 kDirs[4] = { Vec3(0, 0, 1), Vec3(1, 0, 0), Vec3(0, 0, -1), Vec3(-1, 0, 0) };

// A block with pilasters and, between them, dark louvres or lit panels; a slab on
// top. The machines, the stair and the tank of the tower are inside the lowest one.
struct Storey {
    float hx, hz, y0, y1;
    bool lit = false;                 // light between the pilasters
    bool cove = false;                // a line of light at the foot of what stands on it
};
void storey(Pen& p, const Vec3& c, const Storey& s, const Vec3& tint, NySkin skin) {
    SimpleMeshData& m = p.of(skin);
    const float high = s.y1 - s.y0;
    for (const Vec3& n : kDirs) {
        const bool alongX = n.x == 0.0f;
        const float w = alongX ? s.hx : s.hz, d = alongX ? s.hz : s.hx;
        const Frame f(Vec3(c.x, s.y0, c.z), n);
        sheet(m, f, 0, .5f * high, d, w, .5f * high, tint);
        const int bays = std::max(2, std::min(4, (int)std::lround(2.0f * w / 3.0f)));
        const float pitch = 2.0f * (w - .3f) / (float)bays;
        for (int i = 0; i <= bays; ++i)
            crate(m, f, -w + .3f + pitch * (float)i, .5f * high, d + .10f, i == 0 || i == bays ? .32f : .20f, .5f * high, .12f, tint * 1.08f, Cheeks);
        for (int i = 0; i < bays; ++i)
            sheet(s.lit ? p.p.glow : p.metal(), f, -w + .3f + pitch * ((float)i + .5f), .52f * high, d + .09f, .5f * pitch - .19f, .36f * high,
                  s.lit ? kCove * .85f : kLouvre);
        if (s.cove) sheet(p.p.glow, f, 0, high + .50f, d + .16f, w + .1f, .08f, kCove);
    }
    const Frame f(Vec3(c.x, s.y1, c.z), kDirs[0]);
    const Vec3 roof(.12f, .12f, .125f);
    crate(m, f, 0, .20f, 0, s.hx + .32f, .22f, s.hz + .32f, tint * .92f, All, &roof);
}

// Four slopes between two rectangles.
void slopes(SimpleMeshData& m, const Vec3& c, float hx, float hz, float y0, float tx, float tz, float y1, const Vec3& col) {
    for (const Vec3& n : kDirs) {
        const bool alongX = n.x == 0.0f;
        const float w = alongX ? hx : hz, d = alongX ? hz : hx, tw = alongX ? tx : tz, td = alongX ? tz : tx;
        const Frame f(Vec3(c.x, 0, c.z), n);
        facing(m, n + kUp * .3f, f.at(-w, y0, d), f.at(w, y0, d), f.at(tw, y1, td), f.at(-tw, y1, td), col);
    }
}
void hips(SimpleMeshData& m, const Vec3& c, float hx, float hz, float y0, float tx, float tz, float y1, float half, const Vec3& col) {
    for (float a : { -1.0f, 1.0f }) for (float b : { -1.0f, 1.0f })
        beam(m, Vec3(c.x + a * hx, y0, c.z + b * hz), Vec3(c.x + a * tx, y1, c.z + b * tz), half, col);
}

// Green copper, grey sheets, or gilding, which stays plain metal.
SimpleMeshData& clad(Pen& p, const Vec3& col) {
    return col.y > col.x * 1.15f ? p.of(NySkin::Patina) : col.x > col.z * 1.5f ? p.of(NySkin::Metal) : p.of(NySkin::ZincSheet);
}

void spire(Pen& p, const Vec3& at, float r, float high, const Vec3& col) {
    lathe(p.metal(), at, { { r, 0 }, { r * .8f, high * .10f }, { r * .95f, high * .12f }, { r * .45f, high * .34f }, { r * .60f, high * .36f }, { r * .22f, high * .70f }, { 0, high } }, col, 6);
    redLight(p, at + Vec3(0, high, 0), .20f);
}

// A little lit temple: posts, light inside, a cap.
float lantern(Pen& p, const Vec3& at, float r, float high, const Vec3& col, NySkin skin) {
    pipe(p.p.glow, at + Vec3(0, .3f, 0), at + Vec3(0, high, 0), r * .72f, r * .72f, kCove, 8);
    lathe(p.of(skin), at, { { r * 1.15f, 0 }, { r * 1.15f, .35f }, { r * .7f, .35f } }, col, 8);
    for (int i = 0; i < 8; i += 2) {
        const float a = TWO_PI * ((float)i + .5f) / 8.0f;
        const Vec3 q = at + Vec3(std::sin(a) * r, .3f, std::cos(a) * r);
        pipe(p.of(skin), q, q + Vec3(0, high - .3f, 0), r * .10f, r * .10f, col, 4);
    }
    lathe(p.of(skin), at, { { r * .7f, high }, { r * 1.18f, high }, { r * 1.18f, high + .3f }, { r * .55f, high + r * .8f }, { .0f, high + r * 1.3f } }, col * .9f, 8);
    return high + r * 1.2f;
}

void lattice(Pen& p, const Vec3& at, float r, float high) {
    SimpleMeshData& m = p.metal();
    const Vec3 white(.60f, .60f, .58f), red(.55f, .07f, .04f);
    const int n = std::max(4, (int)(high / 4.4f));
    auto leg = [&](int i, float t) {
        const float w = lerpf(r, r * .28f, t);
        return at + Vec3((i == 0 || i == 3) ? -w : w, high * t, i < 2 ? -w : w);
    };
    for (int k = 0; k < n; ++k) {
        const float t0 = (float)k / (float)n, t1 = (float)(k + 1) / (float)n;
        const Vec3 col = (k / 2) & 1 ? white : red;
        for (int i = 0; i < 4; ++i) {
            pipe(m, leg(i, t0), leg(i, t1), .09f, .09f, col, 3);
            const int j = (i + 1) & 3;
            const Vec3 a = leg((k & 1) ? i : j, t0), b = leg((k & 1) ? j : i, t1), up(0, .12f, 0), mid = (a + b) * .5f - at;
            facing(m, Vec3(mid.x, 0, mid.z), a, b, b + up, a + up, col);
        }
    }
    const Vec3 top = at + Vec3(0, high, 0);
    crate(m, Frame(top, kDirs[0]), 0, 0, 0, r * .28f + .06f, .05f, r * .28f + .06f, white, All);
    pipe(m, top, top + Vec3(0, high * .28f, 0), .16f, .05f, white, 5);
    for (float t : { .35f, .62f }) {                           // microwave drums
        const Vec3 q = at + Vec3(0, high * t, 0);
        const float w = lerpf(r, r * .28f, t);
        const Vec3 n2 = t < .5f ? Vec3(1, 0, 0) : Vec3(0, 0, 1);
        pipe(m, q, q + n2 * (w + .7f), .62f, .62f, white * .9f, 8);
        disc(m, q + n2 * (w + .7f), n2, .62f, white, 8);
    }
    redLight(p, at + Vec3(0, high * 1.28f, 0), .22f);
    redLight(p, leg(1, .5f), .16f);
}

} // namespace

void redLight(Pen& p, const Vec3& at, float s) {
    pipe(p.metal(), at - Vec3(0, .25f, 0), at, .05f, .05f, kIron, 3);
    ball(p.p.glow, at + Vec3(0, s, 0), Vec3(s, s, s), kRed, 3, 5);
}

void crown(Pen& p, const CrownSite& s, Crown look, Dice& g) {
    const Vec3 c((s.lo.x + s.hi.x) * .5f, s.lo.y, (s.lo.z + s.hi.z) * .5f);
    const float hx = .5f * (s.hi.x - s.lo.x) - .36f, hz = .5f * (s.hi.z - s.lo.z) - .36f, r = std::min(hx, hz), y = s.lo.y;
    const float first = std::max(s.need + .45f, 3.2f);        // tall enough to hide what the layout stood there
    const Vec3 tint = s.tint;
    const NySkin skin = s.skin;
    auto base = [&](bool cove, bool lit = false) {
        storey(p, c, { hx, hz, y, y + first, lit, cove }, tint, skin);
        p.d.solid(Vec3(c.x, y + .5f * first, c.z), Vec3(hx, .5f * first, hz));
        return y + first + .42f;
    };
    switch (look) {
    case Crown::Ziggurat: {
        float at = base(true), ax = hx, az = hz;
        const int steps = r > 5.5f ? 3 : 2;
        for (int i = 0; i < steps; ++i) {
            ax *= .74f; az *= .74f;
            const float h = g.in(.55f, .85f) * std::min(ax, az) + 1.6f;
            storey(p, c, { ax, az, at, at + h, i == steps - 1, i + 1 < steps }, tint, skin);
            at += h + .42f;
        }
        slopes(p.metal(), c, ax * .9f, az * .9f, at, .36f, .36f, at + std::min(ax, az) * .7f, kLead);
        spire(p, Vec3(c.x, at + std::min(ax, az) * .62f, c.z), .45f, g.in(7.0f, 13.0f), kZinc);
        break;
    }
    case Crown::Pyramid: {
        const float at = base(true), high = r * g.in(1.5f, 2.2f), k = .16f;
        const Vec3 roof = g.chance(.5f) ? kCopper : g.chance(.4f) ? kGilt : kLead;
        SimpleMeshData& m = clad(p, roof);
        slopes(m, c, hx, hz, at, hx * k, hz * k, at + high, roof);
        hips(m, c, hx, hz, at, hx * k, hz * k, at + high, .13f, roof * 1.3f);
        for (const Vec3& n : kDirs) {                           // dormers, two rows, lit from inside
            const bool alongX = n.x == 0.0f;
            const float w = alongX ? hx : hz, d = alongX ? hz : hx;
            const Frame f(Vec3(c.x, at, c.z), n);
            for (int row = 0; row < 2; ++row) {
                const float t = row ? .46f : .12f, z = d * (1.0f - (1.0f - k) * t), h = .5f;
                const int cnt = row ? 1 : std::max(1, (int)(w / 3.0f));
                for (int i = 0; i < cnt; ++i) {
                    const float x = cnt == 1 ? 0.0f : lerpf(-w * .6f, w * .6f, (float)i / (float)(cnt - 1));
                    crate(m, f, x, high * t + h, z - .8f, .5f, h + .1f, .85f, roof * .8f, Cheeks);
                    sheet(p.p.glow, f, x, high * t + h, z + .07f, .30f, h * .75f, kCove);
                    for (float q : { -1.0f, 1.0f })
                        facing(m, f.r * q + kUp, f.at(x + q * .62f, high * t + 2 * h, z + .15f), f.at(x + q * .62f, high * t + 2 * h, z - 1.6f), f.at(x, high * t + 2 * h + .55f, z - 1.6f), f.at(x, high * t + 2 * h + .55f, z + .15f), roof);
                    tri(m, n, f.at(x - .5f, high * t + 2 * h, z + .06f), f.at(x + .5f, high * t + 2 * h, z + .06f), f.at(x, high * t + 2 * h + .5f, z + .06f), roof * .8f);
                }
            }
        }
        const float lr = std::max(.8f, r * .24f);
        const float up = lantern(p, Vec3(c.x, at + high - .2f, c.z), lr, lr * 2.0f, roof * 1.1f, NySkin::Metal);
        spire(p, Vec3(c.x, at + high + up - .7f, c.z), lr * .28f, g.in(5.0f, 10.0f), kGilt);
        break;
    }
    case Crown::Dome: {
        const float at = base(true), dr = r * .86f, dh = dr * g.in(.55f, .8f);
        const Vec3 roof = g.chance(.55f) ? kCopper : kGilt;
        const Vec3 o(c.x, at - .02f, c.z);
        lathe(p.of(skin), o, { { dr * 1.08f, 0 }, { dr * 1.08f, .5f }, { dr * .86f, .5f } }, tint, 16);
        pipe(p.p.glow, o + Vec3(0, .5f, 0), o + Vec3(0, .5f + dh, 0), dr * .84f, dr * .84f, kCove * .8f, 16);
        for (int i = 0; i < 10; ++i) {
            const float a = TWO_PI * (float)i / 10.0f;
            const Vec3 q = o + Vec3(std::sin(a) * dr * .97f, .5f, std::cos(a) * dr * .97f);
            pipe(p.of(skin), q, q + Vec3(0, dh, 0), dr * .075f, dr * .065f, tint * 1.1f, 4);
        }
        const Vec3 d = o + Vec3(0, .5f + dh, 0);
        lathe(p.of(skin), d, { { dr * .8f, 0 }, { dr * 1.10f, 0 }, { dr * 1.10f, .45f }, { dr * .95f, .45f } }, tint, 16);
        std::vector<Ring> bowl;
        for (int i = 0; i <= 5; ++i) { const float a = HALF_PI * (float)i / 5.4f; bowl.push_back({ dr * .95f * std::cos(a), .45f + dr * 1.05f * std::sin(a) }); }
        lathe(p.metal(), d, bowl, roof, 18);
        const Vec3 top = d + Vec3(0, bowl.back().y - .05f, 0);
        const float lr = std::max(.7f, dr * .17f), up = lantern(p, top, lr, lr * 2.2f, roof * 1.15f, NySkin::Metal);
        spire(p, top + Vec3(0, up - .5f, 0), .22f, g.in(3.5f, 6.0f), kGilt);
        break;
    }
    case Crown::Lantern: {
        const float at = base(false), core = r * .62f, high = r * g.in(1.7f, 2.4f);
        SimpleMeshData& m = p.of(skin);
        const Vec3 o(c.x, at - .02f, c.z);
        // Eight sides with tall lit windows, buttressed from pinnacles at the corners.
        lathe(m, o, { { core, 0 }, { core, high }, { core * 1.12f, high }, { core * 1.12f, high + .5f }, { core * .8f, high + .5f } }, tint, 8);
        for (int i = 0; i < 8; ++i) {
            const float a = TWO_PI * ((float)i + .5f) / 8.0f, ap = core * std::cos(PI / 8.0f);
            const Frame f(o + Vec3(std::sin(a), 0, std::cos(a)) * ap, Vec3(std::sin(a), 0, std::cos(a)));
            const float w = core * std::sin(PI / 8.0f);
            sheet(p.p.glow, f, 0, high * .48f, .10f, w * .52f, high * .36f, kCove);
            crate(m, f, 0, high * .48f, .14f, .07f, high * .36f, .06f, tint, Cheeks);
            // A gable over every window, standing up past the wall head.
            tri(m, f.n, f.at(-w, high + .5f, core * .10f), f.at(w, high + .5f, core * .10f), f.at(0, high + .5f + w * 2.1f, core * .02f), tint * 1.1f);
            tri(m, -f.n, f.at(-w, high + .5f, core * .10f - .05f), f.at(w, high + .5f, core * .10f - .05f), f.at(0, high + .5f + w * 2.1f, core * .02f - .05f), tint * .8f);
        }
        for (float a : { -1.0f, 1.0f }) for (float b : { -1.0f, 1.0f }) {
            const Vec3 q(c.x + a * (hx - .6f), at - .02f, c.z + b * (hz - .6f));
            const Frame f(q, kDirs[0]);
            crate(m, f, 0, high * .28f, 0, .5f, high * .28f, .5f, tint, Cheeks | Back);
            slopes(m, q, .62f, .62f, q.y + high * .56f, .02f, .02f, q.y + high * .56f + 3.4f, tint * 1.1f);
            beam(m, q + Vec3(0, high * .46f, 0), Vec3(c.x + a * core * .70f, at + high * .82f, c.z + b * core * .70f), .20f, tint * .95f);
        }
        lathe(p.metal(), o + Vec3(0, high + .5f, 0), { { core * .8f, 0 }, { core * .16f, core * 1.9f }, { .0f, core * 2.0f } }, kLead, 8);
        spire(p, o + Vec3(0, high + .4f + core * 1.85f, 0), core * .15f, g.in(6.0f, 11.0f), kGilt);
        break;
    }
    case Crown::Needle: {
        const float at = base(true);
        const Vec3 o(c.x, at - .02f, c.z);
        const Vec3 steel(.42f, .44f, .46f);
        // Five overlapping bells, each with a sunburst of light on every other face.
        float q = r * .94f, h = 0.0f;
        for (int i = 0; i < 5; ++i) {
            const float nq = q * .70f, nh = q * .95f;
            lathe(p.metal(), o, { { q, h }, { q * .96f, h + nh * .45f }, { nq * .98f, h + nh } }, steel, 12);
            for (int k = 0; k < 12; k += 2) {
                const float a = TWO_PI * ((float)k + .5f) / 12.0f;
                const Vec3 n(std::sin(a), 0, std::cos(a));
                const Frame f(o + n * (q * std::cos(PI / 12.0f)), n);
                const float w = q * .17f;
                tri(p.p.glow, n, f.at(-w, h + nh * .07f, .05f), f.at(w, h + nh * .07f, .05f), f.at(0, h + nh * .42f, .05f - q * .035f), kCove);
            }
            q = nq;
            h += nh * .86f;
        }
        spire(p, o + Vec3(0, h, 0), q * .9f, g.in(14.0f, 24.0f), steel * 1.1f);
        break;
    }
    case Crown::Mansard: {
        const float at = base(true), high = std::min(6.5f, r * .9f), k = .72f;
        const bool slates = g.chance(.5f);
        const Vec3 roof = slates ? kLead : kCopper;
        SimpleMeshData& m = clad(p, roof);
        slopes(slates ? p.of(NySkin::SlateRoof) : m, c, hx, hz, at, hx * k, hz * k, at + high, roof);
        hips(m, c, hx, hz, at, hx * k, hz * k, at + high, .12f, roof * 1.4f);
        mat(m, Frame(Vec3(c.x, at + high, c.z), kDirs[0]), 0, 0, 0, hx * k, hz * k, kLead * .7f);
        for (const Vec3& n : kDirs) {
            const bool alongX = n.x == 0.0f;
            const float w = alongX ? hx : hz, d = alongX ? hz : hx;
            const Frame f(Vec3(c.x, at, c.z), n);
            const int cnt = std::max(2, (int)(w / 1.5f));
            for (int i = 0; i < cnt; ++i) {
                const float x = lerpf(-w * .72f, w * .72f, (float)i / (float)(cnt - 1));
                crate(p.of(skin), f, x, high * .36f, d - .75f, .55f, high * .30f, .80f, tint, Cheeks | Top);
                sheet(p.p.glow, f, x, high * .36f, d + .07f, .32f, high * .21f, kCove * .9f);
                tri(p.of(skin), n, f.at(x - .68f, high * .66f, d + .065f), f.at(x + .68f, high * .66f, d + .065f), f.at(x, high * .66f + .6f, d + .065f), tint * 1.1f);
            }
            // Iron cresting along the ridge.
            const int spikes = std::max(4, (int)(w * k / 1.1f));
            for (int i = 0; i < spikes; ++i) {
                const float x = lerpf(-w * k, w * k, ((float)i + .5f) / (float)spikes), q = w * k / (float)spikes * .8f;
                tri(m, n, f.at(x - q, high - .02f, d * k), f.at(x + q, high - .02f, d * k), f.at(x, high + .95f, d * k), kIron);
                tri(m, -n, f.at(x - q, high - .02f, d * k - .03f), f.at(x + q, high - .02f, d * k - .03f), f.at(x, high + .95f, d * k - .03f), kIron);
            }
        }
        for (float a : { -1.0f, 1.0f })
            chimney(p, Frame(Vec3(c.x + a * hx * .45f, at + high, c.z), kDirs[1]), .9f, .45f, 2.6f, 3, Vec3(.36f, .24f, .19f));
        spire(p, Vec3(c.x, at + high, c.z), .30f, g.in(5.0f, 8.0f), kIron);
        break;
    }
    case Crown::Screen: {
        // The curtain wall goes on past the roof, higher at the front than behind.
        const float lo = std::max(s.need + .4f, 3.2f), hi = lo + g.in(2.5f, 7.0f);
        SimpleMeshData& m = p.metal();
        for (const Vec3& n : kDirs) {
            const bool alongX = n.x == 0.0f;
            const float w = alongX ? hx : hz, d = alongX ? hz : hx;
            const Frame f(Vec3(c.x, y, c.z), n);
            auto top = [&](float x) {                            // height over a point of this wall
                const Vec3 q = f.at(x, 0, d) - c;
                const float t = dot(q, s.out) / std::max(std::fabs(dot(Vec3(hx, 0, hz), s.out)), .1f);
                return lerpf(lo, hi, saturate(.5f + .5f * t));
            };
            for (float side : { 1.0f, -1.0f }) {
                const float z = side > 0 ? d : d - .14f;
                facing(m, n * side, f.at(-w, .02f, z), f.at(w, .02f, z), f.at(w, top(w), z), f.at(-w, top(-w), z), s.tint * (side > 0 ? 1.1f : .5f));
            }
            facing(p.p.glow, kUp, f.at(-w, top(-w) + .02f, d + .02f), f.at(w, top(w) + .02f, d + .02f), f.at(w, top(w) + .02f, d - .16f), f.at(-w, top(-w) + .02f, d - .16f), Vec3(.70f, .85f, 1.0f));
            facing(p.p.glow, n, f.at(-w, top(-w) - .22f, d + .03f), f.at(w, top(w) - .22f, d + .03f), f.at(w, top(w), d + .03f), f.at(-w, top(-w), d + .03f), Vec3(.70f, .85f, 1.0f));
            const int fins = std::max(3, (int)(w / 1.1f));
            for (int i = 0; i <= fins; ++i) {
                const float x = lerpf(-w + .07f, w - .07f, (float)i / (float)fins), h = top(x) + .35f;
                crate(m, f, x, .5f * h, d + .10f, .06f, .5f * h, .13f, kPale * .8f, Cheeks | Top);
            }
        }
        pipe(m, Vec3(c.x + hx * .7f, y, c.z + hz * .7f), Vec3(c.x + hx * .7f, y + hi + 6.0f, c.z + hz * .7f), .14f, .05f, kPale, 5);
        redLight(p, Vec3(c.x + hx * .7f, y + hi + 6.0f, c.z + hz * .7f), .2f);
        break;
    }
    case Crown::Wedge: {
        // One great slope with its back to the street behind.
        const float lo = std::max(s.need + .4f, 3.0f);
        const Frame f(c, s.out);
        const bool alongX = s.out.x == 0.0f;
        const float w = alongX ? hx : hz, d = alongX ? hz : hx, hi = lo + d * g.in(1.0f, 1.5f);
        SimpleMeshData& m = p.metal();
        const Vec3 skinTint = tint * 1.05f;
        facing(m, f.n, f.at(-w, .02f, d), f.at(w, .02f, d), f.at(w, lo, d), f.at(-w, lo, d), skinTint);
        facing(m, -f.n, f.at(-w, .02f, -d), f.at(w, .02f, -d), f.at(w, hi, -d), f.at(-w, hi, -d), skinTint);
        for (float q : { -1.0f, 1.0f })
            facing(m, f.r * q, f.at(q * w, .02f, d), f.at(q * w, .02f, -d), f.at(q * w, hi, -d), f.at(q * w, lo, d), skinTint * .9f);
        for (float t : { .2f, .4f, .6f, .8f }) {                // the plant behind it breathes through its back
            crate(m, Frame(f.at(0, 0, -d), -f.n), 0, hi * t, .06f, w * .92f, hi * .045f, .07f, kLouvre, Front | Left | Right);
        }
        const Vec3 run = f.at(0, hi, -d) - f.at(0, lo, d), nrm = normalize(cross(run, f.r)) * (cross(run, f.r).y > 0 ? 1.0f : -1.0f);
        facing(m, nrm, f.at(-w, lo, d), f.at(w, lo, d), f.at(w, hi, -d), f.at(-w, hi, -d), kGlass * 1.4f);
        const int bars = 7;
        for (int i = 0; i <= bars; ++i) {
            const Vec3 a = f.at(0, lo, d) + run * ((float)i / (float)bars) * .985f + nrm * .10f, b = a + normalize(run) * .16f;
            facing(m, nrm, a - f.r * w, a + f.r * w, b + f.r * w, b - f.r * w, kPale);
        }
        for (float q : { -1.0f, 1.0f }) {                       // both rakes are drawn in light
            const float x = q * (w + .12f);
            facing(p.p.glow, f.r * q, f.at(x, lo - .28f, d), f.at(x, lo, d), f.at(x, hi, -d), f.at(x, hi - .28f, -d), Vec3(.80f, .90f, 1.0f));
            facing(m, nrm, f.at(q * w, lo, d), f.at(x, lo, d), f.at(x, hi, -d), f.at(q * w, hi, -d), kPale);
        }
        redLight(p, f.at(w - .4f, hi + .15f, -d + .1f), .2f);
        redLight(p, f.at(-w + .4f, hi + .15f, -d + .1f), .2f);
        break;
    }
    case Crown::Masts: {
        const float at = base(false);
        const bool alongX = hx > hz;
        const float off = std::max(hx, hz) * .48f, high = g.in(12.0f, 20.0f) * (s.above > 105.0f ? 1.5f : 1.0f);
        for (int i = 0; i < (off > 5.5f ? 2 : 1); ++i) {
            const float q = i ? -off : off;
            lattice(p, Vec3(c.x + (alongX ? q : 0), at - .02f, c.z + (alongX ? 0 : q)), std::min(1.3f, r * .3f), i ? high * .62f : high);
        }
        if (off <= 2.6f || (r > 3.0f && g.chance(.4f))) coolingTower(p, Frame(Vec3(c.x, at, c.z), alongX ? kDirs[0] : kDirs[1]), 1);
        break;
    }
    case Crown::Helipad: {
        const float at = base(false), pr = std::min(r + .2f, 9.5f);
        const Vec3 o(c.x, at, c.z), deck(.17f, .18f, .185f), white(.68f, .68f, .66f);
        std::vector<Vec3> rim;
        for (int i = 0; i < 8; ++i) { const float a = -TWO_PI * ((float)i + .5f) / 8.0f; rim.push_back(o + Vec3(std::cos(a) * pr, 0, std::sin(a) * pr)); }
        for (int i = 0; i < 8; i += 1) pipe(p.metal(), o + (rim[(size_t)i] - o) * .8f, o + (rim[(size_t)i] - o) * .8f + Vec3(0, 1.3f, 0), .14f, .14f, kIron, 4);
        prism(p.metal(), rim, at + 1.3f, at + 1.6f, deck);
        // Its underside shows from the street behind.
        for (int i = 0; i < 8; ++i) tri(p.metal(), -kUp, o + Vec3(0, 1.3f, 0), rim[(size_t)i] + Vec3(0, 1.3f, 0), rim[(size_t)((i + 1) & 7)] + Vec3(0, 1.3f, 0), deck);
        const Frame f(o + Vec3(0, 1.6f, 0), s.out);
        SimpleMeshData& m = p.of(NySkin::Plaster);
        for (int i = 0; i < 24; ++i) {                          // the ring
            const float a = TWO_PI * (float)i / 24.0f, b = TWO_PI * (float)(i + 1) / 24.0f;
            const Vec3 u(std::cos(a), 0, std::sin(a)), v(std::cos(b), 0, std::sin(b));
            facing(m, kUp, f.o + u * (pr * .70f) + kUp * .03f, f.o + v * (pr * .70f) + kUp * .03f, f.o + v * (pr * .63f) + kUp * .03f, f.o + u * (pr * .63f) + kUp * .03f, white);
        }
        for (float q : { -1.0f, 1.0f }) mat(m, f, q * pr * .20f, .03f, 0, pr * .055f, pr * .36f, white);
        mat(m, f, 0, .03f, 0, pr * .15f, pr * .055f, white);
        for (int i = 0; i < 8; ++i) {
            const Vec3 q = lerp(rim[(size_t)i], o, .04f) + Vec3(0, 1.6f, 0), t = lerp(rim[(size_t)((i + 1) & 7)], o, .04f) + Vec3(0, 1.6f, 0);
            for (const Vec3& e : { q, lerp(q, t, .5f) }) crate(p.p.glow, Frame(e, kDirs[0]), 0, .09f, 0, .12f, .09f, .12f, Vec3(.25f, 1.0f, .45f));
        }
        // A windsock.
        const Vec3 w = lerp(rim[2], o, .06f) + Vec3(0, 1.6f, 0);
        pipe(p.metal(), w, w + Vec3(0, 3.4f, 0), .05f, .04f, white, 4);
        for (int i = 0; i < 3; ++i) pipe(m, w + Vec3(.55f * (float)i, 3.2f - .10f * (float)i, 0), w + Vec3(.55f * (float)(i + 1), 3.1f - .10f * (float)i, 0), .26f - .05f * (float)i, .21f - .05f * (float)i, (i & 1) ? white : Vec3(.68f, .20f, .03f), 6);
        redLight(p, w + Vec3(0, 3.4f, 0), .15f);
        break;
    }
    default: {                                                  // Drum: lit rings one above another
        const float at = base(false);
        const Vec3 o(c.x, at - .02f, c.z);
        float q = r * .95f, h = 0.0f;
        for (int i = 0; i < 3; ++i) {
            const float t = 2.0f + .16f * q;
            lathe(p.metal(), o, { { q, h }, { q, h + t }, { q * .86f, h + t } }, tint, 16);
            pipe(p.p.glow, o + Vec3(0, h + t, 0), o + Vec3(0, h + t + .55f, 0), q * .88f, q * .88f, Vec3(.62f, .80f, 1.0f), 16);
            lathe(p.metal(), o, { { q * .93f, h + t + .55f }, { 0, h + t + .60f } }, tint * .8f, 16);
            h += t + .58f;
            q *= .88f;
        }
        for (int i = 0; i < 6; ++i) {                           // fins that tie the rings together
            const float a = TWO_PI * (float)i / 6.0f;
            const Vec3 n(std::sin(a), 0, std::cos(a));
            beam(p.metal(), o + n * (r * .98f), o + n * (r * .68f) + Vec3(0, h + 1.2f, 0), .16f, kPale);
        }
        spire(p, o + Vec3(0, h, 0), .4f, g.in(9.0f, 16.0f), kPale);
        break;
    }
    }
}

// A window cleaners' machine: a trolley, a jib over the parapet, the cradle parked
// outside just under the coping, clear of the top row of windows.
void windowRig(Pen& p, const Frame& f, Dice& g) {
    SimpleMeshData& m = p.metal();
    const Vec3 yellow(.62f, .38f, .03f);
    for (float s : { -1.4f, 1.4f }) crate(m, f, s, .06f, -1.6f, .08f, .06f, 1.0f, kIron);
    crate(m, f, 0, .71f, -1.7f, 1.0f, .59f, .7f, yellow, All);
    crate(m, f, 0, 1.75f, -1.55f, .22f, .5f, .22f, kPale, Cheeks | Back);
    const float reach = 1.0f;
    crate(m, f, 0, 2.35f, .5f * (reach - 2.3f), .15f, .14f, .5f * (reach + 2.3f), yellow, All);
    crate(m, f, 0, 2.35f, reach, 1.5f, .09f, .09f, yellow, All);
    crate(m, f, 0, 0.0f, reach, 1.7f, .06f, .38f, kZinc, All);
    for (float s : { -1.0f, 1.0f }) {
        cloth(m, f.at(s * 1.45f - .015f, 2.3f, reach), f.at(s * 1.45f + .015f, 2.3f, reach), Vec3(0, -2.28f, 0), kIron);
        const Frame q(f.at(0, 0, reach), f.n * s);
        cloth(m, q.at(-1.7f, 1.0f, .36f), q.at(1.7f, 1.0f, .36f), Vec3(0, -.06f, 0), kZinc);
        cloth(m, q.at(-1.7f, .32f, .36f), q.at(1.7f, .32f, .36f), Vec3(0, -.30f, 0), yellow);
        for (int i = 0; i < 4; ++i) {
            const float x = lerpf(-1.68f, 1.66f, (float)i / 3.0f);
            cloth(m, q.at(x, 1.0f, .36f), q.at(x + .04f, 1.0f, .36f), Vec3(0, -1.0f, 0), kZinc);
        }
    }
    crate(m, f, g.in(-.8f, .8f), .24f, reach, .16f, .18f, .16f, Vec3(.10f, .20f, .42f));     // the bucket
}

} // namespace nyroof
} // namespace pm
