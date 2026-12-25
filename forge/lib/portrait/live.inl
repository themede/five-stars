// What the face moves with: eyeballs, lids that slide over them, lashes, lips
// that part, teeth. Included by head.h inside namespace portrait.
//
// The head stays one lofted grid. At level 0 a window of its quads round each
// eye and round the mouth is taken out and a patch of rings is sewn into the
// hole: the outermost ring is the grid's own vertices, the innermost follows
// the edge of the lids (or the line between the lips) as traced on the plate.
// The coarser levels keep the whole grid and the painted eye, which is what a
// face nine metres away needs.
//
// The skin of the upper lid is as long as it has to be to cover the eye. At
// rest what does not show is folded up behind the crease, as in a real lid, so
// closing it unrolls skin and stretches nothing. Vtx::motion carries where a
// vertex goes when the eye shuts, or how much of the jaw it follows; the other
// half of this file is moveFace() in shaders/common.hlsli.
//
// Millimetres here are WORLD millimetres round (0, 1.678, 0): an eyeball is
// round, whatever stretch() does to the head.

// The same numbers are in common.hlsli faceBall().
inline Vec3 ballAt(bool f,float sg) { return f ? Vec3(29.0f*sg,1.0f,70.2f) : Vec3(30.0f*sg,.6f,72.6f); }
static constexpr float kBall=12.f, kLidGap=.15f;
// How far the cornea stands proud of the ball in direction n, for an eye that looks along g.
inline float cornea(const Vec3& n,const Vec3& g=Vec3(0,0,1)) { return 1.04f*saturate(1-2*(1-dot(n,g))/.24f); }
inline Vec3 mm(const Vec3& p) { return (p-Vec3(0,1.678f,0))*1000.f; }
inline Vec3 metres(const Vec3& p) { return Vec3(0,1.678f,0)+p*.001f; }

// ------------------------------------------------------- traced on the plates
typedef std::vector<std::array<float,2>> Line;                   // texels of a lead plate
struct EyeLines { Line up, lo, crease; };                        // each from the outer corner to the inner one
inline const EyeLines& eyeLines(bool f,float sg) {
    static const EyeLines L[4]={
     {{{410,588},{415,585},{420,582.5f},{430,576},{440,569},{450,564},{460,562},{470,561},{480,560.5f},{490,561},{500,564},{510,571},{520,579},{530,586},{540,592},{550,598},{558,603}},
      {{410,588},{420,589},{430,593},{440,596.5f},{450,599},{460,600.5f},{470,601},{480,601},{490,600},{500,598},{510,596},{520,595.5f},{530,598},{540,600.5f},{550,602},{558,603}},
      {{392,589},{396,581},{402,574.5f},{410,570},{420,566},{430,563},{440,561},{450,559},{460,558},{470,557.5f},{480,557.5f},{490,558},{500,559},{510,561},{520,565},{530,570},{540,576},{550,584},{558,593},{564,602}}},
     {{{876,590},{870,587},{860,578},{850,573},{840,569},{830,567},{820,566},{810,565},{800,564},{790,566},{780,570},{770,577},{760,586},{750,593},{740,599},{732,606}},
      {{876,590},{870,590},{860,593},{850,596},{840,599},{830,601},{820,602},{810,602.5f},{800,601.5f},{790,600},{780,598},{770,597.5f},{757,600},{750,602},{740,603.5f},{732,606}},
      {{894,593},{890,585},{884,577.5f},{876,573},{870,570.5f},{860,567.5f},{850,565.5f},{840,564},{830,562.5f},{820,561.5f},{810,560.5f},{800,560},{790,560},{780,561},{770,564},{760,570},{750,578},{740,587},{732,597},{726,605}}},
     {{{383,578},{390,571},{400,563},{410,558},{420,554},{430,552},{440,551.5f},{450,551.5f},{460,552},{470,555},{480,560},{490,566},{500,575},{510,582},{520,587},{530,592},{540,601}},
      {{383,578},{390,583},{400,589},{410,593.5f},{420,596.5f},{430,598},{440,599},{450,599.5f},{460,599},{470,598},{480,596},{490,594},{500,593},{510,594},{520,597},{530,599},{540,601}},
      {{363,574},{366,563},{371,553},{378,546.5f},{390,541},{400,538},{410,535.5f},{420,534},{430,533},{440,533},{450,533.5f},{460,534.5f},{470,536},{480,539},{490,543},{500,549},{510,556},{520,564},{530,574},{540,588},{547,600}}},
     {{{878,578},{870,572},{860,564},{850,559},{840,555},{830,552},{820,551},{810,550.5f},{800,551},{790,551.5f},{780,554},{770,561},{760,570},{750,579},{740,583},{730,588},{722,597}},
      {{878,578},{870,582},{860,587.5f},{850,591.5f},{840,594.5f},{830,597},{820,598},{810,598.5f},{800,598},{790,597},{780,595},{770,593.5f},{760,592},{750,593},{740,596},{730,597},{722,597}},
      {{898,574},{895,563},{890,553},{883,546.5f},{870,541},{860,538},{850,536},{840,534.5f},{830,533.5f},{820,533},{810,533.5f},{800,534},{790,535},{780,537},{770,540.5f},{760,545},{750,552},{740,562},{730,573},{722,585},{715,596}}}};
    return L[(f?2:0)+(sg>0?0:1)];
}
inline const Line& lipLine(bool f) {                             // from +x to -x
    static const Line man={{503,961.5f},{512,962.5f},{520,964},{535,966},{560,965.5f},{600,966},{630,967.5f},{640,968.5f},{660,968.5f},{670,968},{690,966.5f},{720,965.5f},{750,965.5f},{770,965},{785,962.5f},{799,960}},
                      woman={{483,957},{490,956},{500,958.5f},{515,961},{535,964},{560,963},{580,962.5f},{600,964},{620,966},{635,967},{650,967},{665,965.5f},{680,963.5f},{700,962.5f},{725,963},{745,963},{760,960},{775,956.5f},{785,955}};
    return f ? woman : man;
}
// The inverse of the projection in paint(), to world millimetres.
inline std::array<float,2> offPlate(float px,float py,bool f) {
    float y;
    if (f) { y=(573-py)/6.28f; if (y<-62) y=-62-(py-962.36f)/5.37f; }
    else   { y=py<580?(580-py)/5.43f:(580-py)/6.19f; if (y<-62) y=-62-(py-963.78f)/5.91f; }
    float x=((f?630.f:643.f)+(f?5.f:6.f)*sst(0,-50,y)-px)/(f?5.51f:5.42f);
    return {x*stretch(f).x,y*stretch(f).y};
}
// A traced line as y over x, monotone cubic between its points.
struct Trace {
    std::vector<float> x,y,m;
    Trace(const Line& l,bool f) {
        for (auto& p:l) { auto q=offPlate(p[0],p[1],f); x.push_back(q[0]); y.push_back(q[1]); }
        if (x.front()>x.back()) { std::reverse(x.begin(),x.end()); std::reverse(y.begin(),y.end()); }
        size_t n=x.size(); std::vector<float> d(n-1); m.assign(n,0);
        for (size_t i=0;i+1<n;++i) d[i]=(y[i+1]-y[i])/(x[i+1]-x[i]);
        m[0]=d[0]; m[n-1]=d[n-2];
        for (size_t i=1;i+1<n;++i) m[i]=d[i-1]*d[i]<=0?0:2*d[i-1]*d[i]/(d[i-1]+d[i]);
    }
    float at(float t) const {
        t=clampf(t,x.front(),x.back()); size_t i=0; while (i+2<x.size() && x[i+1]<t) ++i;
        float h=x[i+1]-x[i],k=(t-x[i])/h,a=k*k,b=a*k;
        return (2*b-3*a+1)*y[i]+(b-2*a+k)*h*m[i]+(3*a-2*b)*y[i+1]+(b-a)*h*m[i+1];
    }
};

