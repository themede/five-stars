// =============================================================================
//  common.hlsli - shared constant buffers, lighting, shadows, fog.
//  Matrices are row-major and used with row-vector math: mul(float4(p,1), M).
// =============================================================================
#ifndef PM_COMMON_HLSLI
#define PM_COMMON_HLSLI

#define MAX_BONES 96
#define SHADOW_SIZE 2048.0
#define SHADOW_CASCADES 4

cbuffer CBFrame : register(b0)
{
    row_major float4x4 gViewProj;
    row_major float4x4 gLightViewProj[SHADOW_CASCADES];
    float4 gCamPos;        // xyz = camera position, w = time
    float4 gLightDir;      // xyz = direction TO the light, w = ambient intensity
    float4 gLightColor;    // rgb = sun colour,           w = shadow strength
    float4 gFog;           // xy fog start/end, z daylight, w sin(solar elevation)
    float4 gSky;           // rgb = horizon colour
    float4 gCamRight;      // xyz = camera right, w = tan(fov/2) * aspect
    float4 gCamUp;         // xyz = camera up,    w = tan(fov/2)
    float4 gCamFwd;        // xyz = camera forward, w = TAA jitter X (pixels)
    float4 gCascadeSplits; // far distance of each cascade, along camera forward
    float4 gShadowTexel;   // world size of one shadow texel, per cascade
    float4 gVehicleFloor, gVehiclePlan, gVehicleAxles;
};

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
    float4 gMaterial;   // x roughness, y metallic, z ao, w reflectance
    float4 gDetailParams; // x slice, y tiles per metre, z strength, w emissive
    // x tiles per metre (negative = the mesh has its own 0..1 unwrap and the
    // set is painted for it, see applyUniqueSurface), y normal strength,
    // z 0 = off, 1 = replace colour, 2+mean = modulate by colour/mean,
    // w which of its maps exist as a bit field (1 colour, 2 normal,
    // 4 material), 8 fit a panel onto a unit box, 16 world weathering.
    float4 gSurface;
    // One per material slice, for the scans the character wears:
    // x tiles per metre, y normal strength, z which maps exist as a
    // bit field (8 keeps skin tint), w linear mean. Zero in z means this slice has no scan and
    // falls back to the procedural detail map.
    float4 gSlice[PM_DETAIL_SLICES];
    float4 gTree; // xy crown lean in XZ, z local wind energy, w +leaf / -bark species
};

cbuffer CBBones : register(b2)
{
    row_major float4x4 gBones[MAX_BONES];
    float4 gHairOffset;  // xyz head-local tip travel, w flutter energy
    float4 gHairTurn;    // xyz head-local angular lag, w wind exposure
};

// Weather. All zero = fair weather, so every shader behaves exactly as it did
// before the weather system existed.
cbuffer CBWeather : register(b3)
{
    float4 gWet;     // x = wetness, y = snow cover, z = lightning flash, w = precipitation
    float4 gWind;    // xyz = wind velocity (m/s), w = gust 0..1
    float4 gAtmos;   // x = fog density, y = temperature C, z = rain, w = snow
    float4 gClouds;  // x = cover, yz = wind displacement in XZ metres, w = seconds
    float4 gCells;   // xy storm centre XZ, z enabled, w regional cloud cover
    float4 gBolt;    // xyz world-space discharge, w seed
    float4 gPrecip;  // xy regional / storm precipitation, zw temperatures
};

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
    float4 gSurf;          // x swash phase, y Hs, z longshore current, w ring count
    float4 gBasin;         // xy fountain centre XZ, z waterline, w radius
    float4 gImpulses[16];  // xy centre XZ, z age, w amplitude
    float4 gWakes[16];     // xy heading, z spreading speed (zero for a splash), w width
    float4 gWakeBounds;    // xy lower corner, zw upper corner
    float4 gDrift;         // xy integrated drift, zw mean wind direction
    float4 gWaveA[16];      // x dirX, y dirZ, z amplitude, w wave number
    float4 gWaveB[16];      // x omega, y phase, z steepness
    float4 gSwimmer;        // xyz centre, w yaw
    float4 gFishPose[400];  // 20 shoals x 10 fish x (position/size, heading/beat)
};

bool waterExists() { return gWaterParams.w > 0.5; }

