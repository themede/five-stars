// Ground plane with a procedural, derivative-antialiased grid.
#include "pbr.hlsli"
#include "treeSurface.hlsli"
TextureCube gStreet : register(t17);
#include "skyline.hlsli"
#include "fronts.hlsli"
float3 streetReflection(float3 pos, float3 ray, float lod);
#include "interior.hlsli"
// Slot 6 is free during the opaque street pass. The material atlas contains
// linear RGB multipliers and a roughness adjustment, never sRGB colours.
Texture2D gDistrictFinish : register(t6);

struct VSIn
{
    float3 pos : POSITION;
    float3 nrm : NORMAL;
    float3 col : COLOR;
    float2 uv  : TEXCOORD1;   // metres across the surface
    float4 tan : TANGENT;
};

struct VSOut
{
    float4 clip : SV_POSITION;
    float3 wpos : TEXCOORD0;
    float3 nrm  : TEXCOORD1;
    float3 col  : TEXCOORD2;
    float2 uv   : TEXCOORD3;
    float4 tan  : TEXCOORD4;
    float3 finishUV : TEXCOORD5;
};

VSOut VSMain(VSIn i)
{
    VSOut o;
    float3 wp = mul(float4(i.pos, 1.0), gWorld).xyz;
    o.nrm  = normalize(mul(float4(i.nrm, 0.0), gWorld).xyz);
    bendTree(wp,o.nrm,i.pos,i.uv,i.tan);
    anchorSeabed(wp,o.nrm,i.uv);
    o.wpos = wp;
    o.col  = i.col;

    // The UVs arrive in the mesh's own metres. gWorld carries a scale for the
    // props, so the tangent frame is transformed unnormalised first and its
    // lengths rescale the UVs - otherwise a box stretched to four metres would
    // show detail four times too large.
    float  hand = i.tan.w < 0.0 ? -1.0 : 1.0;
    float3 bL   = cross(i.nrm, i.tan.xyz) * hand;
    float3 tW   = mul(float4(i.tan.xyz, 0.0), gWorld).xyz;
    float3 bW   = mul(float4(bL, 0.0), gWorld).xyz;
    float  su   = max(length(tW), 1e-6);
    float  sv   = max(length(bW), 1e-6);
    // A unique unwrap is not a length and must not be rescaled: the packed
    // tangent is only unit to within a byte, and half a percent of a 2048
    // atlas is ten texels of somebody else's chart.
    o.uv   = gSurface.x < 0.0 ? i.uv : float2(i.uv.x * su, i.uv.y * sv);
    if (gTree.w!=0) o.uv = gTree.w>0 ? i.uv : i.uv*float2(length(gWorld[0].xyz),gWorld[1].y);
    if (seabedMesh()) o.uv=i.uv;
    if (((int)gSurface.w & 8) != 0) o.uv = i.uv + 0.5;
    o.finishUV = -1;
    // Tagged details share the city's culled trim batches. Decode their
    // material before both the camera pass and the reflection capture.
    if (i.col.b < -15.) {
        float kind=floor((-i.col.b-15.)*.5);
        o.col.b+=16.+kind*2.;
        o.uv=i.uv;
        o.finishUV=float3(-2,0,kind);
    }
    if (((int)gSurface.w & 1024) != 0 && i.col.r>3.5) {
        // City batches are world-space. Keep the metre-scale scan at its
        // original density, independently of the full facade unwrap.
        float material=floor((i.col.r-4)*.5);
        o.col.r -= 4+2*material;
        o.finishUV = float3(i.uv,material);
        o.uv = float2(dot(wp,tW/su),dot(wp,bW/sv));
    }
    o.tan  = float4(tW / su, hand);
    o.clip = mul(float4(wp, 1.0), gViewProj);
    return o;
}

// Antialiased line mask with period `period` and half-width `width` (world units).
float gridMask(float2 p, float period, float width)
{
    float2 q = abs(frac(p / period - 0.5) - 0.5) * period;
    float2 fw = fwidth(p) + 1e-5;
    float2 m = 1.0 - smoothstep(width - fw, width + fw, q);
    return saturate(max(m.x, m.y));
}

// The paint and the asphalt use the same substrate, including its cracks.
// lane.x is measured from the kerb, with a wheel path either side of each
// lane centre. The slight drift is in world space, so paint wears in register.
void roadFinish(float2 p, float2 lane, float3 pigment, bool painted, float fade,
                inout float3 base, inout float rough)
{
    float broad = streetNoise(p*.62);
    float drift = (streetNoise(p*.19)-.5)*.105;
    float x = abs(frac(lane.x + drift) - .5);
    float path = abs(x-.232);
    float tracks = (1.0-smoothstep(.019,.106,path)) * (.46+.54*broad);
    float grit = streetNoise(p*7.5);
    float rubber = saturate(tracks*(.90+.35*grit))*fade;
    float grey = dot(base,float3(.2126,.7152,.0722));
    base *= (.87 + .45*broad) * (1.0-.41*rubber);
    rough = max(.36, rough - .19*rubber);
    if ((((int)gSurface.w >> 12) & 15)==4) {
        // World-aligned saw cuts and resealed asphalt across the whole block.
        // The paint uses the same substrate, including in intersections.
        float2 metre = p+float2(5.6,2.9);
        float2 period = float2(8.7,10.9);
        float2 region=floor(metre/period);
        float seed=streetHash(region+81.75);
        float2 centre=period*(.32+.36*float2(streetHash(region-23),streetHash(region+9)));
        float2 span=lerp(float2(.62,1.19),float2(2.2,2.73),seed);
        float2 edge=abs(frac(metre/period)*period-centre)-span;
        float dist=max(edge.x,edge.y)+.071*(grit-.5)+.055*(broad-.5);
        float width=.009+max(fwidth(p.x),fwidth(p.y))*.65;
        float visible=smoothstep(.46,.6,seed);
        float patch=visible*(1-smoothstep(-width,width,dist));
        float seal=visible*(1-smoothstep(.012,.026+width,abs(dist)))*saturate(.023/width);
        float aggregate=streetNoise(p*float2(1.6,2.5));
        float wear=streetNoise(p*.097+8.65);
        float3 tint=lerp(float3(.85,.89,.95),float3(1.29,1.22,1.09),wear);
        base*=tint*(1.08+.16*aggregate)*(1-.37*patch-.35*seal);
        rough=clamp(rough-.09*patch-.21*seal,.29,.97);
    }
    if (!painted) return;
    float2 footprint = fwidth(p);
    float near = 1.0 - smoothstep(.014,.052,max(footprint.x,footprint.y));
    float medium = streetNoise(p*24.0);
    float grain = lerp(.5,streetNoise(p*103.0),near);
    // The edge wears back irregularly. A thin band of old paint remains
    // at the boundary between exposed aggregate and the white film.
    float rim = smoothstep(.77,1.01,abs(lane.y)+.17*(grit-.5));
    float chip = .26*grit + .34*medium + .40*grain;
    float wear = .237 + .223*rubber + .195*rim + .096*(.5-broad);
    float mask = smoothstep(wear-.045,wear+.045,chip);
    mask *= smoothstep(.017,.055,grey);
    mask = lerp(.93-.25*rubber,mask,near);
    float chalk = near*(1-smoothstep(.012,.088,abs(chip-wear)));
    float3 paint = pigment * (.55 + .26*grit + .18*grain + .115*chalk) * (1.0-.24*rubber);
    base = lerp(base,paint,mask);
    rough = lerp(rough,.63-.09*rubber+.085*chalk,mask);
}

