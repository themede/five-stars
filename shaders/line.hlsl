// Debug line renderer (skeleton, IK targets, trajectory).
#include "common.hlsli"

struct VSIn
{
    float3 pos : POSITION;
    float4 col : COLOR;
};

struct VSOut
{
    float4 clip : SV_POSITION;
    float4 col  : TEXCOORD0;
};

VSOut VSMain(VSIn i)
{
    VSOut o;
    o.clip = mul(float4(i.pos, 1.0), gViewProj);
    o.col  = i.col;
    return o;
}

float4 PSMain(VSOut i) : SV_Target
{
    return i.col;
}
