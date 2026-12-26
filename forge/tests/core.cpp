// core_test.cpp - every part of the forge core, checked with printed numbers.
// Build: forge\build.bat tests   Run: build\forge\forge_test_core.exe (from any folder;
// it writes its scratch files into the current one and deletes them).
#include <cstdarg>
#include <direct.h>
#include "../core/forge.h"
#include "../core/field.h"
#include "../core/charts.h"
#include "../core/image.h"
#include "../core/thing.h"
#include "../../src/render/Png.h"

static int fails = 0, checks = 0;
static void check(bool ok, const char* what, const char* fmt = "", ...) {
    ++checks; char b[512]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    printf("  [%s] %s %s\n", ok ? " ok " : "FAIL", what, b); if (!ok) ++fails;
}
// sign of (winding normal . vertex normal) over all triangles of the pieces from `first` on: +1, -1 or 0 (mixed)
static int windingSign(size_t first) {
    int pos = 0, neg = 0;
    for (size_t k = first; k < PCS.size(); ++k) { const Piece& P = PCS[k];
        for (size_t i = 0; i+2 < P.ix.size(); i += 3) { const Vtx &a = P.v[P.ix[i]], &b = P.v[P.ix[i+1]], &c = P.v[P.ix[i+2]];
            Vec3 g = cross(b.p-a.p, c.p-a.p); if (lengthSq(g) < 1e-16f) continue; (dot(g, a.n+b.n+c.n) > 0 ? pos : neg)++; } }
    return neg == 0 && pos ? 1 : pos == 0 && neg ? -1 : 0;
}
static double piecesArea(size_t first) { double s = 0; for (size_t k = first; k < PCS.size(); ++k) { const Piece& P = PCS[k]; for (size_t i = 0; i+2 < P.ix.size(); i += 3) s += .5*length(cross(P.v[P.ix[i+1]].p-P.v[P.ix[i]].p, P.v[P.ix[i+2]].p-P.v[P.ix[i]].p)); } return s; }

static void testNoise() {
    printf("noise\n");
    float lo = 1e9f, hi = -1e9f; bool same = true;
    for (int i = 0; i < 20000; ++i) { Vec3 p(i*.37f, i*.11f, i*.05f); float n = noise(p); lo = std::min(lo,n); hi = std::max(hi,n); same = same && n == noise(p); }
    check(same, "noise is deterministic"); check(lo > -1.01f && hi < 1.01f && hi-lo > 1.f, "noise range", "%.3f..%.3f", lo, hi);
    float worst = 0; for (int i = 0; i < 2000; ++i) { float u = fr(i*.0137f), v = fr(i*.0291f); worst = std::max(worst, std::fabs(fbmTile(u, v, 8, 4, 3) - fbmTile(u+1, v+1, 8, 4, 3))); }
    check(worst < 1e-4f, "fbmTile repeats over one tile", "max diff %.2e", worst);
}

static int boxSign = 0;
static void testPrimitives() {
    printf("primitives\n");
    resetBuild(); LOD = 0; ROT0.clear(); G.paint = flat(Vec3(.5f,.5f,.5f), .5f);
    addBox(Vec3(.2f,.1f,.05f), 0);
    check(PCS.size() == 6, "box makes 6 pieces", "%zu", PCS.size());
    double a = piecesArea(0), want = 8*(.2*.1+.2*.05+.1*.05);
    check(std::fabs(a-want)/want < 1e-3, "sharp box area", "%.5f vs %.5f m^2", a, want);
    boxSign = windingSign(0); check(boxSign != 0, "box winding agrees with its normals", "sign %+d", boxSign);
    size_t n0 = PCS.size(); addBox(Vec3(.2f,.1f,.05f), .02f); check(windingSign(n0) == boxSign, "rounded box winding", "sign %+d", windingSign(n0));
    n0 = PCS.size(); addLathe({{0,0},{0,.03f},{.05f,.03f},{.05f,0}}, 16); check(windingSign(n0) == boxSign, "lathe winding", "sign %+d", windingSign(n0));
    n0 = PCS.size(); addExtrude({{-.05f,-.03f,.005f},{.05f,-.03f,.005f},{.05f,.03f,.005f},{-.05f,.03f,.005f}}, .01f, .002f);
    check(windingSign(n0) == boxSign, "extrude winding", "sign %+d", windingSign(n0));
    // flips
    { Piece& P = PCS.back(); auto geo = [&] { return cross(P.v[P.ix[1]].p-P.v[P.ix[0]].p, P.v[P.ix[2]].p-P.v[P.ix[0]].p); };
      Vec3 g0 = geo(), n0 = P.v[0].n; flipPiece(P); Vec3 g1 = geo(), n1 = P.v[0].n; int after = windingSign(PCS.size()-1);
      check(dot(g0,g1) < 0 && dot(n0,n1) < 0 && after == boxSign, "flipPiece turns winding and normals together", "still agree: %+d", after); flipPiece(P); }
    { addBox(Vec3(.1f,.1f,.1f), 0, 1); bool f1 = faceOutward(Vec3(1,0,0)); bool f2 = faceOutward(Vec3(-1,0,0)); check(!f1 && f2, "faceOutward flips only when facing away", "%d %d", f1, f2); }
    // unwrap: the box's +z face is W x H in metres
    resetBuild(); addBox(Vec3(.2f,.1f,.05f), 0, 16); const Piece& P = PCS[0];
    check(std::fabs(P.W-.4f) < 1e-5f && std::fabs(P.H-.2f) < 1e-5f, "unwrap size in metres", "%.3f x %.3f", P.W, P.H);
}

