// skin_look.cpp - the new skin maps in light that shows skin, without the graphics card.
// The head is the real one (skull, muscles, fat, face), as in face_look -skin. What it hit is kept in
// build\forge\skin_look, so another skin on the same head takes seconds. -fresh after a change of shape.
//   tools\anatomy\skin_look.bat out.png -way was|ours|scan|photo|mix [-f] [-dark] [-view front|quarter|eye|cheek] [-light side|soft] [-size N] [-bare] [-asis] [-smooth] [-show colour|relief|shine] [-fresh]
// Light: spread under the skin by the six bells of d'Eon and Luebke (GPU Gems 3, chapter 14), two lobes of shine.
#include <atomic>
#include <chrono>
#include <cstring>
#include <thread>
#include "../../forge/core/image.h"
#include "../../forge/lib/anatomy/person.h"
#include "../../forge/lib/anatomy/maps.h"
#include "old_skin.h"
#include "skin_look_hair.h"
using namespace anat;
static const float mm = .001f; using face::step01;
static void every(int n, const std::function<void(int)>& f) { std::atomic<int> k{0}; std::vector<std::thread> t; for (int i = 0; i < 11; ++i) t.emplace_back([&] { for (int j; (j = k++) < n; ) f(j); }); for (auto& q : t) q.join(); }
enum Id : uint8_t { kNone, kSkin, kBall, kPink, kWet, kTooth };
struct Hit { Vec3 p; int16_t n[3]; uint8_t ao, sh[3], id, pad; Vec3 N() const { return normalizeSafe(Vec3(n[0]/32767.f, n[1]/32767.f, n[2]/32767.f), Vec3(0,0,1)); } };
static Vec3 pow3(const Vec3& a, float e) { return Vec3(std::pow(std::max(0.f,a.x),e), std::pow(std::max(0.f,a.y),e), std::pow(std::max(0.f,a.z),e)); }
static float ggx(float NoH, float NoV, float NoL, float a) { const float a2 = a*a, d = NoH*NoH*(a2-1)+1, v = .5f/std::max(1e-4f, NoL*std::sqrt(NoV*NoV*(1-a2)+a2) + NoV*std::sqrt(NoL*NoL*(1-a2)+a2)); return a2/(kPi*d*d)*v; }

