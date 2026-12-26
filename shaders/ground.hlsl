// Ground plane with a procedural, derivative-antialiased grid.
#include "pbr.hlsli"
#include "interior.hlsli"

struct VSIn
{
    float3 pos : POSITION;
    float3 nrm : NORMAL;
    float3 col : COLOR;
    float2 uv  : TEXCOORD1;   // metres across the surface
    float4 tan : TANGENT;
};

struct VSOut
{
    float4 clip : SV_POSITION;
    float3 wpos : TEXCOORD0;
    float3 nrm  : TEXCOORD1;
    float3 col  : TEXCOORD2;
    float2 uv   : TEXCOORD3;
    float4 tan  : TEXCOORD4;
};

VSOut VSMain(VSIn i)
{
    VSOut o;
    float3 wp = mul(float4(i.pos, 1.0), gWorld).xyz;
    o.wpos = wp;
    o.nrm  = normalize(mul(float4(i.nrm, 0.0), gWorld).xyz);
    o.col  = i.col;

    // The UVs arrive in the mesh's own metres. gWorld carries a scale for the
    // props, so the tangent frame is transformed unnormalised first and its
    // lengths rescale the UVs - otherwise a box stretched to four metres would
    // show detail four times too large.
    float  hand = i.tan.w < 0.0 ? -1.0 : 1.0;
    float3 bL   = cross(i.nrm, i.tan.xyz) * hand;
    float3 tW   = mul(float4(i.tan.xyz, 0.0), gWorld).xyz;
    float3 bW   = mul(float4(bL, 0.0), gWorld).xyz;
    float  su   = max(length(tW), 1e-6);
    float  sv   = max(length(bW), 1e-6);
    // A unique unwrap is not a length and must not be rescaled: the packed
    // tangent is only unit to within a byte, and half a percent of a 2048
    // atlas is ten texels of somebody else's chart.
    o.uv   = gSurface.x < 0.0 ? i.uv : float2(i.uv.x * su, i.uv.y * sv);
    if (((int)gSurface.w & 8) != 0) o.uv = i.uv + 0.5;
    o.tan  = float4(tW / su, hand);
    o.clip = toClip(wp);
    return o;
}

// A car's window: mostly not there. What you see of it is the street it mirrors,
// more the flatter you look along it, and the slight darkening of tinted glass.
float4 carGlass(VSOut i)
{
    float3 V = gCamPos.xyz - i.wpos;
    float dist = length(V);
    V /= max(dist, 1e-4);
    float3 N = normalize(i.nrm);
    if (dot(N, V) < 0.0) N = -N;
    float NoV = saturate(dot(N, V)) + 1e-4;
    float F = 0.080 + 0.92 * pow(1.0 - NoV, 5.0);
    float3 env = streetMirror(i.wpos, reflect(-V, N), 0.3, 0.45) * gIblParams.y;
    float3 L = gLightDir.xyz, H = normalize(V + L);
    float NoL = saturate(dot(N, L));
    float3 sun = 0.0;
    if (NoL > 0.0)
        sun = gLightColor.rgb * min(D_GGX(saturate(dot(N, H)), 0.004) * V_SmithGGXCorrelated(NoV, NoL, 0.004), 400.0)
            * F * NoL * shadowFactor(i.wpos, N, NoL);
    // From the driver's seat the pane all but vanishes.
    float outside = smoothstep(0.9, 2.2, dist);
    const float tint = 0.34;
    float a = max((1.0 - (1.0 - F) * (1.0 - tint)) * lerp(0.12, 1.0, outside), 0.01);
    float3 c = (env * F + float3(0.010, 0.014, 0.013) * gSky.rgb) / (1.0 - (1.0 - F) * (1.0 - tint)) + sun;
    return float4(applyFog(c, i.wpos), a);
}

// Antialiased line mask with period `period` and half-width `width` (world units).
float gridMask(float2 p, float period, float width)
{
    float2 q = abs(frac(p / period - 0.5) - 0.5) * period;
    float2 fw = fwidth(p) + 1e-5;
    float2 m = 1.0 - smoothstep(width - fw, width + fw, q);
    return saturate(max(m.x, m.y));
}