static void testAO() {
    printf("ambient occlusion\n");
    resetBuild(); LOD = 0; ROT0.clear(); G.paint = flat(Vec3(.5f,.5f,.5f), .5f);
    { With k; G.warp = at(Vec3(0,-.01f,0)); addBox(Vec3(1,.01f,1), 0); }        // ground slab
    size_t cube = PCS.size(); { With k; G.warp = at(Vec3(0,.1f,0)); addBox(Vec3(.1f,.1f,.1f), 0); }
    AoOptions o; o.rays = 96; o.radius = [](const Piece&) { return .3f; }; double t0 = forge::now(); bakeAO(o); double dt = forge::now()-t0;
    // ground top face: texels near the cube are darker than far ones
    const Piece& top = PCS[2]; float nearAo = 1, farAo = 0;
    for (const Vtx& v : top.v) { float d = std::max(std::fabs(v.p.x), std::fabs(v.p.z)); if (d < .12f) nearAo = std::min(nearAo, v.ao); if (d > .8f) farAo = std::max(farAo, v.ao); }
    float cubeTop = 0; for (const Vtx& v : PCS[cube+2].v) cubeTop = std::max(cubeTop, v.ao);
    check(nearAo < .75f && farAo > .97f, "ground darkens next to the cube", "near %.2f far %.2f", nearAo, farAo);
    check(cubeTop > .97f, "open top face stays lit", "%.2f (%.2fs)", cubeTop, dt);
}

static void testAtlas() {
    printf("atlas\n");
    resetBuild(); LOD = 0; ROT0.clear();
    G.paint = [](const S& s, M& m) { m.c = Vec3(s.u, s.v, .5f); m.r = .3f; m.m = 1; m.h = .0005f*std::sin(s.a*200); };
    for (int i = 0; i < 40; ++i) { With k; G.warp = at(Vec3(i*.3f,0,0)); addBox(Vec3(.05f+.01f*(i%7), .03f+.005f*(i%5), .02f), .004f); }
    double t0 = forge::now(); bakeAtlas(0, 1024); double dt = forge::now()-t0;
    const Atlas& A = AT[0]; bool inside = true, overlap = false; std::vector<uint8_t> used((size_t)A.N*A.N, 0);
    for (const Piece& P : PCS) { if (P.px < 0 || P.py < 0 || P.px+P.pw > A.N || P.py+P.ph > A.N) inside = false;
        for (int y = P.py; y < P.py+P.ph && inside; ++y) for (int x = P.px; x < P.px+P.pw; ++x) { uint8_t& u = used[(size_t)y*A.N+x]; if (u) overlap = true; u = 1; } }
    check(inside && !overlap, "rectangles inside the atlas, none overlap");
    check(A.fill > .55f, "atlas fill", "%.2f at %.0f px/m", A.fill, A.ppm);
    // a texel in the middle of a piece carries its paint
    const Piece& P = PCS[3]; int cx = P.px+P.pw/2, cy = P.py+P.ph/2; size_t q = (size_t)cy*A.N+cx;
    check(A.ok[q] && std::fabs(A.r[q]-.3f) < .02f && A.m[q] > .98f, "paint lands in its rectangle", "rough %.2f metal %.2f", A.r[q], A.m[q]);
    float nz = 0; for (size_t k = 0; k < A.nx.size(); ++k) nz = std::max(nz, std::fabs(A.nx[k])); check(nz > .05f, "height becomes normal map slope", "max |nx| %.2f", nz);
    check(dt < 3, "bake time 1024 with 240 pieces", "%.2fs", dt);
}

static void testPng() {
    printf("png\n");
    Image im(37, 23, 3); for (int y = 0; y < im.h; ++y) for (int x = 0; x < im.w; ++x) { uint8_t* p = im.at(x,y); p[0] = (uint8_t)(x*7); p[1] = (uint8_t)(y*11); p[2] = (uint8_t)(x*y); }
    bool w = writePng("ct_tmp.png", im); PngImage d; std::string e; bool r = loadPng("ct_tmp.png", d, e);
    bool same = r && d.width == im.w && d.height == im.h; for (int y = 0; same && y < im.h; ++y) for (int x = 0; x < im.w; ++x) for (int c = 0; c < 3; ++c) same = same && d.rgba[((size_t)y*im.w+x)*4+c] == im.at(x,y)[c];
    check(w && same, "engine decoder reads back the forge's png exactly", "%s", e.c_str()); remove("ct_tmp.png");
}

