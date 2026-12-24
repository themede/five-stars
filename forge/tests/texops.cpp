// forge\build.bat tests && build\forge\forge_test_texops.exe
// With `demo` it draws every operation on a small example instead and writes
// build\forge\look\texops\sheet.png: look at it after changing one.
#include "texops_demo.h"

static int failures = 0;
static void check(bool ok, const char* label, const char* fmt = "", double a = 0, double b = 0, double c = 0) {
    char t[256]; snprintf(t, sizeof t, fmt, a, b, c); printf("  [%s] %s  %s\n", ok ? " ok " : "FAIL", label, t); if (!ok) ++failures;
}
using tex::Map;
static Map shifted(const Map& m, int sx, int sy) { Map o(m.n, m.L); for (int y = 0; y < m.n; ++y) for (int x = 0; x < m.n; ++x) o.v[o.idx(x + sx, y + sy)] = m.px(x, y); return o; }
static float gap(const Map& a, const Map& b) { float d = 0; for (size_t i = 0; i < a.v.size(); ++i) d = std::max(d, std::fabs(a.v[i] - b.v[i])); return d; }
static float stddev(const Map& m) { const double a = tex::mean(m); double s = 0; for (float v : m.v) s += (v - a)*(v - a); return (float)std::sqrt(s/m.v.size()); }
// How much bigger the steps across the two edges of the tile are than the steps
// inside it: about 1 when it repeats without a seam.
static float seam(const Map& m) {
    double in = 0, across = 0; for (int y = 0; y < m.n; ++y) for (int x = 0; x < m.n; ++x) { const double d = sq(m.px(x,y) - m.px(x+1,y)), e = sq(m.px(x,y) - m.px(x,y+1)); in += d + e; if (x == m.n-1) across += d; if (y == m.n-1) across += e; }
    return in > 0 ? (float)std::sqrt(across/(2.0*m.n)/(in/(2.0*m.n*m.n))) : 1;
}
static Map grain(int n, float L, int cells, int seed) { return tex::make(n, L, [&](float u, float v) { return tex::fbm2(u, v, cells, cells, 4, seed); }); }
static float correlation(const Map& a, const Map& b) { const double ma = tex::mean(a), mb = tex::mean(b); double s = 0, p = 0, q = 0; for (size_t i = 0; i < a.v.size(); ++i) { s += (a.v[i]-ma)*(b.v[i]-mb); p += sq(a.v[i]-(float)ma); q += sq(b.v[i]-(float)mb); } return (float)(s/std::sqrt(std::max(p*q, 1e-30))); }
static Map halved(const Map& m) { Map o(m.n/2, m.L); for (int y = 0; y < o.n; ++y) for (int x = 0; x < o.n; ++x) o.v[o.idx(x,y)] = .25f*(m.px(2*x,2*y) + m.px(2*x+1,2*y) + m.px(2*x,2*y+1) + m.px(2*x+1,2*y+1)); return o; }

