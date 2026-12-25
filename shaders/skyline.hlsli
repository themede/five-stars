// City facade sheets in tools/skyline/Surfaces.cs. The source texture is
// viewed from outdoors. U and V are both reversed in the facade mesh.
#ifndef PM_SKYLINE_HLSLI
#define PM_SKYLINE_HLSLI

bool skylineActive() {return (((int)gSurface.w>>12)&15)==6;}
int skylineCell(float3 data) {
    int code=(int)round(data.z*16);
    if(code==8) return 3; // opaque relief, never a room
    if(code==7) return 0; // unitized curtain wall
    if(code==2) return 1; // residential sash
    if(code==3) return 2; // office
    return code==5 ? 5 : 4; // cafe / retail
}
float2 skylineST(float2 uv,int cell) {
    return (float2(cell%3,cell/3)*1024+40+944*(1-frac(uv)))/float2(3072,2048);
}
float2 skylineGradient(float2 delta) {
    // Limit the footprint to the 40-texel border. The derivatives come
    // from the *unwrapped* panel so varying the room ID costs no sharpness.
    float2 texels=-944*delta;
    return texels*(min(1.,28./max(.001,length(texels)))/float2(3072,2048));
}
float3 applySkyline(float3 n,float3 tangent,float handedness,float2 uv,float3 data,
                    inout float3 base,inout float rough,inout float metal,inout float ao) {
    int cell=skylineCell(data);
    float2 st=skylineST(uv,cell),dx=skylineGradient(ddx(uv)),dy=skylineGradient(ddy(uv));
    base=gSurfAlbedo.SampleGrad(gDetailSamp,st,dx,dy).rgb;
    float3 orm=gSurfOrm.SampleGrad(gDetailSamp,st,dx,dy).rgb;
    ao*=orm.x;
    rough=orm.y;
    metal=orm.z;
    float2 d=gSurfNormal.SampleGrad(gDetailSamp,st,dx,dy).rg*2-1;
    float3 t=normalize(tangent-n*dot(tangent,n));
    return normalize(n*sqrt(saturate(1-dot(d,d)))-t*d.x-cross(n,t)*(handedness*d.y));
}

// Project the reflected sightline back into the local street capture.
// Alpha is radial distance from the probe. Compensate the translation
// between the sample point and the probe, especially on long flat facades.
float3 skylineEnvironment(float3 worldPos,float3 ray,float lod) {
    float3 sky=gSpecular.SampleLevel(gIblSamp,ray,lod).rgb;
    float3 delta=worldPos-gSlice[0].xyz;
    float range=length(delta);
    float weight=gSlice[0].w*(1-smoothstep(55.,128.,range));
    [branch] if (weight<.001) return sky;
    float4 hit=gStreet.SampleLevel(gIblSamp,ray,lod);
    // Keep depth discontinuities at roof lines from shearing a whole bay.
    float depth=clamp(160*hit.a,8.,84.);
    float travel=lerp(depth,30.,smoothstep(5.,24.,range)*.68)+max(0.,-dot(delta,ray));
    float3 offset=delta*(1-.74*smoothstep(7,52,range));
    float3 direction=normalize(ray*travel+offset);
    float4 street=gStreet.SampleLevel(gIblSamp,direction,lod);
    float air=smoothstep(.89,1.,street.a)*smoothstep(-.015,.08,ray.y);
    float3 local=lerp(street.rgb,sky,air);
    return lerp(sky,local,weight);
}

// Reflections stay coherent across adjacent panes. Only the low-amplitude
// bow of each sealed unit and its coating vary at a mullion.
float3 skylineGlass(float3 litSurface,float3 worldPos,float3 n,float3 t,float2 pane,
                    float2 aperture,float4 seed,float kind,float row,float mask,
                    float night,float distanceM,float3 incident,float3 room,
                    float3 irradiance,float lit,float3 coating) {
    [branch] if(mask<.008) return litSurface;
    bool tower=kind>6.5,home=kind<2.5,shop=kind>3.5&&!tower;
    float cosine=saturate(-dot(n,incident));
    float fresnel=pow(1-cosine,4);
    float2 edgeM=min(pane,1-pane)*aperture;
    float edge=min(edgeM.x,edgeM.y);
    float rim=1-smoothstep(.014,.155,edge);
    float2 wall=float2(dot(worldPos,t),worldPos.y);
    float streak=streetNoise(wall*float2(23,.74)+seed.y);
    float damp=saturate(gWet.x);
    float dirt=rim*(.2+.45*streak)+damp*(.17+.25*streak);
    float2 bend=sin(6.283185*pane)*(.0013+.003*seed.x);
    bend+=.0016*(seed.zw-.5);
    float3 ray=normalize(reflect(incident,n)+t*bend.x+cross(n,t)*bend.y);
    float softness=(tower?.26:shop?.46:home?.78:.48)+.98*dirt+smoothstep(24,83,distanceM);
    float3 outside=skylineEnvironment(worldPos,ray,softness);
    float3 filterColor=coating/max(.008,max(coating.x,max(coating.y,coating.z)));
    float3 tint=lerp(1,sqrt(saturate(filterColor)),tower?.84:shop?.3:.45);
    float batch=.61*row+.39*seed.x;
    tint*=lerp(float3(.85,.93,1.02),float3(1.04,1.01,.944),batch);
    float exposure=lerp(.83,1.09,batch);
    float view=(tower?.59:shop?.254:home?.232:.283);
    view=lerp(view,.89,fresnel)*(1-.39*dirt);
    view*=lerp(1.,tower?.65:.74,night);
    float reveal=smoothstep(.008,.09,edge);
    float3 interior=room*irradiance*lerp(.57,1.,reveal);
    if(tower || (!shop&&!home)) {
        float3 fluorescent=lerp(float3(1,.81,.63),float3(.69,.89,1),seed.y);
        interior+=room*fluorescent*lit*(.19+.15*night);
        interior*=lerp(tower?.58:.84,1.,night);
    } else if(shop) {
        interior*=float3(1.15,1.015,.92)*lerp(.76,1.,smoothstep(.03,.41,pane.y));
    } else {
        interior*=lerp(float3(.9,.93,1),float3(1.14,.99,.88),seed.y);
    }
    // Soft shoulder for luminous signs. Retain their hue behind the glass.
    float peak=max(outside.r,max(outside.g,outside.b));
    outside/=1+max(0.,peak-.46)*(tower?.13:.46);
    float3 clearGlass=outside*tint*exposure*view;
    clearGlass+=interior*max(0.,1-.86*view)*smoothstep(.035,.31,cosine);
    clearGlass+=litSurface*(tower?.115:.16);
    clearGlass+=dirt*float3(.034,.041,.039)*(1-.74*night);
    clearGlass*=lerp(.82,1.,reveal);
    return lerp(litSurface,clearGlass,mask);
}
#endif
