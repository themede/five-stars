// The skin, eyes and hair of the people of the street (src/game/StreetPeople.cpp).
// Four heads and two bodies were painted; everybody else is one of them in a tone,
// with a beard, brows, eyes and an age of their own. All the light is skinned.hlsl's.
#define STREET_SKIN 1
cbuffer CBStreet : register(b9)
{
    float4 gsTone;      // rgb the skin in linear light, w how much of the painted contrast stays
    float4 gsHair;      // rgb, w 1 = bald
    float4 gsBeard;     // rgb, w 0 shaven .. 1 as painted
    float4 gsIris;      // rgb, w age 0..1 (from 45 to 85)
    float4 gsFace;      // rgb the mean of the painted face, w 1 = woman
    float4 gsNeck;      // rgb of the painted neck, w how far the hair has gone from the forehead
    float4 gsBody;      // rgb of the painted body, w grey in the brows
    float4 gsLips;      // rgb, w how much of it
};
float gsHash(float2 p) { return frac(sin(dot(p, float2(127.1, 311.7)))*43758.5453); }
float gsNoise(float2 p) { float2 i = floor(p), f = frac(p); f = f*f*(3 - 2*f); return lerp(lerp(gsHash(i), gsHash(i + float2(1,0)), f.x), lerp(gsHash(i + float2(0,1)), gsHash(i + 1), f.x), f.y); }

// p: millimetres in the head (portraitLocal)
void streetFace(float3 p, inout float3 base, inout float rough, inout float ao)
{
    float ax = abs(p.x), front = smoothstep(5, 45, p.z), low = smoothstep(-96, -120, p.y);
    float3 mean = lerp(gsFace.rgb, gsNeck.rgb, saturate(low + (1 - front)*.6));
    float3 r = base/mean; float l = dot(r, float3(.40, .42, .18));
    // The painted throat lies in the shade of a painted jaw: here the lights of the street make that shade.
    float throat = smoothstep(-92, -112, p.y); r = lerp(r, lerp(float3(.97,.95,.94), r, .30), throat*(1 - .5*gsBeard.w*(1 - gsFace.w)));
    if (rough > .69 && p.y > -30) {
        // The painted scalp under the hair: its strands stay, the colour is this one's.
        float strand = saturate(l*9.0); float line_ = smoothstep(1, 0, gsNeck.w*1.0);
        float3 scalpCol = gsHair.rgb*(.55 + .9*strand);
        float bare = max(gsHair.w, gsNeck.w*smoothstep(-20, 40, p.z)*smoothstep(60, 95, p.y + p.z*.25));
        float3 skinCol = gsTone.rgb*(.93 + .10*gsNoise(p.xy*.35) - .05*gsNoise(p.xz*1.7));
        base = lerp(scalpCol, skinCol, bare); rough = lerp(rough, .46, bare*step(.5, bare)); ao = lerp(ao, 1, bare*.6);
        return;
    }
    // What of the paint is hair on a face: far darker than skin, where a beard or a brow grows.
    float zone = front*max(smoothstep(-38, -52, p.y), smoothstep(34, 46, ax)*smoothstep(8, -20, p.y))*smoothstep(-128, -108, p.y);
    zone = max(zone, smoothstep(40, 52, ax)*smoothstep(-20, 10, p.z)*smoothstep(20, -10, p.y)*smoothstep(-125, -108, p.y))*(1 - gsFace.w);
    float lipZone = exp(-pow((p.y + 62)/7.5, 2) - pow(ax/21, 4))*front;
    float dark = saturate((.90 - l)/.50)*(1 - lipZone);
    float beard = dark*zone;
    float3 k = pow(max(r, .02), gsTone.w); float3 smooth_ = pow(max(lerp(lerp(r, lerp(float3(.93,.90,.90), l.xxx, .35), .75*zone*(1 - lipZone)*(1 - gsBeard.w)), float3(.93,.90,.90), saturate(beard*1.5)), .02), gsTone.w);
    float3 skinC = gsTone.rgb*smooth_;
    skinC *= lerp(float3(1,1,1), float3(.90,.94,.97), zone*(1 - lipZone)*(1 - gsBeard.w)*.55);      // shaven, not bare
    base = lerp(skinC, gsBeard.rgb*(.6 + 1.6*l), saturate(beard*1.25)*gsBeard.w);
    float brow = saturate((.80 - l)/.40)*exp(-pow((p.y - 21 + .03*ax)/6.0, 2))*smoothstep(11.5, 14.5, p.y)*smoothstep(5, 11, ax)*smoothstep(62, 50, ax)*front;
    base = lerp(base, gsBeard.rgb*(.7 + .9*l), brow*.88);
    if (gsLips.w > 0) base = lerp(base, gsLips.rgb*(.55 + .5*l), gsLips.w*saturate(lipZone*1.35));
    // Age: spots, and folds that the paint of the young has not got.
    float age = gsIris.w; if (age > .02) {
        float spot = smoothstep(.66, .80, gsNoise(p.xy*.16 + 3))*smoothstep(.45, .7, gsNoise(p.xy*.5)); base *= 1 - .22*age*spot;
        float fold = exp(-pow((ax - (19.0 + 15.0*pow(saturate((-36 - p.y)/32), .8)))/1.6, 2))*smoothstep(-32, -40, p.y)*smoothstep(-74, -62, p.y);
        float brows = pow(.5 + .5*sin((p.y + 2.0*sin(p.x*.10))*.84), 6.0)*smoothstep(24, 32, p.y)*smoothstep(62, 50, p.y)*smoothstep(46, 30, ax);
        float2 q = float2(ax - 42, p.y + 2); float foot = pow(.5 + .5*cos(atan2(q.y, q.x)*11), 5.0)*smoothstep(3, 6, q.x)*smoothstep(20, 10, length(q));
        float bag = exp(-pow((p.y + 12 + (ax - 30)*(ax - 30)*-.012)/1.8, 2))*smoothstep(16, 24, ax)*smoothstep(46, 38, ax);
        float f = age*front*saturate(fold*.9 + brows*.55 + foot*.6 + bag*.6); base *= 1 - float3(.30, .38, .42)*f; ao *= 1 - .3*f; }
}
void streetSkin(int raw, float3 p, bool face, inout float3 base, inout float rough, inout float ao)
{
    if (raw == 106) base = gsHair.rgb;
    else if (face) streetFace(p, base, rough, ao);
    else base = gsTone.rgb*pow(max(base/gsBody.rgb, .02), gsTone.w);
}
#include "skinned.hlsl"
