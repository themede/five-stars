// =============================================================================
//  grass.hlsl - blades made from nothing but their number, and scatter meshes.
//
//  A blade is a bent ribbon: a quadratic curve from the root, leaned by the tuft
//  it belongs to, then by the wind, then by whatever is standing in it. Everything
//  about it is decided from a hash of the tile and the blade and from the masks the
//  ground is painted with, so the ground's colour and the blade's are one function
//  (turfTint) and a blade is never over paving.
//
//  Light is done the way a field needs it rather than the way a wall does: the sun's
//  shadow once per vertex, a lit and a lit-through side, a waxy glint along the
//  blade, and occlusion that deepens to the root. Pixels are cheap because there are
//  a great many of them.
// =============================================================================
#define PM_TERRAIN_SHARED
#include "terrain.hlsl"

cbuffer CBGrass : register(b9)
{
    float4 gGrA;       // x time, y blades per tile, z draw distance, w size of a pixel at one metre
    float4 gGrB;       // x full distance, y falloff, z tile size, w zoom (1 at 60 degrees)
    float4 gGrC;       // x 1/wind span, y 1/trample span, zw trample centre
    float4 gGrD;       // x pusher count, y trample half span, z species draw distance, w species kind
    float4 gPush[16];  // xyz, radius
};

Texture2D gWindMap    : register(t15);    // rg velocity near the ground
Texture2D gTrampleMap : register(t16);    // r trodden 0..1

float3 grassAmbient(float3 N) { return gIrradiance.SampleLevel(gIblSamp, N, 0).rgb * gIblParams.y; }

// ------------------------------------------------------------------- lamps ---
// Night: per vertex, one comparison per shadowed spot. A lamp on a lawn is a pool
// of light with soft edges and has no detail a blade could miss.
float3 grassLamps(float3 wpos, float3 N)
{
    float3 sum = 0.0;
    int n = min((int)gLightCount.x, PM_MAX_LIGHTS);
    for (int i = 0; i < n; ++i)
    {
        float3 toL = gLights[i].posRange.xyz - wpos;
        float d2 = dot(toL, toL), range = gLights[i].posRange.w;
        if (d2 >= range * range) continue;
        float d = sqrt(max(d2, 1e-6));
        float3 L = toL / d;
        float att = distanceAttenuation(d2, range, 0.05);
        if (gLights[i].cone.y > 0.5)
        {
            float t = saturate((dot(-L, gLights[i].dirInner.xyz) - gLights[i].cone.x) / max(gLights[i].dirInner.w - gLights[i].cone.x, 1e-4));
            att *= t * t;
        }
        if (att < 1e-5) continue;
        float sh = 1.0;
        int slot = (int)gLights[i].cone.z;
        if (slot >= 0)
        {
            float4 lp = mul(float4(wpos + float3(0, 0.05, 0), 1.0), gSpotViewProj[slot]);
            if (lp.w > 0.0)
            {
                float3 sp = lp.xyz / lp.w;
                float2 uv = float2(sp.x * 0.5 + 0.5, -sp.y * 0.5 + 0.5);
                if (sp.z > 0.0 && sp.z < 1.0 && all(uv > 0.0) && all(uv < 1.0))
                    sh = gSpotShadow.SampleCmpLevelZero(gShadowSamp, gSpotAtlas[slot].xy + uv * gSpotAtlas[slot].zw, sp.z - 0.0015);
            }
        }
        sum += gLights[i].color.rgb * (gLights[i].color.w * att * sh * (0.35 + 0.65 * saturate(dot(N, L))) * (1.0 / PM_PI));
    }
    return sum;
}

// --------------------------------------------------------------- what bends ---
float2 windAt(float2 p) { return gWindMap.SampleLevel(gTerWrap, p * gGrC.x, 0).rg; }

float trampleAt(float2 p)
{
    float2 d = abs(p - gGrC.zw);
    float inside = saturate((gGrD.y - max(d.x, d.y)) * 0.8);
    return inside <= 0.0 ? 0.0 : gTrampleMap.SampleLevel(gTerWrap, p * gGrC.y, 0).r * inside;
}

