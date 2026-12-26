// =============================================================================
//  common.hlsli - shared constant buffers, lighting, shadows, fog.
//  Matrices are row-major and used with row-vector math: mul(float4(p,1), M).
// =============================================================================
#ifndef PM_COMMON_HLSLI
#define PM_COMMON_HLSLI

#define MAX_BONES 112
#define SHADOW_SIZE 2048.0
#define SHADOW_CASCADES 4

cbuffer CBFrame : register(b0)
{
    row_major float4x4 gViewProj;
    row_major float4x4 gLightViewProj[SHADOW_CASCADES];
    float4 gCamPos;        // xyz = camera position, w = time
    float4 gLightDir;      // xyz = direction TO the light, w = ambient intensity
    float4 gLightColor;    // rgb = sun colour,           w = shadow strength
    float4 gFog;           // x = fog start, y = fog end (what the CPU culls and
                           // fits shadows by), z = haze per metre at street
                           // level, w = night 0..1
    float4 gSky;           // rgb = horizon colour,       w = cloud cover 0..1
    float4 gCamRight;      // xyz = camera right, w = tan(fov/2) * aspect
    float4 gCamUp;         // xyz = camera up,    w = tan(fov/2)
    float4 gCamFwd;        // xyz = camera forward, w = how built up the district is
    float4 gCascadeSplits; // far distance of each cascade, along camera forward
    float4 gShadowTexel;   // world size of one shadow texel, per cascade
    float4 gRt;            // x which effects are ray traced (RT_*), 0 = none; zw the TAA nudge, in NDC
};

// Where a point of the world is on the screen. Counted from the eye: two kilometres from the
// middle of the map the whole matrix at once is out by a fifth of a millimetre in w, which is a
// centimetre of depth at ten metres, and two sheets that lie closer than that fight. Every shader
// that meets another at an equal depth goes through here.
float4 toClip(float3 p)
{
    precise float3 d = p - gCamPos.xyz;
    precise float4 eye = mul(float4(gCamPos.xyz, 1.0), gViewProj);
    precise float4 c = mul(float4(d, 0.0), gViewProj) + eye;
    return c;
}

// Changes between shadow passes, so it is not part of the frame constants. It
// carries the matrix itself, which is why one depth-only shader can serve both
// the sun's cascades and every spot light.
cbuffer CBShadowPass : register(b7)
{
    row_major float4x4 gShadowViewProj;
};

#define PM_DETAIL_SLICES 7

cbuffer CBObject : register(b1)
{
    row_major float4x4 gWorld;
    float4 gTint;
    float4 gMaterial;   // x roughness, y metallic, z ao, w reflectance, + 2 under a clear coat
    float4 gDetailParams; // x slice, y tiles per metre, z strength, w emissive
    // x tiles per metre (negative = the mesh has its own 0..1 unwrap and the
    // set is painted for it, see applyUniqueSurface), y normal strength,
    // z 0 = off, 1 = replace colour, 2+mean = modulate by colour/mean,
    // w which of its maps exist as a bit field (1 colour, 2 normal,
    // 256 relief: normal.a is a height and gDetailParams.xyz are the units
    // across, the rows and the depth in metres, see tiles::Tile;
    // 4 material), 8 fit a panel onto a unit box, 16 world weathering.
    float4 gSurface;
    // One per material slice, for the scans the character wears:
    // x tiles per metre, y normal strength, z which maps exist as a
    // bit field (8 keeps skin tint), w linear mean. Zero in z means this slice has no scan and
    // falls back to the procedural detail map.
    float4 gSlice[PM_DETAIL_SLICES];
};

cbuffer CBBones : register(b2)
{
    row_major float4x4 gBones[MAX_BONES];
    float4 gHairOffset;  // xyz head-local tip travel, w flutter energy
    float4 gHairTurn;    // xyz head-local angular lag, w wind exposure
    // FacePose, src/anim/FaceMotion.h
    float4 gFaceEyes;    // x lids of the eye at +x, y at -x (1 shut), z gaze yaw, w pitch
    float4 gFaceMouth;   // x jaw, y lips round, z smile, w lips off the teeth
    float4 gFaceBrow;    // x inner raise, y outer raise, z frown, w squint
    float4 gFaceMore;    // x pupil, y sneer, z convergence
    uint4  gFlesh[3];    // FleshPose, src/anim/SoftFlesh.h
    uint4  gSkinLook;    // SkinLook, src/game/SkinState.h
    uint4  gMuscle[2];      // MusclePose, src/anim/MuscleWork.h
    // One person's own wetness, src/game/WetBody.h
    float4 gBodyWet;     // x hair, y shoulders, z trunk, w thighs
    float4 gBodyWetLow;  // x shins, y shoes, z water running over them, w 1 = use it, 0 = as wet as the street
};
#include "living.hlsli"

// Weather. All zero = fair weather, so every shader behaves exactly as it did
// before the weather system existed.
cbuffer CBWeather : register(b3)
{
    float4 gWet;     // x = wetness, y = snow cover, z = lightning flash, w = precipitation
    float4 gWind;    // xyz = wind velocity (m/s), w = gust 0..1
    float4 gAtmos;   // x = fog density, y = temperature C, z = rain, w = snow
    float4 gPuddle;  // x = 1 / window size, y = half window (0 = no field), zw = its middle
    float4 gLand[2]; // metres at the crossings of Third Avenue, z = 320 + 80 i. All zero = a flat city
};

// How high the street is here. Mirrors NyRelief::street (docs/city/RELIEF.md): one hill on
// one avenue. Whoever wants the height over the street subtracts this from the world y.
float landEase(float t)
{
    const float s = 0.18, g = 1.0 / (1.0 - s);
    t = saturate(t);
    float e = min(t, 1.0 - t);
    float r = e < s ? 0.5 * g * e * e / s : g * (e - 0.5 * s);
    return t < 0.5 ? r : 1.0 - r;
}
float landHeight(float2 p)
{
    float h = 0.0;
    [branch] if (gLand[0].y + gLand[1].x > 0.0 && p.x > 212.0 && p.x < 618.0 && p.y > 320.0 && p.y < 880.0)
    {
        // Half the width of the streets from 24th on, building line to centre.
        static const float across[8] = { 11.0, 8.5, 11.0, 8.5, 8.5, 11.0, 8.5, 20.0 };   // the last: level before the subway stairs
        float at = (p.y - 320.0) / 80.0;
        int k = clamp((int)at, 0, 6);
        float m = (at - (float)k) * 80.0;
        float v = landEase((m - across[k]) / (80.0 - across[k] - across[k + 1]));
        float u = p.x < 430.0 ? landEase((p.x - 212.0) / 206.0) : landEase((618.0 - p.x) / 176.0);
        h = lerp(gLand[k >> 2][k & 3], gLand[(k + 1) >> 2][(k + 1) & 3], v) * u;
    }
    return h;
}
// 0..1, how surely water runs off instead of standing. As in StreetWater.cpp.
float landRuns(float2 p)
{
    float r = 0.0;
    [branch] if (gLand[0].y + gLand[1].x > 0.0 && p.x > 212.0 && p.x < 618.0 && p.y > 320.0 && p.y < 880.0)
    {
        float h = landHeight(p);
        r = smoothstep(0.003, 0.03, length(float2(landHeight(p + float2(0.5, 0.0)), landHeight(p + float2(0.0, 0.5))) - h) * 2.0);
    }
    return r;
}

// The water in the street, world/StreetWater.h: the same depth the tyres and
// the shoes feel. r = sqrt(mm / 64), g = stir (1 = something just went through).
Texture2D gStreetWater : register(t20);

// Water. All zero - in particular a wave count of zero and a level far below
// anything - means "there is no sea in this world", and every shader behaves
// exactly as it did before the water engine existed.
//
// gWaveA/gWaveB are the DEEP WATER components. They are the contract with
// src/world/Water.cpp: the same set, evaluated by the same formula on both
// sides, which is what lets a swimmer float on the surface drawn here.
cbuffer CBWater : register(b6)
{
    float4 gWaterParams;   // x = still level, y = time, z = camera submersion, w = wave count
    float4 gWaterParams2;  // x = gravity, y = breaking ratio, z = swash run-up, w = rain
    float4 gWaterTint;     // rgb = colour scattered out of deep water, w = surface roughness
    float4 gWaterAbsorb;   // rgb = extinction per metre, w = foam amount
    float4 gShore;         // xy = shore normal (xz), z = distance, w = max depth
    float4 gShoreB;        // x = slope length, y = wobble amp, z = wobble length, w = bed relief
    float4 gShoreC;        // x = far bank along the normal (0 none), y = headland, z = beach slope length
    float4 gShoreBasin;    // a dock cut into the far bank: x0 z0 x1 z1
    float4 gWaveA[8];      // x dirX, y dirZ, z amplitude, w wave number
    float4 gWaveB[8];      // x omega, y phase, z steepness
};