float4 elevationMap(float2 st, out float lod)
{
    // Eight guard texels around each cell. Do not read a neighbouring cell
    // when a wall thins to only a few pixels in the distance.
    float2 footprint=fwidth(st)*float2(8192,6400);
    lod=log2(max(1,max(footprint.x,footprint.y)));
    return gDistrictFinish.SampleLevel(gDetailSamp,st,min(lod,3));
}

// Painted volume and metre-scale scan share a tangent frame. The roof is a
// bonded membrane, so replace the limestone scan, including its grout normals.
void districtSurface(float3 chart, float2 uv, float3 geo, float3 tangent,
                     inout float3 base, inout float3 normal, inout float roughness, inout float ao)
{
    if (chart.x<0) return;
    float lod;
    float4 coat=elevationMap(chart.xy,lod);
    float weight=1-smoothstep(3.5,6.5,lod);
    float3 dye=lerp(1.0,coat.rgb*2.0,weight);
    if(frontsActive()) dye=frontsCoat(dye);
    int type=(int)round(chart.z);
    float2 scale=fwidth(uv);
    float fine=1-smoothstep(.014,.095,max(scale.x,scale.y));
    float grain=lerp(.5,streetNoise(uv*37.3),fine);
    float pores=streetNoise(uv*6.35);
    float wetness=saturate(gWet.x);
    float response=coat.a-.5;
    float3 n=normalize(geo),B=cross(n,tangent);
    if(type==3) {
        float dust=streetNoise(uv*1.77+.29*pores);
        float chip=streetNoise(uv*124.9+grain);
        float felt=(chip-.5)*(1-smoothstep(.003,.016,max(scale.x,scale.y)));
        float granules=.72+.36*grain+.23*pores+.08*dust+.79*felt;
        float bitumen=1-smoothstep(.32,.73,coat.a);
        base=lerp(float3(.216,.210,.199),float3(.141,.146,.156),bitumen)*granules;
        normal=normalize(n+.158*(tangent*(grain-.5+felt)+B*(pores-.5-felt)));
        ao=.88+.12*pores;
        roughness=.72-.23*bitumen+.13*felt;
    } else if(type==1) {
        // The source tile is 2.40 m square with ten stretchers across and
        // thirty courses. Retain its mortar while varying individual firings.
        float2 cell=uv*float2(10,30)/2.4;
        cell.x+=.5*fmod(abs(floor(cell.y)),2);
        float2 edge=abs(frac(cell)-.5);
        float dist=min((.5-edge.x)*.24,(.5-edge.y)*.08);
        float2 span=uv*float2(18,46);
        float chisels=streetNoise(span+.74*pores);
        float flakes=streetNoise(uv*106+chisels*.75);
        float small=1-smoothstep(.0035,.018,max(scale.x,scale.y));
        float old=smoothstep(.44,.84,.66*chisels+.34*pores);
        float nick=small*smoothstep(.56,.77,.44*grain+.56*flakes)*old;
        float chamfer=dist+.0042*(pores-.5)+.003*(grain-.5)-.006*nick;
        float filterWidth=.0016+max(scale.x,scale.y)*.63;
        float grout=1-smoothstep(.0043-filterWidth,.0043+filterWidth,chamfer);
        float kiln=streetHash(floor(cell));
        float isolated=1-smoothstep(.017,.088,max(scale.x,scale.y));
        float3 fired=lerp(float3(.65,.69,.74),float3(1.27,1.38,1.27),kiln);
        float pits=smoothstep(.68,.89,flakes)*small;
        float scour=streetNoise(uv*float2(10.3,77)+.18*pores);
        float worn=(.32*(grain-.5)+.26*(chisels-.5)+.12*(scour-.5))*fine;
        base*=lerp(1.,fired,isolated)*(1+worn-.51*pits);
        float ash=isolated*smoothstep(.48,.79,streetNoise(uv*1.41)+.24*(flakes-.5));
        base=lerp(base,float3(.162,.138,.111),ash*.24);
        // Raking light catches the lip of a worn stretcher.
        float bevel=isolated*(1-smoothstep(0,.006,abs(chamfer-.0064)));
        float2 side=sign(frac(cell)-.5);
        float3 outward=(.5-edge.x)*3<(.5-edge.y)?tangent*side.x:B*side.y;
        normal=normalize(normal+.24*bevel*outward+small*.12*(tangent*(grain-flakes)+B*(scour-.5)));
        float3 lime=lerp(float3(.187,.154,.125),float3(.449,.399,.325),pores);
        lime*=.79+.42*flakes-.22*nick;
        base=lerp(base,lime,grout*.91*isolated);
        dye=lerp(dye,dot(dye,float3(.38,.44,.18)).xxx,grout*.64*isolated);
        ao*=1-.19*isolated*grout-.21*pits;
        roughness+=.083*isolated*(1-kiln);
    } else if(type==2) {
        // Satin anodized backing behind the vertical fins.
        float stria=streetNoise(uv*float2(79,1.46));
        float patina=streetNoise(uv*float2(4.3,.65)+stria*.093);
        base*=1+.19*(stria-.5)*fine+.16*(pores-.5);
        base=lerp(base,base*float3(.65,1.21,1.12),smoothstep(.53,.89,patina)*fine);
        roughness=lerp(.262,.444,pores);
        normal=normalize(normal+.048*(stria-.5)*fine*tangent);
    } else {
        float cut=streetNoise(uv*float2(2.5,17)+pores);
        float fossil=streetNoise(uv*73.4+cut);
        float shell=smoothstep(.71,.925,fossil)*fine;
        float stratum=streetNoise(uv*float2(2.06,11.7)+pores*.67);
        base*=.89+.18*cut+.25*(grain-.5)+.26*(stratum-.5)*fine;
        base+=float3(.125,.107,.076)*shell;
        normal=normalize(normal+.089*fine*(tangent*(fossil-.5)+B*(cut-.5)));
        float pit=smoothstep(.751,.91,grain)*smoothstep(.39,.68,pores)*fine;
        ao*=1-.397*pit;
        roughness+=pit*.17;
    }
    // Inset joints and repairs have their own shallow relief. Offset by
    // one texel on each axis, falling back to the scan at range.
    if(lod<2.6) {
        float2 dt=float2(1./8192,1./6400);
        float a=gDistrictFinish.SampleLevel(gDetailSamp,chart.xy+float2(dt.x,0),lod).a;
        float b=gDistrictFinish.SampleLevel(gDetailSamp,chart.xy+float2(0,dt.y),lod).a;
        normal=normalize(normal+(tangent*(coat.a-a)+B*(coat.a-b))*
                         (type==3?.79:.286)*(1-smoothstep(1,2.6,lod)));
    }
    float film=wetness*saturate(.64-1.28*response)*weight;
    base*=dye*lerp(1.,float3(.738,.817,.876),film);
    roughness=clamp(roughness+.52*weight*response-.19*film,.071,.985);
}

