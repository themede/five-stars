// citizen.cpp - the city's man in December, made again from the cloth up.
// Same reference body and head as the civilian (lib/parts/body.h, lib/people),
// new everything a viewer reads as material:
//   - a wool jumper knitted, not painted: every stitch is a pair of yarn legs
//     in a swatch (core/swatch.h), heather fibres in four shades, ribbed hem,
//     cuffs and collar, pills under the arms, folds a centimetre deep
//   - jeans woven: a 3/1 twill swatch, indigo warp over ecru weft, slubby
//     ends, the wash worn through on thighs, knees and seams
//   - leather boots and gloves: full grain swatch, creases where they flex,
//     scuffed toes, welt, stitching, waxed laces
//   - a ribbed beanie lying on the skull, with a turned-up cuff
//   - the face with skin micro relief (pores and furrows) over the face paint
// Everything cloth is shaded as cloth (kShadeCloth: the sheen of fibres).
// The civilian (civilian.cpp) is left as it was, so the two can be compared.
// Run: forge look citizen --hi
// City outfits: forge look citizen --set female=0 (varsity jacket) or 1 (Fair Isle).
#include "../../core/forge.h"
#include "../../core/swatch.h"
#include "../../lib/parts/gear.h"
#include "../../lib/parts/body.h"
#include "../../lib/people/facepaint.h"
#include "../../core/charts.h"
#include "../../lib/portrait/head.h"
#include "resident_surface.h"

enum { gT = 1, gH = 2, gAL = 4, gAR = 8, gLL = 16, gLR = 32, gBoot = 128 };

static pp::Skull SK; static pp::HMesh HEAD;
static Vec3 cSkin, cHair, cDenim(.115f,.160f,.275f), cThread(.80f,.58f,.26f), cBoot(.36f,.22f,.13f), cGlove(.30f,.20f,.13f);
static Loft LShirt, LJean[2], LSleeve[2], LShoe[2];
static Swatch SW_KNIT, SW_RIB, SW_HAT, SW_DENIM, SW_LEATHER, SW_SKIN;
static Yarn YJumper, YHat, YCuff;
static bool HAT = true; static float RELIEF = 1, WEAR = 1;
static bool RESIDENT = false, FEMALE = false, BASE = false, GLOVES = false;

// ---------------------------------------------------------- swatches on pieces ---
// A swatch on a piece whose u runs round it (lofts, rings): a whole number of
// repeats round, so the piece's own seam at u = 0 closes; along it, the unwrap's b.
static Swatch::Px wrapRound(const Swatch& sw, const S& s, float scale = 1) {
    float lx = sw.Lx*scale, reps = std::max(1.f, std::floor(s.W/lx + .5f)), k = reps*lx/std::max(s.W, 1e-4f);
    return sw.at(s.u*reps*sw.Lx, s.b/scale, s.fw*std::max(k, 1.f)/scale);
}
// A swatch with no direction (leather, skin) by position: three projections
// blended by the normal, so it crosses every seam of every chart.
static Swatch::Px tri(const Swatch& sw, const Vec3& P, const Vec3& N, float fw, float scale = 1) {
    float wx = sq(sq(N.x)), wy = sq(sq(N.y)), wz = sq(sq(N.z)), t = wx + wy + wz; wx /= t; wy /= t; wz /= t;
    Swatch::Px o; o.c = Vec3(0,0,0); o.h = o.r = o.k = o.ao = o.var = 0; float f = fw/scale;
    auto add = [&](float w, float x, float y) { if (w < .02f) return; Swatch::Px p = sw.at(x/scale, y/scale, f); o.c = o.c + p.c*w; o.h += p.h*w; o.r += p.r*w; o.k += p.k*w; o.ao += p.ao*w; o.var += p.var*w; };
    add(wx, P.z, P.y); add(wy, P.x + 1.37f, P.z); add(wz, P.x, P.y + .71f);
    float n = std::max(1e-4f, (wx >= .02f ? wx : 0) + (wy >= .02f ? wy : 0) + (wz >= .02f ? wz : 0));
    o.c = o.c*(1/n); o.h /= n; o.r /= n; o.k /= n; o.ao /= n; o.var /= n; return o;
}

// ------------------------------------------------------------------- head ---
static Vec3 skinOf(int tone) {
    switch (tone) { case 1: return Vec3(.83f,.66f,.52f); case 2: return Vec3(.46f,.31f,.23f); case 3: return Vec3(.68f,.50f,.38f); default: return Vec3(.82f,.63f,.54f); }
}
static void meshOf(const std::vector<uint32_t>& tris, TriMesh& out) {
    std::vector<int> map(HEAD.v.size(), -1); out = TriMesh();
    for (uint32_t i : tris) { if (map[i] < 0) { map[i] = (int)out.v.size(); FV f; f.p = HEAD.v[i].p; f.n = HEAD.v[i].n; out.v.push_back(f); } out.i.push_back((uint32_t)map[i]); }
}
static float napeFade(const Vec3& q) { return lerpf(1.f, sst(-8.6f, -4.6f, q.y), sst(2.f, -.5f, q.z)); }
static float hairDepth(const Vec3& q) {
    float s = pp::scalpLine(SK, q); if (s < -.35f) return 0;
    float top = sst(1.f, 7.f, q.y), side = sst(4.2f, 6.2f, std::fabs(q.x))*sst(6.5f, 3.f, q.y), nape = sst(-2.f, -6.f, q.z)*sst(2.f, -4.f, q.y);
    float d = lerpf(.55f, 1.55f, top); d = lerpf(d, .38f, side); d = lerpf(d, .30f, nape);
    d += .35f*std::exp(-sq((q.z-6.5f)/2.2f))*sst(3.5f, 6.f, q.y);
    d *= napeFade(q);
    return d*sst(-.35f, q.z > 3.f ? 2.2f : 1.9f, s);
}
// The skin: the face paint's colour, brows, stubble and scalp, then the
// skin's own micro relief - pores and the furrows between them - which is
// what breaks the highlight up into skin instead of wax.
static void faceAt(const S& s, const Vec3& q, M& m) {
    pp::FaceTex t = pp::paintFace(SK, q, false, 0, 0, .45f);
    float hs = sst(-.28f, .42f, pp::scalpLine(SK, q)), nf = napeFade(q);
    float dots = sst(.45f, .15f, pp::worleyD(q*7.f + Vec3(3,1,2)));
    float mask = t.mask*lerpf(1.f, nf*(.55f + .45f*nf) + (1 - nf)*.35f*dots*sst(-10.5f, -7.f, q.y), hs);
    Vec3 c = mulv(cSkin, t.c);
    // what the face paint leaves even: melanin and blood in patches of a centimetre or two
    float mot = fbm(s.P*55.f + Vec3(2,7,1), 3), spot = noise(s.P*160.f);
    c = mulv(c, Vec3(1 + .045f*mot + .02f*spot, 1 + .025f*mot + .015f*spot, 1 + .015f*mot + .01f*spot));
    // the micro relief, faded out where hair covers it
    float face = 1 - mask;
    Swatch::Px p = tri(SW_SKIN, s.P, s.N, s.fw);
    c = c*lerpf(1.f, p.c.x*lerpf(1.f, p.ao, .45f), face);
    m.c = lerp(c, cHair*.85f, mask*.9f);
    m.h = t.h*.01f*SK.k + p.h*face*.9f*RELIEF;
    m.r = widen(std::min(.80f, t.r + .06f) + .06f*p.k*face, p.var*face, .9f*RELIEF);
    m.ao = t.ao;
}
static BW mixBW(const BW& a, const BW& b, float t) {
    int bone[8]; float w[8]; int n = 0;
    auto put = [&](int bn, float wt) { if (wt <= 0) return; for (int i = 0; i < n; ++i) if (bone[i] == bn) { w[i] += wt; return; } bone[n] = bn; w[n++] = wt; };
    for (int i = 0; i < 4; ++i) { put(a.b[i], a.w[i]*(1 - t)); put(b.b[i], b.w[i]*t); }
    for (int i = 0; i < n; ++i) for (int j = i + 1; j < n; ++j) if (w[j] > w[i]) { std::swap(w[i], w[j]); std::swap(bone[i], bone[j]); }
    BW r; float s = 0; for (int i = 0; i < 4; ++i) { r.b[i] = i < n ? bone[i] : 0; r.w[i] = i < n ? w[i] : 0; s += r.w[i]; }
    if (s > 0) for (float& x : r.w) x /= s; else { r.b[0] = RIG.head; r.w[0] = 1; }
    return r;
}
static Wfn headSkinWeight() {
    const float cell = .004f;
    auto key = [cell](const Vec3& p, int dx, int dy, int dz) {
        int x = (int)std::floor(p.x/cell) + dx, y = (int)std::floor(p.y/cell) + dy, z = (int)std::floor(p.z/cell) + dz;
        return ((uint64_t)(uint32_t)(x + 100000) << 42) ^ ((uint64_t)(uint32_t)(y + 100000) << 21) ^ (uint64_t)(uint32_t)(z + 100000); };
    auto grid = std::make_shared<std::unordered_map<uint64_t, std::vector<uint32_t>>>();
    for (uint32_t i = 0; i < (uint32_t)HEAD.v.size(); ++i) (*grid)[key(HEAD.v[i].p, 0, 0, 0)].push_back(i);
    Wfn torso = wTorso();
    return [=](const Vec3& p) {
        float best = 1e9f, v = 1;
        for (int dz = -1; dz <= 1; ++dz) for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
            auto it = grid->find(key(p, dx, dy, dz)); if (it == grid->end()) continue;
            for (uint32_t i : it->second) { float d = lengthSq(HEAD.v[i].p - p); if (d < best) { best = d; v = HEAD.v[i].v / pp::kFaceTop; } }
        }
        BW n; n.b[0] = RIG.neck; n.b[1] = RIG.head; float t = sst(.065f, .15f, v); n.w[0] = 1 - t; n.w[1] = t; n.w[2] = n.w[3] = 0;
        return mixBW(torso(p), n, sst(0, .06f, v));
    };
}
static Wfn wShirt() {
    Wfn t = wTorso(), a0 = wArm(0), a1 = wArm(1);
    return [=](const Vec3& p) { float k = sst(.150f, .180f, std::fabs(p.x))*sst(1.36f, 1.42f, p.y); return mixBW(t(p), (p.x > 0 ? a1 : a0)(p), k); };
}