// Signed distance out to sea from the shore line. Mirrors Water::shoreDistance.
float waterShoreDist(float2 p)
{
    float2 n = gShore.xy;
    float along = p.x * n.y - p.y * n.x;
    float wob = gShoreB.y * (sin(along / max(gShoreB.z, 1.0)) * 0.7 +
                             sin(along / max(gShoreB.z * 0.37, 1.0)) * 0.3);
    return dot(p, n) - gShore.z + wob;
}

// The sea bed, and zero on dry land - so it is also the terrain height the
// ground mesh was built with. Mirrors Water::bedHeight.
float waterBed(float2 p)
{
    float d = waterShoreDist(p);
    if (d <= 0.0) return 0.0;
    float y = -gShore.w * (1.0 - exp(-d / max(gShoreB.x, 1.0)));
    y += gShoreB.w * saturate(d / 6.0) * sin(p.x * 0.21 + 1.3) * sin(p.y * 0.17 - 0.7);
    return y;
}

float waterStillDepth(float2 p) { return gWaterParams.x - waterBed(p); }

// Tree vertices stay in plant space until draw time. All three passes use
// the same displacement, even when a shadow draw has no bark/leaf texture.
void bendTree(inout float3 p, inout float3 n, float3 local, float2 uv, float4 tangent)
{
    [branch] if (gTree.w == 0) return;
    float height = gWorld[1].y;
    float width = length(gWorld[0].xyz);
    // Correct the normal for the different horizontal and vertical scales.
    n = normalize(n * float3(1, width*width/(height*height), 1));
    float2 offset = p.xz - gWorld[3].xz;
    float h = max(0, local.y - .065) / .935;
    float2 slope = (2.0/.935) * h * gTree.xy;
    p.xz += height*h*h*gTree.xy;
    p.y -= dot(offset, slope) + (.67/.935)*height*h*h*h*dot(gTree.xy,gTree.xy);
    n = normalize(n + float3(slope.x*n.y, -dot(slope,n.xz), slope.y*n.y));

    // Long boughs move later than the stem. Evaluate the same spatial wave
    // on shoots and leaves, including where they join.
    float phase = dot(gWorld[3].xz,float2(.91,.53)) + dot(local,float3(6.2,-4.8,8.3));
    float reach = smoothstep(.04,.54,length(local.xz)) * smoothstep(.15,.46,local.y);
    float t = gCamPos.w;
    float flex = abs(gTree.w)==4 ? 1.5 : 1;
    float3 wave = sin(t*float3(4.2,5.3,3.6) + phase*float3(1,-1.3,.83));
    p += wave*float3(.018,.013,.014)*height*reach*gTree.z*flex;

    [branch] if (gTree.w > 0) {
        // abs(tangent.w) is constant on both faces of a leaf. Its sign
        // retains the normal map handedness. The petiole remains pinned.
        float along = saturate((779.0-1024.0*uv.y)/614.0);
        float flick = sin(17.0*t + 6.28*abs(tangent.w) + phase)
                    + .44*sin(26.2*t + 12.56*abs(tangent.w) - phase);
        float angle = .39*flick*gTree.z*along;
        float3 across = normalize(mul(tangent.xyz,(float3x3)gWorld));
        p -= sign(tangent.w)*n*(angle*along*.032*height);
        n = normalize(n + cross(across,n)*angle);
    }
}

// StreetFinish::Seabed. Use the same rooted deformation for the camera,
// prepass and sun shadow. Other static geometry already has a world Y.
bool seabedMesh() { return ((int)gSurface.w & 2048) != 0; }

// On the offshore continuation only, the ground draw's grid amount holds
// the half extent of the city. The two floors never overlap on screen.
bool offshoreBed() { return seabedMesh() && gTint.a>1; }
void clipOffshore(float2 p)
{
    clip(max(abs(p.x),abs(p.y))-gTint.a);
    clip(waterShoreDist(p));
}

