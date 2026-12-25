// TreeSpecies in TreeSpecies.h. The bark UV follows the length of a limb,
// including during gusts. A second grain scale breaks up the repeated scan.
void treeBark(float2 uv, float3 original, float3 geom, float3 tangent,
              inout float3 color, inout float3 normal, inout float roughness)
{
    int species = (int)-gTree.w;
    float2 p = uv*float2(1,2) + frac(gWorld[3].xz*.317);
    float detail = 1-smoothstep(.006,.04,max(length(ddx(p)),length(ddy(p))));
    float patch = streetNoise(p*float2(7.3,4.7));
    float fine = streetNoise(p*float2(54,32));
    float2 q = p + .043*patch + .013*fine;
    float relief = 1;
    if (species==3) { // Silver birch, pale paper interrupted by dark lenticels
        float cut = streetNoise((p+.003*fine)*float2(13,153));
        float scar = smoothstep(.71,.84,cut)*detail;
        float peel = smoothstep(.64,.83,patch+.16*(fine-.5));
        color = lerp(original,color,.28)*float3(3.05,3.54,4.08);
        color *= 1-.77*scar-.57*peel*(1-scar);
        relief = .21+.46*peel;
    } else if (species==5) { // Flaking, interlocking plates of London plane
        float field = .58*streetNoise(q*4.6)+.33*patch+.09*fine;
        float3 coat = lerp(float3(.57,.48,.29),float3(.31,.32,.19),smoothstep(.37,.39,field));
        coat = lerp(coat,float3(.14,.119,.074),smoothstep(.56,.58,field));
        float flakes = streetNoise(p*float2(20,14)+.24*fine);
        float edge = 1-smoothstep(.004,.029,min(abs(field-.38),abs(field-.57)));
        color = coat*(.68+.24*flakes)*saturate(original.g*6) + .42*color;
        color *= 1-.24*edge*detail;
        relief = .56+.24*edge;
    } else {
        float grain = streetNoise(q*float2(38,3.9));
        float crack = 1-smoothstep(.13,.30,grain+.08*(fine-.5));
        float moss = smoothstep(.65,.90,patch+.16*(fine-.5));
        bool smooth = species==2 || species==7;
        color *= smooth ? float3(1.16,1.14,1.09) : float3(.92,.85,.79);
        color *= (1-.54*crack*detail)*lerp(float3(1,1,1),float3(.75,1.03,.54),moss);
        normal = normalize(normal + tangent*((fine-.5)*.16*detail));
        relief = smooth ? .65 : 1.07;
    }
    normal = normalize(lerp(geom,normal,relief));
    roughness = clamp(roughness+.065*(patch-.5),.53,.97);
}

// Pigmentation uses the luminance of both sides of the scan. The same
// midrib, margins and smaller veins are present on red and golden leaves.
void treeLeaf(float2 uv, float3 tint, inout float3 color, inout float roughness)
{
    int species = (int)gTree.w;
    float along = saturate((779-uv.y*1024)/614);
    float x = abs(frac(uv.x*2)-.5);
    float width = max(fwidth(x),.002);
    float rib = (1-smoothstep(.005,.012+width,x))*saturate(.012/width);
    float variation = saturate((tint.r-.37)*.81);
    float3 dye;
    if (species==2) // Copper maple
        dye = lerp(float3(.94,.052,.083),float3(2.36,.35,.068),variation);
    else if (species==7) { // Ginkgo, fan veins
        float a = atan2(x,.05+along);
        rib = (.5+.5*cos(a*123))*saturate(.027/max(fwidth(a),.001));
        dye = lerp(float3(.71,.96,.10),float3(2.44,1.66,.12),variation);
    }
    else if (species==3) dye = float3(.65,1.32,.20);
    else if (species==4) dye = float3(.54,1.13,.43);
    else if (species==5) dye = float3(.43,.93,.20);
    else if (species==6) dye = float3(.32,.86,.19);
    else if (species==8) dye = float3(.86,1.48,.15);
    else dye = float3(.42,1.13,.135);
    float pigment = gSurface.z>.5 ? dot(color,float3(.22,.72,.06)) : .22;
    color = dye * pigment * (1+.26*rib) * tint;
    roughness = clamp(roughness-.082*along+.04*rib,.44,.86);
}
