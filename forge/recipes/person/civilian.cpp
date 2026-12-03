// civilian.cpp - a man on the street in December: crew-neck sweatshirt with a
// cracked chest print, washed jeans, socks, leather court sneakers and knit
// gloves, on the reference body the soldier is built on (lib/parts/body.h).
// The head is the city sessions' sculpted skull and face paint (lib/people):
// eyes, mouth, teeth and ears come with it; the hair is a shell grown off the
// scalp the face paint marks, combed back on top and cut short at the sides.
// Run: forge_civilian -hi -export (see docs/forge).
#include "../../core/forge.h"
#include "../../lib/parts/gear.h"
#include "../../lib/parts/body.h"
#include "../../lib/people/facepaint.h"
#include "../../core/charts.h"

enum { gT = 1, gH = 2, gAL = 4, gAR = 8, gLL = 16, gLR = 32, gBoot = 128 };

static pp::Skull SK; static pp::HMesh HEAD;
static Vec3 cSkin, cHair, cShirt, cDenim, cPrint, cThread(.78f,.56f,.24f), cGlove(.165f,.165f,.17f);
static Loft LJean[2], LSleeve[2], LShoe[2];

// ------------------------------------------------------------------- head ---
static Vec3 skinOf(int tone) {
    switch (tone) { case 1: return Vec3(.83f,.66f,.52f); case 2: return Vec3(.44f,.30f,.22f); case 3: return Vec3(.68f,.50f,.38f); default: return Vec3(.82f,.63f,.54f); }
}
static void meshOf(const std::vector<uint32_t>& tris, TriMesh& out) {   // HEAD triangles -> a mesh of its own
    std::vector<int> map(HEAD.v.size(), -1); out = TriMesh();
    for (uint32_t i : tris) { if (map[i] < 0) { map[i] = (int)out.v.size(); FV f; f.p = HEAD.v[i].p; f.n = HEAD.v[i].n; out.v.push_back(f); } out.i.push_back((uint32_t)map[i]); }
}
// how deep the hair stands off the scalp, in skull centimetres
static float hairDepth(const Vec3& q) {
    float s = pp::scalpLine(SK, q); if (s < -.35f) return 0;
    float top = sst(1.f, 7.f, q.y), side = sst(4.2f, 6.2f, std::fabs(q.x))*sst(6.5f, 3.f, q.y), nape = sst(-2.f, -6.f, q.z)*sst(2.f, -4.f, q.y);
    float d = lerpf(.55f, 1.55f, top); d = lerpf(d, .38f, side); d = lerpf(d, .30f, nape);
    d += .35f*std::exp(-sq((q.z-6.5f)/2.2f))*sst(3.5f, 6.f, q.y);       // a little lift at the front
    return d*sst(-.35f, q.z > 3.f ? 2.2f : .9f, s);
}
// the skin as the face paint has it: colour from the tone, brows, stubble and the scalp's shadow
static void faceAt(const Vec3& q, M& m) {
    pp::FaceTex t = pp::paintFace(SK, q, false, 0, 0, .45f);
    m.c = mulv(cSkin, t.c); m.c = lerp(m.c, cHair*.85f, t.mask*.9f); m.r = std::min(.85f, t.r + .10f); m.h = t.h*.01f*SK.k; m.ao = t.ao;
}
static void head() {
    With k; G.group = gH; G.w = wNeck(); G.dens = 2.6f;
    std::vector<uint32_t> skin, mouth, teeth, eyes;
    for (size_t t = 0; t+2 < HEAD.opaque; t += 3) {
        uint8_t c = HEAD.v[HEAD.ix[t]].cls; std::vector<uint32_t>& to = c == pp::pcMouth ? mouth : c == pp::pcTeeth ? teeth : c == pp::pcEye ? eyes : skin;
        for (int e = 0; e < 3; ++e) to.push_back(HEAD.ix[t+e]);
    }
    TriMesh m;
    { With q; G.paint = [](const S& s, M& m) { faceAt(SK.local(s.P), m); }; meshOf(skin, m); addTriMesh(m); }
    { With q; G.paint = flat(Vec3(.32f,.11f,.11f), .45f); meshOf(mouth, m); addTriMesh(m); }
    { With q; G.paint = [](const S& s, M& m) { m.c = Vec3(.86f,.82f,.71f)*(1 + .05f*noise(s.P*900.f)); m.r = .28f; }; meshOf(teeth, m); addTriMesh(m); }
    { With q; G.w = rigid(RIG.head); G.dens = 4.f;
      G.paint = [](const S& s, M& m) {
          Vec3 q = SK.local(s.P); float sg = q.x < 0 ? -1.f : 1.f; Vec3 d = normalizeSafe(q - Vec3(SK.eC.x*sg, SK.eC.y, SK.eC.z), Vec3(0,0,1));
          float a = std::acos(clampf(d.z, -1, 1)), ph = std::atan2(d.y, d.x);
          Vec3 iris = Vec3(.36f,.22f,.11f)*(.75f + .5f*noise(Vec3(ph*9.f, a*38.f, sg*3.f)) + .25f*sst(.36f,.24f,a));
          iris = lerp(iris, Vec3(.55f,.40f,.20f), .35f*std::exp(-sq((a-.27f)/.05f)));           // the paler ring round the pupil
          Vec3 scl = Vec3(.74f,.70f,.66f); float vein = sst(.62f,.80f,noise(Vec3(ph*7.f, a*14.f, 9.f)))*sst(.85f, 1.35f, a);
          scl = lerp(scl, Vec3(.72f,.50f,.48f), .45f*vein); scl = scl*(1 - .18f*sst(.9f, 1.5f, a));
          m.c = a < .57f ? iris : scl; m.c = lerp(m.c, Vec3(.05f,.04f,.035f), sst(.50f,.57f,a)*sst(.63f,.57f,a)*.85f);   // limbal ring
          if (a < .21f) m.c = Vec3(.025f,.022f,.02f);
          m.r = .06f; m.h = 0; };
      meshOf(eyes, m); addTriMesh(m); }
    // the hair: the scalp's triangles, pushed out by the depth of the cut
    { std::vector<uint32_t> tri; for (size_t t = 0; t+2 < skin.size(); t += 3) {
          Vec3 c = (SK.local(HEAD.v[skin[t]].p) + SK.local(HEAD.v[skin[t+1]].p) + SK.local(HEAD.v[skin[t+2]].p))*(1.f/3);
          if (pp::scalpLine(SK, c) > -.35f) for (int e = 0; e < 3; ++e) tri.push_back(skin[t+e]); }
      meshOf(tri, m); for (FV& f : m.v) { Vec3 q = SK.local(f.p); f.p = f.p + f.n*(.0004f + hairDepth(q)*.01f*SK.k); }
      With q; G.w = rigid(RIG.head); G.dens = 2.2f;
      G.paint = [](const S& s, M& m) {
          Vec3 q = SK.local(s.P); float top = sst(3.f, 7.f, q.y);
          Vec3 flow = normalize(lerp(Vec3(0, -1.f, -.35f), Vec3(.0f, -.15f, -1.f), top));          // down at the sides, back on top
          Vec3 n = normalizeSafe(s.N, Vec3(0,1,0)); flow = normalizeSafe(flow - n*dot(flow, n), Vec3(0,0,-1)); Vec3 side = cross(n, flow);
          float al = dot(q, flow), ac = dot(q, side);
          float st = .50f*noise(Vec3(ac*26.f, al*4.f, 1)) + .30f*noise(Vec3(ac*60.f, al*8.f, 7)) + .20f*noise(Vec3(ac*130.f, al*14.f, 3));
          float clump = noise(Vec3(ac*5.f, al*2.f, 11));
          float dep = hairDepth(q), root = sst(.15f, .7f, dep), k = sst(.04f, .30f, dep);
          Vec3 hc = cHair*(.72f + .55f*st)*(.85f + .3f*clump)*(.78f + .22f*root);
          M sk; faceAt(q, sk);                       // where the cut thins to nothing it is the scalp the face paint drew
          m.c = lerp(sk.c, hc, k); m.r = lerp(sk.r, .56f - .08f*st, k); m.h = k*(.0004f*st + .0005f*clump); m.ao = lerp(1.f, .82f + .18f*st, k); };
      addTriMesh(m); }
}

