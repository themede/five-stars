// =============================================================================
//  hedge.hlsl - clipped hedges and shrubs, made of leaves.
//
//  A hedge is cut into two metre lengths and a length is one instance. Two things
//  are made out of the vertex number: a dark hull, lumpy, wavy on top, thin at the
//  foot and holed here and there; and the leaves that stand out of it. Both ask
//  hedgeSkin() where the surface is, so there is nothing to keep in step. A shrub is
//  an instance too, of the same leaves on an egg (shrubSkin).
//
//  Further away a length draws fewer leaves, always the first so many of the same
//  sequence and each larger, the way grass.hlsl thins its blades. Past the last of
//  them the hull is painted the colour they had on the average.
//
//  Light is grass.hlsl's (shadeGrass): lit side, lit-through side, wax.
//  The numbers in capitals are mirrored in world/Hedge.cpp.
// =============================================================================
#include "grass.hlsl"

#define HEDGE_LEAVES 13000.0     // on two metres, at arm's length
#define HEDGE_FULL   3.2        // metres up to which all of them are drawn
#define HEDGE_FALL   1.22       // and thin out as (full / d) ^ this
#define HEDGE_REACH  78.0       // where the last are gone

struct HedgeIn
{
    float4 at   : TEXCOORD0;    // x, z of the near end, unit direction along
    float4 size : TEXCOORD1;    // length, half width, height, metres from the hedge's beginning
    float4 ends : TEXCOORD2;    // 1 where this end is the hedge's own, ground height, a seed
    float4 own  : TEXCOORD3;    // the colour of its leaves, a multiplier; how wild it grows
    // A shrub says 2 for the first end. at: its middle and the way of its length; size: half its
    // length, breadth and height, its share of the leaves; ends.y: the middle over the ground.
};

struct Skin
{
    float3 p, n;
    float  hole;                // 1 in the middle of a gap
    float  up;                  // metres over the ground
    float3 noise;
};

// Along `u` metres, across by `s` 0..1: up one side, over the top, down the other.
Skin hedgeSkin(HedgeIn h, float u, float s)
{
    const float2 dir = h.at.zw;
    const float3 T = float3(dir.x, 0, dir.y), R = float3(dir.y, 0, -dir.x);
    const float seed = h.ends.w;
    const float along = h.size.w + u;

    // The shears drew a line; two summers have been at it since.
    float slow = gTerNoise.SampleLevel(gTerWrap, float2(along * 0.055, seed), 0).r - 0.5;
    float wave = gTerNoise.SampleLevel(gTerWrap, float2(along * 0.21, seed + 0.31), 0).g - 0.5;
    float high = h.size.z + slow * 0.26 + wave * 0.12;
    float wide = h.size.y + (gTerNoise.SampleLevel(gTerWrap, float2(along * 0.06, seed + 0.6), 0).b - 0.5) * 0.12;

    // Its own ends are round.
    float e = min(h.ends.x > 0.5 ? u : 9.0, h.ends.y > 0.5 ? h.size.x - u : 9.0);
    float x = saturate(1.0 - e / 0.34);
    float k = sqrt(saturate(1.0 - x * x));
    wide *= k; high *= lerp(0.72, 1.0, k);

    float r = min(0.17, wide * 0.8 + 1e-3);
    float a = high - r, b = 2.0 * (wide - r), c = 1.5707963 * r;
    float d = s * (2.0 * a + 2.0 * c + b);
    float2 q, n;
    if (d < a)                  { q = float2(-wide, d); n = float2(-1, 0); }
    else if (d < a + c)         { float t = (d - a) / r; n = float2(-cos(t), sin(t)); q = float2(r - wide, a) + n * r; }
    else if (d < a + c + b)     { q = float2(r - wide + (d - a - c), high); n = float2(0, 1); }
    else if (d < a + 2.0 * c + b) { float t = (d - a - c - b) / r; n = float2(sin(t), cos(t)); q = float2(wide - r, a) + n * r; }
    else                        { q = float2(wide, 2.0 * a + 2.0 * c + b - d); n = float2(1, 0); }

    const float2 at = float2(along, d * 1.07 + seed * 7.0);
    float3 lump = gTerNoise.SampleLevel(gTerWrap, at * 0.36, 0).rgb;
    float3 fine = gTerNoise.SampleLevel(gTerWrap, at * 1.10, 0).rgb;
    float gap = gTerNoise.SampleLevel(gTerWrap, at * float2(0.19, 0.26) + 0.43, 0).b;
    Skin o;
    o.hole = smoothstep(0.66, 0.80, gap) * k;
    float out_ = (lump.r - 0.5) * 0.24 + (lump.g - 0.5) * 0.13 + (fine.r - 0.5) * 0.08 - o.hole * 0.17;
    out_ -= 0.12 * (1.0 - smoothstep(0.0, 0.36, q.y));              // little grows where no light comes
    out_ *= lerp(0.3, 1.0, k);
    // Bare legs under it: the green begins a hand above the soil.
    float foot = 0.05 + 0.13 * lump.b;
    q.y = foot + q.y * (high - foot) / max(high, 0.01);
    n = normalize(n + float2(0, 0.10));
    float3 N3 = R * n.x + float3(0, n.y, 0);
    o.up = q.y;
    o.p = float3(h.at.x, h.ends.z, h.at.y) + T * u + R * q.x + float3(0, q.y, 0) + N3 * out_;
    o.n = normalize(N3 + T * ((lump.b - 0.5) * 0.9 + (e < 0.34 ? (h.ends.x > 0.5 && u < 0.34 ? -x : x) * 1.6 : 0.0)) + float3(0, (fine.g - 0.5) * 0.7, 0));
    o.noise = fine;
    return o;
}

