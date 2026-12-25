// The head as real topology: the CC0 head of MakeHuman, fitted to the portraits
// by tools/people_look/fit_head.js, which writes makehuman/<who>.cage. Here the
// cage is subdivided, unwrapped by its own islands, painted from the plates and
// told how it moves. Included by head.h inside namespace portrait, after live.inl.
//
// World millimetres round (0, 1.678, 0), as in live.inl.
//
// Level 0: the cage twice subdivided round eyes, lips, nose and ears, once
// elsewhere. Level 1: once everywhere. Level 2: the cage itself.

struct CageVert { Vec3 p; float lip=0, ear=1, rim=0, lid=0; };         // lip: 1 upper .. -1 lower; ear: distance from its middle in the unwrap; rim: inside of a lid; lid: millimetres of skin to its edge
struct CageFace { int kind; std::array<int,4> v; std::array<std::array<float,2>,4> uv; };   // kind: 0 head, 1 lining of the mouth, 2 neck
struct Cage {
    std::vector<CageVert> v; std::vector<CageFace> f;
    std::vector<std::array<float,2>> up[2], lo[2], seam; Vec3 mouth; float corner=0;      // edges of the lids (left eye first, +x) and the line between the lips, by x
};
static std::vector<int> cageDrops;                              // faces of the neck a body with real topology draws itself
inline Cage readCage(const std::string& name) {
    auto path=std::filesystem::path(__FILE__).parent_path()/"makehuman"/(name+".cage");
    std::ifstream in(path); std::string line; std::getline(in,line); size_t nv=0,nf=0; Cage c; in>>nv>>nf;
    if (!in||nv<100||nv>100000||nf<100||nf>100000) throw std::runtime_error("Invalid head cage "+path.string());
    c.v.resize(nv); c.f.resize(nf);
    for (auto& q:c.v) in>>q.p.x>>q.p.y>>q.p.z>>q.lip>>q.ear>>q.rim>>q.lid;
    for (auto& q:c.f) { in>>q.kind; for (int& i:q.v) { in>>i; if (i<0||i>=(int)nv) throw std::runtime_error("Head cage "+name+": index out of range"); } for (auto& t:q.uv) in>>t[0]>>t[1]; }
    auto curve=[&](std::vector<std::array<float,2>>& l){ size_t n=0; in>>n; if (!in||n<2||n>200) throw std::runtime_error("Head cage "+name+": bad line"); l.resize(n); for (auto& q:l) in>>q[0]>>q[1]; };
    for (int s=0;s<2;++s) { curve(c.up[s]); curve(c.lo[s]); }
    curve(c.seam); in>>c.mouth.x>>c.mouth.y>>c.mouth.z;
    if (!in) throw std::runtime_error("Head cage "+name+" is truncated");
    float best=1e9f; for (auto& q:c.v) { const float d=sq(q.p.x-c.seam.back()[0])+sq(q.p.y-c.seam.back()[1]); if (q.p.z>50&&d<best) { best=d; c.corner=q.p.z; } }
    return c;
}
inline float along(const std::vector<std::array<float,2>>& l,float x) {
    if (x<=l.front()[0]) return l.front()[1];
    for (size_t i=1;i<l.size();++i) if (x<=l[i][0]) return lerpf(l[i-1][1],l[i][1],(x-l[i-1][0])/std::max(1e-5f,l[i][0]-l[i-1][0]));
    return l.back()[1];
}

inline float seamDepth(const Cage& c,float x) { return lerpf(c.mouth.z,c.corner,std::pow(saturate(std::abs(x/c.seam.back()[0])),2.2f)); }

