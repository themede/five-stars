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
    float4 rest  : TEXCOORD6;   // xyz bind pose, w share of the arm bones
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
    applyFaceMotion(bindPos, bindNrm, i.mat.w, i.col);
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

    float4 b = (float4)plainBones(i.bones);
    o.rest = float4(i.pos, dot(i.weight, step(9,b)*step(b,12) + step(14,b)*step(b,17) + step(32,b)));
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
#define SLICE_BODY 115          // the anatomical body: its maps hold the finished skin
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
    float x = abs(p.x);
    float2 e = float2(x-(female ? 32.2 : 31.7),p.y);
    if (abs(e.y)<12 && abs(e.x)<18) {
        float2 gaze = clamp(gFaceEyes.zw*float2(12.5,11), float2(-3.6,-1.6), float2(3.6,1.4)) - float2(0,female ? .45 : .90);
        if (p.x < 0) gaze.x = gFaceEyes.z*12.5;
        float curve = saturate(1-e.x*e.x/205);
        float hi = (female ? 6.1:4.6)*curve-.82;
        float lo = -(female ? 4.7:4.1)*curve-.54;
        float blink = saturate(p.x > 0 ? gFaceEyes.x : gFaceEyes.y);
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
    float open = saturate(gFaceMouth.x*2.6);
    float seam = p.y + 62.0 - .9*smoothstep(9,26,x);
    float arch = saturate(1-x*x/543);
    float gap = (1-smoothstep(.10,1.27,abs(seam)-1.08*arch*open)) * arch * smoothstep(.08,.43,open);
    float tooth = smoothstep(.18,.85,seam)*smoothstep(.45,.76,open)*(1-smoothstep(11,19,x));
    base=lerp(base,lerp(float3(.047,.008,.009),float3(.49,.39,.31),tooth),gap);
}

// ------------------------------------------------------------------ an eyeball
// Painted here, not in the atlas: at a hand's breadth the iris is still sharp,
// and it sits behind the cornea, so it shifts with the view as a real one does.
float eyeHash(float2 p) { return frac(sin(dot(p,float2(127.1,311.7)))*43758.5453); }
// Value noise round the pupil: `cells` fibres to a turn, no seam.
float eyeFibre(float turn, float cells, float r) {
    float2 q = float2(turn*cells, r), i = floor(q), f = q-i; f = f*f*(3-2*f);
    float a = fmod(i.x,cells), b = fmod(i.x+1,cells);
    return lerp(lerp(eyeHash(float2(a,i.y)),eyeHash(float2(b,i.y)),f.x), lerp(eyeHash(float2(a,i.y+1)),eyeHash(float2(b,i.y+1)),f.x), f.y);
}
float eyeNoise(float2 p) {
    float2 i = floor(p), f = p-i; f = f*f*(3-2*f);
    return lerp(lerp(eyeHash(i),eyeHash(i+float2(1,0)),f.x), lerp(eyeHash(i+float2(0,1)),eyeHash(i+1),f.x), f.y);
}
float3 eyeSrgb(float r, float g, float b) { return pow(float3(r,g,b),2.2); }

float3 irisColour(float2 p, bool woman, float side) {
    float r = length(p), turn = atan2(p.y,p.x)/6.2831853 + .5 + (side > 0 ? .37 : 0);
    turn = frac(turn);
    float fibre = .55*eyeFibre(turn,58,r*2.6) + .45*eyeFibre(turn,131,r*4.1+7), crypt = eyeFibre(turn,23,r*4.6+3);
    float3 outerC = woman ? eyeSrgb(.23,.29,.28) : eyeSrgb(.29,.34,.37);
    float3 midC   = woman ? eyeSrgb(.38,.45,.41) : eyeSrgb(.46,.51,.53);
    float3 inC    = woman ? eyeSrgb(.49,.42,.25) : eyeSrgb(.47,.42,.34);
    float3 rimC   = woman ? eyeSrgb(.10,.14,.15) : eyeSrgb(.13,.17,.21);
    float3 c = lerp(inC, midC, smoothstep(.36,.60, r + .20*(fibre-.5)));
    c = lerp(c, outerC, smoothstep(.62,.95, r + .10*(fibre-.5)));
    c *= .60 + .80*fibre;
    c *= 1 - .38*smoothstep(.62,.86,crypt)*smoothstep(.35,.5,r);
    c = lerp(c, rimC, smoothstep(.80,.99,r)*.88);
    float hole = .275 + .20*saturate(gFaceMore.x);
    return c*smoothstep(hole-.025, hole+.035, r) + .0015;
}