// ------------------------------------------------- the plate without its lashes
// Lashes painted on the skin of a lid would be drawn out across the closed eye.
// They grow as hair here, so what is dark between the edge of the lid and just
// above the crease is filled in from the skin beside it.
static PngImage clean;
inline void cleanLids(bool f) {
    clean=plate; const int W=plate.width; const std::vector<uint8_t>& src=plate.rgba;
    auto lum=[&](int x,int y){ auto p=&src[4*(y*W+x)]; return .3f*p[0]+.59f*p[1]+.11f*p[2]; };
    for (float sg:{1.f,-1.f}) {
        const EyeLines& e=eyeLines(f,sg);
        auto lineAt=[](const Line& l,float px) {
            bool up=l.front()[0]<l.back()[0]; size_t n=l.size();
            for (size_t i=0;i+1<n;++i) { auto a=l[i],b=l[i+1]; if (!up) std::swap(a,b); if (px>=a[0]&&px<=b[0]) return lerpf(a[1],b[1],(px-a[0])/(b[0]-a[0])); }
            return std::abs(px-l.front()[0])<std::abs(px-l.back()[0])?l.front()[1]:l.back()[1]; };
        const float out=sg>0?-1.f:1.f, cornerX=e.up.front()[0], innerX=e.up.back()[0], tail=f?62.f:22.f;
        const int x0=(int)std::min(cornerX+out*tail,innerX), x1=(int)std::max(cornerX+out*tail,innerX), y0=505, y1=606, w=x1-x0+1, h=y1-y0+1;
        std::vector<uint8_t> zone(w*h,0), hole(w*h,0);
        for (int y=y0;y<=y1;++y) for (int x=x0;x<=x1;++x) {
            float past=(x-cornerX)*out, in=std::abs(x-innerX), top,bottom;
            float c=lineAt(e.crease,(float)x);
            if (past>0) { top=f?c-46:c+2; bottom=f?lerpf(e.up.front()[1]+9,594,sst(0,30,past)):e.up.front()[1]+6; }
            else { top=f?c-lerpf(8,29,sst(20,62,in)):c+2.5f; bottom=lineAt(e.up,(float)x)+1; }
            zone[(y-y0)*w+x-x0]=y>=top && y<=bottom;
        }
        for (int y=0;y<h;++y) for (int x=0;x<w;++x) if (zone[y*w+x]) {
            std::vector<float> near_; for (int j=-26;j<=26;j+=4) for (int i=-26;i<=26;i+=4) {
                int X=x+i,Y=y+j; if (X<0||Y<0||X>=w||Y>=h||!zone[Y*w+X]) continue; near_.push_back(lum(x0+X,y0+Y)); }
            if (near_.empty()) continue;
            size_t k=(size_t)(near_.size()*.85f); if (k>=near_.size()) k=near_.size()-1; std::nth_element(near_.begin(),near_.begin()+k,near_.end());
            if (lum(x0+x,y0+y)<.86f*near_[k]) for (int j=-2;j<=2;++j) for (int i=-2;i<=2;++i) { int X=x+i,Y=y+j; if (X>=0&&Y>=0&&X<w&&Y<h&&zone[Y*w+X]) hole[Y*w+X]=1; }
        }
        // no hair above the zone or on the eye below may bleed into the filling
        std::vector<Vec3> c(w*h); std::vector<uint8_t> known(w*h,0); Vec3 mean(0,0,0); float n=0;
        for (int i=0;i<w*h;++i) if (zone[i]&&!hole[i]) { auto p=&src[4*((y0+i/w)*W+x0+i%w)]; c[i]=Vec3(p[0],p[1],p[2]); known[i]=1; mean=mean+c[i]; ++n; }
        mean=mean*(1/std::max(1.f,n));
        for (int i=0;i<w*h;++i) if (hole[i]) c[i]=mean;
        for (int pass=0;pass<700;++pass) for (int y=0;y<h;++y) for (int x=0;x<w;++x) if (hole[y*w+x]) {
            Vec3 s(0,0,0); float k=0; for (int d=0;d<4;++d) { int X=x+(d==0)-(d==1),Y=y+(d==2)-(d==3); if (X<0||Y<0||X>=w||Y>=h||!zone[Y*w+X]) continue; s=s+c[Y*w+X]; ++k; }
            if (k>0) c[y*w+x]=s*(1/k);
        }
        for (int y=0;y<h;++y) for (int x=0;x<w;++x) if (hole[y*w+x]) {           // the pores of the cheek below
            int X=x0+x,Y=y0+y+(f?115:95); float fine=0; for (int j=-3;j<=3;++j) for (int i=-3;i<=3;++i) fine+=lum(X+i,Y+j); fine=(lum(X,Y)-fine/49)*.6f;
            for (int k=0;k<3;++k) { float v=k==0?c[y*w+x].x:k==1?c[y*w+x].y:c[y*w+x].z; clean.rgba[4*((y0+y)*W+X)+k]=(uint8_t)clampf(v+fine,0,255); }
        }
    }
    if (const char* d=std::getenv("FORGE_PLATES")) { std::vector<uint8_t> px; for (size_t i=0;i<clean.rgba.size();++i) if (i%4!=3) px.push_back(clean.rgba[i]); writePng(std::string(d)+(f?"/clean_woman.png":"/clean_man.png"),W,clean.height,3,px); }
}

