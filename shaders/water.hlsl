// =============================================================================
//  water.hlsl - the sea surface.
//
//  THE CONTRACT. gWaveA / gWaveB (common.hlsli, b6) hold the deep water wave
//  set that src/world/Water.cpp built from the wind. This shader evaluates
//  exactly the same components with exactly the same formula as Water::sample -
//  localiseWave() here is a line for line mirror of Water::localise. That is
//  the only reason a swimmer floats on the water you can see: nobody is
//  synchronising two surfaces, there is one surface evaluated in two places.
//
//  What the vertex shader does:
//    * looks up the still depth under the vertex from the analytic sea bed;
//    * brings every wave into that depth. In shallow water the period is
//      conserved but the speed is not, and shoaling (taller), refraction
//      (crests turn to face the beach) and breaking (foam) all fall out of
//      that one fact rather than being painted on;
//    * sums the Gerstner displacement and the closed form normal.
//
//  What the pixel shader does:
//    * ripples - the detail below the grid's resolution, as a normal gradient;
//    * reflection from the same prefiltered environment every other surface
//      uses, so the sea reflects the weather it is under;
//    * absorption. The depth prepass says how far behind the surface the sea
//      bed is; that distance is how much water the light came through, and it
//      is what makes shallow water turquoise and deep water almost black;
//    * foam, from breakers, from whitecaps and along the swash line;
//    * the view from UNDERNEATH, which is a different surface entirely: a
//      circle of sky (Snell's window) inside a mirror of the sea floor.
// =============================================================================
#include "pbr.hlsli"

// Depth prepass geometry: rgb world normal, a view space depth, single sampled.
// Water is deliberately NOT in that prepass - it needs to read what is behind it.
Texture2D gScenePrepass : register(t6);
Texture2D<float4> gOpaqueScene : register(t16);

struct VSIn
{
    float3 pos : POSITION;
    float3 nrm : NORMAL;
    float3 col : COLOR;
    float2 uv  : TEXCOORD1;
    float4 tan : TANGENT;
};

struct VSOut
{
    float4 clip : SV_POSITION;
    float3 wpos : TEXCOORD0;
    float3 nrm  : TEXCOORD1;
    float4 info : TEXCOORD2;   // x foam, y still depth, z bed height, w view depth
};

// --------------------------------------------------------------- one wave ---
// Mirror of Water::localise(). Keep the two in step.
struct LocalWave { float2 dir; float k; float amp; float breaking; };

LocalWave localiseWave(int i, float depth)
{
    LocalWave o;
    float2 dir = gWaveA[i].xy;
    float amp0 = gWaveA[i].z;
    float k0   = gWaveA[i].w;
    float w    = gWaveB[i].x;

    o.dir = dir; o.k = k0; o.amp = amp0; o.breaking = 0.0;

    const float d = max(depth, 0.02);
    if (k0 * d > 3.0) return o;                 // deep water: nothing happens

    float q = k0 * d;
    float u = sqrt(q * (1.0 + q));
    [unroll] for (int it = 0; it < 3; ++it)
    {
        float t = tanh(u);
        u -= (u*t - q) / max(.0001,t + u*(1.0-t*t));
    }
    float k = u/d;
    o.k = k;

    const float c0 = w / max(k0, 1e-5);
    const float c  = w / max(k, 1e-5);

    // Shoaling: the ratio of the group velocities.
    const float kd2 = 2.0 * k * d;
    const float n = (kd2 > 20.0) ? 0.5 : 0.5 * (1.0 + kd2 / sinh(kd2));
    const float shoal = sqrt(max(0.5 * c0 / max(n * c, 1e-5), 0.0));

    // Refraction: Snell against the depth contours, which run along the shore.
    const float2 N2 = gShore.xy;
    const float2 T2 = float2(N2.y, -N2.x);
    const float sin0 = dot(dir, T2);
    const float cos0 = -dot(dir, N2);
    float refr = 1.0;
    if (cos0 > 0.05)
    {
        float sin1 = clamp(sin0 * (c / max(c0, 1e-5)), -0.999, 0.999);
        float cos1 = sqrt(max(1.0 - sin1 * sin1, 1e-4));
        o.dir = T2 * sin1 - N2 * cos1;
        refr = sqrt(clamp(cos0 / cos1, 0.0, 4.0));
    }

    o.amp = amp0 * shoal * refr;

    // Breaking: a wave cannot be taller than about 0.78 of the water it is in,
    // and it starts tearing along the crest a little before that.
    const float hMax = 0.5 * gWaterParams2.y * max(depth, 0.0);
    o.breaking = saturate((o.amp / max(hMax, 1e-4) - 0.62) * 2.2);
    float share=saturate(2.828427*amp0 / max(.0001,gSurf.y));
    o.amp = min(o.amp, hMax*share);
    return o;
}