// The lids' edges over the ball, millimetres from its centre: x outwards.
float2 lidEdges(float x, bool woman, float2 shut, bool anat) {
    float up = woman ? 2.7-(x > 0 ? .034:.050)*x*x : 3.4-(x > 0 ? .046:.036)*x*x;
    float lo = woman ? -5.2+(x > 0 ? .027:.017)*x*x : -4.3+(x > 0 ? .019:.012)*x*x;
    if (anat) {
        up = woman ? 4.15-(x > 0 ? .0181:.0267)*x*x : 3.35-(x > 0 ? .0160:.0206)*x*x;
        lo = woman ? -5.26+(x > 0 ? .0390:.0185)*x*x : -5.26+(x > 0 ? .0363:.0207)*x*x;
    }
    float meet = lerp(lo,up,anat ? .06 : .14);
    return float2(lerp(up,meet,shut.x), lerp(lo,meet,shut.y));
}

struct EyeSurface { float3 base, N; float rough, ao, clear; };
EyeSurface eyeball(float3 rest, int tag, float3 V) {
    EyeSurface e;
    bool woman = faceIsWoman(tag);
    float side = rest.x < 0 ? -1.0 : 1.0, R = woman ? 5.45 : 5.65;
    float3 q = (rest-faceBallAt(tag,side))*1000.0;          // the ball as modelled: it looks along +z
    float3 hx = normalize(gBones[6][0].xyz), hy = normalize(gBones[6][1].xyz), hz = normalize(gBones[6][2].xyz);
    float3 v = gazeUnturn(float3(dot(V,hx),dot(V,hy),dot(V,hz)),side);
    float3 h = gazeTurn(q,side);
    float rho = length(q.xy), glass = 1-smoothstep(R-.35,R+.65,rho);

    float3 bulge = normalize(float3(q.xy, max(q.z-5.24,.1))), n = normalize(lerp(normalize(q),bulge,glass));
    // Through the cornea to the iris behind it.
    float3 ray = refract(-v,bulge,1/1.34);
    float2 at = q.xy + ray.xy*((10.05-q.z)/min(ray.z,-.25))*step(q.z,99);
    float r = length(at)/R;
    float3 iris = irisColour(at/R, woman, side);
    float3 l = gazeUnturn(float3(dot(gLightDir.xyz,hx),dot(gLightDir.xyz,hy),dot(gLightDir.xyz,hz)),side);
    iris *= 1 + .55*dot(at/R, -l.xy)*saturate(l.z+.3);                        // light gathers on the far side of the bowl

    float out_ = h.x*side, red = smoothstep(6.5,13.5,abs(h.x)+.25*abs(h.y));
    float3 white = lerp(eyeSrgb(.75,.72,.71), eyeSrgb(.74,.58,.55), .8*red);
    float2 w = float2(atan2(q.y,q.x*side)*5.5, rho*.42);
    float vein = abs(eyeNoise(w*float2(2.1,1.1)+9*eyeNoise(w*1.3)) - .5);
    white = lerp(white, eyeSrgb(.70,.36,.34), (1-smoothstep(.0,.045,vein))*.42*smoothstep(6.5,11,rho));
#ifdef STREET_SKIN
    iris = dot(iris,float3(.3,.6,.1))*gsIris.rgb/max(dot(gsIris.rgb,float3(.3,.6,.1)),.02)*(.35 + 2.2*dot(gsIris.rgb,float3(.3,.6,.1)));
#endif
    e.base = lerp(white, iris, 1-smoothstep(R-.45,R+.30,rho));
    e.clear = glass;
    e.rough = lerp(.20,.055,glass);

    // The lids shade the ball: most of the look of an eye that sits in a head.
    float2 lid = lidEdges(out_, woman, lidClosure(side, tag), faceIsAnat(tag));
    float above = saturate((lid.x-h.y+.15)/3.6), below = saturate((h.y-lid.y+.2)/1.5);
    e.ao = lerp(.30,1,pow(above,.62))*lerp(.62,1,below)*lerp(1,.62,smoothstep(8.5,13,abs(h.x)));
    float3 hn = gazeTurn(n,side);
    // a line of tears along the lower lid
    float tear = exp(-pow((h.y-lid.y-.15)/.34,2)); hn = normalize(hn + float3(0,.45*tear,0)); e.rough = lerp(e.rough,.07,tear);
    e.N = normalize(hn.x*hx + hn.y*hy + hn.z*hz);
    return e;
}

