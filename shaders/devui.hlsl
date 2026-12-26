// =============================================================================
//  devui.hlsl - everything drawn flat on the finished image: the studio panel,
//  the HUD, the minimap.
//
//  Two dimensional, in PIXELS, drawn straight onto the back buffer after the
//  HDR chain has already tone mapped and encoded it. That is on purpose: the
//  panel is not part of the scene, so it must not be exposed, bloomed, blurred
//  by the depth of field or smeared by TAA. Its colours are display sRGB and
//  they land in the frame unchanged.
//
//  Two kinds of quad share one draw call. A glyph samples the atlas. A shape
//  carries its own rounded box - half size, corner radius, stroke, softness -
//  and the coverage comes from the distance to its edge, so a corner is smooth
//  at any DPI, a shadow is the same shape with a wide edge, and none of it
//  needs a texture. shape.x tells them apart: a radius below zero is a glyph.
//
//  A shape may also be glass: shape.w above zero mixes that much of its colour with
//  the picture behind it, blurred by VSBlur / PSBlur below, and the alpha of the
//  colour fades the plate as a whole.
// =============================================================================

cbuffer UIConstants : register(b0) {
    float4 gScreen;      // xy = viewport size in pixels
};

Texture2D    gAtlas  : register(t0);
Texture2D    gScene  : register(t1);     // blurred, a quarter of the size
SamplerState gSamp   : register(s0);
SamplerState gSmooth : register(s1);

struct VSIn {
    float2 pos   : POSITION;     // pixels, origin top left
    float2 uv    : TEXCOORD0;
    float4 col   : COLOR0;
    float4 box   : TEXCOORD1;    // xy = offset from the centre, zw = half size
    float4 shape : TEXCOORD2;    // radius (< 0: glyph), stroke (0: filled), softness, glass
};
struct VSOut {
    float4 pos   : SV_Position;
    float2 uv    : TEXCOORD0;
    float4 col   : COLOR0;
    float4 box   : TEXCOORD1;
    float4 shape : TEXCOORD2;
};

VSOut VSMain(VSIn i) {
    VSOut o;
    o.pos = float4(i.pos.x / gScreen.x * 2.0 - 1.0,
                   1.0 - i.pos.y / gScreen.y * 2.0,
                   0.0, 1.0);
    o.uv    = i.uv;
    o.col   = i.col;
    o.box   = i.box;
    o.shape = i.shape;
    return o;
}

float4 PSMain(VSOut i) : SV_Target {
    // The atlas holds coverage, not colour. Sampled outside the branch: a
    // glyph and a shape can meet inside one 2x2 pixel group.
    float a = gAtlas.SampleLevel(gSamp, i.uv, 0).r;
    float3 rgb = i.col.rgb;
    if (i.shape.w > 0.0) rgb = lerp(gScene.SampleLevel(gSmooth, i.pos.xy / gScreen.xy, 0).rgb, rgb, i.shape.w);
    if (i.shape.x >= 0.0) {
        float r = min(i.shape.x, min(i.box.z, i.box.w));
        float2 q = abs(i.box.xy) - i.box.zw + r;
        float d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
        // A stroke is the band just inside the edge.
        if (i.shape.y > 0.0) d = abs(d + i.shape.y * 0.5) - i.shape.y * 0.5;
        // One pixel of edge for a solid shape, many for a shadow.
        float soft = max(i.shape.z, 1.0);
        a = saturate(0.5 - d / soft);
        if (soft > 1.0) a = a * a * (3.0 - 2.0 * a);
    }
    return float4(rgb, i.col.a * a);
}

// ---- the picture behind the glass ---------------------------------------------
// The same b0, t0 and s0, in passes of their own: gScreen.xy is one step of the
// blur in texture units, gScreen.z says whether it runs along that step or, for
// the first pass, takes a square of taps on the way down to a quarter.
struct BlurOut { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
BlurOut VSBlur(uint id : SV_VertexID) {
    BlurOut o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv.x * 2.0 - 1.0, 1.0 - o.uv.y * 2.0, 0.0, 1.0);
    return o;
}
float4 PSBlur(BlurOut i) : SV_Target {
    float3 sum = 0.0;
    if (gScreen.z < 0.5) {
        for (int y = 0; y < 2; ++y)
            for (int x = 0; x < 2; ++x)
                sum += gAtlas.SampleLevel(gSamp, i.uv + (float2(x, y) * 2.0 - 1.0) * gScreen.xy, 0).rgb;
        return float4(sum * 0.25, 1.0);
    }
    float all = 0.0;
    for (int k = -6; k <= 6; ++k) {
        float w = exp(-0.5 * k * k / 9.0);
        sum += gAtlas.SampleLevel(gSamp, i.uv + gScreen.xy * k, 0).rgb * w;
        all += w;
    }
    return float4(sum / all, 1.0);
}

// ---- a picture behind everything ------------------------------------------------
// The start screen's: it fills the target whatever its shape. gScreen.xy is the part
// of the picture that is seen, w moves that part along, z is how much of it is there.
float4 PSPicture(BlurOut i) : SV_Target {
    float2 uv = (i.uv - 0.5) * gScreen.xy + 0.5 + float2(gScreen.w, 0.0);
    return float4(gAtlas.SampleLevel(gSamp, uv, 0).rgb, gScreen.z);
}