// Local botanical coordinates stay attached to each individual blade.
// Stone, soil and ceramic use dimensions in metres for the surface grain.
float3 windowBoxSurface(VSOut i,float3 n)
{
    int kind=int(i.finishUV.z+.5);
    float2 uv=i.uv;
    float3 color=i.col;
    float wet=saturate(gWet.x),ao=1,rough=.72;
    float3 t=i.tan.xyz, b=cross(n,t);
    float translucency=0;
    if(kind==0) {
        float r=length(uv);
        float angle=atan2(uv.y,uv.x+.00001);
        float angular=7*angle+.37*sin(8*r);
        float ribs=cos(angular);
        float bandwidth=max(.021,min(.25,length(fwidth(uv))));
        float vein=1-smoothstep(0,bandwidth*2+.021,abs(sin(angular*.5))*r);
        float zone=1-smoothstep(.064,.19,abs(r-.62-.054*ribs));
        float speck=streetNoise(uv*24);
        float net=smoothstep(.87,.99,cos(42*r+1.68*sin(angular*1.5)))*(1-smoothstep(.05,.14,bandwidth));
        color*=.96+.23*speck+.19*r+.065*net;
        color=lerp(color,color*float3(.82,.54,.60),zone*.81);
        color=lerp(color,float3(.229,.412,.094),vein*.245);
        color+=float3(.052,.059,.016)*smoothstep(.87,1.05,r);
        n=normalize(n+.067*(t*sin(angular)+b*(speck-.5)));
        rough=.52+.18*speck;
        translucency=.246;
    } else if(kind==1) {
        float v=saturate(uv.y);
        float streak=sin(34*uv.x/(.33+v)+v*3);
        float veins=1-smoothstep(.02,.18,fwidth(uv.x));
        float edge=smoothstep(.69,1,v);
        color*=.89+.21*v+.10*veins*streak;
        color+=float3(.17,.117,.135)*edge;
        color=lerp(color,float3(1,.68,.36),.75*(1-smoothstep(.03,.29,v)));
        n=normalize(n+t*.08*veins*streak);
        translucency=.44;
        rough=.51;
    } else {
        float2 p=uv+float2(i.wpos.z*.13,i.wpos.x*.027);
        float sand=streetNoise(p*294);
        float grain=streetNoise(p*81+.54*sand);
        float band=streetNoise(p*float2(13,5));
        float fine=1-smoothstep(.004,.022,length(fwidth(p)));
        float pit=smoothstep(.71,.89,sand)*fine;
        if(kind==2) {
            float runoff=streetNoise(p*float2(42,5)+grain*.42);
            float salt=smoothstep(.57,.83,.37*band+.48*runoff+.15*sand);
            color*=.72+.39*grain+.28*band+.33*(sand-.5)*fine;
            color=lerp(color,float3(.665,.501,.324),salt*.31);
            color*=1-.37*pit;
            rough=.75-.17*grain;
        } else if(kind==3) {
            color*=.41+1.19*grain+.41*sand;
            ao=.86;
            rough=.88;
        } else {
            float bedding=streetNoise(p*float2(5,53)+grain*.58);
            color*=.54+.35*band+.34*grain+.24*bedding+.31*(sand-.5)*fine;
            color*=1-.58*pit;
            rough=.68;
        }
        n=normalize(n+fine*.19*(t*(sand-.5)+b*(grain-.5)));
    }
    color*=1-wet*(kind>=2?.28:.088);
    float3 lit=shadeSurface(n,i.wpos,color,rough-.21*wet,0,ao,i.clip.xy,0);
    if(kind<2) {
        float back=saturate(-dot(n,gLightDir.xyz));
        lit+=translucency*color*(.9*gSky.rgb+.39*back*gLightColor.rgb);
    }
    return applyFog(lit,i.wpos);
}

