// =============================================================================
//  weather.hlsl - rain streaks, snow flakes, hail, dust motes and splash rings.
//  One instance per particle, the quad corners come from SV_VertexID, so the
//  only per-frame traffic is the instance buffer.
//
//  Two things make precipitation read as part of the scene rather than as a
//  screen overlay:
//    * it is LIT. A drop takes its colour from the sky it falls through and
//      from the sun, and it goes dark inside a building's shadow like anything
//      else. Lighting happens per particle, in the vertex shader - a raindrop
//      covers a handful of pixels, so per pixel shading would be pure waste.
//    * it is SOFT. Where a quad meets solid geometry it fades instead of
//      cutting a hard line, using the view depth the prepass already wrote.
// =============================================================================
#include "common.hlsli"

// Depth prepass geometry: rgb world normal, a view space depth, single sampled.
// Bound by Renderer::drawParticles. Read with Load - it is full resolution and
// must not be filtered across silhouettes.
Texture2D gScenePrepass : register(t6);

struct VSIn
{
    float3 pos  : POSITION;     // per instance: world position
    float3 vel  : TEXCOORD0;    // motion vector, already scaled to streak length
    float4 parm : TEXCOORD1;    // x = size, y = alpha, z = kind, w = random
};

struct VSOut
{
    float4 clip : SV_POSITION;
    float2 uv   : TEXCOORD0;    // -1..1 across the quad
    float4 col  : TEXCOORD1;    // radiance + alpha
    float3 kr   : TEXCOORD2;    // x = kind, y = random, z = soft fade metres
    float4 wpz  : TEXCOORD3;    // xyz = world position, w = view space depth
};

// One tap, where shadeSurface() takes twenty four. A drop does not need a
// penumbra - it needs to know whether it is inside the building's shadow, and
// it needs to know that twenty thousand times a frame.
float particleShadow(float3 p)
{
    float viewZ = dot(p - gCamPos.xyz, gCamFwd.xyz);
    if (viewZ > gCascadeSplits.w) return 1.0;

    int c = selectCascade(viewZ);
    float4 lp = mul(float4(p, 1.0), gLightViewProj[c]);
    float3 sp = lp.xyz / lp.w;
    float2 uv = float2(sp.x * 0.5 + 0.5, -sp.y * 0.5 + 0.5);
    if (any(uv < 0.0) || any(uv > 1.0) || sp.z > 1.0) return 1.0;

    float s = gShadowMap.SampleCmpLevelZero(gShadowSamp, float3(uv, (float)c), sp.z - 0.0015);
    return lerp(1.0, s, gLightColor.w);
}

// The hemisphere average of skyColour(), minus the sun disc. A particle is lit
// by the whole sky at once, and a disc term that is sixty times white would
// otherwise make one flake in a thousand detonate.
float3 skyAmbient()
{
    float3 zenith = float3(0.20, 0.40, 0.78);
    float3 c = lerp(gSky.rgb, zenith, 0.35);
    c += gLightColor.rgb * 0.05;                  // skylight scattered from the sun
    c += float3(0.60, 0.65, 0.80) * gWet.z;       // lightning
    return c;
}

