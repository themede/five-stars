// =============================================================================
//  weather.hlsl - rain, snow flakes, hail, dust motes, landings and thrown water.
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
//
//  Water in the air is thin. A drop two millimetres across, three metres away,
//  covers a third of a pixel: it is drawn a pixel wide and a third as strong,
//  never fatter. That one rule is what keeps rain from turning into sticks.
//
//  Kinds: 0 rain and drips, 1 snow, 2 hail, 3 dust, 4 ring on water,
//  5 6 7 the sea's spray, bubble and foam (world/WaterRender.cpp),
//  8 landing of a drop, 9 thrown water, 10 its mist (world/SplashFx.cpp),
//  11 the rain past the simulated drops, one quad over the whole view,
//  12 smoke and 13 fire (game/CarExhaust.cpp): `vel` is their colour, and their age
//  rides on top of the random number, sixty thirds of a life in the whole part.
// =============================================================================
#include "pbr.hlsli"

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
    nointerpolation float4 ex : TEXCOORD4;  // what the kind needs, see VSMain
};

// Half the height of a pixel, in metres, at a view depth of one metre.
float pixelHalf()
{
    uint w, h;
    gScenePrepass.GetDimensions(w, h);
    return gCamUp.w / max((float)h, 1.0);
}

// What the lamps, signs and headlights put into a drop at p. Water sends light
// on almost straight ahead, so a drop between the eye and the lamp burns and the
// one beside the eye hardly shows. No shadow maps: a drop is not worth a tap.
float3 dropLamps(float3 p, float3 look)
{
    float3 sum = 0.0;
    int n = min((int)gLightCount.x, PM_MAX_LIGHTS);
    for (int i = 0; i < n; ++i)
    {
        float3 toL = gLights[i].posRange.xyz - p;
        float d2 = dot(toL, toL), range = gLights[i].posRange.w;
        if (d2 >= range * range) continue;
        float3 L = toL / sqrt(max(d2, 1e-4));
        float at = distanceAttenuation(d2, range, max(gLights[i].cone.y - 1.0, 0.35));
        if (gLights[i].cone.y > 0.5)
        {
            float t = saturate((dot(-L, gLights[i].dirInner.xyz) - gLights[i].cone.x)
                               / max(gLights[i].dirInner.w - gLights[i].cone.x, 1e-4));
            at *= t * t;
        }
        float mu = saturate(dot(look, L));              // 1 = looking into the lamp
        at *= 0.10 + 0.55 * pow(mu, 6.0);
        sum += gLights[i].color.rgb * (gLights[i].color.w * at);
    }
    return sum;
}

// The sky a drop shows: it is a small lens that turns the whole view upside
// down, so what is seen in it is the sky, whatever stands behind it.
float3 dropSky()
{
    float3 c = lerp(dot(gSky.rgb, float3(0.2126, 0.7152, 0.0722)).xxx, gSky.rgb, 0.6);
    return c * 0.95 + gLightColor.rgb * 0.06 + float3(0.60, 0.65, 0.80) * gWet.z;
}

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

// The droplet k of a landing at age t: metres from where the drop came down,
// x to the right of the camera, y up its screen, z above the ground.
float3 crownAt(int k, float t, float rnd, float scale, float surf)
{
    float a = (float)k * 0.898 + rnd * 37.0 + 0.5 * sin(rnd * 91.0 + k * 2.4);
    float h = frac(rnd * 13.7 + k * 0.618);
    float out0 = (0.20 + 0.42 * h) * scale, up = (0.55 + 0.80 * frac(h * 7.3 + rnd)) * scale;
    if (surf < 0.5)      { out0 *= 1.5; up *= 0.6; }            // dry stone: it bursts flat
    else if (surf > 2.5) { out0 *= 1.7; up *= 0.45; }           // a tin roof: flatter still
    float3 o = float3(cos(a) * out0 * t, up * t - 4.905 * t * t, sin(a) * out0 * t);
    return float3(dot(o, gCamRight.xyz), dot(o, gCamUp.xyz), o.y);
}