// ---------------------------------------------------- the finished head as a map
struct HeadSkin {
    int w=0,h=0; std::vector<Vec3> p,n;
    explicit HeadSkin(const Piece& g,int W,int H):w(W),h(H) { for (const Vtx& q:g.v) { p.push_back(mm(q.p)); n.push_back(q.n); } }
    const Vec3& v(int i,int j) const { return p[clampi(j,0,h)*(w+1)+(i+w)%w]; }
    static int clampi(int a,int lo,int hi) { return a<lo?lo:a>hi?hi:a; }
    Vec3 at(float i,float j) const {
        int a=(int)std::floor(i),b=(int)std::floor(j); float u=i-a,t=j-b; Vec3 r[4];
        for (int k=0;k<4;++k) { const Vec3 q[4]={v(a-1,b-1+k),v(a,b-1+k),v(a+1,b-1+k),v(a+2,b-1+k)}; r[k]=Vec3(Loft::cr(q[0].x,q[1].x,q[2].x,q[3].x,u),Loft::cr(q[0].y,q[1].y,q[2].y,q[3].y,u),Loft::cr(q[0].z,q[1].z,q[2].z,q[3].z,u)); }
        return Vec3(Loft::cr(r[0].x,r[1].x,r[2].x,r[3].x,t),Loft::cr(r[0].y,r[1].y,r[2].y,r[3].y,t),Loft::cr(r[0].z,r[1].z,r[2].z,r[3].z,t));
    }
    std::array<float,2> find(float x,float y) const {            // the point of the front with this x and y
        float best=1e9f; int bi=w/2,bj=h/2;
        for (int j=0;j<=h;++j) for (int i=w/4;i<=3*w/4;++i) { const Vec3& q=v(i,j); if (q.z<30) continue; float d=sq(q.x-x)+sq(q.y-y); if (d<best) { best=d; bi=i; bj=j; } }
        float i=(float)bi,j=(float)bj;
        for (int k=0;k<14;++k) {
            const float e=.02f; Vec3 q=at(i,j),a=(at(i+e,j)-at(i-e,j))*(.5f/e),b=(at(i,j+e)-at(i,j-e))*(.5f/e); float ex=x-q.x,ey=y-q.y,det=a.x*b.y-a.y*b.x;
            if (std::fabs(det)<1e-6f) break;
            i+=clampf((ex*b.y-ey*b.x)/det,-1,1); j+=clampf((a.x*ey-a.y*ex)/det,-1,1);
        }
        return {i,j};
    }
};

// A closed band of rings: ring 0 innermost, the last one on the head's own
// vertices. K columns, the first repeated at the end.
struct Rings {
    int K,R; std::vector<Vtx> v; Rings(int k,int r):K(k),R(r),v((k+1)*(r+1)) {}
    Vtx& at(int k,int r) { return v[r*(K+1)+k]; }
    void emit(float W,const std::vector<float>& b,const std::function<void()>& fix=nullptr) {
        for (int r=0;r<=R;++r) { at(K,r)=at(0,r); for (int k=0;k<=K;++k) { Vtx& q=at(k,r); q.u=(float)k/K; q.v=b[r]/b[R]; q.a=q.u*W; q.b=b[r]; } }
        Piece P; P.W=W; P.H=b[R]; std::vector<Vec3> n(v.size(),Vec3(0,0,0));
        for (int r=0;r<R;++r) for (int k=0;k<K;++k) {
            uint32_t a=r*(K+1)+k,c=a+1,d=a+K+1,e=d+1;
            for (auto t:{std::array<uint32_t,3>{a,c,e},std::array<uint32_t,3>{a,e,d}}) {
                Vec3 g=cross(v[t[1]].p-v[t[0]].p,v[t[2]].p-v[t[0]].p)*1e6f; for (uint32_t i:t) { P.ix.push_back(i); n[i]=n[i]+g; } }
        }
        // the head's winding decides which side is out
        float sign=0; for (int k=0;k<K;++k) sign+=dot(n[(R-1)*(K+1)+k],at(k,R).n);
        for (int r=0;r<R;++r) for (int k=0;k<=K;++k) { Vec3 g=n[r*(K+1)+k]; if (k==0||k==K) g=n[r*(K+1)]+n[r*(K+1)+K]; at(k,r).n=normalizeSafe(g*(sign<0?-1.f:1.f),Vec3(0,0,1)); }
        if (fix) fix();
        P.v=v; finalizePiece(P);
    }
};
// The border of a window [i0,i1]x[j0,j1] of the grid as a loop that starts in
// the middle of the side `first` and goes over the top; both halves have n columns.
struct Window {
    int i0,i1,j0,j1;
    int half() const { return (i1-i0)+(j1-j0); }
    std::array<int,2> border(int k,bool fromHigh) const {
        const int ni=i1-i0,nj=(j1-j0)/2,jm=j0+nj,n=half(); k%=2*n; const bool low=k>n; int q=low?2*n-k:k;     // q: along either half from the first side
        int i,j; if (q<=nj) { i=0; j=q; } else if (q<=nj+ni) { i=q-nj; j=nj; } else { i=ni; j=n-q; }
        return {fromHigh?i1-i:i0+i,low?jm-j:jm+j};
    }
};
inline Window windowOf(const HeadSkin& H,float xa,float xb,float ya,float yb) {
    float lo[2]={1e9f,1e9f},hi[2]={-1e9f,-1e9f};
    for (float x:{xa,xb}) for (float y:{ya,yb}) { auto q=H.find(x,y); for (int k=0;k<2;++k) { lo[k]=std::min(lo[k],q[k]); hi[k]=std::max(hi[k],q[k]); } }
    Window w{(int)std::floor(lo[0]),(int)std::ceil(hi[0]),(int)std::floor(lo[1]),(int)std::ceil(hi[1])}; if ((w.j1-w.j0)&1) ++w.j1; return w;
}
// Quads of the window are kept for the atlas alone.
inline void cutWindow(Piece& g,int w,const Window& c) {
    size_t out=0;
    for (size_t t=0;t+2<g.ix.size();t+=3) {
        int lo=1<<30,hi=-1,jl=1<<30,jh=-1; for (int k=0;k<3;++k) { int id=(int)g.ix[t+k],i=id%(w+1),j=id/(w+1); lo=std::min(lo,i); hi=std::max(hi,i); jl=std::min(jl,j); jh=std::max(jh,j); }
        const bool in=lo>=c.i0&&hi<=c.i1&&jl>=c.j0&&jh<=c.j1; const uint32_t a=g.ix[t],b=g.ix[t+1],d=g.ix[t+2];
        if (in) g.ghost.insert(g.ghost.end(),{a,b,d}); else { g.ix[out++]=a; g.ix[out++]=b; g.ix[out++]=d; }
    }
    g.ix.resize(out);
}

