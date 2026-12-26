// The skin, eyes and hair of the people of the street (src/game/StreetPeople.cpp).
// Two bodies hold the finished skin (docs/anatomy/maps.md, D) without a hair on it. Everybody is one of
// them in a tone of their own; brows, stubble, beard, the roots on the scalp and age are laid on here.
#define STREET_SKIN 1
cbuffer CBStreet : register(b9)
{
    float4 gsTone;      // rgb the skin in linear light, w how much of the map's contrast stays
    float4 gsHair;      // rgb, w 1 = bald
    float4 gsBeard;     // rgb of beard and brows, w 0 shaven .. 1 dense
    float4 gsIris;      // rgb, w age 0..1 (from 45 to 85)
    float4 gsMean;      // rgb the mean of the map, w 1 = nothing to shave
    float4 gsBrow;      // x thickness, y height in mm, z a number of one's own, w how far the hair has gone from the forehead
    float4 gsKind;      // x TfBeard
    float4 gsLips;      // rgb, w how much of it
};
float gsHash(float2 p) { return frac(sin(dot(p, float2(127.1, 311.7)))*43758.5453); }
float gsNoise(float2 p) { float2 i = floor(p), f = frac(p); f = f*f*(3 - 2*f); return lerp(lerp(gsHash(i), gsHash(i + float2(1,0)), f.x), lerp(gsHash(i + float2(0,1)), gsHash(i + 1), f.x), f.y); }