float wavePhase(int i, float2 p, float depth)
{
    float4 w = gWaveA[i];
    float phase = w.w * dot(w.xy,p) + gWaveB[i].y;
    float q = max(depth,0.0)*w.w;
    float invSlope = min(10.0, gShoreB.x / max(1.0,gShore.w));
    return phase - dot(w.xy,gShore.xy)*invSlope*1.6*(1-sqrt(q/(1+q)))*saturate(1-q/3);
}

// Same damped packet as Water::sampleRipples. Heights are applied on the
// grid and the sharp normal is evaluated per pixel to preserve narrow wakes.
float4 wakeSample(float2 p, float depth)
{
    float4 result = 0;
    if (depth <= 0 || any(p<gWakeBounds.xy) || any(p>gWakeBounds.zw)) return result;
    [loop] for (int j=0; j<(int)gSurf.w; ++j)
    {
        float4 r = gImpulses[j];
        float2 delta = p - r.xy;
        float4 track = gWakes[j];
        float fade = r.w*saturate(depth*4)*saturate(r.z*12)*saturate((3-r.z)*3);
        if (track.z>0)
        {
            float2 lateral = float2(track.y,-track.x);
            float u = dot(delta,track.xy)/track.w;
            if (abs(u)>2.6) continue;
            float v = dot(delta,lateral);
            float side = sqrt(v*v+.0025);
            float d = side-.20-r.z*track.z;
            if (d>1.2) continue;
            float env = fade*exp(-u*u-1.05*r.z);
            float a = env*exp(-10*d*d);
            float wave = a*cos(12*d);
            float slope = -12*a*sin(12*d)-20*d*wave;
            float2 derivative = track.xy*(-2*u*wave/track.w) + lateral*(slope*v/side);
            result += float4(-derivative,wave,22*a+18*env*exp(-4.5*v*v));
            continue;
        }
        if (dot(delta,delta)>41) continue;
        float radius = sqrt(dot(delta,delta)+.0025);
        float d = radius-.12-r.z*1.65;
        if (abs(d)>1.2) continue;
        float a = fade*exp(-r.z*1.4-d*d*8);
        float wave = a*sin(d*13);
        float slope = a*13*cos(d*13)-16*d*wave;
        result += float4(-delta*slope/radius,wave,abs(slope)*1.4);
    }
    return result;
}

// The surface over the parametric point p. Mirror of Water::sample(), minus the
// inversion: here the grid vertex IS the parameter, so there is nothing to solve.
// How wide one cell of the grid is here. The mesh spacing grows quadratically
// with distance (see MeshBuilder::buildWaterGrid), so the inverse is a square
// root - and this is what decides which waves the mesh can still carry.
float gridCell(float dist)
{
    return sqrt(.0196 + .00952*dist) + 2.5*smoothstep(18,65,dist);
}