// ------------------------------------------------------------- how a jaw pulls
// Share of the jaw's turn a point of the face takes, local millimetres. The
// shader has the same function for the grid: common.hlsli jawShare().
inline float jawShare(float x,float y) {
    float dx=std::max(0.f,std::abs(x)-26), b=4+.95f*dx;
    return sst(b,-b,y+62);
}

// ---------------------------------------------------------------------- an eye
inline float smax(float a,float b,float k) { float h=saturate(.5f+.5f*(a-b)/k); return lerpf(b,a,h)+k*h*(1-h); }
inline Vec3 swing(const Vec3& a,const Vec3& b,float angle) {     // from direction a towards b by an angle
    Vec3 s=normalizeSafe(b-a*dot(a,b),Vec3(0,1,0)); return a*std::cos(angle)+s*std::sin(angle);
}
inline Vec3 turnTo(const Vec3& v,const Vec3& a,const Vec3& b) {  // the shortest rotation that takes direction a to b, applied to v
    Vec3 c=cross(a,b); float d=dot(a,b); return v*d+cross(c,v)+c*(dot(c,v)/(1+d));
}

struct Root { Vec3 p,n,m,m1; };                              // of a lash: place, way out, and the edge of the lid open and shut, all from the ball
// What sits in the opening of an eye. co and ci are its corners, outer and inner.
inline void addEyeParts(const Vec3& ball,const Vec3& corner,const std::array<float,2>& co,const std::array<float,2>& ci,const std::vector<Root> (&roots)[2],bool f,float sg) {
    // the pink corner by the nose
    {
        const Vec3 c=corner+Vec3((co[0]-ci[0])*.10f,.25f,-1.0f); const float a=std::atan2(co[1]-ci[1],std::abs(co[0]-ci[0]))*(co[0]>ci[0]?1:-1)*.3f;
        With z; G.group=64; G.dens=.6f; G.paint=[](const S& s,M& m){ m.c=Vec3(.77f,.53f,.49f)*(1+.10f*noise(s.P*1500.f)); m.r=.24f; m.h=.00006f*noise(s.P*1700.f); };
        addGrid(18,10,.010f,.005f,true,[=](float u,float v){ float p=2*kPi*u,q=kPi*(v-.5f); Vec3 d(std::cos(q)*std::cos(p)*2.3f,std::sin(q)*1.25f,std::cos(q)*std::sin(p)*1.1f); d=Vec3(d.x*std::cos(a)-d.y*std::sin(a),d.x*std::sin(a)+d.y*std::cos(a),d.z); return metres(c+d); },nullptr);
        for (Vtx& v:PCS.back().v) { v.motion=Vec3(0,0,0); v.n=normalizeSafe(mm(v.p)-c,Vec3(0,0,1)); }  windByNormals(PCS.back());
    }

    // the ball itself, looking straight ahead; the shader turns it and paints it
    {
        With z; G.shade=f?kShadeBallWoman:kShadeBallMan; G.group=64; G.dens=.25f; G.paint=[](const S&,M& m){ m.c=Vec3(.78f,.74f,.72f); m.r=.1f; };
        addGrid(40,26,.03f,.02f,true,[=](float u,float v){ float th=2.0f*(v<.45f?v*1.2f:.54f+(v-.45f)*.8364f),a=2*kPi*u; Vec3 d(std::sin(th)*std::cos(a),std::sin(th)*std::sin(a),std::cos(th)); return metres(ball+d*(kBall+cornea(d))); },nullptr);
        for (Vtx& v:PCS.back().v) v.n=normalizeSafe(mm(v.p)-ball,Vec3(0,0,1)); windByNormals(PCS.back());   // the shader works out the cornea's own
    }

    // lashes: tapered blades in small bundles, stuck to the lid by the root
    {
        With z; G.group=64; G.dens=.3f; const Vec3 ink=f?Vec3(.075f,.045f,.035f):Vec3(.115f,.075f,.055f); G.paint=[=](const S&,M& m){ m.c=ink; m.r=.78f; };
        Piece P; P.W=.012f; P.H=.012f;
        for (int low=0;low<2;++low) {
            const auto& r=roots[low]; const int count=LOD>0||r.size()<2?0:low?(f?30:0):(f?112:74);
            for (int i=0;i<count;++i) {
                float h1=hf(i,low,sg>0?3:5),h2=hf(i,low+7,sg>0?11:13),h3=hf(i,low+3,sg>0?17:19);
                const float tufts=low?9.f:f?24.f:19.f; float s=(i+1.1f*h1)/count, bundle=(std::floor(s*tufts)+.5f)/tufts, lead_=lerpf(s,bundle,1.6f);
                float place=lerpf(.03f,low?.80f:.86f,lerpf(s,bundle,.35f)), at=place*(r.size()-1); int a=std::min((int)r.size()-2,(int)at); float b=at-a;
                Vec3 p=lerp(r[a].p,r[a+1].p,b), out=normalize(lerp(r[a].n,r[a+1].n,b)), m0=normalize(lerp(r[a].m,r[a+1].m,b)), m1=normalize(lerp(r[a].m1,r[a+1].m1,b));
                float len=(low?3.4f:f?8.0f:4.9f)*(.50f+.65f*h2)*lerpf(.55f,1.f,sst(0,.45f,1-place))*lerpf(.75f,1,sst(0,.08f,place));
                float fan=sg*(lerpf(.85f,-.45f,lead_)+.42f*(h3-.5f));
                Vec3 up_=low?Vec3(0,-1,0):Vec3(0,1,0), d0=normalize(out*1.f+Vec3(fan*.55f,0,0)+up_*(low?.30f:.18f)), d1=normalize(up_*(low?.95f:1.f)+Vec3(fan,0,low?.55f:.35f));
                const int N=6; Vec3 c=p-out*.35f; const uint32_t first=(uint32_t)P.v.size(); const float wide=(low?.055f:f?.082f:.070f)*(.8f+.4f*h1);
                for (int j=0;j<=N;++j) {
                    float t=j/float(N); Vec3 dir=normalize(lerp(d0,d1,sst(-.15f,1.05f,t))); if (j) c=c+dir*(len/N);
                    Vec3 side=normalizeSafe(cross(dir,Vec3(0,0,1)),Vec3(1,0,0)); float r_=wide*std::pow(1-t*.97f,.7f);
                    for (int k=0;k<2;++k) { Vtx q; Vec3 a_=c+side*(k?r_:-r_); q.p=metres(ball+a_); q.motion=turnTo(a_,m0,m1)-a_; q.n=normalizeSafe(out*.6f+up_*.5f,out); q.u=(i%16+.2f+.6f*k)/16; q.v=(i/16%16+.1f+.8f*t)/16; q.a=q.u*P.W; q.b=q.v*P.H; P.v.push_back(q); }
                    if (j) { uint32_t a_=first+2*j-2; P.ix.insert(P.ix.end(),{a_,a_+1,a_+3,a_,a_+3,a_+2}); }
                }
            }
        }
        finalizePiece(P);
    }
}

