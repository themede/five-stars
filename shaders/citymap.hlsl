// =============================================================================
//  citymap.hlsl - the city as a model on a table: the big map (CityMapView.cpp).
//
//  The far meshes of the district in a handful of plain colours, one sun, one
//  shadow map, and hollows darkened from the depth. No scans, no weather and none
//  of the scene's constants: what a map says has to look the same at any hour.
//
//  Colours come in linear; PSCompose encodes them for the back buffer.
// =============================================================================
cbuffer MapView : register(b9) {
    row_major float4x4 gViewProj;
    row_major float4x4 gLight;
    float4 gEye;        // xyz, w = metres from the eye to what it looks at
    float4 gFwd;        // xyz, w = tan(fov/2)
    float4 gSun;        // xyz towards the sun, w = shadow texel in uv
    float4 gScreen;     // size, 1/size
    float4 gHaze;       // rgb linear, w = near plane
    float4 gMore;       // samples a pixel
};
cbuffer MapThing : register(b11) {
    float4 gWall;       // rgb, w = how much of the vertex colour's lightness is kept
    float4 gRoof;       // rgb, w = 1: walls darken towards the street, 2: window glass
};
Texture2D<float>       gShadow : register(t10);
Texture2DMS<float4>    gScene  : register(t11);     // rgb linear
Texture2DMS<float>     gDepth  : register(t12);
Texture2D<float2>      gReveal : register(t13);     // how much to see through, and that times the depth of what is to be seen
SamplerComparisonState gCmp    : register(s4);

struct VSIn  { float3 pos : POSITION; float3 nrm : NORMAL; float3 col : COLOR0; };
struct VSOut { float4 pos : SV_Position; float3 world : TEXCOORD0; float3 nrm : TEXCOORD1; float3 col : TEXCOORD2; };

VSOut VSMain(VSIn i) {
    VSOut o;
    o.pos = mul(float4(i.pos, 1), gViewProj);
    o.world = i.pos; o.nrm = i.nrm; o.col = i.col;
    return o;
}

float sunlit(float3 p, float3 n) {
    float4 l = mul(float4(p + n * 0.6, 1), gLight);
    float2 uv = l.xy * float2(0.5, -0.5) + 0.5;
    if (any(uv < 0.002) || any(uv > 0.998)) return 1;
    float s = 0;
    for (int y = -2; y <= 2; ++y)
        for (int x = -2; x <= 2; ++x)
            s += gShadow.SampleCmpLevelZero(gCmp, uv + float2(x, y) * gSun.w * 1.1, l.z - 0.0006);
    float2 rim = min(uv, 1 - uv);
    return lerp(1, s / 25.0, saturate(min(rim.x, rim.y) * 20));
}

float4 paint(VSOut i) {
    float3 n = normalize(i.nrm);
    float up = smoothstep(0.55, 0.8, n.y);
    float3 c = lerp(gWall.rgb, gRoof.rgb, up);
    float light = dot(i.col, float3(0.3, 0.5, 0.2));
    c *= lerp(1, clamp(0.72 + light * 0.9, 0.7, 1.35), gWall.w);
    // A breath of the wall's own hue: one house from the next.
    c *= lerp(1, clamp(i.col / max(light, 0.02), 0.6, 1.5), 0.5 * gWall.w * (1 - up));
    if (gRoof.w > 0) c *= lerp(lerp(0.62, 1.0, smoothstep(0, 26, i.world.y)), 1, up);
    float sun = saturate(dot(n, gSun.xyz)) * sunlit(i.world, n);
    float3 sky = lerp(float3(0.30, 0.31, 0.36), float3(0.50, 0.58, 0.74), n.y * 0.5 + 0.5);
    c *= sky + sun * float3(1.18, 1.05, 0.86);
    float depth = dot(i.world - gEye.xyz, gFwd.xyz);
    // Panes sink into the wall with distance, before they turn into a shimmer.
    if (gRoof.w > 1.5) clip(1 - smoothstep(700, 1300, depth) - frac(dot(floor(i.pos.xy), float2(0.7548, 0.5698))));
    c = lerp(c, gHaze.rgb, 0.92 * smoothstep(2.2, 7.0, depth / gEye.w));
    return float4(c, 1);
}

float4 PSMain(VSOut i) : SV_Target { return paint(i); }

// The same, with what stands before the way or the marker turned to glass: it keeps
// one sample of the pixel, always the same one, so ten houses in a row hide no more
// than one does. The first sample goes free, and the finish reads the depth from it.
float4 PSGlass(VSOut i, out uint cover : SV_Coverage) : SV_Target {
    float2 r = gReveal.Load(int3(i.pos.xy, 0));
    float depth = dot(i.world - gEye.xyz, gFwd.xyz), clear = 0;
    if (r.x > 0.01) clear = saturate(r.x) * smoothstep(2, 5, r.y / r.x - depth - 0.003 * depth);
    float n = gMore.x, wait = frac(52.9829 * frac(dot(floor(i.pos.xy), float2(0.06711056, 0.00583715))));
    uint keep = (uint)clamp(floor(n - (n - 1) * clear + wait * 0.999), 1, n);
    if (clear > 0.99) keep = 1;
    cover = ((1u << keep) - 1u) << ((uint)n - keep);
    return paint(i);
}

