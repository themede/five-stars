// =============================================================================
//  Facades.cpp - where everything goes on a house.
//
//  Input: the buildings City authored - a mass, a street side, a variant.
//  Output: a wall mesh with holes in it, and a list of module instances sorted
//  per face. Every decision comes out of a hash of the building's own index, so
//  the town is the same town every time and no two neighbours are alike.
// =============================================================================
#include "Facades.h"
#include "City.h"
#include <algorithm>
#include <cmath>

namespace pm {

namespace {

float hash01(int a, int b, int c) {
    uint32_t h = (uint32_t)a * 374761393u + (uint32_t)b * 668265263u + (uint32_t)c * 2147483647u + 12345u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; h *= 2246822519u; h ^= h >> 13;
    return (float)(h & 0xffffff) / (float)0xffffff;
}
Vec3 srgb(float r, float g, float b) {
    auto f = [](float s) { return s <= 0.04045f ? s / 12.92f : std::pow((s + 0.055f) / 1.055f, 2.4f); };
    return Vec3(f(r), f(g), f(b));
}

int8_t  q8(float v)  { return (int8_t)clampf(v * 127.0f + (v < 0 ? -0.5f : 0.5f), -127.0f, 127.0f); }
int16_t q16(float v) { return (int16_t)clampf(v * 32767.0f + (v < 0 ? -0.5f : 0.5f), -32767.0f, 32767.0f); }

struct Rect  { float x0, x1, y0, y1; };
struct Ledge { float x0, x1, y; };

struct Placed { FModule m; FacadeInstance i; };

// One wall of one building while it is being designed. Local x runs to the LEFT
// of somebody facing the wall, y up, z out - the frame the modules are in.
struct FaceWork {
    Vec3  o, ax, az;                  // bottom middle; local x and z in the world
    float yawC = 1, yawS = 0;
    float W = 0, H = 0;               // the wall's full width, and how high it goes
    FMat  mat = FMat::Wall;
    FTint tint = FTint::Wall;
    uint8_t flags = 0;
    float plinth = 0.0f;              // below this the wall is trim stone
    std::vector<Rect>   holes;
    std::vector<Ledge>  ledges;
    std::vector<Placed> put;

    Vec3 at(float x, float y, float z) const { return o + ax * x + Vec3(0, y, 0) + az * z; }
};

} // namespace

struct FacadeLayout {
    Facades& f;
    const City& city;
    explicit FacadeLayout(Facades& facades, const City& c) : f(facades), city(c) {}

    int  bi = 0;                      // building being laid out
    int  salt = 0;
    FacadeBuilding* cur = nullptr;
    float rnd(int k) { return hash01(bi, k, 77); }
    int   pick(int k, int n) { return std::min(n - 1, (int)(rnd(k) * (float)n)); }

    // ---------------------------------------------------------------- frames
    static FaceWork frame(const Vec3& center, const Vec3& half, const Vec3& out) {
        FaceWork w;
        const bool ew = std::fabs(out.x) > 0.5f;
        w.o = Vec3(center.x, center.y - half.y, center.z) + out * (ew ? half.x : half.z);
        w.yawS = out.x; w.yawC = out.z;
        w.az = out;
        w.ax = Vec3(w.yawC, 0, -w.yawS);
        w.W = 2.0f * (ew ? half.z : half.x);
        w.H = 2.0f * half.y;
        return w;
    }

    void add(FaceWork& w, FModule m, float x, float y, float z, const Vec3& half, float misc = 0.0f) {
        Placed p;
        p.m = m;
        p.i.pos = w.at(x, y, z);
        p.i.half = half;
        p.i.c = w.yawC; p.i.s = w.yawS;
        p.i.building = (float)bi;
        const int id = (int)(w.put.size()) + salt * 1000;
        p.i.seed = hash01(bi, id, 5);
        p.i.lit  = hash01(bi, id, 6);
        p.i.misc = misc != 0.0f ? misc : hash01(bi, id, 7);
        w.put.push_back(p);
    }

    // A window and everything that belongs to it. y is the bottom of the hole.
    void window(FaceWork& w, float x, float y, float ww, float hh, FModule win,
                FModule sill, FModule lintel) {
        w.holes.push_back({ x - ww * .5f, x + ww * .5f, y, y + hh });
        add(w, win, x, y + hh * .5f, 0, Vec3(ww * .5f, hh * .5f, 1));
        if (sill != FModule::Count) {
            add(w, sill, x, y, 0, Vec3(ww * .5f, 1, 1));
            w.ledges.push_back({ x - ww * .5f - .085f, x + ww * .5f + .085f, y - .11f });
        }
        if (lintel != FModule::Count) {
            const bool arch = lintel == FModule::LintelArch || lintel == FModule::ArchBrick || lintel == FModule::ArchFill;
            add(w, lintel, x, y + hh, 0, arch ? Vec3(ww * .5f, ww * .5f, 1) : Vec3(ww * .5f, 1, 1));
        }
    }
    void strip(FaceWork& w, FModule m, float x0, float x1, float y, float z = 0.0f) {
        if (x1 - x0 < 0.05f) return;
        add(w, m, .5f * (x0 + x1), y, z, Vec3(.5f * (x1 - x0), 1, 1));
        w.ledges.push_back({ x0, x1, y });
    }
    // A moulding along the wall at y, broken where a hole is in the way.
    void brokenStrip(FaceWork& w, FModule m, float x0, float x1, float y, float above, const std::vector<Rect>& extra) {
        std::vector<std::pair<float, float>> cut;
        for (const Rect& r : w.holes) if (r.y0 < y + above && r.y1 > y) cut.push_back({ r.x0 - .02f, r.x1 + .02f });
        for (const Rect& r : extra) cut.push_back({ r.x0, r.x1 });
        std::sort(cut.begin(), cut.end());
        float x = x0;
        for (const auto& c : cut) {
            if (c.first > x + .12f) strip(w, m, x, std::min(c.first, x1), y);
            x = std::max(x, c.second);
        }
        if (x1 > x + .12f) strip(w, m, x, x1, y);
    }

    // ---------------------------------------------------------------- walls
    void wallVertex(FacadeMesh& m, const Vec3& p, const Vec3& n, const Vec3& t, FMat mat, FTint tint,
                    uint8_t flags, float ao, float sd, float sx) {
        FacadeVertex v;
        v.pos = p;
        v.nrm[0] = q8(n.x); v.nrm[1] = q8(n.y); v.nrm[2] = q8(n.z);
        v.tan[0] = q8(t.x); v.tan[1] = q8(t.y); v.tan[2] = q8(t.z);
        v.tan[3] = (int8_t)bi;                       // walls carry their building here
        const Vec3 b = cross(n, t);
        v.uv[0] = dot(p, t); v.uv[1] = dot(p, b);
        v.mat[0] = (uint8_t)mat; v.mat[1] = (uint8_t)tint;
        v.mat[2] = (uint8_t)(saturate(ao) * 255.0f + .5f); v.mat[3] = flags;
        v.wx[0] = sd < 0 ? (int16_t)-32767 : q16(sd / 32.0f);
        v.wx[1] = q16(sx * .25f);
        m.verts.push_back(v);
    }
    void quad(FacadeMesh& m, const Vec3 p[4], const Vec3& n, FMat mat, FTint tint, uint8_t flags,
              const float sd[4] = nullptr, const float sx[4] = nullptr, float ao0 = 1, float ao1 = 1) {
        const Vec3 t = std::fabs(n.y) < .75f ? normalize(cross(n, Vec3(0, 1, 0))) : Vec3(-1, 0, 0);
        const uint32_t b = (uint32_t)m.verts.size();
        for (int i = 0; i < 4; ++i)
            wallVertex(m, p[i], n, t, mat, tint, flags, (i < 2) ? ao0 : ao1, sd ? sd[i] : -1.0f, sx ? sx[i] : 0.0f);
        const Vec3 g = cross(p[1] - p[0], p[2] - p[0]);
        const bool flip = dot(g, n) < 0;
        const uint32_t a[6] = { 0, 1, 2, 0, 2, 3 }, c[6] = { 0, 2, 1, 0, 3, 2 };
        for (int i = 0; i < 6; ++i) m.idx.push_back(b + (flip ? c[i] : a[i]));
    }
    static void cuts(std::vector<float>& c, float lo, float hi) {
        std::sort(c.begin(), c.end());
        std::vector<float> o;
        for (float v : c) {
            v = clampf(v, lo, hi);
            if (o.empty() || v - o.back() > .012f) o.push_back(v);
        }
        c = o;
    }