float4 PSMain(VSOut i) : SV_Target
{
    float3 N = normalize(i.nrm);
    [branch] if(i.finishUV.x < -1.5) return float4(windowBoxSurface(i,N),1);
    float2 p = i.wpos.xz;
    if (offshoreBed()) clipOffshore(p);
    else if (seabedMesh())
    {
        if (i.uv.x>=5.9) {
            // Body-space silver spots stay attached as the fins fold.
            float2 q=float2(i.uv.x-7,i.uv.y)*9.3;
            q+=.24*float2(sin(q.y*1.7),sin(q.x));
            float2 cell=floor(q);
            float2 off=float2(streetHash(cell),streetHash(cell+17.2));
            float r=length(frac(q)-.5-(off-.5)*.48);
            float aa=clamp(fwidth(r),.023,.28);
            float spot=1-smoothstep(.148-aa,.148+aa,r);
            float dorsal=smoothstep(.12,.67,N.y)*smoothstep(-.52,-.37,i.uv.y);
            dorsal*=1-smoothstep(.30,.48,i.uv.y);
            float3 dye=lerp(i.col,float3(.73,.83,.78),dorsal*spot*.88);
            float3 c=shadeSurface(N,i.wpos,dye,.39,.03,1,i.clip.xy,0);
            return float4(applyFog(c,i.wpos),1);
        }
        if (i.uv.x>=2 && i.uv.x<4) {
            float3 view=normalize(gCamPos.xyz-i.wpos);
            float silver=smoothstep(.36,.84,i.col.b);
            float3 flank=i.col*(1+silver*(.45+.38*sin(15*dot(N,view))));
            float3 c=shadeSurface(N,i.wpos,flank,.29,.19,1,i.clip.xy,0);
            return float4(applyFog(c,i.wpos),1);
        }
        if (i.uv.x< -1.5) {
            bool fan=i.uv.x< -2.5;
            float2 st=p+i.wpos.y*float2(.63,-.86);
            float pores=streetNoise(st*118);
            float2 fleck=float2(streetNoise(st*67),pores)-.5;
            float fine=1-smoothstep(2,6,length(gCamPos.xyz-i.wpos));
            float3 dye=i.col*(.81+.35*streetNoise(st*17));
            dye*=1+fine*(.18*fleck.x-.32*smoothstep(.63,.83,pores));
            N=normalize(N+float3(fleck.x,0,fleck.y)*(.23*fine));
            float ao=lerp(.49,1,smoothstep(0,.42,i.uv.y));
            float3 c=shadeSurface(N,i.wpos,dye,.75,0,ao,i.clip.xy,0);
            float back=saturate(-dot(N,gLightDir.xyz));
            float3 trans=exp(-gWaterAbsorb.rgb*.43*max(0,gWaterParams.x-i.wpos.y));
            c+=dye*trans*ao*(.33*gSky.rgb+gLightColor.rgb*back*(fan?.39:.14));
            return float4(applyFog(c,i.wpos),1);
        }
        bool leaf=i.uv.x>=0;
        float3 albedo=i.col;
        float ao=1;
        if (leaf) {
            float u=abs(i.uv.y);
            float veins=.12*cos(u*17)+.23*(1-smoothstep(.0,.16,u));
            albedo*=.91+veins+.20*u;
            float stem=i.uv.x>=4 ? i.uv.x-4 : i.uv.x;
            ao=lerp(.32,1,smoothstep(0,.49,stem));
            if (i.uv.x>=4) {
                float ribs=cos(95*stem-6*u+sin(24*stem));
                albedo*=.91+.078*ribs+.34*smoothstep(.72,1,u);
            }
        } else {
            float2 st=p+i.wpos.y*float2(.49,-.68);
            float s=streetNoise(st*4.8);
            float mottling=.62*s+.27*streetNoise(st*21)+.11*streetNoise(st*96);
            albedo*=.57+1.24*mottling;
            float moss=smoothstep(.49,.73,mottling+.07*N.y)*smoothstep(.1,.6,N.y);
            albedo=lerp(albedo,float3(.10,.159,.045)*(.42+s),moss);
            ao=.56+.44*i.uv.y;
        }
        float3 result=shadeSurface(N,i.wpos,albedo,leaf?.68:.85,0,ao,i.clip.xy,0);
        if (leaf) {
            float back=saturate(-dot(N,gLightDir.xyz));
            float depth=max(0,gWaterParams.x-i.wpos.y);
            result+=albedo*(.26*gSky.rgb+.54*gLightColor.rgb*back)*ao*exp(-gWaterAbsorb.rgb*depth);
        }
        return float4(applyFog(result,i.wpos),1);
    }

    // distance based fade so the grid does not alias into noise far away
    float dist = distance(gCamPos.xyz, i.wpos);
    float fadeFine  = saturate(1.0 - (dist - 8.0) / 26.0);
    float fadeCoarse = saturate(1.0 - (dist - 35.0) / 90.0);

    float3 base = i.col;

    // The soft patches and the grid are both stand-ins for a surface: they
    // exist so the eye can read motion and scale across an otherwise blank
    // plane. A photographed surface is the thing they were standing in for,
    // so when one is bound they go.
    if (gSurface.z < 0.5)
    {
        float patch = sin(p.x * 0.11) * sin(p.y * 0.13) * 0.5 + 0.5;
        base *= lerp(0.94, 1.06, patch);

        float fine   = gridMask(p, 1.0,  0.010) * fadeFine * 0.35;
        float coarse = gridMask(p, 10.0, 0.030) * fadeCoarse * 0.55;

        float3 lineCol = float3(0.30, 0.36, 0.34);
        base = lerp(base, lineCol, saturate(fine + coarse) * saturate(gTint.a));
    }
    base *= gTint.rgb;

    // ---- weather ----------------------------------------------------------
    // Rain ripples: a few overlapping cells so a downpour is a stipple, not
    // a grid of identical rings. Puddles take a harder hit - standing water
    // rings further than a damp pavement.
    // Use the geometric normal, just as the reflection prepass does.
    float puddle = puddleMask(i.wpos, N);
    float rainAmt = saturate(gAtmos.z) * saturate(gWet.x) * fadeFine;
    float2 ripple = 0.0;
    if (rainAmt > 0.002)
    {
        float hit = rainAmt * (0.85 + 1.35 * puddle);
        float2 grad = 0.0;
        [unroll] for (int k = 0; k < 3; ++k)
        {
            float scale = 1.7 + (float)k * 0.85;
            float2 cp = p * scale + float2((float)k * 3.1, (float)k * 1.7);
            float2 cell = floor(cp);
            float h = weatherHash(cell + float2((float)k, 2.3));
            float phase = frac(gCamPos.w * (1.15 + 0.22 * (float)k) + h);
            float2 fp = frac(cp) - 0.5;
            float d = length(fp) + 1e-4;
            float ring = sin((d - phase * 0.58) * 40.0) * exp(-d * 8.5) * (1.0 - phase);
            grad += fp / d * ring;
        }
        ripple = grad * hit * lerp(.16, .056, puddle);
    }

    float roughness = gMaterial.x;
    float metallic  = gMaterial.y;
    float ao        = gMaterial.z;

    // A scanned surface, when one is bound, instead of the procedural detail:
    // both perturb the same normal and modulate the same roughness, and
    // running them together would be photographed gravel with invented gravel
    // on top of it.
    if (gSurface.z > 0.5 && gSurface.x < 0.0)
    {
        N = applyUniqueSurface(N, i.tan.xyz, i.tan.w, i.uv, base, roughness, metallic, ao);
        // Unwrapped foliage carries light exposure and seasonal tint in its
        // vertices. The alpha outside each scanned blade is excluded by geometry.
        if (gSurface.z > 1.5 && gTree.w==0) base *= i.col * gTint.rgb;
        if (((int)gSurface.w & 512) != 0) {
            // 0.5 m LED cabinets. Fade the grille before it aliases at a distance.
            float2 grid = float2(dot(i.wpos,i.tan.xyz),i.wpos.y)*2;
            float2 footprint = max(fwidth(grid),.00001);
            float2 seam = min(frac(grid),1-frac(grid));
            float2 joint = saturate((.005-seam)/footprint+.5)*saturate(.019/footprint);
            float2 diode = abs(frac(grid*32)-.5);
            float dots = smoothstep(.31,.56,max(diode.x,diode.y));
            float visibility = 1-smoothstep(.005,.019,max(footprint.x,footprint.y));
            base *= (1-.47*max(joint.x,joint.y)) * (1+visibility*(.09-.41*dots));
        }
    }
    else if (gSurface.z > 0.5)
    {
        int flags = (int)gSurface.w;
        bool road = (flags & (SURFACE_ASPHALT | SURFACE_PAINT)) != 0;
        float2 uv = road ? p : i.uv;
        // Keep cracks continuous through intersections and under the paint,
        // but disrupt the 3.2 m repeat of the base tile.
        if (road)
            uv += .25 * (float2(streetNoise(p*.51),streetNoise(p*.43+12.1))-.5);
        // Break up the lawn tile independently of the colour of a dry patch.
        if ((flags & SURFACE_LAWN) != 0)
            uv = uv*1.47 + .22*(float2(streetNoise(p*1.26),streetNoise(p*.91+19.2))-.5);
        if (frontsActive())
            N = applyFronts(N, i.tan.xyz, i.tan.w, i.col, base, roughness, metallic, ao);
        else if (skylineActive())
            N = applySkyline(N, i.tan.xyz, i.tan.w, uv, i.col, base, roughness, metallic, ao);
        else
            N = applySurface(N, i.tan.xyz, i.tan.w, uv, i.wpos, base, roughness, metallic, ao);
        if ((flags & SURFACE_LAWN) != 0)
        {
            float dry = smoothstep(.31,.81, .68*streetNoise(p*.68)+.32*streetNoise(p*4.7));
            float cut = .5+.5*sin(3.8*p.x+.32*streetNoise(p.yx*.62));
            base *= lerp(float3(.68,1.08,.72),float3(1.55,1.36,.65),dry)*(.94+.12*cut);
            roughness = max(roughness,.79);
        }
        if (road) roadFinish(p, i.uv, i.col, (flags & SURFACE_PAINT) != 0, fadeCoarse, base, roughness);
        if ((flags & SURFACE_GRANITE) != 0)
        {
            // Foot traffic polishes an area across many slabs.
            float wash = streetNoise(p*.48) + .3*streetNoise(p*2.3);
            base *= .82 + .27*wash;
            roughness = clamp(roughness - .08*wash, .47, .98);
        }
    }
    else
    {
        // Detail before weather: the wet layer should smooth over the micro
        // relief, not be roughened back up by it.
        N = applyDetail(N, i.tan.xyz, i.tan.w, i.uv,
                        gDetailParams.x, gDetailParams.y, gDetailParams.z, roughness, ao);
    }
    [branch] if (gTree.w<0)
        treeBark(i.uv,i.col,normalize(i.nrm),i.tan.xyz,base,N,roughness);
    [branch] if (gTree.w>0)
        treeLeaf(i.uv,i.col*gTint.rgb,base,roughness);
    districtSurface(i.finishUV,i.uv,i.nrm,i.tan.xyz,base,N,roughness,ao);
    // Glass is smooth in the sash tile. Read its mask before wet weather
    // also smooths the wood, or a downpour will dissolve the window frame.
    float paneMask = 1.0 - smoothstep(.15, .56, roughness);
    float3 coating=base;
    if (skylineActive())
        paneMask=(1-smoothstep(.21,.389,roughness))*(1-smoothstep(.05,.29,metallic));
    applyWeatherSurface(base, roughness, metallic, N, i.wpos, puddle);
    // The swash leaves dark wet sand behind. Follow the same run-up phase
    // as the surface and hold a thin reflecting film through the backwash.
    if (gTint.a > .5 && waterExists() && i.wpos.y <= .001)
    {
        float coast=waterShoreDist(p);
        if (coast > -3)
        {
            float across=dot(p,float2(gShore.y,-gShore.x));
            float phase=gSurf.x+coast*.58+.62*sin(across*.47);
            // Recent maxima of a receding wave leave a progressively
            // thinner reflecting film. Break its edge up with the sand.
            float tide=gWaterParams2.z;
            float3 recent=tide*sin(phase-float3(.0,.65,1.4))-float3(0,.029,.073);
            float crest=max(max(recent.x,recent.y),max(recent.z,.18*tide));
            float patches=streetNoise(p*2.4);
            float grain=streetNoise(p*23);
            float damp=smoothstep(-.115,.055,gWaterParams.x+crest-i.wpos.y+.068*(patches-.5));
            float beach=smoothstep(-3,-.1,coast+streetNoise(p*.7)*.42);
            // Sand ridges lie approximately across the flow. Two slightly
            // different spacings, bent and broken up by larger sand banks.
            float dune=streetNoise(p*.52);
            float scour=streetNoise(p*.77+float2(19,7));
            float span=coast+.08*patches+.21*dune+.18*scour;
            float ridges=sin(span*22+1.35*sin(across*1.48)+1.8*dune);
            float ripple=lerp(ridges,cos(span*27+across*1.7),smoothstep(.22,.84,dune));
            float submerged=smoothstep(.08,.87,gWaterParams.x-i.wpos.y);
            float bed=submerged*fadeFine*(.25+.75*smoothstep(.21,.78,scour));
            float fineGrain=streetNoise(p*112);
            float trough=pow(.5-.5*ripple,3);
            float shade=.59+.3*patches+.27*grain+.23*dune;
            shade*=1+submerged*fadeFine*.42*(fineGrain-.45)+bed*(-.21*trough+.08*ripple);
            float3 sand=lerp(float3(.53,.39,.245),float3(.41,.315,.215),dune);
            sand*=shade*lerp(lerp(1,.40,damp),1.04,submerged);
            if (submerged>.01) {
                float contact=gScreenAO.Load(int3((int2)i.clip.xy,0)).r;
                sand*=lerp(1,.34+.66*contact*contact,submerged);
            }
            base=lerp(base,sand,beach);
            roughness=lerp(roughness,lerp(.82,.17+.085*grain,damp),beach);
            ao=lerp(ao,1-.23*trough,bed);
            N=normalize(lerp(N,i.nrm,beach*saturate(.22+.6*damp+.18*submerged)));
            roughness=lerp(roughness,.81,submerged);
            float slope=lerp(cos(span*22+1.35*sin(across*1.48)+1.8*dune),
                            -sin(span*27+across*1.7),smoothstep(.22,.84,dune));
            N.xz+=bed*(gShore.xy*(.17*slope)+.12*(float2(fineGrain,grain)-.5));
            N=normalize(N);
        }
    }
    // A raindrop disturbs the water film after it has filled surface pores.
    if (rainAmt > .002 && i.wpos.y>=gWaterParams.x) N = normalize(N + float3(ripple.x, 0, ripple.y));

    // The wet street mirroring the sky used to be a hand-written Fresnel over
    // skyColour(). It is not needed any more: a low roughness surface picks the
    // sharp mip of the prefiltered environment, and the Fresnel comes out of
    // the BRDF - correctly, including at grazing angles.
    float3 c = shadeSurface(N, i.wpos, base, roughness, metallic, ao, i.clip.xy, 0.0);
    // Thin leaf blades transmit some of the light arriving on their far side.
    // Use the ambient sky under the canopy and let snow suppress transmission.
    if (gTree.w>0 || (gSurface.x < 0.0 && gSurface.z > 1.5))
    {
        float back = saturate(-dot(N, gLightDir.xyz));
        float3 light = .18*gSky.rgb + .095*back*gLightColor.rgb;
        if (gTree.w>0) light += .24*gSky.rgb + .14*back*gLightColor.rgb;
        c += base*light*float3(1.18,1.09,.67)*ao*(1-saturate(gWet.y));
    }

    // Diffuse sky blocked by the floor pan and tyres. The footprint fades
    // with separation so a jump leaves the contact shadow on the road.
    float3 gap = i.wpos - gVehicleFloor.xyz;
    if (gVehicleFloor.w > .1 && abs(gap.y) < .48 && dot(gap.xz,gap.xz)<15 && i.nrm.y>.55)
    {
        float2 axis = gVehiclePlan.xy;
        float2 pCar = float2(abs(dot(gap.xz,float2(axis.y,-axis.x))),dot(gap.xz,axis));
        float2 outside = abs(pCar) - float2(gVehicleFloor.w-.17,gVehiclePlan.z-.31);
        float sdf = length(max(outside,0)) + min(max(outside.x,outside.y),0);
        float pan = 1 - smoothstep(-.36,.51,sdf);
        float2 dz = abs(pCar.y-gVehicleAxles.xy);
        float2 tyre = float2(pCar.x-gVehiclePlan.w,min(dz.x,dz.y)) / max(gVehicleAxles.zw,.05);
        float contact = exp2(-2.9*dot(tyre,tyre));
        c *= (1 - .73*pan*(1-smoothstep(.08,.48,abs(gap.y))))
           * (1 - .88*contact*(1-smoothstep(.035,.20,abs(gap.y))));
    }

    // Emission is added after shading and before fog: a lamp is not lit by the
    // scene, it IS the scene's light, and it still has to sit behind the haze.
    // Opaque relief receives no interior lighting or transmission.
    bool relief=skylineActive() && skylineCell(i.col)==3;
    if (!relief && ((int)gSurface.w & 8) != 0 && i.uv.x > 1.5)
        c = interiorThroughGlass(c, i.wpos, i.nrm, i.tan.xyz, i.uv, i.col,
                                 paneMask, gDetailParams.w, dist, coating);
    else if (!relief)
        c += base * gDetailParams.w;

    c = applyFog(c, i.wpos);
    return float4(c, 1.0);
}

