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
#define PM_NO_RT_LIGHT                       // t6 is the sea bed here
#include "pbr.hlsli"

// Depth prepass geometry: rgb world normal, a view space depth, single sampled.
// Water is deliberately NOT in that prepass - it needs to read what is behind it.
Texture2D gScenePrepass : register(t6);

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

    const float g = gWaterParams2.x;
    // Between two banks the wave keeps the channel's shape and only its height is cut
    // down in the shallows (see Water::localise).
    const bool banks = gShoreC.x > 0.0;
    const float d = banks ? gShore.w + gWaterParams.x : max(depth, 0.02);
    if (k0 * d > 3.0)                           // deep water: nothing happens
    {
        const float hCut = 0.5 * gWaterParams2.y * max(depth, 0.0);
        if (banks && o.amp > 0.62 * hCut)
        {
            o.breaking = saturate((o.amp / max(hCut, 1e-4) - 0.62) * 2.2);
            o.amp = min(o.amp, hCut);
        }
        return o;
    }

    // w^2 = g k tanh(k d), by fixed point from the deep water k.
    float k = k0;
    [unroll] for (int it = 0; it < 4; ++it)
        k = w * w / (g * max(tanh(max(k * d, 1e-4)), 1e-4));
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
    o.amp = min(o.amp, hMax);
    return o;
}

// The surface over the parametric point p. Mirror of Water::sample(), minus the
// inversion: here the grid vertex IS the parameter, so there is nothing to solve.
// How wide one cell of the grid is here. The mesh spacing grows quadratically
// with distance (see MeshBuilder::buildWaterGrid), so the inverse is a square
// root - and this is what decides which waves the mesh can still carry.
float gridCell(float dist)
{
    return max(0.55, gTint.a * sqrt(max(dist, 0.0)));
}

void evalSurface(float2 p, float depth, float cell, out float3 disp, out float3 nrm,
                 out float foam)
{
    disp = float3(p.x, gWaterParams.x, p.y);
    float nx = 0.0, nz = 0.0, fold = 0.0, brk = 0.0, ampSum = 0.0;

    const int count = (int)gWaterParams.w;
    [loop] for (int i = 0; i < count; ++i)
    {
        LocalWave lw = localiseWave(i, depth);
        const float w = gWaveB[i].x, ph = gWaveB[i].y, steep = gWaveB[i].z;

        // Geometric LOD. A wave shorter than a few cells cannot be drawn by
        // this mesh - it aliases into moire instead - so it is faded out. The
        // far sea goes smooth and mirrors the sky, which is what distance
        // actually looks like on water.
        const float lambda = 6.2831853 / max(lw.k, 1e-4);
        const float lod = smoothstep(2.0, 5.0, lambda / cell);
        if (lod <= 0.001) continue;

        const float amp = lw.amp * lod;
        const float theta = lw.k * dot(lw.dir, p) - w * gWaterParams.y + ph;
        const float S = sin(theta), C = cos(theta);
        const float wa = lw.k * amp;

        disp.xz += lw.dir * (steep * amp * C);
        disp.y  += amp * S;
        nx -= lw.dir.x * wa * C;
        nz -= lw.dir.y * wa * C;
        fold += steep * wa * S;
        brk = max(brk, lw.breaking * lod);
        ampSum += lw.amp;
    }

    // Foam is on the CREST, not on the whole wave: white water is the top of a
    // breaker spilling forward, and a trough stays clear right through the surf.
    const float crest = saturate((disp.y - gWaterParams.x) / max(0.55 * ampSum, 0.05));

    // What breaks is the sea, not one component of it: the surf zone is white
    // long before any single wave in it reaches its own limit.
    if (depth > 0.01)
        brk = max(brk, saturate((2.0 * ampSum /
                                 max(gWaterParams2.y * depth, 1e-3) - 0.70) * 2.0));
    brk *= crest;

    // The swash: a broken wave runs up the sand and drains back, one
    // oscillation at the peak period. Capped by the CPU at the land plane.
    if (count > 0 && depth < 2.5)
    {
        const float runUp = gWaterParams2.z;
        const float dist = waterShoreDist(p);
        const float shape = exp(-max(depth, 0.0) / 0.9);
        const float sw = sin(gWaveB[0].x * gWaterParams.y - dist * 0.10 + gWaveB[0].y);
        disp.y += runUp * sw * shape;
        // Only the last metre of water: the sheet running up the sand is thin
        // and white, the water it came from is not.
        brk = max(brk, exp(-max(depth, 0.0) / 0.45) * saturate(0.35 + 0.65 * sw));
    }

    nrm = normalize(float3(nx, 1.0 - fold, nz));
    foam = saturate(brk + saturate((fold - 0.72) * 3.0));
}

