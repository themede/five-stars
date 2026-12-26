// Vector: the cabin, after Tesla Cybertruck. Model assets/cars/vector.glb.
//
// The source has no inside at all, so everything here is made by hand: exact facets
// with narrow bevels between them. Heights are metres above the road.
//
//   sheet, hull, slab      the three ways a facet is made, below
//   dashboard, screen, rim, console, seats, bench, door, frame   one part each
namespace vectorCab {
using dialPrint::stroke;
using dialPrint::dialNumber;

struct Skin { Vec3 col; Cover mat; };
const Skin white   {{.590f,.605f,.612f},Cover::Polymer};    // the slab of the dash and its band in the doors
const Skin stone   {{.285f,.294f,.301f},Cover::Polymer};    // the facet under it
const Skin hide    {{.345f,.352f,.357f},Cover::Hide};       // seats
const Skin airy    {{.318f,.325f,.330f},Cover::Perforated}; // their middle
const Skin deck    {{.088f,.092f,.099f},Cover::Polymer};    // under the windscreen, pillars, roof
const Skin hard    {{.044f,.047f,.052f},Cover::Polymer};
const Skin floorMat{{.078f,.081f,.086f},Cover::Suede};
const Skin carpet  {{.040f,.042f,.045f},Cover::Suede};
const Skin grip    {{.021f,.023f,.026f},Cover::Hide};
const Skin gloss   {{.0055f,.007f,.010f},Cover::Lacquer};
const Skin satin   {{.47f,.51f,.57f},Cover::Brushed};
const Skin web     {{.052f,.055f,.060f},Cover::Cloth};
const Vec3 line(.62f,.86f,1.f);                             // the light along the edge
const Vec3 frost(.80f,.87f,.93f), dim(.17f,.20f,.23f), night(.0035f,.0055f,.008f);

struct P2 { float x,y; };
using Loop = std::vector<P2>;

// Where things are, metres above the road and along the car.
constexpr float kFloor=.541f, kLip=.800f, kEnd=.815f, kBend=.640f;
constexpr float kLine0=1.1765f, kLine1=1.1835f;             // the light runs at one height all round
constexpr float kPeakKw=190.f;

void tag(Mesh& m,size_t from,const Skin& s) { cover(m,from,s.mat); }

// Every corner of a polyline as a small arc `r` long on each side. A point just
// beyond each end of the arc keeps the facets between them flat in the light.
Loop rounded(const Loop& in,float r,bool closed) {
    if(r<.0015f) return in;
    Loop out;
    const int n=int(in.size());
    for(int i=0;i<n;++i) {
        const P2 b=in[i];
        if(!closed && (i==0 || i==n-1)) {out.push_back(b);continue;}
        const P2 a=in[(i+n-1)%n],c=in[(i+1)%n];
        float ux=a.x-b.x,uy=a.y-b.y,vx=c.x-b.x,vy=c.y-b.y;
        const float lu=std::hypot(ux,uy),lv=std::hypot(vx,vy);
        ux/=lu;uy/=lu;vx/=lv;vy/=lv;
        const float t=std::min(r,.42f*std::min(lu,lv)),e=.14f*std::min(t,.02f)+.0006f;
        out.push_back({b.x+ux*(t+e),b.y+uy*(t+e)});
        for(int k=0;k<=3;++k) {
            const float s=k/3.f,p=(1-s)*(1-s),w=s*s;
            out.push_back({b.x+t*(ux*p+vx*w),b.y+t*(uy*p+vy*w)});
        }
        out.push_back({b.x+vx*(t+e),b.y+vy*(t+e)});
    }
    return out;
}

// One triangle. Its normal counts by its area, so big facets stay flat and narrow bevels
// carry the turn of the light; the tiny ones where rings run together are kept.
void facet(Mesh& m,uint32_t a,uint32_t b,uint32_t c,Vec3 outside) {
    Vec3 n=cross(m.verts[b].pos-m.verts[a].pos,m.verts[c].pos-m.verts[a].pos);
    if(lengthSq(n)<1e-18f) return;
    if(dot(n,outside)<0) {n=n*-1.f;std::swap(b,c);}
    m.idx.insert(m.idx.end(),{a,b,c});
    n=n*1e4f;
    m.verts[a].nrm+=n;m.verts[b].nrm+=n;m.verts[c].nrm+=n;
}
// A grid of nu by nv quads through at(i,j), one smooth surface. `out` says which side
// is seen: a number for a quad's normal and its middle, summed over the whole.
template<class At,class Out>
void weave(Mesh& m,int nu,int nv,const Skin& s,bool ringU,bool ringV,At at,Out out) {
    const int cu=nu+(ringU?0:1),cv=nv+(ringV?0:1);
    const uint32_t base=uint32_t(m.verts.size());
    for(int j=0;j<cv;++j) for(int i=0;i<cu;++i) {
        SimpleVertex v{};
        v.pos=at(i,j);v.col=s.col;v.uv[0]=-float(s.mat);
        m.verts.push_back(v);
    }
    auto id=[&](int i,int j){return base+uint32_t((j%cv)*cu+i%cu);};
    auto normal=[&](int i,int j){
        return cross(m.verts[id(i+1,j+1)].pos-m.verts[id(i,j)].pos,m.verts[id(i,j+1)].pos-m.verts[id(i+1,j)].pos);
    };
    float side=0;
    for(int j=0;j<nv;++j) for(int i=0;i<nu;++i)
        side+=out(normal(i,j),(m.verts[id(i,j)].pos+m.verts[id(i+1,j+1)].pos)*.5f,i,j);
    side=side<0?-1.f:1.f;
    for(int j=0;j<nv;++j) for(int i=0;i<nu;++i) {
        const Vec3 n=normal(i,j)*side;
        const uint32_t a=id(i,j),b=id(i+1,j),c=id(i+1,j+1),d=id(i,j+1);
        facet(m,a,b,c,n);
        facet(m,a,c,d,n);
    }
}
template<class At>
void sheet(Mesh& m,int nu,int nv,const Skin& s,Vec3 seen,At at) {
    weave(m,nu,nv,s,false,false,at,[&](Vec3 n,Vec3,int,int){return dot(n,seen);});
}
void fan(Mesh& m,const Skin& s,Vec3 seen,const std::vector<Vec3>& p) {
    const uint32_t base=uint32_t(m.verts.size());
    Vec3 mid;
    for(const auto& q:p) mid+=q*(1.f/p.size());
    for(int i=-1;i<int(p.size());++i) {
        SimpleVertex v{};
        v.pos=i<0?mid:p[i];v.col=s.col;v.uv[0]=-float(s.mat);
        m.verts.push_back(v);
    }
    for(size_t i=0;i<p.size();++i) facet(m,base,base+1+uint32_t(i),base+1+uint32_t((i+1)%p.size()),seen);
}
// Closed rings one behind the other: a beam of any section.
void hull(Mesh& m,const Skin& s,const std::vector<std::vector<Vec3>>& ring,bool capA=true,bool capB=true) {
    const int n=int(ring[0].size()),k=int(ring.size())-1;
    std::vector<Vec3> mid;
    for(const auto& r:ring) {Vec3 c;for(const auto& p:r)c+=p*(1.f/n);mid.push_back(c);}
    weave(m,n,k,s,true,false,[&](int i,int j){return ring[j][i];},
        [&](Vec3 q,Vec3 p,int,int j){return dot(q,p-lerp(mid[j],mid[j+1],.5f));});
    if(capA) fan(m,s,mid[0]-mid[1],ring[0]);
    if(capB) fan(m,s,mid[k]-mid[k-1],ring[k]);
}
struct Frame {
    Vec3 o,u,v,n;
    Vec3 at(float a,float b,float h=0) const {return o+u*a+v*b+n*h;}
};
// Like the dials: x right, y up, the face looks back along the car.
Frame facing(Vec3 o,Quat q=flat) {return {o,rotate(q,X),rotate(q,Y),rotate(q,-Z)};}

// A plate or a cushion: `shape` seen from the front, `t` thick, its edge rolled over `r`,
// corners cut round `corner`, the middle standing `crown` proud. The crown rises with the
// distance from the edge, towards the long axis of the plate, so a cushion has a flat top.
void slab(Mesh& m,const Frame& f,const Loop& shape,float t,float r,float corner,const Skin& s,float crown=0,bool back=false) {
    Loop a=rounded(shape,std::max(corner,r*1.3f),true),p;
    for(size_t i=0;i<a.size();++i) {
        const P2 q=a[i],w=a[(i+1)%a.size()];
        const int cut=std::max(1,int(std::hypot(w.x-q.x,w.y-q.y)/(crown>0?.045f:.16f)));
        for(int k=0;k<cut;++k) p.push_back({lerpf(q.x,w.x,float(k)/cut),lerpf(q.y,w.y,float(k)/cut)});
    }
    const int n=int(p.size());
    float area=0;P2 c{0,0},lo=p[0],hi=p[0];
    for(int i=0;i<n;++i) {
        lo={std::min(lo.x,p[i].x),std::min(lo.y,p[i].y)};hi={std::max(hi.x,p[i].x),std::max(hi.y,p[i].y)};
        const P2 q=p[i],w=p[(i+1)%n];
        area+=q.x*w.y-w.x*q.y;c.x+=q.x/n;c.y+=q.y/n;
    }
    Loop in(n);
    for(int i=0;i<n;++i) {
        const P2 q=p[(i+n-1)%n],w=p[(i+1)%n];
        const float dx=w.x-q.x,dy=w.y-q.y,l=std::hypot(dx,dy)*(area>0?1.f:-1.f);
        in[i]={-dy/l,dx/l};
    }
    struct Row {float inset,h,toward;};
    std::vector<Row> row={{0,-t,0},{0,-r*1.15f,0},{0,-r,0},{.134f*r,-.5f*r,0},{.5f*r,-.134f*r,0},{r,0,0}};
    if(crown>0) for(float g:{.07f,.16f,.30f,.50f,.75f,.97f}) row.push_back({r,-1.f,g});
    else row.push_back({r*1.12f+.0008f,0,0});
    const float half=.5f*std::min(hi.x-lo.x,hi.y-lo.y);
    // Each side of the outline pulls the cover down by itself: no crease runs in from a corner.
    auto puff=[&](float x,float y){
        float k=1;
        for(size_t i=0;i<shape.size();++i) {
            const P2 q=shape[i],w=shape[(i+1)%shape.size()];
            const float l=std::hypot(w.x-q.x,w.y-q.y)*(area>0?1.f:-1.f);
            const float far_=((x-q.x)*(q.y-w.y)+(y-q.y)*(w.x-q.x))/l;
            k*=1-std::exp(-std::max(0.f,far_-r)/.024f);
        }
        return k;
    };
    auto spot=[&](int i,int j){
        const Row w=row[j];
        const float x=p[i].x+in[i].x*w.inset,y=p[i].y+in[i].y*w.inset;
        return P2{lerpf(x,clampf(x,std::min(lo.x+half,c.x),std::max(hi.x-half,c.x)),w.toward),
                  lerpf(y,clampf(y,std::min(lo.y+half,c.y),std::max(hi.y-half,c.y)),w.toward)};
    };
    auto at=[&](int i,int j){
        const P2 q=spot(i,j);
        return f.at(q.x,q.y,row[j].toward>0?crown*puff(q.x,q.y):row[j].h);
    };
    const int k=int(row.size())-1;
    const Vec3 mid=f.at(c.x,c.y,-.5f*t);
    const size_t first=m.verts.size();
    weave(m,n,k,s,true,false,at,[&](Vec3 q,Vec3 v,int,int){return dot(q,v-mid);});
    const size_t lid=m.verts.size();
    std::vector<Vec3> top;
    for(int i=0;i<n;++i) top.push_back(at(i,k));
    fan(m,s,f.n,top);
    if(crown>0) {
        // On the cushion the light follows the shape itself, not the long thin triangles.
        auto light=[&](P2 q){
            const float e=.002f;
            return normalize(f.n-f.u*(crown*(puff(q.x+e,q.y)-puff(q.x-e,q.y))/(2*e))-f.v*(crown*(puff(q.x,q.y+e)-puff(q.x,q.y-e))/(2*e)));
        };
        for(int j=0;j<=k;++j) if(row[j].toward>0) for(int i=0;i<n;++i) m.verts[first+j*n+i].nrm=light(spot(i,j));
        for(int i=0;i<n;++i) m.verts[lid+1+i].nrm=light(spot(i,k));
    }
    if(back) {
        std::vector<Vec3> low;
        for(int i=0;i<n;++i) low.push_back(at(i,0));
        fan(m,s,f.n*-1.f,low);
    }
}
Loop box(float x0,float x1,float y0,float y1) {return {{x0,y0},{x1,y0},{x1,y1},{x0,y1}};}
void plate(Mesh& m,const Frame& f,float x,float y,float w,float h,float t,float r,const Skin& s,float up=0) {
    Frame q=f;q.o=f.at(0,0,up);
    slab(m,q,box(x-w,x+w,y-h,y+h),t,r,r*1.5f,s);
}
// A dark joint between two parts, drawn on the surface.
void joint(Mesh& m,Vec3 n,Vec3 a,Vec3 b,float w=.0026f) {
    const size_t from=m.verts.size();
    stroke(m,n,a+n*.0007f,b+n*.0007f,w,gloss.col);
    tag(m,from,gloss);
}
void glowQuad(Mesh& m,Vec3 n,Vec3 a,Vec3 b,Vec3 c,Vec3 d,Vec3 col) {
    patch(m,1,1,n,col,[&](float u,float v){return lerp(lerp(a,b,u),lerp(d,c,u),v);});
}

struct Cab {
    Design& d;
    CarBody::CityModel& m;
    Mesh &c,&b;
    const float g;
    Vec3 hip;                       // the driver's, y from the road
    explicit Cab(Design& q):d(q),m(q.m),c(q.m.cabin),b(q.m.glow),g(q.g),hip(q.cab.hip-Vec3(0,q.g,0)) {}
    Vec3 at(float x,float y,float z) const {return Vec3(x,g+y,z);}