// -------------------------------------------------------------- sweatshirt ---
// cotton fleece: two yarns of slightly different shade. The jersey loop itself is
// finer than a texel even at 4096, so it is a grain, not a pattern (a pattern aliases).
static Paint fleece(Vec3 col) {
    return [=](const S& s, M& m) {
        float lp = noise(Vec3(s.P.x*1300.f, s.P.y*1700.f, s.P.z*1300.f));
        float mel = sst(.50f, .80f, noise(Vec3(s.P.x*900.f, s.P.y*300.f, s.P.z*900.f)));
        m.c = col*(.95f + .08f*lp + .22f*mel); m.r = .93f; m.h = .00008f*lp + .00025f*fbm(s.P*40.f, 3);
        m.c = m.c*(1 + .10f*fbm(s.P*12.f, 3)); dustOn(s, m, .15f);
    };
}
static void rib(const S& s, M& m, float pitch = .0032f) { float r = std::sin(s.a*2*kPi/pitch); m.h += .00045f*r; m.c = m.c*(.93f + .07f*r); }
static Disp torsoFold() {
    const Loft& L = LTorso; return [=](float u, float t) {
        Vec3 P = L.P(u,t); float y = P.y, f = .009f;
        f += .0035f*sst(.99f,1.03f,y)*sst(1.12f,1.05f,y)*foldWave(P, Vec3(.25f,1,.2f), .05f, 31, 2.6f);      // blousing over the hem
        f += .0035f*sst(1.20f,1.26f,y)*sst(1.42f,1.34f,y)*foldWave(P, Vec3(.6f,1,.3f), .07f, 37, 2.2f);
        f -= .003f*sst(.995f,.975f,y);                                                                     // the hem band pulls in
        return f;
    };
}
static Disp sleeveFold(int i) {
    const Loft& L = LSleeve[i]; float sd = 51.f + 7*i, s = i ? 1.f : -1.f;
    return [=](float u, float t) {
        Vec3 P = L.P(u,t); float y = P.y, f = lerpf(-.004f, .006f, sst(.02f, .24f, t)); float front = .5f-.5f*std::cos(2*kPi*u);   // the cap sinks into the shoulder
        f += .0050f*std::exp(-sq((y-1.17f)/.05f))*foldWave(P, Vec3(.1f,1,.3f), .032f, sd, 2.4f)*(.3f+.9f*front);              // crook of the elbow
        f += .0042f*sst(.97f,1.02f,y)*sst(1.09f,1.04f,y)*foldWave(P, Vec3(s*.3f,1,.2f), .030f, sd+3, 2.6f);              // bunched above the cuff
        f += .0022f*sst(1.24f,1.30f,y)*sst(1.46f,1.38f,y)*foldWave(P, Vec3(s*.6f,.8f,.5f), .06f, sd+8, 2.4f);
        f -= .0055f*sst(.985f,.965f,y);
        return f;
    };
}
static void sweatshirt() {
    Paint fl = fleece(cShirt);
    { With k; G.group = gT; G.w = wTorso(); const Loft& L = LTorso;
      G.paint = [=](const S& q, M& m) {
          fl(q, m); float y = q.P.y;
          if (y < .995f) { rib(q, m); m.c = m.c*.95f; float e = .995f-y; stitch(e-.003f, q.a, m, cShirt*.8f); stitch(e-.007f, q.a, m, cShirt*.8f); }
          for (float us : {.25f, .75f}) { float d = (q.u-us)*q.W; seam(d, m, .0008f); stitch(d-.003f, q.b, m, cShirt*.8f); }
          // chest print: arched block letters, cracked from washing
          if (q.N.z > .2f && y > 1.18f && y < 1.40f) {
              float x = -q.P.x, yy = y - 1.318f + .70f*x*x;
              float ink = std::max(textC("EASTPORT", x, yy, .036f, .17f, .0010f), textC("ATHLETIC  DEPT.", x, y - 1.270f, .015f, .15f, .0008f));
              float crack = sst(.0f, .08f, worley(q.P*620.f)) * (.6f + .4f*sst(.3f, .6f, noise(q.P*90.f)));
              ink *= crack; m.c = lerp(m.c, cPrint*(1 + .05f*noise(q.P*2000.f)), ink); m.r = lerp(m.r, .62f, ink); m.h += .00018f*ink;
          }
      };
      addLoft(L, L.tOfY(.945f), L.tOfY(1.50f), .008f, torsoFold());
      // crew neck: ribbed collar from the shirt's edge up to just off the neck
      float t0 = L.tOfY(1.50f); Vec3 nc(0, 1.53f, -.02f*SK.k);
      Surf col = [=](float u, float v) {
          Vec3 a = L.P(u, t0) + L.N(u, t0)*.004f; Vec3 dir = normalizeSafe(Vec3(a.x - nc.x, 0, a.z - nc.z), Vec3(0,0,1));
          float lo = 0, hi = .12f; for (int it = 0; it < 24; ++it) { float mm = (lo+hi)*.5f; Vec3 p = nc + dir*mm; if (SK.sdf(SK.local(p)) < 0) lo = mm; else hi = mm; }
          Vec3 b = nc + dir*(lo + .0035f) + Vec3(0, .006f, 0);
          Vec3 p = lerp(a, b, v); p.y += .004f*std::sin(v*kPi); return p + normalizeSafe(Vec3(dir.x, .25f, dir.z), dir)*(.0045f*std::sin(v*kPi)); };
      G.paint = [=](const S& q, M& m) { fl(q, m); rib(q, m, .0022f); m.c = m.c*.94f; float e = q.v*q.H; stitch(e-.004f, q.a, m, cShirt*.8f); };
      addGrid(120, 10, .50f, .045f, true, col, nullptr, 1); faceAwayFrom(nc - Vec3(0, .05f, 0)); }
    for (int i = 0; i < 2; ++i) {
        With k; G.group = i ? gAR : gAL; G.w = wArm(i); const Loft& L = LArm[i];
        G.paint = [=](const S& q, M& m) { fl(q, m); float y = q.P.y; if (y < .990f) { rib(q, m); m.c = m.c*.95f; float e = .990f-y; stitch(e-.003f, q.a, m, cShirt*.8f); }
            float d = q.u*q.W; if (d > q.W*.5f) d -= q.W; seam(d-.010f, m, .0008f); stitch(d-.013f, q.b, m, cShirt*.8f); };
        addLoft(LSleeve[i], 0, LSleeve[i].tOfY(.945f), .0072f, sleeveFold(i));
    }
}

