#include "HairCards.h"
#include <cstring>
#include <emmintrin.h>

namespace pm {

namespace {
constexpr uint8_t kTag = 106;
const Vec3 kMiddle(0, 1.702f, -.012f);      // of the head in the bind pose, the one applyHairMotion() uses

struct Level {
    int hairs, cards, segs;                 // hairs looked at; cards at most; pieces of a card along the hair
    int around, rings;                      // of the shell
    float fill;                             // how much of the hair's height the shell takes
    float wide, least;                      // a card against the spread of its hairs; its smallest half width, metres
    float cross;                            // how far the cards of a tail are turned against each other
    float end;                              // where on the shader's card the tip lies: its fibres thin out towards 1
    float rise, over, reach;                // a card lies on the outside of its hairs: spreads above their middle, and metres above the hair at most; spreads past the mean length
};
const Level kLevel[kHairCardLevels] = {
    { 5000, 230, 6, 28, 7, .60f, 2.20f, .0035f, 1.05f, .35f, 1.5f, .0025f, 1.4f },
    { 3000,  76, 4, 18, 5, .80f, 2.30f, .0060f, .70f, .33f, 1.7f, .0040f, 1.7f },
    { 2000,  24, 3, 12, 4, .92f, 2.35f, .0080f, .35f, .30f, 1.9f, .0045f, 2.0f } };

float hash(uint32_t n) { n = (n ^ 61u) ^ (n >> 16); n *= 9u; n ^= n >> 4; n *= 0x27d4eb2du; n ^= n >> 15; return (float)(n & 0xffffffu)/16777216.f; }   // hairHash()
float step(float a, float b, float x) { return smoothstep01((x - a)/(b - a)); }
Vec3 v3(const HairF4& a) { return Vec3(a.x, a.y, a.z); }
Vec3 curve(const HairF4* g, float t) {
    const float x = saturate(t)*15.f; const int i = std::min((int)x, 14); const float f = x - i;
    const Vec3 a = v3(g[std::max(i - 1, 0)]), b = v3(g[i]), c = v3(g[i + 1]), d = v3(g[std::min(i + 2, 15)]);
    return b + (c - a + (a*2.f - b*5.f + c*4.f - d + ((b - c)*3.f + d - a)*f)*f)*(.5f*f);
}
uint8_t byte(float v) { return (uint8_t)(255*saturate(v) + .5f); }

// The hair seen from the middle of the head: where the hair line runs and how high the hair stands on the skull.
struct Dome {
    static constexpr int A = 36, E = 14;
    const HairAsset& a; Vec3 mid; float line[A] = {}, high[E][A] = {}, most[E][A] = {};      // how high hair is dense, and where it ends
    static float az(const Vec3& d) { return wrap01(std::atan2(d.x, d.z)/TWO_PI); }
    static float el(const Vec3& d) { return std::acos(clampf(d.y, -1, 1)); }
    static Vec3 dir(float az, float el) { return Vec3(std::sin(az*TWO_PI)*std::sin(el), std::cos(el), std::cos(az*TWO_PI)*std::sin(el)); }
    float skull(const Vec3& d) const { float r = .17f; for (int i = 0; i < 40; ++i) { const float s = a.head.at(mid + d*r); if (s < .0003f) break; r -= s > .5f ? .008f : s*.9f; if (r < .03f) break; } return r; }
    float lineAt(float u) const { const float x = wrap01(u)*A - .5f, f = x - std::floor(x); const int i = ((int)std::floor(x) + A) % A; return lerpf(line[i], line[(i + 1) % A], f); }
    float highAt(float u, float e) const { return at(high, u, e); }
    float mostAt(float u, float e) const { return at(most, u, e); }
    static float at(const float (&high)[E][A], float u, float e) {
        const float x = wrap01(u)*A - .5f, f = x - std::floor(x), y = clampf(e/PI*E - .5f, 0, E - 1.001f); const int i = ((int)std::floor(x) + A) % A, k = (i + 1) % A, j = (int)y;
        return lerpf(lerpf(high[j][i], high[j][k], f), lerpf(high[j + 1][i], high[j + 1][k], f), y - j);
    }
    Dome(const HairAsset& a_, const Vec3& mid_, const std::vector<Vec3>& p, int per) : a(a_), mid(mid_) {
        std::vector<float> at[A], up[E][A];
        for (size_t i = 0; i < p.size(); ++i) {
            const Vec3 q = p[i] - mid; const float r = length(q); const Vec3 d = q*(1/std::max(r, 1e-6f)); const float u = az(d), e = el(d);
            // What is cut short reaches over the line by its own length, and there are no cards there to do it.
            if (i % per == 0 || lengthSq(p[i] - p[i - i % per]) < sq(.010f)) at[(int)(u*A) % A].push_back(e); if (i % per) up[std::min((int)(e/PI*E), E - 1)][(int)(u*A) % A].push_back(r);
        }
        auto part = [](std::vector<float>& v, float k) { auto n = v.begin() + (size_t)((v.size() - 1)*k); std::nth_element(v.begin(), n, v.end()); return *n; };
        for (int i = 0; i < A; ++i) line[i] = at[i].size() > 2 ? part(at[i], .97f) : -1;
        for (int k = 0; k < A; ++k) for (int i = 0; i < A; ++i) if (line[i] < 0) line[i] = std::max(line[(i + 1) % A], line[(i + A - 1) % A]);
        bool full[E][A] = {};
        for (int j = 0; j < E; ++j) for (int i = 0; i < A; ++i) if (up[j][i].size() > 5) { const float s = skull(dir((i + .5f)/A, (j + .5f)/E*PI)); high[j][i] = std::max(0.f, part(up[j][i], .86f) - s); most[j][i] = std::max(high[j][i], part(up[j][i], .97f) - s); full[j][i] = true; }
        // Slivers at the crown and gaps take what lies round them.
        for (int round = 0; round < 4; ++round) { bool was[E][A]; std::memcpy(was, full, sizeof was);
            for (int j = 0; j < E; ++j) for (int i = 0; i < A; ++i) if (!was[j][i]) { float h = 0, m = 0; int n = 0; for (int b = -1; b < 2; ++b) for (int c = -1; c < 2; ++c) { const int J = j + b, I = (i + c + A) % A; if (J >= 0 && J < E && was[J][I]) { h += high[J][I]; m += most[J][I]; ++n; } } if (n) { high[j][i] = h/n; most[j][i] = m/n; full[j][i] = true; } } }
        for (auto* t : { &high, &most }) { float sum = 0; for (float v : (*t)[0]) sum += v/A; for (float& v : (*t)[0]) v = sum; }
    }
};

struct Maker {
    const HairAsset& a; const Level& L; HairCardSet& out; Vec3 bind; uint8_t bone; int card = 0;
    SkinVertex vertex(const Vec3& p, const Vec3& n, const Vec3& side, const Vec3& along, float t, float len, float across, float ao) const {
        SkinVertex v; v.pos = p + bind; v.nrm = n;
        // To the shader: root to tip, how freely it swings, number of the card and the place across it (strandCover()).
        v.col = Vec3(t, len, (float)(1 + card % 499) + .02f + .86f*across);
        for (uint8_t& b : v.bone) b = bone;
        v.mat[0] = 120; v.mat[1] = 0; v.mat[2] = byte(ao); v.mat[3] = kTag;
        const Vec3 s = normalizeSafe(side - n*dot(side, n), Vec3(1, 0, 0)); v.tan[0] = (int8_t)(127*s.x); v.tan[1] = (int8_t)(127*s.y); v.tan[2] = (int8_t)(127*s.z); v.tan[3] = dot(cross(n, s), along) < 0 ? -127 : 127;
        return v;
    }
    void tri(uint32_t i, uint32_t j, uint32_t k) {
        const Vec3 &p = out.v[i].pos, &q = out.v[j].pos, &r = out.v[k].pos; const Vec3 c = cross(q - p, r - p); if (lengthSq(c) < 1e-14f) return;
        // Outwards, as the rest of the body: the shadow maps cull even what is two-sided.
        if (dot(c, out.v[i].nrm + out.v[j].nrm + out.v[k].nrm) < 0) std::swap(j, k); out.index.insert(out.index.end(), { i, j, k });
    }