// ----------------------------------------------------------------- beanie ---
// The hat lies on the skull: a table of the skull's radius from a centre
// inside the head, by angle round (phi, 0 = the face) and elevation (theta),
// pushed out by the hair under it and the cloth's own thickness.
static const Vec3 kHatC(0, 1.f, -.5f);
static const int kHP = 128, kHT = 72; static const float kTh0 = -1.1f, kTh1 = 1.5707f;
static std::vector<float> hatR, hatHair;
static Vec3 hatDir(float ph, float th) { return Vec3(std::cos(th)*std::sin(ph), std::sin(th), std::cos(th)*std::cos(ph)); }
// the rim, in skull centimetres: across the forehead 2 cm over the brows, over the ears' tops, low on the nape
static float rimY(float ph) { return 1.65f + 3.5f*std::cos(ph) - .95f*std::cos(2*ph); }
static float hatTab(const std::vector<float>& t, float ph, float th) {
    float x = fr(ph/(2*kPi))*kHP, y = clampf((th - kTh0)/(kTh1 - kTh0), 0, 1)*(kHT - 1); int i = (int)std::floor(x), j = std::min((int)std::floor(y), kHT - 2); float fx = x - i, fy = y - j;
    auto g = [&](int a, int b) { return t[(size_t)b*kHP + ((a % kHP) + kHP) % kHP]; };
    return lerpf(lerpf(g(i, j), g(i + 1, j), fx), lerpf(g(i, j + 1), g(i + 1, j + 1), fx), fy);
}
static void hatTable() {
    hatR.assign((size_t)kHP*kHT, 0); hatHair.assign((size_t)kHP*kHT, 0);
    for (int j = 0; j < kHT; ++j) for (int i = 0; i < kHP; ++i) {
        float ph = 2*kPi*i/kHP, th = lerpf(kTh0, kTh1, j/(kHT - 1.f)); Vec3 d = hatDir(ph, th);
        float lo = 0, hi = 20; for (int it = 0; it < 28; ++it) { float m = (lo + hi)*.5f; if (SK.sdf(kHatC + d*m) < 0) lo = m; else hi = m; }
        hatR[(size_t)j*kHP + i] = lo; hatHair[(size_t)j*kHP + i] = hairDepth(kHatC + d*lo);
    }
    for (int pass = 0; pass < 3; ++pass) for (std::vector<float>* t : { &hatR, &hatHair }) {   // knit does not follow the skull's small dents
        std::vector<float> a = *t;
        for (int j = 0; j < kHT; ++j) for (int i = 0; i < kHP; ++i) { float s = 0, w = 0;
            for (int dj = -1; dj <= 1; ++dj) for (int di = -2; di <= 2; ++di) { int J = std::min(std::max(j + dj, 0), kHT - 1); float ww = 1.f/(1 + std::abs(di) + std::abs(dj)); s += a[(size_t)J*kHP + ((i + di) % kHP + kHP) % kHP]*ww; w += ww; }
            (*t)[(size_t)j*kHP + i] = s/w; }
    }
}
// elevation where the hat's surface reaches the rim
static float rimTh(float ph) {
    float lo = kTh0, hi = kTh1, target = rimY(ph);
    for (int it = 0; it < 30; ++it) { float m = (lo + hi)*.5f; float y = kHatC.y + hatDir(ph, m).y*hatTab(hatR, ph, m); if (y < target) lo = m; else hi = m; }
    return lo;
}
// a point of the hat `extra` centimetres over the cloth's inner face, in model space
static Vec3 hatPoint(float ph, float th, float extra) {
    th = std::min(th, kTh1 - 1e-4f); float r = hatTab(hatR, ph, th), hd = hatTab(hatHair, ph, th);
    float crown = sst(.6f, 1.5f, th)*(.35f + .45f*sst(.2f, -.8f, std::cos(ph)));          // a little slouch at the back of the crown
    return SK.world(kHatC + hatDir(ph, th)*(r + hd + .28f/SK.k + crown + extra));
}
static void beanie() {
    With k; G.group = gH; G.atlas = 1; G.w = rigid(RIG.head); G.dens = .85f; G.shade = kShadeCloth; G.gstep = .006f;
    const float cuffH = .40f, rr = .30f/SK.k;               // cuff 4.5 cm up the hat (radians of elevation), fold radius 3 mm
    Paint pt = [](const S& s, M& m) {
        Swatch::Px p = wrapRound(SW_HAT, s); float big = fbm(s.P*9.f, 3);
        m.c = p.c*(1 + .05f*big)*lerpf(1.f, p.ao, .55f); m.h = p.h*.9f*RELIEF; m.r = widen(p.r, p.var, .9f*RELIEF); m.ao = lerpf(1.f, p.ao, .3f);
        dustOn(s, m, .05f);
    };
    G.paint = pt;
    // the crown: from the rim to the top, the ribs closing in like the decreases of a real one
    Surf dome = [=](float u, float v) { float ph = 2*kPi*u, t0 = rimTh(ph); return hatPoint(ph, lerpf(t0, kTh1, v), 0); };
    addGrid(lodDiv(112, 40), lodDiv(40, 14), .60f, .14f, true, dome, nullptr, 1);
    faceAwayFrom(SK.world(kHatC));
    // the cuff turned up over it: round the fold at the rim, up the outside, tucked in at its top
    Surf cuff = [=](float u, float v) {
        float ph = 2*kPi*u, t0 = rimTh(ph);
        if (v < .22f) { float a = kPi*(v/.22f); Vec3 in = hatPoint(ph, t0, rr*(1 - std::cos(a))), up = hatPoint(ph, t0 + .05f, rr*(1 - std::cos(a)));
                        Vec3 dn = normalizeSafe(in - up, Vec3(0,-1,0)); return in + dn*(std::sin(a)*rr*.01f*SK.k); }
        float w = (v - .22f)/.78f, tuck = sst(.90f, 1.f, w);
        return hatPoint(ph, t0 + w*cuffH, 2*rr*(1 - tuck) + .02f);
    };
    addGrid(lodDiv(112, 40), lodDiv(18, 8), .62f, .06f, true, cuff, nullptr, 1);
    faceAwayFrom(SK.world(kHatC));
}

static void head() {
    With k; G.group = gH; G.atlas = 1; G.w = headSkinWeight(); G.dens = 2.6f;
    std::vector<uint32_t> skin, mouth, teeth, eyes;
    for (size_t t = 0; t+2 < HEAD.opaque; t += 3) {
        uint8_t c = HEAD.v[HEAD.ix[t]].cls; std::vector<uint32_t>& to = c == pp::pcMouth ? mouth : c == pp::pcTeeth ? teeth : c == pp::pcEye ? eyes : skin;
        for (int e = 0; e < 3; ++e) to.push_back(HEAD.ix[t+e]);
    }
    auto underHat = [](const Vec3& q) { if (!HAT) return false; float ph = std::atan2(q.x - kHatC.x, q.z - kHatC.z); return q.y > rimY(ph) + 1.0f; };
    TriMesh m;
    {   std::vector<uint32_t> face, scalp;
        for (size_t t = 0; t+2 < skin.size(); t += 3) {
            Vec3 c = (SK.local(HEAD.v[skin[t]].p) + SK.local(HEAD.v[skin[t+1]].p) + SK.local(HEAD.v[skin[t+2]].p))*(1.f/3);
            std::vector<uint32_t>& to = (pp::scalpLine(SK, c) > 1.2f && hairDepth(c) > .25f) || underHat(c) ? scalp : face; for (int e = 0; e < 3; ++e) to.push_back(skin[t+e]);
        }
        With q; G.shade = kShadeSkin; G.paint = [](const S& s, M& m) { faceAt(s, SK.local(s.P), m); };
        meshOf(face, m); addTriMesh(m);
        G.dens = .35f; meshOf(scalp, m); addTriMesh(m);
    }
    { With q; G.shade = kShadeSkin; G.paint = [](const S& s, M& m) { m.c = Vec3(.34f,.12f,.12f)*(1 + .1f*noise(s.P*400.f)); m.r = .42f; }; meshOf(mouth, m); addTriMesh(m); }
    { With q; G.paint = [](const S& s, M& m) { m.c = Vec3(.86f,.82f,.71f)*(1 + .05f*noise(s.P*900.f)); m.r = .28f; }; meshOf(teeth, m); addTriMesh(m); }
    { With q; G.w = rigid(RIG.head); G.dens = 4.f; G.shade = kShadeEye;
      G.paint = [](const S& s, M& m) {
          Vec3 q = SK.local(s.P); float sg = q.x < 0 ? -1.f : 1.f; Vec3 d = normalizeSafe(q - Vec3(SK.eC.x*sg, SK.eC.y, SK.eC.z), Vec3(0,0,1));
          float a = std::acos(clampf(d.z, -1, 1)), ph = std::atan2(d.y, d.x);
          // the iris: radial fibres of the stroma, a collarette, crypts, a dark limbus
          float fib = .55f*noise(Vec3(ph*14.f, a*30.f, sg*3.f)) + .45f*noise(Vec3(ph*31.f, a*55.f, sg*5.f));
          Vec3 iris = Vec3(.33f,.20f,.10f)*(.70f + .55f*fib + .30f*sst(.36f,.22f,a));
          iris = lerp(iris, Vec3(.56f,.40f,.19f), .40f*std::exp(-sq((a-.27f)/.045f)));
          iris = iris*(1 - .35f*sst(.55f,.75f,noise(Vec3(ph*9.f, a*20.f, 7.f)))*sst(.3f,.4f,a));
          Vec3 scl = Vec3(.76f,.72f,.68f); float vein = sst(.62f,.80f,noise(Vec3(ph*7.f, a*14.f, 9.f)))*sst(.85f, 1.35f, a);
          scl = lerp(scl, Vec3(.72f,.48f,.46f), .40f*vein); scl = scl*(1 - .20f*sst(.9f, 1.5f, a));
          m.c = a < .57f ? iris : scl; m.c = lerp(m.c, Vec3(.05f,.04f,.035f), sst(.50f,.57f,a)*sst(.63f,.57f,a)*.85f);
          if (a < .21f) m.c = Vec3(.022f,.02f,.018f);
          m.r = .05f; m.h = 0; };
      meshOf(eyes, m); addTriMesh(m); }
    // hair: the scalp pushed out by the cut; under a hat only what shows below its rim
    { std::vector<uint32_t> tri; for (size_t t = 0; t+2 < skin.size(); t += 3) {
          Vec3 c = (SK.local(HEAD.v[skin[t]].p) + SK.local(HEAD.v[skin[t+1]].p) + SK.local(HEAD.v[skin[t+2]].p))*(1.f/3);
          if (pp::scalpLine(SK, c) > -.35f && !underHat(c)) for (int e = 0; e < 3; ++e) tri.push_back(skin[t+e]); }
      if (!tri.empty()) {
      meshOf(tri, m); for (FV& f : m.v) { Vec3 q = SK.local(f.p); f.p = f.p + f.n*(.0004f + hairDepth(q)*.01f*SK.k); }
      With q; G.w = rigid(RIG.head); G.dens = 1.6f;
      G.paint = [](const S& s, M& m) {
          Vec3 q = SK.local(s.P); float top = sst(3.f, 7.f, q.y);
          Vec3 flow = normalize(lerp(Vec3(0, -1.f, -.35f), Vec3(.0f, -.15f, -1.f), top));
          Vec3 n = normalizeSafe(s.N, Vec3(0,1,0)); flow = normalizeSafe(flow - n*dot(flow, n), Vec3(0,0,-1)); Vec3 side = cross(n, flow);
          float al = dot(q, flow), ac = dot(q, side);
          float st = .45f*noise(Vec3(ac*26.f, al*4.f, 1)) + .30f*noise(Vec3(ac*60.f, al*8.f, 7)) + .25f*noise(Vec3(ac*150.f, al*16.f, 3));
          float clump = noise(Vec3(ac*5.f, al*2.f, 11));
          float dep = hairDepth(q), root = sst(.15f, .7f, dep), k = sst(.04f, .30f, dep);
          Vec3 hc = cHair*(.70f + .60f*st)*(.85f + .3f*clump)*(.78f + .22f*root);
          M sk; faceAt(s, q, sk);
          m.c = lerp(sk.c, hc, k); m.r = lerp(sk.r, .62f - .10f*st, k); m.h = k*(.0005f*st + .0005f*clump); m.ao = lerp(1.f, .80f + .20f*st, k); };
      addTriMesh(m); }
    }
    if (HAT) beanie();
}

