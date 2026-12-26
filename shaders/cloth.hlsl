// =============================================================================
//  cloth.hlsl - the clothes of the character editor (src/game/Wardrobe.cpp).
//
//  A garment brings no texture of its own. Its vertices know where they lie on
//  the pattern (metres), how far the nearest seam and the nearest open edge are,
//  and which of six materials they are made of; a material is a tiling fabric,
//  a pattern drawn here, and colours. So seams, stitches and prints stay sharp
//  at any distance, and a hundred garments share two texture arrays.
// =============================================================================
#include "pbr.hlsli"
#include "passes.hlsli"

Texture2DArray gFabN : register(t10);    // normal xy
Texture2DArray gFabM : register(t11);    // tone (half is neutral), mask, roughness (half), occlusion
SamplerState   gFabS : register(s5);

struct ClothMat
{
    float4 a;       // rgb, roughness
    float4 b;       // rgb, sheen
    float4 c;       // rgb, metalness
    float4 fab;     // layer, tiles per metre along u and v, relief
    float4 pat;     // pattern, scale in metres (or its own meaning), z: cloth creases 0..1, w: gloss coat
};
#ifndef CLOTH_MATS
#define CLOTH_MATS 6          // street_cloth.hlsl sews a whole outfit into one
#endif
cbuffer CBCloth : register(b9)
{
    ClothMat gMat[CLOTH_MATS];
    float4 gThread;     // rgb, w: 1 when the garment has a thread colour of its own
};

struct VSIn
{
    float4 pos    : POSITION;       // unorm, see WardrobeFile.h
    float4 nrm    : NORMAL;         // snorm xyz
    float4 tan    : TANGENT;        // snorm xyz
    float2 uv     : TEXCOORD0;      // metres of the pattern
    uint4  bones  : BLENDINDICES;
    float4 weight : BLENDWEIGHT;
    float4 seam   : TEXCOORD1;      // to a seam, to an edge (0..1 = 62.5 mm), occlusion, wrinkle
    uint4  kind   : TEXCOORD2;      // material, stitching, 1: the turned-in side of an edge
};
struct VSOut
{
    float4 clip : SV_POSITION;
    float3 wpos : TEXCOORD0;
    float3 nrm  : TEXCOORD1;
    float3 tan  : TEXCOORD2;
    float2 uv   : TEXCOORD3;
    float4 seam : TEXCOORD4;
    float3 rest : TEXCOORD5;
    nointerpolation uint3 kind : TEXCOORD6;
};

VSOut place(VSIn i)
{
    VSOut o; float3 p, n;
    skin(i.weight, i.bones, i.pos.xyz, i.nrm.xyz, p, n);
    float4x4 m = gBones[i.bones.x]*i.weight.x + gBones[i.bones.y]*i.weight.y + gBones[i.bones.z]*i.weight.z + gBones[i.bones.w]*i.weight.w;
    o.wpos = p; o.nrm = n; o.tan = mul(float4(i.tan.xyz, 0.0), m).xyz;
    o.uv = i.uv; o.seam = i.seam; o.rest = i.pos.xyz; o.kind = i.kind.xyz;
    o.clip = mul(float4(p, 1.0), gViewProj);
    return o;
}
VSOut VSMain(VSIn i)    { return place(i); }
VSOut VSPrepass(VSIn i) { return place(i); }
float4 VSShadow(VSIn i) : SV_POSITION { VSOut o = place(i); return mul(float4(o.wpos, 1.0), gShadowViewProj); }