// Static street radiance. The capture deliberately omits shadows and screen
// space effects, whose resources belong to the player camera.
float4 PSStreetCapture(VSOut i) : SV_Target
{
    float3 base = i.col * gTint.rgb;
    if (gSurface.z > .5 && ((int)gSurface.w & 1))
    {
        float2 coord = frontsActive() ? frontsST(i.col) :
                       skylineActive() ? skylineST(i.uv,skylineCell(i.col)) : i.uv * abs(gSurface.x);
        float3 tex = gSurfAlbedo.Sample(gDetailSamp, coord).rgb;
        if(frontsActive()) tex*=frontsTint(i.col);
        base = gSurface.z > 1.5 ? base * clamp(tex / max(gSurface.z-2,.005),.18,3) : tex;
    }
    if (i.finishUV.x>=0) {
        float lod;
        float3 color=elevationMap(i.finishUV.xy,lod).rgb;
        if(frontsActive()) color=frontsCoat(color);
        if(i.finishUV.z>2.5) base=float3(.205,.199,.185);
        base*=lerp(1.,color*2.,1-smoothstep(3.5,6.5,lod));
    }
    float sun = saturate(dot(normalize(i.nrm),gLightDir.xyz));
    float emission = gDetailParams.w;
    if (skylineActive()) {
        int cell=skylineCell(i.col);
        float on=step(.58,weatherHash(floor(i.uv)+.55));
        emission*=cell==3 ? 0 : cell>=4 ? 1.62 : .04+on*1.87;
        if(cell!=3) base=lerp(base,base*float3(2.65,1.47,.83),saturate(emission));
    }
    float3 light = gSky.rgb * .45 + gLightColor.rgb * (.22 * sun) + emission;
    float3 c = applyFog(base * light, i.wpos);
    return float4(c, saturate(distance(i.wpos,gCamPos.xyz) / 160));
}