// ----------------------------------------------------------------- jumper ---
// The knit: the swatch, a slow shading over the garment (one dye lot is never
// one even colour, and wear lightens what rubs), the cavities of the stitch in
// the colour as well as the relief, so they stay under direct sun.
static void knitAt(const S& s, M& m, const Swatch& sw, float amt) {
    Swatch::Px p = wrapRound(sw, s);
    float big = fbm(s.P*5.f + Vec3(1,9,3), 3), mid = noise(s.P*38.f);
    m.c = p.c*(1 + .07f*big + .025f*mid)*lerpf(1.f, p.ao, .6f);
    m.h = p.h*amt*RELIEF; m.r = widen(p.r, p.var, amt*RELIEF); m.ao = lerpf(1.f, p.ao, .3f);
    if (!RESIDENT) return;
    const float y = s.P.y;
    const float grain = (.21f*m.c.x+.72f*m.c.y+.07f*m.c.z);
    const Vec3 ivory(.90f,.83f,.68f), navy(.15f,.24f,.33f), gold(.86f,.54f,.23f);
    if (FEMALE) {
        // Jacquard in stitch coordinates. Offset the yoke over the shoulder,
        // then mirror half diamonds around a row of four-point stars.
        float row = std::round((y - 1.372f + .30f*std::fabs(s.P.x))/.005f);
        float col = std::round(s.u*(s.W > .5f ? 192.f : 80.f));
        float dx = std::fabs(fr(col/16.f+.5f)-.5f)*16, dy = std::fabs(row);
        bool pattern = dy == 11 || (dy == 9 && fr(col*.5f) == 0) ||
                       (dy < 8 && (std::fabs(dx + dy - 7) < .51f ||
                        (dx < 3.5f && dy <= 3 && (dx < .5f || dy == 0 || dx + dy < 2.5f))));
        if (pattern) m.c = ivory*clampf(grain*3.3f,.55f,1.14f);
        else if (dy == 13 || dy == 14) m.c = gold*clampf(grain*3.3f,.55f,1.14f);
    } else {
        // Varsity jacket. Cream sleeves, tipped cuffs and a full-length zip.
        float dr = std::fabs(y - .968f);
        bool sleeve = s.W < .5f;
        Vec3 hue = sleeve && y > .992f ? ivory : navy;
        if (dr < .004f || std::fabs(dr - .011f) < .0018f) hue = ivory;
        if (sleeve && (std::fabs(y-1.28f)<.013f || std::fabs(y-1.245f)<.006f)) hue = navy;
        if (sleeve && std::fabs(y-1.26f)<.004f) hue = gold;
        m.c = hue * clampf(grain*5.1f, .6f, 1.28f);
        if (!sleeve && s.P.z>.035f && std::fabs(s.P.x) < .020f) {
            float d = std::fabs(s.P.x);
            if (d < .009f) m.c = m.c*.48f;
            if (d < .0035f && fr(y/.004f + (s.P.x < 0 ? .5f : 0)) < .69f) {
                m.c = Vec3(.79f,.65f,.39f); m.h += .0015f; m.r = .38f; m.m = .95f;
            }
            stitch(d-.012f, y, m, Vec3(.33f,.44f,.55f));
        }
    }
}
// Pills: little balls of fibre where the arm rubs the body.
static void pills(const S& s, M& m, float w) {
    if (w <= .01f) return;
    float id; float d = pp::worleyD(s.P*420.f, &id); float b = (id > .55f ? 1.f : 0.f)*sst(.32f, .14f, d)*w*WEAR;
    m.c = lerp(m.c, YJumper.col[1]*1.04f, b*.7f); m.h += .0007f*b; m.r = std::min(1.f, m.r + .05f*b);
}
// The garment's own form. A tube for the body and a tube for each sleeve make a
// doll: the arm hangs beside the chest and ends in a ball. Here both are pressed
// onto one surface - chest, trapezius and deltoid run into each other - and meet
// along the armhole, where a set-in sleeve has its seam.
struct Rings {                                                    // a loft as a distance, by height
    struct R { float cx, cz, rx, rz, e; }; std::vector<R> r; float y0 = 0, y1 = 1;
    void init(const Loft& L) {
        r.clear(); y0 = 9; y1 = -9; const int N = 200;
        for (const LN& q : L.n) { y0 = std::min(y0, q.c.y); y1 = std::max(y1, q.c.y); }
        for (int i = 0; i <= N; ++i) { LN k = L.node(L.tOfY(lerpf(y0, y1, i/(float)N))); r.push_back({k.c.x, k.c.z, k.rx, k.rz, 2/std::max(.5f, k.pw)}); }
    }
    float sd(const Vec3& p) const {
        float t = clampf((p.y - y0)/(y1 - y0), 0, 1)*(r.size() - 1); size_t i = std::min((size_t)t, r.size() - 2); float k = t - i;
        const R &a = r[i], &b = r[i+1]; float rx = lerpf(a.rx, b.rx, k), rz = lerpf(a.rz, b.rz, k), e = lerpf(a.e, b.e, k);
        float d = std::pow(std::pow(std::fabs(p.x - lerpf(a.cx, b.cx, k))/rx, e) + std::pow(std::fabs(p.z - lerpf(a.cz, b.cz, k))/rz, e), 1/e);
        return (d - 1)*std::min(rx, rz) + std::max(0.f, std::max(p.y - y1, y0 - p.y));
    }
};
static Rings RShirt, RHips, RJean[2];
static float sdTaper(const Vec3& p, const Vec3& a, const Vec3& b, float ra, float rb) {
    Vec3 ax = b - a; float u = saturate(dot(p - a, ax)/dot(ax, ax)); return length(p - a - ax*u) - lerpf(ra, rb, u);
}
static float formBody(Vec3 p) {
    p.x = std::fabs(p.x); float k = FEMALE ? .90f : 1.f;
    return smin(RShirt.sd(p), sdTaper(p, {0,1.500f,-.012f}, {.166f*(FEMALE ? .94f : 1.f),1.440f,-.006f}, .040f*k, .040f*k), .035f);
}
static float formArm(Vec3 p) {
    p.x = std::fabs(p.x); p.z *= .92f; float k = FEMALE ? .86f : 1.f, in = FEMALE ? .012f : 0.f;
    return sdTaper(p, {.170f - in,1.400f,-.001f}, {.177f - in*.6f,1.25f,0}, .062f*k, .057f*k);
}
static float form(const Vec3& p) { return smin(formBody(p), formArm(p), .060f*sst(1.29f, 1.42f, p.y)); }
static Vec3 pressOut(Vec3 p, const std::function<float(const Vec3&)>& f, float level, float w, bool flat) {
    if (w <= 0) return p;
    Vec3 q = p; const float h = .0008f;
    for (int i = 0; i < 6; ++i) {
        float d = level - f(q); if (d <= 0) break;
        Vec3 g(f(q + Vec3(h,0,0)) - f(q - Vec3(h,0,0)), flat ? 0 : f(q + Vec3(0,h,0)) - f(q - Vec3(0,h,0)), f(q + Vec3(0,0,h)) - f(q - Vec3(0,0,h)));
        g = g*(.5f/h); q = q + g*(std::min(d, .02f)/std::max(.25f, dot(g, g)));
    }
    return lerp(p, q, w);
}
static Vec3 fitBody(const Vec3& p) {
    if (p.y > 1.24f) {
        float under = formBody(p) - formArm(p);                      // > 0: the sleeve lies over this spot
        return pressOut(p, form, .0105f - .005f*sst(-.004f, .012f, under), sst(.034f, .010f, under)*sst(1.24f, 1.30f, p.y), false);
    }
    if (p.y < 1.07f)                                                 // the hem goes over the hips, not through them
        return pressOut(p, [](const Vec3& q) { return smin(RHips.sd(q), smin(RJean[0].sd(q), RJean[1].sd(q), .03f), .02f); }, .0085f, sst(1.07f, 1.02f, p.y), true);
    return p;
}
static Vec3 fitSleeve(const Vec3& p) {
    if (p.y < 1.24f) return p;
    float under = formArm(p) - formBody(p);
    return pressOut(p, form, .0105f - .005f*sst(-.004f, .012f, under), sst(.034f, .010f, under)*sst(1.24f, 1.30f, p.y), false);
}
// The trousers likewise: hips and legs are one surface with a seam in the groin,
// not a pair of briefs with a tube on either side.
static float legsOf(const Vec3& p) { return smin(RJean[0].sd(p), RJean[1].sd(p), .012f); }
static float seat(const Vec3& p) { return smin(RHips.sd(p), legsOf(p), .040f); }
static Vec3 fitSeat(const Vec3& p) {
    float under = RHips.sd(p) - legsOf(p);
    return pressOut(p, seat, .0035f - .004f*sst(-.003f, .010f, under), sst(.030f, .010f, under), true);
}
static Vec3 fitLeg(const Vec3& p) {
    if (p.y < .76f) return p;
    float under = legsOf(p) - RHips.sd(p);
    return pressOut(p, seat, .0035f - .004f*sst(-.003f, .010f, under), sst(.030f, .010f, under)*sst(.76f, .82f, p.y), true);
}
// Press the tube just added. The normals come from the pressed mesh: pushing has
// edges, and a normal taken across one shows as a crack in the cloth.
// Where two tubes meet in a crease (armpit, groin) the pressed grid can fold over
// itself. Even out the vertices round every triangle that opposes its neighbours,
// and only those, until none does.
static void untangle(Piece& P, size_t w) {
    const size_t rows = P.v.size()/w, cols = w - 1;
    auto at = [&](size_t j, size_t i) { return j*w + i%cols; };
    std::vector<Vec3> n, o; std::vector<char> hot, wide;
    for (int pass = 0; pass < 160; ++pass) {
        n.assign(P.v.size(), Vec3(0,0,0)); hot.assign(P.v.size(), 0); o.resize(P.v.size());
        for (size_t i = 0; i < o.size(); ++i) o[i] = P.v[i].p;
        auto each = [&](auto&& f) { for (size_t j = 0; j + 1 < rows; ++j) for (size_t i = 0; i < cols; ++i) {
            const size_t a = at(j,i), b = at(j,i+1), c = at(j+1,i), d = at(j+1,i+1); f(a,b,d); f(a,d,c); } };
        each([&](size_t a, size_t b, size_t c) { Vec3 g = cross(o[b]-o[a], o[c]-o[a]); n[a] = n[a]+g; n[b] = n[b]+g; n[c] = n[c]+g; });
        for (Vec3& q : n) q = normalizeSafe(q, Vec3(0,0,0));
        int bad = 0;
        each([&](size_t a, size_t b, size_t c) {
            Vec3 g = cross(o[b]-o[a], o[c]-o[a]);
            if (dot(g, n[a]+n[b]+n[c]) < .9f*length(g)) { hot[a] = hot[b] = hot[c] = 1; ++bad; } });
        if (!bad) break;
        wide = hot;
        for (size_t j = 0; j < rows; ++j) for (size_t i = 0; i < cols; ++i) if (hot[at(j,i)]) {
            wide[at(j,i+1)] = wide[at(j,i+cols-1)] = 1; if (j) wide[at(j-1,i)] = 1; if (j+1 < rows) wide[at(j+1,i)] = 1; }
        for (size_t j = 0; j < rows; ++j) for (size_t i = 0; i < cols; ++i) if (wide[at(j,i)]) {
            Vec3 m = o[at(j,i+1)] + o[at(j,i+cols-1)]; float k = 2;
            if (j && j+1 < rows) { m = m + o[at(j-1,i)] + o[at(j+1,i)]; k = 4; }
            P.v[at(j,i)].p = lerp(o[at(j,i)], m*(1/k), .5f); }
        for (size_t j = 0; j < rows; ++j) P.v[j*w+cols].p = P.v[j*w].p;
    }
}
static void fitLast(Vec3 (*fit)(const Vec3&), float relaxAbove = 9, float side = 0) {
    Piece& P = PCS.back(); size_t w = 1; while (w < P.v.size() && P.v[w].v == P.v[0].v) ++w;
    for (Vtx& q : P.v) q.p = fit(q.p);
    // The rings of the cap are pushed out by different amounts and bunch up: even them out on the form.
    const size_t rows = P.v.size()/w;
    if (side != 0) {                                                 // the cap is cast from the middle of the shoulder, so it cannot fold
        const Vec3 c(side*(FEMALE ? .160f : .172f), 1.392f, 0); size_t j0 = 1; while (j0 + 1 < rows && P.v[j0*w + w/4].p.y > c.y) ++j0;
        for (size_t j = 0; j < j0; ++j) for (size_t i = 0; i < w; ++i) {
            float ph = 2*kPi*i/(w - 1), th = .5f*kPi*(j0 - j)/j0; Vec3 d = normalize(Vec3(std::sin(ph), 0, -std::cos(ph))*std::cos(th) + Vec3(-side*.25f, .97f, 0)*std::sin(th));
            float lo = 0, hi = .088f;
            for (int it = 0; it < 14; ++it) { float m = (lo + hi)*.5f; Vec3 q = c + d*m; if (form(q) < .0105f - .005f*sst(-.004f, .012f, formArm(q) - formBody(q))) lo = m; else hi = m; }
            P.v[j*w+i].p = c + d*lo;
        }
    }
    for (int pass = 0; relaxAbove < 5 && pass < 30; ++pass) {
        std::vector<Vec3> o(P.v.size()); for (size_t i = 0; i < o.size(); ++i) o[i] = P.v[i].p;
        for (size_t j = 1; j + 1 < rows; ++j) for (size_t i = 0; i < w; ++i) {
            size_t l = i ? i - 1 : w - 2, r = i + 1 < w ? i + 1 : 1; Vec3 a = (o[j*w+l] + o[j*w+r] + o[(j-1)*w+i] + o[(j+1)*w+i])*.25f;
            P.v[j*w+i].p = lerp(o[j*w+i], a, .5f*sst(relaxAbove, relaxAbove + .05f, o[j*w+i].y));
        }
        if (pass % 10 == 9) for (Vtx& q : P.v) q.p = fit(q.p);
    }
    untangle(P, w);
    for (Vtx& q : P.v) q.w = G.w(q.p);
    // The loft was folded at the cap and its triangles there were turned one by one: wind the grid afresh.
    {   float way = 0; P.ix.clear();
        for (size_t j = 0; j + 1 < rows; ++j) for (size_t i = 0; i + 1 < w; ++i) {
            uint32_t a = (uint32_t)(j*w + i), b = a + 1, c = a + (uint32_t)w, d = c + 1; for (uint32_t k : {a, b, d, a, d, c}) P.ix.push_back(k);
            if (j > rows/2) way += dot(cross(P.v[b].p - P.v[a].p, P.v[d].p - P.v[a].p), P.v[a].n) > 0 ? 1.f : -1.f;
        }
        if (way < 0) for (size_t i = 0; i + 2 < P.ix.size(); i += 3) std::swap(P.ix[i+1], P.ix[i+2]); }
    std::vector<Vec3> n(P.v.size(), Vec3(0,0,0));
    for (size_t i = 0; i + 2 < P.ix.size(); i += 3) {
        const uint32_t a = P.ix[i], b = P.ix[i+1], c = P.ix[i+2]; Vec3 g = cross(P.v[b].p - P.v[a].p, P.v[c].p - P.v[a].p);
        for (uint32_t k : {a, b, c}) n[k] = n[k] + g;
    }
    for (size_t j = 0; j + w <= P.v.size(); j += w) { Vec3 s = n[j] + n[j+w-1]; n[j] = n[j+w-1] = s; }      // the seam of the tube
    for (size_t i = 0; i < P.v.size(); ++i) {
        Vtx& q = P.v[i]; q.n = normalizeSafe(n[i], q.n); q.t = normalizeSafe(q.t - q.n*dot(q.t, q.n), q.t);
    }
}
// One set of weights on both sides of the seam, or it opens when the arm moves.
static Wfn wGarment(int sleeve) {
    Wfn t = wTorso(), a0 = wArm(0), a1 = wArm(1);
    return [=](const Vec3& p) {
        float k = sst(-.048f, .048f, formBody(p) - formArm(p));
        k = sleeve >= 0 ? std::max(k, sst(1.37f, 1.27f, p.y)) : k*sst(1.30f, 1.40f, p.y);
        return mixBW(t(p), ((sleeve >= 0 ? sleeve == 1 : p.x > 0) ? a1 : a0)(p), k); };
}
static Disp torsoFold() {
    const Loft& L = LShirt; return [=](float u, float t) {
        Vec3 P = L.P(u,t); float y = P.y, f = .011f;
        f += .0060f*sst(1.00f,1.04f,y)*sst(1.12f,1.05f,y)*foldWave(P, Vec3(.15f,1,.1f), .055f, 31, 2.0f);     // the knit bunches in soft rolls over the hem rib
        { float hang = sst(1.03f,1.10f,y)*sst(1.34f,1.16f,y); float ph = u*9.f + .55f*fbm(Vec3(std::cos(2*kPi*u)*.95f, std::sin(2*kPi*u)*.95f, y*4.f), 2); f += (RESIDENT ? .0085f : .0045f)*hang*(std::pow(.5f + .5f*std::sin(2*kPi*ph), 1.6f) - .38f); }   // hangs in long soft vertical folds
        f += .0018f*sst(1.24f,1.30f,y)*sst(1.42f,1.36f,y)*foldWave(P, Vec3(.7f,1,.3f), .07f, 41, 2.2f);       // a little drag from the armpits
        if (RESIDENT) {                                                                                       // cloth pulled from the armpits to the zip, slack at the small of the back
            float px = std::fabs(P.x), arm = sst(.03f,.12f,px)*sst(1.14f,1.24f,y)*sst(1.43f,1.35f,y);
            f += .0060f*arm*foldWave(Vec3(px, P.y, P.z), Vec3(-.75f,1,.2f), .060f, 47, 1.6f);
            f += .0055f*sst(-.02f,-.07f,P.z)*sst(1.04f,1.09f,y)*sst(1.24f,1.15f,y)*foldWave(P, Vec3(.1f,1,0), .048f, 53, 2.4f);
        }
        f -= .0060f*sst(1.000f,.975f,y);                                                                      // the hem rib hugs the hips
        return f;
    };
}
static Disp sleeveFold(int i) {
    const Loft& L = LSleeve[i]; float sd = 51.f + 7*i, s = i ? 1.f : -1.f;
    return [=](float u, float t) {
        Vec3 P = L.P(u,t); float y = P.y, f = lerpf(-.004f, .0075f, sst(.02f, .24f, t)); float front = .5f-.5f*std::cos(2*kPi*u);
        float patchy = .45f + .55f*sst(-.25f, .35f, fbm(Vec3(std::cos(2*kPi*u)*1.3f, std::sin(2*kPi*u)*1.3f, y*9.f + sd), 3));       // folds that break off round the arm
        f += .0080f*std::exp(-sq((y-1.17f)/.045f))*foldWave(P, Vec3(.1f,1,.3f), .036f, sd, 3.0f)*(.15f+.95f*front)*patchy;   // crook of the elbow
        f += .0075f*sst(.99f,1.02f,y)*sst(1.075f,1.03f,y)*foldWave(P, Vec3(s*.3f,1,.2f), .032f, sd+3, 3.2f)*patchy;          // pushed up over the cuff
        f += .0040f*sst(1.24f,1.30f,y)*sst(1.46f,1.38f,y)*foldWave(P, Vec3(s*.6f,.8f,.5f), .06f, sd+8, 2.4f);
        f -= .0080f*sst(.995f,.970f,y);                                                                               // the cuff rib grips the wrist
        return f;
    };
}
static void jumper() {
    { With k; G.group = gT; G.w = RESIDENT ? wGarment(-1) : wShirt(); G.shade = kShadeCloth; const Loft& L = LShirt;
      if (RESIDENT) { RShirt.init(LShirt); RHips.init(LTorso); RJean[0].init(LJean[0]); RJean[1].init(LJean[1]); }
      G.paint = [](const S& q, M& m) {
          float y = q.P.y; bool rib = y < 1.003f;
          knitAt(q, m, rib ? SW_RIB : SW_KNIT, rib ? .95f : .85f);
          m.h -= .0007f*std::exp(-sq((y - 1.003f)/.0022f)); m.c = m.c*(1 - .10f*std::exp(-sq((y - 1.003f)/.0022f)));   // the row where the rib was joined
          for (float us : {0.f, .5f, 1.f}) { float d = (q.u-us)*q.W, w = std::exp(-sq(d/.0018f)); m.h -= .0010f*w; m.c = m.c*(1 - .16f*w); }   // side seams (this loft starts round at the side)
          float side = sst(.11f, .15f, std::fabs(q.P.x))*sst(1.02f, 1.12f, y)*sst(1.36f, 1.26f, y); pills(q, m, side);
          dustOn(q, m, .06f);
      };
      addLoft(L, L.tOfY(RESIDENT ? .925f : .945f), L.tOfY(1.52f), .006f, torsoFold());
      if (RESIDENT) fitLast(fitBody);
      // crew neck: a ribbed band from the jumper's edge to the neck, its top rolled
      float t0 = L.tOfY(1.52f); Vec3 nc(0, 1.53f, -.02f*(RESIDENT ? portrait::scale(FEMALE) : SK.k));
      // The band grows out of the edge of the jumper where the fitting left it, or there is a slit over the shoulder.
      std::vector<Vec3> edge;
      if (RESIDENT) { const Piece& P = PCS.back(); size_t w = 1; while (w < P.v.size() && P.v[w].v == P.v[0].v) ++w;
          size_t top = P.v[0].p.y > P.v[P.v.size() - w].p.y ? 0 : P.v.size() - w; for (size_t i = 0; i < w; ++i) edge.push_back(P.v[top + i].p); }
      Surf col = [=](float u, float v) {
          Vec3 a = L.P(u, t0) + L.N(u, t0)*.005f;
          if (RESIDENT) { float x = (u - std::floor(u))*(edge.size() - 1); size_t i = std::min((size_t)x, edge.size() - 2); a = lerp(edge[i], edge[i+1], x - i); a = a + normalizeSafe(Vec3(a.x - nc.x, 0, a.z - nc.z), Vec3(0,0,1))*.004f - Vec3(0,.006f,0); } Vec3 dir = normalizeSafe(Vec3(a.x - nc.x, 0, a.z - nc.z), Vec3(0,0,1));
          if (RESIDENT) {
              float r = FEMALE ? .050f : .0635f;
              Vec3 outer = nc + dir*(r+.012f) + Vec3(0,.020f,0);
              Vec3 top = nc + dir*(r-.008f) + Vec3(0,.019f,0);
              Vec3 p = lerp(lerp(a,outer,v),lerp(outer,top,v),v);
              return p + Vec3(0,.008f,0)*std::sin(kPi*v) + dir*(.006f*std::sin(kPi*v));
          }
          float lo = 0, hi = .12f; for (int it = 0; it < 24; ++it) { float mm = (lo+hi)*.5f; Vec3 p = nc + dir*mm; if (SK.sdf(SK.local(p)) < 0) lo = mm; else hi = mm; }
          float la = std::sqrt(sq(a.x - nc.x) + sq(a.z - nc.z));
          Vec3 b = nc + dir*std::min(lo + .0045f, la - .009f) + Vec3(0, .010f, 0);
          Vec3 p = lerp(a, b, v); p.y += .005f*std::sin(v*kPi); return p + normalizeSafe(Vec3(dir.x, .25f, dir.z), dir)*(.0065f*std::sin(v*kPi)); };
      G.paint = [](const S& q, M& m) { knitAt(q, m, SW_RIB, .95f); };
      if (!RESIDENT) { Wfn sw = wShirt(), nw = headSkinWeight();
        G.w = [=](const Vec3& p) { float d = SK.sdf(SK.local(p)); return mixBW(sw(p), nw(p), sst(1.1f, .35f, d)); }; }
      addGrid(lodDiv(120, 50), lodDiv(10, 5), .50f, .05f, true, col, nullptr, 1); faceAwayFrom(nc - Vec3(0, .05f, 0)); }
    for (int i = 0; i < 2; ++i) {
        With k; G.group = i ? gAR : gAL; G.w = RESIDENT ? wGarment(i) : wArm(i); G.shade = kShadeCloth;
        float innerU = i ? .75f : .25f;                                                                       // the side that rubs the body
        G.paint = [innerU](const S& q, M& m) {
            float y = q.P.y; bool rib = y < .992f;
            knitAt(q, m, rib ? SW_RIB : SW_KNIT, rib ? .95f : .85f);
            m.h -= .0007f*std::exp(-sq((y - .992f)/.0022f)); m.c = m.c*(1 - .10f*std::exp(-sq((y - .992f)/.0022f)));
            float d = q.u*q.W; if (d > q.W*.5f) d -= q.W; float w = std::exp(-sq((d - .010f)/.0018f)); m.h -= .0010f*w; m.c = m.c*(1 - .16f*w);   // the sleeve seam underneath
            float du = std::fabs(q.u - innerU); du = std::min(du, 1 - du);
            pills(q, m, .7f*std::exp(-sq(du/.10f))*sst(1.05f, 1.15f, y)*sst(1.42f, 1.32f, y));
            float elbow = std::exp(-sq((y - 1.16f)/.05f))*sst(.2f, .7f, std::cos(2*kPi*q.u)*.5f + .5f);    // the elbow: stretched, a shade lighter
            m.c = m.c*(1 + .06f*elbow*WEAR);
            dustOn(q, m, .06f);
        };
        addLoft(LSleeve[i], 0, LSleeve[i].tOfY(.945f), .0060f, sleeveFold(i));
        if (RESIDENT) fitLast(fitSleeve, 1.33f, i ? 1.f : -1.f);
    }
}