inline void addEye(const HeadSkin& H,const Window& win,bool f,float sg) {
    const Vec3 ball=ballAt(f,sg); const EyeLines& e=eyeLines(f,sg);
    const Trace up(e.up,f),lo(e.lo,f),fold(e.crease,f);
    const auto co=offPlate(e.up.front()[0],e.up.front()[1],f),ci=offPlate(e.up.back()[0],e.up.back()[1],f);
    const auto eo=offPlate(e.crease.front()[0],e.crease.front()[1],f),ei=offPlate(e.crease.back()[0],e.crease.back()[1],f);
    const int n=win.half(),K=2*n;
    // On the ball where there is one; the corners lie on the head, a little in.
    auto seat=[&](float x,float y) {
        const auto ij=H.find(x,y); const float in=(ball.x-x)*sg;     // towards the nose the head stands well in front of the ball
        float zs=std::min(H.at(ij[0],ij[1]).z-1.3f-ball.z,in>0?7.6f:99.f), r2=sq(x-ball.x)+sq(y-ball.y), r=kBall+kLidGap, zb=-50;
        for (int k=0;k<4;++k) { if (r*r<=r2) { zb=-50; break; } zb=std::sqrt(r*r-r2); r=kBall+kLidGap+cornea(normalize(Vec3(x-ball.x,y-ball.y,zb))); }
        return Vec3(x-ball.x,y-ball.y,smax(zb,zs,.8f));
    };
    enum { BACK=2, PLATE=17, SKIN=9 }; const int R=BACK+PLATE+SKIN, RC=BACK+PLATE;     // ring RC is the crease
    Rings g(K,R); std::vector<Vec3> under(K+1),tone(K+1); std::vector<float> rowLen(R+1,0);
    std::vector<Root> roots[2];
    for (int k=0;k<K;++k) {
        const bool lower=k>n; const float s=(lower?2*n-k:k)/(float)n, mid=std::sin(kPi*s);
        const float t=lerpf(s,.5f-.5f*std::cos(kPi*s),.55f), x=lerpf(co[0],ci[0],t), xc=lerpf(eo[0],ei[0],t);
        const bool end=k==0||k==n;
        Vec3 M=end?seat(x,k?ci[1]:co[1]):seat(x,(lower?lo:up).at(x)), M1=end?M:seat(x,lerpf(lo.at(x),up.at(x),.14f));
        // the crease above, or a line three millimetres below the lower lid
        float yc=fold.at(xc); if (lower) { float edge=lo.at(clampf(xc,std::min(co[0],ci[0]),std::max(co[0],ci[0]))); yc=lerpf(edge-3.2f,lerpf(eo[1],ei[1],t),sst(.35f,0,mid)); }
        else if (!end) yc=std::max(yc,up.at(x)+.35f*mid);
        const auto cij=H.find(xc,yc); Vec3 C0=H.at(cij[0],cij[1])-ball,C=C0; const float oC=lower?1.3f:1.9f;
        { float r=kBall+kLidGap+cornea(normalize(C))+oC, r2=sq(C.x)+sq(C.y); const float in=-C.x*sg; C.z=lerpf(C.z,std::min(C.z,M.z+1.5f),sst(-1,10,in)); if (r*r>r2) C.z=smax(C.z,std::sqrt(r*r-r2),.5f); }   // straight out, or the skin would fold
        Vec3 C1=C; if (lower) C1=C+(M1-M)*.45f; else { Vec3 d=swing(normalize(C),normalize(M1),1.3f*mid/kBall); C1=d*(length(C)-.5f*mid); }
        auto base=[&](const Vec3& p,float o) { return std::max(kBall+kLidGap,length(p)-cornea(normalize(p))-o); };
        auto on=[&](const Vec3& a,const Vec3& b,float h,float o) {
            Vec3 da=normalize(a),db=normalize(b); float full=std::acos(clampf(dot(da,db),-1,1)),q=full>1e-4f?h/(full*kBall):0;
            Vec3 d=swing(da,db,h/kBall); return d*(lerpf(length(a)-cornea(da),base(b,oC),saturate(q))+cornea(d)+o); };
        const float V=kBall*std::acos(clampf(dot(normalize(M),normalize(C)),-1,1)), L=std::max(V,kBall*std::acos(clampf(dot(normalize(M1),normalize(C1)),-1,1))), T=(L-V)*.5f;
        const float L1=kBall*std::acos(clampf(dot(normalize(M1),normalize(C1)),-1,1)), lipFrom=lerpf(.3f*L,V+T,saturate(T)), chamfer=std::min(.9f,std::min(.3f*L,.8f*V+.15f));
        auto put=[&](int r,const Vec3& a,const Vec3& b) { Vtx& q=g.at(k,r); q.p=metres(ball+a); q.motion=b-a; };
        // behind the edge the lining turns back onto the ball, which closes the corner by the nose
        auto lining=[&](const Vec3& a,int r) { if (r) return a+Vec3(0,0,-1.8f); Vec3 d(a.x*.55f,a.y*.55f,0); d.z=std::sqrt(sq(10.6f)-sq(d.x)-sq(d.y)); return d; };
        for (int r=0;r<2;++r) put(r,lining(M,r),lining(M1,r));
        for (int r=0;r<=PLATE;++r) {
            float a=r==0?0:r==1?chamfer*.5f:lerpf(chamfer,L,(r-2)/float(PLATE-2)), o=1.05f*std::sqrt(saturate(a/chamfer));
            float h=a; if (T>.05f) { float c=V+T,w=std::min(.6f,T); h=c+w-std::sqrt(sq(a-c)+w*w)-(w-std::sqrt(w*w))*0.f; h=std::min(h,a); }
            float lip=sst(lipFrom,L,a), o0=lerpf(o,oC,lip), o1=lerpf(o,oC-.5f,sst(.3f*L,L,a));
            float h1=a<chamfer?a*.14f:lerpf(chamfer*.14f,L1,(a-chamfer)/std::max(.01f,L-chamfer));
            Vec3 p0=r==PLATE?C:on(M,C,h,o0), p1=r==PLATE?C1:on(M1,C1,h1,o1);
            if (r==0) { p0=M; p1=M1; }
            put(BACK+r,p0,p1); Vtx& q=g.at(k,BACK+r);
            q.edge=lower||r==PLATE?0:sst(V-.2f,V+.8f,a)*saturate(T*1.5f); q.d=0;
            if (r==1&&!end) roots[lower].push_back({p0,normalize(p0),normalize(M),normalize(M1)});
        }
        const auto b=win.border(k,sg>0);
        for (int r=1;r<=SKIN;++r) {
            float w=std::pow(r/float(SKIN),1.15f),keep=sq(1-w); Vtx& q=g.at(k,RC+r);
            if (r==SKIN) { q.p=metres(H.v(b[0],b[1])); q.n=H.n[b[1]*(H.w+1)+b[0]]; q.motion=Vec3(0,0,0); continue; }
            Vec3 a=H.at(lerpf(cij[0],(float)b[0],w),lerpf(cij[1],(float)b[1],w))+(C-C0)*keep; q.p=metres(a); q.motion=(C1-C)*keep;
        }
        under[k]=ball+C0;
        if (!lower) for (int r=1;r<=R;++r) rowLen[r]+=length(g.at(k,r).p*1000.f+g.at(k,r).motion-g.at(k,r-1).p*1000.f-g.at(k,r-1).motion)/(n+1);
    }
    under[K]=under[0];
    // The skin nobody sees while the eye is open takes the colour of the lid, evened out along it.
    {
        std::vector<Vec3> raw(K);
        for (int k=0;k<K;++k) {
            Vec3 s_(0,0,0); int c_=0; for (float d=-1.5f;d<=.1f;d+=.4f) for (int e_=-2;e_<=2;++e_) { S t; const Vec3 p=under[k]+Vec3(e_*.5f,k<=n?(f?d:d-.3f):0,0); t.P=metres(p); t.N=Vec3(0,0,1); t.a=t.b=t.edge=t.d=0; t.ao=1; t.W=t.H=1; t.v=.5f; t.u=.5f+std::asin(clampf(p.x/73.f,-1,1))/(2*kPi); M m_; paint(t,m_,f,&clean); s_=s_+m_.c; ++c_; }
            raw[k]=s_*(1.f/c_);
        }
        for (int k=0;k<=K;++k) { Vec3 s_(0,0,0); float w_=0; for (int d=-14;d<=14;++d) { int q_=(k%K)+d; if (q_<0||q_>n) continue; float g_=bell(d/8.f); s_=s_+raw[q_]*g_; w_+=g_; } tone[k]=w_>0?s_*(1/w_):skin(f); }
    }
    for (int r=1;r<=R;++r) rowLen[r]=rowLen[r-1]+rowLen[r]*.001f;
    const float vM=rowLen[BACK]/rowLen[R],vF=rowLen[BACK+2]/rowLen[R],vC=rowLen[RC]/rowLen[R];
    With q; G.shade=f?kShadeLiveWoman:kShadeLiveMan; G.dens*=1.45f;
    G.paint=[=](const S& s,M& m) {
        S t=s; auto grid=[&](const Vec3& p){ t.P=p; t.u=.5f+std::asin(clampf((p.x)*1000/73.f,-1,1))/(2*kPi); };
        const bool lower=s.u>.5f; float side=lower?2-2*s.u:2*s.u, mid=std::sin(kPi*side);
        grid(s.P); paint(t,m,f,&clean); m.r+=.17f*spot((std::abs(s.P.x)*1000-std::abs(ball.x)),s.P.y*1000-1678,12,5);
        if (s.edge>0) {
            // skin nobody sees while the eye is open: the colour just above the crease, thinner and pinker
            float c=s.u*K; int a=std::min(K-1,int(c));
            Vec3 skinHere=lerp(lerp(tone[a],tone[a+1],c-a),mulv(skin(f),f?Vec3(.90f,.86f,.93f):Vec3(.86f,.85f,.96f)),.5f)*(1+.028f*noise(s.P*2600.f)+.030f*noise(Vec3(s.u*90,s.v*26,3)));
            skinHere=skinHere*(lerpf(.72f,1.f,sst(vC,vF+.55f*(vC-vF),s.v))*lerpf(.72f,1.f,sst(.0f,.55f,mid))*(1-.06f*sst(.25f,.6f,noise(Vec3(s.u*34,s.v*46+1.5f*noise(Vec3(s.u*20,1,2)),9)))));
            m.c=lerp(m.c,skinHere,s.edge); m.r=lerpf(m.r,.50f,s.edge); m.h=lerpf(m.h,.00004f*noise(Vec3(s.u*150,s.v*40,7)),s.edge);
        }
        m.ao=std::min(1.f,m.ao)/std::max(.06f,s.ao)*lerpf(s.ao,.96f,std::max(s.edge,sst(vF*1.05f,vF*.9f,s.v)));
        if (!lower) { float line=bell((s.v-vC)/(.030f))*mid; m.c=m.c*(1-(f?.30f:.22f)*line); }
        float wet=sst(vF,vM+.25f*(vF-vM),s.v);                    // the edge of a lid, and behind it
        Vec3 edge=lower?lerp(m.c,Vec3(.70f,.43f,.39f),.35f):Vec3(.30f,.17f,.14f); m.c=lerp(m.c,edge,wet); m.r=lerpf(m.r,.42f,wet);
        if (!lower) m.c=m.c*(1-.55f*bell((s.v-vF)/(.022f))*sst(0,.25f,mid));       // where the lashes stand
        if (s.v<vM) { m.c=lerp(Vec3(.76f,.62f,.59f),Vec3(.70f,.44f,.41f),sst(0,vM,s.v)); m.r=.35f; m.h=0; m.ao=.8f/std::max(.06f,s.ao); }
    };
    // What is folded away is lit as it will lie when the eye is shut; the lip of
    // the fold takes the normal of the skin above it.
    g.emit(.100f,rowLen,[&] {
        for (int k=0;k<=K;++k) {
            auto shutDir=[&](int r){ const Vtx& q=g.at(k,r); return normalize(q.p*1000.f-Vec3(0,1678,0)+q.motion-ball); };
            g.at(k,RC).n=normalizeSafe(g.at(k,RC+1).n+shutDir(RC)*.5f,g.at(k,RC+1).n);
            for (int r=BACK+2;r<RC;++r) { Vtx& q=g.at(k,r); float w=std::max(q.edge,sst(.6f,1.f,(r-BACK)/float(PLATE))); q.n=normalizeSafe(lerp(q.n,shutDir(r),w),shutDir(r)); }
        }
    });

    addEyeParts(ball,ball+seat(ci[0],ci[1]),co,ci,roots,f,sg);
}

