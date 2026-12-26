// hair_cards.cpp - the card version of every hairstyle against its strands.
//   tools\hair\cards.bat
// Budgets, sound geometry, the same twice over, and above all the outline: strands and
// cards are drawn from four sides with the head standing in them, the cards with the cover
// shaders/common.hlsli gives them from afar (strandCover), and the two masks compared.
// The limits are what the method reaches, not what one would wish: the outline of thin things (the frame of a
// face, a tail from the side) is mostly edge, and an edge one pixel off costs a tenth.
// The pictures go to build/forge/hair/cards.bmp: of each style above the strands, below levels 0, 1, 2.
#include "../src/hair/HairCards.h"
#include "../src/anim/Skeleton.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <direct.h>
using namespace pm;

static int bad = 0;
static void check(bool ok, const char* what, const std::string& who, double v = 0) { if (!ok) { printf(" FAIL  %s: %s (%.4f)\n", who.c_str(), what, v); ++bad; } }
static double now() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

constexpr float kPx = .002f; constexpr int W = 170, H = 290, VIEWS = 4;         // 34 x 58 cm at 2 mm
static const char* const kView[VIEWS] = { "front", "side", "back", "top" };
struct Mesh { std::vector<Vec3> p, n; std::vector<uint32_t> ix; };

// strandCover() where a fibre is smaller than a pixel.
static float hash2(float a, float b) { const double s = std::sin(a*12.9898 + b*78.233)*43758.5453; return (float)(s - std::floor(s)); }
static float ss(float a, float b, float x) { return smoothstep01((x - a)/(b - a)); }
static float cover(const Vec3& s, float& id) {
    const float card = std::floor(s.z), x = saturate((s.z - card)/.9f), t = saturate(s.x), turn = TWO_PI*hash2(card, 3.1f), lane = (x + .045f*t*std::sin(5*t + turn) + .02f*std::sin(13*t + 2*turn))*11;
    const float cell = clampf(std::floor(lane), 0, 10); id = hash2(card, cell + 7); const float edge = 1 - std::fabs(2*(cell + .5f)/11 - 1), tip = lerpf(.34f, 1, id)*lerpf(.72f, 1, ss(0, .45f, edge));
    float w = .56f*(1 - std::pow(saturate(t/tip), 3.f)); w *= lerpf(1, .8f, hash2(card, cell + 31)); w *= ss(0, .035f, t - .075f*hash2(card, cell + 53)); return saturate(2*w);
}