    void emitWall(FaceWork& w) {
        std::vector<float> xs{ -w.W * .5f, w.W * .5f }, ys{ 0.0f, w.H };
        if (w.plinth > 0) ys.push_back(w.plinth);
        for (const Rect& r : w.holes) { xs.push_back(r.x0); xs.push_back(r.x1); ys.push_back(r.y0); ys.push_back(r.y1); }
        for (const Ledge& l : w.ledges) { xs.push_back(l.x0); xs.push_back(l.x1); ys.push_back(l.y); }
        cuts(xs, -w.W * .5f, w.W * .5f);
        cuts(ys, 0.0f, w.H);
        auto inHole = [&](float x, float y) {
            for (const Rect& r : w.holes) if (x > r.x0 && x < r.x1 && y > r.y0 && y < r.y1) return true;
            return false;
        };
        const Vec3 n = w.az;
        for (size_t i = 0; i + 1 < xs.size(); ++i) {
            float x0 = xs[i], x1 = xs[i + 1];
            const float xm = .5f * (x0 + x1);
            // A hair past the corner, so a T junction there never shows the sky.
            const float e0 = i == 0 ? -.0015f : 0.0f, e1 = i + 2 == xs.size() ? .0015f : 0.0f;
            // Merge cells of a column while nothing changes: far fewer quads.
            size_t j = 0;
            while (j + 1 < ys.size()) {
                if (inHole(xm, .5f * (ys[j] + ys[j + 1]))) { ++j; continue; }
                auto ledgeOver = [&](float y) {
                    int best = -1; float by = 1e9f;
                    for (size_t k = 0; k < w.ledges.size(); ++k) {
                        const Ledge& l = w.ledges[k];
                        if (l.y >= y && xm > l.x0 && xm < l.x1 && l.y < by) { by = l.y; best = (int)k; }
                    }
                    return best;
                };
                const int ld = ledgeOver(.5f * (ys[j] + ys[j + 1]));
                const bool pl = w.plinth > 0 && .5f * (ys[j] + ys[j + 1]) < w.plinth;
                size_t k = j + 1;
                while (k + 1 < ys.size()) {
                    const float ym = .5f * (ys[k] + ys[k + 1]);
                    if (inHole(xm, ym) || ledgeOver(ym) != ld || (w.plinth > 0 && (ym < w.plinth) != pl)) break;
                    ++k;
                }
                const float y0 = ys[j], y1 = ys[k];
                Vec3 p[4] = { w.at(x0 + e0, y0, 0), w.at(x1 + e1, y0, 0), w.at(x1 + e1, y1, 0), w.at(x0 + e0, y1, 0) };
                float sd[4] = { -1, -1, -1, -1 }, sx[4] = { 0, 0, 0, 0 };
                if (ld >= 0) {
                    const Ledge& l = w.ledges[(size_t)ld];
                    sd[0] = sd[1] = l.y - y0; sd[2] = sd[3] = l.y - y1;
                    const float hw = .5f * (l.x1 - l.x0), cx = .5f * (l.x0 + l.x1);
                    if (hw < 1.4f) { sx[0] = sx[3] = (x0 - cx) / hw; sx[1] = sx[2] = (x1 - cx) / hw; }
                    else for (float& q : sx) q = 3.0f;         // a long ledge has no ends worth streaking
                }
                if (pl) quad(f.m_walls, p, n, FMat::Trim, FTint::Trim, (uint8_t)(FF_Ashlar | FF_Parallax), sd, sx);
                else    quad(f.m_walls, p, n, w.mat, w.tint, w.flags, sd, sx);
                quad(f.m_proxy, p, n, FMat::Wall, FTint::Wall, 0);
                j = k;
            }
        }
        for (const Rect& r : w.holes) {      // what is behind a hole, for the shadow passes
            Vec3 p[4] = { w.at(r.x0, r.y0, -.20f), w.at(r.x1, r.y0, -.20f), w.at(r.x1, r.y1, -.20f), w.at(r.x0, r.y1, -.20f) };
            quad(f.m_proxy, p, n, FMat::Wall, FTint::Wall, 0);
        }
    }
    void roof(const Vec3& c, const Vec3& h, float y, float top) {
        const float t = .30f;
        Vec3 p[4] = { Vec3(c.x - h.x, y, c.z - h.z), Vec3(c.x + h.x, y, c.z - h.z), Vec3(c.x + h.x, y, c.z + h.z), Vec3(c.x - h.x, y, c.z + h.z) };
        quad(f.m_walls, p, Vec3(0, 1, 0), FMat::Roof, FTint::Tar, 0);
        quad(f.m_proxy, p, Vec3(0, 1, 0), FMat::Roof, FTint::Tar, 0);
        if (top <= y) return;
        const Vec3 dirs[4] = { Vec3(1, 0, 0), Vec3(-1, 0, 0), Vec3(0, 0, 1), Vec3(0, 0, -1) };
        for (const Vec3& d : dirs) {         // the parapet's inner face
            const bool ew = d.x != 0;
            const Vec3 side = ew ? Vec3(0, 0, 1) : Vec3(1, 0, 0);
            const float hw = ew ? h.z : h.x, hd = (ew ? h.x : h.z) - t;
            const Vec3 b = Vec3(c.x, 0, c.z) + d * hd;
            Vec3 q[4] = { b - side * hw + Vec3(0, y, 0), b + side * hw + Vec3(0, y, 0), b + side * hw + Vec3(0, top, 0), b - side * hw + Vec3(0, top, 0) };
            quad(f.m_walls, q, -d, FMat::Side, FTint::Side, 0, nullptr, nullptr, .6f, 1.0f);
        }
    }

    // --------------------------------------------------------------- output
    void flush(int slot, FaceWork& w) {
        FacadeFace& ff = cur->faces[slot];
        ff.center = w.at(0, w.H * .5f, 0);
        ff.out = w.az;
        ff.halfW = w.W * .5f; ff.halfH = w.H * .5f;
        std::stable_sort(w.put.begin(), w.put.end(), [](const Placed& a, const Placed& b) { return (int)a.m < (int)b.m; });
        ff.firstInstance = (int)f.m_instances.size();
        ff.instanceCount = (int)w.put.size();
        for (const Placed& p : w.put) {
            f.m_instances.push_back(p.i);
            f.m_instModule.push_back((uint8_t)p.m);
        }
    }
    void setc(int k, const Vec3& c, float w) { float* q = cur->constants[k]; q[0] = c.x; q[1] = c.y; q[2] = c.z; q[3] = w; }