    // ---- the dash: one section carried from door to door ---------------------------------
    static float wrap(float x) {return saturate((std::fabs(x)-kBend)/(kEnd-kBend));}
    static float deckY(float z) {
        const float t=z-kLip;
        return t<.186f?1.2345f:t<.50f?lerpf(1.236f,1.254f,(t-.186f)/.314f):lerpf(1.254f,1.303f,saturate((t-.50f)/.54f));
    }
    Vec3 dashAt(float x,P2 p) const {
        return at(x,p.y,kLip+p.x-.065f*wrap(x)*(1-saturate((p.x-.2f)/.8f)));
    }
    void across(Mesh& dst,const Skin& s,const Loop& raw,float r,Vec3 seen) {
        const Loop p=rounded(raw,r,false);
        const float x[]={-kEnd,-kBend,kBend,kEnd};
        for(int k=0;k<3;++k) sheet(dst,int(p.size())-1,k==1?6:2,s,seen,[&](int i,int j){
            return dashAt(lerpf(x[k],x[k+1],float(j)/(k==1?6:2)),p[i]);
        });
    }
    void dashboard() {
        const Vec3 back=-Z;
        across(c,deck,{{1.052f,1.317f},{1.040f,1.303f},{.50f,1.254f},{.186f,1.236f},{.1855f,1.226f}},.012f,Y);
        across(c,gloss,{{.1858f,1.226f},{.1800f,1.226f}},.001f,Y);
        across(c,white,{{.1800f,1.226f},{.1795f,1.2345f},{.010f,1.206f},{0,1.194f},{.0005f,kLine1}},.0055f,Y-Z);
        across(c,white,{{.0005f,kLine0},{.002f,1.166f},{.014f,1.159f},{.034f,1.158f}},.004f,-Y-Z);
        across(b,{line,Cover::Hide},{{.0013f,kLine1+.0003f},{.0013f,kLine0-.0003f}},.001f,back);
        across(c,white,{{.0005f,kLine1},{.0024f,kLine1}},.001f,-Y);
        across(c,white,{{.0024f,kLine0},{.0005f,kLine0}},.001f,Y);
        across(c,hard,{{.034f,1.158f},{.052f,1.152f},{.036f,1.140f}},.003f,back);
        across(c,stone,{{.036f,1.140f},{.043f,1.137f},{.092f,1.064f},{.096f,1.054f}},.005f,back);
        across(c,gloss,{{.096f,1.054f},{.150f,1.052f},{.150f,1.022f},{.094f,1.022f}},.002f,back);
        across(c,hard,{{.094f,1.022f},{.099f,1.014f},{.122f,.930f},{.190f,.866f},{.355f,.850f}},.007f,-Y-Z);
        // A blade the whole length of the air slot, and what steers it.
        for(float s:{-1.f,1.f}) {
            const float x0=.045f,x1=kBend-.015f;
            hull(c,hard,{{dashAt(s*x0,{.104f,1.035f}),dashAt(s*x0,{.140f,1.033f}),dashAt(s*x0,{.140f,1.040f}),dashAt(s*x0,{.106f,1.041f})},
                         {dashAt(s*x1,{.104f,1.035f}),dashAt(s*x1,{.140f,1.033f}),dashAt(s*x1,{.140f,1.040f}),dashAt(s*x1,{.106f,1.041f})}});
        }
        // Ends, next to the doors.
        for(float s:{-1.f,1.f}) {
            const Loop p={{1.04f,1.303f},{.50f,1.254f},{.186f,1.236f},{.010f,1.206f},{0,1.194f},{.002f,1.166f},{.034f,1.158f},{.092f,1.064f},
                          {.099f,1.014f},{.122f,.930f},{.190f,.866f},{.355f,.850f},{.36f,1.0f}};
            std::vector<Vec3> q;
            for(P2 k:p) q.push_back(dashAt(s*kEnd,k));
            sheet(c,int(q.size())-2,1,hard,X*s,[&](int i,int j){return j?Vec3(q[i].x,std::min(q[i].y,g+1.10f),kLip+.30f+.0001f*i):q[i];});
        }
        // Air for the glass, just under it, behind a row of ribs.
        {
            const size_t from=c.verts.size();
            auto p=[&](float x,float z){return at(x,deckY(z)+.0012f,z);};
            sheet(c,24,1,gloss,Y,[&](int i,int j){return p(-.70f+1.40f*i/24,1.742f+.026f*j);});
            for(int i=0;i<=56;++i) {const float x=-.70f+.025f*i;addBox(c,p(x,1.755f)+Y*.0008f,{.0022f,.0014f,.013f},flat,hard.col);}
            tag(c,from,hard);
        }
        // The lid of the glove box, and the seam where the driver's knee panel comes off.
        for(float s:{-1.f,1.f}) {
            auto face=[&](float x,float t){return t<1?dashAt(x,{lerpf(.1005f,.122f,t),lerpf(1.007f,.930f,t)}):dashAt(x,{lerpf(.122f,.190f,t-1),lerpf(.930f,.866f,t-1)});};
            const Vec3 n0=normalize(Vec3(0,-.27f,-1)),n1=normalize(Vec3(0,-.73f,-.69f));
            const float a=s>0?.168f:-.175f,e=s*.628f;
            for(float x:{a,e}) {joint(c,n0,face(x,.02f),face(x,.93f));joint(c,n1,face(x,1.08f),face(x,1.85f));}
            joint(c,n0,face(a,.02f),face(e,.02f));
            joint(c,n1,face(a,1.85f),face(e,1.85f));
            if(s>0) {
                Frame f{face(.398f,.36f),X,normalize(face(.4f,.1f)-face(.4f,.8f)),n0};
                slab(c,f,{{-.046f,-.008f},{.046f,-.008f},{.040f,.008f},{-.040f,.008f}},.004f,.002f,.003f,gloss);
            }
        }
    }

