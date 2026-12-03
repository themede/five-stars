// plane_tree.cpp - a street plane tree of our own: the big-leaved, patch-barked
// shade tree of the city's avenues, grown from a seed rather than modelled.
//
// The skeleton grows from the ground: a clear trunk, a few scaffold limbs and
// four orders of branches under it, each bending up, out and (when thin) down
// as it goes, and stopped by the crown's envelope so the tree keeps a street
// tree's rounded head. Every branch is a tube with a bark of its own: on the
// trunk and the limbs the plane's jigsaw of peeling plates (old grey-brown bark
// falling away from cream, olive and ochre under-bark), on the thin wood a
// smooth olive-brown with lenticels.
//
// Leaves are real geometry, both faces in one piece (the renderer has no alpha
// test): a palmate five-lobed blade with its petiole, cupped and drooping,
// veined on top and paler underneath. A few twig prototypes, each a twig and
// its leaves, are painted once and instanced at every twig spot the skeleton
// left, so a crown of thousands of leaves costs a handful of painted leaves.
//
// Frame: y up from the ground, the trunk at the origin. Mesh parts (one per
// atlas): bark, and leaves with their twigs.
// Knobs: seed, height, twigs (how many twig spots per metre of fine branch).
#include "../../core/forge.h"

namespace {

struct Rng {
    uint32_t s;
    explicit Rng(uint32_t x) : s(x*2654435761u + 12345u) { if (!s) s = 1; }
    uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float f() { return (u() >> 8) / 16777216.f; }
    float r(float a, float b) { return a + (b - a)*f(); }
};

// Cells with the id of the nearest one: the bark's plates.
struct Cell { float d1, d2, id; };
Cell cellAt(const Vec3& p) {
    int x = (int)std::floor(p.x), y = (int)std::floor(p.y), z = (int)std::floor(p.z);
    Cell c{9, 9, 0};
    for (int k = -1; k <= 1; ++k) for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
        int a = x+i, b = y+j, e = z+k;
        Vec3 q(a + hf(a,b,e), b + hf(a+57,b,e), e + hf(a,b+91,e));
        float d = length(q - p);
        if (d < c.d1) { c.d2 = c.d1; c.d1 = d; c.id = hf(a+13,b+7,e+3); } else if (d < c.d2) c.d2 = d;
    }
    return c;
}

Vec3 perp(const Vec3& d) { return normalize(std::fabs(d.y) < .9f ? cross(d, Vec3(0,1,0)) : cross(d, Vec3(1,0,0))); }
Vec3 rotAbout(const Vec3& v, const Vec3& axis, float a) { return rotate(Quat::axisAngle(axis, a), v); }

// ------------------------------------------------------------ the skeleton ---
struct Branch { std::vector<Vec3> c; std::vector<float> r; int depth = 0; float len = 0; };
struct Spot { Vec3 o, x, y, z; float s; int kind; };       // a twig: where, its frame (z along it, y its up), size, prototype

std::vector<Branch> BR;
std::vector<Spot> SPOTS;
int seed = 7, kinds = 6;
float treeH = 9.5f, twigRate = 4.5f;
Vec3 crownC(0, 6.1f, 0), crownR(4.2f, 3.6f, 4.2f);

// How far along d from p before leaving the crown's ellipsoid: its far side,
// so a limb that starts just under the head still grows through it; 0 if the
// line misses the head or it is behind.
float toEnvelope(const Vec3& p, const Vec3& d) {
    Vec3 q((p.x - crownC.x)/crownR.x, (p.y - crownC.y)/crownR.y, (p.z - crownC.z)/crownR.z);
    Vec3 e(d.x/crownR.x, d.y/crownR.y, d.z/crownR.z);
    float a = dot(e, e), b = dot(q, e), c = dot(q, q) - 1, disc = b*b - a*c;
    if (disc <= 0) return 0;
    return std::max(0.f, (-b + std::sqrt(disc)) / a);
}
float inside(const Vec3& p) {                              // 0 at the centre, 1 on the envelope
    Vec3 q((p.x - crownC.x)/crownR.x, (p.y - crownC.y)/crownR.y, (p.z - crownC.z)/crownR.z);
    return length(q);
}

// per order: bend up, bend out (away from the trunk), droop at the thin end, wobble (all per metre)
const float kUp[5]    = { 1.2f, .16f, .05f, .00f, -.02f };
const float kOut[5]   = { .0f,  .10f, .14f, .10f, .06f };
const float kDroop[5] = { .0f,  .0f,  .06f, .22f, .30f };
const float kWob[5]   = { .10f, .18f, .45f, .60f, .70f };
const float kTaper[5] = { .80f, .40f, .38f, .36f, .45f };