float3 streetReflection(float3 pos, float3 ray, float lod)
{
    float3 sky = gSpecular.SampleLevel(gIblSamp, ray, lod).rgb;
    float3 delta = pos - gSlice[0].xyz;
    float weight = gSlice[0].w * (1 - smoothstep(11, 42, length(delta)));
    if (weight <= 0) return sky;
    float4 local = gStreet.SampleLevel(gIblSamp, ray, lod);
    // Parallax correction from the distance to the wall in the captured
    // direction. Limit displacement at discontinuities and on distant cars.
    float3 adjust = delta * (1 - smoothstep(4,12,length(delta)));
    float3 dir = ray * max(5,160 * local.a) + adjust;
    float4 street = gStreet.SampleLevel(gIblSamp, dir, lod);
    // The local cube can stay put for minutes when parked. Use the refreshed
    // environment for open sky (far depth) so its clouds keep moving.
    if (gClouds.x > 0.0)
        weight *= 1.0 - smoothstep(0.94, 1.0, street.a) * smoothstep(0.0, 0.08, ray.y);
    float3 radiance = street.rgb;
    float grey = dot(radiance,float3(.2126,.7152,.0722));
    return lerp(sky,lerp(grey,radiance,.78),weight);
}

// Water beads live in the panel's rest frame. Project onto the dominant
// plane and filter cells before they get smaller than the pixel footprint.
float3 vehicleDrops(float3 n, float3 p)
{
    if (gWet.x < .02 || gWet.y > .4) return n;
    float3 axis = abs(mul(n, transpose((float3x3)gWorld)));
    float3 a = axis.x > axis.z ? float3(0,0,1) : float3(1,0,0);
    float3 b = axis.y > max(axis.x,axis.z) ? float3(0,0,1) : float3(0,1,0);
    if (b.z > 0) a = float3(1,0,0);
    float2 uv = float2(dot(p,a),dot(p,b))*float2(87,72);
    float fade = 1-smoothstep(.26,.88,max(fwidth(uv.x),fwidth(uv.y)));
    float2 cell = floor(uv);
    float seed = weatherHash(cell);
    float2 d = frac(uv)-.5 + .48*(float2(weatherHash(cell+13),weatherHash(cell-7))-.5);
    float r = dot(d,d);
    float bead = (1-smoothstep(.012,.074,r)) * smoothstep(.25,.64,seed);
    float3 slope = mul(a*d.x+b*d.y,(float3x3)gWorld);
    return normalize(n + slope * (fade * bead * gWet.x * 1.34));
}