// kind: 0 rain, 1 snow, 2 hail, 3 dust, 4 splash ring
VSOut VSMain(VSIn i, uint vid : SV_VertexID)
{
    float2 corner = float2(((vid & 1u) != 0u) ? 1.0 : -1.0,
                           ((vid & 2u) != 0u) ? -1.0 : 1.0);

    float size = i.parm.x;
    float kind = i.parm.z;
    float rnd  = i.parm.w;

    float3 toCam = gCamPos.xyz - i.pos;
    float3 vdir  = normalize(toCam);

    float3 offset;
    // Splash rings (4) and the water engine's foam (7) lie flat on the surface
    // they belong to; everything else is a billboard.
    if ((kind > 3.5 && kind < 4.5) || (kind > 6.5 && kind < 7.5))
    {
        offset = float3(corner.x, 0.0, corner.y) * size;
    }
    else if (kind < 0.5 || (kind > 1.5 && kind < 2.5) || (kind > 4.5 && kind < 5.5))
    {
        // rain / hail - a quad stretched along the motion vector, kept at a
        // constant width by taking the perpendicular in view space
        float len  = length(i.vel);
        float3 axis = (len > 1.0e-5) ? i.vel / len : float3(0.0, -1.0, 0.0);
        float3 side = cross(axis, vdir);
        float sl = length(side);
        side = (sl > 1.0e-4) ? side / sl : gCamRight.xyz;
        offset = axis * (corner.y * (len * 0.5 + size)) + side * (corner.x * size);
    }
    else if (kind>5.5 && kind<6.5)
    {
        // Keep the glint oriented towards the sky as the bubble tumbles.
        float squash=1-.18*saturate((size-.009)*60);
        float tilt=.19*sin(gWaterParams.y*8+rnd*29);
        offset=size*(gCamRight.xyz*(corner.x+tilt*corner.y)+gCamUp.xyz*(corner.y*squash));
    }
    else
    {
        // snow / dust - camera facing, spinning slowly and individually
        float a = rnd * 6.2831853 + gCamPos.w * (0.5 + rnd * 0.9);
        float s = sin(a), c = cos(a);
        float2 r = float2(corner.x * c - corner.y * s, corner.x * s + corner.y * c);
        offset = (gCamRight.xyz * r.x + gCamUp.xyz * r.y) * size;
    }

    float3 wp = i.pos + offset;

    // ---- lighting, once per particle --------------------------------------
    float  sh  = particleShadow(i.pos) * cloudVisibility(i.pos);
    float3 amb = skyAmbient();
    float3 sun = gLightColor.rgb * sh;

    // Water scatters forward far more than back, so rain seen against the sun
    // lights up while the same rain behind the camera stays grey. This one term
    // is most of what makes a downpour look like weather and not like static.
    float back = pow(saturate(-dot(vdir, gLightDir.xyz)), 8.0);

    float3 col;
    float  soft;                                   // metres of fade, 0 = disabled
    if (kind < 0.5)        { col = amb * 0.82 + sun * (0.16 + back * 1.15); soft = 0.55; }
    else if (kind < 1.5)
    {
        // Dry flakes are bright sky-lit discs; wet ones pick up more sun
        // and sit closer to the geometry they are about to land on.
        float wet = saturate((gAtmos.y + 2.0) / 6.0);
        col = amb * lerp(0.95, 0.80, wet) + sun * (lerp(0.30, 0.50, wet) + back * lerp(0.50, 0.85, wet));
        soft = lerp(0.35, 0.22, wet);
    }
    else if (kind < 2.5)   { col = amb * 0.90 + sun * (0.35 + back * 0.60); soft = 0.40; }
    else if (kind < 3.5)   { col = amb * 0.80 + sun * (0.10 + back * 1.60); soft = 0.50; }
    else if (kind < 4.5)   { col = amb * 0.85 + sun * 0.20;                 soft = 0.0;  }
    // ---- the water engine's particles ----
    // Spray is a thrown drop: bright, and brightest against the sun. A bubble
    // is under the water, so it gets no sun to speak of and takes its colour
    // from the water around it. Foam is a wet white sheet lying on the surface.
    else if (kind < 5.5)   { col = amb * 0.90 + sun * (0.55 + back * 1.10); soft = 0.25; }
    else if (kind < 6.5)   {
        float depth=max(0,gWaterParams.x-i.pos.y);
        col=(amb*.81+sun*.43)*exp(-depth*gWaterAbsorb.rgb*.48);
        soft=.10;
    }
    else if (kind < 7.5)   { col = amb * 0.80 + sun * 0.55;                 soft = 0.0;  }
    else {
        float depth=max(0,gWaterParams.x-i.pos.y);
        float3 sand=float3(.64,.49,.30)*exp(-gWaterAbsorb.rgb*depth*.67);
        col=sand*(amb*.82+sun*.31)+amb*float3(.024,.071,.094);
        soft=.19;
    }

    VSOut o;
    o.wpz  = float4(wp, dot(wp - gCamPos.xyz, gCamFwd.xyz));
    o.clip = mul(float4(wp, 1.0), gViewProj);
    o.uv   = corner;
    o.col  = float4(col, i.parm.y);
    o.kr   = float3(kind, rnd, soft);
    return o;
}