    // ---- the one screen ------------------------------------------------------------------
    Quat screenRot() const {return Quat::rotY(.115f)*Quat::rotX(.165f);}
    Vec3 screenAt() const {return at(.006f,1.186f,.732f);}
    void word(Mesh& dst,Vec3 p,Quat q,const char* t,float mm,Vec3 col) {lcdLegend(dst,p,q,t,mm,col);}
    // dialNumber sets its digits along the car's own axis; on a turned screen they would sink in.
    void figures(const Frame& f,Quat q,float x,float y,float up,int v,float size,Vec3 col) {
        const int n=v>99?3:v>9?2:1;
        for(int i=0;i<n;++i,v/=10) dialNumber(b,q,f.at(x+size*.039f*(.5f*(n-1)-i),y,up),v%10,size,col);
    }
    void screen() {
        const Quat q=screenRot();
        const Frame f=facing(screenAt(),q);
        const float W=.2030f,H=.1225f;
        // Its foot comes out of the shadow under the slab; the body is a thin tray with cut edges.
        const Vec3 aft=f.n*-1.f;
        slab(c,Frame{f.at(0,0,-.0125f),f.u,f.v,aft},box(-W-.004f,W+.004f,-H-.004f,H+.004f),.0070f,.0045f,.012f,hard);
        slab(c,Frame{f.at(0,-.006f,-.0215f),f.u,f.v,aft},{{-.150f,-.088f},{.150f,-.088f},{.168f,-.060f},{.150f,.076f},{-.150f,.076f},{-.168f,-.060f}},.011f,.006f,.010f,hard);
        for(int i=0;i<9;++i) plate(c,Frame{f.at(0,0,-.0216f),f.u,f.v,aft},0,.0060f+.0065f*i,.118f-.002f*i,.0016f,.002f,.0006f,gloss,.0007f);
        for(float s:{-1.f,1.f}) disc(c,f.at(s*.148f,-.076f,-.0222f),aft,.0034f,gloss.col,14);
        slab(c,f,box(-W-.0085f,W+.0085f,-H-.0085f,H+.0085f),.0075f,.0025f,.009f,gloss);
        hull(c,hard,{{f.at(-.085f,-.070f,-.0205f),f.at(.085f,-.070f,-.0205f),f.at(.085f,-.006f,-.0205f),f.at(-.085f,-.006f,-.0205f)},
                     {at(-.080f,1.090f,.862f),at(.080f,1.090f,.862f),at(.080f,1.150f,.846f),at(-.080f,1.150f,.846f)}});
        auto p=[&](float x,float y,float up=0.f){return f.at(x,y,.0008f+up);};
        auto quad=[&](float x0,float x1,float y0,float y1,Vec3 col,float up){
            glowQuad(b,f.n,p(x0,y0,up),p(x1,y0,up),p(x1,y1,up),p(x0,y1,up),col);
        };
        auto pen=[&](P2 a,P2 e,float w,Vec3 col,float up){stroke(b,f.n,p(a.x,a.y,up),p(e.x,e.y,up),w,col);};
        auto number=[&](float x,float y,int v,float size,Vec3 col,float up=.0008f){figures(f,q,x,y,up+.0008f,v,size,col);};
        // A round-cornered key of light.
        auto chip=[&](P2 o,float w,float h,float r,Vec3 col,float up){
            Loop k=rounded(box(o.x-w,o.x+w,o.y-h,o.y+h),r,true);
            std::vector<Vec3> v;
            for(P2 e:k) v.push_back(p(e.x,e.y,up));
            fan(b,{col,Cover::Hide},f.n,v);
        };
        quad(-W,W,-H,H,night,0);
        // ---- right: the map
        const float L=-.064f,B=-.094f;
        quad(L,W,B,H,{.0085f,.0115f,.0150f},.0004f);
        auto clip=[&](P2 a,P2 e,float w,Vec3 col,float up){          // streets end at the frame
            auto cut=[&](P2& s,P2 t){
                if(s.x<L+.001f) {const float k=(L+.001f-s.x)/(t.x-s.x);s={L+.001f,s.y+(t.y-s.y)*k};}
                if(s.x>W-.001f) {const float k=(W-.001f-s.x)/(t.x-s.x);s={W-.001f,s.y+(t.y-s.y)*k};}
                if(s.y<B+.001f) {const float k=(B+.001f-s.y)/(t.y-s.y);s={s.x+(t.x-s.x)*k,B+.001f};}
                if(s.y>H-.001f) {const float k=(H-.001f-s.y)/(t.y-s.y);s={s.x+(t.x-s.x)*k,H-.001f};}
            };
            cut(a,e);cut(e,a);
            pen(a,e,w,col,up);
        };
        // The grid of the city is turned a little, the river cuts across its corner.
        const float ca=std::cos(.33f),sa=std::sin(.33f);
        auto town=[&](float u,float v){return P2{.070f+u*ca-v*sa,.012f+u*sa+v*ca};};
        glowQuad(b,f.n,p(.132f,B,.0006f),p(W,B,.0006f),p(W,.020f,.0006f),p(.176f,-.030f,.0006f),{.010f,.030f,.052f});
        glowQuad(b,f.n,p(town(-.052f,.030f).x,town(-.052f,.030f).y,.0006f),p(town(-.004f,.030f).x,town(-.004f,.030f).y,.0006f),
                 p(town(-.004f,.074f).x,town(-.004f,.074f).y,.0006f),p(town(-.052f,.074f).x,town(-.052f,.074f).y,.0006f),{.010f,.036f,.022f});
        for(int i=-5;i<=5;++i) {
            const float u=.0265f*i-.004f,w=i==1||i==-3?.0036f:.0017f;
            clip(town(u,-.17f),town(u,.17f),w,{.046f,.056f,.068f},.0008f);
        }
        for(int i=-8;i<=8;++i) clip(town(-.20f,.0185f*i+.0115f),town(.20f,.0185f*i+.0115f),i==-2||i==3?.0034f:.0015f,{.042f,.051f,.062f},.0009f);
        const P2 way[]={town(.0225f,-.0995f),town(.0225f,-.0255f),town(-.0305f,-.0255f),town(-.0305f,.0670f),town(.0490f,.0670f)};
        for(int i=0;i<4;++i) clip(way[i],way[i+1],.0040f,{.09f,.40f,1.f},.0012f);
        {
            const P2 e=way[4];
            disc(b,p(e.x,e.y,.0014f),f.n,.0052f,{.95f,.98f,1.f},16);
            disc(b,p(e.x,e.y,.0017f),f.n,.0030f,{.85f,.05f,.03f},14);
            const P2 o=town(.0225f,-.052f);
            disc(b,p(o.x,o.y,.0014f),f.n,.0085f,{.05f,.16f,.34f},20);
            const float k=.33f;
            auto r=[&](float x,float y){return p(o.x+x*std::cos(k)-y*std::sin(k),o.y+x*std::sin(k)+y*std::cos(k),.0018f);};
            glowQuad(b,f.n,r(-.0046f,-.0050f),r(0,-.0024f),r(0,.0070f),r(0,.0070f),{.96f,.98f,1.f});
            glowQuad(b,f.n,r(0,-.0024f),r(.0046f,-.0050f),r(0,.0070f),r(0,.0070f),{.80f,.86f,.92f});
        }
        // The next turn, on a card of its own.
        quad(L+.006f,L+.082f,H-.036f,H-.006f,{.016f,.021f,.027f},.0016f);
        pen({L+.0135f,H-.029f},{L+.0135f,H-.017f},.0024f,frost,.0020f);
        pen({L+.0125f,H-.0165f},{L+.0230f,H-.0165f},.0024f,frost,.0020f);
        pen({L+.0195f,H-.0125f},{L+.0238f,H-.0165f},.0022f,frost,.0020f);
        pen({L+.0195f,H-.0205f},{L+.0238f,H-.0165f},.0022f,frost,.0020f);
        number(L+.042f,H-.0155f,250,.155f,frost,.0020f);
        word(b,p(L+.055f,H-.0140f,.0020f),q,"M",1.45f,frost);
        word(b,p(L+.030f,H-.0265f,.0020f),q,"HARBOUR ST",1.05f,{.36f,.42f,.48f});
        // Two round keys over the map.
        for(int i=0;i<2;++i) {
            const P2 o{W-.014f,B+.016f+.021f*i};
            disc(b,p(o.x,o.y,.0016f),f.n,.0080f,{.018f,.023f,.029f},20);
            pen({o.x-.0034f,o.y},{o.x+.0034f,o.y},.0011f,frost,.0020f);
            if(i) pen({o.x,o.y-.0034f},{o.x,o.y+.0034f},.0011f,frost,.0020f);
        }
        // ---- left: what the driver reads
        const float cx=-.121f;
        pen({L-.0005f,B},{L-.0005f,H},.0008f,{.022f,.027f,.033f},.0006f);
        const char* gate[]={"P","R","N","D"};
        for(int i=0;i<4;++i) if(i!=2) word(b,p(-.1910f,.1015f-.0190f*i,.0008f),q,gate[i],2.35f,i==0?dim:Vec3(.42f,.48f,.54f));
        {
            // The three dots of the small alphabet cannot hold a slanted stroke.
            auto dot=[](float x,float y){const float mm=.00235f;return P2{-.1910f+(x+.1f*y)*mm,.0635f+y*mm};};
            const Vec3 col(.42f,.48f,.54f);
            pen(dot(.5f,-4),dot(.5f,1),.0021f,col,.0008f);
            pen(dot(2.8f,-4),dot(2.8f,1),.0021f,col,.0008f);
            pen(dot(.6f,.7f),dot(2.7f,-3.7f),.0019f,col,.0009f);
        }
        pen({-.1980f,.108f},{-.1980f,.034f},.0008f,{.030f,.036f,.043f},.0006f);
        word(b,p(cx-.0095f,.0560f,.0008f),q,"KM/H",1.45f,{.42f,.48f,.54f});
        // Power, from the middle of the bar to the right; the short piece is what comes back.
        pen({cx-.040f,.0385f},{cx+.044f,.0385f},.0007f,{.045f,.054f,.063f},.0006f);
        // The battery is drawn round its bar.
        const float by=.0215f;
        for(float s:{-1.f,1.f}) pen({cx-.0485f,by+s*.0046f},{cx-.0175f,by+s*.0046f},.0008f,{.42f,.48f,.54f},.0008f);
        pen({cx-.0485f,by-.0050f},{cx-.0485f,by+.0050f},.0008f,{.42f,.48f,.54f},.0008f);
        pen({cx-.0175f,by-.0050f},{cx-.0175f,by+.0050f},.0008f,{.42f,.48f,.54f},.0008f);
        pen({cx-.0160f,by-.0018f},{cx-.0160f,by+.0018f},.0012f,{.42f,.48f,.54f},.0008f);
        // The per cent sign keeps charge and range apart.
        pen({cx+.0098f,by-.0030f},{cx+.0132f,by+.0030f},.0008f,{.42f,.48f,.54f},.0008f);
        for(float s:{-1.f,1.f}) {const float x=cx+.0115f-s*.0019f,y0=by+s*.0021f;quad(x-.0008f,x+.0008f,y0-.0009f,y0+.0009f,{.42f,.48f,.54f},.0008f);}
        word(b,p(cx+.0385f,by-.0024f,.0008f),q,"KM",1.30f,{.42f,.48f,.54f});
        // The road ahead, and this car on it from behind.
        for(float s:{-1.f,1.f}) {
            pen({cx+s*.0520f,-.0880f},{cx+s*.0150f,.0060f},.0013f,{.24f,.29f,.34f},.0006f);
            for(int i=0;i<4;++i) {
                const float t0=.10f+.23f*i,t1=t0+.12f;
                auto lane=[&](float t){const float k=1-.72f*t;return P2{cx+s*.0205f*k,-.0880f+.094f*t};};
                pen(lane(t0),lane(t1),.0011f,{.16f,.20f,.24f},.0006f);
            }
        }
        glowQuad(b,f.n,p(cx-.0155f,-.0900f,.0006f),p(cx+.0155f,-.0900f,.0006f),p(cx+.0050f,.0050f,.0006f),p(cx-.0050f,.0050f,.0006f),{.018f,.060f,.150f});
        const float cy=-.0560f;
        glowQuad(b,f.n,p(cx-.0150f,cy-.0080f,.0010f),p(cx+.0150f,cy-.0080f,.0010f),p(cx+.0165f,cy+.0065f,.0010f),p(cx-.0165f,cy+.0065f,.0010f),{.36f,.40f,.43f});
        glowQuad(b,f.n,p(cx-.0165f,cy+.0065f,.0010f),p(cx+.0165f,cy+.0065f,.0010f),p(cx+.0095f,cy+.0150f,.0010f),p(cx-.0095f,cy+.0150f,.0010f),{.060f,.072f,.084f});
        pen({cx-.0160f,cy+.0054f},{cx+.0160f,cy+.0054f},.0013f,{.95f,.05f,.03f},.0014f);
        quad(cx-.0145f,cx+.0145f,cy-.0112f,cy-.0080f,{.028f,.033f,.038f},.0010f);
        for(float s:{-1.f,1.f}) quad(cx+s*.0120f-.0025f,cx+s*.0120f+.0025f,cy-.0145f,cy-.0080f,{.012f,.014f,.017f},.0009f);
        // ---- the bar along the bottom
        quad(-W,W,-H,B-.0010f,{.0055f,.0075f,.0100f},.0004f);
        const float y=-.1085f;
        for(float s:{-1.f,1.f}) {
            number(s*.150f,y,21,.205f,frost);
            for(float k:{-1.f,1.f}) {
                pen({s*.150f+k*.0175f-k*.0018f,y+.0032f},{s*.150f+k*.0175f+k*.0012f,y},.0010f,{.42f,.48f,.54f},.0008f);
                pen({s*.150f+k*.0175f-k*.0018f,y-.0032f},{s*.150f+k*.0175f+k*.0012f,y},.0010f,{.42f,.48f,.54f},.0008f);
            }
        }
        // The car itself, seat heat, fan, music, phone, camera.
        {
            const P2 o{-.187f,y};
            pen({o.x-.0065f,o.y-.0015f},{o.x-.0010f,o.y+.0040f},.0011f,frost,.0008f);
            pen({o.x-.0010f,o.y+.0040f},{o.x+.0075f,o.y+.0012f},.0011f,frost,.0008f);
            pen({o.x+.0075f,o.y+.0012f},{o.x+.0070f,o.y-.0025f},.0011f,frost,.0008f);
            pen({o.x-.0065f,o.y-.0015f},{o.x+.0070f,o.y-.0025f},.0011f,frost,.0008f);
            for(float s:{-1.f,1.f}) disc(b,p(o.x+s*.0042f,o.y-.0031f,.0010f),f.n,.0016f,frost,12);
        }
        const Vec3 app[]={{.045f,.21f,.085f},{.20f,.050f,.052f},{.050f,.13f,.30f},{.13f,.14f,.15f},{.26f,.16f,.035f}};
        for(int i=0;i<5;++i) {
            const P2 o{-.052f+.026f*i,y};
            chip(o,.0068f,.0068f,.0035f,app[i],.0008f);
            if(i==0) {pen({o.x-.0026f,o.y+.0024f},{o.x+.0026f,o.y-.0026f},.0020f,frost,.0014f);}
            if(i==1) for(int k=-1;k<=1;++k) pen({o.x+k*.0025f,o.y-.0032f},{o.x+k*.0025f,o.y+.0010f+.0016f*(k&1)},.0012f,frost,.0014f);
            if(i==2) {disc(b,p(o.x,o.y,.0014f),f.n,.0036f,frost,20);disc(b,p(o.x,o.y,.0017f),f.n,.0022f,app[i],16);}
            if(i==3) for(int k=0;k<4;++k) {const float a=HALF_PI*k+.6f;pen({o.x,o.y},{o.x+.0036f*std::cos(a),o.y+.0036f*std::sin(a)},.0016f,frost,.0014f);}
            if(i==4) {pen({o.x-.0032f,o.y},{o.x+.0032f,o.y},.0026f,frost,.0014f);disc(b,p(o.x+.0012f,o.y+.0016f,.0014f),f.n,.0014f,frost,10);}
        }
        for(int i=0;i<3;++i) pen({.0905f+.0032f*i,y-.0030f},{.0905f+.0032f*i,y+.0012f+.0014f*i},.0014f,{.42f,.48f,.54f},.0008f);
        live(f,q,p,cx,by);
    }
    template<class At>
    void live(const Frame& f,Quat q,At p,float cx,float by) {
        CabinLive& l=m.live;
        using L=CabinLive;
        l.tank=100.f;
        l.texts.push_back({p(cx,.0850f,.0010f),q,L::Writes::Kmh,.690f,.0275f,{.95f,.98f,1.f},false});
        l.texts.push_back({p(-.1875f,.0215f,.0010f),q,L::Writes::Gear,.250f,.010f,{.30f,.80f,1.f},false});
        l.texts.push_back({p(cx-.0010f,by,.0010f),q,L::Writes::Percent,.150f,.0062f,frost,false});
        l.texts.push_back({p(cx+.0280f,by,.0010f),q,L::Writes::Range,.150f,.0062f,frost,false});
        l.texts.push_back({p(.1720f,.1120f,.0020f),q,L::Writes::Clock,.150f,.0064f,frost,true});
        m.readout=l.texts[0].at;
        m.dial[0]=p(cx-.030f,.0385f);
        m.dial[1]=p(cx-.030f,by);
        l.bars.push_back({p(cx-.034f,.0385f,.0012f),p(cx+.042f,.0385f,.0012f),q,L::Reads::Kilowatts,0,kPeakKw,1e9f,18,{.0018f,.0021f,.001f},
                          {.90f,.95f,1.f},{1,.1f,.05f},{.026f,.031f,.037f},false});
        l.bars.push_back({p(cx-.0460f,by,.0012f),p(cx-.0200f,by,.0012f),q,L::Reads::Fuel,0,1,1e9f,10,{.0011f,.0031f,.001f},
                          {.12f,.72f,.30f},{1,.1f,.05f},{.020f,.024f,.028f},false});
        const L::Tells tells[]={L::Tells::Lights,L::Tells::Brake,L::Tells::Abs,L::Tells::Traction};
        for(int i=0;i<4;++i) l.lamps.push_back({p(cx-.0330f+.0220f*i,.1125f,.0010f),q,tells[i],.150f});
        // No lever: a drop of light slides down the strip of letters instead.
        {
            Mesh& k=m.lever;
            const Vec3 n=f.n;
            const Skin mark{{.66f,.90f,1.f},Cover::Lacquer};
            slab(k,Frame{Vec3(),f.u,f.v,n},box(-.0011f,.0011f,-.0078f,.0078f),.0008f,.0004f,.0010f,mark);
            l.leverAt=p(-.1980f,.0790f,.0016f);
            l.leverSlot[0]=Vec3();
            l.leverSlot[1]=f.v*-.0190f;
            for(int i=2;i<12;++i) l.leverSlot[i]=f.v*-.0380f;
        }
    }

