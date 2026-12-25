// fabrics.h - the tiles of WardrobeFabrics.h, made from the structure each cloth has.
// Written block compressed as one file: fabrics.bin holds two arrays of layers,
// normal (BC5) then tone, mask, roughness, occlusion (BC7).
#pragma once
#include "wbody.h"
#include "../../../../src/game/WardrobeFabrics.h"
#include "../../../../src/render/BlockCompress.cpp"

namespace wear {
using namespace pm;
static const int kFabN = 512;
inline uint8_t u8c(float x) { return (uint8_t)std::lround(clampf(x, 0, 1)*255); }

inline Swatch fieldSwatch(float L, const std::function<void(float,float,Swatch::Px&)>& f, float reach) { Swatch s; s.begin(L, L, L/kFabN, Vec3(1,1,1), 0, .8f); s.field([&](float x, float y, Swatch::Px& q) { f(x/L, y/L, q); }); s.finish(reach); return s; }

inline Swatch makeFabric(int id) {
    const FabricInfo& F = kFabrics[id]; const float t = F.lx/kFabN; Yarn y; y.seed = id*7 + 3; y.fuzz = .35f;
    auto wave = [](float x) { return .5f + .5f*std::cos(2*kPi*x); };
    switch (id) {
    case FAB_JERSEY: return knitSwatch(40, 54, .0008f, .0006f, .00023f, y, t);
    case FAB_FLEECE: y.fuzz = .9f; return knitSwatch(32, 45, .0011f, .00076f, .00032f, y, t);
    case FAB_KNIT: y.fuzz = .6f; return knitSwatch(16, 22, .0019f, .0014f, .00054f, y, t);
    case FAB_CHUNKY: y.fuzz = .8f; y.plies = 3; return knitSwatch(8, 10, .0055f, .0042f, .00155f, y, t);
    case FAB_RIB: y.fuzz = .3f; return ribSwatch(8, 2, 2, 24, .0010f, .0010f, .00029f, y, t);
    case FAB_POPLIN: return plainSwatch(64, 64, .0004f, .0004f, .5f, 5, t);
    case FAB_OXFORD: return plainSwatch(32, 32, .0008f, .0008f, .8f, 6, t);
    case FAB_TWILL: return twillSwatch(48, 48, .0005f, .0005f, 2, 1, .5f, 7, t);
    case FAB_DENIM: return twillSwatch(48, 48, .00065f, .00065f, 3, 1, 1.6f, 8, t);
    case FAB_CANVAS: return plainSwatch(24, 24, .0011f, .0011f, .8f, 9, t);
    case FAB_LINEN: return plainSwatch(32, 32, .0009f, .0009f, 3.2f, 10, t);
    case FAB_LEATHER: return leatherSwatch(F.lx, .0008f, .00006f, 11, t);
    case FAB_GRAIN: return leatherSwatch(F.lx, .0017f, .00022f, 12, t);
    case FAB_SUEDE: return suedeSwatch(F.lx, .00022f, .00012f, 13, t);
    case FAB_PIQUE: return fieldSwatch(F.lx, [&](float u, float v, Swatch::Px& q) { float a = u*20, b = v*20; bool odd = ((int)std::floor(b)) & 1; float x = fr(a + (odd ? .5f : 0)) - .5f, z = fr(b) - .5f, r = std::sqrt(x*x + z*z*1.1f), hole = sst(.40f, .12f, r), yarn = .5f + .5f*std::sin(2*kPi*(u*160 + v*40)); q.h = -.00026f*hole + .00004f*yarn; q.c = Vec3(1,1,1)*(1 - .16f*hole + .05f*yarn + .03f*noiseTile(Vec3(u*90,v*90,1),90)); q.r = .85f; q.k = hole; }, .0008f);
    case FAB_CORD: return fieldSwatch(F.lx, [&](float u, float v, Swatch::Px& q) { float w = fr(u*8) - .5f, c = std::sqrt(std::max(0.f, 1 - sq(w/.47f))), nap = noiseTile(Vec3(u*220,v*110,2),220) , big = tex::fbm2(u,v,8,5,3,31); q.h = .00075f*c + .00007f*nap*c; q.c = Vec3(1,1,1)*(.62f + .38f*c + .08f*nap + .07f*big); q.r = .9f; q.k = 1 - c; }, .0016f);
    case FAB_FLANNEL: { Swatch s = twillSwatch(48, 48, .000625f, .000625f, 2, 2, 1.f, 14, t); s.lv.resize(1); s.field([&](float x, float z, Swatch::Px& q) { float u = x/s.Lx, v = z/s.Ly, n = tex::fbm2(u,v,90,60,3,15); q.h = q.h*.35f + .00009f*n; q.c = q.c*.5f + Vec3(.46f,.46f,.46f)*(1 + .22f*n); q.k = lerpf(q.k, .5f, .25f); q.r = .94f; }); s.finish(.0006f); return s; }
    case FAB_CABLE: return fieldSwatch(F.lx, [&](float u, float v, Swatch::Px& q) {
        const float col = u*2, c = fr(col) - .5f; float h, tone = 1; const float P = v*2;                          // two repeats across, two turns up
        float best = 0; float su = 0, sv = v*44; bool on = false;
        for (int k = 0; k < 2; ++k) { float ph = kPi*k, x = .13f*std::sin(2*kPi*P*.5f*2 + ph), lift = std::cos(2*kPi*P*.5f*2 + ph); float d = (c - x)/.105f; if (std::fabs(d) < 1) { float hh = std::sqrt(1 - d*d)*(.8f + .28f*lift); if (hh > best) { best = hh; su = d; on = true; sv = v*44 + .4f*k; } } }
        float plainW = std::fabs(c) > .27f ? 1.f : 0.f; float st = plainW > 0 ? fr(u*46) - .5f : su*.5f, vee = fr(sv + std::fabs(st)*1.3f); float loop = std::sqrt(std::max(0.f, 1 - sq((vee - .5f)*2)));
        if (!on && plainW < .5f) { float bump = wave(u*46)*wave(v*44 + .5f); h = -.0022f + .0009f*bump; tone = .62f + .2f*bump; } else { h = (on ? .0032f*best : .0f) + .0011f*loop; tone = .70f + .26f*loop + (on ? .06f*best : 0); }
        float f = noiseTile(Vec3(u*200, v*150, 3), 200); (void)f; q.h = h; q.c = Vec3(1,1,1)*tone; q.r = .9f; q.k = on ? 1.f : 0.f; }, .004f);
    case FAB_RIPSTOP: return fieldSwatch(F.lx, [&](float u, float v, Swatch::Px& q) { float w = .5f + .25f*std::cos(2*kPi*u*96)*((int)std::floor(v*96)&1 ? 1.f : -1.f), g = std::max(sst(.10f,.03f,std::fabs(fr(u*4)-.5f)), sst(.10f,.03f,std::fabs(fr(v*4)-.5f))); q.h = .00003f*w + .00011f*g; q.c = Vec3(1,1,1)*(.94f + .05f*w + .03f*g); q.r = .5f + .05f*g; q.k = g; }, .0004f);
    case FAB_NYLON: return fieldSwatch(F.lx, [&](float u, float v, Swatch::Px& q) { float w = std::cos(2*kPi*u*128)*std::cos(2*kPi*v*128); q.h = .000012f*w; q.c = Vec3(1,1,1)*(.97f + .02f*w); q.r = .40f + .05f*tex::fbm2(u,v,10,10,3,5); q.k = .5f; }, .0002f);
    case FAB_MELTON: return fieldSwatch(F.lx, [&](float u, float v, Swatch::Px& q) { float a = tex::fbm2(u,v,70,60,3,21), b = tex::fbm2(u + .02f*a,v,24,160,3,22), c = tex::fbm2(u,v,9,9,2,23); q.h = .00010f*(a + b); q.c = Vec3(1,1,1)*(.94f + .16f*a + .12f*b + .06f*c); q.r = .95f; q.k = saturate(.5f + .9f*tex::fbm2(u,v,130,130,2,24)); }, .0005f);
    case FAB_TWEED: return fieldSwatch(F.lx, [&](float u, float v, Swatch::Px& q) { const int n = 48; float x = u*n, z = v*n; int i = (int)std::floor(x), j = (int)std::floor(z), rib = (i/8)&1, ii = i%8; int d = rib ? wrapi(j - ii, 4) : wrapi(j + ii + 1, 4); bool warp = d < 2; float a = fr(x) - .5f, b = fr(z) - .5f; float th = warp ? std::sqrt(std::max(0.f,1 - sq(a*2)))*(1 - .5f*sq(b*2)) : std::sqrt(std::max(0.f,1 - sq(b*2)))*(1 - .5f*sq(a*2)); float f = tex::fbm2(u,v,140,140,2,25); q.h = .00016f*th + .00005f*f; q.c = Vec3(1,1,1)*(.70f + .24f*th + .16f*f + .10f*(hf(i, 3, 9) - .5f)); q.r = .92f; q.k = warp ? 1.f : 0.f; }, .0007f);
    case FAB_MESH: return fieldSwatch(F.lx, [&](float u, float v, Swatch::Px& q) { float a = u*10, b = v*12; bool odd = ((int)std::floor(b))&1; float x = fr(a + (odd ? .5f : 0)) - .5f, z = fr(b) - .5f, hole = sst(.34f,.22f,std::sqrt(x*x + z*z*.8f)), y2 = .5f + .5f*std::sin(2*kPi*(u*110)); q.h = -.0004f*hole + .00004f*y2; q.c = Vec3(1,1,1)*(1 - .60f*hole + .04f*y2); q.r = .62f + .2f*hole; q.k = hole; }, .0009f);
    case FAB_RUBBER: return fieldSwatch(F.lx, [&](float u, float v, Swatch::Px& q) { float a = tex::fbm2(u,v,60,60,4,26); q.h = .00004f*a; q.c = Vec3(1,1,1)*(.98f + .05f*a); q.r = .72f + .10f*tex::fbm2(u,v,9,9,3,27); q.k = saturate(.5f+a); }, .0006f);
    case FAB_METAL: return fieldSwatch(F.lx, [&](float u, float v, Swatch::Px& q) { float a = tex::fbm2(u,v,8,160,3,28), b = tex::fbm2(u,v,7,7,3,29); q.h = .000006f*a; q.c = Vec3(1,1,1)*(.96f + .05f*b); q.r = .28f + .07f*a + .08f*b; q.k = saturate(.5f+b); }, .0003f);
    case FAB_SHERPA: return fieldSwatch(F.lx, [&](float u, float v, Swatch::Px& q) { float w = tex::fbm2(u,v,8,8,2,30)*.02f; tex::Cell c = tex::cells(fr(u + w + 1), fr(v - w + 1), 14, 14, F.lx, .95f, 32); float k = sst(0,.0021f,c.edge), a = std::atan2(c.dy,c.dx), r = std::sqrt(c.dx*c.dx + c.dy*c.dy), curl = .5f + .5f*std::sin(a*2 + r*5200 + c.rnd(2)*6.f), f = tex::fbm2(u,v,120,120,2,33); q.h = .0022f*k*(.7f + .3f*c.rnd(1)) + .0004f*curl*k + .0002f*f; q.c = Vec3(1,1,1)*(.62f + .30f*k + .09f*curl*k + .08f*f); q.r = .97f; q.k = k; }, .0030f);
    case FAB_SATIN: return fieldSwatch(F.lx, [&](float u, float v, Swatch::Px& q) { float a = tex::fbm2(u,v,150,12,3,34); q.h = .000014f*a; q.c = Vec3(1,1,1)*(.97f + .05f*a); q.r = .30f + .05f*a; q.k = .5f; }, .0002f);
    case FAB_WEBBING: return fieldSwatch(F.lx, [&](float u, float v, Swatch::Px& q) { float a = fr(v*12) - .5f, h = std::sqrt(std::max(0.f, 1 - sq(a*2))); bool odd = ((int)std::floor(v*12))&1; float b = fr(u*16 + (odd ? .5f : 0)) - .5f, g = std::sqrt(std::max(0.f, 1 - sq(b*2.0f))); q.h = .00045f*h*(.5f + .5f*g); q.c = Vec3(1,1,1)*(.66f + .34f*h*g + .05f*tex::fbm2(u,v,90,90,2,35)); q.r = .70f; q.k = 1 - h; }, .0010f);
    case FAB_ZIP: { Swatch s; s.begin(F.lx, F.ly, t, Vec3(1,1,1), 0, .8f); s.field([&](float x, float z, Swatch::Px& q) { float u = x/F.lx - .5f, v = z/F.ly*14; float au = std::fabs(u); bool right = u > 0; float w = fr(v + (right ? .5f : 0)) - .5f; bool tooth = (right ? u > -.045f : u < .045f) && au < .16f && std::fabs(w) < .30f; float tape = .5f + .5f*std::cos(2*kPi*z/F.ly*64); q.h = tooth ? .0009f*std::sqrt(std::max(.05f, 1 - sq(w/.33f))) : au < .2f ? -.0003f : .00005f*tape; q.k = tooth ? 1.f : 0.f; q.c = Vec3(1,1,1)*(tooth ? .95f : .80f + .1f*tape); q.r = tooth ? .30f : .85f; }); s.finish(.0010f); return s; }
    case FAB_STRAW: return fieldSwatch(F.lx, [&](float u, float v, Swatch::Px& q) { const int n = 10; float x = u*n, z = v*n; int i = (int)std::floor(x), j = (int)std::floor(z); bool warp = (i + j)&1; float a = fr(x) - .5f, b = fr(z) - .5f, ac = warp ? a : b, al = warp ? b : a; float h = std::sqrt(std::max(0.f, 1 - sq(ac*2)))*(1 - .7f*sq(al*2)), fib = noiseTile(warp ? Vec3(u*180,v*20,1) : Vec3(u*20,v*180,2), 180), id = hf(warp ? i : 99, warp ? 99 : j, 5); q.h = .0007f*h + .00006f*fib; q.c = Vec3(1,1,1)*(.60f + .32f*h + .12f*fib + .14f*(id - .5f)); q.r = .68f; q.k = id; }, .0014f);
    case FAB_CREASE: return fieldSwatch(F.lx, [&](float u, float v, Swatch::Px& q) { float w = tex::fbm2(u,v,3,3,2,41)*.06f; float a = tex::fbm2(u + w,v - w,5,7,3,42), b = tex::ridge2(u - w,v + w,4,5,2,43), c = tex::ridge2(u + w,v,7,6,2,44); q.h = .0026f*a + .0011f*sst(.15f,1,b) + .0007f*sst(.2f,1,c); q.c = Vec3(1,1,1)*(.5f + .5f*a); q.r = .5f; q.k = saturate(.5f + a); }, .01f);
    default: return fieldSwatch(F.lx, [&](float u, float v, Swatch::Px& q) { float a = tex::fbm2(u,v,40,40,3,45); q.h = .000008f*a; q.c = Vec3(1,1,1)*(.98f + .03f*a); q.r = .32f + .05f*a; q.k = .5f; }, .0004f);
    }
}

inline bool writeFabrics(const std::string& path, const std::string& look) {
    std::vector<bc::Encoded> nrm(FAB_COUNT), mat(FAB_COUNT); std::vector<Image> pics(FAB_COUNT);
    forge::parallelFor(FAB_COUNT, [&](int id) {
        const FabricInfo& F = kFabrics[id]; Swatch s = makeFabric(id); if (std::fabs(s.Lx - F.lx) > .0004f || std::fabs(s.Ly - F.ly) > .0004f) std::printf("fabric %s is %.4f x %.4f m, the table says %.4f x %.4f\n", F.name, s.Lx, s.Ly, F.lx, F.ly);
        const int N = kFabN; std::vector<Swatch::Px> g((size_t)N*N); double tone = 0; for (int j = 0; j < N; ++j) for (int i = 0; i < N; ++i) { g[(size_t)j*N+i] = s.at((i+.5f)/N*s.Lx, (j+.5f)/N*s.Ly, s.Lx/N*1.15f); tone += g[(size_t)j*N+i].c.x; } tone /= (double)N*N; double rm = 0; for (auto& q : g) rm += q.r; rm /= g.size();
        bc::Level a, b; a.w = a.h = b.w = b.h = N; a.rgba.resize((size_t)N*N*4); b.rgba.resize((size_t)N*N*4); Image im(N, N, 3);
        for (int j = 0; j < N; ++j) for (int i = 0; i < N; ++i) { auto at = [&](int x, int y) -> const Swatch::Px& { return g[(size_t)wrapi(y,N)*N + wrapi(x,N)]; }; const Swatch::Px& q = at(i,j); float gx = (at(i+1,j).h - at(i-1,j).h)/(2*s.Lx/N), gy = (at(i,j+1).h - at(i,j-1).h)/(2*s.Ly/N); Vec3 n = normalize(Vec3(-gx, -gy, 1)); size_t k = ((size_t)j*N+i)*4;
            a.rgba[k] = u8c(n.x*.5f + .5f); a.rgba[k+1] = u8c(n.y*.5f + .5f); a.rgba[k+2] = 255; a.rgba[k+3] = 255; float to = (float)(q.c.x/tone)*.5f; b.rgba[k] = u8c(to); b.rgba[k+1] = u8c(q.k); b.rgba[k+2] = u8c((float)(q.r/rm)*.5f); b.rgba[k+3] = u8c(q.ao); float li = saturate(dot(n, normalize(Vec3(-.5f,.5f,.8f))))*to*2*q.ao; im.at(i,j)[0] = im.at(i,j)[1] = im.at(i,j)[2] = u8c(li*.6f); }
        pics[id] = im; nrm[id] = bc::Encoded{ N, N, bc::compress(std::move(a), bc::MapKind::Normal, 4) }; mat[id] = bc::Encoded{ N, N, bc::compress(std::move(b), bc::MapKind::Orm, 4) }; });
    if (!look.empty()) { Sheet sh; sh.cols = 8; sh.tileW = sh.tileH = 300; for (int i = 0; i < FAB_COUNT; ++i) sh.add(pics[i], kFabrics[i].name); writePng(look, sh.compose()); }
    std::vector<bc::Encoded> all = nrm; all.insert(all.end(), mat.begin(), mat.end()); std::remove(path.c_str()); bc::writeCache(path, FAB_COUNT, all); return true;
}
} // namespace wear