// ------------------------------------------------------------------ jeans ---
static Paint denim(bool torso, int leg) {
    return [=](const S& q, M& m) {
        Vec3 P = q.P, N = q.N; float y = P.y;
        float lat = N.z*P.x - N.x*P.z;                                               // round the leg, continuous
        float tw = noise(Vec3((y*.89f + lat*.46f)*1100.f, (lat*.89f - y*.46f)*70.f, 1)); float line = sst(.05f, .55f, tw);   // the twill, as a grain along its diagonal
        float slub = noise(Vec3(lat*180.f, y*9.f, 3)) + .5f*noise(Vec3(lat*600.f, y*30.f, 5));
        float front = N.z > 0 ? sst(.1f, .7f, N.z) : 0.f, back = N.z < 0 ? sst(.1f, .7f, -N.z) : 0.f;
        float fade = .10f + .12f*slub;
        if (!torso) {
            fade += .42f*front*std::exp(-sq((y-.70f)/.11f)) + .30f*front*std::exp(-sq((y-.505f)/.045f)) + .12f*back*std::exp(-sq((y-.62f)/.15f));
            float inner = leg ? sst(.03f, .09f, -P.x + .095f*1.f) : sst(.03f, .09f, P.x + .095f); (void)inner;
            float wh = front*sst(.86f, .80f, y)*sst(.74f, .79f, y)*std::pow(.5f+.5f*std::sin(y*230.f + 2.5f*noise(P*30.f) + lat*40.f), 9.f); fade += .45f*wh;   // whiskers
            float hc = back*std::exp(-sq((y-.465f)/.03f))*std::pow(.5f+.5f*std::sin(y*300.f + 6.f*std::fabs(fr(lat*14.f)-.5f)), 8.f); fade += .40f*hc;          // honeycombs behind the knee
            fade += .25f*sst(.22f, .15f, y);                                                                                                                 // frayed at the hem
        } else {
            fade += .30f*back*sst(.84f, .92f, y) + .25f*front*sst(.85f, .93f, y);
        }
        fade = saturate(fade);
        Vec3 ind = cDenim*(1 + .10f*slub), lite = Vec3(.50f,.59f,.72f);
        m.c = lerp(ind, lite, fade*.85f); m.c = lerp(m.c, Vec3(.78f,.80f,.82f), line*(.14f + .30f*fade));       // the white weft shows where it wore
        m.r = .82f + .06f*line; m.h = .00012f*line + .00018f*slub + .0002f*fbm(P*45.f, 3);
        if (!torso) {   // seams: outseam and inseam, doubled in gold thread
            float out = leg ? .25f : .75f, in = leg ? .75f : .25f; float da = (q.u-out)*q.W, dn = (q.u-in)*q.W;
            seam(da, m); stitch(da+.004f, q.b, m, cThread); seam(dn, m, .0009f); stitch(dn-.004f, q.b, m, cThread); stitch(dn-.008f, q.b, m, cThread);
            if (y < .175f) { float e = y - .135f; stitch(e-.010f, q.a, m, cThread); m.h += .0008f*sst(.0f, .012f, e)*sst(.03f, .015f, e); }
        } else {        // fly, back yoke and the waist under the shirt
            float fx = std::fabs(P.x); if (front > .3f && y > .865f) { float j = fx - .032f; if (y < .89f) j = std::sqrt(sq(fx) + sq(y-.89f)) - .032f; stitch(j, y, m, cThread); seam(P.x, m, .0010f); }
            if (back > .3f) { float yk = .955f - .25f*fx; seam(y-yk, m); stitch(y-yk-.004f, P.x, m, cThread); stitch(y-yk-.008f, P.x, m, cThread); seam(P.x, m, .0009f); stitch(P.x-.004f, y, m, cThread); }
        }
        dustOn(q, m, .30f);
    };
}
static Disp jeanFold(int i) {
    const Loft& L = LJean[i]; float sd = 3.1f + i*7.7f, s = i ? 1.f : -1.f;
    return [=](float u, float t) {
        Vec3 P = L.P(u,t); float y = P.y, f = .002f; float back = .5f+.5f*std::cos(2*kPi*u);
        f += .0035f*std::exp(-sq((y-.475f)/.05f))*foldWave(P, Vec3(.1f,1,.25f), .034f, sd, 2.4f)*(.45f+.75f*back);
        f += .0040f*sst(.86f,.80f,y)*sst(.74f,.79f,y)*foldWave(P, Vec3(s*.4f,1,.1f), .035f, sd+4);
        f += .0050f*sst(.28f,.19f,y)*foldWave(P, Vec3(.25f*s,1,.35f), .038f, sd+9, 2.8f);           // stacking on the shoe
        f += .0025f*sst(.36f,.24f,y)*foldWave(P, Vec3(-.7f*s,1,-.5f), .050f, sd+29, 2.6f);
        return f*sst(0,.04f,t);
    };
}
static void jeans() {
    { With k; G.group = gT; G.w = wTorso(); const Loft& L = LTorso;
      G.paint = denim(true, 0); addLoft(L, 0, L.tOfY(1.00f), .009f, [](float, float) { return .003f; }); }
    for (int i = 0; i < 2; ++i) {
        With k; G.group = i ? gLR : gLL; G.w = wLeg(i); G.paint = denim(false, i);
        addLoft(LJean[i], 0, 1, .0075f, jeanFold(i));
        // back pocket, a patch with doubled edges and a bar of its own design
        Warp w = LJean[i].wrap(i ? .06f : .94f, .885f, .004f);
        Paint pk = [=](const S& q, M& m) { denim(false, i)(q, m); float e = std::min(std::min(q.a, q.W-q.a), std::min(q.b, q.H-q.b)); stitch(e-.004f, q.a+q.b, m, cThread); stitch(e-.008f, q.a+q.b, m, cThread);
            float x = q.a - q.W*.5f, y = q.b - q.H*.62f; stitch(std::fabs(y + .010f*std::cos(x*40.f)), x, m, cThread); };
        placed(w, pk, Vec3(0,0,.002f), Vec3(.068f,.072f,.0025f), .006f, 63-32, .002f);
    }
}