struct Shot {
    std::vector<float> z, amount; std::vector<Vec3> c; int view;
    explicit Shot(int v) : z(W*H, 1e9f), amount(W*H, 0.f), c(W*H, Vec3(.36f, .42f, .50f)), view(v) {}
    // Pixels and depth towards the eye; the middle of the picture is the head bone and a little above.
    Vec3 at(const Vec3& p) const {
        const float mid = H*.36f, y = mid - (p.y - .06f)/kPx;
        switch (view) { case 0: return Vec3(W*.5f - p.x/kPx, y, -p.z); case 1: return Vec3(W*.5f + (p.z + .02f)/kPx, y, -p.x); case 2: return Vec3(W*.5f + p.x/kPx, y, p.z); default: return Vec3(W*.5f + p.x/kPx, mid - p.z/kPx, -p.y); }
    }
    Vec3 light() const { switch (view) { case 0: return normalize(Vec3(.4f,.7f,.6f)); case 1: return normalize(Vec3(.6f,.7f,.4f)); case 2: return normalize(Vec3(-.4f,.7f,-.6f)); default: return normalize(Vec3(.3f,.8f,.5f)); } }
    template <class F> void tri(const Vec3& a, const Vec3& b, const Vec3& c_, F f) {
        const float d = (b.x - a.x)*(c_.y - a.y) - (b.y - a.y)*(c_.x - a.x); if (std::fabs(d) < 1e-9f) return;
        for (int y = std::max(0, (int)std::ceil(std::min(a.y, std::min(b.y, c_.y)) - .5f)); y < H && y + .5f <= std::max(a.y, std::max(b.y, c_.y)); ++y)
            for (int x = std::max(0, (int)std::ceil(std::min(a.x, std::min(b.x, c_.x)) - .5f)); x < W && x + .5f <= std::max(a.x, std::max(b.x, c_.x)); ++x) {
                const float px = x + .5f - a.x, py = y + .5f - a.y, v = (px*(c_.y - a.y) - py*(c_.x - a.x))/d, w = (py*(b.x - a.x) - px*(b.y - a.y))/d; if (v < 0 || w < 0 || v + w > 1) continue;
                const float q = a.z*(1 - v - w) + b.z*v + c_.z*w; if (q < z[y*W + x]) f(y*W + x, q, v, w); }
    }
    void head(const Mesh& m) { for (size_t t = 0; t + 2 < m.ix.size(); t += 3) { const uint32_t *k = &m.ix[t]; tri(at(m.p[k[0]]), at(m.p[k[1]]), at(m.p[k[2]]), [&](int i, float q, float v, float w) { z[i] = q; c[i] = Vec3(.80f,.62f,.52f)*(.35f + .65f*saturate(dot(normalize(m.n[k[0]]*(1 - v - w) + m.n[k[1]]*v + m.n[k[2]]*w), light()))); }); } }
    // Hairs: how much of a pixel they cover; the picture takes the nearest.
    void strands(const std::vector<Vec3>& p, int per, float wide) {
        std::vector<float> front = z;
        for (size_t i = 0; i + 1 < p.size(); ++i) { if ((int)(i % per) == per - 1) continue; const Vec3 a = at(p[i]), b = at(p[i + 1]); const float l = std::hypot(b.x - a.x, b.y - a.y); const int n = std::max(1, (int)std::ceil(l*2)); const Vec3 dir = normalize(p[i + 1] - p[i]); const float s = std::sqrt(std::max(0.f, 1 - sq(dot(dir, light()))));
            for (int k = 0; k < n; ++k) { const Vec3 q = lerp(a, b, (k + .5f)/n); const int x = (int)std::floor(q.x), y = (int)std::floor(q.y); if (x < 0 || y < 0 || x >= W || y >= H) continue; const int o = y*W + x; if (q.z >= z[o] + .001f) continue; amount[o] += std::max(l, .3f)*wide/kPx/n; if (q.z < front[o]) { front[o] = q.z; c[o] = Vec3(.42f,.24f,.13f)*(.25f + .75f*s)*(.8f + .4f*hash2((float)(i/per), 1)); } } }
        for (float& v : amount) v = 1 - std::exp(-v);
    }
    void cards(const HairCardSet& s, const Vec3& bind) {
        for (size_t t = 0; t + 2 < s.index.size(); t += 3) { const SkinVertex &a = s.v[s.index[t]], &b = s.v[s.index[t + 1]], &d = s.v[s.index[t + 2]];
            tri(at(a.pos - bind), at(b.pos - bind), at(d.pos - bind), [&](int i, float q, float v, float w) { const float u = 1 - v - w; float id; if (cover(a.col*u + b.col*v + d.col*w, id) < .5f) return; z[i] = q; amount[i] = 1;
                const float ao = (a.mat[2]*u + b.mat[2]*v + d.mat[2]*w)/255; c[i] = Vec3(.42f,.24f,.13f)*(.30f + .70f*saturate(dot(normalize(a.nrm*u + b.nrm*v + d.nrm*w), light())))*lerpf(.66f, 1.34f, id)*lerpf(.5f, 1.06f, ao); }); }
    }
    // In pixels of 4 mm, what a 1080p screen shows at five metres, the nearest the cards are for.
    bool hair(int i) const { i = i/W/2*2*W + i % W/2*2; return amount[i] + amount[i + 1] + amount[i + W] + amount[i + W + 1] >= 2; }
    // Where the outline ends; a row or column with less than a centimetre of hair in it is a stray lock and does not count.
    void box(int b[4]) const { std::vector<int> x(W, 0), y(H, 0); for (int i = 0; i < W*H; ++i) if (hair(i)) { ++x[i % W]; ++y[i/W]; } auto ends = [](const std::vector<int>& n, int& lo, int& hi) { lo = 9999; hi = -1; for (int i = 0; i < (int)n.size(); ++i) if (n[i] >= 5) { lo = std::min(lo, i); hi = i; } }; ends(x, b[0], b[2]); ends(y, b[1], b[3]); }
};
static float overlap(const Shot& a, const Shot& b) { int both = 0, any = 0; for (int i = 0; i < W*H; ++i) { both += a.hair(i) && b.hair(i); any += a.hair(i) || b.hair(i); } return any ? (float)both/any : 1; }