// ------------------------------------------------------------- Catmull-Clark
struct Divided { std::vector<CageVert> v; std::vector<std::array<int,4>> mid; int faces; };   // corners moved, then edge points, then face points from `faces`
inline CageVert mixv(std::initializer_list<std::pair<const CageVert*,float>> l) {
    CageVert o; o.p=Vec3(0,0,0); o.ear=0; for (auto& q:l) { o.p=o.p+q.first->p*q.second; o.lip+=q.first->lip*q.second; o.ear+=q.first->ear*q.second; o.rim+=q.first->rim*q.second; o.lid+=q.first->lid*q.second; } return o;
}
inline Divided divide(const std::vector<CageVert>& v,const std::vector<CageFace>& f) {
    struct Edge { int a,b,n=0,i=0; int f[2]={-1,-1}; }; std::map<std::pair<int,int>,int> of; std::vector<Edge> e; Divided d; d.v=v; d.mid.resize(f.size());
    std::vector<CageVert> fp;
    for (size_t k=0;k<f.size();++k) {
        const auto& q=f[k].v; fp.push_back(mixv({{&v[q[0]],.25f},{&v[q[1]],.25f},{&v[q[2]],.25f},{&v[q[3]],.25f}}));
        for (int c=0;c<4;++c) { int a=q[c],b=q[(c+1)%4]; auto key=std::minmax(a,b); auto it=of.find(key); if (it==of.end()) { it=of.emplace(key,(int)e.size()).first; Edge n; n.a=a; n.b=b; e.push_back(n); } Edge& g=e[it->second]; if (g.n<2) g.f[g.n]=(int)k; ++g.n; d.mid[k][c]=it->second; }
    }
    const int base=(int)v.size();
    struct Sum { Vec3 f{0,0,0},m{0,0,0},b{0,0,0}; int nf=0,ne=0,nb=0; }; std::vector<Sum> s(v.size());
    for (Edge& g:e) {
        CageVert m=mixv({{&v[g.a],.5f},{&v[g.b],.5f}}), o=m; if (g.n==2) o.p=(m.p*2+fp[g.f[0]].p+fp[g.f[1]].p)*.25f; d.v.push_back(o);
        for (int i:{g.a,g.b}) { s[i].m=s[i].m+m.p; ++s[i].ne; if (g.n!=2) { s[i].b=s[i].b+m.p; ++s[i].nb; } }
    }
    for (auto& q:d.mid) for (int& i:q) i+=base;
    for (size_t k=0;k<f.size();++k) for (int i:f[k].v) { s[i].f=s[i].f+fp[k].p; ++s[i].nf; }
    for (int i=0;i<base;++i) {
        const Sum& q=s[i]; if (!q.nf) continue; const float n=(float)q.ne;
        if (q.nb) { if (q.nb==2) d.v[i].p=v[i].p*.5f+q.b*.25f; continue; }
        d.v[i].p=(q.f*(1.f/q.nf)+q.m*(2/n)+v[i].p*(n-3))*(1/n);
    }
    d.faces=(int)d.v.size(); for (auto& q:fp) d.v.push_back(q);
    return d;
}
inline std::array<float,2> half(const std::array<float,2>& a,const std::array<float,2>& b) { return {(a[0]+b[0])*.5f,(a[1]+b[1])*.5f}; }
inline std::vector<CageFace> split(const std::vector<CageFace>& f,const Divided& d) {
    std::vector<CageFace> o; for (size_t k=0;k<f.size();++k) {
        const CageFace& q=f[k]; const auto c=half(half(q.uv[0],q.uv[1]),half(q.uv[2],q.uv[3]));
        for (int i=0;i<4;++i) { int p=(i+3)%4; o.push_back({q.kind,{q.v[i],d.mid[k][i],d.faces+(int)k,d.mid[k][p]},{q.uv[i],half(q.uv[i],q.uv[(i+1)%4]),c,half(q.uv[p],q.uv[i])}}); }
    } return o;
}