bool isShrub(HedgeIn h) { return h.ends.x > 1.5; }

// Round it by `u` 0..1, from the crown down to the ground by `s` 0..1; even in both.
Skin shrubSkin(HedgeIn h, float u, float s)
{
    const float3 T = float3(h.at.z, 0, h.at.w), R = float3(-h.at.w, 0, h.at.z), E = h.size.xzy;      // along, up, across
    const float2 o = h.ends.w * float2(17.3, 9.1);
    const float deep = saturate(h.ends.y / E.y);                  // how much of the lower half there is
    const float loose = h.own.w, high = h.ends.y + E.y;
    float c = 1.0 - s * (1.0 + deep), r = sqrt(saturate(1.0 - c * c));
    float a = u * 6.2831853;
    float3 d = float3(r * cos(a), c, r * sin(a));
    float3 q = d * E, w = d * d;
    // It has no corner where a pattern could be turned over, so it is looked at from three sides.
    float3 lump = gTerNoise.SampleLevel(gTerWrap, q.xz * 0.55 + o, 0).rgb * w.y + gTerNoise.SampleLevel(gTerWrap, q.zy * 0.55 + o.yx, 0).rgb * w.x + gTerNoise.SampleLevel(gTerWrap, q.xy * 0.55 + o + 0.37, 0).rgb * w.z;
    float3 fine = gTerNoise.SampleLevel(gTerWrap, q.xz * 1.60 + o, 0).rgb * w.y + gTerNoise.SampleLevel(gTerWrap, q.zy * 1.60 + o.yx, 0).rgb * w.x + gTerNoise.SampleLevel(gTerWrap, q.xy * 1.60 + o + 0.61, 0).rgb * w.z;
    const float small = min(E.x, min(E.y, E.z));
    Skin k;
    k.hole = smoothstep(0.62, 0.78, lump.b) * lerp(0.35, 1.0, loose);
    float out_ = ((lump.r - 0.5) * lerp(0.42, 1.25, loose) + (lump.g - 0.5) * lerp(0.25, 0.70, loose) + (fine.r - 0.5) * 0.24 - k.hole * 0.20) * small;
    // Drawn in at the foot: it stands on stems.
    float up = max(h.ends.y + q.y, 0.0);
    float tuck = 1.0 - 0.26 * (1.0 - smoothstep(0.0, 0.30, up / max(high, 0.01)));
    float3 n = normalize(d / E);
    q = q * float3(tuck, 1.0, tuck) + n * out_;
    q.y = max(q.y, 0.03 * high - h.ends.y);
    n = normalize(n + float3(lump.g - 0.5, (fine.g - 0.5) * 0.8, lump.r - 0.5) * lerp(0.7, 1.5, loose));
    k.p = float3(h.at.x, h.ends.z + h.ends.y, h.at.y) + T * q.x + float3(0, q.y, 0) + R * q.z;
    k.n = T * n.x + float3(0, n.y, 0) + R * n.z;
    k.up = (h.ends.y + q.y) * max(1.0, 0.85 / max(high, 0.05));    // the shade under a low one is lower
    k.noise = fine;
    return k;
}