bool waterExists() { return gWaterParams.w > 0.5; }

// Out into the water from the land on the other bank: x past its quays, y past its
// beach. Mirrors Water::farShore.
float2 waterFarShore(float2 p)
{
    float2 n = gShore.xy;
    float quay = max(gShoreC.x - dot(p, n), min(gShoreBasin.z - p.x, min(p.y - gShoreBasin.y, gShoreBasin.w - p.y)));
    return float2(quay, p.x * n.y - p.y * n.x - gShoreC.y);
}

// Signed distance out to sea from the shore line. Mirrors Water::shoreDistance.
float waterShoreDist(float2 p)
{
    float2 n = gShore.xy;
    float along = p.x * n.y - p.y * n.x;
    float wob = gShoreB.y * (sin(along / max(gShoreB.z, 1.0)) * 0.7 +
                             sin(along / max(gShoreB.z * 0.37, 1.0)) * 0.3);
    float d = dot(p, n) - gShore.z + wob;
    if (gShoreC.x > 0.0)
    {
        float2 o = waterFarShore(p);
        d = min(d, max(o.x, o.y));
    }
    return d;
}

// The sea bed, and zero on dry land - so it is also the terrain height the
// ground mesh was built with. Mirrors Water::bedHeight.
float waterBed(float2 p)
{
    float d = waterShoreDist(p);
    if (d <= 0.0) return 0.0;
    float y = -gShore.w * (1.0 - exp(-d / max(gShoreB.x, 1.0)));
    if (gShoreC.x > 0.0)
    {
        float2 o = max(waterFarShore(p), 0.0);
        y = max(y, -gShore.w * max(1.0 - exp(-o.x / max(gShoreB.x, 1.0)), 1.0 - exp(-o.y / max(gShoreC.z, 1.0))));
    }
    y += gShoreB.w * saturate(d / 6.0) * sin(p.x * 0.21 + 1.3) * sin(p.y * 0.17 - 0.7);
    return y;
}

float waterStillDepth(float2 p) { return gWaterParams.x - waterBed(p); }

// Caustics: the sun refracted through a moving surface and folded into lines on
// whatever is underneath. Not traced - three drifting sine lattices, sharpened
// by a power, which is what the real thing looks like from inside the water.
float waterCaustics(float2 p, float t)
{
    float acc = 0.0;
    [unroll] for (int i = 0; i < 3; ++i)
    {
        float s = 1.0 + (float)i * 0.63;
        float2 q = p * s + float2(t * (0.13 + (float)i * 0.05), -t * (0.11 - (float)i * 0.03));
        acc += sin(q.x * 3.1 + sin(q.y * 2.3 + t * 0.7)) *
               cos(q.y * 2.7 + cos(q.x * 1.9 - t * 0.5));
    }
    acc = saturate(acc * (1.0 / 3.0) * 0.5 + 0.5);
    return pow(acc, 3.0) * 2.6;
}

Texture2DArray gShadowMap : register(t0);         // one slice per cascade
SamplerComparisonState gShadowSamp : register(s0);
SamplerState gShadowPoint : register(s3);          // raw depth, blocker search

// ---------------------------------------------------------------- shadows ---
// Poisson disc rather than a grid: a regular kernel turns a soft edge into
// visible banding, while scattered taps turn the same error into noise the eye
// reads as grain.
static const float2 kPoisson[16] = {
    float2(-0.6136, -0.2871), float2( 0.2664, -0.3564), float2(-0.1450,  0.6317),
    float2( 0.6912,  0.2158), float2(-0.8221,  0.3316), float2( 0.0912, -0.8677),
    float2( 0.4321,  0.7745), float2(-0.3122, -0.7412), float2( 0.9143, -0.2318),
    float2(-0.2244,  0.1331), float2( 0.5412, -0.7031), float2(-0.6884, -0.6231),
    float2( 0.1122,  0.3312), float2(-0.9312, -0.0421), float2( 0.7521,  0.5834),
    float2(-0.4123,  0.9021)
};

// Eye balls are weighted to the head. A few degrees of yaw and pitch, held
// and then jumped, so the gaze is not welded to the skull while the body
// walks. Pivots match the balls in MeshBuilder. Only slices 8 and 9 move;
// the lids stay on the head.
void applyEyeGaze(inout float3 pos, inout float3 nrm, float sliceByte)
{
    int raw = (int)(sliceByte * 255.0 + 0.5);
    if (raw != 8 && raw != 9) return;

    float side = pos.x < 0.0 ? -1.0 : 1.0;
    float3 pivot = float3(side * 0.0300, 1.7005, 0.0890);
    float step = floor(gCamPos.w * 0.65);
    float n1 = frac(sin(step * 17.13) * 43758.5453);
    float n2 = frac(sin(step * 91.70 + 3.1) * 24634.6345);
    // Left eye (negative X) yaws toward the nose; both share the saccade.
    float yaw = (n1 - 0.5) * 0.16 - side * 0.04;
    float pitch = (n2 - 0.5) * 0.09;

    float3 d = pos - pivot;
    float sy = sin(yaw), cy = cos(yaw);
    d = float3(cy * d.x + sy * d.z, d.y, -sy * d.x + cy * d.z);
    nrm = float3(cy * nrm.x + sy * nrm.z, nrm.y, -sy * nrm.x + cy * nrm.z);
    float sp = sin(pitch), cp = cos(pitch);
    d = float3(d.x, cp * d.y - sp * d.z, sp * d.y + cp * d.z);
    nrm = float3(nrm.x, cp * nrm.y - sp * nrm.z, sp * nrm.y + cp * nrm.z);
    pos = pivot + d;
    nrm = normalize(nrm);
}

// Jaw hinge in the bind pose, just under the ear. There is no extra bone:
// the lower lip, lower teeth and tongue are still weighted to the head, and
// this rotation is parented to that pose so the walk is left alone.
// Slices: 13 lower teeth, 14 lower lip, 15 tongue, 21 lower gum.
void applyJaw(inout float3 pos, inout float3 nrm, float sliceByte)
{
    int raw = (int)(sliceByte * 255.0 + 0.5);
    if (raw != 13 && raw != 14 && raw != 15 && raw != 21) return;

    float t = gCamPos.w;
    float breathe = 0.035 + 0.028 * sin(t * 0.85);
    float cycle = frac(t * 0.31);
    float talk = smoothstep(0.02, 0.10, cycle) * (1.0 - smoothstep(0.42, 0.62, cycle));
    float syllable = 0.5 + 0.5 * sin(t * 7.5);
    float open = breathe + talk * syllable * 0.20;

    float3 pivot = float3(0.0, 1.688, 0.018);
    float3 d = pos - pivot;
    float s = sin(open), c = cos(open);
    d = float3(d.x, c * d.y - s * d.z, s * d.y + c * d.z);
    nrm = float3(nrm.x, c * nrm.y - s * nrm.z, s * nrm.y + c * nrm.z);
    pos = pivot + d;
    nrm = normalize(nrm);
}

// Upper lid is slice 16, lower is 17. Lashes that must travel with them are
// 18 and 19. A short close every few seconds; the eyeball gaze is separate.
void applyBlink(inout float3 pos, inout float3 nrm, float sliceByte)
{
    int raw = (int)(sliceByte * 255.0 + 0.5);
    float lid = 0.0;
    if (raw == 16 || raw == 18) lid = 1.0;
    else if (raw == 17 || raw == 19) lid = -0.45;
    else return;

    float phase = frac(gCamPos.w * 0.23);
    float blink = smoothstep(0.0, 0.02, phase) * (1.0 - smoothstep(0.11, 0.17, phase));
    // Far enough that the upper lid crosses the iris, and pushed forward so
    // it passes in front of the cornea instead of swinging behind the ball.
    float ang = lid * blink * 1.20;

    float side = pos.x < 0.0 ? -1.0 : 1.0;
    float3 pivot = float3(side * 0.0300, 1.7005, 0.0890);
    float3 d = pos - pivot;
    float s = sin(ang), c = cos(ang);
    d = float3(d.x, c * d.y - s * d.z, s * d.y + c * d.z);
    pos = pivot + d;
    if (lid > 0.0) pos.z += blink * 0.008;
    nrm = float3(nrm.x, c * nrm.y - s * nrm.z, s * nrm.y + c * nrm.z);
    nrm = normalize(nrm);
}