// ------------------------------------------------------- socks and shoes ---
static void shoes() {
    for (int i = 0; i < 2; ++i) {
        With k; G.group = gBoot; G.w = wBoot(i); const Loft& L = LShoe[i]; float x = L.n[0].c.x;
        // sock, ribbed, under the jeans
        { With q; Paint kn = knit(Vec3(.62f,.62f,.60f), .0022f); G.paint = [=](const S& s, M& m) { kn(s, m); rib(s, m, .0026f); };
          addLoft(L, 0, L.tOfY(.098f), .006f, [](float, float) { return -.004f; }); }
        // upper: off-white leather, grey suede toe and heel, a green tab
        float t0 = L.tOfY(.104f);
        Paint lea = [=](const S& s, M& m) {
            float g = worley(s.P*900.f), n = fbm(s.P*30.f, 4); m.c = Vec3(.84f,.82f,.76f)*(1 + .05f*n); m.r = .48f + .1f*n; m.h = .00006f*sst(0,.3f,g) + .0001f*noise(s.P*200.f);
            float crease = std::exp(-sq((s.P.z - .085f)/.012f))*sst(.06f,.09f,s.P.y); m.h -= .0006f*crease*foldWave(s.P, Vec3(1,.2f,.2f), .010f, 3, .8f);
            m.c = lerp(m.c, Vec3(.62f,.58f,.50f), .35f*dirtAt(s.P)*sst(-.2f, .3f, n));
        };
        Paint sue = suede(Vec3(.58f,.58f,.56f));
        G.paint = [=](const S& s, M& m) {
            float y = s.P.y, z = s.P.z, front = std::fabs(s.u-.5f);
            bool toe = z > .132f - .30f*sq(s.P.x - x)/.05f, heel = z < -.035f + .25f*(y-.04f), eye = front < .14f && y > .075f && z < .135f;
            lea(s, m); if (eye || heel) { sue(s, m); m.c = lerp(m.c, Vec3(.80f,.79f,.75f), .55f); } if (toe) m.c = m.c*.97f;
            float tc = z - (.132f - .30f*sq(s.P.x - x)/.05f); seam(tc, m); stitch(tc-.004f, s.a, m, Vec3(.80f,.78f,.72f));
            float hc = z - (-.035f + .25f*(y-.04f)); seam(hc, m); stitch(hc+.004f, s.b, m, Vec3(.80f,.78f,.72f));
            if (front < .16f && y > .07f) { float e = (front - .14f)*s.W; seam(e, m, .0008f); stitch(e+.003f, s.b, m, Vec3(.80f,.78f,.72f)); }
            // perforations on the toe box
            if (z > .095f && z < .130f && front < .30f && y < .09f) { float px = fr(s.a/.0055f) - .5f, py = fr(s.b/.0055f + (std::fmod(std::floor(s.a/.0055f), 2.f))*.5f) - .5f; float hole = 1 - sst(.16f, .26f, std::sqrt(px*px+py*py)); m.h -= .0006f*hole; m.c = m.c*(1 - .55f*hole); }
            // the brand on the heel side, embossed
            if (front > .30f && front < .45f && y > .055f && y < .085f && z < .02f && z > -.06f) { float zt = s.P.x > x ? -z : z; float t = textC("MERIDIAN", (zt + .022f), y - .069f, .011f, .16f, .0006f); m.h -= .00025f*t; m.c = m.c*(1 - .10f*t); }
            m.c = lerp(m.c, Vec3(.25f,.22f,.18f), .35f*sst(.035f,.02f,y));
        };
        addLoft(L, t0, 1, .0060f, nullptr);
        // padded collar round the opening, heel tab
        { With q; G.paint = sue; std::vector<Vec3> p, o; for (int a = 0; a < 32; ++a) { float u = a/32.f; p.push_back(L.P(u, t0) + L.N(u, t0)*.002f + Vec3(0, .002f, 0)); o.push_back(L.N(u, t0)); } addSweep(p, o, .006f, .0055f, true, .006f); }
        placed(L.wrap(.0f, .098f, .004f), [](const S& s, M& m) { m.c = Vec3(.16f,.36f,.24f)*(1+.1f*noise(s.P*600.f)); m.r = .55f; float e = std::min(std::min(s.a,s.W-s.a),std::min(s.b,s.H-s.b)); stitch(e-.002f, s.a+s.b, m, Vec3(.85f,.83f,.78f)); }, Vec3(0,.006f,.002f), Vec3(.012f,.016f,.002f), .0018f);
        // tongue and laces
        { With q; G.paint = sue; placed(L.wrap(.5f, .098f, .006f), sue, Vec3(0,.006f,.0f), Vec3(.026f,.016f,.004f), .004f, 63-32, .002f); }
        Paint lace = [](const S& q, M& m) { float a = fr(q.a/.0020f+q.b/.004f); m.c = Vec3(.86f,.85f,.82f)*(.80f+.25f*a); m.r = .85f; m.h = .0004f*std::sin(a*kPi); };
        std::vector<float> ts; float tl = L.tOfY(.092f); for (int j = 0; j < 5; ++j) ts.push_back(lerpf(tl, .60f, j/4.f));
        auto sp = [&](float du, float t, float o) { return L.P(.5f+du,t) + L.N(.5f+du,t)*o; };
        for (size_t j = 0; j < ts.size(); ++j) {
            float w = .070f;
            { With kk; G.paint = steel(Vec3(.75f,.74f,.70f), .35f); for (float sg : {-1.f,1.f}) { Vec3 p = sp(sg*w,ts[j],.0005f), n = L.N(.5f+sg*w,ts[j]); Vec3 tx = normalize(cross(n,Vec3(0,1,.2f))), ty = cross(n,tx); G.warp = frame(p,tx,ty,n); addLathe({{0,.0042f},{.0015f,.0040f},{.0022f,.0030f},{.0018f,.0018f},{.0004f,.0016f}},10); } }
            G.paint = lace; Vec3 a0 = sp(-w,ts[j],.0028f), a1 = sp(w,ts[j],.0028f);
            addCable({a0, sp(-w*.5f,ts[j],.0050f), sp(0,ts[j],.0058f), sp(w*.5f,ts[j],.0050f), a1}, .0019f, .006f);
        }
        { With q; G.paint = lace; Vec3 a = sp(0, ts[0], .006f); float s = i ? 1.f : -1.f;
          addCable({a, a + Vec3(s*.012f, .004f, .006f), a + Vec3(s*.024f, -.006f, .010f), a + Vec3(s*.030f, -.030f, .008f)}, .0019f, .005f);
          addCable({a, a + Vec3(-s*.010f, .003f, .007f), a + Vec3(-s*.018f, -.010f, .012f), a + Vec3(-s*.016f, -.034f, .012f)}, .0019f, .005f); }
        // cupsole: white rubber with a groove round it, grey tread under
        std::vector<P2> ft = { {-.027f,-.074f,.030f},{.027f,-.074f,.030f},{.037f,-.02f,.03f},{.035f,.04f,.05f},{.050f,.10f,.05f},{.053f,.14f,.04f},{.034f,.190f,.034f},{-.026f,.195f,.030f},{-.047f,.148f,.04f},{-.048f,.10f,.05f},{-.038f,.04f,.05f},{-.037f,-.02f,.03f} };
        if (i) for (P2& p : ft) p.x = -p.x;
        auto fl = [&](float y) { return [=](const Vec3& p) { float toe = sst(.13f,.21f,p.y); return Vec3(x+p.x, y+p.z+toe*.012f, p.y); }; };
        { With kk; G.warp = fl(.021f); Paint wr = rubber(Vec3(.88f,.87f,.84f));
          G.paint = [=](const S& s, M& m) { wr(s, m); m.r = .62f; if (s.H > .015f) { float g = std::exp(-sq((s.P.y - .024f)/.0012f)); m.h -= .0008f*g; m.ao *= 1 - .4f*g; } m.c = lerp(m.c, Vec3(.40f,.37f,.32f), .5f*sst(.012f,.002f,s.P.y)); };
          addExtrude(ft, .0145f, .004f); }
        { With kk; G.warp = fl(.0045f); Paint ou = rubber(Vec3(.42f,.42f,.41f));
          G.paint = [=](const S& s, M& m) { ou(s,m); if (s.H < .02f) { float g = fr(s.a/.006f + .3f*std::sin(s.b*60.f)); float gr = sst(.40f,.30f,std::fabs(g-.5f)); m.h -= .0012f*(1-gr); m.ao *= .7f+.3f*gr; } };
          for (P2& p : ft) { p.x *= .985f; p.y *= .99f; } addExtrude(ft, .0040f, .0012f); }
    }
}