// A double-hung window: a frame, a lower sash and an upper one that stands forward of
// it, some with glazing bars. `q` metres from the lower left corner of the opening.
void sashes(float2 q, float2 size, float2 id, float paint, float dist, float3 side, float3 high,
            inout float3 N, inout float3 base, inout float roughness, inout float metallic, inout float ao)
{
    const float soft = 0.0015 + dist * 0.0007;
    const float fold = size.x > 1.55 ? 2.0 : 1.0;               // a wide opening holds a pair
    const float w = size.x / fold, x = frac(q.x / w) * w;
    const float middle = size.y * 0.5, half2 = q.y > middle ? 1.0 : 0.0;
    // Distance to the nearest wood, each member with its own half width.
    float stile = min(x, w - x) - 0.052, foot = q.y - 0.078, head = size.y - q.y - 0.052, meet = abs(q.y - middle) - 0.024;
    float d = min(min(stile, foot), min(head, meet)), bar = 1.0;
    const float kind = floor(paint) , bars = kind < 3.0 ? 0.0 : kind < 6.0 ? 1.0 : 2.0;
    if (bars > 0.0)
    {
        float gap = w / (bars + 1.0);
        bar = abs(frac(x / gap + 0.5) - 0.5) * gap - 0.011;
        if (kind == 4.0 && half2 < 0.5) bar = 1.0;              // bars in the upper sash only
    }
    const float wood = 1.0 - smoothstep(-soft, soft, min(d, bar));
    // What stands out throws a little shade on the glass and into the corners.
    ao *= lerp(1.0 - 0.45 * exp(-max(d, 0.0) * 34.0), 1.0, wood);
    if (wood <= 0.002) return;
    static const float3 kPaint[8] = { float3(0.030, 0.034, 0.033), float3(0.46, 0.44, 0.39), float3(0.045, 0.030, 0.022), float3(0.36, 0.35, 0.33),
                                      float3(0.025, 0.045, 0.036), float3(0.50, 0.49, 0.46), float3(0.060, 0.022, 0.018), float3(0.40, 0.37, 0.30) };
    float worn = finishFbm(q * float2(9.0, 5.0) + id * 7.3);
    float3 colour = kPaint[(int)clamp(kind, 0.0, 7.0)] * lerp(0.72, 1.10, worn);
    colour = lerp(colour, float3(0.15, 0.115, 0.08), 0.6 * smoothstep(0.70, 0.86, worn + 0.10 * (1.0 - saturate(foot * 9.0 + 0.7))));
    // Rounded arrises: the light slides over them.
    float edge = saturate(1.0 + min(d, bar) / 0.014) * saturate(1.0 - dist / 26.0);
    float3 out2 = stile < min(min(foot, head), meet) || bar < d ? side * (frac(x / w) < 0.5 ? 1.0 : -1.0) : high * (q.y - middle > 0.0 == meet > head ? 1.0 : -1.0);
    N = normalize(lerp(N, normalize(N + out2 * 0.8 * edge), wood));
    base = lerp(base, colour, wood);
    roughness = lerp(roughness, 0.60, wood);
    metallic *= 1.0 - wood;
    ao *= lerp(1.0, q.y < middle ? 0.80 : 0.95, wood);          // the lower sash runs behind the upper
}