    // ---- the wheel: squared, flat above and below, straight where the hands are ------------
    void rim() {
        Mesh& w=m.steering;
        const float A=d.cab.wheelRadius-.0150f,B=.1220f,r=.0800f;     // the middle of the grip
        const float leg[]={2*(B-r),HALF_PI*r,2*(A-r),HALF_PI*r},all=2*(leg[0]+leg[1]+leg[2]+leg[3]);
        // A rectangle with long round corners, walked from the foot of the right side upwards.
        auto path=[&](float t,Vec3& out){
            float s=(t-std::floor(t))*all;
            int k=0;
            while(k<7 && s>leg[k%4]) s-=leg[(k++)%4];
            const bool flank=(k/2)%2==0;
            const float a=flank?A:B,h=flank?B:A,turn=(k/2)*HALF_PI;
            Vec3 q(a,s-(h-r),0);
            out=X;
            if(k%2) {const float e=s/r;out=Vec3(std::cos(e),std::sin(e),0);q=Vec3(a-r,h-r,0)+out*r;}
            const Quat spin=Quat::rotZ(turn);
            out=rotate(spin,out);
            return rotate(spin,q);
        };
        auto tube=[&](float t,float f,float grow=0.f){
            Vec3 out;
            const Vec3 q=path(t,out);
            const float thumb=std::fabs(q.x)>.1f?std::exp(-sq((q.y-.040f)*34.f)):0.f;
            auto round=[](float v){return std::copysign(std::pow(std::fabs(v),.84f),v);};
            const float x=round(std::cos(f)),z=round(std::sin(f));
            return q+out*(x*(.0140f+grow+(x<0?.0032f*thumb:0)))+Z*(z*(.0158f+grow+(z>0?.0016f*thumb:0)));
        };
        const int nu=144,nv=18;
        weave(w,nu,nv,grip,true,true,[&](int i,int j){return tube(float(i)/nu,TWO_PI*j/nv);},
            [&](Vec3 n,Vec3 p,int i,int){Vec3 o;return dot(n,p-path((i+.5f)/nu,o));});
        // Leather is sewn along the inner edge and jointed above and below each hand.
        size_t from=w.verts.size();
        for(int i=0;i<150;++i)
            addCyl(w,tube(i/150.f,PI*.80f,.0002f),tube((i+.58f)/150,PI*.80f,.0002f),.0008f,{.16f,.17f,.18f},5);
        tag(w,from,grip);
        for(float side:{0.f,.5f}) for(float s:{-1.f,1.f}) {
            const float t=side+((B-r)+s*.076f)/all;
            weave(w,1,nv,hard,false,true,[&](int i,int j){return tube(t+(i-.5f)*.0022f/all,TWO_PI*j/nv,.0005f);},
                [&](Vec3 n,Vec3 p,int,int){Vec3 o;return dot(n,p-path(t,o));});
        }
        // Towards the driver is +Z here and his left is +X. The horn pad is a flat shield
        // with cut corners, on a darker tray, with no mark on it.
        slab(w,Frame{Z*.0215f,X,Y,Z},{{-.052f,-.058f},{.052f,-.058f},{.074f,-.034f},{.079f,.022f},{.066f,.046f},{-.066f,.046f},{-.079f,.022f},{-.074f,-.034f}},
             .030f,.0055f,.008f,grip,.0016f);
        slab(w,Frame{Z*.0085f,X,Y,Z},{{-.056f,-.061f},{.056f,-.061f},{.078f,-.036f},{.083f,.023f},{.069f,.050f},{-.069f,.050f},{-.083f,.023f},{-.078f,-.036f}},
             .030f,.004f,.008f,hard,0,true);
        slab(w,Frame{Vec3(0,-.036f,.0233f),X,Y,Z},{{-.026f,-.0022f},{.026f,-.0022f},{.024f,.0022f},{-.024f,.0022f}},.002f,.0008f,.001f,gloss);
        from=w.verts.size();
        addCyl(w,-Z*.070f,-Z*.012f,.040f,hard.col,36);
        tag(w,from,hard);
        for(float s:{-1.f,1.f}) {
            // One broad spoke a side, glass-black in front, with its roller and the touch keys.
            auto P=[&](float x,float y,float z){return Vec3(s*x,y,z);};
            hull(w,hard,{{P(.060f,-.036f,-.014f),P(.060f,.026f,-.014f),P(.060f,.026f,.004f),P(.060f,-.036f,.004f)},
                         {P(.120f,-.030f,-.013f),P(.120f,.022f,-.013f),P(.120f,.022f,.004f),P(.120f,-.030f,.004f)},
                         {P(A-.004f,-.021f,-.008f),P(A-.004f,.015f,-.008f),P(A-.004f,.015f,.002f),P(A-.004f,-.021f,.002f)}},false,false);
            slab(w,Frame{Z*.0085f,X*s,Y,Z},{{.079f,-.0335f},{.128f,-.0275f},{.1500f,-.0180f},{.1500f,.0120f},{.128f,.0195f},{.081f,.0240f}},.007f,.0022f,.004f,gloss);
            // The roller lies across in a slot, half of it standing out.
            const float rr=.0088f,half=.0098f;
            const Vec3 o(s*.1085f,-.0035f,.0088f);
            slab(w,Frame{o+Z*.0003f,X,Y,Z},box(-half-.0028f,half+.0028f,-rr-.0030f,rr+.0030f),.0012f,.0006f,.0030f,hard);
            weave(w,64,1,satin,true,false,[&](int i,int j){
                const float a=TWO_PI*i/64,k=rr*(i%4<2?1.f:.91f);
                return o+Vec3((j?1:-1)*(half-.0014f),k*std::cos(a),k*std::sin(a));
            },[&](Vec3 n,Vec3 p,int,int){return dot(n,p-Vec3(p.x,o.y,o.z));});
            from=w.verts.size();
            for(float e:{-1.f,1.f}) {
                addCyl(w,o+X*(e*(half-.0014f)),o+X*(e*half),rr*.93f,graphite,28);
                disc(w,o+X*(e*half),X*e,rr*.93f,graphite,28);
            }
            tag(w,from,satin);
            from=w.verts.size();
            const Vec3 print(.50f,.55f,.60f);
            auto K=[&](float x,float y){return Vec3(s*x,y,.0091f);};
            // Left hand: the two indicators, the lamp. Right hand: wiper, camera, voice.
            if(s>0) {
                for(float e:{-1.f,1.f}) {
                    const float x=.1365f,y=e*.0088f-.0035f;
                    stroke(w,Z,K(x-e*.0035f,y),K(x+e*.0035f,y),.0013f,print);
                    stroke(w,Z,K(x+e*.0005f,y+.0032f),K(x+e*.0040f,y),.0013f,print);
                    stroke(w,Z,K(x+e*.0005f,y-.0032f),K(x+e*.0040f,y),.0013f,print);
                }
                sweepArc(K(.0890f,.0075f),Z,X,Y,.0030f,-HALF_PI,HALF_PI,12,.0002f,.0006f,print,w);
                for(int i=-1;i<=1;++i) stroke(w,Z,K(.0905f,.0075f+.0024f*i),K(.0945f,.0075f+.0024f*i),.0009f,print);
            } else {
                stroke(w,Z,K(.1330f,.0030f),K(.1395f,.0085f),.0013f,print);
                sweepArc(K(.1365f,.0020f),Z,X,Y,.0050f,.5f,PI-.5f,12,.0002f,.0006f,print,w);
                sweepArc(K(.1365f,-.0122f),Z,X,Y,.0030f,0,TWO_PI,16,.0002f,.0007f,print,w);
                stroke(w,Z,K(.0895f,.0105f),K(.0895f,.0055f),.0024f,print);
                sweepArc(K(.0895f,.0070f),Z,X,Y,.0034f,PI,TWO_PI,12,.0002f,.0005f,print,w);
            }
            tag(w,from,gloss);
        }
        // The column: an angular sleeve down into the knee panel.
        const Vec3 hub=d.cab.wheelHub,ax=rotate(d.cab.wheelRot,-Z),up=rotate(d.cab.wheelRot,Y);
        auto ring=[&](float t,float k){
            const Vec3 o=hub+ax*t-up*(.006f+.02f*t);
            std::vector<Vec3> v;
            for(P2 p:rounded({{-.052f,-.040f},{-.034f,-.054f},{.034f,-.054f},{.052f,-.040f},{.052f,.018f},{.036f,.036f},{-.036f,.036f},{-.052f,.018f}},.005f,true))
                v.push_back(o+X*(p.x*k)+up*(p.y*k));
            return v;
        };
        hull(c,hard,{ring(.052f,.94f),ring(.056f,1.f),ring(.350f,1.30f)},true,false);
        // Two broad pedals and a rest for the left foot, metal with rubber bars.
        for(int i=0;i<3;++i) {
            const Vec3 k=i==0?d.cab.pedalBrake:i==1?d.cab.pedalGas:d.cab.pedalBrake+Vec3(-.150f,.004f,.020f);
            const Frame p=facing(k+Vec3(0,.058f,.066f),Quat::rotX(i==2?.52f:.34f));
            const float pw=i==0?.057f:i==1?.032f:.036f,ph=i==0?.036f:i==1?.074f:.080f;
            slab(c,p,box(-pw,pw,-ph,ph),.010f,.0025f,.006f,satin,0,true);
            const int bars=i==0?3:5;
            for(int j=0;j<bars;++j) plate(c,p,0,ph*(-1+2*(j+1.f)/(bars+1)),pw*.80f,.0038f,.003f,.0011f,hard,.0022f);
            if(i<2) {
                from=c.verts.size();
                const Vec3 a=p.at(0,ph*.3f,-.010f),e=a+Vec3(0,.05f,.055f);
                addCyl(c,a,e,.0085f,hard.col,12);
                addCyl(c,e,at(k.x,.93f,1.10f),.0085f,hard.col,12);
                tag(c,from,hard);
            }
        }
    }

    // ---- the console: a wide low box with lids, standing clear of the dash -----------------
    void console() {
        const float top=.880f,hw=.137f;
        // One section from the back seat to under the screen, higher where the elbow lies
        // and turned up at the front for the telephones.
        struct Cut {float z,y,w,foot;};
        const Cut cut[]={{-.335f,.905f,.130f,0},{-.300f,.918f,hw,0},{.030f,.918f,hw,0},{.050f,top,hw,0},{.440f,top,hw,0},{.605f,.955f,hw,0},{.625f,.950f,hw,0}};
        auto ring=[&](const Cut& k){
            std::vector<Vec3> v;
            for(P2 p:rounded({{-k.w+.012f,0},{k.w-.012f,0},{k.w,-.012f},{k.w,-.062f},{k.w-.030f,-.100f},{-k.w+.030f,-.100f},{-k.w,-.062f},{-k.w,-.012f}},.004f,true))
                v.push_back(at(p.x,k.y+p.y,k.z));
            return v;
        };
        for(int i=0;i<6;++i) hull(c,hard,{ring(cut[i]),ring(cut[i+1])},i==0,i==5);
        // The narrow foot leaves a shadow under it, open to both sides in front.
        for(float s:{-1.f,1.f}) {
            sheet(c,1,1,hard,X*s,[&](int i,int j){return at(s*(.106f-.006f*j),lerpf(top-.075f,kFloor,float(j)),i?.420f:-.300f);});
            // A light strip of the same stone as the dash along each side.
            Frame f{at(s*(hw+.0012f),0,0),Z,Y,X*s};
            slab(c,f,{{-.285f,.862f},{.020f,.862f},{.042f,.826f},{.405f,.826f},{.545f,.885f},{.560f,.885f},{.560f,.905f},{.540f,.905f},{.400f,.846f},{.048f,.846f},{.026f,.884f},{-.285f,.884f}},.004f,.0014f,.003f,stone);
            // Socket for a belt on the side of each seat.
            const Vec3 o=at(s*.146f,.835f,.115f);
            size_t from=c.verts.size();
            addBox(c,o-Y*.10f,{.009f,.060f,.011f},Quat::rotZ(s*.06f),hard.col);
            tag(c,from,hard);
            slab(c,Frame{o+Vec3(0,.004f,0),X*s,Z,Y},box(-.0105f,.0105f,-.0150f,.0150f),.052f,.003f,.004f,hard);
            slab(c,Frame{o+Vec3(0,.0052f,.003f),X*s,Z,Y},box(-.0072f,.0072f,-.0085f,.0085f),.004f,.0012f,.002f,{{.62f,.030f,.016f},Cover::Polymer});
        }
        sheet(c,1,1,hard,Z,[&](int i,int j){return at((i?1:-1)*lerpf(.106f,.100f,float(j)),lerpf(top-.075f,kFloor,float(j)),.420f);});
        sheet(c,1,1,hard,-Z,[&](int i,int j){return at((i?1:-1)*lerpf(.106f,.100f,float(j)),lerpf(.815f,kFloor,float(j)),-.300f);});
        const Frame f{at(0,top,0),X,Z,Y};
        // Two telephones side by side on the ramp under the screen, each on its own soft bed.
        const float a=std::atan2(.955f-top,.605f-.440f);
        const Frame r{at(0,top,.440f),X,Vec3(0,std::sin(a),std::cos(a)),Vec3(0,std::cos(a),-std::sin(a))};
        slab(c,Frame{r.at(0,0,.0012f),r.u,r.v,r.n},box(-hw+.010f,hw-.010f,.004f,.176f),.003f,.0012f,.010f,gloss);
        for(float s:{-1.f,1.f}) {
            Frame q=r;q.o=r.at(s*.0635f,.090f,.0030f);
            slab(c,q,box(-.0550f,.0550f,-.0790f,.0790f),.004f,.0016f,.010f,deck);
            for(int i=-3;i<=3;++i) plate(c,q,i*.0140f,.004f,.0011f,.0520f,.002f,.0006f,hard,.0008f);
            // Lip that holds them, and a small light when one is charging.
            plate(c,q,0,-.0815f,.0560f,.0036f,.011f,.0018f,hard,.0085f);
            glowQuad(b,q.n,q.at(-.006f,.0705f,.0006f),q.at(.006f,.0705f,.0006f),q.at(.006f,.0720f,.0006f),q.at(-.006f,.0720f,.0006f),{.16f,.62f,.30f});
        }
        plate(c,r,0,.090f,.0040f,.0830f,.009f,.0018f,hard,.0075f);
        // The bay: a frame, two cups in front, and lids that slide over what lies behind.
        const float z0=.066f,z1=.428f;
        slab(c,Frame{f.at(0,0,.0018f),f.u,f.v,f.n},box(-hw+.010f,hw-.010f,z0,z1),.004f,.0014f,.009f,hard);
        slab(c,Frame{f.at(0,0,.0024f),f.u,f.v,f.n},box(-hw+.019f,hw-.019f,z0+.009f,z1-.009f),.002f,.0008f,.007f,gloss);
        for(float s:{-1.f,1.f}) {
            // A cup is a well: dark wall, dark bottom, a satin ring and three soft fingers.
            const Vec3 o=f.at(s*.0560f,.3680f,.0034f);
            const size_t from=c.verts.size();
            disc(c,o-Y*.0004f,Y,.0420f,Vec3(.0025f,.003f,.004f),40);
            sweepArc(o,Y,X,Z,.0425f,0,TWO_PI,48,.0016f,.0021f,satin.col,c);
            tag(c,from,satin);
            const size_t low=c.verts.size();
            sweepArc(o+Y*.0003f,Y,X,Z,.0310f,0,TWO_PI,40,.0004f,.0008f,hard.col,c);
            for(int i=0;i<3;++i) {
                const Quat q=Quat::rotY(TWO_PI*i/3+.4f*s);
                pad(c,o+rotate(q,Vec3(0,.0010f,.0375f)),{.0085f,.0022f,.0050f},.0015f,hard.col,q);
            }
            tag(c,low,hard);
        }
        // The front lid is pushed half back, the rear one is closed; both have a thumb groove.
        for(int i=0;i<2;++i) {
            const float lo=i?.0805f:.1900f,hi=i?.1880f:.3140f,up=i?.0062f:.0090f;
            slab(c,Frame{f.at(0,0,up),f.u,f.v,f.n},{{-hw+.0215f,lo},{hw-.0215f,lo},{hw-.0215f,hi},{-hw+.0215f,hi}},.0048f,.0018f,.006f,i?stone:stone);
            slab(c,Frame{f.at(0,hi-.0130f,up+.0004f),f.u,f.v,f.n},{{-.034f,-.0042f},{.034f,-.0042f},{.030f,.0042f},{-.030f,.0042f}},.002f,.0008f,.0020f,gloss);
        }
        // Where the elbow lies: two padded lids that open to the sides over the deep box.
        const Frame e{at(0,.918f,0),X,Z,Y};
        for(float s:{-1.f,1.f}) {
            Loop q=box(s*.0022f,s*(hw-.004f),-.292f,.022f);
            slab(c,Frame{e.at(0,0,.026f),e.u,e.v,e.n},q,.028f,.0075f,.010f,hide,.0030f);
            const size_t from=c.verts.size();
            for(int i=0;i<30;++i) for(float x:{.0155f,hw-.0175f}) {
                const float z=-.279f+.0099f*i;
                addCyl(c,e.at(s*x,z,.0268f),e.at(s*x,z+.0060f,.0268f),.0009f,hide.col*.55f,5);
            }
            tag(c,from,hide);
        }
        slab(c,Frame{at(0,.930f,.0265f),X,Y,Z},box(-.030f,.030f,-.006f,.006f),.006f,.0015f,.003f,gloss);
        // For the rear seats: a small screen, two air slots under it and two sockets.
        const Frame t=facing(at(0,.800f,-.345f),Quat::rotY(0)*Quat::rotX(.13f));
        const Frame rear{t.o,t.u,t.v,t.n};
        slab(c,rear,{{-.126f,-.120f},{.126f,-.120f},{.130f,-.085f},{.130f,.098f},{.120f,.112f},{-.120f,.112f},{-.130f,.098f},{-.130f,-.085f}},.060f,.004f,.007f,hard);
        slab(c,Frame{rear.at(0,.038f,.0055f),rear.u,rear.v,rear.n},box(-.1060f,.1060f,-.0630f,.0630f),.008f,.0020f,.007f,gloss);
        rearScreen(Frame{rear.at(0,.038f,.0062f),rear.u,rear.v,rear.n});
        for(float s:{-1.f,1.f}) {
            plate(c,rear,s*.0600f,-.052f,.0530f,.0115f,.003f,.0012f,gloss,.0008f);
            for(int i=0;i<2;++i) plate(c,rear,s*.0600f,-.0555f+.0075f*i,.0510f,.0014f,.004f,.0007f,hard,.0030f);
            plate(c,rear,s*.0600f,-.052f,.0030f,.0080f,.004f,.0012f,satin,.0042f);
            plate(c,rear,s*.0140f,-.0830f,.0075f,.0042f,.002f,.0010f,gloss,.0012f);
        }
        Vec3 kick=rear.at(0,-.120f,-.010f);
        sheet(c,1,1,hard,-Z,[&](int i,int j){return j?at((i?1:-1)*.100f,kFloor,-.300f):Vec3((i?1:-1)*.122f,kick.y,kick.z);});
    }
    void rearScreen(const Frame& f) {
        const Quat q=quatFromBasis(f.u,f.v,f.n*-1.f);
        auto quad=[&](float x0,float x1,float y0,float y1,Vec3 col,float up){glowQuad(b,f.n,f.at(x0,y0,up),f.at(x1,y0,up),f.at(x1,y1,up),f.at(x0,y1,up),col);};
        quad(-.1020f,.1020f,-.0590f,.0590f,night,.0004f);
        quad(-.0965f,-.0020f,-.0535f,.0535f,{.0105f,.0140f,.0180f},.0008f);
        quad(.0020f,.0965f,-.0060f,.0535f,{.0105f,.0140f,.0180f},.0008f);
        quad(.0020f,.0965f,-.0535f,-.0100f,{.0105f,.0140f,.0180f},.0008f);
        lcdLegend(b,f.at(-.0900f,.0440f,.0012f),q,"REAR",1.45f,{.42f,.48f,.54f});
        figures(f,q,-.0490f,.0130f,.0012f,21,.560f,frost);
        for(float s:{-1.f,1.f}) {
            disc(b,f.at(-.0490f+s*.0350f,.0130f,.0012f),f.n,.0080f,{.020f,.026f,.033f},20);
            stroke(b,f.n,f.at(-.0490f+s*.0350f-.0034f,.0130f,.0016f),f.at(-.0490f+s*.0350f+.0034f,.0130f,.0016f),.0012f,frost);
        }
        stroke(b,f.n,f.at(-.0140f,.0096f,.0016f),f.at(-.0140f,.0164f,.0016f),.0012f,frost);
        for(int i=0;i<8;++i) quad(-.0850f+.0095f*i,-.0780f+.0095f*i,-.0360f,-.0360f+.0030f+.0016f*i,i<5?Vec3(.22f,.62f,.95f):Vec3(.035f,.042f,.050f),.0012f);
        quad(.0085f,.0415f,.0060f,.0415f,{.16f,.045f,.10f},.0012f);
        glowQuad(b,f.n,f.at(.0085f,.0060f,.0016f),f.at(.0415f,.0060f,.0016f),f.at(.0415f,.0260f,.0016f),f.at(.0415f,.0260f,.0016f),{.30f,.12f,.05f});
        lcdLegend(b,f.at(.0480f,.0390f,.0012f),q,"NIGHT BUS",1.05f,frost);
        lcdLegend(b,f.at(.0480f,.0300f,.0012f),q,"SIDE B",.95f,{.42f,.48f,.54f});
        stroke(b,f.n,f.at(.0480f,.0170f,.0012f),f.at(.0900f,.0170f,.0012f),.0014f,{.035f,.042f,.050f});
        stroke(b,f.n,f.at(.0480f,.0170f,.0016f),f.at(.0650f,.0170f,.0016f),.0014f,frost);
        for(int i=0;i<3;++i) {
            const float x=.0220f+.0275f*i;
            disc(b,f.at(x,-.0318f,.0012f),f.n,.0090f,i==1?Vec3(.20f,.052f,.016f):Vec3(.020f,.026f,.033f),20);
            for(int k=0;k<3;++k) stroke(b,f.n,f.at(x-.0038f+.0038f*k,-.0352f,.0016f),f.at(x-.0038f+.0038f*k,-.0292f,.0016f),.0013f,frost);
        }
    }

