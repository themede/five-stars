// Fullscreen sky gradient. No vertex buffer - the triangle is generated from SV_VertexID.
#include "common.hlsli"

struct VSOut
{
    float4 clip : SV_POSITION;
    float2 ndc  : TEXCOORD0;
};

VSOut VSMain(uint vid : SV_VertexID)
{
    VSOut o;
    float2 p = float2((vid << 1) & 2, vid & 2);   // (0,0) (2,0) (0,2)
    o.ndc  = p * 2.0 - 1.0;
    o.clip = float4(o.ndc, 1.0, 1.0);             // far plane
    return o;
}

float4 PSMain(VSOut i) : SV_Target
{
    float3 dir = normalize(gCamFwd.xyz
                         + gCamRight.xyz * (i.ndc.x * gCamRight.w)
                         + gCamUp.xyz    * (i.ndc.y * gCamUp.w));
    float3 c = skyColour(dir);

    // Fog stands in front of the sky as well as in front of the buildings, or a
    // gap between two towers shows as a hole in it. The air of a clear day is
    // already part of the sky colour, so only what is thicker than that counts.
    float extra = max(gFog.z - 0.0022, 0.0) * exp(-max(gCamPos.y, 0.0) / 85.0);
    c = lerp(c, airLight(dir) + gWet.z * 0.5,
             1.0 - exp(-extra * 85.0 / max(dir.y, 0.03)));

    // From under the surface there is no sky, only the far water: the mesh
    // covers most of the view, and this is what fills in past its edge.
    if (gWaterParams.z > 0.001)
    {
        float3 deep = gWaterTint.rgb * (gLightColor.rgb * 0.75 + gSky.rgb * 0.55);
        c = lerp(c, deep, saturate(gWaterParams.z));
    }
    return float4(c, 1.0);
}
