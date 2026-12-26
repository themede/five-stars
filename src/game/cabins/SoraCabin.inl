// Sora: the cabin, after Honda NSX, 1990. Model assets/cars/sora.glb.
//
// Everything here is modelled by hand. One padded roll makes the car: it leaves the
// arm rest of the door, runs round the driver under the instruments and falls along
// the edge of the console down to the tunnel; band() is that line, and the dash, the
// console and the doors are hung on it. Heights are above the ROAD: the parts are put
// together in meshes of their own and lowered to the body in one go (join()).
namespace soraCab {
using L=CabinLive;

// ---- materials ---------------------------------------------------------------------
const Vec3 hide(.046f,.046f,.049f), soft(.040f,.041f,.045f), holes(.054f,.054f,.057f);
const Vec3 hard(.027f,.028f,.031f), satin(.018f,.019f,.022f), hollow(.0045f,.005f,.006f);
const Vec3 glassy(.007f,.008f,.010f), carpet(.031f,.032f,.035f), liner(.066f,.067f,.070f);
const Vec3 thread(.105f,.105f,.110f), welt(.015f,.015f,.017f), grip(.036f,.036f,.039f);
const Vec3 steel(.47f,.51f,.57f), gunmetal(.115f,.120f,.130f), latch(.50f,.018f,.011f);
const Vec3 webbing(.022f,.023f,.026f), keys(.034f,.035f,.039f), pads(.020f,.021f,.023f);
// Print and light.
const Vec3 white(.88f,.91f,.86f), dim(.42f,.45f,.44f), face(.0055f,.006f,.007f);
const Vec3 mint(.36f,.95f,.66f), needleRed(1.f,.115f,.018f), warm(1.f,.44f,.10f);
struct Stuff { Vec3 color; Cover cover; };
void tag(Mesh& m) {
    static const Stuff stuff[]={{hide,Cover::Hide},{soft,Cover::Hide},{holes,Cover::Perforated},{hard,Cover::Polymer},
        {satin,Cover::Polymer},{hollow,Cover::Polymer},{glassy,Cover::Lacquer},{carpet,Cover::Cloth},{liner,Cover::Suede},
        {thread,Cover::Cloth},{welt,Cover::Hide},{grip,Cover::Hide},{steel,Cover::Brushed},{gunmetal,Cover::Brushed},
        {latch,Cover::Polymer},{webbing,Cover::Cloth},{keys,Cover::Polymer},{pads,Cover::Polymer}};
    for(auto& v:m.verts) {
        v.uv[0]=-float(Cover::Polymer); v.uv[1]=0;
        for(const auto& s:stuff) if(lengthSq(v.col-s.color)<1e-10f) v.uv[0]=-float(s.cover);
    }
}
void join(Mesh& to,const Mesh& from,float lower) {
    const uint32_t base=uint32_t(to.verts.size());
    for(auto v:from.verts) { v.pos.y+=lower; to.verts.push_back(v); }
    for(uint32_t i:from.idx) to.idx.push_back(base+i);
}

// ---- surfaces ----------------------------------------------------------------------
// A grid of points as a skin. The whole sheet is wound one way, towards `out` on the
// average, so it may curl; the shading comes from the shape, not from the triangles,
// and two sheets that meet smoothly look like one.
struct Grid {
    int w,h; bool ring;             // ring: the last column is followed by the first
    std::vector<Vec3> p;
    const Vec3& at(int i,int j) const { return p[j*w+i]; }
};
void skin(Mesh& m,const Grid& g,Vec3 color,Vec3 out,const Vec3* heart=nullptr,bool flat=false) {
    const uint32_t base=uint32_t(m.verts.size());
    auto slope=[](int i,int n,auto get) {
        const int last=n-1;
        if(n<3) return get(1)-get(0);
        if(i==0) { Vec3 a=get(1)*4.f-get(0)*3.f-get(2),b=get(1)-get(0); return dot(a,b)>.6f*length(a)*length(b)?a:b; }
        if(i==last) { Vec3 a=get(last)*3.f-get(last-1)*4.f+get(last-2),b=get(last)-get(last-1); return dot(a,b)>.6f*length(a)*length(b)?a:b; }
        return get(i+1)-get(i-1);
    };
    std::vector<Vec3> n(g.p.size());
    const int cols=g.ring?g.w:g.w-1;
    float side=0;
    for(int j=0;j+1<g.h;++j) for(int i=0;i<cols;++i) {
        const int k=(i+1)%g.w;
        const Vec3 f=cross(g.at(k,j+1)-g.at(i,j),g.at(i,j+1)-g.at(k,j));
        side+=dot(f,heart?(g.at(i,j)+g.at(k,j+1))*.5f-lerp(heart[0],heart[1],(j+.5f)/(g.h-1)):out);
        if(flat) for(int q:{j*g.w+i,j*g.w+k,(j+1)*g.w+i,(j+1)*g.w+k}) n[q]+=f;
    }
    const float turn=side<0?-1.f:1.f;
    for(int j=0;j<g.h;++j) for(int i=0;i<g.w;++i) if(!flat) {
        const Vec3 a=g.ring?g.at((i+1)%g.w,j)-g.at((i+g.w-1)%g.w,j):slope(i,g.w,[&](int k){return g.at(k,j);});
        const Vec3 b=slope(j,g.h,[&](int k){return g.at(i,k);});
        n[j*g.w+i]=cross(a,b);
    }
    for(int j=0;j<g.h;++j) for(int i=0;i<g.w;++i) {
        Vec3 q=n[j*g.w+i];
        // The tip of a closed end has no direction of its own.
        for(int k=1;lengthSq(q)<1e-20f && k<g.h;++k) {
            if(j+k<g.h) q=n[(j+k)*g.w+i];
            if(lengthSq(q)<1e-20f && j>=k) q=n[(j-k)*g.w+i];
        }
        SimpleVertex v{};
        v.pos=g.at(i,j); v.col=color; v.nrm=normalizeSafe(q*turn,normalizeSafe(out,Y));
        m.verts.push_back(v);
    }
    auto tri=[&](uint32_t a,uint32_t b,uint32_t c) {
        if(lengthSq(cross(g.p[b]-g.p[a],g.p[c]-g.p[a]))<1e-17f) return;
        if(turn<0) std::swap(b,c);
        for(uint32_t q:{a,b,c}) m.idx.push_back(base+q);
    };
    for(int j=0;j+1<g.h;++j) for(int i=0;i<cols;++i) {
        const uint32_t a=j*g.w+i,b=j*g.w+(i+1)%g.w,c=b+g.w,d=a+g.w;
        tri(a,b,d); tri(b,c,d);
    }
}
template<class F> void surf(Mesh& m,int nu,int nv,Vec3 out,Vec3 color,F f) {
    Grid g{nu+1,nv+1,false,{}};
    g.p.reserve(size_t(g.w)*g.h);
    for(int j=0;j<=nv;++j) for(int i=0;i<=nu;++i) g.p.push_back(f(float(i)/nu,float(j)/nv));
    skin(m,g,color,out);
}
// A smooth line through points, t from 0 to 1.
Vec3 spline(const std::vector<Vec3>& p,float t) {
    const int n=int(p.size())-1;
    const float s=clampf(t,0.f,1.f)*n;
    const int i=std::min(int(s),n-1);
    const float f=s-i;
    const Vec3 b=p[i],c=p[i+1],a=i?p[i-1]:b*2.f-c,d=i+2<=n?p[i+2]:c*2.f-b;
    return (b*2.f+(c-a)*f+(a*2.f-b*5.f+c*4.f-d)*(f*f)+(b*3.f-a-c*3.f+d)*(f*f*f))*.5f;
}
template<size_t N> float table(const float (&v)[N],float t) {
    const float s=clampf(t,0.f,1.f)*(N-1);
    const int i=std::min(int(s),int(N)-2);
    const float f=s-i,b=v[i],c=v[i+1],a=i?v[i-1]:2*b-c,d=i+2<int(N)?v[i+2]:2*c-b;
    return .5f*(2*b+(c-a)*f+(2*a-5*b+4*c-d)*f*f+(3*b-a-3*c+d)*f*f*f);
}
struct Two { float x,y; };
Two round(float a,float hx,float hy,float power=1.f) {
    auto shape=[&](float t){return std::copysign(std::pow(std::fabs(t),power),t);};
    return {hx*shape(std::cos(a)),hy*shape(std::sin(a))};
}
// Once round a rectangle with round corners at an even pace, for seams.
Two around(float hx,float hy,float r,float t) {
    const float a=2*(hx-r),b=2*(hy-r),c=HALF_PI*r,side[]={b,c,a,c,b,c,a,c};
    float s=(t-std::floor(t))*2*(a+b+2*c);
    int k=0;
    while(k<7 && s>side[k]) s-=side[k++];
    const float sx=k<2||k>6?1.f:-1.f,sy=k>0&&k<4?1.f:-1.f;       // the corner in charge
    if(k%2) { const float w=HALF_PI*(k/2)+s/r; return {sx*(hx-r)+r*std::cos(w),sy*(hy-r)+r*std::sin(w)}; }
    return k==0?Two{hx,-.5f*b+s}:k==2?Two{.5f*a-s,hy}:k==4?Two{-hx,.5f*b-s}:Two{-.5f*a+s,-hy};
}
// A closed section carried along a path; x of the section is level, y is `up`.
enum Ends { Open=0, First=1, Last=2, Both=3 };
template<class Path,class Section>
void tube(Mesh& m,int nt,int na,Vec3 up,Vec3 color,Path path,Section section,int ends=Both,bool dome=false) {
    Grid g{na,nt+1,true,{}};
    std::vector<Vec3> mid;
    for(int j=0;j<=nt;++j) {
        float t=float(j)/nt;
        if(dome) t=.5f-.5f*std::cos(PI*t);
        const Vec3 along=normalizeSafe(path(std::min(1.f,t+.004f))-path(std::max(0.f,t-.004f)),Z);
        const Vec3 side=normalizeSafe(cross(up,along),X),top=cross(along,side),c=path(t);
        mid.push_back(c);
        for(int i=0;i<na;++i) {
            const Two q=section(t,TWO_PI*i/na);
            g.p.push_back(c+side*q.x+top*q.y);
        }
    }
    // Wound outwards from the path itself, however it bends.
    const uint32_t before=uint32_t(m.idx.size());
    const Vec3 heart[2]={mid.front(),mid.back()};
    skin(m,g,color,Y,heart);
    if(nt>1) {
        const Vec3 a=g.at(0,nt/2),b=g.at(na/4,nt/2),c=g.at(0,nt/2+1);
        const Vec3 want=(a+b)*.5f-mid[nt/2];
        const Vec3 got=cross(b-a,c-a);
        // skin() guessed from a straight axis; put a wrong guess right.
        const Vec3 i0=m.verts[m.idx[before+6*na*(nt/2)]].nrm;
        if(dot(i0,a-mid[nt/2])<0 && std::fabs(dot(got,want))>0) {
            for(size_t k=before;k+2<m.idx.size();k+=3) std::swap(m.idx[k+1],m.idx[k+2]);
            for(size_t k=m.verts.size()-g.p.size();k<m.verts.size();++k) m.verts[k].nrm=m.verts[k].nrm*-1.f;
        }
    }
    for(int e=0;e<2;++e) if(ends&(e?Last:First)) {
        const int j=e?nt:0;
        Grid lid{na,2,true,{}};
        for(int i=0;i<na;++i) lid.p.push_back(g.at(i,j));
        for(int i=0;i<na;++i) lid.p.push_back(mid[j]);
        skin(m,lid,color,mid[j]-mid[e?nt-1:1],nullptr,true);
    }
}
// A soft body between two points: a superellipse that closes roundly at both ends.
void bolster(Mesh& m,Vec3 a,Vec3 b,Vec3 up,float hx,float hy,Vec3 color,float square=.55f,float blunt=5.f,int nt=18,int na=24) {
    tube(m,nt,na,up,color,[&](float t){return lerp(a,b,t);},[&](float t,float w) {
        const float k=std::pow(std::max(0.f,1.f-std::pow(std::fabs(2*t-1),blunt)),1.f/blunt);
        const Two q=round(w,hx,hy,square);
        return Two{q.x*k,q.y*k};
    },Open,true);
}
void rod(Mesh& m,Vec3 a,Vec3 b,float r,Vec3 color,int sides=14) { addCyl(m,a,b,r,color,sides); }
template<class F> void cord(Mesh& m,int n,float r,Vec3 color,F f,int sides=0) {
    if(!sides) sides=r<.0021f?4:6;
    tube(m,n,sides,Vec3(.13f,.97f,.21f),color,f,[&](float,float a){return round(a,r,r);},Both);
}
// Running stitch along a line: `count` stitches with gaps between them.
template<class F> void stitch(Mesh& m,int count,float r,F f,Vec3 color=thread) {
    for(int i=0;i<count;++i) {
        const Vec3 a=f((i+.12f)/count),b=f((i+.78f)/count);
        if(lengthSq(b-a)<1e-9f) continue;
        const Vec3 d=normalize(b-a),side=normalizeSafe(cross(d,Vec3(.13f,.97f,.21f)),X),top=cross(side,d);
        const uint32_t base=uint32_t(m.verts.size());
        for(int k=0;k<3;++k) for(Vec3 p:{a,b}) {
            SimpleVertex v{}; v.nrm=side*std::cos(TWO_PI*k/3)+top*std::sin(TWO_PI*k/3); v.pos=p+v.nrm*(r*1.25f); v.col=color;
            m.verts.push_back(v);
        }
        for(uint32_t k=0;k<3;++k) { const uint32_t p=base+2*k,q=base+2*((k+1)%3); for(uint32_t t:{p,p+1,q,q,p+1,q+1}) m.idx.push_back(t); }
    }
}

// ---- plates, keys, wells -----------------------------------------------------------
// A place on a surface: x to the right, y up, z towards the one who looks at it.
struct Spot {
    Vec3 p; Quat q=flat;
    Vec3 at(float x,float y,float z=0) const { return p+rotate(q,Vec3(x,y,-z)); }
    Vec3 n() const { return rotate(q,-Z); }
    Spot on(float x,float y,float z=0) const { return {at(x,y,z),q}; }
    Spot turned(Quat by) const { return {p,q*by}; }
};
std::vector<Two> outline(float hx,float hy,float r,int k=5) {
    r=std::min(r,.999f*std::min(hx,hy));
    std::vector<Two> o;
    for(int c=0;c<4;++c) for(int i=0;i<=k;++i) {
        const float a=HALF_PI*(c+float(i)/k);
        const float sx=c==0||c==3?1.f:-1.f,sy=c<2?1.f:-1.f;
        o.push_back({sx*(hx-r)+r*std::cos(a),sy*(hy-r)+r*std::sin(a)});
    }
    return o;
}
// From z0 up to z1 with a rolled edge `b`; `crown` lifts the middle.
void slab(Mesh& m,const Spot& s,float hx,float hy,float r,float z0,float z1,float b,Vec3 color,float crown=0,int k=0) {
    if(!k) k=r<.0045f?2:r<.0095f?3:5;
    const int turn=b<.0016f?2:3;
    Grid g{0,0,true,{}};
    auto row=[&](float inset,float z,float scale=1.f) {
        const auto o=outline(hx-inset,hy-inset,std::max(.0003f,r-inset),k);
        g.w=int(o.size()); ++g.h;
        for(auto q:o) g.p.push_back(s.at(q.x*scale,q.y*scale,z));
    };
    row(0,z0); row(0,z1-b);
    for(int i=1;i<=turn;++i) { const float a=HALF_PI*i/turn; row(b*(1-std::cos(a)),z1-b+b*std::sin(a)); }
    if(crown!=0) for(float t:{.8f,.55f,.28f}) row(b,z1+crown*(1-t*t),t);
    row(b,z1+crown,0);
    skin(m,g,color,s.n(),nullptr,true);
}
// The same, open in the middle: outer half sizes, the width of the rim, and how deep the hole goes.
void bezel(Mesh& m,const Spot& s,float hx,float hy,float r,float rim,float z0,float z1,float b,Vec3 color,float deep,Vec3 floor) {
    Grid g{0,0,true,{}},f{0,0,true,{}};
    auto row=[&](Grid& to,float inset,float z,float scale=1.f) {
        const auto o=outline(hx-inset,hy-inset,std::max(.0004f,r-inset),5);
        to.w=int(o.size()); ++to.h;
        for(auto q:o) to.p.push_back(s.at(q.x*scale,q.y*scale,z));
    };
    row(g,0,z0); row(g,0,z1-b); row(g,b*.3f,z1-b*.3f); row(g,b,z1);
    row(g,rim-b,z1); row(g,rim-b*.3f,z1-b*.3f); row(g,rim,z1-b);
    skin(m,g,color,s.n(),nullptr,true);
    // The well: walls look inwards, so they are wound the other way.
    Grid w{0,0,true,{}};
    row(w,rim,z1-b); row(w,rim,-deep);
    skin(m,w,floor,s.n(),nullptr,true);
    {   // walls of a well: their average normal is zero, set them by hand
        const size_t n=w.p.size();
        const size_t first=m.verts.size()-n;
        const Vec3 a=m.verts[first].pos,c=s.at(0,0,0);
        if(dot(m.verts[first].nrm,a-c)>0) {
            for(size_t i=m.idx.size();i>=3 && m.idx[i-3]>=first;i-=3) std::swap(m.idx[i-2],m.idx[i-1]);
            for(size_t i=first;i<m.verts.size();++i) m.verts[i].nrm=m.verts[i].nrm*-1.f;
        }
    }
    row(f,rim,-deep); row(f,rim,-deep,0);
    skin(m,f,floor,s.n(),nullptr,true);
}
void box(Mesh& m,const Spot& s,float x,float y,float z,Vec3 half,Vec3 color,Quat turn=flat) {
    addBox(m,s.at(x,y,z),half,s.q*turn,color);
}
void ring(Mesh& m,Vec3 p,Vec3 axis,float r,float wide,float thick,Vec3 color,int n=48) {
    const Vec3 u=normalizeSafe(cross(axis,Y),X);
    sweepArc(p,axis,u,cross(axis,u),r,0,TWO_PI,n,wide,thick,color,m);
}

// ---- print -------------------------------------------------------------------------
// A drawn alphabet for the dials and keys: lines on a field of 8 x 12, x then y.
const char* letter(char c) {
    switch(c) {
    case '0': case 'O': return "20 60 82 8a 6c 2c 0a 02 20";
    case '1': return "19 4c 40"; case '2': return "0a 2c 6c 8a 88 00 80";
    case '3': return "0b 2c 6c 8a 88 67 37|67 85 82 60 20 01"; case '4': return "60 6c 03 83";
    case '5': return "7c 1c 06 28 58 86 82 60 20 01"; case '6': return "7c 3b 06 02 20 60 82 85 67 27 05";
    case '7': return "0c 8c 30"; case '8': return "27 08 0a 2c 6c 8a 88 67 27 05 02 20 60 82 85 67";
    case '9': return "10 51 86 8a 6c 2c 0a 07 25 65 87"; case 'A': return "00 4c 80|14 74";
    case 'B': return "00 0c 5c 7b 78 57 07|57 85 82 60 00"; case 'C': return "8a 6c 2c 0a 02 20 60 82";
    case 'D': return "00 0c 5c 8a 82 50 00"; case 'E': return "80 00 0c 8c|06 66"; case 'F': return "00 0c 8c|06 66";
    case 'G': return "8a 6c 2c 0a 02 20 60 82 86 56"; case 'H': return "00 0c|80 8c|06 86"; case 'I': return "40 4c";
    case 'K': return "00 0c|8c 05|37 80"; case 'L': return "0c 00 80"; case 'M': return "00 0c 45 8c 80";
    case 'N': return "00 0c 80 8c"; case 'P': return "00 0c 6c 8a 87 65 05"; case 'R': return "00 0c 6c 8a 87 65 05|45 80";
    case 'S': return "8a 6c 2c 0a 08 26 66 84 82 60 20 02"; case 'T': return "0c 8c|4c 40"; case 'U': return "0c 02 20 60 82 8c";
    case 'V': return "0c 40 8c"; case 'W': return "0c 20 48 60 8c"; case 'X': return "00 8c|0c 80"; case 'Y': return "0c 46 8c|46 40";
    case 'k': return "00 0c|58 04|24 60"; case 'm': return "00 08|07 28 47 40|47 68 87 80"; case 'h': return "00 0c|07 38 67 60";
    case 'r': return "00 08|06 28 58"; case 'i': return "20 28|2a 2b"; case 'n': return "00 08|07 38 67 60"; case 'x': return "00 68|08 60";
    case '/': return "00 8c"; case '-': return "16 76"; case '.': return "40 41"; case '+': return "16 76|43 49"; case '*': return "4a 4c 6c 6a 4a";
    }
    return "";
}
void line(Mesh& m,Vec3 n,Vec3 a,Vec3 b,float w,Vec3 color,float over=.4f) {
    const Vec3 d=normalizeSafe(b-a,X),s=cross(n,d)*(.5f*w);
    a-=d*(w*over); b+=d*(w*over);
    const uint32_t base=uint32_t(m.verts.size());
    for(Vec3 p:{a-s,b-s,b+s,a+s}) { SimpleVertex v{}; v.pos=p; v.nrm=n; v.col=color; m.verts.push_back(v); }
    const bool good=dot(cross(m.verts[base+1].pos-m.verts[base].pos,m.verts[base+2].pos-m.verts[base].pos),n)>0;
    for(uint32_t i:{0u,1u,2u,0u,2u,3u}) m.idx.push_back(base+i);
    if(!good) { std::swap(m.idx[m.idx.size()-5],m.idx[m.idx.size()-4]); std::swap(m.idx[m.idx.size()-2],m.idx[m.idx.size()-1]); }
}
float wide(char c) { return c=='.'||c=='i'?.42f:c=='I'?.36f:c=='1'?.66f:c==' '?.6f:c>='a'&&c!='m'?.80f:1.f; }
// Centred at (x,y) of the spot, `h` the height of a capital in metres.
void print(Mesh& m,const Spot& s,float x,float y,float z,const char* text,float h,Vec3 color,float weight=.135f) {
    const float unit=h/12,gap=.36f*8;
    float w=-gap;
    for(const char* c=text;*c;++c) w+=8*wide(*c)+gap;
    float at=-.5f*w;
    auto value=[](char c){return float(c>='a'?c-'a'+10:c-'0');};
    for(const char* c=text;*c;++c) {
        const float mine=8*wide(*c),shift=at-(8-mine)*.5f*(*c>='a'&&*c!='m'?0.f:1.f);
        bool pen=false; Vec3 last;
        for(const char* k=letter(*c);*k;) {
            if(*k=='|') {pen=false;++k;continue;}
            if(*k==' ') {++k;continue;}
            const Vec3 p=s.at(x+(shift+value(k[0]))*unit,y+(value(k[1])-6)*unit,z);
            if(pen) line(m,s.n(),last,p,h*weight,color);
            last=p; pen=true; k+=2;
        }
        at+=mine+gap;
    }
}
void number(Mesh& m,const Spot& s,float x,float y,float z,int v,float h,Vec3 color,float weight=.135f) {
    print(m,s,x,y,z,std::to_string(v).c_str(),h,color,weight);
}

// ---- the outside, seen from within -------------------------------------------------
// Measured on the model: the edge of the windscreen, its pillar, the door glass, the roof.
Vec3 sill(float x) { return {x,.797f-.014f*sq(sq(x/.76f)),1.204f-.51f*x*x}; }
Vec3 header(float x) { return {x,1.186f-.030f*x*x,.398f-.39f*x*x}; }
float roofLine(float x,float z) { return 1.212f-.135f*x*x-.40f*sq(std::max(0.f,z-.10f))-.05f*sq(std::min(0.f,z+.10f)); }
float belt(float z) { return .853f-.0665f*z; }
Vec3 screenPost(float t) {      // from the dash to the header, the edge of the glass
    static const std::vector<Vec3> p={{.752f,.792f,.900f},{.722f,.835f,.830f},{.690f,.892f,.752f},{.654f,.950f,.664f},{.618f,1.006f,.578f},{.582f,1.062f,.494f},{.546f,1.118f,.404f},{.506f,1.172f,.312f}};
    return spline(p,t);
}
Vec3 doorPost(float t) {        // the same, the edge of the door
    static const std::vector<Vec3> p={{.752f,.800f,.800f},{.734f,.848f,.728f},{.706f,.904f,.652f},{.674f,.960f,.572f},{.642f,1.016f,.494f},{.607f,1.072f,.404f},{.566f,1.128f,.300f},{.528f,1.174f,.190f}};
    return spline(p,t);
}

// ---- the line everything hangs on --------------------------------------------------
const float lipBack=.482f;
float lipY(float x) { return .787f+.037f*smooth((std::fabs(x)-.47f)/.27f); }
float lipZ(float x) { return lipBack-.094f*std::pow(saturate((std::fabs(x)-.44f)/.29f),2.4f); }
// Console: height and depth of its face from the vents down to the arm rest.
Vec3 slope(float t) {
    static const std::vector<Vec3> p={{0,.698f,.486f},{0,.664f,.452f},{0,.616f,.406f},{0,.568f,.359f},{0,.522f,.309f},
                                      {0,.484f,.253f},{0,.459f,.189f},{0,.447f,.118f},{0,.443f,.040f},{0,.443f,-.040f},{0,.445f,-.120f}};
    return spline(p,t);
}
float slopeHalf(float z) { return .131f+.020f*smooth((z-.20f)/.22f); }
Spot slopeSpot(float t,float yaw=0) {
    const Vec3 up=normalize(slope(t-.01f)-slope(t+.01f));
    return {slope(t),quatFromBasis(X,up,cross(X,up))*Quat::rotY(yaw)};
}
Vec3 band(float side,float t) {
    static const std::vector<Vec3> p={{.728f,.668f,.372f},{.690f,.667f,.402f},{.620f,.664f,.440f},{.520f,.662f,.461f},{.400f,.661f,.466f},{.295f,.660f,.464f},
        {.222f,.650f,.450f},{.181f,.620f,.414f},{.165f,.576f,.366f},{.157f,.530f,.313f},{.149f,.489f,.252f},{.142f,.463f,.184f},{.139f,.451f,.112f},{.1385f,.447f,.030f},{.1385f,.447f,-.050f},{.1385f,.449f,-.130f}};
    Vec3 q=spline(p,t);
    q.x*=side;
    return q;
}
float bandSize(float t) { return .0225f-.0075f*smooth((t-.36f)/.30f); }

// ---- the rim -----------------------------------------------------------------------
// Its own frame: +X to the driver's left, +Y up, +Z to him.
void steering(Mesh& w,float radius) {
    const float r=radius-.009f;
    // Thick at ten and two, with a flat for the thumbs; round under the hands.
    auto rim=[&](float a,float b) {
        const float thumb=bell((std::sin(a)-.50f)*4.6f)*(std::fabs(std::cos(a))>.4f?1.f:0.f);
        const float thick=.0148f+.0016f*thumb,deep=.0162f+.0012f*thumb;
        const float s=std::sin(b),c=std::cos(b);
        return Vec3(std::cos(a),std::sin(a),0)*(r+thick*c-.0022f*thumb*bell((c+.75f)*3.f))+Z*(deep*s+.0012f*std::max(0.f,-s)*std::cos(a*36));
    };
    for(int i=0;i<4;++i) {
        // Four hides, sewn together a hand above and below the spokes.
        const float seams[]={-.36f,.36f,PI-.36f,PI+.36f},a=seams[i],b=i==3?seams[0]+TWO_PI:seams[i+1];
        Grid g{24,41,true,{}};
        for(int j=0;j<=40;++j) for(int k=0;k<24;++k) g.p.push_back(rim(lerpf(a,b,j/40.f),TWO_PI*k/24));
        const Vec3 heart[2]={Vec3(std::cos(a),std::sin(a),0)*r,Vec3(std::cos(b),std::sin(b),0)*r};
        const size_t v=w.verts.size(),t=w.idx.size();
        skin(w,g,i%2?grip:holes,Z,heart);
        if(dot(w.verts[v].nrm,w.verts[v].pos-heart[0])<0) {
            for(size_t k=t;k<w.idx.size();k+=3) std::swap(w.idx[k+1],w.idx[k+2]);
            for(size_t k=v;k<w.verts.size();++k) w.verts[k].nrm=w.verts[k].nrm*-1.f;
        }
        const Vec3 d(std::cos(a),std::sin(a),0);
        sweepArc(d*r,cross(Z,d),d,Z,.0155f,0,TWO_PI,24,.0008f,.0012f,welt,w);
    }
    for(int i=0;i<150;++i) {
        const float a=TWO_PI*i/150;
        rod(w,rim(a,2.62f)+Z*.0006f,rim(a+.025f,2.86f)+Z*.0006f,.0008f,thread,3);
    }
    // The boss: one padded cover over the hub and both upper spokes, a second leg below.
    // It is a tall trapezoid with soft corners, the way the first air bags were.
    auto wing=[&](float s) {
        surf(w,18,20,Z,soft,[&](float u,float v) {
            // across the spoke by v, along it by u
            const float x=lerpf(.052f,r-.009f,u),y=lerpf(-.5f,.5f,v);
            const float h=lerpf(.082f,.050f,smooth(u*1.15f))+.012f*smooth((u-.80f)/.20f);
            const float z=lerpf(.030f,.004f,smooth(u))-.030f*std::pow(std::fabs(2*y),5.f)-.004f*(1-std::fabs(2*y));
            return Vec3(s*x,-.010f-.004f*u+y*h,z);
        });
        surf(w,18,8,-Z,hard,[&](float u,float v) {
            const float x=lerpf(.052f,r-.009f,u),y=v-.5f;
            const float h=lerpf(.082f,.050f,smooth(u*1.15f))+.012f*smooth((u-.80f)/.20f);
            return Vec3(s*x,-.010f-.004f*u+y*h,lerpf(.030f,.004f,smooth(u))-.030f-.012f*std::sin(PI*v));
        });
        // The horn is on the spokes, where the thumbs are.
        Spot key{Vec3(s*.107f,-.012f,.0165f),Quat::rotY(PI)*Quat::rotY(-s*.20f)};
        slab(w,key,.0225f,.0165f,.007f,-.006f,.0012f,.001f,welt);
        slab(w,key,.0205f,.0145f,.006f,-.004f,.0030f,.0012f,keys,.0012f);
        for(int i=0;i<2;++i) {      // a small horn, drawn
            line(w,key.n(),key.at(-.004f,(i?-1:1)*.0014f,.0046f),key.at(.003f,(i?-1:1)*.0042f,.0046f),.0008f,dim);
            line(w,key.n(),key.at(.003f,-.0042f,.0046f),key.at(.003f,.0042f,.0046f),.0008f,dim);
        }
    };
    wing(-1); wing(1);
    surf(w,24,18,Z,soft,[&](float u,float v) {      // the lower leg
        const float y=lerpf(-.040f,-(r-.009f),v),x=2*u-1;
        const float h=lerpf(.050f,.030f,smooth(v*1.2f))+.012f*smooth((v-.8f)/.2f);
        return Vec3(x*h,y,lerpf(.032f,.003f,smooth(v))-.030f*std::pow(std::fabs(x),6.f));
    });
    surf(w,12,14,-Z,hard,[&](float u,float v) {
        const float y=lerpf(-.040f,-(r-.009f),v),x=2*u-1;
        const float h=lerpf(.050f,.030f,smooth(v*1.2f))+.012f*smooth((v-.8f)/.2f);
        return Vec3(x*h,y,lerpf(.032f,.003f,smooth(v))-.030f-.010f*(1-x*x));
    });
    {
        // A window in the leg makes two of it, as thin as they look from the seat.
        Spot leg{Vec3(0,-.112f,.0195f),Quat::rotY(PI)*Quat::rotX(-.20f)};
        slab(w,leg,.0105f,.026f,.009f,-.010f,.0006f,.0005f,hollow);
    }
    auto pad3=[&](float u,float v) {
        const float a=TWO_PI*u;
        const Two q=round(a,.079f,.060f,.50f);
        const float x=q.x*v*(1.f+.9f*q.y*v),y=q.y*v;
        return Vec3(x,y-.008f,.044f+.006f*(1-v*v)-.016f*std::pow(v,12.f));
    };
    {
        Grid g{72,15,true,{}};
        for(int j=0;j<15;++j) for(int i=0;i<72;++i) g.p.push_back(pad3(i/72.f,j/14.f));
        skin(w,g,soft,Z);
        Grid e{72,6,true,{}};
        for(int j=0;j<6;++j) for(int i=0;i<72;++i) {
            const Vec3 q=pad3(i/72.f,1),c(0,-.008f,q.z);
            e.p.push_back(lerp(q,c,-.012f*std::sin(PI*j/5.f)+.03f*j/5.f)-Z*(.044f*j/5.f));
        }
        const Vec3 heart[2]={Vec3(0,-.008f,.03f),Vec3(0,-.008f,-.02f)};
        skin(w,e,soft,Z,heart);
        cord(w,96,.0009f,welt,[&](float t){return pad3(t,.86f)+Z*.0001f;});
    }
    // No maker's sign: a ring with a horizon in it, sora is the sky.
    const Vec3 o(0,.001f,.0512f);
    ring(w,o,Z,.0125f,.0010f,.0010f,steel,40);
    line(w,Z,o+Vec3(-.0118f,-.003f,.0004f),o+Vec3(.0118f,-.003f,.0004f),.0016f,steel,0);
    for(int i=0;i<12;++i) {
        auto arc=[&](int k){const float a=PI*k/12;return o+Vec3(std::cos(a)*.0062f,-.003f+std::sin(a)*.0062f,.0004f);};
        line(w,Z,arc(i),arc(i+1),.0014f,steel,.2f);
    }
    // Behind the boss: the drum with the ring of the indicators.
    rod(w,-Z*.058f,Z*.020f,.043f,hard,40);
    disc(w,-Z*.058f,-Z,.043f,hard,40);
}
void column(Mesh& c,Vec3 hub,Vec3 axis) {
    // The shroud in two halves with a seam between, and the stalks: lights left, wipers right.
    const Vec3 a=hub-axis*.052f,b=hub-axis*.205f;
    tube(c,14,40,Y,hard,[&](float t){return lerp(a,b,t);},[&](float t,float w) {
        const Two q=round(w,.052f-.004f*t,.044f+.004f*t,.72f);
        return Two{q.x,q.y-(q.y<0?.010f*(1-t):0.f)};
    },First);
    for(float s:{-1.f,1.f}) {
        const Vec3 side=X*s,root=lerp(a,b,.24f)+side*.040f+Y*.004f,tip=root+side*.092f+Y*.010f-Z*.008f;
        cord(c,10,.0052f,pads,[&](float t){return lerp(root,tip,t)+Y*(.004f*std::sin(PI*t));},12);
        bolster(c,tip-side*.014f,tip+side*.034f,Y,.0088f,.0100f,pads,.8f,7.f,14,18);
        for(int i=0;i<3;++i) ring(c,tip+side*(.004f+.009f*i),X,.0095f,.0006f,.0009f,gunmetal,20);
    }
    // The key, on the right cheek of the shroud.
    const Vec3 lock=lerp(a,b,.52f)+Vec3(.050f,-.008f,0);
    rod(c,lock-X*.010f,lock+X*.010f,.0125f,pads,22);
    disc(c,lock+X*.010f,X,.0125f,gunmetal,22);
    addBox(c,lock+X*.0105f,{.0006f,.0065f,.0012f},Quat::rotX(.5f),hollow);
}

// ---- instruments -------------------------------------------------------------------
struct Dial { float x,y,r; };
const Dial tachAt{-.0565f,0,.0515f}, speedAt{.0565f,0,.0515f};
const Dial small[4]={{-.1320f,-.0165f,.0205f},{-.1715f,-.0520f,.0205f},{.1320f,-.0165f,.0205f},{.1715f,-.0520f,.0205f}};
const float sweep=2.27f, smallSweep=.96f, topMph=180.f, topRpm=9000.f;
Spot clusterSpot(float x) { return {Vec3(x,.738f,.517f),Quat::rotX(.30f)}; }

// The brow over the instruments is an arch: it stands on the band at the left, runs over
// the dials and comes down beside the vents. The pods of switches are inside its feet,
// so it comes nearest to the driver there. k from -1, the left foot, to 1.
const float browHalf=.292f, browFoot=.660f, browHigh=.194f;
struct Arch { Vec3 p,out; float x,y; };     // the lip, the way out of the arch, both 0..1
Arch brow(float cx,float k) {
    static const std::vector<Vec3> line=[] {
        auto raw=[](float w){const float e=.54f;return Vec3(std::copysign(std::pow(std::fabs(std::sin(w)),e),w),std::pow(std::max(0.f,std::cos(w)),e),0);};
        std::vector<Vec3> fine,even;
        std::vector<float> len{0};
        for(int i=0;i<=2000;++i) { fine.push_back(raw(HALF_PI*(i/1000.f-1))); if(i) {Vec3 d=fine[i]-fine[i-1];d.x*=browHalf;d.y*=browHigh;len.push_back(len.back()+length(d));} }
        for(int j=0,i=0;j<=60;++j) { while(i<2000 && len[i]<len.back()*j/60) ++i; even.push_back(fine[i]); }
        return even;
    }();
    auto at=[&](float t){return spline(line,.5f+.5f*t);};
    const Vec3 q=at(k),d=at(std::min(1.f,k+.01f))-at(std::max(-1.f,k-.01f));
    const float side=std::fabs(q.x),low=1-q.y;
    const float spread=(q.x>0?.026f:.010f)*sq(std::max(0.f,1-q.y/.30f));
    return {Vec3(cx+browHalf*q.x+std::copysign(spread,q.x),browFoot+browHigh*q.y,.456f-.054f*side*side*side+(q.x>0?.082f:.040f)*low*low*low),
            normalizeSafe(Vec3(-d.y*browHigh,d.x*browHalf,0),Y),q.x,q.y};
}
Vec3 browRoll(float cx,float k,float a) {
    const Arch q=brow(cx,k);
    const float r=.013f;
    return q.p+q.out*(r*std::cos(a)-r)+Z*(r-r*std::sin(a));
}
void cluster(CarBody::CityModel& m,Mesh& c,Mesh& b,float cx,float lower,float redline) {
    const Spot s=clusterSpot(cx);
    const Vec3 n=s.n();
    auto plate=[&](float k){const Arch q=brow(cx,k);return s.at(.218f*q.x,-.098f+.166f*q.y,-.006f);};
    surf(c,60,8,n,satin,[&](float u,float v) {
        const Arch q=brow(cx,2*u-1);
        return s.at(.218f*q.x,-.098f+.166f*q.y*v,-.006f);
    });
    // Inside of the brow, from its lip back to the plate.
    surf(c,60,5,-Y,satin,[&](float u,float v){return lerp(browRoll(cx,2*u-1,PI*.94f),plate(2*u-1),v);});
    auto hand=[&](const Dial& d,L::Reads r,float lo,float hi,float from,float to,float len,float w) {
        L::Hand h;
        h.at=s.at(d.x,d.y,.0028f)+Y*lower; h.rot=s.q; h.reads=r; h.lo=lo; h.hi=hi;
        h.sweepFrom=from; h.sweepTo=to; h.length=len; h.width=w; h.tint=needleRed;
        m.live.hands.push_back(h);
    };
    for(int i=0;i<2;++i) {
        const Dial& d=i?speedAt:tachAt;
        const Spot o=s.on(d.x,d.y,-.0022f);
        disc(b,o.p,n,d.r,face,64);
        ring(c,s.at(d.x,d.y,.0005f),n,d.r+.0014f,.0040f,.0020f,hard,64);
        ring(c,s.at(d.x,d.y,.0042f),n,d.r+.0012f,.0006f,.0008f,gunmetal,64);
        auto dir=[&](float a,float r){return o.at(std::sin(a)*r,std::cos(a)*r,.0006f);};
        const int parts=i?36:45,five=i?4:5;
        for(int j=0;j<=parts;++j) {
            const float t=float(j)/parts,a=sweep*(2*t-1);
            const bool big=!(j%five),hot=!i && t*topRpm>=redline-1;
            line(b,n,dir(a,d.r-.0022f),dir(a,d.r-(big?.0092f:j%2&&i?.0050f:.0062f)),big?.0014f:.0007f,hot?needleRed:white,0);
            if(big) {
                const int v=j/five*(i?20:1);
                const float at=d.r-(i?.0158f:.0165f);
                print(b,o,std::sin(a)*at,std::cos(a)*at,.0006f,std::to_string(v).c_str(),i?.0056f:.0080f,hot?needleRed:white,.145f);
            }
        }
        if(!i) {    // the red field is a band along the edge
            const float from=sweep*(2*redline/topRpm-1);
            for(int j=0;j<14;++j) line(b,n,dir(lerpf(from,sweep,j/14.f),d.r-.0032f),dir(lerpf(from,sweep,(j+1)/14.f),d.r-.0032f),.0026f,needleRed,.05f);
            print(b,o,0,.0170f,.0006f,"x1000r/min",.0030f,dim,.15f);
        } else {
            for(int k=40;k<=280;k+=40) {
                const float a=sweep*(2*k/1.609344f/topMph-1);
                line(b,n,dir(a,.0268f),dir(a,.0252f),.0006f,dim,0);
                print(b,o,std::sin(a)*.0214f,std::cos(a)*.0214f,.0006f,std::to_string(k).c_str(),.0030f,dim,.15f);
            }
            print(b,o,0,.0125f,.0006f,"MPH",.0036f,white,.15f);
            print(b,o,0,-.0110f,.0006f,"km/h",.0028f,dim,.15f);
        }
        // A liquid window low in each dial: the gear, and the miles so far.
        slab(b,o.on(0,-.0290f),i?.0150f:.0068f,.0056f,.0010f,.0002f,.0006f,.0002f,Vec3(.020f,.034f,.028f));
        if(i) print(b,o,0,-.0290f,.0010f,"041727",.0056f,mint,.12f);
        disc(c,s.at(d.x,d.y,.0036f),n,.0062f,hard,28);
        ring(c,s.at(d.x,d.y,.0036f),n,.0062f,.0006f,.0006f,gunmetal,28);
        if(i) hand(d,L::Reads::Mph,0,topMph,sweep,-sweep,d.r-.0070f,1);
        else hand(d,L::Reads::Rpm,0,topRpm,sweep,-sweep,d.r-.0070f,1);
    }
    L::Text gear;
    gear.at=s.at(tachAt.x,tachAt.y-.0290f,-.0008f)+Y*lower; gear.rot=s.q; gear.writes=L::Writes::Gear; gear.size=.135f; gear.tint=mint;
    m.live.texts.push_back(gear);
    for(int i=0;i<4;++i) {
        const Dial& d=small[i];
        const Spot o=s.on(d.x,d.y,-.0022f);
        disc(b,o.p,n,d.r,face,40);
        ring(c,s.at(d.x,d.y,.0002f),n,d.r+.0012f,.0032f,.0016f,hard,44);
        ring(c,s.at(d.x,d.y,.0032f),n,d.r+.0010f,.0005f,.0006f,gunmetal,44);
        auto dir=[&](float a,float r){return o.at(std::sin(a)*r,std::cos(a)*r,.0006f);};
        const char *lo[]={"L","8","C","E"},*hi[]={"H","16","H","F"},*what[]={"OIL","V","TEMP","FUEL"};
        for(int j=0;j<=8;++j) {
            const float a=smallSweep*(j/4.f-1);
            const bool hot=(i==2&&j==8)||(i==3&&j==0)||(i==0&&j==0);
            line(b,n,dir(a,d.r-.0018f),dir(a,d.r-(j%4?.0046f:.0068f)),j%4?.0007f:.0012f,hot?needleRed:white,0);
        }
        print(b,o,-.0128f,-.0010f,.0006f,lo[i],.0036f,white,.15f);
        print(b,o,.0128f,-.0010f,.0006f,hi[i],.0036f,white,.15f);
        print(b,o,0,-.0106f,.0006f,what[i],.0034f,dim,.15f);
        disc(c,s.at(d.x,d.y,.0032f),n,.0036f,hard,18);
        const float len=d.r-.0036f;
        // Oil pressure follows the pump, the volts are up as soon as the engine turns.
        if(i==0) hand(d,L::Reads::Rpm,0,6500.f,smallSweep*.96f,-smallSweep*.42f,len,.62f);
        if(i==1) hand(d,L::Reads::Rpm,0,820.f,smallSweep*.12f,-smallSweep*.46f,len,.62f);
        if(i==2) hand(d,L::Reads::Coolant,40.f,130.f,smallSweep,-smallSweep,len,.62f);
        if(i==3) hand(d,L::Reads::Fuel,0,1,smallSweep,-smallSweep,len,.62f);
    }
    // Lamps under the big dials, two at each side of the column, which hides the middle;
    // the two arrows are over them.
    for(float k:{-1.f,1.f}) slab(c,s.on(k*.0730f,-.0675f,-.004f),.0230f,.0074f,.0030f,0,.0024f,.0008f,glassy);
    const L::Tells tells[]={L::Tells::Lights,L::Tells::Brake,L::Tells::Abs,L::Tells::Traction};
    for(int i=0;i<4;++i) m.live.lamps.push_back({s.at((i<2?-.0840f:.0180f)+.0220f*i,-.0675f,-.0008f)+Y*lower,s.q,tells[i],.165f});
    for(float k:{-1.f,1.f}) for(int j=0;j<3;++j) line(b,n,s.at(k*(.0030f+.0018f*j),.0480f+.0026f*(j-2),-.004f),s.at(k*(.0030f+.0018f*j),.0480f-.0026f*(j-2),-.004f),.0016f,Vec3(.02f,.075f,.035f),0);
    m.dial[0]=s.at(tachAt.x,tachAt.y,.0006f)+Y*lower; m.dial[1]=s.at(speedAt.x,speedAt.y,.0006f)+Y*lower; m.readout=gear.at;
    surf(m.needle,1,4,-Z,Vec3(1),[](float u,float v) {
        return Vec3((2*u-1)*lerpf(.00125f,.00042f,v),lerpf(-.17f,1.f,v),0);
    });
}
float deckAt(float x,float z) {      // height of the deck under the windscreen
    const Vec3 q=sill(x);
    const float a=lipZ(x)+.030f,v=saturate((z-a)/(q.z-a));
    return lerpf(lipY(x),q.y,v)+.007f*std::sin(PI*v);
}
void browShell(Mesh& c,float cx) {
    surf(c,72,10,Y-Z,soft,[&](float u,float v){return browRoll(cx,2*u-1,lerpf(-.35f,PI*.94f,v));});
    // Over the top it runs far ahead into the deck, at the feet just into the shelf.
    surf(c,72,16,Y,soft,[&](float u,float v) {
        const float k=2*u-1;
        const Arch q=brow(cx,k);
        const Vec3 a=browRoll(cx,k,-.35f);
        const float far_=smooth((q.y-.50f)/.42f);
        const float ex=a.x+q.x*.016f,ez=lerpf(.548f,.960f-.16f*q.x*q.x,far_);
        const float ey=std::min(a.y,lerpf(a.y,deckAt(ex,ez)-.0012f,far_));
        return Vec3(lerpf(a.x,ex,v),lerpf(a.y,ey,lerpf(v,smooth(v),.86f)),lerpf(a.z,ez,v));
    });
    stitch(c,96,.0006f,[&](float t){const Vec3 p=browRoll(cx,-.93f+1.86f*t,.62f);return p+Vec3(0,.0003f,-.0005f);});
}
// Beside the wheel, turned to the driver: what the fingers reach without leaving the rim.
void pod(Mesh& c,Mesh& b,float cx,float s) {
    const Spot o{Vec3(cx+s*.2410f,.7240f,.4170f),Quat::rotY(s*.40f)*Quat::rotX(.24f)};
    slab(c,o,.0295f,.0560f,.0150f,-.085f,-.0020f,.0080f,soft,.0010f,6);
    slab(c,o,.0240f,.0475f,.0075f,-.010f,.0015f,.0022f,hard);
    for(int j=0;j<3;++j) {
        const Spot k=o.on(0,.0300f-.0300f*j,.0015f);
        slab(c,k,.0205f,.0128f,.0030f,-.004f,.0008f,.0006f,hollow);
        slab(c,k.turned(Quat::rotX(j==1?-.06f:.06f)),.0192f,.0116f,.0026f,-.004f,.0048f,.0012f,keys,.0006f);
        const Vec3 n=k.n();
        auto p=[&](float x,float y){return k.at(x,y,.0062f);};
        const Vec3 ink=dim;
        if(s<0 && j==0) { for(int i=0;i<3;++i) line(b,n,p(-.009f,.003f-.003f*i),p(-.003f,.003f-.003f*i),.0008f,ink); for(int i=0;i<8;++i) line(b,n,p(.001f+.005f*std::sin(PI*i/8),.0045f*std::cos(PI*i/8)),p(.001f+.005f*std::sin(PI*(i+1)/8),.0045f*std::cos(PI*(i+1)/8)),.0008f,ink); line(b,n,p(.001f,-.0045f),p(.001f,.0045f),.0008f,ink); }
        if(s<0 && j==1) print(b,k,0,0,.0062f,"CRUISE",.0034f,ink,.15f);
        if(s<0 && j==2) { line(b,n,p(-.010f,-.003f),p(.010f,-.003f),.0008f,ink); for(int i=0;i<5;++i) line(b,n,p(-.008f+.004f*i,-.001f),p(-.008f+.004f*i,.0005f+.0011f*i),.0014f,ink,0); }
        if(s>0 && j==0) for(int r=0;r<2;++r) for(int i=0;i<3;++i) { auto q=[&](int a){const float w=TWO_PI*a/3,z=r?.0028f:.0066f;return p(z*std::sin(w),z*std::cos(w)-.001f);}; line(b,n,q(i),q(i+1),.0009f,Vec3(1.f,.10f,.03f)); }
        if(s>0 && j==1) { for(int i=0;i<3;++i) for(int a=0;a<4;++a) line(b,n,p(-.004f+.004f*i+.001f*(a%2?1:-1),-.004f+.002f*a),p(-.004f+.004f*i+.001f*(a%2?-1:1),-.002f+.002f*a),.0007f,ink); line(b,n,p(-.009f,-.0052f),p(.009f,-.0052f),.0007f,ink); }
        if(s>0 && j==2) print(b,k,0,0,.0062f,"FOG",.0040f,ink,.15f);
        box(b,k,.0150f,-.0075f,.0056f,{.0014f,.0009f,.0002f},j==1?mint:Vec3(.05f,.06f,.055f));
    }
}

// ---- dash --------------------------------------------------------------------------
void vent(Mesh& c,const Spot& s,float hx,float hy,int blades) {
    bezel(c,s,hx+.0065f,hy+.0060f,.0085f,.0060f,-.030f,.0050f,.0022f,hard,.034f,hollow);
    for(int i=0;i<7;++i) box(c,s,lerpf(-hx,hx,(i+.5f)/7),0,-.024f,{.0007f,hy,.0070f},satin,Quat::rotY(.12f));
    for(int i=0;i<blades;++i) {
        const float y=lerpf(-hy,hy,(i+.5f)/blades);
        box(c,s,0,y,-.0065f,{hx,.0009f,.0075f},hard,Quat::rotX(-.24f));
        box(c,s,0,y+.0017f,.0008f,{hx,.0010f,.0008f},keys,Quat::rotX(-.24f));
    }
    slab(c,s.on(0,.0016f),.0085f,.0040f,.0018f,-.006f,.0052f,.0010f,keys,.0005f);
    for(int i=-1;i<2;++i) box(c,s,.0040f*i,.0016f,.0058f,{.0004f,.0028f,.0003f},hollow);
}
void dash(Mesh& c,float cx) {
    const float wall=.742f,openL=cx-.262f,openR=cx+.262f;
    // The low deck under the glass. Under the brow it starts further on.
    auto deck=[&](float a,float b2,int n,float from) {
        surf(c,n,18,Y,soft,[&](float u,float v) {
            const float x=lerpf(a,b2,u);
            const float z=lerpf(from>0?from:lipZ(x)+.030f,sill(x).z,v);
            return Vec3(x,deckAt(x,z),z);
        });
    };
    deck(-wall,openL,12,0); deck(openL,openR,20,.60f); deck(openR,wall,44,0);
    surf(c,40,2,-Z,hollow,[&](float u,float v){const Vec3 p=sill(lerpf(-.752f,.752f,u));return p+Vec3(0,-.10f*v,.004f);});
    // Warm air for the glass: one long slot with a grid over it.
    for(int side=0;side<2;++side) {
        auto slot=[&](float t,float w){const float x=lerpf(side?.02f:-.56f,side?.56f:-.02f,t);const Vec3 q=sill(x),p(x,lipY(x),lipZ(x)+.030f);const float v=.84f+w;return lerp(p,q,v)+Y*(.007f*std::sin(PI*v)+.0008f);};
        surf(c,40,1,Y,hollow,[&](float u,float v){return slot(u,.045f*v);});
        for(int i=0;i<=54;++i) line(c,Y,slot(i/54.f,0)+Y*.0008f,slot(i/54.f,.045f)+Y*.0008f,.0022f,hard,0);
        for(int e=0;e<2;++e) cord(c,36,.0018f,hard,[&](float t){return slot(t,.045f*e);});
    }
    // The padded edge towards the seats, a shelf below it that ends on the band.
    auto roll=[&](float x,float v) {
        const float a=lerpf(0,2.75f,v);
        return Vec3(x,lipY(x)-.030f+.030f*std::cos(a),lipZ(x)+.030f-.030f*std::sin(a));
    };
    auto shelf=[&](float x,float v) {
        const Vec3 e=roll(x,1);
        const std::vector<Vec3> p={e,{x,lipY(x)-.0605f,lipZ(x)+.038f},{x,lipY(x)-.071f,lipZ(x)+.055f},{x,lipY(x)-.088f,lipZ(x)+.056f},{x,lipY(x)-.103f,lipZ(x)+.036f},{x,.670f,lipZ(x)+.004f}};
        return spline(p,v);
    };
    auto front=[&](float a,float z,int n) {
        surf(c,n,14,Y-Z,soft,[&](float u,float v){return roll(lerpf(a,z,u),v);});
        surf(c,n,18,-Z,hide,[&](float u,float v){return shelf(lerpf(a,z,u),v);});
    };
    front(-wall,openL,10); front(openR,wall,48);
    stitch(c,96,.0006f,[&](float t){const float x=lerpf(openR+.02f,wall-.01f,t);return roll(x,.80f)-Z*.0006f-Y*.0002f;});
    for(float x:{-wall,openL,openR,wall}) {     // closed ends, seen with the door open
        const float s=x==-wall||x==openR?-1.f:1.f;
        surf(c,10,16,X*s,soft,[&](float u,float v) {
            const Vec3 e=v<.4f?roll(x,v/.4f):shelf(x,(v-.4f)/.6f);
            return lerp(e,Vec3(x,.72f,.60f),u);
        });
    }
    // The band itself, both hands of it, sewn along the top.
    for(float s:{-1.f,1.f}) {
        tube(c,100,18,Y,hide,[&](float t){return band(s,t);},[&](float t,float a){const float r=bandSize(t)*std::sqrt(std::max(0.f,1-sq(saturate((t-.965f)/.035f))*.97f));return round(a,r,r,.92f);},Both);
        auto seam=[&](float t) {
            const Vec3 p=band(s,t);
            const float r=bandSize(t)+.0002f;
            return std::pair<Vec3,Vec3>{p+normalize(Y*.8f-Z*.6f)*r,p+normalize(Y*.55f-Z*.83f)*r};
        };
        cord(c,96,.0009f,welt,[&](float t){return seam(.01f+.943f*t).first;},3);
        stitch(c,150,.0006f,[&](float t){return seam(.01f+.943f*t).second;});
    }
    // Below the band: the knee panel of the driver, the glove box of the passenger.
    auto lowerFace=[&](float x,float v) {
        const float z=lipZ(x)-.016f;
        const std::vector<Vec3> p={{x,.660f,z+.010f},{x,.628f,z+.008f},{x,.580f,z+.018f},{x,.528f,z+.034f},{x,.498f,z+.050f},{x,.486f,z+.080f},{x,.488f,z+.130f},{x,.500f,.790f}};
        return spline(p,v);
    };
    for(float s:{-1.f,1.f}) {
        surf(c,34,28,-Z-Y,s<0?hard:hide,[&](float u,float v){return lowerFace(s*lerpf(.174f,wall-.006f,u),v);});
        surf(c,8,20,X*s,hard,[&](float u,float v){const Vec3 p=lowerFace(s*(wall-.006f),v);return lerp(p,Vec3(p.x,.60f,.79f),u);});
    }
    auto on=[&](float x,float v)->Spot {
        const Vec3 up=normalize(lowerFace(x,v-.03f)-lowerFace(x,v+.03f)),side=normalize(lowerFace(x+.02f,v)-lowerFace(x-.02f,v));
        const Vec3 back=normalize(cross(side,up));
        return {lowerFace(x,v),quatFromBasis(cross(up,back),up,back)};
    };
    {   // glove box: a lid that stands off its gap, the pull and the lock
        const Spot s=on(.440f,.305f);
        slab(c,s,.2050f,.0560f,.0160f,-.020f,.0050f,.0015f,hollow);
        slab(c,s,.2025f,.0535f,.0150f,-.020f,.0125f,.0060f,hide,.0030f,8);
        bezel(c,s.on(0,.0330f,.0140f),.0420f,.0125f,.0060f,.0025f,-.004f,.0024f,.0010f,hard,-.0002f,hollow);
        slab(c,s.on(0,.0365f,.0140f),.0385f,.0062f,.0030f,-.002f,.0036f,.0014f,keys,.0008f);
        rod(c,s.at(.0600f,.0330f,.010f),s.at(.0600f,.0330f,.0190f),.0072f,gunmetal,20);
        disc(c,s.at(.0600f,.0330f,.0190f),s.n(),.0072f,steel,20);
        box(c,s,.0600f,.0330f,.0192f,{.0006f,.0040f,.0003f},hollow);
        stitch(c,58,.0006f,[&](float t){return s.at(lerpf(-.192f,.192f,t),-.0415f,.0148f);});
    }
    {   // coin tray and the bonnet release, left of the column
        const Spot s=on(cx-.170f,.36f);
        slab(c,s,.0560f,.0300f,.0080f,-.010f,.0030f,.0010f,hollow);
        slab(c,s,.0545f,.0285f,.0075f,-.010f,.0080f,.0030f,keys,.0010f);
        slab(c,s.on(0,.0185f,.0080f),.0220f,.0040f,.0030f,-.002f,.0030f,.0010f,hard);
        const Spot q=on(cx+.096f,.36f);
        for(int i=0;i<2;++i) {
            slab(c,q.on(-.020f+.038f*i,0),.0150f,.0110f,.0030f,-.010f,.0022f,.0008f,hollow);
            slab(c,q.on(-.020f+.038f*i,0),.0138f,.0098f,.0028f,-.010f,.0070f,.0016f,keys,.0008f);
        }
    }
    // Air: two in the middle, one at each door, all in the shelf, all low and wide.
    const Spot mid{Vec3(.0790f,.7075f,.4800f),Quat::rotX(.16f)};
    slab(c,mid,.1350f,.0345f,.0150f,-.060f,.0000f,.0070f,soft,0,8);
    for(int i=0;i<2;++i) vent(c,mid.on(-.0640f+.1230f*i,0,.0010f),.0520f,.0190f,4);
    for(float s:{-1.f,1.f}) { const float x=s<0?.7030f:.6900f; vent(c,{Vec3(s*x,lipY(x)-.0830f,lipZ(x)+.026f),Quat::rotY(s*.26f)*Quat::rotX(.14f)},s<0?.0270f:.0400f,.0185f,4); }
}

// ---- console -----------------------------------------------------------------------
void console(CarBody::CityModel& m,Mesh& c,Mesh& b,float lower) {
    // The face falls in one sweep from the vents to the tunnel between the two bands.
    const float cut=.4720f;
    for(int part=0;part<2;++part) surf(c,20,part?46:42,Y-Z,part?hide:satin,[&](float u,float w) {
        const float v=part?lerpf(cut,1.f,w):cut*w;
        const Vec3 p=slope(v);
        const float x=2*u-1;
        return Vec3(x*(slopeHalf(p.z)+.004f),p.y-.003f*x*x,p.z);
    });
    for(float s:{-1.f,1.f}) {
        // Where the band turns away from the face, a gusset fills the corner under the vents.
        // (At the driver's side the pod and the foot of the brow are in it.)
        if(s>0) surf(c,8,14,Y-Z,hide,[&](float u,float v){const Vec3 p=slope(.30f*v);return lerp(Vec3(s*(slopeHalf(p.z)-.002f),p.y,p.z),band(s,lerpf(.335f,.547f,v)),u);});
        // The sides, carpet to the height of the seat, leather above.
        auto side=[&](float u,float v) {
            const float t=lerpf(.40f,1.f,1-u);
            const Vec3 top=band(s,t);
            return Vec3(top.x+s*(.006f-.010f*v+.006f*std::sin(PI*v)),lerpf(top.y,.168f,v),top.z);
        };
        surf(c,60,14,X*s,hide,[&](float u,float v){return side(u,.46f*v);});
        surf(c,60,10,X*s,carpet,[&](float u,float v){return side(u,.46f+.54f*v);});
        cord(c,60,.0016f,welt,[&](float t){return side(t,.46f)+X*(s*.0004f);});
        surf(c,16,12,X*s,carpet,[&](float u,float v){const float y=lerpf(.655f,.168f,v);return Vec3(s*lerpf(.171f,.178f,u),y,lerpf(.420f+.065f*smooth((y-.560f)/.080f),.800f,u));});
    }
    cord(c,30,.0019f,welt,[&](float t){const Vec3 p=slope(cut);const float x=2*t-1;return Vec3(x*(slopeHalf(p.z)+.002f),p.y-.003f*x*x+.0004f,p.z);});
    stitch(c,40,.0006f,[&](float t){const Vec3 p=slope(cut+.014f);const float x=1.9f*t-.95f;return Vec3(x*slopeHalf(p.z),p.y-.003f*x*x+.0007f,p.z);});
    const float yaw=.035f;
    auto key=[&](const Spot& s,float x,float y,float hx,float hy,float z=.0036f) {
        slab(c,s.on(x,y),hx+.0009f,hy+.0009f,.0022f,-.003f,.0008f,.0004f,hollow);
        slab(c,s.on(x,y),hx,hy,.0020f,-.003f,z,.0010f,keys,.0004f);
    };
    {   // Climate: a wide display over one row of keys, a thin gap round every one.
        Spot s=slopeSpot(.200f,yaw); s.p=s.at(0,0,.0105f);
        slab(c,s,.1270f,.0425f,.0075f,-.026f,.0000f,.0024f,hard);
        slab(c,s.on(0,.0155f),.1190f,.0210f,.0040f,-.003f,.0014f,.0008f,glassy);
        const Spot d=s.on(0,.0155f,.0019f);
        const Vec3 n=d.n();
        print(b,d,-.0980f,.0095f,0,"AUTO",.0052f,mint);
        print(b,d,-.0830f,-.0055f,0,"72",.0150f,mint,.11f);
        print(b,d,-.0600f,-.0010f,0,"*F",.0068f,mint);
        print(b,d,.0130f,.0095f,0,"FAN",.0042f,mint);
        for(int i=0;i<5;++i) box(b,d,.0000f+.0066f*i,-.0095f+.0018f*i,.0001f,{.0022f,.0024f+.0018f*i,.0001f},i<3?mint:Vec3(.030f,.060f,.045f));
        for(int i=0;i<2;++i) { const float y=.0010f-.0090f*i; const Vec3 ink=i?Vec3(.030f,.060f,.045f):mint; line(b,n,d.at(-.0340f,y),d.at(-.0200f,y),.0010f,ink); line(b,n,d.at(-.0230f,y+.0026f),d.at(-.0200f,y),.0010f,ink); line(b,n,d.at(-.0230f,y-.0026f),d.at(-.0200f,y),.0010f,ink); }
        L::Text clock; clock.at=d.at(.0830f,-.0005f,.0002f)+Y*lower; clock.rot=d.q; clock.writes=L::Writes::Clock; clock.size=.245f; clock.pitch=.0102f; clock.tint=mint;
        m.live.texts.push_back(clock);
        for(float y:{-.0030f,.0030f}) disc(b,d.at(.0830f,y-.0005f,.0001f),n,.0008f,mint,8);
        const char* say[]={"OFF","A/C","MODE","AUTO","FAN","DEF"};
        for(int i=0;i<6;++i) {
            const float x=-.0995f+.0398f*i;
            key(s,x,-.0235f,.0181f,.0108f);
            print(b,s,x,-.0215f,.0044f,say[i],.0042f,dim,.15f);
            box(b,s,x,-.0290f,.0042f,{.0036f,.0007f,.0002f},i==1||i==3?mint:Vec3(.04f,.05f,.045f));
        }
    }
    {   // Radio with a cassette, its volume knob on the driver's side.
        Spot s=slopeSpot(.3180f,yaw); s.p=s.at(0,0,.0095f);
        slab(c,s,.1250f,.0325f,.0065f,-.024f,.0000f,.0022f,hard);
        slab(c,s.on(.0110f,.0205f),.0700f,.0068f,.0030f,-.003f,.0022f,.0010f,keys);
        box(c,s,.0110f,.0217f,.0024f,{.0600f,.0012f,.0003f},hollow);
        slab(c,s.on(.0110f,.0015f),.0700f,.0100f,.0026f,-.003f,.0012f,.0006f,glassy);
        const Spot d=s.on(.0110f,.0015f,.0015f);
        print(b,d,-.0560f,.0030f,0,"FM2",.0050f,mint);
        print(b,d,-.0120f,0,0,"98.7",.0115f,mint,.11f);
        print(b,d,.0270f,.0020f,0,"ST",.0046f,mint);
        for(int i=0;i<9;++i) { const float h=.0012f+.0009f*float((i*5)%4); box(b,d,.0420f+.0026f*i,-.0060f+h,.0001f,{.0009f,h,.0001f},mint); }
        for(int i=0;i<6;++i) { const float x=-.0480f+.0236f*i; key(s,x,-.0195f,.0104f,.0070f); number(b,s,x,-.0195f,.0044f,i+1,.0052f,dim,.15f); }
        for(float x:{-.0880f,.1035f}) {
            const float r=x<0?.0190f:.0120f;
            const Vec3 a=s.at(x,x<0?.0045f:.0020f,0),n=s.n();
            disc(c,a+n*.0006f,n,r+.0024f,hollow,30);
            rod(c,a,a+n*.0130f,r,pads,34);
            for(int i=0;i<26;++i) { const float w=TWO_PI*i/26; const Vec3 e=rotate(s.q,Vec3(std::cos(w),std::sin(w),0))*r; rod(c,a+e+n*.0012f,a+e+n*.0120f,.0007f,keys,4); }
            disc(c,a+n*.0130f,n,r,keys,34);
            ring(c,a+n*.0130f,n,r-.0008f,.0006f,.0007f,gunmetal,34);
            line(b,n,a+n*.0134f+rotate(s.q,Vec3(-.3f,.95f,0))*(r*.45f),a+n*.0134f+rotate(s.q,Vec3(-.3f,.95f,0))*(r*.88f),.0011f,white,0);
        }
        print(b,s,-.0880f,-.0245f,.0004f,"VOL",.0036f,dim,.15f);
        print(b,s,.1035f,-.0190f,.0004f,"TUNE",.0034f,dim,.15f);
    }
    {   // Ash tray with the lighter beside it: a lid flush with the face.
        Spot s=slopeSpot(.4130f,yaw*.4f); s.p=s.at(0,0,.0040f);
        slab(c,s.on(-.0220f,0),.0900f,.0230f,.0065f,-.010f,.0010f,.0008f,hollow);
        slab(c,s.on(-.0220f,0),.0885f,.0215f,.0060f,-.010f,.0056f,.0030f,keys,.0014f);
        for(int i=0;i<4;++i) box(c,s,-.0220f,.0110f+.0022f*i,.0064f,{.0260f,.0005f,.0005f},hollow);
        const Vec3 a=s.at(.0960f,0,.0012f),n=s.n();
        ring(c,a,n,.0150f,.0022f,.0022f,hard,30);
        disc(c,a+n*.0002f,n,.0145f,hollow,30);
        rod(c,a,a+n*.0060f,.0104f,pads,26); disc(c,a+n*.0060f,n,.0104f,keys,26);
        ring(m.metal,a+n*.0060f+Y*lower,n,.0097f,.0006f,.0007f,steel,26);
    }
}
const Vec3 leverRoot(.0140f,.4920f,.0350f);
void lever(CarBody::CityModel& m,Mesh& c,float lower) {
    // The boot: a sewn frame on the tunnel, folds that gather upwards to a flat crown.
    // The upper cone rides with the lever and slides over that crown, so no gate shows.
    const Vec3 o=leverRoot;
    const Spot base{Vec3(o.x,.4440f,o.z),Quat::rotX(HALF_PI)};
    slab(c,base,.0690f,.0800f,.0160f,-.008f,.0050f,.0030f,hard,0,7);
    { Mesh frame; bezel(frame,base,.0665f,.0775f,.0150f,.0035f,.000f,.0068f,.0014f,steel,-.0040f,hollow); join(m.metal,frame,lower); }
    auto boot=[&](float a,float v) {
        const Two q=round(a,lerpf(.0610f,.0350f,std::pow(v,1.25f)),lerpf(.0715f,.0420f,std::pow(v,1.25f)),lerpf(.40f,.92f,v));
        const float fold=std::sin(PI*v)*(.050f*std::sin(7*a+2.2f*v)+.030f*std::sin(12*a-1.7f*v));
        return Vec3(o.x+q.x*(1+fold),.4490f+(o.y-.4490f)*std::pow(v,.80f)-.0040f*std::sin(PI*2*v)*std::sin(3*a),o.z+q.y*(1+fold));
    };
    auto closed=[&](Mesh& to,int na,int nv,Vec3 color,auto f) {
        Grid g{na,nv+1,true,{}};
        for(int j=0;j<=nv;++j) for(int i=0;i<na;++i) g.p.push_back(f(TWO_PI*i/na,float(j)/nv));
        const Vec3 heart[2]={(g.at(0,0)+g.at(na/2,0))*.5f,(g.at(0,nv)+g.at(na/2,nv))*.5f};
        skin(to,g,color,Y,heart);
    };
    closed(c,72,18,hide,boot);
    closed(c,72,6,hide,[&](float a,float v){const Vec3 e=boot(a,1);return lerp(e,o,v)+Y*(.0100f*(1-sq(1-v))+.0012f*std::sin(9*a)*std::sin(PI*v));});
    for(int k=0;k<4;++k) stitch(c,12,.0007f,[&](float t){return boot(PI*(.25f+.5f*k),.05f+.9f*t)*1.f+Y*.0006f;});
    // The lever itself, in its own frame.
    Mesh& l=m.lever;
    closed(l,40,12,hide,[&](float a,float v) {
        const float r=lerpf(.0350f,.0098f,std::pow(v,.50f))*(1+.07f*std::sin(PI*v)*std::sin(6*a+3*v)+.04f*std::sin(PI*3*v));
        return Vec3(r*std::cos(a),lerpf(-.0050f,.0400f,v),r*std::sin(a)*1.08f);
    });
    rod(l,Y*.0300f,Y*.0640f,.0062f,steel,18);
    rod(l,Y*.0385f,Y*.0425f,.0104f,welt,20);
    // Knob: leather in four gores, a plate on top.
    auto knob=[&](float a,float v) {
        static const float half[]={.0112f,.0150f,.0190f,.0218f,.0232f,.0234f,.0226f,.0206f,.0168f};
        const float r=table(half,v);
        return Vec3(r*std::cos(a),.0600f+.0520f*v,r*1.04f*std::sin(a)-.0050f*v);
    };
    closed(l,44,22,grip,knob);
    for(int k=0;k<4;++k) stitch(l,14,.0006f,[&](float t){return knob(PI*(.25f+.5f*k),.10f+.86f*t)*1.f;});
    const Spot top{Vec3(0,.1120f,-.0050f),Quat::rotX(HALF_PI-.05f)};
    slab(l,top,.0168f,.0172f,.0166f,-.004f,.0014f,.0012f,steel,.0010f,9);
    slab(l,top.on(0,0,.0016f),.0138f,.0142f,.0137f,-.002f,.0010f,.0004f,glassy,.0004f,9);
    const Spot pat=top.on(0,0,.0032f);
    const Vec3 n=pat.n();
    line(l,n,pat.at(-.0072f,0),pat.at(.0072f,0),.0008f,steel);
    for(int i=0;i<3;++i) {
        const float x=-.0040f+.0056f*i;
        line(l,n,pat.at(x,-.0042f),pat.at(x,.0042f),.0008f,steel);
        for(int k=0;k<2;++k) number(l,pat,x,k?-.0072f:.0072f,0,2*i+1+k,.0034f,steel,.16f);
    }
    line(l,n,pat.at(-.0092f,0),pat.at(-.0092f,.0042f),.0008f,steel);
    print(l,pat,-.0092f,.0070f,0,"R",.0032f,latch,.17f);
    m.live.leverAt=o+Y*(lower+.0030f);
    for(int g=-1;g<=6;++g) m.live.leverSlot[g+1]=g<0?Vec3(-.030f,0,.017f):!g?Vec3():Vec3(((g-1)/2-1)*.0155f,0,(g%2?1.f:-1.f)*.0180f);
    // Hand brake along the driver's side of the tunnel, wrapped in the same leather.
    const Vec3 a(-.0930f,.4540f,-.1080f),e(-.0930f,.4960f,.0760f),d=normalize(e-a);
    slab(c,{Vec3(-.0930f,.4450f,-.0750f),Quat::rotX(HALF_PI)},.0215f,.0560f,.0140f,-.006f,.0030f,.0015f,hollow);
    tube(c,12,20,Y,hard,[&](float t){return lerp(a-d*.02f,lerp(a,e,.42f),t);},[&](float,float w){return round(w,.0100f,.0125f,.7f);},Both);
    bolster(c,lerp(a,e,.30f),e,Y,.0150f,.0165f,grip,.82f,9.f,24,26);
    stitch(c,26,.0006f,[&](float t){return lerp(lerp(a,e,.36f),e-d*.006f,t)-Y*.0166f;});
    rod(c,e-d*.002f,e+d*.0120f,.0072f,steel,20);
    disc(c,e+d*.0120f,d,.0072f,steel,20);
}
void tunnel(Mesh& c) {
    // The arm rest closes the sweep: it lifts out of the tunnel behind the lever.
    auto rest=[&](float u,float v) {
        const float z=lerpf(-.120f,-.4460f,v),x=2*u-1,k=std::fabs(x);
        const float lift=.0590f*smooth((v-.02f)/.30f)*1.f;
        return Vec3(x*.1330f,.4460f+lift-.030f*std::pow(k,7.f)-.012f*smooth((v-.90f)/.10f)+.004f*(1-x*x),z);
    };
    surf(c,34,40,Y,hide,rest);
    for(float s:{0.f,1.f}) {
        surf(c,40,10,X*(2*s-1),hide,[&](float u,float v){const Vec3 p=rest(s,u);return Vec3(p.x+(2*s-1)*.006f*std::sin(PI*v),lerpf(p.y,.330f,v),p.z);});
        surf(c,40,6,X*(2*s-1),carpet,[&](float u,float v){const Vec3 p=rest(s,u);return Vec3(p.x+(2*s-1)*.004f*v,lerpf(.330f,.168f,v),p.z);});
    }
    surf(c,20,12,-Z,carpet,[&](float u,float v){const Vec3 p=rest(u,1);return Vec3(p.x,lerpf(p.y,.168f,v),p.z);});
    auto groove=[&](float t) {      // the gap of the lid, all the way round
        const float a=TWO_PI*t;
        const Two q=round(a,.40f,.385f,.30f);
        return rest(.5f+q.x,.585f+q.y)+Y*.0002f;
    };
    cord(c,120,.0018f,welt,groove);
    stitch(c,110,.0006f,[&](float t){const Two q=around(.365f,.352f,.12f,t);return rest(.5f+q.x,.585f+q.y)+Y*.0005f;});
    slab(c,{rest(.5f,.225f)+Y*.0005f,Quat::rotX(HALF_PI-.42f)},.0230f,.0075f,.0035f,-.004f,.0042f,.0014f,keys,.0008f);
    // Between the lever and the arm rest: a tray with a ribbed mat.
    const Spot s{Vec3(.0200f,.4448f,-.0870f),Quat::rotX(HALF_PI)};
    bezel(c,s,.0760f,.0290f,.0090f,.0030f,-.002f,.0040f,.0014f,hard,-.0012f,hollow);
    for(int i=0;i<11;++i) box(c,s,-.0600f+.0120f*i,0,.0016f,{.0020f,.0240f,.0007f},pads);
}

// ---- seats -------------------------------------------------------------------------
void seat(Mesh& c,Vec3 hip) {
    // One piece from the thighs to the top of the head: the shell narrows into the head
    // rest without a neck. The perforated middle is let in between two bolsters.
    static const float half[]={.1860f,.1910f,.1990f,.2120f,.2235f,.2285f,.2210f,.1870f,.1530f,.1400f,.1180f};
    static const float wing[]={.0420f,.0560f,.0680f,.0720f,.0680f,.0560f,.0380f,.0170f,.0040f,.0010f,.0000f};
    const float inlay=.545f;
    auto bend=[](float k){ return std::copysign(std::sin(HALF_PI*std::fabs(k)),k); };     // points gather at the edges
    auto back=[&](float k,float v) {
        const float a=std::fabs(k);
        const float ridge=smooth((a-inlay+.06f)/.24f)*(1-.55f*smooth((a-.84f)/.16f));
        const float groove=.0065f*bell((a-inlay)/.030f)*(1-smooth((v-.64f)/.07f))+.0050f*bell((v-.715f)/.012f);
        const float lumbar=.014f*bell((v-.24f)/.17f),pillow=.022f*smooth((v-.66f)/.22f)-.020f*sq(smooth((v-.90f)/.10f));
        const float crown=.012f*(1-a*a)*(1-smooth((v-.60f)/.15f))*.6f+.014f*(1-a*a)*smooth((v-.74f)/.10f);
        const float edge=.046f*std::pow(a,9.f)*(1-.62f*smooth((v-.70f)/.20f));
        const float drop=.036f*a*a*a*smooth((v-.88f)/.12f);
        return hip+Vec3(k*table(half,v),-.058f+.800f*v-drop,-.112f-.190f*v+lumbar+pillow+crown+ridge*table(wing,v)-groove-edge);
    };
    auto rear=[&](float k,float v) {
        const float a=std::fabs(k);
        const float drop=.036f*a*a*a*smooth((v-.88f)/.12f);
        return hip+Vec3(k*table(half,v)*.965f,-.058f+.794f*v-drop,-.205f-.178f*v+.026f*std::pow(a,3.f)+.016f*smooth((v-.90f)/.10f)-.006f*(1-a*a));
    };
    static const float base[]={.1900f,.1950f,.1990f,.2015f,.2025f,.2020f,.1990f,.1950f};
    auto pan=[&](float k,float v) {
        const float a=std::fabs(k);
        const float ridge=smooth((a-inlay+.06f)/.24f)*(1-.50f*smooth((a-.84f)/.16f));
        const float groove=.0065f*bell((a-inlay)/.030f);
        const float roll=.075f*std::pow(saturate((v-.74f)/.26f),2.3f);
        return hip+Vec3(k*table(base,v),-.080f+.062f*smooth(v*1.15f)+ridge*.056f*(1-.45f*v)*(1-.5f*smooth((v-.8f)/.2f))-groove-roll-.040f*std::pow(a,9.f)+.006f*(1-a*a),
                        -.130f+.520f*v-.030f*a*a*v-.030f*std::pow(saturate((v-.74f)/.26f),3.f));
    };
    struct Cut { float a,b; int n; };
    const Cut cuts[]={{-1,-inlay,16},{-inlay,inlay,22},{inlay,1,16}};
    auto across=[&](const Cut& q,float u) {
        const float k=lerpf(q.a,q.b,u);
        return q.n==22?k:bend(std::asin(std::fabs(k))/HALF_PI*(k<0?-1.f:1.f));
    };
    auto row=[](float v){const float j=v*50;return j<32?.715f*j/32:.715f+.285f*(j-32)/18;};
    auto col=[&](float u){const float j=u*45;return j<=13?lerpf(-1,-inlay,j/13):j<=32?lerpf(-inlay,inlay,(j-13)/19):lerpf(inlay,1,(j-32)/13);};
    for(int i=0;i<3;++i) {
        const Cut& q=cuts[i];
        surf(c,q.n-3,32,Z,i==1?holes:hide,[&](float u,float v){return back(across(q,u),.715f*v);});
        surf(c,q.n-3,18,Z,hide,[&](float u,float v){return back(across(q,u),lerpf(.715f,1.f,v));});
        surf(c,q.n-3,26,Y,i==1?holes:hide,[&](float u,float v){return pan(across(q,u),v);});
    }
    auto lift=[&](Vec3 p,Vec3 n){return p+n*.0007f;};
    for(float s:{-1.f,1.f}) {
        cord(c,44,.0017f,welt,[&](float t){return lift(back(s*inlay,.04f+.66f*t),Z);});
        cord(c,36,.0017f,welt,[&](float t){return lift(pan(s*inlay,.02f+.94f*t),Y);});
        stitch(c,72,.0007f,[&](float t){return lift(back(s*(inlay+.045f),.08f+.62f*t),Z);});
        stitch(c,54,.0007f,[&](float t){return lift(pan(s*(inlay+.045f),.10f+.80f*t),Y);});
    }
    cord(c,40,.0015f,welt,[&](float t){return lift(back(lerpf(-.93f,.93f,t),.715f),Z);});
    stitch(c,46,.0007f,[&](float t){return lift(back(lerpf(-.78f,.78f,t),.733f),Z*1.2f);});
    // The middle is quilted lightly across, three times on the back and twice below.
    for(float v:{.20f,.37f,.54f}) cord(c,20,.0011f,welt,[&](float t){return lift(back(lerpf(-inlay+.02f,inlay-.02f,t),v),Z*.4f);});
    for(float v:{.34f,.58f}) cord(c,20,.0011f,welt,[&](float t){return lift(pan(lerpf(-inlay+.02f,inlay-.02f,t),v),Y*.4f);});
    // Flanks, the closed top, and the shell behind.
    for(float s:{-1.f,1.f}) {
        surf(c,7,50,X*s,hide,[&](float u,float w){const float v=row(w);return lerp(back(s,v),rear(s,v),u)+X*(s*.012f*std::sin(PI*u)*(1-smooth((v-.86f)/.14f)));});
        cord(c,56,.0018f,welt,[&](float t){return lerp(back(s,t),rear(s,t),.5f)+X*(s*(.0004f+.012f*(1-smooth((t-.86f)/.14f))));});
        surf(c,26,8,X*s,hide,[&](float u,float v){const Vec3 p=pan(s,u);return Vec3(p.x+s*.005f*std::sin(PI*v),lerpf(p.y,hip.y-.142f,v),p.z);});
    }
    surf(c,45,8,Y,hide,[&](float u,float v){const float k=col(u);return lerp(back(k,1),rear(k,1),v)+Y*(.013f*std::sin(PI*v)*(1-std::pow(std::fabs(k),6.f)));});
    cord(c,30,.0018f,welt,[&](float t){const float k=2*t-1;return lerp(back(k,1),rear(k,1),.5f)+Y*(.0004f+.013f*(1-std::pow(std::fabs(k),6.f)));});
    surf(c,14,50,-Z,hard,[&](float u,float v){return rear(2*u-1,row(v));});
    surf(c,45,6,Z,hide,[&](float u,float v){const Vec3 p=pan(col(u),1);return lerp(p,Vec3(p.x*.985f,hip.y-.142f,p.z-.018f),v)+Z*(.012f*std::sin(PI*v));});
    // The hard skirt with the rails under it, the levers at the outer side.
    const float s=hip.x<0?-1.f:1.f;
    slab(c,{hip+Vec3(0,-.166f,.120f),Quat::rotX(HALF_PI)},.1930f,.2360f,.030f,-.030f,.026f,.006f,hard);
    for(float k:{-1.f,1.f}) {
        addBox(c,hip+Vec3(k*.165f,-.205f,.120f),{.016f,.010f,.265f},flat,gunmetal);
        addBox(c,hip+Vec3(k*.165f,-.193f,.120f),{.010f,.007f,.250f},flat,hollow);
    }
    slab(c,{hip+Vec3(s*.2120f,-.112f,.110f),Quat::rotY(-s*HALF_PI)},.150f,.0290f,.018f,-.010f,.0090f,.005f,hard);
    bolster(c,hip+Vec3(s*.2260f,-.100f,.100f),hip+Vec3(s*.2260f,-.086f,.205f),Y,.0070f,.0090f,keys,.7f,7.f,14,18);
    for(int i=0;i<2;++i) slab(c,{hip+Vec3(s*.2210f,-.114f,.030f+.036f*i),Quat::rotY(-s*HALF_PI)},.0130f,.0080f,.003f,-.004f,.0045f,.0014f,keys);
    const Vec3 hinge=hip+Vec3(s*.2090f,-.036f,-.128f);
    for(float k:{-1.f,1.f}) { const Vec3 h(hip.x*2-hinge.x,hinge.y,hinge.z),q=k<0?h:hinge; const float e=k*s; rod(c,q-X*(e*.02f),q+X*(e*.0140f),.0330f,hard,30); disc(c,q+X*(e*.0140f),X*e,.0330f,hard,30); ring(c,q+X*(e*.0140f),X,.0250f,.0010f,.0012f,gunmetal,30); }
    // The buckle stands between the seat and the tunnel.
    const Vec3 b(hip.x-s*.2030f,hip.y+.048f,hip.z-.072f);
    slab(c,{b,Quat::rotY(HALF_PI)*Quat::rotZ(-.22f)},.0145f,.0420f,.0050f,-.0095f,.0095f,.0030f,pads);
    addBox(c,b+Vec3(0,.0415f,.0092f),{.0060f,.0016f,.0098f},Quat::rotX(.22f),latch);
}

// ---- doors -------------------------------------------------------------------------
Vec3 rest(float t) {            // the band goes on along the door as its arm rest
    static const std::vector<Vec3> p={{.7330f,.6690f,.3680f},{.7180f,.6680f,.3300f},{.7060f,.6600f,.2700f},{.6970f,.6440f,.1950f},{.6910f,.6260f,.1100f},
                                      {.6880f,.6130f,.0100f},{.6880f,.6070f,-.1000f},{.6900f,.6050f,-.2100f},{.6990f,.6040f,-.3000f},{.7220f,.6030f,-.3800f}};
    return spline(p,t);
}
void door(Mesh& c,Mesh& glow,float s) {
    const Vec3 in=-X*s;
    const float rearZ=-.405f,frontZ=.815f,dashZ=.386f;
    auto card=[](float y){ return .7440f+.0140f*smooth((.62f-y)/.36f); };
    // The sheet below the glass, then the padded top edge that continues the dash.
    surf(c,24,12,in,hide,[&](float u,float v){const float z=lerpf(rearZ,dashZ,u),y=lerpf(.318f,belt(z)-.052f,v);return Vec3(s*card(y),y,z);});
    surf(c,8,2,in,carpet,[&](float u,float v){const float z=lerpf(rearZ,dashZ,u);return Vec3(s*(card(.3f)-.002f),lerpf(.232f,.318f,v),z);});
    cord(c,40,.0020f,welt,[&](float t){return Vec3(s*(card(.318f)-.001f),.318f,lerpf(rearZ,dashZ,t));});
    surf(c,12,14,in,hide,[&](float u,float v){const float z=lerpf(dashZ,frontZ,u),y=lerpf(.318f,belt(z)-.008f,v);return Vec3(s*card(y),y,z);});
    surf(c,12,5,in,carpet,[&](float u,float v){const float z=lerpf(dashZ,frontZ,u);return Vec3(s*(card(.3f)-.002f),lerpf(.232f,.318f,v),z);});
    cord(c,12,.0020f,welt,[&](float t){return Vec3(s*(card(.318f)-.001f),.318f,lerpf(dashZ,frontZ,t));});
    surf(c,12,2,Y,hard,[&](float u,float v){const float z=lerpf(dashZ,frontZ,u);return Vec3(s*lerpf(.7440f,.7900f,v),belt(z)-.008f+.004f*v,z);});
    auto roll=[&](float z,float v) {
        const float a=lerpf(-.10f,2.75f,v),r=.0270f;
        return Vec3(s*(.7270f-r*std::sin(a)),belt(z)-.004f-r+r*std::cos(a),z);
    };
    surf(c,32,14,in+Y,soft,[&](float u,float v){return roll(lerpf(rearZ,dashZ,u),v);});
    surf(c,40,2,Y,soft,[&](float u,float v){const float z=lerpf(rearZ,dashZ,u);const Vec3 a=roll(z,0);return lerp(a,Vec3(s*.7600f,belt(z)-.0045f,z),v);});
    surf(c,32,6,in-Y,hide,[&](float u,float v) {
        const float z=lerpf(rearZ,dashZ,u);
        const Vec3 a=roll(z,1),e(s*card(.75f),belt(z)-.076f,z);
        return lerp(a,e,v)-in*(.004f*std::sin(PI*v));
    });
    stitch(c,130,.0006f,[&](float t){return roll(lerpf(rearZ+.01f,dashZ-.01f,t),.79f)+in*.0004f;});
    for(float z:{rearZ,frontZ}) {   // the edges one sees with the door open
        const float e=z==rearZ?-1.f:1.f;
        surf(c,6,16,Z*e,hard,[&](float u,float v){const float y=lerpf(.232f,belt(z)-.030f,v);return Vec3(s*lerpf(card(y),.838f-.083f*smooth((y-.68f)/.15f),u),y,z);});
    }
    surf(c,30,3,-Y,hard,[&](float u,float v){return Vec3(s*lerpf(card(.2f),.800f,v),.232f,lerpf(rearZ,frontZ,u));});
    surf(c,6,16,Z,soft,[&](float u,float v){const Vec3 a=roll(dashZ,v);return lerp(a,Vec3(s*.752f,belt(dashZ)-.045f,dashZ),u);});
    // Arm rest: the same roll as on the dash, broader where the elbow lies.
    auto section=[](float t){return Two{lerpf(.0225f,.0430f,smooth((t-.05f)/.40f))*(1-.45f*smooth((t-.86f)/.14f)),lerpf(.0225f,.0300f,smooth(t/.45f))*(1-.30f*smooth((t-.90f)/.10f))};};
    tube(c,48,24,Y,hide,[&](float t){Vec3 p=rest(t);p.x*=s;return p;},[&](float t,float a){const Two h=section(t);return round(a,h.x,h.y,.78f);},Both);
    auto top=[&](float t,float x,float y=1.f)->Vec3{const Two h=section(t);Vec3 p=rest(t);return Vec3(s*(p.x+x*h.x),p.y+y*h.y,p.z);};
    stitch(c,100,.0006f,[&](float t){const float q=.03f+.93f*t;return top(q,-.80f,.62f)+(in*.62f+Y*.78f)*.0012f;});
    // Under it the sheet is let in, softer, and bends with the arm rest.
    auto inlayP=[&](float u,float v) {
        const float t=lerpf(.10f,.93f,u);
        const Vec3 a=rest(t);
        const float y=lerpf(.352f+.050f*smooth((.40f-t)/.3f),a.y-.018f,v);
        return Vec3(s*(card(y)-.0045f-.0075f*std::sin(PI*v)*std::pow(std::max(0.f,std::sin(PI*u)),.35f)),y,a.z);
    };
    surf(c,44,16,in,hide,inlayP);
    cord(c,44,.0018f,welt,[&](float t){return inlayP(t,0)+in*.0002f;});
    for(float u:{0.f,1.f}) cord(c,16,.0018f,welt,[&](float t){return inlayP(u,t)+in*.0002f;});
    {   // Loudspeaker low in front, half behind the knee.
        const Vec3 o(s*.7385f,.4150f,.2750f);
        rod(c,o-in*.0160f,o+in*.0040f,.0735f,hard,56);
        ring(c,o+in*.0060f,in,.0690f,.0070f,.0060f,hard,56);
        disc(c,o+in*.0050f,in,.0680f,hollow,48);
        for(int i=-12;i<=12;++i) { const float y=.0052f*i,h=std::sqrt(std::max(0.f,sq(.0660f)-y*y)); addBox(c,o+in*.0082f+Y*y,{.0010f,.0011f,h},flat,hard); }
        for(int i=-3;i<=3;++i) { const float z=.0185f*i,h=std::sqrt(std::max(0.f,sq(.0660f)-z*z)); addBox(c,o+in*.0086f+Z*z,{.0010f,h,.0009f},flat,hard); }
    }
    {   // Map pocket behind it.
        auto lip=[&](float u,float v){const float z=lerpf(.165f,-.340f,u);return Vec3(s*(card(.33f)-.024f*std::pow(std::max(0.f,std::sin(PI*u)),.62f)*lerpf(.55f,1.f,v)+.0015f),lerpf(.250f,.342f+.006f*std::sin(PI*u),v),z);};
        surf(c,30,10,in,hard,lip);
        surf(c,30,3,Y,hollow,[&](float u,float v){const Vec3 a=lip(u,1);return lerp(a,Vec3(s*card(.34f),a.y-.004f,a.z),v);});
        cord(c,30,.0026f,hard,[&](float t){return lip(t,1);},8);
    }
    {   // The latch lies in a cup in the shelf above the arm rest; the lock is beside it.
        const Spot o{Vec3(s*.7430f,.7230f,.1750f),Quat::rotY(s*HALF_PI)};
        bezel(c,o,.0560f,.0240f,.0150f,.0045f,-.004f,.0070f,.0022f,hard,-.0010f,hollow);
        const float f=s<0?1.f:-1.f;       // towards the front of the car along the spot's x
        const Vec3 a=o.at(f*-.0360f,-.0010f,.0100f),e=o.at(f*.0340f,.0020f,.0160f);
        tube(c,16,18,Y,steel,[&](float t){return lerp(a,e,t)+in*(.0040f*std::sin(PI*t));},[&](float t,float w){return round(w,.0034f,.0095f-.0020f*t,.7f);},Both);
        slab(c,o.on(f*-.0440f,0),.0065f,.0130f,.003f,-.002f,.0060f,.0016f,keys);
        slab(c,{Vec3(s*.7420f,.7440f,.0850f),o.q},.0140f,.0058f,.003f,-.004f,.0055f,.0016f,keys);
    }
    {   // Window switches on the slope of the arm rest, the mirrors for the driver only.
        const float t=.335f;
        const Vec3 up=normalize(top(t-.04f,0)-top(t+.04f,0));
        const Quat q=quatFromBasis(X,up,cross(X,up));
        const Spot o{top(t,.02f)+Y*.0002f,q};
        slab(c,o,.0265f,.0480f,.0070f,-.012f,.0032f,.0018f,hard);
        const int n=s<0?2:1;
        for(int i=0;i<n;++i) {
            const Spot k=o.on(n==1?0.f:-.0115f+.0230f*i,-.0180f,.0032f);
            slab(c,k,.0092f,.0165f,.0022f,-.002f,.0006f,.0003f,hollow);
            slab(c,k.turned(Quat::rotX(.10f)),.0082f,.0155f,.0020f,-.003f,.0050f,.0014f,keys,-.0010f);
            line(glow,k.n(),k.at(-.0030f,-.0060f,.0062f),k.at(.0030f,-.0060f,.0062f),.0007f,dim);
        }
        if(s<0) {
            const Spot k=o.on(0,.0240f,.0032f);
            rod(c,k.at(0,0,-.002f),k.at(0,0,.0020f),.0140f,hollow,28); disc(c,k.at(0,0,.0020f),k.n(),.0140f,hollow,28);
            rod(c,k.at(0,0,0),k.at(0,0,.0052f),.0110f,keys,28); disc(c,k.at(0,0,.0052f),k.n(),.0110f,keys,28);
            for(int i=0;i<4;++i) { const float a=HALF_PI*i; disc(glow,k.at(.0076f*std::sin(a),.0076f*std::cos(a),.0055f),k.n(),.0008f,dim,6); }
        }
    }
    // Reflector on the edge, white like everywhere.
    slab(c,{Vec3(s*.7750f,.4300f,rearZ-.0005f),Quat::rotY(0)},.0120f,.0300f,.004f,-.002f,.0030f,.0012f,hard);
}

// ---- everything round it -----------------------------------------------------------
void shell(CarBody::CityModel& m,Mesh& c,Mesh& glassPane) {
    // Lining of the roof, one sheet from the header to the rear bulkhead.
    auto roof=[&](float u,float v) {
        const float x=2*u-1;
        const float edge=lerpf(.496f,.506f,smooth(v*2.f))-.020f*smooth((v-.80f)/.20f);
        const float px=x*edge;
        const Vec3 h=header(px);
        const float z=lerpf(h.z-.020f,-.4520f,v);
        return Vec3(px,std::min(roofLine(px,z),lerpf(h.y,1.30f,saturate(v*4.f)))-.010f*std::pow(std::fabs(x),8.f),z);
    };
    surf(c,26,22,-Y,liner,roof);
    surf(c,34,6,-Y-Z,hard,[&](float u,float v){const Vec3 a=roof(u,0),h=header(a.x);return lerp(a,h+Vec3(0,-.0020f,.004f),v)-Y*(.0085f*std::sin(PI*v));});
    for(float s:{-1.f,1.f}) {
        const Vec3 in=-X*s;
        // Slim pillar beside the windscreen, folded along the middle.
        auto post=[&](float u,float v) {
            Vec3 a=screenPost(u),e=doorPost(u);
            const float bulge=.017f*std::sin(PI*std::pow(v,.8f));
            const Vec3 q=lerp(a,e,v)+Vec3(-.012f,-.004f,-.010f)*1.f+Vec3(-.60f,-.35f,-.55f)*bulge;
            return Vec3(s*q.x,q.y,q.z);
        };
        surf(c,40,14,in-Z,liner,post);
        for(float v:{0.f,1.f}) {
            surf(c,40,2,v>0?X*s-Z:Z+in,hard,[&](float u,float w){Vec3 q=post(u,v);Vec3 e=v>0?doorPost(u):screenPost(u);e.x*=s;return lerp(q,e+(v>0?Vec3(s*.006f,0,0):Vec3(0,.004f,.006f)),w);});
            cord(c,40,.0024f,pads,[&](float t){return post(t,v);});
        }
        // Rail over the door glass.
        auto rail=[&](float u,float v) {
            const Vec3 a=roof(s>0?1.f:0.f,u);
            const float z=lerpf(.190f,-.300f,u);
            const Vec3 e(s*(.5340f+.004f*std::sin(PI*u)),1.1740f+.0120f*std::sin(PI*u),z);
            return lerp(a,e,v)-Y*(.0100f*std::sin(PI*v))+in*(.0040f*std::sin(PI*v));
        };
        surf(c,40,10,in-Y,liner,rail);
        cord(c,40,.0030f,pads,[&](float t){return rail(t,1);},8);
        {   // A visor, folded up against the lining, its pin in the corner.
            const Vec3 o(s*.2650f,roofLine(.265f,.255f)-.0190f,.2500f);
            slab(c,{o,Quat::rotX(PI*.5f+.26f)*Quat::rotY(PI)},.1650f,.0560f,.0200f,-.0050f,.0060f,.0040f,liner,.0010f,7);
            rod(c,o+Vec3(s*-.120f,.002f,.055f),o+Vec3(s*.170f,.002f,.052f),.0040f,pads,12);
        }
        {   // A coat hook over the door.
            slab(c,{Vec3(s*.4960f,1.1800f,-.2350f),Quat::rotY(s*HALF_PI)*Quat::rotX(-.5f)},.0120f,.0060f,.003f,-.006f,.0070f,.0020f,pads);
        }
    }
    // ---- rear bulkhead: a wall with an upright window, the engine is behind it
    auto wallZ=[](float y){ return y>.880f?-.5050f+.150f*(y-.880f):-.5050f; };
    auto wallX=[](float y){ static const float w[]={.7450f,.7210f,.6890f,.6540f,.6160f,.5740f,.5290f,.4760f}; return table(w,(y-.860f)/.330f); };
    {
        const int n=72;
        const Vec3 o(0,1.0420f,0);
        Grid g{n,7,true,{}},w{n,5,true,{}},f{n,4,true,{}};
        auto inner=[&](int i,float grow){const Two q=round(TWO_PI*i/n,.4700f+grow,.1040f+grow,.42f);const float y=o.y+q.y;return Vec3(q.x*(1-.34f*q.y/.104f*.5f),y,wallZ(y));};
        auto outer=[&](int i){Two q=round(TWO_PI*i/n,1.f,1.f);const float big=1.f/std::max(std::fabs(q.x),std::fabs(q.y));q.x*=big;q.y*=big;const float y=q.y>0?lerpf(o.y,1.1880f,q.y):lerpf(o.y,.8800f,-q.y);return Vec3(q.x*wallX(y),y,wallZ(y));};
        for(int j=0;j<7;++j) for(int i=0;i<n;++i) g.p.push_back(lerp(inner(i,.012f),outer(i),j/6.f));
        skin(c,g,hide,Z);
        for(int j=0;j<5;++j) for(int i=0;i<n;++i) { const float a=PI*j/4; w.p.push_back(inner(i,.012f-.014f*j/4.f)+Z*(.0070f*std::sin(a))); }
        skin(c,w,pads,Z);
        for(int j=0;j<4;++j) for(int i=0;i<n;++i) f.p.push_back(inner(i,-.002f)-Z*(.034f*j/3.f));
        const Vec3 heart[2]={Vec3(0,o.y,-.48f),Vec3(0,o.y,-.52f)};
        const size_t v0=c.verts.size(),t0=c.idx.size();
        skin(c,f,pads,Z,heart);
        for(size_t k=t0;k<c.idx.size();k+=3) std::swap(c.idx[k+1],c.idx[k+2]);
        for(size_t k=v0;k<c.verts.size();++k) c.verts[k].nrm=c.verts[k].nrm*-1.f;
        // The pane, seen from both sides.
        for(float side:{1.f,-1.f}) {
            Grid p{n,2,true,{}};
            for(int i=0;i<n;++i) p.p.push_back(inner(i,-.001f)-Z*.016f);
            for(int i=0;i<n;++i) p.p.push_back(Vec3(0,o.y,wallZ(o.y)-.016f));
            skin(glassPane,p,Vec3(.085f,.105f,.115f),Z*side,nullptr,true);
        }
        // The engine's side of the wall.
        Grid r{n,3,true,{}};
        for(int j=0;j<3;++j) for(int i=0;i<n;++i) { Vec3 q=outer(i); const float k=smooth((q.y-1.06f)/.12f); q.x*=1-.07f*k; q.y-=.016f*k; r.p.push_back(lerp(inner(i,-.002f),q,j/2.f)-Z*.034f); }
        skin(c,r,hollow,-Z);
    }
    // Below the window a padded panel, then carpet down to the floor.
    surf(c,40,10,Z,hide,[&](float u,float v){const float x=2*u-1;return Vec3(x*.7400f,lerpf(.560f,.880f,v),-.5050f+.014f*std::sin(PI*v)*(1-sq(sq(x))));});
    surf(c,10,4,Z,carpet,[&](float u,float v){return Vec3((2*u-1)*.7400f,lerpf(.166f,.560f,v),-.5050f);});
    cord(c,40,.0022f,welt,[&](float t){return Vec3((2*t-1)*.735f,.560f,-.5035f);});
    stitch(c,150,.0007f,[&](float t){return Vec3((2*t-1)*.730f,.5720f,-.5020f);});
    for(float x:{-.245f,.245f}) cord(c,12,.0016f,welt,[&](float t){return Vec3(x,lerpf(.562f,.876f,t),-.5045f+.014f*std::sin(PI*t)*(1-sq(sq(x/.74f))));});
    // The hatch to the electrics in the middle of the wall.
    {
        const Spot h{Vec3(0,.7120f,-.4920f),Quat::rotY(PI)};
        slab(c,h,.1420f,.0720f,.0160f,-.010f,.0010f,.0008f,welt);
        slab(c,h,.1395f,.0695f,.0150f,-.010f,.0060f,.0040f,hide,.0016f,7);
        stitch(c,84,.0006f,[&](float t){const Two q=around(.1270f,.0570f,.0130f,t);return h.at(q.x,q.y,.0066f+.0013f*(1-sq(q.y/.0695f)));});
        slab(c,h.on(0,.0530f,.0060f),.0260f,.0062f,.0040f,-.002f,.0022f,.0010f,keys,-.0008f);
    }
    for(float s:{-1.f,1.f}) {
        const Vec3 in=-X*s;
        // Between the door and the wall; the belt comes out here.
        auto lock=[&](float y){   // the edge of the door, from the sill to the roof
            static const std::vector<Vec3> p={{.7520f,.2200f,-.4120f},{.7520f,.4400f,-.4120f},{.7500f,.6600f,-.4120f},{.7460f,.8350f,-.4080f},{.7300f,.9050f,-.3570f},{.6920f,.9650f,-.3340f},{.6440f,1.0320f,-.3120f},{.5890f,1.1050f,-.2850f},{.5300f,1.1720f,-.2700f}};
            return spline(p,y); };
        auto quarter=[&](float u,float v) {
            const Vec3 a=lock(v);
            const float y=std::min(a.y+.006f,1.186f);
            const Vec3 e(y<.88f?.7400f:wallX(y),y,wallZ(y));
            Vec3 q=lerp(a,e,u)+Vec3(-.010f*std::sin(PI*u)-.004f,0,0);
            return Vec3(s*q.x,q.y,q.z);
        };
        surf(c,12,50,in+Z,hide,[&](float u,float v){return quarter(u,v);});
        // Its back, for the eye that looks in through the air intake.
        surf(c,4,14,X*s-Z,hollow,[&](float u,float v){return quarter(u,.42f*v)+X*(s*.006f);});
        cord(c,50,.0040f,pads,[&](float t){return quarter(0,t);},8);
        // Belt: the ring at shoulder height, webbing down to the floor.
        const Vec3 pin(s*.6860f,.9450f,-.4250f);
        slab(c,{pin,Quat::rotY(s*(HALF_PI+.35f))},.0200f,.0320f,.0100f,-.010f,.0070f,.0030f,pads);
        surf(c,2,20,in+Z,webbing,[&](float u,float v){const Vec3 a=pin+Vec3(-s*.010f,0,.004f),e(s*.7220f,.2600f,-.4550f);return lerp(a,e,v)+Vec3(-s*.010f*std::sin(PI*v),0,(u-.5f)*.046f)+in*.004f;});
        slab(c,{pin+Vec3(-s*.0150f,-.120f,.006f),Quat::rotY(s*HALF_PI)},.0240f,.0170f,.0040f,-.002f,.0040f,.0014f,gunmetal);
        // Sill with a bright tread, floor to door.
        surf(c,40,6,Y,hard,[&](float u,float v){const float z=lerpf(-.5050f,.8600f,u),x=lerpf(lerpf(.6300f,.7080f,smooth((z-.12f)/.36f)),.8250f,v);return Vec3(s*x,.2230f-.016f*std::pow(1-v,4.f),z);});
        surf(c,40,4,in,carpet,[&](float u,float v){const float z=lerpf(-.5050f,.8000f,u);return Vec3(s*(lerpf(.6300f,.7080f,smooth((z-.12f)/.36f))-.006f*v),lerpf(.2070f,.1660f,v),z);});
        slab(c,{Vec3(s*.7150f,.2236f,.0600f),Quat::rotX(HALF_PI)},.0190f,.1700f,.0060f,-.003f,.0018f,.0012f,gunmetal);
        // Foot well: the side of the wing, then the board the feet stand against.
        surf(c,14,12,in,carpet,[&](float u,float v){return Vec3(s*lerpf(.7420f,.7000f,u),lerpf(.180f,.690f,v),lerpf(.3900f,.8050f,u));});
        // The rubber of the door runs down the edge of the foot well and back along the sill.
        static const std::vector<Vec3> seal={{.7400f,.6480f,.3900f},{.7400f,.5200f,.3895f},{.7400f,.3900f,.3895f},{.7395f,.2850f,.3880f},{.7385f,.2360f,.3650f},{.7380f,.2262f,.3150f},{.7380f,.2262f,.1600f},{.7380f,.2262f,-.0400f},{.7380f,.2262f,-.2300f},{.7380f,.2262f,-.4050f}};
        cord(c,60,.0046f,pads,[&](float t){Vec3 q=spline(seal,t);q.x*=s;return q;},8);
        // Mat with a sewn edge.
        slab(c,{Vec3(s*.3800f,.1690f,.1700f),Quat::rotX(HALF_PI)},.2050f,.3000f,.0400f,-.002f,.0060f,.0030f,carpet,0,7);
        cord(c,90,.0022f,welt,[&](float t){const Two q=round(TWO_PI*t,.2020f,.2970f,.22f);return Vec3(s*.3800f+q.x,.1750f,.1700f+q.y);});
    }
    surf(c,8,8,Y,carpet,[&](float u,float v){return Vec3((2*u-1)*.7200f,.1660f,lerpf(-.5050f,.6600f,v));});
    surf(c,20,12,Y-Z,carpet,[&](float u,float v){const float a=v*1.15f;return Vec3((2*u-1)*.7200f,.1660f+.36f*v*std::sin(a)+.0f,lerpf(.6600f,.8000f,std::sin(a)/std::sin(1.15f)));});
    surf(c,20,6,-Z,hard,[&](float u,float v){return Vec3((2*u-1)*.7450f,lerpf(.440f,.780f,v),.8010f);});
    // Rear view mirror from the header, a map lamp behind it.
    const Vec3 eye(-.3515f,1.036f,-.030f),o(0,1.1240f,.2650f);
    const Quat q=quatFromBasis(normalize(cross(Y,normalize(o-lerp(eye,Vec3(0,1.03f,-1.f),.42f)))),Y,normalize(o-lerp(eye,Vec3(0,1.03f,-1.f),.42f)));
    const Spot mirror{o,q};
    slab(c,mirror,.1130f,.0300f,.0200f,-.0190f,.0010f,.0030f,pads,0,8);
    slab(m.shell,mirror,.1070f,.0240f,.0150f,-.0050f,.0016f,.0002f,{.39f,.52f,.63f},0,8);
    cord(c,12,.0055f,pads,[&](float t){return lerp(mirror.at(0,.010f,-.012f),Vec3(0,roofLine(0,.30f)-.004f,.3250f),t)+Z*(.010f*std::sin(PI*t));},12);
    slab(c,{Vec3(0,roofLine(0,.33f)-.0040f,.3250f),Quat::rotX(HALF_PI+.18f)*Quat::rotY(PI)},.0300f,.0220f,.0090f,-.006f,.0060f,.0040f,pads);
    slab(c,{Vec3(0,roofLine(0,.10f)-.0010f,.1000f),Quat::rotX(HALF_PI)*Quat::rotY(PI)},.0480f,.0330f,.0100f,-.006f,.0070f,.0040f,hard);
    slab(c,{Vec3(0,roofLine(0,.10f)-.0080f,.1000f),Quat::rotX(HALF_PI)*Quat::rotY(PI)},.0350f,.0230f,.0070f,-.002f,.0030f,.0020f,Vec3(.36f,.37f,.36f));
}
void pedals(Mesh& c,Vec3 brake,Vec3 gas) {
    for(int i=0;i<3;++i) {
        const bool go=i==2;
        const Vec3 p=(go?gas:brake+X*(i?.062f:-.058f))+Vec3(0,.062f,.056f);
        const Spot s{p,Quat::rotX(.33f)};
        const float hx=go?.0250f:.0340f,hy=go?.0600f:.0300f;
        tube(c,16,14,X,gunmetal,[&](float t){return p+Vec3(0,.010f+.260f*t,.012f+.070f*t+.030f*t*t);},[&](float,float a){return round(a,.0055f,.0100f,.6f);},Open);
        slab(c,s,hx,hy,.0070f,-.010f,.0000f,.0020f,gunmetal,0);
        slab(c,s,hx-.0028f,hy-.0028f,.0055f,-.002f,.0050f,.0020f,pads,.0006f);
        for(int k=-3;k<=3;++k) box(c,s,0,k*(go?.0160f:.0078f),.0056f,{hx-.0070f,go?.0034f:.0020f,.0012f},keys);
    }
    // Rest for the left foot.
    slab(c,{Vec3(brake.x-.150f,.2700f,.6200f),Quat::rotX(.55f)},.0360f,.0780f,.0080f,-.030f,.0000f,.0040f,hard);
    for(int k=-4;k<=4;++k) box(c,{Vec3(brake.x-.150f,.2700f,.6200f),Quat::rotX(.55f)},0,.0165f*k,.0010f,{.0280f,.0040f,.0014f},pads);
}
// What lies under the rear glass: the black lid over the engine, seen from outside
// and through the window of the bulkhead.
void engineLid(Mesh& c) {
    auto glassEdge=[](float t) {        // the lower half of the glass, from side to side
        static const std::vector<Vec3> p={{.6980f,.9240f,-.5380f},{.6900f,.9150f,-.6000f},{.6920f,.9080f,-.7200f},{.6680f,.9060f,-.8700f},{.6150f,.9080f,-1.0000f},{.5250f,.9150f,-1.0800f},{.3800f,.9220f,-1.1200f},{.2000f,.9300f,-1.1420f},{0,.9330f,-1.1500f}};
        const float s=std::fabs(2*t-1);
        Vec3 q=spline(p,1-s);
        q.x*=t<.5f?-1.f:1.f;
        return q;
    };
    const float y=.8580f;
    surf(c,80,6,Y+Z*.4f,satin,[&](float u,float v){const Vec3 a=glassEdge(u);const Vec3 e(a.x*.88f,y,lerpf(a.z,-.80f,.10f));return lerp(a,e,v)-Y*(.012f*std::sin(PI*v));});
    surf(c,16,16,Y,satin,[&](float u,float v) {
        const float z=lerpf(-.5380f,-1.1200f,v);
        const float w=.6090f*std::pow(std::max(0.f,1-std::pow(saturate((-.60f-z)/.56f),3.2f)),.42f)+.02f;
        return Vec3((2*u-1)*w,y,z);
    });
    surf(c,30,3,Y-Z,satin,[&](float u,float v){return Vec3((2*u-1)*lerpf(.7180f,.70f,v),lerpf(.9000f,y-.14f,v),lerpf(-.5385f,-.5400f,v));});
    // The glass does not reach the sheet metal all round: a gutter lies under the gap.
    surf(c,60,2,Y,hollow,[&](float u,float v){const Vec3 a=glassEdge(u);return Vec3(clampf(a.x*lerpf(.94f,1.13f,v),-.750f,.750f),lerpf(.8700f,.8480f,v),lerpf(-.80f+(a.z+.80f)*.94f,-.80f+(a.z+.80f)*1.36f,v));});
    // Black ducts behind the air intakes: without them one looks in at the seats.
    static const std::vector<Vec3> duct={{.8440f,0,-.4250f},{.7900f,0,-.4330f},{.7680f,0,-.4800f},{.7450f,0,-.5700f},{.6700f,0,-.6500f},{.6000f,0,-.7600f},{.5400f,0,-.9000f}};
    for(float s:{-1.f,1.f}) surf(c,18,1,X*s,hollow,[&](float u,float v){Vec3 q=spline(duct,u);q.x*=s;q.y=lerpf(.2100f,.7800f,v);return q;});
    // A raised lid with two grids and ribs between, bolted at the corners.
    slab(c,{Vec3(0,y,-.8000f),Quat::rotX(HALF_PI)},.4600f,.2150f,.0400f,-.010f,.0240f,.0120f,hard,.0060f,8);
    for(float s:{-1.f,1.f}) {
        const Spot g{Vec3(s*.2700f,y+.0270f,-.8000f),Quat::rotX(HALF_PI)};
        bezel(c,g,.1350f,.1600f,.0180f,.0060f,-.004f,.0060f,.0020f,pads,-.0010f,hollow);
        for(int i=0;i<15;++i) box(c,g,0,-.1440f+.0206f*i,.0040f,{.1290f,.0042f,.0012f},hard,Quat::rotX(-.5f));
        for(float k:{-1.f,1.f}) { const Vec3 b(s*.4260f,y+.0290f,-.8000f+k*.1780f); rod(c,b-Y*.006f,b+Y*.004f,.0110f,gunmetal,18); disc(c,b+Y*.004f,Y,.0110f,gunmetal,18); addBox(c,b+Y*.0042f,{.0070f,.0004f,.0012f},Quat::rotY(.6f),hollow); }
    }
    // The spine: the plenum of a V6 under three pairs of ribs.
    bolster(c,Vec3(0,y+.0260f,-.6200f),Vec3(0,y+.0260f,-.9800f),Y,.0850f,.0200f,gunmetal,.45f,9.f,26,40);
    for(int i=0;i<7;++i) addBox(c,Vec3(0,y+.0462f,-.6800f-.0400f*i),{.0600f,.0014f,.0050f},flat,hard);
}
// ---- the outside -------------------------------------------------------------------
// Everything above the belt of this car is black whatever its colour, like the canopy of
// a jet: the roof, the pillars of the windscreen and the ones behind the doors. The enamel
// of the source knows no such border, so its triangles are cut along it.
void blacken(Mesh& m,float g) {
    using Poly=std::vector<SimpleVertex>;
    auto split=[](const Poly& in,auto f,Poly& yes,Poly& no) {
        yes.clear(); no.clear();
        for(size_t i=0;i<in.size();++i) {
            const SimpleVertex &a=in[i],&b=in[(i+1)%in.size()];
            const float p=f(a.pos),q=f(b.pos);
            (p>=0?yes:no).push_back(a);
            if((p>=0)!=(q>=0)) {
                const float t=p/(p-q);
                SimpleVertex c=a;
                c.pos=lerp(a.pos,b.pos,t); c.nrm=normalizeSafe(lerp(a.nrm,b.nrm,t),a.nrm);
                yes.push_back(c); no.push_back(c);
            }
        }
    };
    auto high=[&](Vec3 p){return p.y-g-1.1480f;};                          // the roof
    auto post=[&](Vec3 p){return p.y-g-belt(p.z)-.0220f;};                 // above the door glass,
    auto fore=[](Vec3 p){return p.z+.1500f;};                              // ahead of the lock pillar,
    auto sill=[&](Vec3 p){return p.y-g-.8640f;};                           // behind the door down to the
    auto aft=[](Vec3 p){return p.z+.6120f;};                               // foot of both windows, no deck
    auto left=[](Vec3 p){return p.x+.7620f;};                              // and not the mirrors
    auto right=[](Vec3 p){return .7620f-p.x;};
    std::vector<uint32_t> keep;
    Poly tri,yes,no,rest,a,b;
    auto emit=[&](const Poly& p,bool black) {
        if(p.size()<3) return;
        const uint32_t base=uint32_t(m.verts.size());
        for(auto v:p) { if(black) v.col=roofGlass; m.verts.push_back(v); }
        for(uint32_t i=1;i+1<p.size();++i) for(uint32_t k:{0u,i,i+1}) keep.push_back(base+k);
    };
    const std::vector<uint32_t> old=m.idx;
    for(size_t i=0;i+2<old.size();i+=3) {
        tri={m.verts[old[i]],m.verts[old[i+1]],m.verts[old[i+2]]};
        bool enamel=true;
        float top=-9;
        for(auto& v:tri) { enamel&=v.uv[0]>-16.f && v.col.x==1 && v.col.y==1 && v.col.z==1; top=std::max(top,std::max(high(v.pos),fore(v.pos)>0?post(v.pos):std::min(sill(v.pos),aft(v.pos)))); }
        if(!enamel || top<=0) { for(int k=0;k<3;++k) keep.push_back(old[i+k]); continue; }
        split(tri,high,yes,no); emit(yes,true);
        split(no,fore,a,b);
        split(b,aft,no,rest); emit(rest,false);
        split(no,sill,yes,rest); emit(rest,false);
        emit(yes,true);
        split(a,post,yes,rest); emit(rest,false);
        split(yes,left,a,rest); emit(rest,false);
        split(a,right,yes,rest); emit(rest,false);
        emit(yes,true);
    }
    m.idx=keep;
}
// The tail pipes, which the source does not have: at each side an oval tip of polished steel
// just outside the plate that holds the bars, in it a round black pipe between louvres.
// assets/cars/pipes/Sora.txt says where the gas leaves; keep the two alike.
void tailPipes(Design& d) {
    Mesh& m=d.m.shell;
    const Vec3 steel=cityCar::polished,soot=cityCar::ventBlack;
    struct Cut { float z,hx,hy; };                                         // a row of the sleeve
    const int n=d.close?56:14;
    for(float s:{-1.f,1.f}) {
        const Vec3 o(s*.4560f,d.g+.2070f,0);
        // Rows from the front to the back are seen from outside, the other way from inside.
        auto sleeve=[&](const std::vector<Cut>& row,Vec3 color) {
            const uint32_t base=uint32_t(m.verts.size());
            const int h=int(row.size());
            for(int j=0;j<h;++j) for(int i=0;i<n;++i) {
                const float a=TWO_PI*i/n,c=std::cos(a),e=std::sin(a);
                const Cut &q=row[j],&p=row[std::max(j-1,0)],&r=row[std::min(j+1,h-1)];
                SimpleVertex v{};
                v.pos=o+Vec3(q.hx*c,q.hy*e,q.z); v.col=color;
                v.nrm=normalizeSafe(cross(Vec3((r.hx-p.hx)*c,(r.hy-p.hy)*e,r.z-p.z),Vec3(-q.hx*e,q.hy*c,0)),-Z);
                m.verts.push_back(v);
            }
            for(int j=0;j+1<h;++j) for(uint32_t i=0;i<uint32_t(n);++i) {
                const uint32_t p=base+j*n+i,q=base+j*n+(i+1)%n;
                for(uint32_t k:{p,p+n,q,q,p+n,q+n}) m.idx.push_back(k);
            }
        };
        if(!d.close) {
            sleeve({{-1.900f,.0560f,.0340f},{-2.025f,.0625f,.0380f},{-2.025f,.0580f,.0335f}},steel);
            sleeve({{-2.024f,.0585f,.0340f},{-2.012f,.0010f,.0010f}},soot);
            continue;
        }
        sleeve({{-1.650f,.0330f,.0310f},{-1.880f,.0330f,.0310f},{-1.896f,.0350f,.0315f},{-1.906f,.0480f,.0330f}},hard);
        sleeve({{-1.900f,.0470f,.0325f},{-1.906f,.0560f,.0345f},{-1.922f,.0605f,.0365f},{-1.960f,.0620f,.0376f},{-2.018f,.0625f,.0380f},
                {-2.0228f,.0622f,.0377f},{-2.0250f,.0608f,.0363f},{-2.0246f,.0590f,.0345f},{-2.0205f,.0580f,.0335f},{-2.0150f,.0578f,.0333f}},steel);
        sleeve({{-2.016f,.0579f,.0334f},{-1.990f,.0575f,.0330f}},soot);
        sleeve({{-1.990f,.0580f,.0335f},{-1.991f,.0250f,.0250f}},soot);
        for(float k:{-1.f,1.f}) for(int i=-3;i<=3;++i) {
            const float y=.0072f*i,in=std::sqrt(sq(.0285f)-y*y),out=.0560f*std::sqrt(1-sq(y/.0325f));
            addBox(m,o+Vec3(k*(in+out)*.5f,y,-1.9940f),{(out-in)*.5f,.0017f,.0035f},Quat(),hard);
        }
        sleeve({{-1.988f,.0275f,.0275f},{-2.0085f,.0275f,.0275f},{-2.0100f,.0268f,.0268f},{-2.0100f,.0252f,.0252f},{-2.0080f,.0245f,.0245f}},hard);
        sleeve({{-2.0085f,.0245f,.0245f},{-1.900f,.0240f,.0240f}},soot);
        sleeve({{-1.900f,.0240f,.0240f},{-1.901f,.0005f,.0005f}},soot);
    }
}
// The roof with its pillars and the frame of the rear glass do not meet in the source: a slit
// as wide as a finger lets one see into the cabin. A rubber seal lies in it, a little deeper.
void glassSeal(Design& d) {
    std::vector<Vec3> line={{0,1.2365f,-.3690f},{.0800f,1.2355f,-.3690f},{.1600f,1.2330f,-.3720f},{.2400f,1.2300f,-.3720f},{.3200f,1.2250f,-.3730f},
        {.3600f,1.2210f,-.3770f},{.4000f,1.2170f,-.3790f},{.4400f,1.2105f,-.3840f},{.4800f,1.2020f,-.3900f}};
    static const float side[]={.516f,.540f,.563f,.582f,.602f,.619f,.634f,.648f,.662f,.677f,.690f,.702f,.713f,.725f,.737f,.747f,.756f};
    for(int i=0;i<17;++i) line.push_back({side[i],1.1800f-.0200f*i,-.4060f-.01392f*i});
    for(float s:{-1.f,1.f}) surf(d.m.shell,2,d.close?50:25,Vec3(s,.6f,0),hard,[&](float u,float v) {
        const Vec3 t=spline(line,v+.004f)-spline(line,v-.004f),out=normalizeSafe(Vec3(-t.y,t.x,0),Y);
        Vec3 p=spline(line,v)-out*(.0085f-.0024f*(1-2*u))+Z*(lerpf(.0190f,.0260f,smooth(v*3))*(1-2*u));
        return Vec3(s*p.x,p.y+d.g,p.z);
    });
}
// The three mouths of the front bumper led nowhere: the walls behind them face the other way
// and are not drawn, so one looked through the nose at the road and the seats. Black ducts
// close them, with the ribs of the radiator in the middle one.
void noseDucts(Design& d) {
    Mesh& m=d.m.shell;
    static const float lip[]={2.235f,2.235f,2.230f,2.225f,2.210f,2.180f,2.155f,2.120f,2.080f,2.015f,1.930f};   // every 8 cm from the middle
    auto duct=[&](float a,float b,float low,float top) {
        auto at=[&](float u,float y,float deep){const float x=lerpf(a,b,u);return Vec3(x,y+d.g,table(lip,std::fabs(x)/.80f)-.13f*deep);};
        surf(m,12,1,Z,hollow,[&](float u,float v){return at(u,lerpf(low,top,v),1);});
        surf(m,12,1,Y,hollow,[&](float u,float v){return at(u,low,v);});
        surf(m,12,1,-Y,hollow,[&](float u,float v){return at(u,top,v);});
        surf(m,1,1,X,hollow,[&](float u,float v){return at(0,lerpf(low,top,v),u);});
        surf(m,1,1,-X,hollow,[&](float u,float v){return at(1,lerpf(low,top,v),u);});
    };
    duct(-.3900f,.3900f,.1600f,.3620f);
    duct(-.7600f,-.4050f,.2000f,.3250f);
    duct(.4050f,.7600f,.2000f,.3250f);
    if(d.close) for(int i=0;i<10;++i) addBox(m,Vec3(0,d.g+.1720f+.0200f*i,2.1080f),{.3000f,.0022f,.0050f},Quat(),satin);
}
void paintRoof(Design& d) {
    blacken(d.m.shell,d.g);
    for(int i:{PanelDoorL,PanelDoorR}) blacken(d.m.panel[i],d.g);
    // Seen from the street the seats are the same black leather as from inside.
    if(!d.close) for(auto& v:d.m.cabin.verts) if(v.col.x>4*v.col.y) v.col=hide;
}
} // namespace soraCab