static void testMeshFile() {
    printf("mesh file\n");
    LOD = 0; ROT0.clear(); auto build = [] { resetBuild(); G.paint = flat(Vec3(.5f,.5f,.5f), .5f); G.w = rigid(0); addBox(Vec3(.2f,.1f,.05f), .02f); { With k; G.atlas = 1; G.warp = at(Vec3(.5f,0,0)); addLathe({{0,0},{0,.03f},{.1f,.03f},{.1f,0}}, 24); } };
    build(); bakeAO(AoOptions()); bakeAtlas(0, 256); bakeAtlas(1, 256);
    FILE* lg = nullptr; fopen_s(&lg, "ct_tmp.log", "w");
    bool w = writeMeshLevels("ct_tmp.mesh", 2, build, LodSpec(), lg, {"box", "lathe"}); fclose(lg); remove("ct_tmp.log");
    MeshFile mf; std::string e; bool r = readMesh("ct_tmp.mesh", 2, mf, e);
    check(w && r && mf.lods.size() == 3, "write and read 3 levels", "%s", e.c_str());
    if (r && mf.lods.size() == 3) {
        size_t t0 = mf.lods[0][0].ix.size()/3, t1 = mf.lods[1][0].ix.size()/3, t2 = mf.lods[2][0].ix.size()/3;
        check(t0 > t1 && t1 > t2 && t2 > 0, "levels get coarser", "%zu > %zu > %zu", t0, t1, t2);
        bool ok = true; for (auto& lv : mf.lods) for (auto& p : lv) for (uint32_t i : p.ix) ok = ok && i < p.v.size();
        check(ok, "every index points at a vertex");
        // level 0 file vertices equal a fresh collect
        LOD = 0; build(); bakeAtlas(0, 256); MeshPart again; collectPart(0, pieceRects(), again, 0);
        bool eq = again.v.size() == mf.lods[0][0].v.size() && !memcmp(again.v.data(), mf.lods[0][0].v.data(), again.v.size()*sizeof(MeshVertex));
        check(eq, "level 0 in the file is byte for byte what collectPart gives", "%zu verts", again.v.size());
    }
    remove("ct_tmp.mesh");
}

static void testText() {
    printf("text\n");
    float w1 = textWidth("FORGE", .1f), w2 = textWidth("FORGE FORGE", .1f);
    check(w1 > .2f && w2 > 2*w1, "stroke text width grows with the string", "%.3f %.3f m", w1, w2);
    float in = textD("O", 0, 0, .1f), probe = 1e9f; for (int i = 0; i < 50; ++i) probe = std::min(probe, std::fabs(textD("O", i*.002f, .05f, .1f)));
    (void)in; check(probe < .006f, "stroke distance reaches zero on a letter", "%.4f", probe);
    check(glyph('A', 2, 0) || glyph('A', 1, 1), "pixel font has A") ;
}

static void testField() {
    printf("field\n");
    const float R = .1f; Field sph = [&](const Vec3& p) { return sdSphere(p, R); };
    TriMesh m; double t0 = forge::now(); surfaceNets(sph, Vec3(-.12f,-.12f,-.12f), Vec3(.12f,.12f,.12f), .004f, m); double dt = forge::now()-t0;
    MeshStats s = meshStats(m); double A = 4*kPi*R*R, V = 4/3.*kPi*R*R*R;
    check(s.openEdges == 0 && s.nonManifold == 0 && s.euler == 2, "sphere is closed, Euler 2", "%zu tris open %zu nm %zu euler %d (%.3fs)", s.tris, s.openEdges, s.nonManifold, s.euler, dt);
    check(std::fabs(m.area()-A)/A < .01, "sphere area within 1%", "%.5f vs %.5f", m.area(), A);
    check(m.volume() > 0 && std::fabs(m.volume()-V)/V < .01, "sphere volume within 1%, outward", "%.6f vs %.6f", m.volume(), V);
    size_t before = m.tris(); DecOpt d; d.err = .0003f; d.maxEdge = .05f; decimate(&sph, m, d); MeshStats s2 = meshStats(m);
    float dev = 0; for (const FV& q : m.v) dev = std::max(dev, std::fabs(length(q.p)-R));
    check(m.tris() < before/3 && s2.openEdges == 0 && s2.euler == 2, "decimate keeps it closed", "%zu -> %zu tris", before, m.tris());
    check(dev < .0005f, "decimated vertices stay on the surface", "max %.5f m", dev);
    // clip by a plane: the half sphere has one border loop
    Field half = [](const Vec3& p) { return -p.y; };
    TriMesh c = clip(sph, m, half); auto loops = borderLoops(c);
    check(loops.size() == 1 && c.tris() > 0 && c.tris() < m.tris(), "clip leaves a half with one border loop", "%zu loops %zu tris", loops.size(), c.tris());
    TriMesh f = c; Flange fl; fl.r = .003f; fl.depth = .01f; flange(f, fl); MeshStats sf = meshStats(f, 1e-6f); Vec3 flo, fhi; f.bounds(flo, fhi);
    float inner = 1; for (size_t q = f.v.size()-loops[0].size(); q < f.v.size(); ++q) inner = std::min(inner, std::sqrt(f.v[q].p.x*f.v[q].p.x + f.v[q].p.z*f.v[q].p.z));
    check(f.tris() > c.tris() && sf.openEdges <= loops[0].size() && sf.nonManifold == 0 && std::fabs(flo.y+fl.r) < .0005f && inner < R-.009f, "flange rolls the border round by r, returns inward by depth",
          "%zu -> %zu tris, open %zu of %zu, lowest y %.4f, return at radius %.4f", c.tris(), f.tris(), sf.openEdges, loops[0].size(), flo.y, inner);
    // islands: a big and a small sphere; the small one goes
    Field two = [&](const Vec3& p) { return std::min(sdSphere(p, R), sdSphere(p-Vec3(.2f,0,0), .02f)); };
    TriMesh t; surfaceNets(two, Vec3(-.12f,-.12f,-.12f), Vec3(.24f,.12f,.12f), .004f, t); size_t tb = t.tris(); dropIslands(t, .01);
    Vec3 lo, hi; t.bounds(lo, hi); check(t.tris() < tb && hi.x < .11f, "dropIslands removes the small one", "%zu -> %zu, max x %.3f", tb, t.tris(), hi.x);
    // two balls a third of a grid step apart on the diagonal pass through the same cells: they stay two closed balls
    const Vec3 gap = normalize(Vec3(1,1,0))*(.05f + .0007f);
    Field near2 = [&](const Vec3& p) { return std::min(sdSphere(p-gap, .05f), sdSphere(p+gap, .05f)); };
    TriMesh b2; surfaceNets(near2, Vec3(-.12f,-.12f,-.06f), Vec3(.12f,.12f,.06f), .004f, b2); MeshStats s3 = meshStats(b2, 0);
    check(s3.openEdges == 0 && s3.nonManifold == 0 && s3.euler == 4, "two surfaces through one cell do not share a vertex", "open %zu nm %zu euler %d", s3.openEdges, s3.nonManifold, s3.euler);
    // the ball reaches the first grid layer on every low side of the box, without touching the box
    TriMesh b3; surfaceNets(sph, Vec3(-.103f,-.103f,-.103f), Vec3(.12f,.12f,.12f), .004f, b3); MeshStats s4 = meshStats(b3, 0);
    check(s4.openEdges == 0 && s4.euler == 2, "no hole where the surface is within a step of the box", "open %zu euler %d", s4.openEdges, s4.euler);
}