// A twig's up, which its leaves face: up and out of the head, the way a crown's
// outer leaves turn to the light (straight up, a side view sees only their
// undersides, and with no light through a leaf those are dark).
Vec3 twigUp(const Vec3& p, const Vec3& z, float roll) {
    Vec3 out = normalizeSafe(p - crownC, Vec3(0,1,0));
    Vec3 want = normalize(Vec3(0, .75f, 0) + out);
    Vec3 up = want - z*dot(want, z);
    up = lengthSq(up) < 1e-4f ? perp(z) : normalize(up);
    return rotAbout(up, z, roll);
}

void addTwigs(const Branch& b, float t0, Rng& g) {
    float az = g.r(0, 6.28f);
    for (float s = t0*b.len; s <= b.len; s += 1.f/twigRate) {
        int i = std::min((int)b.c.size() - 2, (int)(s / b.len * (b.c.size() - 1)));
        Vec3 p = b.c[i], d = normalize(b.c[i+1] - b.c[i]);
        if (inside(p) < .45f) continue;                    // no leaves deep inside the head: the light does not get there
        Vec3 n1 = perp(d), n2 = cross(d, n1);
        az += 2.4f + g.r(-.3f, .3f);
        Vec3 side = n1*std::cos(az) + n2*std::sin(az);
        Vec3 z = normalize(d*.75f + side*.85f + Vec3(0, .25f, 0));
        Vec3 up = twigUp(p, z, g.r(-.35f, .35f));
        Vec3 x = cross(up, z);
        SPOTS.push_back({p, x, up, z, g.r(.85f, 1.12f), (int)(g.u() % (uint32_t)kinds)});
    }
    // and one at the tip, carrying on
    Vec3 d = normalize(b.c.back() - b.c[b.c.size()-2]);
    Vec3 z = normalize(d + Vec3(0, .15f, 0)); Vec3 up = twigUp(b.c.back(), z, 0); Vec3 x = cross(up, z);
    SPOTS.push_back({b.c.back(), x, up, z, g.r(.9f, 1.1f), (int)(g.u() % (uint32_t)kinds)});
}