VSOut VSMain(VSIn i, uint vid : SV_VertexID)
{
    float2 corner = float2(((vid & 1u) != 0u) ? 1.0 : -1.0,
                           ((vid & 2u) != 0u) ? -1.0 : 1.0);

    float size = i.parm.x;
    float kind = i.parm.z;
    float rnd  = i.parm.w;

    [branch] if (kind > 10.5 && kind < 11.5)
    {
        // The far rain: a quad over the view, in front of everything. The pixel
        // shader asks the prepass what stands nearer.
        VSOut f;
        f.clip = float4(corner, 0.0, 1.0);
        f.uv   = corner;
        f.col  = float4(dropSky(), i.parm.y);
        f.kr   = float3(kind, rnd, 0.0);
        f.wpz  = float4(gCamPos.xyz, 0.0);
        f.ex   = float4(i.vel, size);
        return f;
    }

    float3 toCam = gCamPos.xyz - i.pos;
    float3 vdir  = normalize(toCam);

    float alpha = i.parm.y;
    float4 ex = 0.0;
    float viewZ = max(dot(i.pos - gCamPos.xyz, gCamFwd.xyz), 0.05);
    float px = pixelHalf() * viewZ;                 // half a pixel here, metres

    float3 offset;
    // Splash rings (4) and the water engine's foam (7) lie flat on the surface
    // they belong to; everything else is a billboard.
    if (kind > 11.5)
    {
        float age = floor(rnd) / 63.0;
        rnd = frac(rnd);
        float turn = rnd * 6.2831853 + (rnd - 0.5) * 2.2 * age;
        float s = sin(turn), c = cos(turn);
        offset = (gCamRight.xyz * (corner.x * c - corner.y * s) + gCamUp.xyz * (corner.x * s + corner.y * c)) * size;
        ex = float4(i.vel, age);
    }
    else if (kind > 7.5 && kind < 8.5)
    {
        // A landing. The quad holds the whole throw and stands a little towards
        // the eye, or the street in front of it would hide its nearer half.
        float reach = 0.150 * size * size + 0.012;
        offset = (gCamRight.xyz * corner.x + gCamUp.xyz * corner.y) * reach + vdir * reach;
        ex = float4(i.vel.x, i.vel.y, size, px);
        size = reach;
    }
    else if (kind > 8.5)
    {
        // Thrown water: stretched along its flight. Its age rides on top of the
        // random number, sixteenths of a life in the whole part.
        float len = length(i.vel);
        float3 axis = (len > 1.0e-5) ? i.vel / len : float3(0, 1, 0);
        float3 side = cross(axis, vdir);
        float sl = length(side);
        side = (sl > 0.05) ? side / sl : gCamRight.xyz;
        offset = axis * (corner.y * (len * 0.5 + size)) + side * (corner.x * size);
        ex = float4(floor(rnd) / 15.0, (len * 0.5 + size) / max(size, 1e-4), size, px);
        rnd = frac(rnd);
    }
    else if (kind < 0.5)
    {
        // Rain: as wide as the drop, but never thinner than a pixel. What the
        // width gains the strength gives back.
        float len = length(i.vel);
        float3 axis = (len > 1.0e-5) ? i.vel / len : float3(0.0, -1.0, 0.0);
        float3 side = cross(axis, vdir);
        float sl = length(side);
        side = (sl > 1.0e-4) ? side / sl : gCamRight.xyz;
        float wide = max(size, px * 1.15);
        alpha *= min(1.9 * size / wide, 0.46);
        offset = axis * (corner.y * (len * 0.5 + size)) + side * (corner.x * wide);
    }
    else if ((kind > 3.5 && kind < 4.5) || kind > 6.5)
    {
        offset = float3(corner.x, 0.0, corner.y) * size;
    }
    else if (kind > 1.5 && kind < 2.5)
    {
        // hail - a quad stretched along the motion vector, kept at a
        // constant width by taking the perpendicular in view space
        float len  = length(i.vel);
        float3 axis = (len > 1.0e-5) ? i.vel / len : float3(0.0, -1.0, 0.0);
        float3 side = cross(axis, vdir);
        float sl = length(side);
        side = (sl > 1.0e-4) ? side / sl : gCamRight.xyz;
        offset = axis * (corner.y * (len * 0.5 + size)) + side * (corner.x * size);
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
    float  sh  = particleShadow(i.pos);
    float3 amb = skyAmbient();
    float3 sun = gLightColor.rgb * sh;

    // Water scatters forward far more than back, so rain seen against the sun
    // lights up while the same rain behind the camera stays grey. This one term
    // is most of what makes a downpour look like weather and not like static.
    float back = pow(saturate(-dot(vdir, gLightDir.xyz)), 8.0);

    float3 col;
    float  soft;                                   // metres of fade, 0 = disabled
    if (kind > 12.5)       { col = ex.rgb; soft = 0.04; }
    else if (kind > 11.5)
    {
        // Smoke lets the sun through towards the eye, and every lamp near by shows in it.
        col = ex.rgb * (amb * 0.80 + sun * (0.17 + back * 0.55) + dropLamps(i.pos, -vdir) * 0.75);
        soft = 0.22;
    }
    else if (kind < 0.5 || kind > 7.5 || (kind > 3.5 && kind < 4.5))
    {
        // Water: the sky it shows, the sun through it, and every lamp near by.
        col = dropSky() + sun * (0.05 + back * 1.15);
        if (gFog.w > 0.02 || gLightCount.x > 0.5) col += dropLamps(i.pos, -vdir) * (kind > 8.5 ? 0.7 : 1.0);
        if (kind > 8.5) col *= 0.66;                    // half of what it shows is street
        soft = kind < 0.5 ? 0.30 : kind > 8.5 ? 0.12 : 0.0;
    }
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
    // ---- the water engine's particles ----
    // Spray is a thrown drop: bright, and brightest against the sun. A bubble
    // is under the water, so it gets no sun to speak of and takes its colour
    // from the water around it. Foam is a wet white sheet lying on the surface.
    else if (kind < 5.5)   { col = amb * 0.90 + sun * (0.55 + back * 1.10); soft = 0.25; }
    else if (kind < 6.5)   { col = amb * 0.55 + sun * 0.12;                 soft = 0.10; }
    else                   { col = amb * 0.80 + sun * 0.55;                 soft = 0.0;  }

    VSOut o;
    o.wpz  = float4(wp, dot(wp - gCamPos.xyz, gCamFwd.xyz));
    o.clip = mul(float4(wp, 1.0), gViewProj);
    o.uv   = corner;
    o.col  = float4(col, alpha);
    o.kr   = float3(kind, rnd, soft);
    o.ex   = ex;
    return o;
}

float hash1(float n) { return frac(sin(n * 12.9898) * 43758.5453); }

// Rain past the drops that are simulated: five shells round the eye, each a
// sheet of streaks as fine as its distance makes them. A shell is cut where
// something solid stands nearer, so the rain is behind the lamp post and in
// front of the house. Wind leans the streaks, and drifting bands of more and
// less rain cross them.
float4 farRain(VSOut i)
{
    float3 dir = gCamFwd.xyz + gCamRight.xyz * (i.uv.x * gCamRight.w) + gCamUp.xyz * (i.uv.y * gCamUp.w);
    float sceneZ = gScenePrepass.Load(int3((int2)i.clip.xy, 0)).a;
    if (sceneZ <= 0.0) sceneZ = 1.0e6;
    float flat = max(length(dir.xz), 1e-3);
    float az = atan2(dir.x, dir.z);
    float2 tang = float2(cos(az), -sin(az));
    float pxa = pixelHalf() * 2.0;                      // radians to a pixel, near enough
    float t = gCamPos.w;

    float3 sum = 0.0;
    float through = 1.0;                                // what is left of the picture
    [unroll] for (int l = 0; l < 5; ++l)
    {
        const float R = 11.0 * pow(1.62, (float)l);     // 11, 18, 29, 47, 76 m
        float s = R / flat;                             // also its view depth
        if (s * 0.94 > sceneZ || (i.ex.w > 0.5 && l < 2)) continue;
        float y = dir.y * s;
        float steep = saturate(1.9 - abs(y) / R * 1.5);
        if (steep <= 0.0) continue;

        float fall = 7.4 + 0.5 * (float)l;
        float lean = dot(i.ex.xz, tang) / fall;
        float across = az * R + lean * y;
        float down = y + gCamPos.y * 0.5 + fall * t;

        // Bands: tens of metres wide, going with the wind.
        float band = skyNoise(float2(across * 0.09 - dot(i.ex.xz, tang) * t * 0.05 + l * 9.1, y * 0.05 + t * 0.35));
        band = 0.35 + 1.3 * smoothstep(0.25, 0.85, band);

        // One streak to a cell, two sets of cells to hide the grid.
        float a = 0.0;
        float wide = max(0.0032, pxa * R * 0.62);       // half a streak, metres
        [unroll] for (int k = 0; k < 2; ++k)
        {
            float n = floor(6.2831853 * R / (wide * (k == 0 ? 11.0 : 17.0)));
            float cw = 6.2831853 * R / n;
            float cu = across / cw + 0.5 * k;
            float col = floor(cu);
            float seed = col + 131.0 * l + 977.0 * k;
            float ch = 1.15 + 0.7 * hash1(seed + 3.1);  // metres between drops in a column
            float cv = down * (0.88 + 0.24 * hash1(seed)) / ch + hash1(seed * 1.7) * 40.0;
            float row = floor(cv);
            float here = hash1(seed * 0.731 + row * 7.13);
            float x = (frac(cu) - (0.3 + 0.4 * hash1(row * 3.7 + seed))) * cw;
            float v = (frac(cv) - 0.5) * ch;
            float len = 0.12 + 0.10 * here;
            float st = saturate(1.0 - abs(x) / wide) * saturate((len - abs(v)) / 0.05);
            a += st * (0.45 + 0.55 * here) * step(0.25, here);
        }
        a *= 0.33 * band * steep * i.col.a * saturate((sceneZ - s * 0.94) / 1.5);
        a *= exp(-gFog.z * s * 0.6);

        float3 c = i.col.rgb;
        [branch] if (gFog.w > 0.02 && l < 4 && a > 0.004)
            c += dropLamps(gCamPos.xyz + dir * s, normalize(dir)) * 1.4;
        sum += c * a * through;
        through *= 1.0 - a;
    }
    float a = 1.0 - through;
    clip(a - 0.002);
    return float4(sum / a, a);
}

// A landing: the cup, then droplets on their own arcs, each blurred along its
// way the way a shutter would. On water a column stands up in the middle after
// the cup has gone, and lets go of one drop.
float landing(float2 q, float rnd, float4 ex)
{
    const float t = ex.x, surf = ex.y, scale = ex.z, px = ex.w;
    const float shutter = 0.010;
    float a = 0.0;
    [loop] for (int k = 0; k < 7; ++k)
    {
        float3 p1 = crownAt(k, t, rnd, scale, surf);
        if (p1.z < -0.002) continue;                    // back on the ground
        float3 p0 = crownAt(k, max(t - shutter, 0.0), rnd, scale, surf);
        float2 e = p1.xy - p0.xy, w = q - p0.xy;
        float d = length(w - e * saturate(dot(w, e) / max(dot(e, e), 1e-9)));
        float r = (0.0008 + 0.0011 * frac(rnd * 5.3 + k * 0.37)) * scale;
        float rr = max(r, px * 1.1);
        a += saturate(1.5 - d / rr) * min(r / rr * 1.5, 1.0);
    }
    if (surf < 2.5 && surf > 0.5)
    {
        // The cup: two walls and a rim, open at the top.
        float u = t / 0.055;
        if (u < 1.0)
        {
            float rc = 0.018 * scale * sqrt(u), hc = 0.022 * scale * sin(u * 2.6);
            // Torn along the rim and leaning, never the same twice.
            float x = q.x + q.y * (rnd - 0.5) * 0.5;
            float ragged = 0.55 + 0.75 * skyNoise(float2(x / (0.0055 * scale) + rnd * 57.0, rnd * 19.0));
            float v = q.y / max(hc * ragged, 1e-4);
            float side = abs(x) / max(rc * (0.75 + 0.35 * saturate(v)), 1e-4);
            float body = smoothstep(1.25, 0.80, side) * (0.30 + 0.70 * smoothstep(0.35, 1.0, side));
            a += 0.50 * (1.0 - u) * body * saturate(v * 6.0 + 1.0) * smoothstep(1.1, 0.5, v);
        }
    }
    if (surf > 1.5 && surf < 2.5)
    {
        float u = (t - 0.05) / 0.16;
        if (u > 0.0 && u < 1.0)
        {
            float h = 0.040 * scale * sin(u * 3.14159);
            float wj = max(0.0022 * scale * (1.2 - q.y / max(h, 1e-4)), px);
            a += 0.45 * step(0.0, q.y) * smoothstep(h, h * 0.6, q.y) * saturate(1.3 - abs(q.x) / wj);
            float2 b = q - float2(0.0, h * 1.25);
            a += 0.8 * saturate(1.5 - length(b) / max(0.0026 * scale, px));
        }
    }
    if (surf > 2.5 && surf < 3.5)
        a += 0.10 * saturate(1.0 - length(q) / (0.05 * scale)) * saturate(1.0 - t / 0.12);
    return a;
}

// Thrown water. Young, it is a torn film with holes; then the film is strings,
// then beads. One noise and a rising threshold do all three.
float thrown(float2 uv, float rnd, float4 ex, float mist)
{
    float r2 = dot(uv, uv);
    if (r2 >= 1.0) return 0.0;
    float age = ex.x;
    float2 p = float2(uv.x, uv.y * ex.y) * ex.z;        // metres in the quad
    float2 o = float2(rnd * 71.0, rnd * 37.0);
    if (mist > 0.5)
    {
        float n = skyNoise(uv * 1.6 + o) * 0.6 + skyNoise(uv * 3.7 + o.yx) * 0.4;
        return (1.0 - r2) * (1.0 - r2) * smoothstep(0.15, 0.85, n);
    }
    // Strings along the flight, finer than a finger, never finer than the pixels.
    // The second octave is turned, or value noise shows its squares.
    float grain = 1.0 / max(0.0085, ex.w * 2.6);
    float2 q = float2(p.x * 0.80 + p.y * 0.15, p.y * 0.30 - p.x * 0.24);
    float2 q2 = float2(p.x * 0.71 - p.y * 0.42, p.x * 0.60 + p.y * 0.52) * 2.1;
    float n = skyNoise(q * grain + o) * 0.58 + skyNoise(q2 * grain + o.yx) * 0.42;
    float old = saturate(age * 1.7);
    float cut = lerp(0.44, 0.70, old) + 0.26 * r2;
    float film = smoothstep(cut - 0.16, cut + 0.12, n);     // see-through
    float bead = smoothstep(cut + 0.10, cut + 0.20, n);     // where it is thick
    return film * lerp(0.13, 0.10, old) + bead * lerp(0.26, 0.42, old);
}

float4 PSMain(VSOut i) : SV_Target
{
    float kind = i.kr.x;
    [branch] if (kind > 10.5 && kind < 11.5) return farRain(i);
    float2 uv = i.uv;
    float r2 = dot(uv, uv);
    float a;

    if (kind > 12.5)
    {
        // fire: a hot core that is eaten away from the rim
        float n = skyNoise(uv * 1.7 + i.kr.y * 41.0);
        a = saturate(1.0 - r2 * (0.8 + 0.7 * n));
        a = a * sqrt(a);
    }
    else if (kind > 11.5)
    {
        // smoke: curls, coarser as it grows, and torn before it is gone
        float2 q = uv * 1.35 + float2(i.kr.y * 37.0, i.kr.y * 91.0);
        float n = skyNoise(q) * 0.55 + skyNoise(q * 2.3 + 5.1) * 0.30 + skyNoise(q * 5.1 + 9.7) * 0.15;
        float body = saturate(1.0 - r2);
        a = body * body * (3.0 - 2.0 * body);
        a *= smoothstep(i.ex.w * 0.62 - 0.22, i.ex.w * 0.62 + 0.34, n + body * 0.22);
    }
    else if (kind < 0.5)
    {
        // rain: soft across, and thinning towards both ends of the exposure
        float across = saturate(1.0 - uv.x * uv.x);
        float along  = saturate(1.0 - uv.y * uv.y);
        a = across * sqrt(along);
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
        // ring on water: a crest that thins as it runs out, and a second one
        // inside it. Light catches the far side of a ripple more than the near.
        float r = sqrt(r2);
        float w = max(0.07, fwidth(r) * 1.2);
        a = saturate(1.0 - abs(r - 0.90) / w) + 0.45 * saturate(1.0 - abs(r - 0.58) / w);
        a *= 0.55 + 0.45 * dot(uv, normalize(gCamFwd.xz + 1e-4));
    }
    else if (kind < 5.5)
    {
        // spray: a hard little drop with a soft edge
        a = smoothstep(1.0, 0.25, sqrt(r2));
    }
    else if (kind < 6.5)
    {
        // bubble: seen from inside the water it is a bright rim around nothing
        float r = sqrt(r2);
        a = smoothstep(0.55, 0.95, r) * (1.0 - smoothstep(0.95, 1.0, r)) + 0.12 * (1.0 - r);
    }
    else if (kind > 7.5 && kind < 8.5)
    {
        float2 q = uv * (0.150 * i.ex.z * i.ex.z + 0.012);
        a = saturate(landing(q, i.kr.y, i.ex)) * 0.60;
    }
    else if (kind > 8.5)
    {
        a = thrown(uv, i.kr.y, i.ex, kind > 9.5 ? 1.0 : 0.0);
    }
    else
    {
        // foam: a torn patch, not a disc - the noise is what stops a wake from
        // reading as a string of circles
        float r = sqrt(r2);
        float n = frac(sin(i.kr.y * 91.7 + atan2(uv.y, uv.x) * 3.3) * 43758.5453);
        a = saturate(1.0 - r * (0.75 + 0.35 * n));
        a *= a;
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
