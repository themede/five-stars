// EV: the cabin, after the electric saloons of 2020 to 2024 and no one of them in
// particular. Model assets/cars/volt.glb, which has nothing inside, so all of it is
// modelled here. Heights in this file are above the road, in metres.
namespace evCab {
using dialPrint::stroke;
using dialPrint::dialNumber;
const Vec3 ink(.004f,.005f,.007f), piano(.005f,.009f,.014f), coal(.019f,.021f,.025f);
const Vec3 night(.041f,.044f,.051f), ash(.118f,.124f,.134f), steel(.47f,.51f,.57f);
const Vec3 cloud(.470f,.432f,.372f), airy(.428f,.391f,.334f), seam(.180f,.164f,.142f);
const Vec3 shellTone(.270f,.262f,.246f), linen(.315f,.311f,.302f), oak(.455f,.297f,.163f);
const Vec3 carpet(.082f,.085f,.090f), mat(.047f,.049f,.053f), ceiling(.385f,.374f,.352f);
const Vec3 aqua(.24f,.86f,1.f), white(.86f,.93f,.97f), dim(.30f,.38f,.43f), route(.10f,.62f,1.f);
const Vec3 leaf(.30f,.95f,.58f), glass(.010f,.016f,.023f), street(.105f,.145f,.180f), aglow(.62f,.97f,1.f);
const Vec3 lineLight=aglow*2.4f;

// How finely things are cut. Corners and short runs keep their count.
int cuts(int n) { return n<=10?n:std::max(10,int(n*.78f+.5f)); }
float spow(float t,float p) { return std::copysign(std::pow(std::fabs(t),p),t); }

// ---- surfaces ----------------------------------------------------------------------
// A patch that may turn through any angle: the winding follows the parameters, and
// `out` only tells which side is meant, at the middle of the patch.
template<class S> void grid(Mesh& m,int nu,int nv,Vec3 color,Vec3 out,S at) {
    const uint32_t base=uint32_t(m.verts.size()),stride=nu+1;
    for(int j=0;j<=nv;++j) for(int i=0;i<=nu;++i) {
        SimpleVertex v{};
        v.pos=at(float(i)/nu,float(j)/nv);
        v.col=color;
        v.uv[1]=v.pos.y;
        m.verts.push_back(v);
    }
    auto P=[&](uint32_t k){return m.verts[k].pos;};
    const uint32_t mid=base+(nv/2)*stride+nu/2;
    const float s=dot(cross(P(mid+1)-P(mid),P(mid+stride)-P(mid)),out)<0?-1.f:1.f;
    for(int j=0;j<nv;++j) for(int i=0;i<nu;++i) {
        const uint32_t a=base+j*stride+i,b=a+1,d=a+stride,c=d+1;
        emitTri(m,a,b,d,cross(P(b)-P(a),P(d)-P(a))*s);
        emitTri(m,b,c,d,cross(P(c)-P(b),P(d)-P(b))*s);
    }
}
template<class S> void sheet(Mesh& m,int nu,int nv,Vec3 color,Vec3 out,S at) { grid(m,cuts(nu),cuts(nv),color,out,at); }
// Upholstery: the panel sinks into its seams on all four sides.
template<class S> void puff(Mesh& m,int nu,int nv,Vec3 color,Vec3 out,float dip,float reach,S at) {
    auto spread=[](float t){return lerpf(t,.5f-.5f*std::cos(PI*t),.80f);};
    const float e=.02f;
    auto normal=[&](float u,float v) {
        Vec3 n=cross(at(u+e,v)-at(u-e,v),at(u,v+e)-at(u,v-e));
        return normalizeSafe(n,out);
    };
    const float s=dot(normal(.5f,.5f),out)<0?-1.f:1.f;
    const float lu=length(at(1,.5f)-at(.5f,.5f))+length(at(.5f,.5f)-at(0,.5f));
    const float lv=length(at(.5f,1)-at(.5f,.5f))+length(at(.5f,.5f)-at(.5f,0));
    auto edge=[&](float t,float l){return sq(std::max(0.f,1-std::min(t,1-t)*l/reach));};
    sheet(m,nu,nv,color,out,[&](float a,float b) {
        const float u=spread(a),v=spread(b);
        return at(u,v)-normal(u,v)*(s*dip*(1-(1-edge(u,lu))*(1-edge(v,lv))));
    });
}
// The side of a cushion: it starts under the sunk edge of the panel, so that no slit is left
// between them, and runs to `end`. For sheets of eight steps in `u`.
Vec3 tuck(Vec3 edge,Vec3 in,Vec3 deep,Vec3 end,Vec3 bulge,float u) {
    if(u<.126f) return edge+lerp(in,deep,u*8);
    const float t=(u-.125f)/.875f;
    return lerp(edge+deep,end,t)+bulge*std::sin(PI*t);
}
// A round bar along any path.
template<class P> void tube(Mesh& m,int n,int k,float r,Vec3 color,P path,bool caps=true) {
    n=cuts(n);
    const uint32_t base=uint32_t(m.verts.size());
    Vec3 side;
    for(int i=0;i<=n;++i) {
        const float t=float(i)/n;
        const Vec3 p=path(t),d=normalizeSafe(path(std::min(1.f,t+.004f))-path(std::max(0.f,t-.004f)),Z);
        side=i?side-d*dot(side,d):cross(d,std::fabs(d.y)>.8f?Z:Y);
        side=normalizeSafe(side,X);
        const Vec3 up=cross(side,d);
        for(int j=0;j<k;++j) {
            SimpleVertex v{};
            const float a=TWO_PI*j/k;
            v.pos=p+(side*std::cos(a)+up*std::sin(a))*r;
            v.col=color;
            m.verts.push_back(v);
        }
    }
    for(int i=0;i<n;++i) for(int j=0;j<k;++j) {
        const uint32_t a=base+i*k+j,b=base+i*k+(j+1)%k,c=b+k,d=a+k;
        const Vec3 p=(m.verts[a].pos+m.verts[b].pos+m.verts[c].pos+m.verts[d].pos)*.25f;
        const Vec3 o=p-(path(float(i)/n)+path(float(i+1)/n))*.5f;
        emitTri(m,a,b,c,o); emitTri(m,a,c,d,o);
    }
    if(caps) for(int end:{0,1}) {
        const uint32_t a=base+(end?n*k:0);
        const Vec3 d=path(end?1.f:.0f)-path(end?.99f:.01f);
        for(int j=1;j+1<k;++j) emitTri(m,a,a+j,a+j+1,d);
    }
}
template<class P> void stitches(Mesh& m,int n,Vec3 color,P path) {
    for(int i=0;i<n;++i) addCyl(m,path((i+.18f)/n),path((i+.82f)/n),.0010f,color,3);
}
// A point of a rounded rectangle, t once round.
Vec3 corner(float t,float a,float b,float r) {
    a=std::max(a,0.f); b=std::max(b,0.f); r=clampf(r,0.f,std::min(a,b));
    const float w=a-r,h=b-r,arc=HALF_PI*r;
    float l=(t-std::floor(t))*(4*(w+h)+4*arc);
    static const Vec3 side[]={{1,0,0},{0,1,0},{-1,0,0},{0,-1,0}};
    Vec3 at(-w,-b,0);
    for(int i=0;i<4;++i) {
        const float run=i%2?2*h:2*w;
        const Vec3 d=side[i],o=side[(i+3)%4];
        if(l<=run) return at+d*l;
        l-=run; at=at+d*run;
        if(l<=arc) { const float k=r>0?l/r:0; return at-o*r+o*(r*std::cos(k))+d*(r*std::sin(k)); }
        l-=arc; at=at-o*r+d*r;
    }
    return Vec3(-w,-b,0);
}
// A place for flat things: x to the right, y up, z towards the one who looks at it.
struct Seat { Vec3 o; Quat q; Vec3 operator()(float x,float y,float z) const {return o+rotate(q,Vec3(x,y,-z));} };
// A rounded rectangle cut so that every corner keeps its arc, however long the sides are.
struct Loop {
    int arc,wide,tall;
    Loop(int n,float a,float b,float r) {
        r=clampf(r,0.f,std::min(a,b));
        const float w=2*(a-r),h=2*(b-r),bend=HALF_PI*r,round=2*(w+h)+4*bend;
        n=cuts(n);
        arc=r<.0004f?1:std::max(2,int(n*bend/round+.5f));
        const int rest=std::max(4,n-4*arc)/2;
        tall=std::max(1,int(rest*h/std::max(1.e-6f,w+h)+.5f));
        wide=std::max(1,rest-tall);
    }
    int all() const {return 2*(wide+tall+2*arc);}
    // Point i of it: lower side, right, upper, left, each with the bend that follows.
    Vec3 operator()(int i,float a,float b,float r) const {
        a=std::max(a,0.f); b=std::max(b,0.f); r=clampf(r,0.f,std::min(a,b));
        static const Vec3 way[]={{1,0,0},{0,1,0},{-1,0,0},{0,-1,0}};
        i%=all();
        for(int k=0;k<4;++k) {
            const int run=k%2?tall:wide;
            const Vec3 d=way[k],o=way[(k+3)%4];
            const float half=k%2?b-r:a-r,far_=k%2?a:b;
            if(i<=run) return o*far_+d*(half*(2.f*i/run-1));
            i-=run;
            if(i<arc) {const float t=HALF_PI*i/arc;return o*(far_-r+r*std::cos(t))+d*(half+r*std::sin(t));}
            i-=arc;
        }
        return Vec3(-(a-r),-b,0);
    }
};
// Rounded rectangle swept over a profile (how far out of the outline, how high),
// given from the middle outwards. Buttons, lids, frames, screens, recesses.
template<class R,class M> void band(Mesh& m,int n,int k,Vec3 color,float a,float b,float r,R profile,M map) {
    const Loop loop(n,a,b,r);
    const int all=loop.all();
    k=cuts(k);
    auto at=[&](float u,float v) {
        const Vec3 p=profile(v),c=loop(int(u*all+.5f),a+p.x,b+p.x,r+p.x);
        return map(c.x,c.y,p.y);
    };
    const float vm=float(k/2)/k,e=.5f/k;
    const Vec3 d=profile(std::min(1.f,vm+2*e))-profile(vm),q=profile(vm+e);
    const Vec3 c=(loop(all/2,a,b,r)+loop(all/2+1,a,b,r))*.5f;
    const Vec3 rim=(loop(all/2,a+1.e-3f,b+1.e-3f,r+1.e-3f)+loop(all/2+1,a+1.e-3f,b+1.e-3f,r+1.e-3f))*.5f-c;
    const Vec3 radial=map(c.x+rim.x,c.y+rim.y,q.y)-map(c.x,c.y,q.y),up=map(c.x,c.y,q.y+1.e-3f)-map(c.x,c.y,q.y);
    grid(m,all,k,color,radial*(-d.y)+up*d.x,at);
}
// The flat inside of a rounded rectangle, from its lower edge straight to the upper one.
template<class M> void lid(Mesh& m,int n,Vec3 color,float a,float b,float r,float h,M map,int rows=1) {
    const Loop loop(n,a,b,r);
    const int side=loop.wide+2*loop.arc,first=loop.all()-loop.arc;
    grid(m,side,rows,color,map(0,0,h+1.e-3f)-map(0,0,h),[&](float u,float v){
        const Vec3 p=loop(first+int(u*side+.5f),a,b,r);
        return map(p.x,lerpf(p.y,-p.y,v),h);
    });
}
// A key with a rounded edge standing `h` above its bed.
template<class M> void key(Mesh& m,float a,float b,float r,float h,float round,Vec3 color,M map,int n=28) {
    lid(m,n,color,a-round,b-round,std::max(.0004f,r-round),h,map);
    band(m,n,6,color,a,b,r,[&](float v) {
        if(v<.08f) return Vec3(-round-.0008f,h,0);
        const float t=std::min(1.f,(v-.16667f)*1.5f)*HALF_PI;
        return Vec3(-round+round*std::sin(t),h-round+round*std::cos(t)-(v>.92f?h-round+.004f:0),0);
    },map);
}
// A dark opening with walls, looked at from outside.
template<class M> void well(Mesh& m,float a,float b,float r,float deep,Vec3 floor,Vec3 wall,M map,int n=32) {
    lid(m,n,floor,a-.001f,b-.001f,std::max(.0004f,r-.001f),-deep,map);
    band(m,n,1,wall,a,b,r,[&](float v){return Vec3(-.001f+.001f*v,-deep+deep*v,0);},map);
}
template<class M> void frame(Mesh& m,int n,float a,float b,float r,float wide,float h,Vec3 color,M map) {
    band(m,n,6,color,a,b,r,[&](float v){return Vec3(wide*(v*2-1),h*std::sin(PI*v),0);},map);
}
// Catmull-Rom through points; a value of a table with even steps; a point of a line by z.
template<size_t N> Vec3 rail(const Vec3 (&p)[N],float t) {
    t=saturate(t)*(N-1);
    const int i=std::min(int(t),int(N)-2);
    const float f=t-i;
    const Vec3 b=p[i],c=p[i+1],a=i?p[i-1]:b*2.f-c,d=i+2<int(N)?p[i+2]:c*2.f-b;
    return (b*2.f+(c-a)*f+(a*2.f-b*5.f+c*4.f-d)*(f*f)+(b*3.f-a-c*3.f+d)*(f*f*f))*.5f;
}
template<size_t N> float graph(const float (&p)[N],float t) {
    t=saturate(t)*(N-1);
    const int i=std::min(int(t),int(N)-2);
    const float f=t-i,b=p[i],c=p[i+1],a=i?p[i-1]:2*b-c,d=i+2<int(N)?p[i+2]:2*c-b;
    return .5f*(2*b+(c-a)*f+(2*a-5*b+4*c-d)*f*f+(3*b-a-3*c+d)*f*f*f);
}
template<size_t N> Vec3 along(const Vec3 (&p)[N],float z) {
    size_t i=0;
    while(i+2<N && z<p[i+1].z) ++i;
    return lerp(p[i],p[i+1],clampf((p[i].z-z)/(p[i].z-p[i+1].z),-.6f,1.6f));
}

// ---- print of the screens: thin strokes instead of the pixels of the live digits ----
template<class M> void write(Mesh& mesh,M map,float x,float y,const char* text,float h,Vec3 color,int align=0,float weight=.15f) {
    static const struct { char c; const char* line; } font[]={
        {'A',"00 26 40|12 32"},{'B',"00 06 36 45 44 33 03|33 42 41 30 00"},{'C',"45 36 16 05 01 10 30 41"},
        {'D',"00 06 26 44 42 20 00"},{'E',"40 00 06 46|03 33"},{'F',"00 06 46|03 33"},{'G',"45 36 16 05 01 10 30 41 43 23"},
        {'H',"00 06|40 46|03 43"},{'I',"20 26"},{'J',"46 41 30 10 01"},{'K',"00 06|46 03 40"},{'L',"06 00 40"},
        {'M',"00 06 23 46 40"},{'N',"00 06 40 46"},{'O',"10 01 05 16 36 45 41 30 10"},{'P',"00 06 36 45 44 33 03"},
        {'Q',"10 01 05 16 36 45 41 30 10|22 40"},{'R',"00 06 36 45 44 33 03|23 40"},{'S',"45 36 16 05 04 13 33 42 41 30 10 01"},
        {'T',"06 46|26 20"},{'U',"06 01 10 30 41 46"},{'V',"06 20 46"},{'W',"06 10 23 30 46"},{'X',"00 46|06 40"},
        {'Y',"06 23 46|23 20"},{'Z',"06 46 00 40"},{'0',"10 01 05 16 36 45 41 30 10"},{'1',"15 26 20"},{'2',"05 16 36 45 44 00 40"},
        {'3',"05 16 36 45 44 33 13|33 42 41 30 10 01"},{'4',"30 36 02 42"},{'5',"46 06 04 34 43 41 30 10 01"},
        {'6',"45 36 16 05 01 10 30 41 42 33 03"},{'7',"06 46 10"},{'8',"13 04 05 16 36 45 44 33 13 02 01 10 30 41 42 33"},
        {'9',"01 10 30 41 45 36 16 05 04 13 43"},{'%',"00 46|05 16 25 14 05|21 32 41 30 21"},{'/',"00 46"},{'-',"13 33"},
        {'.',"20 21"},{':',"21 22|24 25"},{'+',"13 33|22 24"}
    };
    const float s=h/6;
    const int len=int(std::strlen(text));
    float at=x-(align==0?.5f:align>0?1.f:0.f)*(len*5.6f-1.6f)*s;
    for(const char* c=text;*c;++c,at+=5.6f*s) for(const auto& f:font) if(f.c==*c) {
        bool pen=false;
        float px=0,py=0;
        for(const char* p=f.line;*p;) {
            if(*p=='|') {pen=false;++p;continue;}
            if(*p==' ') {++p;continue;}
            const float nx=at+(p[0]-'0')*s,ny=y+(p[1]-'0'-3)*s;
            p+=2;
            if(pen) {
                const float l=std::max(1.e-5f,std::hypot(nx-px,ny-py)),ex=(nx-px)/l*weight*h*.42f,ey=(ny-py)/l*weight*h*.42f;
                const Vec3 a=map(px-ex,py-ey,.0011f),b=map(nx+ex,ny+ey,.0011f);
                stroke(mesh,map((px+nx)*.5f,(py+ny)*.5f,.02f)-map((px+nx)*.5f,(py+ny)*.5f,0),a,b,weight*h,color);
            }
            px=nx; py=ny; pen=true;
        }
    }
}
template<class M> void line(Mesh& mesh,M map,float ax,float ay,float bx,float by,float w,Vec3 color,float z=.0010f) {
    stroke(mesh,map((ax+bx)*.5f,(ay+by)*.5f,.02f)-map((ax+bx)*.5f,(ay+by)*.5f,0),map(ax,ay,z),map(bx,by,z),w,color);
}
template<class M> void card(Mesh& mesh,M map,float x,float y,float a,float b,float r,Vec3 color,float z=.0006f) {
    lid(mesh,40,color,a,b,r,z,[&](float px,float py,float pz){return map(x+px,y+py,pz);});
}

// ---- the car round it, measured in the fitted body -----------------------------------
// The edges of the side windows on the right, from the mirror to the tail.
const Vec3 paneTop[]={{.742f,.986f,.58f},{.731f,1.029f,.50f},{.721f,1.067f,.42f},{.710f,1.103f,.34f},{.699f,1.138f,.26f},
    {.688f,1.169f,.18f},{.678f,1.195f,.10f},{.668f,1.216f,.02f},{.660f,1.234f,-.06f},{.653f,1.250f,-.14f},{.648f,1.262f,-.22f},
    {.644f,1.270f,-.30f},{.636f,1.281f,-.47f},{.633f,1.282f,-.57f},{.630f,1.278f,-.67f},{.629f,1.270f,-.77f},{.628f,1.259f,-.87f},
    {.627f,1.244f,-.97f},{.627f,1.226f,-1.07f},{.626f,1.201f,-1.17f},{.628f,1.173f,-1.27f},{.633f,1.143f,-1.37f}};
const Vec3 paneLow[]={{.752f,.964f,.58f},{.762f,.966f,.42f},{.767f,.970f,.26f},{.769f,.974f,.10f},{.769f,.977f,-.06f},
    {.769f,.983f,-.30f},{.769f,.986f,-.37f},{.763f,.995f,-.57f},{.753f,1.005f,-.77f},{.744f,1.016f,-.97f},{.732f,1.027f,-1.17f},
    {.726f,1.035f,-1.27f},{.706f,1.055f,-1.37f}};
// The inside of the roof skin.
float skin(float x,float z) {
    static const float mid[]={1.350f,1.364f,1.379f,1.389f,1.394f,1.396f,1.395f,1.391f,1.383f,1.370f,1.355f,1.337f,1.321f,1.295f,1.268f,1.233f};
    const float y=z>0?mid[0]-.25f*z:graph(mid,-z/1.5f),a=std::fabs(x);
    return y-.0035f*sq(a/.45f)-(a>.45f?.040f*std::pow((a-.45f)/.15f,1.9f):0);
}
// And of the lining under it, down to the tops of the windows.
float lining(float x,float z) {
    const Vec3 top=along(paneTop,z);
    const float a=std::fabs(x),t=smooth((a-.52f)/(top.x-.014f-.52f));
    return lerpf(skin(std::min(a,.56f),z)-.021f,top.y-.009f,t);
}
// The outer skin beside the doors, by the height above the road.
float flank(float y) {
    static const float x[]={.897f,.900f,.900f,.892f,.897f,.900f,.908f,.910f,.900f,.885f,.857f,.822f,.785f,.745f};
    return graph(x,(y-.24f)/.78f);
}
constexpr float roofMid=-.587f, roofA=.462f, roofB=.507f;

// ---- the dash ------------------------------------------------------------------------
constexpr float dashEnd=.676f;
float face(float x) { return .515f-.118f*std::pow(std::fabs(x)/.70f,2.6f); }
float cowl(float x) {
    const float a=std::fabs(x);
    return .884f-.215f*a*a-(a>.50f?1.25f*std::pow(a-.50f,1.18f):0);
}
float shoulder(float x) { return .902f+.040f*smooth((std::fabs(x)-.47f)/.20f); }
Quat turn(float x,float rake) {
    const float d=(face(x+.004f)-face(x-.004f))/.008f;
    return Quat::rotY(std::atan(-d))*Quat::rotX(rake);
}
// The one long screen: from beside the door to past the middle, bent with the dash.
struct Screen {
    static constexpr float mid=-.203f, half=.411f, tall=.0640f, height=.818f, rake=.200f;
    float g;
    Vec3 operator()(float x,float y,float z) const {
        const Quat q=turn(x,rake);
        return Vec3(x,g+height,face(x)-.030f)+rotate(q,Vec3(0,y,-z));
    }
    Quat rot(float x) const { return turn(x,rake); }
};

void dashboard(Mesh& c,Mesh& b,float g) {
    auto X2=[](float u){return dashEnd*(2*u-1);};
    // Overhang of the padded top: more of it above the screen, to keep the sun off.
    auto lip=[](float x){return lerpf(.040f,.013f,smooth((x-.205f)/.085f));};
    auto top=[&](float u,float v) {
        const float x=X2(u);
        return Vec3(x,g+lerpf(shoulder(x),.983f,v)+.011f*std::sin(PI*std::pow(v,.7f)),lerpf(face(x)-lip(x)+.014f,cowl(x),v));
    };
    sheet(c,72,18,night,Y,top);
    auto roll=[&](float u,float v) {
        const float a=v*PI,x=X2(u);
        return top(u,0)+Vec3(0,-.014f+.014f*std::cos(a),-.014f*std::sin(a));
    };
    sheet(c,72,10,night,-Z,roll);
    stitches(c,150,seam,[&](float t){return top(t,.055f)+Y*.0006f;});
    // Under the glass the top turns down into the scuttle.
    sheet(c,48,2,ink,Y,[&](float u,float v){
        const Vec3 p=top(u,1);
        return p+Vec3(0,-.030f*v,.052f*v);
    });
    sheet(c,48,3,coal,-Y,[&](float u,float v){
        const float x=X2(u);
        return Vec3(x,g+shoulder(x)-.028f-.004f*v,lerpf(face(x)-lip(x)+.014f,face(x)+.022f,v));
    });
    // Demister slot along the glass and the speaker let into the middle.
    for(int k=-1;k<=1;++k) {
        const float x0=k*.350f;
        auto lay=[&](float x,float y,float z){
            const float px=x0+x,u=.5f+.5f*px/dashEnd;
            return top(u,.925f+y)+Y*z;
        };
        lid(c,40,ink,.150f,.022f,.020f,.0010f,lay,2);
        frame(c,48,.150f,.022f,.020f,.0022f,.0022f,coal,lay);
        for(int j=-13;j<=13;++j) addBox(c,lay(j*.0105f,0,.0010f),{.0011f,.0010f,.0075f},flat,coal);
    }
    {
        auto lay=[&](float x,float y,float z){return top(.5f+.5f*x/dashEnd,.54f+y)+Y*z;};
        lid(c,44,ink,.098f,.118f,.060f,.0012f,lay,6);
        frame(c,60,.098f,.118f,.060f,.0016f,.0026f,steel,lay);
        for(int j=-10;j<=10;++j) {
            const float y=j*.0105f,w=.093f*std::sqrt(std::max(0.f,1-std::pow(std::fabs(y)/.117f,3.4f)));
            sheet(c,10,1,ash,Y,[&](float u,float v){return lay(w*(2*u-1),y+.0062f*(v-.5f),.0021f);});
        }
    }
    {
        // Window of the head-up display ahead of the driver, sunk in a soft collar.
        auto lay=[&](float x,float y,float z){return top(.5f+.5f*(-.360f+x)/dashEnd,.50f+y)+Y*z;};
        lid(c,44,piano,.112f,.170f,.036f,.0010f,lay,6);
        band(c,60,5,coal,.112f,.170f,.036f,[&](float v){return Vec3(-.004f+.013f*v,.0010f+.0050f*std::sin(PI*v)-.0012f*v,0);},lay);
    }
    // Behind and beside the screen.
    sheet(c,64,4,coal,-Z,[&](float u,float v){
        const float x=lerpf(-dashEnd,.262f,u);
        return Vec3(x,g+lerpf(.752f,shoulder(x)-.024f,v),face(x)+.010f);
    });
    // A ribbed band of cloth in front of the passenger.
    auto cloth=[&](float u,float v){
        const float x=lerpf(.232f,dashEnd-.004f,u),y=lerpf(.757f,shoulder(x)-.031f,v);
        const float rib=.0021f*std::fabs(std::sin(PI*v*11));
        return Vec3(x,g+y,face(x)-.003f-.012f*std::sin(PI*v)-rib);
    };
    sheet(c,36,88,linen,-Z,cloth);
    sheet(c,3,20,linen,-X,[&](float u,float v){return cloth(0,v)+Vec3(-.004f*u,0,.020f*u);});
    tube(c,40,8,.0019f,steel,[&](float t){return cloth(t,0)+Vec3(0,-.0025f,-.002f);});
    // The vent: one slot over the whole width with a blade along it and fins behind.
    const float vy=.7385f,vh=.0125f;
    auto slot=[&](float x,float y,float z){return Vec3(x,g+vy+y,face(x)-.004f+z);};
    sheet(c,60,1,ink,-Z,[&](float u,float v){return slot(X2(u),lerpf(-vh,vh,v),.046f);});
    for(float s:{-1.f,1.f}) {
        sheet(c,60,3,coal,Y*-s,[&](float u,float v){return slot(X2(u),s*vh,.046f*v);});
        tube(c,72,8,.0022f,s>0?coal:steel,[&](float t){return slot(X2(t),s*(vh+.0012f),-.001f);});
        sheet(c,1,1,coal,X*-s,[&](float u,float v){return slot(s*(dashEnd-.002f),vh*(2*u-1),.046f*v);});
    }
    for(int i=-47;i<=47;++i) {
        const float x=i*.0142f;
        addBox(c,slot(x,0,.026f),{.0007f,vh,.014f},Quat::rotY(.18f*std::sin(i*.21f)),ash);
    }
    sheet(c,60,2,ash,Y,[&](float u,float v){return slot(X2(u),.0004f+.0016f*std::sin(PI*v),.004f+.024f*v);});
    sheet(c,60,1,coal,-Y,[&](float u,float v){return slot(X2(u),-.0012f,.004f+.024f*v);});
    sheet(c,60,2,ash,-Z,[&](float u,float v){return slot(X2(u),lerpf(-.0012f,.0004f,v),.004f-.0012f*std::sin(PI*v));});
    for(float x:{-.560f,-.190f,.026f,.258f,.560f}) {
        const Seat tab{slot(x,0,.001f),turn(x,0)};
        key(c,.0085f,.0034f,.0030f,.0040f,.0018f,steel,tab,20);
    }
    // The band of oak, and the line of light on its upper edge.
    auto wood=[&](float u,float v){
        const float x=X2(u),a=PI*lerpf(.03f,.97f,v);
        return Vec3(x,g+.6875f+.0335f*spow(std::cos(a),.80f),face(x)+.006f-.027f*std::pow(std::sin(a),.62f));
    };
    sheet(c,80,18,oak,-Z,wood);
    tube(c,72,6,.0011f,steel,[&](float t){return wood(t,.80f)-Z*.0002f;});
    tube(b,72,6,.0014f,aqua,[&](float t){
        const float x=X2(lerpf(.004f,.996f,t));
        return Vec3(x,g+.7228f,face(x)-.0125f);
    });
    sheet(c,60,1,coal,Y,[&](float u,float v){const float x=X2(u);return Vec3(x,g+.7215f,face(x)-.014f+.022f*v);});
    // Knee roll and the panel below, light, turning away to the foot well.
    const Vec3 low[]={{0,.655f,.010f},{0,.640f,-.006f},{0,.600f,-.014f},{0,.548f,.010f},{0,.497f,.056f},{0,.462f,.125f},{0,.448f,.205f}};
    auto knee=[&](float u,float v){
        const float x=X2(u);
        const Vec3 p=rail(low,v);
        return Vec3(x,g+p.y,face(x)+p.z);
    };
    sheet(c,60,26,cloud,-Z,[&](float u,float v){return knee(u,v*.70f);});
    sheet(c,60,10,coal,-Y,[&](float u,float v){return knee(u,.70f+.30f*v);});
    tube(c,60,7,.0030f,coal,[&](float t){return knee(t,.70f);});
    stitches(c,140,seam,[&](float t){return knee(t,.115f)-Z*.0004f;});
    // Glove box and the driver's knee panel are cut into the same skin.
    auto cut=[&](float x0,float x1,float v0,float v1,int n){
        const float a=.5f*(x1-x0),h=.5f*(v1-v0);
        auto path=[&](float t,float out){
            const Vec3 p=corner(t,a,a*.30f,.030f);
            const float x=.5f*(x0+x1)+p.x,v=.5f*(v0+v1)+p.y/(a*.30f)*h;
            return knee(.5f+.5f*x/dashEnd,v)+Vec3(0,.45f,-.9f)*out;
        };
        tube(c,n,6,.0022f,ink,[&](float t){return path(t,.0004f);},false);
        return 0;
    };
    cut(.165f,.610f,.165f,.665f,120);
    cut(-.625f,-.165f,.165f,.665f,120);
    {
        const Vec3 p=knee(.5f+.5f*.387f/dashEnd,.275f);
        const Seat pull{p,Quat::rotX(-.22f)};
        key(c,.026f,.0048f,.0045f,.0032f,.0022f,steel,pull,24);
    }
    // Ends of the dash, next to the doors.
    for(float s:{-1.f,1.f}) {
        const float x=s*dashEnd,e=s<0?0.f:1.f;
        sheet(c,8,6,night,X*s,[&](float u,float v){
            const Vec3 a=top(e,u),l=Vec3(x,g+.45f,lerpf(face(x)+.10f,cowl(x),u));
            return lerp(a,l,v);
        });
        sheet(c,3,14,coal,X*s,[&](float u,float v){
            const Vec3 k=knee(e,v);
            return Vec3(x,k.y,lerpf(k.z,face(x)+.12f,u));
        });
        sheet(c,3,8,coal,X*s,[&](float u,float v){return Vec3(x,g+lerpf(.648f,.93f,v),lerpf(face(x)-.004f,face(x)+.12f,u));});
        // The band and the slot are closed by a small light cap.
        sheet(c,1,14,oak,X*s,[&](float u,float v){const Vec3 p=wood(e,v);return Vec3(x,p.y,lerpf(p.z,face(x)+.010f,u));});
    }
}

void screen(CarBody::CityModel& m,float g) {
    // The game expects the mesh of a needle; no dial of this car has one.
    sheet(m.needle,1,1,Vec3(1),-Z,[](float u,float v){return Vec3((2*u-1)*.0015f,v,0);});
    Mesh &c=m.cabin,&b=m.glow;
    const Screen on{g};
    using S=Screen;
    auto lay=[&](float x,float y,float z){return on(S::mid+x,y,z);};
    // Glass, a thin bright edge, the housing behind and a foot in the dash.
    lid(c,132,piano,S::half-.0007f,S::tall-.0007f,.0213f,0,lay);
    band(c,132,5,steel,S::half,S::tall,.022f,[&](float v){
        const float a=v*PI*.62f;
        return Vec3(-.0006f+.0018f*std::sin(a),-.0012f+.0012f*std::cos(a)-.0016f*v,0);
    },lay);
    band(c,132,4,coal,S::half,S::tall,.022f,[&](float v){return Vec3(.0014f-.012f*v*v,-.003f-.012f*v,0);},lay);
    sheet(c,60,4,coal,Z,[&](float u,float v){return lay((S::half-.010f)*(2*u-1),(S::tall-.012f)*(2*v-1),-.015f);});
    pad(c,on(-.36f,-.030f,-.026f),{.060f,.020f,.014f},.008f,coal,on.rot(-.36f));
    pad(c,on(.050f,-.020f,-.024f),{.080f,.026f,.014f},.008f,coal,on.rot(.05f));

    CabinLive& live=m.live;
    using L=CabinLive;
    auto word=[&](float x,float y,const char* t,float h,Vec3 col,int align=0,float w=.15f){write(b,on,x,y,t,h,col,align,w);};
    auto text=[&](float x,float y,L::Writes what,float size,float pitch,Vec3 tint,bool far_=false){
        live.texts.push_back({on(x,y,.0022f),on.rot(x),what,size,pitch,tint,far_});
    };
    // Straight ahead: speed inside the arc of the power in kilowatts.
    const float px=-.360f,py=-.006f,r=.0505f;
    card(b,on,-.360f,0,.243f,.0585f,.018f,glass);
    m.readout=on(px,.0090f,.0022f);
    m.dial[0]=m.dial[1]=on(px,py+r,.0022f);
    const int lights=41;
    for(int i=0;i<lights;++i) {
        const float t=float(i)/(lights-1),a=lerpf(-2.18f,2.18f,t);
        const float x=px+r*std::sin(a),y=py+r*std::cos(a);
        L::Bar bar;
        bar.from=bar.to=on(x,y,.0018f);
        bar.rot=on.rot(x)*Quat::rotZ(-a);
        bar.reads=L::Reads::Kilowatts; bar.count=1;
        bar.lo=150.f*float(i)/lights; bar.hi=150.f*float(i+1)/lights;
        bar.size=Vec3(.00185f,.0036f,.001f);
        bar.tint=lerp(aqua,leaf,sq(1-t)); bar.off=Vec3(.045f,.066f,.080f);
        live.bars.push_back(bar);
    }
    for(int i=0;i<=3;++i) {
        const float a=lerpf(-2.18f,2.18f,i/3.f),d=std::sin(a),e=std::cos(a);
        line(b,on,px+d*(r+.0052f),py+e*(r+.0052f),px+d*(r+.0076f),py+e*(r+.0076f),.0009f,white);
    }
    word(px-.0545f,-.0455f,"0",.0062f,dim); word(px+.0585f,-.0455f,"150",.0062f,dim);
    text(px,.0090f,L::Writes::Kmh,.500f,.0235f,white);
    word(px,-.0165f,"KM/H",.0058f,dim);
    word(px,-.0455f,"KW",.0058f,dim);
    text(-.4340f,.0120f,L::Writes::Gear,.300f,.0140f,aqua);
    word(-.4340f,-.0065f,"GEAR",.0056f,dim);
    // Left: how far. Right: how full.
    text(-.4830f,.0120f,L::Writes::Range,.300f,.0140f,white);
    word(-.4830f,-.0065f,"KM",.0056f,dim);
    word(-.4830f,-.0195f,"RANGE",.0058f,dim);
    text(-.2380f,.0120f,L::Writes::Percent,.300f,.0140f,leaf);
    word(-.2095f,.0085f,"%",.0072f,leaf);
    word(-.2350f,-.0195f,"CHARGE",.0058f,dim);
    {
        L::Bar bar;
        const float x0=-.2600f,x1=-.2090f,y=-.0065f;
        bar.from=on(x0,y,.0018f); bar.to=on(x1,y,.0018f); bar.rot=on.rot(-.2345f);
        bar.reads=L::Reads::Fuel; bar.count=10; bar.lo=0; bar.hi=1;
        bar.size=Vec3(.0021f,.0032f,.001f); bar.tint=leaf; bar.off=Vec3(.045f,.066f,.080f);
        live.bars.push_back(bar);
        for(float s:{-1.f,1.f}) line(b,on,x0-.0040f,y+s*.0060f,x1+.0040f,y+s*.0060f,.0007f,dim);
        line(b,on,x0-.0040f,y-.0060f,x0-.0040f,y+.0060f,.0007f,dim);
        line(b,on,x1+.0040f,y-.0060f,x1+.0040f,y+.0060f,.0007f,dim);
        line(b,on,x1+.0060f,y-.0022f,x1+.0060f,y+.0022f,.0016f,dim);
    }
    const L::Tells tell[]={L::Tells::Lights,L::Tells::Brake,L::Tells::Abs,L::Tells::Traction};
    const float where[]={-.4930f,-.4740f,-.2440f,-.2250f};
    for(int i=0;i<4;++i) live.lamps.push_back({on(where[i],-.0390f,.0020f),on.rot(where[i]),tell[i],.200f});

    // Middle: the way ahead on a map, the hour, the air and the music.
    card(b,on,.022f,0,.094f,.0585f,.012f,glass);
    auto on2=[&](float ax,float ay,float bx,float by,float w,Vec3 col,float z=.0009f){
        // Clip to the card, so that a street never runs over its edge.
        const float x0=-.069f,x1=.113f,y0=-.0555f,y1=.0555f;
        float t0=0,t1=1;
        const float dx=bx-ax,dy=by-ay;
        const float p[]={-dx,dx,-dy,dy},q[]={ax-x0,x1-ax,ay-y0,y1-ay};
        for(int i=0;i<4;++i) {
            if(std::fabs(p[i])<1.e-7f) { if(q[i]<0) return; continue; }
            const float t=q[i]/p[i];
            if(p[i]<0) t0=std::max(t0,t); else t1=std::min(t1,t);
        }
        if(t0<t1) line(b,on,ax+dx*t0,ay+dy*t0,ax+dx*t1,ay+dy*t1,w,col,z);
    };
    for(int i=-6;i<=8;++i) {
        const float o=i*.0225f;
        on2(-.075f+o,-.070f,-.020f+o,.070f,i%3?.0011f:.0024f,street);
        on2(-.090f,o*.78f-.030f,.130f,o*.78f-.075f,i%4?.0011f:.0022f,street);
    }
    const float way[][2]={{-.014f,-.055f},{-.0055f,-.030f},{.0016f,-.0120f},{.0450f,-.0209f},{.0585f,.0135f},{.0905f,.0070f},{.1010f,.0340f},{.1090f,.0540f}};
    for(int i=0;i<7;++i) on2(way[i][0],way[i][1],way[i+1][0],way[i+1][1],.0034f,route,.0012f);
    for(float s:{-1.f,1.f}) {
        const Vec3 n=on(-.0055f,-.030f,.02f)-on(-.0055f,-.030f,0);
        stroke(b,n,on(-.0055f+s*.0062f,-.0385f,.0016f),on(-.0030f,-.0215f,.0016f),.0040f,white);
    }
    card(b,on,-.043f,.0430f,.0215f,.0085f,.0040f,Vec3(.020f,.062f,.098f),.0014f);
    write(b,[&](float x,float y,float z){return on(x,y,z+.0008f);},-.043f,.0430f,"2.4 KM",.0058f,white,0,.16f);
    card(b,on,.162f,.0315f,.0370f,.0270f,.010f,glass);
    text(.162f,.0405f,L::Writes::Clock,.205f,.0100f,white);
    word(.162f,.0205f,"21.5 C",.0072f,aqua);
    card(b,on,.162f,-.0305f,.0370f,.0280f,.010f,glass);
    for(int i=0;i<13;++i) {
        const float h=.0022f+.0075f*std::fabs(std::sin(i*1.9f)*std::cos(i*.63f+.4f)),x=.1375f+i*.0041f;
        line(b,on,x,-.0225f-h,x,-.0225f+h,.0019f,i<6?aqua:dim);
    }
    line(b,on,.1370f,-.0400f,.1870f,-.0400f,.0009f,street);
    line(b,on,.1370f,-.0400f,.1590f,-.0400f,.0014f,white);
    word(.162f,-.0495f,"RADIO",.0048f,dim);
}

// ---- the wheel ------------------------------------------------------------------------
// Local frame: +X to the driver's left, +Y up, +Z to him. Centre line of the rim .181.
Vec3 hoop(float a) {
    const float k=.0075f,low=-.1490f,y=.181f*std::sin(a);
    return Vec3(.181f*std::cos(a),low+k*std::log(1+std::exp((y-low)/k)),0);
}
void steering(Mesh& w) {
    auto rim=[&](float a,float t,float grow=0.f) {
        const Vec3 d=normalize(hoop(a+.01f)-hoop(a-.01f)),out=cross(d,Z);
        const float s=std::sin(t);
        return hoop(a)+out*((.0143f+grow)*std::cos(t))+Z*((.0164f+grow)*s)-out*(.0022f*bell((std::sin(a)-.10f)*6)*(1-std::cos(t))*.5f);
    };
    // Smooth hide above and below, perforated where the hands lie.
    const float parts[]={-.60f,.62f,PI-.62f,PI+.60f,TWO_PI-.60f};
    for(int i=0;i<4;++i) {
        const bool hands=i%2==0;
        sheet(w,hands?26:38,20,hands?airy*.075f+night*.6f:night,Vec3(0,0,-1),[&](float u,float v){
            return rim(lerpf(parts[i],parts[i+1],u),PI+v*TWO_PI*.5f*2.f);
        });
        const float a=parts[i];
        tube(w,20,5,.0010f,coal,[&](float t){return rim(a,t*TWO_PI,-.0002f);},false);
    }
    for(int i=0;i<150;++i) {
        const float a=TWO_PI*i/150;
        addCyl(w,rim(a,2.62f,.0004f),rim(a+.026f,2.62f,.0004f),.0008f,seam*1.7f,4);
    }
    // Two broad spokes, hollowed out below, with a bright blade under each.
    for(float s:{-1.f,1.f}) {
        auto wing=[&](float u,float v) {
            const float x=lerpf(.034f,.1745f,u),a=v*TWO_PI;
            const float h=lerpf(.0330f,.0205f,smooth(u*1.1f))+.007f*sq(sq(u)),y=-.0105f-.010f*u*u;
            return Vec3(s*x,y+h*spow(std::sin(a),.62f),lerpf(.012f,.001f,u)+.0098f*spow(std::cos(a),.70f));
        };
        sheet(w,18,30,ash,Z,[&](float u,float v){return wing(u,v+.5f);});
        tube(w,18,8,.0036f,steel,[&](float t){
            return Vec3(s*lerpf(.030f,.158f,t),-.0530f-.0115f*std::sin(PI*t)+.006f*t,.010f-.008f*t);
        });
        // Touch pad with a raised rib between its halves.
        const Seat field{Vec3(s*.1080f,-.0135f,.0128f),Quat::rotY(PI)*Quat::rotX(0)*Quat::rotZ(s*.045f)};
        auto on=[&](float x,float y,float z){return field(x,y,z-.0045f*x*s*-1.f*.0f);};
        key(w,.0335f,.0175f,.0125f,.0030f,.0016f,piano,on,40);
        frame(w,48,.0340f,.0180f,.0130f,.0011f,.0014f,steel,on);
        addBox(w,on(0,0,.0034f),{.0006f,.0120f,.0006f},field.q,ash);
        auto mark=[&](float ax,float ay,float bx,float by){line(w,on,ax,ay,bx,by,.0011f,silver,.0036f);};
        if(s>0) {
            for(float d:{-1.f,1.f}) { mark(-.0165f,d*.0085f,-.0195f,d*.0055f); mark(-.0165f,d*.0085f,-.0135f,d*.0055f); }
            mark(.0135f,0,.0195f,0); mark(.0165f,.0085f,.0165f,.0065f); mark(.0165f,-.0085f,.0165f,-.0065f);
            for(float d:{-1.f,1.f}) mark(.0165f+d*.0060f,-.0030f,.0165f+d*.0060f,.0030f);
        } else {
            mark(-.0190f,0,-.0140f,0); mark(-.0165f,.0072f,-.0165f,.0098f); mark(-.0178f,.0085f,-.0152f,.0085f); mark(-.0178f,-.0085f,-.0152f,-.0085f);
            for(int i=0;i<3;++i) mark(.0125f+i*.0036f,-.0045f,.0125f+i*.0036f,-.0045f+.0030f*(i+1));
        }
    }
    // The pad over the airbag: a soft pill with one thin line in it.
    const Seat hub{Vec3(0,-.0095f,.0f),Quat::rotY(PI)};
    band(w,64,14,night,.0590f,.0425f,.0330f,[&](float v){
        const float t=v*1.0f;
        return Vec3(lerpf(-.0420f,0,std::sin(HALF_PI*std::min(1.f,t*1.12f))),.0410f-.0050f*t*t-.0480f*std::pow(t,9.f),0);
    },hub);
    band(w,64,2,coal,.0610f,.0445f,.0350f,[&](float v){return Vec3(-.004f+.004f*v,.0225f-.034f*v,0);},hub);
    band(w,64,3,steel,.0600f,.0435f,.0340f,[&](float v){return Vec3(-.0012f+.0024f*v,.0232f+.0010f*std::sin(PI*v)-.0030f*v,0);},hub);
    line(w,hub,-.0125f,.0010f,.0125f,.0010f,.0022f,steel,.0418f);
    line(w,hub,-.0070f,-.0050f,.0070f,-.0050f,.0011f,ash,.0418f);
    addCyl(w,-Z*.050f,Z*.004f,.030f,coal,28);
}
void column(Mesh& c,const VehicleCabinLocal& cab) {
    const Vec3 axis=rotate(cab.wheelRot,Z),up=rotate(cab.wheelRot,Y);
    auto shroud=[&](float u,float v){
        const float a=v*TWO_PI,w=lerpf(.040f,.050f,u),h=lerpf(.028f,.034f,u);
        return cab.wheelHub-axis*lerpf(.046f,.250f,u)+X*(w*spow(std::cos(a),.7f))+up*(h*spow(std::sin(a),.7f)-.006f*u);
    };
    sheet(c,10,32,coal,-up,[&](float u,float v){return shroud(u,v+.25f);});
    sheet(c,1,32,coal,axis,[&](float u,float v){return lerp(cab.wheelHub-axis*.046f,shroud(0,v),u);});
    for(float s:{-1.f,1.f}) {
        const Vec3 root=cab.wheelHub-axis*.075f+X*(s*.034f),tip=root+Vec3(s*.128f,.012f,-.004f);
        auto path=[&](float t){return lerp(root,tip,t)+up*(.006f*std::sin(PI*t));};
        tube(c,10,10,.0046f,coal,path);
        tube(c,8,12,.0072f,night,[&](float t){return path(.60f+.40f*t);});
        tube(c,1,12,.0074f,steel,[&](float t){return path(.74f+.03f*t);});
    }
}

// ---- the console: a bridge from the dash to the arm rest, open underneath --------------
float deck(float z) {
    static const float h[]={.5520f,.5520f,.5520f,.5525f,.5535f,.5555f,.5600f,.5700f,.5880f,.6150f,.6420f};  // z -.40 to .50
    return graph(h,(z+.40f)/.90f);
}
Seat plate(float g,float z,float x=0) {
    const float s=std::atan((deck(z+.01f)-deck(z-.01f))/.02f);
    return {Vec3(x,g+deck(z),z),Quat::rotX(HALF_PI-s)};
}
void console(CarBody::CityModel& m,float g) {
    Mesh &c=m.cabin,&b=m.glow;
    const float rear=-.385f,front=.497f;
    auto wide=[](float z){return .108f+.040f*smooth((z-.30f)/.20f)-.012f*smooth((-.30f-z)/.09f);};
    // The bridge itself: hide on top, a bright rail along each flank, dark below.
    const float cup0=.0600f,cup1=.1500f,cupX=.0975f;
    auto body=[&](float u,float v){
        const float z=lerpf(rear,front,u),a=v*TWO_PI,w=wide(z),t=.0215f;
        return Vec3(w*spow(std::cos(a),.34f),g+deck(z)-t+t*spow(std::sin(a),.55f),z);
    };
    // The skin is open over the cups: before, behind, and a strip beside them.
    auto at=[&](float z){return (z-rear)/(front-rear);};
    auto across=[&](float x,float z){
        const float c1=std::pow(std::min(1.f,std::fabs(x)/wide(z)),1/.34f);
        return Vec3(x,g+deck(z)-.0215f+.0215f*std::pow(std::sqrt(std::max(0.f,1-c1*c1)),.55f),z);
    };
    sheet(c,34,24,night,Y,[&](float u,float v){return body(lerpf(at(cup1),1.f,u),v*.5f);});
    sheet(c,40,24,night,Y,[&](float u,float v){return body(lerpf(0.f,at(cup0),u),v*.5f);});
    const float brim=std::acos(std::pow(cupX/.108f,1/.34f))/TWO_PI;
    for(float e:{0.f,1.f}) sheet(c,8,6,night,Y+X*(1-2*e),[&](float u,float v){return body(lerpf(at(cup0),at(cup1),u),e?.5f-brim*v:brim*v);});
    for(float s:{-1.f,1.f}) for(int side=0;side<4;++side) sheet(c,10,4,night,Y,[&](float u,float v){
        // From the round hole out to one side of its square.
        const float e=2*u-1,w=.5f*cupX,h=.5f*(cup1-cup0);
        const Vec3 q=side==0?Vec3(w,0,e*h):side==1?Vec3(-e*w,0,h):side==2?Vec3(-w,0,-e*h):Vec3(e*w,0,-h);
        const Vec3 p=lerp(Vec3(s*.0475f,0,.105f)+normalize(q)*.0388f,Vec3(s*w,0,.5f*(cup0+cup1))+q,v);
        return across(p.x,p.z);
    });
    sheet(c,56,24,coal,-Y,[&](float u,float v){return body(u,.5f+v*.5f);});
    sheet(c,1,40,coal,-Z,[&](float u,float v){return lerp(Vec3(0,g+deck(rear)-.0215f,rear),body(0,v),u);});
    for(float s:{-1.f,1.f}) {
        auto edge=[&](float t){const float z=lerpf(rear+.004f,front-.012f,t);return Vec3(s*(wide(z)+.0006f),g+deck(z)-.0215f,z);};
        tube(c,48,8,.0034f,steel,edge);
        tube(b,48,6,.0013f,aqua,[&](float t){return edge(t)+Vec3(-s*.0060f,-.0200f,0);});
    }
    // Phone tray: two inclined beds with ribbed rubber.
    for(float s:{-1.f,1.f}) {
        Seat bed=plate(g,.386f,s*.0545f);
        bed.o=bed.o+rotate(bed.q,-Z)*.0012f;
        frame(c,56,.0465f,.0680f,.0140f,.0026f,.0032f,ash,bed);
        lid(c,56,mat,.0444f,.0659f,.0119f,.0009f,bed);
        for(int i=-7;i<=7;++i) tube(c,1,5,.0011f,coal,[&](float t){return bed(.0400f*(2*t-1),i*.0076f,.0012f);});
        // The sign of the charging pad.
        for(int i=0;i<3;++i) {
            const float w=.0060f+.0052f*i;
            for(int j=0;j<6;++j) {
                const float a=lerpf(-.75f,.75f,j/6.f),e=lerpf(-.75f,.75f,(j+1)/6.f);
                line(b,bed,w*std::sin(a),-.0090f+w*std::cos(a),w*std::sin(e),-.0090f+w*std::cos(e),.0016f,s<0?aqua:dim,.0030f);
            }
        }
    }
    // Black island: the selector rocks fore and aft, park and start sit beside it.
    const Seat isle=plate(g,.215f);
    key(c,.0840f,.0520f,.0170f,.0042f,.0026f,piano,isle,64);
    frame(c,72,.0850f,.0530f,.0180f,.0014f,.0032f,steel,isle);
    {
        auto on=[&](float x,float y,float z){return isle(x,y,z+.0040f);};
        well(c,.0190f,.0330f,.0120f,.0002f,ink,ink,[&](float x,float y,float z){return on(x-.0290f,y,z+.0006f);},36);
        write(b,on,-.0625f,.0225f,"R",.0085f,dim); write(b,on,-.0625f,.0000f,"N",.0085f,dim); write(b,on,-.0625f,-.0225f,"D",.0085f,aqua);
        for(int i=0;i<2;++i) {
            const float y=i?-.0205f:.0205f;
            auto at=[&](float x,float py,float z){return on(x+.0420f,y+py,z);};
            key(c,.0165f,.0145f,.0145f,.0030f,.0016f,ash,at,36);
            frame(c,40,.0172f,.0152f,.0152f,.0009f,.0016f,steel,at);
            auto up=[&](float x,float py,float z){return at(x,py,z+.0028f);};
            if(i) {
                for(int j=0;j<16;++j) {
                    const float a=.55f+j*(TWO_PI-1.1f)/16,e=a+(TWO_PI-1.1f)/16;
                    line(b,up,.0066f*std::sin(a),.0066f*std::cos(a),.0066f*std::sin(e),.0066f*std::cos(e),.0012f,aqua);
                }
                line(b,up,0,.0025f,0,.0082f,.0013f,aqua);
            } else write(b,up,0,0,"P",.0100f,white);
        }
    }
    // Two cup holders, then the slatted roller lid that shuts them.
    for(float s:{-1.f,1.f}) {
        const Vec3 o(s*.0475f,g+deck(.105f)+.0006f,.105f);
        for(float d:{-1.f,1.f}) sheet(c,36,3,coal,X*d,[&](float u,float v){
            const float a=u*TWO_PI,r=.0385f-.0040f*(1-v)+d*.0004f;
            return o+Vec3(r*std::cos(a),-.0620f*(1-v),r*std::sin(a));
        });
        disc(c,o-Y*.0615f,Y,.0350f,mat,32);
        sweepArc(o-Y*.0600f,Y,X,Z,.0200f,0,TWO_PI,28,.0012f,.0012f,coal,c);
        sweepArc(o+Y*.0004f,Y,X,Z,.0392f,0,TWO_PI,44,.0016f,.0019f,steel,c);
        for(int k=0;k<3;++k) {
            const float a=TWO_PI*k/3+.5f;
            pad(c,o+Vec3(.0350f*std::cos(a),-.0140f,.0350f*std::sin(a)),{.0060f,.0070f,.0060f},.0028f,ash,Quat::rotY(-a));
        }
    }
    for(int i=0;i<9;++i) {
        const float z=.0510f-i*.0108f;
        const Seat slat=plate(g,z);
        key(c,.0920f,.0050f,.0026f,.0036f,.0022f,oak,slat,24);
    }
    // Arm rest: two soft lids over the box.
    for(float s:{-1.f,1.f}) {
        auto lid=[&](float u,float v){
            const float z=lerpf(-.390f,-.052f,v),x=s*lerpf(.0012f,.1075f,u);
            const float k=std::fabs(x)/.1075f,e=2*v-1;
            return Vec3(x,g+.603f-.010f*std::pow(k,5.f)-.009f*std::pow(std::fabs(e),9.f),z);
        };
        puff(c,14,26,cloud,Y,.0060f,.020f,lid);
        sheet(c,24,5,cloud,X*s,[&](float u,float v){
            const Vec3 p=lid(1,u);
            return Vec3(p.x+s*.0040f*std::sin(PI*v)-s*.0008f,lerpf(p.y-.0058f,g+deck(p.z)-.003f,v),p.z);
        });
        for(float e:{0.f,1.f}) sheet(c,12,5,cloud,Z*(2*e-1),[&](float u,float v){
            const Vec3 p=lid(u,e);
            return Vec3(p.x,lerpf(p.y-.0058f,g+deck(p.z)-.003f,v),p.z+(2*e-1)*.0045f*std::sin(PI*v));
        });
        sheet(c,24,3,coal,X*-s,[&](float u,float v){const Vec3 p=lid(0,u);return Vec3(p.x,lerpf(p.y-.0058f,g+.555f,v),p.z);});
        stitches(c,34,seam,[&](float t){return lid(.86f,lerpf(.05f,.95f,t))+Y*.0004f;});
        const Seat tab{Vec3(s*.030f,g+.590f,-.0480f),flat};
        key(c,.0140f,.0040f,.0035f,.0030f,.0014f,steel,[&](float x,float y,float z){return Vec3(tab.o.x+x,tab.o.y+y,tab.o.z+z);},20);
    }
    // The pier under the arm rest. Forward of it the bridge is open to both sides.
    auto pier=[&](float u,float v){
        const float a=u*TWO_PI,t=v,w=lerpf(.0900f,.1010f,t),z0=lerpf(-.012f,.030f,t*t),z1=-.372f;
        return Vec3(w*spow(std::cos(a),.42f),g+lerpf(.222f,.514f,t),lerpf(z0,z1,.5f)+.5f*(z0-z1)*spow(std::sin(a),.42f));
    };
    sheet(c,72,10,cloud,-Z,[&](float u,float v){return pier(u+.25f,v);});
    sheet(c,72,2,coal,-Z,[&](float u,float v){const Vec3 p=pier(u+.25f,.10f*v);return Vec3(p.x*1.012f,p.y,(p.z+.18f)*1.010f-.18f);});
    for(float s:{-1.f,1.f}) stitches(c,40,seam,[&](float t){return pier(s>0?.010f:.490f,lerpf(.16f,.97f,t))+X*(s*.0006f);});
    // Tray on the flat floor under the bridge.
    {
        const Seat low{Vec3(0,g+.226f,.228f),Quat::rotX(HALF_PI)};
        lid(c,72,mat,.0900f,.1990f,.0240f,.0040f,low);
        frame(c,84,.0960f,.2050f,.0300f,.0065f,.0165f,ash,low);
        for(int i=-11;i<=11;++i) tube(c,1,5,.0015f,coal,[&](float t){return low(.0800f*(2*t-1),i*.0165f,.0045f);});
        // Two sockets and a twelve volt plug in the foot of the pier.
        const Seat wall{Vec3(0,g+.330f,.0075f),flat};
        auto on=[&](float x,float y,float z){return Vec3(wall.o.x+x,wall.o.y+y,wall.o.z+.008f*(y+.03f)+z);};
        key(c,.0420f,.0160f,.0070f,.0040f,.0020f,piano,on,32);
        for(int i=-1;i<=1;++i) key(c,.0075f,.0026f,.0020f,.0046f,.0004f,i?ink:steel,[&](float x,float y,float z){return on(x+i*.0240f,y,z);},16);
    }
    // For the bench: a slot of air, a strip of glass with two numbers, two sockets.
    {
        auto back=[&](float x,float y,float z){return Vec3(x,g+.440f+y,-.3725f-z);};
        key(c,.0780f,.0620f,.0130f,.0050f,.0028f,coal,back,44);
        well(c,.0660f,.0130f,.0060f,.0012f,ink,ink,[&](float x,float y,float z){return back(x,y+.0370f,z+.0062f);},36);
        frame(c,48,.0660f,.0130f,.0060f,.0014f,.0072f,steel,[&](float x,float y,float z){return back(x,y+.0370f,z);});
        for(int i=-8;i<=8;++i) addBox(c,back(i*.0074f,.0370f,.0055f),{.0007f,.0120f,.0020f},flat,ash);
        addBox(c,back(0,.0370f,.0066f),{.0650f,.0010f,.0022f},flat,ash);
        key(c,.0660f,.0165f,.0050f,.0066f,.0012f,piano,[&](float x,float y,float z){return back(x,y,z);},36);
        write(b,[&](float x,float y,float z){return back(x,y,z+.0062f);},-.0330f,0,"21.0",.0100f,aqua);
        write(b,[&](float x,float y,float z){return back(x,y,z+.0062f);}, .0330f,0,"21.5",.0100f,aqua);
        for(float s:{-1.f,1.f}) key(c,.0085f,.0030f,.0024f,.0062f,.0006f,steel,[&](float x,float y,float z){return back(x+s*.0200f,y-.0400f,z);},18);
    }
    // The selector, in the frame of its own gate; CarPlay moves it.
    Mesh& t=m.lever;
    auto knob=[&](float x,float y,float z){return rotate(isle.q,Vec3(x,y,-z));};
    band(t,40,8,ash,.0125f,.0175f,.0070f,[&](float v){
        const float a=std::min(1.f,v/.72f)*HALF_PI;
        return Vec3(-.0118f+.0118f*std::sin(a),.0125f+.0055f*std::cos(a)-(v>.72f?.0160f*(v-.72f)/.28f:0),0);
    },knob);
    band(t,40,3,steel,.0128f,.0178f,.0073f,[&](float v){return Vec3(.0009f*std::sin(PI*v),.0068f-.0022f*v,0);},knob);
    for(int i=-2;i<=2;++i) addBox(t,knob(0,i*.0034f,.0177f),{.0070f,.0005f,.0006f},isle.q,coal);
    m.live.leverAt=isle(-.0290f,0,.0040f);
    const Vec3 step=rotate(isle.q,Y);
    for(int i=0;i<12;++i) m.live.leverSlot[i]=step*(i==0?.0095f:i==1?0.f:-.0095f);
}

// ---- seats ------------------------------------------------------------------------------
void frontSeat(Mesh& c,Vec3 hip,float s) {
    static const float width[]={.204f,.219f,.230f,.236f,.238f,.236f,.225f,.187f,.150f,.144f,.110f};
    auto spine=[](float v){return -.098f-.168f*v+.019f*bell((v-.25f)*5.f)+.052f*smooth((v-.69f)*4.6f)-.012f*smooth((v-.93f)*14);};
    auto back=[&](float x,float v) {
        const float k=std::fabs(x);
        const float wing=smooth((k-.56f)/.30f)*(1-smooth((v-.50f)/.17f));
        return hip+Vec3(x*graph(width,v),-.055f+.785f*v-.040f*sq(sq(x))*smooth((v-.84f)/.16f),
                        spine(v)+.056f*wing-.042f*std::pow(k,7.f)-.012f*(1-sq(x))*smooth((v-.55f)*4)*smooth((.74f-v)*8));
    };
    auto shell=[&](float x,float v) {
        const Vec3 p=back(x,v);
        const float t=lerpf(.082f,.050f,smooth(v*1.25f))+.034f*smooth((v-.69f)*4.6f);
        return Vec3(hip.x+(p.x-hip.x)*.985f,p.y,hip.z+spine(v)-t+.026f*x*x);
    };
    auto pan=[&](float x,float v) {
        const float k=std::fabs(x),wing=smooth((k-.58f)/.30f);
        return hip+Vec3(x*(.206f+.020f*std::sin(PI*std::min(1.f,v*1.1f))-.020f*smooth((v-.84f)/.16f)),
                        -.076f+.050f*v+.044f*wing*(1-.45f*v)-.060f*std::pow(std::max(0.f,v),11.f)-.030f*std::pow(k,8.f),
                        -.122f+.497f*v-.034f*x*x*v);
    };
    auto quilt=[&](auto surface,int n,float v0,float v1,Vec3 out,Vec3 color) {
        for(int i=0;i<n;++i) puff(c,16,9,color,out,.0072f,.021f,[&](float u,float v){
            return surface(lerpf(-.60f,.60f,u),lerpf(v0,v1,(i+v)/n));
        });
        for(float e:{-1.f,1.f}) puff(c,10,int(34*(v1-v0)/.55f)+8,cloud,out,.0085f,.024f,[&](float u,float v){
            return surface(e*lerpf(.60f,1.f,u),lerpf(v0-.05f,v1+.01f,v));
        });
        for(float e:{-1.f,1.f}) {
            tube(c,40,5,.0016f,seam,[&](float t){return surface(e*.60f,lerpf(v0,v1,t))-out*.0052f;});
            stitches(c,int(170*(v1-v0)),seam,[&](float t){return surface(e*.645f,lerpf(v0,v1,t))-out*.0012f;});
        }
    };
    quilt(back,8,.055f,.600f,Z,airy);
    // The two cushions meet in the fold behind the hips.
    sheet(c,20,4,cloud,Z,[&](float u,float v){return back(.62f*(2*u-1),lerpf(-.060f,.057f,v))-Z*.0055f;});
    sheet(c,20,4,cloud,Y,[&](float u,float v){return pan(.62f*(2*u-1),lerpf(-.030f,.062f,v))-Y*.0055f;});
    quilt(pan,6,.060f,.930f,Y,airy);
    // Yoke and head rest grow out of the back in one piece.
    puff(c,30,12,cloud,Z,.0070f,.024f,[&](float u,float v){return back(2*u-1,lerpf(.600f,.765f,v));});
    puff(c,30,26,cloud,Z,.0070f,.030f,[&](float u,float v){return back(2*u-1,lerpf(.765f,1.f,v));});
    tube(c,34,5,.0013f,seam,[&](float t){return back(lerpf(-.965f,.965f,t),.600f)-Z*.0050f;});
    tube(c,34,5,.0013f,seam,[&](float t){return back(lerpf(-.965f,.965f,t),.765f)-Z*.0050f;});
    puff(c,30,4,cloud,Y,.0050f,.014f,[&](float u,float v){return pan(2*u-1,lerpf(.930f,1.f,v));});
    // Edges, and the thin shell with its bright rim.
    for(float e:{-1.f,1.f}) {
        sheet(c,8,56,cloud,X*e,[&](float u,float v){
            // Square to the outline, which turns level at the top of the head rest.
            const Vec3 run=back(e,std::min(1.f,v+.012f))-back(e,std::max(0.f,v-.012f));
            const Vec3 in=normalizeSafe(Vec3(-e*std::fabs(run.y),run.x*e,0),X*-e);
            return tuck(back(e,v),in*.0140f-Z*.0040f,in*.0020f-Z*.0105f,shell(e,v)+Z*.010f,X*(e*.0050f*(1-smooth((v-.92f)/.08f))),u);
        });
        sheet(c,2,48,shellTone,X*e,[&](float u,float v){return shell(e,v)+Z*(.010f*(1-u))+X*(e*(.0030f-.0030f*u));});
        tube(c,48,6,.0016f,steel,[&](float t){return shell(e,t)+Vec3(e*.0026f,0,.0100f);});
        sheet(c,44,8,cloud,X*e,[&](float u,float v){
            const Vec3 p=pan(e,u);
            return tuck(p,Vec3(-e*.0125f,-.0040f,0),Vec3(-e*.0020f,-.0105f,0),Vec3(p.x,hip.y-.1300f,p.z),X*(e*.0050f*(1-smooth((u-.92f)/.08f))),v);
        });
    }
    sheet(c,28,8,cloud,Y,[&](float u,float v){
        const float x=2*u-1;
        return tuck(back(x,1),Vec3(0,-.0125f,-.0040f),Vec3(0,-.0020f,-.0105f),shell(x,1),Y*(.007f*(1-sq(sq(sq(x))))),v);
    });
    sheet(c,28,8,cloud,Z,[&](float u,float v){
        const float x=2*u-1,k=1-sq(sq(sq(x)));
        const Vec3 p=pan(x,1);
        return tuck(p,Vec3(0,-.0040f,-.0125f),Vec3(0,-.0105f,-.0020f),Vec3(p.x,hip.y-.1300f,p.z-.020f*k),Z*(.009f*k),v);
    });
    sheet(c,30,46,shellTone,-Z,[&](float u,float v){return shell(2*u-1,v)-Z*(.0050f*std::sqrt(std::max(0.f,std::sin(PI*u))));});
    sheet(c,28,2,coal,-Y,[&](float u,float v){return lerp(back(2*u-1,0),shell(2*u-1,0),v);});
    // Inside of the shell, for the seam round the head rest.
    sheet(c,18,12,cloud,Z,[&](float u,float v){return shell(2*u-1,lerpf(.600f,1.f,v))+Z*.0040f;});
    // On the back of it: a pocket held by a bright bar, a grip under the head rest.
    auto pocket=[&](float u,float v){
        const float x=.70f*(2*u-1);
        return shell(x,lerpf(.13f,.415f,v))-Z*(.0050f+.0170f*std::pow(std::max(0.f,std::sin(PI*u)),.45f)*smooth(v*4));
    };
    sheet(c,26,12,night,-Z,pocket);
    tube(c,26,7,.0030f,steel,[&](float t){return pocket(t,1);});
    sheet(c,26,1,ink,Y,[&](float u,float v){return lerp(pocket(u,1),shell(.70f*(2*u-1),.415f)-Z*.004f,v);});
    {
        const Vec3 p=shell(0,.715f)-Z*.0050f;
        auto on=[&](float x,float y,float z){return p+Vec3(-x,y,-z-.21f*y);};
        well(c,.0560f,.0110f,.0100f,-.0004f,ink,ink,on,32);
        frame(c,40,.0560f,.0110f,.0100f,.0022f,.0030f,ash,on);
    }
    // Pan of the seat: a hard valance with the controls outside, runners on the floor.
    for(float e:{-1.f,1.f}) {
        const float x=hip.x+e*.2060f;
        sheet(c,24,4,shellTone,X*e,[&](float u,float v){
            const float z=hip.z+lerpf(-.175f,.345f,u);
            return Vec3(x+e*(.0130f*std::sin(PI*v)-.026f*smooth((u-.70f)/.30f)),hip.y+lerpf(-.1200f,-.1780f+.020f*sq(2*u-1),v),z);
        });
        sheet(c,24,2,shellTone,Y,[&](float u,float v){return Vec3(x-e*(.040f*v+.026f*smooth((u-.70f)/.30f)),hip.y-.1200f,hip.z+lerpf(-.175f,.345f,u));});
        pad(c,{hip.x+e*.1560f,hip.y-.2130f,hip.z+.070f},{.0150f,.0120f,.2650f},.005f,steel);
        for(float z:{-.120f,.255f}) pad(c,{hip.x+e*.1560f,hip.y-.1850f,hip.z+z},{.0120f,.0300f,.0220f},.007f,coal);
    }
    sheet(c,20,4,shellTone,Z,[&](float u,float v){return Vec3(hip.x+.180f*(2*u-1),hip.y+lerpf(-.1200f,-.1580f,v),hip.z+.345f+.006f*std::sin(PI*v)*(1-sq(sq(2*u-1))));});
    sheet(c,20,4,shellTone,-Z,[&](float u,float v){return Vec3(hip.x+.206f*(2*u-1),hip.y+lerpf(-.0600f,-.1780f,v),hip.z-.175f-.008f*std::sin(PI*v));});
    sheet(c,4,8,coal,-Y,[&](float u,float v){return Vec3(hip.x+(.206f-.026f*smooth((v-.70f)/.30f))*(2*u-1),hip.y-.1570f,hip.z+lerpf(-.175f,.345f,v));});
    {
        auto on=[&](float x,float y,float z){return Vec3(hip.x+s*(.2190f+z),hip.y-.1480f+y,hip.z+.110f+x);};
        key(c,.0360f,.0060f,.0050f,.0050f,.0020f,steel,on,24);
        key(c,.0060f,.0170f,.0050f,.0050f,.0020f,steel,[&](float x,float y,float z){return on(x-.0560f,y+.006f,z);},20);
    }
    // Buckle beside the console.
    const Vec3 clip=hip+Vec3(-s*.2215f,-.030f,-.045f);
    const Quat lean=Quat::rotX(-.22f);
    pad(c,clip,{.0110f,.0520f,.0165f},.006f,coal,lean);
    pad(c,clip+rotate(lean,Y)*.0510f,{.0085f,.0040f,.0120f},.0025f,Vec3(.66f,.020f,.008f),lean);
}

void bench(Mesh& c,float g) {
    // Three places on one wide bench that rises at its ends over the wheel arches.
    auto ends=[](float x){return smooth((std::fabs(x)-.560f)/.080f);};
    auto cup=[](float x){const float t=(std::fabs(x)-.345f)/.215f;return 1-saturate(t*t);};
    auto seat=[&](float x,float v) {
        const float k=std::fabs(x);
        return Vec3(x,g+.452f-.030f*(1-v)*.9f-.017f*cup(x)*(1-.5f*v)+.012f*ends(x)-.058f*std::pow(std::max(0.f,v),11.f)-.014f*std::pow(k/.672f,14.f),
                    lerpf(-1.105f,-.585f,v)-.030f*sq(k/.66f)*v);
    };
    auto back=[&](float x,float v) {
        const float k=std::fabs(x);
        return Vec3(x,g+.405f+.575f*v-.030f*std::pow(k/.690f,6.f)*v,
                    -1.070f-.150f*v-.018f*cup(x)*std::sin(PI*std::min(1.f,v*1.05f))+.030f*ends(x)*(1-.6f*v)+.014f*bell((v-.25f)*5)-.030f*std::pow(std::max(0.f,v),12.f));
    };
    auto panels=[&](auto surface,Vec3 out,int n,float v0,float v1) {
        for(float e:{-1.f,1.f}) {
            for(int i=0;i<n;++i) puff(c,16,9,airy,out,.0072f,.021f,[&](float u,float v){
                return surface(e*lerpf(.135f,.545f,u),lerpf(v0,v1,(i+v)/n));
            });
            puff(c,8,26,cloud,out,.0080f,.024f,[&](float u,float v){return surface(e*lerpf(.545f,.678f,u),v);});
            puff(c,18,6,cloud,out,.0070f,.020f,[&](float u,float v){return surface(e*lerpf(.135f,.545f,u),lerpf(v1,1.f,v));});
            puff(c,18,4,cloud,out,.0070f,.016f,[&](float u,float v){return surface(e*lerpf(.135f,.545f,u),lerpf(0.f,v0,v));});
            for(float x:{.135f,.545f}) tube(c,30,5,.0016f,seam,[&](float t){return surface(e*x,t)-out*.0052f;});
        }
        puff(c,14,28,cloud,out,.0080f,.026f,[&](float u,float v){return surface(lerpf(-.135f,.135f,u),v);});
    };
    panels(seat,Y,6,.110f,.930f);
    panels(back,Z,7,.110f,.840f);
    // Riser, the ends and the top.
    sheet(c,44,8,cloud,Z,[&](float u,float v){
        const Vec3 p=seat(.678f*(2*u-1),1);
        return tuck(p,Vec3(0,-.0040f,-.0125f),Vec3(0,-.0105f,-.0020f),Vec3(p.x,g+.285f,p.z-.016f),Z*.010f,v);
    });
    sheet(c,44,3,coal,Z,[&](float u,float v){const Vec3 p=seat(.678f*(2*u-1),1);return Vec3(p.x,g+lerpf(.285f,.222f,v),p.z-.016f-.030f*v);});
    sheet(c,44,8,cloud,Y,[&](float u,float v){
        const Vec3 p=back(.678f*(2*u-1),1);
        return tuck(p,Vec3(0,-.0125f,-.0040f),Vec3(0,-.0020f,-.0105f),p+Vec3(0,-.0080f,-.0700f),Y*.0060f,v);
    });
    // The arm rest folds out of the middle: its outline, a strap, two rings.
    auto mid=[&](float x,float y,float z){return back(x,.50f+y)+Vec3(0,.26f,.965f)*(z-.0010f);};
    tube(c,72,5,.0022f,seam,[&](float t){const Vec3 p=corner(t,.108f,.108f,.022f);return mid(p.x,p.y*2.6f,.0008f);},false);
    puff(c,6,8,ash,Z,.0010f,.004f,[&](float u,float v){return mid(lerpf(-.014f,.014f,u),.262f-.085f*v,.0060f*std::sin(PI*saturate(v))+.002f);});
    // Low head rests with their stays, one a place.
    for(float x:{-.345f,0.f,.345f}) {
        const float w=x?.132f:.094f,h=x?.066f:.050f;
        const Vec3 o(x,g+.983f+h,-1.212f);
        const Quat q=Quat::rotX(-.12f);
        auto rest=[&](float u,float v){
            const float a=u*TWO_PI,b=(v-.5f)*PI,r=std::pow(std::max(0.f,std::cos(b)),.42f);
            return o+rotate(q,Vec3(w*r*spow(std::cos(a),.50f),h*spow(std::sin(b),.55f),.040f*r*spow(std::sin(a),.62f)));
        };
        sheet(c,44,20,cloud,Z,[&](float u,float v){return rest(u-.25f,v);});
        tube(c,48,5,.0015f,seam,[&](float t){
            const float a=t*TWO_PI;
            return o+rotate(q,Vec3((w-.022f)*spow(std::cos(a),.45f),(h-.018f)*spow(std::sin(a),.45f),.0375f));
        },false);
        for(float s:{-1.f,1.f}) addCyl(c,o+Vec3(s*w*.42f,-h-.030f,.004f),o+Vec3(s*w*.42f,-h+.012f,0),.0055f,steel,12);
    }
    for(float x:{-.200f,.200f}) for(float e:{-1.f,1.f}) {
        const Vec3 p=seat(x+e*.016f,.075f)+Vec3(0,.010f,.004f);
        pad(c,p,{.0095f,.0220f,.0130f},.005f,coal,Quat::rotX(.35f));
        pad(c,p+Vec3(0,.0210f,.0075f),{.0075f,.0035f,.0100f},.002f,Vec3(.66f,.020f,.008f),Quat::rotX(.35f));
    }
}

// ---- doors: the front ones swing with their panels, the rear ones belong to the body -----
void door(Mesh& p,float s,float g,bool front) {
    const Vec3 in=-X*s;
    const float zf=front?.712f:-.412f,zr=front?-.334f:-1.075f,zq=front?zr:-1.362f;
    auto at=[&](float x,float y,float z){return Vec3(s*x,g+y,z);};
    auto oakLine=[](float z){return .6900f+.052f*smooth((.46f-z)/.95f)+.022f*smooth((-.30f-z)/.80f);};
    auto thick=[](float z){return .0315f-.0060f*smooth((.40f-z)/.8f);};
    auto wall=[&](float z){return .687f+(front?.004f*smooth((z-.40f)/.3f):.0f);};
    // Lower part, dark, with the long pocket in it.
    sheet(p,40,8,night,in,[&](float u,float v){
        const float z=lerpf(zr,zf,u);
        return at(wall(z)+.006f-.008f*v,lerpf(.292f,.560f,v),z);
    });
    const float p0=front?-.245f:-.985f,p1=front?.335f:-.560f;
    auto pocket=[&](float u,float v){
        const float z=lerpf(p0,p1,u),swell=std::pow(std::max(0.f,std::sin(PI*u)),.28f);
        const Vec3 sec[]={{0,.318f,0},{.026f,.338f,0},{.036f,.385f,0},{.038f,.432f,0}};
        const Vec3 q=rail(sec,v);
        return at(wall(z)+.002f-(q.x+.004f)*swell,q.y,z);
    };
    sheet(p,40,12,ash,in,pocket);
    tube(p,40,6,.0030f,ash,[&](float t){return pocket(t,1);});
    sheet(p,40,1,ink,Y,[&](float u,float v){
        const Vec3 a=pocket(u,.97f);
        return lerp(a,at(wall(a.z)+.001f,.428f,a.z),v);
    });
    // Speaker at the front foot of the door, under a slotted cover.
    {
        const float zc=front?.500f:-.500f,a=front?.092f:.052f,h=front?.078f:.060f;
        auto on=[&](float x,float y,float z){return at(wall(zc)-.0010f-z,.418f+y,zc+x);};
        key(p,a,h,h*.72f,.0060f,.0040f,ash,on,56);
        frame(p,64,a+.0010f,h+.0010f,h*.72f,.0018f,.0046f,steel,on);
        for(int i=-8;i<=8;++i) {
            const float y=i*h*.108f,w=(a-.010f)*std::sqrt(std::max(0.f,1-std::pow(std::fabs(y)/(h-.004f),3.2f)));
            if(w>.004f) addBox(p,on(0,y,.0061f),{.0004f,.0016f,w},flat,ink);
        }
    }
    // Cloth between the arm rest and the wood.
    puff(p,34,12,linen,in,.0060f,.018f,[&](float u,float v){
        const float z=lerpf(zr+.004f,zf-.004f,u);
        return at(wall(z)-.001f+.004f*std::sin(PI*v),lerpf(.556f,oakLine(z)-thick(z)+.003f,v),z);
    });
    // Oak, the thin light over it, the hide above.
    auto wood=[&](float u,float v){
        const float z=lerpf(zr+.002f,zf-.002f,u),a=PI*lerpf(.04f,.96f,v);
        return at(wall(z)+.003f-.0165f*std::pow(std::sin(a),.62f),oakLine(z)-thick(z)*spow(std::cos(a),.8f),z);
    };
    sheet(p,48,14,oak,in,wood);
    tube(p,48,5,.0010f,steel,[&](float t){return wood(t,.20f)+in*.0002f;});
    // It moves with the door, so it is no lamp: a paint brighter than white.
    tube(p,48,6,.0022f,lineLight,[&](float t){const Vec3 q=wood(t,.97f);return q+in*.0040f+Y*.0018f;});
    for(float e:{0.f,1.f}) sheet(p,1,12,oak,Z*(2*e-1),[&](float u,float v){const Vec3 q=wood(e,v);return Vec3(lerpf(q.x,s*(wall(q.z)+.004f),u),q.y,q.z);});
    auto ledge=[&](float z){return along(paneLow,z);};
    // A dark board behind the joints of the panel: without it the street shone through them.
    sheet(p,40,2,ink,in,[&](float u,float v){const float z=lerpf(zq+.004f,zf-.003f,u);return at(wall(z)+.0095f,lerpf(.535f,ledge(z).y-.040f,v),z);});
    puff(p,40,14,front?night:night,in,.0065f,.020f,[&](float u,float v){
        const float z=lerpf(zq+.002f,zf-.002f,u);
        const float low=oakLine(z)+thick(z)+.0015f,top=ledge(z).y-.034f;
        return at(wall(z)-.002f-.006f*std::sin(PI*v)+(z<-1.08f?.0f:0.f),lerpf(low,top,v),z);
    });
    stitches(p,front?84:70,seam,[&](float t){const float z=lerpf(zq+.03f,zf-.02f,t);return at(wall(z)-.0040f,ledge(z).y-.047f,z);});
    // Padded ledge rolling over to the seal of the window.
    auto roll=[&](float u,float v){
        const float z=lerpf(zq,zf,u);
        const Vec3 e=ledge(z);
        const Vec3 sec[]={{wall(z)-.001f,e.y-.036f,0},{wall(z)-.0065f,e.y-.022f,0},{wall(z)+.002f,e.y-.0075f,0},{wall(z)+.030f,e.y-.0015f,0},{e.x-.012f,e.y+.0005f,0}};
        const Vec3 q=rail(sec,v);
        return at(q.x,q.y,z);
    };
    sheet(p,44,16,night,in+Y,roll);
    sheet(p,44,2,ink,Y+in,[&](float u,float v){const float z=lerpf(zq,zf,u);const Vec3 e=ledge(z);return at(e.x-.013f+.016f*v,e.y+.0005f+.004f*v,z);});
    // Arm rest that grows out of the cloth and lifts into a grip.
    const float a0=front?-.300f:-1.010f,a1=front?.330f:-.520f;
    auto spine=[&](float t){
        const float z=lerpf(a0,a1,t);
        return at(wall(z)-.034f+.034f*std::pow(std::fabs(2*t-1),7.f),.578f+.034f*smooth((t-.62f)/.38f),z);
    };
    auto arm=[&](float u,float v){
        const float a=v*TWO_PI,e=std::pow(std::max(0.f,1-std::pow(std::fabs(2*u-1),9.f)),.5f);
        const float w=lerpf(.050f,.034f,smooth((u-.55f)/.4f))*e,h=lerpf(.0270f,.0215f,u)*lerpf(.4f,1.f,e);
        return spine(u)+in*(w*spow(std::cos(a),.55f))+Y*(h*spow(std::sin(a),.60f));
    };
    sheet(p,44,28,cloud,in,[&](float u,float v){return arm(u,v+.5f);});
    stitches(p,50,seam,[&](float t){return arm(lerpf(.05f,.95f,t),.135f)+in*.0004f;});
    {
        // Switches on the sloping end, within reach of the fingers.
        const float t=front?.735f:.735f;
        const Vec3 o=arm(t,.25f),d=normalize(arm(t+.06f,.25f)-arm(t-.06f,.25f)),n=normalize(cross(cross(d,Y),d));
        const Vec3 r=normalize(cross(n,d));
        auto on=[&](float x,float y,float z){return o+r*x+d*y+n*(z+.0002f);};
        const float a=front?.0230f:.0140f,b=front?.0560f:.0260f;
        key(p,a,b,.0080f,.0032f,.0016f,piano,on,40);
        frame(p,48,a+.0006f,b+.0006f,.0086f,.0010f,.0026f,steel,on);
        for(int i=0;i<(front?(s<0?4:2):1);++i) {
            const float x=front?(i%2?.0110f:-.0110f):0,y=front?.0280f-(i/2)*.0330f:0;
            key(p,.0080f,.0120f,.0030f,.0072f,.0024f,ash,[&](float px,float py,float pz){return on(x+px,y+py,pz);},20);
            addBox(p,on(x,y+.004f,.0074f),{.0004f,.0004f,.0004f},flat,silver);
        }
        if(front && s<0) {
            for(int i=0;i<2;++i) key(p,.0070f,.0060f,.0028f,.0052f,.0014f,ash,[&](float px,float py,float pz){return on((i?.0110f:-.0110f)+px,-.0400f+py,pz);},18);
        }
    }
    // Release lever lying flush in the dark hide.
    {
        const float zc=front?.300f:-.560f,y=.5f*(oakLine(zc)+thick(zc)+ledge(zc).y-.034f)+.004f;
        auto on=[&](float x,float py,float z){return at(wall(zc)-.0090f-z,y+py-.05f*x,zc+x);};
        well(p,.0560f,.0205f,.0120f,-.0010f,ink,ink,on,44);
        frame(p,52,.0560f,.0205f,.0120f,.0020f,.0036f,coal,on);
        band(p,40,7,steel,.0440f,.0090f,.0080f,[&](float v){
            const float a=std::min(1.f,v*1.15f)*HALF_PI;
            return Vec3(-.0088f+.0088f*std::sin(a),.0022f+.0080f*std::cos(a),0);
        },[&](float x,float py,float z){return on(x+.004f,py,z+.0030f*(x+.04f)/.08f);});
    }
    if(front) {
        // The rest of the door: its ends and the bottom, seen when it is open.
        for(float e:{0.f,1.f}) sheet(p,3,12,coal,Z*(2*e-1),[&](float u,float v){
            const float z=e?zf:zr,y=lerpf(.292f,ledge(z).y-.010f,v);
            const float out=v<.12f?lerpf(.868f,.884f,v/.12f):lerpf(.884f,.800f,sq(saturate((v-.55f)/.45f)));
            // Never past the skin, which leans in towards the glass.
            return at(lerpf(wall(z)+.002f,std::min(out,flank(y)-.014f-.034f*smooth((y-.82f)*7)),u),y,z+(e?.0006f:-.0006f));
        });
        sheet(p,16,2,coal,-Y,[&](float u,float v){const float z=lerpf(zr,zf,u);return at(lerpf(wall(z)+.006f,.868f,v),.292f,z);});
        // The corner in front of the window, with a small speaker behind slots.
        auto sail=[&](float u,float v){
            const float z=lerpf(.470f,.690f,u);
            const float lo=ledge(z).y-.004f,hi=std::min(along(paneTop,z).y+.010f,1.030f);
            return at(lerpf(.728f,.722f,v)-.010f*u,lerpf(lo,std::max(lo+.004f,hi*(1-smooth((z-.560f)/.13f))+lo*smooth((z-.560f)/.13f)),v),z);
        };
        sheet(p,12,6,night,in,[&](float u,float v){return sail(u,v);});
        sheet(p,8,4,ink,-in,[&](float u,float v){return sail(u,v)-in*.0025f;});
    }
}

// ---- floor, walls, pillars, roof ------------------------------------------------------------
void cell(CarBody::CityModel& m,float g) {
    Mesh& c=m.cabin;
    auto at=[&](float x,float y,float z){return Vec3(x,g+y,z);};
    // One flat floor from the pedals to the bench, no tunnel. Toe board and bulkhead.
    sheet(c,28,30,carpet,Y,[&](float u,float v){return at(.705f*(2*u-1),.222f,lerpf(-1.12f,.560f,v));});
    const Vec3 toe[]={{0,.222f,.560f},{0,.232f,.640f},{0,.300f,.735f},{0,.420f,.800f},{0,.600f,.832f},{0,.800f,.842f},{0,.952f,.846f}};
    sheet(c,28,26,carpet,-Z,[&](float u,float v){const Vec3 p=rail(toe,v);return at(.715f*(2*u-1),p.y,p.z-.10f*std::pow(std::fabs(2*u-1),6.f)*smooth((p.y-.6f)*4));});
    for(float s:{-1.f,1.f}) {
        const Vec3 in=-X*s;
        // Sills with a ribbed bright tread; the wall beside the feet; the door jambs.
        const Vec3 rise[]={{.700f,.222f,0},{.706f,.262f,0},{.722f,.284f,0},{.790f,.287f,0},{.878f,.284f,0}};
        sheet(c,24,16,night,Y+in,[&](float u,float v){const Vec3 p=rail(rise,v);return at(s*p.x,p.y,lerpf(-.42f,.760f,u));});
        for(int k=0;k<2;++k) {
            const float zc=k?-.120f:.330f;
            auto on=[&](float x,float y,float z){return at(s*(.805f)+y,.2868f+z,zc+x);};
            key(c,.2100f,.0260f,.0080f,.0024f,.0014f,steel,on,36);
            for(int i=-2;i<=2;++i) addBox(c,on(0,i*.0085f,.0024f),{.0011f,.0003f,.1960f},flat,coal);
        }
        sheet(c,8,12,carpet,in,[&](float u,float v){return at(s*(.704f-.010f*v),lerpf(.225f,.640f,v),lerpf(.420f,.830f,u));});
        sheet(c,8,10,coal,-Z,[&](float u,float v){const float y=lerpf(.270f,.975f,v);return at(s*lerpf(.690f-.030f*smooth((y-.56f)*8),flank(y)-.014f-.034f*smooth((y-.82f)*7),u),y,.742f);});
        sheet(c,8,10,coal,Z,[&](float u,float v){const float y=lerpf(.270f,.975f,v);return at(s*lerpf(.698f,flank(y)-.014f,u),y,-.352f);});
        // Lower half of the middle post, between the two doors.
        sheet(c,8,18,night,in,[&](float u,float v){
            const float e=2*u-1;
            return at(s*(.690f+.012f*sq(e)),lerpf(.285f,.960f,v),-.376f+.040f*e);
        });
        // The upper half leans in to the roof between the two windows.
        const Vec3 f0(.752f,.962f,-.222f),f1(.634f,1.268f,-.318f),r0(.752f,.968f,-.392f),r1(.626f,1.277f,-.486f);
        auto post=[&](float u,float v){
            const Vec3 a=lerp(f0,f1,v),b=lerp(r0,r1,v);
            Vec3 p=lerp(a,b,u);
            p.x-=.024f*std::pow(std::max(0.f,std::sin(PI*u)),.42f)+.030f*sq(1-v)*std::sin(PI*u);
            return at(s*p.x,p.y,p.z);
        };
        sheet(c,18,20,ceiling,in,post);
        // The two halves meet; the lower one runs on behind the panel of the rear door; and the
        // glass between the post and the frame of the front window has a dark inside.
        sheet(c,12,3,night,in+Y,[&](float u,float v){
            const float e=1-2*u;
            return lerp(at(s*(.690f+.012f*sq(e)),.955f,-.376f+.040f*e),post(u,.025f),v);
        });
        const Vec3 near0[]={{.700f,.285f,-.410f},{.700f,.620f,-.410f},{.700f,.940f,-.410f},{.722f,.966f,-.400f},{.754f,.981f,-.389f}};
        const Vec3 deep0[]={{.714f,.285f,-.475f},{.714f,.620f,-.475f},{.714f,.940f,-.475f},{.738f,.972f,-.475f},{.772f,.9895f,-.475f}};
        sheet(c,2,20,night,in,[&](float u,float v){const Vec3 p=lerp(rail(near0,v),rail(deep0,v),u);return at(s*p.x,p.y,p.z);});
        sheet(c,4,6,coal,in,[&](float u,float v){
            const Vec3 f=lerp(Vec3(.763f,.966f,-.194f),Vec3(.638f,1.292f,-.304f),v),b=lerp(Vec3(.773f,.978f,-.392f),Vec3(.630f,1.304f,-.486f),v);
            const Vec3 p=lerp(f,b,u);
            return at(s*(p.x-.0045f),p.y,p.z);
        });
        // Sill under the rear door.
        const Vec3 kick[]={{.7020f,.221f,0},{.7025f,.262f,0},{.7040f,.312f,0}};
        sheet(c,12,4,night,in,[&](float u,float v){const Vec3 p=rail(kick,v);return at(s*p.x,p.y,lerpf(-1.120f,-.400f,u));});
        // Belt: guide on the post, webbing straight down beside the seat, tongue.
        {
            const Vec3 high=post(.5f,.46f),waist=at(s*.6870f,.955f,-.376f),foot=at(s*.6700f,.300f,-.352f);
            auto web=[&](float t){return t<.18f?lerp(high,waist,t/.18f):lerp(waist,foot,(t-.18f)/.82f);};
            const Vec3 lateral=Z*.0230f;
            const Vec3 o=web(0)+in*.0020f;
            pad(c,o,{.0070f,.0180f,.0320f},.006f,coal);
            pad(c,o+in*.0060f-Y*.0060f,{.0028f,.0030f,.0245f},.0015f,ink);
            for(float d:{-1.f,1.f}) sheet(c,1,30,ash,in*d,[&](float u,float v){return web(v)+lateral*(2*u-1)+in*(.0045f+.0006f*d);});
            const Vec3 k=web(.565f)+in*.0060f;
            pad(c,k+Y*.0060f,{.0042f,.0130f,.0285f},.0035f,coal);
            pad(c,k-Y*.0190f,{.0014f,.0170f,.0135f},.0010f,steel);
        }
        // Front pillar between the windscreen and the door glass.
        const Vec3 screenEdge[]={{.556f,.982f,.800f},{.583f,1.040f,.722f},{.577f,1.092f,.628f},{.562f,1.142f,.520f},{.549f,1.192f,.402f},{.536f,1.241f,.270f},{.522f,1.291f,.106f},{.512f,1.311f,.030f}};
        auto pillar=[&](float u,float v){
            const Vec3 a=rail(screenEdge,u),b=along(paneTop,lerpf(.640f,.024f,u))+Vec3(-.013f,-.006f,0);
            Vec3 p=lerp(a,b,v);
            const float swell=.015f*std::pow(std::max(0.f,std::sin(PI*v)),.55f);
            return at(s*(p.x-swell*.72f),p.y-swell*.30f,p.z-swell*.60f);
        };
        sheet(c,34,14,ceiling,in-Z,[&](float u,float v){return pillar(u,lerpf(.200f,1.f,v));});
        sheet(c,34,5,coal,in-Z,[&](float u,float v){return pillar(u,.206f*v);});
        sheet(c,10,4,ink,Z-in,[&](float u,float v){return pillar(.30f*u,v)-(in-Z)*.0025f;});
        for(int i=0;i<7;++i) {
            tube(c,4,5,.0016f,coal,[&](float t){return pillar(.090f+.016f*i,lerpf(.32f,.68f,t))+(in-Z)*.0004f;});
        }
        // From the front pillar's foot over the end of the dash to the door.
        sheet(c,12,8,night,Y+in,[&](float u,float v){
            const Vec3 a=lerp(Vec3(.556f,.980f,.800f),Vec3(.735f,.972f,.600f),u);
            const Vec3 b=lerp(Vec3(.560f,.972f,.690f),Vec3(.690f,.950f,.560f),u);
            const Vec3 p=lerp(a,b,v);
            return at(s*p.x,p.y+.003f*std::sin(PI*v),p.z);
        });
        // Rear pillar, from the last side window to the rear screen.
        const Vec3 tail[]={{.448f,1.088f,-1.812f},{.480f,1.118f,-1.735f},{.480f,1.180f,-1.580f},{.478f,1.214f,-1.488f},{.462f,1.234f,-1.436f}};
        const Vec3 last[]={{.708f,1.040f,-1.345f},{.690f,1.066f,-1.372f},{.660f,1.100f,-1.384f},{.638f,1.124f,-1.388f},{.622f,1.142f,-1.400f}};
        auto rearPost=[&](float u,float v){
            const Vec3 p=lerp(rail(last,v),rail(tail,v),u);
            const float w=.020f*std::sin(PI*u);
            return at(s*(p.x-w*.7f),p.y,p.z+w*.7f);
        };
        sheet(c,22,16,ceiling,in+Z,rearPost);
        // It runs on behind the lining above and beside the shelf below.
        sheet(c,22,2,ceiling,in+Z,[&](float u,float v){
            Vec3 p=rearPost(u,.985f);
            p.y=std::min(p.y+.045f*v,g+skin(p.x,p.z)-.006f);
            return p+Vec3(s*.003f,0,-.004f-.008f*v);
        });
        sheet(c,22,2,ceiling,in+Z,[&](float u,float v){return rearPost(u,.015f)+Vec3(s*(.003f+.004f*v),-.045f*v,-.003f);});
    }
    for(float s:{-1.f,1.f}) sheet(c,8,16,night,X*-s,[&](float u,float v){
        return at(s*lerpf(.6890f,.6720f,u),lerpf(.420f,.990f,v),lerpf(-1.070f,-1.105f-.150f*v,u));
    });
    // Scuttle: from the dark edge of the dash under the windscreen to the tub in front of it.
    sheet(c,40,3,ink,Y,[&](float u,float v){
        const float x=.722f*(2*u-1),a=std::fabs(x);
        return at(x,lerpf(.9535f,.9715f-1.25f*std::max(0.f,a-.640f),v),lerpf(cowl(std::min(a,dashEnd))+.050f,.985f,v));
    });
    // Shelf behind the bench, up to the rear screen, with two speakers and a brake light.
    auto shelf=[&](float u,float v){
        const float z=lerpf(-1.235f,-1.905f,v),x=2*u-1;
        const float w=lerpf(.716f,.470f,saturate((-1.330f-z)/.49f));
        const float side=lerpf(1.020f,1.094f,saturate((-1.330f-z)/.49f)),mid=lerpf(.982f,1.087f,smooth(v*.92f+.04f));
        return at(x*w,lerpf(mid,side,std::pow(std::fabs(x),7.f))-.060f*std::max(0.f,1-v*15),z);
    };
    sheet(c,40,20,night,Y,shelf);
    for(float s:{-1.f,1.f}) {
        auto on=[&](float x,float y,float z){return shelf(.5f+.5f*(s*.300f+x)/.60f,.36f+y/.67f)+Y*(z+.001f);};
        key(c,.0860f,.0520f,.0420f,.0030f,.0020f,ash,on,44);
        for(int i=-6;i<=6;++i) { const float y=i*.0074f,w=.078f*std::sqrt(std::max(0.f,1-std::pow(std::fabs(y)/.050f,3.f))); sheet(c,6,1,ink,Y,[&](float u,float v){return on(w*(2*u-1),y+.0022f*(v-.5f),.0033f);}); }
    }
    // Roof: the lining is a frame round one fixed pane.
    auto ring=[&](float u,float v){
        const float a=u*TWO_PI,ca=std::cos(a),sa=std::sin(a);
        const float x0=roofA*spow(ca,.36f),z0=roofMid+roofB*spow(sa,.36f);
        const float z1=-.703f+.741f*spow(sa,.20f),x1=(along(paneTop,z1).x-.013f)*spow(ca,.20f);
        const float x=lerpf(x0,x1,v),z=lerpf(z0,z1,v);
        return at(x,lining(x,z),z);
    };
    sheet(c,128,14,ceiling,-Y,ring);
    // The black edge of the pane and the reveal up to it.
    sheet(c,128,3,ceiling,Y*-1+X,[&](float u,float v){
        const Vec3 p=ring(u,0);
        const float k=1+.012f*(1-v);
        const float x=p.x*k,z=roofMid+(p.z-roofMid)*k;
        return Vec3(x,lerpf(g+skin(x,z)-.008f,p.y,v),z);
    });
    sheet(c,128,2,ink,-Y,[&](float u,float v){
        const Vec3 p=ring(u,0);
        const float k=1.012f-.055f*v,x=p.x*k,z=roofMid+(p.z-roofMid)*k;
        return Vec3(x,g+skin(x,z)-.0085f,z);
    });
    sheet(m.fixedGlass,16,20,Vec3(.060f,.095f,.105f),-Y,[&](float u,float v){
        const float x=.470f*(2*u-1),z=roofMid+.516f*(2*v-1);
        return at(x,skin(x,z)-.0070f,z);
    });
    // Header: up to the glass, two slim blinds, the lamps between them, the mirror.
    auto header=[&](float u,float v){
        const float x=.530f*(2*u-1);
        return at(x,lerpf(lining(x,.036f)-.001f,1.334f-.050f*sq(sq(x/.55f)),v),lerpf(.036f,.074f-.018f*sq(x/.5f),v));
    };
    // The part that lies on the glass is dark: it shows from outside.
    sheet(c,40,1,ceiling,-Z,[&](float u,float v){return header(u,.30f*v);});
    sheet(c,40,2,coal,-Z,[&](float u,float v){return header(u,lerpf(.30f,1.f,v));});
    for(float s:{-1.f,1.f}) {
        auto blind=[&](float x,float y,float z){return at(s*.330f+x,lining(s*.330f+x,-.014f+y)-.004f-z,-.014f+y);};
        key(c,.1680f,.0410f,.0120f,.0110f,.0055f,ceiling*.93f,blind,44);
        addCyl(c,blind(-s*.150f,.0360f,.0050f),blind(s*.150f,.0360f,.0050f),.0045f,ash,12);
        key(c,.0440f,.0160f,.0050f,.0124f,.0010f,ash,[&](float x,float y,float z){return blind(x,y-.006f,z);},28);
    }
    {
        auto on=[&](float x,float y,float z){return at(x,lining(x,-.012f+y)-.003f-z,-.012f+y);};
        key(c,.0900f,.0390f,.0180f,.0140f,.0075f,ceiling,on,48);
        for(float s:{-1.f,1.f}) {
            key(m.glow,.0175f,.0165f,.0080f,.0148f,.0010f,Vec3(.200f,.192f,.170f),[&](float x,float y,float z){return on(s*.0610f+x,y,z);},28);
            frame(c,32,.0185f,.0175f,.0088f,.0010f,.0154f,steel,[&](float x,float y,float z){return on(s*.0610f+x,y,z);});
        }
        for(int i=-1;i<=1;++i) key(c,.0090f,.0130f,.0030f,.0162f,.0014f,i?ash:coal,[&](float x,float y,float z){return on(i*.0205f+x,y,z);},20);
        const Vec3 foot=at(0,1.322f,.052f),head=at(0,1.262f,.018f);
        tube(c,8,10,.0080f,coal,[&](float t){return lerp(foot,head,t)+Vec3(0,0,-.006f*std::sin(PI*t));});
        pad(c,foot+Vec3(0,-.004f,.010f),{.030f,.020f,.026f},.012f,coal);
        const Seat glassy{head+Vec3(0,-.010f,-.010f),Quat::rotY(.22f)*Quat::rotX(-.05f)};
        key(c,.1220f,.0310f,.0220f,.0060f,.0040f,coal,glassy,56);
        band(c,56,3,coal,.1220f,.0310f,.0220f,[&](float v){return Vec3(-.0310f*sq(v),-.0040f-.0100f*v,0);},glassy);
        lid(m.metal,56,Vec3(.31f,.42f,.50f),.1180f,.0270f,.0190f,.0066f,glassy);
    }
    // Grab handles over three of the doors.
    for(int i=0;i<3;++i) {
        const float s=i==0?1.f:i==1?-1.f:1.f,zc=i==0?.030f:-.780f;
        auto on=[&](float t){
            const float z=zc+.088f*(2*t-1);
            const float x=along(paneTop,z).x-.040f;
            return at(s*(x-.030f*std::pow(std::max(0.f,std::sin(PI*t)),.35f)),lining(x,z)-.004f-.014f*std::pow(std::max(0.f,std::sin(PI*t)),.35f),z);
        };
        tube(c,26,10,.0068f,ceiling*.93f,on);
    }
    // Mats: a rubber edge, ribs across, a pad under the driver's heel.
    for(float x:{-.390f,.390f}) for(int row=0;row<2;++row) {
        const float zc=row?-.450f:.360f,b=row?.125f:.200f,a=row?.200f:.205f;
        const Seat on{at(x,.2235f,zc),Quat::rotX(HALF_PI)};
        key(c,a,b,.035f,.0060f,.0035f,mat,on,56);
        frame(c,64,a-.012f,b-.012f,.028f,.0030f,.0072f,ash,on);
        for(int i=0;i<int(b*52);++i) tube(c,1,5,.0018f,coal,[&](float t){return on((a-.030f)*(2*t-1),-b+.034f+i*(2*b-.068f)/(int(b*52)-1),.0068f);});
    }
}

void pedals(Mesh& c,const VehicleCabinLocal& cab) {
    for(int i=0;i<2;++i) {
        const bool gas=i==1;
        const Vec3 o=(gas?cab.pedalGas:cab.pedalBrake)+Vec3(0,gas?.060f:.072f,gas?.062f:.060f);
        const Quat q=Quat::rotX(gas?.52f:.40f);
        const Seat on{o,q};
        const float a=gas?.0250f:.0480f,b=gas?.0760f:.0330f;
        key(c,a,b,.0100f,.0060f,.0030f,steel,on,36);
        band(c,36,2,coal,a,b,.0100f,[&](float v){return Vec3(-.006f*v,-.004f-.006f*v,0);},on);
        for(int j=-(gas?4:1);j<=(gas?4:1);++j) key(c,a-.0085f,gas?.0042f:.0056f,.0030f,.0082f,.0018f,mat,[&](float x,float y,float z){return on(x,y+j*(gas?.0155f:.0190f),z);},20);
        if(gas) addCyl(c,on(0,-.074f,-.006f)-X*.022f,on(0,-.074f,-.006f)+X*.022f,.0075f,coal,14);
        else tube(c,10,10,.0085f,coal,[&](float t){return lerp(on(0,.010f,-.008f),o+Vec3(.012f,.240f,.120f),t)+Vec3(0,0,-.030f*std::sin(PI*t));});
    }
    const Seat rest{Vec3(cab.wheelHub.x-.265f,cab.hip.y-.150f,.655f),Quat::rotX(.62f)};
    key(c,.0360f,.1000f,.0140f,.0100f,.0040f,coal,rest,36);
    for(int j=-4;j<=4;++j) key(c,.0270f,.0050f,.0035f,.0122f,.0018f,mat,[&](float x,float y,float z){return rest(x,y+j*.0200f,z);},20);
}

void build(Design& d) {
    CarBody::CityModel& m=d.m;
    CabinLive& live=m.live;
    const float g=d.g;
    for(const auto& p:std::initializer_list<std::pair<Vec3,Cover>>{
            {night,Cover::Hide},{coal,Cover::Polymer},{ash,Cover::Polymer},{ink,Cover::Polymer},{mat,Cover::Polymer},
            {cloud,Cover::Hide},{airy,Cover::Perforated},{airy*.075f+night*.6f,Cover::Perforated},{seam,Cover::Cloth},{seam*1.7f,Cover::Cloth},
            {shellTone,Cover::Polymer},{linen,Cover::Cloth},{oak,Cover::Walnut},{carpet,Cover::Suede},{ceiling,Cover::Hide},
            {ceiling*.93f,Cover::Hide},{piano,Cover::Lacquer},{steel,Cover::Brushed},{silver,Cover::Polymer},{aglow,Cover::Polymer},{lineLight,Cover::Polymer}})
        live.covers.push_back({p.first,int(p.second)});
    cell(m,g);
    dashboard(m.cabin,m.glow,g);
    screen(m,g);
    steering(m.steering);
    column(m.cabin,d.cab);
    console(m,g);
    pedals(m.cabin,d.cab);
    bench(m.cabin,g);
    for(float s:{-1.f,1.f}) {
        frontSeat(m.cabin,Vec3(s*std::fabs(d.cab.hip.x),d.cab.hip.y,d.cab.hip.z),s);
        door(m.cabin,s,g,false);
        // A panel keeps its paint; what is trim on it gets its cover here.
        Mesh trim;
        door(trim,s,g,true);
        finishCabin(trim,d.kind,false,&live);
        Mesh& panel=m.panel[s<0?PanelDoorL:PanelDoorR];
        const uint32_t base=uint32_t(panel.verts.size());
        panel.verts.insert(panel.verts.end(),trim.verts.begin(),trim.verts.end());
        for(uint32_t i:trim.idx) panel.idx.push_back(i+base);
    }
}

// ---- outside: what the model leaves open ------------------------------------------------
// What a surface is made of follows from its colour: `carbon` is rough plastic, `smokedLens`
// dark gloss.
void outside(Design& d) {
    const float g=d.g;
    const bool close=d.close;
    const Vec3 rough=carbon,gloss=smokedLens;
    auto at=[&](float x,float y,float z){return Vec3(x,g+y,z);};
    Mesh &shell=d.m.shell,&nose=d.m.panel[PanelFrontBumper],&tail=d.m.panel[PanelRearBumper],&boot=d.m.panel[PanelTrunk];
    // An electric car needs no grille: one closed dark panel between the lamps, with a fold
    // across it, where the model had two holes beside a plate.
    grid(nose,close?28:12,close?12:6,gloss,Z,[&](float u,float v){
        const float x=.432f*(2*u-1),y=lerpf(.546f,.647f,v);
        return at(x,y,2.2545f-.36f*x*x-.0070f*(1-smooth((y-.570f)*50))-1.15f*std::max(0.f,y-.6165f));
    });
    for(float s:{-1.f,1.f}) {
        // Backs of the lamps.
        grid(shell,close?6:3,close?6:3,rough,Z,[&](float u,float v){
            const float x=lerpf(.53f,.885f,u),y=lerpf(.590f,.765f,v);
            return at(s*x,y,2.02f-.85f*(x-.62f)-.50f*(y-.66f)-1.25f*std::max(0.f,y-.715f)-.036f);
        });
        // Behind the shut lines of the rear door.
        grid(shell,close?12:6,close?12:6,rough,X*s,[&](float u,float v){
            const float y=lerpf(.262f,.955f,v),h=y-.35f;
            const float end=std::max(-1.40f,-1.45f+std::sqrt(std::max(.0025f,.1936f-h*h))),z=lerpf(-.190f,end,u);
            return at(s*(flank(y)-.022f+.050f*smooth((-.80f-z)/.35f)*(1-.5f*smooth((y-.75f)*4))),y,z);
        });
    }
    for(float s:{-1.f,1.f}) grid(shell,1,close?12:6,rough,X*s,[&](float u,float v){
        const float y=lerpf(.262f,.930f,v);
        return at(s*(flank(y)-.024f-.030f*smooth((y-.80f)*7)),y,lerpf(.700f,.940f,u));
    });
    // The last centimetres of both shut lines, up to the glass.
    for(float s:{-1.f,1.f}) {
        grid(shell,1,1,rough,X*s,[&](float u,float v){const float y=lerpf(.935f,.972f,v);return at(s*(1.722f-y),y,lerpf(-.310f,-.240f,u));});
        grid(shell,1,1,rough,X*s,[&](float u,float v){const float y=lerpf(.945f,1.024f,v);return at(s*(1.740f-y),y,lerpf(-1.440f,-1.290f,u));});
    }
    if(!close) grid(shell,1,2,rough,Y+Z,[&](float u,float v){
        return v<.75f?at(.70f*(2*u-1),lerpf(.420f,.985f,v*2),lerpf(-1.150f,-1.260f,v*2)):at(.52f*(2*u-1),1.060f,-1.860f);
    });
    // The tub under the bonnet; its front edge turns down behind the nose.
    grid(shell,close?20:10,close?17:9,rough,Y,[&](float u,float v){
        static const float top[]={1.000f,.990f,.980f,.968f,.942f,.920f,.900f,.880f,.860f,.840f,.820f,.798f,.774f,.748f};
        const float z=v<.88f?lerpf(.970f,2.066f,v/.88f):2.066f,run=clampf((z-1.02f)/1.04f,0.f,1.f);
        const float edge=.640f+.110f*smooth((z-1.34f)/.16f)-.300f*std::pow(clampf((z-1.70f)/.36f,0.f,1.f),1.5f),x=(edge+.085f)*(2*u-1);
        const float drop=v<.88f?0.f:.150f*(v-.88f)/.12f;
        return at(x,graph(top,run)-.030f-1.25f*std::max(0.f,std::fabs(x)-edge)-drop,z);
    });
    // Gloss posts between the front and the rear side glass.
    for(float s:{-1.f,1.f}) grid(shell,close?4:2,close?6:3,gloss,X*s,[&](float u,float v){
        const Vec3 f=lerp(Vec3(.763f,.972f,-.206f),Vec3(.638f,1.292f,-.312f),v),b=lerp(Vec3(.773f,.978f,-.392f),Vec3(.630f,1.304f,-.486f),v);
        const Vec3 p=lerp(f,b,u);
        return at(s*(p.x+.0040f*std::sin(PI*u)+.006f*std::sin(PI*v)),p.y,p.z);
    });
    // The tail: the pit above the diffuser gets a face, the round hole in the lid a plain cap.
    grid(tail,close?32:16,close?14:7,rough,-Z,[&](float u,float v){
        const float x=.800f*(2*u-1),k=std::fabs(x),y=lerpf(.188f,.478f,v);
        const float high=-2.293f+.49f*std::pow(std::max(0.f,k-.10f),3.f),low=-2.276f+.44f*std::min(k,.62f)*std::min(k,.62f);
        return at(x,y,lerpf(low,high,smooth((y-.322f)*40))+.110f*smooth((k-.690f)*9));
    });
    grid(tail,16,1,rough,-Y,[&](float u,float v){
        const float x=.800f*(2*u-1),k=std::fabs(x);
        return at(x,.190f,lerpf(-2.276f+.44f*std::min(k,.62f)*std::min(k,.62f)+.110f*smooth((k-.690f)*9),-1.800f,v));
    });
    disc(boot,at(0,.941f,-2.3068f),normalize(Vec3(0,.12f,-1)),.0430f,gloss,close?28:12);
    // One crooked normal in the skin of each door drew a smudge on the paint.
    for(int i:{PanelDoorL,PanelDoorR}) for(auto& v:d.m.panel[i].verts)
        if(std::fabs(v.pos.x)>.88f && std::fabs(v.pos.y-g-.483f)<.010f && std::fabs(v.pos.z-.632f)<.010f && std::fabs(v.nrm.z)>.3f)
            v.nrm=normalize(Vec3(v.pos.x<0?-.995f:.995f,-.090f,-.006f));
    // The glass of the mirrors lay half inside their housings.
    for(int i:{PanelMirrorL,PanelMirrorR}) {
        // It also faced away from the car, dead flat: one colour from rim to rim. A wide angle
        // glass turned to the driver shows the road behind, darker below and the sky above.
        const float s=i==PanelMirrorL?-1.f:1.f;
        const Vec3 middle(s*.873f,g+.998f,0),aim=s<0?Vec3(.400f,.060f,-.910f):Vec3(-.565f,.046f,-.820f);
        for(auto& v:d.m.panel[i].verts) if(v.col.z>.5f && v.col.x<.5f) {
            v.pos.z-=.007f;
            v.nrm=normalize(aim+Vec3((v.pos.x-middle.x)*1.3f,(v.pos.y-middle.y)*3.6f,0));
        }
    }
}
} // namespace evCab

template<> struct OwnCabin<CarKind::EV> {
    static constexpr Own kind = Own::Whole;
    static void build(Design& d) { evCab::build(d); }
    static void body(Design& d) { evCab::outside(d); }
};