// Along and round either of them, 0..1.
Skin greenSkin(HedgeIn h, float u, float s)
{
    [branch] if (isShrub(h)) return shrubSkin(h, u, s);
    return hedgeSkin(h, u * h.size.x, s);
}

float hedgeKeep(float dist) { return saturate(pow(HEDGE_FULL / max(dist, HEDGE_FULL), HEDGE_FALL)); }

// The mean of what the leaves wear, for the hull once they are gone.
float3 hedgeTone(float2 p, float seed)
{
    float3 a = gTerNoise.SampleLevel(gTerWrap, p * 0.047 + seed, 0).rgb;
    return lerp(float3(0.034, 0.070, 0.017), float3(0.062, 0.096, 0.022), saturate(a.r * 1.6 - 0.3));
}

// ================================== leaves ===================================
struct LeafOut
{
    float4 clip  : SV_POSITION;
    float3 wpos  : TEXCOORD0;
    float3 nrm   : TEXCOORD1;
    float4 col   : TEXCOORD2;    // rgb albedo, a occlusion
    float2 light : TEXCOORD3;    // sun, how far across the leaf
    float3 lamps : TEXCOORD4;
};

LeafOut noLeaf()
{
    LeafOut o;
    o.clip = float4(0, 0, -2, 1); o.wpos = 0; o.nrm = float3(0, 1, 0); o.col = 0; o.light = 0; o.lamps = 0;
    return o;
}

LeafOut makeLeaf(uint vid, HedgeIn h, uniform bool full)
{
    const uint leaf = vid >> 2, corner = vid & 3;
    float2 th = terHash2(h.at.xy * 0.173 + h.ends.w);
    float2 uv = frac(float2(0.7548776662, 0.5698402910) * (float)(leaf + 1) + th);
    float3 rnd = frac(sin(float3(dot(uv, float2(127.1, 311.7)), dot(uv, float2(269.5, 183.3)), dot(uv, float2(419.2, 371.9))) + th.xyx * 31.0) * 43758.5453);
    float3 rn2 = frac(rnd.yzx * 57.31 + rnd * 13.7);

    Skin k = greenSkin(h, uv.x, uv.y);
    if (rnd.z < k.hole * 0.75 + (1.0 - smoothstep(0.08, 0.34, k.up)) * 0.55) return noLeaf();

    float dist = distance(gCamPos.xyz, k.p) * gGrB.w;
    float keep = hedgeKeep(dist);
    float rank = ((float)leaf + 0.5) / (HEDGE_LEAVES * (isShrub(h) ? h.size.w : 1.0));
    float stay = saturate((keep - rank) / max(keep * 0.22, 1e-4)) * saturate((HEDGE_REACH - dist) / (HEDGE_REACH * 0.3));
    if (stay <= 0.02) return noLeaf();

    // Some stand proud in sprigs: this year's shoots, most of them on top.
    float sprig = smoothstep(0.60, 0.78, k.noise.b);
    float shoot = sprig * rn2.x * (0.055 + 0.075 * saturate(k.n.y));
    float off = lerp(-0.045, 0.026, rnd.x) + shoot;
    float a = rnd.y * 6.2831853;
    float3 B = normalize(cross(k.n, abs(k.n.y) > 0.9 ? float3(1, 0, 0) : float3(0, 1, 0)));
    float3 C = cross(k.n, B);
    float3 axis = normalize(k.n * (0.45 + 0.8 * shoot * 8.0) + (B * cos(a) + C * sin(a)) * 0.95 + float3(0, 0.30, 0));
    float3 face = normalize(k.n + (B * (rn2.y - 0.5) + C * (rn2.z - 0.5)) * 1.7 + float3(0, 0.25, 0));
    float3 side = normalize(cross(face, axis));
    face = cross(axis, side);
    if (dot(face, k.n) < 0.0) face = -face;

    float grown = min(1.0 / sqrt(max(keep, 0.02)), 5.5);
    float len = lerp(0.019, 0.036, rn2.z) * stay * grown;
    len = max(len, dist * gGrA.w * 1.3);
    float wide = len * lerp(0.24, 0.34, rn2.x);
    // Wind: the skin of a hedge shivers, the hedge does not bend.
    float2 w = windAt(k.p.xz);
    float sp = length(w);
    float3 root = k.p + k.n * (off * lerp(1.0, 0.6, saturate(dist / 40.0)));
    root.xz += w * (0.0011 * sin(gGrA.x * (6.0 + 4.0 * rnd.x) + rnd.y * 40.0 + dot(k.p.xz, w) * 0.5) * (0.4 + 14.0 * shoot));

    float3 wp = root;
    if (corner == 1)      wp += axis * (len * 0.45) + side * wide + face * (len * 0.12);
    else if (corner == 2) wp += axis * len - face * (len * 0.10);
    else if (corner == 3) wp += axis * (len * 0.45) - side * wide + face * (len * 0.12);

    LeafOut o;
    o.wpos = wp;
    o.clip = mul(float4(wp, 1.0), gViewProj);
    float bent = corner == 1 ? 0.35 : corner == 3 ? -0.35 : 0.0;
    o.nrm = normalize(lerp(face + side * bent, k.n, lerp(0.30, 0.70, saturate(dist / 30.0))));
    o.col = float4(0, 0, 0, 1); o.light = float2(0, corner == 1 ? 1.0 : corner == 3 ? -1.0 : 0.0); o.lamps = 0;
    if (full)
    {
        float3 tone = hedgeTone(k.p.xz, h.ends.w);
        float3 col = tone * lerp(0.62, 1.55, rnd.y * rnd.y) * lerp(float3(1.12, 1.0, 0.8), float3(0.9, 1.0, 1.1), rn2.y);
        col = lerp(col, float3(0.110, 0.150, 0.034), saturate(shoot * 11.0) * 0.75);        // young leaf
        if (rn2.x > 0.985) col = float3(0.120, 0.062, 0.026);                               // and a dead one
        col *= h.own.rgb * (corner == 0 ? 0.72 : 1.0);
        float snow = terSnow(k.p.xz) * saturate(k.n.y * 1.6 - 0.2);
        col = lerp(col, float3(0.70, 0.74, 0.80), saturate(snow * 1.25 - rnd.z * 0.4));
        col *= lerp(1.0, 0.72, saturate(gWet.x));

        float deep = smoothstep(-0.05, 0.020, off);
        float ao = lerp(0.42, 1.0, deep) * lerp(0.42, 1.0, smoothstep(0.02, 0.50, k.up)) * lerp(1.0, 0.55, k.hole);
        o.col = float4(col, ao);
        float sun = terCheapShadow(k.p + k.n * 0.10 + float3(0, 0.02, 0));
        o.light.x = sun * lerp(0.22, 1.0, deep) * lerp(1.0, 0.45, k.hole);
        o.lamps = gLightCount.x > 0.5 ? grassLamps(wp, o.nrm) : 0.0;
    }
    return o;
}