static void testNoise() {
    float was = 0, now = 0; for (int k = 0; k < 8; ++k) { was += stddev(tex::make(256, 1, [&](float u, float v) { return fbmTile(u, v, 8, 4, k + (k & 1)*.4f); })); now += stddev(grain(256, 1, 8, k)); }
    check(std::fabs(now/was - 1) < .08f, "fbm2 is as strong as fbmTile", "%.3f against %.3f", now/8, was/8); const Map b = grain(512, 1, 8, 3);
    check(seam(b) < 1.3f, "fbm2 tiles", "seam %.2f", seam(b));
    const Map g = tex::make(256, 1, [](float u, float v) { return tex::fbm2(u, v, 40, 4, 1, 5); }); double gx = 0, gy = 0;
    for (int y = 0; y < 256; ++y) for (int x = 0; x < 256; ++x) { gx += sq(g.px(x+1,y) - g.px(x,y)); gy += sq(g.px(x,y+1) - g.px(x,y)); }
    check(std::sqrt(gx/gy) > 7 && std::sqrt(gx/gy) < 13, "grain ten times longer along v", "%.1f", std::sqrt(gx/gy));
    // 4 x 10 plates of a 2 m tile without jitter: borders every 50 cm and every 20 cm
    const tex::Cell p = tex::cells(.26f, .05f, 4, 10, 2, 0, 1), q = tex::cells(.125f, .101f, 4, 10, 2, 0, 1);
    check(std::fabs(p.edge - .02f) < 1e-4f && p.side > .99f && p.i == 1 && std::fabs(q.edge - .002f) < 1e-4f && q.side < .01f, "cells: metres to the border", "%.4f and %.4f", p.edge, q.edge);
    const Map e = tex::make(256, 1, [](float u, float v) { return tex::cells(u, v, 7, 5, 1, 1, 9).edge; }); check(seam(e) < 1.3f, "cells tile", "seam %.2f", seam(e));
    // the distance to a border can never change faster than one walks
    const Map st = tex::make(512, 1, [](float u, float v) { return tex::cells(u, v, 12, 5, 1, .8f, 1).edge; }); float jump = 0; for (int y = 0; y < 512; ++y) for (int x = 0; x < 512; ++x) jump = std::max(jump, std::max(std::fabs(st.px(x+1,y) - st.px(x,y)), std::fabs(st.px(x,y+1) - st.px(x,y))));
    check(jump*512 < 1.02f, "stretched cells have no breaks", "%.3f", jump*512);
}
static void testFilters() {
    bool wide = true; double worst = 0;
    for (float r : { .4f, .9f, 2.f, 7.3f, 25.f }) { Map m(256, 256, 0); m.v[m.idx(3, 250)] = 1; const Map b = tex::blur(m, r); double s = 0, w = 0;
        for (int y = 0; y < 256; ++y) for (int x = 0; x < 256; ++x) { const int d = ((x - 3 + 128) & 255) - 128; s += (double)d*d*b.px(x,y); w += b.px(x,y); }
        const double got = std::sqrt(s/w); worst = std::max(worst, std::fabs(got/r - 1) + std::fabs(w - 1)); wide = wide && std::fabs(got/r - 1) < .01 && std::fabs(w - 1) < 1e-4; }
    check(wide, "blur has the radius it is asked for, and loses nothing", "off by %.5f at worst", worst);
    const Map m = grain(256, 1, 6, 2), dx = grain(256, 1, 9, 3), dy = grain(256, 1, 9, 4); const int sx = 37, sy = 201;
    auto wraps = [&](const char* name, const std::function<Map(const Map&, const Map&, const Map&)>& op) {
        const Map a = shifted(op(m, dx, dy), sx, sy), b = op(shifted(m, sx, sy), shifted(dx, sx, sy), shifted(dy, sx, sy)); char t[96]; snprintf(t, sizeof t, "%s does not know where the tile's edge is", name);
        check(gap(a, b) < 2e-3f*std::max(1e-3f, stddev(a)*10), t, "%.6f", gap(a, b)); };
    wraps("blur", [](const Map& a, const Map&, const Map&) { return tex::blur(a, .03f); });
    wraps("blurAlong", [](const Map& a, const Map&, const Map&) { return tex::blurAlong(a, .7f, .1f); });
    wraps("warp", [](const Map& a, const Map& x, const Map& y) { return tex::warp(a, x, y, .05f); });
    wraps("slopeBlur", [](const Map& a, const Map& x, const Map&) { return tex::slopeBlur(a, x, .02f, tex::Low); });
    wraps("curvature", [](const Map& a, const Map&, const Map&) { return tex::curvature(a, .02f).edge; });
    { Map h = m; tex::each(h, [](float, float, int, float& x) { x *= .03f; }); const float d = gap(shifted(tex::occlusion(h, .05f), sx, sy), tex::occlusion(shifted(h, sx, sy), .05f)); check(d < .003f, "occlusion does not know where the tile's edge is", "%.4f", d); }
    wraps("even", [](const Map& a, const Map&, const Map&) { return tex::even(a, .1f); });
    const Map one(256, 1, 1.f), nil(256, 1); check(gap(tex::warp(m, one, nil, 5/256.f), shifted(m, -5, 0)) < 1e-4f, "warp by a constant is a shift");
    Map dot(256, 256); dot.v[dot.idx(128,128)] = 1; const Map line = tex::blurAlong(dot, 0, 64); double sum = 0, off = 0; for (int y = 0; y < 256; ++y) for (int x = 0; x < 256; ++x) { sum += line.px(x,y); if (y != 128 || std::abs(x - 128) > 33) off += line.px(x,y); }
    check(std::fabs(sum - 1) < 1e-3 && off < 1e-3 && line.px(128 + 28, 128) > .5f/64 && line.px(128 + 40, 128) == 0, "blurAlong draws a line of the length asked for", "sum %.4f, outside %.4f", sum, off);
    const Map lo = tex::slopeBlur(m, dx, .03f, tex::Low), hi = tex::slopeBlur(m, dx, .03f, tex::High); bool between = true; for (size_t i = 0; i < m.v.size(); ++i) between = between && lo.v[i] <= m.v[i] && hi.v[i] >= m.v[i];
    check(between && tex::mean(hi) - tex::mean(lo) > .05f, "slopeBlur: Low only takes away, High only adds"); check(gap(tex::slopeBlur(m, nil, .03f, tex::Low), m) == 0, "slopeBlur along nothing changes nothing");
}
static void testShape() {
    // a round pit 10 cm across and 3 cm deep: as dark whichever way one looks, darker when deeper, and the open stays white
    auto pit = [](float deep) { return tex::occlusion(tex::make(256, 1, [=](float u, float v) { return -deep*sst(.055f, .045f, std::hypot(u - .5f, v - .5f)); }), .1f); };
    const Map o = pit(.03f), o2 = pit(.06f); float lo = 9, hi = 0; for (int k = 0; k < 48; ++k) { const float a = k*kPi/24, v = o.at(.5f + .035f*std::cos(a), .5f + .035f*std::sin(a)); lo = std::min(lo, v); hi = std::max(hi, v); }
    check(o.at(.5f,.5f) < .70f && o2.at(.5f,.5f) < o.at(.5f,.5f) - .1f && o.at(.1f,.1f) > .999f, "occlusion: a pit is dark, a deeper one darker, the open white", "%.2f, %.2f, %.3f", o.at(.5f,.5f), o2.at(.5f,.5f), o.at(.1f,.1f)); check(hi - lo < .02f, "occlusion has no spokes", "%.3f round the ring", hi - lo);
    // a raised plate 40 cm across with a 1 cm chamfer
    const Map h = tex::make(512, 1, [](float u, float v) { const float d = .2f - std::max(std::fabs(u - .5f), std::fabs(v - .5f)); return .01f*sst(-.005f, .005f, d); }); const tex::Curve c = tex::curvature(h, .008f);
    check(c.edge.at(.693f,.5f) > .5f && c.cavity.at(.707f,.5f) > .5f && c.edge.at(.707f,.5f) == 0 && c.edge.at(.5f,.5f) < .01f && c.cavity.at(.1f,.1f) < .01f, "curvature: rim bright, foot dirty, flats clean", "edge %.2f cavity %.2f", c.edge.at(.693f,.5f), c.cavity.at(.707f,.5f));
    const Map flat = tex::make(256, 1, [](float u, float v) { return 2e-7f*tex::fbm2(u,v,60,60,2,1); }); check(tex::quantile(tex::curvature(flat, .01f).edge, .99f) < .05f, "a flat with a trace of grain has no edges");
    Map src(256, 1); for (int x = 100; x < 104; ++x) src.v[src.idx(x, 200)] = 1; tex::Drip d; d.length = .1f; d.wander = 0; const Map nil(256, 1), w = tex::drips(nil, src, d); double under = 0, over = 0, beside = 0;
    for (int y = 0; y < 256; ++y) for (int x = 0; x < 256; ++x) { const float v = w.px(x,y); if (x < 99 || x > 104) beside += v; else if (y <= 200 && y > 100) under += v; else if (y > 201 && y < 240) over += v; }
    check(under > 30 && over < .02*under && beside < 1e-3, "drips fall towards v = 0 and straight down a flat", "%.0f under, %.2f over", under, over);
    d.up = true; const Map w2 = tex::drips(nil, src, d); check(w2.px(102, 230) > .1f && w2.px(102, 180) < .05f, "drips with up = true run the other way");
    // a ledge standing out turns the water aside
    const Map ledge = tex::make(256, 1, [](float u, float v) { return .04f*sst(.05f, .0f, std::hypot(u - .4f, v - .6f)); }); d.up = false; d.length = 1; const Map w3 = tex::drips(ledge, src, d); float beside3 = 0; for (int x = 85; x < 120; ++x) beside3 = std::max(beside3, w3.px(x, 153)); check(w3.px(102, 153) < .5f*beside3 && w.px(102,153) > .3f, "drips go round a knob", "%.2f on it, %.2f beside it", w3.px(102, 153), beside3);
}
static void testScatter() {
    const std::vector<tex::Spot> a = tex::spots(1, .02f, 4), b = tex::spots(1, .02f, 4); float close = 9; for (size_t i = 0; i < a.size(); ++i) for (size_t j = i + 1; j < a.size(); ++j) { float x = std::fabs(a[i].u - a[j].u), y = std::fabs(a[i].v - a[j].v); x = std::min(x, 1 - x); y = std::min(y, 1 - y); close = std::min(close, x*x + y*y); }
    check(std::sqrt(close) >= .02f*.9999f, "spots keep their distance, across the edges too", "%.4f of .02", std::sqrt(close)); check(a.size()*.0004 > .62 && a.size()*.0004 < .82, "spots leave no holes", "%.0f of them, fill %.2f", (double)a.size(), a.size()*.0004);
    check(a.size() == b.size() && a[7].u == b[7].u && a[7].turn == b[7].turn && tex::spots(1, .02f, 5)[7].u != a[7].u, "spots follow the seed");
    const std::vector<tex::Spot> p = tex::pack(1, 3000, .003f, .03f, 2, 3); float over = 0; double area = 0; for (size_t i = 0; i < p.size(); ++i) { area += kPi*p[i].r*p[i].r; for (size_t j = i + 1; j < p.size(); ++j) { float x = std::fabs(p[i].u - p[j].u), y = std::fabs(p[i].v - p[j].v); x = std::min(x, 1 - x); y = std::min(y, 1 - y); over = std::max(over, p[i].r + p[j].r - std::sqrt(x*x + y*y)); } }
    check(over < 1e-5f && area > .5, "packed stones do not overlap", "%.0f stones cover %.2f", (double)p.size(), area);
    auto disc = [](float x, float y, const tex::Spot& s) { const float d = std::sqrt(x*x + y*y)/s.r; return d < 1 ? 1 - d : tex::none; }; const tex::Cover c = tex::scatter(512, 1, p, 1, disc); double got = 0; bool own = true;
    for (int y = 0; y < 512; ++y) for (int x = 0; x < 512; ++x) { const size_t i = (size_t)y*512 + x; if (c.who[i] < 0) continue; ++got; const tex::Spot& s = p[(size_t)c.who[i]]; float dx = std::fabs((x + .5f)/512 - s.u), dy = std::fabs((y + .5f)/512 - s.v); dx = std::min(dx, 1 - dx); dy = std::min(dy, 1 - dy); own = own && std::fabs(std::hypot(dx, dy) - std::hypot(c.x[i], c.y[i])) < 1e-4f && dx*dx + dy*dy < s.r*s.r*1.0001f; }
    check(own && std::fabs(got/(512.0*512)/area - 1) < .01, "scatter covers exactly the area of its shapes", "%.4f against %.4f", got/(512.0*512), area);
    std::vector<tex::Spot> two(2); two[0].u = two[1].u = .001f; two[0].v = two[1].v = .999f; two[0].r = .1f; two[1].r = .05f; two[0].id = 1; two[1].id = 2; two[0].turn = two[1].turn = 0;
    const tex::Cover t = tex::scatter(256, 1, two, 1, [](float x, float y, const tex::Spot& s) { return x*x + y*y < s.r*s.r ? (s.id == 2 ? 2.f : 1.f) : tex::none; }); check(t.who[t.h.idx(0,-1)] == 1 && t.who[t.h.idx(20,-1)] == 0 && t.who[t.h.idx(-20,3)] == 0 && t.who[t.h.idx(60,60)] == -1, "the higher shape is on top, on all four corners of the tile");
}
static void testLines() {
    const Map l = tex::draw(256, 256, { { { Vec3(200, 40, 8), Vec3(300, 40, 8) } } }); check(std::fabs(l.px(250, 39) - .875f) < .01f && l.px(5, 39) > .8f && l.px(120, 39) == 0 && l.px(250, 45) == 0, "a stroke 8 texels wide, across the edge", "%.3f on the axis", l.px(250, 39));
    const Map thin = tex::draw(256, 256, { { { Vec3(20, 40.5f, .2f), Vec3(90, 40.5f, .2f) } } }); float lo = 9, hi = 0; for (int x = 25; x < 85; ++x) { lo = std::min(lo, thin.px(x, 40)); hi = std::max(hi, thin.px(x, 40)); } check(lo > .05f && hi - lo < .01f, "a hair thinner than a texel is faint, not dotted", "%.3f", lo);
    tex::Crack c; c.count = 5; c.length = 1; c.width = .008f; const std::vector<tex::Stroke> g = tex::growCracks(1, c, 2); bool taper = true; float widest = 0; for (const tex::Stroke& s : g) { float w = 0; for (const Vec3& p : s.p) w = std::max(w, p.z); widest = std::max(widest, w); }
    for (const Vec3& p : { g[0].p.front(), g[0].p.back() }) taper = taper && p.z < .5f*c.width; check(g.size() > 6 && widest < 2*c.width && taper, "cracks fork and thin out", "%.0f lines, widest %.4f", (double)g.size(), widest);
    const Map a = tex::cracks(512, 1, c, 2), b = tex::cracks(256, 1, c, 2); check(seam(a) < 1.6f && gap(a, tex::cracks(512, 1, c, 2)) == 0, "cracks tile and follow the seed", "seam %.2f", seam(a)); check(correlation(halved(a), b) > .8f, "the same crack at half the resolution", "%.2f", correlation(halved(a), b));
    // joints of a wall: a crack told to follow them stays in them
    const Map joints = tex::make(512, 1, [](float u, float v) { const float y = v*12; const int r = (int)y; const float x = u*5 + .5f*(r & 1), dx = (.5f - std::fabs(fr(x) - .5f))/5, dy = (.5f - std::fabs(fr(y) - .5f))/12; return sst(.012f, .004f, std::min(dx, dy)); });
    auto share = [&](const tex::Crack& k) { double in = 0, all = 0; for (const tex::Stroke& s : tex::growCracks(1, k, 7)) for (const Vec3& p : s.p) { in += joints.at(p.x, p.y) > .5f; ++all; } return in/all; };
    c.angle = 1.2f; c.spread = .3f; const double loose = share(c); c.weak = &joints; c.pull = 2; const double tied = share(c); check(tied > .6 && tied > 2*loose, "a crack follows the joints", "%.0f%% in them, %.0f%% without", tied*100, loose*100);
    tex::Scratch q; q.angle = 0; q.spread = .1f; const Map s = tex::scratches(256, 1, q, 3); double gx = 0, gy = 0; for (int y = 0; y < 256; ++y) for (int x = 0; x < 256; ++x) { gx += sq(s.px(x+1,y) - s.px(x,y)); gy += sq(s.px(x,y+1) - s.px(x,y)); } check(gy > 5*gx, "scratches run along their angle", "%.1f", gy/gx);
}
static void testEven() {
    const Map low = tex::make(256, 1, [](float u, float) { return std::sin(2*kPi*u); }), fine = tex::make(256, 1, [](float u, float) { return .3f*std::sin(40*kPi*u); }); Map m = low; tex::each(m, [&](float, float, int i, float& x) { x += fine[i] + 5; });
    const Map e = tex::even(m, .3f); check(std::fabs(tex::mean(e) - 5) < 1e-3f && std::fabs(stddev(e) - .3f*.7071f) < .05f, "even: the big wave goes, the fine one and the mean stay", "%.3f", stddev(e));
    Swatch s = tex::canvas(1, 256); tex::each(s, [&](float u, float v, int, Swatch::Px& p) { p.c = Vec3(.5f,.4f,.3f)*(1 + .5f*std::sin(2*kPi*u) + .2f*tex::fbm2(u,v,30,30,2,1)); }); const Vec3 was = tex::meanColour(s); tex::evenTone(s, .3f, 0); const Vec3 now = tex::meanColour(s); const float left = stddev(tex::blur(tex::tone(s), .1f));
    check(length(was - now) < .003f && left < .03f, "evenTone flattens and keeps the mean colour", "%.4f, big wave .114 -> %.3f", length(was - now), left); tex::setMean(s, Vec3(.3f,.5f,.2f)); check(length(tex::meanColour(s) - Vec3(.3f,.5f,.2f)) < .002f, "setMean");
    check(std::fabs(tex::quantile(low, .75f) - .7071f) < .01f, "quantile"); const Map k = tex::norm(m); check(*std::min_element(k.v.begin(), k.v.end()) == 0 && *std::max_element(k.v.begin(), k.v.end()) == 1 && std::fabs(tex::mean(k) - .5f) < .05f, "norm reaches 0 and 1");
    check(tex::canvas(2.3f, 1024).Nx == 1024 && tex::canvas(.0777f, 2048).Nx == 2048, "canvas has the size it is asked for");
}