// -------------------------------------------------------------------- the mouth
// Teeth and tongue behind mid, the middle of the line between the lips.
inline void addTeeth(const Vec3& mid,bool f) {
    // teeth: one strip per jaw, bent round the arch, each crown its own swell
    static const float wide[]={8.6f,6.7f,7.8f,7.0f,6.8f,10,10}; static const float small[]={5.4f,5.9f,6.8f,7.0f,7.1f,10.5f,10};
    const float front=mid.z-(f?8.6f:9.2f), sy=mid.y;
    for (int low=0;low<2;++low) {
        const float* tw=low?small:wide; float total=0; for (int i=0;i<7;++i) total+=tw[i];
        const float hx=(low?23.5f:26.f)*(f?.93f:1.f), deep=low?30.f:33.f, dir=low?-1.f:1.f, edge=sy+(low?-1.1f:-1.7f), z0=front-(low?2.6f:0), size=f?.93f:1.f;
        auto arch=[=](float a) { a*=1.30f; return Vec3(hx*std::sin(a),0,z0-deep*(1-std::cos(a))); };
        auto crown=[=](float a,int& i) { float d=std::abs(a)*total; i=0; while (i<6&&d>tw[i]) d-=tw[i++]; return 2*d/tw[i]-1; };       // -1..1 across one tooth
        With z; G.group=64; G.dens=1.2f;
        G.paint=[=](const S& s,M& m) {
            int i; float a=2*s.u-1,c=crown(a,i), gum=.30f+.05f*c*c-.02f*(i==2), n1=noise(s.P*500.f);
            Vec3 enamel=lerp(Vec3(.86f,.80f,.71f),Vec3(.78f,.68f,.55f),sst(.68f,.30f,s.v)+.10f*(i>1)); if (s.v>.70f) enamel=enamel*.93f;
            enamel=enamel*(1+.03f*n1); enamel=enamel*(1-.45f*sst(.86f,1.f,std::abs(c)));
            float g=sst(gum+.015f,gum-.015f,s.v); m.c=lerp(enamel,Vec3(.63f,.31f,.29f)*(1+.08f*n1),g); m.r=lerpf(.24f,.34f,g); m.h=0;
            m.ao=(.90f-.66f*sst(.12f,.80f,std::abs(a)))*(1-.6f*sst(.72f,.9f,s.v))/std::max(.06f,s.ao);
        };
        addGrid(168,20,.110f*size,.020f,false,[=](float u,float v) {
            int i; float a=2*u-1,c=crown(a,i); Vec3 p=arch(a),q=arch(a+.01f),o=normalizeSafe(Vec3((q.z-p.z)*-1,0,(q.x-p.x)),Vec3(0,0,1)); if (o.z<0&&std::abs(a)<.3f) o=o*-1.f; if (dot(o,Vec3(p.x,0,p.z-(z0-deep)))<0) o=o*-1.f;
            float tall=(low?8.2f:9.6f)*(i==0?1.f:i==1?.93f:i==2?1.02f:.86f)*size, cusp=i==2?.9f*std::abs(c):i>4?.35f*std::cos(c*9.f):.45f*std::pow(std::abs(c),4.f);
            float isCrown=sst(.27f,.36f,v), gap=std::pow(std::abs(c),6.f)*isCrown, y,off;
            if (v<.70f) { float t=(.70f-v)/.70f; y=cusp*sst(.35f,0,t)+t*tall*1.55f; off=-.9f*sst(.12f,0,t)+.55f*std::sin(kPi*saturate(t*1.3f))*isCrown+.35f*(1-isCrown)-1.0f*gap; }
            else { float t=(v-.70f)/.30f; y=cusp*(1-t)+t*tall*.9f; off=-.9f-(i>2?6.5f:2.4f)*sst(0,.55f,t)+.6f*gap; }
            return metres(Vec3(p.x,edge+dir*(y+(low?2.2f:.8f)*sst(.35f,1,std::abs(a))),p.z)+o*off); },nullptr);
        for (Vtx& v:PCS.back().v) v.motion=Vec3(low?1.f:0.f,0,1);
        Piece& P=PCS.back(); if (dot(P.v[P.v.size()/2].n,Vec3(0,0,1))<0) flipPiece(P);
    }
    // the tongue
    {
        With z; G.group=64; G.dens=.8f; const Vec3 c(0,sy-8.5f,front-28.5f); 
        G.paint=[](const S& s,M& m){ m.c=Vec3(.66f,.33f,.31f)*(1+.10f*noise(s.P*900.f)+.06f*noise(s.P*2200.f)); m.r=.34f; m.h=.00010f*noise(s.P*1500.f); m.ao=lerpf(.12f,.60f,sst(.050f,.092f,s.P.z))/std::max(.06f,s.ao); };
        addGrid(32,18,.09f,.045f,true,[=](float u,float v){ float p=2*kPi*u,q=kPi*(v-.5f); Vec3 d(std::cos(q)*std::cos(p),std::sin(q),std::cos(q)*std::sin(p)); float groove=1.1f*bell(d.x/.16f)*saturate(d.y); return metres(c+Vec3(d.x*19.5f,d.y*6.5f-groove,d.z*24.f)); },nullptr);
        for (Vtx& v:PCS.back().v) { v.motion=Vec3(1,0,1); v.n=normalizeSafe(mm(v.p)-c,Vec3(0,1,0)); }  windByNormals(PCS.back());
    }
}