    // Is there a building within `reach` on that side? A blind side wall otherwise
    // looks at nothing, and a wall with windows would look at a wall.
    bool crowded(const CityFacade& b, const Vec3& out, float reach) const {
        for (const CityFacade& o : city.facades()) {
            const Vec3 d = o.center - b.center;
            if (std::fabs(d.x) < .1f && std::fabs(d.z) < .1f) continue;
            const bool ew = std::fabs(out.x) > .5f;
            const float along = ew ? d.x * out.x : d.z * out.z;
            const float gap = along - (ew ? b.half.x + o.half.x : b.half.z + o.half.z);
            const float lat = ew ? std::fabs(d.z) - (b.half.z + o.half.z) : std::fabs(d.x) - (b.half.x + o.half.x);
            if (along > 0 && gap < reach && lat < -1.0f) return true;
        }
        return false;
    }

    // ================================================================ a house
    enum Style { Brownstone = 0, Federal, Tenement, Stucco, Painted, kStyles };

    void house(const CityFacade& cb, Style st, int colour) {
        const bool ew = std::fabs(cb.out.x) > .5f;
        const float H = cb.half.y * 2.0f;
        FaceWork fr = frame(cb.center, cb.half, cb.out);
        const float W = fr.W;

        // ---- colours ----
        struct Pair { Vec3 a, b; };
        const Pair brick[6] = { { srgb(.52f,.265f,.195f), srgb(.40f,.205f,.160f) }, { srgb(.42f,.215f,.180f), srgb(.31f,.165f,.145f) },
                                { srgb(.60f,.345f,.235f), srgb(.49f,.265f,.185f) }, { srgb(.68f,.57f,.43f), srgb(.58f,.475f,.35f) },
                                { srgb(.43f,.315f,.25f), srgb(.33f,.245f,.20f) }, { srgb(.47f,.30f,.265f), srgb(.36f,.235f,.22f) } };
        const Pair brown[4] = { { srgb(.455f,.32f,.245f), srgb(.395f,.275f,.21f) }, { srgb(.395f,.28f,.225f), srgb(.34f,.24f,.195f) },
                                { srgb(.52f,.39f,.305f), srgb(.46f,.34f,.265f) }, { srgb(.47f,.345f,.28f), srgb(.40f,.30f,.245f) } };
        const Vec3 stucco[5] = { srgb(.83f,.78f,.67f), srgb(.70f,.70f,.67f), srgb(.82f,.72f,.54f), srgb(.79f,.665f,.585f), srgb(.68f,.715f,.63f) };
        const Vec3 paintc[5] = { srgb(.82f,.81f,.77f), srgb(.60f,.61f,.61f), srgb(.43f,.49f,.56f), srgb(.74f,.68f,.55f), srgb(.52f,.19f,.15f) };
        const Vec3 frames[6] = { srgb(.84f,.83f,.79f), srgb(.085f,.085f,.09f), srgb(.10f,.19f,.15f), srgb(.21f,.14f,.10f), srgb(.80f,.75f,.63f), srgb(.30f,.33f,.35f) };
        const Vec3 doors[8] = { srgb(.07f,.07f,.075f), srgb(.06f,.16f,.12f), srgb(.45f,.08f,.065f), srgb(.07f,.12f,.24f), srgb(.10f,.30f,.32f), srgb(.36f,.20f,.11f), srgb(.70f,.60f,.20f), srgb(.28f,.10f,.14f) };
        const Vec3 corn[6] = { srgb(.28f,.20f,.15f), srgb(.12f,.17f,.145f), srgb(.10f,.10f,.105f), srgb(.74f,.70f,.60f), srgb(.36f,.39f,.38f), srgb(.34f,.15f,.12f) };
        const Vec3 acc[6] = { srgb(.52f,.10f,.085f), srgb(.09f,.28f,.17f), srgb(.10f,.18f,.38f), srgb(.66f,.40f,.10f), srgb(.14f,.15f,.17f), srgb(.50f,.16f,.26f) };
        const Pair side = brick[(colour + 1 + pick(3, 2) * 3) % 6];

        FMat wall = FMat::BrickFace, trim = FMat::Limestone;
        float wallFlags = 0, course = .40f;
        Pair wc = brick[colour % 6];
        Vec3 trimc = srgb(.74f,.70f,.62f);
        switch (st) {
        case Brownstone: wall = FMat::Brownstone; trim = FMat::Brownstone; wc = brown[colour % 4]; trimc = lerp(wc.a, wc.b, .3f) * 1.02f; wallFlags = 2; course = .36f + .04f * rnd(9); break;
        case Federal:    wall = FMat::BrickFace; trim = rnd(8) < .35f ? FMat::Brownstone : FMat::Limestone; if (trim == FMat::Brownstone) trimc = brown[pick(7, 4)].a; break;
        case Tenement:   wall = FMat::BrickCommon; trim = rnd(8) < .5f ? FMat::Brownstone : FMat::Limestone; if (trim == FMat::Brownstone) trimc = brown[pick(7, 4)].b; break;
        case Stucco:     wall = FMat::Plaster; wc.a = stucco[colour % 5]; wc.b = wc.a * .90f; trim = FMat::Limestone; trimc = lerp(wc.a, srgb(.86f,.84f,.79f), .75f); break;
        case Painted:    wall = FMat::BrickCommon; wallFlags = 1; wc.a = paintc[colour % 5]; wc.b = brick[pick(6, 6)].b; trimc = lerp(wc.a, srgb(.84f,.82f,.77f), .5f); break;
        default: break;
        }
        const bool darkFrame = rnd(11) < .38f;
        const Vec3 frameCol = darkFrame ? frames[1 + pick(12, 3)] : frames[rnd(13) < .7f ? 0 : 4];
        setc(0, wc.a, (float)(int)wall);
        setc(1, wc.b, wallFlags);
        setc(2, trimc, (float)(int)trim);
        setc(3, frameCol, .45f + .55f * rnd(14));
        setc(4, doors[pick(15, 8)], course);
        setc(5, side.a, (float)(int)FMat::BrickCommon);
        setc(6, side.b, rnd(16));
        setc(7, acc[pick(17, 6)], H);
        setc(8, corn[st == Stucco || (st == Federal && rnd(18) < .5f) ? 3 : pick(19, 6)], .30f + .30f * rnd(20));
        setc(9, Vec3(rnd(21), rnd(22), rnd(23)), 0);

        // ---- storeys ----
        int   up = 2; float best = 1e9f, fh = 3.1f;
        for (int n = 2; n <= 6; ++n) {
            const float h = clampf((H - 4.85f) / (float)n, 2.75f, 3.50f), rem = H - h * (float)n;
            const float cost = std::fabs(rem - 4.85f) + .6f * std::fabs(h - 3.1f);
            if (cost < best) { best = cost; up = n; fh = h; }
        }
        const float rem = H - fh * (float)up, frieze = clampf(rem * .16f, .62f, .95f), gTop = rem - frieze;
        const float base = .76f;

        // ---- the street wall ----
        fr.H = H + .42f;
        fr.mat = FMat::Wall; fr.tint = FTint::Wall;
        fr.flags = (uint8_t)(FF_Parallax | (st == Brownstone ? FF_Ashlar : 0));
        fr.plinth = base;

        const Vec3 lateral = ew ? Vec3(0, 0, 1) : Vec3(1, 0, 0);
        const float lat = dot(lateral, fr.ax), across = W * .5f;      // City's "lateral", in local x
        int bays = (int)std::lround(W / 2.15f);
        if ((bays & 1) == 0) bays += (W / (float)(bays + 1) > 1.85f) ? 1 : -1;
        const float margin = st == Brownstone || st == Stucco ? .30f : .42f, pitch = (W - 2 * margin) / (float)bays;
        const float ww = clampf(pitch * (st == Federal ? .47f : .53f), .92f, 1.22f);
        auto bayX = [&](int i) { return -W * .5f + margin + pitch * ((float)i + .5f); };

        FModule win = FModule::Win11, lintel = FModule::LintelSlab, sill = FModule::Sill;
        switch (st) {
        case Brownstone: win = rnd(30) < .5f ? FModule::Win22 : FModule::Win11; lintel = rnd(31) < .55f ? FModule::LintelHood : FModule::LintelPediment; sill = FModule::SillCorbel; break;
        case Federal:    win = FModule::Win66; lintel = rnd(31) < .5f ? FModule::LintelJack : FModule::LintelSlab; break;
        case Tenement:   win = rnd(30) < .6f ? FModule::Win11 : FModule::Win22; lintel = rnd(31) < .65f ? FModule::LintelArch : FModule::LintelHood; sill = rnd(32) < .4f ? FModule::SillCorbel : FModule::Sill; break;
        case Stucco:     win = rnd(30) < .5f ? FModule::Win66 : FModule::Win22; lintel = rnd(31) < .6f ? FModule::LintelHood : FModule::LintelSlab; sill = FModule::SillCorbel; break;
        default:         win = rnd(30) < .5f ? FModule::Win11 : FModule::Win66; lintel = rnd(31) < .4f ? FModule::LintelSlab : FModule::LintelArch; break;
        }
        const FModule lintelUp = (lintel == FModule::LintelPediment && rnd(33) < .7f) ? FModule::LintelHood : lintel;
        const bool shutter = (st == Federal || st == Painted) && rnd(34) < .5f && pitch - ww > .80f;
        const bool shop = cb.detail && (((cb.variant % 4) + 4) % 4) == 2;
        const bool escape = cb.detail && (((cb.variant % 2) + 2) % 2) == 1;
        const bool shop2 = shop || (st == Tenement && rnd(35) < .55f) || (st == Painted && rnd(36) < .35f);

        // shops take the ground floor beside the stoop
        const float shopX = -.42f * across * lat;             // where City put its window box
        std::vector<Rect> none, shopRects;
        auto placeShop = [&](float x, bool withAwning, int k) {
            const float hw = std::min(1.15f, std::fabs(x) - 1.30f + .0f);
            const float hwc = clampf(std::min(hw, W * .5f - std::fabs(x) - .25f), .80f, 1.25f);
            const float y0 = .05f, y1 = std::min(3.05f, gTop - .85f);
            fr.holes.push_back({ x - hwc, x + hwc, y0, y1 });
            shopRects.push_back({ x - hwc - .2f, x + hwc + .2f, 0, gTop });
            add(fr, FModule::ShopFront, x, .5f * (y0 + y1), 0, Vec3(hwc, .5f * (y1 - y0), 1));
            add(fr, FModule::SignBoard, x, y1 + .28f, 0, Vec3(hwc + .05f, .19f, 1), .05f + .9f * rnd(40 + k));
            fr.ledges.push_back({ x - hwc - .05f, x + hwc + .05f, y1 + .09f });
            if (withAwning) add(fr, FModule::Awning, x, y1 + .02f, 0, Vec3(std::min(hwc, 1.04f), 1, 1));
            for (float s : { -.6f, .6f }) add(fr, FModule::Lamp, x + s * hwc, y1 + .62f, 0, Vec3(1, 1, 1));
        };
        if (shop2 && std::fabs(shopX) > 1.95f) placeShop(shopX, shop, 0);
        const bool bothShops = shop2 && st == Tenement && rnd(37) < .5f && std::fabs(shopX) > 1.95f;
        if (bothShops) placeShop(-shopX, false, 1);
        auto inShop = [&](float x) { for (const Rect& r : shopRects) if (x + ww * .5f > r.x0 && x - ww * .5f < r.x1) return true; return false; };

        // the door, over the landing
        const float dh = std::min(2.52f, gTop - base - .55f), dw = rnd(50) < .5f && st != Federal ? .66f : .60f;
        fr.holes.push_back({ -dw, dw, base, base + dh });
        add(fr, dw > .62f ? FModule::DoorPair : FModule::Door, 0, base + dh * .5f, 0, Vec3(dw, dh * .5f, 1));
        const FModule sur = (st == Federal || st == Stucco || rnd(51) < .35f) ? FModule::SurroundPilaster : FModule::SurroundHood;
        add(fr, sur, 0, base + dh * .5f, 0, Vec3(dw, dh * .5f, 1));
        for (float s : { -1.f, 1.f }) add(fr, FModule::Lamp, s * (dw + .52f), base + 1.95f, 0, Vec3(1, 1, 1));
        fr.ledges.push_back({ -dw - .30f, dw + .30f, base + dh + .36f });
        add(fr, FModule::Stoop, 0, .38f, 1.05f, Vec3(1.15f, .38f, 1.0f));
        add(fr, FModule::StoopRail, 0, .38f, 1.05f, Vec3(1.15f, .38f, 1.0f));

        // ground floor windows, a cellar light under each
        for (int i = 0; i < bays; ++i) {
            const float x = bayX(i);
            if (std::fabs(x) < dw + .55f + ww * .5f || inShop(x)) continue;
            const float y = base + .72f, h = gTop - .62f - y;
            window(fr, x, y, ww, h, win, sill, lintel);
            if (st != Brownstone && rnd(60 + i) < .35f) add(fr, FModule::Grille, x, y + h * .5f, 0, Vec3(ww * .5f, h * .5f, 1));
            else if (rnd(70 + i) < .16f) add(fr, FModule::FlowerBox, x, y - .10f, 0, Vec3(ww * .5f, 1, 1));
            if (rnd(80 + i) < .8f && std::fabs(x) > 1.6f) { fr.holes.push_back({ x - .36f, x + .36f, .16f, .60f }); add(fr, FModule::WinSmall, x, .38f, 0, Vec3(.36f, .22f, 1)); }
        }
        // upper floors
        const float ex = clampf(.42f * across * lat, -W * .5f + 1.35f, W * .5f - 1.35f);
        for (int fl = 0; fl < up; ++fl) {
            const float y0 = gTop + fh * (float)fl, sy = y0 + .62f, shrink = fl == up - 1 && up > 2 ? .30f : .14f * (float)fl;
            const float h = std::max(1.25f, fh - .62f - (lintel == FModule::LintelPediment ? .62f : .46f) - shrink * .5f);
            for (int i = 0; i < bays; ++i) {
                const float x = bayX(i); const int k = 100 + fl * 20 + i;
                if (st == Brownstone && fl == 0 && rnd(52) < .5f) {                    // French windows on the parlour floor's balcony
                    window(fr, x, y0 + .12f, ww, h + .45f, win, FModule::Count, lintel);
                    add(fr, FModule::BalconyRail, x, y0 + .10f, 0, Vec3(ww * .5f + .12f, 1, 1));
                    fr.ledges.push_back({ x - ww * .5f - .18f, x + ww * .5f + .18f, y0 });
                } else {
                    window(fr, x, sy, ww, h, win, sill, fl == 0 ? lintel : lintelUp);
                    const bool blocked = escape && std::fabs(x - ex) < 1.15f + ww * .5f;
                    if (!blocked) {
                        if ((st == Tenement || st == Painted) && rnd(k) < .22f) { add(fr, FModule::AirCon, x, sy, 0, Vec3(ww * .5f, 1, 1)); fr.ledges.push_back({ x - .32f, x + .32f, sy - .22f }); }
                        else if (rnd(k + 400) < .07f) add(fr, FModule::FlowerBox, x, sy - .10f, 0, Vec3(ww * .5f, 1, 1));
                    }
                    if (shutter) add(fr, FModule::Shutters, x, sy + h * .5f, 0, Vec3(ww * .5f, h * .5f, 1));
                }
            }
            if (escape) {
                add(fr, FModule::EscapePlatform, ex, y0 + .04f, 0, Vec3(1.15f, 1, 1));
                fr.ledges.push_back({ ex - 1.15f, ex + 1.15f, y0 });
                if (fl + 1 < up) add(fr, FModule::EscapeStair, ex, y0 + .04f + fh * .5f, 0, Vec3(1, fh * .5f, 1));
                else add(fr, FModule::EscapeLadder, ex + .6f, y0 + 1.45f, -.70f, Vec3(1, 1, 1));
                if (fl == 0) add(fr, FModule::EscapeLadder, ex - .55f, y0 + .02f, 0, Vec3(1, 1, 1));
            }
            if (fl > 0 && (st == Stucco || (st == Tenement && rnd(53) < .4f))) strip(fr, FModule::Belt, -W * .5f, W * .5f, y0 + .24f);
        }
        // mouldings
        std::vector<Rect> stoopCut{ { -1.20f, 1.20f, 0, 0 } };
        for (const Rect& r : shopRects) stoopCut.push_back(r);
        brokenStrip(fr, FModule::Belt, -W * .5f, W * .5f, base - .14f, .2f, stoopCut);
        if (st != Painted || rnd(54) < .5f) strip(fr, FModule::Belt, -W * .5f, W * .5f, gTop - .10f);
        if ((st == Stucco || st == Federal) && rnd(55) < .55f)
            for (int s = -1; s <= 1; s += 2) for (float y = base + .10f; y < H - frieze - .3f; y += .34f) {
                const int k = (int)std::lround((y - base) / .34f); const float hw = (k & 1) ? .16f : .24f;
                add(fr, FModule::Quoin, s * (W * .5f - hw), y + .17f, 0, Vec3(hw, .165f, 1));
            }

        // the cornice
        const int cs = st == Brownstone ? 0 : st == Federal ? 1 : st == Stucco ? (rnd(56) < .5f ? 1 : 0) : (rnd(56) < .62f ? 0 : 2);
        if (cs == 0) {
            const int nb = std::max(4, (int)std::lround(W / (1.15f + .5f * rnd(57)))); const float p = (W - .40f) / (float)nb, fy = .5f * frieze;
            for (int i = 0; i <= nb; ++i) add(fr, FModule::CorniceBracket, -W * .5f + .20f + p * (float)i, H + .04f, 0, Vec3(1, 1, 1));
            for (int i = 0; i < nb; ++i) add(fr, FModule::FriezePanel, -W * .5f + .20f + p * ((float)i + .5f), H - fy + .02f, 0, Vec3(p * .5f, fy, 1));
            fr.ledges.push_back({ -W * .5f, W * .5f, H - frieze });
        } else if (cs == 1) {
            const int nd = (int)(W / .17f);
            for (int i = 0; i < nd; ++i) add(fr, FModule::CorniceDentil, -W * .5f + W * ((float)i + .5f) / (float)nd, H + .03f, 0, Vec3(1, 1, 1));
            strip(fr, FModule::Belt, -W * .5f, W * .5f, H - std::min(.55f, frieze * .8f));
            fr.ledges.push_back({ -W * .5f, W * .5f, H - .08f });
        } else {
            strip(fr, FModule::BrickCorbel, -W * .5f, W * .5f, H - .33f);
        }
        const bool wrap = st == Brownstone || st == Stucco || st == Federal;
        if (cs != 2) { add(fr, FModule::CorniceCrown, 0, H, 0, Vec3(W * .5f, 1, 1)); fr.ledges.push_back({ -W * .5f, W * .5f, H }); }
        else add(fr, FModule::Coping, 0, H + .42f, 0, Vec3(W * .5f, 1, 1));

        // rainwater
        const float px = (rnd(58) < .5f ? -1.f : 1.f) * (W * .5f - .16f);
        downpipe(fr, px, .12f, H - frieze - .25f);
        if (cb.detail && !shop) add(fr, FModule::AreaHatch, -.55f * across * lat, .28f, .55f, Vec3(.70f, .28f, .50f));
        else if (cb.detail) add(fr, FModule::AreaHatch, -.55f * across * lat, .28f, .55f, Vec3(.70f, .28f, .50f));
        if (rnd(59) < .6f) add(fr, FModule::MeterBox, px * .92f, 1.15f, 0, Vec3(1, 1, 1));
        salt = 0; emitWall(fr); flush(0, fr);

        // ---- the other three ----
        const Vec3 outs[3] = { Vec3(cb.out.z, 0, -cb.out.x), Vec3(-cb.out.z, 0, cb.out.x), -cb.out };
        for (int k = 0; k < 3; ++k) {
            salt = k + 1;
            FaceWork w = frame_(cb, outs[k]);
            w.H = H + .42f;
            const bool back = k == 2, blind = crowded(cb, outs[k], 7.0f);
            w.mat = FMat::Side; w.tint = FTint::Side; w.flags = FF_Parallax;
            if (!back && !blind && (st == Brownstone || st == Stucco)) { w.mat = FMat::Wall; w.tint = FTint::Wall; w.flags = (uint8_t)(FF_Parallax | (st == Brownstone ? FF_Ashlar : 0)); }
            plainWall(w, st, up, fh, gTop, H, back, blind, 1000 * (k + 1));
            const float fx = dot(cb.out, w.ax) > 0 ? 1.0f : -1.0f;       // which end is the street end
            if (cs != 2 && !back && !wrap) {                             // return the cornice round the corner
                const float len = .55f;
                FaceWork& q = w;
                add(q, FModule::CorniceCrown, fx * (w.W * .5f - len * .5f), H, 0, Vec3(len * .5f, 1, 1));
                add(q, FModule::Coping, -fx * len * .5f, H + .42f, 0, Vec3(w.W * .5f - len * .5f, 1, 1));
            } else if (cs != 2 && wrap) { add(w, FModule::CorniceCrown, 0, H, 0, Vec3(w.W * .5f, 1, 1)); w.ledges.push_back({ -w.W * .5f, w.W * .5f, H }); }
            else { add(w, FModule::Coping, 0, H + .42f, 0, Vec3(w.W * .5f, 1, 1)); w.ledges.push_back({ -w.W * .5f, w.W * .5f, H + .42f }); }
            emitWall(w); flush(1 + k, w);
        }

        // ---- the roof ----
        roof(Vec3(cb.center.x, 0, cb.center.z), cb.half, H + .02f, H + .44f);
        FaceWork r = frame(cb.center, cb.half, cb.out);
        salt = 4;
        r.o = Vec3(cb.center.x, H + .02f, cb.center.z); r.W = W; r.H = 2.5f;
        const float D = 2.0f * (ew ? cb.half.x : cb.half.z);
        if ((((cb.variant % 3) + 3) % 3) == 0) add(r, FModule::Chimney, 0, .83f, -(D * .5f) * .35f, Vec3(.35f, .70f, .35f));
        add(r, FModule::Bulkhead, (rnd(90) - .5f) * (W - 5.0f), 1.15f, -D * .18f + 1.2f * rnd(91), Vec3(1.2f, 1.15f, 1.5f));
        for (int i = 0; i < 4; ++i) add(r, FModule::RoofVent, (rnd(92 + i) - .5f) * (W - 1.6f), 0, (rnd(96 + i) - .5f) * (D - 1.6f), Vec3(1, 1, 1));
        if (rnd(99) < .6f) add(r, FModule::Skylight, (rnd(101) - .5f) * (W - 3), 0, D * .25f, Vec3(.7f, 1, .5f));
        if (rnd(102) < .6f) add(r, FModule::Antenna, (rnd(103) - .5f) * (W - 2), 0, (rnd(104) - .5f) * (D - 2), Vec3(1, 1, 1));
        if (H > 12.8f && rnd(105) < .5f) add(r, FModule::WaterTank, (rnd(106) < .5f ? -1 : 1) * (W * .5f - 2.4f), 3.0f, -D * .22f, Vec3(1.4f, 1.6f, 1.4f));
        flush(4, r);
        cur->mn = Vec3(cb.center.x - cb.half.x - .6f, 0, cb.center.z - cb.half.z - .6f);
        cur->mx = Vec3(cb.center.x + cb.half.x + .6f, H + (H > 12.8f ? 6.5f : 3.2f), cb.center.z + cb.half.z + .6f);
        const Vec3 st2 = cb.out * 2.2f;
        cur->mn = minV(cur->mn, cur->mn + st2); cur->mx = maxV(cur->mx, cur->mx + st2);
    }
    FaceWork frame_(const CityFacade& cb, const Vec3& out) { return frame(cb.center, cb.half, out); }