// Hairs lying along `way`, about .4 mm apart; from further off their mean.
float gsHairs(float2 p, float2 way, float px)
{
    float2 q = float2(dot(p, float2(-way.y, way.x))*2.3, dot(p, way)*.22);
    return lerp(.62*gsNoise(q) + .38*gsNoise(q*float2(2.1, 1.3) + 17), .5, saturate(px*1.1 - .25));
}
// p: millimetres in the head (portraitLocal), px: how many of them a pixel covers
void streetFace(float3 p, float px, float3 hx, float3 hy, inout float3 N, inout float3 base, inout float rough, inout float ao)
{
    float ax = abs(p.x), front = smoothstep(5, 45, p.z), own = gsBrow.z;
    float3 r = base/gsMean.rgb; float l = dot(r, float3(.40, .42, .18));
    float lipZone = exp(-pow((p.y + 62)/7.5, 2) - pow(ax/21, 4))*front;
    base = gsTone.rgb*pow(max(r, .02), gsTone.w);
    if (gsLips.w > 0) base = lerp(base, gsLips.rgb*(.6 + 1.2*l), gsLips.w*saturate(lipZone*1.35)*smoothstep(.85, .60, l));

    // The roots: hair is thin where it begins and the scalp shows through it.
    float edge = lerp(-62, 61 + 24*gsBrow.w*smoothstep(48, 20, ax) - 5*smoothstep(20, 42, ax), smoothstep(-35, 32, p.z)) + 5*(gsNoise(p.xy*.33 + own) - .5);
    float ear = smoothstep(68, 71, ax)*smoothstep(16, 8, p.y);
    float roots = smoothstep(-1, 9, p.y - edge)*(1 - ear)*(1 - gsHair.w);
    float grain = gsHairs(p.xz + p.y*.4, normalize(float2(.35, 1)), px);
    base = lerp(base, gsHair.rgb*(.55 + .7*grain), roots*lerp(.60, 1, smoothstep(4, 20, p.y - edge))*(.93 + .5*(grain - .5)*smoothstep(26, 8, p.y - edge))); rough = lerp(rough, .68, roots); 

    // Brows: up at the nose, along the bone further out.
    float t = saturate((ax - 9)/43), line_ = 12.6 + gsBrow.y + 4.6*sin(saturate(t*1.15)*2.6) - 4.5*t*t, half_ = lerp(4.9, 1.9, pow(t, 1.5))*gsBrow.x;
    float ang = lerp(1.15, .10, smoothstep(0, .45, t)) - .30*t; float2 way = float2(cos(ang), sin(ang));
    float body = exp(-pow((p.y - line_)/half_, 2)*1.1)*smoothstep(7, 14, ax)*smoothstep(55, 46, ax)*front;
    float brow = smoothstep(.50, .72, body*.74 + .95*(gsHairs(float2(ax, p.y) + own, way, px) - .5) + .10);
    base = lerp(base, gsBeard.rgb*.75, brow*.86); rough = lerp(rough, .6, brow);

    // A beard, or where it was this morning.
    float jaw = smoothstep(-8, -40, p.y + (ax < 48 ? (48 - ax)*.95 : 0)), lip = smoothstep(-40, -48, p.y + .20*ax)*smoothstep(29, 18, ax + .25*(p.y + 52))*lerp(.72, 1, smoothstep(1, 5, ax));
    float zone = max(jaw*smoothstep(-25, 0, p.z), lip*front)*smoothstep(-122, -100, p.y + .25*(p.z - 40))*(1 - smoothstep(.42, .72, lipZone))*(1 - ear)*(1 - gsMean.w);
    if (gsKind.x == 2) zone *= smoothstep(27, 19, ax); 
    float dens = gsBeard.w; if (gsKind.x == 3) { dens *= lip*smoothstep(-60, -54, p.y); }
    float2 at = float2(p.x*.9 - sign(p.x)*p.z*.55, p.y); at.x += 1.6*gsNoise(p.xy*.16 + own);
    float bristle = .72*gsHairs(at*1.5 + own, float2(0, -1), px*1.5) + .28*gsNoise(at*float2(.55, .16) + 5);
    base *= lerp(float3(1,1,1), float3(.86,.90,.94), zone*.6);                       // shaven, not bare
    float beard = smoothstep(.62 - .62*dens, .92 - .55*dens, bristle*lerp(.55, 1, zone) + .25*(zone - 1))*zone*saturate(dens*1.6);
    float clump = gsNoise(at*float2(.42, .13) + own)*.6 + gsNoise(at*float2(.95, .3) + 9)*.4;
    beard *= lerp(1, saturate(.35 + 1.3*clump), .55 + .4*(1 - zone));
    base = lerp(base, gsBeard.rgb*(.45 + .5*bristle + .75*clump), beard*(gsKind.x == 1 ? .55 : .88)); rough = lerp(rough, .86, beard); ao *= 1 - .22*beard*(1 - clump);
    N = normalize(N + hx*((clump - .5)*.9 + (bristle - .5)*.7)*beard - hy*.18*beard);
    // Age: spots, and folds that the paint of the young has not got.
    float age = gsIris.w; if (age > .02) {
        float spot = smoothstep(.66, .80, gsNoise(p.xy*.16 + 3))*smoothstep(.45, .7, gsNoise(p.xy*.5)); base *= 1 - .22*age*spot;
        float fold = exp(-pow((ax - (19.0 + 15.0*pow(saturate((-36 - p.y)/32), .8)))/1.6, 2))*smoothstep(-32, -40, p.y)*smoothstep(-74, -62, p.y);
        float brows = pow(.5 + .5*sin((p.y + 2.0*sin(p.x*.10))*.84), 6.0)*smoothstep(24, 32, p.y)*smoothstep(62, 50, p.y)*smoothstep(46, 30, ax);
        float2 q = float2(ax - 42, p.y + 2); float foot = pow(.5 + .5*cos(atan2(q.y, q.x)*11), 5.0)*smoothstep(3, 6, q.x)*smoothstep(20, 10, length(q));
        float bag = exp(-pow((p.y + 12 + (ax - 30)*(ax - 30)*-.012)/1.8, 2))*smoothstep(16, 24, ax)*smoothstep(46, 38, ax);
        float f = age*front*saturate(fold*.9 + brows*.55 + foot*.6 + bag*.6); base *= 1 - float3(.30, .38, .42)*f; ao *= 1 - .3*f; }
}
void streetSkin(int raw, float3 p, bool face, float3 geo, float3 hx, float3 hy, inout float3 N, inout float3 base, inout float rough, inout float ao)
{
    float px = length(fwidth(p));
    if (raw == 106) { base = gsMean.w < .5 && p.y < -32 && p.z > 8 && abs(p.x) < 62 ? gsBeard.rgb : gsHair.rgb; N = geo; rough = .80; ao = 1; }       // strands have no map of their own
    else if (face) streetFace(p, px, hx, hy, N, base, rough, ao);
    else base = gsTone.rgb*pow(max(base/gsMean.rgb, .02), gsTone.w);
}
#include "skinned.hlsl"