// ------------------------------------------------------------------ jeans ---
// Woven: the twill swatch says where warp and where weft show; the paint
// dyes the warp indigo - lighter where the wash and the wearer wore it - and
// leaves the weft ecru. World-space streaks run along the leg on top, so the
// slubs do not repeat with the swatch.
static Paint denim(bool torso, int leg) {
    return [=](const S& q, M& m) {
        Vec3 P = q.P, N = q.N; float y = P.y;
        float lat = N.z*P.x - N.x*P.z;
        float streak = noise(Vec3(lat*160.f, y*7.f, 3)) + .5f*noise(Vec3(lat*520.f, y*24.f, 5));
        float front = N.z > 0 ? sst(.1f, .7f, N.z) : 0.f, back = N.z < 0 ? sst(.1f, .7f, -N.z) : 0.f;
        float fade = .10f + .10f*streak;
        if (!torso) {
            fade += .40f*front*std::exp(-sq((y-.72f)/.12f)) + .26f*front*std::exp(-sq((y-.505f)/.05f)) + .12f*back*std::exp(-sq((y-.62f)/.15f));
            float wh = front*sst(.86f, .80f, y)*sst(.74f, .79f, y)*std::pow(.5f+.5f*std::sin(y*230.f + 2.5f*noise(P*30.f) + lat*40.f), 9.f); fade += .40f*wh;
            float hc = back*std::exp(-sq((y-.465f)/.03f))*std::pow(.5f+.5f*std::sin(y*300.f + 6.f*std::fabs(fr(lat*14.f)-.5f)), 8.f); fade += .36f*hc;
            fade += .25f*sst(.22f, .15f, y);
        } else fade += .28f*back*sst(.84f, .92f, y) + .22f*front*sst(.85f, .93f, y);
        fade = saturate(fade*WEAR + .06f);
        Swatch::Px tw = wrapRound(SW_DENIM, q);
        Vec3 warp = lerp(cDenim*(1 + .12f*streak), Vec3(.47f,.57f,.71f), fade*.85f);
        Vec3 weft = lerp(Vec3(.80f,.78f,.72f), Vec3(.66f,.71f,.79f), .35f);
        m.c = lerp(weft, warp, saturate(tw.k*1.08f))*tw.c*lerpf(1.f, tw.ao, .55f);
        m.r = widen(tw.r, tw.var, .8f*RELIEF); m.h = tw.h*.8f*RELIEF + .00025f*fbm(P*45.f, 3);
        if (!torso) {
            float out = leg ? .25f : .75f, in = leg ? .75f : .25f; float da = (q.u-out)*q.W, dn = (q.u-in)*q.W;
            float sw = std::exp(-sq(da/.007f)); m.c = lerp(m.c, Vec3(.40f,.50f,.66f), .25f*sw*WEAR);       // the seam allowance wears through first
            seam(da, m); stitch(da+.004f, q.b, m, cThread); seam(dn, m, .0009f); stitch(dn-.004f, q.b, m, cThread); stitch(dn-.008f, q.b, m, cThread);
            if (y < .175f) { float e = y - .135f; stitch(e-.010f, q.a, m, cThread); m.h += .0008f*sst(.0f, .012f, e)*sst(.03f, .015f, e); }
        } else {
            float fx = std::fabs(P.x); if (front > .3f && y > .865f) { float j = fx - .032f; if (y < .89f) j = std::sqrt(sq(fx) + sq(y-.89f)) - .032f; stitch(j, y, m, cThread); seam(P.x, m, .0010f); }
            if (back > .3f) { float yk = .955f - .25f*fx; seam(y-yk, m); stitch(y-yk-.004f, P.x, m, cThread); stitch(y-yk-.008f, P.x, m, cThread); seam(P.x, m, .0009f); stitch(P.x-.004f, y, m, cThread); }
        }
        dustOn(q, m, .25f);
    };
}
static Disp jeanFold(int i) {
    const Loft& L = LJean[i]; float sd = 3.1f + i*7.7f, s = i ? 1.f : -1.f;
    return [=](float u, float t) {
        Vec3 P = L.P(u,t); float y = P.y, f = .0025f; float back = .5f+.5f*std::cos(2*kPi*u);
        f += .0060f*std::exp(-sq((y-.475f)/.05f))*foldWave(P, Vec3(.1f,1,.25f), .036f, sd, 2.4f)*(.45f+.75f*back);    // behind the knee
        f += .0050f*sst(.86f,.80f,y)*sst(.74f,.79f,y)*foldWave(P, Vec3(s*.4f,1,.1f), .035f, sd+4);                      // the lap
        f += .0070f*sst(.26f,.19f,y)*foldWave(P, Vec3(.25f*s,1,.35f), .042f, sd+9, 3.4f)*(.4f + .6f*sst(-.3f, .3f, fbm(Vec3(std::cos(2*kPi*u), std::sin(2*kPi*u), y*8.f + sd), 3)));   // stacking on the boot, in broken rings
        f += .0040f*sst(.36f,.24f,y)*foldWave(P, Vec3(-.7f*s,1,-.5f), .050f, sd+29, 2.6f);
        return f*sst(0,.04f,t);
    };
}
static void jeans() {
    { With k; G.group = gT; G.w = wTorso(); G.shade = kShadeCloth; const Loft& L = LTorso;
      G.paint = denim(true, 0); addLoft(L, 0, L.tOfY(1.00f), .009f, [](float, float) { return .003f; }); if (RESIDENT) fitLast(fitSeat); }
    for (int i = 0; i < 2; ++i) {
        With k; G.group = i ? gLR : gLL; G.w = wLeg(i); G.paint = denim(false, i); G.shade = kShadeCloth;
        addLoft(LJean[i], 0, 1, .0065f, jeanFold(i));
        if (RESIDENT) fitLast(fitLeg);
        Warp w = LJean[i].wrap(i ? .06f : .94f, .885f, .004f);
        Paint pk = [=](const S& q, M& m) { denim(false, i)(q, m); float e = std::min(std::min(q.a, q.W-q.a), std::min(q.b, q.H-q.b)); stitch(e-.004f, q.a+q.b, m, cThread); stitch(e-.008f, q.a+q.b, m, cThread);
            float x = q.a - q.W*.5f, y = q.b - q.H*.62f; stitch(std::fabs(y + .010f*std::cos(x*40.f)), x, m, cThread); };
        placed(w, pk, Vec3(0,0,.002f), Vec3(.068f,.072f,.0025f), .006f, 63-32, .002f);
    }
}