// Displacement of a tip `h` metres up at a place: where the wind carries it and what
// stands in it. Horizontal in xz, how far it is pressed down in y (0..1).
float3 bendAt(float3 root, float h, float stiff, float rnd)
{
    float2 p = root.xz;
    float2 w = windAt(p);
    float sp = length(w);
    float2 wd = sp > 0.01 ? w / sp : float2(1, 0);
    // Steady lean, then the wave that travels down the wind, then the blade's own
    // flutter. All of them go with the speed actually blowing here.
    float lean = 1.0 - exp(-sp * sp * 0.012);
    float ph = dot(p, wd);
    float wave = sin(ph * 1.9 - gGrA.x * (2.2 + sp * 0.55) + rnd * 1.3);
    float wave2 = sin(ph * 5.3 + dot(p, float2(-wd.y, wd.x)) * 2.1 - gGrA.x * (4.6 + sp * 0.7) + rnd * 6.0);
    float flut = sin(gGrA.x * (9.0 + 5.0 * rnd) + rnd * 40.0);
    float amp = saturate(sp * 0.075);
    float2 d = wd * (lean * 0.85 + amp * (0.34 * wave + 0.16 * wave2) + amp * 0.07 * flut);
    d += float2(-wd.y, wd.x) * (amp * (0.13 * wave2 + 0.07 * flut));
    d *= h * stiff;

    float press = 0.0;
    int n = (int)gGrD.x;
    for (int i = 0; i < n; ++i)
    {
        float2 q = p - gPush[i].xz;
        float r = gPush[i].w;
        float dist = length(q);
        float k = saturate(1.0 - dist / (r * 1.9));
        if (k <= 0.0 || abs(root.y - gPush[i].y) > 0.6) continue;
        k = k * k * (3.0 - 2.0 * k);
        d += (dist > 1e-3 ? q / dist : float2(1, 0)) * (k * h * 0.95);
        press = max(press, k);
    }
    float tr = trampleAt(p);
    if (tr > 0.01)
    {
        float a = (gTerNoise.SampleLevel(gTerWrap, p * 0.9, 0).g + rnd * 0.22) * 14.0;
        d += float2(cos(a), sin(a)) * (tr * h * 0.8);
        press = max(press, tr * 0.85);
    }
    return float3(d.x, press, d.y);
}

// ================================ the blades =================================
struct BladeOut
{
    float4 clip  : SV_POSITION;
    float3 wpos  : TEXCOORD0;
    float3 nrm   : TEXCOORD1;
    float4 col   : TEXCOORD2;    // rgb albedo, a occlusion
    float4 light : TEXCOORD3;    // x sun visibility, y sheen, zw spare
    float3 lamps : TEXCOORD4;
    float3 side  : TEXCOORD5;    // across the blade, signed
    float2 across: TEXCOORD6;    // -1..1 across it, a random of its own
};

float densityAt(float dist)
{
    return saturate(pow(gGrB.x / max(dist, gGrB.x), gGrB.y));
}

BladeOut deadBlade()
{
    BladeOut o;
    o.clip = float4(0, 0, -2, 1);
    o.wpos = 0; o.nrm = float3(0, 1, 0); o.col = 0; o.light = 0; o.lamps = 0; o.side = 0; o.across = 0;
    return o;
}