    // ---- the front seats: wide flat panels with cut corners ---------------------------------
    // A bolster is a wedge that runs beside the middle panel; its section is given in the
    // plane across it, the stations go along.
    void wedge(const std::vector<Frame>& way,const std::vector<P2>& size,const Loop& section,float side,const Skin& s) {
        const Loop q=rounded(section,.011f,true);
        std::vector<std::vector<Vec3>> ring;
        for(size_t k=0;k<way.size();++k) {
            std::vector<Vec3> v;
            for(P2 p:q) v.push_back(way[k].at(side*(.150f+(p.x-.150f)*size[k].x),0,p.y*size[k].y));
            ring.push_back(v);
        }
        hull(c,s,ring);
    }
    void seat(float sx) {
        const float H=hip.y,Zs=hip.z;
        const Vec3 S=at(sx,H,Zs);
        auto local=[&](float x,float y,float z){return S+Vec3(x,y,z);};
        // Rails, a dark pan with cut flanks, the motor's switches on the side of the door.
        for(float s:{-1.f,1.f}) {
            const size_t from=c.verts.size();
            pad(c,at(sx+s*.165f,kFloor+.014f,Zs+.085f),{.018f,.013f,.300f},.004f,hard.col);
            tag(c,from,hard);
            pad(c,at(sx+s*.165f,kFloor+.050f,Zs+.085f),{.013f,.030f,.235f},.004f,hard.col);
        }
        auto pan=[&](float z,float w,float lo,float hi){
            std::vector<Vec3> v;
            for(P2 p:rounded({{-w,hi},{w,hi},{w,hi-.035f},{w-.040f,lo},{-w+.040f,lo},{-w,hi-.035f}},.006f,true)) v.push_back(local(p.x,p.y,z));
            return v;
        };
        hull(c,hard,{pan(-.215f,.215f,-.150f,-.045f),pan(-.190f,.232f,-.165f,-.050f),pan(.270f,.232f,-.165f,-.058f),pan(.335f,.205f,-.120f,-.062f)});
        const float out=sx<0?-1.f:1.f;
        {
            const Frame k{local(out*.2325f,-.090f,.080f),Z,Y,X*out};
            slab(c,Frame{k.at(0,0,.004f),k.u,k.v,k.n},{{-.100f,-.018f},{.085f,-.018f},{.100f,.004f},{.085f,.020f},{-.100f,.020f}},.006f,.0018f,.004f,gloss);
            plate(c,k,.015f,.001f,.036f,.0065f,.008f,.0022f,satin,.0095f);
            plate(c,k,-.050f,.001f,.0070f,.0150f,.008f,.0022f,satin,.0095f);
        }
        // The cushion: the long middle panel is cut across under the thighs.
        const float tilt=.070f;
        const Quat q=Quat::rotX(-tilt);
        const Frame f{local(0,.004f,.060f),X,rotate(q,Z),rotate(q,Y)};
        slab(c,f,{{-.148f,-.235f},{.148f,-.235f},{.158f,.098f},{-.158f,.098f}},.075f,.012f,.016f,airy,.010f);
        // The front piece rolls down over the edge in two facets.
        {
            const Loop side=rounded({{.1015f,-.070f},{.1015f,.0045f},{.232f,.0060f},{.288f,-.022f},{.300f,-.082f}},.012f,false);
            sheet(c,int(side.size())-1,1,hide,f.n+f.v,[&](int i,int j){return f.at((j?1:-1)*.1585f,side[i].x,side[i].y);});
        }
        auto along=[&](const Frame& o,float b0,float n0=0.f){Frame k=o;k.o=o.at(0,b0,n0);return k;};
        for(float s:{-1.f,1.f})
            wedge({along(f,-.225f),along(f,-.205f),along(f,.150f),along(f,.245f),along(f,.297f,-.012f)},{{.94f,.80f},{1,1},{1,1},{.97f,.90f},{.86f,.60f}},
                  {{.1500f,-.080f},{.1500f,.004f},{.1800f,.034f},{.2160f,.038f},{.2440f,.012f},{.2460f,-.066f},{.2300f,-.090f}},s,hide);
        // Seams across, and one along each bolster.
        auto sewn=[&](const Frame& k,P2 a,P2 e,float up,const Skin& s){
            const Vec3 p0=k.at(a.x,a.y,up),p1=k.at(e.x,e.y,up);
            const int n=std::max(2,int(length(p1-p0)/.0105f));
            const size_t from=c.verts.size();
            for(int i=0;i<n;++i) addCyl(c,lerp(p0,p1,float(i)/n),lerp(p0,p1,(i+.60f)/n),.0010f,s.col*.50f,5);
            tag(c,from,s);
        };
        sewn(f,{-.150f,.1085f},{.150f,.1085f},.0062f,hide);
        for(float s:{-1.f,1.f}) sewn(f,{s*.1980f,-.195f},{s*.1980f,.155f},.0372f,hide);

        // The back leans the way the driver's does.
        const Quat lean=Quat::rotX(-.203f);
        const Frame r{local(0,.231f,-.102f),X,rotate(lean,Y),rotate(lean,Z)};
        slab(c,Frame{r.at(0,0,.004f),r.u,r.v,r.n},{{-.146f,-.232f},{.146f,-.232f},{.160f,.088f},{-.160f,.088f}},.070f,.012f,.016f,airy,.010f);
        slab(c,Frame{r.at(0,0,.005f),r.u,r.v,r.n},{{-.160f,.0920f},{.160f,.0920f},{.176f,.205f},{.140f,.292f},{-.140f,.292f},{-.176f,.205f}},.070f,.012f,.016f,hide,.008f);
        for(float s:{-1.f,1.f}) {
            wedge({along(r,-.238f),along(r,-.215f),along(r,.085f),along(r,.195f),along(r,.270f),along(r,.284f)},{{.92f,.75f},{1,1},{1,1},{.86f,.72f},{.34f,.34f},{.10f,.12f}},
                  {{.1500f,-.085f},{.1500f,.004f},{.1840f,.052f},{.2180f,.056f},{.2460f,.022f},{.2480f,-.060f},{.2300f,-.088f}},s,hide);
            sewn(r,{s*.2010f,-.200f},{s*.2010f,.080f},.0555f,hide);
        }
        sewn(r,{-.135f,.2700f},{.135f,.2700f},.0110f,hide);
        // The shell behind: one hard plate with a pocket for the people in the back.
        const Frame t{r.at(0,0,-.066f),r.u,r.v,r.n*-1.f};
        slab(c,Frame{t.at(0,0,.036f),t.u,t.v,t.n},{{-.222f,-.245f},{.222f,-.245f},{.243f,.080f},{.226f,.205f},{.158f,.300f},{-.158f,.300f},{-.226f,.205f},{-.243f,.080f}},.062f,.008f,.014f,hard,0,true);
        slab(c,Frame{t.at(0,0,.0405f),t.u,t.v,t.n},{{-.165f,.110f},{.165f,.110f},{.176f,.190f},{.126f,.262f},{-.126f,.262f},{-.176f,.190f}},.006f,.0020f,.008f,stone);
        slab(c,Frame{t.at(0,0,.0520f),t.u,t.v,t.n},{{-.172f,-.205f},{.172f,-.205f},{.180f,.030f},{.150f,.060f},{-.150f,.060f},{-.180f,.030f}},.017f,.0050f,.012f,deck,.004f);
        // The head restraint: a flat wedge on two blades.
        const Quat nod=Quat::rotX(-.110f);
        const Frame h{r.at(0,.424f,-.022f),X,rotate(nod,Y),rotate(nod,Z)};
        for(float s:{-1.f,1.f}) plate(c,Frame{r.at(s*.062f,.310f,-.034f),r.u,r.v,r.n},0,0,.0135f,.050f,.008f,.002f,satin);
        slab(c,Frame{h.at(0,0,.004f),h.u,h.v,h.n},{{-.112f,-.092f},{.112f,-.092f},{.142f,-.040f},{.142f,.030f},{.106f,.092f},{-.106f,.092f},{-.142f,.030f},{-.142f,-.040f}},.050f,.014f,.018f,hide,.010f);
        slab(c,Frame{h.at(0,0,-.066f),h.u,h.v,h.n*-1.f},{{-.106f,-.086f},{.106f,-.086f},{.135f,-.036f},{.135f,.028f},{.100f,.086f},{-.100f,.086f},{-.135f,.028f},{-.135f,-.036f}},.026f,.010f,.016f,hard);
    }