float4 PSMain(VSOut i) : SV_Target
{
    if (gMaterial.w >= 4.0) return carGlass(i);
    float3 N = normalize(i.nrm);
    float2 p = i.wpos.xz;

    // distance based fade so the grid does not alias into noise far away
    float dist = distance(gCamPos.xyz, i.wpos);
    float fadeFine  = saturate(1.0 - (dist - 8.0) / 26.0);
    float fadeCoarse = saturate(1.0 - (dist - 35.0) / 90.0);

    float3 base = i.col;
    // RoadsRender marks its own vertices: 100 the road, 200 the paint on it, and 5 more
    // where the road runs along x.
    const bool paint = i.col.z > 150.0, road = i.col.z > 50.0 && !paint;
    if (paint) base = i.col - float3(200.0, 200.0, frac(i.col.z * 0.1) > 0.45 ? 205.0 : 200.0);
    if (road)  base = float3(0.085, 0.088, 0.095);
    const float3 marking = base;

    // The soft patches and the grid are both stand-ins for a surface: they
    // exist so the eye can read motion and scale across an otherwise blank
    // plane. A photographed surface is the thing they were standing in for,
    // so when one is bound they go.
    if (gSurface.z < 0.5)
    {
        float patch = sin(p.x * 0.11) * sin(p.y * 0.13) * 0.5 + 0.5;
        base *= lerp(0.94, 1.06, patch);

        float fine   = gridMask(p, 1.0,  0.010) * fadeFine * 0.35;
        float coarse = gridMask(p, 10.0, 0.030) * fadeCoarse * 0.55;

        float3 lineCol = float3(0.30, 0.36, 0.34);
        base = lerp(base, lineCol, saturate(fine + coarse) * gTint.a);   // gTint.a: 1 = ground, 0 = props
    }
    base *= gTint.rgb;

    // ---- weather ----------------------------------------------------------
    // Rain ripples: a few overlapping cells so a downpour is a stipple, not
    // a grid of identical rings. Puddles take a harder hit - standing water
    // rings further than a damp pavement.
    // Rings need water lying flat: none on a wall, and none on a car, whose drops
    // are drawn by car_rain.hlsl.
    float rainAmt = gMaterial.w >= 2.0 ? 0.0 : saturate(gAtmos.z) * saturate(gWet.x) * fadeFine * saturate(N.y * 5.0 - 4.0);
    // Standing water in the street: the field the tyres and the shoes push about.
    const float street = gMaterial.w >= 2.0 ? 0.0 : streetWaterWeight(i.wpos) * saturate(i.nrm.y * 6.0 - 5.0);
    rainAmt *= 1.0 - street;                   // it has rings of its own, below
    if (rainAmt > 0.002)
    {
        float puddle = puddleMask(i.wpos, N);
        float hit = rainAmt * (0.85 + 1.35 * puddle);
        float2 grad = 0.0;
        [unroll] for (int k = 0; k < 3; ++k)
        {
            float scale = 1.7 + (float)k * 0.85;
            float2 cp = p * scale + float2((float)k * 3.1, (float)k * 1.7);
            float2 cell = floor(cp);
            float h = weatherHash(cell + float2((float)k, 2.3));
            float phase = frac(gCamPos.w * (1.15 + 0.22 * (float)k) + h);
            float2 fp = frac(cp) - 0.5;
            float d = length(fp) + 1e-4;
            float ring = sin((d - phase * 0.58) * 40.0) * exp(-d * 8.5) * (1.0 - phase);
            grad += fp / d * ring;
        }
        N = normalize(N + float3(grad.x, 0.0, grad.y) * 0.16 * hit);
    }

    float roughness = gMaterial.x;
    float metallic  = gMaterial.y;
    float ao        = gMaterial.z;

    // A scanned surface, when one is bound, instead of the procedural detail:
    // both perturb the same normal and modulate the same roughness, and
    // running them together would be photographed gravel with invented gravel
    // on top of it.
    const float2 gx = ddx(i.uv), gy = ddy(i.uv);
    const bool pane = ((int)gSurface.w & 8) != 0 && i.uv.x > 1.5;
    // An office window sits back in the wall. The wall is a plain box, so the
    // recess is worked out here: the ray goes on past the face of the wall and
    // meets either the glass or one of the four sides of the opening.
    const float mark = i.col.z * 16.0;
    const bool sash = pane && mark > 2.15 && mark < 2.55;       // NewYorkRender: a home whose tile has no frame
    [branch] if (sash || (pane && abs(mark - 3.0) < 0.4))
    {
        const float back = (sash ? 0.12 : 0.17) * (1.0 - smoothstep(110.0, 190.0, dist));
        const float2 size = i.col.xy * 16.0;
        float3 side = normalize(i.tan.xyz), high = cross(N, side);
        float3 eye = (i.wpos - gCamPos.xyz) / max(dist, 1e-4);
        float2 slope = float2(dot(eye, side), dot(eye, high)) / max(-dot(eye, N), 0.035);
        float2 at = (frac(i.uv) - 0.5) * size, half2 = size * 0.5;
        float2 reach = (half2 * (step(0.0, slope) * 2.0 - 1.0) - at) / ((step(0.0, slope) * 2.0 - 1.0) * max(abs(slope), 1e-4));
        float t = min(back, min(reach.x, reach.y));
        float2 hit = at + slope * t;
        // The sun gets in through the same opening.
        float ln = dot(gLightDir.xyz, N);
        float2 lit = hit + float2(dot(gLightDir.xyz, side), dot(gLightDir.xyz, high)) / max(ln, 0.03) * t;
        float2 past = abs(lit) - half2;
        float soft = 0.008 + dist * 0.0006;
        gReliefSun = ln > 0.0 ? 1.0 - smoothstep(-soft, soft, max(past.x, past.y)) : 0.0;
        if (t < back - 1e-4)
        {
            // The reveal: rendered masonry, dusty on the sill, sooty under the head.
            bool upright = reach.x < reach.y;
            float3 Ns = upright ? side * (slope.x > 0.0 ? -1.0 : 1.0) : high * (slope.y > 0.0 ? -1.0 : 1.0);
            float2 q = float2(upright ? hit.y : hit.x, t);
            float grain = finishFbm(q * float2(7.0, 23.0) + floor(i.uv) * 3.1);
            float3 c0 = float3(0.205, 0.172, 0.132) * (0.66 + 0.50 * grain);
            if (!upright) c0 *= slope.y > 0.0 ? 0.62 : 1.12 - 0.30 * smoothstep(0.4, 0.7, grain);
            float open = lerp(1.0, 0.45, t / max(back, 1e-3));
            float3 cs = shadeSurface(Ns, i.wpos, c0, 0.88, 0.0, open, i.clip.xy, 0.0);
            return float4(applyFog(cs, i.wpos), 1.0);
        }
        i.uv = floor(i.uv) + clamp(hit / size + 0.5, 0.0005, 0.9995);
        float2 corner = half2 - abs(hit);
        ao *= lerp(0.50, 1.0, smoothstep(0.0, 0.20, min(corner.x, hit.y > 0.0 ? corner.y : 1.0)));
    }

    if (gSurface.z > 0.5 && gSurface.x < 0.0)
    {
        N = applyUniqueSurface(N, i.tan.xyz, i.tan.w, i.uv, base, roughness, metallic, ao);
    }
    else if (gSurface.z > 0.5)
    {
        N = applySurface(N, i.tan.xyz, i.tan.w, i.uv, gx, gy, i.wpos, base, roughness, metallic, ao);
        float crack = 0.0;
        if (road || paint) crack = roadWear(i.wpos, float3(road ? i.col.xy : 0.0, i.col.z), base, roughness, ao);
        if (paint)
        {
            float left = paintLeft(i.wpos) * (1.0 - 0.85 * smoothstep(0.70, 1.0, crack));
            float dirt = finishFbm(i.wpos.xz * 1.3 + 4.0);
            base = lerp(base, marking * lerp(0.90, 0.76, dirt), left);
            roughness = lerp(roughness, 0.66, left);
        }
    }
    else
    {
        // Detail before weather: the wet layer should smooth over the micro
        // relief, not be roughened back up by it.
        N = applyDetail(N, i.tan.xyz, i.tan.w, i.uv,
                        gDetailParams.x, gDetailParams.y, gDetailParams.z, roughness, ao);
    }
    if (sash)
    {
        const float2 size = i.col.xy * 16.0;
        const float3 along = normalize(i.tan.xyz);
        roughness = min(roughness, 0.08);                       // the shop's own frame gives way
        sashes(frac(i.uv) * size, size, floor(i.uv), round((mark - 2.20) / 0.04), dist, along, cross(normalize(i.nrm), along), N, base, roughness, metallic, ao);
    }
    // Glass is smooth in the sash tile. Read its mask before wet weather
    // also smooths the wood, or a downpour will dissolve the window frame.
    float paneMask = 1.0 - smoothstep(.15, .56, roughness);
    applyWeatherSurface(base, roughness, metallic, N, i.wpos);
    [branch] if (street > 0.0)
    {
        float2 sw = streetWater(i.wpos.xz);
        float water = smoothstep(0.5, 2.4, sw.x) * street, stir = sw.y * street;
        float foot = sqrt(max(length(ddx(p)) * length(ddy(p)), 1e-10));
        float2 slope = streetRipples(i.wpos.xz, saturate(gAtmos.z), stir, foot);
        N = normalize(lerp(N, normalize(float3(slope.x, 1.0, slope.y)), water));
        base = lerp(base, float3(0.012, 0.011, 0.009), water * (1.0 - exp(-sw.x * 0.055)));
        churnedWater(base, roughness, i.wpos.xz, stir, max(water, 0.75 * street));
    }

    // The wet street mirroring the sky used to be a hand-written Fresnel over
    // skyColour(). It is not needed any more: a low roughness surface picks the
    // sharp mip of the prefiltered environment, and the Fresnel comes out of
    // the BRDF - correctly, including at grazing angles.
    float polish = 1.0;
    if (gMaterial.w >= 2.0)
    {
        // Lacquer deepens what is under it, and the road throws itself at the
        // sills. The film is laid out on the car, not the world, so it travels.
        base *= 0.40 + 0.56 * base;
        float film = exp(-max(i.wpos.y - landHeight(i.wpos.xz) - 0.10, 0.0) * 3.4)
                   * (0.30 + 0.95 * finishFbm(i.uv * float2(2.3, 5.1) + 7.0));
        film = saturate(film * 0.75) + 0.05;
        base = lerp(base, float3(0.135, 0.122, 0.105), film);
        roughness = lerp(roughness, 0.78, film);
        polish = 1.0 - 0.9 * film;
    }
    float3 c = shadeSurface(N, i.wpos, base, roughness, metallic, ao, i.clip.xy, 0.0);

    if (gMaterial.w >= 2.0) c = clearCoat(c, normalize(i.nrm), i.wpos, ao, i.clip.xy, polish);

    // A leaf is a filter, not a wall: about a third of the sun comes out of the
    // other side, yellower than it went in. The crown shadows itself, so the
    // test is made from the sunward edge of the crown rather than from the leaf,
    // which leaves a tree in a building's shade dark.
    if (((int)gSurface.w & 32) != 0)
    {
        float3 L = gLightDir.xyz;
        float3 V = normalize(gCamPos.xyz - i.wpos);
        float reach = shadowFactor(rtOn(RT_SUN) ? i.wpos : i.wpos + L * 1.1, L, 1.0);
        float through = saturate(-dot(N, L)) * 0.75 + 0.22;
        float glow = 1.0 + 2.2 * pow(saturate(dot(-V, L)), 5.0);
        c += base * float3(1.25, 1.15, 0.45) * gLightColor.rgb
           * (0.130 * through * glow * reach * ao);
    }

    // Emission is added after shading and before fog: a lamp is not lit by the
    // scene, it IS the scene's light, and it still has to sit behind the haze.
    if (pane)
        c = interiorThroughGlass(c, i.wpos, i.nrm, i.tan.xyz, i.uv, i.col,
                                 paneMask, gDetailParams.w, dist, ao);
    else
        c += base * gDetailParams.w;

    c = applyFog(c, i.wpos);
    return float4(c, 1.0);
}