// Negative U stores a material ID. Keeping it per vertex lets doors,
// lights and wheels retain one draw per independently moving part.
// Cockpit materials use model-space metres, including the rotating wheel
// and the door inserts. Fade individual stitches and pores below pixel size.
void cabinFinish(int id, float3 p, float3 view, inout float3 n, inout float3 base,
                 inout float rough, inout float metal)
{
    float2 q=float2(p.x+.79*p.z,p.y-.62*p.z);
    float pixel=max(fwidth(q.x),fwidth(q.y));
    float macro=finishNoise(q*56)-.5;
    float grain=(finishNoise(q*362)-.5)*(1-smoothstep(.001,.0038,pixel));
    float grazing=1-saturate(dot(n,view));
    rough=.52;
    metal=0;
    if (id==20) {
        // Tangential cut through a burl with a thin satin lacquer.
        float2 b=q*float2(4,39);
        float ring=b.y+.76*finishNoise(b*.72)+.28*finishNoise(b*2.1);
        float streak=sin(6.283185*ring)+.41*sin(18.85*ring);
        base*=1+.22*streak*(1-smoothstep(.003,.009,pixel))+.32*macro;
        rough=.255+.04*streak;
    } else if (id==22 || id==24) {
        float scratch=(finishNoise(q*float2(18,860))-.5)*(1-smoothstep(.0007,.002,pixel));
        metal=id==22 ? .76 : .08;
        rough=id==22 ? .30+.16*scratch : .171;
        base*=1+.34*scratch;
    } else if (id==19 || id==21 || id==25) {
        float2 twill=float2(q.x+q.y,q.x-q.y)*(id==21 ? 123 : 210);
        float rib=sin(3.14159*twill.x)*sin(3.14159*twill.y);
        float a=1-smoothstep(.35,.88,max(fwidth(twill.x),fwidth(twill.y)));
        base*=1+.58*rib*a+.24*macro;
        rough=id==21 ? .295+.065*rib*a : .79;
        metal=id==21 ? .23 : 0;
        if (id==25) {
            float2 check=abs(frac(q*18)-.5);
            base*=.54+.35*step(.22,check.x)+.35*step(.22,check.y);
            base+=.037*(1-smoothstep(.02,.044,min(check.x,check.y)));
        }
    } else {
        base*=1+.17*macro+.37*grain;
        rough+=.15*grain;
        if (id==17) {
            base*=.92+.46*grazing+.33*macro;
            rough=.84;
        } else if (id==18) {
            float2 cell=q*184;
            cell.x+=frac(floor(cell.y)*.5);
            float radius=length(frac(cell)-.5);
            float a=1-smoothstep(.29,.80,pixel*184);
            base*=1-.71*a*(1-smoothstep(.095,.24,radius));
        } else if (id==26) {
            float2 diamond=abs(frac(float2(q.x+q.y*.72,q.x-q.y*.72)*14)-.5);
            float seam=min(diamond.x,diamond.y);
            base*=.58+.49*smoothstep(.008,.082,seam);
            rough+=.15*(1-smoothstep(.009,.071,seam));
        } else if (id==23) rough=.665+.12*grain;
        float3 grainAxis=float3(.74,-.54,.37);
        n=normalize(n+(grainAxis-n*dot(n,grainAxis))*(.135*grain+.032*macro));
    }
}

