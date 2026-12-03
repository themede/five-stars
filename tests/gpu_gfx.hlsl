// gpu_gfx.hlsl - shaders for tests/gpu_gfx.cpp.
cbuffer Draw : register(b1) { float4 tint; float4 offset; };
Texture2D    tex  : register(t3);
SamplerState samp : register(s2);

struct VSIn  { float3 pos : POSITION; float2 uv : TEXCOORD0; };
struct VSOut { float4 pos : SV_Position; float2 uv : TEXCOORD0; float4 tint : COLOR; };
// The pixel shader names the same semantics in another order, so the device
// has to link them by name as D3D did.
struct PSIn  { float4 pos : SV_Position; float4 tint : COLOR; float2 uv : TEXCOORD0; };

VSOut VSMain(VSIn i) {
    VSOut o;
    o.pos = float4(i.pos + offset.xyz, 1.0);
    o.uv = i.uv;
    o.tint = tint;
    return o;
}
float4 PSMain(PSIn i) : SV_Target {
    return tex.SampleLevel(samp, i.uv, offset.w) * i.tint;
}