void evalSurface(float2 p, float depth, float cell, out float3 disp, out float3 nrm,
                 out float foam)
{
    disp = float3(p.x, gWaterParams.x, p.y);
    float nx = 0.0, nz = 0.0, fold = 0.0, brk = 0.0, ampSum = 0.0;
    float2 oldCrests = 0;

    const int count = (int)gWaterParams.w;
    [loop] for (int i = 0; i < count; ++i)
    {
        LocalWave lw = localiseWave(i, depth);
        const float steep = gWaveB[i].z;

        // Geometric LOD. A wave shorter than a few cells cannot be drawn by
        // this mesh - it aliases into moire instead - so it is faded out. The
        // far sea goes smooth and mirrors the sky, which is what distance
        // actually looks like on water.
        const float lambda = 6.2831853 / max(lw.k, 1e-4);
        const float lod = smoothstep(2.0, 5.0, lambda / cell);
        if (lod <= 0.001) continue;

        const float amp = lw.amp * lod;
        const float theta = wavePhase(i,p,depth);
        const float S = sin(theta), C = cos(theta);
        const float wa = lw.k * amp;

        disp.xz += lw.dir * (steep * amp * C);
        disp.y  += amp * S;
        nx -= lw.dir.x * wa * C;
        nz -= lw.dir.y * wa * C;
        fold += steep * wa * S;
        brk = max(brk, lw.breaking * lod);
        ampSum += amp;
        // Reconstruct two earlier states of this patch. The broken crest
        // leaves aerated water behind as it peels away towards the beach.
        if (depth<5) oldCrests += amp*sin(theta+gWaveB[i].x*float2(.52,1.15));
    }

    // Foam is on the CREST, not on the whole wave: white water is the top of a
    // breaker spilling forward, and a trough stays clear right through the surf.
    const float crest = saturate((disp.y - gWaterParams.x) / max(0.55 * ampSum, 0.05));

    // What breaks is the sea, not one component of it: the surf zone is white
    // long before any single wave in it reaches its own limit.
    if (depth > 0.01)
        brk = max(brk, saturate((2.0 * ampSum /
                                 max(gWaterParams2.y * depth, 1e-3) - 0.70) * 2.0));
    float2 past = saturate(oldCrests/max(.55*ampSum,.05));
    float wash = max(past.x*.76,past.y*.48)*(1-smoothstep(3,5,depth));
    brk *= max(crest,wash);

    // The swash: a broken wave runs up the sand and drains back, one
    // oscillation at the peak period. Capped by the CPU at the land plane.
    if (count > 0 && depth < 2.5)
    {
        const float runUp = gWaterParams2.z;
        const float dist = waterShoreDist(p);
        const float shape = exp(-max(depth, 0.0) / 0.9);
        const float sw = sin(gSurf.x + dist*.58 + .62*sin(dot(p,float2(gShore.y,-gShore.x))*.47));
        disp.y += runUp * sw * shape;
        // Only the last metre of water: the sheet running up the sand is thin
        // and white, the water it came from is not.
        brk = max(brk, exp(-max(depth, 0.0) / 0.45) * saturate(0.35 + 0.65 * sw));
    }

    if (gSurf.w > .5) disp.y += wakeSample(disp.xz,depth).z;
    nrm = normalize(float3(nx, 1.0 - fold, nz));
    foam = saturate(brk + saturate((fold - 0.72) * 3.0));
}

// A central plume and a crown of twelve jets. Travel along each jet
// follows gravity. Pressure variations propagate downstream at flow speed.
VSOut fountainVertex(VSIn v)
{
    VSOut o = (VSOut)0;
    float t = gWaterParams.y;
    if (v.pos.y > .5)
    {
        float id = v.uv.x;
        float u = saturate(v.pos.y - 1);
        bool high = id >= 12;
        float angle = high ? (id-12)*.897598 : id*.523599;
        float2 D = float2(cos(angle),sin(angle));
        float launch = t - u*(high ? 1.31 : .88);
        float h = (high ? 2.06 : .86) * (1+.074*sin(launch*3.3+id*1.25)+.024*sin(launch*10+id));
        float reach = high ? .89+.24*sin(id*1.7+launch*2.8) : 1.21;
        float r0 = high ? .035 : .41;
        float y0 = high ? .645 : .46;
        float y = lerp(y0,gBasin.z-.035,u) + 4*h*u*(1-u);
        float2 q = D*(r0+reach*u)+gWind.xz*.011*u*u;
        float3 axis = normalize(float3(D.x*reach,gBasin.z-.035-y0+4*h*(1-2*u),D.y*reach));
        float3 side = float3(-D.y,0,D.x);
        float3 n = v.nrm.x*side + v.nrm.z*cross(axis,side);
        float wobble = .17*sin(launch*48+id*2) + .18*sin(launch*91+id);
        float width = (high ? .021 : .023) * (1+wobble+.52*u);
        o.wpos = float3(gBasin.x+q.x,y,gBasin.y+q.y) + n*width;
        o.nrm = n;
        o.info = float4(u, -1, launch, 0);
    }
    else
    {
        float2 q = v.pos.xz;
        float r = length(q);
        float h = .008*sin(19*r-t*6.2) + .005*cos(dot(q,float2(12,16))+t*4.3);
        o.wpos = float3(q.x+gBasin.x,gBasin.z+h,q.y+gBasin.y);
        o.nrm = float3(0,1,0);
        o.info = float4(0,gBasin.z,0,0);
    }
    o.info.w = dot(o.wpos-gCamPos.xyz,gCamFwd.xyz);
    o.clip = mul(float4(o.wpos,1),gViewProj);
    return o;
}