// ------------------------------------------------------------ the shadow ---
float4 VSShadow(VSIn i) : SV_Position { return mul(float4(i.pos, 1), gLight); }
void PSShadow() {}

// ---------------------------------------------------------- the finish ---
struct Full { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
Full VSFull(uint id : SV_VertexID) {
    Full o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}
// Metres along the view. The far plane is 9 looks and 3 km out (CityMapView.cpp).
float depthAt(int2 p) {
    float zf = 9 * gEye.w + 3000, d = gDepth.Load(clamp(p, int2(0, 0), int2(gScreen.xy) - 1), 0);
    return gHaze.w * zf / (zf - d * (zf - gHaze.w));
}
float3 viewAt(int2 p) {
    float2 ndc = ((float2(p) + 0.5) * gScreen.zw * 2 - 1) * float2(gScreen.x * gScreen.w, -1) * gFwd.w;
    return float3(ndc, 1) * depthAt(p);
}
float3 encode(float3 c) { return lerp(c * 12.92, 1.055 * pow(max(c, 1e-5), 1 / 2.4) - 0.055, step(0.0031308, c)); }

float4 PSCompose(Full i) : SV_Target {
    int2 p = int2(i.pos.xy);
    uint w, h, count;
    gScene.GetDimensions(w, h, count);
    float3 c = 0;
    for (uint s = 0; s < count; ++s) { float3 k = gScene.Load(p, s).rgb; c += k / (1 + max(k.r, max(k.g, k.b))); }
    c /= count;
    c /= max(1 - max(c.r, max(c.g, c.b)), 1e-3);

    // The normal from whichever neighbour lies on the same face.
    float3 o = viewAt(p);
    float3 r = viewAt(p + int2(1, 0)) - o, l = o - viewAt(p - int2(1, 0));
    float3 d = viewAt(p + int2(0, 1)) - o, u = o - viewAt(p - int2(0, 1));
    float3 dx = abs(r.z) < abs(l.z) ? r : l, dy = abs(d.z) < abs(u.z) ? d : u;
    float3 n = normalize(cross(dx, dy));
    if (n.z > 0) n = -n;
    const float reach = 16.0;                                   // metres
    float px = clamp(reach * 0.5 * gScreen.y / (gFwd.w * o.z), 4, 70);
    float turn = 6.2832 * frac(52.9829 * frac(dot(float2(p), float2(0.06711056, 0.00583715))));
    float dark = 0;
    const int taps = 20;
    for (int k = 0; k < taps; ++k) {
        float a = turn + k * 2.39996, q = sqrt((k + 0.5) / taps) * px;
        float3 v = viewAt(p + int2(round(float2(cos(a), sin(a)) * q))) - o;
        float m = length(v) + 1e-3;
        dark += saturate(dot(v, n) / m - 0.12) * saturate(1 - m / (reach * 1.6));
    }
    c *= 1 - saturate(1.9 * dark / taps) * 0.75;
    // Where a roof stands before something lower, a thin light edge.
    float edge = max(max(-l.z, r.z), max(-u.z, d.z)) / o.z;
    c *= 1 + 0.22 * smoothstep(0.012, 0.05, edge);

    float2 v = i.uv - 0.5;
    c *= 1 - 0.55 * dot(v, v);
    return float4(encode(saturate(c)), 1);
}

// ---------------------------------------- the way, and the marker's light ---
// Drawn over the finished picture; what stands before it lets most of it through.
struct RibIn  { float3 pos : POSITION; float4 col : COLOR0; float2 uv : TEXCOORD0; };
struct RibOut { float4 pos : SV_Position; float4 col : COLOR0; float2 uv : TEXCOORD0; float depth : TEXCOORD1; };
RibOut VSRibbon(RibIn i) {
    RibOut o;
    o.pos = mul(float4(i.pos, 1), gViewProj);
    o.col = i.col; o.uv = i.uv;
    o.depth = dot(i.pos - gEye.xyz, gFwd.xyz);
    return o;
}
// Where to see through: a strip along the way, or a round spot (col.r = 1). Added up,
// so that crossing strips have no seams.
float2 PSReveal(RibOut i) : SV_Target {
    float a = 1 - smoothstep(0.75, 1.0, i.col.r > 0.5 ? length(i.uv) : abs(i.uv.x));
    return float2(a, a * i.depth);
}
float4 PSRibbon(RibOut i) : SV_Target {
    // The strip faces the eye, so half its width may dip into the street.
    float hidden = smoothstep(3, 8, i.depth - depthAt(int2(i.pos.xy)) - 0.012 * i.depth);
    float across = abs(i.uv.x);                                 // 0 the middle, 1 the edge
    float soft = max(fwidth(i.uv.x), 1e-4);
    float a = saturate((1 - across) / soft);
    float3 c = lerp(i.col.rgb, i.col.rgb * float3(0.10, 0.12, 0.20), smoothstep(0.70 - soft, 0.70, across));
    if (i.uv.y >= 0) { a = pow(saturate(1 - across), 1.6) * (1 - i.uv.y); c = i.col.rgb; }    // a column of light
    return float4(c, a * i.col.a * lerp(1, 0.7, hidden));
}
