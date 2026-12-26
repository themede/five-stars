// The layers of an outfit, fitted over each other. No graphics card in here: see WardrobeFit.h.
#include "WardrobeFit.h"
#include "WardrobeItems.h"
#include "../anim/Hands.h"
#include "../anim/Skeleton.h"
#include "../render/BlockCompress.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <unordered_map>
#include <windows.h>

namespace pm {
namespace {

const float kPi_ = 3.14159265f;
struct File {
    FILE* f = nullptr;
    explicit File(const std::string& p) { if (fopen_s(&f, p.c_str(), "rb") != 0) f = nullptr; }
    ~File() { if (f) fclose(f); }
    template <class T> bool get(T* d, size_t n) { return !n || fread(d, sizeof(T), n, f) == n; }
};

Vec3 place(const ClothVertex& v) { return Vec3(v.pos[0] / 65535.f * 2 - 1, v.pos[1] / 65535.f * 2, v.pos[2] / 65535.f * 2 - 1); }
Vec3 openOcta(const int16_t o[2]) {
    float x = o[0] / 32767.f, y = o[1] / 32767.f; const float z = 1 - std::fabs(x) - std::fabs(y);
    if (z < 0) { const float a = (1 - std::fabs(y)) * (x < 0 ? -1.f : 1.f), b = (1 - std::fabs(x)) * (y < 0 ? -1.f : 1.f); x = a; y = b; }
    return normalizeSafe(Vec3(x, y, z), Vec3(0, 1, 0));
}
// How deep under cloth something has to be before it is left out, metres: the
// looser the cloth, the further one can look in under its edge.
bool buried(const CellSpan& c) { return c.lo != 255 && c.depth * .001f > .024f + 1.6f * c.lo * .001f; }

} // namespace

// -------------------------------------------------------------------- files ---
bool ClothData::read(const std::string& path, std::string& error) {
    File in(path);
    if (!in.f) { error = "wardrobe: " + path + " is missing"; return false; }
    bool ok = in.get(&head, 1) && head.magic == kClothMagic && head.version == kClothVersion && head.cells < 60000 && head.hat <= (uint32_t)(kHatRows * kHatCols);
    for (int l = 0; ok && l < 3; ++l) {
        const uint32_t nv = head.level[l].vertices, ni = head.level[l].indices;
        if (nv > 65535u || ni > 600000u || ni % 3) { ok = false; break; }
        v[l].resize(nv); i[l].resize(ni); uint16_t pad;
        ok = in.get(v[l].data(), nv) && in.get(i[l].data(), ni) && (!(ni & 1) || in.get(&pad, 1));
        for (uint16_t k : i[l]) if (k >= nv) ok = false;
        for (const ClothVertex& q : v[l]) for (int b = 0; b < 4; ++b) if (q.bone[b] >= kHumanSkinBoneCount || (q.kind & 7) > 5) ok = false;
    }
    if (ok) { span.resize(head.cells); hat.resize(head.hat); ok = in.get(span.data(), span.size()) && in.get(hat.data(), hat.size()); }
    if (!ok) { error = "wardrobe: " + path + " is damaged or from another build (tools/wardrobe/make.sh)"; return false; }
    return true;
}

// The body under the clothes and the head: read once, kept on this side too,
// because an outfit draws only the part of them that shows.
bool WardBody::load(const std::string& dir, const std::string& resident, std::string& error) {
    { File in(dir + "\\cells.bin"); uint32_t h[3] = {};
      if (!in.f || !in.get(h, 3) || h[0] != kCellMagic || h[1] != kClothVersion || h[2] > 60000u) { error = "wardrobe: " + dir + "\\cells.bin is missing"; return false; }
      cells.resize(h[2]); if (!in.get(cells.data(), cells.size())) { error = "wardrobe: cells.bin is truncated"; return false; } }
    beside.assign(cells.size(), {});
    bc::parallel((int)cells.size() / 64 + 1, [&](int job) { for (size_t a = (size_t)job * 64; a < std::min(cells.size(), (size_t)job * 64 + 64); ++a) for (size_t b = 0; b < cells.size(); ++b) {
        if (a == b) continue; const BodyCell &p = cells[a], &q = cells[b]; const Vec3 d(p.pos[0] - q.pos[0], p.pos[1] - q.pos[1], p.pos[2] - q.pos[2]);
        const bool pa = p.part == 1 || p.part == 2, qa = q.part == 1 || q.part == 2; if (pa != qa && p.pos[1] < 1.20f) continue;     // a hand hangs beside the hip
        if (lengthSq(d) < .027f * .027f && p.nrm[0] * q.nrm[0] + p.nrm[1] * q.nrm[1] + p.nrm[2] * q.nrm[2] > .2f) beside[a].push_back((uint16_t)b); } });
    for (int file = 0; file < 2; ++file) {
        // A resident that is a bare body itself (the anatomical one) needs no second copy under the clothes.
        const std::string bare = dir + "\\body\\bare.mesh", path = file || GetFileAttributesA(bare.c_str()) == INVALID_FILE_ATTRIBUTES ? resident + "\\resident.mesh" : bare;
        File in(path); uint32_t h[4] = {};
        if (!in.f || !in.get(h, 4) || h[0] != 0x4B534D50u || h[1] != 1u || h[2] != (uint32_t)sizeof(SkinVertex) || h[3] != (uint32_t)kFitLods) { error = "wardrobe: " + path + " is missing or from another build"; return false; }
        for (int l = 0; l < kFitLods; ++l) for (int part = 0; part < 2; ++part) {
            uint32_t n[2] = {}; if (!in.get(n, 2) || n[0] > 2000000u || n[1] > 12000000u) { error = "wardrobe: " + path + " is damaged"; return false; }
            WardPart b; b.v.resize(n[0]); b.i.resize(n[1]);
            if (!in.get(b.v.data(), b.v.size()) || !in.get(b.i.data(), b.i.size())) { error = "wardrobe: " + path + " is truncated"; return false; }
            for (uint32_t k : b.i) if (k >= n[0]) { error = "wardrobe: " + path + " is damaged"; return false; }
            for (const SkinVertex& v : b.v) for (int k = 0; k < 4; ++k) if (v.bone[k] >= kHumanSkinBoneCount && !isFingerBone(v.bone[k])) { error = "wardrobe: " + path + " has a bone the rig does not"; return false; }
            if (part == file) (file ? head : skin)[l] = std::move(b);
        }
    }
    // the cell every vertex of the skin belongs to
    std::unordered_map<uint64_t, std::vector<uint16_t>> grid; const float g = .025f;
    auto at = [&](int x, int y, int z) { return (uint64_t)(uint32_t)(x + 512) << 40 | (uint64_t)(uint32_t)(y + 512) << 20 | (uint32_t)(z + 512); };
    for (size_t k = 0; k < cells.size(); ++k) grid[at((int)std::floor(cells[k].pos[0] / g), (int)std::floor(cells[k].pos[1] / g), (int)std::floor(cells[k].pos[2] / g))].push_back((uint16_t)k);
    for (WardPart& b : skin) {
        b.cell.assign(b.v.size(), 0xffff);
        bc::parallel((int)(b.v.size() + 1023) / 1024, [&](int job) {
            for (size_t k = (size_t)job * 1024; k < std::min(b.v.size(), (size_t)job * 1024 + 1024); ++k) {
                const Vec3 p = b.v[k].pos, n = b.v[k].nrm; const int x = (int)std::floor(p.x / g), y = (int)std::floor(p.y / g), z = (int)std::floor(p.z / g); float best = 1e9f;
                float fore = 0, upper = 0; for (int w = 0; w < 4; ++w) { const int q = rigBone(b.v[k].bone[w]); if ((q >= 10 && q <= 12) || (q >= 15 && q <= 17)) fore += b.v[k].weight[w]; else if (q == 9 || q == 14) upper += b.v[k].weight[w]; }
                if (upper > 127) fore += upper;                 // the arm just over the elbow is no trunk either
                for (int a = -1; a <= 1; ++a) for (int c = -1; c <= 1; ++c) for (int d = -1; d <= 1; ++d) {
                    auto it = grid.find(at(x + a, y + c, z + d)); if (it == grid.end()) continue;
                    for (uint16_t q : it->second) { const BodyCell& cell = cells[q]; if (p.y < 1.15f && (fore > 0) != (cell.part == 1 || cell.part == 2)) continue; const Vec3 e(cell.pos[0] - p.x, cell.pos[1] - p.y, cell.pos[2] - p.z);
                        // the inside of an arm lies against the ribs: the side it faces tells them apart
                        const float cost = dot(e, e) + .0009f * (1 - (n.x * cell.nrm[0] + n.y * cell.nrm[1] + n.z * cell.nrm[2])); if (cost < best) { best = cost; b.cell[k] = q; } } }
            } });
    }
    return true;
}

// ------------------------------------------------------------------ fitting ---
// The net of cells is as coarse as a button. What it leaves standing out of the
// cloth above, along a hem for the most part, is pressed in here vertex by vertex
// against the surface that really lies over it.
static void pressUnder(const WardBody& body, const std::vector<WornPiece>& on, int l, std::vector<std::vector<WardVertex>>& verts, const std::vector<std::vector<float>>& top, const std::vector<uint8_t>& hide) {
    static_assert(sizeof(WardVertex) == 48, "matches kLayout");
    const float H = .020f, margin = .0030f; const int kBuckets = 1 << 14;
    auto soft = [&](size_t k) { const WearItem& w = wearItem(on[k].item); return !(w.flags & WF_SOLID) && w.slot <= WS_LEGS; };
    // A sleeve beside the hip has nothing to say to the trousers.
    auto armAt = [](const WardVertex& q) { int w = 0; for (int e = 0; e < 4; ++e) if ((q.bone[e] >= 10 && q.bone[e] <= 12) || (q.bone[e] >= 15 && q.bone[e] <= 17)) w += q.weight[e]; return w; };
    auto armShare = [&](const WardVertex& q) { return armAt(q) > 100; };
    auto apart = [](const WardVertex& a, const WardVertex& b) { int d = 0; for (int e = 0; e < 4; ++e) { int w = a.weight[e]; for (int f = 0; f < 4; ++f) if (b.bone[f] == a.bone[e]) w -= b.weight[f]; d += std::max(w, 0); } return d; };
    auto bucket = [&](int x, int y, int z) { return (uint32_t)(x * 73856093 ^ y * 19349663 ^ z * 83492791) & (kBuckets - 1); };
    std::vector<int> head(kBuckets), next;
    for (size_t j = on.size(); j-- > 1;) {
        if (!soft(j)) continue; const std::vector<WardVertex>& o = verts[j * kFitLods + l]; if (o.empty()) continue;
        std::fill(head.begin(), head.end(), -1); next.assign(o.size(), -1);
        auto at = [&](float f) { return (int)std::floor(f / H); };
        for (size_t a = 0; a < o.size(); ++a) { const uint32_t b = bucket(at(o[a].pos[0]), at(o[a].pos[1]), at(o[a].pos[2])); next[a] = head[b]; head[b] = (int)a; }
        for (size_t k = 0; k < j; ++k) {
            if (!soft(k)) continue; std::vector<WardVertex>& in = verts[k * kFitLods + l]; const std::vector<ClothVertex>& src = on[k].data->v[l];
            for (size_t a = 0; a < in.size(); ++a) {
                const uint16_t c = src[a].cell; if (c >= body.cells.size() || top[k][c] > 1e8f) continue;
                const Vec3 n(body.cells[c].nrm[0], body.cells[c].nrm[1], body.cells[c].nrm[2]); WardVertex& q = in[a]; const Vec3 p(q.pos[0], q.pos[1], q.pos[2]);
                const bool limb = armShare(q); float best = H * H, push = 0, gap = 1; int over = -1; const int X = at(p.x), Y = at(p.y), Z = at(p.z);
                for (int x = X - 1; x <= X + 1; ++x) for (int y = Y - 1; y <= Y + 1; ++y) for (int z = Z - 1; z <= Z + 1; ++z)
                    for (int b = head[bucket(x, y, z)]; b >= 0; b = next[b]) {
                        const Vec3 m(o[b].nrm[0] / 32767.f, o[b].nrm[1] / 32767.f, o[b].nrm[2] / 32767.f); const float face = dot(m, n); if (face < .35f || armShare(o[b]) != limb) continue;
                        const Vec3 d = p - Vec3(o[b].pos[0], o[b].pos[1], o[b].pos[2]); const float up = dot(d, m), side = lengthSq(d - m * up);
                        if (side < best && up > -.03f) { best = side; push = up > -margin ? (up + margin) / face : 0; gap = -up; over = b; }
                    }
                // Bent by the same bones as the cloth close above it, or a step apart they would cross again.
                const bool hem = p.y < 1.08f && !armAt(q) && !armAt(o[over < 0 ? 0 : over]);      // a thigh swings under a loose hem
                if (over >= 0 && gap < (hem ? .028f : .012f) && best < .012f * .012f && (hem || apart(q, o[over]) < 130)) for (int e = 0; e < 4; ++e) { q.bone[e] = o[over].bone[e]; q.weight[e] = o[over].weight[e]; }
                if (push <= 0) continue; { const float far_ = clampf((std::sqrt(best) - .008f) / .008f, 0.f, 1.f); push *= 1 - far_; }      // beside an open front nothing is dented
                const float height = dot(p - Vec3(body.cells[c].pos[0], body.cells[c].pos[1], body.cells[c].pos[2]), n);
                const float floor_ = hide[c] ? -.004f * (on.size() - k) : .0008f;      // where no skin is drawn there is room below it
                push = std::min(std::min(push, .018f), std::max(0.f, height - floor_)); q.pos[0] -= n.x * push; q.pos[1] -= n.y * push; q.pos[2] -= n.z * push;
            }
        }
    }
}

// A thing round the neck is lifted as one: cell by cell, each along its own normal,
// the steep turn from neck to shoulder would tear it into points.
static void evenAlong(const std::vector<ClothVertex>& v, const std::vector<uint16_t>& ix, std::vector<Vec3>& d, int passes) {
    std::unordered_map<uint64_t, uint32_t> weld; std::vector<uint32_t> id(v.size()); uint32_t m = 0;
    for (size_t a = 0; a < v.size(); ++a) { const auto t = weld.emplace((uint64_t)v[a].pos[0] << 32 | (uint64_t)v[a].pos[1] << 16 | v[a].pos[2], m); if (t.second) ++m; id[a] = t.first->second; }
    std::vector<Vec3> f(m, Vec3(0, 0, 0)), sum(m); std::vector<float> cnt(m); for (size_t a = 0; a < v.size(); ++a) f[id[a]] = d[a];
    for (int pass = 0; pass < passes; ++pass) {
        for (uint32_t a = 0; a < m; ++a) { sum[a] = f[a]; cnt[a] = 1; }
        for (size_t t = 0; t + 2 < ix.size(); t += 3) for (int e = 0; e < 3; ++e) { const uint32_t a = id[ix[t + e]], b = id[ix[t + (e + 1) % 3]]; sum[a] = sum[a] + f[b]; sum[b] = sum[b] + f[a]; ++cnt[a]; ++cnt[b]; }
        for (uint32_t a = 0; a < m; ++a) f[a] = sum[a] * (1 / cnt[a]);
    }
    for (size_t a = 0; a < v.size(); ++a) d[a] = f[id[a]];
}

// A scarf or a tie lies on whatever is really there, lapels and buttons too. It is
// raised cell by cell, so that its two sides stay together.
static void raiseOver(const WardBody& body, const std::vector<WornPiece>& on, int l, std::vector<std::vector<WardVertex>>& verts) {
    const float H = .020f, margin = .0035f; const size_t C = body.cells.size(); const int kBuckets = 1 << 14;
    auto bucket = [&](int x, int y, int z) { return (uint32_t)(x * 73856093 ^ y * 19349663 ^ z * 83492791) & (kBuckets - 1); };
    auto at = [&](float f) { return (int)std::floor(f / H); };
    for (size_t j = 0; j < on.size(); ++j) {
        if (wearItem(on[j].item).slot != WS_NECK) continue; std::vector<WardVertex>& o = verts[j * kFitLods + l]; const std::vector<ClothVertex>& src = on[j].data->v[l]; if (o.empty()) continue;
        std::vector<int> head(kBuckets, -1), next(o.size(), -1); for (size_t a = 0; a < o.size(); ++a) { const uint32_t b = bucket(at(o[a].pos[0]), at(o[a].pos[1]), at(o[a].pos[2])); next[a] = head[b]; head[b] = (int)a; }
        std::vector<float> need(C, 0); bool any = false;
        for (size_t k = 0; k < j; ++k) {
            const WearItem& w = wearItem(on[k].item); if (w.slot != WS_TOP && w.slot != WS_OUTER) continue;
            for (const WardVertex& q : verts[k * kFitLods + l]) {
                const int X = at(q.pos[0]), Y = at(q.pos[1]), Z = at(q.pos[2]); const Vec3 p(q.pos[0], q.pos[1], q.pos[2]);
                for (int x = X - 1; x <= X + 1; ++x) for (int y = Y - 1; y <= Y + 1; ++y) for (int z = Z - 1; z <= Z + 1; ++z) for (int b = head[bucket(x, y, z)]; b >= 0; b = next[b]) {
                    const uint16_t c = src[b].cell; if (c >= C) continue; const Vec3 n(body.cells[c].nrm[0], body.cells[c].nrm[1], body.cells[c].nrm[2]); const Vec3 d = p - Vec3(o[b].pos[0], o[b].pos[1], o[b].pos[2]);
                    const float up = dot(d, n); if (up + margin > need[c] && up < .02f && lengthSq(d - n * up) < .014f * .014f) { need[c] = up + margin; any = true; }
                }
            }
        }
        if (!any) continue;
        for (int pass = 0; pass < 3; ++pass) { std::vector<float> s = need; for (size_t c = 0; c < C; ++c) { float sum = 0, peak = 0; int n = 0; for (uint16_t q : body.beside[c]) { sum += need[q]; peak = std::max(peak, need[q]); ++n; } if (n) s[c] = std::max(need[c], pass == 0 ? peak * .8f : sum / n); } need.swap(s); }
        std::vector<Vec3> d(o.size(), Vec3(0, 0, 0)); for (size_t a = 0; a < o.size(); ++a) { const uint16_t c = src[a].cell; if (c < C) d[a] = Vec3(body.cells[c].nrm[0], body.cells[c].nrm[1], body.cells[c].nrm[2]) * need[c]; }
        evenAlong(src, on[j].data->i[l], d, l == 0 ? 5 : 2);
        for (size_t a = 0; a < o.size(); ++a) { o[a].pos[0] += d[a].x; o[a].pos[1] += d[a].y; o[a].pos[2] += d[a].z; }
    }
}

void pressUnderHat(const ClothData& hat, std::vector<SkinVertex>& v) {
    if (hat.hat.size() != (size_t)(kHatRows * kHatCols)) return;
    const std::vector<float>& R = hat.hat;
    for (SkinVertex& q : v) {
        const Vec3 d = q.pos - Vec3(0, 1.70f, -.004f); const float r = length(d); if (r < .02f || q.pos.y < 1.63f) continue;
        const float el = std::asin(clampf(d.y / r, -1, 1)) * 180 / kPi_, az = std::atan2(d.x, d.z) / (2 * kPi_); const float y = clampf((el + 30) / 120 * (kHatRows - 1), 0, kHatRows - 1.001f), x = (az - std::floor(az)) * kHatCols; const int j = (int)y, i = (int)x % kHatCols;
        float in = 1e9f; for (int a = 0; a < 2; ++a) for (int b = 0; b < 2; ++b) { const float t = R[(size_t)(j + a) * kHatCols + (i + b) % kHatCols]; if (t > 0) in = std::min(in, t); }
        if (in < 1e8f && r > in - .0015f) q.pos = Vec3(0, 1.70f, -.004f) + d * ((in - .0015f) / r);
    }
}

void fitOutfit(const WardBody& body, std::vector<WornPiece>& on, WardFit& out_, int first, int last, bool threads) {
    out_ = WardFit();
    std::sort(on.begin(), on.end(), [](const WornPiece& a, const WornPiece& b) { return wearItem(a.item).rank < wearItem(b.item).rank; });
    const size_t C = body.cells.size(), G = on.size();
    std::vector<uint8_t> hide(C, 0);

    // Tenths of a millimetre, per garment and cell: how far it is lifted by what
    // it is worn over, and how high it may lie under what is worn over it. From
    // the inside out: cloth over cloth gives way both ways, over a boot or under
    // a belt only the soft one does.
    std::vector<std::vector<float>> top(G), lift(G); std::vector<std::vector<uint8_t>> under(G);
    for (size_t k = 0; k < G; ++k) { top[k].assign(C, 1e9f); lift[k].assign(C, 0.f); under[k].assign(C, 0); }
    std::vector<float> high(C, -1.f);                    // the outside of what is on so far
    std::vector<uint8_t> hard(C, 0);
    for (size_t k = 0; k < G; ++k) {
        const WearItem& me = wearItem(on[k].item); const std::vector<CellSpan>& s = on[k].data->span; if (s.size() != C) continue;
        const bool solid = (me.flags & WF_SOLID) != 0;
        // a tie, a strap or a bag is narrower than the net of cells: it rides over whatever is anywhere below it
        if (me.slot == WS_NECK || me.slot == WS_BELT || me.slot == WS_BAG) { float base = 1e9f; for (size_t c = 0; c < C; ++c) if (s[c].lo != 255) base = std::min(base, s[c].lo * 10.f); if (base < 1e8f) for (size_t c = 0; c < C; ++c) if (high[c] >= 0) lift[k][c] = clampf(high[c] + 12.f - base, 0.f, 700.f);
            for (int pass = 0; pass < 4; ++pass) { std::vector<float> l = lift[k]; for (size_t c = 0; c < C; ++c) if (high[c] < 0) for (uint16_t q : body.beside[c]) l[c] = std::max(l[c], lift[k][q]); lift[k].swap(l); } }      // under an arm the measuring sees no cloth
        for (size_t c = 0; c < C; ++c) {
            if (s[c].lo == 255) continue;
            const bool rides = me.slot == WS_NECK || me.slot == WS_BELT || me.slot == WS_BAG;
            float lo = s[c].lo * 10.f, hi = s[c].hi * 10.f;
            if (high[c] >= 0 && !rides) lift[k][c] = clampf(high[c] + 15.f - lo, 0.f, solid || hard[c] ? 1000.f : 100.f);
            lo += lift[k][c]; hi += lift[k][c];
            if (rides) { high[c] = std::max(high[c], hi); if (me.slot == WS_BELT) hard[c] = 1; continue; }
            for (size_t j = 0; j < k; ++j) {
                const std::vector<CellSpan>& u = on[j].data->span; if (u.size() != C || u[c].lo == 255) continue;
                if (!(wearItem(on[j].item).flags & WF_SOLID)) top[j][c] = std::min(top[j][c], std::max(10.f, lo - 15.f * (k - j)));
            }
            high[c] = std::max(high[c], hi); hard[c] |= solid;
        }
    }
    { double sum = 0; int n = 0; for (size_t c = 0; c < C; ++c) if (high[c] > 0 && body.cells[c].pos[1] > 1.36f && body.cells[c].pos[1] < 1.50f) { sum += high[c] * 1e-4; ++n; } out_.shoulders = n ? (float)(sum / n) : 0; }
    // Deep under cloth; a cell the measuring missed (the crotch, an armpit) goes with its neighbours.
    for (size_t k = 0; k < G; ++k) {
        const std::vector<CellSpan>& s = on[k].data->span; if (s.size() != C) continue;
        { const int slot = wearItem(on[k].item).slot; if (slot == WS_BAG || slot == WS_BELT || slot == WS_NECK) continue; }     // a bag or a scarf stands off: cloth goes on behind it
        std::vector<uint8_t> in(C, 0);
        for (size_t c = 0; c < C; ++c) {
            bool deep = buried(s[c]); if (s[c].lo == 255) { int n = 0; for (uint16_t q : body.beside[c]) n += buried(s[q]); deep = n >= 2; }
            in[c] = deep;
        }
        // An open front swings: what lies one more cell in from its edge is still drawn.
        const bool swings = wearItem(on[k].item).slot == WS_OUTER;
        for (size_t c = 0; c < C; ++c) {
            bool deep = in[c] != 0; if (deep && swings) for (uint16_t q : body.beside[c]) deep = deep && in[q];
            // Behind, between the legs, a hem hangs free of what is under it and nobody sees in: a stride there
            // brings the shirt out through the jacket, so almost up to the edge the lower layer is left out.
            const BodyCell& at = body.cells[c];
            if (!deep && s[c].lo != 255 && s[c].depth > 8 && at.pos[2] < 0 && std::fabs(at.pos[0]) < .085f && at.pos[1] > .55f && at.pos[1] < .93f) deep = true;
            if (!deep) continue; hide[c] = 1; for (size_t j = 0; j < k; ++j) under[j][c] = 1;
        }
    }
    // a hem does not end on the grid of cells: the cells beside a covered one feel it too
    for (size_t k = 0; k < G; ++k) {
        std::vector<float> t = top[k], l = lift[k]; const std::vector<CellSpan>& s = on[k].data->span; if (s.size() != C) continue;
        for (size_t c = 0; c < C; ++c) for (uint16_t n : body.beside[c]) { t[c] = std::min(t[c], top[k][n] + 8.f); if (s[n].lo == 255) continue; l[c] = std::max(l[c], lift[k][n] - 12.f); }
        top[k].swap(t); lift[k].swap(l);
    }

    float rim = 0;                                       // the top of boots that take the trousers inside
    for (size_t k = 0; k < G; ++k) if ((wearItem(on[k].item).flags & WF_OVERLEGS) && on[k].data->span.size() == C) for (size_t c = 0; c < C; ++c) if (on[k].data->span[c].lo != 255) rim = std::max(rim, body.cells[c].pos[1]);
    out_.verts.resize(G * kFitLods); out_.idx.resize(G * kFitLods); auto& verts = out_.verts; auto& idx = out_.idx;
    auto level = [&](int l) { std::vector<float> laid(C, -1.f), sole(C, -1.f); for (size_t k = 0; k < G; ++k) {
        const size_t job = k * kFitLods + l; const ClothData& d = *on[k].data; const WearItem& me = wearItem(on[k].item);
        const std::vector<ClothVertex>& v = d.v[l]; const size_t n = v.size(); std::vector<float> move(n, 0); bool any = false;
        // Never below what already lies there: the outside of the layers under this one, eased from cell to cell.
        for (size_t c = 0; c < C; ++c) { if (laid[c] < 0) { sole[c] = 22.f; continue; }      /* 2.2 mm over the bare skin */ float sum = 0; int m = 0; float peak = 0; for (uint16_t q : body.beside[c]) if (laid[q] >= 0) { sum += laid[q]; peak = std::max(peak, laid[q]); ++m; } sole[c] = std::max(laid[c], m ? (sum / m + peak) * .5f : 0.f) + 20.f; }
        const bool rides = me.slot == WS_BAG || me.slot == WS_BELT || me.slot == WS_NECK;
        if (d.span.size() == C) {
            const bool shoe = me.slot == WS_SHOES;       // shoes keep their shape: trousers go over them
            // Squeezed as a whole, not flattened: a collar keeps its two layers and a hem its fold.
            std::vector<float> from(C, 1e9f), to(C, -1e9f); for (const ClothVertex& q : v) if (q.cell < C) { from[q.cell] = std::min(from[q.cell], (float)q.height); to[q.cell] = std::max(to[q.cell], (float)q.height); }
            for (size_t a = 0; a < n && !shoe; ++a) { const uint16_t c = v[a].cell; if (c >= C) continue; const float h = v[a].height, lo = from[c], thick = to[c] - lo, floor_ = rides ? -1e9f : sole[c];
                float base = std::max(lo + lift[k][c], floor_), scale = 1;
                if (top[k][c] < 1e8f && base + thick > top[k][c]) { base = std::max(std::max(floor_, std::min(lo, 8.f)), top[k][c] - thick); if (thick > 1) scale = clampf((top[k][c] - base) / thick, std::min(1.f, 12.f / thick), 1.f); }
                move[a] = base + (h - lo) * scale - h; if (move[a] != 0) any = true; }
            if (any) {                                   // the step from cell to cell, smoothed along the cloth
                std::unordered_map<uint64_t, uint32_t> weld; std::vector<uint32_t> id(n); uint32_t m = 0;
                for (size_t a = 0; a < n; ++a) { const auto t = weld.emplace((uint64_t)v[a].pos[0] << 32 | (uint64_t)v[a].pos[1] << 16 | v[a].pos[2], m); if (t.second) ++m; id[a] = t.first->second; }
                std::vector<float> f(m, 0), sum(m), cnt(m), cap(m, 1e9f), low(m, -1e9f); for (size_t a = 0; a < n; ++a) { f[id[a]] = move[a]; if (v[a].cell >= C) continue; if (!rides && sole[v[a].cell] >= 0) low[id[a]] = std::max(low[id[a]], move[a] - 8); if (top[k][v[a].cell] < 1e8f) cap[id[a]] = std::min(cap[id[a]], move[a] + 8); }
                const std::vector<uint16_t>& ix = d.i[l];
                for (int pass = 0; pass < (l == 0 ? 7 : l == 1 ? 3 : 1); ++pass) {
                    for (uint32_t a = 0; a < m; ++a) { sum[a] = f[a] * 2; cnt[a] = 2; }
                    for (size_t t = 0; t + 2 < ix.size(); t += 3) for (int e = 0; e < 3; ++e) { const uint32_t a = id[ix[t + e]], b = id[ix[t + (e + 1) % 3]]; sum[a] += f[b]; sum[b] += f[a]; ++cnt[a]; ++cnt[b]; }
                    for (uint32_t a = 0; a < m; ++a) f[a] = std::max(std::min(sum[a] / cnt[a], cap[a]), low[a]);
                }
                for (size_t a = 0; a < n; ++a) move[a] = f[id[a]];
                // The turned-in side of a hem carries the cell and the height of the cloth in front of it: they go together.
                std::unordered_map<uint32_t, std::pair<float, int>> twin; for (size_t a = 0; a < n; ++a) { auto& t = twin[(uint32_t)v[a].cell << 16 | (uint16_t)v[a].height]; t.first += move[a]; ++t.second; }
                for (size_t a = 0; a < n; ++a) { const auto& t = twin[(uint32_t)v[a].cell << 16 | (uint16_t)v[a].height]; move[a] = t.first / t.second; }
            }
        }
        // Into a high boot a trouser leg goes at one height all round, not cell by cell.
        if (rim > 0 && me.slot == WS_LEGS && me.rank < wearlist::R_BOOT) for (size_t a = 0; a < n; ++a) { if (v[a].cell >= C || body.cells[v[a].cell].part < 3) continue; const float y = v[a].pos[1] / 65535.f * 2, t = clampf((rim + .020f - y) / .030f, 0.f, 1.f), k2 = t * t * (3 - 2 * t); if (t > 0) move[a] = std::min(move[a], (v[a].height + move[a]) * (1 - k2) + 14.f * k2 - v[a].height); }
        std::vector<WardVertex>& out = verts[job]; out.resize(n);
        std::vector<Vec3> shift(n, Vec3(0, 0, 0)); for (size_t a = 0; a < n; ++a) if (move[a] != 0 && v[a].cell < C) { const BodyCell& c = body.cells[v[a].cell]; shift[a] = Vec3(c.nrm[0], c.nrm[1], c.nrm[2]) * (move[a] * 1e-4f); }
        if (me.slot == WS_NECK) evenAlong(v, d.i[l], shift, l == 0 ? 24 : l == 1 ? 10 : 4);
        for (size_t a = 0; a < n; ++a) {
            const ClothVertex& q = v[a]; WardVertex& o = out[a]; const Vec3 p = place(q) + shift[a]; const Vec3 nn = openOcta(q.nrm);
            o.pos[0] = p.x; o.pos[1] = p.y; o.pos[2] = p.z; o.nrm[0] = (int16_t)std::lround(nn.x * 32767); o.nrm[1] = (int16_t)std::lround(nn.y * 32767); o.nrm[2] = (int16_t)std::lround(nn.z * 32767); o.nrm[3] = 0;
            for (int b = 0; b < 3; ++b) o.tan[b] = q.tan[b]; o.tan[3] = 0; o.uv[0] = q.uv[0] / 65535.f * 8 - 1; o.uv[1] = q.uv[1] / 65535.f * 8 - 1;
            for (int b = 0; b < 4; ++b) { o.bone[b] = q.bone[b]; o.weight[b] = q.weight[b]; }
            if (me.slot == WS_HANDS) {                   // a glove bends with the fingers that are in it
                float best = .03f * .03f; const SkinVertex* near_ = nullptr; for (const SkinVertex& s : body.skin[2].v) if (const int r = rigBone(s.bone[0]); r == 11 || r == 16) { const float d2 = lengthSq(s.pos - p); if (d2 < best) { best = d2; near_ = &s; } }
                if (near_) for (int b = 0; b < 4; ++b) { o.bone[b] = near_->bone[b]; o.weight[b] = near_->weight[b]; }
            }
            o.seam[0] = q.sa; o.seam[1] = q.sb; o.seam[2] = q.ao; o.seam[3] = q.wrinkle; o.kind[0] = q.kind & 7; o.kind[1] = q.kind >> 3; o.kind[2] = q.cell < C && dot(nn, Vec3(body.cells[q.cell].nrm[0], body.cells[q.cell].nrm[1], body.cells[q.cell].nrm[2])) < -.2f; o.kind[3] = 0;
        }
        const std::vector<uint16_t>& ix = d.i[l]; std::vector<uint32_t>& oi = idx[job]; oi.reserve(ix.size());
        for (size_t t = 0; t + 2 < ix.size(); t += 3) {
            int deep = 0; for (int e = 0; e < 3; ++e) { const uint16_t c = v[ix[t + e]].cell; deep += c < C && under[k][c] && !(rim > 0 && me.slot == WS_LEGS && me.rank < wearlist::R_BOOT && v[ix[t + e]].pos[1] / 65535.f * 2 > rim - .035f); }
            if (deep < 3) for (int e = 0; e < 3; ++e) { const uint16_t a = ix[t + e]; oi.push_back(a); if (v[a].cell < C && !(me.flags & WF_SOLID)) laid[v[a].cell] = std::max(laid[v[a].cell], v[a].height + move[a]); }
        }
    }
        pressUnder(body, on, l, verts, top, hide); raiseOver(body, on, l, verts);
    };
    if (threads) bc::parallel(last - first + 1, [&](int k) { level(first + k); }); else for (int l = first; l <= last; ++l) level(l);
    for (int l = first; l <= last; ++l) {                // the skin that still shows
        const WardPart& b = body.skin[l]; std::vector<uint32_t>& ix = out_.skin[l]; ix.reserve(b.i.size());
        for (size_t t = 0; t + 2 < b.i.size(); t += 3) { int deep = 0; for (int e = 0; e < 3; ++e) { const uint16_t c = b.cell[b.i[t + e]]; deep += c != 0xffff && hide[c]; } if (deep < 3) for (int e = 0; e < 3; ++e) ix.push_back(b.i[t + e]); }
    }

    // hair under a hat: drawn in to the hat's inside
    const ClothData* hat = nullptr; for (const WornPiece& g : on) if (wearItem(g.item).slot == WS_HEAD && g.data->hat.size() == (size_t)(kHatRows * kHatCols)) hat = g.data;
    if (hat) {
        out_.hat = true;
        for (int l = first; l <= last; ++l) {
            std::vector<SkinVertex> v = body.head[l].v;
            pressUnderHat(*hat, v);
            out_.head[l] = std::move(v);
        }
    }
}

} // namespace pm