inline void addMouth(const HeadSkin& H,const Window& win,bool f) {
    const Trace seam(lipLine(f),f); const float xa=seam.x.back(),xb=seam.x.front(); const int n=win.half(),K=2*n;
    enum { IN=9, OUT=15 }; const int R=IN+OUT;
    static const float in[IN+1][4]={ {58,0,0,0},{44,10,.70f,.6f},{30,14,.86f,1},{18,13,.92f,1},{11,9,.96f,1},{8,5,.98f,1},{5.6f,2.6f,1,1},{3.2f,1.1f,1,1},{1.3f,.3f,1,1},{0,0,1,1} };    // back, away from the seam, width
    Rings g(K,R); std::vector<float> len(R+1,0);
    const auto cm=H.find(0,seam.at(0)); const Vec3 mid=H.at(cm[0],cm[1]);
    for (int k=0;k<K;++k) {
        const bool lower=k>n; const float s=(lower?2*n-k:k)/(float)n, t=lerpf(s,.5f-.5f*std::cos(kPi*s),.35f), x=lerpf(xa,xb,t), rim=x>0?x/xa:x/xb;
        const float open=std::pow(std::max(0.f,1-rim*rim),.60f), corner=.45f, sgn=lower?-1.f:1.f, w0=lower?corner+(1-corner)*open:corner*(1-open);
        const auto ij=H.find(x,seam.at(x)); const Vec3 M=H.at(ij[0],ij[1]);
        for (int r=0;r<=IN;++r) {
            const float* c=in[r]; Vec3 p(x*c[2],lerpf(mid.y,M.y,c[3])+sgn*c[1]*std::pow(open,.5f),M.z-c[0]*lerpf(.75f,1,open));
            if (r<=2) p.z=std::min(p.z,mid.z-c[0]);
            Vtx& q=g.at(k,r); q.p=metres(p); q.motion=Vec3(r?w0:.5f,sgn*open*(r>=7?1.f:r>=5?.5f:0.f),r>=IN?0:r==8?.05f:r==7?.2f:r==6?.5f:.8f);     // .8 at most: cheeks and lips take the lining along, 1 = teeth and tongue
        }
        const auto b=win.border(k,true); const Vec3 B=H.v(b[0],b[1]); const Vec3 kk=stretch(f); const float wB=jawShare(B.x/kk.x,B.y/kk.y);
        for (int r=1;r<=OUT;++r) {
            float w=std::pow(r/float(OUT),1.25f); Vtx& q=g.at(k,IN+r); q.motion=Vec3(lerpf(w0,wB,sst(0,1,w)),sgn*open*sq(1-w),0);
            if (r==OUT) { q.p=metres(B); q.n=H.n[b[1]*(H.w+1)+b[0]]; } else q.p=metres(H.at(lerpf(ij[0],(float)b[0],w),lerpf(ij[1],(float)b[1],w)));
        }
        for (int r=1;r<=R;++r) len[r]+=length(g.at(k,r).p-g.at(k,r-1).p)/K;
    }
    for (int r=1;r<=R;++r) len[r]=len[r-1]+len[r]*(r<=5?.35f:1);     // the throat needs few texels
    const float vS=len[IN]/len[R],vI=len[6]/len[R],vD=len[3]/len[R];
    std::vector<Vec3> lip(K+1); for (int k=0;k<=K;++k) lip[k]=g.at(k%K,IN+1).p;
    With q; G.shade=f?kShadeLiveWoman:kShadeLiveMan; G.dens*=1.15f;
    G.paint=[=](const S& s,M& m) {
        S t=s; auto grid=[&](const Vec3& p){ t.P=p; t.u=.5f+std::asin(clampf(p.x*1000/85.f,-1,1))/(2*kPi); };
        if (s.v>=vS) { grid(s.P); paint(t,m,f,&plate); m.ao=lerpf(1.f,1/std::max(.2f,s.ao)*.95f,sst(vS+.10f,vS,s.v)); return; }
        float c=s.u*K; int a=std::min(K-1,int(c)); grid(lerp(lip[a],lip[a+1],c-a)); paint(t,m,f,&plate);
        Vec3 wet=f?Vec3(.60f,.24f,.23f):Vec3(.56f,.27f,.25f); float deep=sst(vS,vI,s.v), dark=sst(vI,vD,s.v);
        m.c=lerp(m.c,wet*(1+.07f*noise(s.P*700.f)),.25f+.75f*sst(0,.6f,deep)); m.c=lerp(m.c,Vec3(.36f,.12f,.11f),dark); m.r=lerpf(.36f,.24f,deep); m.h=.00003f*noise(s.P*900.f)*deep;
        m.ao=lerpf(.80f,.24f,sst(vS,vD,s.v))/std::max(.06f,s.ao);
    };
    g.emit(.150f,len);

    addTeeth(mid,f);
}