VSOut VSMain(VSIn i)
{
    // The grid is built around the origin and moved onto the camera by gWorld.
    float2 p = mul(float4(i.pos, 1.0), gWorld).xz;

    const float bed = waterBed(p);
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
// Everything finer than the grid, as a gradient added to the normal. Three
// scrolling sine waves rather than a texture: no asset, no tiling, and the
// amplitude can follow the wind straight out of the weather constants.
// The sky in the surface. Water is ONE smooth dielectric interface, so it does
// not need the split-sum LUT the rest of the engine shades with: Schlick
// against the prefiltered environment is exact for it, and - unlike the LUT,
// whose low grazing corner is where its resolution runs out - it keeps working
// at the two or three degrees that most of a sea is seen at. Getting that wrong
// is what makes a sea read as tarmac.
float3 reflectEnv(float3 N, float3 V, float rough, out float fres)
{
    const float NoV = saturate(dot(N, V));
    // F0 = 0.02 for water against air, and it goes to one at the horizon.
    fres = 0.02 + 0.98 * pow(1.0 - NoV, 5.0);

    float3 R = reflect(-V, N);
    // A ripple can point the reflection below the horizon, where the captured
    // environment has ground in it. The sea is not standing on that ground, so
    // fold those rays back up instead of reflecting dirt.
    R.y = max(R.y, 0.015);

    const float lod = rough * max(gIblParams.x - 1.0, 0.0);
    return gSpecular.SampleLevel(gIblSamp, normalize(R), lod).rgb * fres * gIblParams.y;
}

float3 rippleNormal(float3 N, float2 p, float t, float strength)
{
    float2 grad = 0.0;
    [unroll] for (int i = 0; i < 3; ++i)
    {
        float fi = (float)i;
        float2 d = normalize(float2(sin(fi * 2.1 + 0.7), cos(fi * 1.7 - 0.3)));
        float f = 3.1 * (1.0 + fi * 1.9);                  // radians per metre
        float ph = dot(p, d) * f + t * (1.3 + fi * 0.9);
        grad += d * (cos(ph) * f);
    }
    N.xz -= grad * strength;
    return normalize(N);
}

float4 PSMain(VSOut i) : SV_Target
{
    // Where the surface has fallen below the sea bed there is simply no water:
    // that is the water line, and it moves with the swash on its own.
    const float clearance = i.wpos.y - i.info.z;
    clip(clearance - 0.002);

    const float3 V = normalize(gCamPos.xyz - i.wpos);
    const bool fromBelow = gWaterParams.z > 0.5;

    float3 N = normalize(i.nrm);

    // Ripple strength follows the wind, and rain flattens nothing - it stipples
    // the surface, which is why the two add rather than blend. Both fade out
    // with distance: a centimetre of relief thirty metres away is smaller than
    // a pixel, and drawing it anyway is how a sea turns into television static.
    const float dist = length(i.wpos - gCamPos.xyz);
    const float detail = exp(-dist / 28.0);
    const float wind = length(gWind.xyz);
    const float rip = (0.0035 * (0.35 + saturate(wind / 12.0)) +
                       0.0032 * gWaterParams2.w) * detail;
    N = rippleNormal(N, i.wpos.xz, gWaterParams.y, rip);

    // Rain on the sea: discrete expanding rings, not more wind chop. They
    // share the same distance fade as the ripples so a storm far away does
    // not turn the horizon into television static.
    if (gWaterParams2.w > 0.002)
    {
        float2 cp = i.wpos.xz * 1.85;
        float2 cell = floor(cp);
        float h = frac(sin(dot(cell, float2(12.9898, 78.233))) * 43758.5453);
        float phase = frac(gWaterParams.y * 1.55 + h);
        float2 fp = frac(cp) - 0.5;
        float d = length(fp) + 1e-4;
        float ring = sin((d - phase * 0.62) * 38.0) * exp(-d * 8.0) * (1.0 - phase);
        N = normalize(N + float3(fp.x, 0.0, fp.y) / d * ring * 0.42 * gWaterParams2.w * detail);
    }

    // Normal LOD. Far away a whole wave is a few pixels across, and at a
    // grazing angle the Fresnel term swings from 4% to 100% across it - which
    // prints the wave field onto the screen as banding. Flattening the normal
    // with distance is the geometric half of the same argument the roughness
    // ramp below makes: what the surface does below a pixel belongs in the
    // roughness, not in the normal.
    // From underneath it matters far more: the whole surface is seen at a
    // grazing angle at once, and the underside is a mirror, so any relief left
    // in the normal becomes a screen full of interference.
    const float lodRange = fromBelow ? 14.0 : 55.0;
    const float shapeLod = exp(-length(i.wpos.xz - gCamPos.xz) / lodRange);
    N = normalize(lerp(float3(0, 1, 0), N, 0.15 + 0.85 * shapeLod));
    if (fromBelow) N = -N;

    // ---- how much water is in front of what is behind it -------------------
    // The prepass holds the sea bed's view depth; the difference is the length
    // of the path the light took through the water. It clears to zero, which
    // means sky - there the water is as deep as it can be.
    const float sceneZ = gScenePrepass.Load(int3((int2)i.clip.xy, 0)).a;
    float path = (sceneZ > 0.0) ? max(sceneZ - i.info.w, 0.0) : 60.0;
    // At a grazing angle the same water column is much longer than the vertical
    // depth, which is exactly why a lake goes opaque towards the far shore.
    path = min(path, 60.0);

    const float3 ext = gWaterAbsorb.rgb + 0.085;
    const float3 T = exp(-ext * path);
    const float opacity = 1.0 - dot(T, float3(0.30, 0.45, 0.25));

    // ---- the water body ----------------------------------------------------
    // Light that went in, bounced around and came back out: the radiance of a
    // column of water deep enough to see nothing through. How much of it
    // actually reaches the eye is the alpha below - the blend does that mixing,
    // so it must NOT be applied here as well.
    const float ndl = saturate(dot(float3(0, 1, 0), gLightDir.xyz));
    const float3 skyLight = gSky.rgb * 0.55 + gLightColor.rgb * (0.55 * ndl);
    float3 body = gWaterTint.rgb * skyLight * 3.6;

    // Sunlight scattered forward through the crest of a wave: the reason a
    // backlit swell glows green along its top edge.
    const float through = pow(saturate(dot(-V, gLightDir.xyz)), 4.0);
    body += gWaterTint.rgb * gLightColor.rgb * through * saturate(i.wpos.y - gWaterParams.x) * 1.6;

    // ---- reflection and the sun --------------------------------------------
    // Distance roughens the surface, because the ripples it can no longer draw
    // have not gone anywhere - they are still scattering the reflection, only
    // now below the size of a pixel. That is what a roughness IS.
    const float rough = lerp(0.14, gWaterTint.w, detail);
    Surface s = makeSurface(N, i.wpos, float3(0, 0, 0), rough, 0.0, 1.0);
    const float sh = shadowFactor(i.wpos, N, saturate(dot(N, gLightDir.xyz)));

    float fres = 0.02;
    float3 c;
    if (!fromBelow)
    {
        // Above: the sky in the surface, the sun's own glitter path, and the
        // light that came back out of the water underneath it.
        const float3 mirror = reflectEnv(N, V, rough, fres);
        c = body * (1.0 - fres) + mirror;
        c += directLight(s, gLightDir.xyz, gLightColor.rgb, sh);
        c += evalPunctualLights(s, i.wpos);          // lamps on the water at night
    }
    else
    {
        // Below: total internal reflection everywhere except a cone 48.6 deg
        // wide, through which the whole sky is squeezed - Snell's window.
        const float cosV = saturate(dot(N, V));
        const float window = smoothstep(0.62, 0.72, cosV);
        // Water to air, so eta is 1.33: past the critical angle refract()
        // returns nothing, which is total internal reflection saying so.
        const float3 refr = refract(-V, N, 1.33);
        const float3 outDir = (dot(refr, refr) > 0.01) ? normalize(refr) : float3(0, 1, 0);
        const float3 sky = skyColour(outDir);
        const float3 mirror = gWaterTint.rgb * skyLight * 2.2 +
                              gLightColor.rgb * pow(saturate(dot(reflect(-V, N), gLightDir.xyz)), 60.0);
        c = lerp(mirror, sky, window);
        // The underside is a mirror, so the surface reads as solid from here.
        return float4(applyFog(c, i.wpos), 1.0);
    }

    // ---- foam ---------------------------------------------------------------
    // Three sources, and they are all the same white water: breakers from the
    // vertex shader, the swash line where the sheet runs thin, and the wind
    // tearing the top off a steep crest.
    float foam = i.info.x * gWaterAbsorb.w;
    foam = max(foam, saturate(1.0 - clearance / 0.12) * 0.75);    // the thin edge
    // Tear it up: foam is bubbles and streaks, and a smooth band of white is the
    // one thing that reads as paint rather than as water. Two scales of the same
    // pattern, one drifting faster than the other.
    const float grain = waterCaustics(i.wpos.xz * 2.2, gWaterParams.y * 0.7) *
                        (0.45 + 0.55 * waterCaustics(i.wpos.xz * 7.0, gWaterParams.y * 1.6));
    foam = saturate(foam * saturate(0.10 + 1.15 * grain));

    const float3 foamCol = (gSky.rgb * 0.45 + gLightColor.rgb * (0.65 * sh + 0.1)) * 1.15;
    c = lerp(c, foamCol, foam);

    // What reaches the eye: everything the water scattered or reflected, plus
    // whatever is behind it, in the proportion the absorption and the Fresnel
    // decide. At a grazing angle the surface is a mirror and nothing gets
    // through it at all, which is the same `fres` the reflection just used.
    float alpha = saturate(max(max(opacity, foam), fres));
    // ... and the last centimetre of the sheet is transparent, so the water
    // line is a wet edge rather than a cut polygon.
    alpha *= saturate(clearance / 0.05);

    c = applyFog(c, i.wpos);
    return float4(c, alpha);
}