    void shell(const Dome& d, int around, int rings, bool alone) {
        const int S = around, R = rings; std::vector<Vec3> p((size_t)(R + 1)*S), n(p.size()); std::vector<float> h(p.size());
        for (int j = 0; j <= R; ++j) for (int i = 0; i < S; ++i) {
            // Rings lie closer at the hair line, where the height changes.
            const float u = (float)i/S, f = (float)j/R, low = d.lineAt(u), low2 = alone ? low : std::max(low, std::max(d.lineAt(u - .4f/S), d.lineAt(u + .4f/S))), e = (low + low2)*.5f*(f*(1.25f - .25f*f)); const Vec3 q = Dome::dir(u, e); const float up = j ? d.highAt(u, e) : d.highAt(0, 0);
            const float take = alone ? .95f : lerpf(.95f, L.fill, saturate((up - .004f)/.010f)), edge = j == R ? .0008f : j == R - 1 ? .75f : 1.f;
            h[j*S + i] = j == R ? edge : std::max(.0012f, (up + (up > .02f ? .5f*a.curl + .002f : 0))*take*edge); p[j*S + i] = d.mid + q*(d.skull(q) + h[j*S + i]);
        }
        // Flat pieces cut the corners of a round skull: the corners rise until the middles are clear of it.
        for (int round = 0; round < 3; ++round) { std::vector<float> up(p.size(), 0.f);
            for (int j = 0; j < R; ++j) for (int i = 0; i < S; ++i) { const size_t q[4] = { (size_t)j*S + i, (size_t)j*S + (i + 1) % S, (size_t)(j + 1)*S + i, (size_t)(j + 1)*S + (i + 1) % S };
                static const int on[5][3] = { { 0, 3, 3 }, { 0, 1, 1 }, { 2, 3, 3 }, { 0, 1, 3 }, { 0, 3, 2 } };
                for (const auto& k : on) { const Vec3 c = (k[1] == k[2] ? (p[q[k[0]]] + p[q[k[1]]])*.5f : (p[q[k[0]]] + p[q[k[1]]] + p[q[k[2]]])*(1/3.f)) - d.mid; const float r = length(c), low = d.skull(c*(1/r)) + (j == R - 1 ? .0006f : .0010f) + .0007f*(float)(&L - kLevel) - r; if (low > 0) for (int e : k) up[q[e]] = std::max(up[q[e]], low); } }
            for (int i = 0; i < S; ++i) up[0] = std::max(up[0], up[i]); for (int i = 1; i < S; ++i) up[i] = up[0];
            for (size_t i = 0; i < p.size(); ++i) p[i] += normalize(p[i] - d.mid)*up[i]; }
        for (int j = 0; j <= R; ++j) for (int i = 0; i < S; ++i) {
            const Vec3 out_ = normalize(p[j*S + i] - d.mid), dn = p[std::min(j + 1, R)*S + i] - p[std::max(j - 1, 0)*S + i], ds = p[j*S + (i + 1) % S] - p[j*S + (i + S - 1) % S];
            Vec3 m = j ? normalizeSafe(cross(dn, ds), out_) : out_; if (dot(m, out_) < 0) m = -m; n[j*S + i] = normalize(m + out_);
        }
        for (int i = 0; i < S; ++i, ++card) {               // a card of the shader to every slice
            const uint32_t at = (uint32_t)out.v.size();
            for (int j = 0; j <= R; ++j) for (int k = 0; k < 2; ++k) { const size_t q = (size_t)j*S + (i + k) % S; const float az = TWO_PI*(i + k)/S; const Vec3 side(std::cos(az), 0, -std::sin(az)), down = cross(side, n[q]);
                // t stays where the shader's fibres are full. Under cards it is the shade between the locks.
                out.v.push_back(vertex(p[q], n[q], side, down.y > 0 ? -down : down, .118f, .05f, (float)k, alone ? .92f : lerpf(.92f, .62f, saturate((h[q] - .003f)/.012f)))); }
            for (int j = 0; j < R; ++j) { const uint32_t b = at + 2*j; if (j) tri(b, b + 1, b + 3); tri(b, b + 3, b + 2); }
        }
    }