// Called with the finished head as the last piece.
inline void enliven(int segments,int rows,bool f) {
    const size_t at=PCS.size()-1; const int w=lodDiv(segments,8),h=lodDiv(rows,3);
    if (LOD>0) { for (int k=0;k<12;++k) { Piece P; finalizePiece(P); } return; }      // the same pieces at every level, empty here
    cleanLids(f);
    const HeadSkin H(PCS[at],w,h);
    for (float sg:{1.f,-1.f}) {
        const EyeLines& e=eyeLines(f,sg); auto o=offPlate(e.crease.front()[0],560,f),i=offPlate(e.crease.back()[0],560,f);
        const Window win=windowOf(H,o[0]+sg*3.5f,sg*(f?5.8f:6.4f),-12.5f,f?13.f:12.f); cutWindow(PCS[at],w,win); addEye(H,win,f,sg);
        if (std::getenv("FORGE_FACE")) for (float dx=-14;dx<=14;dx+=4) { Vec3 b=ballAt(f,sg); auto q=H.find(b.x+dx,b.y); printf("[face] eye %+.0f dx %+5.1f skin z %.2f\n",sg,dx,H.at(q[0],q[1]).z); }
    }
    const Vec3 k=stretch(f); const Window win=windowOf(H,-36*k.x,36*k.x,-81*k.y,-49*k.y); cutWindow(PCS[at],w,win); addMouth(H,win,f);
    // Eyeballs, tongue and lining were given their normals; the triangles follow them.
    for (size_t i=at+1;i<PCS.size();++i) windByNormals(PCS[i]);
}