// `full` is off in the prepass, which only wants to know where the blade is.
BladeOut makeBlade(uint vid, float4 tile, uniform bool full)
{
    const uint segs = (uint)tile.z;
    const uint vpb = 2 * (segs + 1);
    const uint blade = vid / vpb;
    const uint v = vid - blade * vpb;
    const float t = (float)(v >> 1) / (float)segs;
    const float sideSign = (v & 1) ? 1.0 : -1.0;

    // Where: a low discrepancy sequence, so that the first so many of them are as
    // evenly spread as all of them, loosened by a little noise.
    float2 th = terHash2(tile.xy * 0.173);
    float2 uv = frac(float2(0.7548776662, 0.5698402910) * (float)(blade + 1) + th);
    float3 rnd = frac(sin(float3(dot(uv, float2(127.1, 311.7)), dot(uv, float2(269.5, 183.3)), dot(uv, float2(419.2, 371.9))) + th.xyx * 31.0) * 43758.5453);
    // Loosened by half of what lies between them when the thinning has got this far,
    // or a lawn seen from above shows the lattice.
    float2 p = tile.xy + uv * gGrB.z + (rnd.xy - 0.5) * (0.05 + 0.9 * gGrB.z / sqrt((float)(blade + 1)));

    float4 cov = terCover(p);
    float4 fld = terFields(p);
    // Ragged where it meets a walk; a few blades lean out over the edge.
    float edge = smoothstep(-0.14, 0.04, fld.x + (rnd.z - 0.5) * 0.10) * smoothstep(0.0, 0.10, fld.y + (rnd.y - 0.5) * 0.06);
    float grow = saturate(cov.r * 1.15) * edge;
    if (rnd.z * 0.98 + 0.02 > grow) return deadBlade();

    float3 root = float3(p.x, terLaid() ? terLand(fld) : waterExists() ? waterBed(p) : 0.0, p.y);
    float dist = distance(gCamPos.xyz, root) * gGrB.w;

    float rank = ((float)blade + 0.5) / gGrA.y;
    float keep = densityAt(dist);
    float stay = saturate((keep - rank) / max(keep * 0.22, 1e-4));
    float far = saturate((dist - gGrA.z * 0.70) / (gGrA.z * 0.30));
    float size = stay * (1.0 - far * far);
    if (size <= 0.02) return deadBlade();

    // ---- what it is --------------------------------------------------------
    float3 n1 = gTerNoise.SampleLevel(gTerWrap, p * 0.83, 0).rgb;       // tufts, ~30 cm
    float3 n2 = gTerNoise.SampleLevel(gTerWrap, p * 0.21, 1).rgb;       // ~1 m
    float wild = saturate(cov.a * 1.25 - 0.18 + (n2.g - 0.5) * 0.5);
    float mown = lerp(0.044, 0.080, n1.r) * lerp(0.80, 1.20, n2.r);
    float tall = lerp(0.075, 0.24, n1.g * n1.g * 1.6) * lerp(0.75, 1.15, rnd.x);
    float h = lerp(mown, tall, wild * wild) * lerp(0.62, 1.12, rnd.y);
    h *= lerp(0.55, 1.0, saturate(grow * 1.3));                          // sparse grass is short grass
    bool straw = rnd.x > 0.95 - 0.18 * saturate(n2.b * 2.0 - 1.0) - 0.25 * cov.g;

    float snow = terSnow(p);
    float3 bend = bendAt(root, h, lerp(0.40, 1.0, saturate(h * 6.0)), rnd.x);
    h *= size * (1.0 - 0.62 * bend.y) * (1.0 - 0.45 * snow);

    float w = lerp(0.00105, 0.00185, rnd.z) * lerp(1.0, 1.45, saturate(h * 5.0 - 0.2));
    w *= lerp(1.0, 1.0 / sqrt(max(keep, 0.02)), 0.92);
    w = max(w, dist * gGrA.w * 0.42);                                    // never thinner than the raster can hold

    float ang = n1.b * 9.0 + (rnd.x - 0.5) * 4.2 + n2.g * 5.0;
    float2 dir = float2(cos(ang), sin(ang));
    float lean = lerp(0.10, 0.62, rnd.y) + 0.25 * wild * rnd.z;
    float2 tip = dir * (h * lean) + bend.xz * size;
    float over = length(tip);
    float lim = h * 0.96;
    if (over > lim) { tip *= lim / over; over = lim; }
    float rise = sqrt(max(h * h - over * over * 0.82, h * h * 0.06));

    // ---- the curve ---------------------------------------------------------
    float3 P1 = float3(tip.x * 0.22, rise * 0.66, tip.y * 0.22);
    float3 P2 = float3(tip.x, rise, tip.y);
    float it = 1.0 - t;
    float3 c = P1 * (2.0 * it * t) + P2 * (t * t);
    float3 tan = normalize(P1 * (2.0 * (it - t)) + P2 * (2.0 * t) + float3(0, 1e-4, 0));
    float3 sd = normalize(float3(-dir.y, 0.0, dir.x) + float3(0, 0, 1e-4));

    // Seen edge on a blade is nothing at all, so it is eased round to face the eye.
    float3 toEye = normalize(gCamPos.xyz - root);
    float3 facing = normalize(cross(tan, toEye));
    float edgeOn = 1.0 - abs(dot(sd, facing));
    facing *= dot(facing, sd) < 0.0 ? -1.0 : 1.0;
    sd = normalize(lerp(sd, facing, saturate(edgeOn * 0.75)));

    float taper = t < 0.5 ? lerp(0.78, 1.0, t * 2.0) : lerp(1.0, lerp(0.55, 0.04, saturate(wild * 2.0 + step(0.45, rnd.z))), (t - 0.5) * 2.0);
    float3 wp = root + c + sd * (sideSign * w * taper);
    wp.y -= 0.004;

    BladeOut o;
    o.wpos = wp;
    o.clip = mul(float4(wp, 1.0), gViewProj);
    float3 N = normalize(cross(sd, tan));
    if (N.y < 0.0) N = -N;
    o.nrm = N;
    o.col = float4(0, 0, 0, 1);
    o.light = 0; o.lamps = 0; o.side = sd * sideSign; o.across = float2(sideSign, rnd.y);

    if (full)
    {
        float soft = lerp(0.30, 0.72, saturate(dist / 26.0));
        o.nrm = normalize(lerp(N, float3(0, 1, 0), soft));
        o.side = sd * (sideSign * 0.75 * (1.0 - saturate(dist / 14.0)));

        float3 tint = turfTint(p, 0.0, cov.g, cov.a);
        tint *= lerp(0.72, 1.30, rnd.z) * lerp(float3(1.10, 1.0, 0.85), float3(0.92, 1.02, 1.05), rnd.x);
        if (straw) tint = lerp(float3(0.205, 0.165, 0.072), float3(0.30, 0.245, 0.12), rnd.y);
        float3 rootCol = tint * float3(0.50, 0.46, 0.50) + float3(0.006, 0.004, 0.002);
        float3 tipCol  = tint * float3(1.22, 1.16, 1.0) + (rnd.y > 0.80 ? float3(0.030, 0.018, 0.004) : float3(0, 0, 0));
        float3 col = lerp(rootCol, tipCol, smoothstep(0.0, 0.85, t));
        col = lerp(col, float3(0.68, 0.72, 0.78), saturate(snow * 1.3 - 0.15) * smoothstep(0.45, 1.0, t) * step(0.35, rnd.z));
        col *= lerp(1.0, 0.70, saturate(gWet.x));

        // As deep as the neighbours are tall: a lone blade is not in a well.
        float deep = saturate(grow * 1.2);
        float ao = lerp(lerp(1.0, 0.42, deep), 1.0, smoothstep(0.0, 0.70, t));
        ao = lerp(ao, 0.62 + 0.38 * t, saturate(dist / 30.0) * 0.85);
        ao *= lerp(1.0, 0.72, bend.y);
        o.col = float4(col, ao);

        // The sun reaches a blade through its neighbours; lower down, less of it.
        float sun = terCheapShadow(root + float3(0, h * 0.5, 0));
        sun *= lerp(lerp(1.0, 0.30, deep), 1.0, smoothstep(0.05, 0.75, t + (rnd.x - 0.5) * 0.25));
        o.light.x = sun;
        o.light.y = t;
        o.light.z = straw ? 0.35 : 1.0;
        o.light.w = saturate(dist / 40.0);
        o.lamps = gLightCount.x > 0.5 ? grassLamps(wp, o.nrm) : 0.0;
    }
    return o;
}