VSOut VSMain(VSIn i)
{
    if (gDetailParams.x>.5) return fountainVertex(i);
    // The grid is built around the origin and moved onto the camera by gWorld.
    float2 p = mul(float4(i.pos, 1.0), gWorld).xz;

    const float bed = waterBed(p);
    if (bed >= 0) {
        VSOut land = (VSOut)0;
        land.wpos=float3(p.x,gWaterParams.x,p.y);
        land.clip=mul(float4(land.wpos,1),gViewProj);
        land.nrm=float3(0,1,0);
        land.info=float4(0,gWaterParams.x,0,dot(land.wpos-gCamPos.xyz,gCamFwd.xyz));
        return land;
    }
    const float depth = gWaterParams.x - bed;

    // The cell size is a property of where this vertex is, not of the camera
    // angle, so it comes from the horizontal distance and nothing else.
    const float cell = gridCell(length(p - gCamPos.xz));

    float3 disp; float3 nrm; float foam;
    evalSurface(p, depth, cell, disp, nrm, foam);

    VSOut o;
    o.wpos = disp;
    o.nrm  = nrm;
    o.info = float4(foam, depth, bed, dot(disp - gCamPos.xyz, gCamFwd.xyz));
    o.clip = mul(float4(disp, 1.0), gViewProj);
    return o;
}

// ------------------------------------------------------------- ripples ------
// Sky reflected by a dielectric interface. Average the two polarizations
// at the actual angle of incidence, including grazing rays.
float3 reflectEnv(float3 N, float3 V, float rough, out float fres)
{
    const float NoV = saturate(dot(N, V));
    const float eta=.75019;
    float ct=sqrt(1-eta*eta*(1-NoV*NoV));
    float rs=(eta*NoV-ct)/(eta*NoV+ct);
    float rp=(NoV-eta*ct)/(NoV+eta*ct);
    fres=.5*(rs*rs+rp*rp);

    float3 R = reflect(-V, N);
    // A ripple can point the reflection below the horizon, where the captured
    // environment has ground in it. The sea is not standing on that ground, so
    // fold those rays back up instead of reflecting dirt.
    R.y = max(R.y, 0.015);

    const float lod = rough * max(gIblParams.x - 1.0, 0.0);
    return gSpecular.SampleLevel(gIblSamp, normalize(R), lod).rgb * gIblParams.y;
}

// World-space ripples. Turn the short waves into roughness before they
// become smaller than one pixel, and advect the modulation with the flow.
float2 waterDetail(float2 p, float scale, float t)
{
    float2 uv = p / scale;
    return cloudNoise(float3(uv.x, .24 + t*.013, uv.y));
}

// Two independent slopes from a smoothly interpolated vector lattice.
float2 chopHash(float2 id)
{
    float3 s=frac(id.xyx*float3(.1031,.11369,.13787));
    s+=dot(s,s.yzx+19.19);
    return frac((s.xx+s.yz)*s.zy)-.5;
}

float2 chopNoise(float2 uv)
{
    float2 cell=floor(uv), f=frac(uv);
    f=f*f*(3-2*f);
    return lerp(lerp(chopHash(cell),chopHash(cell+float2(1,0)),f.x),
                lerp(chopHash(cell+float2(0,1)),chopHash(cell+1),f.x),f.y);
}

