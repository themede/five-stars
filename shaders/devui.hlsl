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
// =============================================================================

cbuffer UIConstants : register(b0) {
    float4 gScreen;      // xy = viewport size in pixels
};

Texture2D    gAtlas : register(t0);
SamplerState gSamp  : register(s0);

struct VSIn {
    float2 pos   : POSITION;     // pixels, origin top left
    float2 uv    : TEXCOORD0;
    float4 col   : COLOR0;
    float4 box   : TEXCOORD1;    // xy = offset from the centre, zw = half size
    float4 shape : TEXCOORD2;    // radius (< 0: glyph), stroke (0: filled), softness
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
    return float4(i.col.rgb, i.col.a * a);
}