BladeOut VSBlade(uint vid : SV_VertexID, float4 tile : TEXCOORD0)    { return makeBlade(vid, tile, true); }
BladeOut VSBladePre(uint vid : SV_VertexID, float4 tile : TEXCOORD0) { return makeBlade(vid, tile, false); }

// The field's own lighting, shared by blades and by plants.
float3 shadeGrass(float3 N, float3 V, float3 albedo, float ao, float sun, float thin, float3 lamps, float gloss, float2 pixel)
{
    float2 screen = gScreenAO.Load(int3((int2)pixel, 0)).rg;
    ao *= lerp(1.0, screen.r, 0.75);
    sun *= lerp(1.0, screen.g, 0.8);
    if (rtOn(RT_SUN)) sun *= lerp(1.0, gScreenAO.Load(int3((int2)pixel, 0)).b, gLightColor.w);

    const float3 L = gLightDir.xyz;
    if (dot(N, V) < 0.0) N = normalize(N - V * (dot(N, V) * 1.4));
    float ndl = dot(N, L);
    float3 trans = albedo * float3(1.45, 1.30, 0.55);

    // Lit side, lit-through side, and the bright rim of looking into the sun.
    float lit  = saturate(ndl * 0.92 + 0.08);
    float thru = saturate(-ndl * 0.75 + 0.25) * 0.55;
    float into = pow(saturate(dot(-V, L)), 5.0);
    float3 direct = albedo * lit + trans * thin * (thru * (0.35 + 0.65 * saturate(dot(-V, L))) + into * 1.15);
    float3 c = direct * gLightColor.rgb * (sun * (1.0 / PM_PI));

    // Wax. A blade is glossy along its length, and the field shows it at a low sun.
    float3 H = normalize(L + V);
    float r = lerp(0.42, 0.20, saturate(gWet.x));
    float a = r * r;
    float spec = D_GGX(saturate(dot(N, H)), a) * 0.25 * F_Schlick1(saturate(dot(L, H)), 0.04, 1.0);
    c += gLightColor.rgb * (min(spec, 2.2) * saturate(ndl + 0.1) * sun * gloss);

    float3 amb = grassAmbient(N);
    float3 ambBack = grassAmbient(float3(-N.x, abs(N.y), -N.z));
    c += (albedo * amb + trans * ambBack * (0.22 * thin)) * ao;
    float fres = pow(1.0 - saturate(dot(N, V)), 5.0);
    c += gSpecular.SampleLevel(gIblSamp, reflect(-V, N), 4.0).rgb * ((0.03 + 0.10 * fres) * ao * gloss * gIblParams.y * saturate(N.y));

    c += albedo * lamps * lerp(0.6, 1.0, ao);
    c += albedo * gWet.z * float3(0.55, 0.60, 0.75) * ao;        // lightning
    return c;
}