void grow(Vec3 p, Vec3 d, float len, float r0, int depth, Rng& g) {
    if (depth >= 1) { float lim = toEnvelope(p, d); len = std::min(len, lim + .25f); }
    if (len < .14f || r0 < .0035f) return;
    int n = std::max(4, (int)std::ceil(len / (depth == 0 ? .10f : .14f)));
    float step = len / n;
    Branch b; b.depth = depth; b.len = len;
    Vec3 q = p, dir = d; float seedOff = g.r(0, 100);
    for (int i = 0; i <= n; ++i) {
        float t = (float)i / n;
        b.c.push_back(q);
        float r = r0 * lerpf(1.f, kTaper[depth], t);
        if (i == n) r *= depth == 0 ? 1.f : .35f;          // a closed, pointed end
        b.r.push_back(std::max(r, .0012f));
        Vec3 out = normalizeSafe(Vec3(q.x, 0, q.z), perp(dir));
        Vec3 wob(noise(Vec3(seedOff, q.y*1.3f, 0)), noise(Vec3(0, seedOff, q.x*1.3f))*.5f, noise(Vec3(q.z*1.3f, 0, seedOff)));
        dir = normalize(dir + (Vec3(0, kUp[depth], 0) + out*kOut[depth] + Vec3(0, -kDroop[depth]*t, 0) + wob*kWob[depth]) * step);
        q = q + dir * step;
    }
    BR.push_back(b);
    const Branch B = BR.back();
    auto rAt = [&](float t) { return r0 * lerpf(1.f, kTaper[depth], t); };
    auto at = [&](float t, Vec3& pp, Vec3& dd) { int i = std::min((int)B.c.size() - 2, (int)(t * (B.c.size() - 1))); pp = B.c[i]; dd = normalize(B.c[i+1] - B.c[i]); };
    if (depth == 0) {
        // the head: four limbs a quarter turn apart from the top of the clear trunk,
        // then a leader leaning into the widest gap they left (they wander as they grow)
        float az = g.r(0, 6.28f);
        std::vector<float> ends;
        for (int k = 0; k < 5; ++k) {
            bool leader = k == 4;
            float t = leader ? .76f : .80f + .045f*k; Vec3 pp, dd; at(t, pp, dd);
            float tilt = leader ? .16f : g.r(.48f, .66f);
            float a = az + k*1.5708f + g.r(-.15f, .15f);
            if (leader) {
                std::sort(ends.begin(), ends.end());
                float gap = 0;
                for (size_t i = 0; i < ends.size(); ++i) {
                    float a0 = ends[i], a1 = i + 1 < ends.size() ? ends[i+1] : ends[0] + 6.2831853f;
                    if (a1 - a0 > gap) { gap = a1 - a0; a = (a0 + a1)*.5f; }
                }
            }
            Vec3 side(std::cos(a), 0, std::sin(a));
            Vec3 cd = normalize(dd*std::cos(tilt) + side*std::sin(tilt));
            size_t idx = BR.size();
            grow(pp, cd, (leader ? 6.0f : g.r(4.3f, 5.0f)) * treeH / 9.5f, rAt(t) * (leader ? .68f : g.r(.56f, .64f)), 1, g);
            if (!leader && idx < BR.size()) ends.push_back(std::atan2(BR[idx].c.back().z, BR[idx].c.back().x));
        }
        return;
    }
    if (depth >= 4) { addTwigs(B, .20f, g); return; }
    static const int kKids[4] = { 0, 6, 5, 4 };
    static const float kAng[4] = { 0, .80f, .90f, .95f };
    int kids = kKids[depth];
    float az = g.r(0, 6.28f);
    for (int k = 0; k < kids; ++k) {
        float t = lerpf(depth == 1 ? .16f : .12f, .94f, (k + g.r(.1f, .9f)) / kids);
        Vec3 pp, dd; at(t, pp, dd);
        az += 2.4f + g.r(-.25f, .25f);
        Vec3 n1 = perp(dd), n2 = cross(dd, n1);
        Vec3 side = n1*std::cos(az) + n2*std::sin(az);
        // children lean outward and toward the light rather than into the trunk
        Vec3 out = normalizeSafe(Vec3(pp.x, 0, pp.z), side);
        side = normalizeSafe(side + out*.35f + Vec3(0, .25f, 0), side);
        float ang = kAng[depth] + g.r(-.15f, .15f);
        Vec3 cd = normalize(dd*std::cos(ang) + side*std::sin(ang));
        float cl = B.len * g.r(.50f, .66f) * (1 - .35f*t);
        grow(pp, cd, cl, std::min(rAt(t)*g.r(.55f, .68f), rAt(t)*.8f), depth + 1, g);
    }
    if (depth == 3) addTwigs(B, .45f, g);
}

// --------------------------------------------------------------- the bark ---
Paint barkPaint(float rad) {
    return [rad](const S& s, M& m) {
        const Vec3& P = s.P;
        float big = sst(.025f, .11f, rad);
        // thin wood: smooth olive-brown, lenticels, a little sheen
        Vec3 young = Vec3(.47f, .43f, .33f) * (.92f + .16f*fbm(P*40.f, 3));
        float len = cellAt(Vec3(P.x*900, P.y*380, P.z*900)).d1;
        young = lerp(young, Vec3(.66f, .62f, .50f), sst(.22f, .10f, len)*.6f);
        float rough = .72f;
        Vec3 col = young; float h = .00008f*fbm(P*300.f, 2);
        if (big > 0) {
            // the jigsaw: plates of 5 to 10 cm, warped so they are not cells
            float k = 1.f / lerpf(.045f, .085f, sst(.10f, .20f, rad));
            Vec3 w(fbm(P*7.f, 3), fbm(P*7.f + Vec3(5,1,2), 3), fbm(P*7.f + Vec3(2,7,3), 3));
            Vec3 w2(fbm(P*38.f, 2), fbm(P*38.f + Vec3(3,8,1), 2), fbm(P*38.f + Vec3(9,2,6), 2));   // and a fine one: torn edges, not straight cuts
            Cell c = cellAt(P*k + w*1.3f + w2*.22f);
            float oldShare = lerpf(.62f, .22f, sst(.8f, 4.5f, P.y));     // the old bark hangs on low on the trunk
            float id = c.id; Vec3 plate; float pr, ph;
            float var = .90f + .2f*hf((int)(id*9973), 3, 1);
            if (id < oldShare) {                                  // old outer bark: grey-brown, flaky, standing proud
                plate = Vec3(.43f, .39f, .32f) * (.88f + .24f*fbm(P*55.f, 3)); pr = .88f; ph = .0010f + .0003f*fbm(P*120.f, 2);
            } else {
                float u = (id - oldShare) / (1 - oldShare);
                if (u < .34f)      { plate = Vec3(.80f, .76f, .60f); pr = .60f; }    // fresh: cream
                else if (u < .68f) { plate = Vec3(.60f, .61f, .45f); pr = .66f; }    // olive grey-green
                else               { plate = Vec3(.71f, .60f, .43f); pr = .64f; }    // ochre
                plate = plate * var * (.94f + .10f*fbm(P*25.f, 3)); ph = 0;
            }
            float e = c.d2 - c.d1;                                // 0 on a plate's edge
            plate = lerp(plate, Vec3(.30f, .27f, .22f), sst(.07f, .0f, e)*(id < oldShare ? .75f : .45f));
            if (id < oldShare) ph += .0007f*sst(.18f, .02f, e);    // the edge of an old plate curls up
            else ph -= .0003f*sst(.05f, .0f, e);
            col = lerp(young, plate, big); rough = lerpf(rough, pr, big); h = lerpf(h, ph, big);
        }
        // ground: soil splashed up the foot, a green film on the shaded side
        float foot = sst(.55f, .0f, P.y);
        col = lerp(col, Vec3(.30f, .27f, .22f), foot*.55f);
        col = lerp(col, Vec3(.32f, .37f, .22f), foot*sst(.2f, -.6f, s.N.z)*.4f);
        m.c = col; m.r = rough; m.h = h;
    };
}