    void downpipe(FaceWork& w, float x, float y0, float y1) {
        add(w, FModule::Pipe, x, .5f * (y0 + y1) + .08f, 0, Vec3(1, .5f * (y1 - y0) - .08f, 1));
        add(w, FModule::PipeHead, x, y1 + .06f, 0, Vec3(1, 1, 1));
        add(w, FModule::PipeShoe, x, y0, 0, Vec3(1, 1, 1));
        for (float y = y0 + .9f; y < y1 - .4f; y += 2.1f) add(w, FModule::PipeClamp, x, y, 0, Vec3(1, 1, 1));
    }

    // A wall nobody designed: lot lines and backs.
    void plainWall(FaceWork& w, int st, int up, float fh, float gTop, float H, bool back, bool blind, int k0) {
        const float W = w.W;
        const FModule win = st == Federal ? FModule::Win66 : (rnd(k0) < .5f ? FModule::Win11 : FModule::Win22);
        const FModule lin = st == Federal || rnd(k0 + 1) < .4f ? FModule::LintelSlab : FModule::LintelArch;
        const int cols = blind ? 2 : back ? std::max(3, (int)std::lround(W / 2.6f)) : std::max(2, (int)std::lround(W / 3.0f));
        const float pitch = (W - 1.0f) / (float)cols, ww = blind ? .80f : std::min(1.0f, pitch * .42f);
        for (int c = 0; c < cols; ++c) {
            const float x = -W * .5f + .5f + pitch * ((float)c + .5f);
            for (int fl = -1; fl < up; ++fl) {
                const int k = k0 + 10 + c * 10 + fl;
                if (blind && rnd(k) < .38f) continue;
                if (!back && !blind && rnd(k) < .10f) continue;
                const float y0 = fl < 0 ? .76f : gTop + fh * (float)fl, top = fl < 0 ? gTop : y0 + fh;
                const float sy = y0 + (fl < 0 ? 1.0f : .78f), h = std::min(blind ? 1.25f : 1.70f, top - .50f - sy);
                if (back && fl < 0 && c == cols / 2) {
                    w.holes.push_back({ x - .50f, x + .50f, .04f, 2.16f });
                    add(w, FModule::BackDoor, x, 1.10f, 0, Vec3(.50f, 1.06f, 1));
                    add(w, FModule::Lamp, x + .75f, 2.1f, 0, Vec3(1, 1, 1));
                    continue;
                }
                window(w, x, sy, ww, h, win, FModule::Sill, lin);
                if (fl < 0) add(w, FModule::Grille, x, sy + h * .5f, 0, Vec3(ww * .5f, h * .5f, 1));
                else if (rnd(k + 500) < (back ? .30f : .16f)) { add(w, FModule::AirCon, x, sy, 0, Vec3(ww * .5f, 1, 1)); w.ledges.push_back({ x - .32f, x + .32f, sy - .22f }); }
            }
        }
        downpipe(w, (rnd(k0 + 2) < .5f ? -1.f : 1.f) * (W * .5f - .45f), .12f, H - .55f);
        if (rnd(k0 + 3) < .7f) add(w, FModule::MeterBox, (rnd(k0 + 4) - .5f) * (W - 2.0f) * .9f, 1.1f, 0, Vec3(1, 1, 1));
        for (int i = 0; i < 3; ++i) { const float x = (rnd(k0 + 5 + i) - .5f) * (W - 1.0f), y = gTop + rnd(k0 + 8 + i) * (H - gTop - 1.0f); bool hit = false; for (const Rect& r : w.holes) if (x > r.x0 - .5f && x < r.x1 + .5f && y > r.y0 - .5f && y < r.y1 + .5f) hit = true; if (!hit) { add(w, FModule::WallVent, x, y, 0, Vec3(1, 1, 1)); w.ledges.push_back({ x - .16f, x + .16f, y - .12f }); } }
    }