float2 rippleSlope(float2 p, float t, float wind, float2 dpdx, float2 dpdy)
{
    float2 drift=gDrift.xy;
    float2 dir=gDrift.zw;
    float2 bend=chopNoise((p-drift*1.24)*.87);
    float2 q=p+.32*bend;
    float2 swell=chopNoise((q-drift)*2.9);
    float2 crossed=float2(q.x*.8+q.y*.6,q.y*.8-q.x*.6);
    float2 curl=chopNoise((crossed-drift.yx*float2(-.35,.48))*7.3+.8*swell);
    float pixel=max(length(dpdx),length(dpdy));
    float2 grad=bend*.105 + swell*.179*(1-smoothstep(.06,.46,pixel))
                + curl*.116*(1-smoothstep(.02,.16,pixel));
    // World-fixed wave vectors. Changing wind redistributes the amplitudes
    // instead of rotating the entire ocean around the world origin.
    [unroll] for (int k=0;k<7;++k)
    {
        float f=float(k);
        float2 axis=float2(cos(f*2.4+.42),sin(f*2.4+.42));
        float freq=4.9*exp2(f*.65);
        float phase=dot(q+.075*swell,axis)*freq-t*sqrt((9.81+.000074*freq*freq)*freq)+f*2.4;
        float footprint=max(abs(dot(dpdx,axis)),abs(dot(dpdy,axis)));
        float filter=1-smoothstep(.65,3.1,footprint*freq);
        grad+=axis*cos(phase)*filter*(.032-.0025*f)*(.72+.62*dot(axis,dir));
    }
    return grad * (.64+.91*saturate(wind/10)) * (1+.38*bend.y);
}

// Elongated streaks of smoother water and collected foam drift with the
// longshore current. Vary the width and break up the rows with gusts.
float windStreak(float2 p,float t)
{
    float2 dir=gDrift.zw, side=float2(-dir.y,dir.x);
    float2 flow=p-float2(gShore.y,-gShore.x)*gSurf.z*t-.31*gDrift.xy;
    float2 lane=float2(dot(flow,side)*.41,dot(flow,dir)*.081);
    float2 eddy=chopNoise(lane*.56);
    float strength=chopNoise(lane+eddy*.69).x;
    return (1-smoothstep(.025,.14,abs(strength)))*saturate(.68+eddy.y);
}

float2 rainSlope(float2 p, float time)
{
    float2 cp=p*2.7;
    float2 id=floor(cp);
    float3 random=frac(float3(id.xyx)*float3(.1031,.1030,.0973));
    random+=dot(random,random.yzx+33.33);
    random=frac((random.xxy+random.yzz)*random.zyx);
    float2 delta=frac(cp)-(.34+.32*random.xy);
    float phase=frac(time*(1.3+.58*random.z)+random.x);
    float d=length(delta)+.0001;
    float x=d-phase*.38;
    return (delta/d)*cos(x*66)*.18*exp(-x*x*140)*(1-phase)*smoothstep(0,.08,phase);
}

float2 viewUV(float3 world)
{
    float4 clipPos=mul(float4(world,1),gViewProj);
    return clipPos.xy / max(.001,clipPos.w) * float2(.5,-.5)+.5;
}

float edgeFade(float2 uv)
{
    float2 b=min(uv,1-uv);
    return smoothstep(0,.055,min(b.x,b.y));
}

// Trace the reflected ray against opaque view depths. The environment
// remains visible at the frame edge, off screen, or behind an occluder.
float3 reflectedScene(float3 p, float3 ray, float3 env, float rough)
{
    if (gDetailParams.y < .5 || (gWaterParams.z>.5 ? -ray.y : ray.y)<.015) return env;
    float last=0;
    [loop] for (int j=1;j<=12;++j)
    {
        float travel=.12*j+.023*j*j*j;
        float3 w=p+ray*travel;
        float2 uv=viewUV(w);
        float fade=edgeFade(uv);
        if (fade<=0) break;
        float z=gScenePrepass.SampleLevel(gAirClamp,uv,0).a;
        float gap=dot(w-gCamPos.xyz,gCamFwd.xyz)-z;
        if (z>0 && gap>0)
        {
            if (gap>travel-last+.45) break;
            float lo=last,hi=travel;
            [unroll] for (int k=0;k<4;++k) {
                float mid=(lo+hi)*.5;
                w=p+ray*mid;
                float zv=gScenePrepass.SampleLevel(gAirClamp,viewUV(w),0).a;
                if (zv>0 && zv<dot(w-gCamPos.xyz,gCamFwd.xyz)) hi=mid; else lo=mid;
            }
            float3 pointHit=p+ray*hi;
            float2 hit=viewUV(pointHit);
            float actual=gScenePrepass.SampleLevel(gAirClamp,hit,0).a;
            float expected=dot(pointHit-gCamPos.xyz,gCamFwd.xyz);
            fade *= 1-smoothstep(.08,.25+.02*hi,abs(actual-expected));
            float3 colour=gOpaqueScene.SampleLevel(gAirClamp,hit,0).rgb;
            return lerp(env,colour,fade*(1-saturate(rough*1.7)));
        }
        last=travel;
    }
    return env;
}