static void testLayers() {
    const Map g = grain(256, 1, 8, 6); Map h = g; tex::each(h, [](float, float, int, float& x) { x *= .02f; }); const Map was = h; const float level = tex::quantile(h, .4f); const Map w = tex::fill(h, level, .0005f); bool ok = true; double share = 0;
    for (size_t i = 0; i < h.v.size(); ++i) { share += w[i]; if (was[i] > level + .0006f) ok = ok && h[i] == was[i] && w[i] < .01f; if (was[i] < level - .0006f) ok = ok && h[i] == level && w[i] == 1; ok = ok && h[i] >= was[i] - 1e-7f; }
    check(ok && std::fabs(share/h.v.size() - .4) < .03, "fill covers what lies below its level and nothing above", "%.2f of .40", share/h.v.size());
    Swatch a = tex::canvas(1, 256), b = tex::canvas(1, 256, Vec3(1,0,0)); tex::each(a, [&](float, float, int i, Swatch::Px& p) { p.h = was[i]; p.c = Vec3(0,0,1); }); tex::each(b, [&](float, float, int, Swatch::Px& p) { p.h = 0; p.m = 1; });
    auto red = [&](float v) { Swatch s = a; tex::over(s, b, Map(256, 1, v), .0003f); return tex::meanColour(s).x; }; Swatch s = a; tex::over(s, b, Map(256, 1, .5f), .0003f); bool low = true; for (size_t i = 0; i < was.v.size(); ++i) if (std::fabs(was[i]) > .0004f) low = low && s.lv[0].m[i] == (was[i] < 0 ? 1 : 0);
    check(red(0) == 0 && red(1) == 1 && red(.3f) < red(.6f) && low, "over: at one half the higher layer shows", "%.2f %.2f", red(.3f), red(.6f));
    // black and white stripes one fine texel wide become grey, their relief becomes roughness
    const Swatch f = tex::finer(1, 128, 4, .01f, [](Swatch& q) { tex::each(q, [&](float, float, int i, Swatch::Px& p) { const int x = i % q.Nx; p.c = Vec3(1,1,1)*(float)(x/2 & 1); p.h = .0005f*(x/2 & 1); p.r = .3f; }); });
    // every slope is .5 mm over two texels of 1.95 mm, one way or the other
    const float want = std::pow(sq(sq(.3f)) + sq(.0005f*512/2), .25f);
    check(f.Nx == 128 && std::fabs(f.lv[0].c[777].x - .5f) < 1e-3f && std::fabs(f.lv[0].r[777] - want) < .005f && f.lv.back().nx == 1, "finer: detail below a texel becomes tone and roughness", "tone %.2f, roughness .30 -> %.3f, by the formula %.3f", f.lv[0].c[777].x, f.lv[0].r[777], want);
}
static void testErosion() {
    const Map h = tex::make(256, 1, [](float u, float v) { return .08f*tex::fbm2(u, v, 4, 4, 5, 3); }); tex::Weather e; const tex::Worn a = tex::erode(h, e, 1), b = tex::erode(h, e, 1); check(gap(a.h, b.h) == 0, "erosion follows the seed"); check(std::fabs(tex::mean(a.h) - tex::mean(h)) < 2e-5f, "erosion loses no material", "%.6f m", tex::mean(a.h) - tex::mean(h)); check(seam(a.h) < 1.3f, "eroded ground tiles", "seam %.2f", seam(a.h));
    double hs = 0, all = 0; for (size_t i = 0; i < h.v.size(); ++i) if (a.silt[i] > .5f) { hs += h[i]; ++all; } check(all > 100 && hs/all < tex::mean(h) - .3f*stddev(h), "silt lies low", "%.4f against %.4f", hs/all, tex::mean(h));
    // a tower with upright walls falls into a heap no steeper than its angle of rest
    e.wash = 0; e.crumble = 1; e.rest = .7f; const tex::Worn c = tex::erode(tex::make(128, 1, [](float u, float v) { return std::max(std::fabs(u - .5f), std::fabs(v - .5f)) < .06f ? .04f : 0.f; }), e, 1); float steep = 0; for (int y = 0; y < 128; ++y) for (int x = 0; x < 128; ++x) steep = std::max(steep, std::fabs(c.h.px(x,y) - c.h.px(x+1,y))*128); check(steep < 1.0f, "a tower crumbles to a heap", "slope 5.12 -> %.2f", steep);
}
static void testBank() {
    // a slab 4 cm high with upright sides: a bank of 1 in 1 at its foot, the top as it was
    const Map h = tex::make(256, 1, [](float u, float v) { return std::max(std::fabs(u - .5f), std::fabs(v - .5f)) < .2f ? .04f : 0.f; });
    const Map b = tex::bank(h, 1);
    float steep = 0; bool top = true;
    for (int y = 0; y < 256; ++y) for (int x = 0; x < 256; ++x) {
        steep = std::max(steep, std::fabs(b.px(x,y) - b.px(x+1,y))*256);
        if (h.px(x,y) > 0) top &= b.px(x,y) == h.px(x,y);
    }
    check(top && steep < 2 && std::fabs(b.at(.28f,.5f) - .02f) < .003f && b.at(.1f,.5f) < 1e-6f, "bank: a cliff gets a foot, the top keeps its shape", "slope 10.2 -> %.2f, half way %.4f of .04 m", steep, b.at(.28f,.5f));
    const Map moved = tex::bank(tex::make(256, 1, [&](float u, float v) { return h.at(u + .5f, v + .5f); }), 1);
    float off = 0; for (int y = 0; y < 256; ++y) for (int x = 0; x < 256; ++x) off = std::max(off, std::fabs(moved.px(x,y) - b.px(x+128,y+128)));
    check(off < 1e-5f, "bank: the same across the edge of the tile", "off by %.1e m", off);
    Swatch s = tex::canvas(1, 256); tex::setHeight(s, h); tex::settle(s, .05f, 1);
    const Map deep = tex::occlusion(h, .05f); float dim = 0; for (size_t i = 0; i < deep.v.size(); ++i) dim = std::max(dim, std::fabs(deep[i] - s.lv[0].ao[i]));
    check(dim == 0 && s.reach == 0 && s.lv.back().nx == 1, "settle: the shade is by the true depth");
}
static void testDeal() {
    // running bond, 24 courses of 12, and squares of a quarter of the tile: how far their mean tone strays
    const int rows = 24, cols = 12, n = rows*cols;
    auto brick = [&](float u, float v) { const int r = std::min(rows - 1, (int)(v*rows)); const float x = u*cols + (r & 1)*.5f; return r*cols + (int)std::floor(x) % cols; };
    auto blotch = [&](const std::vector<float>& t) { const Map m = tex::make(256, 1, [&](float u, float v) { return t[brick(u, v)]; }); return stddev(tex::blur(m, .10f)); };
    double chance = 0, dealt = 0;
    std::vector<float> first;
    for (int seed = 1; seed <= 3; ++seed) {
        const std::vector<float> t = tex::deal(n, brick, seed);
        if (seed == 1) first = t;
        std::vector<float> r(n); for (int i = 0; i < n; ++i) r[i] = 2*hf(i, 5, seed) - 1;
        chance += blotch(r)/3; dealt += blotch(t)/3;
    }
    std::vector<float> order = first; std::sort(order.begin(), order.end()); bool all = true; for (int i = 0; i < n; ++i) all &= std::fabs(order[i] - ((i + .5f)/n*2 - 1)) < 1e-6f;
    check(all && first == tex::deal(n, brick, 1), "deal hands out every tone once, the same for a seed");
    check(dealt < .4*chance, "deal: dark bricks do not gather", "blotches %.4f by chance, %.4f dealt", chance, dealt);
}
static void testCalm() {
    auto make = [](bool spot) { Swatch s = tex::canvas(1, 256); tex::each(s, [&](float u, float v, int, Swatch::Px& p) { p.c = Vec3(.5f,.45f,.4f)*(1 + .15f*tex::fbm2(u, v, 40, 40, 2, 1) - (spot ? .7f*sst(.02f, .012f, std::hypot(u - .3f, v - .6f)) : 0)); }); return s; };
    Swatch s = make(true); const Map was = tex::tone(s); tex::calm(s); const Map now = tex::tone(s); float moved = 0; for (int y = 0; y < 256; ++y) for (int x = 128; x < 256; ++x) moved = std::max(moved, std::fabs(now.px(x,y) - was.px(x,y)));
    check(was.at(.3f,.6f) < .16f && now.at(.3f,.6f) > .3f && moved < .02f, "calm softens a lone spot and leaves the rest", "%.2f -> %.2f, elsewhere %.3f", was.at(.3f,.6f), now.at(.3f,.6f), moved);
    // one wide orange stain among eight grey ones: keep says how much of the orange is left
    auto orange = [](float keep) {
        Swatch q = tex::canvas(1, 256);
        tex::each(q, [&](float u, float v, int, Swatch::Px& p) {
            const float x = u*3, y = v*3, k = sst(.24f, .2f, std::hypot(x - std::floor(x) - .5f, y - std::floor(y) - .5f));
            p.c = lerp(Vec3(.6f,.6f,.6f), u > .67f && v > .67f ? Vec3(.6f,.4f,.2f) : Vec3(.4f,.4f,.4f), k); });
        if (keep < 1) tex::calm(q, keep);
        const Vec3 c = q.lv[0].c[(size_t)213*256 + 213]; return c.x - c.z;
    };
    const float o1 = orange(1), o5 = orange(.5f), o0 = orange(0);
    check(o1 > .39f && o5/o1 > .45f && o5/o1 < .62f && o0/o1 < .1f, "calm: a stain larger than a patch goes the way of its neighbours", "orange %.2f, keep .5 %.2f, keep 0 %.2f", o1, o5, o0);
}

int main(int argc, char** argv) {
    if (argc > 1 && !strcmp(argv[1], "demo")) return demoSheet(argc > 2 ? argv[2] : "build\\forge\\look\\texops", argc > 3 ? atoi(argv[3]) : 1);
    testNoise(); testFilters(); testShape(); testScatter(); testLines(); testLayers(); testErosion(); testBank(); testDeal(); testCalm(); testEven();
    printf("%d failed\n", failures); return failures ? 1 : 0;
}