static void testProfiles() {
    printf("plane profiles\n");
    Curve2 c = curve2({{0,0},{.5f,0},{1,0}}, .02f, .04f);
    float mid = sdCurve2(c, .5f, .1f), end = sdCurve2(c, 1.1f, 0);
    check(std::fabs(mid-(.1f-.03f)) < 1e-4f && std::fabs(end-(.1f-.04f)) < 1e-4f, "curve2 distance with width blending along it", "%.5f %.5f", mid, end);
    // a bent curve has no bulge at its samples: the outline stays at its width
    std::vector<std::pair<float,float>> arc; for (int i = 0; i <= 64; ++i) { float a = i/64.f*kPi; arc.push_back({.3f*std::cos(a), .3f*std::sin(a)}); }
    Curve2 ca = curve2(arc, .02f, .02f, .003f); float worst = 0;
    for (int i = 1; i < 200; ++i) { float a = i/200.f*kPi; float d = sdCurve2(ca, .32f*std::cos(a), .32f*std::sin(a)); worst = std::max(worst, std::fabs(d)); }
    check(worst < .0015f, "a smooth arc keeps its width", "max error %.4f m", worst);
    check(boundCurve2(ca, 2, 2) <= sdCurve2(ca, 2, 2), "box bound never exceeds the distance");
    Sampled2 s; auto f = [&](float x, float y) { return sdCurve2(ca, x, y); }; double t0 = forge::now(); s.build(f, -.4f, -.1f, .4f, .4f, .001f); double dt = forge::now()-t0;
    float err = 0; int near = 0; for (int i = 0; i < 40000; ++i) { float x = -.38f + .76f*hf(i,1,1), y = -.08f + .46f*hf(i,2,1), e = f(x,y); if (std::fabs(e) > .005f) continue; ++near; err = std::max(err, std::fabs(s(x,y) - e)); }
    check(err < 2e-4f, "sampled profile matches the curve near its outline", "max %.5f m over %d points within 5 mm of the outline, built in %.3fs", err, near, dt);
    check(s(1.f, .1f) > .5f, "outside the grid the distance keeps growing", "%.3f", s(1.f, .1f));
    float e0 = sdExtrude(-.01f, 0, .02f, .005f), e1 = sdExtrude(-.01f, .03f, .02f, .005f);
    check(e0 < 0 && std::fabs(e1-.01f) < 1e-5f, "extrusion: inside, and 1 cm past the face", "%.4f %.4f", e0, e1);
}

static void testCharts() {
    printf("charts\n");
    const float R = .1f; Field sph = [&](const Vec3& p) { return sdSphere(p, R); };
    resetBuild(); LOD = 0; ROT0.clear(); G.paint = flat(Vec3(.5f,.5f,.5f), .5f);
    int n = addField(sph, Vec3(-.12f,-.12f,-.12f), Vec3(.12f,.12f,.12f), .004f);
    check(n == 6, "a sphere makes six charts, one per axis", "%d", n);
    check(windingSign(0) == boxSign, "field pieces wind like box pieces", "sign %+d (box %+d)", windingSign(0), boxSign);
    double A = piecesArea(0); check(std::fabs(A-4*kPi*R*R)/(4*kPi*R*R) < .01, "chart pieces keep the area", "%.5f", A);
    float worst = 0; for (const Piece& P : PCS) for (const Vtx& v : P.v) worst = std::max(worst, std::max(v.sx, v.sy));
    check(worst < 2.2f, "projection stretch is bounded", "max %.2f", worst);
    size_t pieces0 = PCS.size(), t0 = 0; for (const Piece& P : PCS) t0 += P.ix.size()/3;
    LOD = 1; resetBuild(); addField(sph, Vec3(-.12f,-.12f,-.12f), Vec3(.12f,.12f,.12f), .004f); size_t t1 = 0; for (const Piece& P : PCS) t1 += P.ix.size()/3;
    check(PCS.size() == pieces0 && t1 < t0, "level 1 keeps the charts, fewer triangles", "%zu pieces, %zu -> %zu tris", PCS.size(), t0, t1);
    LOD = 0; resetBuild(); ROT0.clear();
}