// ----------------------------------------------------------------- the face --
// Slices of a forge head: 104 man, 105 woman - the head as one painted surface;
// 107, 108 - the parts of it that open: lids, lashes, lips, teeth; 109, 110 the
// eyeballs. Shapes and vertex data: forge/lib/portrait/live.inl. Weights:
// src/anim/FaceMotion.h. Distances are millimetres in the bind pose.
// 111, 112 heads and 113, 114 eyeballs of forge/lib/anatomy, man and woman; 115 the skin below them. Every point of
// such a head carries its own data (forge/recipes/person/anatomy_skin.cpp, motionOf), nothing is painted on.
bool faceIsAnat(int tag)  { return tag >= 111 && tag <= 114; }
bool faceIsWoman(int tag) { return tag == 105 || tag == 108 || tag == 110 || tag == 112 || tag == 114; }
bool faceIsLive(int tag)  { return tag == 107 || tag == 108 || tag == 111 || tag == 112; }
bool faceIsBall(int tag)  { return tag == 109 || tag == 110 || tag == 113 || tag == 114; }
bool faceIsHead(int tag)  { return tag == 104 || tag == 105 || faceIsLive(tag); }

float3 portraitLocal(float3 p, int tag) {
    // the marks of the anatomical head laid on those of the portraits: eyes, lips
    if (faceIsAnat(tag)) return faceIsWoman(tag) ? (p*1000.0 - float3(0,1690,82.1))*float3(.970,.942,.94) + float3(0,1,70.2) : (p*1000.0 - float3(0,1690,83.1))*float3(.952,.899,.92) + float3(0,.6,72.6);
    // forge/lib/portrait/head.h stretch(): the proportions of the two portraits
    return (p - float3(0,1.678,0)) * 1000.0 / (faceIsWoman(tag) ? float3(.900,1.030,1.030) : float3(.950,1.085,1.085));
}
// Pores of the face, for the lens that comes close: small pits scattered in
// head millimetres. Returns the slope in head space, w the depth (0..1).
float4 portraitPores(float3 p, float cell) {
    float3 g = p/cell - .5, b = floor(g); float4 r = 0;
    for (int k = 0; k < 8; ++k) {
        float3 c = b + float3(k&1,(k>>1)&1,k>>2);
        float3 h = frac(sin(float3(dot(c,float3(127.1,311.7,74.7)),dot(c,float3(269.5,183.3,246.1)),dot(c,float3(113.5,271.9,124.6))))*43758.5453);
        float3 d = p/cell - (c + .22 + .56*h); float w = lerp(7.0,15.0,h.x), e = exp(-w*dot(d,d))*lerp(.35,1.0,h.y);
        r += float4(2.0*w*d*e,e);
    }
    return r;
}
// live.inl ballAt() and cornea()
float3 faceBall(int tag, float side) { return faceIsWoman(tag) ? float3(29.0*side,1.0,70.2) : float3(30.0*side,.6,72.6); }
// the same in the bind pose, metres
float3 faceBallAt(int tag, float side) {
    if (faceIsAnat(tag)) return faceIsWoman(tag) ? float3(.0303*side,1.690,.0821) : float3(.0315*side,1.690,.0831);
    return float3(0,1.678,0) + faceBall(tag,side)*.001;
}
float corneaRise(float3 n, float3 gaze) { return 1.04*saturate(1.0 - 2.0*(1.0 - dot(n,gaze))/.24); }

// The eye's own frame to the head's: pitch, then yaw. Column vectors.
float3 gazeTurn(float3 v, float side) {
    float yaw = gFaceEyes.z - side*gFaceMore.z, s, c;
    sincos(gFaceEyes.w, s, c); v = float3(v.x, c*v.y + s*v.z, c*v.z - s*v.y);
    sincos(yaw, s, c);         return float3(c*v.x + s*v.z, v.y, c*v.z - s*v.x);
}
float3 gazeUnturn(float3 v, float side) {
    float yaw = gFaceEyes.z - side*gFaceMore.z, s, c;
    sincos(yaw, s, c);         v = float3(c*v.x - s*v.z, v.y, c*v.z + s*v.x);
    sincos(gFaceEyes.w, s, c); return float3(v.x, c*v.y - s*v.z, c*v.z + s*v.y);
}
// How far the upper and the lower lid have come together, 1 = they touch. The
// upper one rides on the gaze: it goes down with it and lifts a little with it.
// `tag`: the lids of the anatomical heads are built wide open; at rest they hang a little lower.
float2 lidClosure(float side, int tag) {
    float shut = saturate(side > 0 ? gFaceEyes.x : gFaceEyes.y), narrow = gFaceBrow.w;
    float up = clamp(-1.45*gFaceEyes.w, -.22, .72) + .26*max(narrow,0) + .24*min(narrow,0);
    float lo = 1.1*gFaceEyes.w + 2.1*max(narrow,0) + .9*min(narrow,0);
    if (faceIsAnat(tag)) up = max(up, -.22) + (faceIsWoman(tag) ? .15 : .11);
    return lerp(float2(up, clamp(lo,-1.2,2.4)), 1.0, shut);
}
// live.inl jawShare()
float jawShare(float2 p) {
    float b = 4.0 + .95*max(0.0, abs(p.x)-26.0);
    return smoothstep(-b, b, -62.0-p.y);
}
float faceBell(float2 d) { return exp(-dot(d,d)); }

void moveFace(inout float3 pos, inout float3 nrm, int tag, float3 data) {
    float3 p = portraitLocal(pos,tag);
    float side = p.x < 0 ? -1.0 : 1.0;
    if (faceIsBall(tag)) {
        float3 ball = faceBallAt(tag,side);
        pos = ball + gazeTurn(pos-ball,side);
        nrm = gazeTurn(nrm,side);
        return;
    }
    if (p.y > 62 || p.y < -140 || p.z < 0) return;
    bool live = faceIsLive(tag), woman = faceIsWoman(tag);
    bool lids = live && p.y > -25;
    float x = abs(p.x), front = smoothstep(8,50,p.z);
    float held = 0;                              // what sits on the eyeball does not follow the brow or the cheek
    if (lids) {
        float2 shut = lidClosure(side, tag);
        float far = length(data), t = data.y < 0 ? shut.x : shut.y;
        held = saturate(far*.5 - .3);
        if (far > .001) {
            // Over the ball, not through it: directions and distances are mixed apart.
            float3 ball = faceBallAt(tag,side), a = (pos-ball)*1000.0, b = a + data;
            float3 dir = normalize(lerp(normalize(a),normalize(b),t));
            float3 gaze = gazeTurn(float3(0,0,1),side);
            float away = lerp(length(a),length(b),t) + saturate(far*.6)*(corneaRise(dir,gaze) - corneaRise(dir,float3(0,0,1)));
            pos = ball + dir*away*.001;
            nrm = normalize(lerp(nrm, dir, saturate(t*1.4)*saturate(far*.35-.25)));
        }
    }

    // The jaw turns about a line through both ears. What the lower lip and the
    // teeth take of it is on the vertex; the rest of the face follows from where
    // it is, and the throat gives way.
    float inside = 0, lip = 0, share;
    if (live && !lids) { share = data.x; lip = data.y; inside = data.z; }
    else share = jawShare(p.xy);
    share *= lerp(smoothstep(-137,-103,p.y)*smoothstep(-8,46,p.z), 1.0, saturate(inside*1.25));
    float a = .30*gFaceMouth.x*share, sn, cs;
    sincos(a,sn,cs);
    float3 pivot = faceIsAnat(tag) ? float3(0,1.664,.008) : float3(0,1.655,.012), d = pos-pivot;
    pos = pivot + float3(d.x, d.y*cs-d.z*sn, d.y*sn+d.z*cs);
    nrm = float3(nrm.x, nrm.y*cs-nrm.z*sn, nrm.y*sn+nrm.z*cs);

    float outer = front*(1.0-smoothstep(.82,.96,inside));
    float3 move = 0;
    float my = p.y+62.0;
    float smile = gFaceMouth.z + (faceIsAnat(tag) ? .15 : 0), pucker = gFaceMouth.y, bare = gFaceMouth.w + .22*max(smile,0);
    float corner = faceBell(float2((x-27.0)/14.0, my/13.0));
    float cheek  = faceBell(float2((x-41.0)/16.0, (p.y+25.0)/16.0));
    float band   = faceBell(float2(0,my/15.0))*(1.0-smoothstep(24,50,x));
    move += corner*(smile > 0 ? float3(side*4.8,5.4,-2.8)*smile : float3(-side*2.2,4.4,0)*smile);
    move += cheek*(max(smile,0)*float3(side*.8,3.6,3.0) + max(gFaceBrow.w,0)*float3(0,1.5,.9));
    move.x += p.x*band*(.07*max(smile,0) - .30*pucker);
    move.z += band*pucker*4.6*(1.0-saturate(x*x/1100.0));
    move.y += lip*bare*(lip > 0 ? 4.0 : 3.4);
    float nose = faceBell(float2((x-15.0)/9.0, (p.y+36.0)/12.0));
    move.y += nose*gFaceMore.y*2.3;
    move.y += faceBell(float2((x-14.0)/12.0, (p.y+50.0)/8.0))*gFaceMore.y*1.6;

    // Brows: the ridge they lie on goes with them, the forehead gives way above.
    float dy = p.y - (woman || faceIsAnat(tag) ? 14.5 : 9.5), tall = dy > 0 ? dy/26.0 : dy/(woman ? 7.5 : 5.5);
    float inner = faceBell(float2((x-13.0)/13.0, tall)), tail = faceBell(float2((x-42.0)/17.0, tall));
    move.y += (inner*gFaceBrow.x*5.2 + tail*gFaceBrow.y*5.0)*(1.0-held);
    move += inner*gFaceBrow.z*float3(-side*2.6*smoothstep(0,9,x), -3.2, 1.2)*(1.0-held);
    move.y -= tail*gFaceBrow.z*1.4*(1.0-held);
    pos += move*outer*(1.0-held*.6)*.001;

    if (!live) {
        // The painted eye of the far levels still shuts by a fold of its skin.
        float blink = saturate(side > 0 ? gFaceEyes.x : gFaceEyes.y), dx = x-(woman ? 32.2 : 31.7);
        float orbit = exp(-.004*dx*dx-.009*p.y*p.y)*front*blink;
        pos.z += .00145*orbit;
        pos.y -= .0018*orbit*smoothstep(1,6,p.y);
    }
}