struct FineCorner { int v; std::array<float,2> uv; };
struct Fine { std::vector<CageVert> v; std::vector<Vec3> n; std::vector<std::array<FineCorner,3>> t[3]; };
inline Fine refine(const Cage& c,int level) {
    Fine o; std::vector<CageVert> v=c.v; std::vector<CageFace> f=c.f;
    auto tri=[&](int kind,const FineCorner& a,const FineCorner& b,const FineCorner& d){ o.t[kind].push_back({a,b,d}); };
    auto quad=[&](const CageFace& q){ FineCorner k[4]; for (int i=0;i<4;++i) k[i]={q.v[i],q.uv[i]}; if (lengthSq(v[k[0].v].p-v[k[2].v].p)<=lengthSq(v[k[1].v].p-v[k[3].v].p)) { tri(q.kind,k[0],k[1],k[2]); tri(q.kind,k[0],k[2],k[3]); } else { tri(q.kind,k[0],k[1],k[3]); tri(q.kind,k[1],k[2],k[3]); } };
    if (level<2) { Divided d=divide(v,f); f=split(f,d); v=d.v; }
    if (level==0) {
        Divided d=divide(v,f); std::vector<uint8_t> fine(f.size(),0); std::map<int,int> edge;
        for (size_t k=0;k<f.size();++k) {
            const Vec3 p=d.v[d.faces+k].p; const float x=std::abs(p.x);
            fine[k]=f[k].kind==0&&(d.v[d.faces+k].ear<.0235f||(p.z>52&&((x<50&&p.y>-14&&p.y<19)||(x<34&&p.y>-90&&p.y<-26))));
            if (fine[k]) for (int i:d.mid[k]) edge[i]=1;
        }
        const std::vector<CageFace> all=split(f,d); const std::vector<CageFace> was=f; v=d.v;
        for (size_t k=0;k<was.size();++k) {
            if (fine[k]) { for (int i=0;i<4;++i) quad(all[k*4+i]); continue; }
            std::vector<FineCorner> rim; for (int i=0;i<4;++i) { rim.push_back({was[k].v[i],was[k].uv[i]}); if (edge.count(d.mid[k][i])) rim.push_back({d.mid[k][i],half(was[k].uv[i],was[k].uv[(i+1)%4])}); }
            if (rim.size()==4) { quad(was[k]); continue; }
            const FineCorner mid{d.faces+(int)k,all[k*4].uv[2]}; for (size_t i=0;i<rim.size();++i) tri(was[k].kind,mid,rim[i],rim[(i+1)%rim.size()]);
        }
    } else for (const CageFace& q:f) quad(q);
    o.v=v; o.n.assign(v.size(),Vec3(0,0,0));
    for (auto& l:o.t) for (auto& t:l) { const Vec3 a=v[t[0].v].p,b=v[t[1].v].p,d=v[t[2].v].p; const Vec3 g=cross(b-a,d-a); for (auto& k:t) o.n[k.v]=o.n[k.v]+g; }
    for (Vec3& q:o.n) q=normalizeSafe(q,Vec3(0,1,0));
    return o;
}