static void testThing() {
    printf("thing\n");
    THING = ThingData(); THING.name = "probe"; mass(23.5f); sound("wood");
    collideBox("wood", Vec3(0,.4f,0), Vec3(.9f,.03f,.2f), Quat::rotX(.1f)); collideCapsule("metal", Vec3(-.8f,.6f,-.2f), Vec3(-.8f,.6f,.2f), .02f);
    collideSphere("metal", Vec3(0,.2f,0), .1f); collideHull("metal", {Vec3(0,0,0), Vec3(.1f,0,0), Vec3(0,.1f,0), Vec3(0,0,.1f)});
    edgeLine(Vec3(-.9f,.44f,.22f), Vec3(.9f,.44f,.22f)); socket("seat_0", "seat", Vec3(-.5f,.44f,0)); action("sit", Vec3(-.5f,0,.5f), Vec3(0,0,1), .4f, "seat_0");
    bool w = writeThing("ct_tmp.thing", THING, {"mesh probe.mesh parts 1", "bounds -1 0 -1 1 1 1"});
    ThingData r; std::vector<std::string> extra; std::string e; bool ok = readThing("ct_tmp.thing", r, extra, e);
    bool eq = ok && r.name == "probe" && r.mass == 23.5f && r.sound == "wood" && r.collision.size() == 4 && r.edges.size() == 1 && r.sockets.size() == 1 && r.actions.size() == 1 && extra.size() == 2
        && std::fabs(r.collision[0].rot.x - Quat::rotX(.1f).x) < 1e-5f && r.collision[3].pts.size() == 4 && r.actions[0].socket == "seat_0" && r.collision[1].material == "metal";
    check(w && eq, "thing file round trip", "%s", e.c_str()); remove("ct_tmp.thing");
    check(checkThing(THING, Vec3(-1,0,-1), Vec3(1,1,1)).empty(), "good data passes the check");
    ThingData bad = THING; bad.actions[0].socket = "seat_9"; bad.actions[0].facing = Vec3(0,1,0); bad.mass = 0;
    check(checkThing(bad, Vec3(-1,0,-1), Vec3(1,1,1)).size() == 3, "check finds a missing socket, a facing up and no mass", "%zu", checkThing(bad, Vec3(-1,0,-1), Vec3(1,1,1)).size());
    ThingData out = THING; out.collision[2].a = Vec3(3,0,0); check(checkThing(out, Vec3(-1,0,-1), Vec3(1,1,1)).size() == 1, "check finds collision outside the bounds");
}

static const CheckLine* lineOf(const Report& r, const char* name) { for (const CheckLine& l : r.lines) if (l.name == name) return &l; return nullptr; }
static int levelOf(const Report& r, const char* name) { const CheckLine* l = lineOf(r, name); return l ? l->level : -9; }
static const char* textOf(const Report& r, const char* name) { const CheckLine* l = lineOf(r, name); return l ? l->text.c_str() : "(no line)"; }

static void testParams() {
    printf("knobs\n");
    resetParams(); std::vector<std::string> bad = setParams("-draft x -set len=2.4 -set slats=4.6 -set w=oops -set typo=1 -hi");
    float len = param("len", 1.86f, 1.2f, 2.0f); int slats = iparam("slats", 5, 3, 7); float wear = param("w", .5f, 0, 1); float dflt = param("other", .3f, 0, 1);
    check(bad.size() == 1 && bad[0] == "w=oops", "a value that is not a number is reported", "%zu bad", bad.size());
    check(len == 2.0f && slats == 5 && wear == .5f && dflt == .3f, "set values are clamped and rounded, the rest keep their defaults", "len %.2f slats %d w %.2f other %.2f", len, slats, wear, dflt);
    check(param("len", 9.f, 0, 10) == 2.0f, "the first declaration of a key holds for the run (every level of detail sees the same value)");
    std::vector<std::string> unused = unusedParams(); check(unused.size() == 1 && unused[0] == "typo", "a key the recipe never asked for is reported", "%zu: %s", unused.size(), unused.empty() ? "" : unused[0].c_str());
    const std::vector<Param>& ps = params(); check(ps.size() == 4 && ps[0].set && ps[1].set && !ps[3].set && ps[1].integer, "params() lists every knob in order with its state", "%zu", ps.size());
    resetParams(); check(param("len", 1.86f, 1.2f, 2.0f) == 1.86f && params().size() == 1, "resetParams forgets the run");
    resetParams();
}