// ---------------------------------------------------------------- leather ---
// Full grain by position, dyed `col`: the grain's grooves hold more dye, oil
// and handling darken it in broad patches, and the relief widens the highlight.
static void leatherAt(const S& s, M& m, Vec3 col, float amt, float scale = 1) {
    Swatch::Px p = tri(SW_LEATHER, s.P, s.N, s.fw, scale);
    float big = fbm(s.P*9.f + Vec3(4,1,7), 3), mot = noise(s.P*60.f);
    m.c = col*(1 + .16f*big + .05f*mot)*p.c*lerpf(1.f, p.ao, .5f)*(1 - .12f*p.k);
    m.h = p.h*amt*RELIEF; m.r = widen(lerpf(.40f, .56f, saturate(.5f + big)) + .08f*p.k, p.var, amt*RELIEF);
}
// Creases across a part that flexes: wavy lines, dark and rough in the fold, pale where stretched.
static void creases(const S& s, M& m, float along, float w, float pitch, float seed) {
    if (w <= .01f) return;
    float ph = along/pitch + .9f*fbm(s.P*45.f + Vec3(seed,0,0), 2), c = std::pow(.5f + .5f*std::cos(2*kPi*ph), 6.f);
    float ridge = std::pow(.5f + .5f*std::cos(2*kPi*(ph + .5f)), 4.f);
    m.h -= .00045f*c*w; m.c = m.c*(1 - .22f*c*w + .08f*ridge*w); m.r = std::min(1.f, m.r + .12f*c*w);
}