template<> struct OwnCabin<CarKind::Sora> {
    static constexpr Own kind = Own::Whole;
    static void build(Design& d) {
        using namespace soraCab;
        auto& m=d.m;
        const float g=d.g;
        auto road=[&](Vec3 p){p.y-=g;return p;};
        const Vec3 hip=road(d.cab.hip),hub=road(d.cab.wheelHub),axis=rotate(d.cab.wheelRot,Z);
        const float cx=hub.x;
        m.live.tank=70.f;
        Mesh c,b,pane,panel[2],lit[2];
        dash(c,cx);
        cluster(m,c,b,cx,g,carSpec(CarKind::Sora).engine.redlineRpm);
        browShell(c,cx);
        for(float s:{-1.f,1.f}) pod(c,b,cx,s);
        column(c,hub,axis);
        console(m,c,b,g);
        lever(m,c,g);
        tunnel(c);
        for(float s:{-1.f,1.f}) {
            seat(c,Vec3(s*std::fabs(hip.x),hip.y,hip.z));
            door(panel[s>0],lit[s>0],s);
        }
        Mesh mirror; std::swap(mirror,m.shell);
        shell(m,c,pane);
        std::swap(mirror,m.shell);
        pedals(c,road(d.cab.pedalBrake),road(d.cab.pedalGas));
        engineLid(c);
        steering(m.steering,d.cab.wheelRadius);
        tag(c); tag(m.steering); tag(m.lever); tag(panel[0]); tag(panel[1]);
        join(m.cabin,c,g); join(m.glow,b,g); join(m.shell,mirror,g); join(m.fixedGlass,pane,g);
        for(int i=0;i<2;++i) {
            // Print on a door goes with the door: it is trim there, not a light.
            for(auto& v:lit[i].verts) v.uv[0]=-float(Cover::Polymer);
            join(m.panel[i?PanelDoorR:PanelDoorL],panel[i],g);
            join(m.panel[i?PanelDoorR:PanelDoorL],lit[i],g);
        }
    }
    static void body(Design& d) { soraCab::paintRoof(d); soraCab::tailPipes(d); soraCab::glassSeal(d); soraCab::noseDucts(d); }
};
