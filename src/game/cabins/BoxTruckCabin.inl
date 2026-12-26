// BoxTruck: the cabin, after the light trucks of the Japanese kind. Model assets/cars/boxtruck.glb,
// which brings the empty body only: everything the driver sees is made here.
//
// Body space, metres. Heights are written from the road: at(x, y, z) puts them on the ground of the
// car. The skin of the cab was measured with rays from inside (sides .87-.90, sill 1.355, glass
// leaning in by .296 a metre, roof 1.87, windscreen from 1.42 at z 1.896 to 1.833 at z 1.50).
namespace boxTruckCab {
using dialPrint::stroke;
using dialPrint::dialNumber;

const Vec3 crash(.043f,.046f,.051f), stone(.236f,.233f,.221f), slate(.092f,.096f,.101f), pitch(.0070f,.0078f,.0091f);
const Vec3 tread(.026f,.028f,.031f), vinyl(.054f,.060f,.071f), cloth(.082f,.118f,.178f), piping(.215f,.255f,.31f);
const Vec3 lining(.392f,.384f,.360f), sheet(.176f,.187f,.193f), steel(.47f,.51f,.57f), webbing(.033f,.034f,.037f);
const Vec3 signal(.52f,.017f,.010f), grip(.026f,.029f,.034f), alloy(.150f,.160f,.172f), paper(.71f,.69f,.62f), brown(.27f,.150f,.062f), hiVis(.93f,.37f,.02f);
// Print and light.
const Vec3 white(.82f,.88f,.86f), dim(.17f,.185f,.185f), glassy(.0045f,.0070f,.0095f), mint(.33f,.93f,.60f);
const Vec3 green(.05f,.62f,.16f), amberLit(1.f,.43f,.05f), scarlet(1.f,.050f,.018f), sky(.22f,.55f,1.f);

struct Finish {Vec3 color; Cover cover;};
const Finish finishes[]={
    {crash,Cover::Polymer},{stone,Cover::Polymer},{slate,Cover::Polymer},{pitch,Cover::Polymer},{tread,Cover::Polymer},
    {vinyl,Cover::Hide},{cloth,Cover::Cloth},{piping,Cover::Hide},{lining,Cover::Polymer},{sheet,Cover::Lacquer},
    {steel,Cover::Brushed},{alloy,Cover::Brushed},{grip,Cover::Hide},{webbing,Cover::Cloth},{signal,Cover::Lacquer},{paper,Cover::Polymer},{brown,Cover::Polymer},{hiVis,Cover::Cloth}
};
// The doors are not trim of the cabin for the game, so their materials are told here.
void dress(Mesh& m,size_t from) {
    for(size_t i=from;i<m.verts.size();++i) {
        Cover is=Cover::Polymer;
        for(const auto& f:finishes) if(lengthSq(m.verts[i].col-f.color)<1.e-7f) is=f.cover;
        m.verts[i].uv[0]=-float(is);
    }
}

struct Cab {
    CarBody::CityModel& m;
    Mesh& c;
    float g;
    VehicleCabinLocal k;
    Vec3 at(float x,float y,float z) const {return {x,g+y,z};}
};

// ---- shapes ------------------------------------------------------------------------------
template<int N> float line(const float (&t)[N][2],float x) {
    if(x<=t[0][0]) return t[0][1];
    for(int i=1;i<N;++i) if(x<=t[i][0]) return lerpf(t[i-1][1],t[i][1],(x-t[i-1][0])/(t[i][0]-t[i-1][0]));
    return t[N-1][1];
}
Vec3 bend(Vec3 a,Vec3 k,Vec3 b,float t) {return a*sq(1-t)+k*(2*t*(1-t))+b*sq(t);}
// Samples crowd towards both ends of -1..1, where cushions and plates turn over.
float ends(float t) {t=2*t-1;return 1.5f*t-.5f*t*t*t;}
std::vector<Vec3> path(const std::vector<Vec3>& p,int each) {
    std::vector<Vec3> out;
    const int n=int(p.size());
    for(int i=0;i+1<n;++i) for(int j=0;j<each;++j) {
        const Vec3 a=p[std::max(i-1,0)],b=p[i],c=p[i+1],d=p[std::min(i+2,n-1)];
        const float t=float(j)/each;
        out.push_back((b*2.f+(c-a)*t+(a*2.f-b*5.f+c*4.f-d)*(t*t)+(b*3.f-a-c*3.f+d)*(t*t*t))*.5f);
    }
    out.push_back(p.back());
    return out;
}
// A surface whose outside turns with it. `closed` shares the first and last column.
template<class P,class N> void turned(Mesh& m,int nu,int nv,Vec3 color,bool closed,P point,N outside) {
    const uint32_t base=uint32_t(m.verts.size()),row=closed?nu:nu+1;
    for(int j=0;j<=nv;++j) for(uint32_t i=0;i<row;++i) {
        SimpleVertex v{};
        v.pos=point(float(i)/nu,float(j)/nv);
        v.col=color;
        m.verts.push_back(v);
    }
    for(int j=0;j<nv;++j) for(int i=0;i<nu;++i) {
        const uint32_t a=base+j*row+i,b=base+j*row+(i+1)%row;
        const Vec3 out=outside((i+.5f)/nu,(j+.5f)/nv);
        emitTri(m,a,b,a+row,out);
        emitTri(m,b,b+row,a+row,out);
    }
}
void tube(Mesh& m,const std::vector<Vec3>& p,float r,Vec3 color,int seg=10,bool loop=false) {
    const int n=int(p.size());
    const uint32_t base=uint32_t(m.verts.size());
    Vec3 side,first,last;
    for(int i=0;i<n;++i) {
        const Vec3 t=normalizeSafe(loop?p[(i+1)%n]-p[(i+n-1)%n]:p[std::min(i+1,n-1)]-p[std::max(i-1,0)],Z);
        side=i?normalizeSafe(side-t*dot(side,t),X):normalizeSafe(cross(std::fabs(t.y)<.9f?Y:X,t),X);
        const Vec3 up=cross(t,side);
        if(!i) first=t;
        last=t;
        for(int j=0;j<seg;++j) {
            const float a=TWO_PI*j/seg;
            SimpleVertex v{};
            v.pos=p[i]+(side*std::cos(a)+up*std::sin(a))*r;
            v.col=color;
            m.verts.push_back(v);
        }
    }
    for(int i=0;i<(loop?n:n-1);++i) for(int j=0;j<seg;++j) {
        const uint32_t a=base+i*seg+j,b=base+i*seg+(j+1)%seg,c=base+((i+1)%n)*seg+j,d=base+((i+1)%n)*seg+(j+1)%seg;
        const Vec3 out=(m.verts[a].pos+m.verts[d].pos)*.5f-(p[i]+p[(i+1)%n])*.5f;
        emitTri(m,a,b,c,out);
        emitTri(m,b,d,c,out);
    }
    if(!loop) {disc(m,p[0],-first,r,color,seg);disc(m,p[n-1],last,r,color,seg);}
}
// Woven belt: flat, both sides, `wide` is half of its width.
void strap(Mesh& m,const std::vector<Vec3>& p,Vec3 across,float wide,Vec3 color) {
    const int n=int(p.size())-1;
    for(float s:{-1.f,1.f}) turned(m,1,n,color,false,[&](float u,float v){
        const int i=int(v*n+.5f);
        const Vec3 t=p[std::min(i+1,n)]-p[std::max(i-1,0)];
        return p[i]+across*((2*u-1)*wide)+normalizeSafe(cross(t,across),Z)*(.0012f*s);
    },[&](float,float v){
        const int i=std::min(int(v*n),n-1);
        return cross(p[i+1]-p[i],across)*s;
    });
}
// Outline of a rectangle with round corners, counted from +x round through +y.
Vec3 around(float hx,float hy,float r,int i,int k,Vec3* way=nullptr) {
    const int corner=i/(k+1),j=i%(k+1);
    const float a=(corner+float(j)/k)*HALF_PI;
    const Vec3 d(std::cos(a),std::sin(a),0);
    if(way) *way=d;
    return Vec3((corner==0||corner==3?1.f:-1.f)*(hx-r),(corner<2?1.f:-1.f)*(hy-r),0)+d*r;
}
// Plate with round corners and a soft front edge, facing -Z of its frame, `deep` thick.
void plate(Mesh& m,Vec3 p,Quat q,float hx,float hy,float deep,float corner,float soft,Vec3 color,int k=4) {
    corner=std::min(corner,.98f*std::min(hx,hy));
    soft=std::min(soft,std::min(corner,deep));
    const int n=4*(k+1);
    auto edge=[&](int i,float in,float back){
        Vec3 d;
        return p+rotate(q,around(hx,hy,corner,i%n,k,&d)-d*in+Z*back);
    };
    turned(m,n,4,color,true,[&](float u,float v){
        const int i=int(u*n+.5f),j=int(v*4+.5f);
        if(!j) return edge(i,0,deep);
        const float a=(j-1)/3.f*HALF_PI;
        return edge(i,soft*(1-std::cos(a)),soft*(1-std::sin(a)));
    },[&](float u,float v){
        Vec3 d,e;
        const int i=int(u*n);
        around(hx,hy,corner,i%n,k,&d);
        around(hx,hy,corner,(i+1)%n,k,&e);
        return rotate(q,normalizeSafe(d+e,X)-Z*(v>.25f?1.f:0.f));
    });
    const uint32_t base=uint32_t(m.verts.size());
    for(int i=-1;i<n;++i) {SimpleVertex v{};v.pos=i<0?p:edge(i,soft,0);v.col=color;m.verts.push_back(v);}
    for(int i=0;i<n;++i) emitTri(m,base,base+1+i,base+1+(i+1)%n,rotate(q,-Z));
}
// Half-round bead round such a plate: surrounds of vents, screens, windows and trays.
void bead(Mesh& m,Vec3 p,Quat q,float hx,float hy,float corner,float wide,float proud,Vec3 color,int k=5) {
    const int n=4*(k+1);
    turned(m,n,6,color,true,[&](float u,float v){
        Vec3 d;
        const Vec3 e=around(hx,hy,corner,int(u*n+.5f)%n,k,&d);
        return p+rotate(q,e+d*(wide*(v-.5f))-Z*(proud*std::sin(PI*v)));
    },[&](float u,float v){
        Vec3 d;
        around(hx,hy,corner,int(u*n)%n,k,&d);
        return rotate(q,d*(-std::cos(PI*v)*proud)-Z*(std::sin(PI*v)*wide+.0005f));
    });
}
// Upholstered block: a crowned face with side rolls, an insert between two seams, piping on the edge.
struct Axes {Vec3 o,x,y,z;};        // across, along, out of the cushion
struct Pad {float half,length,crown,under,round,split; int pleats;};
template<class F> void cushion(Mesh& m,const Axes& a,const Pad& p,Vec3 side,Vec3 middle,F shape) {
    auto plan=[&](float s,float t){
        const float end=(1-std::fabs(t))*p.length*.5f;
        const float cut=end<p.round?p.round-std::sqrt(std::max(0.f,sq(p.round)-sq(p.round-end))):0;
        return a.o+a.x*(s*(p.half-cut))+a.y*(t*p.length*.5f);
    };
    auto rise=[](float s){return std::sqrt(std::max(0.f,1-std::pow(std::fabs(s),6.f)));};
    auto face=[&](float s,float t){
        const float in=std::fabs(s)-p.split;
        float h=p.crown-.0075f*std::exp(-sq(in*p.half/.007f));
        if(p.pleats && in<0) h-=.0062f*(1-std::pow(std::fabs(std::sin(PI*p.pleats*(t*.5f+.5f))),.5f));
        return plan(s,t)+a.z*((h+shape(s,t))*rise(s)*rise(t));
    };
    const int rows=p.pleats?std::max(28,p.pleats*8):28;
    for(float s:{-1.f,1.f}) patch(m,12,rows,a.z,side,[&](float u,float v){
        return face(s*(p.split+(1-p.split)*(1-sq(1-u))),ends(v));
    });
    patch(m,14,rows,a.z,middle,[&](float u,float v){return face(p.split*(2*u-1),ends(v));});
    patch(m,14,14,-a.z,side,[&](float u,float v){
        const float s=ends(u),t=ends(v);
        return plan(s,t)-a.z*(p.under*rise(s)*rise(t));
    });
    std::vector<Vec3> rim;
    const int n=22,e=8;
    for(int i=0;i<n;++i) rim.push_back(plan(1,ends(float(i)/n)));
    for(int i=0;i<e;++i) rim.push_back(plan(1-2.f*i/e,1));
    for(int i=0;i<n;++i) rim.push_back(plan(-1,-ends(float(i)/n)));
    for(int i=0;i<e;++i) rim.push_back(plan(2.f*i/e-1,-1));
    tube(m,rim,.0036f,piping,7,true);
    for(float s:{-1.f,1.f}) {
        std::vector<Vec3> seam;
        for(int i=0;i<=26;++i) seam.push_back(face(s*p.split,.985f*ends(i/26.f))+a.z*.0024f);
        tube(m,seam,.0027f,piping,6);
    }
}
float skin(float y) {
    static const float t[][2]={{.62f,.90f},{.75f,.903f},{.85f,.89f},{.95f,.874f},{1.05f,.870f},{1.15f,.867f},{1.25f,.884f},{1.29f,.872f},
        {1.32f,.842f},{1.35f,.805f},{1.38f,.792f},{1.86f,.646f},{1.89f,.62f}};
    return line(t,y);
}
float trimX(float y) {
    static const float t[][2]={{.64f,.850f},{.80f,.843f},{.95f,.829f},{1.10f,.819f},{1.22f,.809f},{1.28f,.797f},{1.32f,.783f},{1.355f,.768f}};
    return line(t,y);
}
float glassX(float y) {return .798f-(y-1.355f)*.2964f;}
// Inside of the back wall: pressed steel up to the sill, then the frame of the rear window.
float wallZ(float y) {
    static const float t[][2]={{.70f,.398f},{.95f,.392f},{1.02f,.352f},{1.33f,.343f},{1.38f,.341f},{1.80f,.471f}};
    return line(t,y);
}
float roofY(float x,float z) {
    static const float t[][2]={{.50f,1.846f},{.58f,1.861f},{.72f,1.869f},{1.10f,1.867f},{1.28f,1.857f},{1.40f,1.838f}};
    return line(t,z)-.050f*std::pow(std::fabs(x)/.6f,2.5f);
}
// How far the cab reaches at the feet of the windscreen pillars, where the body draws in to the bonnet.
float footX(float z) {
    static const float t[][2]={{1.60f,.774f},{1.70f,.783f},{1.75f,.765f},{1.80f,.726f},{1.84f,.670f}};
    return line(t,z);
}
Quat facing(float s) {return Quat::rotY(s*HALF_PI);}      // a plate on the inside of the side s

// ---- the box one sits in ------------------------------------------------------------------
void body(const Cab& k) {
    Mesh& c=k.c;
    auto at=[&](float x,float y,float z){return k.at(x,y,z);};
    // Floor, toe board and bulkhead. The doorway is stepped, so the floor is narrower there.
    struct Bay {float x,z0,z1;};
    for(Bay b:{Bay{.852f,.36f,.832f},Bay{.80f,.832f,1.718f}})
        patch(c,24,12,Y,tread,[&](float u,float v){return at((2*u-1)*b.x,.711f,lerpf(b.z0,b.z1,v));});
    patch(c,6,6,-Y,pitch,[&](float u,float v){return at((2*u-1)*.85f,.690f,lerpf(.36f,1.80f,v));});
    auto toe=[&](float x,float v){return bend(at(x,.7115f,1.585f),at(x,.7115f,1.755f),at(x,.945f,1.800f),v);};
    patch(c,24,12,Y-Z,tread,[&](float u,float v){return toe((2*u-1)*.805f,v);});
    static const float shield[][2]={{1.12f,.805f},{1.16f,.745f},{1.27f,.700f},{1.36f,.670f}};
    patch(c,12,10,-Z,pitch,[&](float u,float v){const float y=lerpf(.94f,1.36f,v);return at((2*u-1)*line(shield,y),y,1.800f+.028f*v);});
    patch(c,6,10,Z,pitch,[&](float u,float v){const float y=lerpf(.70f,1.35f,v);return at((2*u-1)*line(shield,y),y,1.835f);});
    for(float s:{-1.f,1.f}) {
        const Vec3 in=X*-s;
        // Step inside the door with a riser and a grooved aluminium edge.
        patch(c,8,1,X*s,tread,[&](float u,float v){return at(s*.80f,.711f-.069f*v,lerpf(.832f,1.718f,u));});
        patch(c,8,2,Y,tread,[&](float u,float v){return at(s*(.80f+.082f*v),.642f,lerpf(.832f,1.718f,u));});
        pad(c,at(s*.795f,.713f,1.275f),{.017f,.005f,.436f},.003f,alloy);
        pad(c,at(s*.873f,.645f,1.275f),{.012f,.005f,.436f},.003f,alloy);
        // Seal of the door along the sill: a rounded rubber lip that lies against the closed door.
        patch(c,10,6,Y,pitch,[&](float u,float v){return at(s*lerpf(.808f,.849f,v),.7135f+.0045f*std::sin(PI*std::min(1.f,1.6f*v))-.013f*sq(v),lerpf(.836f,1.714f,u));});
        for(int i=-9;i<=9;++i) addBox(c,at(s*.838f,.643f,1.275f+.046f*i),{.026f,.0022f,.0095f},flat,slate);
        for(float z:{.832f,1.718f}) patch(k.m.shell,4,14,Z*(z<1?1.f:-1.f),Vec3(1),[&](float u,float v){
            const float y=lerpf(.640f,1.345f,v);
            return at(s*lerpf(std::min(.79f,trimX(y)-.001f),skin(y)-.013f,u),y,z);
        });
        // Under the dash the front frame is behind a kick panel, so no scrap of paint shows beside the pedals.
        patch(c,5,10,-Z,slate,[&](float u,float v){return at(s*lerpf(.770f,.851f,u),lerpf(.650f,1.200f,v),1.7135f);});
        // The corner of the cab at the back has an open seam in the model: a strip of the same paint behind it.
        patch(k.m.shell,6,8,-Z,Vec3(1),[&](float u,float v){return at(s*lerpf(.54f,.74f,u),lerpf(.68f,1.33f,v),.3490f);});
        // Rubber lip that closes the gap behind the edges of the door.
        for(float z:{.844f,1.708f}) patch(c,1,14,in,pitch,[&](float u,float v){const float y=lerpf(.650f,1.350f,v);return at(s*(trimX(y)+.014f),y,z+.016f*(2*u-1));});
        patch(c,4,10,in,stone,[&](float u,float v){return at(s*.804f,lerpf(.64f,1.39f,v),lerpf(1.716f,1.815f,u));});
        // Behind the door: the side trim runs round the corner into the back wall.
        patch(c,10,18,in,stone,[&](float u,float v){const float y=lerpf(.70f,1.325f,v);return at(s*trimX(y),y,lerpf(.834f,.470f,u));});
        patch(c,10,18,in+Z,stone,[&](float u,float v){
            const float y=lerpf(.70f,1.325f,v),x=trimX(y),z=wallZ(y);
            return bend(at(s*x,y,.470f),at(s*x,y,z),at(s*(x-.125f),y,z),u);
        });
        patch(c,12,5,in+Y,crash,[&](float u,float v){
            const float z=lerpf(.834f,.440f,u);
            return bend(at(s*trimX(1.325f),1.325f,z),at(s*.757f,1.366f,z),at(s*.798f,1.357f,z),v);
        });
        auto pillar=[&](int nu,int nv,Vec3 out,auto a,auto mid,auto b){
            patch(c,nu,nv,out,lining,[&](float u,float v){return bend(a(v),mid(v),b(v),u);});
        };
        auto height=[](float v){return lerpf(1.345f,1.815f,v);};
        pillar(12,12,in,
            [&](float v){const float y=height(v);return at(s*(glassX(y)-.003f),y,.698f+.051f*(y-1.355f));},
            [&](float v){const float y=height(v);return at(s*(glassX(y)-.066f),y,.800f-.02f*(y-1.355f));},
            [&](float v){const float y=height(v),low=smooth((1.47f-y)/.08f);return at(s*(glassX(y)-.003f-.012f*low),y,.906f-.081f*(y-1.355f)+.010f*low);});
        pillar(16,14,in+Z,
            [&](float v){const float y=height(v);return at(s*(glassX(y)-.003f),y,.548f+.2527f*(y-1.355f));},
            [&](float v){const float y=height(v);return at(s*(glassX(y)-.040f),y,.360f+.31f*(y-1.37f));},
            [&](float v){const float y=height(v);return at(s*(.672f-.31f*(y-1.41f)),y,.316f+.3234f*(y-1.37f));});
        // Windscreen pillar: from the edge of the screen to the edge of the door glass.
        static const float front[][2]={{1.35f,1.604f},{1.50f,1.600f},{1.516f,1.596f},{1.617f,1.516f},{1.775f,1.374f},{1.794f,1.349f},{1.82f,1.27f}};
        pillar(16,20,in-Z,
            [&](float v){const float y=lerpf(1.395f,1.832f,v);const float low=smooth((1.54f-y)/.06f);return at(s*(.703f-.306f*std::max(0.f,y-1.466f)-.009f*low),y,1.768f-.850f*(y-1.442f)-.004f*low);},
            [&](float v){const float y=lerpf(1.37f,1.825f,v);return at(s*(.700f-.330f*std::max(0.f,y-1.44f)),y,1.640f-.80f*(y-1.442f));},
            [&](float v){const float y=lerpf(1.345f,1.820f,v);return at(s*(glassX(y)-.003f-.010f*smooth((1.56f-y)/.06f)),y,line(front,y)-.008f-.021f*smooth((1.62f-y)/.10f));});
        // Rail over the doors, into the headlining.
        patch(c,30,8,in-Y,lining,[&](float u,float v){
            const float z=lerpf(.440f,1.440f,u);
            const float in=.014f*smooth((z-1.26f)/.12f)+.038f*smooth((.540f-z)/.07f);       // the corners of the roof are round
            return bend(at(s*(.6615f-in),1.808f-.3f*in,z),at(s*(.630f-.5f*in),1.780f,z),at(s*.560f,roofY(.560f,std::max(z,.52f)),z),v);
        });
        // Grab handle on the pillar and the hinge covers of it.
        const Vec3 low=at(s*.700f,1.478f,1.610f),high=at(s*.622f,1.735f,1.402f),off=(in-Z*.55f)*.040f;
        tube(c,path({low,low+off*.75f+Y*.012f,lerp(low,high,.22f)+off,lerp(low,high,.78f)+off,high+off*.75f-Y*.012f,high},6),.0125f,crash,12);
        for(Vec3 p:{low,high}) pad(c,p+off*.10f,{.020f,.026f,.024f},.013f,crash,Quat::rotX(-.64f));
    }
    // Headlining with the two headers.
    patch(c,30,24,-Y,lining,[&](float u,float v){const float x=.562f*(2*u-1),z=lerpf(.52f,1.38f,v);return at(x,roofY(x,z),z);});
    patch(c,30,8,-Y-Z,lining,[&](float u,float v){
        const float x=.605f*(2*u-1);
        return bend(at(x,roofY(std::min(std::fabs(x),.562f),1.38f),1.38f),at(x,1.806f-.03f*sq(x/.6f),1.448f-.10f*x*x),at(x,1.838f-.022f*x*x,1.503f-.168f*x*x),v);
    });
    patch(c,30,8,-Y+Z,lining,[&](float u,float v){
        const float x=.605f*(2*u-1);
        return bend(at(x,roofY(std::min(std::fabs(x),.562f),.52f),.52f),at(x,1.795f-.03f*sq(x/.6f),.478f),at(x,1.812f-.06f*x*x,.446f),v);
    });
    for(float x:{-.30f,.30f}) {     // two dome lamps
        const Vec3 p=at(x,roofY(x,.86f)-.004f,.86f);
        plate(c,p,Quat::rotX(-HALF_PI),.066f,.034f,.012f,.014f,.004f,stone);
        plate(k.m.glow,p-Y*.0012f,Quat::rotX(-HALF_PI),.052f,.022f,.004f,.010f,.002f,{.60f,.58f,.50f});
        pad(c,p+Vec3(.058f,-.002f,0),{.005f,.003f,.010f},.002f,slate);
    }
}

void backWall(const Cab& k) {
    Mesh& c=k.c;
    auto at=[&](float x,float y,float z){return k.at(x,y,z);};
    // Pressed ribs, a plain margin round them, and the seam over the frame member.
    auto wall=[&](float x,float y){
        const float inside=smooth((.650f-std::fabs(x))/.035f)*smooth((y-1.005f)/.03f)*smooth((1.312f-y)/.03f);
        const float wave=smooth(1.9f*std::fabs(std::sin(PI*(x/.0929f+.5f)))-.45f);
        return at(x,y,wallZ(y)+.013f*wave*inside);
    };
    patch(c,168,18,Z,sheet,[&](float u,float v){return wall((2*u-1)*.735f,lerpf(.94f,1.345f,v));});
    patch(c,4,3,Z,sheet,[&](float u,float v){const float y=lerpf(.70f,.95f,v);return at((2*u-1)*.735f,y,wallZ(y));});
    patch(c,24,5,Y+Z,crash,[&](float u,float v){        // rolled sill of the window
        const float x=(2*u-1)*.70f;
        return bend(at(x,1.340f,.343f),at(x,1.396f,.352f),at(x,1.384f,.309f),v);
    });
    for(int i=0;i<=8;++i) disc(c,at(-.66f+.165f*i,1.327f,.3445f),Z,.0052f,steel,10);
    // Rubber of the window and the guard bars that keep the load of the roof rack out of it.
    std::vector<Vec3> seal;
    const int n=4*7;
    for(int i=0;i<n;++i) {
        const Vec3 p=around(.607f,.203f,.045f,i,6);
        const float y=1.586f+p.y;
        seal.push_back(at(p.x/.607f*(.670f-.31f*(y-1.41f)),y,.328f+.3234f*(y-1.37f)));       // along the edge of the lining
    }
    tube(c,seal,.0125f,tread,8,true);
    for(int i=0;i<5;++i) {
        const float y=1.442f+.070f*i,x=.655f-.31f*(y-1.41f),z=.352f+.3234f*(y-1.37f);
        tube(c,{at(-x,y,z),at(x,y,z)},.0062f,slate,8);
    }
    for(float x:{-.33f,.33f}) {
        const Vec3 a=at(x,1.392f,.350f),b=at(x,1.782f,.478f);
        const Quat lean=Quat::rotX(std::atan2(b.z-a.z,b.y-a.y));
        pad(c,(a+b)*.5f+Z*.010f,{.012f,.205f,.004f},.003f,slate,lean);
        for(Vec3 p:{a,b}) {pad(c,p+Z*.004f,{.017f,.016f,.010f},.006f,slate,lean);disc(c,p+Z*.0145f,Z,.0055f,steel,10);}
    }
    // Two coat hooks on the sill.
    for(float x:{-.105f,.128f}) {
        const Vec3 p=at(x,1.346f,.366f);
        plate(c,p-Z*.004f,Quat::rotY(PI),.013f,.024f,.010f,.010f,.003f,steel);
        tube(k.m.metal,path({p,p+Vec3(0,-.012f,.028f),p+Vec3(0,-.004f,.048f),p+Vec3(0,.017f,.051f)},5),.0042f,steel,8);
        tube(k.m.metal,path({p+Y*.010f,p+Vec3(0,.024f,.018f),p+Vec3(0,.045f,.026f)},5),.0042f,steel,8);
    }
    // Locker across the cab under the wall: two lids with rubber catches.
    pad(c,at(0,.838f,.500f),{.742f,.128f,.118f},.018f,slate);
    for(float s:{-1.f,1.f}) {
        plate(c,at(s*.372f,.978f,.500f),Quat::rotX(HALF_PI),.352f,.108f,.014f,.024f,.006f,stone);
        for(int i=-3;i<=3;++i) pad(c,at(s*.372f+.075f*i,.9785f,.500f),{.0085f,.0030f,.080f},.0025f,stone);
        for(float x:{.17f,.57f}) {
            pad(c,at(s*x,.968f,.616f),{.016f,.020f,.006f},.004f,tread);
            pad(c,at(s*x,.948f,.622f),{.011f,.006f,.006f},.004f,tread);
        }
    }
    // Fire extinguisher strapped to the wall between the seats, warning triangle in its case.
    const float x=.012f,z=.452f;
    turned(c,28,16,signal,true,[&](float u,float v){
        const float a=TWO_PI*u,h=v*.262f;
        const float r=.0475f*std::sqrt(std::max(.06f,1-sq(std::max(0.f,h-.205f)/.0625f)))*(h<.006f?.93f:1.f);
        return at(x+r*std::cos(a),.984f+h,z+r*std::sin(a));
    },[](float u,float v){return Vec3(std::cos(TWO_PI*u),v>.80f?1.5f:0.f,std::sin(TWO_PI*u));});
    addCyl(c,at(x,1.236f,z),at(x,1.262f,z),.0135f,steel,16);
    pad(c,at(x,1.268f,z+.006f),{.012f,.010f,.020f},.005f,pitch);
    pad(c,at(x,1.279f,z+.034f),{.0085f,.0035f,.038f},.003f,signal,Quat::rotX(-.22f));
    pad(c,at(x,1.258f,z+.030f),{.0075f,.003f,.030f},.0025f,steel,Quat::rotX(.10f));
    disc(c,at(x+.017f,1.254f,z+.006f),X,.0095f,paper,14);
    tube(c,path({at(x-.012f,1.266f,z),at(x-.046f,1.262f,z+.010f),at(x-.062f,1.205f,z+.012f),at(x-.058f,1.120f,z+.012f)},7),.0062f,pitch,8);
    turned(c,20,2,paper,false,[&](float u,float v){
        const float a=lerpf(.42f,2.72f,u);
        return at(x+.0482f*std::cos(a),1.052f+.075f*v,z+.0482f*std::sin(a));
    },[](float u,float){const float a=lerpf(.42f,2.72f,u);return Vec3(std::cos(a),0,std::sin(a));});
    for(int i=0;i<4;++i) turned(c,14,1,i?dim:signal,false,[&](float u,float v){
        const float a=lerpf(.80f,2.34f,u);
        return at(x+.0486f*std::cos(a),1.112f-.013f*i-(i?.0035f:.0080f)*v,z+.0486f*std::sin(a));
    },[](float u,float){const float a=lerpf(.80f,2.34f,u);return Vec3(std::cos(a),0,std::sin(a));});
    for(float y:{1.022f,1.158f}) {
        sweepArc(at(x,y,z),Y,X,Z,.0490f,-.42f,PI+.42f,24,.0085f,.0013f,slate,c);
        pad(c,at(x,y,.392f),{.052f,.0085f,.034f},.003f,slate);
        pad(c,at(x+.012f,y,z+.0500f),{.013f,.0065f,.0035f},.002f,steel);
    }
    {
        const Quat q=Quat::rotY(PI)*Quat::rotX(-.10f);
        const Vec3 p=at(.292f,1.016f,.436f),n=rotate(q,-Z),up=rotate(q,Y);
        plate(c,p,q,.196f,.0270f,.046f,.012f,.007f,signal,5);
        bead(c,p+n*.0002f,q,.184f,.0185f,.008f,.003f,.0016f,signal,3);
        for(float x1:{-.120f,.060f}) {
            pad(c,p+X*x1+up*.024f+n*.002f,{.013f,.010f,.004f},.003f,pitch,q);
            pad(c,p+X*x1+up*.017f+n*.004f,{.009f,.004f,.003f},.002f,steel,q);
        }
        auto e=[&](int i,float r){const float t=TWO_PI*i/3;return p-X*.156f-up*.003f+n*.0006f+X*(r*std::sin(t))+up*(r*std::cos(t));};
        for(int i=0;i<3;++i) stroke(c,n,e(i,.0135f),e(i+1,.0135f),.0030f,paper);
    }
}

// ---- floor: hump, mats, pedals, levers ------------------------------------------------------
float humpY(float z) {
    static const float t[][2]={{1.10f,.713f},{1.14f,.742f},{1.19f,.792f},{1.26f,.818f},{1.42f,.836f},{1.60f,.872f},{1.80f,.918f}};
    return line(t,z);
}
void floorKit(const Cab& k) {
    Mesh& c=k.c;
    auto at=[&](float x,float y,float z){return k.at(x,y,z);};
    // Engine hump under the same rubber as the floor, with a clipped service lid.
    auto hump=[&](float s,float z){
        const float top=k.g+humpY(z)-(k.g+.711f),w=.150f+.028f*smooth((z-1.2f)/.5f);
        const float a=std::fabs(s),h=1-std::pow(a,5.f);
        return at(std::copysign(w*(a<.80f?a/.80f*.86f:.86f+.14f*std::sin((a-.80f)/.20f*HALF_PI)+.02f*sq((a-.8f)/.2f)),s),.711f+top*h,z);
    };
    patch(c,48,40,Y,tread,[&](float u,float v){return hump(ends(u),lerpf(1.10f,1.80f,v));});
    for(int i=-4;i<=4;++i) {
        std::vector<Vec3> rib;
        for(int j=0;j<=16;++j) rib.push_back(hump(.075f*i,lerpf(1.165f,1.300f,j/16.f))+Y*.0005f);
        tube(c,rib,.0030f,tread,6);
    }
    // Mats: a raised border with ribs along the way the boots go.
    auto carpet=[&](float x0,float x1,float z0,float z1) {
        const float x=.5f*(x0+x1),z=.5f*(z0+z1),hx=.5f*(x1-x0),hz=.5f*(z1-z0);
        plate(c,at(x,.7185f,z),Quat::rotX(HALF_PI),hx,hz,.008f,.030f,.004f,tread);
        bead(c,at(x,.7180f,z),Quat::rotX(HALF_PI),hx-.013f,hz-.013f,.022f,.012f,.0065f,tread);
        for(float r=x0+.040f;r<x1-.035f;r+=.0235f) pad(c,at(r,.7195f,z),{.0058f,.0034f,hz-.040f},.0028f,tread);
    };
    carpet(-.752f,-.198f,1.165f,1.560f);
    carpet(.198f,.752f,1.165f,1.560f);
    auto toe=[&](float x,float v){return bend(at(x,.7115f,1.585f),at(x,.7115f,1.755f),at(x,.945f,1.800f),v);};
    for(float s:{-1.f,1.f}) for(int i=0;i<20;++i) {
        std::vector<Vec3> rib;
        for(int j=0;j<=8;++j) rib.push_back(toe(s*(.225f+.0265f*i),lerpf(.10f,.93f,j/8.f))+Vec3(0,.0008f,-.0008f));
        tube(c,rib,.0036f,tread,6);
    }
    // Three hung pedals with ribbed rubbers. The feet of the driver rest on the outer two.
    for(int i=0;i<3;++i) {
        const bool gas=i==2;
        const Vec3 p=(gas?k.k.pedalGas:k.k.pedalBrake+X*(i?.060f:-.064f))+Vec3(0,.056f,.046f);
        const Quat q=Quat::rotX(.42f);
        const float hx=gas?.026f:.037f,hy=gas?.070f:.034f;
        plate(c,p+rotate(q,Z*.004f),q,hx,hy,.010f,.010f,.003f,slate);
        plate(c,p,q,hx-.002f,hy-.002f,.006f,.009f,.003f,tread);
        for(int j=-4;j<=4;++j) if(gas||std::abs(j)<3) pad(c,p+rotate(q,Vec3(0,j*.0136f,-.0012f)),{hx-.008f,.0032f,.0028f},.002f,tread,q);
        const Vec3 foot=p+rotate(q,Vec3(0,gas?.020f:.010f,.014f));
        tube(c,path({foot,foot+Vec3(gas?.004f:0,.075f,.052f),foot+Vec3(gas?.012f:.006f,.190f,.062f),foot+Vec3(gas?.012f:.006f,.300f,.040f)},6),gas?.0070f:.0092f,slate,10);
    }
    // Gaiter of the gear lever: a rubber cone in folds on a screwed frame.
    const Vec3 gate=at(-.028f,.914f,1.395f);
    const float foot=humpY(1.395f)+.002f;
    plate(c,at(gate.x,foot+.008f,gate.z),Quat::rotX(HALF_PI)*Quat::rotX(-.08f),.100f,.104f,.016f,.030f,.005f,slate);
    for(float x:{-.084f,.084f}) for(float z:{-.088f,.088f}) disc(c,at(gate.x+x,foot+.0092f+.08f*z,gate.z+z),Y,.0052f,steel,10);
    turned(c,44,40,tread,true,[&](float u,float v){
        const float a=TWO_PI*u,fold=.0062f*std::cos(TWO_PI*4*v)*(1-.4f*v);
        const float r=lerpf(.082f,.0375f,std::pow(v,.8f))+fold;
        const float e=.80f+.20f*v;
        auto soft=[&](float t){return std::copysign(std::pow(std::fabs(t),e),t);};
        return Vec3(gate.x+r*soft(std::cos(a)),lerpf(k.g+foot+.009f,gate.y,v),gate.z+r*soft(std::sin(a)));
    },[](float u,float){return Vec3(std::cos(TWO_PI*u),.5f,std::sin(TWO_PI*u));});
    sweepArc(gate,Y,X,Z,.036f,0,TWO_PI,36,.0045f,.0040f,tread,c);
    disc(c,gate-Y*.004f,Y,.036f,pitch,30);
    Mesh& stick=k.m.lever;
    tube(stick,path({{0,-.050f,0},{0,.030f,-.004f},{-.012f,.105f,-.040f},{-.046f,.178f,-.104f},{-.060f,.232f,-.132f}},7),.0098f,alloy,16);
    tube(stick,path({{-.046f,.178f,-.104f},{-.055f,.212f,-.122f},{-.0615f,.238f,-.1345f}},4),.0135f,crash,16);
    {
        // Round knob, flat on top with the pattern of the gears: a double H and reverse.
        const Vec3 o(-.064f,.262f,-.143f);
        const Quat q=Quat::rotX(1.02f);
        const Vec3 n=rotate(q,-Z),up=rotate(q,Y);
        turned(stick,30,18,crash,true,[&](float u,float v){
            const float a=TWO_PI*u,b=lerpf(-1.25f,1.02f,v);
            return o+(X*std::cos(a)+up*std::sin(a))*(.0295f*std::cos(b))+n*(.0285f*std::sin(b));
        },[&](float u,float v){
            const float a=TWO_PI*u,b=lerpf(-1.25f,1.02f,v);
            return (X*std::cos(a)+up*std::sin(a))*std::cos(b)+n*std::sin(b);
        });
        const Vec3 f=o+n*.0246f;
        disc(stick,f,n,.0160f,pitch,28);
        sweepArc(f,n,X,up,.0160f,0,TWO_PI,30,.0012f,.0010f,steel,stick);
        const Vec3 e=f+n*.0005f;
        stroke(stick,n,e-X*.0118f,e+X*.0118f,.0011f,white);
        for(int i=0;i<5;++i) {
            const Vec3 x=e+X*(-.0118f+.0059f*i);
            stroke(stick,n,x+up*(i?.0052f:0.f),x-up*.0052f,.0011f,white);
        }
    }
    // Parking brake between the driver and the double seat.
    const Vec3 root=at(-.1555f,.770f,1.030f),grip=at(-.1555f,.965f,1.262f),way=normalize(grip-root);
    pad(c,at(-.1555f,.748f,1.050f),{.018f,.040f,.075f},.010f,slate);
    tube(c,{root,grip-way*.105f},.0085f,slate,12);
    tube(c,path({grip-way*.120f,grip-way*.090f,grip-way*.045f,grip-way*.006f},5),.0142f,crash,16);
    addCyl(c,grip-way*.006f,grip+way*.009f,.0072f,signal,14);
    disc(c,grip+way*.009f,way,.0072f,signal,14);
}

// ---- seats ----------------------------------------------------------------------------------
void seats(const Cab& k) {
    Mesh& c=k.c;
    const Vec3 hip=k.k.hip;
    auto at=[&](float x,float y,float z){return k.at(x,y,z);};
    const Vec3 up(0,.9801f,-.1987f),out(0,.1987f,.9801f);       // of a backrest
    const Vec3 far_(0,.0523f,.9986f),over(0,.9986f,-.0523f);    // of a cushion, a little up in front
    auto bottom=[&](float x,float half,float split){
        cushion(c,{at(x,.880f,.968f),X,far_,over},{half,.520f,.042f,.036f,.050f,split,5},vinyl,cloth,[&](float s,float t){
            const float roll=std::exp(-sq((std::fabs(s)-.83f)*half/.034f));
            return .017f*roll+.010f*smooth((t-.35f)/.6f)-.010f*std::exp(-sq((t+.35f)/.35f))*(1-s*s);
        });
    };
    auto back=[&](float x,float half,float split){
        cushion(c,{at(x,1.166f,.758f),X,up,out},{half,.598f,.044f,.050f,.066f,split,6},vinyl,cloth,[&](float s,float t){
            const float roll=std::exp(-sq((std::fabs(s)-.82f)*half/.036f));
            return .024f*roll*(1-.45f*smooth((t-.2f)/.7f))+.014f*std::exp(-sq((t+.42f)/.30f))*(1-s*s);
        });
    };
    auto head=[&](float x){
        const Vec3 o=at(x,1.553f,.680f);
        for(float s:{-1.f,1.f}) addCyl(k.m.metal,o+X*(.052f*s)-up*.150f,o+X*(.052f*s)-up*.060f,.0062f,steel,12);
        for(float s:{-1.f,1.f}) pad(c,o+X*(.052f*s)-up*.104f,{.013f,.008f,.013f},.005f,crash,Quat::rotX(-.2f));
        cushion(c,{o,X,up,out},{.138f,.172f,.044f,.034f,.048f,.60f,0},vinyl,cloth,[](float s,float t){return -.006f*(1-s*s)*(1-t*t);});
    };
    auto buckle=[&](float x,float z,float lean){
        const Quat q=Quat::rotX(.35f)*Quat::rotZ(lean);
        const Vec3 p=at(x,.915f,z);
        pad(c,p,{.0085f,.050f,.0125f},.005f,webbing,q);
        pad(c,p+rotate(q,Y*.062f),{.0135f,.026f,.0195f},.006f,pitch,q);
        pad(c,p+rotate(q,Y*.0875f),{.0095f,.0035f,.0140f},.003f,signal,q);
    };
    // Driver: a sprung seat, its rubber bellows on a steel foot.
    {
        const float x=hip.x;
        bottom(x,.226f,.60f);
        back(x,.226f,.58f);
        head(x);
        pad(c,at(x,.722f,.965f),{.196f,.011f,.215f},.007f,slate);
        for(float s:{-1.f,1.f}) pad(c,at(x+.165f*s,.732f,.965f),{.017f,.008f,.245f},.005f,steel);
        const int ring=4*7;
        turned(c,ring,40,tread,true,[&](float u,float v){
            Vec3 d;
            const Vec3 e=around(.166f,.190f,.050f,int(u*ring+.5f)%ring,6,&d);
            const float fold=.0105f*std::cos(TWO_PI*5*v);
            return at(x+e.x+d.x*fold,.737f+.098f*v,.965f+e.y+d.y*fold);
        },[&](float u,float){Vec3 d;around(.166f,.190f,.050f,int(u*ring)%ring,6,&d);return Vec3(d.x,0,d.y);});
        pad(c,at(x,.843f,.965f),{.208f,.013f,.228f},.010f,slate);
        // Weight dial and the two levers of the spring under the front edge.
        const Vec3 dial=at(x+.060f,.823f,1.196f);
        addCyl(c,dial,dial+Z*.024f,.0215f,crash,26);
        for(int i=0;i<14;++i) {const float a=TWO_PI*i/14;addCyl(c,dial+Vec3(.0215f*std::cos(a),.0215f*std::sin(a),0),dial+Vec3(.0215f*std::cos(a),.0215f*std::sin(a),.0235f),.0019f,crash,6);}
        disc(c,dial+Z*.0243f,Z,.0150f,slate,24);
        stroke(c,Z,dial+Vec3(0,.004f,.0247f),dial+Vec3(0,.013f,.0247f),.0026f,white);
        for(float s:{-1.f,1.f}) {
            pad(c,at(x-.075f+.045f*s,.826f,1.205f),{.016f,.0065f,.030f},.005f,crash);
            pad(c,at(x-.075f+.045f*s,.8325f,1.222f),{.0105f,.0012f,.0085f},.001f,s<0?hiVis:piping);
        }
        // Side covers with the recliner, armrest folded up beside the back.
        for(float s:{-1.f,1.f}) {
            plate(c,at(x+s*.2235f,.862f,.850f),facing(-s),.115f,.030f,.016f,.024f,.006f,crash);
            disc(c,at(x+s*.2400f,.866f,.772f),X*s,.0185f,slate,24);
        }
        pad(c,at(x-.246f,.880f,.830f),{.0075f,.011f,.058f},.006f,crash,Quat::rotX(-.25f));
        const Vec3 arm=at(x+.2475f,1.205f,.752f);
        pad(c,arm,{.0165f,.150f,.030f},.0155f,vinyl,Quat::rotX(-.2f));
        addCyl(c,arm-up*.128f-X*.022f,arm-up*.128f+X*.0185f,.0165f,crash,20);
        disc(c,arm-up*.128f+X*.0186f,X,.0165f,slate,20);
        buckle(x+.236f,.905f,-.10f);
        buckle(.183f,.875f,.10f);
        buckle(-.121f,.868f,.12f);
    }
    // Double seat on a pressed box, the middle back folded down as a table.
    {
        const float mid=.027f,outer=.445f;
        pad(c,at(.288f,.782f,.945f),{.408f,.072f,.205f},.016f,slate);
        for(float x:{.10f,.47f}) {
            plate(c,at(x,.782f,1.1515f),Quat::rotY(PI),x<.2f?.150f:.195f,.047f,.006f,.012f,.003f,slate);
            pad(c,at(x,.812f,1.160f),{.030f,.007f,.006f},.004f,crash);
        }
        bottom(mid,.143f,.66f);
        bottom(outer,.258f,.68f);
        back(outer,.246f,.64f);
        head(outer);
        for(float s:{-1.f,1.f}) {
            plate(c,at(outer+s*.243f,.862f,.850f),facing(-s),.105f,.028f,.014f,.022f,.006f,crash);
            disc(c,at(outer+s*.2575f,.866f,.772f),X*s,.0170f,slate,24);
        }
        // The back lies face down on its cushion: soft underneath, a hard tray on top.
        const Quat lie=Quat::rotX(HALF_PI-.055f);
        const Vec3 o=at(mid,1.012f,.945f),n=rotate(lie,-Z),fwd=rotate(lie,Y);
        cushion(c,{o-n*.052f,X,fwd,-n},{.137f,.480f,.034f,.020f,.045f,.60f,0},vinyl,cloth,[](float,float){return 0.f;});
        plate(c,o,lie,.134f,.236f,.050f,.034f,.010f,slate,6);
        bead(c,o,lie,.124f,.226f,.028f,.010f,.0055f,slate,6);
        for(float s:{-1.f,1.f}) {
            const Vec3 cup=o+X*(.058f*s)+fwd*.168f+n*.0008f;
            disc(c,cup,n,.0385f,pitch,34);
            sweepArc(cup,n,X,fwd,.0395f,0,TWO_PI,40,.0042f,.0040f,crash,c);
            sweepArc(cup+n*.0004f,n,X,fwd,.0235f,0,TWO_PI,30,.0008f,.0016f,crash,c);
        }
        // Delivery notes under a spring clip, a pen in the groove.
        const Quat askew=lie*Quat::rotZ(.045f);
        plate(c,o-fwd*.060f+n*.0050f,askew,.094f,.132f,.0045f,.008f,.0015f,brown);
        for(int i=0;i<3;++i) plate(c,o-fwd*(.066f+.001f*i)+n*(.0056f+.0006f*i)+X*(.0015f*i),lie*Quat::rotZ(.045f+.014f*(i-1)),.084f,.116f,.0004f,.002f,.0002f,paper,2);
        const Vec3 page=o-fwd*.068f+n*.0072f+X*.003f;
        const Quat ink=lie*Quat::rotZ(.059f);
        auto on=[&](float x,float y){return page+rotate(ink,Vec3(x,y,0));};
        stroke(c,n,on(-.066f,.076f),on(.010f,.076f),.0055f,pitch);
        for(int i=0;i<9;++i) {
            stroke(c,n,on(-.066f,.054f-.0165f*i),on(i%3==1?.030f:.046f,.054f-.0165f*i),.0014f,slate);
            stroke(c,n,on(.056f,.054f-.0165f*i),on(.068f,.054f-.0165f*i),.0022f,slate);
        }
        pad(c,o+fwd*.060f+n*.0095f,{.036f,.0095f,.0045f},.003f,steel,askew);
        tube(c,{o+fwd*.066f+n*.0145f-X*.030f,o+fwd*.066f+n*.0145f+X*.030f},.0040f,steel,8);
        const Vec3 pen=o+X*.112f-fwd*.050f+n*.0062f;
        tube(c,{pen-fwd*.068f,pen+fwd*.058f},.0042f,cloth,8);
        tube(c,{pen+fwd*.058f,pen+fwd*.071f},.0030f,steel,8);
        for(float s:{-1.f,1.f}) {
            const Vec3 h=at(mid+s*.140f,.938f,.715f);
            pad(c,h,{.0055f,.038f,.024f},.005f,crash);
            disc(c,h+X*(s*.0058f)+Y*.018f,X*s,.0110f,steel,18);
        }
    }
    // Belts of the outer seats: from the reel in the pillar over the loop and down to the floor.
    for(float s:{-1.f,1.f}) {
        const Vec3 loop=at(s*.698f,1.560f,.800f);
        pad(c,loop+X*(s*.010f),{.010f,.026f,.017f},.008f,crash);
        pad(c,loop-X*(s*.004f)-Y*.016f,{.006f,.008f,.029f},.005f,steel);
        strap(c,path({loop-X*(s*.0125f)-Y*.012f,at(s*.728f,1.36f,.812f),at(s*.770f,1.12f,.806f),at(s*.788f,.86f,.800f),at(s*.800f,.745f,.796f)},7),Z,.0235f,webbing);
        pad(c,at(s*.776f,1.130f,.806f),{.0065f,.011f,.030f},.005f,pitch);
        pad(c,at(s*.774f,1.100f,.806f),{.0025f,.026f,.0225f},.002f,steel);
        plate(c,at(s*.822f,.800f,.700f),facing(s),.075f,.085f,.030f,.020f,.008f,stone);
        for(int i=-3;i<=3;++i) pad(c,at(s*(trimX(1.13f)-.0012f),1.130f+.0165f*i,.665f),{.0035f,.0042f,.072f},.002f,pitch);
        bead(c,at(s*(trimX(1.13f)+.001f),1.130f,.665f),facing(s),.082f,.066f,.016f,.012f,.008f,stone);
    }
}
// ---- steering wheel -------------------------------------------------------------------------
// Its own frame: +X to the driver's left, +Y up, +Z to him. Two spokes, nearly flat, hard grained plastic.
void steering(Mesh& w,float radius) {
    const float r=radius-.0025f;
    // Grip about 27 mm thick, with finger waves on the far side; plain where the hands lie.
    turned(w,120,16,grip,true,[&](float u,float v){
        const float a=TWO_PI*u,t=TWO_PI*v;
        const float wave=.0011f*std::cos(40*a)*std::max(0.f,-std::sin(t));
        return Vec3(std::cos(a),std::sin(a),0)*(r+(.0134f+wave)*std::cos(t))+Z*((.0140f+wave)*std::sin(t));
    },[](float u,float v){
        const float a=TWO_PI*u,t=TWO_PI*v;
        return Vec3(std::cos(a),std::sin(a),0)*std::cos(t)+Z*std::sin(t);
    });
    // One bridge from rim to rim: a broad pad in the middle that narrows into two arms.
    auto middle=[&](float s){const float a=std::fabs(s);return -.004f-.071f*std::pow(a,1.9f);};
    auto half=[&](float s){const float a=std::fabs(s);return lerpf(.056f,.0185f,smooth((a-.36f)/.46f));};
    auto face=[&](float s,float t){
        const float a=std::fabs(s),e=std::pow(std::fabs(t),7.f);
        return Vec3(s*.170f,middle(s)+t*half(s),lerpf(.0155f,.0035f,smooth((a-.30f)/.6f))+.0035f*(1-sq(s))-.0095f*e);
    };
    patch(w,56,14,Z,crash,[&](float u,float v){return face(2*u-1,ends(v));});
    patch(w,40,8,-Z,pitch,[&](float u,float v){const float s=2*u-1,t=2*v-1;return Vec3(s*.170f,middle(s)+t*half(s)*.94f,-.0145f-.012f*(1-smooth((std::fabs(s)-.3f)/.4f)));});
    for(float t:{-1.f,1.f}) patch(w,56,3,Y*t,crash,[&](float u,float v){
        const float s=2*u-1;
        return lerp(face(s,t),Vec3(s*.170f,middle(s)+t*half(s)*.94f,-.0145f-.012f*(1-smooth((std::fabs(s)-.3f)/.4f))),v);
    });
    // Horn pad with a groove round it and the sign of a horn.
    const Quat back=Quat::rotY(PI);
    plate(w,{0,-.006f,.0240f},back,.0560f,.0385f,.008f,.022f,.0035f,crash,6);
    bead(w,{0,-.006f,.0188f},back,.0590f,.0415f,.024f,.0045f,.0010f,pitch,6);
    const Vec3 o(0,-.004f,.0244f);
    stroke(w,Z,o+Vec3(.0105f,0,0),o+Vec3(.0020f,0,0),.0034f,dim);
    for(float s:{-1.f,1.f}) stroke(w,Z,o+Vec3(.0025f,.0012f*s,0),o+Vec3(-.0075f,.0066f*s,0),.0015f,dim);
    stroke(w,Z,o+Vec3(-.0078f,-.0078f,0),o+Vec3(-.0078f,.0078f,0),.0016f,dim);
    for(float s:{-1.f,0.f,1.f}) stroke(w,Z,o+Vec3(-.0110f,.0040f*s,0),o+Vec3(-.0155f,.0066f*s,0),.0012f,dim);
    addCyl(w,-Z*.052f,-Z*.012f,.036f,pitch,32);
    for(float s:{-1.f,1.f}) {const Vec3 p(s*.128f,middle(.753f),.0085f);disc(w,p,Z,.0042f,slate,14);}
}

// ---- instruments --------------------------------------------------------------------------
constexpr float rake=.32f,sweep=2.25f,smallSweep=1.02f;
struct Panel {
    Vec3 o; Quat q; Vec3 up,n;
    Panel(Vec3 at,Quat rot) : o(at),q(rot),up(rotate(rot,Y)),n(rotate(rot,-Z)) {}
    Vec3 operator()(float x,float y,float out=0) const {return o+rotate(q,Vec3(x,y,-out));}
};
Panel cluster(const Cab& k) {return {Vec3(k.k.hip.x,k.g+1.325f,1.512f),Quat::rotX(rake)};}
Panel centre(const Cab& k) {return {k.at(.040f,1.168f,1.4145f),Quat::rotX(.115f)};}

void dialFace(const Cab& k,const Panel& f,Vec3 p,float r) {
    addCyl(k.c,p-f.n*.020f,p+f.n*.0005f,r+.0045f,pitch,48);
    disc(k.m.glow,p,f.n,r+.0005f,{.0038f,.0045f,.0055f},56);
    sweepArc(p+f.n*.0016f,f.n,rotate(f.q,X),f.up,r+.0024f,0,TWO_PI,60,.0040f,.0026f,slate,k.c);
    sweepArc(p+f.n*.0050f,f.n,rotate(f.q,X),f.up,r+.0020f,0,TWO_PI,60,.0008f,.0008f,steel,k.m.metal);
}
void hand(const Cab& k,const Panel& f,Vec3 p,CabinLive::Reads reads,float lo,float hi,float turn,float length,float width,bool aside=false) {
    CabinLive::Hand h;
    h.at=p+f.n*.0034f;h.rot=f.q;h.reads=reads;h.lo=lo;h.hi=hi;h.sweepFrom=turn;h.sweepTo=-turn;
    h.length=length;h.width=width;h.tint=Vec3(1.f,.16f,.02f);h.far_=aside;
    k.m.live.hands.push_back(h);
}
// Small dial: two ends marked by letters or numbers, a coloured zone at one of them.
void smallDial(const Cab& k,const Panel& f,Vec3 p,float r,const char* name,const char* lo,const char* hi,int n0,int n1,float zone0,float zone1) {
    Mesh& b=k.m.glow;
    dialFace(k,f,p,r);
    const Vec3 e=p+f.n*.0006f,x=rotate(f.q,X);
    auto ray=[&](float t){const float a=smallSweep*(2*t-1);return f.up*std::cos(a)+x*std::sin(a);};
    const Vec3 c=e-f.up*(.20f*r);
    for(int i=0;i<=8;++i) stroke(b,f.n,c+ray(i/8.f)*(r*.96f),c+ray(i/8.f)*(r*(i%4?.84f:.74f)),i%4?.0009f:.0016f,white);
    for(int i=0;i<6;++i) stroke(b,f.n,c+ray(lerpf(zone0,zone1,i/6.f))*(r*1.02f),c+ray(lerpf(zone0,zone1,(i+1)/6.f))*(r*1.02f),.0019f,scarlet);
    if(lo) {
        lcdLegend(b,c+ray(0)*(r*.62f)-x*.0012f+f.up*.0015f,f.q,lo,1.04f,white);       // points under a millimetre are not drawn
        lcdLegend(b,c+ray(1)*(r*.62f)-x*.0020f+f.up*.0015f,f.q,hi,1.04f,white);
    } else {
        dialNumber(b,f.q,c+ray(.03f)*(r*.58f),n0,.100f,white);
        dialNumber(b,f.q,c+ray(.97f)*(r*.58f),n1,.100f,white);
    }
    const int letters=int(std::char_traits<char>::length(name));
    lcdLegend(b,e-f.up*(.50f*r)-x*(.00208f*letters-.0005f),f.q,name,1.04f,white*.85f);
    disc(k.c,c+f.n*.0036f,f.n,.0042f,pitch,20);
}
void instruments(const Cab& k) {
    Mesh& c=k.c; Mesh& b=k.m.glow;
    auto& live=k.m.live;
    const Panel f=cluster(k);
    const Vec3 x=X;
    using R=CabinLive::Reads;
    // Back plate with raised fields round the two groups.
    plate(c,f(0,.011f,-.0030f),f.q,.236f,.114f,.012f,.045f,.003f,pitch,6);
    auto big=[&](Vec3 p,float r,int marks,int steps,float redFrom,float greenFrom,float greenTo,int scale) {
        dialFace(k,f,p,r);
        const Vec3 e=p+f.n*.0006f;
        auto ray=[&](float t){const float a=sweep*(2*t-1);return f.up*std::cos(a)+x*std::sin(a);};
        const int n=marks*steps;
        for(int i=0;i<=n;++i) {
            const float t=float(i)/n;
            const bool major=i%steps==0;
            stroke(b,f.n,e+ray(t)*(r*.965f),e+ray(t)*(r*(major?.80f:i*2%steps==0?.86f:.89f)),major?.0019f:.0009f,t>=redFrom-.001f?scarlet:white);
            if(major) dialNumber(b,f.q,e+ray(t)*(r*.625f),i/steps*scale,scale>1?.120f:.165f,t>=redFrom-.001f?scarlet:white);
        }
        auto zone=[&](float from,float to,Vec3 tint){
            const int m=std::max(4,int((to-from)*40));
            for(int i=0;i<m;++i) stroke(b,f.n,e+ray(lerpf(from,to,i/float(m)))*(r*.985f),e+ray(lerpf(from,to,(i+1)/float(m)))*(r*.985f),.0022f,tint);
        };
        if(redFrom<1) zone(redFrom,1,scarlet);
        if(greenTo>greenFrom) zone(greenFrom,greenTo,green);
        disc(c,p+f.n*.0036f,f.n,.0088f,pitch,28);
    };
    const float redline=carSpec(CarKind::BoxTruck).engine.redlineRpm/5000.f;
    const Vec3 tach=f(-.0660f,-.017f),speed=f(.0660f,-.017f);
    big(tach,.0590f,5,10,redline,.26f,.50f,1);
    big(speed,.0590f,10,4,2.f,0,0,10);
    lcdLegend(b,tach+f.up*.0190f-x*.0095f+f.n*.0006f,f.q,"RPM",1.45f,dim*3.f);
    dialNumber(b,f.q,tach-f.up*.0205f+f.n*.0006f,1000,.085f,dim*3.f);
    lcdLegend(b,tach-f.up*.0275f+f.n*.0006f-x*.0098f,f.q,"R/MIN",1.03f,dim*3.f);
    lcdLegend(b,speed+f.up*.0190f-x*.0085f+f.n*.0006f,f.q,"MPH",1.45f,dim*3.f);
    hand(k,f,tach,R::Rpm,0,5000,sweep,.0510f,1.f);
    hand(k,f,speed,R::Mph,0,100,sweep,.0510f,1.f);
    smallDial(k,f,f(-.1580f,-.046f),.0265f,"TEMP","C","H",0,0,.86f,1.f);
    smallDial(k,f,f( .1580f,-.046f),.0265f,"FUEL","E","F",0,0,0.f,.13f);
    hand(k,f,f(-.1580f,-.0513f),R::Coolant,40,120,smallSweep,.0215f,.70f);
    hand(k,f,f( .1580f,-.0513f),R::Fuel,0,1,smallSweep,.0215f,.70f);
    live.tank=113.f;
    k.m.dial[0]=tach+f.n*.0034f;
    k.m.dial[1]=speed+f.n*.0034f;
    // Gear, clock and the counter of miles in one window between the dials.
    const Vec3 lcd=f(0,-.0815f,.0020f);
    plate(c,lcd-f.n*.0006f,f.q,.0375f,.0120f,.004f,.0035f,.0012f,slate);
    plate(b,lcd+f.n*.0002f,f.q,.0345f,.0095f,.002f,.0020f,.0004f,{.010f,.028f,.021f});
    k.m.readout=lcd+f.n*.0012f-x*.0250f;
    live.texts.push_back({k.m.readout,f.q,CabinLive::Writes::Gear,.250f,.012f,mint});
    live.texts.push_back({lcd+f.n*.0012f+x*.0125f,f.q,CabinLive::Writes::Clock,.200f,.0078f,mint});
    for(float s:{-1.f,1.f}) disc(b,lcd+f.n*.0012f+x*.0125f+f.up*(.0024f*s),f.n,.00085f,mint,8);
    stroke(b,f.n,lcd+f.n*.0010f-x*.0150f-f.up*.0070f,lcd+f.n*.0010f-x*.0150f+f.up*.0070f,.0007f,mint*.4f);
    // Tell-tales: a row over the dials, seen between the rim and the hood, and one low on each side.
    auto window=[&](Vec3 p,Vec3 glass,int sign) {
        plate(c,p,f.q,.0088f,.0068f,.004f,.0018f,.0008f,glass*.07f+Vec3(.004f));
        const Vec3 e=p+f.n*.0006f,tint=glass*.30f;
        auto l=[&](float ax,float ay,float bx,float by,float wide=.0010f){stroke(b,f.n,e+x*(ax*.001f)+f.up*(ay*.001f),e+x*(bx*.001f)+f.up*(by*.001f),wide,tint);};
        switch(sign) {
        case 0: l(-4,0,1,3.4f);l(-4,0,1,-3.4f);l(1,-3.6f,1,3.6f);break;                                     // left
        case 1: l(4,0,-1,3.4f);l(4,0,-1,-3.4f);l(-1,-3.6f,-1,3.6f);break;                                   // right
        case 2: l(-4,-2.6f,4,-2.6f);l(-4,2,4,2);l(-4,-2.6f,-4,2);l(4,-2.6f,4,2);l(-2.6f,2,-2.6f,3.4f,.0018f);l(2.6f,2,2.6f,3.4f,.0018f);l(1,-.3f,3,-.3f);l(-3,-.3f,-1,-.3f);l(-2,.7f,-2,-1.3f);break; // battery
        case 3: l(-4,1,-1,-2);l(-1,-2,3,-2);l(3,-2,4,1.4f);l(-4,1,1,1.6f);l(1,1.6f,4,1.4f);l(0,1.6f,0,3);break;  // oil
        case 4: for(int i=-1;i<=1;++i) l(-3,i*2.2f,3.4f,i*2.2f+.8f);l(-4,-3,-4,3);break;                     // glow, heater
        case 5: l(-3.6f,-2.6f,3.6f,-2.6f);l(-3.6f,-2.6f,-2.4f,3);l(3.6f,-2.6f,2.4f,3);l(-2.4f,3,2.4f,3);break; // cab lock
        default: l(-3.4f,-3,3.4f,-3);l(-3.4f,-3,0,3.4f);l(3.4f,-3,0,3.4f);l(0,-1,0,1.4f);                   // warning
        }
    };
    struct Lamp {float x; Vec3 glass; int sign;};
    for(const Lamp& t:{Lamp{-.1210f,green,0},Lamp{-.0990f,scarlet,2},Lamp{-.0770f,scarlet,3},Lamp{-.0550f,amberLit,4},
                       Lamp{.0550f,amberLit,6},Lamp{.0770f,scarlet,5},Lamp{.0990f,sky,4},Lamp{.1210f,green,1}})
        window(f(t.x,.1040f),t.glass,t.sign);
    const CabinLive::Tells tells[]={CabinLive::Tells::Lights,CabinLive::Tells::Brake,CabinLive::Tells::Abs,CabinLive::Tells::Traction};
    for(int i=0;i<4;++i) {
        const Vec3 p=f(-.0330f+.0220f*i,.1040f);
        const Vec3 tint=i==0?green:i==1?scarlet:amberLit;
        plate(c,p,f.q,.0088f,.0068f,.004f,.0018f,.0008f,tint*.07f+Vec3(.004f));
        live.lamps.push_back({p+f.n*.0009f,f.q,tells[i],.175f});
    }
    // Air of the two brake circuits and the boost of the turbo stand on the centre panel, turned to the driver.
    const Panel d=centre(k);
    smallDial(k,d,d(-.1480f,.0745f,.0045f),.0255f,"AIR",nullptr,nullptr,0,12,0.f,.36f);
    smallDial(k,d,d(-.1480f,.0060f,.0045f),.0255f,"TURBO",nullptr,nullptr,0,2,.88f,1.f);
    // The brakes use a little of the pressure: 9 bar of 12 at rest, 7 with the pedal down.
    hand(k,d,d(-.1480f,.0694f,.0045f),R::Brake,4.5f,-1.5f,smallSweep,.0205f,.70f,true);
    hand(k,d,d(-.1480f,.0009f,.0045f),R::Boost,0,1.5f,smallSweep,.0205f,.70f,true);
    patch(k.m.needle,1,2,-Z,Vec3(1),[](float u,float v){return Vec3((2*u-1)*lerpf(.0021f,.0007f,v),-.16f+1.16f*v,0);});
}

// ---- dashboard --------------------------------------------------------------------------------
float glassZ(float x) {return 1.886f-.090f*x*x-.210f*sq(x*x);}
float dashZ(float x) {return 1.470f+.030f*sq(x/.76f);}       // front edge, gently bowed

void rocker(const Cab& k,const Panel& f,float x,float y,int sign,Vec3 lit,bool pressed) {
    Mesh& c=k.c;
    const Vec3 p=f(x,y);
    bead(c,p,f.q,.0125f,.0205f,.004f,.0035f,.0035f,slate,3);
    plate(c,p-f.n*.001f,f.q,.0118f,.0198f,.004f,.0035f,.0008f,pitch,3);
    // The key is broken in the middle; the pressed half lies deeper.
    for(float s:{-1.f,1.f}) {
        const float out=(s>0)==pressed?.0016f:.0088f;
        patch(c,2,5,f.n,crash,[&](float u,float v){
            return f(x+(2*u-1)*.0104f,y+s*.0182f*v,lerpf(.0050f,out,v)-.0012f*std::sin(PI*v));
        });
        for(float e:{-1.f,1.f}) patch(c,5,1,rotate(f.q,X)*e,crash,[&](float u,float v){
            return f(x+e*.0104f,y+s*.0182f*u,(lerpf(.0050f,out,u)-.0012f*std::sin(PI*u))*(1-v));
        });
        patch(c,2,1,f.up*s,crash,[&](float u,float v){return f(x+(2*u-1)*.0104f,y+s*.0182f,out*(1-v));});
    }
    const float h=pressed?.0066f:.0060f;
    auto l=[&](float ax,float ay,float bx,float by){stroke(k.m.glow,f.n,f(x+ax*.001f,y+.0095f+ay*.001f,h+.0008f),f(x+bx*.001f,y+.0095f+by*.001f,h+.0008f),.0010f,white*.75f);};
    switch(sign) {
    case 0: for(int i=-1;i<=1;++i) l(-4,i*2.4f,0,i*2.4f+.7f);l(1.5f,-3.4f,1.5f,3.4f);l(1.5f,3.4f,4,1.5f);l(4,1.5f,4,-1.5f);l(4,-1.5f,1.5f,-3.4f);break;    // lamp
    case 1: l(-4,-3,4,-3);l(-4,-3,-2.8f,3);l(4,-3,2.8f,3);l(-2.8f,3,2.8f,3);l(-1,-1.6f,-1,1.6f);l(1.2f,-1.6f,1.2f,1.6f);break;                                // screen
    case 2: l(-4,-2.4f,4,-2.4f);l(-4,-2.4f,-4,2.6f);l(-4,2.6f,1.6f,2.6f);l(1.6f,2.6f,1.6f,-2.4f);l(1.6f,1,4,1);l(4,1,4,-2.4f);break;                           // box light
    case 3: l(-3.4f,0,3.4f,0);l(0,-3.4f,0,3.4f);l(-2.4f,-2.4f,2.4f,2.4f);l(-2.4f,2.4f,2.4f,-2.4f);break;                                                         // beacon
    case 4: l(-4,2.4f,4,2.4f);l(-4,-2.4f,4,-2.4f);l(-2,-2.4f,-2,2.4f);l(2,-2.4f,2,2.4f);break;                                                                  // tail lift
    case 5: l(0,-3.4f,0,3.4f);l(-2,1.4f,0,3.4f);l(2,1.4f,0,3.4f);l(-3.4f,-3.4f,3.4f,-3.4f);break;                                                                // lift up
    default: l(-3.4f,-2.4f,3.4f,-2.4f);l(-3.4f,-2.4f,-1.2f,2.6f);l(-1.2f,2.6f,1.2f,2.6f);l(1.2f,2.6f,3.4f,-2.4f);
    }
    disc(k.m.glow,f(x,y-.0125f,(pressed?.0070f:.0028f)+.0007f),f.n,.0014f,pressed?lit:lit*.10f,12);
}
void roundVent(const Cab& k,Vec3 p,Quat q,float r,float turn) {
    Mesh& c=k.c;
    const Vec3 n=rotate(q,-Z),x=rotate(q,X),y=rotate(q,Y);
    // Flange, throat, the ball with its blades, and a tab across the middle.
    sweepArc(p+n*.001f,n,x,y,r+.0060f,0,TWO_PI,56,.0065f,.0072f,crash,c);
    sweepArc(p+n*.0045f,n,x,y,r-.0010f,0,TWO_PI,56,.0050f,.0030f,slate,c);
    disc(c,p-n*.0035f,n,r+.001f,pitch,48);
    const Quat t=q*Quat::rotZ(turn);
    for(int i=-3;i<=3;++i) {
        const float h=i*r*.255f,w=std::sqrt(std::max(0.f,sq(r*.95f)-h*h));
        pad(c,p+rotate(t,Y)*h+n*.0030f,{w,.0011f,.0060f},.0009f,crash,t*Quat::rotX(.42f));
    }
    for(int i=0;i<24;++i) {
        const float a=TWO_PI*i/24;
        const Vec3 d=x*std::cos(a)+y*std::sin(a);
        addCyl(c,p+d*(r+.0008f)+n*.0050f,p+d*(r+.0008f)+n*.0100f,.0011f,slate,6);
    }
    pad(c,p+n*.0092f,{.0045f,r*.62f,.0024f},.0022f,slate,t);
    pad(c,p+n*.0125f,{.0085f,.0055f,.0034f},.0028f,crash,t);
}
void knob(const Cab& k,const Panel& f,float x,float y,float r,float turn) {
    Mesh& c=k.c;
    const Vec3 p=f(x,y);
    sweepArc(p+f.n*.0012f,f.n,X,f.up,r+.0045f,0,TWO_PI,36,.0018f,.0030f,slate,c);
    addCyl(c,p,p+f.n*.0175f,r,crash,32);
    sweepArc(p+f.n*.0165f,f.n,X,f.up,r-.0014f,0,TWO_PI,36,.0020f,.0018f,crash,c);
    disc(c,p+f.n*.0178f,f.n,r-.0010f,slate,32);
    for(int i=0;i<20;++i) {const float a=TWO_PI*i/20;const Vec3 d=X*std::cos(a)+f.up*std::sin(a);addCyl(c,p+d*r+f.n*.002f,p+d*r+f.n*.0155f,.0013f,crash,6);}
    const Vec3 d=X*std::sin(turn)+f.up*std::cos(turn);
    stroke(k.m.glow,f.n,p+f.n*.0184f+d*(r*.30f),p+f.n*.0184f+d*(r*.90f),.0021f,white);
    for(int i=0;i<=8;++i) {const float a=-2.2f+.55f*i;const Vec3 e=X*std::sin(a)+f.up*std::cos(a);stroke(k.m.glow,f.n,p+f.n*.0012f+e*(r+.0095f),p+f.n*.0012f+e*(r+.0125f+.0012f*(i%4==0)),.0013f,white*.7f);}
}

void dashboard(const Cab& k) {
    Mesh& c=k.c;
    auto at=[&](float x,float y,float z){return k.at(x,y,z);};
    const float xd=k.k.hip.x,cut0=xd-.2352f,cut1=xd+.2352f;
    // Top: from the foot of the windscreen, over a gentle crown, into a rolled edge and a shadow gap.
    auto top=[&](float x,float v){
        const float z=lerpf(dashZ(x),glassZ(x),v);
        return at(std::copysign(std::min(std::fabs(x),footX(z)),x),1.386f+.018f*std::sin(HALF_PI*std::min(1.f,v*1.6f))+.004f*v,z);
    };
    auto roll=[&](float x,float v){const float a=v*HALF_PI;return top(x,0)-Y*(.034f*(1-std::cos(a)))-Z*(.034f*std::sin(a));};
    auto face=[&](float x,float v){const Vec3 p=roll(x,1);return p+Vec3(0,-.016f*v,.0015f*v);};
    for(auto run:{std::pair<float,float>{-.785f,cut0},{cut0,cut1},{cut1,.785f}}) {
        const bool hole=run.first==cut0;
        const int n=std::max(8,int((run.second-run.first)*56));
        auto across=[&](float u){return lerpf(run.first,run.second,u);};
        patch(c,n,12,Y,crash,[&](float u,float v){const float x=across(u);const float from=hole?(1.590f-dashZ(x))/(glassZ(x)-dashZ(x)):0;return top(x,lerpf(from,1.f,v));});
        if(hole) continue;
        patch(c,n,8,Y-Z,crash,[&](float u,float v){return roll(across(u),v);});
        patch(c,n,2,-Z,crash,[&](float u,float v){return face(across(u),v);});
        patch(c,n,2,-Y,pitch,[&](float u,float v){return face(across(u),1)+Z*(.030f*v);});
    }
    // Joint between the block of the driver and the one of the passenger.
    {
        std::vector<Vec3> seam;
        const float x=cut1+.052f;
        for(int i=0;i<=10;++i) seam.push_back(top(x,1-i/10.f));
        for(int i=1;i<=6;++i) seam.push_back(roll(x,i/6.f));
        seam.push_back(face(x,1));
        tube(c,seam,.0013f,pitch,6);
    }
    // Slots of the defroster and a tray with a rubber mat on the passenger's side.
    for(float x:{-.42f,.0f,.42f}) {
        const Vec3 p=top(x,.86f);
        pad(c,p+Y*.0005f,{.150f,.0035f,.011f},.0032f,slate,Quat::rotX(-.02f));
        for(int i=-13;i<=13;++i) addBox(c,p+Vec3(.0105f*i,.0040f,0),{.0034f,.0006f,.0072f},flat,pitch);
    }
    {
        const Quat lie=Quat::rotX(HALF_PI-.075f);
        const Vec3 p=top(.440f,.36f)+Y*.0015f;
        bead(c,p,lie,.250f,.086f,.026f,.017f,.0120f,crash,6);
        plate(c,p+Y*.0012f,lie,.243f,.079f,.004f,.022f,.001f,tread,6);
        for(int i=-9;i<=9;++i) pad(c,p+Vec3(.0245f*i,.0020f,0),{.0040f,.0018f,.066f},.0016f,tread,Quat::rotX(-.075f));
    }
    // Lower dash of light hard plastic. Openings: the instruments, and the shelf before the passenger.
    const float shelf0=.262f,shelf1=.596f,low=1.243f,high=1.3375f;
    auto wall=[&](float x,float y){
        const float lean=(1.334f-y)*.115f;
        return at(x,y,dashZ(x)-.0215f-lean+.030f*sq(smooth((1.105f-y)/.10f)));
    };
    auto field=[&](float x0,float x1,float y0,float y1){
        patch(c,std::max(3,int((x1-x0)*50)),std::max(3,int((y1-y0)*60)),-Z,stone,[&](float u,float v){return wall(lerpf(x0,x1,u),lerpf(y0,y1,v));});
    };
    const float side0=xd-.285f,side1=xd+.285f,foot=1.200f;       // cell of the instruments in this wall
    field(-.785f,side0,low,high);
    field(side1,shelf0,low,high);
    field(shelf1,.785f,low,high);
    field(-.785f,side0,1.030f,low);
    field(side0,side1,1.030f,foot+.031f);
    field(side1,.785f,1.030f,low);
    patch(c,50,8,-Y-Z,stone,[&](float u,float v){     // rolled under, and forward to the bulkhead
        const float x=lerpf(-.785f,.785f,u);
        const Vec3 p=wall(x,1.030f);
        return bend(p,p+Vec3(0,-.030f,.006f),p+Vec3(0,-.026f,.060f),v);
    });
    patch(c,20,6,-Y,pitch,[&](float u,float v){const float x=lerpf(-.785f,.785f,u);return lerp(wall(x,1.030f)+Vec3(0,-.026f,.058f),at(x*.99f,1.115f,1.812f),v);});
    for(float s:{-1.f,1.f}) {                             // ends of the dash, and the shelf by the screen pillar
        patch(c,8,8,X*s,stone,[&](float u,float v){const float y=lerpf(1.012f,1.352f,v);return at(s*lerpf(.785f,.774f,v),y,lerpf(wall(.785f,std::max(y,1.030f)).z,lerpf(1.80f,1.68f,smooth((y-1.11f)/.12f)),u));});
        patch(c,8,6,Y,crash,[&](float u,float v){
            const float z=lerpf(1.505f,1.790f,u);
            return lerp(top(s*.700f,(z-dashZ(.7f))/(glassZ(.7f)-dashZ(.7f)))-Y*.003f,at(s*std::min(.790f,footX(z)+.008f),1.372f,z),v);
        });
        patch(c,8,3,-Z,crash,[&](float u,float v){return at(s*lerpf(.700f,.790f,u),lerpf(1.350f,1.384f-.012f*u,v),1.505f);});
    }
    {
        // Open shelf: five sides, a rubber mat, and the grab bar along its lip.
        const float back=1.640f;
        auto lip=[&](float x,float y){return wall(x,y)+Z*.001f;};
        patch(c,16,6,Y,tread,[&](float u,float v){const float x=lerpf(shelf0,shelf1,u);return lerp(lip(x,low),at(x,low-.006f,back),v);});
        patch(c,16,4,-Z,pitch,[&](float u,float v){return at(lerpf(shelf0,shelf1,u),lerpf(low-.006f,high+.03f,v),back);});
        patch(c,16,6,-Y,pitch,[&](float u,float v){const float x=lerpf(shelf0,shelf1,u);return lerp(lip(x,high),at(x,high+.02f,back),v);});
        for(float x:{shelf0,shelf1}) patch(c,6,4,X*(x<.4f?1.f:-1.f),stone,[&](float u,float v){return lerp(lip(x,lerpf(low,high,v)),at(x,lerpf(low-.006f,high+.02f,v),back),u);});
        const Vec3 o=wall(.5f*(shelf0+shelf1),.5f*(low+high));
        bead(c,o+Z*.001f,Quat::rotX(.115f),.5f*(shelf1-shelf0),.5f*(high-low)-.002f,.016f,.016f,.0085f,crash,5);
        // Gloves and a roll of stretch film left in it.
        tube(c,{at(.300f,1.281f,1.560f),at(.470f,1.281f,1.548f)},.0305f,paper,22);
        tube(c,{at(.288f,1.281f,1.561f),at(.482f,1.281f,1.547f)},.0125f,brown,16);
        pad(c,at(.545f,1.256f,1.515f),{.034f,.011f,.048f},.010f,hiVis,Quat::rotY(.35f));
        pad(c,at(.541f,1.271f,1.522f),{.031f,.010f,.044f},.009f,slate,Quat::rotY(-.28f));
        const float y=1.212f,z=wall(.43f,y).z;
        tube(c,path({at(.276f,y,z),at(.279f,y,z-.030f),at(.300f,y,z-.044f),at(.558f,y,z-.044f),at(.579f,y,z-.030f),at(.582f,y,z)},7),.0118f,crash,14);
        for(float x:{.277f,.581f}) plate(c,at(x,y,z-.0025f),Quat::rotX(.115f),.021f,.021f,.008f,.012f,.003f,crash);
    }
    {
        // Glove box: lid in its gap, two hinges, a lock and a finger catch.
        const float y=1.112f;
        const Vec3 p=wall(.448f,y);
        const Quat q=Quat::rotY(-.0465f)*Quat::rotX(.113f);       // along the bow of the dash
        plate(c,p-Z*.0028f,q,.196f,.0665f,.004f,.018f,.001f,pitch,6);
        plate(c,p-Z*.0065f,q,.1915f,.0620f,.012f,.016f,.0045f,stone,6);
        plate(c,p+Vec3(0,.034f,-.0070f),q,.046f,.0150f,.004f,.008f,.001f,pitch,5);
        plate(c,p+Vec3(0,.0385f,-.0120f),q,.040f,.0085f,.008f,.005f,.003f,crash,5);
        addCyl(k.m.metal,p+Vec3(.076f,.036f,-.0020f),p+Vec3(.076f,.036f,-.0060f),.0085f,steel,22);
        disc(k.m.metal,p+Vec3(.076f,.036f,-.0061f),-Z,.0085f,steel,22);
        addBox(c,p+Vec3(.076f,.036f,-.0064f),{.0011f,.0045f,.0005f},flat,pitch);
        for(float s:{-1.f,1.f}) for(int i=0;i<3;++i) addCyl(c,p+Vec3(s*.145f+.012f*(i-1)-.0055f,-.0650f,-.011f+.0067f*s),p+Vec3(s*.145f+.012f*(i-1)+.0055f,-.0650f,-.011f+.0067f*s),.0052f,i==1?slate:crash,12);
    }
    // Hood of the instruments: a tunnel from the face to the rim, a rolled lip, a shell back to the screen.
    const Panel f=cluster(k);
    const int n=4*11;
    auto ring=[&](int i,float wide,Vec3* way=nullptr){
        Vec3 e=around(.230f+wide,.111f+wide,.062f+wide,i%n,10,way);
        e.x*=1-.10f*(e.y/.111f);
        return e+Vec3(0,.011f,0);
    };
    // The light wall round it follows the tunnel, so nothing of it shows inside.
    turned(c,23,3,stone,false,[&](float u,float v){       // from the left end of the top, round below, to the right one
        const int i=(21+int(u*23+.5f))%n;
        const Vec3 e=ring(i,.0065f),o=around(.285f,.5f*(high-foot),.0002f,i,10);
        float out=0;
        for(int j=0;j<5;++j) {const Vec3 p=f(e.x,e.y,out);out+=(p.z-wall(p.x,p.y-k.g).z)/.949f;}
        Vec3 in=f(e.x,e.y,out)-Y*k.g;
        if(in.y>high) in=Vec3(xd+std::copysign(.2345f,e.x),high,0);
        const Vec3 p=lerp(in,Vec3(xd+o.x,.5f*(high+foot)+o.y,0),v);
        return wall(p.x,p.y);
    },[](float,float){return -Z;});
    auto reach=[](float y){return lerpf(.054f,.124f,saturate((y+.100f)/.222f));};
    auto rim=[&](int i,float wide){const Vec3 e=ring(i,wide);return f(e.x,e.y,reach(ring(i,0).y));};
    turned(c,n,6,pitch,true,[&](float u,float v){
        const int i=int(u*n+.5f);
        const Vec3 e=ring(i,0);
        return f(e.x,e.y,lerpf(-.004f,reach(e.y),v));
    },[&](float u,float){Vec3 d;ring(int(u*n),0,&d);return rotate(f.q,d)*-1.f;});
    turned(c,n,8,crash,true,[&](float u,float v){
        const int i=int(u*n+.5f);
        const float a=PI*v;
        return rim(i,.0065f-.0065f*std::cos(a))+f.n*(.0075f*std::sin(a));
    },[&](float u,float v){Vec3 d;ring(int(u*n),0,&d);return rotate(f.q,d)*-std::cos(PI*v)+f.n*std::sin(PI*v);});
    turned(c,n,14,crash,true,[&](float u,float v){
        const int i=int(u*n+.5f);
        const Vec3 a=rim(i,.013f);
        const float over=smooth((a.y-k.g-1.352f)/.075f);
        const float x=xd+(a.x-xd)*(1+.05f*over);
        const Vec3 b(x,std::min(a.y,k.g+1.392f+.004f*over),lerpf(lerpf(wall(x,a.y-k.g).z+.006f,dashZ(x)+.004f,smooth((a.y-k.g-1.322f)/.030f)),glassZ(x)-.095f,over));
        const Vec3 knee(lerpf(a.x,x,.5f),a.y+.006f*over,lerpf(a.z,b.z,.50f));
        return bend(a,knee,b,v);
    },[&](float u,float){Vec3 d;ring(int(u*n),0,&d);return rotate(f.q,d);});
}

void column(const Cab& k) {
    Mesh& c=k.c;
    const Vec3 hub=k.k.wheelHub,a=rotate(k.k.wheelRot,Z)*-1.f;     // down the column
    const Vec3 up=rotate(k.k.wheelRot,Y);
    // Shroud in two halves with a seam, thicker towards the dash.
    const int n=4*7;
    auto shroud=[&](int i,float v,Vec3* way=nullptr){
        const Vec3 e=around(lerpf(.047f,.062f,v),lerpf(.041f,.054f,v),.027f,i%n,6,way);
        return hub+a*lerpf(.046f,.250f,v)+X*e.x+up*(e.y-.006f);
    };
    turned(c,n,10,crash,true,[&](float u,float v){
        const int i=int(u*n+.5f);
        const float t=std::max(0.f,v-.1f)/.9f;
        Vec3 d;
        const Vec3 p=shroud(i,t,&d);
        const float in=.012f*sq(1-std::min(1.f,v*10));
        return p-(X*d.x+up*d.y)*in;
    },[&](float u,float){Vec3 d;shroud(int(u*n),0,&d);return X*d.x+up*d.y;});
    const uint32_t base=uint32_t(c.verts.size());
    for(int i=-1;i<n;++i) {Vec3 d;SimpleVertex v{};v.pos=i<0?hub+a*.046f-up*.006f:shroud(i,0,&d);if(i>=0) v.pos-=(X*d.x+up*d.y)*.012f;v.col=crash;c.verts.push_back(v);}
    for(int i=0;i<n;++i) emitTri(c,base,base+1+i,base+1+(i+1)%n,a*-1.f);
    for(float s:{-1.f,1.f}) tube(c,{hub+a*.052f+X*(s*.0475f)-up*.006f,hub+a*.245f+X*(s*.0625f)-up*.006f},.0016f,pitch,6);
    // Stalks: lamps and turns on the left, wipers and the engine brake on the right.
    for(float s:{-1.f,1.f}) {
        const Vec3 root=hub+a*.082f+X*(s*.040f)+up*.004f,tip=hub+a*.052f+X*(s*.158f)+up*.020f;
        const Vec3 d=normalize(tip-root);
        tube(c,path({root,lerp(root,tip,.35f),lerp(root,tip,.68f)},5),.0062f,crash,12);
        tube(c,path({lerp(root,tip,.62f),lerp(root,tip,.72f),tip},4),.0098f,crash,14);
        for(int i=0;i<4;++i) sweepArc(lerp(root,tip,.80f+.045f*i),d,up,normalize(cross(d,up)),.0098f,0,TWO_PI,16,.0012f,.0011f,slate,c);
        addCyl(c,tip,tip+d*.005f,.0070f,slate,14);
        disc(c,tip+d*.005f,d,.0070f,slate,14);
        stroke(k.m.glow,normalize(a*-1.f+up*.2f),lerp(root,tip,.70f)-a*.0101f-up*.002f,lerp(root,tip,.70f)-a*.0101f+up*.004f,.0012f,white*.6f);
    }
    // Ignition lock with the key and its tag, on the right of the shroud.
    const Vec3 lock=hub+a*.150f+X*.052f-up*.014f,side=normalize(X-a*.55f);
    addCyl(c,lock-side*.010f,lock+side*.015f,.0165f,slate,26);
    sweepArc(lock+side*.0145f,side,up,cross(side,up),.0150f,0,TWO_PI,26,.0016f,.0016f,steel,c);
    disc(c,lock+side*.0152f,side,.0145f,pitch,24);
    pad(c,lock+side*.024f,{.0100f,.0065f,.0015f},.0012f,steel,Quat::rotY(-.9f));
    pad(c,lock+side*.041f,{.0115f,.0110f,.0032f},.003f,pitch,Quat::rotY(-.9f));
    tube(c,path({lock+side*.050f,lock+side*.053f-Y*.018f,lock+side*.049f-Y*.034f},5),.0011f,steel,6);
    pad(c,lock+side*.048f-Y*.052f,{.0105f,.0190f,.0018f},.0015f,hiVis,Quat::rotY(-.5f)*Quat::rotZ(.10f));
    // Cover of the pipes from the column to the toe board.
    turned(c,20,8,tread,true,[&](float u,float v){
        const float t=TWO_PI*u,r=lerpf(.040f,.052f,v)+.0035f*std::cos(TWO_PI*3*v);
        return lerp(hub+a*.240f-Y*.055f,k.at(hub.x,.800f,1.790f),v)+X*(r*std::cos(t))+normalize(Vec3(0,.55f,.83f))*(r*std::sin(t));
    },[&](float u,float){const float t=TWO_PI*u;return X*std::cos(t)+normalize(Vec3(0,.55f,.83f))*std::sin(t);});
}

void controls(const Cab& k) {
    Mesh& c=k.c; Mesh& b=k.m.glow;
    auto at=[&](float x,float y,float z){return k.at(x,y,z);};
    const Panel f=centre(k);
    // Centre panel: a dark slab with a raised edge, proud of the light dash.
    plate(c,f(0,0,0),f.q,.1960f,.1650f,.060f,.030f,.010f,slate,7);
    bead(c,f(0,0,.0002f),f.q,.1800f,.1490f,.020f,.0070f,.0030f,crash,7);
    // Two big round vents with the switch of the hazard lamps between them.
    roundVent(k,f(-.0420f,.0945f,.0025f),f.q,.0400f,.12f);
    roundVent(k,f( .1200f,.0945f,.0025f),f.q,.0400f,-.10f);
    {
        const Vec3 p=f(.0390f,.0980f,.0010f);
        bead(c,p,f.q,.0175f,.0175f,.005f,.004f,.004f,crash,3);
        plate(c,p+f.n*.0062f,f.q,.0155f,.0155f,.007f,.004f,.002f,signal,3);
        for(float r:{.0100f,.0055f}) for(int i=0;i<3;++i) {
            auto e=[&](int j){const float t=TWO_PI*j/3;return p+f.n*.0068f-f.up*.0012f+X*(r*std::sin(t))+f.up*(r*std::cos(t));};
            stroke(b,f.n,e(i),e(i+1),.0013f,white);
        }
        plate(c,f(.0390f,.0655f,.0008f),f.q,.0155f,.0058f,.003f,.002f,.0006f,pitch,3);
    }
    {
        // Radio of one slot: window, five keys, two knobs, a slot for discs.
        const float y=.0160f;
        plate(c,f(.0390f,y,.0045f),f.q,.1210f,.0275f,.010f,.006f,.002f,pitch,4);
        bead(c,f(.0390f,y,.0040f),f.q,.1225f,.0290f,.006f,.0035f,.0028f,crash,4);
        plate(b,f(.0390f,y+.0068f,.0052f),f.q,.0560f,.0095f,.002f,.002f,.0005f,{.010f,.030f,.026f},3);
        lcdLegend(b,f(-.0120f,y+.0100f,.0060f),f.q,"FM",1.55f,mint);
        for(int i=0;i<4;++i) dialNumber(b,f.q,f(.0190f+.0095f*i+(i==3?.0035f:0),y+.0068f,.0060f),i==0?1:i==1?0:i==2?2:7,.185f,mint);
        disc(b,f(.0425f,y+.0030f,.0060f),f.n,.0010f,mint,8);
        lcdLegend(b,f(.0640f,y+.0085f,.0060f),f.q,"STEREO",1.02f,mint*.6f);
        for(int i=0;i<5;++i) {
            plate(c,f(-.0070f+.0230f*i,y-.0150f,.0080f),f.q,.0100f,.0052f,.004f,.0018f,.0010f,crash,2);
            dialNumber(b,f.q,f(-.0070f+.0230f*i,y-.0150f,.0086f),i+1,.080f,white*.7f);
        }
        plate(c,f(.0390f,y+.0215f,.0050f),f.q,.0600f,.0014f,.002f,.0012f,.0004f,crash,2);
        for(float s:{-1.f,1.f}) {
            const Vec3 p=f(.0390f+.0930f*s,y,.0045f);
            addCyl(c,p,p+f.n*.0170f,.0145f,crash,28);
            disc(c,p+f.n*.0170f,f.n,.0145f,slate,28);
            sweepArc(p+f.n*.0165f,f.n,X,f.up,.0140f,0,TWO_PI,30,.0010f,.0010f,steel,c);
            for(int i=0;i<18;++i) {const float t=TWO_PI*i/18;const Vec3 d=X*std::cos(t)+f.up*std::sin(t);addCyl(c,p+d*.0145f+f.n*.002f,p+d*.0145f+f.n*.0155f,.0011f,crash,5);}
            stroke(b,f.n,p+f.n*.0176f+f.up*.0060f,p+f.n*.0176f+f.up*.0120f,.0014f,white);
        }
    }
    // Bank of rocker switches, one of them a blank.
    const int signs[]={0,3,2,1,4,5};
    for(int i=0;i<7;++i) {
        const float x=-.1120f+.0400f*i,y=-.0480f;
        if(i==6) {plate(c,f(x,y,.0030f),f.q,.0135f,.0215f,.004f,.004f,.0012f,crash,3);continue;}
        rocker(k,f,x,y,signs[i],i==1?amberLit:mint,i==0||i==2);
    }
    // Heater: the fan on a knob, warmth and direction on two sliders.
    {
        const float y=-.1130f;
        knob(k,f,-.1290f,y,.0200f,-.75f);
        for(int j=0;j<2;++j) {
            const float cx=.0420f,cy=y+(j?-.0145f:.0150f);
            plate(c,f(cx,cy,.0012f),f.q,.0960f,.0042f,.003f,.004f,.0006f,pitch,3);
            for(int i=0;i<16;++i) {
                const float t=(i+.5f)/16;
                const Vec3 tint=j?white*.35f:lerp(Vec3(.05f,.22f,.95f),Vec3(1.f,.05f,.02f),t);
                if(!j||i%3==0) plate(b,f(cx-.0880f+.1760f*t,cy+.0088f,.0016f),f.q,j?.0011f:.0050f,j?.0024f:.0012f,.001f,.0006f,.0002f,tint,1);
            }
            const float slot=cx+(j?-.030f:.022f);
            pad(c,f(slot,cy,.0060f),{.0040f,.0085f,.0065f},.0025f,crash,f.q);
            pad(c,f(slot,cy,.0125f),{.0078f,.0095f,.0030f},.0025f,crash,f.q);
            stroke(b,f.n,f(slot,cy-.0060f,.0160f),f(slot,cy+.0060f,.0160f),.0012f,white);
        }
        // A sitting man with the air on his face and on his feet, at the ends of the second slider.
        for(float s:{-1.f,1.f}) {
            const float px=.0420f+s*.1080f,py=y-.0130f;
            disc(b,f(px,py+.0055f,.0012f),f.n,.0014f,white*.7f,10);
            stroke(b,f.n,f(px,py+.0035f,.0012f),f(px-.0006f,py-.0020f,.0012f),.0014f,white*.7f);
            stroke(b,f.n,f(px-.0006f,py-.0020f,.0012f),f(px+.0036f,py-.0020f,.0012f),.0012f,white*.7f);
            stroke(b,f.n,f(px+.0036f,py-.0020f,.0012f),f(px+.0036f,py-.0058f,.0012f),.0012f,white*.7f);
            stroke(b,f.n,f(px+.0075f,py+(s<0?.0045f:-.0045f),.0012f),f(px+.0035f,py+(s<0?.0045f:-.0045f),.0012f),.0010f,sky);
        }
    }
    // Ashtray and lighter in a drawer under the panel.
    {
        const Vec3 p=at(.040f,.9780f,1.4080f);
        plate(c,p,Quat::rotX(.05f),.098f,.0230f,.050f,.010f,.004f,crash,5);
        plate(c,p+Vec3(-.020f,.004f,-.0040f),Quat::rotX(.05f),.060f,.0060f,.006f,.005f,.002f,slate,4);
        addCyl(c,p+Vec3(.066f,0,-.001f),p+Vec3(.066f,0,-.0120f),.0105f,slate,24);
        disc(c,p+Vec3(.066f,0,-.0121f),-Z,.0105f,pitch,24);
        sweepArc(p+Vec3(.066f,0,-.0115f),Z,X,Y,.0100f,0,TWO_PI,24,.0010f,.0010f,steel,c);
    }
    // Left of the wheel: a vent, the lamp switch, mirrors and the level of the beams.
    {
        const Panel l(at(-.700f,1.290f,1.428f),Quat::rotY(-.10f)*Quat::rotX(.115f));
        roundVent(k,l(0,0),l.q,.0400f,.10f);
        const Panel s(at(-.700f,1.150f,1.4215f),Quat::rotY(-.06f)*Quat::rotX(.110f));
        plate(c,s(0,0,.0010f),s.q,.0600f,.0660f,.020f,.014f,.005f,slate,5);
        knob(k,s,-.0260f,.0300f,.0150f,-.40f);
        rocker(k,s,.0290f,.0300f,6,mint,true);
        for(int i=0;i<2;++i) rocker(k,s,-.0290f+.0290f*i,-.0290f,i?1:0,mint,false);
        plate(c,s(.0290f,-.0290f,.0030f),s.q,.0125f,.0205f,.004f,.004f,.0012f,crash,3);
        const Panel r(at(.690f,1.290f,1.428f),Quat::rotY(.10f)*Quat::rotX(.115f));
        roundVent(k,r(0,0),r.q,.0400f,-.10f);
        // Fuse lid on the driver's knee panel, a hand hold for the passenger is on the shelf.
        const Panel u(at(-.560f,1.120f,1.4230f),Quat::rotX(.10f));
        plate(c,u(.030f,0,.0012f),u.q,.0500f,.0380f,.010f,.010f,.003f,stone,4);
        for(float t:{-1.f,1.f}) {addCyl(c,u(.030f+.040f*t,0,.0010f),u(.030f+.040f*t,0,.0030f),.0062f,slate,16);disc(c,u(.030f+.040f*t,0,.0031f),u.n,.0062f,slate,16);
            stroke(c,u.n,u(.030f+.040f*t-.0045f,0,.0036f),u(.030f+.040f*t+.0045f,0,.0036f),.0014f,pitch);}
    }
}

// ---- doors ------------------------------------------------------------------------------------
void door(const Cab& k,float s) {
    Mesh& p=k.m.panel[s<0?PanelDoorL:PanelDoorR];
    const size_t from=p.verts.size();
    const Vec3 in=X*-s;
    auto at=[&](float x,float y,float z){return k.at(s*x,y,z);};
    const float z0=.848f,z1=1.702f;
    const Quat q=facing(s);
    // Hard plastic liner in one press with a step under the arm, a soft cap on the sill.
    auto liner=[&](float y,float z){
        const float belly=.010f*smooth((1.02f-y)/.03f)*smooth((y-.70f)/.04f);
        return at(trimX(y)-belly,y,z);
    };
    patch(p,26,40,in,stone,[&](float u,float v){return liner(lerpf(.655f,1.285f,v),lerpf(z0,z1,u));});
    for(float z:{z0,z1}) patch(p,3,20,Z*(z<1?-1.f:1.f),slate,[&](float u,float v){const float y=lerpf(.655f,1.285f,v);return lerp(liner(y,z),at(skin(y)-.015f,y,z),u);});
    patch(p,20,3,-Y,slate,[&](float u,float v){const float z=lerpf(z0,z1,u);return lerp(liner(.655f,z),at(.878f,.656f,z),v);});
    auto cap=[&](float z,float v){return bend(at(trimX(1.285f)-.004f,1.278f,z),at(.744f,1.366f,z),at(.7935f,1.357f,z),v);};
    patch(p,30,12,in+Y*.8f,crash,[&](float u,float v){return cap(lerpf(z0,z1,u),v);});
    patch(p,30,2,-Y,pitch,[&](float u,float v){const float z=lerpf(z0,z1,u);return lerp(cap(z,0),liner(1.279f,z),v);});
    for(float z:{z0,z1}) {
        const uint32_t base=uint32_t(p.verts.size());
        for(int i=-1;i<=12;++i) {SimpleVertex v{};v.pos=i<0?at(.800f,1.279f,z):cap(z,i/12.f);v.col=crash;p.verts.push_back(v);}
        for(int i=0;i<12;++i) emitTri(p,base,base+1+i,base+2+i,Z*(z<1?-1.f:1.f));
    }
    // Frame of the window on the door itself, seen when the door is open.
    static const float glass[][2]={{1.340f,.896f},{1.785f,.860f},{1.823f,.870f},{1.819f,1.253f},{1.794f,1.347f},{1.775f,1.372f},{1.617f,1.514f},{1.516f,1.594f},{1.340f,1.590f}};
    const int points=int(sizeof(glass)/sizeof(glass[0]));
    patch(p,points-1,2,in,pitch,[&](float u,float v){
        const int i=int(u*(points-1)+.5f);
        const float y=glass[i][0],z=glass[i][1];
        Vec3 away=normalizeSafe(Vec3(0,i==0||i==points-1?0.f:y-1.58f,z-1.20f),Y);
        const float gy=y+away.y*.030f*v,gz=z+away.z*.030f*v;
        return at(glassX(gy)-.0015f-.006f*std::sin(PI*std::min(1.f,v+.25f)),gy,gz);
    });
    // Padded insert with stitched flutes.
    const Quat lean=q*Quat::rotX(-.070f);
    {
        const Vec3 o=liner(1.165f,1.262f)+in*.0005f;
        const Vec3 x=rotate(lean,X),y=rotate(lean,Y),n=rotate(lean,-Z);
        cushion(p,{o,x,y,n},{.372f,.165f,.0125f,.002f,.030f,.80f,3},vinyl,cloth,[](float,float){return 0.f;});
    }
    // Arm rest that grows into a pull handle.
    auto arm=[&](float u,float v,Vec3* way){
        const float a=TWO_PI*v;
        const float z=lerpf(.930f,1.500f,u),y=1.050f+.012f*u+.165f*std::pow(smooth((u-.58f)/.42f),1.5f);
        const float fat=std::sqrt(std::max(.02f,1-std::pow(std::fabs(2*u-1),9.f)));
        const float w=lerpf(.034f,.0145f,smooth((u-.45f)/.35f))*fat,h=lerpf(.026f,.0150f,smooth((u-.45f)/.35f))*fat;
        auto soft=[](float t){return std::copysign(std::pow(std::fabs(t),.72f),t);};
        if(way) *way=in*std::cos(a)+Y*std::sin(a);
        const float off=lerpf(.026f,.046f,smooth((u-.45f)/.3f))*(1-.75f*smooth((u-.93f)/.07f));
        return Vec3(liner(y,z))+in*off+in*(w*soft(std::cos(a)))+Y*(h*soft(std::sin(a)));
    };
    turned(p,20,46,crash,true,[&](float u,float v){return arm(v,u,nullptr);},[&](float u,float v){Vec3 d;arm(v,u,&d);return d;});
    for(float e:{0.f,1.f}) {
        const uint32_t base=uint32_t(p.verts.size());
        Vec3 mid;
        for(int i=0;i<20;++i) mid+=arm(e,i/20.f,nullptr)*.05f;
        for(int i=-1;i<20;++i) {SimpleVertex v{};v.pos=i<0?mid:arm(e,i/20.f,nullptr);v.col=crash;p.verts.push_back(v);}
        for(int i=0;i<20;++i) emitTri(p,base,base+1+i,base+1+(i+1)%20,Z*(e*2-1));
    }
    // Latch lever in its dish, the lock pin on the sill, the winder of the window.
    {
        const Vec3 o=liner(1.236f,1.592f)+in*.004f;
        plate(p,o,lean,.052f,.024f,.010f,.014f,.003f,crash,5);
        bead(p,o,lean,.044f,.0165f,.011f,.006f,.0035f,slate,5);
        plate(p,o+in*.0006f,lean,.041f,.0140f,.002f,.010f,.0005f,pitch,5);
        tube(p,path({o+in*.003f-Z*.026f,o+in*.012f-Z*.010f,o+in*.014f+Z*.014f,o+in*.013f+Z*.028f},5),.0062f,steel,12);
        const Vec3 pin=cap(.935f,.62f);
        addCyl(p,pin-Y*.004f,pin+Y*.018f,.0040f,pitch,12);
        addCyl(p,pin+Y*.014f,pin+Y*.022f,.0058f,pitch,12);
        disc(p,pin+Y*.022f,Y,.0058f,signal,12);
    }
    {
        const Vec3 o=liner(.952f,1.408f);
        addCyl(p,o-in*.002f,o+in*.010f,.0265f,crash,30);
        disc(p,o+in*.010f,in,.0265f,slate,30);
        const Vec3 d=normalize(Vec3(0,-.42f,-.91f));
        const Vec3 a=o+in*.014f,b=a+d*.100f+in*.014f;
        tube(p,path({a-d*.012f,a+d*.018f+in*.002f,b-d*.02f,b},5),.0080f,crash,12);
        disc(p,a+in*.0083f,in,.0065f,steel,16);
        tube(p,path({b-in*.004f,b+in*.010f,b+in*.026f,b+in*.034f},4),.0118f,crash,16);
    }
    // Map pocket: a bulged front with a rolled lip, papers in it. Speaker before it.
    {
        const float a=.905f,e=1.400f,low=.690f,high=.850f;
        auto pocket=[&](float u,float v){
            const float z=lerpf(a,e,u),y=lerpf(low,high,v);
            const float end=std::sqrt(std::max(0.f,1-std::pow(std::fabs(2*u-1),8.f)));
            return liner(y,z)+in*((.006f+.046f*std::sqrt(v))*end);
        };
        patch(p,40,14,in-Y*.1f,stone,[&](float u,float v){return pocket(ends(u)*.5f+.5f,v);});
        patch(p,30,4,Y,pitch,[&](float u,float v){const float t=ends(u)*.5f+.5f;return lerp(pocket(t,.93f),liner(high-.011f,lerpf(a,e,t)),v);});
        std::vector<Vec3> lip;
        for(int i=0;i<=34;++i) lip.push_back(pocket(ends(i/34.f)*.5f+.5f,1)-in*.002f);
        tube(p,lip,.0052f,crash,10);
        patch(p,30,3,X*s,pitch,[&](float u,float v){const float t=ends(u)*.5f+.5f;return pocket(t,lerpf(.90f,1.f,v))-in*.004f;});
        const Vec3 o=lerp(pocket(.42f,1),liner(high,1.12f),.45f);
        pad(p,o-in*.004f+Y*.040f,{.0040f,.056f,.100f},.0015f,paper,Quat::rotX(.06f));
        pad(p,o+in*.004f+Y*.034f+Z*.045f,{.0022f,.050f,.076f},.0015f,cloth,Quat::rotX(-.09f));
        const Vec3 m=liner(.795f,1.548f)+in*.003f;
        const Vec3 fw=rotate(q,X);
        addCyl(p,m-in*.006f,m+in*.006f,.0840f,crash,44);
        disc(p,m+in*.0061f,in,.0840f,crash,44);
        sweepArc(m+in*.0065f,in,fw,Y,.0780f,0,TWO_PI,48,.0045f,.0055f,crash,p);
        disc(p,m+in*.0070f,in,.0720f,pitch,40);
        for(int i=-7;i<=7;++i) {const float h=.0094f*i;addBox(p,m+Y*h+in*.0085f,{.0015f,.0022f,std::sqrt(std::max(0.f,sq(.0725f)-h*h))},flat,slate);}
        // Red reflector on the edge, for whoever comes from behind while the door is open.
        pad(p,liner(.730f,.8665f)+in*.004f,{.004f,.034f,.0085f},.003f,signal);
    }
    dress(p,from);
}

// ---- over the windscreen ----------------------------------------------------------------------
void overhead(const Cab& k) {
    Mesh& c=k.c;
    auto at=[&](float x,float y,float z){return k.at(x,y,z);};
    // Shelf: a tray that hangs from the header, open to the back.
    const float half=.555f;
    auto under=[&](float x,float v){return at(x,1.7630f+.0030f*std::sin(PI*v)+.024f*v,lerpf(1.180f,1.425f,v)-.05f*x*x*v);};
    patch(c,30,8,-Y,stone,[&](float u,float v){return under(half*(2*u-1),v);});
    patch(c,30,6,-Z-Y*.3f,stone,[&](float u,float v){      // rolled lip
        const float x=half*(2*u-1);
        return bend(under(x,0),at(x,1.7600f,1.166f),at(x,1.7880f,1.172f),v);
    });
    patch(c,30,3,Y,stone,[&](float u,float v){const float x=half*(2*u-1);return at(x,1.7880f-.010f*v,1.172f+.022f*v);});
    patch(c,30,4,Y,tread,[&](float u,float v){const float x=half*(2*u-1);return at(x,1.7780f+.018f*v,lerpf(1.190f,1.400f,v)-.05f*x*x*v);});
    for(float s:{-1.f,1.f}) {
        patch(c,8,4,X*s,stone,[&](float u,float v){const Vec3 p=under(s*half,u);return lerp(p,Vec3(p.x,k.g+roofY(half,p.z)+.004f,p.z),v);});
        patch(c,8,4,X*-s,stone,[&](float u,float v){const Vec3 p=under(s*(half-.010f),u);return lerp(p,Vec3(p.x,k.g+roofY(half,p.z)+.004f,p.z),v);});
        patch(c,2,4,-Z,stone,[&](float u,float v){const float x=s*(half-.010f*u);return at(x,lerpf(1.766f,roofY(half,1.18f)+.004f,v),1.178f);});
        patch(c,2,4,-Z,stone,[&](float u,float v){const float x=s*(.150f-.010f*u);return at(x,lerpf(1.786f,1.862f,v),1.178f);});
    }
    patch(c,24,3,-Z,pitch,[&](float u,float v){const float x=half*(2*u-1);return at(x,lerpf(1.780f,1.850f-.02f*sq(x/half),v),1.392f-.05f*x*x);});
    patch(c,30,3,Z,stone,[&](float u,float v){const float x=half*(2*u-1);const Vec3 p=under(x,1);return p+Y*((k.g+roofY(x,1.40f)+.006f-p.y)*v);});       // as seen through the windscreen
    // Tachograph with its drawer and keys in the middle, two reading lamps under it.
    const Panel f(at(0,1.8205f,1.176f),Quat::rotX(-.05f));
    plate(c,f(0,0,0),f.q,.140f,.0300f,.050f,.008f,.003f,slate,4);
    plate(c,f(0,0,.0040f),f.q,.0920f,.0245f,.006f,.004f,.002f,pitch,3);
    plate(k.m.glow,f(-.0300f,.0070f,.0046f),f.q,.0400f,.0090f,.002f,.002f,.0005f,{.012f,.030f,.024f},2);
    k.m.live.texts.push_back({f(-.0420f,.0070f,.0056f),f.q,CabinLive::Writes::Clock,.20f,.0085f,mint,true});
    k.m.live.texts.push_back({f(-.0060f,.0070f,.0056f),f.q,CabinLive::Writes::Kmh,.20f,.0085f,mint,true});
    plate(c,f(0,-.0150f,.0048f),f.q,.0820f,.0045f,.003f,.002f,.0006f,crash,2);
    for(int i=0;i<4;++i) plate(c,f(.0280f+.0155f*i,.0070f,.0062f),f.q,.0058f,.0058f,.004f,.0018f,.0008f,crash,2);
    for(float s:{-1.f,1.f}) {
        const Vec3 p=under(s*.075f,.18f)-Y*.002f;
        const Quat down=Quat::rotX(-HALF_PI);
        plate(c,p,down,.040f,.024f,.008f,.012f,.003f,slate,4);
        plate(k.m.glow,p-Y*.0008f,down,.028f,.014f,.003f,.008f,.001f,{.55f,.53f,.46f},4);
    }
    // Rolled waybills and a folder on the shelf.
    tube(c,{at(-.470f,1.806f,1.262f),at(-.230f,1.806f,1.276f)},.0185f,paper,18);
    tube(c,{at(-.390f,1.806f,1.2667f),at(-.372f,1.806f,1.2678f)},.0192f,signal,18);
    pad(c,at(.350f,1.793f,1.280f),{.120f,.0080f,.078f},.003f,cloth,Quat::rotY(.08f));
    pad(c,at(.355f,1.804f,1.282f),{.105f,.0035f,.072f},.0015f,paper,Quat::rotY(-.05f));
    // Wide sun visors, folded up under the shelf, with their rods and clips.
    for(float s:{-1.f,1.f}) {
        const Vec3 p=at(s*.312f,1.7540f,1.318f);
        const Quat tilt=Quat::rotX(-.085f);
        const Quat down=tilt*Quat::rotX(-HALF_PI);
        plate(c,p-Y*.0060f,down,.232f,.0760f,.0135f,.030f,.0060f,lining,6);
        plate(c,p+rotate(tilt,Y*.0075f),tilt*Quat::rotX(HALF_PI),.232f,.0760f,.004f,.030f,.003f,lining,6);      // the side to the windscreen
        tube(c,{p+rotate(tilt,Vec3(-.225f,0,.072f)),p+rotate(tilt,Vec3(.225f,0,.072f))},.0062f,slate,10);
        for(float e:{-1.f,1.f}) pad(c,p+rotate(tilt,Vec3(e*.205f,.006f,.074f)),{.013f,.014f,.010f},.005f,slate);
        if(s<0) {      // height plate of the truck, where the driver reads it
            const Vec3 o=p+rotate(tilt,Vec3(.110f,-.0068f,-.030f));
            plate(c,o,down,.070f,.0190f,.0010f,.004f,.0004f,{.62f,.40f,.030f},2);
            const Vec3 n=rotate(down,-Z),x=rotate(down,X),y=rotate(down,Y);
            lcdLegend(c,o+n*.0006f-x*.062f+y*.0045f,down,"HEIGHT",2.35f,pitch);
            dialNumber(c,down,o+n*.0006f+x*.0130f,2,.230f,pitch);
            disc(c,o+n*.0006f+x*.0205f-y*.0050f,n,.0013f,pitch,8);
            dialNumber(c,down,o+n*.0006f+x*.0330f,96,.230f,pitch);
            lcdLegend(c,o+n*.0006f+x*.0480f+y*.0045f,down,"M",2.35f,pitch);
        }
    }
}
} // namespace boxTruckCab

template<> struct OwnCabin<CarKind::BoxTruck> {
    static constexpr Own kind = Own::Whole;
    static void build(Design& d) {
        namespace f=boxTruckCab;
        const f::Cab k{d.m,d.m.cabin,d.g,d.cab};
        for(const auto& p:f::finishes) d.m.live.covers.push_back({p.color,int(p.cover)});
        f::body(k);
        f::backWall(k);
        f::floorKit(k);
        f::seats(k);
        f::dashboard(k);
        f::instruments(k);
        f::column(k);
        f::controls(k);
        f::steering(d.m.steering,d.cab.wheelRadius);
        f::overhead(k);
        for(float s:{-1.f,1.f}) f::door(k,s);
        // Gears of the stick: a double H, reverse on the far left and back.
        d.m.live.leverAt=k.at(-.028f,.914f,1.395f);
        d.m.live.leverSlot[0]={-.022f,0,-.018f};
        d.m.live.leverSlot[1]=Vec3();
        for(int i=1;i<11;++i) {
            const int gate=std::min((i-1)/2,3);
            d.m.live.leverSlot[i+1]={-.011f+.011f*gate,0,i%2?.018f:-.018f};
        }
    }
    static void body(Design&) {}
};