// ----------------------------------------------------------------- gloves ---
// The soldier's glove without its armour: knit all over, the fingers curled.
static void gloves() {
    for (int i = 0; i < 2; ++i) {
        float s = i ? 1.f : -1.f; With k; G.group = i ? gAR : gAL; G.w = chain({{RIG.lowerarm[i],0,0},{RIG.hand[i],.922f,.022f}},true); G.gstep = .009f;
        Vec3 H = RIG.skel.bindWorldPos[RIG.hand[i]]; Paint kn = knit(cGlove, .0021f);
        Warp base = frame(H, Vec3(s,0,0), Vec3(0,1,0), Vec3(0,0,1));
        G.paint = [=](const S& q, M& m) { kn(q, m); if (q.P.y > H.y + .02f) rib(q, m, .0024f); }; G.warp = base;
        Loft wr({ {Vec3(0,.085f,0),.041f,.044f,1,0},{Vec3(0,.045f,0),.038f,.041f,1,0},{Vec3(0,.015f,0),.031f,.037f,1,0},{Vec3(.002f,-.02f,.002f),.026f,.040f,.9f,0},{Vec3(.004f,-.055f,.002f),.023f,.046f,.85f,0},{Vec3(.004f,-.085f,.001f),.020f,.047f,.82f,0},{Vec3(0,-.102f,0),.015f,.044f,.82f,0},{Vec3(-.003f,-.110f,0),.005f,.030f,1,0} });
        addLoft(wr, 0, 1, .006f, nullptr);
        G.paint = kn;
        float bx = .036f, by = -.083f;
        for (int f = 0; f < 4; ++f) {
            float z = .033f - .0220f*f, rad = f == 3 ? .0090f : .0104f, rr = .027f + (f==1?.002f:0) - (f==3?.003f:0);
            std::vector<Vec3> pts; Vec3 c(-bx+.004f, by-.004f, z);
            pts.push_back(Vec3(.004f,by-.004f,z));
            for (int a = 0; a <= 6; ++a) { float an = lerpf(.35f*kPi*-.5f, -1.42f*kPi, a/6.f); float r2 = rr*(a==0?1.12f:1.f); pts.push_back(Vec3(c.x + std::cos(an)*r2, c.y + std::sin(an)*r2, z*(1-.02f*a))); }
            G.warp = base; addCable(pts, rad, .0045f);
            { With q; G.warp = comp(base, at(pts.back())); addLathe({{-rad*.95f,.0005f},{-rad*.75f,rad*.66f},{-rad*.25f,rad*.96f},{rad*.25f,rad*.96f},{rad*.75f,rad*.66f},{rad*.95f,.0005f}},12); }
            { With q; G.warp = comp(base, at(pts[0])); addLathe({{-rad*1.0f,.0005f},{-rad*.75f,rad*.7f},{0,rad*1.05f},{rad*.75f,rad*.7f},{rad*1.0f,.0005f}},12); }
        }
        { With q; G.warp = base; std::vector<Vec3> t = { Vec3(-.004f,-.022f,.030f), Vec3(-.016f,-.040f,.046f), Vec3(-.034f,-.056f,.050f), Vec3(-.054f,-.068f,.046f), Vec3(-.068f,-.080f,.040f) };
          addCable(t, .0115f, .005f); G.warp = comp(base, at(t.back())); float rad = .0115f; addLathe({{-rad*.95f,.0005f},{-rad*.75f,rad*.66f},{-rad*.25f,rad*.96f},{rad*.25f,rad*.96f},{rad*.75f,rad*.66f},{rad*.95f,.0005f}},12);
          G.warp = comp(base, at(t[0])); rad = .013f; addLathe({{-rad*1.0f,.0005f},{-rad*.75f,rad*.7f},{0,rad*1.05f},{rad*.75f,rad*.7f},{rad*1.0f,.0005f}},12); }
    }
}

