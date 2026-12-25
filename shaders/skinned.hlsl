// Skinned character pass. Material and detail map both come per vertex: skin,
// cloth, hair and leather are one mesh but emphatically not one surface.
#include "pbr.hlsli"

struct VSIn
{
    float3 pos    : POSITION;
    float3 nrm    : NORMAL;
    float3 col    : COLOR;
    uint4  bones  : BLENDINDICES;
    float4 weight : BLENDWEIGHT;
    float4 mat    : TEXCOORD0;   // x roughness, y metallic, z ao, w detail slice
    float2 uv     : TEXCOORD1;   // metres along the surface
    float4 tan    : TANGENT;     // xyz tangent, w handedness
};

struct VSOut
{
    float4 clip  : SV_POSITION;
    float3 wpos  : TEXCOORD0;
    float3 nrm   : TEXCOORD1;
    float3 col   : TEXCOORD2;
    float4 mat   : TEXCOORD3;
    float2 uv    : TEXCOORD4;
    float4 tan   : TEXCOORD5;
    float3 rest  : TEXCOORD6;
};

// Iris photograph. Bound only when assets/character/eye/iris.png loaded.
// gTint.a > 1.5 is that flag; otherwise the formula below is the fallback.
Texture2D gIris : register(t16);

// Tiles per metre for each detail slice. Pores and concrete aggregate are
// orders of magnitude apart in size, so a single rate cannot serve both.
static const float kTiles[7] = { 70.0, 26.0, 18.0, 14.0, 30.0, 2.2, 1.6 };

// How hard each material's relief is pushed. Skin has to stay restrained or a
// face turns into orange peel; denim can take everything the map has.
static const float kStrength[7] = { 0.32, 0.85, 1.0, 0.9, 0.70, 1.0, 1.0 };

VSOut VSMain(VSIn i)
{
    VSOut o;
    float3 bindPos = i.pos;
    float3 bindNrm = i.nrm;
    applyFaceMotion(bindPos, bindNrm, i.mat.w);
    applyHairMotion(bindPos, i.mat.w, i.col);
    float3 bindTan = i.tan.xyz;
    applyFingerCurl(bindPos, bindNrm, bindTan, i.mat.w);
    float3 p, n;
    skin(i.weight, i.bones, bindPos, bindNrm, p, n);
    applyClothBunch(p, n, i.mat.w);

    // The tangent is skinned too, or the detail would swim across the surface
    // as the limb bends. Rotation only - no translation, hence the zero w.
    float4x4 m = gBones[i.bones.x] * i.weight.x;
    m += gBones[i.bones.y] * i.weight.y;
    m += gBones[i.bones.z] * i.weight.z;
    m += gBones[i.bones.w] * i.weight.w;
    float3 t = normalize(mul(float4(bindTan, 0.0), m).xyz);

    o.rest = i.pos;
    o.wpos = p;
    o.nrm  = n;
    o.col  = i.col;
    o.mat  = i.mat;
    o.uv   = i.uv;
    o.tan  = float4(t, i.tan.w < 0.0 ? -1.0 : 1.0);
    o.clip = mul(float4(p, 1.0), gViewProj);
    return o;
}

// Detail slices the texture array actually has. Anything above that is a
// region tag the mesh uses so an eye is not shaded as cheek skin.
#define SLICE_SCLERA 8
#define SLICE_IRIS   9
#define SLICE_TEETH  10
#define SLICE_MOUTH  11
#define SLICE_LOWERTEETH 13
#define SLICE_LOWERLIP 14
#define SLICE_TONGUE 15
#define SLICE_GUM 20
#define SLICE_LOWERGUM 21
#define SLICE_LIDUP  16
#define SLICE_LIDLO  17
#define SLICE_LASHUP 18
#define SLICE_LASHLO 19
#define SLICE_HAIR   4
#define SLICE_HAIRCARD 12
#define SLICE_NAIL 22
// A model that brought its own unwrap and its own painted set (the soldier).
// Not skin, not hair, not any detail slice: everything comes out of the maps.
#define SLICE_UNIQUE 100
// The same, for the forge's people: the maps give the colour and the relief,
// and the vertex says it is skin (scatters, oil, blood in the shade) or an eye
// (a wet cornea). Without it a forge face lit as painted plastic.
#define SLICE_UNIQUE_SKIN 101
#define SLICE_UNIQUE_EYE  103
// Cloth on the same maps: GGX alone makes wool and denim read as matte
// plastic. Fibres standing off the surface scatter light back at grazing
// angles - the soft bright edge every garment has - which is a sheen lobe.
#define SLICE_UNIQUE_CLOTH 102