LeafOut VSHedgeLeaf(uint vid : SV_VertexID, HedgeIn h)    { return makeLeaf(vid, h, true); }
LeafOut VSHedgeLeafPre(uint vid : SV_VertexID, HedgeIn h) { return makeLeaf(vid, h, false); }

float4 PSHedgeLeaf(LeafOut i) : SV_Target
{
    float3 V = normalize(gCamPos.xyz - i.wpos);
    float3 albedo = i.col.rgb * (1.0 + 0.30 * exp(-i.light.y * i.light.y * 60.0));       // the rib
    float3 c = shadeGrass(normalize(i.nrm), V, albedo, i.col.a, i.light.x, 0.85, i.lamps, 0.34, i.clip.xy);
    return float4(applyFog(c, i.wpos), 1.0);
}

float4 PSHedgeLeafPre(LeafOut i) : SV_Target
{
    float3 N = normalize(i.nrm);
    if (dot(N, gCamPos.xyz - i.wpos) < 0.0) N = -N;
    return float4(terOct(N), packRoughMetal(0.7, 0.0), dot(i.wpos - gCamPos.xyz, gCamFwd.xyz));
}

// =================================== hull ====================================
struct HullOut
{
    float4 clip : SV_POSITION;
    float3 wpos : TEXCOORD0;
    float3 nrm  : TEXCOORD1;
    float4 ex   : TEXCOORD2;     // metres along, metres up, hole, seed
    float3 lamps: TEXCOORD3;
    nointerpolation float3 tint : TEXCOORD4;
};

// The grid is (gridU + 1) x (gridS + 1); base vertex numbers say which of the two.
#define HULL_U0 28
#define HULL_S0 26
#define HULL_U1 7
#define HULL_S1 10
#define HULL_V0 ((HULL_U0 + 1) * (HULL_S0 + 1))

