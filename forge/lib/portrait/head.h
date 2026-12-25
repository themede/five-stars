// Continuous cervical, mandibular, facial and cranial surface.
// Local coordinates in millimetres, origin at the height of the pupils.
#pragma once
#include "../parts/body.h"
#include "../../core/image.h"
#include "../../../src/render/Png.h"
#include <array>
#include <filesystem>
#include <fstream>
#include <map>
#include <stdexcept>
namespace portrait {
static PngImage plate, lateral;
static bool lead;
static bool bareNeck;                                  // the throat is seen down to the collar bones
inline void removeLock(PngImage& im,const std::vector<std::array<float,3>>& way);
inline void load(bool female) {
    lead = iparam("pedestrian",0,0,1,"0 игрок, 1 прохожий") == 0;
    auto read = [](PngImage& im,const std::string& file) {
        auto path=std::filesystem::path(__FILE__).parent_path()/file;
        std::string error;
        if (!loadPng(path.string(),im,error) || im.width!=1254 || im.height!=1254)
            throw std::runtime_error("Invalid portrait plate "+file+" "+error);
    };
    std::string name = female ? "woman.png" : "man.png";
    read(plate, (lead ? "lead_" : "") + name);
    read(lateral,"profile_"+name);
    if (female) {
        removeLock(lateral,{{560,725,68},{650,715,68},{720,714,54},{800,714,44},{880,690,54},{960,668,46},{1030,674,50},{1110,700,44}});
        removeLock(lateral,{{700,494,26},{780,520,44},{860,540,38},{930,500,56},{1000,468,34},{1090,468,28}});
    }
}

inline Vec3 sample(const PngImage& im, float x, float y) {
    x = std::clamp(x, 0.f, float(im.width-2)); y = std::clamp(y, 0.f, float(im.height-2));
    int i = int(x), j = int(y);
    auto at = [&](int i, int j) {
        auto p = im.rgba.data()+4*(i+j*im.width);
        return Vec3(float(p[0]), float(p[1]), float(p[2]))*(1.f/255);
    };
    return lerp(lerp(at(i,j), at(i+1,j), x-i), lerp(at(i,j+1), at(i+1,j+1), x-i), y-j);
}
// Two loose locks lie across her cheek and neck in the profile plate. Painted
// on a surface they read as scars, and real ones hang there: take them out.
// Each row is bridged from skin to skin, with the pores of the skin beside it.
inline void removeLock(PngImage& im,const std::vector<std::array<float,3>>& way) {
    const std::vector<uint8_t> src=im.rgba; const int W=im.width;
    auto mean=[&](float cx,int y,int k) {
        float s=0; int n=0;
        for (int j=-7;j<=7;++j) for (int i=-5;i<=5;++i) { s+=src[4*((y+j)*W+std::clamp(int(cx)+i,0,W-1))+k]; ++n; }
        return s/n;
    };
    for (size_t q=1;q<way.size();++q) for (int y=int(way[q-1][0]);y<int(way[q][0]);++y) {
        float t=(y-way[q-1][0])/(way[q][0]-way[q-1][0]), c=lerpf(way[q-1][1],way[q][1],t), h=lerpf(way[q-1][2],way[q][2],t);
        for (int k=0;k<3;++k) {
            float a=mean(c-h-5,y,k), b=mean(c+h+5,y,k);
            for (int x=int(c-h);x<=int(c+h);++x) {
                int from=std::min(W-1,int(x+2*h+14)); float pores=src[4*(y*W+from)+k]-mean((float)from,y,k);
                im.rgba[4*(y*W+x)+k]=(uint8_t)std::clamp(lerpf(a,b,sst(c-h,c+h,(float)x))+pores*.8f,0.f,255.f);
            }
        }
    }
}
inline float bell(float x) { return std::exp(-x*x); }
inline float spot(float x,float y,float w,float h) { return bell(x/w)*bell(y/h); }
inline float scale(bool f) { return f ? .958f : 1.f; }
// The plates are painted on with 5.42 texels to a millimetre across and 6.19
// down, so a head built to those millimetres is a seventh too wide for its own
// face. These bring back the proportions of the photographs: eyes to chin
// 117 mm, pupils 60 mm apart, 200 mm from the brow to the back of the head.
// shaders/common.hlsli portraitLocal() has the same numbers.
inline Vec3 stretch(bool f) { return f ? Vec3(.900f,1.030f,1.030f) : Vec3(.950f,1.085f,1.085f); }
inline Vec3 skin(bool f) { return f ? Vec3(.839f,.615f,.492f) : Vec3(.792f,.565f,.423f); }
inline Vec3 world(Vec3 p,bool f) { return Vec3(0,1.678f,0)+mulv(p,stretch(f))*.001f; }
inline Vec3 local(Vec3 p,bool f) { Vec3 k=stretch(f); p=(p-Vec3(0,1.678f,0))*1000.f; return Vec3(p.x/k.x,p.y/k.y,p.z/k.z); }

// Each transverse contour crosses the midline at (y,front), the corner
// of the jaw or temple at (width,sideY,pole), and the nape at (backY,back).
// Midline heights turn back under the chin while the nape continues upwards.
// Relief is measured above the dental arch or the plane joining both orbits.
struct Contour {
    float y, front, width, sideY, pole, backY, back, relief;
};
inline Contour station(float v) {
    static const Contour rows[] = {
        {-187, 50,74,-187,-16,-187,-80,0}, {-160,44,65,-160,-15,-160,-73,0},
        {-141,42,62,-137,-14,-142,-67,0}, {-125,43,61,-117,-13,-124,-63,0},
        {-113,48,61,-102,-11,-111,-61,0}, {-108,58,61,-91,-9,-99,-61,0},
        {-109,73,61,-82,-7,-88,-63,0}, {-108,86,62,-74,-5,-79,-66,0},
        {-103,97,63,-67,-4,-72,-70,0}, {-96,101,64,-60,-4,-65,-74,0},
        {-86,102,65,-54,-4,-59,-79,0}, {-78,98,66,-49,-3,-54,-83,0},
        {-73,94.5f,66,-46,-3,-51,-87,1}, {-68,95,66,-43,-3,-48,-88,5.5f},
        {-64,95.5f,66,-41,-3,-45,-89,4.5f}, {-62,96,66,-39,-3,-43,-90,3},
        {-60,96,66,-37,-3,-41,-91,5.1f}, {-56,96,66,-35,-3,-39,-92,7},
        {-50,95,66,-32,-3,-36,-93,6.4f}, {-44,94,67,-29,-3,-33,-94,5.4f},
        {-41,93,67,-27,-3,-30,-95,8.2f}, {-38,92,68,-25,-3,-28,-96,16.4f},
        {-34,91,68,-23,-3,-26,-97,21.9f}, {-30,90,69,-21,-3,-23,-98,23.2f},
        {-26,89,70,-19,-3,-20,-99,22.1f}, {-20,88,71,-16,-3,-17,-99,19.6f},
        {-13,87,72,-12,-4,-12,-100,16.1f}, {-7,86,73,-7,-5,-7,-101,13},
        {0,85,73,0,-6,0,-101,10}, {6,88,73,6,-6,6,-101,7},
        {12,93,73,12,-6,12,-101,3.1f}, {20,94,74,20,-7,20,-100,1},
        {30,93,75,30,-8,30,-98,0}, {46,90,76,46,-9,46,-95,0},
        {64,84,76,64,-11,64,-90,0}, {78,74,73,78,-12,78,-84,0},
        {92,59,65,92,-13,92,-73,0}, {104,40,52,104,-13,104,-59,0},
        {112,20,35,112,-13,112,-43,0}, {116,4,18,116,-13,116,-29,0},
        {117,-13,0,117,-13,117,-13,0}
    };
    constexpr int last=int(sizeof(rows)/sizeof(rows[0]))-1;
    float r=saturate(v)*last;
    int n=std::min(last-1,int(r));
    auto val=[&](float Contour::*m) {
        return Loft::cr(rows[std::max(0,n-1)].*m,rows[n].*m,rows[n+1].*m,rows[std::min(n+2,last)].*m,r-n);
    };
    return {val(&Contour::y),val(&Contour::front),val(&Contour::width),val(&Contour::sideY),
            val(&Contour::pole),val(&Contour::backY),val(&Contour::back),val(&Contour::relief)};
}

inline float features(float x,float y,float relief,bool f) {
    float a=std::abs(x), e=a-(f ? 32.2f:31.7f);
    float tip=bell((y+32)/9);
    float bridgeWidth = 11.4f+1.64f*tip;
    float lipWidth = 19.2f + 2*bell((y+61)/7);
    float w=lerpf(lipWidth,bridgeWidth,sst(-50,-39,y));
    // Broad chin and dental arch, upper lip higher than the lower lip.
    float d=relief*bell(a/w);
    d += .99f*spot(a-4,y+53,2.5f,6) - 1.35f*spot(a-25,y+61,4,3.7f);
    d += (f ? -4.0f:1.0f)*spot(a,y+92,20,15);
    // Nose wings have their own width even where the bridge narrows.
    d += (f ? 7.f:8.7f)*spot(a-13.8f,y+37.4f,6.6f,6.2f);
    d -= 2.75f*spot(a-9.7f,y+39.4f,3.5f,2.4f);
    d += 1.8f*spot(a,y+41,4,3.3f);
    // Malar pad, hollow below it, edge of orbit, rounded cornea and lids.
    d += 6*spot(a-43,y+18,20,12) - 2.4f*spot(a-48,y+42,13,17);
    d += (f ? 2.4f:3.9f)*spot(a-29,y-11,21,8) - 3.1f*spot(e,y,20,9);
    d += 5.15f*spot(e,y,13.5f,6.5f);
    float aperture=std::max(-.5f,1-(e*e/211));
    d += bell(e/13.8f)*(1.06f*bell((y-4.6f*aperture)/1.8f)
             + .79f*bell((y+4.7f*aperture)/1.8f) - .78f*bell((y-7*aperture)/2.1f));
    d -= 1.6f*spot(a-17,y+1,4.5f,5);
    // A face is wrapped round the skull. The profile plate has the corner of
    // the mouth at z 83, the outer corner of the eye at 67, the cornea at 79
    // and the tail of the brow at 52: everything beside the midline goes back.
    // roundness() below does that for the whole section; here are the hollows.
    d -= 1.6f*spot(a-24,y-1,8,9);                               // the inner corner sits deep beside the nose
    d -= 2.2f*spot(a-50,y-6,9,10);                              // behind the rim of the orbit
    d -= 2.0f*spot(a-34,y+80,11,12);                            // beside the chin
    return d;
}

// How quickly a horizontal section falls away from the midline: the front half
// is cos^p instead of an ellipse. Below the nose a face is a wedge round the
// teeth, at the cheekbones it is nearly an ellipse, at the brow a little less.
inline float roundness(float y) {
    static const float at[][2]={{-122,1.f},{-108,1.6f},{-96,2.15f},{-62,2.05f},{-44,1.60f},{-26,1.08f},{0,1.04f},{18,1.16f},{46,1.22f},{74,1.06f},{96,1.f}};
    if (y<=at[0][0]) return 1.f;
    for (int i=1;i<11;++i) if (y<at[i][0]) return lerpf(at[i-1][1],at[i][1],sst(at[i-1][0],at[i][0],y));
    return 1.f;
}

inline Vec3 sideUV(float y,float z,bool f) {
    return Vec3((f?627.f:568.f)+z*(f?4.97f:5.02f),(f?525.f:554.f)-y*(f?4.96f:5.f),0);
}

// Relief embedded directly in the temporal surface. The bowl and the two
// branches of the antihelix follow the profile plate in millimetres.
inline float pinna(float y,float z,bool f) {
    Vec3 uv=sideUV(y,z,f);
    float h=(uv.y-(f?620.f:627.f))/(f?134.f:143.f);
    float a=(uv.x-(f?535.f:497.f)-h*(f?38.f:46.f))/(93.f-13.f*h);
    float r=std::sqrt(a*a+h*h);
    float base=sst(1.17f,.73f,r);
    float helix=bell((r-.805f)/.172f)*sst(.94f,.4f,a)*sst(.95f,.55f,h);
    float fork=spot(a+.12f,h+.35f+.32f*a,.43f,.12f);
    float inner=spot(a+.32f-.4f*h*h,h,.17f,.54f);
    float tragus=spot(a-.51f,h-.07f,.15f,.23f);
    float bowl=spot(a-.09f,h-.056f,.41f,.31f);
    float lobe=spot(a-.06f,h-.75f,.52f,.31f);
    return sst(1.31f,.72f,r)*(base*(9.2f-3.3f*a-1.5f*h)+3.5f*helix + 2.4f*inner
               + 2.25f*fork + 2.6f*tragus - 2.7f*bowl + 2.25f*lobe);
}

// A triangle wave: walks to and fro over [0,n], for texture without a seam.
inline float fold(float x,float n) { x=std::fmod(std::abs(x),2*n); return x>n?2*n-x:x; }

static bool womansHead=false;
inline float hairline(float az) {
    // Hers is a low arch: highest at the parting, down past the temples.
    if (womansHead) return 70 - 21*sst(.10f,.86f,az) - 45*sst(.84f,1.36f,az)
                        + 13*sst(1.39f,1.66f,az) - 78*sst(1.76f,2.68f,az);
    return 67 - 9*sst(.3f,.89f,az) - 54*sst(.87f,1.36f,az)
         + 13*sst(1.39f,1.66f,az) - 78*sst(1.76f,2.68f,az);
}

inline Vec3 point(float u,float v,bool f) {
    Contour row=station(v);
    float a=(u-.5f)*2*kPi, s=std::sin(a), c=std::cos(a), az=std::abs(a);
    float side=sst(.38f,1.65f,az);
    float y=lerpf(lerpf(row.y,row.sideY,side),row.backY,sst(1.58f,2.85f,az));
    float jaw=sst(-111,-78,row.y)*sst(-25,-65,row.y);
    float neck=sst(-72,-122,row.y);
    // Her neck is narrower than the jaw, but only from below the lobe of the ear:
    // by the height of the point itself, not of the row, which falls to the front.
    float width=row.width*(f ? 1.035f-.045f*jaw-.20f*sst(-60,-104,y) : 1.f);
    float x=width*s;
    float z=lerpf(row.pole, c>=0 ? row.front:row.back,c>0 ? std::pow(c,roundness(row.y)) : -c);
    if (c>0) {
        // A rounded rectangle across the jaw becomes oval at the crown.
        float shape=sst(-112,-88,row.y)*sst(93,47,row.y);
        z+=shape*c*s*s*7.f*bell((row.y+8)/46) + features(x,y,row.relief,f)*sst(.13f,.69f,c)*sst(-111,-99,row.y);
        z-= (f? 7.5f:0)*neck*c;
        if (!f) z+=2.6f*spot(x,y+134,9,11)*neck;                // the Adam's apple
    }
    if (f && c<0) z-=11.f*neck*c;
    if (f) {
        // Taper towards the point of the chin independently of neck width.
        float lower=sst(-54,-108,y)*sst(30,82,z);
        x*=1-.125f*lower;
        y+=lower*(2.f+6*sst(10,45,std::abs(x)));
        z-=2.4f*lower;
    }
    // The sternocleidomastoid leads into the ear, inside the same surface.
    float tendon=1.65f*bell((az-lerpf(.52f,1.64f,sst(-164,-42,y)))/.17f)*bell((y+102)/41);
    Vec3 p(x+tendon*s,y,z+tendon*c);
    float top=sst(55,114,y), hair=sst(0,f?44.f:25.f,y-hairline(az));
    float volume=f ? 3.2f+3.6f*top : 1.5f+9.5f*top;
    float texture=1.45f*noise(p*.073f) + .61f*noise(p*.19f) + 1.72f*noise(p*.039f);
    float puff=spot(x-16,z-60,46,33)*(f ? 2.f:3.f);
    p=p+normalizeSafe(p-Vec3(0,28,-9),Vec3(0,1,0))*(hair*(volume+texture+puff));
    return world(p,f);
}

inline float azOf(float x,float z) { return std::atan2(x,z+7); }

// Two calibrated orthographic plates. The nose and both orbits always
// sample the front. The pinna, sideburn and temple always sample the side.
inline void paint(const S& s,M& m,bool f,const PngImage* front_=nullptr) {
    const PngImage& plate=front_?*front_:portrait::plate;
    Vec3 p=local(s.P,f);
    float x=p.x,y=p.y,z=p.z;
    float angle=std::abs(s.u-.5f)*2*kPi;
    float px = (f?630.f:643.f) + (f?5.f:6.f)*sst(0,-50,y) - x*(f?5.51f:5.42f);
    float py = (f?573.f:580.f) - y*(f?6.28f:6.19f);
    if (y<-62) py-= (y+62)*(f?-.91f:-.28f);
    if (y>0) py+=(f?0.f:.76f)*y;
    if (!lead) {
        px=(f?638.f:636.f)-x*(f?4.92f:4.98f);
        py=(f?619.f:594.f)-y*(f?5.7f:5.55f);
    }
    Vec3 front=sample(plate,px,py);
    Vec3 blur=(sample(plate,px-2.5f,py)+sample(plate,px+2.5f,py)+
               sample(plate,px,py-2.5f)+sample(plate,px,py+2.5f))*.25f;
    front=front+(front-blur)*.10f;                        // the plate is crisp already; more turns pores to worms
    Vec3 uv=sideUV(y,z,f);
    float eyeKeep=spot(std::abs(x)-34,y-3,17,12)*sst(38,62,z);
    float mix=sst(.68f,1.19f,angle)*(1-sst(.04f,.41f,eyeKeep));
    // The front plate ends in its own sideburn: leave it before that, or the
    // cheek gets a second one, drawn out to a line.
    float browTail=spot(std::abs(x)-52,y-10,12,9);
    float jawIn=(f?20:15)*sst(f?-46.f:-52.f,-92,y);
    mix=std::max(mix,sst(44+7*browTail-jawIn,58+6*browTail-jawIn,std::abs(x)));
    mix=std::max(mix,f?sst(-101,-122,y+.12f*(80-z)):sst(-95,-109,y));
    // Keep the second plate away from the background at the nape.
    float neck=sst(-93,-132,y);
    float occiput=(f?260.f:225.f)+(f?199.f:129.f)*sst(-8,-80,y);
    float backLimit=lerpf(occiput,439.f,neck);
    float maxU=lerpf(1088.f,715.f,sst(-79,-113,y));
    float sideX=std::clamp(uv.x,backLimit,maxU);
    float sideY=std::max(uv.y,68.f); if (sideY>1072) sideY=1072-fold(sideY-1072,150);   // her collar starts below
    // The back of the head is in the plate as well. Past the ear
    // walk on by the length of the surface, to and fro inside the short hair.
    if (angle>1.95f) {
        float R=(z+3)/std::min(-.2f,std::cos(angle)), z1=-3+R*std::cos(1.95f);
        float edge=sideY<500?165.f:sideY<900?lerpf(165.f,322.f,std::pow((sideY-500)/400,.85f)):lerpf(322.f,306.f,sst(900,1100,sideY));
        if (f) edge=sideY<640?120.f:lerpf(120.f,398.f,sst(640,1000,sideY));
        float room=std::max(70.f,sideUV(y,z1,f).x-edge), way=.5f*(R+72)*5.02f*(angle-1.95f);
        // once at the back, stay in the hair there: further forward it thins to skin
        sideX=way<room?edge+room-way:edge+fold(way-room,75);
    }
    Vec3 side=sample(lateral,sideX,sideY);
    if (f && !lead) {
        // The plate is a red-haired woman's; the passer-by is dark.
        float red=sst(.60f,.74f,(side.x-side.z)/std::max(.05f,side.x));
        side=lerp(side,Vec3(.62f,.47f,.38f)*(side.x*.62f),red);
    }
    // Match the colour of the skin on the cheek before merging the plates.
    side=mulv(side,f?Vec3(.97f,.946f,.935f):Vec3(1.02f,.985f,.97f));
    float scalp=sst(-8,12,y-hairline(angle));
    float hairCap=sst(76,115,y);
    float occ=sst(2.21f,2.83f,angle);
    float hairShift=9*noise(p*.035f);
    Vec3 fibre=sample(lateral,(f ? 367.f:358.f)+1.5f*x+hairShift,261+y+z*.42f);
    float width=sst(.87f,1.34f,angle);
    float textureMask=std::max(hairCap,0.f);
    // Stay in textured hair past the mastoid and roll into the nape.
    float rear=sst(-39,-62,z);
    float shortFade=sst(-88,-31,y+noise(p*.1f)*4);
    Vec3 crop=lerp(skin(f),fibre,shortFade);
    float bg=sst(.81f,.94f,side.z/std::max(.1f,side.x))*sst(.31f,.49f,side.z);
    side=lerp(side,crop,bg);
    Vec3 pigment=lerp(front,side,mix);
    if (y>25 && pigment.z>pigment.x*.91f && pigment.z>.51f) pigment=fibre;
    pigment=lerp(pigment, fibre,textureMask);
    const bool clipped=!f;                              // the plate has the man's nape
    float skinAtNape=sst(-58,-100,y)*sst(2.05f,2.77f,angle);
    float nape=sst(-55,-105,y)*sst(-21,-47,z);
    float belowJaw=(f?sst(-84,-112,y+.10f*(z-60)):sst(-80,-102,y))*sst(f?80:90,f?40:51,z)*(f ? 1.f:.33f);
    if (f) {
        // The plate has its own shadow under the jaw, from the lobe of the ear to
        // the chin. The jaw here casts one itself.
        float under=y+std::max(60.f,68+.78f*(z-8));
        belowJaw=std::max(belowJaw,std::max(sst(11,-9,under+2*noise(p*.06f))*sst(74,34,z),sst(31,15,under+3*noise(p*.06f))*sst(-.12f,-.42f,s.N.y))*sst(1.95f,1.60f,angle));
    }
    if (clipped) { skinAtNape=0; nape=0; belowJaw=0; }
    float exposed=std::max(std::max(neck,skinAtNape),std::max(nape,belowJaw));
    Vec3 throat=skin(f)*(1+.024f*noise(p*.091f)+.015f*noise(p*.38f));
    if (f && exposed>.002f) {
        // Real skin of the neck from the profile plate: moles, creases and pores,
        // without the light that lay on it there.
        float ax=azOf(x,z)*62, nx=486+fold(ax*5.f+30,190), ny=962+fold((y+70)*4.9f,112);
        auto wide=[&](float r) { Vec3 a(0,0,0); for (int k=0;k<16;++k) { float w=k*.3927f, q=r*(k&1?1.f:.55f); a=a+sample(lateral,nx+q*std::cos(w),ny+q*std::sin(w)); } return a*(1/16.f); };
        Vec3 here=sample(lateral,nx,ny), round=wide(26);
        throat=mulv(skin(f),Vec3(1.f,.975f,.965f))*(1+.030f*noise(p*.045f));
        throat=throat+(here-round)*1.05f;
        throat=mulv(throat,Vec3(1+.012f*noise(p*.11f),1,1));
    }
    if (!f) {
        // Neither plate sees the underside of the jaw. The beard goes on there
        // with the hairs of the cheek and thins out before the collar.
        float beard=sst(-99,-107,y)*sst(8,40,z+4*noise(p*.2f));
        Vec3 hairs=sample(lateral,790+fold(x*5.2f+40,230),915+fold(z*5.f+x*.9f,125));
        pigment=lerp(pigment,mulv(hairs,Vec3(.92f,.88f,.86f)),beard);
        exposed*=1-beard*sst(-128,-110,y);
        if (bareNeck) {                                 // no collar to end it: shaved where the jaw turns into the throat
            const float shaved=sst(-99,-107,y)*sst(3,-13,y+107+.30f*(z-46)+5*noise(p*.35f));
            exposed=std::max(exposed,shaved);
        }
    }
    m.c=lerp(pigment,throat,exposed);
    // Under the cards the scalp is only the dark between them; at the back of
    // the man's head it is the clipped fade, hair by hair, down to the nape.
    float streak=noise(Vec3(x*1.9f,y*.42f,z*1.9f)), rootsDark=.80f+.35f*streak;
    float over=y-hairline(angle), under=f ? sst(-1,33,over+20*(streak-.25f)) : sst(5,24,over+7*streak);
    Vec3 base=(f&&lead?Vec3(.30f,.135f,.070f):Vec3(.150f,.102f,.075f))*rootsDark;
    if (f) m.c=lerp(m.c,base,under);
    else {
        float high=lerpf(58,38,sst(-20,-80,z)), grown=sst(high-10,high+10,y+6*streak);
        m.c=lerp(m.c,base,grown*under);
    }
    if (!lead && f) m.c=lerp(m.c,mulv(m.c,Vec3(.56f,.72f,.90f)),scalp*width);
    float small=noise(p*1.72f), pore=noise(p*.79f);
    m.c=m.c*(1+.013f*small);
    float lens=spot(std::abs(x)-(f?32.2f:31.7f),y,12.7f,4.5f)*sst(45,66,z);
    float lock=std::max(scalp*sst(.65f,.23f,m.c.x),under);
    if (clipped) lock=under*sst(28,56,y);                       // a clipped fade is lit as the skin it lets through
    m.r=.525f+.28f*lock-.26f*lens+.033f*small+.018f*pore;
    m.h=.000021f*small+.000014f*pore;
    // The rays do not see the cards: hair shades the skin just below its edge.
    m.ao*=1-(f?.34f:.48f)*sst(f?-16.f:-30.f,3,over)*sst(-40,-5,y);
}

#include "groom.inl"
#include "live.inl"
#include "base.inl"

// Weld the apex geometrically while preserving the seam's UVs.
inline void sealCrown(int segments,int rows) {
    Piece& p=PCS.back();
    int width=lodDiv(segments,8)+1, end=width*lodDiv(rows,3);
    Vec3 apex=p.v[end].p;
    for (int i=0;i<width;++i) {
        p.v[end+i].p=apex;
        p.v[end+i].n=Vec3(0,1,0);
    }
    size_t out=0;
    for (size_t j=0;j<p.ix.size();j+=3) {
        auto a=p.ix[j],b=p.ix[j+1],c=p.ix[j+2];
        if ((int(a)>=end)+(int(b)>=end)+(int(c)>=end)>1) continue;
        p.ix[out++]=a; p.ix[out++]=b; p.ix[out++]=c;
    }
    p.ix.resize(out);
}

// Fair the short transitions between anatomical landmarks. The samples
// beside a lip are closer than those at the crown, so use world-space
// distance to assign the vertical fraction of the atlas after fairing.
inline void finishContours(int segments,int rows,bool f) {
    Piece& p=PCS.back();
    int w=lodDiv(segments,8), h=lodDiv(rows,3);
    auto index=[w](int i,int j) { return j*(w+1)+(i+w)%w; };
    std::vector<Vec3> temp(p.v.size());
    // Smooth a constant physical span along each meridian. The sampling
    // rate varies tenfold from the lips to the brow. Filtering by row
    // number alone leaves visible ridges in the cheeks at lip height.
    std::vector<float> distance(h+1);
    for (int i=0;i<w;++i) {
        for (int j=1;j<=h;++j)
            distance[j]=distance[j-1]+length(p.v[index(i,j)].p-p.v[index(i,j-1)].p);
        for (int j=1;j<h;++j) {
            Vec3 q=local(p.v[index(i,j)].p,f);
            float lateral=sst(80,40,q.z);
            float cheek=sst(22,54,std::abs(q.x))*sst(-7,-32,q.y);
            float blur=std::max(lateral,cheek)*sst(52,13,q.y)*sst(-158,-120,q.y);
            if (blur>0) {
                Vec3 avg(0,0,0);
                float total=0;
                for (int n=1;n<h;++n) {
                    float t=(distance[n]-distance[j])/.008f;
                    if (std::abs(t)>2.8f) continue;
                    float weight=bell(t)*(distance[n+1]-distance[n-1]);
                    avg=avg+p.v[index(i,n)].p*weight;
                    total+=weight;
                }
                q=lerp(q,local(avg*(1/total),f),blur);
            }
            // Shape the small folds after smoothing the temporal bone.
            if (std::abs(q.x)>45 && q.y>-68 && q.y<29)
                q.x+=std::copysign(pinna(q.y,q.z,f),q.x);
            temp[index(i,j)]=world(q,f);
        }
    }
    for (int j=1;j<h;++j) for (int i=0;i<=w;++i)
        p.v[j*(w+1)+i].p=temp[index(i,j)];
    for (int k=0;k<15;++k) {
        for (int j=1;j<h;++j) for (int i=0;i<w;++i) {
            int id=index(i,j);
            auto at=[&](int x, int y) { return p.v[index(x,y)].p; };
            Vec3 q=at(i,j);
            float detail=sst(.048f,.085f,q.z)*sst(.065f,.029f,std::abs(q.x));
            float t=lerpf(.46f,.035f,detail);
            Vec3 avg=(at(i-1,j)+at(i+1,j)+at(i,j-1)+at(i,j+1))*.25f;
            temp[id]=lerp(q,avg,t);
        }
        for (int j=1;j<h;++j) for (int i=0;i<=w;++i)
            p.v[j*(w+1)+i].p=temp[index(i,j)];
    }
    std::vector<float> arc(h+1);
    for (int j=1;j<=h;++j) {
        float span=0;
        for (int i=0;i<w;++i) span+=length(p.v[index(i,j)].p-p.v[index(i,j-1)].p);
        arc[j]=arc[j-1]+span;
    }
    for (int j=0;j<=h;++j) for (int i=0;i<=w;++i) {
        Vtx& q=p.v[j*(w+1)+i];
        q.v=arc[j]/arc.back(); q.b=q.v*p.H;
        if (j==h) continue;
        Vec3 du=p.v[index(i+1,j)].p-p.v[index(i-1,j)].p;
        Vec3 dv=p.v[index(i,j+1)].p-p.v[index(i,std::max(0,j-1))].p;
        q.n=normalizeSafe(cross(du,dv),q.n); q.t=normalizeSafe(du,q.t);
        q.w=G.w(q.p);
    }
}

inline Wfn neckWeights(bool f,const HumanRig& rig) {               // the body takes the same where it joins
    Wfn base=chain({{rig.chest,0,0},{rig.neck,1.535f,.03f},{rig.head,1.596f,.037f}},false);
    return [base,f](const Vec3& p){
        Vec3 q=local(p,f);
        float jaw=sst(3,62,q.z)*sst(bareNeck ? -160.f : -121.f,-102,q.y);     // a bare throat has no collar to hide a sudden change
        return base(p+Vec3(0,jaw*.080f,0));
    };
}
inline void build(bool f,const HumanRig& rig,int atlas=1) {
    With head; womansHead=f;
    G.atlas=atlas; G.group=2; G.dens=1.45f;
    G.shade=f ? kShadeFaceWoman : kShadeFaceMan;
    // The weight transition follows the jaw curve. Face vertices are
    // rigid even when they are below the neck joint in the bind pose.
    G.w=neckWeights(f,rig);
    if (iparam("tubehead",0,0,1,"1 = the old lofted head")==0) {
        buildBase(f);
        G.w=rigid(rig.head);
        buildBaseParts(f);
        groom(f);
        return;
    }
    scalpSkin.clear();
    // Inside the eye windows the grid is only seen from afar: painted lashes and all.
    G.paint=[f](const S& s,M& m){ paint(s,m,f,lead && std::abs(s.P.x)>.0425f ? &clean : nullptr); };
    addGrid(352,226,.59f,.52f,true,[f](float u,float v){return point(u,v,f);},nullptr);
    sealCrown(352,226);
    finishContours(352,226,f);
    G.w=rigid(rig.head);
    if (lead) enliven(352,226,f);
    groom(f);
}
} // namespace portrait