    // ========================================================== the institution
    void institution(const CityFacade& cb) {
        const float H = cb.half.y * 2;
        setc(0, srgb(.72f,.685f,.61f), (float)(int)FMat::Limestone); setc(1, srgb(.66f,.625f,.55f), 2);
        setc(2, srgb(.745f,.715f,.645f), (float)(int)FMat::Limestone); setc(3, srgb(.16f,.17f,.17f), .7f);
        setc(4, srgb(.20f,.13f,.08f), .60f); setc(5, srgb(.66f,.56f,.43f), (float)(int)FMat::BrickCommon); setc(6, srgb(.56f,.47f,.36f), .37f);
        setc(7, srgb(.10f,.22f,.18f), H); setc(8, srgb(.70f,.67f,.60f), .55f); setc(9, Vec3(.3f, .7f, .5f), 0);
        const Vec3 outs[4] = { cb.out, Vec3(cb.out.z, 0, -cb.out.x), Vec3(-cb.out.z, 0, cb.out.x), -cb.out };
        for (int k = 0; k < 4; ++k) {
            salt = k;
            FaceWork w = frame_(cb, outs[k]);
            const float W = w.W; w.H = H + .42f; w.flags = (uint8_t)(FF_Ashlar | FF_Parallax); w.plinth = .80f;
            const int bays = 7; const float pitch = (W - 1.0f) / bays;
            for (int row = 0; row < 5; ++row) {
                const float y = 2.35f + 3.6f * (float)row;
                for (int i = 0; i < bays; ++i) {
                    const float x = -W * .5f + .5f + pitch * ((float)i + .5f);
                    if (k == 0 && row == 0 && i == bays / 2) continue;
                    const float h = row == 0 ? 2.35f : row == 4 ? 1.75f : 2.15f;
                    window(w, x, y - (row == 0 ? .35f : 0), 1.42f, h, FModule::WinCross, FModule::Sill, row == 1 ? FModule::LintelPediment : row == 0 ? FModule::Count : FModule::LintelSlab);
                }
                if (row > 0) strip(w, FModule::Belt, -W * .5f, W * .5f, 3.6f * (float)row - .10f);
            }
            for (int s = -1; s <= 1; s += 2) for (float y = .85f; y < H - 1.2f; y += .46f) { const int q = (int)std::lround((y - .85f) / .46f); const float hw = (q & 1) ? .20f : .30f; add(w, FModule::Quoin, s * (W * .5f - hw), y + .23f, 0, Vec3(hw, .22f, 1)); }
            if (k == 0) {
                w.holes.push_back({ -1.15f, 1.15f, .44f, 3.30f });
                add(w, FModule::DoorPair, 0, 1.87f, 0, Vec3(1.15f, 1.43f, 1));
                add(w, FModule::SurroundPilaster, 0, 1.87f, 0, Vec3(1.15f, 1.43f, 1));
                for (int i = 0; i < 4; ++i) add(w, FModule::Column, -3.6f + 2.4f * (float)i, 3.10f, .95f, Vec3(.28f, 3.10f, .28f));
                add(w, FModule::Entablature, 0, 6.45f, .95f, Vec3(5.10f, .28f, 1.15f));
                add(w, FModule::Steps, 0, .22f, 1.75f, Vec3(3.40f, .22f, 1.05f));
                for (float s : { -1.f, 1.f }) add(w, FModule::Lamp, s * 2.0f, 2.7f, 0, Vec3(1, 1, 1));
            }
            const int nd = (int)(W / .19f);
            for (int i = 0; i < nd; ++i) add(w, FModule::CorniceDentil, -W * .5f + W * ((float)i + .5f) / (float)nd, H + .03f, 0, Vec3(1, 1, 1));
            strip(w, FModule::Belt, -W * .5f, W * .5f, H - .70f);
            add(w, FModule::CorniceCrown, 0, H, 0, Vec3(W * .5f, 1, 1));
            w.ledges.push_back({ -W * .5f, W * .5f, H });
            emitWall(w); flush(k, w);
        }
        roof(Vec3(cb.center.x, 0, cb.center.z), cb.half, H + .02f, H + .44f);
        FaceWork r = frame_(cb, Vec3(0, 0, 1)); salt = 9; r.o = Vec3(cb.center.x, H + .02f, cb.center.z); r.H = 3;
        add(r, FModule::WaterTank, 3.2f, 2.6f, 2.4f, Vec3(1.35f, 1.55f, 1.35f));
        add(r, FModule::Bulkhead, -2.5f, 1.15f, -2.0f, Vec3(1.2f, 1.15f, 1.5f));
        for (int i = 0; i < 6; ++i) add(r, FModule::RoofVent, (rnd(300 + i) - .5f) * 14, 0, (rnd(310 + i) - .5f) * 13, Vec3(1, 1, 1));
        add(r, FModule::Skylight, -4.0f, 0, 4.0f, Vec3(1.2f, 1, .8f));
        flush(4, r);
        cur->mn = cb.center - cb.half - Vec3(2.9f, 0, 2.9f); cur->mn.y = 0;
        cur->mx = cb.center + cb.half + Vec3(2.9f, 7.5f, 2.9f);
    }