void applyFaceMotion(inout float3 pos, inout float3 nrm, float sliceByte, float3 data)
{
    int tag = (int)round(sliceByte*255.0);
    if (faceIsHead(tag) || faceIsBall(tag)) { moveFace(pos,nrm,tag,data); return; }
    applyEyeGaze(pos, nrm, sliceByte);
    applyJaw(pos, nrm, sliceByte);
    applyBlink(pos, nrm, sliceByte);
}

// Forge strand vertices store distance from the pinned root and length.
// All passes use this bind-space displacement before the actual head skinning.
void applyHairMotion(inout float3 pos, float sliceByte, float3 strand)
{
    if ((int)round(sliceByte*255.0) != 106 || strand.x <= 0.0) return;
    float t = saturate(strand.x);
    float len = saturate(strand.y);
    float bend = t*t*(1.5-.5*t) * len*sqrt(len);
    float3 arm = pos - float3(0,1.720,-.008);
    float3 d = gHairOffset.xyz + cross(gHairTurn.xyz, arm);

    // A ripple travels down the lock. Wind is world-space, so project it
    // through the current head axes before adding it to local motion.
    float3 air = mul((float3x3)gBones[6], gWind.xyz);
    air *= gHairTurn.w * rsqrt(25.0 + dot(air,air));
    float phase = gCamPos.w * 14.3 - 4.2*t + 29.0*pos.x + 13.0*pos.z;
    float wave = sin(phase) + .34*sin(1.71*phase + 11.0*pos.y);
    d += .0028*wave*air;
    d += .0038*gHairOffset.w*float3(sin(phase+.6), .36*wave, cos(phase));
    d *= bend;

    if (len > .55) {
        // Long locks stay outside the cheek and ear. Lift the ends a little
        // as they swing out to preserve length along the hanging arc.
        float side = pos.x < 0 ? -1.0 : 1.0;
        float cheek = lerp(.054,.080,smoothstep(1.553,1.644,pos.y));
        d.x = side*max(side*d.x, -max(0.0,abs(pos.x)-cheek));
        d.y += min(.016, dot(d.xz,d.xz)*2.85);
    } else {
        // Short wisps slide along the scalp and cannot move into it.
        float3 outward = normalize(pos - float3(0,1.702,-.012));
        d -= outward*min(0.0,dot(d,outward));
    }
    pos += d;
}

// Fingers have no joints of their own: they share the hand bone. Slices
// 40..44 are the four fingers and the thumb, 50..54 the nails on them.
// Curl is around the knuckle in the bind pose, then the hand bone carries
// it, so the nails stay on the tips. The amount follows the upper-arm
// swing the walk already writes.
// The knuckle is not stored on the vertex: the UV has to stay a surface
// coordinate so the skin photograph can tile. Scale comes from how far the
// hand sits from the midline, which tracks body height.
void applyFingerCurl(inout float3 pos, inout float3 nrm, inout float3 tan, float sliceByte)
{
    int raw = (int)(sliceByte * 255.0 + 0.5);
    int finger = -1;
    if (raw >= 40 && raw <= 44) finger = raw - 40;
    else if (raw >= 50 && raw <= 54) finger = raw - 50;
    else return;

    bool left = pos.x < 0.0;
    int arm = left ? 9 : 14;
    float3 armDir = -normalize(gBones[arm][1].xyz);
    float swing = armDir.z;
    float mag = clamp(0.06 + 0.55 * swing, 0.04, 0.70);
    if (finger == 3) mag *= 1.20;
    if (finger == 4) mag *= 0.55;
    float ang = mag * (left ? 1.0 : -1.0);

    float spreadRef = 0.0315;
    float yRef = 0.8444;
    if (finger == 1) spreadRef = 0.0105;
    else if (finger == 2) spreadRef = -0.0105;
    else if (finger == 3) spreadRef = -0.0315;
    else if (finger == 4) { spreadRef = 0.024; yRef = 0.8948; }
    float k = clamp(abs(pos.x) / 0.175, 0.55, 1.35);
    float3 pivot = float3((left ? -0.175 : 0.175) * k, yRef * k, spreadRef * k);
    if (finger == 4) pivot.x += (left ? 0.002 : -0.002) * k;
    float3 d = pos - pivot;
    float s = sin(ang), c = cos(ang);
    pos = pivot + float3(c * d.x - s * d.y, s * d.x + c * d.y, d.z);
    nrm = normalize(float3(c * nrm.x - s * nrm.y, s * nrm.x + c * nrm.y, nrm.z));
    tan = float3(c * tan.x - s * tan.y, s * tan.x + c * tan.y, tan.z);
}

// Cloth crease rings (32/33 elbows, 34/35 knees). The offset is the angle
// between the two bones that meet there, so a straight limb stays smooth
// and a bent one bunches the shell.
void applyClothBunch(inout float3 pos, inout float3 nrm, float sliceByte)
{
    int raw = (int)(sliceByte * 255.0 + 0.5);
    int upper = -1, lower = -1;
    if (raw == 32) { upper = 9;  lower = 10; }
    else if (raw == 33) { upper = 14; lower = 15; }
    else if (raw == 34) { upper = 18; lower = 19; }
    else if (raw == 35) { upper = 22; lower = 23; }
    else return;

    float3 a = normalize(gBones[upper][1].xyz);
    float3 b = normalize(gBones[lower][1].xyz);
    float bend = saturate(1.0 - dot(a, b));
    // gather points to the outside of the bend. The fold is the other way,
    // and the cloth also stands off the limb so the crease is a ridge.
    float3 gather = b - a;
    float gl = length(gather);
    if (gl > 1e-3)
        pos -= (gather / gl) * bend * 0.007;
    pos += nrm * bend * 0.014;
}

// Hair cards (slice 12). Coverage is 1 in the fibre and falls off at the
// edge; a stable UV dither keeps some of that edge so the cut is not a
// hard ribbon. The same test runs in colour, prepass and shadow.
bool hairCardClip(float2 uv, float sliceByte)
{
    int raw = (int)(sliceByte * 255.0 + 0.5);
    if (raw != 12) return false;
    float band = abs(frac(uv.x * 3.5 + sin(uv.y * 37.0) * 0.04) - 0.5);
    float cover = smoothstep(0.18, 0.05, band);
    cover *= lerp(1.0, 0.40, saturate((uv.y - 0.62) / 0.38));
    float cell = floor(uv.x * 28.0) + floor(uv.y * 18.0) * 17.0;
    float dither = frac(sin(cell * 12.9898) * 43758.5453);
    return cover < dither;
}