static void testMeshCheck() {
    printf("mesh check\n");
    resetBuild(); LOD = 0; ROT0.clear(); G.paint = flat(Vec3(.5f,.5f,.5f), .5f);
    addBox(Vec3(.2f,.1f,.05f), 0);
    { Report r; checkMesh(r); check(levelOf(r, "mesh") == kOk && strstr(textOf(r, "mesh"), "(1 closed)"), "six face pieces weld into one closed part", "%s", textOf(r, "mesh")); }
    flipPiece(PCS[2]);
    { Report r; checkMesh(r); check(levelOf(r, "mesh") == kFail && strstr(textOf(r, "mesh"), "flipped edges 0") == nullptr, "one face turned the wrong way: flipped edges, FAIL", "%s", textOf(r, "mesh")); }
    for (size_t k = 0; k < PCS.size(); ++k) if (k != 2) flipPiece(PCS[k]);
    { Report r; checkMesh(r); check(levelOf(r, "mesh") == kFail && strstr(textOf(r, "mesh"), "inside out 1"), "the whole box turned: inside out, FAIL", "%s", textOf(r, "mesh")); }
    resetBuild(); addBox(Vec3(.2f,.1f,.05f), .02f);
    { Report r; checkMesh(r); check(levelOf(r, "mesh") == kOk, "the rounded box is closed too", "%s", textOf(r, "mesh")); }
    PCS[4].ix.resize(PCS[4].ix.size() - 6);      // two triangles out of one face
    { Report r; checkMesh(r); check(levelOf(r, "mesh") == kWarn && strstr(textOf(r, "mesh"), "holes 1"), "two triangles missing: a hole, warn", "%s", textOf(r, "mesh")); }
    resetBuild(); addBox(Vec3(.2f,.1f,.05f), .02f, 63 & ~(1 << 2));
    { Report r; checkMesh(r); check(levelOf(r, "mesh") == kOk, "a box left open on purpose (a whole face off) is no hole", "%s", textOf(r, "mesh")); }
}

static void testUnwrapCheck() {
    printf("unwrap and colour checks\n");
    resetBuild(); LOD = 0; ROT0.clear(); G.paint = flat(Vec3(.5f,.5f,.5f), .5f);
    for (int i = 0; i < 6; ++i) { With k; G.warp = at(Vec3(i*.4f,0,0)); addBox(Vec3(.1f,.08f,.06f), .01f); }
    bakeAtlas(0, 512);
    std::vector<std::vector<uint8_t>> cover = { coverage(0) };
    { Report r; checkUnwrap(r, 1, cover, {1024}); check(levelOf(r, "unwrap") == kOk && strstr(textOf(r, "unwrap"), "overlap 0.000%") && strstr(textOf(r, "unwrap"), "ships 1024"),
            "the packer's unwrap: no texel claimed twice (the fill rule gives shared edges to one side)", "%s", textOf(r, "unwrap")); }
    { Report r; checkColour(r, 1, cover); check(levelOf(r, "colour") == kOk, "mid grey is a real albedo", "%s", textOf(r, "colour")); }
    // fold the first piece's left half onto its right half
    Piece& P = PCS[0]; for (Vtx& q : P.v) { float& c = P.rot ? q.b : q.a, h = P.AW() * .5f; c = h + std::fabs(c - h); }
    cover[0] = coverage(0);
    { Report r; checkUnwrap(r, 1, cover, {1024}); check(levelOf(r, "unwrap") == kFail, "a folded piece: overlap, FAIL", "%s", textOf(r, "unwrap")); }
    resetBuild(); G.paint = flat(Vec3(.02f,.02f,.02f), .5f); addBox(Vec3(.1f,.08f,.06f), .01f); bakeAtlas(0, 256); cover = { coverage(0) };
    { Report r; checkColour(r, 1, cover); check(levelOf(r, "colour") == kWarn, "albedo 0.02 (darker than coal): warn", "%s", textOf(r, "colour")); }
    G.paint = flat(Vec3(.5f,.5f,.5f), .5f);
}

static void testSeamCheck() {
    printf("seam check\n");
    resetBuild(); LOD = 0; ROT0.clear(); G.paint = flat(Vec3(.45f,.40f,.35f), .6f); addBox(Vec3(.15f,.1f,.08f), .03f); bakeAtlas(0, 512);
    { Report r; checkSeams(r, 1); check(levelOf(r, "seams") == kOk, "one colour: nothing jumps across the seams", "%s", textOf(r, "seams")); }
    // colour from each piece's own unwrap: neighbours meet with different colours
    resetBuild(); G.paint = [](const S& s, M& m) { m.c = Vec3(s.a/s.W, s.b/s.H, .5f); m.r = .6f; }; addBox(Vec3(.15f,.1f,.08f), .03f); bakeAtlas(0, 512);
    { Report r; checkSeams(r, 1); check(levelOf(r, "seams") == kWarn, "colour that follows each piece's unwrap jumps across the rounded edges: warn", "%s", textOf(r, "seams")); }
    G.paint = flat(Vec3(.5f,.5f,.5f), .5f);
}