HullOut makeHull(uint vid, HedgeIn h, uniform bool full, uniform bool shadow)
{
    const bool near = vid < HULL_V0;
    const uint nu = near ? HULL_U0 : HULL_U1, ns = near ? HULL_S0 : HULL_S1;
    const uint v = near ? vid : vid - HULL_V0;
    float u = (float)(v % (nu + 1)) / (float)nu, s = (float)(v / (nu + 1)) / (float)ns;
    if (isShrub(h)) s = 0.5 - 0.5 * cos(s * 3.1415926);              // rows as close at the crown as at the girth
    Skin k = greenSkin(h, u, s);
    HullOut o;
    // Inside the leaves while there are any, out to where they were when not.
    float far = saturate((distance(gCamPos.xyz, k.p) * gGrB.w - HEDGE_REACH * 0.35) / (HEDGE_REACH * 0.5));
    float sink = isShrub(h) ? min(0.035, 0.09 * min(h.size.x, h.size.y)) : 0.035;
    o.wpos = k.p + k.n * (shadow ? 0.0 : lerp(-sink, 0.005, far));
    o.clip = mul(float4(o.wpos, 1.0), shadow ? gShadowViewProj : gViewProj);
    o.nrm = k.n;
    o.ex = float4(isShrub(h) ? dot(o.wpos.xz, float2(0.8, 0.6)) : h.size.w + u * h.size.x, k.up, k.hole, h.ends.w);
    o.tint = h.own.rgb;
    o.lamps = full && gLightCount.x > 0.5 ? grassLamps(o.wpos, k.n) : 0.0;
    return o;
}

HullOut VSHedgeHull(uint vid : SV_VertexID, HedgeIn h)       { return makeHull(vid, h, true, false); }
HullOut VSHedgeHullPre(uint vid : SV_VertexID, HedgeIn h)    { return makeHull(vid, h, false, false); }
HullOut VSHedgeHullShadow(uint vid : SV_VertexID, HedgeIn h) { return makeHull(vid, h, false, true); }

float4 PSHedgeHull(HullOut i) : SV_Target
{
    float3 V = normalize(gCamPos.xyz - i.wpos);
    float dist = distance(gCamPos.xyz, i.wpos) * gGrB.w;
    float far = saturate((dist - HEDGE_REACH * 0.35) / (HEDGE_REACH * 0.5));
    // Leaf after leaf behind the front ones, and further in nothing but shade.
    float2 at = float2(i.ex.x, i.ex.y + dot(i.wpos.xz, float2(0.61, 0.37))) + i.ex.w;
    float3 a = gTerNoise.Sample(gTerWrap, at * 2.3).rgb, b = gTerNoise.Sample(gTerWrap, at * 7.1).rgb;
    float leafy = saturate((a.g - 0.5) * 1.8 + (b.r - 0.5) * 2.2 + 0.5);
    float3 col = hedgeTone(i.wpos.xz, i.ex.w) * i.tint * lerp(lerp(0.32, 1.10, leafy), 0.95 + 0.35 * (a.r - 0.5), far);
    float snow = terSnow(i.wpos.xz) * saturate(i.nrm.y * 1.6 - 0.2);
    col = lerp(col, float3(0.70, 0.74, 0.80), snow * far);
    col *= lerp(1.0, 0.72, saturate(gWet.x));
    float ao = lerp(0.30 + 0.25 * leafy, 0.80, far) * lerp(0.30, 1.0, smoothstep(0.0, 0.55, i.ex.y)) * lerp(1.0, 0.45, i.ex.z);
    float3 N = normalize(i.nrm + float3(a.r - 0.5, b.g - 0.5, a.b - 0.5) * lerp(1.1, 0.7, far));
    float sun = terCheapShadow(i.wpos + i.nrm * 0.12) * lerp(0.30 + 0.35 * leafy, 0.85, far) * lerp(1.0, 0.4, i.ex.z);
    float3 c = shadeGrass(N, V, col, ao, sun, 0.5, i.lamps, 0.25, i.clip.xy);
    return float4(applyFog(c, i.wpos), 1.0);
}

float4 PSHedgeHullPre(HullOut i) : SV_Target
{
    float3 N = normalize(i.nrm);
    if (dot(N, gCamPos.xyz - i.wpos) < 0.0) N = -N;
    return float4(terOct(N), packRoughMetal(0.85, 0.0), dot(i.wpos - gCamPos.xyz, gCamFwd.xyz));
}