// ------------------------------------------------------------- preview pose ---
// 0 walking, 1 standing at ease.
static void setPose(Pose& p, int kind) {
    const Skeleton& sk = RIG.skel; p.init(sk); p.resetToBind(sk); p.computeWorld(sk);
    bool walk = kind == 0;
    p.localPos[RIG.pelvis] = sk.bones[RIG.pelvis].bindLocalPos + Vec3(0, walk ? -.030f : -.008f, 0);
    p.localRot[RIG.pelvis] = Quat::rotY(walk ? .08f : -.06f);
    p.localRot[RIG.spine2] = Quat::rotY(walk ? -.06f : .02f); p.localRot[RIG.chest] = Quat::rotY(walk ? -.06f : .03f) * Quat::rotX(.02f);
    p.localRot[RIG.neck] = Quat::rotX(-.04f); p.localRot[RIG.head] = Quat::rotY(walk ? .05f : -.10f) * Quat::rotX(-.03f); p.computeWorld(sk);
    auto leg = [&](int i, Vec3 ankle, float pitch, float yaw, float toe) {
        solveTwoBoneIK(p, sk, RIG.thigh[i], RIG.calf[i], ankle, Vec3(i ? .12f : -.12f,0,1), RIG.thighLen, RIG.calfLen, 1); p.computeWorld(sk);
        p.setWorldRot(sk, RIG.foot[i], Quat::rotY(yaw)*Quat::rotX(pitch)); p.localRot[RIG.toe[i]] = Quat::rotX(toe); p.computeWorld(sk); };
    if (walk) { leg(0, Vec3(-.090f,.100f,.300f), -.22f, -.06f, 0); leg(1, Vec3(.095f,.180f,-.300f), .62f, .08f, -.45f); }
    else      { leg(0, Vec3(-.120f,.088f,.050f), 0, -.14f, 0); leg(1, Vec3(.125f,.088f,-.040f), 0, .18f, 0); }
    for (int i = 0; i < 2; ++i) {   // arms swing against the legs
        float s = i ? 1.f : -1.f, sw = walk ? (i ? .30f : -.26f) : .02f;
        p.setWorldRot(sk, RIG.upperarm[i], boneLook(normalize(Vec3(s*.10f, -1, sw)), Vec3(0,0,1))); p.computeWorld(sk);
        p.setWorldRot(sk, RIG.lowerarm[i], boneLook(normalize(Vec3(s*.05f, -1, sw + (walk ? .30f : .16f))), Vec3(0,0,1))); p.computeWorld(sk);
    }
}