    // =============================================================== the church
    void churchColours(float H) {
        setc(0, srgb(.70f,.585f,.42f), (float)(int)FMat::BrickFace); setc(1, srgb(.60f,.49f,.345f), 0);
        setc(2, srgb(.735f,.695f,.61f), (float)(int)FMat::Limestone); setc(3, srgb(.18f,.13f,.10f), .8f);
        setc(4, srgb(.30f,.13f,.09f), .4f); setc(5, srgb(.66f,.55f,.40f), (float)(int)FMat::BrickFace); setc(6, srgb(.56f,.46f,.33f), .61f);
        setc(7, srgb(.42f,.10f,.10f), H); setc(8, srgb(.62f,.56f,.47f), .18f); setc(9, Vec3(.2f, .9f, .4f), 0);
    }
    void nave(const CityFacade& cb) {
        const float H = cb.half.y * 2; churchColours(H);
        const Vec3 outs[4] = { Vec3(0, 0, 1), Vec3(0, 0, -1), Vec3(1, 0, 0), Vec3(-1, 0, 0) };
        for (int k = 0; k < 4; ++k) {
            salt = k; FaceWork w = frame_(cb, outs[k]); const float W = w.W; w.flags = FF_Parallax; w.plinth = .7f; w.H = H;
            if (k < 2) {
                w.holes.push_back({ -1.25f, 1.25f, .56f, 3.70f });
                add(w, FModule::DoorPair, 0, 2.13f, 0, Vec3(1.25f, 1.57f, 1)); add(w, FModule::SurroundPilaster, 0, 2.13f, 0, Vec3(1.25f, 1.57f, 1));
                add(w, FModule::LintelPediment, 0, 4.20f, .05f, Vec3(1.55f, 1, 1));
                if (k == 1) add(w, FModule::Steps, 0, .28f, 1.0f, Vec3(2.4f, .28f, .9f)); else add(w, FModule::Steps, 0, .28f, .45f, Vec3(2.0f, .28f, .45f));
                w.holes.push_back({ -1.5f, 1.5f, 6.9f, 9.9f }); add(w, FModule::RoseWindow, 0, 8.4f, 0, Vec3(1.5f, 1.5f, 1));
                for (float s : { -1.f, 1.f }) { archWindow(w, s * 4.2f, 2.2f, 1.25f, 4.4f); archWindow(w, s * 4.2f, 8.4f, 1.0f, 2.6f); add(w, FModule::Lamp, s * 1.95f, 2.9f, 0, Vec3(1, 1, 1)); }
                for (float s : { -1.f, 1.f }) add(w, FModule::Buttress, s * (W * .5f - .45f), 5.8f, 0, Vec3(.40f, 5.8f, 1));
            } else {
                const int n = 4; const float p = (W - .8f) / n;
                for (int i = 0; i < n; ++i) { const float x = -W * .5f + .4f + p * ((float)i + .5f); archWindow(w, x, 3.0f, 1.3f, 6.2f); window(w, x, 10.9f, .9f, 1.4f, FModule::Win22, FModule::Sill, FModule::LintelArch); if (i) add(w, FModule::Buttress, x - p * .5f, 4.6f, 0, Vec3(.34f, 4.6f, 1)); }
            }
            strip(w, FModule::Belt, -W * .5f, W * .5f, 6.35f > 0 && k < 2 ? 6.45f : 10.2f); strip(w, FModule::BrickCorbel, -W * .5f, W * .5f, H - .34f);
            std::vector<Rect> cut; if (k < 2) cut.push_back({ -2.1f, 2.1f, 0, 0 }); brokenStrip(w, FModule::Belt, -W * .5f, W * .5f, .58f, .2f, cut);
            add(w, FModule::CorniceCrown, 0, H, 0, Vec3(W * .5f, 1, 1)); w.ledges.push_back({ -W * .5f, W * .5f, H }); emitWall(w); flush(k, w);
        }
        roof(Vec3(cb.center.x, 0, cb.center.z), cb.half, H + .02f, H);
        FaceWork r = frame_(cb, Vec3(0, 0, 1)); salt = 9; r.o = Vec3(cb.center.x, H, cb.center.z); r.H = 3;
        add(r, FModule::GableRoof, 0, .40f + 1.4f, 0, Vec3(cb.half.x - .1f, 1.4f, cb.half.z - .1f)); flush(4, r);
        cur->mn = cb.center - cb.half - Vec3(.8f, 0, 2.4f); cur->mn.y = 0; cur->mx = cb.center + cb.half + Vec3(.8f, 3.8f, 1.6f);
    }
    void archWindow(FaceWork& w, float x, float y, float ww, float hh) {
        window(w, x, y, ww, hh, FModule::WinArch, FModule::Sill, FModule::ArchFill);
    }
    void tower(const CityFacade& cb) {
        CityFacade t = cb; t.center = Vec3(cb.center.x - 9.6f, 11.6f, cb.center.z); t.half = Vec3(2.6f, 11.6f, 2.6f);
        const float H = 23.2f; churchColours(H);
        const Vec3 outs[4] = { Vec3(0, 0, 1), Vec3(0, 0, -1), Vec3(1, 0, 0), Vec3(-1, 0, 0) };
        for (int k = 0; k < 4; ++k) {
            salt = k; FaceWork w = frame_(t, outs[k]); const float W = w.W; w.flags = FF_Parallax; w.plinth = .7f; w.H = H + .42f;
            archWindow(w, 0, 2.2f, 1.1f, 3.2f);
            for (int i = 0; i < 2; ++i) { archWindow(w, -.85f, 7.4f + 4.4f * (float)i, .85f, 2.8f); archWindow(w, .85f, 7.4f + 4.4f * (float)i, .85f, 2.8f); }
            for (float x : { -1.3f, 0.f, 1.3f }) archWindow(w, x, 17.6f, .85f, 3.9f);
            for (float y : { 6.2f, 11.0f, 16.2f }) strip(w, FModule::Belt, -W * .5f, W * .5f, y);
            strip(w, FModule::Belt, -W * .5f, W * .5f, .58f); strip(w, FModule::BrickCorbel, -W * .5f, W * .5f, H - .34f);
            for (int s = -1; s <= 1; s += 2) for (float y = .85f; y < H - 1.2f; y += .46f) { const int q = (int)std::lround((y - .85f) / .46f); const float hw = (q & 1) ? .15f : .22f; add(w, FModule::Quoin, s * (W * .5f - hw), y + .23f, 0, Vec3(hw, .22f, 1)); }
            add(w, FModule::CorniceCrown, 0, H, 0, Vec3(W * .5f, 1, 1)); w.ledges.push_back({ -W * .5f, W * .5f, H }); emitWall(w); flush(k, w);
        }
        roof(Vec3(t.center.x, 0, t.center.z), t.half, H + .02f, H + .44f);
        // the belfry on top: City's two small boxes, with openings
        const Vec3 bc(t.center.x, 24.2f, t.center.z), bh(2.0f, 1.10f, 2.0f);
        FaceWork r = frame_(t, Vec3(0, 0, 1)); salt = 9; r.o = Vec3(t.center.x, H, t.center.z); r.H = 4;
        for (const Vec3& o : outs) {
            FaceWork w = frame(bc, bh, o); w.o.y = H; w.H = 2.10f; w.mat = FMat::Wall; salt = 11;
            for (float x : { -1.0f, 0.f, 1.0f }) { w.holes.push_back({ x - .34f, x + .34f, .5f, 1.75f }); add(w, FModule::WinSmall, x, 1.125f, 0, Vec3(.34f, .625f, 1)); }
            add(w, FModule::Belt, 0, 1.92f, 0, Vec3(2.0f, 1, 1)); emitWall(w); for (Placed& p : w.put) r.put.push_back(p);
        }
        Vec3 q[4] = { bc + Vec3(-2, 1.0f, -2), bc + Vec3(2, 1.0f, -2), bc + Vec3(2, 1.0f, 2), bc + Vec3(-2, 1.0f, 2) };
        quad(f.m_walls, q, Vec3(0, 1, 0), FMat::Roof, FTint::Tar, 0); quad(f.m_proxy, q, Vec3(0, 1, 0), FMat::Roof, FTint::Tar, 0);
        add(r, FModule::Finial, 0, 2.0f, 0, Vec3(1, 1, 1));
        for (float x : { -1.8f, 1.8f }) for (float z : { -1.8f, 1.8f }) add(r, FModule::Finial, x, 2.05f, z, Vec3(1, 1, 1));
        flush(4, r);
        cur->mn = t.center - t.half - Vec3(.6f, 0, .6f); cur->mn.y = 0; cur->mx = t.center + t.half + Vec3(.6f, 5.0f, .6f);
    }