static Soup boxSoup(const Vec3& c, const Vec3& h) {
    Soup s; for (int k = 0; k < 8; ++k) s.p.push_back(Vec3(c.x + ((k&1) ? h.x : -h.x), c.y + ((k&2) ? h.y : -h.y), c.z + ((k&4) ? h.z : -h.z)));
    const uint32_t f[36] = {0,2,1, 1,2,3, 4,5,6, 5,7,6, 0,1,4, 1,5,4, 2,6,3, 3,6,7, 0,4,2, 2,4,6, 1,3,5, 3,7,5};
    s.ix.assign(f, f + 36); return s;
}
static Soup joined(const Soup& a, const Soup& b) { Soup s = a; uint32_t o = (uint32_t)s.p.size(); s.p.insert(s.p.end(), b.p.begin(), b.p.end()); for (uint32_t i : b.ix) s.ix.push_back(o + i); return s; }

static void testLodCheck() {
    printf("level of detail check\n");
    const float dist[3] = {0, 9, 30};
    Soup a = boxSoup(Vec3(0,.4f,0), Vec3(.4f,.4f,.3f)), arm = boxSoup(Vec3(.55f,.6f,0), Vec3(.15f,.04f,.04f)), whole = joined(a, arm), big = joined(a, boxSoup(Vec3(.6f,.5f,0), Vec3(.2f,.1f,.1f)));
    Soup shifted = whole; for (Vec3& p : shifted.p) p = p + Vec3(.0002f, .0002f, 0);
    { Report r; checkLods(r, {whole, shifted, shifted}, dist); check(levelOf(r, "lod") == kOk, "a level 0.2 mm off (a fiftieth of a pixel at 9 m) passes", "%s", textOf(r, "lod")); }
    { Report r; checkLods(r, {whole, a, a}, dist); check(levelOf(r, "lod") == kWarn, "a level that lost a thin arm (3% of the silhouette): warn", "%s", textOf(r, "lod")); }
    { Report r; checkLods(r, {big, a, a}, dist); check(levelOf(r, "lod") == kFail, "a level that lost a 40 x 20 cm block: FAIL", "%s", textOf(r, "lod")); }
    { Report r; checkLods(r, {whole}, dist); check(levelOf(r, "lod") == kNA, "one level: n/a"); }
}

static void testBudgetCheck() {
    printf("budget check\n");
    size_t tris[3] = {12000, 4000, 900};
    { Report r; checkBudget(r, Budget(), tris, 3, 4.0e6); check(levelOf(r, "budget") == kNA, "no budget set: n/a (budgets stay parameters for now)"); }
    { Budget b; b.tris[0] = 15000; b.tris[1] = 5000; b.texMB = 8; Report r; checkBudget(r, b, tris, 3, 4.0e6); check(levelOf(r, "budget") == kOk, "inside the budget", "%s", textOf(r, "budget")); }
    { Budget b; b.tris[0] = 10000; Report r; checkBudget(r, b, tris, 3, 4.0e6); check(levelOf(r, "budget") == kFail && strstr(textOf(r, "budget"), "OVER"), "over the budget: FAIL", "%s", textOf(r, "budget")); }
}

static void testDraftFile() {
    printf("draft file\n");
    Draft d; d.name = "probe"; d.atlases = 2; d.mapDirs = {"C:\\x\\tex_0", "C:\\x\\tex_1"}; d.stage = 1.5f; d.lo = Vec3(-1,0,-.5f); d.hi = Vec3(1,1.2f,.5f);
    DMesh m; for (int i = 0; i < 4; ++i) { DVtx v; v.p = Vec3(i*.1f, i*.2f, -i*.3f); v.n = Vec3(0,1,0); v.uv[0] = i*.25f; v.uv[1] = 1 - i*.25f; v.tan[0] = 127; v.tan[1] = 0; v.tan[2] = 0; v.tan[3] = -127; m.v.push_back(v); }
    m.ix = {0,1,2, 0,2,3};
    d.pose = { {m, m}, {m, DMesh()} }; d.lod = { {}, {m, m}, {m, m} }; d.lodDist[1] = 12; d.lodDist[2] = 40;
    ViewShot s; s.name = "front"; s.pose = 1; s.yaw = .3f; s.pitch = .1f; s.dist = 4; s.fy = .8f; s.fov = 25; s.fx = .1f; s.fz = -.2f; s.overlay = true; s.light = kNight; s.lod = 2; d.shots = {s};
    d.hasFocus = true; d.focus = Vec3(.1f,.9f,.2f); d.hasThing = true; THING = ThingData(); THING.name = "probe"; mass(12.5f); sound("metal"); socket("seat_0", "seat", Vec3(0,.4f,0)); d.thing = THING;
    d.notes = {"probe: 2 pieces", "times: run 0.10 s"}; d.report.add("mesh", kOk, "fine"); d.report.add("lod", kFail, "level 1 lost %d px", 42); d.report.add("tile", kNA, "later");
    resetParams(); setParams("-set a=3"); param("a", 1, 0, 5, "label a"); iparam("b", 2, 0, 4); d.params = params(); resetParams();
    Image t(5, 3, 3); for (size_t i = 0; i < t.px.size(); ++i) t.px[i] = (uint8_t)(i * 13); d.tiles = { {"unwrap", t} }; d.seconds = 1.25;
    std::string dir = "ct_draft"; bool w = writeDraft(dir, d); Draft r; std::string e; bool ok = readDraft(dir, r, e);
    bool eq = ok && r.name == d.name && r.atlases == 2 && r.mapDirs == d.mapDirs && r.stage == 1.5f && r.hi.y == 1.2f && r.pose.size() == 2 && r.pose[1].size() == 2 && r.pose[1][1].v.empty()
        && r.lod.size() == 3 && r.lod[2][1].ix == m.ix && r.lodDist[2] == 40 && r.shots.size() == 1 && r.shots[0].name == "front" && r.shots[0].light == kNight && r.shots[0].lod == 2 && r.shots[0].overlay
        && r.hasFocus && r.focus.y == .9f && r.hasThing && r.thing.mass == 12.5f && r.thing.sockets.size() == 1 && r.notes == d.notes && r.report.lines.size() == 3 && r.report.lines[1].level == kFail
        && r.report.lines[1].text == "level 1 lost 42 px" && r.params.size() == 2 && r.params[0].value == 3 && r.params[0].set && r.params[0].label == "label a" && r.params[1].integer
        && r.tiles.size() == 1 && r.tiles[0].im.px == t.px && r.seconds == 1.25;
    bool verts = ok && r.pose[0][0].v.size() == 4 && !memcmp(r.pose[0][0].v.data(), m.v.data(), 4 * sizeof(DVtx));
    check(w && eq && verts, "draft round trip: meshes, shots, data, notes, checks, knobs, tiles", "%s", e.c_str());
    // a cut file is refused, not read half
    FILE* f = nullptr; std::string bin = dir + "\\draft.bin"; long size = 0; if (!fopen_s(&f, bin.c_str(), "rb") && f) { fseek(f, 0, SEEK_END); size = ftell(f); fclose(f); }
    std::vector<char> all(size); if (!fopen_s(&f, bin.c_str(), "rb") && f) { fread(all.data(), 1, size, f); fclose(f); }
    if (!fopen_s(&f, bin.c_str(), "wb") && f) { fwrite(all.data(), 1, size / 2, f); fclose(f); }
    Draft r2; std::string e2; check(!readDraft(dir, r2, e2) && !e2.empty(), "a draft cut in half is refused", "%s", e2.c_str());
    remove(bin.c_str()); remove((dir + "\\thing.txt").c_str()); _rmdir(dir.c_str());
}

