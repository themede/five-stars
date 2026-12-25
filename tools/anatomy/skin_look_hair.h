// skin_look_hair.h - brows, lashes and cropped hair as single strands with roots on the skin,
// only for the pictures of skin_look: a face without them cannot be judged. Placed by the marks.
#pragma once
#include <direct.h>
#include "../../forge/lib/anatomy/maps.h"
namespace anat { namespace hair {
enum Kind { kBrow, kLash, kHead, kBeard };
struct Strand { int kind = 0; float width = 6e-5f; Vec3 colour, up; Vec3 p[9]; };
inline void save(const std::string& f, const std::vector<Strand>& s) { if (FILE* o = fopen(f.c_str(), "wb")) { const size_t n = s.size(); fwrite(&n, sizeof n, 1, o); fwrite(s.data(), sizeof(Strand), n, o); fclose(o); } }
inline bool load(const std::string& f, std::vector<Strand>& s) { FILE* o = fopen(f.c_str(), "rb"); if (!o) return false; size_t n = 0; bool ok = fread(&n, sizeof n, 1, o) == 1; if (ok) { s.resize(n); ok = fread(s.data(), sizeof(Strand), n, o) == n; } fclose(o); return ok; }

typedef std::function<void(int, const std::function<void(int)>&)> Every;
inline void grow(const Body& b, const maps::Skin& sk, const Field& f, std::vector<Strand>& out, const Every& every) {
    const float mm = .001f; const bool w = b.who.female; const Vec3 en = b.at("endocanthion"), ex = b.at("exocanthion"), eye = b.at("eye"); const face::Form& F = *face::formOf(b);
    auto R = [](int i, int k) { return hf(i, k, 77); }; auto land = [&](Vec3 p) { for (int i = 0; i < 5; ++i) p = p - normalOf(f, p, 6e-4f)*f(p); return p; };
    auto front = [&](float x, float y) { Vec3 p(x, y, .135f); for (int i = 0; i < 220; ++i) { const float d = f(p); if (d < 2e-5f) break; p.z -= clampf(d*.7f, 2e-5f, .004f); } return p; };
    const Vec3 brown = w ? Vec3(.075f,.027f,.012f) : Vec3(.045f,.027f,.017f);
    std::vector<Strand> S; const int nb = w ? 1150 : 1250, nl = 260, nh = w ? 60000 : 60000, nd = w ? 0 : 90000; S.resize((size_t)2*(nb+nl) + nh + nd);
    every((int)S.size(), [&](int i) {
        Strand& s = S[i]; const int two = 2*(nb+nl); s.colour = brown*(.7f + .7f*R(i,9));
        if (i < two) { const float side = i & 1 ? 1.f : -1.f; const int k = i/2;
            if (k < nb) {      // brow: along a line over the rim of the socket, thick at the nose, thin at the temple
                s.kind = kBrow; const float t = std::pow(R(i,1), .92f), x0 = en.x - 3.0f*mm, x1 = ex.x + 7.5f*mm, x = lerpf(x0, x1, t); const float base = eye.y + (w ? 17.0f : 15.2f)*mm, arch = (w ? 4.6f : 2.6f)*mm*std::sin(kPi*std::pow(t, 1.35f)*.86f) - (w ? 4.6f : 4.2f)*mm*face::step01(.66f, 1.05f, t);
                const float wide = (w ? 4.3f : 5.0f)*mm*(t < .16f ? lerpf(.62f, 1.f, t/.16f) : lerpf(1.f, .20f, face::step01(.45f, 1.f, t))), v = (R(i,2) + R(i,3)) - 1; const Vec3 r = front(side*(x + .8f*mm*(R(i,5)-.5f)), base + arch + v*wide);
                const float turn = lerpf(.85f, .02f, face::step01(0, .30f, t)) - .30f*face::step01(.5f, 1, t) - v*.50f*face::step01(.08f, .3f, t) + (R(i,4)-.5f)*.42f, len = lerpf(6.0f, 8.6f, std::sin(kPi*saturate(t*1.1f)))*mm*(.72f + .5f*R(i,6))*(w ? .85f : 1.05f); s.width = (w ? 6.6e-5f : 7.4e-5f)*(.8f + .5f*R(i,7));
                const Vec3 n = normalOf(f, r, 9e-4f); s.up = n; Vec3 d(side*std::cos(turn), std::sin(turn), 0); Vec3 p = r - n*.1f*mm; for (int j = 0; j < 9; ++j) { const float u = j/8.f; s.p[j] = p; const Vec3 m = normalOf(f, p, 9e-4f); Vec3 g = normalizeSafe(d - m*dot(d,m), d); p = land(p + g*(len/8)); p += m*(mm*(.12f + .75f*std::sin(kPi*u*.8f)*(.5f + R(i,8)))); d = normalizeSafe(d + Vec3(side*.05f, -.035f*face::step01(.2f, .5f, t), 0), d); } }
            else { const int q = k - nb; const bool top = q < 180; s.kind = kLash; const auto& e = top ? F.eye.upper : F.eye.lower; const int m = top ? 180 : 80; float t = (top ? q + R(i,1) : (q-180) + R(i,1))/m; t = .07f + .90f*t; const float clump = std::floor(t*22 + .5f)/22; const float g = t*(e.size()-1); const int j = std::min((int)g, (int)e.size()-2); Vec3 r = lerp(e[j], e[j+1], g-j) + Vec3(0, (top ? .35f : -.45f)*mm, (top ? .9f : .8f)*mm); r.x += .1f*mm*(R(i,3)-.5f);
                const float len = (top ? (w ? 8.6f : 7.0f) : (w ? 4.6f : 3.8f))*mm*(.70f + .45f*R(i,2))*(.62f + .5f*std::sin(kPi*std::pow(t, 1.5f)*.9f)), out_ = (lerpf(t, clump, .80f) - .40f)*1.55f + (R(i,4)-.5f)*.22f; s.width = (w ? 11.0e-5f : 7.0e-5f)*(top ? 1.f : .72f); s.colour = w ? Vec3(.007f,.004f,.004f) : Vec3(.022f,.014f,.010f); s.up = Vec3(0,0,1);
                Vec3 d = normalize(Vec3(out_*.8f, top ? -.12f : -.55f, 1.f)), p = r; const float curl = top ? .27f : -.10f; for (int z = 0; z < 9; ++z) { s.p[z] = Vec3(p.x*side, p.y, p.z); p += d*(len/8); d = normalize(d + Vec3(out_*.05f, curl, 0)); } } }
        else if (i < two + nh) {      // the head: roots scattered evenly over the scalp, combed back
            s.kind = kHead; const int k = i - two; const float y = 1 - (k+.5f)/nh*1.55f, r = std::sqrt(std::max(0.f, 1-y*y)), a = k*2.399963f; Vec3 d(r*std::cos(a), y, r*std::sin(a)); d = normalize(d + Vec3(R(i,1)-.5f, R(i,2)-.5f, R(i,3)-.5f)*.022f); const Vec3 c(0, 1.705f, .008f); Vec3 p = c + d*.165f; bool on = false; for (int j = 0; j < 160; ++j) { const float v = f(p); if (v < 4e-5f) { on = true; break; } p = p - d*clampf(v*.7f, 3e-5f, .012f); if (dot(p-c,d) < .02f) break; }
            const float h = on ? sk.hairline(p) : -1; if (!on || h < 0 || R(i,4) > .18f + .82f*face::step01(0, .009f, h)) return; const maps::Skin::Place q = sk.place(p); if (q.ear > .05f || q.lid > .02f) return;
            const Vec3 n = normalOf(f, p, 1.5e-3f); s.up = n; const float ey = face::step01(1.75f, 1.69f, p.y)*face::step01(.05f, -.02f, p.z), hair_ = .55f + .85f*R(i,9); s.colour = (w ? Vec3(.150f,.050f,.020f) : Vec3(.048f,.029f,.019f))*hair_; s.width = 7.0e-5f*(.8f + .4f*R(i,8));
            Vec3 to = w ? normalize(Vec3(0,1.765f,-.115f) - p + Vec3(0,.03f*face::step01(.0f,.06f,p.z),0)) : normalize(Vec3(p.x*2.2f, lerpf(.05f,-1.f,face::step01(1.78f,1.71f,p.y)), lerpf(-.35f, .45f, face::step01(-.085f, -.005f, p.z)))); (void)ey; const float edge = face::step01(0, .016f, h); const float len = w ? .044f*(.6f + .6f*R(i,5)) : lerpf(.0035f, .013f, edge*face::step01(1.70f, 1.76f, p.y))*(.7f + .6f*R(i,5)), lift = (w ? .0012f + .0022f*R(i,6)*edge : len*(.30f + .35f*R(i,6)));
            to = normalizeSafe(to + Vec3(R(i,5)-.5f, R(i,6)-.5f, R(i,7)-.5f)*(w ? .16f : .75f), to); Vec3 x = p; for (int j = 0; j < 9; ++j) { const float u = j/8.f; const Vec3 m = normalOf(f, x, 2e-3f); s.p[j] = x + m*(lift*std::sin(kPi*.5f*std::min(1.f, u*1.6f))); const Vec3 g = normalizeSafe(to - m*dot(to,m), to); x = x + g*(len/8); x = x - m*f(x); } }
        else {      // two days of beard
            s.kind = kBeard; const float a = (R(i,1)-.5f)*3.5f, y = lerpf(1.545f, b.at("tragion").y + .004f, R(i,2)); const Vec3 from(std::sin(a)*.17f, y, .015f + std::cos(a)*.17f), c(0, y, .015f); const Vec3 d = normalize(c - from); Vec3 p = from; bool on = false; for (int j = 0; j < 160; ++j) { const float v = f(p); if (v < 3e-5f) { on = true; break; } p += d*clampf(v*.7f, 3e-5f, .012f); if (dot(p-c,d) > 0) break; } if (!on) return; const auto q = sk.place(p); if (R(i,3) > q.beard*1.05f*saturate(.92f + .28f*noise(p*110.f)) - .04f || q.lip > .02f || q.nose > .4f) return;
            const Vec3 n = normalOf(f, p, 1e-3f); s.up = n; s.width = 5.8e-5f*(.8f+.5f*R(i,8)); s.colour = Vec3(.060f,.037f,.025f)*(.7f + 1.1f*R(i,4)); const float len = (.8f + 1.9f*R(i,5))*mm; Vec3 g(p.x*2.5f, -1, .1f); g = normalizeSafe(g - n*dot(g,n) + Vec3(R(i,6)-.5f,R(i,7)-.5f,0)*.7f, g); for (int j = 0; j < 9; ++j) { const float u = j/8.f; s.p[j] = p + g*(len*u) + n*(len*.45f*u*(1.3f-.5f*u)); } }
    });
    for (const Strand& s : S) if (lengthSq(s.up) > .1f) out.push_back(s);
}
// Every ray a strand covers, far strands first: put(index, depth, cover 0..1, strand, direction, place along it).
template <class To, class Put> void draw(const std::vector<Strand>& all, int S, float px, To toPixel, Put put) {
    std::vector<std::pair<float,int>> order; for (int i = 0; i < (int)all.size(); ++i) { float x, y; order.push_back({ -toPixel(all[i].p[4], x, y), i }); } std::sort(order.begin(), order.end());
    for (auto& o : order) { const Strand& s = all[o.second]; float x0, y0, d0 = toPixel(s.p[0], x0, y0); for (int j = 1; j < 9; ++j) { float x1, y1; const float d1 = toPixel(s.p[j], x1, y1); const float u = (j-.5f)/8, r = .5f*s.width*(1 - .75f*u*u)/px, thin = std::min(1.f, 2*r), R = std::max(.5f, r) + .5f; const Vec3 tan = normalizeSafe(s.p[j]-s.p[j-1], Vec3(0,1,0));
        const int ax = std::max(0, (int)std::floor(std::min(x0,x1)-R)), bx = std::min(S-1, (int)std::ceil(std::max(x0,x1)+R)), ay = std::max(0, (int)std::floor(std::min(y0,y1)-R)), by = std::min(S-1, (int)std::ceil(std::max(y0,y1)+R)); const float dx = x1-x0, dy = y1-y0, l2 = std::max(1e-6f, dx*dx+dy*dy);
        for (int y = ay; y <= by; ++y) for (int x = ax; x <= bx; ++x) { const float t = ((x+.5f-x0)*dx + (y+.5f-y0)*dy)/l2; if ((t < 0 && j > 1) || t < -.5f || t >= 1) continue; const float tt = saturate(t), d = std::hypot(x+.5f-x0-dx*tt, y+.5f-y0-dy*tt), c = saturate(R - d)*thin; if (c > .01f) put((size_t)y*S+x, lerpf(d0,d1,tt), c, s, tan, u); }
        x0 = x1; y0 = y1; d0 = d1; } }
}
}} // namespace anat::hair