// ---------------------------------------------------------------- vehicles ---
// Car bodies, cabins and wheels: the mesh names its finish in -uv.x
// (cityCar::finishPaint, finishCabin).
float3 vehicleDrops(float3 n, float3 p)
{
    if (gWet.x < .02 || gWet.y > .4) return n;
    float3 axis = abs(mul(n, transpose((float3x3)gWorld)));
    float3 a = axis.x > axis.z ? float3(0,0,1) : float3(1,0,0);
    float3 b = axis.y > max(axis.x,axis.z) ? float3(0,0,1) : float3(0,1,0);
    if (b.z > 0) a = float3(1,0,0);
    float2 uv = float2(dot(p,a),dot(p,b))*float2(87,72);
    float fade = 1-smoothstep(.26,.88,max(fwidth(uv.x),fwidth(uv.y)));
    float2 cell = floor(uv);
    float seed = weatherHash(cell);
    float2 d = frac(uv)-.5 + .48*(float2(weatherHash(cell+13),weatherHash(cell-7))-.5);
    float r = dot(d,d);
    float bead = (1-smoothstep(.012,.074,r)) * smoothstep(.25,.64,seed);
    float3 slope = mul(a*d.x+b*d.y,(float3x3)gWorld);
    return normalize(n + slope * (fade * bead * gWet.x * 1.34));
}