void anchorSeabed(inout float3 p, inout float3 n, float2 uv)
{
    if (!seabedMesh()) return;
    if (offshoreBed()) {
        float2 x=float2(1,0), z=x.yx;
        p.y=waterBed(p.xz);
        n=normalize(float3(waterBed(p.xz-x)-waterBed(p.xz+x),2,
                           waterBed(p.xz-z)-waterBed(p.xz+z)));
        return;
    }
    if (uv.x>=6) {
        // The travelling bend starts at the leading edge, with a lag
        // towards both tips. Differentiate it for the shading normals.
        float x=uv.x-7, z=uv.y, span=abs(x);
        float t=gWaterParams.y*2.62+dot(gWorld[3].xz,float2(.17,.08));
        float a=t+z*2.8-span*1.76;
        float flap=.36*sin(a)+.06;
        float dx=2*x*flap-.6336*x*span*cos(a);
        float dz=1.008*x*x*cos(a);
        float3 up=gWorld[1].xyz;
        float3 side=gWorld[0].xyz, forward=gWorld[2].xyz;
        float tail=saturate((-z-.48)/1.45);
        p+=up*(x*x*flap+.054*tail*sin(t-4*tail));
        p+=side*(.17*tail*sin(t*.83-5*tail));
        n=normalize(n-(side*dx+forward*dz)*dot(n,up)/max(dot(up,up),.0001));
        return;
    }
    if (uv.x>=2 && uv.x<4) {
        int index=2*(10*(int)(-1-gTint.a)+(int)uv.y);
        float4 centre=gFishPose[index], motion=gFishPose[index+1];
        float3 forward=motion.xyz;
        float3 side=float3(forward.z,0,-forward.x);
        side=dot(side,side)>.0001 ? normalize(side) : float3(1,0,0);
        float3 up=cross(forward,side);
        float u=uv.x-2;
        float beat=motion.w-u*4.6;
        p.x+=.043*u*u*sin(beat);
        p=centre.xyz+centre.w*(side*p.x+up*p.y+forward*p.z);
        float slope=.11*(2*u*sin(beat)-4.6*u*u*cos(beat));
        n=normalize(side*n.x+up*n.y+forward*(n.z+slope*n.x));
        return;
    }
    float bed=waterBed(p.xz);
    float depth=gWaterParams.x-bed;
    bool blade=uv.x>=0;
    bool kelp=uv.x>=4;
    bool colony=uv.x< -1.5;
    if (kelp) uv.x-=4;
    float fade=1-smoothstep(15,23,distance(float3(p.x,bed,p.z),gCamPos.xyz));
    fade*=kelp ? smoothstep(2.1,3.55,depth) : colony ? smoothstep(1.5,2.87,depth) :
          smoothstep(blade ? .85 : .38,blade ? 2.12 : 1.4,depth);
    float h=max(0,p.y);
    p.y=bed-.085+(p.y+.085)*fade;
    if (uv.x< -2.5) {
        float phase=gWaterParams.y*1.41+dot(p.xz,float2(.71,.48))-uv.y*.9;
        float2 offset=float2(.046*sin(phase),.033*cos(phase*.71))*fade*uv.y;
        p.xz+=offset*uv.y;
        n.y-=dot(n.xz,offset*2);
        n=normalize(n);
    }
    if (!blade || fade<=0) return;

    // Cross-fades of the wave spectrum also cross-fade the orbital motion
    // near the bed. The short waves die out before reaching these leaves.
    float2 sway=0;
    [loop] for (int j=0; j<(int)gWaterParams.w; ++j) {
        float4 w=gWaveA[j];
        float phase=dot(w.xy,p.xz)*w.w+gWaveB[j].y;
        sway+=w.xy*(w.z*cos(phase)*exp(-w.w*depth));
    }
    float2 current=float2(gShore.y,-gShore.x)*gSurf.z;
    float phase=dot(p.xz,float2(2.3,1.3))+gWaterParams.y*2.1-uv.x*1.7;
    float2 bend=.77*current + .6*clamp(sway,-.58,.58) + .061*float2(sin(phase),cos(phase*1.38));
    if (kelp) bend+=.14*float2(sin(phase*.41),cos(phase*.39));
    // Push leaves out to either side of the torso. The root stays put.
    float2 heading=float2(sin(gSwimmer.w),cos(gSwimmer.w));
    float2 side=float2(heading.y,-heading.x);
    float3 q=p-gSwimmer.xyz;
    q.xz-=heading*clamp(dot(q.xz,heading),-.75,.64);
    float contact=1-smoothstep(.16,1.08,length(q));
    bend+=contact*(side*clamp(dot(q.xz,side)*6,-1,1)-heading*.36)*.78/max(.70,h);
    float2 slope=bend*fade*uv.x;
    p.xz+=slope*h;
    p.y-=.35*h*dot(slope,slope);
    n.y-=dot(n.xz,2*slope);
    n=normalize(n);
}