// One tube along a branch: parallel-transported rings, a collar where it leaves
// its parent, and on the trunk the flare of the roots.
void addBranch(const Branch& b) {
    size_t n = b.c.size();
    std::vector<Vec3> T(n), N(n), Bn(n);
    for (size_t i = 0; i < n; ++i) T[i] = normalize(b.c[std::min(i+1, n-1)] - b.c[i ? i-1 : 0]);
    N[0] = perp(T[0]);
    for (size_t i = 1; i < n; ++i) { Vec3 v = N[i-1] - T[i]*dot(N[i-1], T[i]); N[i] = normalizeSafe(v, perp(T[i])); }
    for (size_t i = 0; i < n; ++i) Bn[i] = cross(T[i], N[i]);
    float r0 = b.r[0];
    bool trunk = b.depth == 0;
    auto base = [&, trunk, r0](float u, float v) {
        float x = v * (n - 1); size_t i = std::min(n - 2, (size_t)x); float f = x - i;
        Vec3 c = lerp(b.c[i], b.c[i+1], f), nn = normalizeSafe(lerp(N[i], N[i+1], f), N[i]), bb = normalizeSafe(lerp(Bn[i], Bn[i+1], f), Bn[i]);
        float r = lerpf(b.r[i], b.r[i+1], f);
        float a = u * 6.2831853f;
        if (trunk) {
            float y = std::max(0.f, c.y);
            float flare = .55f*std::exp(-y/.32f);
            float lobes = .5f + .5f*std::cos(5*a + .7f*std::sin(2*a));
            r *= 1 + flare*(.45f + .9f*lobes) + .03f*noise(Vec3(std::cos(a)*3, y*4, std::sin(a)*3));
        } else {
            float s = v * b.len;
            r *= 1 + .30f*std::exp(-s / (2.2f*r0));
        }
        return c + (nn*std::cos(a) + bb*std::sin(a)) * r;
    };
    float circ = 6.2831853f * (r0 * (trunk ? 1.25f : .75f));
    int nu = std::max(6, std::min(trunk ? 40 : 28, (int)std::lround(circ / .02f)));
    int nv = trunk ? (int)n * 2 : (int)n;
    With k; G.atlas = 0; G.group = 1; G.paint = barkPaint(r0);
    G.dens = trunk ? 2.2f : b.depth == 1 ? 1.5f : b.depth == 2 ? .9f : .55f;
    addGrid(nu, nv, circ, b.len, true, base, nullptr);
}

// --------------------------------------------------------------- the leaf ---
// Outline in polar (degrees from the midrib, radius in blade lengths), from the
// petiole's notch round to the other side: five lobes, the middle one longest.
const float kOutline[][2] = { {-150,.22f}, {-100,.50f}, {-76,.40f}, {-62,.66f}, {-48,.86f}, {-36,.66f}, {-24,.50f}, {-12,.76f},
                              {0,1.f}, {12,.76f}, {24,.50f}, {36,.66f}, {48,.86f}, {62,.66f}, {76,.40f}, {100,.50f}, {150,.22f} };
const int kOutN = 17;
const float kPet = .065f;                                  // petiole length, m

struct LeafLook { Vec3 top, under; float L; float rho[kOutN]; uint32_t id; };