// ------------------------------------------------------------- patterns ---
float h11(float n) { return frac(sin(n*127.1)*43758.5453); }
float h21(float2 p) { return frac(sin(dot(p, float2(127.1, 311.7)))*43758.5453); }
float2 h22(float2 p) { return frac(sin(float2(dot(p, float2(127.1, 311.7)), dot(p, float2(269.5, 183.3))))*43758.5453); }
float vn(float2 p) { float2 i = floor(p), f = frac(p); f = f*f*(3 - 2*f); return lerp(lerp(h21(i), h21(i + float2(1,0)), f.x), lerp(h21(i + float2(0,1)), h21(i + 1), f.x), f.y); }
float vn3(float2 p) { return vn(p)*.55 + vn(p*2.1 + 7.3)*.3 + vn(p*4.3 + 3.1)*.15; }
// a line of width w round x = 0, as wide as a pixel at least and then only fainter
float ln(float x, float w, float fw) { float a = max(w, fw); return saturate((a - abs(x))/max(fw, 1e-6) + .5)*saturate(w/a); }
float st(float d, float fw) { return saturate(d/max(fw, 1e-6) + .5); }      // 1 inside, d > 0
float tri01(float x) { return abs(frac(x) - .5)*2; }

// seven segments, x and y in 0..1
float digit(float2 p, int d, float fw)
{
    static const int seg[10] = { 0x77, 0x24, 0x5D, 0x6D, 0x2E, 0x6B, 0x7B, 0x25, 0x7F, 0x6F };
    int m = seg[d]; float t = .13, r = 1e3; float2 q = p; float o = .0;
    #define SEG(bit, A, B) if (m & bit) { float2 ab = B - A; float2 e = q - A - ab*saturate(dot(q - A, ab)/dot(ab, ab)); r = min(r, max(abs(e.x), abs(e.y)*1.0) - t); }
    SEG(0x01, float2(.16,.9), float2(.84,.9)) SEG(0x02, float2(.16,.9), float2(.16,.5)) SEG(0x04, float2(.84,.9), float2(.84,.5)) SEG(0x08, float2(.16,.5), float2(.84,.5))
    SEG(0x10, float2(.16,.5), float2(.16,.1)) SEG(0x20, float2(.84,.5), float2(.84,.1)) SEG(0x40, float2(.16,.1), float2(.84,.1))
    #undef SEG
    return r + o;
}