    // Hairs that start near each other and go the same way, k-means on four points of each.
    // Hairs come shuffled, so the first ones are a fair start.
    static void cluster(const std::vector<float>& f, int n, int k, std::vector<int>& of) {
        std::vector<float> c(f.begin(), f.begin() + (size_t)k*12), gap((size_t)n, 1e9f);
        // A third of the starts are the hairs least like all others so far, or single locks at the edge are lost in the average.
        auto far_ = [&](int i, int j) { float s = 0; for (int q = 0; q < 12; ++q) s += sq(f[i*12 + q] - c[j*12 + q]); return s; };
        for (int j = 0; j < k; ++j) { if (j >= k - k/3) { const int i = (int)(std::max_element(gap.begin(), gap.end()) - gap.begin()); std::copy(&f[i*12], &f[i*12] + 12, &c[j*12]); } if (k >= 3) for (int i = 0; i < n; ++i) gap[i] = std::min(gap[i], far_(i, j)); } std::vector<int> many((size_t)k); of.assign((size_t)n, 0);
        for (int round = 0; round < 6; ++round) {
            for (int i = 0; i < n; ++i) {
                const __m128 x = _mm_loadu_ps(&f[i*12]), y = _mm_loadu_ps(&f[i*12 + 4]), z = _mm_loadu_ps(&f[i*12 + 8]); float best = 1e9f;
                for (int j = 0; j < k; ++j) {
                    const __m128 X = _mm_sub_ps(x, _mm_loadu_ps(&c[j*12])), Y = _mm_sub_ps(y, _mm_loadu_ps(&c[j*12 + 4])), Z = _mm_sub_ps(z, _mm_loadu_ps(&c[j*12 + 8]));
                    __m128 s = _mm_add_ps(_mm_add_ps(_mm_mul_ps(X, X), _mm_mul_ps(Y, Y)), _mm_mul_ps(Z, Z)); s = _mm_add_ps(s, _mm_movehl_ps(s, s)); s = _mm_add_ss(s, _mm_shuffle_ps(s, s, 1));
                    const float d = _mm_cvtss_f32(s); if (d < best) { best = d; of[i] = j; }
                }
            }
            std::vector<float> sum((size_t)k*12, 0.f); std::fill(many.begin(), many.end(), 0);
            for (int i = 0; i < n; ++i) { ++many[of[i]]; for (int q = 0; q < 12; ++q) sum[of[i]*12 + q] += f[i*12 + q]; }
            for (int j = 0; j < k; ++j) if (many[j]) for (int q = 0; q < 12; ++q) c[j*12 + q] = sum[j*12 + q]/many[j];
        }
    }