    // ---- the back: three cushions that fold up, three backs, a shelf under the glass ---------
    static constexpr float kWall=-1.118f;
    void bench() {
        const Quat q=Quat::rotX(-.055f),lean=Quat::rotX(-.225f);
        const Frame f{at(0,.778f,-.595f),X,rotate(q,Z),rotate(q,Y)};
        const Frame r{at(0,1.060f,-.872f),X,rotate(lean,Y),rotate(lean,Z)};
        const float span[4]={-.735f,-.168f,.168f,.735f};
        for(int i=0;i<3;++i) {
            const float x0=span[i]+.004f,x1=span[i+1]-.004f,mid=(x0+x1)*.5f,w=(x1-x0)*.5f;
            const bool centre=i==1;
            // Cushion: a soft plate on a hard tray, hinged at the back, open space under it.
            const float cut=centre?.020f:.045f,front=centre?.190f:.205f;
            Frame k=f;k.o=f.at(mid,0);
            slab(c,Frame{k.at(0,0,-.060f),k.u,k.v,k.n},{{-w+.012f,-.215f},{w-.012f,-.215f},{w-.012f,front-.045f},{w-cut,front-.012f},{-w+cut,front-.012f},{-w+.012f,front-.045f}},.030f,.006f,.012f,hard,0,true);
            slab(c,k,{{-w,-.230f},{w,-.230f},{w,front-.040f},{w-cut,front},{-w+cut,front},{-w,front-.040f}},.066f,.018f,.022f,hide,.006f);
            slab(c,Frame{k.at(0,0,.0085f),k.u,k.v,k.n},{{-w+.050f,-.205f},{w-.050f,-.205f},{w-.050f,front-.075f},{w-.050f-cut*.6f,front-.045f},{-w+.050f+cut*.6f,front-.045f},{-w+.050f,front-.075f}},.012f,.0060f,.014f,airy,.004f);
            // Its loop for folding, and the buckles between.
            plate(c,Frame{k.at(0,front+.004f,-.020f),k.u,k.n,k.v},0,0,.020f,.0055f,.006f,.0015f,web);
            for(float s:{-1.f,1.f}) if(!centre) {
                const size_t from=c.verts.size();
                addBox(c,at(mid+s*(w-.075f),.640f,-.735f),{.014f,.100f,.016f},flat,hard.col);
                tag(c,from,hard);
            }
            // Back: hexagon like the front ones, the same panel let into it.
            Frame b_=r;b_.o=r.at(mid,0);
            const float top=.296f,sh=centre?.035f:.075f;
            slab(c,b_,{{-w,-.262f},{w,-.262f},{w,top-.085f},{w-sh,top},{-w+sh,top},{-w,top-.085f}},.085f,.018f,.022f,hide,.006f);
            slab(c,Frame{b_.at(0,0,.0085f),b_.u,b_.v,b_.n},{{-w+.050f,-.230f},{w-.050f,-.230f},{w-.050f,top-.120f},{w-.050f-sh*.55f,top-.060f},{-w+.050f+sh*.55f,top-.060f},{-w+.050f,top-.120f}},.012f,.0060f,.014f,airy,.004f);
            // Low head restraints keep the view through the rear glass.
            const Quat nod=Quat::rotX(-.150f);
            const Frame h{r.at(mid,.372f,-.018f),X,rotate(nod,Y),rotate(nod,Z)};
            const float hw=centre?.092f:.132f;
            slab(c,h,{{-hw+.025f,-.058f},{hw-.025f,-.058f},{hw,-.026f},{hw,.016f},{hw-.034f,.056f},{-hw+.034f,.056f},{-hw,.016f},{-hw,-.026f}},.064f,.014f,.018f,hide,.008f,true);
            for(float s:{-1.f,1.f}) plate(c,Frame{r.at(mid+s*.045f,.300f,-.045f),r.u,r.v,r.n},0,0,.009f,.036f,.008f,.002f,satin);
        }
        // What the backs stand on: the wall to the bed, the shelf, and dark cheeks at the sides.
        sheet(c,6,1,hard,Z,[&](int i,int j){return at((j?.286f:.266f)*(i-3),j?1.446f:kFloor,kWall);});
        // The shelf draws back at its ends, to where the doors shut.
        const P2 edge[]={{-.862f,-1.075f},{-.745f,-.990f},{-.37f,-.990f},{.37f,-.990f},{.745f,-.990f},{.862f,-1.075f}};
        for(int k=0;k<5;++k) {
            const P2 a=edge[k],e=edge[k+1];
            const Vec3 out=normalize(Vec3(-(e.y-a.y),.2f,e.x-a.x));
            auto p=[&](int i,float y,float dz){return at(i?e.x:a.x,y,(i?e.y:a.y)+dz);};
            sheet(c,1,1,deck,Y,[&](int i,int j){return j?at(i?e.x:a.x,1.446f,kWall-.004f):p(i,1.376f,-.006f);});
            sheet(c,1,1,deck,Y+out,[&](int i,int j){return p(i,j?1.376f:1.368f,j?-.006f:0);});
            sheet(c,1,1,hard,out,[&](int i,int j){Vec3 v=p(i,j?1.368f:kFloor,j?0:.085f);if(!j) v.x=clampf(v.x,-.80f,.80f);return v;});
        }
        // Belts come out of the shelf and lie down over each back.
        for(int i=0;i<3;++i) {
            const float x=i==1?-.118f:(i?.560f:-.560f);
            ribbon({at(x,1.392f,-1.020f),r.at(x,.302f,.010f),r.at(x,.268f,.026f),r.at(x*.985f,.060f,.029f),r.at(x*.950f,-.205f,.030f),at(x*.93f,.800f,-.770f)},X,.0225f);
            slab(c,Frame{at(x,1.388f,-1.015f),X,Z,Y},box(-.036f,.036f,-.016f,.016f),.012f,.003f,.005f,hard);
        }
    }
    // Webbing along a line, seen from both sides.
    void ribbon(const std::vector<Vec3>& p,Vec3 across,float half) {
        const Vec3 n=normalize(cross(p.back()-p.front(),across));
        for(float s:{-1.f,1.f}) sheet(c,1,int(p.size())-1,web,n*s,[&](int i,int j){return p[j]+across*(i?half:-half)+n*(s*.0007f);});
    }

    // ---- the doors: the same facets as the dash, turned along the car ----------------------
    static float belt(float z) {return z>.880f?lerpf(1.3540f,1.3130f,saturate((z-.940f)/.627f)):z>.147f?lerpf(1.422f,1.376f,(z-.147f)/.733f):
                                z>-.136f?1.4205f:lerpf(1.419f,1.476f,saturate((-.136f-z)/.638f));}
    static float glassX(float z) {return z>.880f?.924f:z>.147f?lerpf(.904f,.918f,(z-.147f)/.733f):z>-.136f?lerpf(.916f,.904f,(z+.136f)/.283f):.915f;}
    struct Leaf {
        Mesh* m;
        float s,front,rear;         // side, and the ends along the car
        float swell0,swell1;        // the band grows out of the door between these
        float arm0,arm1;            // the arm rest
        bool speaker;
    };
    // How far the band and the arm rest stand out at z.
    static float ramp(float z,float a,float b) {return saturate((z-a)/(b-a));}
    void leaf(const Leaf& k) {
        Mesh& t=*k.m;
        const float s=k.s;
        const Vec3 in=-s*X;
        auto V=[&](float x,float y,float z){return at(s*x,y,z);};
        auto band=[&](float z){return k.speaker?ramp(z,k.swell0,k.swell1):1.f;};
        auto arm=[&](float z){return std::min(ramp(z,k.arm0,k.arm0-.070f),ramp(z,k.arm1,k.arm1+.050f));};
        using Stops=std::vector<float>;
        const Stops glass=k.speaker?Stops{k.front,.880f,.147f,k.rear}:Stops{k.front,-.774f,k.rear};
        const Stops along=k.speaker?Stops{k.front,k.swell0,k.swell1,k.rear}:Stops{k.front,k.rear};
        Stops elbow={k.front,k.arm0,k.arm0-.070f,k.arm1+.050f,k.arm1,k.rear};
        if(k.arm0>k.front-.004f) elbow.erase(elbow.begin()+1);
        // Every stretch between two stops is a set of flat facets of its own.
        auto run=[&](const Stops& zs,const Skin& sk,float r,Vec3 seen,auto section){
            for(size_t a=0;a+1<zs.size();++a) {
                const Loop p=rounded(section(zs[a]),r,false),q=rounded(section(zs[a+1]),r,false);
                sheet(t,int(p.size())-1,2,sk,seen,[&](int i,int j){
                    const float w=j*.5f,z=lerpf(zs[a],zs[a+1],w);
                    return V(lerpf(p[i].x,q[i].x,w),lerpf(p[i].y,q[i].y,w),z);
                });
            }
        };
        run(glass,deck,.007f,in+Y,[&](float z){const float y=belt(z),x=glassX(z);return Loop{{x-.002f,y-.010f},{x-.014f,y-.003f},{x-.052f,y-.022f},{.846f,1.252f},{.846f,1.2405f}};});
        run(along,gloss,.001f,in,[&](float){return Loop{{.846f,1.2405f},{.858f,1.2375f},{.846f,1.232f}};});
        auto face=[&](float z){return .834f-.034f*band(z);};
        run(along,white,.0055f,in+Y,[&](float z){const float f=face(z);return Loop{{.846f,1.232f},{f+.004f,1.206f},{f,1.194f},{f,kLine1}};});
        run(along,white,.001f,-Y,[&](float z){const float f=face(z);return Loop{{f,kLine1},{f+.0020f,kLine1}};});
        run(along,white,.001f,Y,[&](float z){const float f=face(z);return Loop{{f+.0020f,kLine0},{f,kLine0}};});
        run(along,white,.004f,in-Y,[&](float z){const float f=face(z);return Loop{{f,kLine0},{f+.001f,1.166f},{f+.010f,1.159f},{f+.026f,1.158f}};});
        run(along,hard,.003f,in,[&](float z){const float f=face(z);return Loop{{f+.026f,1.158f},{f+.036f,1.151f},{std::max(f+.030f,.846f),1.140f}};});
        // The lamps are one mesh that stays with the car: a light in a front door would hang in
        // the air when that opens. There the line is a paint far brighter than white instead.
        const Skin lit{line*2.4f,Cover::Polymer};
        for(size_t a=0;a+1<along.size();++a) {
            auto strip=[&](float u,float v){return V(lerpf(face(along[a]),face(along[a+1]),u)+.0009f,lerpf(kLine0-.0003f,kLine1+.0003f,v),lerpf(along[a],along[a+1],u));};
            if(k.speaker) sheet(t,2,1,lit,in,[&](int i,int j){return strip(i*.5f,float(j));});
            else patch(b,2,1,in,line,strip);
        }
        run(along,stone,.006f,in,[&](float z){const float f=face(z);return Loop{{std::max(f+.030f,.846f),1.140f},{.851f,1.134f},{.860f,1.040f},{.856f,1.012f}};});
        // The arm rest comes out of the stone facet: soft on top, an angular beam below.
        run(elbow,hide,.009f,in+Y,[&](float z){const float e=arm(z);return Loop{{.856f,1.012f},{.850f-.012f*e,1.004f},{.850f-.092f*e,.996f},{.850f-.106f*e,.982f},{.850f-.102f*e,.956f}};});
        run(elbow,hard,.007f,in-Y,[&](float z){const float e=arm(z);return Loop{{.850f-.102f*e,.956f},{.850f-.084f*e,.938f},{.850f-.010f*e,.916f},{.850f,.900f},{.846f,.660f},{.838f,.622f},{.852f,.606f},{.866f,.596f}};});
        // Ends of the door, for when it stands open.
        for(float e:{k.front,k.rear}) {
            std::vector<Vec3> p;
            const float f=face(e),y=belt(e);
            for(P2 q:Loop{{glassX(e)-.014f,y-.003f},{glassX(e)-.052f,y-.022f},{.846f,1.250f},{.846f,1.232f},{f+.004f,1.206f},{f,1.194f},{f+.001f,1.166f},{f+.026f,1.158f},{.851f,1.134f},{.860f,1.040f},{.850f,1.000f},{.850f,.900f},{.846f,.660f},{.838f,.622f},{.856f,.606f}})
                p.push_back(V(q.x,q.y,e));
            // Out to the back of the steel, which leans out up to the crease.
            auto steel=[](float y){return y<.625f?.866f:y<1.24f?.898f+.1374f*(y-.596f):lerpf(.984f,.905f,saturate((y-1.24f)/.13f));};
            sheet(t,int(p.size())-1,1,hard,e==k.front?Z:-Z,[&](int i,int j){return j?Vec3(s*std::max(steel(p[i].y-g)-(k.speaker?0.f:.014f),std::fabs(p[i].x)),p[i].y,p[i].z):p[i];});
        }
        if(k.speaker) {
            // The steel turns in under the sill; its back, and the two ends of that.
            const float zs[]={-.006f,.985f};
            const Loop p={{.850f,.608f},{.897f,.592f},{.815f,.4875f}};
            sheet(t,2,1,hard,in+Y,[&](int i,int j){return V(p[i].x+(i==2?.016f*j:0),p[i].y,zs[j]);});
            for(int j=0;j<2;++j) fan(t,hard,j?Z:-Z,{V(.850f,.650f,zs[j]),V(.898f,.650f,zs[j]),V(.908f,.598f,zs[j]),V(.824f+.016f*j,.4865f,zs[j]),V(.813f+.016f*j,.4875f,zs[j])});
        }
        const Frame lower{V(.8475f,0,0),Z,Y,in};
        // A deep pocket: one wall bent in towards the door at both ends, dark behind it.
        {
            const float z0=k.speaker?k.front-.050f:k.front-.030f,z1=k.speaker?k.rear+.050f:-.470f;
            struct Bend {float z,off,y;};
            const Bend o[]={{z0,-.002f,.742f},{z0-.060f,.060f,.795f},{z1+.060f,.060f,.795f},{z1,-.002f,.758f}};
            const Bend n[]={{z0-.016f,-.002f,.742f},{z0-.067f,.050f,.795f},{z1+.067f,.050f,.795f},{z1+.016f,-.002f,.758f}};
            const float low=.644f;
            for(int a=0;a<3;++a) {
                auto cut=[&](int e){return rounded({{0,low},{0,o[e].y},{1,n[e].y},{1,low+.012f}},.004f,false);};
                const Loop p=cut(a),q=cut(a+1);
                auto put=[&](int e,P2 v){const float f=saturate(v.x);return lower.at(lerpf(o[e].z,n[e].z,f),v.y,lerpf(o[e].off,n[e].off,f));};
                sheet(t,int(p.size())-1,1,stone,Y,[&](int i,int j){return j?put(a+1,q[i]):put(a,p[i]);});
            }
            sheet(t,3,1,gloss,Y,[&](int i,int j){return lower.at(n[i].z,low+.012f,j?n[i].off:-.001f);});
            sheet(t,3,1,hard,-Y,[&](int i,int j){return lower.at(o[i].z,low,j?o[i].off:-.001f);});
        }
        if(k.speaker) {
            // The loudspeaker ahead of the arm rest: a cut plate with rows of holes.
            const Frame q{V(.8480f,0,0),Z,Y,in};
            slab(t,Frame{q.at(0,0,.0045f),q.u,q.v,q.n},{{k.arm0+.030f,.835f},{k.front-.045f,.835f},{k.front-.030f,.860f},{k.front-.060f,.975f},{k.arm0+.050f,.975f},{k.arm0+.030f,.950f}},.007f,.0025f,.008f,hard);
            const size_t from=t.verts.size();
            for(int j=0;j<13;++j) for(int i=0;i<34;++i) {
                const float y=.846f+.0097f*j,z=k.arm0+.044f+.0097f*(i+.5f*(j&1));
                if(z>k.front-.044f-.30f*std::max(0.f,y-.862f) || z<k.arm0+.042f) continue;
                disc(t,q.at(z,y,.0052f),q.n,.0027f,gloss.col,7);
            }
            tag(t,from,gloss);
        }
        // Window switches, a pull, and the lit button that opens the door.
        const float a0=k.arm0-.085f;
        const Frame top{V(.797f,1.0000f,0),X*s,Z,normalize(Vec3(-s*.10f,1,0))};
        auto onTop=[&](float z,float up){Frame q=top;q.o=V(.797f,.9995f,z)+top.n*up;return q;};
        const int keys=k.speaker&&s<0?4:1;
        slab(t,onTop(a0-.045f,.0022f),box(-.030f,.026f,-.050f,.050f),.006f,.0016f,.006f,gloss);
        for(int i=0;i<keys;++i) {
            const float x=keys==4?(i%2?.0105f:-.0155f):-.0025f,z=a0-.045f+(keys==4?(i/2?-.0205f:.0205f):0);
            slab(t,onTop(z,.0062f),{{x-.0100f,-.0150f},{x+.0100f,-.0150f},{x+.0100f,.0120f},{x-.0100f,.0120f}},.006f,.0018f,.003f,hard);
        }
        const float g0=a0-.140f;
        slab(t,onTop(g0-.070f,.0014f),{{-.034f,-.078f},{.022f,-.078f},{.022f,.078f},{-.034f,.078f}},.004f,.0014f,.010f,hard);
        slab(t,onTop(g0-.070f,.0020f),{{-.027f,-.070f},{.015f,-.070f},{.015f,.070f},{-.027f,.070f}},.002f,.0008f,.008f,gloss);
        {
            const Vec3 o=V(.8555f,1.092f,k.speaker?k.arm0+.010f:k.arm0-.040f);
            const Vec3 n=normalize(Vec3(-s,-.09f,0));
            const Frame q{o,Z,normalize(cross(n,Z)*(-s)),n};
            slab(t,Frame{q.at(0,0,.0040f),q.u,q.v,q.n},{{-.032f,-.0105f},{.032f,-.0105f},{.026f,.0105f},{-.026f,.0105f}},.006f,.0018f,.003f,gloss);
            const size_t from=t.verts.size();
            glowQuad(k.speaker?t:b,q.n,q.at(-.0055f,-.0010f,.0046f),q.at(.0055f,-.0010f,.0046f),q.at(.0055f,.0010f,.0046f),q.at(-.0055f,.0010f,.0046f),k.speaker?line*2.4f:line);
            tag(t,from,hard);
        }
    }
    // The frame of the side glass, on the door it moves with.
    void windowFrame(float s) {
        Mesh& t=m.panel[s<0?PanelDoorL:PanelDoorR];
        auto V=[&](float x,float y,float z){return at(s*x,y,z);};
        const Vec3 in=-s*X;
        auto post=[&](std::vector<std::vector<Vec3>> row){
            const int n=int(row[0].size())-1,k=int(row.size())-1;
            for(int a=0;a<k;++a) for(int e=0;e<n;++e) sheet(t,1,1,hard,in-Y*(n>1&&!e?.9f:0.f),[&](int i,int j){return row[a+j][e+i];});
        };
        // Behind the pane, next to the middle pillar.
        post({{V(.907f,1.398f,.156f),V(.814f,1.726f,.072f)},{V(.890f,1.396f,.144f),V(.796f,1.724f,.060f)},{V(.888f,1.396f,.004f),V(.795f,1.724f,.004f)},{V(.900f,1.396f,-.016f),V(.808f,1.724f,-.014f)}});
        // Between the pane and the small triangle by the mirror.
        // It holds the mirror's arm, so it is thick; its foot is cut back to the glass.
        post({{V(.914f,1.340f,.884f),V(.903f,1.376f,.878f),V(.855f,1.558f,.837f)},{V(.900f,1.318f,.906f),V(.858f,1.350f,.902f),V(.836f,1.548f,.856f)},
              {V(.900f,1.308f,1.062f),V(.858f,1.346f,1.058f),V(.836f,1.506f,1.012f)},{V(.924f,1.325f,1.080f),V(.910f,1.360f,1.078f),V(.873f,1.512f,1.030f)}});
    }