    // ---------------------------------------------------------------- driver
    FacadeBuilding& begin(const Vec3& c, const Vec3& h) {
        f.m_buildings.emplace_back();
        cur = &f.m_buildings.back();
        bi = (int)f.m_buildings.size() - 1;
        cur->coreMn = c - h; cur->coreMx = c + h;
        cur->wallFirst = (uint32_t)f.m_walls.idx.size();
        cur->proxyFirst = (uint32_t)f.m_proxy.idx.size();
        return *cur;
    }
    void end() {
        cur->wallCount = (uint32_t)f.m_walls.idx.size() - cur->wallFirst;
        cur->proxyCount = (uint32_t)f.m_proxy.idx.size() - cur->proxyFirst;
    }

    void run() {
        const std::vector<CityFacade>& all = city.facades();
        std::vector<int> style(all.size(), -1), colour(all.size(), -1);
        for (size_t i = 0; i < all.size(); ++i) {
            const CityFacade& cb = all[i];
            if (cb.kind != CityFacade::Brownstone) continue;
            // Cheapest style and colour given the neighbours already chosen.
            float best = 1e9f; int bs = 0, bc = 0;
            const bool shop = cb.detail && (((cb.variant % 4) + 4) % 4) == 2;
            const bool esc = cb.detail && (((cb.variant % 2) + 2) % 2) == 1;
            for (int s = 0; s < kStyles; ++s) for (int c = 0; c < 6; ++c) {
                float cost = hash01((int)i, s, c + 10) * .9f;
                if (shop && s != Tenement && s != Painted) cost += 1.4f;
                if (esc && s == Stucco) cost += .7f;
                if (esc && s == Brownstone) cost += .5f;
                if (s == Painted || s == Stucco) cost += .35f;
                for (size_t j = 0; j < i; ++j) {
                    if (style[j] < 0) continue;
                    const Vec3 d = all[j].center - cb.center;
                    const float dist = std::sqrt(d.x * d.x + d.z * d.z);
                    if (dist > 48.0f) continue;
                    const float k = 1.0f - dist / 48.0f;
                    if (style[j] == s) cost += 1.3f * k;
                    if (style[j] == s && colour[j] == c) cost += 2.2f * k;
                    if (colour[j] == c) cost += .4f * k;
                }
                if (cost < best) { best = cost; bs = s; bc = c; }
            }
            style[i] = bs; colour[i] = bc;
        }
        for (size_t i = 0; i < all.size(); ++i) {
            const CityFacade& cb = all[i];
            begin(cb.center, cb.half);
            switch (cb.kind) {
            case CityFacade::Brownstone:       house(cb, (Style)style[i], colour[i]); end(); break;
            case CityFacade::Campus: institution(cb); end(); break;
            case CityFacade::Church:
                nave(cb); end();
                begin(Vec3(cb.center.x - 9.6f, 11.6f, cb.center.z), Vec3(2.6f, 11.6f, 2.6f));
                tower(cb); end();
                break;
            case CityFacade::Tower: end(); break;     // Midtown has walls of its own
            }
        }
        const std::vector<CityBox>& boxes = city.boxes();
        f.m_replaced.assign(boxes.size(), 0);
        for (size_t i = 0; i < boxes.size(); ++i) f.m_replaced[i] = boxes[i].building >= 0 ? 1 : 0;
    }
};

std::vector<Vec3> Facades::shopfronts() const {
    std::vector<Vec3> out;
    for (size_t i = 0; i < m_instances.size(); ++i) {
        const FacadeInstance& a = m_instances[i];
        if (m_instModule[i] == (uint8_t)FModule::ShopFront) out.push_back(a.pos + Vec3(a.s, 0, a.c) * 1.38f);
    }
    return out;
}

void Facades::build(const City& city) {
    m_buildings.clear(); m_instances.clear(); m_instModule.clear();
    m_walls = FacadeMesh(); m_proxy = FacadeMesh();
    m_buildings.reserve(city.facades().size() + 8);   // the layout keeps a pointer to the last
    FacadeLayout l(*this, city);
    l.run();
    m_stats.buildings = (int)m_buildings.size();
    m_stats.instances = (int)m_instances.size();
}

} // namespace pm