// Folds a face makes as it moves: slopes of the skin in millimetres per
// millimetre, head frame; z is how deep in a fold the point lies.
float3 faceFolds(float3 p, bool woman) {
    float x = abs(p.x), side = p.x < 0 ? -1.0 : 1.0, deep = woman ? .6 : 1.0;
    float3 g = 0;
    // the forehead, when the brows go up
    float raise = saturate(max(gFaceBrow.x*(1-smoothstep(22,40,x)), gFaceBrow.y*smoothstep(8,26,x)))*deep;
    if (raise > .02 && p.y > 18) {
        float w = (p.y + 2.2*sin(x*.11+1.0) + 1.2*sin(p.x*.23))/7.6, s, c; sincos(6.2832*w,s,c);
        float a = raise*smoothstep(20,29,p.y)*(1-smoothstep(47,58,p.y))*(1-smoothstep(38,54,x))*saturate(.65+.6*sin(p.x*.13+floor(w)*2.3));
        float cut = pow(.5+.5*c,4.0); g.y += .85*a*s*cut*1.6; g.z += a*cut;
    }
    // between the brows, when they come together
    float knit = max(gFaceBrow.z,0)*deep;
    if (knit > .02) {
        float d = (x-5.2-.10*(p.y-12))/1.5, a = knit*exp(-d*d)*smoothstep(2,9,p.y)*(1-smoothstep(21,30,p.y));
        g.x += side*d*a*.85; g.z += a;
    }
    // round the outer corner of the eye
    float squeeze = saturate(max(gFaceBrow.w,0)*.9 + .25*max(gFaceMouth.z,0))*lerp(.8,1.0,deep);
    float2 q = float2(x-42.0, p.y+2.0); float r = length(q);
    if (squeeze > .02 && q.x > 0) {
        float s, c, turn = atan2(q.y,q.x); sincos(turn*11.0+.8,s,c);
        float cut = pow(.5+.5*c,3.0), a = squeeze*smoothstep(4,7.5,r)*(1-smoothstep(13,20,r))*(1-smoothstep(.8,1.3,abs(turn)));
        g.xy += float2(-side*q.y,q.x)/max(r,1.0)*s*cut*a*.8; g.z += a*cut*.8;
    }
    // from the wing of the nose past the corner of the mouth
    float grin = saturate(max(gFaceMouth.z,0) + .5*gFaceMore.y);
    if (grin > .02 && p.y < -30 && p.y > -72) {
        float t = (-36.0-p.y)/30.0, line_ = 20.0 + 15.5*pow(saturate(t),.8), d = (x-line_)/2.3;
        float a = grin*exp(-d*d)*smoothstep(-.12,.12,t)*(1-smoothstep(.72,1.12,t));
        g.x += side*d*a*.75; g.z += a*.8;
    }
    return g;
}

// ------------------------------------------------------------------ the rain
// How wet this point of the body is, from the six places WetBody.h keeps, by
// where it lies on the mesh as it was modelled. Cloth takes water in patches
// with a crooked edge, so it creeps down a back and up from a hem.
float bodyWetAt(float3 rest, bool head)
{
    float y = rest.y, w;
    if (head) w = gBodyWet.x;
    else {
        bool arm = abs(rest.x) > .235;
        w = lerp(gBodyWet.z, gBodyWet.y, smoothstep(1.20, 1.42, y));
        if (!arm) {
            w = lerp(gBodyWet.w, w, smoothstep(.82, .98, y));
            w = lerp(gBodyWetLow.x, w, smoothstep(.38, .60, y));
            w = lerp(gBodyWetLow.y, w, smoothstep(.07, .13, y));
        }
        float2 q = float2(rest.x + rest.z*.8, y);
        float n = .65*eyeNoise(q*float2(17,9)) + .35*eyeNoise(q*float2(61,37) + 5);
        w = smoothstep(n*.55, n*.55 + .45, w);
    }
    return w;
}