float3 patterned(ClothMat m, float2 uv, float3 rest, float4 tile, float2 fw2, inout float rough, inout float metal)
{
    const int id = (int)(m.pat.x + .5); const float s = max(m.pat.y, 1e-4), fw = max(fw2.x, fw2.y);
    const float3 A = m.a.rgb, B = m.b.rgb, C = m.c.rgb; const float k = tile.g;
    const float zone = floor((uv.x + 1.0)*.5); const float u = uv.x - zone*2, v = uv.y;         // zone 0 front, 1 back, 2 sleeve, 3 other
    if (id == 0) return A;
    if (id == 1) return lerp(B, A, smoothstep(.2, .8, k));
    if (id == 2) { float x = frac(v/s); return lerp(A, B, st((s*.21 - abs(x - .5)*s), fw)); }
    if (id == 3) { float x = frac(uv.x/s); return lerp(A, C, st((s*.16 - abs(x - .5)*s), fw)); }
    if (id == 4) {
        float2 p = uv/s; float2 q = abs(frac(p) - .5); float f = fw/s; float2 wide = float2(st(.17 - q.x, f), st(.17 - q.y, f)), thin = float2(ln(q.x - .29, .012, f), ln(q.y - .29, .012, f)), mid = float2(ln(q.x - .235, .018, f), ln(q.y - .235, .018, f)), acc = float2(ln(q.x - .5, .02, f), ln(q.y - .5, .02, f));
        float tw = .5 + (k - .5)*.7; float3 x = lerp(lerp(lerp(A, B, wide.x), B, mid.x), C, max(thin.x, acc.x)), y = lerp(lerp(lerp(A, B, wide.y), B, mid.y), C, max(thin.y, acc.y)); return lerp(x, y, tw); }
    if (id == 5) { float2 q = float2(st(.25 - abs(frac(uv.x/s) - .5), fw/s), st(.25 - abs(frac(uv.y/s) - .5), fw/s)); float a = (q.x + q.y)*.5; return lerp(B, A, a >= .75 ? a : a); }
    if (id == 6) { float2 p = uv/s; float r = floor(p.y); p.x += frac(r*.5); float2 q = frac(p) - .5; return lerp(A, C, st(.21 - length(q), fw/s)); }
    if (id == 7) { float2 p = uv/s; p += (vn3(p*2.3) - .5)*.35; float f = fw/s*2.2, n1 = vn3(p*2.0 + 3), n2 = vn3(p*2.6 + 17), n3 = vn3(p*3.1 + 41); float3 c = A; c = lerp(c, C, st(n1 - .56, f)); c = lerp(c, B, st(n2 - .585, f)); return lerp(c, lerp(A, B, .45), st(n3 - .64, f)); }
    if (id == 8) {      // big flowers and leaves
        float3 c = A; float f = fw/s; [unroll] for (int l = 0; l < 2; ++l) { float2 p = uv/s*(l ? 1.35 : 1) + l*5.37, g = floor(p); [unroll] for (int a = -1; a <= 1; ++a) [unroll] for (int b = -1; b <= 1; ++b) { float2 cell = g + float2(a, b), o = cell + .2 + .6*h22(cell + l*9) - p; float hh = h21(cell + 31 + l*7), ang = atan2(o.y, o.x) + hh*6.28, r = length(o);
            if (l == 0) { float leaf = .46*pow(abs(cos(ang*1.5)), 5.0) + .02; float vein = abs(sin(ang*1.5))*r; c = lerp(c, lerp(B, A, .25 + .3*step(vein, .006)), st(leaf - r, f*1.5)); }
            else { float pet = .30*(.72 + .28*abs(cos(ang*2.5))); float3 fl = hh > .5 ? C : lerp(C, B, .75); c = lerp(c, fl*(.72 + .5*smoothstep(.05, .28, r)), st(pet - r, f*1.5)); c = lerp(c, lerp(B, C, .35)*1.1, st(.055 - r, f*1.5)); } } } return c; }
    if (id == 9) {      // fair isle: bands of small stitches round the yoke
        float2 cell = float2(.0038, .0028); float2 g = floor(uv/cell); float row = g.y - floor(1.40/cell.y); float3 c = A; float d = -row; if (zone == 2) d = 200;
        if (d >= -22 && d < 58) { float y = d + 22, x = g.x; float bnd = floor(y/16), yy = y - bnd*16; float on = 0; if (bnd == 0 || bnd == 4) on = (abs(fmod(abs(x), 6) - 3) + abs(yy - 7) == 3) || yy == 0 || yy == 14; else if (bnd == 1 || bnd == 3) on = (yy > 2 && yy < 12 && abs(fmod(abs(x) + 6, 12) - 6) <= 5 - abs(yy - 7) && fmod(abs(x) + yy, 2) < 1); else on = (abs(fmod(abs(x), 10) - 5) == abs(fmod(yy, 10) - 5)) || yy == 1 || yy == 13; float3 col = bnd == 2 ? C : B; c = lerp(A, col, on*saturate(1.6 - fw/.004)*1.0 + .30*saturate(fw/.004 - .6)); }
        if (zone == 2 || zone == 3) { } else if (frac(row/14) < .07 && frac(g.x/8) < .13 && d >= 60) c = B; return c; }
    if (id == 10) { float2 p = uv/float2(s*.62, s); float d = abs(frac(p.x) - .5) + abs(frac(p.y) - .5), alt = frac((floor(p.x) + floor(p.y))*.5); float f = fw/s*2; float3 c = lerp(A, alt > .25 ? B : lerp(A, B, .45), st(.5 - d, f)); float2 q = frac(p + .5) - .5; float l = min(abs(q.x - q.y), abs(q.x + q.y)); return zone <= 1 ? lerp(c, C, ln(l, .022, f)*.85) : A; }
    if (id == 11) return lerp(A, B, st(.045 - abs(v - 1.27), fw));
    if (id == 12) { float2 q = abs(frac(uv/s) - .5); return lerp(A, B, .75*max(ln(q.x - .5, .012, fw/s), ln(q.y - .5, .012, fw/s))); }
    if (id == 13) { float2 p = uv/s*4; float2 q = p - floor(p/4)*4; float warp = q.x < 2 ? 1 : 0, weft = q.y < 2 ? 1 : 0; float tw = step(.5, frac((q.x + q.y)*.25 + .0)); float a = lerp(warp, weft, tw); float far_ = saturate(fw/s*1.6 - .3); return lerp(B, A, lerp(a, .5, far_)); }
    if (id == 14) { float2 p = float2(u, v - 1.20); if (zone == 2) p = float2(u*1.2, (v - 1.35)*.8); float r = length(p), a = atan2(p.y, p.x); float w = vn3(p*22 + 4)*2.4 + vn3(p*60)*.7, t = sin(a*3 + r*26 + w); float ring = smoothstep(-.25, .55, t), r2 = smoothstep(.2, .9, sin(a*3 + r*26 + w + 2.1)); float fold = .85 + .3*vn3(p*90); float3 c = lerp(A, B, ring*fold); return lerp(c, C, r2*.85); }
    if (id == 15 && zone == 0) { float2 p = float2(u, v - 1.265); float r = length(p); float disc = st(.098 - r, fw); float bars = lerp(1, st(tri01(p.y*46 + .1) - lerp(.05, .75, saturate(-p.y*13)), fw*90), step(p.y, .01)); float hill = -.030 + .018*sin(p.x*31) + .008*sin(p.x*77 + 1); float3 c = lerp(A, lerp(B, m.b.rgb*1.15 + .04, saturate(p.y*7 + .4)), disc*bars*.95); float inside = st(.118 - abs(p.x), fw)*st(p.y + .098, fw); c = lerp(c, C, inside*st(hill - p.y, fw)*.95*step(r, .13)); float crack = smoothstep(.68, .74, vn3(uv*220)); rough = lerp(rough, .60, disc*bars*.6); return lerp(c, A, crack*.35*max(disc*bars, inside)); }
    if (id == 16 && zone <= 1) { float hgt = .150*s; float2 p = float2((zone == 1 ? u : u)/hgt*1.15, (v - 1.255)/hgt + .5); float2 q = p + float2(1.04, 0); float d = 1e3; if (abs(p.x) < 1.2 && p.y > -.1 && p.y < 1.1) { int dg = p.x < 0 ? 2 : 7; q = float2(p.x < 0 ? p.x + 1.06 : p.x - .06, p.y); d = digit(q, dg, 0)*hgt/1.15; } float3 c = lerp(A, C, st(.004 - d, fw)); c = lerp(c, B, st(-d, fw)); float crack = smoothstep(.70, .76, vn3(uv*240)); if (d < .004) { rough = .58; c = lerp(c, A, crack*.3); } return c; }
    if (id == 17) { float2 p = uv/s; float r = floor(p.y*2); p.x += frac(r*.5); float2 q = float2(frac(p.x) - .5, frac(p.y*2)); float d = length(float2(q.x, q.y*.5)), w = tri01(d*5); float3 c = lerp(A, B, st(w - .5, fw/s*9)); return lerp(c, C, .85*step(h21(floor(p*float2(1, 2)) + 3), .22)*st(.13 - d, fw/s)); }
    if (id == 18) { float2 p = uv/s*1.6; float3 c = A; float f = fw/s*2.2; float2 g = floor(p); float best = 9; float2 bo = 0, bc = 0; [unroll] for (int a = -1; a <= 1; ++a) [unroll] for (int b = -1; b <= 1; ++b) { float2 cell = g + float2(a, b), o = cell + .15 + .7*h22(cell) - p; float d = length(o); if (d < best) { best = d; bo = o; bc = cell; } } float an = atan2(bo.y, bo.x); float rr = .30 + .07*sin(an*3 + h21(bc)*6.3), gap = step(-.72, sin(an*2 + h21(bc + 4)*6.3)); c = lerp(c, C*.85, st(rr - best, f)*.7); return lerp(c, B, st(.075 - abs(best - rr), f)*gap); }
    if (id == 19) { float3 c = A; if (rest.y > .95) { float y = rest.y - 1.315 - .10*(abs(rest.x) - .12); c = lerp(A, B, st(y, fw)); c = lerp(c, C, ln(y + .012, .006, fw)); } else { float d = abs(rest.x) - .098 + .25*(rest.y - .55); c = lerp(A, lerp(A, B, .8), st(d, fw)*step(0, rest.z + .2)); c = lerp(c, B, .8*ln(d + .007, .0026, fw)); } return c; }
    if (id == 20) return lerp(A, C, smoothstep(1.32, .92, rest.y + (vn3(uv*14) - .5)*.10)*.6);
    if (id == 21) {     // denim: warp dyed, weft white, worn pale where it rubs
        float hip = rest.y; float ax = abs(abs(rest.x) - .095); float wash = 0; if (hip < .93) { wash = .75*exp(-ax*ax/.0022)*saturate(rest.z*18 + .35)*(smoothstep(.40, .62, hip)*smoothstep(.95, .80, hip) + .55*exp(-(hip - .50)*(hip - .50)/.0035)); wash += .32*exp(-ax*ax/.003)*saturate(-rest.z*16)*exp(-(hip - .86)*(hip - .86)/.004); float wh = smoothstep(.55, .95, sin((rest.y - abs(ax)*1.1)*190 + vn(uv*20)*3))*exp(-(hip - .87)*(hip - .87)/.0012)*saturate(rest.z*14); wash += .28*wh; } else { wash = .42*exp(-(abs(rest.x) - .10)*(abs(rest.x) - .10)/.004)*saturate(rest.z*8)*vn3(uv*9)*1.6; if (zone == 2) wash = .35*exp(-(v - 1.17)*(v - 1.17)/.006)*step(u, 0); }
        wash = saturate(wash*(.72 + .7*vn3(uv*float2(60, 18)))*s); float3 warp = lerp(A, C, wash); return lerp(lerp(B, warp, .55), warp, smoothstep(.15, .75, k))*(.93 + .14*vn(uv*float2(420, 7))); }
    if (id == 22) { float2 cell = float2(.0055, .0042); float2 g = floor(uv/cell); float per = 26; float2 q = fmod(g + float2(1300, 1300), per) - 12; float r0 = 0; bool on = (abs(q.x) == abs(q.y) && abs(q.x) < 9) || ((q.x == 0 || q.y == 0) && abs(q.x) + abs(q.y) < 11) || (abs(abs(q.x) - abs(q.y)) == 3 && abs(q.x) + abs(q.y) == 9); float band = step(1.12, v)*step(v, 1.39); if (zone == 2) band = step(1.17, v)*step(v, 1.36); float3 c = lerp(A, B, on && band > 0 ? 1 : 0); float e = min(abs(v - 1.115), abs(v - 1.395)); return lerp(c, C, (e < .009 && fmod(abs(g.x), 2) < 1 && zone < 2) ? 1 : 0) + r0; }
    if (id == 23) { float2 p = uv/s; float2 g = floor(p), q = frac(p) - .5; float hh = h21(g); q = hh > .5 ? q : -q; q.x += q.y*q.y*1.4; float d = length(q*float2(1.6, 1)); float f = fw/s*1.6; float3 c = lerp(A, B, st(.036 - abs(d - .36), f)); c = lerp(c, B, st(.030 - abs(d - .24), f)*step(.5, frac(atan2(q.y, q.x)*2.55))); c = lerp(c, C, st(.11 - d, f)); float2 e = frac(p + .5) - .5; c = lerp(c, B, st(.045 - length(e), f)); float2 t = frac(p*4) - .5; return lerp(c, B, st(.10 - length(t), f*4)*step(.45, d)); }
    if (id == 24) { float n = vn3(uv*70), b = vn3(uv*24 + 9); return lerp(lerp(A, B, st(n*b - .42, .02)), C, st(vn3(uv*52 + 31)*vn3(uv*19 + 3) - .43, .02)); }
    if (id == 25) { if (zone == 2) { float x = abs(abs(u) - .5); x = abs(uv.x - zone*2 - (u > 0 ? .5 : -.5)); float3 c = lerp(A, B, max(ln(x - .004, .0110, fw), ln(x - .024, .0030, fw))); return c; } return A; }
    if (id == 26) { float x = frac(v/s), y = frac(v/s*.5); return lerp(A, y > .5 ? B : C, st(s*.23 - abs(x - .5)*s, fw)); }
    if (id == 27) { rough = .35; return A*1.0; }
    if (id == 28 && zone == 0) { float2 p = float2(u, v - 1.27); float in_ = st(.105 - abs(p.x), fw)*st(.055 - abs(p.y), fw); float m1 = .035 - abs(p.x + .03)*.9 + .008*sin(p.x*190), m2 = .012 - abs(p.x - .045)*.8 + .006*sin(p.x*160 + 2), snow = m1 - .018 + .006*sin(p.x*240); float3 c = A; float ink = in_*max(st(m1 - p.y, fw), st(m2 - p.y, fw)); c = lerp(c, B, ink*.9); c = lerp(c, C, in_*st(m1 - p.y, fw)*st(p.y - snow, fw)*.95); float fr_ = max(ln(abs(p.x) - .108, .0016, fw)*step(abs(p.y), .06), ln(abs(p.y) - .058, .0016, fw)*step(abs(p.x), .11)); rough = lerp(rough, .62, ink); return lerp(c, B, fr_*.9); }
    return A;
}