float rhoAt(const LeafLook& lk, float phiDeg) {            // the blade's edge at that angle, blade lengths
    if (phiDeg <= kOutline[0][0]) return lk.rho[0];
    for (int i = 0; i + 1 < kOutN; ++i) if (phiDeg <= kOutline[i+1][0]) {
        float f = (phiDeg - kOutline[i][0]) / (kOutline[i+1][0] - kOutline[i][0]); return lerpf(lk.rho[i], lk.rho[i+1], f);
    }
    return lk.rho[kOutN - 1];
}

Paint leafPaint(LeafLook lk, float hw) {
    return [lk, hw](const S& s, M& m) {
        bool under = s.a > 2*hw + .004f;
        float x = under ? (3*hw + .008f) - s.a : s.a - hw, y = s.b - kPet;
        float L = lk.L;
        if (y < .002f && std::fabs(x) < .004f) {           // the petiole
            m.c = Vec3(.50f, .50f, .27f); m.r = .6f; m.h = 0; return;
        }
        // five main veins from the notch to the lobe tips, secondaries off them toward the edge
        static const float kVein[5][2] = { {0,1.f}, {-48,.86f}, {48,.86f}, {-100,.50f}, {100,.50f} };
        float vein = 0, vein2 = 0, best = 9;
        for (int i = 0; i < 5; ++i) {
            float ph = kVein[i][0] * kPi / 180;
            Vec3 d(std::sin(ph), std::cos(ph), 0); float len = kVein[i][1] * L * .93f;
            float t = x*d.x + y*d.y, sx = x*d.y - y*d.x;
            float tc = clampf(t, 0, len), dist = length(Vec3(x - d.x*tc, y - d.y*tc, 0));
            float w = lerpf(.0010f, .00025f, saturate(t/len));
            vein = std::max(vein, sst(w + .0005f, w*.4f, dist));
            if (dist < best && t > 0) {                     // the secondaries of the nearest main vein
                best = dist;
                float phase = (t - std::fabs(sx)*.75f) / .012f;
                float dl = std::fabs(phase - std::floor(phase) - .5f) * .012f * .8f;
                vein2 = sst(.0008f, .0002f, dl) * sst(.002f, .006f, std::fabs(sx)) * sst(len*1.05f, len*.6f, t);
            }
        }
        float net = sst(.10f, .0f, worley(Vec3(x, y, (float)(lk.id % 97)) * 230.f)) * .35f;
        float phi = std::atan2(x, y) * 180 / kPi, rr = length(Vec3(x, y, 0)) / (L * rhoAt(lk, phi));
        float lv = hf((int)lk.id, 5, 9);
        if (!under) {
            Vec3 c = lk.top * (.92f + .14f*fbm(Vec3(x, y, lv*10)*60.f, 3));
            c = lerp(c, c*Vec3(1.25f, 1.15f, .80f), sst(.75f, 1.f, rr)*.35f);          // the edge a little yellower
            c = lerp(c, Vec3(.48f, .56f, .26f), vein*.55f + vein2*.25f);
            c = c * (1 - net*.10f);
            // now and then a spot: brown, with a yellow halo
            Cell sp = cellAt(Vec3(x*70, y*70, lv*31));
            if (sp.id < .035f) { c = lerp(c, Vec3(.52f, .50f, .20f), sst(.42f, .20f, sp.d1)*.6f); c = lerp(c, Vec3(.30f, .22f, .12f), sst(.22f, .10f, sp.d1)); }
            m.c = c; m.r = .46f + .08f*lv; m.h = -.00014f*vein - .00006f*vein2 + .00002f*fbm(Vec3(x, y, 0)*500.f, 2);
        } else {
            Vec3 c = lk.under * (.94f + .10f*fbm(Vec3(x, y, lv*10)*60.f, 3));
            c = lerp(c, Vec3(.66f, .66f, .48f), vein*.6f + vein2*.3f);
            m.c = c; m.r = .80f; m.h = .00030f*vein + .00010f*vein2;
        }
        m.ao = 1 - .25f*sst(.05f*L, -.02f, y);             // shade at the base, where the blade meets the twig
    };
}