// Forge hair (slice 106) is made of cards. strand = (root to tip 0..1, length of
// the lock, card number + 0..0.9 across it). A card holds a dozen fibres of
// different lengths, thinner to the tip, thinned out at the card's edges. Far
// away, where a fibre is under a pixel, its cover becomes a dither, which TAA
// turns into a soft edge - the hair keeps its mass and does not sparkle.
float strandHash(float a, float b) { return frac(sin(a*12.9898 + b*78.233) * 43758.5453); }
float strandCover(float3 strand, out float id, out float fibre)
{
    const float n = 11.0;
    float card = floor(strand.z), x = saturate(frac(strand.z)/.9), t = saturate(strand.x);
    float turn = 6.2831853*strandHash(card,3.1);
    float lane = (x + .045*t*sin(5.0*t + turn) + .02*sin(13.0*t + 2.0*turn))*n;
    float cell = clamp(floor(lane),0.0,n-1.0);
    fibre = lane - cell - .5;
    id = strandHash(card,cell + 7.0);
    float edge = 1.0 - abs(2.0*(cell + .5)/n - 1.0);
    float tip = lerp(.34,1.0,id)*lerp(.72,1.0,smoothstep(0.0,.45,edge));
    float w = .56*(1.0 - pow(saturate(t/tip),3.0));
    w *= lerp(1.0,.80,strandHash(card,cell + 31.0));
    w *= smoothstep(0.0,.035,t - .075*strandHash(card,cell + 53.0));        // roots do not start on one line
    float px = max(fwidth(strand.z)/.9*n,1e-4);
    // near: the edge of one fibre; far: how much of the pixel all of them fill
    float sharp = saturate((w - abs(fibre))/max(px,.06) + .5) * saturate(w*2.4);
    return lerp(sharp, saturate(2.0*w), smoothstep(.45,1.3,px));
}
bool strandClip(float3 strand, float sliceByte, float2 pixel)
{
    if ((int)round(sliceByte*255.0) != 106) return false;
    float id, f;
    float cover = strandCover(strand,id,f);
    // The pattern moves every frame, or TAA has nothing to average and the
    // hair keeps a screen door in it.
    float noise = frac(52.9829189*frac(dot(floor(pixel),float2(.06711056,.00583715))) + .61803399*fmod(floor(gCamPos.w*60.0 + .5),64.0));
    return cover < lerp(.12,.88,noise);
}

int selectCascade(float viewZ)
{
    if (viewZ <= gCascadeSplits.x) return 0;
    if (viewZ <= gCascadeSplits.y) return 1;
    if (viewZ <= gCascadeSplits.z) return 2;
    return 3;
}

float cascadeTexel(int c)
{
    return (c == 0) ? gShadowTexel.x : (c == 1) ? gShadowTexel.y
         : (c == 2) ? gShadowTexel.z : gShadowTexel.w;
}

float cascadeSplitFar(int c)
{
    if (c <= 0) return gCascadeSplits.x;
    if (c == 1) return gCascadeSplits.y;
    if (c == 2) return gCascadeSplits.z;
    return gCascadeSplits.w;
}

// PCSS in one cascade. `valid` is false when the point is outside that map:
// a miss is not "fully lit", and blending toward it paints a bright band
// exactly on the cascade seam.
float cascadeVisibility(int c, float3 worldPos, float3 N, float ndotl, out bool valid)
{
    valid = false;
    float texel = cascadeTexel(c);

    // Normal offset instead of a big depth bias. Moving the sample point out
    // along the surface by roughly a texel removes the acne at its source -
    // the receiver no longer lands inside its own quantised depth - without
    // sliding the shadow away from the thing that casts it, which is what a
    // depth bias large enough to do the same job would do.
    float slope = saturate(1.0 - ndotl);
    float3 p = worldPos + N * texel * (1.1 + 2.6 * slope);

    float4 lp = mul(float4(p, 1.0), gLightViewProj[c]);
    float3 sp = lp.xyz / max(lp.w, 1e-5);
    float2 uv = float2(sp.x * 0.5 + 0.5, -sp.y * 0.5 + 0.5);
    if (any(uv < 0.0) || any(uv > 1.0) || sp.z > 1.0) return 1.0;

    valid = true;
    const float recv = sp.z;

    // ---- blocker search ----
    // How far in front of this point the casters are. For a directional light
    // the penumbra is simply proportional to that distance, which is why a
    // shadow is sharp where an object touches the ground and soft at the top.
    const float searchRadius = 5.0 / SHADOW_SIZE;
    float blockerSum = 0.0;
    int   blockers = 0;
    [unroll] for (int i = 0; i < 8; ++i)
    {
        float d = gShadowMap.SampleLevel(gShadowPoint,
                      float3(uv + kPoisson[i * 2] * searchRadius, (float)c), 0).r;
        if (d < recv - 0.0004) { blockerSum += d; ++blockers; }
    }
    if (blockers == 0) return 1.0;      // fully lit, and no filtering needed

    float penumbra = saturate((recv - blockerSum / (float)blockers) * 90.0);
    float radius = lerp(1.2, 8.0, penumbra) / SHADOW_SIZE;

    float s = 0.0;
    [unroll] for (int j = 0; j < 16; ++j)
        s += gShadowMap.SampleCmpLevelZero(gShadowSamp,
                 float3(uv + kPoisson[j] * radius, (float)c), recv - 0.0005);
    return s * (1.0 / 16.0);
}

// Screen space results of the depth prepass: r = ambient occlusion, g = contact
// shadow. With ray tracing on, also b = how much of the sun is seen and a = the
// view depth it was asked at. Read by pixel, never filtered.
Texture2D gScreenAO : register(t5);

// Ray traced light, by pixel. Layer 0 reflections (a = 1 + the roughness traced,
// 0 = none), 1 lamps, seen over sent, 2 light from all round, over the open sky's.
// t6 is the depth prepass in the water and the weather, which come later.
// PM_NO_RT_LIGHT leaves it out where t6 is taken: the water.
#ifdef PM_NO_RT_LIGHT
float4 rtLight(int2 px, int layer) { return layer == 0 ? 0.0 : 1.0; }
#else
Texture2DArray gRtLight : register(t6);
float4 rtLight(int2 px, int layer) { return gRtLight.Load(int4(px, layer, 0)); }
#endif
#define RT_SUN     1
#define RT_LAMPS   2
#define RT_AMBIENT 4
#define RT_MIRROR  8
bool rtOn(int effect) { return ((int)gRt.x & effect) != 0; }

// The pixel whose rays started from this very point. False for anything the
// prepass did not see: a pane of glass, a raindrop, a point stepped off its
// surface. Those keep what they had before rays.
bool rtPixelOf(float3 worldPos, out int3 px)
{
    const float4 c = mul(float4(worldPos, 1.0), gViewProj);
    float2 size; gScreenAO.GetDimensions(size.x, size.y);
    px = int3((int2)(float2(c.x / c.w * 0.5 + 0.5, 0.5 - c.y / c.w * 0.5) * size), 0);
    if (c.w <= 0.0 || any(px.xy < 0) || any(px.xy >= (int2)size)) return false;
    const float z = dot(worldPos - gCamPos.xyz, gCamFwd.xyz);
    return abs(gScreenAO.Load(px).a - z) < 0.012 + 0.012 * z;
}

float shadowFactor(float3 worldPos, float3 N, float ndotl)
{
    float viewZ = dot(worldPos - gCamPos.xyz, gCamFwd.xyz);
    [branch] if (rtOn(RT_SUN))
    {
        int3 px;
        if (rtPixelOf(worldPos, px)) return lerp(1.0, gScreenAO.Load(px).b, gLightColor.w);
    }
    if (viewZ > gCascadeSplits.w) return 1.0;

    int c = selectCascade(viewZ);
    bool valid = false;
    float s = cascadeVisibility(c, worldPos, N, ndotl, valid);
    if (!valid && c < 3)
        s = cascadeVisibility(c + 1, worldPos, N, ndotl, valid);
    if (!valid) s = 1.0;

    // The last fifth of a cascade is cross-faded into the next one. A hard
    // switch is a line of resolution change across the street.
    if (valid && c < 3)
    {
        float far = cascadeSplitFar(c);
        float near = (c == 0) ? 0.0 : cascadeSplitFar(c - 1);
        float band = max((far - near) * 0.20, 0.35);
        float u = saturate((viewZ - (far - band)) / band);
        if (u > 0.001)
        {
            bool nextOk = false;
            float s1 = cascadeVisibility(c + 1, worldPos, N, ndotl, nextOk);
            if (nextOk) s = lerp(s, s1, u);
        }
    }

    // Fade out over the last stretch of the furthest cascade, so the shadows
    // do not simply stop at a line across the ground.
    float fade = saturate((gCascadeSplits.w - viewZ) / (gCascadeSplits.w * 0.12));
    s = lerp(1.0, s, fade);

    return lerp(1.0, s, gLightColor.w);
}