static void testShots() {
    printf("auto shots\n");
    Vec3 lo(-.9f,0,-.35f), hi(.9f,.85f,.32f); float asp = 1000.f/1061.f; auto shots = autoShots(lo, hi, asp);
    bool fit = true, tight = true; float worstUse = 1;
    for (const ViewShot& s : shots) { bool close = s.name == "close"; Vec3 f(s.fx,s.fy,s.fz), dir(std::sin(s.yaw)*std::cos(s.pitch),std::sin(s.pitch),std::cos(s.yaw)*std::cos(s.pitch)), eye = f+dir*s.dist;
        Vec3 fw = normalize(f-eye), rg = normalize(cross(Vec3(0,1,0),fw)), up = cross(fw,rg); float tv = std::tan(s.fov*.5f*DEG2RAD), use = 0;
        for (int k = 0; k < 8; ++k) { Vec3 q((k&1)?hi.x:lo.x,(k&2)?hi.y:lo.y,(k&4)?hi.z:lo.z), r = q-eye; float z = dot(r,fw), x = dot(r,rg)/(z*tv*asp), y = dot(r,up)/(z*tv); if (!close && (std::fabs(x) > 1 || std::fabs(y) > 1)) fit = false; use = std::max(use, std::max(std::fabs(x), std::fabs(y))); }
        worstUse = std::min(worstUse, use); if (use < .7f) tight = false; }
    bool noData = true; for (const ViewShot& s : shots) noData = noData && !s.overlay;
    check(shots.size() == 5 && noData, "five framing shots, none draws the data", "%zu", shots.size());
    check(fit, "every corner of the bounds is in every shot but the close-up"); check(tight, "the thing fills at least 70% of each frame", "least %.2f", worstUse);
    const float dist[3] = {0, 9, 30};
    auto all = sheetShots({}, lo, hi, asp, true, dist, 3, nullptr);
    std::string names; for (const ViewShot& s : all) names += s.name + " ";
    check(all.size() == 9 && all[5].light == kBacklit && all[6].light == kNight && all[7].dist >= 15 && all[7].lod == 1 && all[8].overlay, "sheet: five, then backlit, night, 15 m at level 1, data", "%s", names.c_str());
    auto noThing = sheetShots({}, lo, hi, asp, false, dist, 1, nullptr);
    check(noThing.size() == 8 && !noThing.back().overlay && noThing.back().lod == 0, "no gameplay data: no data shot; one level: the far shot keeps level 0", "%zu, %s", noThing.size(), noThing.back().name.c_str());
    std::vector<ViewShot> own(3, shots[0]); auto withOwn = sheetShots(own, lo, hi, asp, true, dist, 3, nullptr);
    check(withOwn.size() == 7, "a recipe's own shots replace the five", "%zu", withOwn.size());
}

int main() {
    double t0 = forge::now();
    testNoise(); testPrimitives(); testAO(); testAtlas(); testPng(); testMeshFile(); testText(); testField(); testProfiles(); testCharts(); testThing(); testShots();
    testParams(); testMeshCheck(); testUnwrapCheck(); testSeamCheck(); testLodCheck(); testBudgetCheck(); testDraftFile();
    printf("\n%d checks, %d failed, %.2fs\n", checks, fails, forge::now()-t0);
    return fails ? 1 : 0;
}
