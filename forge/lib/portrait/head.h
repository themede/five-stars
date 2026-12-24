// Continuous cervical, mandibular, facial and cranial surface.
// Local coordinates in millimetres, origin at the height of the pupils.
#pragma once
#include "../parts/body.h"
#include "../../../src/render/Png.h"
#include <filesystem>
#include <stdexcept>
namespace portrait {
static PngImage plate, lateral;
static bool lead;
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
inline float bell(float x) { return std::exp(-x*x); }
inline float spot(float x,float y,float w,float h) { return bell(x/w)*bell(y/h); }
inline float scale(bool f) { return f ? .958f : 1.f; }
inline Vec3 skin(bool f) { return f ? Vec3(.839f,.615f,.492f) : Vec3(.792f,.565f,.423f); }
inline Vec3 world(Vec3 p,bool f) { return Vec3(0,1.678f,0)+p*(scale(f)*.001f); }
inline Vec3 local(Vec3 p,bool f) { return (p-Vec3(0,1.678f,0))*(1000.f/scale(f)); }

// Each transverse contour crosses the midline at (y,front), the corner
// of the jaw or temple at (width,sideY,pole), and the nape at (backY,back).
// Midline heights turn back under the chin while the nape continues upwards.
// Relief is measured above the dental arch or the plane joining both orbits.
struct Contour {
    float y, front, width, sideY, pole, backY, back, relief;
};
inline Contour station(float v) {
    static const Contour rows[] = {
        {-187, 43,62,-187,-20,-187,-84,0}, {-160,36,54,-160,-20,-160,-77,0},
        {-141,34,52,-137,-19,-142,-76,0}, {-125,37,52,-117,-17,-124,-74,0},
        {-113,45,53,-102,-14,-111,-73,0}, {-108,57,55,-91,-10,-99,-73,0},
        {-109,73,57,-82,-7,-88,-74,0}, {-108,86,60,-74,-5,-79,-76,0},
        {-103,96,62,-67,-4,-72,-78,0}, {-96,100,64,-60,-4,-65,-81,0},
        {-86,100,65,-54,-4,-59,-84,0}, {-78,97,66,-49,-3,-54,-86,0},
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
    return d;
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

inline float hairline(float az) {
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
    float width=row.width*(f ? (1-.089f*jaw-.09f*neck) : 1.f);
    float x=width*s;
    float z=lerpf(row.pole, c>=0 ? row.front:row.back,std::abs(c));
    if (c>0) {
        // A rounded rectangle across the jaw becomes oval at the crown.
        float shape=sst(-112,-88,row.y)*sst(93,47,row.y);
        float bulge=18.f+4*bell((row.y+18)/34);
        z+=shape*c*s*s*bulge + features(x,y,row.relief,f)*sst(.13f,.69f,c)*sst(-111,-99,row.y);
        z-= (f? 3.6f:0)*neck*c;
    }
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
    float top=sst(55,114,y), hair=sst(0,25,y-hairline(az));
    float volume=(f ? 7.3f:1.7f)+(f ? 8.f:12.f)*top;
    float texture=1.45f*noise(p*.073f) + .61f*noise(p*.19f) + 1.72f*noise(p*.039f);
    float puff=spot(x-16,z-60,46,33)*(f ? 3.f:9.f);
    p=p+normalizeSafe(p-Vec3(0,28,-9),Vec3(0,1,0))*(hair*(volume+texture+puff));
    return world(p,f);
}

// Two calibrated orthographic plates. The nose and both orbits always
// sample the front. The pinna, sideburn and temple always sample the side.
inline void paint(const S& s,M& m,bool f) {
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
    front=front+(front-blur)*.35f;
    Vec3 uv=sideUV(y,z,f);
    float eyeKeep=spot(std::abs(x)-34,y-3,17,12)*sst(38,62,z);
    float mix=sst(.68f,1.19f,angle)*(1-sst(.04f,.41f,eyeKeep));
    mix=std::max(mix,sst(-95,-109,y));
    // Keep the second plate away from the background at the nape.
    float neck=sst(-93,-132,y);
    float occiput=(f?260.f:225.f)+(f?199.f:129.f)*sst(-8,-80,y);
    float backLimit=lerpf(occiput,439.f,neck);
    float maxU=lerpf(1088.f,715.f,sst(-79,-113,y));
    float sideX=std::clamp(uv.x,backLimit,maxU);
    float sideY=std::clamp(uv.y,68.f,1080.f);
    Vec3 side=sample(lateral,sideX,sideY);
    // Match the colour of the skin on the cheek before merging the plates.
    side=mulv(side,f?Vec3(.97f,.946f,.935f):Vec3(1.02f,.985f,.97f));
    float scalp=sst(-8,12,y-hairline(angle));
    float hairCap=sst(76,115,y);
    float occ=sst(2.21f,2.83f,angle);
    float hairShift=9*noise(p*.035f);
    Vec3 fibre=sample(lateral,(f ? 367.f:358.f)+1.5f*x+hairShift,261+y+z*.42f);
    float width=sst(.87f,1.34f,angle);
    float textureMask=std::max(hairCap,occ*scalp);
    // Stay in textured hair past the mastoid and roll into the nape.
    float rear=sst(-39,-62,z);
    float shortFade=sst(-88,-31,y+noise(p*.1f)*4);
    Vec3 crop=lerp(skin(f),fibre,shortFade);
    side=lerp(side,crop,rear);
    float bg=sst(.81f,.94f,side.z/std::max(.1f,side.x))*sst(.31f,.49f,side.z);
    side=lerp(side,crop,bg);
    Vec3 pigment=lerp(front,side,mix);
    if (y>25 && pigment.z>pigment.x*.91f && pigment.z>.51f) pigment=fibre;
    pigment=lerp(pigment, fibre,textureMask);
    float skinAtNape=sst(-58,-100,y)*sst(2.05f,2.77f,angle);
    float nape=sst(-55,-105,y)*sst(-21,-47,z);
    float belowJaw=sst(-80,-102,y)*sst(90,51,z)*(f ? 1.f:.33f);
    float exposed=std::max(std::max(neck,skinAtNape),std::max(nape,belowJaw));
    Vec3 throat=skin(f)*(1+.024f*noise(p*.091f)+.015f*noise(p*.38f));
    if (!f) {
        // Beard fades under the jaw before reaching the collar.
        float beard=sst(-20,43,z)*sst(-135,-105,y)*sst(-64,-92,y);
        pigment=lerp(pigment,Vec3(.30f,.187f,.126f)*(1+.37f*noise(p*1.36f)),beard*.75f);
    }
    m.c=lerp(pigment,throat,exposed);
    if (!lead && f) m.c=lerp(m.c,mulv(m.c,Vec3(.56f,.72f,.90f)),scalp*width);
    float small=noise(p*1.72f), pore=noise(p*.79f);
    m.c=m.c*(1+.013f*small);
    float lens=spot(std::abs(x)-(f?32.2f:31.7f),y,12.7f,4.5f)*sst(45,66,z);
    float lock=scalp*sst(.65f,.23f,m.c.x);
    m.r=.525f+.28f*lock-.26f*lens+.033f*small+.018f*pore;
    m.h=.000021f*small+.000014f*pore;
}

#include "groom.inl"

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

inline void build(bool f,const HumanRig& rig,int atlas=1) {
    With head;
    G.atlas=atlas; G.group=2; G.dens=1.45f;
    G.shade=f ? kShadeFaceWoman : kShadeFaceMan;
    // The weight transition follows the jaw curve. Face vertices are
    // rigid even when they are below the neck joint in the bind pose.
    Wfn base=chain({{rig.chest,0,0},{rig.neck,1.535f,.03f},{rig.head,1.596f,.037f}},false);
    G.w=[base,f](const Vec3& p){
        Vec3 q=local(p,f);
        float jaw=sst(3,62,q.z)*sst(-121,-102,q.y);
        return base(p+Vec3(0,jaw*.080f,0));
    };
    G.paint=[f](const S& s,M& m){ paint(s,m,f); };
    addGrid(352,226,.59f,.52f,true,[f](float u,float v){return point(u,v,f);},nullptr);
    sealCrown(352,226);
    finishContours(352,226,f);
    G.w=rigid(rig.head);
    if (lead) groom(f);
}
} // namespace portrait