// ------------------------------------------------------------------- sky ----
//
//  Three callers, one sky:
//    skyColour()   what the eye sees: air, clouds, the disc, the stars
//    skyAmbient()  what lights the scene through the environment capture. No
//                  disc in it: directLight() already is the sun, and a disc in
//                  the cube is the same sun again, this time without a shadow.
//                  That second copy is what used to wash every shadow out.
//    airLight()    what haze scatters towards the eye along a ray
//
float skyHash(float2 p)
{
    float3 q = frac(float3(p.xyx) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return frac((q.x + q.y) * q.z);
}

float skyNoise(float2 p)
{
    float2 i = floor(p), f = frac(p);
    f = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    return lerp(lerp(skyHash(i), skyHash(i + float2(1, 0)), f.x),
                lerp(skyHash(i + float2(0, 1)), skyHash(i + float2(1, 1)), f.x), f.y);
}

// The clear air on its own. Zenith and horizon are ratios of gSky, so weather
// and night take the whole dome with them.
float3 airColour(float3 d)
{
    float up = saturate(d.y);
    float cover = saturate(gSky.w);
    float3 horizon = gSky.rgb;
    // Under a closed deck there is no blue and no dark zenith: light comes out
    // of the cloud, a little stronger overhead.
    float3 zenith = horizon * lerp(float3(0.190, 0.430, 0.960), float3(1.02, 1.04, 1.08),
                                   smoothstep(0.35, 0.90, cover));
    float3 c = lerp(horizon, zenith, pow(up, 0.42));

    // Forward scattering: a broad brightening of the half of the sky the sun
    // is in, tight and warm where the air is thickest.
    float mu = dot(d, gLightDir.xyz);
    float open = 1.0 - 0.75 * cover;
    float low = exp(-up * 5.0);
    c += gLightColor.rgb * open * (0.030 * pow(saturate(mu * 0.5 + 0.5), 4.0) * (0.35 + 0.65 * low)
                                 + 0.055 * pow(saturate(mu), 18.0));

    // A low sun reaches the eye through so much air that only the red end is
    // left: a band of it along the horizon, strongest under the sun, and a
    // faint rose on the side of the sky that faces it.
    float dusk = (1.0 - smoothstep(0.05, 0.42, gLightDir.y)) * (1.0 - gFog.w) * open;
    if (dusk > 0.0)
    {
        float toward = saturate(mu * 0.5 + 0.5);
        float band = exp(-up * 4.2);
        float3 ember = float3(1.00, 0.44, 0.14) * (0.62 * pow(toward, 3.5) * band)
                     + float3(1.00, 0.62, 0.30) * (0.50 * pow(saturate(mu), 10.0))
                     + float3(0.55, 0.26, 0.30) * (0.20 * pow(1.0 - toward, 2.0) * exp(-up * 6.0));
        c = c * lerp(1.0, float3(0.80, 0.74, 0.78), dusk * band) + ember * dusk;
    }

    // The glow a city puts into its own night haze.
    c += float3(0.0200, 0.0150, 0.0125) * gFog.w * low;
    return c;
}

// Light coming up from the ground: a mid grey street under this sun and sky.
float3 groundColour()
{
    float open = 1.0 - 0.8 * saturate(gSky.w);
    return 0.21 * (gLightColor.rgb * (saturate(gLightDir.y) * 0.318 * open) + gSky.rgb * 0.62);
}

// Fair weather cumulus thickening into a deck, on one plane overhead. rgb is
// what the cloud sends to the eye, a is how much of the sky it hides.
float4 cloudLayer(float3 d, int octaves)
{
    float cover = saturate(gSky.w);
    if (d.y < 0.015) return 0.0;
    // The plane is bent down towards the horizon, or the far clouds collapse
    // into lines there.
    float2 p = d.xz / (d.y + 0.10) * 0.95 + gCamPos.w * 0.0022 * float2(1.0, 0.45);
    float2 toSun = gLightDir.xz / (abs(gLightDir.y) + 0.25) * 0.11;

    float2 warp = float2(skyNoise(p * 0.7 + 7.1), skyNoise(p * 0.7 + 31.7)) - 0.5;
    float n = 0.0, s = 0.0, amp = 0.5, norm = 0.0;
    float2 q = p + warp * 0.55;
    [loop] for (int k = 0; k < octaves; ++k)
    {
        n += amp * skyNoise(q);
        s += amp * skyNoise(q + toSun);
        norm += amp;
        amp *= 0.52;
        q = q * 2.07 + float2(13.7, 5.3);
    }
    n /= norm; s /= norm;

    float edge = lerp(0.640, 0.12, pow(cover, 0.75));
    float dens = saturate((n - edge) * lerp(5.5, 2.6, cover));
    float a = dens * dens * (3.0 - 2.0 * dens);
    // Thickness towards the sun: the side that faces it is bright, the side
    // with more cloud in the way is grey.
    float thick = saturate((s - edge) * 3.4);
    float lit = exp(-thick * 1.9) * lerp(1.0, 0.35, cover);

    float mu = saturate(dot(d, gLightDir.xyz));
    float silver = pow(mu, 9.0) * (1.0 - a) * 0.9;
    float3 c = gLightColor.rgb * (0.235 * lit + silver * 0.22)
             + gSky.rgb * lerp(0.62, 0.86, cover) * lerp(1.0, 0.72, thick);
    c += float3(0.0100, 0.0082, 0.0078) * gFog.w;         // lit from below by the city

    a *= smoothstep(0.015, 0.16, d.y) * lerp(0.94, 1.0, cover);
    return float4(c, a);
}

float3 starField(float3 d)
{
    if (d.y < 0.03) return 0.0;
    float2 p = d.xz / (1.0 + d.y) * 150.0;
    float2 cell = floor(p);
    float h = skyHash(cell);
    if (h < 0.955) return 0.0;
    float2 at = float2(skyHash(cell + 11.3), skyHash(cell + 47.9)) * 0.7 + 0.15;
    float2 o = frac(p) - at;
    float mag = pow((h - 0.955) / 0.045, 5.0) * 0.9 + 0.10;
    float glow = exp(-dot(o, o) * 260.0);
    float3 tint = lerp(float3(1.0, 0.82, 0.62), float3(0.70, 0.82, 1.0), skyHash(cell + 5.1));
    float twinkle = 0.8 + 0.2 * sin(gCamPos.w * 3.0 + h * 900.0);
    return tint * (glow * mag * twinkle * 0.50 * smoothstep(0.03, 0.35, d.y));
}

float3 skyColour(float3 d)
{
    float3 c = airColour(d);

    float mu = dot(d, gLightDir.xyz);
    // Half a degree across, drawn a little larger: at a game's field of view
    // the true size is six pixels.
    float ang = acos(clamp(mu, -1.0, 1.0));
    float veil = 1.0 - saturate(gAtmos.x * 1.4);
    if (gFog.w > 0.5)
    {
        c += starField(d) * saturate(gFog.w * 2.0 - 1.0);
        float disc = 1.0 - smoothstep(0.0105, 0.0118, ang);
        float2 m = (d.xz - gLightDir.xz) * 170.0;
        float maria = 0.72 + 0.28 * skyNoise(m + 3.7);
        c = lerp(c, float3(0.92, 0.90, 0.82) * maria, disc * veil);
        c += gLightColor.rgb * 0.30 * exp(-ang * 26.0) * veil;
    }
    else
    {
        // Far above white: the tone curve and the bloom need to be told how
        // much brighter than paper a sun is.
        float disc = 1.0 - smoothstep(0.0075, 0.0095, ang);
        c += gLightColor.rgb * (disc * 38.0 + 0.55 * exp(-ang * 30.0)) * veil;
    }

    float4 cl = cloudLayer(d, 6);
    c = lerp(c, cl.rgb, cl.a);

    // Sky all the way down to the horizon; what is under it is only seen where
    // the world ends, and over the sea nothing is.
    if (!waterExists()) c = lerp(groundColour(), c, saturate(d.y * 26.0 + 1.0));
    c += float3(0.60, 0.65, 0.80) * gWet.z;          // lightning lights the whole dome
    return c;
}

// The skyline as the environment sees it. A street is lit by the sky between
// the buildings and by the buildings: leaving them out is why shade used to be
// as blue as the open sky, and why a car door mirrored nothing.
float3 skyAmbient(float3 d)
{
    float3 c = airColour(d);
    // An eye standing in shade adapts to it and a camera's white balance does
    // too, part of the way. Without this every shadow is dyed blue.
    c = lerp(dot(c, float3(0.2126, 0.7152, 0.0722)).xxx, c, 0.45);
    float4 cl = cloudLayer(d, 4);
    c = lerp(c, cl.rgb, cl.a);

    if (!waterExists())
    {
        float az = atan2(d.x, d.z) * 5.0929582;               // 32 blocks round
        float block = floor(az);
        float h = 0.10 + 0.42 * skyHash(float2(block, 3.0));
        float reach2 = max(length(d.xz), 1e-4);
        float rise = d.y / reach2;
        float wall = 1.0 - smoothstep(h - 0.02, h + 0.02, rise);
        float2 facing = -d.xz / reach2;
        float face = saturate(dot(facing, gLightDir.xz)) * (1.0 - 0.8 * saturate(gSky.w));
        float tone = 0.20 + 0.16 * skyHash(float2(block, 9.0));
        float3 brick = tone * lerp(float3(1.10, 0.96, 0.84), float3(0.90, 0.98, 1.06),
                                   skyHash(float2(block, 17.0)));
        float3 w = brick * (gSky.rgb * 0.55 + gLightColor.rgb * face * 0.318);
        w += float3(0.030, 0.022, 0.013) * gFog.w;            // windows, by night
        c = lerp(c, w, wall * 0.85);
    }

    c = lerp(groundColour(), c, saturate(d.y * 14.0 + 0.5));
    c += float3(0.60, 0.65, 0.80) * gWet.z;
    return c;
}

float3 airLight(float3 ray)
{
    float3 d = normalize(float3(ray.x, max(ray.y, 0.0) * 0.5 + 0.02, ray.z));
    float mu = saturate(dot(ray, gLightDir.xyz));
    float open = 1.0 - 0.8 * saturate(gSky.w);
    return airColour(d) * lerp(0.86, 1.0, saturate(gSky.w))
         + gLightColor.rgb * (0.050 * pow(mu, 6.0) * open);
}

// -------------------------------------------------------------- weather -----
float weatherHash(float2 p)
{
    return frac(sin(dot(p, float2(12.9898, 78.233))) * 43758.5453);
}

// Standing water in the hollows. Dry ground never lights up; a soaked street
// floods the flats and leaves the crowns of the cobbles dry. Walls shed it.
// How far the field may be trusted here: 1 near the camera and at street level,
// 0 past its edge and on anything raised above the street.
float streetWaterWeight(float3 p)
{
    if (gPuddle.y <= 0.0) return 0.0;
    float2 d = abs(p.xz - gPuddle.zw);
    float within = saturate((gPuddle.y - max(d.x, d.y)) / 6.0);
    if (within <= 0.0) return 0.0;
    return within * saturate((0.45 - abs(p.y - landHeight(p.xz))) / 0.10);
}

// x = millimetres of standing water, y = stir. Bilinear by hand: the window is
// a torus and not every pass has a wrapping sampler.
float2 streetWater(float2 p)
{
    uint n, h;
    gStreetWater.GetDimensions(n, h);
    float2 t = p * gPuddle.x * (float)n - 0.5;
    float2 f = frac(t);
    int2 c = (int2)floor(t);
    int m = max((int)n, 1);
    // Unsigned: Vulkan leaves the remainder of a negative number undefined, and the
    // card moved every puddle west or south of the origin 32 m from where it is felt.
    int2 a = (int2)((uint2)(c + m * 65536) % (uint)m), b = (a + 1) % m;
    float2 s = lerp(lerp(gStreetWater.Load(int3(a, 0)).rg, gStreetWater.Load(int3(b.x, a.y, 0)).rg, f.x),
                    lerp(gStreetWater.Load(int3(a.x, b.y, 0)).rg, gStreetWater.Load(int3(b, 0)).rg, f.x), f.y);
    return float2(s.x * s.x * 64.0, s.y);
}

// The slope of standing water: a ring for every drop that has just landed, and
// the chop behind a wheel or a foot. `foot` is the pixel's size in metres.
float2 streetRipples(float2 p, float rain, float stir, float foot)
{
    float2 g = 0.0;
    float t = gCamPos.w;
    float fine = saturate(1.6 - foot * 90.0);
    [branch] if (rain > 0.002 && fine > 0.0)
    {
        [unroll] for (int k = 0; k < 4; ++k)
        {
            // Four sheets of cells turned against each other. A cell holds one
            // drop at a time, somewhere else in it each time round.
            float size = 0.21 + 0.083 * (float)k, a = 0.7 + 1.9 * (float)k;
            float2 q = float2(p.x * cos(a) - p.y * sin(a), p.x * sin(a) + p.y * cos(a)) / size;
            float2 c = floor(q);
            float h = frac(sin(dot(c, float2(12.9898, 78.233)) + (float)k * 3.7) * 43758.5453);
            float beat = t * (1.25 + 0.5 * h) + h * 17.0;
            float2 r = frac(sin(float2(dot(c, float2(127.1, 311.7)), dot(c, float2(269.5, 183.3))) + floor(beat) * 1.37) * 43758.5453);
            if (frac(r.x * 7.13 + r.y * 3.71) > saturate(rain * 1.6)) continue;      // no drop this time
            float2 d = frac(q) - (0.36 + 0.28 * r);
            float l = length(d) + 1e-4, ph = frac(beat);
            float x = (l - ph * 0.34) * 15.0;                                       // rings run outwards
            float wave = x * exp(-x * x) * 2.3 * (1.0 - ph) * (1.0 - ph) * saturate((0.36 - l) * 12.0);
            float2 s = d / l * wave;
            g += float2(s.x * cos(a) + s.y * sin(a), -s.x * sin(a) + s.y * cos(a));
        }
        g *= 0.42 * fine;
    }
    if (stir > 0.004)
    {
        float2 w = float2(sin(p.x * 23.0 + p.y * 9.0 + t * 9.0) + 0.6 * sin(p.x * 41.0 - p.y * 31.0 - t * 14.0),
                          sin(p.y * 25.0 - p.x * 7.0 - t * 10.0) + 0.6 * sin(p.y * 43.0 + p.x * 29.0 + t * 13.0));
        g += w * 0.11 * stir * saturate(1.3 - foot * 30.0);
    }
    return g;
}

// What is left of the ground's colour under this much street water: it is not
// clean, a centimetre already takes the lighter stones down.
float3 underStreetWater(float3 c, float mm, float water)
{
    float3 through = c * 0.62 * exp(-mm * float3(0.050, 0.055, 0.064));
    return lerp(c, through + float3(0.012, 0.011, 0.009) * (1.0 - exp(-mm * 0.055)), water);
}

// Water that a wheel or a foot has just been through is full of air: paler, and
// no mirror until the bubbles are gone.
void churnedWater(inout float3 c, inout float r, float2 p, float stir, float water)
{
    if (stir < 0.3) return;
    // Torn into shreds of foam that thin out as it calms down.
    float n = skyNoise(p * 6.0) * 0.55 + skyNoise(p * 19.0) * 0.45;
    float a = saturate(stir * 1.4 - 0.4) * water;
    a *= smoothstep(0.75 - 0.55 * a, 1.05 - 0.45 * a, n + 0.15) * 0.8 + 0.2;
    c = lerp(c, float3(0.24, 0.245, 0.24), a * 0.42);
    r = lerp(r, 0.30, a);
}

float puddleMask(float3 worldPos, float3 N)
{
    float field = streetWaterWeight(worldPos);
    if (gMaterial.w >= 2.0) return 0.0;                 // lacquer: a car has drops, not puddles
    if (field > 0.99) return smoothstep(0.5, 2.4, streetWater(worldPos.xz).x) * saturate(N.y * 6.0 - 5.0);
    float wet = saturate(gWet.x);
    if (wet < 0.08) return 0.0;
    float up = saturate(N.y);
    float cell = saturate((skyNoise(worldPos.xz * 1.65) - 0.5) * 1.5 + 0.5);     // patches, not squares
    float fine = weatherHash(worldPos.xz * 0.37);
    float hollow = cell * 0.70 + fine * 0.30;
    float left = saturate((wet - 0.22) * 1.55 - hollow * 0.95) * saturate(up * 1.35 - 0.40);
    return left > 0.0 ? left * (1.0 - landRuns(worldPos.xz)) : 0.0;
}

// Water does two things to a surface and only one of them is "shinier": it
// darkens the albedo, because the film traps light that would have scattered
// back out, and it smooths the microsurface. In a roughness/metallic model both
// fall out of one parameter each, so this is simpler than the old specPower
// version and behaves correctly at grazing angles for free.
void applyWeatherSurface(inout float3 baseColor, inout float roughness, inout float metallic,
                         inout float3 N, float3 worldPos)
{
    float up = saturate(N.y);

    float pooling = saturate(gWet.x) * lerp(0.30, 1.0, up);   // water runs off walls
    baseColor = lerp(baseColor, baseColor * 0.55, pooling);
    roughness = lerp(roughness, 0.08, pooling);

    float puddle = puddleMask(worldPos, N);
    baseColor = lerp(baseColor, baseColor * 0.38, puddle);
    roughness = lerp(roughness, 0.035, puddle);

    float cover = saturate(gWet.y);
    if (cover > 0.001)
    {
        float T = gAtmos.y;
        float falling = saturate(gAtmos.w);
        float wet = saturate((T + 1.5) / 5.0);

        // Two-octave hash: a dusting lives in patches, a blanket fills in.
        float n0 = weatherHash(floor(worldPos.xz * 3.0));
        float n1 = weatherHash(floor(worldPos.xz * 0.55 + float2(17.0, 9.0)));
        float n = n0 * 0.65 + n1 * 0.35;

        // Powder holds past 45°; wet snow sloughs off roofs much sooner.
        float slope0 = lerp(0.18, 0.32, wet);
        float slope1 = lerp(0.52, 0.70, wet);
        float slopeHold = smoothstep(slope0, slope1, up);
        float patch = smoothstep(0.08, 0.78, cover * 1.25 - n * (0.55 - cover * 0.35));
        float snow = cover * slopeHold * patch;

        // Wind rows on the flat, scour on faces that look into the wind.
        float2 w2 = gWind.xz;
        float wlen = length(w2);
        if (wlen > 0.4 && snow > 0.0)
        {
            float2 wn = w2 / wlen;
            float facing = 0.0;
            float nxz = length(N.xz);
            if (nxz > 1e-4) facing = dot(N.xz / nxz, wn);

            float w01 = saturate(wlen / 13.0);
            snow *= 1.0 - saturate(facing) * w01 * 0.50;
            snow += cover * slopeHold * saturate(-facing) * w01 * 0.18;

            float across = worldPos.x * wn.y - worldPos.z * wn.x;
            float row = sin(across * 0.42 + n1 * 6.28318) * 0.5 + 0.5;
            snow *= lerp(1.0, lerp(0.78, 1.16, row), w01 * saturate(cover * 1.4));
        }

        snow = saturate(snow);

        float3 dryCol = float3(0.93, 0.95, 0.99);
        float3 wetCol = float3(0.72, 0.76, 0.82);
        float3 slush  = float3(0.58, 0.62, 0.66);
        float3 scol = lerp(dryCol, lerp(wetCol, slush, saturate(gWet.x * 0.8)), wet);
        scol = lerp(scol, dryCol, falling * (1.0 - wet) * 0.35);

        baseColor = lerp(baseColor, scol, snow);
        roughness = lerp(roughness, lerp(0.88, 0.22, wet), snow);
        metallic  = lerp(metallic, 0.0, snow);

        // Soft crust break-up so a snow field does not report a plaster normal.
        if (snow > 0.15 && wet < 0.7)
        {
            float3 dN = float3(n0 - 0.5, 0.0, n1 - 0.5);
            N = normalize(N + dN * (0.12 * snow * (1.0 - wet)));
        }
    }
}

// shadeSurface() now lives in pbr.hlsli, together with the BRDF it needs.

// What a surface under the water gets: sunlight that has already been filtered
// by the column above it, plus the caustic pattern that filtering produces. One
// call at the end of shadeSurface gives every material in the engine a sea bed
// look without a single shader knowing about water.
float3 applyWaterLight(float3 c, float3 worldPos, float3 N, float sunVis)
{
    if (!waterExists()) return c;
    float depth = gWaterParams.x - worldPos.y;                  // below the still level
    if (depth <= 0.0) return c;
    if (waterStillDepth(worldPos.xz) <= 0.0) return c;          // no basin over this point

    // Beer-Lambert down the column. Red is gone within a couple of metres,
    // which is the whole reason a sea bed reads as blue-green.
    float3 trans = exp(-gWaterAbsorb.rgb * depth);
    // Not the full extinction: some of the light down here arrived sideways,
    // scattered off the water itself, and a surface lit only by the column
    // straight above it goes black far sooner than anything really does.
    c *= lerp(float3(1, 1, 1), trans, 0.60);

    // Caustics ride on the sun, so they vanish in shadow and at night, and they
    // land hardest on surfaces facing up. They wash out with depth as the
    // surface's focus spreads.
    float focus = exp(-depth * 0.22);
    float ca = waterCaustics(worldPos.xz, gCamPos.w);
    c += gLightColor.rgb * (ca * sunVis * focus * saturate(N.y) * 0.35 * trans);
    return c;
}

float3 applyFog(float3 c, float3 worldPos)
{
    float d = distance(gCamPos.xyz, worldPos);

    // ---- under water -------------------------------------------------------
    // The air's fog has nothing to say down here. What matters is that water
    // eats red light within metres and scatters blue back into the eye, so
    // distance both tints and washes out at the same time.
    if (gWaterParams.z > 0.001)
    {
        float3 ext = gWaterAbsorb.rgb + 0.085;                  // absorption + turbidity
        float3 T = exp(-ext * d);
        float3 inscatter = gWaterTint.rgb * (gLightColor.rgb * 0.75 + gSky.rgb * 0.55);
        float3 under = lerp(inscatter, c, T);
        c = lerp(c, under, saturate(gWaterParams.z));
    }

    // Haze, not a wall. Extinction per metre at street level, thinning out with
    // height, integrated along the ray in closed form: the foot of a far tower
    // sinks into it and the top stays clear.
    const float scaleH = 85.0;
    float3 ray = (worldPos - gCamPos.xyz) / max(d, 1e-3);
    float rise = clamp((worldPos.y - gCamPos.y) / scaleH, -4.0, 8.0);
    float thin = abs(rise) < 1e-3 ? 1.0 : (1.0 - exp(-rise)) / rise;
    float tau = gFog.z * d * thin * exp(-max(gCamPos.y, 0.0) / scaleH);
    float f = 1.0 - exp(-tau);
    f *= 1.0 - saturate(gWaterParams.z);                        // no haze under water
    float3 fogCol = airLight(ray) + gWet.z * 0.5;
    return lerp(c, fogCol, f);
}

// There is deliberately no tonemap() here any more. Every shader in this folder
// outputs unclamped linear radiance into an RGBA16F target, and post.hlsl does
// exposure, tone mapping and the sRGB encode once, at the end. Tone mapping per
// shader would compress the range before bloom and metering ever saw it.

// --------------------------------------------------------------- skinning ---
// The bone of the rig a helper (anim/HelperBones.h, slots 92 to 111) counts as.
uint4 plainBones(uint4 b)
{
    const uint4 h = b - 92u, side = (h / 5u) & 1u, part = h % 5u;
    const uint4 arm = 9u + side * 5u + select(part >= 3u, 2u, min(part, 1u)), leg = 18u + side * 4u + part;
    return select(or(b < 92u, b >= 112u), b, select(h < 10u, arm, leg));
}

void skin(float4 weights, uint4 bones, float3 posIn, float3 nrmIn, out float3 posOut, out float3 nrmOut)
{
    float4x4 m = gBones[bones.x] * weights.x;
    m += gBones[bones.y] * weights.y;
    m += gBones[bones.z] * weights.z;
    m += gBones[bones.w] * weights.w;
    bones = plainBones(bones);
    muscleBulge(posIn, nrmIn, weights, bones);
    softFlesh(posIn, nrmIn, weights, bones);
    posOut = mul(float4(posIn, 1.0), m).xyz;
    nrmOut = normalize(mul(float4(nrmIn, 0.0), m).xyz);
}

// The prepass has one free channel after octahedral normal + linear depth.
// Roughness used to own it outright, so SSR had no idea a surface was metal
// and treated a gun barrel as a dielectric (F0 = 0.04). Both values go in B:
// dielectrics stay in [0, 1] as roughness, metals flip the sign. Unpatched
// readers that only compare roughness against a threshold still trace metals
// (a negative number is not "too rough"), they just use the wrong Fresnel.
float packRoughMetal(float roughness, float metallic)
{
    roughness = saturate(roughness);
    return (metallic > 0.5) ? -(roughness + 1.0) : roughness;
}

void unpackRoughMetal(float packed, out float roughness, out float metallic)
{
    if (packed < 0.0)
    {
        roughness = saturate(-packed - 1.0);
        metallic  = 1.0;
    }
    else
    {
        roughness = saturate(packed);
        metallic  = 0.0;
    }
}

#endif