float4 PSVehicle(VSOut i) : SV_Target
{
    float3 n = normalize(i.nrm);
    float3 v = normalize(gCamPos.xyz - i.wpos);
    float3 base = i.col;
    float rough = gMaterial.x, metal = gMaterial.y, ao = gMaterial.z;
    int id = (int)max(0,round(-i.uv.x));
    bool coat = id == 1 || id == 13;
    bool alloy = id == 3 || id == 8 || id == 9;
    bool weave = id == 4;
    bool optic = id == 7;
    bool lens = id == 5 || id == 11 || optic;
    bool trim = id == 6 || id == 12;
    bool roofGlass = id == 14;
    float3 local = mul(i.wpos-gWorld[3].xyz, transpose((float3x3)gWorld));
    float2 section = float2(local.z+local.x*.58,local.y+local.x*.21);
    float ndv = saturate(dot(n,v));
    float grime = 0, stripe = 0;
    bool cabin=id>=16 && id<=26;
    if (cabin)
        cabinFinish(id,local,v,n,base,rough,metal);
    else if (coat)
    {
        base *= gTint.rgb;
        // A coloured base layer under a neutral dielectric clearcoat.
        float grain = finishNoise(section*float2(79,153));
        float streak = finishNoise(section*float2(15,32));
        float2 flakes = section*340;
        float close = 1-smoothstep(.28,.85,max(fwidth(flakes.x),fwidth(flakes.y)));
        float fleck = close*(finishNoise(flakes)-.5);
        float edge = (1-ndv)*(1-ndv);
        base *= .68+.44*edge+.24*fleck;
        base += edge*.021;
        metal = saturate(metal+.076+.20*fleck);
        if (id == 13)
        {
            // Twin satin bands share the same centre line across hood, roof and lid.
            float x = abs(local.x);
            float aa = max(.0007, fwidth(x));
            stripe = 1 - smoothstep(.153-aa, .153+aa, abs(x-.173));
            float pin = 1-smoothstep(.005-aa, .005+aa, abs(x-.345));
            stripe = max(stripe,pin);
            base = lerp(base,float3(.023,.028,.034),stripe);
        }
        // The lower return is shaded even with the sun overhead.
        float h = i.uv.y;
        float road = 1-smoothstep(.13,.58,h+.085*streak);
        grime = road * (.042+.11*grain);
        ao *= 1-.28*road;
        base = lerp(base,float3(.14,.125,.108),grime);
        rough = clamp(rough-.041 + .022*(grain-.5) + .44*grime + .17*stripe,.095,.9);
        n = vehicleDrops(n,local);
    }
    else if (weave)
    {
        // Alternating directions of a twill weave, filtered below pixel size.
        float2 p = float2(local.x + local.y*.74, local.z - local.y*.67)*146;
        float2 tile = float2(p.x+p.y, p.x-p.y);
        float fade = 1-smoothstep(.29,.86,max(fwidth(tile.x), fwidth(tile.y)));
        float rib = sin(tile.x*3.141593)*sin(3.141593*tile.y);
        base *= 1 + .38*rib*fade;
        rough = .263 + .053*fade*rib;
        metal = .25;
    }
    else if (roofGlass)
    {
        rough = .126;
        metal = .06;
        n = vehicleDrops(n,local);
    }
    else if (id == 15)
    {
        // Recessed intake beds receive little indirect or specular light.
        ao *= .35;
        rough = .84;
        metal = 0;
    }
    else if (lens || trim)
    {
        rough = lens ? .108 : .185;
        metal = lens ? .09 : .78;
        if (id == 11)
        {
            // Serrations moulded into a ruby tail-light reflector.
            float row = local.y*127;
            float fade = 1-smoothstep(.23,.8,fwidth(row));
            base *= .94 + .19*fade*cos(row*6.283185);
        }
        if (id == 12) rough = .074;
        if (optic) base *= gTint.rgb * .43;
    }
    else if (alloy)
    {
        float radial = length(local.yz);
        float lathe = radial*(id == 9 ? 530 : 284);
        float fade = 1-smoothstep(.26,.85,fwidth(lathe));
        float grooves = fade*cos(lathe*6.283185);
        rough = (id == 8 ? .195 : id == 9 ? .39 : .285) + grooves*.037;
        metal = id == 8 ? .77 : .58;
        base *= 1 + grooves*.073;
    }
    else if (id == 2 || id == 10)
    {
        rough = id == 10 ? .72 : .48;
        metal = .05;
    }
    else
    {
        if (gSurface.z > .5)
        {
            float3 rubber = base;
            n = applySurface(n, i.tan.xyz, i.tan.w, i.uv, i.wpos, rubber, rough, metal, ao);
            base = lerp(base, rubber, .38);
        }
        // Sidewall lettering bands and the staggered cuts on the shoulders.
        // U is travelled arc length and V is signed distance from tread centre.
        float2 uv = i.uv;
        float cut = uv.x*27 + abs(uv.y)*10 + (uv.y>0 ? .46 : 0);
        float fade = 1-smoothstep(.26,.82,fwidth(cut));
        float land = 1-smoothstep(.086,.132,abs(uv.y));
        float slot = 1-smoothstep(.025,.101,abs(frac(cut)-.5));
        float groove = 1-smoothstep(.0013,.0038,abs(abs(uv.y)-.033));
        float tread = land*max(slot*fade,groove);
        base *= 1-.63*tread;
        rough = max(rough,.67+.2*tread);
    }
    if(!cabin) applyWeatherSurface(base, rough, metal, n, i.wpos);
    float3 c = shadeSurface(n, i.wpos, base, rough, metal, ao, i.clip.xy, 0.0);
    if (coat || alloy || weave || lens || trim || roofGlass)
    {
        float3 r = reflect(-v, n);
        // Widen the reflection where a pixel covers several surface
        // orientations, especially on a rolled fender or narrow chrome edge.
        float spread = max(dot(ddx(n),ddx(n)),dot(ddy(n),ddy(n)));
        float mip = (alloy ? 1.2+rough*4 : .46+rough*4.4) + min(1.35,spread*22);
        float3 env = streetReflection(i.wpos,r,mip);
        float nv = saturate(dot(n,v));
        float film = F_Schlick1(nv, lens ? .081 : .048, .82) * (1 - smoothstep(.27, .65, rough));
        // Preserve the diffuse base when substituting captured specular light.
        float3 sky = gSpecular.SampleLevel(gIblSamp,r,rough*5).rgb;
        float3 f0 = lerp(.04,base,metal);
        c = max(c*.67,c + (env-sky)*F_Schlick(nv,f0)*(coat?.34:.48));
        if (coat)
        {
            float weight = (1-.83*stripe)*(1-grime)*saturate(1-gWet.y);
            float3 sun = normalize(gLightDir.xyz+v);
            float glint = pow(saturate(dot(n,sun)),640)*saturate(dot(n,gLightDir.xyz));
            c += glint*weight*.32*gLightColor.rgb*shadowFactor(i.wpos,n,saturate(dot(n,gLightDir.xyz)));
            // Preserve the flake colour at grazing angles under bright signs.
            film *= 1.08*weight;
        }
        if (alloy) film = max(film,id == 8 ? .217 : .086);
        if (id == 12) film = .84;
        if (roofGlass) film = F_Schlick1(nv,.052,.54);
        c = lerp(c,env,saturate(film));
    }
    if (optic)
    {
        // Keep the refractor dark around the bright core, including during
        // braking and at night. Emission is added after external illumination.
        float3 light = i.col*gTint.rgb;
        float axial = .63+.37*ndv;
        c += light*(gDetailParams.w*axial*i.uv.y);
    }
    return float4(applyFog(c, i.wpos), 1);
}

// Single-sided automotive glass. Seen from the seat, the exterior face
// is culled so it cannot hide the road. RGB holds the factory tint.
float4 PSGlass(VSOut i) : SV_Target
{
    float3 n = normalize(i.nrm), v = normalize(gCamPos.xyz - i.wpos);
    float3 p = mul(i.wpos-gWorld[3].xyz,transpose((float3x3)gWorld));
    bool screen = i.uv.x < -.5 && i.uv.x > -1.5;
    bool rear = i.uv.x < -1.5;
    n = vehicleDrops(n,p);
    float3 r = reflect(-v, n);
    // The two glass interfaces share a single reflected image. Use a
    // weaker return on the laminated windscreen and keep transmitted light
    // from the cabin even when the car stands next to a bright storefront.
    float nv = saturate(dot(n,v));
    float f = F_Schlick1(nv,screen ? .038 : .054,.72);
    float spread = max(length(ddx(r)),length(ddy(r)));
    float3 env = streetReflection(i.wpos,r,.84+min(1.12,spread*4));
    float luma = dot(env,float3(.2126,.7152,.0722));
    env = lerp(luma,env,.69);
    float transmission = saturate(i.col.b*(screen ? 1.28 : rear ? .91 : 1.02));
    float absorption = 1-transmission*lerp(.69,1,smoothstep(.06,.73,nv));
    float3 tint = float3(.083,.155,.173)*i.col.g;
    if (rear)
    {
        // Printed demister wires follow the glass as the vehicle moves.
        float phase = (p.y - p.z*.46)*28;
        float fw = max(.001,fwidth(phase));
        float wire = (1-smoothstep(.012,.016+fw,abs(frac(phase)-.5)))
                   * (1-smoothstep(.12,.51,fw));
        tint += float3(.068,.028,.012)*wire;
        absorption = lerp(absorption,1,wire*.37);
    }
    float alpha = absorption + f * (1 - absorption);
    float3 c = (env*f + gSky.rgb*tint*(.38*absorption)) / max(alpha,.001);
    return float4(applyFog(c, i.wpos), alpha);
}