float4 PSBlade(BladeOut i) : SV_Target
{
    float3 V = normalize(gCamPos.xyz - i.wpos);
    float3 N = normalize(i.nrm + i.side);
    // Up close a blade is folded along a pale rib and ribbed all the way across.
    float3 albedo = i.col.rgb;
    float fine = saturate(1.0 - distance(gCamPos.xyz, i.wpos) * 0.55);
    if (fine > 0.0)
    {
        float q = i.across.x;
        float rib = exp(-q * q * 90.0);
        float lines = sin(q * 24.0 + i.across.y * 6.0);
        albedo *= 1.0 + fine * (0.34 * rib + 0.11 * lines - 0.10 * abs(q));
    }
    float3 c = shadeGrass(N, V, albedo, i.col.a, i.light.x, i.light.z, i.lamps, smoothstep(0.1, 0.8, i.light.y) * 0.75 * (1.0 - 0.6 * i.light.w), i.clip.xy);
    c = applyFog(c, i.wpos);
    return float4(c, 1.0);
}

float4 PSBladePre(BladeOut i) : SV_Target
{
    float3 N = normalize(lerp(normalize(i.nrm), float3(0, 1, 0), 0.6));
    return float4(terOct(N), packRoughMetal(0.8, 0.0), dot(i.wpos - gCamPos.xyz, gCamFwd.xyz));
}