int main(int argc, char** argv) {
    if (argc < 2) { printf("skin_look out.png -way was|ours|scan|photo|mix [-f] [-dark] [-view front|quarter|eye|cheek] [-light side|soft] [-size N] [-bare] [-asis] [-smooth] [-show colour|relief|shine] [-fresh]\n"); return 1; }
    bool smooth = false, asis = false, female = false, dark = false, bare = false, fresh = false; std::string way = "mix", view = "front", light = "side", show; int size = 640;
    for (int i = 2; i < argc; ++i) { const std::string a = argv[i]; auto next = [&] { return i+1 < argc ? std::string(argv[++i]) : std::string(); }; if (a == "-f") female = true; else if (a == "-dark") dark = true; else if (a == "-bare") bare = true; else if (a == "-fresh") fresh = true; else if (a == "-asis") asis = true; else if (a == "-smooth") smooth = true; else if (a == "-way") way = next(); else if (a == "-view") view = next(); else if (a == "-light") light = next(); else if (a == "-show") show = next(); else if (a == "-size") size = atoi(next().c_str()); else { printf("what is '%s'?\n", a.c_str()); return 1; } }
    const auto t0 = std::chrono::steady_clock::now(); auto since = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); };
    const bool was = way == "was"; const int S = size*2;                                 // two rays a side for one pixel
    Who w = personWho(0, female); Body b; b.who = w; b.rig.build(); landmarks(b); skull::bones(b); skull::muscles(b); face::soft(b); const face::Form& form = *face::formOf(b);
    const Vec3 eye = b.at("eye"), en = b.at("endocanthion"), ex = b.at("exocanthion"), al = b.at("alare"), ma = b.at("malar");
    struct View { float yaw, pitch; Vec3 at; float span; }; View V{ 0, 0, {0,1.672f,0}, .235f };
    if (view == "quarter") V = { .68f, .03f, {.004f,1.672f,.012f}, .235f }; else if (view == "eye") V = { .30f, .02f, (en+ex)*.5f + Vec3(0,.003f,0), .062f }; else if (view == "cheek") V = { .52f, .02f, Vec3(lerpf(al.x,ma.x,.42f), al.y + .004f, al.z), .070f }; else if (view != "front") { printf("no view %s\n", view.c_str()); return 1; }
    const Vec3 look(-std::sin(V.yaw)*std::cos(V.pitch), -std::sin(V.pitch), -std::cos(V.yaw)*std::cos(V.pitch)), right(std::cos(V.yaw), 0, -std::sin(V.yaw)), up = cross(right, look); const float D = 1.1f; const Vec3 cam = V.at - look*D;
    auto dirOf = [&](float x, float y) { return normalize(look*D + right*((x/S-.5f)*V.span) + up*((.5f-y/S)*V.span)); };
    auto toPixel = [&](const Vec3& p, float& x, float& y) { const Vec3 q = p - cam; const float d = dot(q, look), k = D/d; x = (dot(q,right)*k/V.span + .5f)*S; y = (.5f - dot(q,up)*k/V.span)*S; return d; };
    const float px = V.span/S;                                                            // metres a ray
    const Vec3 L[3] = { normalize(Vec3(.82f,.46f,.62f)), normalize(Vec3(.16f,.62f,.92f)), normalize(Vec3(-.88f,.30f,-.42f)) };

    // ---- the head, once
    _mkdir("build\\forge\\skin_look"); const std::string stem = std::string("build/forge/skin_look/") + (female ? "woman" : "man") + (smooth ? "_smooth" : asis ? "_asis" : ""), keep = stem + "_" + view + "_" + std::to_string(size) + ".hit";
    std::vector<Hit> G((size_t)S*S); bool have = false; if (!fresh) if (FILE* f = fopen(keep.c_str(), "rb")) { have = fread(G.data(), sizeof(Hit), G.size(), f) == G.size(); fclose(f); }
    std::vector<hair::Strand> strands; const std::string hairFile = stem + ".hair"; bool haveHair = was || bare || (!fresh && hair::load(hairFile, strands));
    if (!have || !haveHair) {
        // The shape is that of the branch, with one exception: the flesh under the brow hangs 8 mm over the upper lid and hides it, so here it
        // is drawn back over the lid. -asis: without that. -smooth: flesh averaged over 6 mm, for a head that is not yet even.
        // Kept on a grid of 1.25 mm, read through a smooth spline.
        const float gh = .00125f; const Vec3 g0(-.005f, 1.50f, -.125f); const int gx = 84, gy = 260, gz = 204; std::vector<float> grid((size_t)gx*gy*gz); const std::string gridFile = std::string("build/forge/skin_look/") + (female ? "woman" : "man") + (smooth ? "_smooth" : "") + ".grid"; bool haveGrid = false; if (!fresh) if (FILE* f = fopen(gridFile.c_str(), "rb")) { haveGrid = fread(grid.data(), 4, grid.size(), f) == grid.size(); fclose(f); }
        if (!haveGrid) {
            Body whole = b; trunk::bones(whole); arm::bones(whole); leg::bones(whole); trunk::muscles(whole); arm::muscles(whole); leg::muscles(whole); skin::Sources so; so.dresses = true; so.filling = trunk::inside(whole); so.carve = [](const Body&, const Vec3&, float d) { return d; }; skin::Flesh fl(whole, so);
            const auto flesh = [&](const Vec3& p) { if (!smooth) return fl.meat(p); auto m = [&](const Vec3& q) { return fl.meat(Vec3(std::sqrt(q.x*q.x + 9e-6f), q.y, q.z)); }; const float d = m(p); if (std::fabs(d) > .03f) return d; float sum = d; int n = 1; static const float g[14][3] = { {1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1},{.6f,.6f,.6f},{-.6f,.6f,.6f},{.6f,-.6f,.6f},{.6f,.6f,-.6f},{-.6f,-.6f,.6f},{-.6f,.6f,-.6f},{.6f,-.6f,-.6f},{-.6f,-.6f,-.6f} }; for (float r : { .004f, .008f }) for (auto& v : g) { sum += m(p + Vec3(v[0],v[1],v[2])*r); ++n; } return sum/n; };
            every(gz, [&](int k) { for (int j = 0; j < gy; ++j) for (int i = 0; i < gx; ++i) grid[((size_t)k*gy+j)*gx+i] = flesh(g0 + Vec3((float)i,(float)j,(float)k)*gh); }); if (FILE* f = fopen(gridFile.c_str(), "wb")) { fwrite(grid.data(), 4, grid.size(), f); fclose(f); } printf("flesh %.1f s\n", since()); }
        const auto meat = [&](const Vec3& w) { const Vec3 q = (Vec3(std::fabs(w.x),w.y,w.z) - g0)*(1/gh), c(clampf(q.x,1,gx-2.01f), clampf(q.y,1,gy-2.01f), clampf(q.z,1,gz-2.01f)); const int i = (int)(c.x+.5f), j = (int)(c.y+.5f), k = (int)(c.z+.5f); auto wt = [](float t, float* o) { o[0] = .5f*(.5f-t)*(.5f-t); o[1] = .75f-t*t; o[2] = .5f*(.5f+t)*(.5f+t); }; float x[3], y[3], z[3]; wt(c.x-i,x); wt(c.y-j,y); wt(c.z-k,z); float o = 0; for (int e = 0; e < 3; ++e) for (int d = 0; d < 3; ++d) { const float* r = &grid[((size_t)(k+e-1)*gy + j+d-1)*gx + i-1]; o += (r[0]*x[0] + r[1]*x[1] + r[2]*x[2])*y[d]*z[e]; } return o + length(q-c)*gh; };
        const Field skinF = [&](const Vec3& p) { float d = meat(p); if (!asis) { const Vec3 q = face::mir(p); if (q.z > eye.z - .004f && q.x > en.x - .012f && q.x < ex.x + .018f && std::fabs(q.y-eye.y) < .024f) d += .0070f*(1 - step01(.0045f, .0165f, form.eye.zone(q.x, q.y)))*step01(-.002f, .006f, form.eye.side(q))*step01(en.x - .008f, en.x + .006f, q.x)*(1 - step01(ex.x - .007f, ex.x + .009f, q.x))*step01(eye.z - .004f, eye.z + .004f, q.z); } return form.dress(p, d); };
        std::vector<const Part*> soft; for (const Part& p : b.parts) if (p.side == 1 && (p.name == "eyeball" || p.name == "caruncle" || p.name == "tear_line" || p.layer == Layer::Tooth || p.name.rfind("gum",0) == 0)) soft.push_back(&p);
        auto scene = [&](const Vec3& p, uint8_t& id) { float d = skinF(p); id = kSkin; const Vec3 q = face::mir(p); if (q.z > .02f) for (const Part* k : soft) { const float f = length(maxV(maxV(k->lo-q, q-k->hi), Vec3(0,0,0))); if (f >= d) continue; const float v = f > .002f ? f : k->f(q); if (v < d) { d = v; id = k->name == "eyeball" ? kBall : k->name == "caruncle" ? kPink : k->name == "tear_line" ? kWet : kTooth; } } return d; };
        if (!have) { every(S, [&](int y) { for (int x = 0; x < S; ++x) {
            Hit& g = G[(size_t)y*S+x]; g = Hit(); const Vec3 dir = dirOf(x+.5f, y+.5f), c = cam - Vec3(0,1.65f,0); const float B = dot(c,dir), C = dot(c,c) - .19f*.19f, disc = B*B - C; if (disc <= 0) continue; float s0 = std::max(0.f, -B - std::sqrt(disc)), s1 = s0 + 2*std::sqrt(disc); uint8_t id = 0; bool on = false; const float eps = std::min(3e-5f, px*.2f);
            for (int i = 0; i < 500 && s0 < s1; ++i) { const float v = scene(cam + dir*s0, id); if (v < eps) { on = true; break; } s0 += clampf(v*.72f, 1.5e-5f, .004f); } if (!on) continue;
            const Vec3 p = cam + dir*s0; const float h = 1.6e-4f; auto f = [&](const Vec3& q) { uint8_t z; return scene(q, z); }; const Vec3 n = normalize(Vec3(f(p+Vec3(h,0,0))-f(p-Vec3(h,0,0)), f(p+Vec3(0,h,0))-f(p-Vec3(0,h,0)), f(p+Vec3(0,0,h))-f(p-Vec3(0,0,h))));
            g.p = p; g.id = id; g.n[0] = (int16_t)(n.x*32767); g.n[1] = (int16_t)(n.y*32767); g.n[2] = (int16_t)(n.z*32767);
            // sky seen: seven cones over the point
            const Vec3 a = normalizeSafe(cross(std::fabs(n.y) < .9f ? Vec3(0,1,0) : Vec3(1,0,0), n), Vec3(1,0,0)), e = cross(n, a); float sum = 0, all = 0; for (int k = 0; k < 7; ++k) { const float t = k*2*kPi/6; const Vec3 d = k == 6 ? n : normalize(n*.62f + (a*std::cos(t) + e*std::sin(t))*.78f); float open = 1; for (float r : { .0012f, .003f, .007f, .015f, .030f }) open = std::min(open, saturate(f(p + n*2e-4f + d*r)/(r*.52f))); const float ww = k == 6 ? 1.f : .62f; sum += open*ww; all += ww; } g.ao = (uint8_t)(255*sum/all);
            for (int k = 0; k < 3; ++k) { float soft_ = 1; if (dot(n, L[k]) < -.35f) soft_ = 0; else for (float r = 6e-4f, i = 0; r < .14f && i < 130; ++i) { const float v = f(p + n*4e-4f + L[k]*r); soft_ = std::min(soft_, .5f + .5f*v/(.085f*r + 1e-4f)); if (soft_ < .01f) { soft_ = 0; break; } r += clampf(v*.8f, 2e-4f, .006f); } soft_ = saturate(soft_); g.sh[k] = (uint8_t)(255*soft_*soft_*(3-2*soft_)); }
        } }); if (FILE* f = fopen(keep.c_str(), "wb")) { fwrite(G.data(), sizeof(Hit), G.size(), f); fclose(f); } printf("head %.1f s\n", since()); }
        if (!haveHair) { maps::Skin probe(b, maps::Tone::of(female, false), maps::Way::Ours); hair::grow(b, probe, skinF, strands, every); hair::save(hairFile, strands); printf("%zu strands %.1f s\n", strands.size(), since()); }
    }
    if (was || bare) strands.clear();

    // ---- the skin at every ray
    const maps::Tone tone = maps::Tone::of(female, dark); std::unique_ptr<maps::Skin> skin; OldSkin old;
    if (was) { if (!old.load(b, female ? "woman" : "man")) return 1; } else { skin.reset(new maps::Skin(b, tone, way == "ours" ? maps::Way::Ours : way == "scan" ? maps::Way::Scan : way == "photo" ? maps::Way::Photo : maps::Way::Mix)); if (!skin->ok) return 1; }
    const double tLoad = since(); std::vector<maps::Sample> M(G.size()); std::vector<Vec3> N(G.size());
    every(S, [&](int y) { for (int x = 0; x < S; ++x) { const size_t i = (size_t)y*S+x; const Hit& g = G[i]; if (g.id != kSkin && g.id != kPink && g.id != kWet) continue; maps::Sample& m = M[i]; const Vec3 n = g.N(); N[i] = n;
        if (was) { Vec3 k(.5f,.3f,.2f); old.colour(g.p, k); m.colour = pow3(k, 2.2f); m.rough = .52f; m.fuzz = 0; if (g.id != kSkin) { m.colour = Vec3(.55f,.25f,.22f); m.rough = .25f; } continue; }
        skin->at(g.p, n, px, m); if (g.id == kPink) { m.colour = lerp(m.colour, Vec3(.60f,.24f,.21f), .7f); m.rough = .22f; } if (g.id == kWet) { m.colour = lerp(m.colour, Vec3(.62f,.33f,.28f), .6f); m.rough = .14f; m.shine = 1.3f; m.grad = m.grad*.3f; }
        N[i] = normalizeSafe(n - m.grad, n);
        const Vec3 q = face::mir(g.p); if (g.id == kSkin && q.z > eye.z && std::fabs(q.y-eye.y) < .012f && form.eye.ap(q.x, q.y) < -.0003f) { m.colour = Vec3(.50f,.30f,.26f); m.rough = .2f; m.grad = Vec3(0,0,0); N[i] = n; G[i].ao = std::max<uint8_t>(G[i].ao, 150); for (auto& z : G[i].sh) z = std::max<uint8_t>(z, 120); } } });      // the ball is smaller than the opening: wet flesh fills the corner
    const double tSkin = since();

    // ---- light
    struct Rig { Vec3 c[3]; Vec3 sky, ground; } R; if (light == "soft") R = { { Vec3(.55f,.52f,.48f), Vec3(1.12f,1.09f,1.04f), Vec3(.35f,.40f,.48f) }, Vec3(.46f,.48f,.52f), Vec3(.25f,.225f,.205f) }; else R = { { Vec3(1.95f,1.84f,1.70f), Vec3(.22f,.22f,.23f), Vec3(.62f,.70f,.82f) }, Vec3(.27f,.30f,.35f), Vec3(.14f,.125f,.115f) };
    if (dark) for (Vec3* v : { &R.c[0], &R.c[1], &R.c[2], &R.sky, &R.ground }) *v = *v*1.22f;
    auto sky = [&](const Vec3& d) { return lerp(R.ground, R.sky, smoothstep01(d.y*.5f+.5f)); };
    std::vector<float> shade; if (!strands.empty()) { shade.assign(G.size(), 0); hair::draw(strands, S, px, toPixel, [&](size_t i, float depth, float cover, const hair::Strand& s, const Vec3&, float) { const Hit& g = G[i]; if (g.id == kNone || dot(g.p-cam, look) < depth - .0004f) return; shade[i] = std::min(1.f, shade[i] + cover*(s.kind == hair::kLash ? .25f : .6f)); }); maps::Photo::blur(shade, S, S, std::max(1.f, .75f*mm/px)); }
    std::vector<Vec3> E(G.size()); every(S, [&](int y) { for (int x = 0; x < S; ++x) { const size_t i = (size_t)y*S+x; const Hit& g = G[i]; if (g.id != kSkin && g.id != kPink && g.id != kWet) continue; const Vec3 n = N[i], n0 = g.N(); const float ao = g.ao/255.f; const maps::Sample& m = M[i];
        Vec3 e = sky(n)*(ao*(1 - .6f*m.cavity)); for (int k = 0; k < 3; ++k) { e += R.c[k]*(std::max(0.f, dot(n, L[k]))*saturate(dot(n0, L[k])*12 + .4f)*(g.sh[k]/255.f)); if (m.thin > 0) { const float back = saturate(-dot(n0, L[k])*.8f + .25f); e += R.c[k]*Vec3(.30f,.055f,.03f)*(m.thin*back*(k == 2 ? .8f : .3f)); } }
        const Vec3 a = pow3(m.colour, .5f); if (!shade.empty()) e = e*(1 - .45f*shade[i]); E[i] = e*a; } });
    // Under the skin: six bells, the widest 2.7 mm. Neighbours count by how close they lie in space.
    { const float var[6] = { .0064f,.0484f,.187f,.567f,1.99f,7.41f }; const Vec3 ww[6] = { {.233f,.455f,.649f},{.100f,.336f,.344f},{.118f,.198f,0},{.113f,.007f,.007f},{.358f,.004f,0},{.078f,0,0} }; std::vector<Vec3> sum(G.size()), a(G.size()), c(G.size());
      for (int k = 0; k < 6; ++k) { const float s = std::sqrt(var[k])*mm/px; if (s < .45f) { every(S, [&](int y) { for (int x = 0; x < S; ++x) { const size_t i = (size_t)y*S+x; sum[i] += E[i]*ww[k]; } }); continue; }
        const int r = (int)std::ceil(s*2.5f), step = std::max(1, (int)(s/3.5f)); auto pass = [&](const std::vector<Vec3>& in, std::vector<Vec3>& out, int dx, int dy) { every(S, [&](int y) { for (int x = 0; x < S; ++x) { const size_t i = (size_t)y*S+x; const uint8_t id = G[i].id; if (id != kSkin && id != kPink && id != kWet) continue; Vec3 t(0,0,0); float all = 0; const int j0 = step > 1 ? (int)(hsh(x,y,k) % step) : 0; for (int j = -r + j0; j <= r; j += step) { const int X = x + dx*j, Y = y + dy*j; if (X < 0 || Y < 0 || X >= S || Y >= S) continue; const size_t q = (size_t)Y*S+X; const uint8_t e = G[q].id; if (e != kSkin && e != kPink && e != kWet) continue; const float d2 = lengthSq(G[q].p - G[i].p)*1e6f; const float g = std::exp(-d2/(2*var[k])); t += in[q]*g; all += g; } out[i] = all > 1e-5f ? t*(1/all) : in[i]; } }); };
        pass(E, a, 1, 0); pass(a, c, 0, 1); every(S, [&](int y) { for (int x = 0; x < S; ++x) { const size_t i = (size_t)y*S+x; sum[i] += c[i]*ww[k]; } }); }
      E.swap(sum); }
    std::vector<Vec3> C(G.size()); every(S, [&](int y) { for (int x = 0; x < S; ++x) {
        const size_t i = (size_t)y*S+x; const Hit& g = G[i]; const float gy = (float)y/S, gx = (float)x/S; if (g.id == kNone) { const float q = 1 - 1.1f*(sq(gx-.5f) + sq(gy-.45f)); C[i] = Vec3(.060f,.064f,.070f)*q; continue; }
        const Vec3 v = normalize(cam - g.p), n0 = g.N(); const float ao = g.ao/255.f; const Vec3 q = face::mir(g.p);
        if (g.id == kTooth) { C[i] = Vec3(.35f,.30f,.25f)*sky(n0)*ao; continue; }
        if (g.id == kBall) {                                                             // the eye
            const float side = g.p.x < 0 ? -1.f : 1.f; const Vec3 vv(v.x*side, v.y, v.z), o = eye; const float r = std::hypot(q.x-o.x, q.y-o.y)/mm; const float a = -form.eye.ap(q.x, q.y)/mm, topLid = saturate(.5f + form.eye.side(q)/(6*mm));
            float under = step01(-.2f, lerpf(1.2f, 3.4f, topLid), a); under = lerpf(.42f, 1.f, under); if (was) under = 1;
            const Vec3 corn = o + Vec3(0,0,5*mm); Vec3 nc = r < 5.9f && q.z > o.z ? normalize(q - corn) : normalize(q - o); nc = normalize(lerp(nc, normalize(q-o), step01(5.0f, 6.2f, r))); const Vec3 nw(nc.x*side, nc.y, nc.z);
            Vec3 e = sky(nw)*(ao*.7f + .3f); for (int k = 0; k < 3; ++k) e += R.c[k]*(saturate(dot(nw,L[k])*.75f + .25f)*(.35f + .65f*g.sh[k]/255.f)); e = e*under;
            Vec3 white = Vec3(.56f,.505f,.465f); { const float corner = step01(8.5f, 13.5f, r); white = lerp(white, Vec3(.60f,.33f,.29f), corner*.55f); const Vec3 s = g.p*300.f; const float warp = noise(g.p*420.f)*.9f, vein = 1 - step01(0, .075f, std::fabs(noise(Vec3(s.x*.45f + warp, s.y*1.6f + warp, s.z*.45f)))); white = lerp(white, Vec3(.55f,.18f,.15f), vein*.42f*step01(6.5f, 11.f, r)); }
            const float eta = 1/1.376f, ci = saturate(dot(nc, vv)); const Vec3 t = vv*-eta + nc*(eta*ci - std::sqrt(std::max(0.f, 1 - eta*eta*(1-ci*ci)))); const float plane = o.z + 9.35f*mm; const Vec3 at = q + t*((plane - q.z)/std::min(-.05f, t.z)); const float ix = (at.x-o.x)/mm, iy = (at.y-o.y)/mm, ir = std::hypot(ix, iy), an = std::atan2(iy, ix); const float pupil = 2.05f;
            const Vec3 c1 = dark ? Vec3(.030f,.015f,.008f) : female ? Vec3(.075f,.098f,.075f) : Vec3(.090f,.120f,.145f), c2 = dark ? Vec3(.060f,.030f,.014f) : female ? Vec3(.165f,.115f,.050f) : Vec3(.150f,.140f,.110f);
            const float u = saturate((ir-pupil)/(5.7f-pupil)), rad = 9.f, fib = fbm(Vec3(std::cos(an)*rad, std::sin(an)*rad, u*1.1f + side*3), 4), fib2 = std::fabs(noise(Vec3(std::cos(an)*19, std::sin(an)*19, u*2.2f + side)));
            Vec3 iris = lerp(c2, c1, step01(.10f, .42f, u + .25f*fib))*(.72f + 1.5f*fib + .75f*fib2)*(1 + .35f*(1-step01(.02f, .10f, std::fabs(u-.34f + .1f*fib)))); iris = iris*lerpf(1.f, .16f, step01(.72f, 1.0f, u))*lerpf(.35f, 1.f, step01(0, .10f, u)); if (ir < pupil) iris = Vec3(.004f,.004f,.004f)*1.f; iris = lerp(Vec3(.004f,.004f,.004f), iris, step01(pupil-.12f, pupil+.15f, ir));
            { const Vec3 l(L[light == "soft" ? 1 : 0].x*side, L[light == "soft" ? 1 : 0].y, 0); const float glow = saturate(-(ix*l.x + iy*l.y)/5.f)*u; iris = iris*(1 + 1.5f*glow); }     // light gathered by the cornea falls on the far side
            Vec3 c = lerp(iris*1.25f, white, step01(5.25f, 6.15f, r + .18f*noise(g.p*900.f)))*e; if (was) c = (r > 5.9f ? Vec3(.66f,.61f,.55f) : r > 5.3f ? Vec3(.05f,.04f,.03f) : r > 1.9f ? Vec3(.13f,.10f,.05f) : Vec3(.003f,.003f,.003f))*e;
            const Vec3 h = nw*(2*dot(nw,v)) - v; const float F = .025f + .975f*std::pow(1 - saturate(dot(nw,v)), 5.f); const Vec3 l = L[light == "soft" ? 1 : 0], la = normalize(cross(Vec3(0,1,0), l)), lb = cross(l, la); const float bx = dot(h,la)/std::max(.05f,dot(h,l)), by = dot(h,lb)/std::max(.05f,dot(h,l)); const float box = dot(h,l) > .1f ? step01(.30f,.24f,std::fabs(bx))*step01(.36f,.30f,std::fabs(by))*(.35f + .65f*step01(.012f,.030f,std::fabs(bx))) : 0; c += (Vec3(1,.98f,.95f)*(box*26.f) + sky(h)*.8f)*(F*under); C[i] = c; continue; }
        const maps::Sample& m = M[i]; Vec3 c = E[i]*pow3(m.colour, .5f); const Vec3 n = N[i]; const float NoV = std::max(.05f, dot(n,v)), wide = m.rough*m.rough, tight = std::max(.03f, sq(m.rough*.62f)); const float f0 = .028f*m.shine, dim = shade.empty() ? 1.f : 1 - .5f*shade[i];
        for (int k = 0; k < 3; ++k) { const float NoL = dot(n, L[k]); if (NoL <= 0) continue; const Vec3 h = normalize(v + L[k]); const float NoH = saturate(dot(n,h)), F = f0 + (1-f0)*std::pow(1 - saturate(dot(v,h)), 5.f)*.6f, spread = k == 1 ? .10f : .035f; c += R.c[k]*(NoL*(g.sh[k]/255.f)*F*kPi*dim*(.72f*ggx(NoH,NoV,NoL,wide+spread) + .28f*ggx(NoH,NoV,NoL,tight+spread))); }
        { const Vec3 r = n*(2*dot(n,v)) - v; const float F = f0 + (std::max(1-m.rough,f0)-f0)*std::pow(1-NoV, 5.f); c += sky(r)*(F*std::pow(ao, 1.6f)*dim*1.1f); }
        if (m.fuzz > 0) { const float rim = std::pow(1 - saturate(dot(n0,v)), 3.2f); for (int k = 0; k < 3; ++k) c += R.c[k]*(rim*.045f*m.fuzz*saturate(dot(n0,L[k])*.7f+.3f)*(g.sh[k]/255.f)); }      // down on the skin, seen against the light
        C[i] = c; } });
    // ---- hair over it
    hair::draw(strands, S, px, toPixel, [&](size_t i, float depth, float cover, const hair::Strand& s, const Vec3& tan, float along) {
        const Hit& g = G[i]; if (g.id != kNone && dot(g.p-cam, look) < depth - (s.kind == hair::kLash ? .0002f : .0006f)) return; const Vec3 v = look*-1.f; Vec3 c = sky(Vec3(0,.4f,0))*s.colour*.55f; const float lit = s.kind == hair::kHead ? .85f : 1.f;
        for (int k = 0; k < 3; ++k) { const float sh = g.id == kNone ? 1.f : .25f + .75f*g.sh[k]/255.f, tl = dot(tan,L[k]), sn = std::sqrt(std::max(0.f,1-tl*tl)); const Vec3 h = normalize(L[k]+v); const float th = dot(tan,h) , sp = std::pow(std::max(0.f,1-sq(th+.06f)), 90.f), sp2 = std::pow(std::max(0.f,1-sq(th-.10f)), 24.f), face_ = s.kind == hair::kLash ? 1.f : saturate(dot(s.up, L[k])*.8f+.35f); c += R.c[k]*sh*lit*face_*(s.colour*(sn*.42f) + Vec3(1,1,1)*(sp*.018f) + s.colour*(sp2*.38f)); }
        C[i] = lerp(C[i], c*(.65f + .45f*along), saturate(cover)); });

    // ---- out
    if (!show.empty()) every(S, [&](int y) { for (int x = 0; x < S; ++x) { const size_t i = (size_t)y*S+x; if (G[i].id != kSkin) continue; const maps::Sample& m = M[i]; const float s = (1-m.rough)*m.shine; C[i] = show == "colour" ? m.colour : show == "shine" ? pow3(Vec3(s,s,s), 2.2f) : pow3((Vec3(dot(N[i]-G[i].N(),right), dot(N[i]-G[i].N(),up), 0)*1.2f + Vec3(.5f,.5f,.8f)), 2.2f); } });
    Image im(size, size, 3); every(size, [&](int y) { for (int x = 0; x < size; ++x) { Vec3 c(0,0,0); for (int k = 0; k < 4; ++k) { Vec3 q = C[(size_t)(y*2+(k>>1))*S + x*2+(k&1)]; if (show.empty()) { auto t = [](float v) { v *= .92f; return v*(1 + v/12.f)/(1 + v*.62f)*1.12f; }; q = Vec3(t(q.x),t(q.y),t(q.z)); } c += q*.25f; } uint8_t* o = im.at(x,y); const float e[3] = { c.x,c.y,c.z }; for (int k = 0; k < 3; ++k) { const float v = saturate(e[k]); o[k] = (uint8_t)(255*(v <= .0031308f ? 12.92f*v : 1.055f*std::pow(v,1/2.4f)-.055f) + .5f); } } });
    writePng(argv[1], im); printf("%s: %s, skin maps %.2f s for %.1f million points, all %.1f s\n", argv[1], way.c_str(), tSkin-tLoad, G.size()*1e-6, since()); return 0;
}
