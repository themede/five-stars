// Matching bay charts are authored by tools/fronts/Surfaces.cs.
#ifndef PM_FRONTS_HLSLI
#define PM_FRONTS_HLSLI
bool blocksActive() { return (((int)gSurface.w>>12)&15)==8; }
bool frontsActive() { return (((int)gSurface.w>>12)&15)==7 || blocksActive(); }
float2 frontsSize() { return float2(3072,blocksActive()?4096:2048); }
float2 frontsST(float3 data) {
    int cell=(int)floor(data.x*8);
    // The second clinker bond is a continuous belt at selected floors.
    if(cell==1 && frac((floor(data.z)+1)*.25)<.01) cell=5;
    float2 local=frac(data.yz*float2(1,-1));
    // Keep the frieze at the podium and every third storey above it.
    // Sixteen courses of offset preserve the phase of the running bond.
    if(cell==0 && local.y<.10 && frac((floor(data.z)+.02)/3)>.1)
        local.y+=.4;
    return (float2(cell%3,cell/3)*1024+40+944*local)/frontsSize();
}
float2 frontsGrad(float2 delta) {
    float2 pixels=delta*float2(944,-944);
    return pixels*(min(1.,28./max(.001,length(pixels)))/frontsSize());
}
float3 frontsTint(float3 data) {
    float firing=frac(data.x*8);
    int cell=(int)floor(data.x*8);
    if(cell==0) return lerp(float3(.79,.595,.52),float3(1.12,1.01,1.04),firing);
    if(cell==2) return lerp(float3(.82,.87,.77),float3(1.26,1.2,1.01),firing);
    if(cell==6) return lerp(float3(.73,.67,.68),float3(1.21,1.03,.94),firing);
    if(cell==7) return lerp(float3(.79,.82,.79),float3(1.18,1.08,.97),firing);
    if(cell==9) return lerp(float3(.92,.87,.77),float3(1.29,1.24,1.19),firing);
    if(cell==10) return lerp(float3(.81,.77,.68),float3(1.,1.08,1.22),firing);
    return lerp(float3(.76,.72,.69),float3(1.19,1.24,1.29),firing);
}
float3 frontsCoat(float3 dye) {
    // Retain local runoff, but do not bake the hue of the old brick a
    // second time into buff brick or painted iron.
    float exposure=dot(dye,float3(.37,.42,.21));
    return lerp(exposure.xxx,dye,.24);
}
float3 applyFronts(float3 n,float3 tangent,float handedness,float3 data,
                   inout float3 base,inout float rough,inout float metal,inout float ao) {
    // Take derivatives before the wrap, including at the belt courses.
    float2 st=frontsST(data),dx=frontsGrad(ddx(data.yz)),dy=frontsGrad(ddy(data.yz));
    base=gSurfAlbedo.SampleGrad(gDetailSamp,st,dx,dy).rgb*frontsTint(data);
    float3 orm=gSurfOrm.SampleGrad(gDetailSamp,st,dx,dy).rgb;
    ao*=orm.x;
    rough=orm.y;
    metal=orm.z;
    // Break repeated firing marks on individual stretchers without
    // jittering the joint lines, soldier headers or carved ornament.
    if(data.x<.25) {
        float2 bond=data.yz*float2(11,-40);
        bond.x+=frac(floor(bond.y)*.5);
        float2 edge=abs(frac(bond)-.5);
        float fill=(1-smoothstep(.41,.48,edge.x))*(1-smoothstep(.33,.48,edge.y));
        float2 size=frontsSize();
        float fade=1-smoothstep(4.,30.,max(length(dx*size),length(dy*size)));
        float kiln=streetHash(floor(bond)+data.x*115);
        base*=1+(kiln-.5)*.49*fill*fade*smoothstep(.19,.23,frac(-data.z));
    }
    float2 d=gSurfNormal.SampleGrad(gDetailSamp,st,dx,dy).rg*2-1;
    float3 t=normalize(tangent-n*dot(tangent,n));
    return normalize(n*sqrt(saturate(1-dot(d,d)))+t*d.x-cross(n,t)*(handedness*d.y));
}
#endif