// One leaf, both faces in one piece: top in the left half of the unwrap, the
// underside mirrored in the right half. Built in the blade's frame (x across, y
// along the midrib from the petiole's notch, z out of the top face).
void addLeaf(const LeafLook& lk) {
    float L = lk.L, hw = .66f*L;
    float cup = .10f + .06f*hf((int)lk.id, 1, 2), droop = .14f + .08f*hf((int)lk.id, 2, 3), fold = .05f;
    auto zOf = [&](float x, float y) {
        if (y < 0) return .30f*y;                           // the petiole climbs to the blade
        return L*(cup*(x/L)*(x/L) - droop*(y/L)*(y/L)) + fold*std::fabs(x)*sst(0, .3f*L, y);
    };
    auto nOf = [&](float x, float y) {
        const float e = .0005f;
        float dx = (zOf(x + e, y) - zOf(x - e, y)) / (2*e), dy = (zOf(x, y + e) - zOf(x, y - e)) / (2*e);
        return normalize(Vec3(-dx, -dy, 1));
    };
    // the blade polygon, then the petiole as a strip down from the notch
    // coarser levels keep the lobe tips and sinuses (level 1) or just the tips
    // (level 2, the shadow pass) and lose the petiole; the unwrap is the same
    static const int kLod1[] = { 0, 1, 2, 4, 6, 8, 10, 12, 14, 15, 16 }, kLod2[] = { 0, 1, 4, 8, 12, 15, 16 };
    std::vector<int> keep;
    if (LOD == 0) for (int i = 0; i < kOutN; ++i) keep.push_back(i);
    else if (LOD == 1) keep.assign(std::begin(kLod1), std::end(kLod1));
    else keep.assign(std::begin(kLod2), std::end(kLod2));
    std::vector<PN> poly; poly.push_back({0, 0, 0, 0});
    for (int i : keep) { float ph = kOutline[i][0] * kPi / 180, r = lk.rho[i] * L; poly.push_back({r*std::sin(ph), r*std::cos(ph), 0, 0}); }
    std::vector<uint32_t> tri = earclip(poly);
    std::vector<Vec3> p2; for (const PN& q : poly) p2.push_back(Vec3(q.x, q.y, 0));
    if (LOD == 0) {
        uint32_t pb = (uint32_t)p2.size();
        const float pw = .0016f;
        p2.push_back(Vec3(-pw, -kPet, 0)); p2.push_back(Vec3(pw, -kPet, 0)); p2.push_back(Vec3(pw, .004f, 0)); p2.push_back(Vec3(-pw, .004f, 0));
        for (uint32_t k : { pb, pb+1, pb+2, pb, pb+2, pb+3 }) tri.push_back(k);
    }
    Piece P; P.W = 4*hw + .008f; P.H = L + kPet;
    for (int side = 0; side < 2; ++side) {
        uint32_t o = (uint32_t)P.v.size();
        for (const Vec3& q : p2) {
            Vtx v; Vec3 n = nOf(q.x, q.y);
            v.p = Vec3(q.x, q.y, zOf(q.x, q.y)) - (side ? n*.00015f : Vec3(0,0,0));
            v.n = side ? n*-1.f : n;
            v.a = side ? (3*hw + .008f) - q.x : q.x + hw; v.b = q.y + kPet;
            v.u = v.a / P.W; v.v = v.b / P.H;
            P.v.push_back(v);
        }
        for (size_t k = 0; k + 2 < tri.size(); k += 3) {
            if (!side) { P.ix.push_back(o + tri[k]); P.ix.push_back(o + tri[k+1]); P.ix.push_back(o + tri[k+2]); }
            else       { P.ix.push_back(o + tri[k]); P.ix.push_back(o + tri[k+2]); P.ix.push_back(o + tri[k+1]); }
        }
    }
    finalizePiece(P);
}

Paint twigPaint() {
    return [](const S& s, M& m) {
        Vec3 c = Vec3(.40f, .34f, .24f) * (.9f + .18f*noise(Vec3(s.a*300, s.b*60, 0)));
        float len = cellAt(Vec3(s.a*700, s.b*260, 0)).d1;
        c = lerp(c, Vec3(.62f, .57f, .44f), sst(.20f, .08f, len)*.7f);
        c = lerp(c, Vec3(.46f, .44f, .26f), sst(.6f, 1.f, s.v)*.5f);            // green toward the tip, this year's wood
        m.c = c; m.r = .62f; m.h = 0;
    };
}