// --------------------------------------------------------------- surface ---
struct Cloth { float3 N; float3 base; float rough, metal, ao, sheen; };

// The slope of a height given over the screen, taken off the normal (Mikkelsen).
float3 bumped(float3 N, float3 p, float dhx, float dhy)
{
    float3 dx = ddx_fine(p), dy = ddy_fine(p); float3 r1 = cross(dy, N), r2 = cross(N, dx); float det = dot(dx, r1);
    float3 g = sign(det)*(dhx*r1 + dhy*r2); return normalize(max(abs(det), 1e-12)*N - g);
}
// One row of stitches at distance `at` from the line d measures.
void stitchRow(float d, float at, float along, float fw, inout float cover, inout float h)
{
    float x = d - at, t = frac(along/.0031) - .5; float dash = smoothstep(.40, .30, abs(t));
    float far_ = saturate(fw/.0016 - .5); dash = lerp(dash, .72, far_);
    cover = max(cover, ln(x, .00042, fw)*dash); h += (exp(-x*x/(.0005*.0005))*(.00030*dash) - .00026*exp(-x*x/(.0016*.0016)))*(1 - far_);
}

Cloth surface(VSOut i, bool front)
{
    Cloth s; ClothMat m = gMat[min(i.kind.x, (uint)CLOTH_MATS - 1u)]; const uint style = i.kind.y;
    float3 N = normalize(i.nrm); float3 T = i.tan - N*dot(i.tan, N); T *= rsqrt(max(dot(T, T), 1e-8)); float3 B = cross(N, T); 
    // uv may be mirrored: its own derivatives say which way v runs
    float2 ux = ddx(i.uv), uy = ddy(i.uv); float3 px = ddx(i.wpos), py = ddy(i.wpos); float3 bv = (py*ux.x - px*uy.x)*sign(ux.x*uy.y - ux.y*uy.x + 1e-20); if (dot(bv, B) < 0) B = -B;
    const float fwp = max(length(px), length(py))*.7;
    float2 tuv = i.uv*m.fab.yz; float2 n2 = gFabN.Sample(gFabS, float3(tuv, m.fab.x)).rg*2 - 1; float4 t = gFabM.Sample(gFabS, float3(tuv, m.fab.x));
    float2 nn = n2*m.fab.w;
    // small creases: where cloth bends often
    float cr = m.pat.z*i.seam.w; if (cr > .01) { float2 c1 = gFabN.Sample(gFabS, float3(i.uv/.30, 30)).rg*2 - 1, c2 = gFabN.Sample(gFabS, float3(i.uv.yx/.171 + .37, 30)).rg*2 - 1; nn += (c1 + c2.yx*.7)*cr*.80; }
    s.N = normalize(N + T*nn.x + B*nn.y);
    s.rough = saturate(m.a.w*t.b*2); s.metal = m.c.w; s.sheen = m.b.w;
    s.base = patterned(m, i.uv, i.rest, t, float2(length(float2(ux.x, uy.x)), length(float2(ux.y, uy.y))), s.rough, s.metal);
    if (m.fab.x > 27.5 && m.fab.x < 28.5) { s.metal *= smoothstep(.4, .6, t.g); s.rough = lerp(.85, .32, smoothstep(.4, .6, t.g)); }
    s.base *= lerp(1, t.r*2, .85); s.ao = lerp(1, t.a, .8)*i.seam.z;

    // seams: the ditch between two pieces, the pucker beside it, the thread
    const float sa = i.seam.x*.0625, sb = i.seam.y*.0625; float cover = 0, h = 0, dark = 0; const float wob = vn(i.uv*140) - .5;
    if (style != 0 && fwp < .02)
    {
        float2 ga = float2(ddx(sa), ddy(sa)), gb = float2(ddx(sb), ddy(sb));
        float3 wa = normalize(cross(N, px*0 + 1e-6 + (cross(py, N)*ga.x + cross(N, px)*ga.y))), wb = normalize(cross(N, 1e-6 + (cross(py, N)*gb.x + cross(N, px)*gb.y)));
        // along the seam, in metres of the body at rest: snapped to eight directions so that it does not creep
        float2 da = float2(dot(wa, T), dot(wa, B)), db = float2(dot(wb, T), dot(wb, B)); da = normalize(round(da*1.31) + 1e-5); db = normalize(round(db*1.31) + 1e-5); float la = dot(i.uv, da), lb = dot(i.uv, db);
        if (style != 5 && style != 9 + 100) { h -= .0007*exp(-sa*sa/(.0011*.0011)); dark = max(dark, .38*exp(-sa*sa/(.0008*.0008))); h += wob*.0011*exp(-sa*sa/(.008*.008)); }
        if (style == 2 || style == 9 || style == 8) { stitchRow(sa, .0022, la, fwp, cover, h); stitchRow(sa, .0084, la + .0015, fwp, cover, h); }
        if (style == 10 || style == 6) stitchRow(sa, .0055, la, fwp, cover, h);
        if (style == 11) { stitchRow(sa, .0004, la, fwp, cover, h); }
        if (style == 3) { stitchRow(sb, .0200, lb, fwp, cover, h); stitchRow(sb, .0245, lb + .0015, fwp, cover, h); h += wob*.0007*exp(-(sb - .022)*(sb - .022)/(.007*.007)); }
        if (style == 4) stitchRow(sb, .0022, lb, fwp, cover, h);
        if (style == 6 || style == 10) stitchRow(sb, .0050, lb, fwp, cover, h);
        if (style == 7) { stitchRow(sb, .0200, lb, fwp, cover, h); }
        if (style == 8) { stitchRow(sb, .0020, lb, fwp, cover, h); stitchRow(sb, .0080, lb + .0015, fwp, cover, h); }
        if (style == 9) { stitchRow(sb, .0125, lb, fwp, cover, h); h += wob*.0013*exp(-(sb - .012)*(sb - .012)/(.007*.007)); }
        if (style == 2 || style == 9 || style == 8) { float edge = smoothstep(.0100, .0090, sa); h += edge*.0006; float rub = exp(-(sa - .0095)*(sa - .0095)/(.0014*.0014)) + .8*exp(-sb*sb/(.0016*.0016)); s.base = lerp(s.base, m.c.rgb, .35*rub*(m.pat.x > 20.5 && m.pat.x < 21.5 ? 1 : 0)); }
        const float near_ = saturate(1.5 - fwp/.0022); if (near_ > 0) s.N = lerp(s.N, bumped(s.N, i.wpos, ddx_fine(h), ddy_fine(h)), near_);
    }
#if CLOTH_MATS > 6
    uint own = (uint)(m.pat.w + .5); float3 ownC = pow(float3((own - 1u) >> 16 & 255u, (own - 1u) >> 8 & 255u, (own - 1u) & 255u)/255.0, 2.2);
    float4 gThread_ = own ? float4(ownC, 1) : 0;
#else
    float4 gThread_ = gThread;
#endif
    float3 thread = gThread_.w > .5 ? gThread_.rgb : lerp(s.base*.72, s.base + .05, step(dot(s.base, .333), .05));
    s.base = lerp(s.base*(1 - dark*.6), thread*(.8 + .4*t.r), saturate(cover)); s.ao *= 1 - .55*dark; s.metal *= 1 - saturate(cover); s.rough = lerp(s.rough, .62, saturate(cover)); s.N = normalize(s.N);
    // relief does not reach into the shade: past the terminator a crease may not turn back to the sun
    { float over = dot(s.N, gLightDir.xyz) - max(dot(N, gLightDir.xyz)*1.6 + .10, .0); if (over > 0 && dot(N, gLightDir.xyz) < .3) s.N = normalize(s.N - gLightDir.xyz*over); }
    // The back of a turned-in side shows only where it has slipped through its own front: the front is right behind it.
    if (!front && i.kind.z) discard;
    if (!front) { s.N = -s.N; s.ao *= .55; s.base *= .85; }
    float wet = saturate(gWet.x)*lerp(.45, 1, saturate(N.y*.5 + .5)); s.base *= lerp(1, .66, wet*(1 - s.metal)); s.rough = lerp(s.rough, min(s.rough, .46), wet);      // the water is between the threads: darker, hardly brighter
    s.sheen *= 1 - wet;
    return s;
}