    // One card over the hairs `in`; p holds M points of every hair.
    void lock(const std::vector<int>& in, const std::vector<Vec3>& p, int M, const std::vector<float>& len, int guide, const Dome* dome, const Vec3& mid, bool tail) {
        const int n = M - 1; float L_ = 0; for (int i : in) L_ += len[i]/in.size();
        std::vector<Vec3> at((size_t)M), side((size_t)M), up((size_t)M), face((size_t)M); std::vector<float> w((size_t)M), rise((size_t)M);
        for (int j = 0; j < M; ++j) { Vec3 s; for (int i : in) s += p[i*M + j]; at[j] = s*(1.f/in.size()); }
        Vec3 last(1, 0, 0); bool first = true;
        for (int j = 0; j < M; ++j) {
            const Vec3 along = normalizeSafe(at[std::min(j + 1, n)] - at[std::max(j - 1, 0)], Vec3(0, -1, 0));
            // Out of the head; hair that hangs lower than its middle hangs round the neck.
            Vec3 o = at[j] - mid; o.y = std::max(o.y, 0.f)*saturate(o.y/.03f); o = normalizeSafe(o, Vec3(0, 0, -1));
            Vec3 s = cross(along, o); const float flat = length(s);
            // Hair standing straight off the head has no side of its own: keep the one before.
            if (first) { if (flat < .15f) s = cross(along, std::fabs(along.x) > .8f ? Vec3(0, 0, 1) : Vec3(1, 0, 0)); first = false; } else { if (dot(s, last) < 0) s = -s; s = s + last*.35f; }
            s = normalizeSafe(s - along*dot(s, along), last); last = side[j] = s; up[j] = cross(s, along); if (dot(up[j], o) < 0) up[j] = -up[j];
            // A tail is round: its cards stand across each other, or it would be a line from the side.
            if (tail) { const float an = (card % 3 - 1)*L.cross*step(.012f, .035f, a.head.at(at[j])); side[j] = s*std::cos(an) + up[j]*std::sin(an); up[j] = up[j]*std::cos(an) - s*std::sin(an); s = side[j]; }
            face[j] = o; float ss = 0, uu = 0, ll = 0; for (int i : in) { const Vec3 q = p[i*M + j] - at[j]; ss += sq(dot(q, s)); uu += sq(dot(q, up[j])); ll += sq(dot(q, along)); }
            if (j == n) at[j] += along*(L.reach*std::sqrt(ll/in.size()));         // as far as the longer ones reach
            w[j] = std::max(L.least, L.wide*std::sqrt(ss/in.size())); rise[j] = (!tail ? L.rise : a.head.at(at[j]) > .018f ? .3f : 1.2f)*std::sqrt(uu/in.size());
        }
        // Locks of curls are cut from the smooth card as a wave of their own; the turn is made as long as the card can show.
        const bool coil = &L == &kLevel[0] && a.curl > .003f; const float turn = std::max(a.curlLong*(.85f + .3f*wrap01(a.phase[guide]*3.1f)), L_/n*4.f), phase = a.phase[guide]*2.f;
        const float swing = L_ < .055f ? L_/.110f : lerpf(.5f, .95f, saturate((L_ - .055f)/.15f));     // the old cards' measure: short hair to .5, long .95
        const uint32_t v0 = (uint32_t)out.v.size();
        for (int j = 0; j < M; ++j) {
            const float f = (float)j/n, m = f*L_; const Vec3 along = normalizeSafe(at[std::min(j + 1, n)] - at[std::max(j - 1, 0)], Vec3(0, -1, 0));
            Vec3 c = at[j] + up[j]*(j ? rise[j] + (coil ? .3f : .8f)*a.curl : rise[j]*.5f); float wide = w[j];
            if (coil) { const float an = TWO_PI*m/turn + phase, far_ = a.curl*1.25f*step(0, .012f, m); c += side[j]*(std::cos(an)*far_) + up[j]*(std::sin(an)*far_); }
            float deep = 1; if (dome) { const Vec3 q = c - dome->mid; const float r = length(q); const Vec3 d = q*(1/r); const float top = dome->highAt(Dome::az(d), Dome::el(d)); if (top > .004f && j) deep = saturate((r - dome->skull(d))/top); }
            const Vec3 o = normalizeSafe(face[j] + up[j]*(tail ? .3f : .6f), face[j]); const bool loose = tail && a.head.at(at[j]) > .018f;
            for (int k = 0; k < 2; ++k) {
                Vec3 q = c + side[j]*(k ? wide : -wide);
                if (dome) { const Vec3 e = q - dome->mid; const float r = length(e); const Vec3 d = e*(1/r); const float far_ = dome->skull(d) + dome->mostAt(Dome::az(d), Dome::el(d)) + (tail ? 0 : L.over + (coil ? .4f : 1.f)*a.curl); if (r > far_ && !loose) q = dome->mid + d*far_; }
                if (dome && j) { const float d = a.head.at(q); if (d < .0020f) q += a.head.out(q)*(.0020f - d); }
                out.v.push_back(vertex(q, normalizeSafe(o + side[j]*(k ? .30f : -.30f), o), side[j], along, lerpf(.05f, L.end, f), swing, (float)k, lerpf(.55f, 1.f, deep)*lerpf(.80f, 1.f, saturate(f*3))));
            }
        }
        for (int j = 0; j < n; ++j) { const uint32_t b = v0 + 2*j; tri(b, b + 1, b + 3); tri(b, b + 3, b + 2); }
        ++card;
    }
};
} // namespace

void hairCurve(const HairAsset& a, const HairStrand& s, int points, Vec3* out, bool whole) {
    const HairF4 *g0 = &a.rest[(size_t)s.guide[0]*kHairPoints], *g1 = &a.rest[(size_t)s.guide[1]*kHairPoints], *g2 = &a.rest[(size_t)s.guide[2]*kHairPoints];
    const float w0 = s.share[0]/65535.f, w1 = s.share[1]/65535.f, w2 = saturate(1 - w0 - w1), len = s.length/255.f, keep = s.keep/255.f, stray = s.stray/255.f;
    const bool scalp = a.kind == HairKind::Scalp; const Vec3 root(s.root[0], s.root[1], s.root[2]);
    const float r0 = hash(s.seed*3u + 1u), r1 = hash(s.seed*3u + 2u), r2 = hash(s.seed*3u + 3u), e = 1e-3f;
    const Vec3 ax = normalize(Vec3(r0 - .5f + e, .35f*(r1 - .5f) + e, r2 - .5f + e)), ay = normalize(Vec3(r2 - .5f + e, .35f*(r0 - .5f) + e, .5f - r1 + e));
    const float amp = whole && scalp ? lerpf(.0016f, .0080f, stray*stray) : 0, close = keep*.92f;       // StrandHairLook
    const float full = a.seg[s.guide[0]]*15.f, ph = a.phase[s.guide[0]], round_ = full/std::max(a.curlLong*(.85f + .3f*wrap01(ph*3.1f)), .004f);
    for (int j = 0; j < points; ++j) {
        const float t = (float)j/(points - 1)*len; const Vec3 ca = curve(g0, t);
        Vec3 p = root + (ca - v3(g0[0]))*w0 + (curve(g1, t) - v3(g1[0]))*w1 + (curve(g2, t) - v3(g2[0]))*w2;
        const Vec3 off = p - ca;
        if (scalp) p -= off*(saturate(close*(step(.03f, .60f, t) + .35f*step(.60f, 1.f, t)))*saturate(1.6f - length(off)*50.f));
        if (whole && scalp && a.curl > 0) {
            const Vec3 T = normalize(curve(g0, t + .03f) - curve(g0, t - .03f) + Vec3(0, 1e-6f, 0)), B = normalize(cross(T, Vec3(.31f, .2f, .93f))), C = cross(T, B);
            const float an = TWO_PI*t*round_ + ph*2.f + .7f*(r0 - .5f), far_ = a.curl*step(0, .012f, t*full)*(.75f + .45f*r1); p += (B*std::cos(an) + C*std::sin(an))*far_;
        }
        const float g = t*(.35f + .65f*t); if (amp > 0) p += ax*(amp*g*std::sin(t*(5 + 9*r1) + r0*6.28f)) + ay*(amp*g*std::sin(t*(6 + 11*r2) + r1*6.28f));
        if (j && whole && scalp) { const float d = a.head.at(p), want = .0012f*saturate(t*12.f); if (d < want) p += a.head.out(p)*(want - d); }
        out[j] = p;
    }
}

bool makeHairCards(const HairAsset& a, int level, Vec3 headBind, int headBone, HairCardSet& out) {
    out = HairCardSet(); if (level < 0 || level >= kHairCardLevels || headBone < 0 || headBone > 255 || a.strand.empty() || a.seg.empty()) return false;
    const bool scalp = a.kind == HairKind::Scalp; if (!scalp && (a.kind != HairKind::Beard || level > 0)) return false;
    if (scalp && a.head.d.empty()) return false;
    const Level& L = kLevel[level]; const Vec3 mid = kMiddle - headBind;
    // Curls that show need points: fewer cards then, with more of them.
    // Do all the ends hang together? A tail then, and its bend at the tie needs points.
    bool tail = false; if (scalp) { const int n = std::min(500, (int)a.strand.size()); std::vector<Vec3> e((size_t)n*2); Vec3 c; for (int i = 0; i < n; ++i) { hairCurve(a, a.strand[i], 2, &e[i*2], false); c += e[i*2 + 1]*(1.f/n); } float r = 0; for (int i = 0; i < n; ++i) r += std::hypot(e[i*2 + 1].x - c.x, e[i*2 + 1].z - c.z)/n; tail = r < .035f; }
    const bool curly = level == 0 && scalp && a.curl > .003f; const int M = (curly ? 13 : tail ? L.segs + 2 : L.segs) + 1, N = std::min(L.hairs, (int)a.strand.size()), most = curly ? 116 : tail ? L.cards*L.segs/(L.segs + 2) : L.cards;
    std::vector<Vec3> p((size_t)N*M); std::vector<float> len((size_t)N); float mean = 0;
    for (int i = 0; i < N; ++i) { const HairStrand& s = a.strand[i]; hairCurve(a, s, M, &p[(size_t)i*M], false); len[i] = 15*s.length/255.f*(a.seg[s.guide[0]]*s.share[0] + a.seg[s.guide[1]]*s.share[1] + a.seg[s.guide[2]]*std::max(0, 65535 - s.share[0] - s.share[1]))/65535.f; mean += len[i]/N; }
    if (!scalp && mean < .006f) return false;

    Maker m{ a, L, out, headBind, (uint8_t)headBone };
    // What is cut to a few millimetres is the shell's alone.
    std::vector<int> tall; for (int i = 0; i < N; ++i) if (len[i] > (scalp ? .012f : .003f)) tall.push_back(i);
    const int n = (int)tall.size(), k = std::min(most, n/16);
    Dome* dome = nullptr; Dome store(a, mid, scalp ? p : std::vector<Vec3>(), M);
    if (scalp) { dome = &store; const bool alone = k < 4; const int more = alone && level == 0 ? 2 : 1; m.shell(store, L.around*more, L.rings*more, alone); }
    if (k > 0) {
        std::vector<float> f((size_t)n*12);
        for (int i = 0; i < n; ++i) for (int q = 0; q < 4; ++q) { const Vec3& s = p[(size_t)tall[i]*M + q*(M - 1)/3]; f[i*12 + q*3] = s.x; f[i*12 + q*3 + 1] = s.y; f[i*12 + q*3 + 2] = s.z; }
        std::vector<int> of; Maker::cluster(f, n, k, of); std::vector<std::vector<int>> in((size_t)k); for (int i = 0; i < n; ++i) in[of[i]].push_back(tall[i]);
        for (const std::vector<int>& c : in) if (c.size() > 2) m.lock(c, p, M, len, a.strand[c[0]].guide[0], dome, mid, tail);
    }
    return !out.index.empty();
}

} // namespace pm
