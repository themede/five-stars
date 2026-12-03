// =============================================================================
//  devui.hlsl - the developer overlay.
//
//  Two dimensional, in PIXELS, drawn straight onto the back buffer after the
//  HDR chain has already tone mapped and encoded it. That is on purpose: the
//  panel is not part of the scene, so it must not be exposed, bloomed, blurred
//  by the depth of field or smeared by TAA. Its colours are display sRGB and
//  they land in the frame unchanged.
//
//  Everything - solid rectangles and text alike - comes through one texture.
//  The glyph atlas has a block of pure white in its last rows, and a rectangle
//  is simply a quad whose UVs point at that block, so the whole overlay is one
//  draw call with one state setup.
// =============================================================================

cbuffer UIConstants : register(b0) {
    float4 gScreen;      // xy = viewport size in pixels
};

Texture2D    gAtlas : register(t0);
SamplerState gSamp  : register(s0);

struct VSIn {
    float2 pos : POSITION;     // pixels, origin top left
    float2 uv  : TEXCOORD0;
    float4 col : COLOR0;
};

struct VSOut {
    float4 pos : SV_Position;
    float2 uv  : TEXCOORD0;
    float4 col : COLOR0;
};

VSOut VSMain(VSIn i) {
    VSOut o;
    o.pos = float4(i.pos.x / gScreen.x * 2.0 - 1.0,
                   1.0 - i.pos.y / gScreen.y * 2.0,
                   0.0, 1.0);
    o.uv  = i.uv;
    o.col = i.col;
    return o;
}

float4 PSMain(VSOut i) : SV_Target {
    // The atlas holds coverage, not colour: the glyph tints to whatever the
    // vertex asked for, and so does the white block a rectangle samples.
    float a = gAtlas.Sample(gSamp, i.uv).r;
    return float4(i.col.rgb, i.col.a * a);
}