// ------------------------------------------------------------------ boots ---
static void boots() {
    for (int i = 0; i < 2; ++i) {
        With k; G.group = gBoot; G.w = wBoot(i); const Loft& L = LShoe[i]; float x = L.n[0].c.x;
        float t0 = L.tOfY(.172f);
        auto toeLine = [x](const Vec3& P) { return P.z - (.128f - .30f*sq(P.x - x)/.05f); };
        auto heelLine = [](const Vec3& P) { return P.z - (-.040f + .30f*(P.y - .04f)); };
        Paint up = [=](const S& s, M& m) {
            Vec3 P = s.P; float y = P.y, z = P.z, front = std::fabs(s.u - .5f);
            leatherAt(s, m, cBoot, .9f);
            // the toe cap and the counter are burnished darker, the toe scuffed back to pale suede
            float tc = toeLine(P), hc = heelLine(P);
            if (tc > 0) m.c = m.c*.86f; if (hc < 0) m.c = m.c*.88f;
            float scuff = sst(.155f, .19f, z)*sst(.2f, .55f, fbm(P*70.f, 3) + .25f)*WEAR;
            m.c = lerp(m.c, Vec3(.50f,.43f,.36f)*(1 + .1f*fbm(P*300.f, 2)), scuff*.45f); m.r = lerp(m.r, .88f, scuff); m.h -= .00015f*scuff;
            // the vamp flexes at the ball of the foot
            float flex = std::exp(-sq((z - .080f)/.016f))*sst(.055f, .075f, y)*sst(.3f, .1f, front);
            creases(s, m, P.z, flex, .0075f, 3.f + i);
            seam(tc, m); stitch(tc - .0035f, s.a, m, Vec3(.70f,.55f,.34f)); stitch(tc - .0065f, s.a, m, Vec3(.70f,.55f,.34f));
            seam(hc, m); stitch(hc + .0035f, s.b, m, Vec3(.70f,.55f,.34f));
            if (front < .17f && y > .07f) { float e = (front - .15f)*s.W; seam(e, m, .0008f); stitch(e + .003f, s.b, m, Vec3(.70f,.55f,.34f)); }   // eyelet stays
            m.c = lerp(m.c, Vec3(.22f,.17f,.12f), .35f*sst(.034f, .022f, y));                                                            // muck where it meets the welt
            dustOn(s, m, .18f);
        };
        { With q; G.paint = up; addLoft(L, t0, 1, .0055f, nullptr); }
        // padded collar at the top, a roll of the same leather
        { With q; G.paint = [](const S& s, M& m) { leatherAt(s, m, cBoot*.9f, .9f); creases(s, m, s.a, .5f, .006f, 9.f); };
          std::vector<Vec3> p, o; for (int a = 0; a < 32; ++a) { float u = a/32.f; p.push_back(L.P(u, t0) + L.N(u, t0)*.003f + Vec3(0, .002f, 0)); o.push_back(L.N(u, t0)); } addSweep(p, o, .0075f, .0065f, true, .006f); }
        // tongue
        { With q; G.paint = [](const S& s, M& m) { leatherAt(s, m, cBoot*.95f, .9f); }; placed(L.wrap(.5f, .150f, .006f), G.paint, Vec3(0,.010f,.0f), Vec3(.024f,.030f,.004f), .004f, 63-32, .002f); }
        // eyelets (dark brass) and waxed laces
        Paint lace = [](const S& q, M& m) { float a = fr(q.a/.0024f + q.b/.005f); m.c = Vec3(.27f,.18f,.11f)*(.78f + .28f*a); m.r = .48f; m.h = .0004f*std::sin(a*kPi); };
        std::vector<float> ts; float tl = L.tOfY(.165f); for (int j = 0; j < 6; ++j) ts.push_back(lerpf(tl, .56f, j/5.f));
        auto sp = [&](float du, float t, float o) { return L.P(.5f+du,t) + L.N(.5f+du,t)*o; };
        for (size_t j = 0; j < ts.size(); ++j) {
            float w = .068f;
            { With kk; G.paint = [](const S& s, M& m) { float n = fbm(s.P*300.f, 3); m.c = Vec3(.52f,.42f,.26f)*(1 + .12f*n); m.m = 1; m.r = .38f + .1f*n; m.c = lerp(m.c, Vec3(.20f,.16f,.11f), .35f*s.edge); };
              for (float sg : {-1.f,1.f}) { Vec3 p = sp(sg*w,ts[j],.0005f), n = L.N(.5f+sg*w,ts[j]); Vec3 tx = normalize(cross(n,Vec3(0,1,.2f))), ty = cross(n,tx); G.warp = frame(p,tx,ty,n); addLathe({{0,.0040f},{.0013f,.0038f},{.0020f,.0029f},{.0016f,.0017f},{.0004f,.0015f}},10); } }
            G.paint = lace; Vec3 a0 = sp(-w,ts[j],.0028f), a1 = sp(w,ts[j],.0028f);
            addCable({a0, sp(-w*.5f,ts[j],.0050f), sp(0,ts[j],.0058f), sp(w*.5f,ts[j],.0050f), a1}, .0016f, .006f);
        }
        { With q; G.paint = lace; Vec3 a = sp(0, ts[0], .006f); float s = i ? 1.f : -1.f;
          addCable({a, a + Vec3(s*.012f, .004f, .006f), a + Vec3(s*.022f, -.008f, .010f), a + Vec3(s*.026f, -.036f, .008f)}, .0016f, .005f);
          addCable({a, a + Vec3(-s*.010f, .003f, .007f), a + Vec3(-s*.016f, -.012f, .012f), a + Vec3(-s*.014f, -.040f, .012f)}, .0016f, .005f); }
        // welt and sole: a stitched leather welt on a lugged rubber sole
        std::vector<P2> ft = { {-.028f,-.076f,.030f},{.028f,-.076f,.030f},{.038f,-.02f,.03f},{.036f,.04f,.05f},{.051f,.10f,.05f},{.054f,.14f,.04f},{.035f,.192f,.034f},{-.027f,.197f,.030f},{-.048f,.148f,.04f},{-.049f,.10f,.05f},{-.039f,.04f,.05f},{-.038f,-.02f,.03f} };
        if (i) for (P2& p : ft) p.x = -p.x;
        auto fl = [&](float y) { return [=](const Vec3& p) { float toe = sst(.13f,.21f,p.y); return Vec3(x+p.x, y+p.z+toe*.012f, p.y); }; };
        { With kk; G.warp = fl(.026f);
          G.paint = [](const S& s, M& m) { leatherAt(s, m, Vec3(.24f,.15f,.09f), .7f); if (s.H > .006f) { float d = s.P.y - .0315f; stitch(std::fabs(d), s.a, m, Vec3(.72f,.58f,.38f)); } m.c = lerp(m.c, Vec3(.18f,.14f,.10f), .4f*dirtAt(s.P)); };
          addExtrude(ft, .0045f, .0015f); }
        { With kk; G.warp = fl(.011f);
          G.paint = [](const S& s, M& m) { m.c = Vec3(.15f,.12f,.10f)*(1 + .12f*fbm(s.P*60.f, 3)); m.r = .78f; m.h = .00008f*noise(s.P*900.f);
              if (s.H < .02f) { float g = fr(s.a/.009f + .25f*std::sin(s.b*55.f)); float gr = sst(.42f,.30f,std::fabs(g-.5f)); m.h -= .0016f*(1-gr); m.ao *= .65f+.35f*gr; }
              m.c = lerp(m.c, Vec3(.30f,.26f,.21f), .45f*dirtAt(s.P)); };
          for (P2& p : ft) { p.x *= 1.01f; p.y *= 1.005f; } addExtrude(ft, .0105f, .0025f); }
    }
}