void cabinFinish(int id, float3 p, float3 view, inout float3 n, inout float3 base,
                 inout float rough, inout float metal)
{
    float2 q=float2(p.x+.79*p.z,p.y-.62*p.z);
    float pixel=max(fwidth(q.x),fwidth(q.y));
    float macro=finishNoise(q*56)-.5;
    float grain=(finishNoise(q*362)-.5)*(1-smoothstep(.001,.0038,pixel));
    float grazing=1-saturate(dot(n,view));
    rough=.52;
    metal=0;
    if (id==20) {
        // Tangential cut through a burl with a thin satin lacquer.
        float2 b=q*float2(4,39);
        float ring=b.y+.76*finishNoise(b*.72)+.28*finishNoise(b*2.1);
        float streak=sin(6.283185*ring)+.41*sin(18.85*ring);
        base*=1+.22*streak*(1-smoothstep(.003,.009,pixel))+.32*macro;
        rough=.255+.04*streak;
    } else if (id==22 || id==24) {
        float scratch=(finishNoise(q*float2(18,860))-.5)*(1-smoothstep(.0007,.002,pixel));
        metal=id==22 ? .76 : .08;
        rough=id==22 ? .30+.16*scratch : .171;
        base*=1+.34*scratch;
    } else if (id==19 || id==21 || id==25) {
        // Carbon tows are eight millimetres wide, a thread of cloth less than two.
        float2 twill=float2(q.x+q.y,q.x-q.y)*(id==21 ? 123 : id==25 ? 460 : 690);
        float rib=sin(3.14159*twill.x)*sin(3.14159*twill.y);
        float a=1-smoothstep(.35,.88,max(fwidth(twill.x),fwidth(twill.y)));
        base*=1+(id==21 ? .58 : .40)*rib*a+(id==21 ? .24 : .09)*macro;
        rough=id==21 ? .295+.065*rib*a : .79;
        metal=id==21 ? .23 : 0;
        if (id==25) {
            float2 check=abs(frac(q*18)-.5);
            base*=.54+.35*step(.22,check.x)+.35*step(.22,check.y);
            base+=.037*(1-smoothstep(.02,.044,min(check.x,check.y)));
        }
    } else {
        base*=1+.07*macro+.27*grain;
        rough+=.15*grain;
        if (id==17) {
            base*=.92+.46*grazing+.12*macro;
            rough=.84;
        } else if (id==18) {
            float2 cell=q*184;
            cell.x+=frac(floor(cell.y)*.5);
            float radius=length(frac(cell)-.5);
            float a=1-smoothstep(.29,.80,pixel*184);
            base*=1-.71*a*(1-smoothstep(.095,.24,radius));
        } else if (id==26) {
            float2 diamond=abs(frac(float2(q.x+q.y*.72,q.x-q.y*.72)*14)-.5);
            float seam=min(diamond.x,diamond.y);
            base*=.58+.49*smoothstep(.008,.082,seam);
            rough+=.15*(1-smoothstep(.009,.071,seam));
        } else if (id==23) rough=.665+.12*grain;
        float3 grainAxis=float3(.74,-.54,.37);
        n=normalize(n+(grainAxis-n*dot(n,grainAxis))*(.135*grain+.032*macro));
    }
}