// ================================ the scatter =================================
// kinds (gGrD.w): 0 plant, 1 leaf, 2 stone, 3 wood, 4 litter that people drop
struct ScatterIn
{
    float3 pos   : POSITION;
    float3 nrm   : NORMAL;
    float4 col   : COLOR;        // sRGB, a = how much of the bend it takes
    float4 misc  : TEXCOORD0;    // xy leaf coordinates, z roughness, w occlusion
    float4 iPos  : TEXCOORD1;    // xyz, yaw
    float4 iShape: TEXCOORD2;    // scale, -, tilt x, tilt z
    float4 iTint : TEXCOORD3;    // sRGB tint, a seed
};
struct ScatterOut
{
    float4 clip : SV_POSITION;
    float3 wpos : TEXCOORD0;
    float3 nrm  : TEXCOORD1;
    float3 col  : TEXCOORD2;
    float4 misc : TEXCOORD3;
    float4 ex   : TEXCOORD4;     // x sun, y seed, z wetness of it, w height
    float3 lamps: TEXCOORD5;
};

float3 scatterPlace(ScatterIn i, out float3 nrm, out float press)
{
    float s = i.iShape.x;
    float d = distance(gCamPos.xyz, i.iPos.xyz) * gGrB.w / max(gGrD.z, 1.0);
    s *= 1.0 - smoothstep(0.80, 1.0, d + (i.iTint.a - 0.5) * 0.12);
    float ca = cos(i.iPos.w), sa = sin(i.iPos.w);
    float3 p = float3(i.pos.x * ca + i.pos.z * sa, i.pos.y, -i.pos.x * sa + i.pos.z * ca) * s;
    float3 n = float3(i.nrm.x * ca + i.nrm.z * sa, i.nrm.y, -i.nrm.x * sa + i.nrm.z * ca);
    // lie on a slope, or lie crooked
    p.y += p.x * i.iShape.z + p.z * i.iShape.w;
    n = normalize(n - float3(i.iShape.z, 0, i.iShape.w) * n.y);
    float3 root = i.iPos.xyz;
    press = 0.0;
    if (i.col.a > 0.002)
    {
        float h = max(p.y, 0.0);
        float3 b = bendAt(root, h, 1.0, i.iTint.a);
        float k = i.col.a;
        p.xz += b.xz * k;
        p.y = max(p.y - length(b.xz) * k * 0.38, 0.0) * (1.0 - 0.70 * b.y * k);
        press = b.y;
        n = normalize(n + float3(b.x, 0, b.z) * (0.6 * k / max(h, 0.05)));
    }
    nrm = n;
    return root + p;
}

ScatterOut makeScatter(ScatterIn i, uniform bool full, uniform bool shadow)
{
    ScatterOut o;
    float press;
    float3 n;
    o.wpos = scatterPlace(i, n, press);
    o.nrm = n;
    o.clip = shadow ? mul(float4(o.wpos, 1.0), gShadowViewProj) : mul(float4(o.wpos, 1.0), gViewProj);
    o.col = pow(i.col.rgb, 2.2) * pow(i.iTint.rgb, 2.2);
    o.misc = i.misc;
    o.ex = float4(1, i.iTint.a, 0, i.pos.y);
    o.lamps = 0;
    if (full)
    {
        o.col *= lerp(1.0, 0.66, saturate(gWet.x));
        float snow = terSnow(i.iPos.xz);
        o.col = lerp(o.col, float3(0.80, 0.84, 0.90), saturate(snow * 1.3 - 0.2) * saturate(n.y * 1.5 + 0.2));
        if (gGrD.w < 1.5)
        {
            o.ex.x = terCheapShadow(i.iPos.xyz + float3(0, 0.04, 0));
            o.lamps = gLightCount.x > 0.5 ? grassLamps(o.wpos, n) : 0.0;
        }
    }
    return o;
}