// A twig and its leaves, in the twig's frame: z along the twig, y its up.
void addTwigProto(int kind) {
    Rng g(seed*977u + kind*131u + 5u);
    float tl = g.r(.24f, .32f);
    int leaves = 5;
    std::vector<Vec3> c; for (int i = 0; i <= 6; ++i) { float t = i / 6.f; c.push_back(Vec3(.012f*std::sin(t*3 + kind), .02f*t*t, tl*t)); }
    {
        Branch b; b.c = c; b.depth = 9; b.len = tl;
        for (int i = 0; i <= 6; ++i) b.r.push_back(lerpf(.0042f, .0022f, i / 6.f));
        size_t n = b.c.size();
        auto base = [b, n](float u, float v) {
            float x = v * (n - 1); size_t i = std::min(n - 2, (size_t)x); float f = x - i;
            Vec3 cc = lerp(b.c[i], b.c[i+1], f), T = normalize(b.c[i+1] - b.c[i]);
            Vec3 N = normalize(cross(T, Vec3(1,0,0))), B = cross(T, N);
            float a = u * 6.2831853f, r = lerpf(b.r[i], b.r[i+1], f);
            return cc + (N*std::cos(a) + B*std::sin(a)) * r;
        };
        // by hand rather than addGrid, which keeps at least eight sides: a twig is
        // repeated some two thousand times, and five sides are enough at 3 mm
        const int nu = LOD == 0 ? 5 : LOD == 1 ? 4 : 3, nv = LOD == 0 ? 5 : LOD == 1 ? 3 : 2;
        Piece P; P.W = 6.2831853f*.0032f; P.H = tl;
        for (int j = 0; j <= nv; ++j) for (int i = 0; i <= nu; ++i) {
            float u = (float)i / nu, v = (float)j / nv; Vtx q;
            q.p = base(i == nu ? 0.f : u, v);
            float x = v * (n - 1); size_t s = std::min(n - 2, (size_t)x);
            Vec3 ctr = lerp(b.c[s], b.c[s+1], x - s);
            q.n = normalizeSafe(q.p - ctr, Vec3(0,1,0));
            q.u = u; q.v = v; q.a = u*P.W; q.b = v*P.H;
            P.v.push_back(q);
        }
        for (int j = 0; j < nv; ++j) for (int i = 0; i < nu; ++i) {
            uint32_t a = j*(nu+1)+i, bq = a+1, cq = a+nu+1, d = cq+1;
            for (uint32_t kq : { a, bq, d, a, d, cq }) P.ix.push_back(kq);
        }
        With k; G.paint = twigPaint();
        finalizePiece(P);
    }
    for (int i = 0; i < leaves; ++i) {
        bool tip = i == leaves - 1;
        float t = tip ? 1.f : lerpf(.22f, .86f, i / (float)(leaves - 2));
        Vec3 at = lerp(c[std::min(5, (int)(t*6))], c[std::min(6, (int)(t*6) + 1)], t*6 - std::floor(t*6));
        float sideSign = (i & 1) ? 1.f : -1.f;
        Vec3 side = normalize(Vec3(sideSign, g.r(.1f, .5f), g.r(-.1f, .1f)));
        Vec3 pet = tip ? normalize(Vec3(g.r(-.1f, .1f), .25f, 1)) : normalize(Vec3(0, 0, 1)*std::cos(.95f) + side*std::sin(.95f));
        Vec3 Y = normalize(pet + Vec3(0, 0, .25f) - Vec3(0, .12f, 0));
        Vec3 Z = normalize(Vec3(0,1,0) - Y*Y.y);
        Z = rotAbout(Z, Y, g.r(-.45f, .45f) + sideSign*.15f);
        Vec3 X = cross(Y, Z);
        LeafLook lk;
        lk.id = (uint32_t)(kind*16 + i + seed*101);
        lk.L = (tip ? .82f : 1.f) * g.r(.165f, .215f);
        for (int j = 0; j < kOutN; ++j) {
            float r = kOutline[j][1] * (1 + g.r(-.05f, .05f));
            if (j == 2 || j == 6 || j == 10 || j == 14) r += g.r(-.06f, .07f);    // how deep the sinuses go
            lk.rho[j] = r;
        }
        float tone = g.f();
        lk.top = lerp(Vec3(.25f, .38f, .12f), Vec3(.32f, .45f, .14f), tone);
        if (g.f() < .15f) lk.top = Vec3(.40f, .46f, .16f);                       // a yellower, older leaf
        lk.under = lerp(Vec3(.54f, .62f, .38f), Vec3(.60f, .66f, .42f), tone);   // light comes through a leaf; the renderer has no translucency, so the underside carries it
        // the leaf's frame: the petiole's foot sits on the twig
        Vec3 o = at + Y*kPet - Z*(.30f*-kPet);
        With k; G.warp = comp(G.warp ? G.warp : Warp([](const Vec3& p) { return p; }), frame(o, X, Y, Z));
        G.paint = leafPaint(lk, .66f*lk.L);
        addLeaf(lk);
    }
}