float4 PSVehicle(VSOut i) : SV_Target
{
    float3 n = normalize(i.nrm);
    float3 v = normalize(gCamPos.xyz - i.wpos);
    float3 base = i.col;
    float rough = gMaterial.x, metal = gMaterial.y, ao = gMaterial.z;
    int id = (int)max(0,round(-i.uv.x));
    bool coat = id == 1 || id == 13;
    bool alloy = id == 3 || id == 8 || id == 9;
    bool weave = id == 4;
    bool optic = id == 7;
    bool lens = id == 5 || id == 11 || optic;
    bool trim = id == 6 || id == 12;
    bool roofGlass = id == 14;
    float3 local = mul(i.wpos-gWorld[3].xyz, transpose((float3x3)gWorld));
    float2 section = float2(local.z+local.x*.58,local.y+local.x*.21);
    float ndv = saturate(dot(n,v));
    float grime = 0, stripe = 0;
    bool cabin=id>=16 && id<=26;
    if (cabin)
        cabinFinish(id,local,v,n,base,rough,metal);
    else if (coat)
    {
        base *= gTint.rgb;
        // A coloured base layer under a neutral dielectric clearcoat.
        float grain = finishNoise(section*float2(79,153));
        float streak = finishNoise(section*float2(15,32));
        float2 flakes = section*340;
        float close = 1-smoothstep(.28,.85,max(fwidth(flakes.x),fwidth(flakes.y)));
        float fleck = close*(finishNoise(flakes)-.5);
        float edge = (1-ndv)*(1-ndv);
        base *= .68+.44*edge+.24*fleck;
        base += edge*.021;
        metal = saturate(metal+.076+.20*fleck);
        if (id == 13)
        {
            // Twin satin bands share the same centre line across hood, roof and lid.
            float x = abs(local.x);
            float aa = max(.0007, fwidth(x));
            stripe = 1 - smoothstep(.153-aa, .153+aa, abs(x-.173));
            float pin = 1-smoothstep(.005-aa, .005+aa, abs(x-.345));
            stripe = max(stripe,pin);
            base = lerp(base,float3(.023,.028,.034),stripe);
        }
        // The lower return is shaded even with the sun overhead.
        float h = i.uv.y;
        float road = 1-smoothstep(.13,.58,h+.085*streak);
        grime = road * (.042+.11*grain);
        ao *= 1-.28*road;
        base = lerp(base,float3(.14,.125,.108),grime);
        rough = clamp(rough-.041 + .022*(grain-.5) + .44*grime + .17*stripe,.095,.9);
        n = vehicleDrops(n,local);
    }
    else if (weave)
    {
        // Alternating directions of a twill weave, filtered below pixel size.
        float2 p = float2(local.x + local.y*.74, local.z - local.y*.67)*146;
        float2 tile = float2(p.x+p.y, p.x-p.y);
        float fade = 1-smoothstep(.29,.86,max(fwidth(tile.x), fwidth(tile.y)));
        float rib = sin(tile.x*3.141593)*sin(3.141593*tile.y);
        base *= 1 + .38*rib*fade;
        rough = .263 + .053*fade*rib;
        metal = .25;
    }
    else if (roofGlass)
    {
        rough = .126;
        metal = .06;
        n = vehicleDrops(n,local);
    }
    else if (id == 15)
    {
        // Recessed intake beds receive little indirect or specular light.
        ao *= .35;
        rough = .84;
        metal = 0;
    }
    else if (lens || trim)
    {
        rough = lens ? .108 : .185;
        metal = lens ? .09 : .78;
        if (id == 11)
        {
            // Serrations moulded into a ruby tail-light reflector.
            float row = local.y*127;
            float fade = 1-smoothstep(.23,.8,fwidth(row));
            base *= .94 + .19*fade*cos(row*6.283185);
        }
        if (id == 12) rough = .074;
        if (optic) base *= gTint.rgb * .43;
    }
    else if (alloy)
    {
        float radial = length(local.yz);
        float lathe = radial*(id == 9 ? 530 : 284);
        float fade = 1-smoothstep(.26,.85,fwidth(lathe));
        float grooves = fade*cos(lathe*6.283185);
        rough = (id == 8 ? .195 : id == 9 ? .39 : .285) + grooves*.037;
        metal = id == 8 ? .77 : .58;
        base *= 1 + grooves*.073;
    }
    else if (id == 2 || id == 10)
    {
        rough = id == 10 ? .72 : .48;
        metal = .05;
    }
    else
    {
        if (gSurface.z > .5)
        {
            float3 rubber = base;
            n = applySurface(n, i.tan.xyz, i.tan.w, i.uv, ddx(i.uv), ddy(i.uv), i.wpos, rubber, rough, metal, ao);
            base = lerp(base, rubber, .38);
        }
        // Sidewall lettering bands and the staggered cuts on the shoulders.
        // U is travelled arc length and V is signed distance from tread centre.
        float2 uv = i.uv;
        float cut = uv.x*27 + abs(uv.y)*10 + (uv.y>0 ? .46 : 0);
        float fade = 1-smoothstep(.26,.82,fwidth(cut));
        float land = 1-smoothstep(.086,.132,abs(uv.y));
        float slot = 1-smoothstep(.025,.101,abs(frac(cut)-.5));
        float groove = 1-smoothstep(.0013,.0038,abs(abs(uv.y)-.033));
        float tread = land*max(slot*fade,groove);
        base *= 1-.63*tread;
        rough = max(rough,.67+.2*tread);
    }
    if(!cabin) applyWeatherSurface(base, rough, metal, n, i.wpos);
    float3 c = shadeSurface(n, i.wpos, base, rough, metal, ao, i.clip.xy, 0.0);
    if (coat || alloy || weave || lens || trim || roofGlass)
    {
        float3 r = reflect(-v, n);
        // Widen the reflection where a pixel covers several surface
        // orientations, especially on a rolled fender or narrow chrome edge.
        float spread = max(dot(ddx(n),ddx(n)),dot(ddy(n),ddy(n)));
        float mip = (alloy ? 1.2+rough*4 : .46+rough*4.4) + min(1.35,spread*22);
        float3 env = streetMirror(i.wpos,r,mip,.5)*gIblParams.y;
        float nv = saturate(dot(n,v));
        float film = F_Schlick1(nv, lens ? .081 : .048, .82) * (1 - smoothstep(.27, .65, rough));
        // Preserve the diffuse base when substituting captured specular light.
        float3 sky = gSpecular.SampleLevel(gIblSamp,r,rough*5).rgb*gIblParams.y;
        float3 f0 = lerp(.04,base,metal);
        c = max(c*.67,c + (env-sky)*F_Schlick(nv,f0)*(coat?.34:.48));
        if (coat)
        {
            float weight = (1-.83*stripe)*(1-grime)*saturate(1-gWet.y);
            float3 sun = normalize(gLightDir.xyz+v);
            float glint = pow(saturate(dot(n,sun)),640)*saturate(dot(n,gLightDir.xyz));
            c += glint*weight*.32*gLightColor.rgb*shadowFactor(i.wpos,n,saturate(dot(n,gLightDir.xyz)));
            // Preserve the flake colour at grazing angles under bright signs.
            film *= 1.08*weight;
        }
        if (alloy) film = max(film,id == 8 ? .217 : .086);
        if (id == 12) film = .84;
        if (roofGlass) film = F_Schlick1(nv,.052,.54);
        c = lerp(c,env,saturate(film));
    }
    if (optic)
    {
        // Keep the refractor dark around the bright core, including during
        // braking and at night. Emission is added after external illumination.
        float3 light = i.col*gTint.rgb;
        float axial = .63+.37*ndv;
        c += light*(gDetailParams.w*axial*i.uv.y);
    }
    return float4(applyFog(c, i.wpos), 1);
}