// ----------------------------------------------------------------- recipe ---
static Recipe civilian() {
    Recipe r; r.name = "civilian";
    r.setup = [] {
        RIG.build(); makeLofts();
        int face = iparam("face", 2, 0, 11, "лицо (0..7 молодые, 8..11 старше)");
        pp::FaceP f = pp::archetype(0, face); SK = pp::Skull(); SK.init(f); SK.R = SK.rows(); pp::buildHead(SK, 0, HEAD);
        cSkin = skinOf(f.tone); cHair = f.tone == 0 ? Vec3(.24f,.17f,.12f) : Vec3(.15f,.12f,.10f);
        cShirt = Vec3(param("shirt_r", .25f, 0, 1), param("shirt_g", .31f, 0, 1), param("shirt_b", .26f, 0, 1));
        cDenim = Vec3(.15f,.20f,.33f); cPrint = Vec3(.86f,.84f,.77f);
        for (int i = 0; i < 2; ++i) {   // jeans: the leg's loft, long enough to sit on the shoe
            std::vector<LN> n; for (const LN& q : LLeg[i].n) if (q.c.y >= .21f) n.push_back(q);
            float x = n.back().c.x; n.push_back({Vec3(x,.168f,-.012f),.086f,.093f,1,0}); n.push_back({Vec3(x,.136f,-.016f),.087f,.096f,1,0});
            for (LN& q : n) { float k = lerpf(1.f, .87f, sst(.82f, .58f, q.c.y)); q.rx *= k; q.rz *= k; }       // a straight cut, not combat trousers
            LJean[i] = Loft(n);
            std::vector<LN> a = LArm[i].n; for (LN& q : a) { float k = lerpf(.90f, 1.f, sst(1.08f, .98f, q.c.y)); q.rx *= k; q.rz *= k; } LSleeve[i] = Loft(a);
            std::vector<LN> b = LBoot[i].n; for (LN& q : b) if (q.tilt > .3f) { float k = .80f; q.c.y -= (1-k)*q.rz*.9f; q.rz *= k; q.rx *= .97f; } LShoe[i] = Loft(b);
        }
    };
    r.build = [] { head(); sweatshirt(); jeans(); shoes(); gloves(); };
    r.ao.sees = [](int g) { switch (g) { case gT: return gT|gH; case gH: return gH|gT; case gAL: return (int)gAL; case gAR: return (int)gAR; case gLL: return gLL|gT|gBoot; case gLR: return gLR|gT|gBoot; case gBoot: return gBoot|gLL|gLR; default: return g; } };
    r.ao.radius = [](const Piece& P) { return P.group == gH ? .05f : .14f; };
    r.atlases = { {4096, 2048, "tex_civilian", "civilian"} };
    r.meshFile = "civilian.mesh"; r.partNames = { "body" };
    r.view.title = "civilian"; r.view.poses = 2;
    r.view.pose = [](int k, ViewPose& vp) { Pose p; setPose(p, k); p.skinningMatrices(RIG.skel, vp.bones); };
    r.view.shots = { {"c0_front",1,-.40f,.05f,5.0f,.92f,22}, {"c1_side",1,1.45f,.05f,5.0f,.92f,22}, {"c2_back",1,2.75f,.06f,5.0f,.92f,22},
                     {"c3_face",1,-.30f,.02f,1.0f,1.66f,18}, {"c4_face_side",1,1.05f,.02f,1.0f,1.66f,18}, {"c5_torso",1,-.25f,.05f,2.4f,1.30f,20},
                     {"c6_shoes",1,-.70f,.15f,1.9f,.12f,20}, {"c7_walk",0,-.55f,.05f,5.0f,.92f,22}, {"c8_jeans_back",1,2.95f,.04f,2.6f,.62f,20} };
    return r;
}
FORGE_MAIN(civilian)