// Charlie sheen (Estevez and Kulla 2017) with Neubelt's visibility: the
// distribution of fibres standing up off a cloth, brightest where the half
// vector lies in the surface, i.e. at grazing light or grazing view.
float sheenLobe(float NoH, float NoL, float NoV, float alpha)
{
    float inv = 1.0 / max(alpha, 0.07);
    float sin2 = saturate(1.0 - NoH * NoH);
    float D = (2.0 + inv) * pow(sin2, inv * 0.5) / 6.2831853;
    float vis = 1.0 / max(4.0 * (NoL + NoV - NoL * NoV), 1e-3);
    return D * vis;
}

// Fibre direction of a lofted strand. The stored tangent runs AROUND the
// tube; the bitangent runs along it, which is the hair.
float3 fiberDir(float3 N, float4 tan)
{
    float3 T = normalize(tan.xyz);
    float3 B = cross(N, T) * tan.w;
    return normalize(B);
}

// Kajiya-Kay: a highlight that runs along a fibre instead of sitting in a
// round blob the way GGX does on a painted cap.
float kajiya(float3 T, float3 L, float3 V, float power, float3 shift)
{
    T = normalize(T + shift);
    float TdL = dot(T, L);
    float TdV = dot(T, V);
    float sinL = sqrt(saturate(1.0 - TdL * TdL));
    float sinV = sqrt(saturate(1.0 - TdV * TdV));
    return pow(saturate(TdL * TdV + sinL * sinV), power);
}

// Follow the island orientation chosen by the atlas packer. Invert the
// local screen-space Jacobian so eye rotations remain in head coordinates.
float2 irisOffset(float2 p, float2 uv, float2 d) {
    float2 x=ddx(p), y=ddy(p);
    float det=x.x*y.y-x.y*y.x;
    if (abs(det) < .000001) return 0;
    return clamp((ddx(uv)*(d.x*y.y-d.y*y.x) + ddy(uv)*(d.y*x.x-d.x*x.y))/det,-.02,.02);
}
void expression(float3 p, float2 uv, bool female, inout float3 base, inout float rough) {
    if (p.z<52 || abs(p.x)>53 || p.y>17 || p.y< -89) return;
    float t = gCamPos.w;
    float x = abs(p.x);
    float2 e = float2(x-(female ? 32.2 : 31.7),p.y);
    if (abs(e.y)<12 && abs(e.x)<18) {
        // Brief fixation, smooth saccade and a slower vertical adjustment.
        float u = .69*t+.067*sin(t*3.3);
        float stepN = floor(u);
        float2 prev = sin(float2(2.1,3.6)*stepN);
        float2 next = sin(float2(2.1,3.6)*(stepN+1));
        float2 gaze = lerp(prev,next,smoothstep(.87,.954,frac(u)))*float2(2.36,.84) - float2(0,female ? .45 : .90);
        float curve = saturate(1-e.x*e.x/205);
        float hi = (female ? 6.1:4.6)*curve-.82;
        float lo = -(female ? 4.7:4.1)*curve-.54;
        float blink = blinkWeight(t);
        float lid = lerp(hi,lo-1.6,blink);
        float sclera = smoothstep(lo-.5,lo+.43,e.y)*(1-smoothstep(hi-.5,hi+.45,e.y))*smoothstep(0,.24,curve);
        float2 offset = irisOffset(p.xy,uv,-gaze);
        float2 skinUV = uv + irisOffset(p.xy,uv,float2(0,8.8-e.y));
        float3 shifted = gSurfAlbedo.SampleLevel(gDetailSamp,uv+offset,0).rgb;
        base=lerp(base,shifted,sclera*(1-smoothstep(11,14,abs(e.x))));
        float closed = smoothstep(lid-.6,lid+.35,e.y)*(1-smoothstep(hi+1,hi+3,e.y))*
                       smoothstep(0,.23,curve)*smoothstep(0,.32,blink);
        float lash = exp(-2.2*(e.y-lid)*(e.y-lid));
        float3 cover = gSurfAlbedo.SampleLevel(gDetailSamp,skinUV,1).rgb*(.85-.6*lash);
        base=lerp(base,cover,closed);
        rough=lerp(rough,.21,sclera*(1-closed));
        rough=lerp(rough,.55,closed);
    }
    float open = jawAmount(t);
    float seam = p.y + 62.0 - .9*smoothstep(9,26,x);
    float arch = saturate(1-x*x/543);
    float gap = (1-smoothstep(.10,1.27,abs(seam)-1.08*arch*open)) * arch * smoothstep(.08,.43,open);
    float tooth = smoothstep(.18,.85,seam)*smoothstep(.45,.76,open)*(1-smoothstep(11,19,x));
    base=lerp(base,lerp(float3(.047,.008,.009),float3(.49,.39,.31),tooth),gap);
}