float4 PSPrepass(VSOut i, bool front : SV_IsFrontFace) : SV_Target { Cloth s = surface(i, front); return packPrepass(s.N, s.rough, s.metal, i.wpos); }

float clothSheen(float NoH, float NoL, float NoV, float alpha)
{
    float inv = 1/max(alpha, .07), sin2 = saturate(1 - NoH*NoH); return (2 + inv)*pow(sin2, inv*.5)/6.2831853/max(4*(NoL + NoV - NoL*NoV), 1e-3);
}
float4 PSMain(VSOut i, bool front : SV_IsFrontFace) : SV_Target
{
    Cloth s = surface(i, front);
    float3 c = shadeSurface(s.N, i.wpos, s.base, s.rough, s.metal, s.ao, i.clip.xy, 0);
    float3 V = normalize(gCamPos.xyz - i.wpos), L = gLightDir.xyz, H = normalize(V + L); float NoV = saturate(dot(s.N, V)), NoL = dot(s.N, L), sh = shadowFactor(i.wpos, s.N, saturate(NoL));
    // the same fill the rest of the character gets, so that a sleeve and a face agree in the shade
    float up = saturate(s.N.y*.5 + .5), fill = saturate(.42 - NoL*.45)*lerp(.35, 1, up)*s.ao; c += gSky.rgb*s.base*(1 - s.metal)*fill*.55;
    if (s.sheen > .01) {
        float3 tint = lerp(s.base, sqrt(max(s.base, 0)), .55)*s.sheen; c += tint*gLightColor.rgb*clothSheen(saturate(dot(s.N, H)), saturate(NoL), max(NoV, .05), .42)*saturate(NoL)*sh*.85; c += tint*gSky.rgb*pow(1 - NoV, 3)*s.ao*.55;
    }
    return float4(applyFog(c, i.wpos), 1);
}