Warp spotWarp(const Spot& s) { return frame(s.o, s.x*s.s, s.y*s.s, s.z*s.s); }
Warp spotInverse(const Spot& s) {
    return [s](const Vec3& p) { Vec3 d = p - s.o; return Vec3(dot(d, s.x), dot(d, s.y), dot(d, s.z)) * (1.f / s.s); };
}

void setup() {
    seed = iparam("seed", 7, 1, 999, "семя");
    treeH = param("height", 9.5f, 6.f, 13.f, "высота, м");
    twigRate = param("twigs", 4.5f, 2.f, 10.f, "веточек на метр тонкой ветви");
    float k = treeH / 9.5f;
    crownC = Vec3(0, 6.0f*k, 0); crownR = Vec3(4.3f*k, 3.75f*k, 4.3f*k);
    double t0 = forge::now();
    BR.clear(); SPOTS.clear();
    Rng g(seed);
    grow(Vec3(0, -.15f, 0), normalize(Vec3(g.r(-.04f, .04f), 1, g.r(-.04f, .04f))), 3.3f*k, .20f*k, 0, g);
    size_t perDepth[5] = {};
    for (const Branch& b : BR) perDepth[b.depth]++;
    printf("[plane_tree] %zu branches (%zu %zu %zu %zu %zu by order), %zu twigs, %zu leaves, %.2fs\n", BR.size(),
           perDepth[0], perDepth[1], perDepth[2], perDepth[3], perDepth[4], SPOTS.size(), SPOTS.size()*5, forge::now() - t0);
    // where the twigs are: by height and by compass sector, to see the crown's shape in numbers
    int band[12] = {}, sector[8] = {};
    for (const Spot& s : SPOTS) { band[std::min(11, std::max(0, (int)s.o.y))]++; sector[(int)((std::atan2(s.o.z, s.o.x) + kPi) / (2*kPi) * 8) & 7]++; }
    printf("[plane_tree] twigs by metre of height:"); for (int b : band) printf(" %d", b);
    printf("\n[plane_tree] twigs by sector:"); for (int b : sector) printf(" %d", b); printf("\n");
}

void build() {
    for (const Branch& b : BR) addBranch(b);
    // the twig prototypes: each built where its first spot is, then instanced at the rest
    With k; G.atlas = 1; G.group = 2; G.dens = 1;
    for (int kind = 0; kind < kinds; ++kind) {
        int first = -1;
        for (size_t i = 0; i < SPOTS.size(); ++i) if (SPOTS[i].kind == kind) { first = (int)i; break; }
        if (first < 0) continue;
        const Spot& s0 = SPOTS[(size_t)first];
        int p0 = (int)PCS.size();
        { With w; G.warp = spotWarp(s0); addTwigProto(kind); }
        int count = (int)PCS.size() - p0;
        Warp back = spotInverse(s0);
        for (size_t i = (size_t)first + 1; i < SPOTS.size(); ++i) if (SPOTS[i].kind == kind) instancePieces(p0, count, comp(spotWarp(SPOTS[i]), back));
    }
}

} // namespace

static Recipe planeTree() {
    Recipe r; r.name = "plane_tree"; r.setup = setup; r.build = build;
    r.ao.sees = [](int g) { return g == 1 ? 3 : 0; };      // the wood is shaded by wood and leaves; a leaf by nothing (it is instanced)
    r.ao.radius = [](const Piece& p) { return p.group == 1 ? .35f : .002f; };
    r.atlases = {{4096, 2048, "tex_plane_tree", "plane_tree"}, {2048, 1024, "tex_plane_tree_leaf", "plane_tree_leaf"}};
    r.meshFile = "plane_tree.mesh"; r.partNames = {"bark", "leaves"};
    r.view.title = "forge: plane tree";
    r.view.shots = { {"tree", 0, -.60f, .06f, 24.f, 5.0f, 30}, {"trunk", 0, -.40f, .05f, 3.2f, 1.2f, 30},
                     {"limbs", 0, -.40f, -.45f, 4.5f, 3.6f, 40}, {"crown", 0, -.60f, .10f, 7.f, 5.5f, 30, 2.6f, 1.2f},
                     {"leaves", 0, -.60f, .15f, 1.4f, 4.6f, 30, 3.2f, 1.0f}, {"top", 0, -.60f, 1.45f, 26.f, 5.0f, 30},
                     {"side", 0, 1.0f, .06f, 24.f, 5.0f, 30} };
    return r;
}
FORGE_MAIN(planeTree)