// ----------------------------------------------------------------- gloves ---
// The soldier's glove shape in brown leather, a knit lining showing at the wrist.
static void gloves() {
    for (int i = 0; i < 2; ++i) {
        float s = i ? 1.f : -1.f; With k; G.group = i ? gAR : gAL; G.w = chain({{RIG.lowerarm[i],0,0},{RIG.hand[i],.922f,.022f}},true); G.gstep = .008f;
        Vec3 H = RIG.skel.bindWorldPos[RIG.hand[i]];
        Warp base = frame(H, Vec3(s,0,0), Vec3(0,1,0), Vec3(0,0,1));
        G.paint = [=](const S& q, M& m) {
            if (q.P.y > H.y + .045f) { knitAt(q, m, SW_RIB, .8f); m.c = mulv(m.c, Vec3(.40f,.40f,.42f)); return; }
            leatherAt(q, m, cGlove, .9f, .8f);
            float y = q.P.y - H.y; creases(q, m, y, std::exp(-sq((y + .010f)/.012f)), .0045f, 11.f + i);   // the back of the hand at the wrist
            float hem = y - .040f; seam(hem, m, .0008f); stitch(hem - .003f, q.a, m, Vec3(.30f,.22f,.16f));
        };
        G.warp = base;
        Loft wr({ {Vec3(0,.085f,0),.042f,.045f,1,0},{Vec3(0,.045f,0),.039f,.042f,1,0},{Vec3(0,.015f,0),.031f,.037f,1,0},{Vec3(.002f,-.02f,.002f),.026f,.040f,.9f,0},{Vec3(.004f,-.055f,.002f),.023f,.046f,.85f,0},{Vec3(.004f,-.085f,.001f),.020f,.047f,.82f,0},{Vec3(0,-.102f,0),.015f,.044f,.82f,0},{Vec3(-.003f,-.110f,0),.005f,.030f,1,0} });
        addLoft(wr, 0, 1, .005f, nullptr);
        G.paint = [=](const S& q, M& m) { leatherAt(q, m, cGlove, .9f, .8f); creases(q, m, q.b, .55f, .0055f, 21.f + i); stitch(std::fabs(q.u - .5f)*q.W - .0005f, q.b, m, Vec3(.30f,.22f,.16f)); };
        float bx = .036f, by = -.083f;
        // A resident's hand hangs open: each finger bends a little at every joint,
        // the little finger most, and the thumb lies along the forefinger.
        for (int f = 0; RESIDENT && f < 4; ++f) {
            const float size[] = {.93f,1.f,.94f,.76f}; float z = .0325f - .0212f*f, rad = (f == 3 ? .0088f : .0101f)*(FEMALE ? .92f : 1.f);
            float bend = .24f + .06f*f, y = by - .002f + (f == 3 ? .008f : f == 0 ? .003f : 0), x = .004f; std::vector<Vec3> pts(1, Vec3(x, y + .012f, z*.96f));
            const float bone[] = {.043f,.027f,.023f}, turn[] = {0.f,.56f + .05f*f,.42f + .04f*f};
            for (int j = 0; j < 3; ++j) { bend += turn[j]; for (int h = 0; h < 2; ++h) { float l = bone[j]*size[f]*.5f; x -= std::sin(bend)*l; y -= std::cos(bend)*l; z += (.0015f - .0010f*f)*.4f; pts.push_back(Vec3(x, y, z)); } }
            G.warp = base; addCable(pts, rad, .0036f);
            for (size_t e : {(size_t)0, pts.size() - 1}) {
                Vec3 d = normalize(e ? pts[e] - pts[e-1] : pts[0] - pts[1]), sx(0,0,1), sy = cross(d, sx); With q; G.warp = comp(base, frame(pts[e], sx, sy, d));
                addLathe({{-rad*.25f,rad*.985f},{rad*.10f,rad*.985f},{rad*.45f,rad*.86f},{rad*.75f,rad*.60f},{rad*.93f,rad*.28f},{rad*.97f,.0004f}},14); }
        }
        if (RESIDENT) {
            const float rad = .0108f*(FEMALE ? .92f : 1.f); G.warp = base;
            std::vector<Vec3> t = { Vec3(-.002f,-.020f,.028f), Vec3(-.009f,-.040f,.043f), Vec3(-.016f,-.060f,.050f), Vec3(-.024f,-.079f,.050f), Vec3(-.031f,-.092f,.046f) };
            addCable(t, rad, .0036f);
            Vec3 d = normalize(t[4] - t[3]), sx = normalize(cross(d, Vec3(1,0,0))), sy = cross(d, sx); With q; G.warp = comp(base, frame(t[4], sx, sy, d));
            addLathe({{-rad*.25f,rad*.985f},{rad*.10f,rad*.985f},{rad*.45f,rad*.86f},{rad*.75f,rad*.60f},{rad*.93f,rad*.28f},{rad*.97f,.0004f}},14);
        }
        for (int f = 0; !RESIDENT && f < 4; ++f) {
            float z = .033f - .0220f*f, rad = f == 3 ? .0090f : .0104f, rr = .027f + (f==1?.002f:0) - (f==3?.003f:0);
            std::vector<Vec3> pts; Vec3 c(-bx+.004f, by-.004f, z);
            pts.push_back(Vec3(.004f,by-.004f,z));
            for (int a = 0; a <= 6; ++a) { float an = lerpf(.35f*kPi*-.5f, -1.42f*kPi, a/6.f); float r2 = rr*(a==0?1.12f:1.f); pts.push_back(Vec3(c.x + std::cos(an)*r2, c.y + std::sin(an)*r2, z*(1-.02f*a))); }
            G.warp = base; addCable(pts, rad, .0040f);
            { With q; G.warp = comp(base, at(pts.back())); addLathe({{-rad*.95f,.0005f},{-rad*.75f,rad*.66f},{-rad*.25f,rad*.96f},{rad*.25f,rad*.96f},{rad*.75f,rad*.66f},{rad*.95f,.0005f}},12); }
            { With q; G.warp = comp(base, at(pts[0])); addLathe({{-rad*1.0f,.0005f},{-rad*.75f,rad*.7f},{0,rad*1.05f},{rad*.75f,rad*.7f},{rad*1.0f,.0005f}},12); }
        }
        if (!RESIDENT) { With q; G.warp = base; std::vector<Vec3> t = { Vec3(-.004f,-.022f,.030f), Vec3(-.016f,-.040f,.046f), Vec3(-.034f,-.056f,.050f), Vec3(-.054f,-.068f,.046f), Vec3(-.068f,-.080f,.040f) };
          addCable(t, .0115f, .0045f); G.warp = comp(base, at(t.back())); float rad = .0115f; addLathe({{-rad*.95f,.0005f},{-rad*.75f,rad*.66f},{-rad*.25f,rad*.96f},{rad*.25f,rad*.96f},{rad*.75f,rad*.66f},{rad*.95f,.0005f}},12);
          G.warp = comp(base, at(t[0])); rad = .013f; addLathe({{-rad*1.0f,.0005f},{-rad*.75f,rad*.7f},{0,rad*1.05f},{rad*.75f,rad*.7f},{rad*1.0f,.0005f}},12); }
    }
}

#include "resident_body.h"
#include "hands.h"
#include "mesh_body.h"

// ------------------------------------------------------------- preview pose ---
static void setPose(Pose& p, int kind) {
    const Skeleton& sk = RIG.skel; p.init(sk); p.resetToBind(sk); p.computeWorld(sk);
    bool walk = kind != 1, test = kind == 2;
    p.localPos[RIG.pelvis] = sk.bones[RIG.pelvis].bindLocalPos + Vec3(0, walk ? -.030f : -.008f, 0);
    p.localRot[RIG.pelvis] = Quat::rotY(walk ? .08f : -.06f);
    p.localRot[RIG.spine2] = Quat::rotY(walk ? -.06f : .02f); p.localRot[RIG.chest] = Quat::rotY(walk ? -.06f : .03f) * Quat::rotX(.02f);
    p.localRot[RIG.neck] = Quat::rotY(test ? .16f : 0) * Quat::rotX(test ? .16f : -.04f); p.localRot[RIG.head] = Quat::rotY(test ? .29f : walk ? .05f : -.10f) * Quat::rotX(test ? .29f : -.03f); p.computeWorld(sk);
    auto leg = [&](int i, Vec3 ankle, float pitch, float yaw, float toe) {
        solveTwoBoneIK(p, sk, RIG.thigh[i], RIG.calf[i], ankle, Vec3(i ? .12f : -.12f,0,1), RIG.thighLen, RIG.calfLen, 1); p.computeWorld(sk);
        p.setWorldRot(sk, RIG.foot[i], Quat::rotY(yaw)*Quat::rotX(pitch)); p.localRot[RIG.toe[i]] = Quat::rotX(toe); p.computeWorld(sk); };
    if (walk) { leg(0, Vec3(-.090f,.100f,.300f), -.22f, -.06f, 0); leg(1, Vec3(.095f,.180f,-.300f), .62f, .08f, -.45f); }
    else      { leg(0, Vec3(-.120f,.088f,.050f), 0, -.14f, 0); leg(1, Vec3(.125f,.088f,-.040f), 0, .18f, 0); }
    for (int i = 0; i < 2; ++i) {
        float s = i ? 1.f : -1.f, sw = test ? (i ? .62f : -.55f) : walk ? (i ? .30f : -.26f) : .02f;
        p.setWorldRot(sk, RIG.upperarm[i], boneLook(normalize(Vec3(s*.10f, -1, sw)), Vec3(0,0,1))); p.computeWorld(sk);
        p.setWorldRot(sk, RIG.lowerarm[i], boneLook(normalize(Vec3(s*.05f, -1, sw + (walk ? .30f : .16f))), Vec3(0,0,1))); p.computeWorld(sk);
    }
}

// ------------------------------------------------------------------ yarns ---
static Yarn yarnOf(int k, int seed) {
    Yarn y; y.seed = seed; y.plies = 2; y.twist = 1.5f; y.fuzz = .55f; y.rough = .88f;
    auto set = [&](Vec3 a, Vec3 b, Vec3 c, Vec3 d, float ma, float mb, float mc, float md) { y.col[0] = a; y.col[1] = b; y.col[2] = c; y.col[3] = d; y.mix[0] = ma; y.mix[1] = mb; y.mix[2] = mc; y.mix[3] = md; };
    switch (k) {
        case 1: set(Vec3(.34f,.34f,.35f), Vec3(.52f,.52f,.52f), Vec3(.21f,.21f,.22f), Vec3(.66f,.65f,.62f), .48f, .22f, .25f, .05f); break;   // charcoal heather
        case 2: set(Vec3(.21f,.33f,.25f), Vec3(.30f,.43f,.33f), Vec3(.13f,.22f,.16f), Vec3(.48f,.42f,.31f), .50f, .22f, .23f, .05f); break;   // bottle green
        case 3: set(Vec3(.17f,.21f,.33f), Vec3(.26f,.31f,.44f), Vec3(.11f,.14f,.23f), Vec3(.48f,.48f,.50f), .50f, .22f, .23f, .05f); break;   // navy
        case 4: set(Vec3(.58f,.30f,.17f), Vec3(.69f,.41f,.24f), Vec3(.42f,.20f,.11f), Vec3(.78f,.63f,.47f), .50f, .24f, .21f, .05f); break;   // rust
        default: set(Vec3(.76f,.71f,.62f), Vec3(.88f,.85f,.78f), Vec3(.55f,.49f,.41f), Vec3(.40f,.32f,.24f), .50f, .28f, .17f, .05f); break; // oatmeal
    }
    return y;
}