// -------------------------------------------------------------- how it moves
// Where a point of a lid goes when the eye shuts. Skin is laid out over the
// ball by its own length from the edge, so what hung over the lid unrolls.
inline Vec3 closing(const Cage& c,const CageVert& q,bool f) {
    const Vec3 p=q.p; const float sg=p.x<0?-1.f:1.f; const int e=p.x<0?1:0; const Vec3 ball=ballAt(f,sg); const float x0=c.up[e].front()[0],x1=c.up[e].back()[0];
    if (p.x<x0||p.x>x1||p.z<ball.z-3) return Vec3(0,0,0);
    const float yu=along(c.up[e],p.x),yl=along(c.lo[e],p.x),meet=lerpf(yl,yu,.14f),gap=yu-yl; if (gap<.05f) return Vec3(0,0,0);
    const bool lower=p.y<(yu+yl)*.5f; const float S=lower?6.f:(f?13.f:12.f), s=q.lid/S; if (s>=1) return Vec3(0,0,0);
    const float R=kBall+1.2f, dx=p.x-ball.x, r=std::sqrt(std::max(9.f,R*R-dx*dx)); const Vec3 a=p-ball;
    auto lift=[&](float y){ return std::asin(clampf((y-ball.y)/r,-.98f,.98f)); };
    const bool inside=q.rim>.2f; const float shut=lift(lower?meet-.1f:yl-.5f), top=lift(lower?yl-5:yu+7), side=std::min(p.x-x0,x1-p.x);
    if (inside) { const float t=shut+(lower?-.05f:.05f)*(1+2*q.rim),w=std::sqrt(std::max(1.f,sq(kBall+kLidGap)-dx*dx)); const Vec3 b(a.x,w*std::sin(t),w*std::cos(t)); return (b-a)*sst(0,1.6f,gap); }
    const float th=lerpf(shut,top,s), way=lerpf(r,clampf(std::sqrt(a.y*a.y+a.z*a.z),r+1.2f,r+5.f),s*s); Vec3 b(a.x,way*std::sin(th),way*std::cos(th)); const Vec3 n=normalize(b); b=n*std::max(length(b),kBall+(lower?1.f:1.45f)+cornea(n));
    // near the corners the eye is no opening any more and the ball falls away
    b=lerp(a,b,(1-sst(.42f,1.f,s))*sst(0,1.6f,gap)*lerpf(1.f,sst(0,7,side),sst(0,.35f,s)));
    return b-a;
}
// x: share of the jaw's turn, y: lip that draws off the teeth, z: inside of the mouth.
inline Vec3 speaking(const Cage& c,const CageVert& q,int kind,bool f) {
    const Vec3 k=stretch(f); const float skinShare=jawShare(q.p.x/k.x,q.p.y/k.y); if (q.p.z<30) return Vec3(kind==1?.5f:skinShare,0,kind==1?.8f:0);
    const float x=clampf(q.p.x,c.seam.front()[0],c.seam.back()[0]), rim=q.p.x>0?q.p.x/c.seam.back()[0]:q.p.x/c.seam.front()[0];
    const float open=std::pow(std::max(0.f,1-rim*rim),.60f), corner=.45f, side=sst(-.10f,.10f,q.lip), atLip=lerpf(corner+(1-corner)*open,corner*(1-open),side);
    if (kind==1) { const float in=sst(2.5f,11,seamDepth(c,q.p.x)-q.p.z); return Vec3(lerpf(atLip,q.lip>0?.0f:1.f,in*open),(q.lip>0?1.f:-1.f)*open*(1-in),.8f*in); }
    const float away=std::sqrt(sq(q.p.y-along(c.seam,x))+sq(q.p.x-x)), near_=1-sst(1.5f,15,away);
    return Vec3(lerpf(skinShare,atLip,near_),(side*2-1)*open*sq(1-saturate(away/13)),0);
}