    // ---- what stays when everything opens: pillars, roof, floor ------------------------------
    void frame() {
        for(float s:{-1.f,1.f}) {
            auto V=[&](float x,float y,float z){return at(s*x,y,z);};
            const Vec3 in=-s*X;
            // Rows of points turned into flat facets, one after the other.
            auto facets=[&](const Skin& sk,Vec3 seen,const std::vector<std::vector<Vec3>>& row,int cut=6){
                for(size_t a=0;a+1<row.size();++a) sheet(c,int(row[a].size()-1)*cut,1,sk,seen,[&](int i,int j){
                    const auto& r=row[a+j];
                    const int k=std::min(i/cut,int(r.size())-2);
                    return lerp(r[k],r[k+1],float(i-k*cut)/cut);
                });
            };
            // Windscreen pillar, from the corner of the dash to the header.
            {
                std::vector<std::vector<Vec3>> row(6);
                const Vec3 side[]={{.948f,1.313f,1.567f},{.888f,1.520f,.981f},{.865f,1.557f,.839f},{.816f,1.724f,.293f}};
                const float when[]={0,.46f,.571f,1};
                const Vec3 up(0,.943f,.332f);
                for(int i=0;i<4;++i) {
                    const Vec3 w=lerp(Vec3(.839f,1.318f,1.851f),Vec3(.661f,1.841f,.363f),when[i]),e=side[i];
                    const Vec3 a=w-X*.026f-up*.004f,p=w-X*.018f-up*.026f,q=e-Vec3(.040f,.012f,.010f),r=e-Vec3(.018f,.028f,.004f),z=e-Vec3(.005f,.022f,0);
                    int k=0;
                    for(Vec3 v:{a,p,lerp(p,q,.5f)-Y*.010f,q,r,z}) row[k++].push_back(V(v.x,v.y,v.z));
                }
                facets(deck,in-Y*.8f-Z*.6f,row,3);
                const Vec3 rail[]={{.646f,1.833f,.293f},{.656f,1.799f,.293f},{.7514f,1.7518f,.293f},{.792f,1.718f,.293f},{.820f,1.710f,.293f},{.820f,1.710f,.293f}};
                std::vector<std::vector<Vec3>> turn;
                for(int k=0;k<6;++k) turn.push_back({row[k].back(),V(rail[k].x,rail[k].y,rail[k].z)});
                facets(deck,in-Y*.8f-Z*.6f,turn,1);
            }
            // The corner in front of the door, down from the triangle of glass to the dash.
            {
                std::vector<std::vector<Vec3>> row(5);
                for(float z:{.985f,1.250f,1.567f,1.838f}) {
                    const bool nose=z>1.6f;
                    const float y=nose?1.316f:belt(z),x=nose?.836f:z<1.f?.931f:.946f,l=deckY(z);
                    row[0].push_back(V(x-.002f,y-.008f,z));
                    row[1].push_back(V(x-(nose?.004f:.014f),y-.003f,z));
                    row[2].push_back(V(nose?.826f:x-.052f,std::max(y-.022f,l+.004f),z));
                    const float k=saturate((z-.985f)/.853f);
                    row[3].push_back(V(lerpf(.846f,.822f,k),lerpf(1.249f,l+.002f,std::sqrt(k)),z));
                    row[4].push_back(V(kEnd-.004f,l+.0005f,z));
                }
                facets(deck,in+Y,row,2);
                // Its end towards the door, and the wall of the footwell below.
                sheet(c,4,1,hard,-Z,[&](int i,int j){const Vec3 p=row[i][0]-Y*.0015f;return j?Vec3(p.x,g+.860f,p.z):p;});
                sheet(c,2,2,hard,in,[&](int i,int j){return V(.800f,lerpf(kFloor,1.16f,i*.5f),lerpf(.900f,1.170f,j*.5f));});
                sheet(c,1,1,hard,-Z,[&](int i,int j){return V(i?(j?.905f:.850f):.800f,j?1.16f:kFloor,.990f);});
            }
            // Middle pillar: hard below the glass, soft above, the belt comes out of it.
            {
                std::vector<std::vector<Vec3>> low(4),high(4);
                const Vec3 at_[]={{.838f,.600f,0},{.838f,1.250f,0},{.880f,1.415f,0},{.788f,1.722f,0}};
                for(int i=0;i<4;++i) {
                    const Vec3 p=at_[i];
                    const std::vector<Vec3> r={{p.x+.030f,p.y,-.176f},{p.x,p.y,-.160f},{p.x-.004f,p.y,-.028f},{p.x+.024f,p.y,-.004f}};
                    for(int k=0;k<4;++k) {
                        if(i<3) low[k].push_back(V(r[k].x,r[k].y,r[k].z));
                        if(i>1) high[k].push_back(V(r[k].x,r[k].y,r[k].z));
                    }
                }
                facets(hard,in,low,2);
                facets(deck,in,high,3);
                // The rubber the door shuts against.
                const float lip[][2]={{.600f,.850f},{.640f,.878f},{1.235f,.960f},{1.330f,.918f},{1.400f,.893f}};
                sheet(c,4,1,gloss,in+Z,[&](int i,int j){return V(lip[i][1]-(j?.000f:.012f),lip[i][0],j?.012f:-.070f);});
                const Vec3 o=V(.853f,1.505f,-.092f),n=normalize(Vec3(-s*.955f,-.295f,0));
                const Frame q{o+n*.012f,Z,normalize(Vec3(-s*.295f,.955f,0)),n};
                slab(c,q,{{-.030f,-.036f},{.030f,-.036f},{.030f,.026f},{.018f,.040f},{-.018f,.040f},{-.030f,.026f}},.014f,.004f,.007f,hard);
                slab(c,Frame{q.at(0,-.004f,.004f),q.u,q.v,q.n},box(-.0255f,.0255f,-.0065f,.0065f),.004f,.0014f,.004f,satin);
                // Webbing down to the seat, its tongue half way.
                const float sx=std::fabs(d.cab.hip.x);
                const Vec3 a=q.at(0,-.008f,.007f),e=V(sx+.262f,.700f,.085f);
                ribbon({a,lerp(a,e,.5f)+Vec3(-s*.006f,0,-.012f),e},Z,.0225f);
                const Vec3 k=lerp(a,e,.56f)+Vec3(-s*.008f,0,-.010f);
                slab(c,Frame{k,Z,normalize(a-e),in},{{-.029f,-.016f},{.029f,-.016f},{.024f,.018f},{-.024f,.018f}},.006f,.002f,.004f,hard,0,true);
                pad(c,V(sx+.262f,.690f,.085f),{.009f,.022f,.028f},.004f,hard.col);
            }
            // Rail between the doors and the glass of the roof.
            {
                struct Cut {float z,x,y,ox,oy;};
                const Cut cut[]={{.293f,.668f,1.836f,.816f,1.724f},{.142f,.676f,1.878f,.816f,1.725f},{-.156f,.694f,1.8357f,.822f,1.703f},{-.454f,.709f,1.793f,.848f,1.645f},{-.761f,.725f,1.7498f,.874f,1.586f},{-1.049f,.742f,1.709f,.862f,1.560f}};
                std::vector<std::vector<Vec3>> row(5);
                for(const Cut& k:cut) {
                    const float x=k.x-.022f,y=k.y-.003f;
                    int i=0;
                    for(P2 p:Loop{{x,y},{x+.010f,y-.034f},{lerpf(x,k.ox,.62f),lerpf(y-.034f,k.oy,.55f)-.006f},{k.ox-.024f,k.oy-.006f},{k.ox+.004f,k.oy-.014f}}) row[i++].push_back(V(p.x,p.y,k.z));
                }
                facets(deck,in-Y,row,2);
            }
            // Behind the rear glass, round to the back window.
            facets(deck,in+Z,{{V(.902f,1.455f,-.774f),V(.861f,1.592f,-.762f)},{V(.886f,1.425f,-.788f),V(.846f,1.588f,-.774f)},
                              {V(.846f,1.350f,-.985f),V(.790f,1.655f,-.965f)},{V(.700f,1.395f,-1.108f),V(.640f,1.680f,-1.085f)},{V(.640f,1.420f,-1.136f),V(.578f,1.662f,-1.136f)}},4);
            fan(c,deck,in-Y+Z,{V(.846f,1.588f,-.774f),V(.790f,1.655f,-.965f),V(.838f,1.585f,-1.049f)});
            sheet(c,2,1,deck,in-Y+Z,[&](int i,int j){return j?V(lerpf(.720f,.838f,i*.5f),lerpf(1.700f,1.560f,i*.5f),-1.049f):i==0?V(.640f,1.680f,-1.085f):i==1?V(.790f,1.655f,-.965f):V(.846f,1.588f,-.774f);});
            // Sill: a step with a bare metal plate where feet go over it.
            {
                sheet(c,2,1,hard,in+Y,[&](int i,int j){const P2 p[]={{.772f,kFloor},{.780f,.594f},{.866f,.596f}};return V(p[i].x,p[i].y,j?kWall:.985f);});
                slab(c,Frame{V(.812f,.5975f,.48f),Z,X*s,Y},{{-.300f,-.018f},{.300f,-.018f},{.285f,.016f},{-.285f,.016f}},.003f,.0010f,.004f,satin);
            }
            // Mats, with a sewn border.
            const float mx=.452f;
            slab(c,Frame{V(mx,kFloor+.009f,.70f),X*s,Z,Y},{{-.255f,-.300f},{.285f,-.300f},{.285f,.180f},{.225f,.270f},{-.255f,.270f}},.008f,.0025f,.018f,floorMat);
            slab(c,Frame{V(mx-.02f,kFloor+.009f,-.36f),X*s,Z,Y},{{-.290f,-.170f},{.300f,-.170f},{.300f,.120f},{-.290f,.120f}},.008f,.0025f,.018f,floorMat);
            // Sun visor: a thin blade that lies under the glass by the header.
            const Vec3 up(0,.943f,.332f),down=normalize(Vec3(0,-.332f,.943f));
            const Vec3 o=V(.335f,1.8315f,.392f)-up*.021f;
            slab(c,Frame{o,X*s,down,up*-1.f},{{-.205f,0},{.205f,0},{.205f,.062f},{.192f,.078f},{-.192f,.078f},{-.205f,.062f}},.010f,.0035f,.008f,deck,0,true);
        }
        // Header, with a flat unit for the lamps and the microphone in the middle.
        auto across=[&](const Skin& sk,Vec3 seen,const Loop& zy,float w0,float w1){
            const Loop p=rounded(zy,.008f,false);
            sheet(c,int(p.size())-1,4,sk,seen,[&](int i,int j){
                const float w=lerpf(w0,w1,float(i)/(p.size()-1));
                return at(lerpf(-w,w,j*.25f),p[i].y,p[i].x);
            });
        };
        across(deck,-Y,{{.384f,1.8300f},{.352f,1.8080f},{.205f,1.8130f},{.128f,1.8650f},{.136f,1.8760f}},.640f,.662f);
        across(deck,-Y+Z,{{-1.038f,1.7060f},{-1.060f,1.6720f},{-1.128f,1.6480f},{-1.138f,1.6560f}},.725f,.590f);
        {
            const Frame q{at(0,1.8065f,.290f),X,Z,normalize(Vec3(0,-1,.034f))};
            slab(c,q,{{-.090f,-.050f},{.090f,-.050f},{.104f,.040f},{-.104f,.040f}},.010f,.003f,.008f,hard);
            for(float s:{-1.f,1.f}) {
                plate(c,q,s*.058f,-.004f,.024f,.024f,.003f,.0012f,{{.50f,.51f,.50f},Cover::Polymer},.0016f);
                plate(c,q,s*.013f,.018f,.008f,.006f,.003f,.0010f,gloss,.0014f);
            }
        }
        // The mirror hangs from the glass; behind it the housing of the cameras.
        {
            const Vec3 up(0,.943f,.332f),down=normalize(Vec3(0,-.332f,.943f));
            const Vec3 o=at(0,1.8000f,.480f)-up*.004f;
            slab(c,Frame{o-up*.030f,X,down,up*-1.f},{{-.070f,-.085f},{.070f,-.085f},{.058f,.110f},{-.058f,.110f}},.026f,.007f,.014f,hard);
            const Vec3 e=at(0,1.7450f,.420f);
            const size_t from=c.verts.size();
            addCyl(c,o-up*.028f,e+Z*.012f,.0095f,hard.col,16);
            tag(c,from,hard);
            const Quat q=Quat::rotY(.10f)*Quat::rotX(-.10f);
            const Frame f=facing(e,q);
            slab(c,f,{{-.118f,-.029f},{.118f,-.029f},{.126f,.004f},{.114f,.032f},{-.114f,.032f},{-.126f,.004f}},.020f,.005f,.010f,gloss,0,true);
            Mesh pane;
            slab(pane,Frame{f.at(0,.0012f,.0010f),f.u,f.v,f.n},{{-.110f,-.0245f},{.110f,-.0245f},{.1175f,.0020f},{.107f,.0265f},{-.107f,.0265f},{-.1175f,.0020f}},.002f,.0008f,.008f,{{.31f,.42f,.50f},Cover::Brushed});
            const uint32_t base=uint32_t(m.metal.verts.size());
            for(auto v:pane.verts) {v.uv[0]=v.pos.x;m.metal.verts.push_back(v);}
            for(auto i:pane.idx) m.metal.idx.push_back(i+base);
        }
        // Floor, toe board, the wall in front of it and the dark behind the dash.
        sheet(c,8,10,carpet,Y,[&](int i,int j){return at(-.80f+.20f*i,kFloor,lerpf(kWall,.985f,j*.1f));});
        sheet(c,8,1,carpet,Y-Z,[&](int i,int j){return at(-.80f+.20f*i,j?.760f:kFloor,j?1.150f:.985f);});
        sheet(c,8,1,hard,-Z,[&](int i,int j){return at(-.80f+.20f*i,j?1.180f:.760f,j?1.160f:1.150f);});
        sheet(c,8,1,hard,-Y,[&](int i,int j){return at(-.80f+.20f*i,.930f,j?1.160f:1.050f);});
    }
};

void build(Design& d) {
    Cab k(d);
    k.dashboard();
    k.screen();
    k.rim();
    k.console();
    for(float s:{-1.f,1.f}) {
        k.seat(s*std::fabs(d.cab.hip.x));
        k.leaf({&d.m.panel[s<0?PanelDoorL:PanelDoorR],s,.978f,.004f,.745f,.610f,.610f,.060f,true});
        k.leaf({&d.m.cabin,s,-.168f,-1.112f,-.168f,-.169f,-.215f,-.700f,false});
        k.windowFrame(s);
    }
    k.bench();
    k.frame();
    // The game loads a needle for every car; this one has no dial to turn it.
    patch(d.m.needle,1,1,-Z,Vec3(1),[](float u,float v){return Vec3((2*u-1)*.0015f,v,0);});
}

// The donor's light bar floats above the bonnet and past its corners. The real one is a
// thin line in the dark slot under the leading edge, broken where the nose turns.
void lightBar(Design& d) {
    for(int i=0;i<2;++i) {
        Mesh& l=d.m.lamp[i];
        if(l.verts.empty()) continue;
        const float s=l.verts.front().pos.x<0?-1.f:1.f;
        const Vec3 col=l.verts.front().col;
        l=Mesh();
        struct Stop {float x,y,z;};
        const Stop a[]={{.004f,1.0060f,2.6890f},{.578f,1.0150f,2.6680f},{.925f,1.0810f,2.4410f}};
        for(int k=0;k<2;++k) for(int part=0;part<3;++part) {
            // Face, upper and lower return into the slot.
            const Vec3 seen=part==0?normalize(Vec3(k?s*.55f:s*.04f,.05f,.83f)):part==1?Y:-Y;
            patch(l,k?10:14,1,seen,col,[&](float u,float v){
                const Stop p=a[k],q=a[k+1];
                const Vec3 c(s*lerpf(p.x,q.x,u),d.g+lerpf(p.y,q.y,u),lerpf(p.z,q.z,u));
                const float half=.0058f;
                return part==0?c+Y*(half*(2*v-1)):c+Y*(part==1?half:-half)-Z*(.012f*v);
            });
        }
    }
}
// The nose. A straight set of bars was laid over the bumper and stuck out past its corners;
// the narrow intake behind them is the real one. The lower edge of the nose had one point
// two centimetres too far back, a fold as soon as facets get their own light.
void nose(Design& d) {
    Mesh& b=d.m.panel[PanelFrontBumper];
    Mesh kept;
    std::vector<int> to(b.verts.size(),-1);
    for(size_t k=0;k+2<b.idx.size();k+=3) {
        bool bar=true;
        for(int i=0;i<3;++i) {
            const SimpleVertex& v=b.verts[b.idx[k+i]];
            const float y=v.pos.y-d.g;
            bar=bar && v.pos.z>2.600f && std::fabs(v.pos.x)<.680f && y>.510f && y<.642f && v.col.x<.02f;
        }
        if(!bar) for(int i=0;i<3;++i) {
            int& n=to[b.idx[k+i]];
            if(n<0) {n=int(kept.verts.size());kept.verts.push_back(b.verts[b.idx[k+i]]);}
            kept.idx.push_back(uint32_t(n));
        }
    }
    b.verts.swap(kept.verts);b.idx.swap(kept.idx);
    auto mend=[&](Mesh& m){for(auto& v:m.verts)
        if(std::fabs(std::fabs(v.pos.x)-.595f)<.002f && std::fabs(v.pos.y-d.g-.644f)<.0015f && std::fabs(v.pos.z-2.600f)<.002f) v.pos.z=2.6185f;};
    mend(d.m.shell);
    for(auto& p:d.m.panel) mend(p);
    const Skin black{cityCar::carbon,Cover(0)};
    if(d.close) {
        std::vector<std::vector<Vec3>> bar;
        for(float x:{-.516f,0.f,.516f}) bar.push_back({Vec3(x,d.g+.529f,2.470f),Vec3(x,d.g+.531f,2.562f),Vec3(x,d.g+.538f,2.565f),Vec3(x,d.g+.541f,2.470f)});
        hull(b,black,bar,false,false);
    } else for(float s:{-1.f,1.f}) {
        // Thinned out, the slot under each corner lost its back.
        const Vec3 p[]={{s*.595f,.676f,2.622f},{s*.958f,.674f,2.384f},{s*.954f,.645f,2.378f},{s*.595f,.644f,2.6175f}};
        sheet(b,1,1,Skin{Vec3(1),Cover(0)},Vec3(s*.55f,-.2f,.8f),[&](int i,int j){const Vec3 q=p[j?3-i:i];return Vec3(q.x,d.g+q.y,q.z);});
    }
}
// The donor's mirrors are eggs. The real ones are dark blocks with a few flat faces, wide
// and low, drawn in towards the front, on a short arm out of the black triangle.
void mirrors(Design& d) {
    const Skin shell{cityCar::carbon,Cover(0)},glass{Vec3(.39f,.52f,.63f),Cover(0)};
    for(float s:{-1.f,1.f}) {
        Mesh& m=d.m.panel[s<0?PanelMirrorL:PanelMirrorR];
        m=Mesh();
        const float r=d.close?.007f:0;
        const Loop shape=rounded({{.962f,1.384f},{1.168f,1.398f},{1.206f,1.436f},{1.196f,1.500f},{1.172f,1.512f},{.985f,1.512f},{.952f,1.470f}},r,true);
        auto ring=[&](float kx,float ky,P2 c,float z){
            std::vector<Vec3> p;
            for(P2 q:shape) p.push_back(Vec3(s*(c.x+(q.x-c.x)*kx),d.g+c.y+(q.y-c.y)*ky,z));
            return p;
        };
        const P2 mid{1.080f,1.448f},nose{1.040f,1.440f};
        const auto lip=ring(.985f,.970f,mid,.930f),belt=ring(1,1,mid,.940f),brow=ring(.985f,.975f,mid,.988f);
        hull(m,shell,{ring(.930f,.885f,mid,.940f),ring(.950f,.915f,mid,.930f)},false,false);
        hull(m,shell,{ring(.950f,.915f,mid,.930f),lip,belt},false,false);
        hull(m,shell,{belt,brow},false,false);
        hull(m,shell,{brow,ring(.660f,.560f,nose,1.066f)},false,false);
        hull(m,shell,{ring(.660f,.560f,nose,1.066f),ring(.600f,.480f,nose,1.072f)},false,true);
        // A wide angle glass turned to the driver: the road behind, the sky above it.
        const size_t from=m.verts.size();
        fan(m,glass,-Z,ring(.935f,.892f,mid,.9385f));
        const Vec3 aim=s<0?Vec3(.328f,-.028f,-.944f):Vec3(-.490f,-.026f,-.870f);
        for(size_t i=from;i<m.verts.size();++i) {
            const Vec3 p=m.verts[i].pos;
            m.verts[i].nrm=normalize(aim+Vec3((p.x-s*mid.x)*1.3f,(p.y-d.g-mid.y)*2.6f,0));
        }
        std::vector<std::vector<Vec3>> arm;
        struct Cut {float x,y0,y1,z0,z1;};
        for(Cut a:{Cut{.868f,1.362f,1.390f,.952f,1.036f},Cut{.930f,1.370f,1.398f,.956f,1.030f},Cut{.990f,1.398f,1.424f,.958f,1.020f}}) {
            arm.emplace_back();
            for(P2 q:rounded({{a.z0,a.y0},{a.z1,a.y0},{a.z1,a.y1},{a.z0,a.y1}},.8f*r,true)) arm.back().push_back(Vec3(s*a.x,d.g+q.y,q.x));
        }
        hull(m,shell,arm,true,false);
    }
}
// The traffic model lost its edges when it was thinned out: normals run on round every
// corner, so flat steel looks crumpled. Every facet gets its own light back; only small
// round things (mirrors, hubs) stay smooth. Same triangles, more points.
void crisp(Mesh& m) {
    struct Face {Vec3 n;float area;};
    std::vector<Face> face;
    std::unordered_map<uint64_t,std::vector<uint32_t>> around;
    auto pack=[](Vec3 p,float by,int bits){auto n=[&](float x){return uint64_t(std::lround(x*by)+(1<<(bits-1)));};return n(p.x)<<(2*bits)|n(p.y)<<bits|n(p.z);};
    auto key=[&](Vec3 p){return pack(p,5e3f,20);};
    for(size_t k=0;k+2<m.idx.size();k+=3) {
        const Vec3 a=m.verts[m.idx[k]].pos,b=m.verts[m.idx[k+1]].pos,c=m.verts[m.idx[k+2]].pos;
        Vec3 n=cross(b-a,c-a);
        const float l=length(n);
        n=l>1e-12f?n*(1/l):Vec3();
        face.push_back({n,.5f*l});
        for(int i=0;i<3;++i) around[key(m.verts[m.idx[k+i]].pos)].push_back(uint32_t(k/3));
    }
    std::vector<SimpleVertex> out;
    std::unordered_map<uint64_t,uint32_t> made;
    for(size_t k=0;k<m.idx.size();++k) {
        const Face& f=face[k/3];
        SimpleVertex v=m.verts[m.idx[k]];
        Vec3 sum=f.n*f.area;
        for(uint32_t o:around[key(v.pos)]) if(o!=k/3) {
            const float same=dot(face[o].n,f.n);
            if(same>.988f || (same>.70f && f.area<6e-4f && face[o].area<6e-4f)) sum+=face[o].n*face[o].area;
        }
        if(f.area>0) v.nrm=normalizeSafe(sum,v.nrm);
        const uint64_t id=uint64_t(m.idx[k])<<27|pack(v.nrm,200,9);
        const auto it=made.emplace(id,uint32_t(out.size()));
        if(it.second) out.push_back(v);
        m.idx[k]=it.first->second;
    }
    m.verts.swap(out);
}
// The same thinning turned one long triangle at the rear edge of each front door inside out.
void mendDoor(Design& d) {
    for(int k:{PanelDoorL,PanelDoorR}) {
        Mesh& p=d.m.panel[k];
        for(size_t i=0;i+2<p.idx.size();i+=3) {
            const Vec3 a=p.verts[p.idx[i]].pos,b=p.verts[p.idx[i+1]].pos,c=p.verts[p.idx[i+2]].pos;
            auto edge=[&](Vec3 q){return std::fabs(q.x)>.90f && q.y<d.g+1.26f && q.z>-.02f && q.z<.15f;};
            if(edge(a) && edge(b) && edge(c) && cross(b-a,c-a).x*a.x<0) std::swap(p.idx[i+1],p.idx[i+2]);
        }
    }
}
} // namespace vectorCab

template<> struct OwnCabin<CarKind::Vector> {
    static constexpr Own kind = Own::Whole;
    static void build(Design& d) { vectorCab::build(d); }
    static void body(Design& d) {
        vectorCab::lightBar(d);
        vectorCab::mirrors(d);
        vectorCab::nose(d);
        if(d.close) return;
        vectorCab::mendDoor(d);
        vectorCab::crisp(d.m.shell);
        for(auto& p:d.m.panel) vectorCab::crisp(p);
    }
};