// Drops standing on skin, some of them on their way down. Millimetres, head
// frame; xy the slope, z how much of a drop is here.
float3 skinBeads(float3 p, float amount)
{
    float3 sum = 0;
    for (int k = 0; k < 2; ++k) {
        float cell = k ? 3.1 : 6.3;
        float2 q = float2(p.x + (k ? 11.3 : 0) + .35*p.z, p.y)/cell;
        float lane = eyeHash(float2(floor(q.x), 3+k));
        if (lane > .74) q.y += gCamPos.w*(lane-.6)*4.0;
        float2 id = floor(q), f = q-id-.5;
        float r = eyeHash(id+7.1*k);
        f -= .30*(float2(eyeHash(id+1.7), eyeHash(id+4.9))-.5);
        float size = (.16+.26*r)*step(1-.62*amount, eyeHash(id+9.3));
        float d = length(f);
        if (d < size) { float u = d/size; sum += float3(-f/max(size,.01)*u*.9, 1)*(1-u*u*u*u); }
    }
    return sum;
}

float4 PSMain(VSOut i) : SV_Target
{
    float3 N = normalize(i.nrm);
    float3 baseColor = i.col * gTint.rgb;

    float roughness = i.mat.x;
    float metallic  = i.mat.y;
    float ao        = faceIsHead((int)(i.mat.w * 255.0 + 0.5)) ? 1.0 : i.mat.z;     // a head has it in its map

    // mat.w is a 0..1 byte. 0..6 are detail slices; 8 and 9 are the eye.
    int raw = (int)(i.mat.w * 255.0 + 0.5);
    int slice = clamp(raw, 0, 6);
    if (raw == SLICE_LOWERLIP || raw == SLICE_LIDUP || raw == SLICE_LIDLO ||
        raw == SLICE_GUM || raw == SLICE_LOWERGUM) slice = 0;
    if (raw == SLICE_LASHUP || raw == SLICE_LASHLO) slice = SLICE_HAIR;
    bool eye = (raw == SLICE_SCLERA || raw == SLICE_IRIS || raw == SLICE_UNIQUE_EYE);
    bool portrait = faceIsHead(raw), live = faceIsLive(raw), ball = faceIsBall(raw);
    float3 headPoint = portraitLocal(i.rest.xyz,raw);
    bool newHead = lvNewHead(raw,i.rest.xyz,i.rest.w);
    float3 faceAt = newHead ? lvHeadOf(i.rest.xyz) : headPoint;
    bool anat = faceIsAnat(raw) || raw == SLICE_BODY;     // forge/lib/anatomy, head and body
    bool unique = (portrait || raw == SLICE_BODY || raw==106 || raw == SLICE_UNIQUE || raw == SLICE_UNIQUE_SKIN || raw == SLICE_UNIQUE_EYE || raw == SLICE_UNIQUE_CLOTH) && !ball;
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
#ifdef STREET_SKIN
            streetSkin(raw, headPoint, portrait, normalize(i.nrm), normalize(gBones[6][0].xyz), normalize(gBones[6][1].xyz), N, baseColor, roughness, ao);
#else
            if (raw==SLICE_UNIQUE_CLOTH && any(gTint.rgb!=float3(1,1,1))) {
                // Tint a dyed fabric by its luminance without losing the yarn.
                float yarn=dot(baseColor,float3(.26,.58,.16));
                float3 jacket=gTint.rgb*clamp(3.7*yarn+.062,.04,1.35);
                // light wool stays undyed: the sleeves, the stripes, the stars of the yoke
                jacket=lerp(jacket,baseColor,.85*smoothstep(.30,.52,yarn));
                float3 jeans=baseColor*lerp(float3(.77,.82,.95),gTint.rgb,.28);
                baseColor=lerp(jeans,jacket,smoothstep(.922,.934,i.rest.y));
            } else if (raw==SLICE_UNIQUE_SKIN || raw==SLICE_BODY) {
                baseColor *= gDetailParams.rgb;     // bare hands go with the face, not with the jacket
            } else {
                baseColor *= portrait && !anat ? lerp(gTint.rgb, pow(max(gTint.rgb,.1),3), smoothstep(.60,.72,roughness)) : gTint.rgb;
            }
#endif
            if (portrait && !live) expression(headPoint,i.uv,raw==105,baseColor,roughness);
            if (portrait && headPoint.z > 30 && (!live || headPoint.y > -25 || i.col.z < .02)) {
                float3 fold = faceFolds(headPoint,faceIsWoman(raw));
                N = normalize(N - fold.x*normalize(gBones[6][0].xyz) - fold.y*normalize(gBones[6][1].xyz));
                baseColor *= 1 - float3(.20,.27,.30)*fold.z; ao *= 1 - .35*saturate(fold.z);
            }
        }
    }
    else if (ball)
    {
        EyeSurface e = eyeball(i.rest.xyz,raw,normalize(gCamPos.xyz-i.wpos));
        baseColor = e.base; N = e.N; roughness = e.rough; metallic = 0; ao = e.ao;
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
    // Somebody with a wetness of their own (gBodyWetLow.w) goes by that: the
    // street says nothing about a man who has just come out of a door.
    if (portrait && !anat && max(i.mat.y, i.mat.x) > .004 && i.mat.z < .999) {
        // The head wears strands (HeadHair): hair painted on it gives way to the skin of the forehead, whose v is in mat.z (u is the middle).
        // mat.y: loose locks on the forehead; mat.x: the crown, where a parting shows the scalp.
        float3 bare = gSurfAlbedo.SampleLevel(gDetailSamp, float2(.5, i.mat.z), 5).rgb * gTint.rgb;
        float stroke = smoothstep(.80,.58, dot(baseColor,float3(.2126,.7152,.0722))/max(dot(bare,float3(.2126,.7152,.0722)),1e-3));
        float fore = i.mat.y, top = i.mat.x;
        stroke = max(stroke, smoothstep(.60,.68,roughness));                 // the paint is rougher than skin
        baseColor = lerp(baseColor, lerp(bare*.93, lerp(baseColor,bare,.50), top), stroke*max(fore,top));
        roughness = lerp(roughness, .52, fore*stroke);
        ao = lerp(ao, max(ao, .85), max(fore,top));                          // the map has the shadow of the old hair in it
    }
    bool scalp = portrait && !anat && roughness > .69;
    bool own = gBodyWetLow.w > .5, hairy = scalp || raw == 106 || slice == SLICE_HAIR;
    bool bareSkin = !hairy && (portrait || raw == SLICE_BODY || raw == 0 || raw == SLICE_UNIQUE_SKIN || raw == SLICE_LOWERLIP || (raw >= 40 && raw <= 44));
    float soak = 0, film = 0, wet = 0;                 // wet: rain on the skin, for livingSkin()
    if (!own) {                                        // cloth and hair drink the water and turn dark, skin shines
        wet = ball ? 0 : saturate(gWet.x) * lerp(0.45, 1.0, saturate(N.y * 0.5 + 0.5));
        baseColor *= lerp(1.0, bareSkin ? 0.93 : 0.68, wet);
        roughness  = lerp(roughness, bareSkin ? 0.30 : 0.10, wet);
    } else if (!ball && !eye) {
        soak = bodyWetAt(i.rest.xyz, portrait || raw == 106);
        film = gBodyWetLow.z * lerp(.45, 1.0, saturate(N.y*.5+.5));
        if (bareSkin) {
            // Skin takes no water in: it carries it, in a sheet and in drops.
            soak = 0;
            film = max(film, .35*gBodyWet.x);
            wet = film;
            baseColor *= 1 - .08*film;
            roughness = lerp(roughness, .24, .75*film);
        } else if (hairy) {
            baseColor *= lerp(1.0, .46, soak);
        } else {
            // Water between the fibres: darker and deeper in colour, and the nap
            // lies down. It shines only where water stands on it.
            float grey = dot(baseColor, float3(.2126,.7152,.0722));
            baseColor = max(lerp(grey.xxx, baseColor, 1 + .22*soak), 0) * lerp(1.0, .44, soak);
            roughness = lerp(roughness, lerp(min(roughness,.56), .27, film*saturate(N.y*.7+.5)), soak);
            if (i.rest.y < .12) roughness = lerp(roughness, .17, soak);
        }
    }

    // Only skin scatters. Eyes are wet glass over a pigment, hair is a fibre,
    // cloth is cloth. The slice the vertex carries already says which.
    bool skin = ((portrait && !scalp) || raw == 0 || raw == SLICE_LOWERLIP || raw == SLICE_LIDUP || raw == SLICE_LIDLO ||
                 raw == SLICE_GUM || raw == SLICE_LOWERGUM || (raw >= 40 && raw <= 44) ||
                 raw == SLICE_UNIQUE_SKIN || raw == SLICE_BODY);
    bool hair = (raw == SLICE_HAIR || raw == SLICE_HAIRCARD || raw == SLICE_LASHUP || raw == SLICE_LASHLO);
    float sss = skin ? (portrait || raw == SLICE_UNIQUE_SKIN || raw == SLICE_BODY ? 2.0 : 1.0) : 0.0;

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

    if (raw == SLICE_UNIQUE_SKIN) {
        // Hands take the complexion of the face: painted alone they came out
        // orange, and the baked shade of a cupped palm nearly black.
        baseColor = max(lerp(dot(baseColor,float3(.2126,.7152,.0722)).xxx, baseColor, .66), 0) * float3(1.0,1.03,1.08);
        ao = lerp(1.0, ao, .55);
    }
    if (portrait && skin) {
        // The portraits were lit warm; under the game's own sun that is orange.
        if (!anat) baseColor = max(lerp(dot(baseColor,float3(.2126,.7152,.0722)).xxx, baseColor, .84), 0) * float3(.985,1.0,1.03);
        ao = anat ? max(pow(max(ao,.02), 1.35), .20) : lerp(1.0, ao, .62);       // the plates of the portraits hold a part of that shade already
        // Shine where a face has it: brow, nose, lips; and pores that break it up.
        float ax = abs(headPoint.x), front = smoothstep(20,60,headPoint.z);
        float lips = exp(-pow((headPoint.y+62)/8.5,2)-pow(ax/22,2)*1.2)*front;
        float zone = max(exp(-pow(ax/13,2)-pow((headPoint.y+22)/22,2)), .75*exp(-pow(ax/34,2)-pow((headPoint.y-42)/20,2)))*front;
        shadeRough = saturate(shadeRough - (anat ? .02*zone - .085 : .10*zone + .13*lips));     // the maps of the anatomical head have the oil in them
        float mm = length(fwidth(headPoint)), near = 1-smoothstep(.10,.34,mm);
        if (near > 0) {
            float eyes = exp(-pow((ax-32)/17,2)-pow(headPoint.y/9,2))*front;
            float cheek = exp(-pow((ax-24)/22,2)-pow((headPoint.y+30)/20,2))*front;
            float4 s = portraitPores(headPoint,.82) + .55*portraitPores(headPoint+37,.47);
            float k = near*(anat ? .35 : 1.0)*(.45+.55*max(cheek,zone))*(1-lips)*(1-.85*eyes);
            float3 slope = s.x*normalize(gBones[6][0].xyz) + s.y*normalize(gBones[6][1].xyz) + s.z*normalize(gBones[6][2].xyz);
            N = normalize(N + (slope - N*dot(slope,N))*k*.085);
            baseColor *= 1 - .10*k*saturate(s.w);
        }
    }
    if (portrait && skin && film > .02 && headPoint.z > -20) {
        float mm = length(fwidth(headPoint)), near = 1-smoothstep(.25,.9,mm);
        if (near > 0) {
            float3 bead = skinBeads(headPoint, film)*near;
            float3 slope = bead.x*normalize(gBones[6][0].xyz) + bead.y*normalize(gBones[6][1].xyz);
            N = normalize(N - (slope - N*dot(slope,N))*.85);
            shadeRough = lerp(shadeRough, .07, saturate(bead.z));
        }
    }
    if (scalp) shadeRough = lerp(.94, .40, soak);
    float strandId = 0, strandAt = 0;
    if (raw == 106) {
        // Each fibre is a small cylinder with its own shade; roots sit in the dark.
        strandCover(i.col, strandId, strandAt);
        baseColor *= lerp(.66,1.34,strandId) * lerp(.70,1.0,smoothstep(.0,.18,i.col.x));
        N = normalize(N + normalize(i.tan.xyz)*strandAt*.9);
        baseColor *= lerp(.50,1.06,ao);                // the lower layers are shaded from lamps as well as from the sky
        shadeRough = lerp(.88, .38, soak);             // wet strands lie together and shine as one
    }
    if (skin && raw != SLICE_GUM && raw != SLICE_LOWERGUM && !(live && i.col.z > .8 && headPoint.y < -25)) {
        gRainOnSkin = wet;
        livingSkin(i.rest.xyz, i.rest.w, portrait || newHead, faceAt, i.wpos, N, baseColor, shadeRough);
    }
    if (skin) gFleshN = normalize(i.nrm);
    if (portrait || newHead) {
        // The edge of the lower lid is a shelf that looks straight up, under the brow and the upper lid. No shadow map is
        // fine enough to say so, and every street lamp drew an orange line along it.
        float3 at = i.rest.xyz*1000.0 - (newHead ? float3(sign(i.rest.x)*31.5,1690,85.5) : 1000.0*faceBallAt(raw,i.rest.x < 0 ? -1.0 : 1.0));
        float3 up = normalize(gBones[6][1].xyz);
        gHood = float4(up, (1-smoothstep(15,18,abs(at.x)))*smoothstep(-9,-7,at.y)*(1-smoothstep(2,5,at.y))*smoothstep(-6,-2,at.z)*smoothstep(.12,.40,dot(gFleshN,up)));
    }
    float3 c = shadeSurface(N, i.wpos, baseColor, shadeRough, metallic, ao, i.clip.xy, sss);

    float3 V = normalize(gCamPos.xyz - i.wpos);
    float3 L = gLightDir.xyz;
    float  NoV = saturate(dot(N, V));
    float  NoL = dot(N, L);
    float  sh  = shadowFactor(i.wpos, N, saturate(NoL));

    if (skin)
    {
        // A hand is lit by the same rules as the face it is held up to.
        bool living = portrait || raw == SLICE_UNIQUE_SKIN || raw == SLICE_BODY;
        // Blood in the shadow. The scatter table softens the terminator;
        // this tints what is left so a cheek in shade goes red, not grey.
        float blood = saturate(-NoL) * (living ? .41 : 1.0);
        c *= lerp(float3(1.0, 1.0, 1.0), float3(1.18, 0.82, 0.72), blood * 0.40);

        // The oil on a face is the second lobe in pbr.hlsli; bare arms and old bodies keep the added one.
        float3 H = normalize(V + L);
        if (!living) c += gLightColor.rgb * pow(saturate(dot(N, H)), 72.0) * saturate(NoL) * sh * .11;

        // Fill from the sky, on the side the sun does not reach, and a rim
        // of the same sky so the silhouette is not a flat cutout.
        float fill = saturate(-NoL * 0.45 + 0.18);
        c += gSky.rgb * baseColor * fill * (living ? .07 : 0.22);
        float rim = pow(1.0 - NoV, 2.6) * saturate(0.35 + NoL);
        c += (gSky.rgb * 0.65 + gLightColor.rgb * 0.12 * sh) * rim * (living ? .06 : .40);

        // Light through thin flesh. On a face that is the ear and nothing else: guessed from
        // curvature it lit every fold, the corners of the eyes and the throat orange.
        float thin, back = saturate(-NoL);
        if (portrait || newHead) thin = smoothstep(66,76,abs(faceAt.x)) * smoothstep(-52,-40,faceAt.y) * (1-smoothstep(20,34,faceAt.y));
        else if (living) thin = 0;                    // guessed from curvature it lit the belly, the armpit and every drop of sweat
        else { float curv = length(fwidth(gFleshN)) / max(length(fwidth(i.wpos)), 1e-5); thin = saturate((curv - 8.0) / 14.0); }
        c += baseColor * float3(1.15, 0.28, 0.12) * back * thin * gLightColor.rgb * lerp(0.45, 1.0, sh) * (living ? .055 : .17);
        if (living) {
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
        float nap = 1.0 - .85*soak;                     // wet fibres do not stand up
        c += tint * gLightColor.rgb * sheen * saturate(NoL) * sh * 0.85 * nap;
        float graze = pow(1.0 - NoV, 3.0);
        c += tint * gSky.rgb * graze * ao * 0.16 * nap;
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

    if (ball) {
        // The lids keep the sun off the top of the ball. A soft window hangs in
        // the cornea wherever the light is, as in any photograph of a face.
        float light = saturate(dot(gSky.rgb,float3(.26,.58,.16))*2.7+.09);
        c *= lerp(.55,1,ao);
        c += baseColor*light*.24*ao;
        float side = i.rest.x < 0 ? -1.0 : 1.0;
        float3 mirror = reflect(-V,N), up = normalize(gBones[6][1].xyz), across = normalize(gBones[6][0].xyz);
        float2 pane = float2(dot(mirror,across)+.16, dot(mirror,up)-.42);
        float window = (1-smoothstep(.13,.21,abs(pane.x)))*(1-smoothstep(.12,.20,abs(pane.y)))*smoothstep(.012,.03,abs(pane.x+.02));
        c += light*(.42*window + float3(.045,.072,.093)*smoothstep(-.1,.7,dot(mirror,up)))*ao*saturate(roughness < .12 ? 1 : .35);
    }
    if (portrait && !live && headPoint.z>53) {
        float2 eyeUV = float2(abs(headPoint.x)-(raw==105 ? 32.2:31.7),headPoint.y);
        float facing = smoothstep(.16,.73,NoV);
        float light = saturate(dot(gSky.rgb,float3(.26,.58,.16))*2.7+.09);
        float radius = max(0,1-eyeUV.x*eyeUV.x/192.0);
        float opening = smoothstep(.15,.8,radius)*(1-smoothstep(3.35,5.5,abs(eyeUV.y)/max(.14,radius)));
        float wet = (1-saturate(headPoint.x > 0 ? gFaceEyes.x : gFaceEyes.y))*opening*facing;
        // The corneal reflection moves with view and light, independently
        // of the iris. Attenuate in darkness and behind the upper lid.
        float side = headPoint.x<0 ? -1 : 1;
        float2 localView=float2(dot(V,gBones[6][0].xyz),dot(V,gBones[6][1].xyz));
        float2 catchUV = float2(eyeUV.x*side,eyeUV.y) - localView*4.0 - float2(1.10,.72);
        float glint = exp(-dot(catchUV,catchUV)*2.18);
        float sky = exp(-dot(catchUV*float2(.28,1.13),catchUV*float2(.28,1.13)));
        c += wet*light*(float3(.045,.072,.093)*sky + .55*glint + baseColor*.35);
    }
    if (portrait && headPoint.z>53) {
        float light = saturate(dot(gSky.rgb,float3(.26,.58,.16))*2.7+.09);
        float lip = 1-smoothstep(6,12,abs(headPoint.y+62));
        c += float3(.014,.008,.007)*lip*(1-smoothstep(16,26,abs(headPoint.x)))*light;
    }
    // No sky reaches the inside of a mouth, whatever the terms above assume.
    if (live && headPoint.y < -25) {
        c *= lerp(1.0, saturate(ao*1.15), saturate(i.col.z*1.4));
        c *= lerp(1.0, float3(.62,.30,.28), smoothstep(.02,.25,i.col.z)*(1-smoothstep(.82,.96,i.col.z)));     // the wet side of a lip: red, not the sky's grey
    }
    c = applyFog(c, i.wpos);
    return float4(c, 1.0);
}