// The competing wavelets focus sunlight into narrow, moving folds. Warp
// the cell boundaries before measuring the gap between the closest two
// foci, so the light stays in arcs instead of a straight polygon mesh.
float waterCaustics(float2 p, float t)
{
    float2 uv=p*1.85-gDrift.xy*.43;
    uv+=.43*sin(uv.yx*1.71+float2(.87,-.71)*t+sin(uv*1.27));
    uv+=.146*sin(uv.yx*4.1+float2(-1.22,.92)*t);
    uv+=.042*sin(uv*9.3+sin(uv.yx*5.7)-t*1.4);
    float2 id=floor(uv), f=frac(uv);
    float first=5, second=5;
    [unroll] for (int y=-1; y<=1; ++y)
    [unroll] for (int x=-1; x<=1; ++x)
    {
        float2 offset=float2(x,y);
        float2 cell=id+offset;
        float2 phase=float2(dot(cell,float2(4.17,1.87)),dot(cell,float2(-1.38,3.74)));
        float2 v=offset+.5+.33*sin(phase+float2(.73,-.93)*t)-f;
        float d=dot(v,v);
        second=min(second,max(first,d));
        first=min(first,d);
    }
    float edge=sqrt(second)-sqrt(first);
    float beam=1-smoothstep(.0,.18,edge);
    float caustic=.5+.5*sin(uv.y+1.8*sin(uv.x+t)+.74*sin(uv.x*3.5+uv.y*2.6-t));
    return (.06+.67*beam+1.44*beam*beam)*(.14+1.36*caustic*caustic);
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

// The two portrait surfaces have their own eye lines, lip seams and scale.
// All distances in the local expression profile are measured in millimetres.
float3 portraitLocal(float3 p, int tag) {
    return (p - float3(0,1.678,0)) * (tag == 105 ? 1000.0/.958 : 1000.0);
}
float blinkWeight(float time) {
    float t = frac((time+1.75)/7.37)*7.37;
    float phase = min(abs(t-2.75),min(abs(t-5.34),abs(t-5.67)));
    return 1-smoothstep(.018,.112,phase);
}
float jawAmount(float time) {
    float syllable = .49 + .34*sin(time*19.4) + .25*sin(time*26.1+.7);
    return saturate(gDetailParams.w)*saturate(syllable);
}

void movePortrait(inout float3 pos, inout float3 nrm, int tag) {
    float3 p = portraitLocal(pos,tag);
    if (p.z<18 || p.y>40 || p.y< -116) return;
    float x = abs(p.x), t = gCamPos.w, front = smoothstep(18,59,p.z);
    float blink = blinkWeight(t);
    float lip = -62.0;
    float talk = jawAmount(t);
    float lower = (1-smoothstep(lip-2,lip+1.1,p.y))*(1-smoothstep(17,45,x));
    float opening = smoothstep(-116,-102,p.y)*front*(.005 + .004*sin(t*1.7) + talk*.091);
    float a = opening * lerp(lower,1-smoothstep(-98,-45,p.y),.31);
    float3 pivot = float3(0,1.65,.015);
    float3 d = pos-pivot;
    float sn=sin(a), cs=cos(a);
    pos = pivot + float3(d.x,d.y*cs-d.z*sn,d.y*sn+d.z*cs);
    nrm.yz = float2(nrm.y*cs-nrm.z*sn,nrm.y*sn+nrm.z*cs);
    float mouth = exp(-.0019*(p.y-lip)*(p.y-lip)) * (1-smoothstep(24,47,x));
    pos.x += sign(p.x)*mouth*front*.0019*sin(t*13)*gDetailParams.w*smoothstep(0,18,x);
    float dx = x-(tag==105 ? 32.2:31.7);
    float orbit = exp(-.004*dx*dx-.009*p.y*p.y)*front;
    pos.z += .00145*blink*orbit;
    pos.y -= .0018*blink*orbit*smoothstep(1,6,p.y);
    float brow = exp(-.0022*dx*dx-.014*(p.y-14)*(p.y-14))*front;
    pos.y += brow*(.00062*sin(1.61*t+sign(p.x)*.42) + .0019*talk - .001*blink);
}

void applyFaceMotion(inout float3 pos, inout float3 nrm, float sliceByte)
{
    int tag = (int)round(sliceByte*255.0);
    if (tag==104 || tag==105) { movePortrait(pos,nrm,tag); return; }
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

#include "clouds.hlsli"
#include "atmosphere.hlsli"

float shadowFactor(float3 worldPos, float3 N, float ndotl)
{
    float cloud = cloudVisibility(worldPos);
    float viewZ = dot(worldPos - gCamPos.xyz, gCamFwd.xyz);
    if (viewZ > gCascadeSplits.w) return cloud;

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

    return cloud * lerp(1.0, s, gLightColor.w);
}

// ------------------------------------------------------------------- sky ----
float3 skyColour(float3 d, float jitter)
{
    float up = saturate(d.y);
    // Zenith and ground bounce are derived from the horizon colour instead of
    // being fixed, so that scaling gSky towards night takes the whole dome with
    // it. The ratios reproduce the old constants exactly for a clear day.
    float3 horizon = gSky.rgb;
    float3 zenith  = horizon * float3(0.345, 0.571, 0.907);
    float3 below   = horizon * float3(0.414, 0.357, 0.314);

    float3 c = lerp(horizon, zenith, pow(up, 0.55));
    c = lerp(below, c, saturate(d.y * 14.0 + 0.5));

    float sd = saturate(dot(d, gLightDir.xyz));
    // Fog veils the sun even through gaps in the clouds.
    float veil = 1.0 - saturate(gAtmos.x * 1.4);
    // Far above white. In an LDR buffer this would just clip to 1; here it is
    // what the bloom threshold is for, and what makes the disc bleed.
    float3 disc = gLightColor.rgb * pow(sd, 700.0) * 60.0 * veil;
    c += gLightColor.rgb * pow(sd, 14.0) * 0.16;
    c += float3(0.60, 0.65, 0.80) * gWet.z;          // lightning lights the whole dome
    if (gClouds.x <= 0.0 && gCells.z <= 0.0) return c + disc;
    float3 air = atmosphereSky(d, c, disc);
    highClouds(d, air, disc);
    float3 sky = cloudSky(d, air, disc, jitter);
    return skyWeather(d, sky, jitter);
}

float3 skyColour(float3 d)
{
    return skyColour(d, 0.5);
}

// -------------------------------------------------------------- weather -----
float weatherHash(float2 p)
{
    return frac(sin(dot(p, float2(12.9898, 78.233))) * 43758.5453);
}

// A continuous field in world metres, shared by the depth and colour passes.
float streetHash(float2 p)
{
    float3 q = frac(p.xyx * float3(.1031, .1030, .0973));
    q += dot(q, q.yzx + 33.33);
    return frac((q.x + q.y)*q.z);
}
float streetNoise(float2 p)
{
    float2 k = floor(p), f = frac(p);
    f = f*f*(3.0 - 2.0*f);
    return lerp(lerp(streetHash(k), streetHash(k+float2(1,0)), f.x),
                lerp(streetHash(k+float2(0,1)), streetHash(k+1.0), f.x), f.y);
}

// Standing water in the hollows. Dry ground never lights up; a soaked street
// floods the flats and leaves the crowns of the cobbles dry. Walls shed it.
float puddleMask(float3 worldPos, float3 N)
{
    float wet = saturate(gWet.x);
    if (wet < 0.15) return 0.0;
    float up = saturate(N.y);
    if (up < .65) return 0;
    float2 p = worldPos.xz;
    float2 q = float2(.83*p.x+.56*p.y, .83*p.y-.56*p.x);
    float basin = .57*streetNoise(p*float2(.70,.44)+.14)
                + .26*streetNoise(q*1.93) + .12*streetNoise(p*6.7)
                + .05*streetNoise(q*23.7);
    float level = wet*.84 - .17;
    return (1.0 - smoothstep(level-.040, level+.040, basin))*smoothstep(.65,.94,up);
}

// Water does two things to a surface and only one of them is "shinier": it
// darkens the albedo, because the film traps light that would have scattered
// back out, and it smooths the microsurface. In a roughness/metallic model both
// fall out of one parameter each, so this is simpler than the old specPower
// version and behaves correctly at grazing angles for free.
void applyWeatherSurface(inout float3 baseColor, inout float roughness, inout float metallic,
                         inout float3 N, float3 worldPos, float puddle)
{
    float up = saturate(N.y);

    float pooling = saturate(gWet.x) * lerp(0.30, 1.0, up);   // water runs off walls
    baseColor = lerp(baseColor, baseColor * 0.55, pooling);
    // A thin film leaves some of the original surface texture visible.
    float film = lerp(.08, .26, smoothstep(.32, .68, roughness)*up);
    roughness = lerp(roughness, min(roughness, film), pooling);

    baseColor = lerp(baseColor, baseColor * 0.38, puddle);
    if (puddle > 0) N = normalize(lerp(N, float3(0,1,0), puddle * .84));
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

void applyWeatherSurface(inout float3 baseColor, inout float roughness, inout float metallic,
                         inout float3 N, float3 worldPos)
{
    float puddle = puddleMask(worldPos, N);
    applyWeatherSurface(baseColor, roughness, metallic, N, worldPos, puddle);
}

// shadeSurface() now lives in pbr.hlsli, together with the BRDF it needs.

// Dappling and rays share the moving pattern where sunlight enters the sea.
float oceanLightPatch(float2 p)
{
    float2 q=(p-.81*gDrift.xy)/21;
    float t=gWaterParams.y;
    q+=.017*sin(q.yx*17+float2(.51,-.72)*t);
    float2 lens=cloudNoise(float3(q.x,.19+.024*t,q.y));
    float pool=smoothstep(.31,.71,.69*lens.x+.31*lens.y);
    float2 finer=cloudNoise(float3(q.y*3.86,.037*t+.47,q.x*3.86));
    float streak=smoothstep(.39,.69,dot(finer,float2(.71,.29)));
    return pool*(.51+.68*streak)+.09*streak;
}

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
    float3 L=-refract(-gLightDir.xyz,float3(0,1,0),.7519);
    float path=depth/max(.1,L.y);
    float3 trans = exp(-gWaterAbsorb.rgb * path*float3(.57,.82,1));
    // Not the full extinction: some of the light down here arrived sideways,
    // scattered off the water itself, and a surface lit only by the column
    // straight above it goes black far sooner than anything really does.
    c *= lerp(float3(1, 1, 1), trans, 0.70);

    // Caustics ride on the sun, so they vanish in shadow and at night, and they
    // land hardest on surfaces facing up. They wash out with depth as the
    // surface's focus spreads.
    // Fade through the swash and follow the refracted sun as it moves.
    float cover=depth;
    if (cover < .9)
    {
        float2 p=worldPos.xz;
        float phase=gSurf.x+waterShoreDist(p)*.58+.62*sin(dot(p,float2(gShore.y,-gShore.x))*.47);
        cover+=min(0,sin(phase))*gWaterParams2.z*exp(-depth/.9);
    }
    float focus = exp(-depth*.16)*smoothstep(.16,.49,cover);
    float2 entry=worldPos.xz+L.xz*path;
    // Move the focus under passing wave faces. A longer light path
    // projects the same surface slope over a wider band of sand.
    float2 tilt=0;
    [unroll] for (int j=0;j<3;++j) {
        float4 w=gWaveA[j];
        float phi=dot(w.xy,entry)*w.w+gWaveB[j].y;
        tilt+=w.xy*(w.z*w.w*cos(phi));
    }
    entry+=tilt*min(4.5,path)*.38;
    float lens=oceanLightPatch(entry);
    float ca=waterCaustics(entry,gWaterParams.y);
    float direct=focus*sunVis*(1-.67*gWaterParams2.w)*gFog.z;
    // Concentrated sunlight inherits the material colour and its shadows.
    // A broad band of sunlit sand must stay brighter than a dark pebble.
    c *= 1+direct*((lens-.39)*1.53+ca*(.61+2.34*lens));
    c += gLightColor.rgb * (ca*direct*trans*.038);
    return c;
}

// Trace a short column through the water. Refracted sunlight reaches each
// sample through a different patch of moving surface. Turbidity limits how
// far those streaks can be seen, independently of the air fog distance.
float waterBeamVisibility(float3 p)
{
    if (gLightColor.w<.01) return 1;
    float viewZ=dot(p-gCamPos.xyz,gCamFwd.xyz);
    int cascade=selectCascade(viewZ);
    float4 clipPos=mul(float4(p,1),gLightViewProj[cascade]);
    float3 coord=clipPos.xyz/clipPos.w;
    float2 uv=coord.xy*float2(.5,-.5)+.5;
    if (any(uv<0) || any(uv>1) || coord.z>1 || coord.z<0) return 1;
    float lit=gShadowMap.SampleCmpLevelZero(gShadowSamp,float3(uv,cascade),coord.z-.001);
    return lerp(1,lit,gLightColor.w);
}

float3 underwaterScatter(float3 ray, float distanceToSurface)
{
    float3 L = -refract(-gLightDir.xyz,float3(0,1,0),.7519);
    float2 slope = L.xz/max(.1,L.y);
    float depth = max(0,gWaterParams.x-gCamPos.y);
    float forward = pow(saturate(dot(ray,L)),5);
    float haze=saturate(.75*gWaterParams2.w+.22*max(0,gSurf.y-1));
    float reach = min(distanceToSurface,21);
    // Stratify over optical depth, not metres. Stable per-ray jitter
    // breaks up the repeated copies of fine ripples in distant shafts.
    float2 screen=float2(dot(ray,gCamRight.xyz),dot(ray,gCamUp.xyz));
    screen/=max(.04,dot(ray,gCamFwd.xyz));
    float shift=frac(52.9829189*frac(dot(floor(screen*810),float2(.06711056,.00583715))));
    float extinction=.11+.076*haze;
    float pathWeight=1-exp(-extinction*reach);
    float3 absorption=(gWaterAbsorb.rgb*float3(.65,.96,1)+.069+haze*.053)/max(.1,L.y);
    float3 shafts=0;
    [unroll] for (int j=0; j<8; ++j)
    {
        float u=(j+lerp(.5,frac(shift+j*.618034),.82))*.125;
        float d=-log(1-u*pathWeight)/extinction;
        float h = max(0,depth-d*ray.y);
        float2 top = gCamPos.xz+ray.xz*d+slope*h;
        float light=oceanLightPatch(top);
        float visible=waterBeamVisibility(gCamPos.xyz+ray*d);
        shafts+=light*light*visible*exp(-absorption*h);
    }
    float3 ambient = gSky.rgb*lerp(float3(.027,.147,.223),float3(.112,.194,.189),haze)
                   * exp(-depth*float3(.18,.093,.066));
    float3 beam = gLightColor.rgb*float3(.31,.80,.76)*(.43+forward*2.56)*(1-.69*haze)
                * (shafts*.125)*gFog.z*cloudVisibility(gCamPos.xyz);
    return ambient*(.66+.77*saturate(ray.y+.34)) + beam;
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
        // Wave action and heavy rain stir up more material in the shallows.
        float stirred=saturate(gWaterParams2.w*.74+max(0,gSurf.y-1)*.22);
        float3 ext=gWaterAbsorb.rgb*float3(.50,.92,1)+.062+.065*stirred;
        float3 T = exp(-ext * d);
        float3 inscatter = underwaterScatter((worldPos-gCamPos.xyz)/max(d,.001), d);
        float3 under = lerp(inscatter, c, T);
        c = lerp(c, under, saturate(gWaterParams.z));
    }

    float f = saturate((d - gFog.x) / max(gFog.y - gFog.x, 0.001));
    f = f * f;
    f *= 1.0 - saturate(gWaterParams.z);                        // no haze under water
    if (gClouds.x <= 0.0 && gCells.z <= 0.0)
        return lerp(c, lerp(gSky.rgb, gLightColor.rgb, 0.10) + gWet.z * 0.5, f);
    return airVolume(c, worldPos, f);
}

// There is deliberately no tonemap() here any more. Every shader in this folder
// outputs unclamped linear radiance into an RGBA16F target, and post.hlsl does
// exposure, tone mapping and the sRGB encode once, at the end. Tone mapping per
// shader would compress the range before bloom and metering ever saw it.

// --------------------------------------------------------------- skinning ---
void skin(float4 weights, uint4 bones, float3 posIn, float3 nrmIn, out float3 posOut, out float3 nrmOut)
{
    float4x4 m = gBones[bones.x] * weights.x;
    m += gBones[bones.y] * weights.y;
    m += gBones[bones.z] * weights.z;
    m += gBones[bones.w] * weights.w;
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