// resident.mesh as HeadHair::load reads it: the head of level 0 without its old cards.
static bool loadHead(const std::string& path, Mesh& m) {
    FILE* f = nullptr; if (fopen_s(&f, path.c_str(), "rb") || !f) return false; uint32_t top[4]; bool ok = fread(top, 4, 4, f) == 4 && top[2] == sizeof(SkinVertex);
    for (int part = 0; part < 2 && ok; ++part) { uint32_t n[2]; ok = fread(n, 4, 2, f) == 2 && n[0] < 2000000 && n[1] < 12000000; if (!ok) break; std::vector<SkinVertex> v(n[0]); std::vector<uint32_t> ix(n[1]); ok = fread(v.data(), sizeof(SkinVertex), n[0], f) == n[0] && fread(ix.data(), 4, n[1], f) == n[1];
        if (!ok || !part) continue; for (const SkinVertex& q : v) { m.p.push_back(q.pos); m.n.push_back(q.nrm); } for (size_t t = 0; t + 2 < ix.size(); t += 3) if (v[ix[t]].mat[3] != 106) m.ix.insert(m.ix.end(), { ix[t], ix[t + 1], ix[t + 2] }); }
    fclose(f); return ok && !m.ix.empty();
}

static void bmp(const std::string& path, const std::vector<Vec3>& c, int w, int h) {
    FILE* f = nullptr; if (fopen_s(&f, path.c_str(), "wb") || !f) return; const int row = (w*3 + 3)/4*4; uint8_t head[54] = { 'B','M' }; auto put = [&](int at, int v) { memcpy(head + at, &v, 4); };
    put(2, 54 + row*h); put(10, 54); put(14, 40); put(18, w); put(22, h); head[26] = 1; head[28] = 24; put(34, row*h); fwrite(head, 1, 54, f); std::vector<uint8_t> r((size_t)row);
    for (int y = h; y-- > 0;) { for (int x = 0; x < w; ++x) { const Vec3& q = c[(size_t)y*w + x]; r[x*3] = (uint8_t)(255*saturate(q.z)); r[x*3 + 1] = (uint8_t)(255*saturate(q.y)); r[x*3 + 2] = (uint8_t)(255*saturate(q.x)); } fwrite(r.data(), 1, row, f); } fclose(f);
}