// Fine, non-periodic holes in the foam. The two displaced grids break up
// the repeated pattern, while the larger patches travel with the current.
float seaHash(float2 p)
{
    float3 s=frac(p.xyx*float3(.1031,.11369,.13787));
    s+=dot(s,s.yzx+19.19);
    return frac((s.x+s.y)*s.z);
}

float frothNoise(float2 uv)
{
    float2 cell=floor(uv);
    float2 f=frac(uv);
    f=f*f*(3-2*f);
    return lerp(lerp(seaHash(cell),seaHash(cell+float2(1,0)),f.x),
                lerp(seaHash(cell+float2(0,1)),seaHash(cell+1),f.x),f.y);
}

float4 PSMain(VSOut i) : SV_Target
{
    const bool pool = gDetailParams.x > .5;
    float3 V=normalize(gCamPos.xyz-i.wpos);
    float3 N=normalize(i.nrm);
    float time=gWaterParams.y;
    float2 p=i.wpos.xz;
    float2 q=p-gBasin.xy;
    float dist=length(i.wpos-gCamPos.xyz);
    float wind=length(gWind.xz);
    float2 dpdx=ddx(p), dpdy=ddy(p);
    float pixel=max(length(dpdx),length(dpdy));
    if (pool && i.info.y<0)
    {
        if (dot(N,V)<0) N=-N;
        float streak=.5+.5*sin(i.info.z*113+sin(i.info.z*71)*2);
        float rim=pow(1-saturate(dot(V,N)),2);
        float spec=pow(saturate(dot(reflect(-V,N),gLightDir.xyz)),32);
        float3 reflected=gSpecular.SampleLevel(gIblSamp,reflect(-V,N),1).rgb;
        float3 stream=lerp(gSky.rgb*float3(.36,.64,.81),reflected,.31+.48*rim);
        stream+=gLightColor.rgb*(spec*2.1+.35*streak+.5*rim);
        return float4(applyFog(stream,i.wpos),.46+.39*rim+.12*streak);
    }

    float clearance = pool ? i.wpos.y : i.wpos.y-waterBed(p);
    clip(pool ? gBasin.w-length(q) : clearance-.002);
    const bool fromBelow=!pool && gWaterParams.z>.5;
    const float detail=exp(-dist/45);
    float foam=i.info.x;
    float2 grad=rippleSlope(p,time,wind,dpdx,dpdy);
    float slick=0;
    if (!pool) {
        slick=windStreak(p,time)*smoothstep(1.5,7,wind)*(1-smoothstep(40,96,dist));
        grad*=1-.52*slick;
    }
    if (pool)
    {
        float radius=length(q)+.0001;
        float angle=atan2(q.y,q.x);
        float jet=round(angle*1.9098593)*.5235988;
        float2 delta=q-1.62*float2(cos(jet),sin(jet))-gWind.xz*.011;
        float r=length(delta)+.0001;
        grad = grad*.68 + q/radius*.095*cos(19*radius-time*6.2)
             + delta/r*(.27*cos(r*35-time*12)*exp(-r*3.2));
        foam=exp(-r*r*28)*.97+exp(-abs(radius-.91)*8)*.56;
    }
    else if (gSurf.w>.5)
    {
        float4 wake=wakeSample(p,i.info.y);
        grad -= wake.xy;
        foam=max(foam,1.32*(1-exp(-wake.w*1.5)));
    }
    if (gWaterParams2.w>.001 && pixel<.065)
        grad+=rainSlope(p,time)*gWaterParams2.w*(1-smoothstep(.02,.065,pixel));
    N.xz-=grad;
    N=normalize(N);
    float shapeLod=exp(-dist/(fromBelow ? 18.0 : 130.0));
    N=normalize(lerp(float3(0,1,0),N,.28+.72*shapeLod));
    if (fromBelow) N=-N;
    float rough=lerp(.21,gWaterTint.w,detail)+.03*saturate(wind/12)+.03*gWaterParams2.w;
    rough*=1-.29*slick;
    float sh=shadowFactor(i.wpos,N,saturate(dot(N,gLightDir.xyz)));
    float3 sun=gLightColor.rgb*sh;
    float3 light=gSky.rgb*.59+sun*(.48*saturate(gLightDir.y)+.10);
    if (fromBelow)
    {
        // Exact unpolarised Fresnel transmission from water into air.
        // At the critical angle both polarizations become fully reflective.
        float ci=saturate(dot(N,V));
        const float eta=1.333;
        float ct2=1-eta*eta*(1-ci*ci);
        float ct=sqrt(max(0,ct2));
        float rs=(eta*ci-ct)/max(.0001,eta*ci+ct);
        float rp=(ci-eta*ct)/max(.0001,ci+eta*ct);
        float window=(1-.5*(rs*rs+rp*rp))*smoothstep(0,.021,ct2);
        float3 refr=normalize(-V*eta+N*(eta*ci-ct));
        float3 sky=gSpecular.SampleLevel(gIblSamp,refr,.32+rough*1.9).rgb*gIblParams.y;
        float alignment=saturate(dot(refr,gLightDir.xyz));
        sky+=sun*(.46*pow(alignment,12)+3.7*pow(alignment,260)+16*pow(alignment,1840));
        // Outside Snell's window the underside mirrors the submerged bed.
        float3 returning=reflect(-V,N);
        float travel=clamp(i.info.y/max(.04,-returning.y),0,42);
        float2 bedXZ=p+returning.xz*travel;
        float focus=waterCaustics(bedXZ,time);
        float3 bottom=float3(.24,.31,.22)*light*(.53+focus*.72);
        float3 mirror=lerp(gWaterTint.rgb*light*1.3,bottom,exp(-travel*(gWaterAbsorb.rgb+.085)));
        mirror *= .74+.52*saturate(N.y*-.75+N.z*.42);
        mirror += sun*float3(.03,.17,.21)*pow(saturate(1+returning.y),4);
        // The reflected bed and fish are already attenuated on the way
        // to the eye. Only blend screen hits after the fallback is fogged.
        float3 colour=applyFog(lerp(mirror,sky,window),i.wpos);
        if (window<.92 && dist<14 && returning.y<-.08) {
            float3 reflected=reflectedScene(i.wpos,returning,colour,rough);
            colour=lerp(colour,reflected,(1-window)*.74*(1-smoothstep(7,14,dist)));
        }
        if (foam>.02 && dist<18) {
            float2 churn=p-float2(gShore.y,-gShore.x)*gSurf.z*time;
            float2 lens=waterDetail(churn,5.3,time);
            float bubbles=frothNoise(churn*9+1.6*lens+grad);
            float aerated=smoothstep(.36,.91,.64*bubbles+.36*lens.x+.34*foam);
            float3 glow=light*float3(.36,.64,.64)*exp(-dist*(gWaterAbsorb.rgb+.065));
            colour=lerp(colour,glow,saturate(foam)*aerated*(1-smoothstep(7,18,dist)));
        }
        return float4(colour,1);
    }

    uint width,height;
    gScenePrepass.GetDimensions(width,height);
    float2 uv=i.clip.xy/float2(width,height);
    float sceneZ=gScenePrepass.Load(int3((int2)i.clip.xy,0)).a;
    float cosine=max(.12,dot(-V,gCamFwd.xyz));
    float path=sceneZ>0 ? clamp((sceneZ-i.info.w)/cosine,0,60) : 60;
    float3 behind=0;
    if (gDetailParams.y>.5)
    {
        // Perturb only rays that still terminate behind this water pixel.
        // Otherwise a foreground hand or parapet would bleed into the pool.
        float3 flat=float3(0,1,0);
        float3 bend=refract(-V,N,.7519)-refract(-V,flat,.7519);
        // A second depth estimate limits the displacement to the nearest
        // object reached. A distant bottom cannot drag a swimmer's outline
        // along the whole refracted path.
        float2 delta=viewUV(i.wpos+bend*min(path,2.6)*.69)-uv;
        delta *= min(1,.022/max(.0001,length(delta)));
        float2 hit=uv+delta;
        float z1=gScenePrepass.SampleLevel(gAirClamp,hit,0).a;
        float dz=max(0,z1-i.info.w);
        hit=uv+delta*saturate(dz/max(.05,min(path,2.6)*cosine));

        float hitZ=gScenePrepass.SampleLevel(gAirClamp,hit,0).a;
        float valid=step(i.info.w+.01,hitZ)*edgeFade(hit)*smoothstep(.04,.25,path);
        float2 sampleUV=lerp(uv,hit,valid);
        behind=gOpaqueScene.SampleLevel(gAirClamp,sampleUV,0).rgb;
        path=lerp(path,clamp((hitZ-i.info.w)/cosine,0,60),valid*.7);
    }
    float sediment=saturate(.79*gWaterParams2.w+.31*max(0,gSurf.y-1));
    float3 ext=gWaterAbsorb.rgb*float3(.75,1,1)+float3(.09,.092,.126)+sediment*.12;
    if (pool) ext=float3(1.92,.68,.56);
    float3 T=exp(-ext*path);
    float3 water=lerp(float3(.010,.078,.114),float3(.024,.235,.218),exp(-max(0,i.info.y)*.49));
    water=lerp(water,float3(.098,.183,.156),sediment*exp(-max(0,i.info.y)*.34));
    if (pool) water=float3(.022,.175,.197);
    float3 body=water*light*2.2;
    float through=pow(saturate(dot(-V,gLightDir.xyz)),4);
    body+=float3(.035,.38,.27)*sun*through*saturate(i.wpos.y-gWaterParams.x)*1.6;
    if (pool) behind+=waterCaustics(q,time)*sun*.24;
    else
    {
        // Light entering the back of a thin crest exits through its face.
        float lip=smoothstep(.015,.32,i.wpos.y-gWaterParams.x)*saturate(path*.76);
        float facing=saturate(dot(N.xz,V.xz)*2.8+.20);
        body+=float3(.028,.37,.30)*(sun+.18*gSky.rgb)*lip*facing;
    }

    float fres;
    float3 env=reflectEnv(N,V,rough,fres);
    float3 R=reflect(-V,N);
    if (dist<56 && fres>.025)
        env=lerp(reflectedScene(i.wpos,R,env,rough),env,smoothstep(32,56,dist));
    if (pool) fres=max(fres,.14);
    float3 c=lerp(behind*T+body*(1-T),env,fres);
    Surface s=makeSurface(N,i.wpos,float3(0,0,0),rough,0,1);
    c+=directLight(s,gLightDir.xyz,sun,1)+evalPunctualLights(s,i.wpos);
    // Residual foam moves along the coast and washes back between crests.
    float2 flow=float2(gShore.y,-gShore.x)*gSurf.z;
    float2 churn=p-flow*time+gShore.xy*(.35*sin(gSurf.x)+.12*time);
    churn += .20*chopNoise(churn*.81-gDrift.xy*.49);
    if (pool) churn=q;
    if (!pool)
    {
        float edge=1-smoothstep(.02,.18,clearance);
        float beach=exp(-max(i.info.y,0)/.56);
        float froth=beach*(.42+.28*sin(gSurf.x+waterShoreDist(p)*.74));
        float caps=smoothstep(.09,.37,1-N.y)*saturate((wind-4)/8);
        foam=max(.74*foam,max(.84*edge,froth)+caps);
        foam+=slick*(.12+.45*saturate(gSurf.y-.75))*saturate(.43+foam);
        if (sceneZ>0) foam=max(foam,.58*(1-smoothstep(.04,.20,path)));
    }
    if (foam>.005)
    {
        float2 bubbles=waterDetail(churn,9,time);
        float2 curl=churn+(.62*bubbles-.31)+grad*.26;
        float2 fine=waterDetail(curl,2.65,time*1.6);
        float patch=frothNoise(curl*3.8-fine*.72);
        float holes=frothNoise(curl*12.5+fine*1.4-time*.37);
        float specks=frothNoise(curl*48+holes*1.6);
        float mask=.44*patch+.25*holes+.15*bubbles.y+.16*specks;
        float density=smoothstep(.56,.68,mask+.38*foam-.15);
        float lace=1-smoothstep(.014,.065,abs(holes-.54));
        float frosted=saturate(foam)*(.065+.91*density+lace*.18);
        float3 foamCol=(gSky.rgb*.69+sun*.67)*(.76+.48*specks);
        c=lerp(c,foamCol,saturate(frosted*gWaterAbsorb.w));
    }
    // The transmitted light already contains the scene behind the surface.
    return float4(applyFog(c,i.wpos),pool ? 1 : smoothstep(.002,.055,clearance));
}