// ----------------------------------------------------------------- recipe ---
static Recipe citizen() {
    Recipe r; r.name = "citizen";
    r.setup = [] {
        RIG.build(); makeLofts();
        const int resident = iparam("female", -1, -1, 1, "городская одежда, 0 мужчина, 1 женщина, -1 исходный свитер");
        BASE = iparam("base", 0, 0, 2, "анатомическая основа в спортивном белье; 2: простое бельё, босиком") != 0; residentBody::BARE = iparam("base", 0, 0, 2, "") == 2;
        RESIDENT = resident >= 0 || BASE;
        FEMALE = resident == 1;
        {   std::vector<LN> sh; for (const LN& q : LTorso.n) if (q.c.y < 1.33f && !(resident >= 0 && q.c.y < .95f)) sh.push_back(q);
            if (resident >= 0) {                                    // a jacket is cut straight down over the hips
                const LN hem[] = { {Vec3(0,.885f,-.004f),.166f,.124f,.88f,0}, {Vec3(0,.94f,-.004f),.168f,.123f,.88f,0} };
                sh.insert(sh.begin(), hem, hem + 2);
                if (!FEMALE) for (LN& q : sh) q.rx *= 1.f - .075f*std::exp(-sq((q.c.y - 1.125f)/.085f));
            }
            // rounder over the shoulder than the civilian's, so its edge rolls onto the sleeve cap instead of a ledge
            const LN top[] = { {Vec3(0,1.34f,.004f),.172f,.124f,.84f,0}, {Vec3(0,1.40f,.002f),.182f,.118f,.86f,0}, {Vec3(0,1.445f,-.004f),.176f,.104f,.92f,0},
                               {Vec3(0,1.478f,-.007f),.150f,.086f,.96f,0}, {Vec3(0,1.502f,-.010f),.116f,.078f,.98f,0}, {Vec3(0,1.522f,-.012f),.082f,.074f,1,0},
                               {Vec3(0,1.56f,.004f),.064f,.063f,1,0} };
            for (const LN& q : top) sh.push_back(q);
            if (FEMALE) for (LN& q : sh) {
                float y = q.c.y;
                float waist = std::exp(-sq((y-1.135f)/.118f)), chest = std::exp(-sq((y-1.325f)/.080f));
                q.rx *= 1.f - .16f*waist - .075f*sst(1.1f,1.32f,y) + .065f*sst(1.08f,.95f,y);
                q.rz *= 1.f - .13f*waist + .06f*chest + .115f*sst(1.09f,.97f,y);
                q.c.z += chest*.012f;
            }
            LShirt = Loft(sh);
        }
        int face = RESIDENT ? 0 : iparam("face", 2, 0, 11, "лицо (0..7 молодые, 8..11 старше)");
        int jcol = iparam("jumper", FEMALE ? 4 : RESIDENT ? 3 : 0, 0, 4, "свитер: 0 овсяный, 1 графит, 2 зелёный, 3 синий, 4 ржавый");
        int hcol = RESIDENT ? 0 : iparam("hat_colour", 4, 0, 4, "шапка: те же цвета");
        HAT = !RESIDENT && iparam("hat", 1, 0, 1, "шапка") != 0;
        GLOVES = iparam("gloves", RESIDENT ? 0 : 1, 0, 1, "кожаные перчатки вместо голых рук") != 0;
        RELIEF = param("relief", 1.f, 0, 2, "рельеф материалов");
        WEAR = param("wear", 1.f, 0, 2, "износ");
        if (RESIDENT) {
            portrait::load(FEMALE);
            cSkin = portrait::skin(FEMALE);
        } else {
            pp::FaceP f = pp::archetype(0, face);
            SK = pp::Skull(); SK.init(f); SK.R = SK.rows(); pp::buildHead(SK, 0, HEAD);
            for (pp::HV& h : HEAD.v) { Vec3 q = SK.local(h.p); float t = sst(-14.6f, -18.f, q.y); if (t <= 0) continue;
                q.x *= 1 - .30f*t; q.z = -2.f + (q.z + 2.f)*(1 - .22f*t); h.p = SK.world(q); }
            cSkin = skinOf(f.tone); cHair = f.tone == 0 ? Vec3(.24f,.17f,.12f) : Vec3(.13f,.105f,.09f);
        }
        if (FEMALE) {
            cDenim = Vec3(.115f,.102f,.15f);
            cBoot = Vec3(.30f,.17f,.13f); cGlove = Vec3(.34f,.19f,.15f);
        }
        for (int i = 0; i < 2; ++i) {
            std::vector<LN> n; for (const LN& q : LLeg[i].n) if (q.c.y >= .21f) n.push_back(q);
            float x = n.back().c.x; n.push_back({Vec3(x,.168f,-.012f),.088f,.095f,1,0}); n.push_back({Vec3(x,.136f,-.016f),.089f,.098f,1,0});
            for (LN& q : n) { float k = lerpf(1.f, .87f, sst(.82f, .58f, q.c.y)); q.rx *= k; q.rz *= k; }
            if (FEMALE) for (LN& q : n) {
                float taper = lerpf(1.035f, .79f, sst(.86f,.48f,q.c.y));
                taper = lerpf(taper, .97f, sst(.27f,.17f,q.c.y));       // room for the boot and its laces
                q.rx *= taper; q.rz *= taper;
            }
            LJean[i] = Loft(n);
            std::vector<LN> a = LArm[i].n; float s = i ? 1.f : -1.f;
            // the cap sits on the shoulder's slope from the neck: its top 1.47 m at the shoulder seam, not a ball above it
            const float cap[4][4] = { {.150f,RESIDENT ? 1.462f : 1.445f,.010f,.011f}, {.166f,RESIDENT ? 1.457f : 1.442f,.034f,.040f}, {.176f,RESIDENT ? 1.436f : 1.425f,.052f,.058f}, {.180f,1.395f,.064f,.071f} };
            for (int c = 0; c < 4; ++c) { a[c].c.x = s*cap[c][0]; a[c].c.y = cap[c][1]; a[c].rx = cap[c][2]; a[c].rz = cap[c][3]; }
            for (LN& q : a) {
                float k = lerpf(.92f, 1.03f, sst(1.08f, .98f, q.c.y));
                if (FEMALE) { k *= 1-.17f*sst(.99f,1.15f,q.c.y); q.c.x -= s*.011f*sst(1.20f,1.40f,q.c.y); }
                q.rx *= k; q.rz *= k;
            }
            LSleeve[i] = Loft(a);
            // the boot: the reference foot, its toe a little lower and rounder than a trainer's
            std::vector<LN> b = LBoot[i].n; for (LN& q : b) if (q.tilt > .3f) { float k = .86f; q.c.y -= (1-k)*q.rz*.9f; q.rz *= k; q.rx *= 1.01f; } LShoe[i] = Loft(b);
        }
        // the swatches: every material's structure, built once at many texels per millimetre
        double t0 = forge::now();
        YJumper = yarnOf(jcol, 11); YHat = yarnOf(hcol, 23); YHat.fuzz = .7f;
        if (FEMALE) for (Vec3& c : YJumper.col) c = mulv(c, Vec3(.98f,.57f,1.30f));
        SW_KNIT = knitSwatch(12, 15, .0050f, .0040f, .00145f, YJumper, .00007f);
        SW_RIB = ribSwatch(5, 2, 2, 16, .0040f, .0034f, .00125f, YJumper, .00007f);
        if (!RESIDENT) SW_HAT = ribSwatch(5, 2, 2, 16, .0042f, .0036f, .00135f, YHat, .00007f);
        SW_DENIM = twillSwatch(64, 52, .00055f, .00068f, 3, 1, 1.f, 5, .000035f);
        SW_LEATHER = leatherSwatch(.016f, .00042f, .000060f, 7, .000016f);
        SW_SKIN = skinSwatch(.012f, .00055f, .000045f, 3, .000012f);
        if (HAT) hatTable();
        // FORGE_SWATCHES=<folder>: a picture of every swatch (colour lit by its relief | height | mask, ao, roughness)
        if (const char* dir = std::getenv("FORGE_SWATCHES")) {
            std::string d = dir; SW_KNIT.dumpPng(d + "\\knit.png"); SW_RIB.dumpPng(d + "\\rib.png"); if (!RESIDENT) SW_HAT.dumpPng(d + "\\hat.png");
            SW_DENIM.dumpPng(d + "\\denim.png", 3, 300); SW_LEATHER.dumpPng(d + "\\leather.png"); SW_SKIN.dumpPng(d + "\\skin.png"); }
        Swatch::Px k = SW_KNIT.mean(), d = SW_DENIM.mean();
        printf("[citizen] swatches %.2fs: knit %dx%d mean (%.2f %.2f %.2f) r %.2f ao %.2f; denim %dx%d warp share %.2f; leather %dx%d; skin %dx%d\n", forge::now() - t0,
               SW_KNIT.Nx, SW_KNIT.Ny, k.c.x, k.c.y, k.c.z, widen(k.r, k.var), k.ao, SW_DENIM.Nx, SW_DENIM.Ny, d.k, SW_LEATHER.Nx, SW_LEATHER.Ny, SW_SKIN.Nx, SW_SKIN.Ny);
    };
    r.build = [] {
        // the wardrobe is cut on the body of ovals (base 2), so that one stays under it until the garments move over
        const bool mesh = BASE && !residentBody::BARE && iparam("fieldbody", 0, 0, 1, "1 = прежнее тело из овалов") == 0;
        if (mesh) { hands::setup(FEMALE); meshBody::prepare(); }
        if (RESIDENT) portrait::build(FEMALE,RIG); else head();
        if (mesh) { meshBody::build(); hands::build(FEMALE); }
        else if (BASE) { if (residentBody::BARE) { hands::setup(FEMALE); residentBody::HAND = [](const Vec3& p) { return hands::field((p - RIG.skel.bindWorldPos[RIG.hand[1]])*1000.f)*.001f; }; }
            residentBody::build(); if (residentBody::BARE) hands::build(FEMALE); }
        else { jumper(); jeans(); boots(); if (GLOVES) gloves(); else hands::build(FEMALE); }
        if (RESIDENT) finishResidentSurface();
    };
    r.ao.sees = [](int g) { switch (g) { case 64: return (int)gH; case gT: return gT|gH; case gH: return gH|gT; case gAL: return (int)gAL; case gAR: return (int)gAR; case gLL: return gLL|gT|gBoot; case gLR: return gLR|gT|gBoot; case gBoot: return gBoot|gLL|gLR; default: return g; } };
    r.ao.radius = [](const Piece& P) { return P.group == gH ? .05f : .14f; };
    // FORGE_DRAFT=1: half the maps and a quarter of the rays, to judge a shape by.
    const bool draft = std::getenv("FORGE_DRAFT") != nullptr;
    if (draft) r.ao.rays = 16;
    r.atlases = { {4096, draft ? 1024 : 2048, "tex_citizen", "citizen"}, {4096, draft ? 1536 : 3072, "tex_citizen_head", "citizen_head"} };
    r.meshFile = "citizen.mesh"; r.partNames = { "body", "head" };
    r.view.title = "citizen"; r.view.poses = 3;
    r.view.pose = [](int k, ViewPose& vp) { Pose p; setPose(p, k); p.skinningMatrices(RIG.skel, vp.bones);
        vp.bones.resize(kFingerFirst + kFingerMatrices); placeFingers(vp.bones[RIG.hand[0]], vp.bones[RIG.hand[1]], nullptr, vp.bones.data()); };
    r.view.shots = { {"c0_front",1,-.40f,.05f,5.0f,.92f,22}, {"c1_side",1,1.45f,.05f,5.0f,.92f,22}, {"c2_back",1,2.75f,.06f,5.0f,.92f,22},
                     {"c3_face",1,-.30f,.02f,1.0f,1.66f,18}, {"c4_face_side",1,1.05f,.02f,1.0f,1.66f,18}, {"c5_torso",1,-.25f,.05f,2.4f,1.30f,20},
                     {"c6_shoes",1,-.70f,.15f,1.9f,.12f,20}, {"c7_walk",0,-.55f,.05f,5.0f,.92f,22}, {"c8_jeans_back",1,2.95f,.04f,2.6f,.62f,20},
                     {"t0_nod_face",2,-.20f,.10f,1.1f,1.58f,20}, {"t1_nod_side",2,1.30f,.05f,1.2f,1.55f,20}, {"t2_swing_torso",2,-.45f,.05f,2.2f,1.32f,22} };
    return r;
}
FORGE_MAIN(citizen)