float4 PSMain(VSOut i) : SV_Target
{
    float3 N = normalize(i.nrm);
    float3 baseColor = i.col * gTint.rgb;

    float roughness = i.mat.x;
    float metallic  = i.mat.y;
    float ao        = i.mat.z;

    // mat.w is a 0..1 byte. 0..6 are detail slices; 8 and 9 are the eye.
    int raw = (int)(i.mat.w * 255.0 + 0.5);
    int slice = clamp(raw, 0, 6);
    if (raw == SLICE_LOWERLIP || raw == SLICE_LIDUP || raw == SLICE_LIDLO ||
        raw == SLICE_GUM || raw == SLICE_LOWERGUM) slice = 0;
    if (raw == SLICE_LASHUP || raw == SLICE_LASHLO) slice = SLICE_HAIR;
    bool eye = (raw == SLICE_SCLERA || raw == SLICE_IRIS || raw == SLICE_UNIQUE_EYE);
    bool portrait = raw==104 || raw==105;
    float3 headPoint = portraitLocal(i.rest,raw);
    bool unique = (portrait || raw==106 || raw == SLICE_UNIQUE || raw == SLICE_UNIQUE_SKIN || raw == SLICE_UNIQUE_EYE || raw == SLICE_UNIQUE_CLOTH);
    bool nail = (raw == SLICE_NAIL || (raw >= 50 && raw <= 54));
    if (raw >= 40 && raw <= 44) slice = 0;
    if (raw == 32 || raw == 33) slice = 1;
    if (raw == 34 || raw == 35) slice = 2;
    if (hairCardClip(i.uv, i.mat.w)) clip(-1);
    if (strandClip(i.col, i.mat.w, i.clip.xy)) clip(-1);
    if (raw == 106) baseColor = gTint.rgb;          // the vertex colour is the strand, not a pigment

    // A scanned surface for this material if one was loaded, the invented
    // detail map if not - never both, because they perturb the same normal
    // and modulate the same roughness, and running them together is
    // photographed weave with invented weave laid over it.
    // Pores on an iris turn it into skin. Eyes stay smooth; everything else
    // takes the detail map it was authored with.
    if (unique)
    {
        if (gSurface.z > 0.5)
        {
            N = applyUniqueSurface(N, i.tan.xyz, i.tan.w, i.uv,
                                   baseColor, roughness, metallic, ao);
            if (raw==SLICE_UNIQUE_CLOTH && any(gTint.rgb!=float3(1,1,1))) {
                // Tint a dyed fabric by its luminance without losing the yarn.
                float yarn=dot(baseColor,float3(.26,.58,.16));
                float3 jacket=gTint.rgb*clamp(3.7*yarn+.062,.04,1.35);
                // light wool stays undyed: the sleeves, the stripes, the stars of the yoke
                jacket=lerp(jacket,baseColor,.85*smoothstep(.30,.52,yarn));
                float3 jeans=baseColor*lerp(float3(.77,.82,.95),gTint.rgb,.28);
                baseColor=lerp(jeans,jacket,smoothstep(.922,.934,i.rest.y));
            } else {
                baseColor *= portrait ? lerp(gTint.rgb, pow(max(gTint.rgb,.1),3), smoothstep(.60,.72,roughness)) : gTint.rgb;
            }
            if (portrait) expression(headPoint,i.uv,raw==105,baseColor,roughness);
        }
    }
    else if (!eye && !nail)
    {
        if (gSlice[slice].z > 0.5)
        {
            bool photoSkin = (raw == 0 || (raw >= 40 && raw <= 44));
            N = applySliceSurface(N, i.tan.xyz, i.tan.w, i.uv, slice,
                                  baseColor, roughness, metallic, ao, photoSkin);
        }
        else
        {
            N = applyDetail(N, i.tan.xyz, i.tan.w, i.uv,
                            (float)slice, kTiles[slice], kStrength[slice], roughness, ao);
        }
    }

    // Rain wets skin and cloth too, strongest on the surfaces that face the
    // sky. No snow build-up here - the body keeps moving, so nothing settles.
    float wet = saturate(gWet.x) * lerp(0.45, 1.0, saturate(N.y * 0.5 + 0.5));
    baseColor *= lerp(1.0, 0.68, wet);
    roughness  = lerp(roughness, 0.10, wet);

    // Only skin scatters. Eyes are wet glass over a pigment, hair is a fibre,
    // cloth is cloth. The slice the vertex carries already says which.
    bool scalp = portrait && roughness > .69;
    bool skin = ((portrait && !scalp) || raw == 0 || raw == SLICE_LOWERLIP || raw == SLICE_LIDUP || raw == SLICE_LIDLO ||
                 raw == SLICE_GUM || raw == SLICE_LOWERGUM || (raw >= 40 && raw <= 44) ||
                 raw == SLICE_UNIQUE_SKIN);
    bool hair = (raw == SLICE_HAIR || raw == SLICE_HAIRCARD || raw == SLICE_LASHUP || raw == SLICE_LASHLO);
    float sss = skin ? (portrait ? 2.0 : 1.0) : 0.0;

    // Hair's GGX lobe is the dull body of the strand. The glint is added
    // below as Kajiya-Kay; leaving the cap at 0.36 roughness is what made
    // the skull read as brown plastic.
    float shadeRough = hair ? max(roughness, 0.86) : roughness;

    // Iris is a disc of pigment, not a flat brown. Radial stroma, a dark
    // limbus, and the pupil the mesh already put in front. The cornea
    // highlight below is unchanged.
    if (raw == SLICE_IRIS && dot(baseColor, float3(0.3, 0.6, 0.1)) > 0.03)
    {
        float3 axisZ = normalize(gBones[6][2].xyz);
        float3 axisX = normalize(gBones[6][0].xyz);
        float3 axisY = normalize(cross(axisZ, axisX));
        float2 iris = float2(dot(N, axisX), dot(N, axisY));
        float rad = saturate(length(iris) / max(dot(N, axisZ), 0.2));
        float limbus = smoothstep(0.62, 0.92, rad);
        float hole = smoothstep(0.12, 0.26, rad);
        float3 pigment;
        if (gTint.a > 1.5)
        {
            // The photograph is one iris with a little sclera at the rim.
            float2 uv = float2(iris.x * 0.46 + 0.5, -iris.y * 0.46 + 0.5);
            pigment = gIris.SampleLevel(gDetailSamp, uv, 0).rgb;
        }
        else
        {
            // Fallback: no iris file. The rings are a formula, not a photo.
            float ang = atan2(iris.y, iris.x);
            float stroma = 0.55 + 0.45 * sin(ang * 16.0 + rad * 34.0);
            float rings = 0.70 + 0.30 * sin(rad * 52.0 + ang * 2.0);
            pigment = baseColor * lerp(0.55, 1.25, stroma * rings);
        }
        pigment = lerp(pigment * 0.08, pigment, hole);
        pigment = lerp(pigment, pigment * float3(0.28, 0.14, 0.08), limbus);
        baseColor = pigment;
    }

    if (portrait && skin) {
        // The portraits were lit warm; under the game's own sun that is orange.
        baseColor = max(lerp(dot(baseColor,float3(.2126,.7152,.0722)).xxx, baseColor, .84), 0) * float3(.985,1.0,1.03);
        // Shine where a face has it: brow, nose, lips; and pores that break it up.
        float ax = abs(headPoint.x), front = smoothstep(20,60,headPoint.z);
        float lips = exp(-pow((headPoint.y+62)/8.5,2)-pow(ax/22,2)*1.2)*front;
        float zone = max(exp(-pow(ax/13,2)-pow((headPoint.y+22)/22,2)), .75*exp(-pow(ax/34,2)-pow((headPoint.y-42)/20,2)))*front;
        shadeRough = saturate(shadeRough - .10*zone - .13*lips);
        float mm = length(fwidth(headPoint)), near = 1-smoothstep(.10,.34,mm);
        if (near > 0) {
            float eyes = exp(-pow((ax-32)/17,2)-pow(headPoint.y/9,2))*front;
            float cheek = exp(-pow((ax-24)/22,2)-pow((headPoint.y+30)/20,2))*front;
            float4 s = portraitPores(headPoint,.82) + .55*portraitPores(headPoint+37,.47);
            float k = near*(.45+.55*max(cheek,zone))*(1-lips)*(1-.85*eyes);
            float3 slope = s.x*normalize(gBones[6][0].xyz) + s.y*normalize(gBones[6][1].xyz) + s.z*normalize(gBones[6][2].xyz);
            N = normalize(N + (slope - N*dot(slope,N))*k*.085);
            baseColor *= 1 - .10*k*saturate(s.w);
        }
    }
    if (scalp) shadeRough = .94;
    float strandId = 0, strandAt = 0;
    if (raw == 106) {
        // Each fibre is a small cylinder with its own shade; roots sit in the dark.
        strandCover(i.col, strandId, strandAt);
        baseColor *= lerp(.66,1.34,strandId) * lerp(.70,1.0,smoothstep(.0,.18,i.col.x));
        N = normalize(N + normalize(i.tan.xyz)*strandAt*.9);
        baseColor *= lerp(.50,1.06,ao);                // the lower layers are shaded from lamps as well as from the sky
        shadeRough = .88;
    }
    float3 c = shadeSurface(N, i.wpos, baseColor, shadeRough, metallic, ao, i.clip.xy, sss);

    float3 V = normalize(gCamPos.xyz - i.wpos);
    float3 L = gLightDir.xyz;
    float  NoV = saturate(dot(N, V));
    float  NoL = dot(N, L);
    float  sh  = shadowFactor(i.wpos, N, saturate(NoL));

    if (skin)
    {
        // Blood in the shadow. The scatter table softens the terminator;
        // this tints what is left so a cheek in shade goes red, not grey.
        float blood = saturate(-NoL) * (portrait ? .41 : 1.0);
        c *= lerp(float3(1.0, 1.0, 1.0), float3(1.18, 0.82, 0.72), blood * 0.40);

        // Oil layer. Skin is a rough body under a thin smoother coat; one
        // roughness cannot be both, which is why a face goes waxy or chalk.
        float3 H = normalize(V + L);
        float oil = pow(saturate(dot(N, H)), 72.0) * saturate(NoL) * sh;
        c += gLightColor.rgb * oil * (portrait ? .085 : .11);

        // Fill from the sky, on the side the sun does not reach, and a rim
        // of the same sky so the silhouette is not a flat cutout.
        float fill = saturate(-NoL * 0.45 + 0.18);
        c += gSky.rgb * baseColor * fill * (portrait ? .07 : 0.22);
        float rim = pow(1.0 - NoV, 2.6) * saturate(0.35 + NoL);
        c += (gSky.rgb * 0.65 + gLightColor.rgb * 0.12 * sh) * rim * (portrait ? .06 : .40);

        // Thin skin in backlight: ears, nose wings, lips. Curvature is the
        // same estimate the Penner table uses, so a cheek (broad) stays
        // dark and a small feature glows red when the sun is behind it.
        float curv = length(fwidth(N)) / max(length(fwidth(i.wpos)), 1e-5);
        float thin = saturate((curv - 8.0) / 14.0);
        float back = saturate(-NoL);
        c += baseColor * float3(1.15, 0.28, 0.12) * back * thin * gLightColor.rgb * lerp(0.45, 1.0, sh) * (portrait ? .055 : .17);
        if (portrait) {
            // Only a breath of extra sky. More, and the face shines in a shadow
            // that everything round it lies in, and looks cut out and pasted.
            c += baseColor*gSky.rgb*.09*ao*saturate(.55+.45*NoV);
        }
    }
    else if (raw == 106)
    {
        // Light runs along a fibre: a white lobe off its surface and a wider,
        // coloured one that went through it, both moved towards root or tip by
        // the scales, and each fibre a little out of step with the next.
        float3 T = fiberDir(N, i.tan);
        float jitter = (strandId - .5)*.16;
        float open = sh*smoothstep(-.35,.55,NoL)*lerp(.6,1.0,ao);
        c += gLightColor.rgb*(kajiya(T,L,V,90.0,N*(.07+jitter))*.030 + baseColor*kajiya(T,L,V,16.0,N*(-.10+jitter))*.30)*open;
        c += gSky.rgb*(baseColor*.55 + .012)*kajiya(T,float3(0,1,0),V,10.0,N*jitter)*ao;
        c += baseColor*gLightColor.rgb*sh*pow(saturate(dot(V,-L)),4.0)*.55;   // sun through the edge of the hair
    }
    else if (raw == SLICE_UNIQUE_CLOTH)
    {
        // The fill every forge garment gets (below), then the fibres' sheen:
        // from the sun where it is not shadowed, from the sky at grazing view.
        // Its colour is the cloth's own, lifted - a dyed fibre scatters its dye.
        float up = saturate(N.y * 0.5 + 0.5);
        float fill = saturate(0.42 - NoL * 0.45) * lerp(0.35, 1.0, up) * ao;
        c += gSky.rgb * baseColor * fill * 0.12;
        float3 H = normalize(V + L);
        float3 tint = lerp(baseColor, sqrt(max(baseColor, 0.0)), 0.55);
        float sheen = sheenLobe(saturate(dot(N, H)), saturate(NoL), max(NoV, 0.05), 0.42);
        c += tint * gLightColor.rgb * sheen * saturate(NoL) * sh * 0.85;
        float graze = pow(1.0 - NoV, 3.0);
        c += tint * gSky.rgb * graze * ao * 0.16;
    }
    else if (raw == SLICE_UNIQUE)
    {
        // The same fill the face gets, for the same reason: the one person the
        // player looks at all day must not go to a black cut-out every time the
        // sun is behind them. Sky on the side the sun misses, weighted up, and
        // a thin rim of it so dark kit separates from a dark street.
        float up = saturate(N.y * 0.5 + 0.5);
        float fill = saturate(0.42 - NoL * 0.45) * lerp(0.35, 1.0, up) * ao;
        c += gSky.rgb * baseColor * (1.0 - metallic) * fill * 0.60;
        float rim = pow(1.0 - NoV, 3.0) * saturate(0.45 + NoL * 0.5) * ao;
        c += gSky.rgb * rim * lerp(0.10, 0.22, saturate(1.0 - roughness));
    }
    else if (raw == SLICE_TONGUE)
    {
        float3 H = normalize(V + L);
        c += gLightColor.rgb * pow(saturate(dot(N, H)), 24.0) * saturate(NoL) * 0.12;
    }
    else if (nail)
    {
        float3 H = normalize(V + L);
        c += gLightColor.rgb * pow(saturate(dot(N, H)), 36.0) * saturate(NoL) * sh * 0.35;
    }
    else if (raw == SLICE_TEETH || raw == SLICE_LOWERTEETH)
    {
        float3 H = normalize(V + L);
        c += gLightColor.rgb * pow(saturate(dot(N, H)), 48.0) * saturate(NoL) * sh * 0.22;
    }
    else if (hair)
    {
        float3 T = fiberDir(N, i.tan);
        float primary = kajiya(T, L, V, 48.0, N * 0.08);
        float secondary = kajiya(T, L, V, 28.0, N * -0.12);
        c += gLightColor.rgb * primary * saturate(NoL + 0.15) * sh * 0.55;
        c += baseColor * gLightColor.rgb * secondary * saturate(NoL + 0.25) * sh * 0.35;
        float rim = pow(1.0 - NoV, 2.2);
        c += gSky.rgb * rim * 0.18;
    }
    else if (eye)
    {
        // Cornea: one sharp highlight and a little sky, on top of a surface
        // that does not scatter. That pair is most of what makes an eye
        // look wet instead of painted on.
        float3 H = normalize(V + L);
        float gloss = pow(saturate(dot(N, H)), 220.0) * saturate(NoL) * sh;
        float F = 0.04 + 0.96 * pow(1.0 - NoV, 5.0);
        c += gLightColor.rgb * gloss * (raw == SLICE_IRIS ? 1.6 : 0.7);
        c += gSky.rgb * F * 0.45;
    }

    if (portrait && headPoint.z>53) {
        float2 eyeUV = float2(abs(headPoint.x)-(raw==105 ? 32.2:31.7),headPoint.y);
        float facing = smoothstep(.16,.73,NoV);
        float light = saturate(dot(gSky.rgb,float3(.26,.58,.16))*2.7+.09);
        float radius = max(0,1-eyeUV.x*eyeUV.x/192.0);
        float opening = smoothstep(.15,.8,radius)*(1-smoothstep(3.35,5.5,abs(eyeUV.y)/max(.14,radius)));
        float wet = (1-blinkWeight(gCamPos.w))*opening*facing;
        // The corneal reflection moves with view and light, independently
        // of the iris. Attenuate in darkness and behind the upper lid.
        float side = headPoint.x<0 ? -1 : 1;
        float2 localView=float2(dot(V,gBones[6][0].xyz),dot(V,gBones[6][1].xyz));
        float2 catchUV = float2(eyeUV.x*side,eyeUV.y) - localView*4.0 - float2(1.10,.72);
        float glint = exp(-dot(catchUV,catchUV)*2.18);
        float sky = exp(-dot(catchUV*float2(.28,1.13),catchUV*float2(.28,1.13)));
        c += wet*light*(float3(.045,.072,.093)*sky + .55*glint + baseColor*.35);
        float lip = 1-smoothstep(6,12,abs(headPoint.y+62));
        c += float3(.014,.008,.007)*lip*(1-smoothstep(16,26,abs(headPoint.x)))*light;
    }
    c = applyFog(c, i.wpos);
    return float4(c, 1.0);
}