float4 PSMain(VSOut i) : SV_Target
{
    float kind = i.kr.x;
    float2 uv = i.uv;
    float r2 = dot(uv, uv);
    float a;

    if (kind < 0.5)
    {
        // rain: soft across the width, tapered at both ends of the streak,
        // with a brighter core so a downpour reads as water and not as fog
        float across = saturate(1.0 - uv.x * uv.x);
        float along  = saturate(1.0 - pow(abs(uv.y), 6.0));
        a = across * across * along * (0.55 + 0.45 * across);
    }
    else if (kind < 1.5)
    {
        // snow: dry flakes hint at arms; wet ones stay as compact blobs
        float wet = saturate((gAtmos.y + 2.0) / 6.0);
        a = saturate(1.0 - r2);
        a = a * a * (0.72 + 0.28 * saturate(1.6 - r2 * 3.2));
        float ang = atan2(uv.y, uv.x);
        float arms = abs(sin(ang * 3.0 + i.kr.y * 6.2831853));
        a *= lerp(lerp(0.70, 1.0, saturate(0.35 + arms * 0.85)), 1.0, wet);
        a *= lerp(1.0, 0.85 + 0.15 * saturate(1.0 - r2 * 2.0), wet);
    }
    else if (kind < 2.5)
    {
        // hail: a harder pellet
        a = smoothstep(1.0, 0.45, sqrt(r2));
    }
    else if (kind < 3.5)
    {
        // dust: barely there
        a = saturate(1.0 - r2);
        a = a * a * a;
    }
    else if (kind < 4.5)
    {
        // splash: expanding ring plus a fading disc - the crown collapsing
        // into the film, not just a hoop
        float r = sqrt(r2);
        float ring = smoothstep(0.28, 0.86, r) * (1.0 - smoothstep(0.86, 1.0, r));
        float disk = saturate(1.0 - r) * saturate(1.0 - r) * 0.40;
        a = ring + disk;
    }
    else if (kind < 5.5)
    {
        // spray: a hard little drop with a soft edge
        a = smoothstep(1.0, 0.25, sqrt(r2));
    }
    else if (kind < 6.5)
    {
        float r = sqrt(r2);
        float2 toward=float2(dot(gLightDir.xyz,gCamRight.xyz),dot(gLightDir.xyz,gCamUp.xyz));
        toward=normalize(toward+float2(.001,.47));
        float2 highlight=uv-toward*.58;
        float glint=exp(-23*dot(highlight,highlight));
        float rim=smoothstep(.48,.86,r)*(1-smoothstep(.86,1,r));
        a=saturate(rim*(.52+.46*abs(dot(uv,toward)))+glint+.068*saturate(1-r));
        i.col.rgb*=1+glint*2.8;
    }
    else if (kind < 7.5)
    {
        // A splash leaves small islands of foam. The noise travels with
        // the expanding patch and the centre opens as the bubbles burst.
        float t = gWaterParams.y*.046+i.kr.y;
        float2 drift = cloudNoise(float3(uv*.26,t))-.5;
        float2 bubbles = cloudNoise(float3(uv*1.18+drift*.42,t+.31));
        float r = length(uv+drift*.36);
        float rim = smoothstep(.06,.37,r)*(1-smoothstep(.49,.89,r));
        float mask = .44*bubbles.x+.27*bubbles.y+.29*(drift.x+.5);
        float lace = 1-smoothstep(.015,.078,abs(bubbles.y-.52));
        a = rim*(.72*smoothstep(.49,.62,mask)+.26*lace)*(1-smoothstep(.78,1,r2));
    }
    else
    {
        float2 plume=cloudNoise(float3(uv*.38,i.kr.y+gWaterParams.y*.057));
        float edge=saturate(1-r2+.41*(plume.y-.5));
        a=edge*edge*(.28+plume.x)*(1-smoothstep(.76,1,r2));
    }

    a *= i.col.a;

    // ---- soft intersection -------------------------------------------------
    // A billboard that crosses the ground would otherwise print the quad's own
    // silhouette onto it. The splash ring is exempt: it lies on the surface by
    // design, and fading it against that surface would erase it.
    float soft = i.kr.z;
    if (soft > 0.0)
    {
        float sceneZ = gScenePrepass.Load(int3((int2)i.clip.xy, 0)).a;
        // The prepass clears to zero, which means sky: nothing to intersect.
        if (sceneZ > 0.0) a *= saturate((sceneZ - i.wpz.w) / soft);
    }

    clip(a - 0.004);

    float3 c = applyFog(i.col.rgb, i.wpz.xyz);
    return float4(c, a);
}