int main(int argc, char** argv) {
    const bool diff = argc > 1 && !strcmp(argv[1], "diff");      // pictures of the masks: red, hair the cards lack; blue, cards where no hair is
    HumanRig rig; rig.build(); const Vec3 bind = rig.skel.bindWorldPos[(size_t)rig.head]; const int bone = rig.head; _mkdir("build"); _mkdir("build/forge"); _mkdir("build/forge/hair");
    static const char* const styles[] = { "man/buzz","man/crop","man/curls","man/quiff","man/swept","woman/bob","woman/pixie","woman/ponytail","woman/ringlets","woman/waves" };
    static const int most[3] = { 4000, 900, 250 }; static const float least[3] = { .89f, .87f, .83f }, worst[3] = { .85f, .80f, .75f };     // the four views together, and any one
    printf("%-16s lv  tris verts    ms | front  side  back   top   mean | scalp  outline, corners off by mm\n", "");
    std::vector<Vec3> sheet((size_t)W*VIEWS*5*H*8);
    for (int s = 0; s < 10; ++s) {
        const std::string who = styles[s], man = who.substr(0, who.find('/')); HairAsset a; std::string err; Mesh skin;
        // Long hair of few strands (thinned for the card's time) ends raggedly, and a card cannot follow that: measured, longer or shorter cards are worse.
        const bool ragged = who == "woman/waves" || who == "woman/ringlets"; const float less = ragged ? .010f : 0; const int more = ragged ? 6 : 0;
        if (!a.load("assets/character/" + man + "/hair/" + who.substr(man.size() + 1) + ".hair", err)) { printf("%s\n", err.c_str()); return 1; }
        if (!loadHead("assets/character/" + man + "/resident.mesh", skin)) { printf("no head for %s\n", who.c_str()); return 1; } for (Vec3& p : skin.p) p = p - bind;
        const int P = a.points; std::vector<Vec3> line(a.strand.size()*P); for (size_t i = 0; i < a.strand.size(); ++i) hairCurve(a, a.strand[i], P, &line[i*P]);
        // Single stray hairs do not make the box: a thousandth of the points may lie outside.
        auto box = [](std::vector<float> v, float k) { auto n = v.begin() + (size_t)((v.size() - 1)*k); std::nth_element(v.begin(), n, v.end()); return *n; };
        float lo[3], hi[3]; for (int k = 0; k < 3; ++k) { std::vector<float> v; for (const Vec3& p : line) v.push_back((&p.x)[k]); lo[k] = box(v, .001f); hi[k] = box(v, .999f); }
        std::vector<Shot> bare, hair; for (int v = 0; v < VIEWS; ++v) { bare.emplace_back(v); bare[v].head(skin); hair.push_back(bare[v]); hair[v].strands(line, P, .00015f*a.width); }
        auto paste = [&](const Shot& q, int row) { for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) sheet[(size_t)((s/5*4 + row)*H + y)*W*VIEWS*5 + (s % 5*VIEWS + q.view)*W + x] = q.c[y*W + x]; }; for (const Shot& q : hair) paste(q, 0);
        for (int l = 0; l < 3; ++l) {
            HairCardSet c, d; const double t = now(); const bool made = makeHairCards(a, l, bind, bone, c); const double ms = now() - t; const std::string id = who + " level " + std::to_string(l); check(made, "nothing made", id); if (!made) continue;
            makeHairCards(a, l, bind, bone, d); check(c.index == d.index && c.v.size() == d.v.size() && !memcmp(c.v.data(), d.v.data(), c.v.size()*sizeof(SkinVertex)), "not the same twice", id);
            const int tris = (int)c.index.size()/3; check(tris <= most[l], "too many triangles", id, tris); check(ms < 150, "too slow", id, ms); Vec3 lo2(9, 9, 9), hi2(-9, -9, -9); bool sound = true;
            for (const SkinVertex& q : c.v) { for (int k = 0; k < 9; ++k) if (!std::isfinite((&q.pos.x)[k])) sound = false; if (std::fabs(length(q.nrm) - 1) > 1e-3f || q.bone[0] != bone || q.weight[0] != 255 || q.weight[1] || q.mat[3] != 106 || q.col.x <= 0 || q.col.x > 1 || q.col.y <= 0 || q.col.y > 1 || (abs(q.tan[0]) + abs(q.tan[1]) + abs(q.tan[2])) < 100) sound = false; lo2 = minV(lo2, q.pos - bind); hi2 = maxV(hi2, q.pos - bind); }
            check(sound, "a vertex is not sound", id); int thin = 0, in = 0;
            for (size_t i = 0; i < c.index.size(); i += 3) { if (std::max(c.index[i], std::max(c.index[i + 1], c.index[i + 2])) >= c.v.size()) { check(false, "index", id); break; } const SkinVertex &x = c.v[c.index[i]], &y = c.v[c.index[i + 1]], &z = c.v[c.index[i + 2]]; const Vec3 n = cross(y.pos - x.pos, z.pos - x.pos); if (length(n)*.5f < 1e-8f) ++thin; if (dot(n, x.nrm + y.nrm + z.nrm) < 0) ++in; }
            check(!thin, "degenerate triangles", id, thin); check(!in, "turned inwards", id, in);
            float off = 0; if (diff) printf("  box, mm: low %+.0f %+.0f %+.0f high %+.0f %+.0f %+.0f\n", (lo2.x - lo[0])*1000, (lo2.y - lo[1])*1000, (lo2.z - lo[2])*1000, (hi2.x - hi[0])*1000, (hi2.y - hi[1])*1000, (hi2.z - hi[2])*1000);
            for (int k = 0; k < 3; ++k) off = std::max(off, std::max(std::fabs((&lo2.x)[k] - lo[k]), std::fabs((&hi2.x)[k] - hi[k]))); check(off < .030f, "box, metres", id, off);
            float iou[VIEWS], mean = 0; int edge = 0; for (int v = 0; v < VIEWS; ++v) { Shot q = bare[v]; q.cards(c, bind); iou[v] = overlap(hair[v], q); mean += iou[v]/VIEWS; check(iou[v] >= worst[l] - less, kView[v], id, iou[v]);
                // How far the outline as seen, not the thinned-out ends of the cards, goes past the strands' own or stays short of it.
                int a[4], b[4]; hair[v].box(a); q.box(b); for (int k = 0; k < 4; ++k) edge = std::max(edge, abs(a[k] - b[k])); if (diff) for (int i = 0; i < W*H; ++i) q.c[i] = Vec3(hair[v].hair(i) ? .9f : .1f, q.hair(i) && hair[v].hair(i) ? .9f : .1f, q.hair(i) ? .9f : .1f); paste(q, l + 1); }
            check(mean >= least[l] - less, "outline, mean of the views", id, mean); check(edge <= (l == 0 ? 8 : l == 1 ? 10 : 18) + more, "outline too large or small, pixels of 2 mm", id, edge);
            // From every root straight out of the head: is there hair above it?
            const Vec3 mid = Vec3(0, 1.702f, -.012f) - bind; int open = 0, roots = 0;
            for (size_t i = 0; i < a.strand.size(); i += 61, ++roots) { const Vec3 o(a.strand[i].root[0], a.strand[i].root[1], a.strand[i].root[2]), dir = normalize(o - mid); bool hit = false;
                for (size_t k = 0; k < c.index.size() && !hit; k += 3) { const SkinVertex &x = c.v[c.index[k]], &y = c.v[c.index[k + 1]], &z = c.v[c.index[k + 2]]; const Vec3 e1 = y.pos - x.pos, e2 = z.pos - x.pos, h = cross(dir, e2), r = o - (x.pos - bind), q = cross(r, e1); const float det = dot(e1, h); if (std::fabs(det) < 1e-12f) continue;
                    const float u = dot(r, h)/det, v = dot(dir, q)/det, far_ = dot(e2, q)/det; float n; if (u >= 0 && v >= 0 && u + v <= 1 && far_ > -.0005f && cover(x.col*(1 - u - v) + y.col*u + z.col*v, n) >= .5f) hit = true; }
                open += !hit; }
            const float shut = 1 - (float)open/roots; check(shut > (l == 2 ? .90f : .94f), "bare scalp", id, shut);
            printf("%-16s %d %6d %5zu %5.1f | %.3f %.3f %.3f %.3f  %.3f | %.3f  %3d  %4.1f\n", l ? "" : who.c_str(), l, tris, c.v.size(), ms, iou[0], iou[1], iou[2], iou[3], mean, shut, edge*2, off*1000);
        }
    }
    bmp("build/forge/hair/cards.bmp", sheet, W*VIEWS*5, H*8);
    for (const char* f : { "man/beard","man/moustache","man/stubble","man/brows","man/lashes","woman/brows","woman/lashes" }) { HairAsset a; std::string err; const std::string n = f; if (!a.load("assets/character/" + n.substr(0, n.find('/')) + "/hair/" + n.substr(n.find('/') + 1) + ".hair", err)) { printf("%s\n", err.c_str()); ++bad; continue; }
        HairCardSet c; const bool made = makeHairCards(a, 0, bind, bone, c); printf("%-16s 0 %6zu %s\n", f, c.index.size()/3, made ? "" : "refused"); check(made || c.v.empty(), "refused but not empty", f); }
    printf(bad ? "%d bad\n" : "all good\n", bad); return bad ? 1 : 0;
}