// ----------------------------------------------------------------- the whole
inline void buildBase(bool f) {
    const std::string who=std::string(lead?"":"ped_")+(f?"woman":"man"); Cage c=readCage(who);
    if (!cageDrops.empty()) { std::vector<uint8_t> off(c.f.size(),0); for (int i:cageDrops) off.at((size_t)i)=1; std::vector<CageFace> f2; for (size_t i=0;i<off.size();++i) if (!off[i]) f2.push_back(c.f[i]); c.f=f2; }
    const Fine m=refine(c,LOD);
    if (lead&&LOD==0) cleanLids(f);
    if (LOD==0) { scalpSkin.clear(); for (auto& t:m.t[0]) { if (m.v[t[0].v].ear<.03f) continue; scalpSkin.push_back({metres(m.v[t[0].v].p),metres(m.v[t[1].v].p),metres(m.v[t[2].v].p)}); } }
    const PngImage* front=lead?&clean:nullptr;
    static const float size[3][2]={{.44f,.62f},{.060f,.050f},{.30f,.10f}};
    for (int kind=0;kind<3;++kind) {
        With q; G.shade=f?kShadeLiveWoman:kShadeLiveMan; if (kind) G.dens=.7f;
        Piece P; P.W=size[kind][0]; P.H=size[kind][1]; std::map<std::array<int,3>,uint32_t> have;
        for (auto& t:m.t[kind]) for (auto& k:t) {
            auto it=have.emplace(std::array<int,3>{k.v,(int)(k.uv[0]*40000+.5f),(int)(k.uv[1]*40000+.5f)},(uint32_t)P.v.size());
            if (it.second) {
                const CageVert& s=m.v[k.v]; Vtx o; o.p=metres(s.p); o.n=m.n[k.v]; o.u=k.uv[0]; o.v=k.uv[1]; o.a=o.u*P.W; o.b=o.v*P.H; o.edge=kind?0:s.rim>.01f?.5f+.5f*saturate(s.rim):.45f*std::exp(-s.lid/(lead?1.1f:2.6f)); o.d=0;
                o.motion=kind==0&&s.p.y>-25*stretch(f).y?closing(c,s,f):speaking(c,s,kind,f); P.v.push_back(o);
            }
            P.ix.push_back(it.first->second);
        }
        
        G.paint=[f,front,kind,c](const S& s,M& o) {
            S t=s; t.edge=0; const Vec3 l=mm(s.P); const int eye=l.x<0?1:0; const bool lower=l.y<.5f*(along(c.up[eye],l.x)+along(c.lo[eye],l.x));
            // what the plate shows right at the edge of a lid is lashes and iris: take the skin a little further out
            if (s.edge>.01f) t.P.y+=(lower?-.0011f:lead?.0011f:.0042f)*saturate(s.edge/.45f);
            t.u=.5f+std::atan2(l.x/73,(l.z+5)/92)/(2*kPi); paint(t,o,f,front);
            if (kind==1) {                                      // from the wet of the lip to the dark of the throat
                const float in=seamDepth(c,l.x)-l.z, wet=sst(0,5,in), dark=sst(12,38,in); const Vec3 red=f?Vec3(.60f,.24f,.23f):Vec3(.56f,.27f,.25f);
                o.c=lerp(o.c,red*(1+.07f*noise(s.P*700.f)),.35f+.65f*wet); o.c=lerp(o.c,Vec3(.34f,.12f,.11f),dark); o.r=lerpf(.36f,.24f,wet); o.h=.00003f*noise(s.P*900.f)*wet; o.ao=1; o.open=lerpf(.80f,.22f,dark); return;
            }
            if (l.z>60) o.open=.75f*sst(6,1,std::abs(l.y-along(c.seam,l.x)))*sst(c.seam.back()[0]+3,c.seam.back()[0]-3,std::abs(l.x));   // lips were baked closed
            if (!lower&&l.z>70) {                               // skin that lies in the fold while the eye is open
                const float off=l.y-along(c.up[eye],l.x), in=std::min(l.x-c.up[eye].front()[0],c.up[eye].back()[0]-l.x); o.open=std::max(o.open,.62f*sst(8,3,off)*sst(-1,4,in));
            }
            if (s.edge>.46f) {                                  // the wet edge of a lid and its inside
                const float e=sst(.47f,.70f,s.edge); const Vec3 rim=lower?lerp(o.c,Vec3(.62f,.36f,.32f),.6f):Vec3(.36f,.20f,.17f);
                o.c=lerp(o.c,lerp(rim,Vec3(.70f,.44f,.41f),sst(.80f,1.f,s.edge)),e); o.r=lerpf(o.r,.38f,e); o.h*=1-e; o.open=.42f*e;
            }
        };
        finalizePiece(P);
    }
}
inline void buildBaseParts(bool f) {
    const std::string who=std::string(lead?"":"ped_")+(f?"woman":"man"); const Cage c=readCage(who); G.shade=f?kShadeLiveWoman:kShadeLiveMan;
    for (int e=0;e<2;++e) {
        const float sg=e?-1.f:1.f; const Vec3 ball=ballAt(f,sg); const auto& up=c.up[e]; const auto& lo=c.lo[e];
        auto end=[&](bool outer){ return (sg>0)==outer?up.back():up.front(); }; const std::array<float,2> co=end(true),ci=end(false);
        auto on=[&](float x,float y,float r){ const float d=sq(x-ball.x)+sq(y-ball.y); return Vec3(x-ball.x,y-ball.y,std::sqrt(std::max(3.f,r*r-d))); };
        std::vector<Root> roots[2];
        for (int l=0;l<2;++l) for (int i=1;i<48;++i) {
            const float x=lerpf(co[0],ci[0],i/48.f), yu=along(up,x), yl=along(lo,x), y=l?yl:yu, meet=lerpf(yl,yu,.14f); const Vec3 p=on(x,y,kBall+1.45f), m1=on(x,l?meet:yl-.4f,kBall+1.75f);
            roots[l].push_back({p,normalize(p),normalize(p),normalize(m1)});
        }
        const Vec3 corner=ball+Vec3(ci[0]-ball.x,ci[1]-ball.y,7.2f); addEyeParts(ball,corner,co,ci,roots,f,sg);
    }
    addTeeth(c.mouth,f);
}