ScatterOut VSScatter(ScatterIn i)       { return makeScatter(i, true, false); }
ScatterOut VSScatterPre(ScatterIn i)    { return makeScatter(i, false, false); }
ScatterOut VSScatterShadow(ScatterIn i) { return makeScatter(i, false, true); }

float4 PSScatter(ScatterOut i, bool front : SV_IsFrontFace) : SV_Target
{
    float3 V = normalize(gCamPos.xyz - i.wpos);
    float3 N = normalize(i.nrm);
    float3 base = i.col;
    float rough = i.misc.z;
    float ao = i.misc.w;
    float dist = distance(gCamPos.xyz, i.wpos);

    if (gGrD.w > 0.5 && gGrD.w < 1.5)
    {
        // Veins and blotches of a dead leaf, worked out where they can be seen.
        float2 q = float2(i.misc.x, i.misc.y * 2.0 - 1.0);
        float fine = saturate(1.0 - dist / 9.0);
        float mid = exp(-q.y * q.y * 900.0);
        float s = frac(q.x * 7.0 - abs(q.y) * 4.5 + i.ex.y);
        float vein = max(mid, 0.6 * exp(-(s - 0.5) * (s - 0.5) * 170.0)) * fine;
        float blot = gTerNoise.Sample(gTerWrap, q * 0.35 + i.ex.y * 3.7).g;
        float grain = gTerNoise.Sample(gTerWrap, q * 1.9 + i.ex.y * 1.3).b;
        base = lerp(dot(base, float3(0.35, 0.5, 0.15)).xxx, base, 0.80);
        base *= lerp(0.66, 1.12, blot) * (1.0 + (grain - 0.5) * 0.45 * fine);
        base = lerp(base, base * float3(0.45, 0.38, 0.34), smoothstep(0.55, 0.72, blot + (i.ex.y - 0.5) * 0.3) * 0.7);
        base = lerp(base, base * 1.30 + 0.010, vein * 0.55);
        N = normalize(N + float3(ddx(vein), 0, ddy(vein)) * 0.0);
        float3 c = shadeGrass(dot(N, V) < 0.0 ? -N : N, V, base, ao, i.ex.x, 0.55, i.lamps, 0.30, i.clip.xy);
        return float4(applyFog(c, i.wpos), 1.0);
    }
    if (gGrD.w < 0.5)
    {
        float3 c = shadeGrass(N, V, base, ao, i.ex.x * lerp(0.55, 1.0, ao), 0.9, i.lamps, 0.35, i.clip.xy);
        return float4(applyFog(c, i.wpos), 1.0);
    }
    if (dot(N, V) < -0.1) N = -N;
    float metal = gGrD.w > 4.5 ? 1.0 : 0.0;
    if (gGrD.w < 3.5)
    {
        float g = gTerNoise.Sample(gTerWrap, i.wpos.xz * 9.0 + i.ex.y).b;
        base *= lerp(0.75, 1.25, g);
    }
    rough = lerp(rough, 0.25, saturate(gWet.x) * 0.8);
    float3 c = shadeSurface(N, i.wpos, base, rough, metal, ao, i.clip.xy, 0.0);
    return float4(applyFog(c, i.wpos), 1.0);
}

float4 PSScatterPre(ScatterOut i) : SV_Target
{
    float3 N = normalize(i.nrm);
    if (dot(N, gCamPos.xyz - i.wpos) < 0.0) N = -N;
    return float4(terOct(N), packRoughMetal(i.misc.z, 0.0), dot(i.wpos - gCamPos.xyz, gCamFwd.xyz));
}
