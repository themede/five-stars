// Van: the cabin, after Mercedes-Benz Sprinter (2006). Model assets/cars/cargo.glb.
//
// The source is an empty shell, so everything here is modelled by hand, in body metres:
// x right, h up FROM THE ROAD, z forward. Sections are drawn as rounded outlines and swept
// (`loft`), openings are really cut and have walls (`plate`, `boss`), and `weld` at the end
// shades what is round and keeps what is an edge.
namespace vanCab {
using dialPrint::stroke;
using dialPrint::dialNumber;

const Vec3 soot(.0095f,.0100f,.0115f), coal(.034f,.0355f,.0385f), pitch(.0205f,.0212f,.0230f);
const Vec3 stone(.205f,.206f,.203f), dove(.240f,.239f,.231f), slate(.098f,.101f,.106f);
const Vec3 tread(.052f,.053f,.056f), lining(.47f,.465f,.45f), sheet(.52f,.515f,.48f);
const Vec3 tweed(.050f,.056f,.070f), blue(.052f,.082f,.128f), welt(.022f,.025f,.032f), foam(.060f,.066f,.080f);
const Vec3 plyA(.232f,.150f,.082f), plyB(.205f,.130f,.070f), plyC(.255f,.170f,.095f), card(.33f,.245f,.150f);
const Vec3 zinc(.47f,.51f,.57f), lens(.005f,.009f,.014f), enamel(1.f), strap(.018f,.019f,.022f);
const Vec3 face(.0135f,.0140f,.0155f), chalk(.86f,.90f,.88f), dusk(.30f,.33f,.34f), lcd(1.f,.52f,.13f);

// ---- outlines ----------------------------------------------------------------------------
// A corner of an outline: its rounding and the colour that starts there.
struct Knot {
    Vec3 p; float r; const Vec3* c;
    Knot(Vec3 at,float round=0,const Vec3* tint=nullptr):p(at),r(round),c(tint) {}
};
struct Bead { Vec3 p; const Vec3* c; };
using Line=std::vector<Knot>;
std::vector<Bead> trace(const Line& k,bool closed,int round) {
    std::vector<Bead> out;
    const int n=int(k.size());
    const Vec3* tint=&coal;
    for(const auto& a:k) if(a.c) { tint=a.c; if(!closed) break; }
    for(int i=0;i<n;i++) {
        const Knot& a=k[i];
        const Vec3* before=tint;
        if(a.c) tint=a.c;
        if(a.r<=0 || (!closed && (i==0 || i==n-1))) { out.push_back({a.p,tint}); continue; }
        const Vec3 p=k[(i+n-1)%n].p-a.p, q=k[(i+1)%n].p-a.p;
        const float lp=std::max(length(p),1e-6f), lq=std::max(length(q),1e-6f);
        const float half=.5f*std::acos(clampf(dot(p,q)/(lp*lq),-1.f,1.f));
        const float t=std::min(a.r/std::max(.05f,std::tan(half)),.48f*std::min(lp,lq));
        const Vec3 from=a.p+p*(t/lp), to=a.p+q*(t/lq);
        for(int j=0;j<=round;j++) {
            const float u=float(j)/round;
            out.push_back({lerp(lerp(from,a.p,u),lerp(a.p,to,u),u),u<.5f?before:tint});
        }
    }
    return out;
}
void face3(Mesh& m,Vec3 a,Vec3 b,Vec3 c,Vec3 color,Vec3 out) {
    if(lengthSq(cross(b-a,c-a))<1e-13f) return;
    const uint32_t base=uint32_t(m.verts.size());
    for(Vec3 p:{a,b,c}) { SimpleVertex v{}; v.pos=p; v.col=color; m.verts.push_back(v); }
    emitTri(m,base,base+1,base+2,out);
}
void quad(Mesh& m,Vec3 a,Vec3 b,Vec3 c,Vec3 d,Vec3 color,Vec3 out) { face3(m,a,b,c,color,out); face3(m,a,c,d,color,out); }
void fan(Mesh& m,const std::vector<Bead>& ring,Vec3 color,Vec3 out) {
    Vec3 mid(0,0,0);
    for(const auto& b:ring) mid+=b.p*(1.f/float(ring.size()));
    for(size_t i=0;i<ring.size();i++) face3(m,mid,ring[i].p,ring[(i+1)%ring.size()].p,color,out);
}
// Sweeps an outline through stations. Normals are along x across, times `side`.
template<class F,class Cut> void loft(Mesh& m,const std::vector<float>& at,float side,bool closed,int round,F line,Cut cut) {
    std::vector<Bead> last;
    for(size_t s=0;s<at.size();s++) {
        std::vector<Bead> now=trace(line(at[s]),closed,round);
        const size_t n=now.size();
        if(s) for(size_t j=0;j+(closed?0:1)<n;j++) {
            const size_t k=(j+1)%n;
            const Vec3 a=last[j].p,b=last[k].p,c=now[k].p,d=now[j].p;
            if(cut((a+b+c+d)*.25f)) continue;
            quad(m,a,b,c,d,*now[j].c,cross(b-a+c-d,d-a+c-b)*side);
        }
        last=std::move(now);
    }
}
template<class F> void loft(Mesh& m,const std::vector<float>& at,float side,bool closed,int round,F line) {
    loft(m,at,side,closed,round,line,[](const Vec3&){return false;});
}
std::vector<float> steps(float a,float b,int n) {
    std::vector<float> s;
    for(int i=0;i<=n;i++) s.push_back(lerpf(a,b,float(i)/n));
    return s;
}
std::vector<float> merged(std::vector<float> a,const std::vector<float>& b) {
    a.insert(a.end(),b.begin(),b.end());
    std::sort(a.begin(),a.end());
    a.erase(std::unique(a.begin(),a.end(),[](float x,float y){return std::fabs(x-y)<1e-5f;}),a.end());
    return a;
}

// ---- things on a surface ------------------------------------------------------------------
// q turns -Z out of the surface; X is right and Y up of who looks at it.
const Quat up90=Quat::rotX(HALF_PI);                                // lies on something flat
Quat doorTurn(float s) { return Quat::rotY(s*HALF_PI); }            // on the left (-1) or right wall
Line rect(Vec3 p,Quat q,float hw,float hh,float r) {
    const Vec3 x=rotate(q,X)*std::max(hw,1e-4f),y=rotate(q,Y)*std::max(hh,1e-4f);
    r=std::max(r,0.f);
    return {{p+x-y,r},{p+x+y,r},{p-x+y,r},{p-x-y,r}};
}
// Rounded rectangles stacked outwards: a key, a lid, a bezel or, going inwards, a pocket.
struct Ring { float grow,z; const Vec3* c=nullptr; };
void boss(Mesh& m,Vec3 p,Quat q,float hw,float hh,float r,const std::vector<Ring>& rings,Vec3 color,bool cap=true,int round=3) {
    const Vec3 out=rotate(q,-Z);
    auto line=[&](size_t i){return rect(p+out*rings[i].z,q,hw+rings[i].grow,hh+rings[i].grow,r>0?std::max(r+rings[i].grow,.0004f):0);};
    for(size_t i=0;i+1<rings.size();i++) {
        const Vec3 tint=rings[i+1].c?*rings[i+1].c:color;
        auto a=trace(line(i),true,round),b=trace(line(i+1),true,round);
        for(size_t j=0;j<a.size();j++) {
            const size_t k=(j+1)%a.size();
            quad(m,a[j].p,a[k].p,b[k].p,b[j].p,tint,cross(a[k].p-a[j].p+b[k].p-b[j].p,b[j].p-a[j].p+b[k].p-a[k].p)*-1.f);
        }
    }
    if(cap) fan(m,trace(line(rings.size()-1),true,round),rings.back().c?*rings.back().c:color,out);
}
void key(Mesh& m,Vec3 p,Quat q,float hw,float hh,float high,Vec3 color,float r=.002f) {
    boss(m,p,q,hw,hh,r,{{0,-.002f},{0,high*.7f},{-std::min(.0016f,.4f*std::min(hw,hh)),high}},color,true,2);
}
// A flat board with openings. Each opening gets the walls and the bottom asked for.
struct Gap { float x,y,hw,hh,deep; const Vec3* wall; const Vec3* floor; };
void plate(Mesh& m,Vec3 p,Quat q,float hw,float hh,float thick,const std::vector<Gap>& gaps,Vec3 color) {
    const Vec3 x=rotate(q,X),y=rotate(q,Y),out=rotate(q,-Z);
    const float e=std::min(.0025f,thick*.5f);
    boss(m,p,q,hw,hh,0,{{0,-thick},{0,-e},{-e,0}},color,false);
    std::vector<float> xs={-hw+e,hw-e},ys={-hh+e,hh-e};
    for(const auto& g:gaps) {
        xs=merged(xs,{g.x-g.hw,g.x+g.hw}); ys=merged(ys,{g.y-g.hh,g.y+g.hh});
        if(g.wall) boss(m,p+x*g.x+y*g.y,q,g.hw,g.hh,0,{{0,0},{-.0015f,-.0015f},{-.002f,-g.deep}},*g.wall,g.floor!=nullptr);
        if(g.wall && g.floor) boss(m,p+x*g.x+y*g.y-out*(g.deep-.0004f),q,g.hw,g.hh,0,{{0,0},{-.0002f,0}},*g.floor);
    }
    for(size_t i=0;i+1<xs.size();i++) for(size_t j=0;j+1<ys.size();j++) {
        const float cx=.5f*(xs[i]+xs[i+1]),cy=.5f*(ys[j]+ys[j+1]);
        bool open=false;
        for(const auto& g:gaps) open|=std::fabs(cx-g.x)<g.hw && std::fabs(cy-g.y)<g.hh;
        if(!open) quad(m,p+x*xs[i]+y*ys[j],p+x*xs[i+1]+y*ys[j],p+x*xs[i+1]+y*ys[j+1],p+x*xs[i]+y*ys[j+1],color,out);
    }
}
std::vector<Vec3> spline(const std::vector<Vec3>& k,int n) {
    std::vector<Vec3> out;
    const int last=int(k.size())-1;
    for(int i=0;i<last;i++) for(int j=0;j<n;j++) {
        const Vec3 a=k[std::max(i-1,0)],b=k[i],c=k[i+1],d=k[std::min(i+2,last)];
        const float t=float(j)/n;
        out.push_back((b*2.f+(c-a)*t+(a*2.f-b*5.f+c*4.f-d)*(t*t)+(b*3.f-a-c*3.f+d)*(t*t*t))*.5f);
    }
    out.push_back(k[last]);
    return out;
}
// A bar along a curve: `a` thick towards `side`, `b` across it. Handles, stalks, belts.
template<class R> void bar(Mesh& m,const std::vector<Vec3>& k,Vec3 side,Vec3 color,int segs,R radii) {
    std::vector<Vec3> last;
    const int n=int(k.size());
    for(int i=0;i<n;i++) {
        const Vec3 t=normalizeSafe(k[std::min(i+1,n-1)]-k[std::max(i-1,0)],Z);
        const Vec3 u=normalizeSafe(side-t*dot(side,t),Y),v=cross(t,u);
        const std::pair<float,float> r=radii(float(i)/std::max(1,n-1));
        std::vector<Vec3> now;
        for(int j=0;j<segs;j++) { const float a=TWO_PI*(j+.5f)/segs; now.push_back(k[i]+u*(r.first*std::cos(a))+v*(r.second*std::sin(a))); }
        for(int j=0;j<segs;j++) {
            const int l=(j+1)%segs;
            if(i) quad(m,last[j],last[l],now[l],now[j],color,(last[j]+last[l]+now[l]+now[j])*.25f-(k[i]+k[i-1])*.5f);
            if(i==0 || i==n-1) face3(m,k[i],now[j],now[l],color,i?t:t*-1.f);
        }
        last=std::move(now);
    }
}
void bar(Mesh& m,const std::vector<Vec3>& k,Vec3 side,float a,float b,Vec3 color,int segs=10) {
    bar(m,k,side,color,segs,[&](float){return std::make_pair(a,b);});
}
void knob(Mesh& m,Vec3 p,Vec3 n,float r,float high,Vec3 color,int segs=28) {
    addCyl(m,p-n*.002f,p+n*(high*.8f),r,color,segs);
    const Vec3 u=normalizeSafe(cross(n,Y),X),v=cross(u,n);
    for(int j=0;j<segs;j++) {
        const float a=TWO_PI*j/segs,b=TWO_PI*(j+1)/segs;
        const Vec3 d=u*std::cos(a)+v*std::sin(a),e=u*std::cos(b)+v*std::sin(b);
        quad(m,p+n*(high*.8f)+d*r,p+n*(high*.8f)+e*r,p+n*high+e*(r*.88f),p+n*high+d*(r*.88f),color,d+n);
    }
    disc(m,p+n*high,n,r*.88f,color,segs);
}
// Vertices are shared again where the surface turns by less than the angle, and split
// where it is an edge. Everything above may therefore be put together from loose faces.
void weld(Mesh& m,size_t v0,size_t i0,float limit=.80f) {
    struct Corner { Vec3 p,c,area,n; float tag; int x,y,z,next; int id; };
    std::vector<Corner> all;
    all.reserve(m.idx.size()-i0);
    for(size_t i=i0;i+2<m.idx.size();i+=3) {
        const SimpleVertex* v[3]={&m.verts[m.idx[i]],&m.verts[m.idx[i+1]],&m.verts[m.idx[i+2]]};
        const Vec3 area=cross(v[1]->pos-v[0]->pos,v[2]->pos-v[0]->pos);
        if(lengthSq(area)<1e-14f) continue;
        for(auto* q:v) all.push_back({q->pos,q->col,area,normalize(area),q->uv[0]<=-16.f?q->uv[0]:0.f,
            int(std::lround(q->pos.x*2e4f)),int(std::lround(q->pos.y*2e4f)),int(std::lround(q->pos.z*2e4f)),-1,-1});
    }
    size_t size=64;
    while(size<all.size()*2) size*=2;
    std::vector<int> head(size,-1);
    for(size_t i=0;i<all.size();i++) {
        auto& a=all[i];
        const size_t h=(size_t(uint32_t(a.x)*73856093u)^size_t(uint32_t(a.y)*19349663u)^size_t(uint32_t(a.z)*83492791u))&(size-1);
        a.next=head[h]; head[h]=int(i);
    }
    m.verts.resize(v0); m.idx.resize(i0);
    std::vector<Vec3> smooth(all.size());
    for(size_t i=0;i<all.size();i++) {
        auto& a=all[i];
        const size_t h=(size_t(uint32_t(a.x)*73856093u)^size_t(uint32_t(a.y)*19349663u)^size_t(uint32_t(a.z)*83492791u))&(size-1);
        Vec3 sum(0,0,0);
        auto same=[&](const Corner& b){return a.x==b.x && a.y==b.y && a.z==b.z;};
        for(int j=head[h];j>=0;j=all[j].next) if(same(all[j]) && dot(a.n,all[j].n)>limit) sum+=all[j].area;
        smooth[i]=normalizeSafe(sum,a.n);
        for(int j=head[h];j>=0 && a.id<0;j=all[j].next)
            if(all[j].id>=0 && same(all[j]) && all[j].tag==a.tag && lengthSq(all[j].c-a.c)<1e-12f && dot(smooth[j],smooth[i])>.9994f) a.id=all[j].id;
        if(a.id<0) {
            a.id=int(m.verts.size());
            SimpleVertex v{}; v.pos=a.p; v.col=a.c; v.nrm=smooth[i]; v.uv[0]=a.tag; v.uv[1]=a.p.y;
            m.verts.push_back(v);
        }
        m.idx.push_back(uint32_t(a.id));
    }
}
// The outline of a pane seen against u (right) and v (up): its farthest edge in every direction.
template<class Keep> std::vector<Vec3> outline(const Mesh& pane,Vec3 u,Vec3 v,int n,Keep keep) {
    std::vector<Vec3> tri;
    float lo[2]={9,9},hi[2]={-9,-9};
    for(size_t i=0;i+2<pane.idx.size();i+=3) {
        const Vec3 a=pane.verts[pane.idx[i]].pos,b=pane.verts[pane.idx[i+1]].pos,c=pane.verts[pane.idx[i+2]].pos;
        if(!keep((a+b+c)*(1.f/3))) continue;
        for(Vec3 p:{a,b,c}) {
            tri.push_back(p);
            const float w[2]={dot(p,u),dot(p,v)};
            for(int k=0;k<2;k++) { lo[k]=std::min(lo[k],w[k]); hi[k]=std::max(hi[k],w[k]); }
        }
    }
    std::vector<Vec3> out;
    if(tri.empty()) return out;
    const float mx=.5f*(lo[0]+hi[0]),my=.5f*(lo[1]+hi[1]),hw=.5f*(hi[0]-lo[0]),hh=.5f*(hi[1]-lo[1]);
    for(int k=0;k<n;k++) {
        const float a=TWO_PI*(k+.5f)/n,dx=hw*std::cos(a),dy=hh*std::sin(a);
        float best=-1; Vec3 at(0,0,0);
        for(size_t i=0;i<tri.size();i+=3) for(int e=0;e<3;e++) {
            const Vec3 p=tri[i+e],q=tri[i+(e+1)%3];
            const float px=dot(p,u)-mx,py=dot(p,v)-my,qx=dot(q,u)-mx,qy=dot(q,v)-my;
            const float sp=px*dy-py*dx,sq2=qx*dy-qy*dx;
            if((sp>0)==(sq2>0)) continue;
            const float t=sp/(sp-sq2),x=lerpf(px,qx,t),y=lerpf(py,qy,t);
            const float reach=(x*dx+y*dy)/(dx*dx+dy*dy);
            if(reach>best) { best=reach; at=lerp(p,q,t); }
        }
        if(best>0) out.push_back(at);
    }
    return out;
}
// Lines the edge of a pane from within: (away from the pane, into the car, colour).
struct Hem { float away,in; const Vec3* c; };
void hem(Mesh& m,const std::vector<Vec3>& edge,Vec3 u,Vec3 v,Vec3 in,const std::vector<Hem>& w) {
    const int n=int(edge.size());
    if(n<8) return;
    Vec3 mid(0,0,0);
    for(Vec3 p:edge) mid+=p*(1.f/n);
    auto at=[&](int i,size_t k) {
        const Vec3 p=edge[(i+n)%n],a=edge[(i+n-2)%n],b=edge[(i+2)%n],t=normalizeSafe(b-a,u);
        Vec3 o=normalizeSafe(cross(t,in),v);
        if(dot(o,p-mid)<0) o=o*-1.f;
        return p+o*w[k].away+in*w[k].in;
    };
    for(int i=0;i<n;i++) for(size_t k=0;k+1<w.size();k++) {
        const Vec3 a=at(i,k),b=at(i+1,k),c=at(i+1,k+1),d=at(i,k+1);
        const Vec3 middle=(a+b)*.5f-mid;
        // The first strips look at the pane, the others into the car.
        quad(m,a,b,c,d,*w[k+1].c,w[k+1].away>w[k].away+.002f?in:(middle-in*dot(middle,in))*-1.f+in*.02f);
    }
}
// How far the wall and how high the roof are, inside of the skin.
float table(const float (*t)[2],int n,float x) {
    for(int i=1;i<n;i++) if(x<=t[i][0]) return lerpf(t[i-1][1],t[i][1],saturate((x-t[i-1][0])/(t[i][0]-t[i-1][0])));
    return t[n-1][1];
}
float wallX(float h,float z=0) {
    static const float t[][2]={{.35f,.95f},{.45f,.975f},{.55f,.994f},{.75f,.995f},{.95f,.992f},{1.05f,.984f},{1.15f,.978f},{1.20f,.975f},
        {1.25f,.962f},{1.4f,.947f},{1.6f,.921f},{1.8f,.891f},{1.9f,.873f},{1.95f,.868f},{2.0f,.860f},{2.1f,.832f},{2.2f,.796f},{2.24f,.76f},{2.30f,.66f},{2.33f,.52f}};
    return table(t,20,h)-.012f*smooth((-2.25f-z)/.25f)-.028f*smooth((-2.58f-z)/.14f);
}
float roofH(float z) {
    static const float t[][2]={{-2.80f,2.290f},{-2.7f,2.322f},{-2.5f,2.341f},{-1.2f,2.347f},{-.6f,2.335f},{-.4f,2.331f},{-.3f,2.316f},{-.2f,2.298f},
        {-.1f,2.268f},{0,2.228f},{.1f,2.171f},{.2f,2.103f},{.3f,2.022f},{.4f,1.928f},{.45f,1.880f}};
    return table(t,15,z);
}
float roofAt(float x,float z) { // with the shoulders of the roof
    x=std::fabs(x);
    return roofH(z)-x*x*lerpf(.02f,.165f,saturate((z+.3f)/.6f))-std::max(0.f,x-.76f)*lerpf(3.f,.8f,saturate((z+.3f)/.5f));
}
float sillZ(float x) { x=std::fabs(x); return 1.283f-.126f*sq(x/.7f)-.75f*std::pow(std::max(0.f,x-.72f),1.5f); }

struct Cab {
    Design& d; Mesh &c,&b,&bright; float g;
    Vec3 at(float x,float h,float z) const {return {x,g+h,z};}
};
// A frame on the dashboard: right, up, towards the driver.
struct Desk {
    Vec3 o; Quat q;
    Vec3 operator()(float x,float y,float out=0) const {return o+rotate(q,Vec3(x,y,-out));}
    Vec3 n() const {return rotate(q,-Z);}
    Vec3 up() const {return rotate(q,Y);}
};
constexpr float stackL=-.155f,stackR=.215f;
Desk stackDesk(float g) { return {Vec3(.030f,g+1.005f,.462f),Quat::rotX(.262f)}; }
Desk dialDesk(float g) { return {Vec3(-.360f,g+1.070f,.535f),Quat::rotX(.375f)}; }

// ---- steering wheel ------------------------------------------------------------------------
void steering(Mesh& w) {
    // A big plain ring, a wide moulded cushion on four spokes. In the frame of the rim +X is
    // the driver's left. The spokes meet the rim below the hands.
    const float R=.1805f;
    auto rim=[&](float a,float b) {
        const Vec3 d(std::cos(a),std::sin(a),0);
        const float swell=.0011f*(std::exp(-sq((std::fabs(std::cos(a))-.94f)*7.f))*(std::sin(a)>-.2f?1.f:0.f));
        const float grain=.00035f*std::cos(90*a)*(std::sin(b)<-.2f?1.f:0.f);
        return d*(R+(.0138f+swell)*std::cos(b))+Z*((.0145f+swell+grain)*std::sin(b));
    };
    for(int i=0;i<96;i++) for(int j=0;j<14;j++) {
        const float a=TWO_PI*i/96,a2=TWO_PI*(i+1)/96,b=TWO_PI*j/14,b2=TWO_PI*(j+1)/14;
        quad(w,rim(a,b),rim(a2,b),rim(a2,b2),rim(a,b2),pitch,rim(a+.03f,b+.2f)-Vec3(std::cos(a+.03f),std::sin(a+.03f),0)*R);
    }
    // The cushion: wide on top, narrower below, crowned, with a seam round its edge.
    auto ring=[&](float a,float k) {
        auto pow_=[](float t,float e){return std::copysign(std::pow(std::fabs(t),e),t);};
        Vec3 p(.083f*pow_(std::cos(a),.58f),.059f*pow_(std::sin(a),.62f),0);
        p.x*=1.f+3.0f*p.y;
        p.y+=.010f*(1-sq(p.x/.10f))*(p.y>0?1.f:-1.4f);
        return Vec3(p.x*k,p.y*k-.008f,0);
    };
    struct { float k,z; } hull[]={{1.02f,-.020f},{1.035f,.004f},{1.02f,.020f},{.975f,.0285f},{.90f,.0335f},{.70f,.0395f},{.40f,.0435f},{.0f,.0445f}};
    const int N=72;
    for(int s=0;s<7;s++) for(int i=0;i<N;i++) {
        const float a=TWO_PI*i/N,b=TWO_PI*(i+1)/N;
        const Vec3 p=ring(a,hull[s].k)+Z*hull[s].z,q=ring(b,hull[s].k)+Z*hull[s].z,r=ring(b,hull[s+1].k)+Z*hull[s+1].z,t=ring(a,hull[s+1].k)+Z*hull[s+1].z;
        const Vec3 mid=ring((a+b)*.5f,1);
        quad(w,p,q,r,t,s<2?pitch:coal,s<2?Vec3(mid.x,mid.y+.008f,.002f):Z+Vec3(mid.x,mid.y,0)*(s<4?4.f:.5f));
    }
    for(int i=0;i<N;i++) { // the parting line of the cushion
        const float a=TWO_PI*i/N,b=TWO_PI*(i+1)/N;
        stroke(w,Z,ring(a,.952f)+Z*.0312f,ring(b,.952f)+Z*.0312f,.0016f,soot);
    }
    for(float s:{-1.f,1.f}) for(int low=0;low<2;low++) {
        const float a=low?-1.10f:-.285f;
        const Vec3 tip(s*std::cos(a)*(R-.004f),std::sin(a)*(R-.004f),0),dir(s*std::cos(a),std::sin(a),0);
        const Vec3 root=low?Vec3(s*.034f,-.050f,.014f):Vec3(s*.066f,-.012f,.014f);
        const Vec3 across0=low?Vec3(s*.92f,-.38f,0):Vec3(0,1,0),across1(-dir.y*s,dir.x*s,0);
        loft(w,steps(0,1,9),s>0?1.f:-1.f,true,3,[&](float t) {
            const float k=t*t*(3-2*t);
            const Vec3 mid=lerp(root,tip,t)+Z*(.008f*std::sin(PI*t)-.003f*t);
            const Vec3 x=normalize(lerp(across0,across1,k));
            const float hw=low?lerpf(.026f,.0165f,std::sin(PI*std::min(1.f,t*1.1f)))+.006f*sq(sq(t)):
                               lerpf(.038f,.0190f,std::sin(HALF_PI*std::min(1.f,t*1.25f)))+.008f*std::pow(t,6.f);
            const float hz=lerpf(.013f,.0082f,k);
            return Line{{mid+x*hw-Z*hz,.006f,&pitch},{mid+x*hw+Z*hz,.007f,&coal},{mid-x*hw+Z*hz,.007f,&coal},{mid-x*hw-Z*hz,.006f,&pitch}};
        });
    }
    // The maker's mark is ours: a ring with a loaded box in it.
    const Vec3 p(0,-.004f,.0448f);
    disc(w,p-Z*.0002f,Z,.0205f,pitch,40);
    sweepArc(p,Z,X,Y,.0205f,0,TWO_PI,48,.0016f,.0014f,zinc,w);
    for(float y:{-.0085f,.0065f}) stroke(w,Z,p+Vec3(-.011f,y,.0008f),p+Vec3(.011f,y,.0008f),.0022f,zinc);
    for(float x:{-.011f,0.f,.011f}) stroke(w,Z,p+Vec3(x,-.0085f,.0008f),p+Vec3(x,.0065f,.0008f),x==0?.0014f:.0022f,zinc);
    addCyl(w,-Z*.055f,-Z*.012f,.036f,pitch,32);
}

// ---- dashboard -----------------------------------------------------------------------------
float smoothBox(float x,float a,float b,float w) { return saturate((x-a)/w)*saturate((b-x)/w); }

void grille(Cab& k,Vec3 p,Quat q,float hw,float hh,int nx,int ny,float tilt) {
    // Louvres in a real opening, two rows of plates across each other.
    const Vec3 x=rotate(q,X),y=rotate(q,Y),out=rotate(q,-Z);
    boss(k.c,p,q,hw,hh,.004f,{{.0045f,-.001f},{.004f,.0030f},{.001f,.0034f},{0,.001f},{-.0005f,-.020f}},pitch,false);
    boss(k.c,p-out*.0195f,q,hw,hh,0,{{0,0},{-.001f,0}},soot);
    for(int i=0;i<ny;i++) {
        const float v=(i+.5f)/ny*2-1;
        addBox(k.c,p+y*(v*hh)-out*.004f,{hw-.0008f,.0011f,.0058f},q*Quat::rotX(tilt),coal);
    }
    for(int i=1;i<nx;i++) addBox(k.c,p+x*((2.f*i/nx-1)*hw)-out*.0065f,{.0011f,hh-.001f,.0045f},q,coal);
}

void dashSides(Cab& k) {
    // Passenger and driver halves: top with trays, the dark band, the light lower half.
    const auto shape=[&](float x,bool right) {
        const float front=sillZ(x);
        const float tray=right?smoothBox(x,.262f,.822f,.007f):smoothBox(x,-.852f,-.598f,.007f);
        const float lid=right?(smoothBox(x,.298f,.302f,.001f)+smoothBox(x,.798f,.802f,.001f))*.006f:0.f;
        auto P=[&](float z,float h){return k.at(x,h,z);};
        const float lip=smooth((std::fabs(x)-.56f)/.10f); // it climbs into the corner of the screen
        Line l={{P(front+.014f-.006f*lip,1.225f+.020f*lip),0,&coal},{P(front-.035f,1.232f),.02f},{P(.822f,1.200f),.006f},
            {P(.812f,1.200f-.056f*tray),.010f,&tread},{P(.624f,1.188f-.058f*tray),.012f},{P(.613f,1.190f),.006f,&coal},
            {P(.562f,1.185f),.024f},{P(.5235f,1.146f),.022f}};
        if(right) for(Knot n:Line{{P(.5205f,1.118f),0},{P(.5128f,1.046f),0},{P(.509f,1.028f),.008f},{P(.527f,1.022f),.002f,&soot},{P(.527f,1.012f),.002f},
            {P(.502f+lid,1.007f),.010f,&stone},{P(.480f+lid,.935f),.05f},{P(.497f+lid,.838f),.028f},{P(.545f,.806f),.02f},{P(.93f,.815f),0}}) l.push_back(n);
        else for(Knot n:Line{{P(.5205f,1.118f),0},{P(.5128f,1.046f),0},{P(.5055f,.985f),0},{P(.500f,.938f),.008f},{P(.515f,.932f),.002f,&soot},{P(.515f,.923f),.002f},
            {P(.497f,.918f),.010f,&stone},{P(.492f,.890f),.04f},{P(.520f,.838f),.03f},{P(.580f,.820f),.02f},{P(.93f,.830f),0}}) l.push_back(n);
        return l;
    };
    // The right half. The lid of the glove box is parted by a real groove.
    auto xs=merged(steps(stackR-.02f,.885f,22),{.262f,.269f,.815f,.822f,.298f,.299f,.301f,.302f,.798f,.799f,.801f,.802f});
    const float vx=.782f,vh=1.082f;
    xs=merged(xs,{vx-.045f,vx+.045f});
    loft(k.c,xs,-1,false,3,[&](float x){return shape(x,true);},[&](const Vec3& p){
        return std::fabs(p.x-vx)<.045f && p.y-k.g>1.046f && p.y-k.g<1.118f && p.z<.56f;});
    fan(k.c,trace(shape(.885f,true),false,3),coal,X);
    // The left half, open where the instruments stand.
    auto ls=merged(steps(-.885f,stackL+.02f,26),{-.852f,-.845f,-.605f,-.598f,-.546f,-.174f,-vx-.045f,-vx+.045f});
    loft(k.c,ls,-1,false,3,[&](float x){return shape(x,false);},[&](const Vec3& p){
        const float h=p.y-k.g;
        return (p.x>-.546f && p.x<-.174f && h>.985f && p.z<.575f) || (std::fabs(p.x+vx)<.045f && h>1.046f && h<1.118f && p.z<.56f);});
    fan(k.c,trace(shape(-.885f,false),false,3),coal,X*-1.f);
    const Quat rake=Quat::rotX(.108f);
    for(float s:{-1.f,1.f}) {
        grille(k,k.at(s*vx,vh,.5166f),rake,.043f,.0340f,4,7,-.12f);
        // A thumb wheel beside the outer vents.
        const Vec3 p=k.at(s*(vx-.060f),1.078f,.514f);
        boss(k.c,p,rake,.0055f,.019f,.003f,{{0,.001f},{-.001f,-.004f}},soot);
        for(int i=-4;i<=4;i++) addBox(k.c,p+rotate(rake,Vec3(0,i*.0036f,-.0005f)),{.0042f,.0011f,.0024f},rake*Quat::rotX(i*.13f),slate);
        // Defroster slots under the corners of the screen.
        for(int i=0;i<7;i++) addBox(k.c,k.at(s*(.42f+.055f*i),1.2325f,sillZ(.42f+.055f*i)-.062f),{.021f,.0012f,.0035f},Quat::rotY(-s*(.17f+.02f*i)),soot);
    }
    for(int i=-4;i<=6;i++) addBox(k.c,k.at(.03f+.055f*(i-1),1.2325f,sillZ(.055f*(i-1))-.062f),{.021f,.0012f,.0035f},flat,soot);
    // Rubber mats with ridges in the trays, and what always lies there: a pad of notes.
    for(int i=0;i<9;i++) addBox(k.c,k.at(.542f,1.1375f+.0003f*i,.640f+.020f*i),{.262f,.0012f,.0025f},flat,slate);
    for(int i=0;i<9;i++) addBox(k.c,k.at(-.725f,1.1375f+.0003f*i,.640f+.020f*i),{.115f,.0012f,.0025f},flat,slate);
    // The catch of the glove box: a recessed grip and a lock.
    const Quat face_=Quat::rotX(-.10f);
    const Vec3 grip=k.at(.550f,.965f,.4865f);
    const Quat tip=Quat::rotX(.30f);
    boss(k.c,grip,tip,.052f,.0125f,.006f,{{.004f,-.002f},{.0035f,.0028f},{.001f,.003f},{-.001f,-.0135f,&soot}},slate);
    boss(k.c,grip+rotate(tip,Vec3(0,.004f,-.0005f)),tip,.047f,.0065f,.003f,{{0,-.008f},{0,.0008f},{-.0015f,.0022f}},slate);
    knob(k.c,k.at(.655f,.964f,.4870f),rotate(tip,-Z),.0085f,.0035f,zinc,24);
    addBox(k.c,k.at(.655f,.9650f,.4834f),{.0009f,.0042f,.0006f},tip,soot);
    (void)face_;
    // Head lamp switch on the left, a turning knob in a round scale.
    const Desk lamp{k.at(-.735f,1.000f,.5075f),rake};
    knob(k.c,lamp(0,0),lamp.n(),.0315f,.004f,pitch,36);
    sweepArc(lamp(0,0,.004f),lamp.n(),X,lamp.up(),.030f,0,TWO_PI,44,.0012f,.0014f,slate,k.c);
    knob(k.c,lamp(0,0,.003f),lamp.n(),.0175f,.015f,coal,30);
    boss(k.c,lamp(0,0,.0165f),lamp.q*Quat::rotZ(-.5f),.0042f,.0165f,.0035f,{{0,-.006f},{0,.004f},{-.0012f,.006f}},coal);
    stroke(k.b,lamp.n(),lamp.o+rotate(lamp.q*Quat::rotZ(-.5f),Vec3(0,.006f,-.0227f)),lamp.o+rotate(lamp.q*Quat::rotZ(-.5f),Vec3(0,.014f,-.0227f)),.0014f,chalk);
    for(int i=0;i<5;i++) {
        const float a=-1.25f+.62f*i;
        const Vec3 p=lamp(.0245f*std::sin(a),.0245f*std::cos(a),.0046f);
        if(i==1) disc(k.b,p,lamp.n(),.0016f,chalk,10);
        else stroke(k.b,lamp.n(),p-X*.0018f,p+X*.0018f,.0012f,i==4?Vec3(.2f,.9f,.4f):chalk);
    }
    // Level of the lamps and light of the dials: two ribbed wheels under it.
    for(int j=0;j<2;j++) {
        const Desk r{k.at(-.655f+.028f*j,1.000f,.5068f),rake};
        boss(k.c,r.o,rake,.0085f,.017f,.003f,{{.002f,-.001f},{.0015f,.0022f},{0,.0022f},{-.001f,-.004f,&soot}},pitch);
        for(int i=-3;i<=3;i++) addBox(k.c,r(0,i*.0038f,.0002f),{.0065f,.0012f,.0025f},rake*Quat::rotX(i*.14f),slate);
        stroke(k.b,r.n(),r(-.0045f,.0205f,.0026f),r(.0045f,.0205f,.0026f),.0011f,dusk);
    }
}

void instruments(Cab& k) {
    // The hood is one arch that grows out of the top of the dashboard; its brow overhangs.
    const float cx=-.360f,low=.984f;
    struct Hoop { float z,in,high; };
    const std::vector<Hoop> hoops={{.815f,0,1.196f},{.74f,0,1.217f},{.64f,0,1.236f},{.54f,0,1.2465f},{.46f,0,1.2485f},{.428f,.0012f,1.2480f},{.4155f,.0048f,1.2475f},
        {.4125f,.0098f,1.2475f},{.4170f,.0150f,1.2475f},{.4400f,.0170f,1.2465f},{.500f,.0175f,1.2400f},{.560f,.0175f,1.2300f}};
    const int N=44;
    auto hoop=[&](const Hoop& o,float u) {
        const float a=PI*(1-u),c=std::cos(a),s=std::sin(a);
        const float w=.2055f-o.in,top=o.high-o.in;
        const float x=std::copysign(std::pow(std::fabs(c),.52f),c)*w,y=std::pow(std::max(s,0.f),.62f);
        const float h=low+(top-low)*y;
        return k.at(cx+x,h,o.z+.36f*(o.high-h)*saturate((.66f-o.z)*5.f));
    };
    for(size_t i=0;i+1<hoops.size();i++) for(int j=0;j<N;j++) {
        const float u=float(j)/N,v=float(j+1)/N;
        const Vec3 a=hoop(hoops[i],u),b=hoop(hoops[i],v),c=hoop(hoops[i+1],v),d=hoop(hoops[i+1],u);
        const Vec3 mid=(a+b+c+d)*.25f-k.at(cx,1.05f,0),ring(mid.x,mid.y,0);
        quad(k.c,a,b,c,d,i<7?coal:pitch,i<5?ring:i<7?ring*.4f-Z*.2f:i<8?ring*-.4f-Z*.2f:ring*-1.f);
    }
    { // the dark wall behind the dials
        std::vector<Bead> wall;
        for(int j=0;j<=N;j++) wall.push_back({hoop(hoops.back(),float(j)/N),&pitch});
        fan(k.c,wall,pitch,-Z);
    }
    // A shallow clip tray on the crown of the hood.
    boss(k.c,k.at(cx,1.2405f,.625f),Quat::rotX(HALF_PI-.10f),.095f,.055f,.012f,{{.006f,-.010f},{.005f,.0045f},{.002f,.0052f},{0,.004f},{-.002f,-.0015f,&tread}},coal);
    const Desk p=dialDesk(k.g);
    const Vec3 n=p.n(),up=p.up();
    const Quat q=p.q;
    patch(k.c,1,1,-Z,pitch,[&](float u,float v){return k.at(cx+(2*u-1)*.206f,lerpf(.930f,1.060f,v),lerpf(.520f,.558f,v));}); // closes the foot of the hood
    boss(k.c,p(0,0,-.006f),q,.193f,.090f,.060f,{{0,-.03f},{0,0},{-.0015f,.0015f}},pitch,true,5);
    auto ray=[&](float a){return up*std::cos(a)+X*std::sin(a);};
    const float sweep=2.16f,redline=carSpec(CarKind::Van).engine.redlineRpm;
    auto& live=k.d.m.live;
    live.tank=75.f;
    for(int i=0;i<2;i++) {
        const Vec3 o=p(i?.0835f:-.0835f,.002f,0);
        const float r=.0565f;
        // A dished surround, a thin bright ring and the scale.
        for(int j=0;j<56;j++) {
            const Vec3 a=ray(TWO_PI*j/56),b=ray(TWO_PI*(j+1)/56);
            quad(k.c,o+a*(r+.0085f)-n*.004f,o+b*(r+.0085f)-n*.004f,o+b*(r+.0065f)+n*.0045f,o+a*(r+.0065f)+n*.0045f,coal,a+n);
            quad(k.c,o+a*(r+.0065f)+n*.0045f,o+b*(r+.0065f)+n*.0045f,o+b*r-n*.0025f,o+a*r-n*.0025f,pitch,n-a*.6f);
        }
        sweepArc(o+n*.0047f,n,X,up,r+.0066f,0,TWO_PI,60,.0008f,.0009f,zinc,k.bright);
        disc(k.b,o-n*.0022f,n,r+.0005f,face,64);
        const Vec3 s=o-n*.0017f;
        sweepArc(s-n*.0004f,n,up,X,.0265f,-sweep,sweep,48,.0004f,.0005f,dusk,k.b);
        const int fine=i?25:24,step=i?5:4;
        for(int j=0;j<=fine;j++) {
            const float a=sweep*(2.f*j/fine-1);
            const bool main=j%step==0,hot=i && j*5000.f/fine>=redline-1;
            stroke(k.b,n,s+ray(a)*(r-.0025f),s+ray(a)*(r-(main?.0115f:.0072f)),main?.0021f:.0010f,hot?red:chalk);
            if(hot && j<fine) for(int t=0;t<4;t++) { const float e=2*sweep/fine/4; stroke(k.b,n,s+ray(a+e*t)*(r-.004f),s+ray(a+e*(t+1))*(r-.004f),.0032f,red); }
            if(main) dialNumber(k.b,q,s+ray(a)*(i?.0385f:.0372f),i?j/step*10:j/step*20,i?.185f:.168f,hot?red:chalk);
        }
        if(i) { // x100 1/min, under the hub, where the ring is open
            lcdLegend(k.b,s+up*.0195f-X*.0075f,q,"RPM",1.25f,chalk);
            dialNumber(k.b,q,s-up*.0270f+X*.003f,100,.120f,chalk);
            for(float t:{-1.f,1.f}) stroke(k.b,n,s-up*(.0270f+.0017f*t)-X*.0118f,s-up*(.0270f-.0017f*t)-X*.0084f,.0009f,chalk);
        } else lcdLegend(k.b,s+up*.0210f-X*.0075f,q,"MPH",1.35f,chalk);
        knob(k.c,o-n*.001f,n,.0088f,.0072f,pitch,28);
        knob(k.c,o+n*.0055f,n,.0052f,.0022f,coal,20);
        k.d.m.dial[i]=o+n*.0035f;
        CabinLive::Hand h;
        h.at=o+n*.0035f; h.rot=q; h.reads=i?CabinLive::Reads::Rpm:CabinLive::Reads::Mph;
        h.lo=0; h.hi=i?5000.f:120.f; h.sweepFrom=sweep; h.sweepTo=-sweep; h.tint=Vec3(1.f,.16f,.03f);
        live.hands.push_back(h);
    }
    patch(k.d.m.needle,1,3,-Z,Vec3(1),[](float u,float v){return Vec3((2*u-1)*lerpf(.0017f,.0007f,v),lerpf(-.012f,.0490f,v),0);});
    // Between the dials: a tall amber display. Gear, speed in km/h, coolant and fuel.
    boss(k.c,p(0,.004f,0),q,.0205f,.044f,.004f,{{.003f,-.006f},{.0025f,.002f},{.0008f,.0024f},{0,.0008f}},coal,false);
    boss(k.b,p(0,.004f,.0004f),q,.0206f,.0442f,.003f,{{0,0},{-.0002f,.0002f}},Vec3(.045f,.018f,.004f));
    const auto say=[&](float x,float y,CabinLive::Writes w,float size,float pitchX){
        CabinLive::Text t; t.at=p(x,y,.0022f); t.rot=q; t.writes=w; t.size=size; t.pitch=pitchX; t.tint=lcd; live.texts.push_back(t);};
    say(0,.031f,CabinLive::Writes::Gear,.330f,.01f);
    say(0,.004f,CabinLive::Writes::Kmh,.235f,.0088f);
    { // km/h, a stroke at a time
        const float w=.0032f,t=.0046f; float x0=-.0088f;
        auto line=[&](float ax,float ay,float bx,float by){stroke(k.b,n,p(x0+ax*w,-.0112f+ay*t,.0018f),p(x0+bx*w,-.0112f+by*t,.0018f),.0006f,lcd*.8f);};
        line(0,0,0,1); line(0,.45f,.9f,1); line(.25f,.60f,.95f,0); x0+=.0045f;
        line(0,0,0,1); line(0,1,.6f,.35f); line(.6f,.35f,1.2f,1); line(1.2f,1,1.2f,0); x0+=.0056f;
        line(0,-.1f,.8f,1.1f); x0+=.0044f;
        line(0,0,0,1); line(0,.5f,1,.5f); line(1,0,1,1);
    }
    stroke(k.b,n,p(-.016f,.0165f,.0018f),p(.016f,.0165f,.0018f),.0007f,lcd*.45f);
    stroke(k.b,n,p(-.016f,-.0155f,.0018f),p(.016f,-.0155f,.0018f),.0007f,lcd*.45f);
    for(int i=0;i<2;i++) {
        CabinLive::Bar bar_;
        const float y=i?-.0330f:-.0230f;
        bar_.from=p(-.0075f,y,.0021f); bar_.to=p(.0155f,y,.0021f); bar_.rot=q; bar_.count=8;
        bar_.reads=i?CabinLive::Reads::Fuel:CabinLive::Reads::Coolant; bar_.lo=i?0.f:40.f; bar_.hi=i?1.f:120.f;
        if(!i) bar_.warnAt=112.f;
        bar_.size=Vec3(.00125f,.0024f,.001f); bar_.tint=lcd; bar_.off=Vec3(.12f,.055f,.012f);
        live.bars.push_back(bar_);
        // A pump and a thermometer, in three strokes each.
        const Vec3 o=p(-.0140f,y,.0018f);
        if(i) { stroke(k.b,n,o-up*.0022f,o+up*.0022f,.0030f,lcd*.8f); stroke(k.b,n,o+X*.0022f-up*.001f,o+X*.0022f+up*.0018f,.0007f,lcd*.8f); }
        else { stroke(k.b,n,o-up*.0006f,o+up*.0026f,.0011f,lcd*.8f); disc(k.b,o-up*.0014f,n,.0013f,lcd*.8f,10); }
    }
    k.d.m.readout=p(0,.004f,.0022f);
    // Tell-tales in the foot of the panel.
    const CabinLive::Tells order[]={CabinLive::Tells::Lights,CabinLive::Tells::Abs,CabinLive::Tells::Traction,CabinLive::Tells::Brake};
    boss(k.b,p(0,-.0600f,-.0055f),q,.037f,.0068f,.003f,{{0,0},{-.0004f,.0012f}},Vec3(.0007f,.0008f,.0009f)); // it glows, so nearly black
    for(int i=0;i<4;i++) {
        CabinLive::Lamp l; l.at=p(-.0265f+.0177f*i,-.0600f,.0018f-.0055f+.003f); l.rot=q; l.tells=order[i]; l.size=.17f;
        live.lamps.push_back(l);
    }
}

void column(Cab& k) {
    const auto& cab=k.d.cab;
    const Vec3 a=rotate(cab.wheelRot,Z),up=rotate(cab.wheelRot,Y),hub=cab.wheelHub;
    // Two shells with a parting line, from behind the rim into the dashboard.
    loft(k.c,{.046f,.052f,.075f,.140f,.200f,.300f},1,true,4,[&](float s) {
        const float t=smooth((s-.05f)/.12f),e=s<.05f?.80f:1.f;
        const Vec3 o=hub-a*s-up*(.012f+.010f*t);
        const float w=(.041f+.012f*t)*e,hi=.036f*e,lo=(.040f+.020f*t)*e;
        return Line{{o+X*w-up*lo,.022f,&coal},{o+X*(w+.004f)-up*.004f,0},{o+X*(w+.001f)-up*.002f,0,&soot},{o+X*(w+.001f)+up*.000f,0},{o+X*(w+.004f)+up*.002f,0,&coal},
            {o+X*w+up*hi,.018f},{o-X*w+up*hi,.018f},{o-X*(w+.004f)+up*.002f,0},{o-X*(w+.001f)+up*.000f,0,&soot},{o-X*(w+.001f)-up*.002f,0},{o-X*(w+.004f)-up*.004f,0,&coal},{o-X*w-up*lo,.022f}};
    });
    disc(k.c,hub-a*.046f-up*.012f,a,.034f,soot,28);
    // One fat stalk for everything on the left, the slim one of the cruise control below it.
    const Vec3 root=hub-a*.082f;
    auto stalk=[&](Vec3 from,Vec3 to,float r0,float r1) {
        const auto path=spline({from,lerp(from,to,.35f)+a*.004f,to},6);
        bar(k.c,path,up,coal,14,[&](float t){const float r=lerpf(r0,r1,smooth(t*1.4f)); return std::make_pair(r,r*1.12f);});
        const Vec3 d=normalize(to-from);
        addCyl(k.c,to-d*.026f,to-d*.024f,r1*1.16f,soot,20);
        addCyl(k.c,to-d*.001f,to+d*.006f,r1*.86f,pitch,18);
        disc(k.c,to+d*.006f,d,r1*.86f,pitch,18);
        for(int i=0;i<3;i++) stroke(k.c,a,to-d*(.052f-.008f*i)+a*(r1*1.10f)-up*.003f,to-d*(.052f-.008f*i)+a*(r1*1.10f)+up*.003f,.0014f,dove);
    };
    stalk(root-X*.045f+up*.004f,root-X*.176f+up*.030f+a*.030f,.0070f,.0115f);
    stalk(root-X*.043f-up*.020f,root-X*.132f-up*.040f+a*.020f,.0050f,.0075f);
    // Starter: a round lock with a bow of a key, right of the column.
    const Desk lock{k.at(-.206f,.962f,.503f),Quat::rotX(.108f)};
    knob(k.c,lock(0,0),lock.n(),.0215f,.0075f,pitch,32);
    sweepArc(lock(0,0,.0077f),lock.n(),X,lock.up(),.0165f,0,TWO_PI,36,.0011f,.0012f,zinc,k.c);
    knob(k.c,lock(0,0,.005f),lock.n(),.0110f,.0045f,zinc,24);
    boss(k.c,lock(0,-.004f,.026f),lock.q*Quat::rotY(HALF_PI)*Quat::rotZ(.0f),.016f,.013f,.006f,{{-.001f,-.0035f},{0,-.002f},{0,.002f},{-.001f,.0035f}},pitch);
    addCyl(k.c,lock(0,0,.008f),lock(0,-.001f,.020f),.0035f,zinc,10);
    for(int i=0;i<2;i++) for(int j=0;j<2;j++) { // blank switches where options would be
        const Desk s{k.at(-.545f-.034f*i,.965f-.020f*j,.5032f-.0022f*j),Quat::rotX(.108f)};
        key(k.c,s.o,s.q,.0155f,.0088f,.0038f,pitch);
        if(!j) stroke(k.b,s.n(),s(-.004f,.002f,.0042f),s(.004f,.002f,.0042f),.0012f,i?amber:chalk);
    }
}

void stack(Cab& k) {
    const Desk f=stackDesk(k.g);
    const Quat q=f.q;
    const Vec3 n=f.n(),up=f.up();
    const float hw=(stackR-stackL)*.5f,vent=.1495f,vw=.0205f,v0=.012f,v1=.166f;
    // The light body of the stack: two uprights that run from the top of the dashboard down
    // into the lower half. It curls round at the sides and underneath.
    auto body_=[&](float x) {
        const float e=saturate((std::fabs(x)-(hw-.020f))/.020f),b=.052f*(1-std::sqrt(std::max(0.f,1-e*e)));
        auto P=[&](float y,float out){return f(x,y,out-b);};
        auto Q=[&](float z,float h){Vec3 p=k.at(f.o.x+x,h,z+b*.6f); return p;};
        const float sill=sillZ(f.o.x+x);
        return Line{{Q(sill+.014f,1.225f),0,&coal},{Q(sill-.035f,1.232f),.02f},{Q(.822f,1.200f),.006f},{Q(.735f,1.203f),.01f},{Q(.728f,1.203f),0,&dove},{Q(.565f,1.2085f),.030f},{P(.1815f,0),.018f},{P(v1,0),0},{P(v0,0),0},{P(-.076f,.000f),0},{P(-.090f,.000f),0},
            {P(-.170f,.004f),.030f},{Q(.4180f,.795f),.035f},{Q(.470f,.700f),.055f},{Q(.640f,.660f),.03f},{Q(.93f,.665f),0}};
    };
    auto xs=merged(steps(-hw+.020f,hw-.020f,14),{-hw,-hw+.0012f,-hw+.004f,-hw+.0085f,-hw+.014f,hw,hw-.0012f,hw-.004f,hw-.0085f,hw-.014f,
        -vent-vw,-vent+vw,vent-vw,vent+vw,-.112f,.112f});
    loft(k.c,xs,-1,false,4,body_,[&](const Vec3& p){
        const Vec3 l=rotate(conjugate(q),p-f.o);
        if(std::fabs(l.z)>.02f) return false;
        return (std::fabs(std::fabs(l.x)-vent)<vw && l.y>v0 && l.y<v1) || (std::fabs(l.x)<.112f && l.y>-.076f && l.y<v1);});
    for(float s:{-1.f,1.f}) fan(k.c,trace(body_(s*hw),false,4),dove,X*s);
    for(float s:{-1.f,1.f}) {
        grille(k,f(s*vent,(v0+v1)*.5f,0),q,vw-.001f,(v1-v0)*.5f-.001f,3,11,-.10f);
        key(k.c,f(s*vent,v0-.013f,0),q,.011f,.0032f,.004f,pitch);
        key(k.c,f(s*vent,v1+.0095f,-.002f),q,.010f,.0016f,.003f,pitch,.001f);
    }
    // The dark board between them.
    const float bx=.1175f,b0=-.0835f,b1=.1740f,by=(b0+b1)*.5f,bh=(b1-b0)*.5f,z0=.0055f;
    plate(k.c,f(0,by,z0),q,bx,bh,.012f,{{0,.0790f-by,.0735f,.0140f,.085f,&pitch,&soot},{0,-.0535f-by,.0995f,.0150f,.0060f,&pitch,&soot}},coal);
    boss(k.c,f(0,by,z0),q,bx,bh,.003f,{{.0028f,-.006f},{.0026f,.0012f},{.0005f,.0022f},{-.0015f,.0003f}},pitch,false);
    // Radio: a double slot. The set above, the open pocket under it.
    const Vec3 rc=f(0,.128f,z0);
    boss(k.c,f(0,.1120f,z0),q,.0915f,.0560f,.004f,{{.0015f,-.001f},{.001f,.0018f},{-.0018f,.0018f},{-.002f,-.0008f}},soot,false);
    boss(k.c,rc,q,.0885f,.0325f,.003f,{{0,-.001f},{0,.0035f},{-.002f,.0055f}},pitch);
    auto R=[&](float x,float y,float o=.0055f){return f(x,.128f+y,z0+o);};
    boss(k.c,R(0,.0225f),q,.052f,.0030f,.0015f,{{.0012f,-.0005f},{.001f,.0010f},{0,.0010f},{-.0006f,-.006f,&soot}},pitch);
    boss(k.c,R(0,.0020f),q,.0400f,.0115f,.002f,{{.0018f,-.0005f},{.0014f,.0014f},{.0002f,.0014f},{-.0003f,.0002f,&lens}},soot);
    boss(k.b,R(0,.0020f,.0058f),q,.0385f,.0100f,.001f,{{0,0},{-.0002f,.0001f}},Vec3(.030f,.016f,.006f));
    lcdLegend(k.b,R(-.0350f,.0085f,.0063f),q,"FM",1.45f,lcd);
    for(int i=0;i<4;i++) dialNumber(k.b,q,R(.0145f+.0050f*i+(i==3?.0018f:0),.0050f,.0063f),i==0?1:i==3?3:i==1?0:4,.125f,lcd);
    disc(k.b,R(.0275f,.0020f,.0063f),n,.0006f,lcd,8);
    for(int i=0;i<10;i++) { const float h=.0010f+.0022f*sq(std::sin(1.1f*i+.4f)); stroke(k.b,n,R(-.0345f+.0026f*i,-.0062f,.0063f),R(-.0345f+.0026f*i,-.0062f+2*h,.0063f),.0016f,lcd*.75f); }
    { CabinLive::Text t; t.at=R(.0215f,-.0040f,.0068f); t.rot=q; t.writes=CabinLive::Writes::Clock; t.size=.135f; t.pitch=.0056f; t.tint=lcd; k.d.m.live.texts.push_back(t); }
    for(float s:{-1.f,1.f}) {
        const Vec3 o=R(.0650f*s,.0040f);
        sweepArc(o,n,X,up,.0165f,0,TWO_PI,36,.0010f,.0012f,coal,k.c);
        knob(k.c,o,n,.0135f,.0125f,coal,30);
        for(int i=0;i<18;i++) { const float a=TWO_PI*i/18; const Vec3 d=X*std::cos(a)+up*std::sin(a); addBox(k.c,o+d*.0136f+n*.006f,{.0006f,.0006f,.0040f},q,pitch); }
        sweepArc(o+n*.0126f,n,X,up,.0098f,0,TWO_PI,30,.0006f,.0007f,slate,k.c);
        for(int i=0;i<2;i++) key(k.c,R(s*(.0560f+.0180f*i),.0245f),q,.0075f,.0030f,.0025f,coal,.001f);
        key(k.c,R(s*.0655f,-.0225f),q,.0125f,.0045f,.0030f,coal,.0012f);
        stroke(k.b,n,R(s*.0655f-.003f,-.0225f,.0088f),R(s*.0655f+.003f,-.0225f,.0088f),.0010f,dusk);
    }
    for(int i=0;i<6;i++) { key(k.c,R(-.0400f+.0160f*i,-.0205f),q,.0068f,.0052f,.0032f,coal,.0012f); dialNumber(k.b,q,R(-.0400f+.0160f*i,-.0205f,.0090f),i+1,.080f,dusk); }
    // Things in the pocket: a folded map and a pen.
    addBox(k.c,f(-.020f,.0685f,z0-.030f),{.038f,.0022f,.026f},q*Quat::rotY(.10f),dove);
    addBox(k.c,f(-.018f,.0722f,z0-.031f),{.036f,.0013f,.025f},q*Quat::rotY(-.04f),card);
    addCyl(k.c,f(.026f,.0690f,z0-.012f),f(.062f,.0690f,z0-.040f),.0032f,blue,10);
    // Climate: warm and cold, the fan, the air. Rings of print round each.
    for(int i=0;i<3;i++) {
        const Vec3 o=f(.0700f*(i-1),.0165f,z0);
        knob(k.c,o,n,.0258f,.0022f,pitch,40);
        knob(k.c,o,n,.0178f,.0100f,coal,34);
        boss(k.c,o+n*.0100f,q*Quat::rotZ(.9f-.8f*i),.0045f,.0165f,.0035f,{{0,-.002f},{0,.0045f},{-.0012f,.0065f}},coal);
        auto dir=[&](float a){return up*std::cos(a)+X*std::sin(a);};
        const Vec3 tip=rotate(q*Quat::rotZ(.9f-.8f*i),Y);
        stroke(k.b,n,o+n*.0167f+tip*.006f,o+n*.0167f+tip*.0145f,.0015f,chalk);
        for(int j=0;j<=12;j++) {
            const float a=-2.2f+4.4f*j/12;
            const Vec3 tint=i==0?lerp(Vec3(.16f,.50f,1.f),Vec3(1.f,.09f,.04f),j/12.f):chalk*.8f;
            if(i==0) stroke(k.b,n,o+n*.0027f+dir(a-.19f)*.0222f,o+n*.0027f+dir(a+.19f)*.0222f,.0024f,tint);
            else if(i==1) stroke(k.b,n,o+n*.0027f+dir(a)*(.0230f-.0003f*j),o+n*.0027f+dir(a)*(.0212f-.0001f*j),j%3?.0009f:.0016f,tint);
            else if(!(j%3)) disc(k.b,o+n*.0027f+dir(a)*.0222f,n,.0013f,tint,10);
        }
    }
    for(int i=0;i<2;i++) for(int j=0;j<2;j++) {
        key(k.c,f(-.035f+.070f*i,.0245f-.0165f*j,z0),q,.0058f,.0062f,.0034f,pitch,.0016f);
        stroke(k.b,n,f(-.0375f+.070f*i,.0245f-.0165f*j,z0+.0038f),f(-.0325f+.070f*i,.0245f-.0165f*j,z0+.0038f),.0010f,i+j==1?lcd:dusk);
    }
    // Eight rockers in one long slot, the hazard lights in the middle.
    for(int i=0;i<8;i++) {
        const Vec3 o=f(-.0858f+.0245f*i,-.0535f,z0-.0060f);
        key(k.c,o,q,.0114f,.0132f,.0082f,i==4?pitch:coal,.0018f);
        if(i==4) for(int j=0;j<3;j++) {
            auto v=[&](int t){return o+n*.0087f+(X*std::sin(TWO_PI*t/3)+up*std::cos(TWO_PI*t/3))*.0072f-up*.0012f;};
            stroke(k.b,n,v(j),v(j+1),.0017f,red);
        } else {
            stroke(k.b,n,o+n*.0087f-X*.0040f+up*.0030f,o+n*.0087f+X*.0040f+up*.0030f,.0013f,i==1?lcd:dusk);
            if(i%3==0) stroke(k.b,n,o+n*.0087f-X*.0025f-up*.0010f,o+n*.0087f+X*.0025f-up*.0010f,.0010f,dusk);
        }
    }
    // The recorder of driving hours in the light part below, with its own narrow slot.
    const float tx=.046f,ty=-.1270f;
    boss(k.c,f(tx,ty,.0022f),q,.0885f,.0215f,.004f,{{.0030f,-.003f},{.0026f,.0016f},{.0004f,.0024f},{0,-.0010f}},slate,false);
    boss(k.c,f(tx,ty,.0022f),q,.0880f,.0210f,.003f,{{0,-.002f},{0,.0022f},{-.0016f,.0038f}},pitch);
    boss(k.b,f(tx-.040f,ty+.006f,.0062f),q,.0330f,.0072f,.0012f,{{0,0},{-.0004f,.0003f}},Vec3(.10f,.045f,.004f));
    for(int j=0;j<2;j++) for(int i=0;i<(j?7:9);i++) stroke(k.b,n,f(tx-.069f+.0068f*i,ty+.0085f-.0052f*j,.0069f),f(tx-.0652f+.0068f*i,ty+.0085f-.0052f*j,.0069f),.0021f,lcd);
    addBox(k.c,f(tx-.020f,ty-.0125f,.0060f),{.052f,.0011f,.0006f},q,soot);
    addBox(k.c,f(tx+.052f,ty+.0125f,.0060f),{.024f,.0011f,.0006f},q,soot);
    for(int i=0;i<4;i++) key(k.c,f(tx+.012f+.0155f*i,ty+.0020f,.0060f),q,.0056f,.0036f,.0020f,coal,.001f);
    disc(k.b,f(tx+.077f,ty+.0020f,.0066f),n,.0018f,red,12);
    // A flap with two rings that folds out for cups.
    const Vec3 cup=k.at(f.o.x+tx,.8090f,.3920f);
    boss(k.c,cup,up90,.078f,.044f,.018f,{{-.006f,-.018f},{-.001f,-.014f},{0,0},{-.003f,.003f}},slate,false,5);
    {
        const std::vector<Bead> edge=trace(rect(cup+Y*.003f,up90,.075f,.041f,.015f),true,5);
        for(float s:{-1.f,1.f}) { // the flat of the flap round each hole
            const Vec3 o=cup+Vec3(s*.0375f,.003f,0);
            const int N=40;
            auto rimAt=[&](int i){const float a=TWO_PI*i/N; return o+Vec3(std::cos(a),0,std::sin(a))*.0315f;};
            auto outAt=[&](int i){const float a=TWO_PI*i/N,cx=std::cos(a),cz=std::sin(a);
                const float t=std::min(.0375f/std::max(std::fabs(cx),1e-4f),.0405f/std::max(std::fabs(cz),1e-4f)); return o+Vec3(cx*t,0,cz*t);};
            for(int i=0;i<N;i++) {
                const float a=TWO_PI*(i+.5f)/N; const Vec3 d(std::cos(a),0,std::sin(a));
                quad(k.c,rimAt(i),rimAt(i+1),outAt(i+1),outAt(i),slate,Y);
                quad(k.c,rimAt(i),rimAt(i+1),rimAt(i+1)-Y*.030f,rimAt(i)-Y*.030f,pitch,d*-1.f);
                quad(k.c,rimAt(i),rimAt(i+1),rimAt(i+1)-Y*.030f+d*.0025f,rimAt(i)-Y*.030f+d*.0025f,slate,d);
            }
            sweepArc(o,Y,X,Z,.0318f,0,TWO_PI,40,.0011f,.0013f,coal,k.c);
            disc(k.c,o-Y*.0300f,Y,.0320f,tread,32);
            disc(k.c,o-Y*.0305f,Y*-1.f,.0340f,slate,32);
        }
        (void)edge;
    }
    // The lid over the box on the crown, with a finger dent.
    const Quat top=Quat::rotX(HALF_PI-.035f);
    boss(k.c,k.at(f.o.x,1.2075f,.650f),top,.112f,.052f,.014f,{{.0035f,-.004f},{.003f,.0014f},{.0010f,.0018f},{.0004f,-.0010f,&soot},{-.0016f,-.0010f,&soot},{-.0020f,.0024f},{-.0070f,.0048f}},coal,true,5);
    boss(k.c,k.at(f.o.x,1.2125f,.6120f),top,.030f,.0075f,.0060f,{{.001f,-.001f},{0,.0005f},{-.0025f,-.0030f,&pitch}},coal);

    // ---- the lever, on a pod of its own -----------------------------------------------------
    const Vec3 C=k.at(-.0700f,.8270f,.3480f),N=normalize(Vec3(0,.86f,-.51f)),F=normalize(cross(X,N)); // F forward and up
    const float rx=.0560f,ry=.0620f;
    auto collar=[&](float a,float s,float d){return C+X*(rx*s*std::cos(a))+F*(ry*s*std::sin(a))-N*d;};
    const Vec3 heart=k.at(-.0700f,.7750f,.440f);
    const int S=56;
    auto skirt=[&](float a,float v) {
        const Vec3 p=collar(a,1.16f,0);
        Vec3 root=heart+X*(.0830f*std::cos(a))+Vec3(0,.93f,.36f)*(.0900f*std::sin(a));
        const Vec3 way=collar(a,1.34f,.030f+.022f*(1-std::sin(a)));
        return lerp(lerp(p,way,v),lerp(way,root,v),v);
    };
    for(int i=0;i<S;i++) for(int j=0;j<9;j++) {
        const float a=TWO_PI*i/S,b=TWO_PI*(i+1)/S;
        const Vec3 out=collar((a+b)*.5f,1.f,0)-C;
        quad(k.c,skirt(a,j/9.f),skirt(b,j/9.f),skirt(b,(j+1)/9.f),skirt(a,(j+1)/9.f),dove,out+N*.030f);
    }
    struct { float s,d; const Vec3* c; } lips[]={{1.16f,0,&dove},{1.10f,-.0030f,&dove},{1.045f,-.0026f,&slate},{1.00f,.0012f,&slate},{.985f,.010f,&pitch}};
    for(int j=0;j<4;j++) for(int i=0;i<S;i++) {
        const float a=TWO_PI*i/S,b=TWO_PI*(i+1)/S;
        const Vec3 out=collar((a+b)*.5f,1.f,0)-C;
        quad(k.c,collar(a,lips[j].s,lips[j].d),collar(b,lips[j].s,lips[j].d),collar(b,lips[j+1].s,lips[j+1].d),collar(a,lips[j+1].s,lips[j+1].d),*lips[j+1].c,j<2?N+out:N-out*12.f);
    }
    // Folds of the gaiter that stay; the cone that moves is part of the lever.
    auto fold=[&](int i,int j){const float a=TWO_PI*i/S,t=j/8.f; return collar(a,.99f-.70f*t,.010f-.010f*std::sin(PI*t)+.0035f*std::sin(t*PI*5)+.0012f*std::sin(a*9+t*5));};
    for(int i=0;i<S;i++) for(int j=0;j<8;j++) quad(k.c,fold(i,j),fold(i+1,j),fold(i+1,j+1),fold(i,j+1),welt,N);
    disc(k.c,C-N*.0105f,N,.030f,soot,24);
    auto& live=k.d.m.live;
    live.leverAt=C;
    const Vec3 T=normalize(Vec3(0,.93f,-.37f)),G=normalize(cross(X,T));
    for(int gear=-1;gear<11;gear++) {
        const int v=std::min(gear,6);
        live.leverSlot[gear+1]=gear==0?Vec3(0,0,0):gear<0?X*-.0250f+G*.0150f:X*(((v-1)/2-1)*.0155f)+G*((v%2?1.f:-1.f)*.0160f);
    }
    Mesh& w=k.d.m.lever;
    const Vec3 U=X;
    auto cone=[&](int i,int j) {
        const float a=TWO_PI*i/S,t=j/14.f;
        const float r=lerpf(.0470f,.0115f,std::pow(t,.62f))*(1+.045f*std::sin(a*7+t*9)*(1-t))+.0017f*std::sin(t*PI*9)*(1-t);
        return T*(-.018f+.082f*t)+(U*std::cos(a)+G*std::sin(a))*r;
    };
    for(int i=0;i<S;i++) for(int j=0;j<14;j++) {
        const float a=TWO_PI*(i+.5f)/S;
        quad(w,cone(i,j),cone(i+1,j),cone(i+1,j+1),cone(i,j+1),welt,U*std::cos(a)+G*std::sin(a)+T*.4f);
    }
    addCyl(w,T*.060f,T*.0675f,.0125f,zinc,28);
    addCyl(w,T*.0670f,T*.0710f,.0112f,soot,24);
    // The knob: slender below, full on top, leaning to the hand.
    const int M=32,H=16;
    auto grip=[&](int i,int j) {
        const float a=TWO_PI*i/M,t=float(j)/H;
        const float r=(.0128f+.0112f*smooth(t*1.35f))*std::sqrt(std::max(0.f,1-std::pow(std::max(0.f,(t-.62f)/.38f),2.6f)));
        return T*(.0700f+.0830f*t)+(U*(std::cos(a)*1.02f)+G*(std::sin(a)*(1.f+.16f*t)))*r-G*(.006f*t*t);
    };
    for(int i=0;i<M;i++) for(int j=0;j<H;j++) {
        const float a=TWO_PI*(i+.5f)/M;
        quad(w,grip(i,j),grip(i+1,j),grip(i+1,j+1),grip(i,j+1),coal,(U*std::cos(a)+G*std::sin(a))*(1.f-.7f*j/H)+T*(1.6f*sq(float(j)/H)));
    }
    // The gate is printed on a bright cap.
    const Vec3 cap=T*.1480f-G*.0062f+normalize(T-G*.35f)*.0040f,cn=normalize(T-G*.35f),cy=normalize(cross(cn,X)*-1.f);
    addCyl(w,cap-cn*.0060f,cap,.0138f,zinc,28);
    disc(w,cap,cn,.0138f,zinc,28);
    disc(w,cap+cn*.0003f,cn,.0124f,soot,28);
    const Vec3 y=dot(cy,Y)>0?cy:cy*-1.f;
    for(int i=-1;i<=1;i++) stroke(w,cn,cap+cn*.0007f+X*(i*.0050f)-y*.0062f,cap+cn*.0007f+X*(i*.0050f)+y*.0062f,.0011f,chalk);
    stroke(w,cn,cap+cn*.0007f-X*.0088f,cap+cn*.0007f+X*.0050f,.0011f,chalk);
    stroke(w,cn,cap+cn*.0007f-X*.0088f,cap+cn*.0007f-X*.0088f+y*.0050f,.0011f,red);
}
// ---- floor, walls, ceiling -------------------------------------------------------------------
constexpr float carpet=.484f,deckH=.585f,wallZ=-.538f;
void floorAndSides(Cab& k) {
    // One flat rubber mat from the bulkhead to the partition, turned up at its edges.
    loft(k.c,steps(-.56f,.60f,6),1,false,3,[&](float z) {
        auto P=[&](float x,float h){return k.at(x,h,z);};
        return Line{{P(.812f,.512f),0,&tread},{P(.796f,.510f),.006f},{P(.775f,carpet+.001f),.02f},{P(0,carpet+.004f),0},{P(-.775f,carpet+.001f),.02f},{P(-.796f,.510f),.006f},{P(-.812f,.512f),0}};
    });
    // The toe board rises in a sweep, with a low hump in the middle for the gearbox.
    loft(k.c,steps(-.92f,.92f,28),-1,false,4,[&](float x) {
        const float hump=std::exp(-sq((x-.02f)/.21f));
        auto P=[&](float z,float h){return k.at(x,h,z);};
        return Line{{P(.93f,1.00f),0,&slate},{P(.915f-.09f*hump,.790f),.09f,&tread},{P(.735f-.10f*hump,.530f+.055f*hump),.10f},{P(.595f-.10f*hump,carpet+.004f+.004f*hump),.05f},{P(.30f,carpet+.0015f),0}};
    });
    for(float s:{-1.f,1.f}) {
        // Moulded fields with ribs where the feet are.
        const Vec3 p=k.at(s*.43f,carpet+.002f,.415f);
        boss(k.c,p,up90,.235f,.110f,.03f,{{.004f,-.002f},{0,.0045f},{-.006f,.0055f}},tread,true,5);
        for(int i=0;i<7;i++) boss(k.c,p+Vec3(0,.0050f,-.078f+.026f*i),up90,.208f,.0045f,.004f,{{0,0},{-.0015f,.0030f}},slate,true,2);
        // Entry step, cut into the sill in front of the seat.
        const float a=-.150f,b=.560f;
        auto sill=[&](float z,bool deep) {
            auto P=[&](float x,float h){return k.at(s*x,h,z);};
            return deep?Line{{P(.795f,.5105f),0,&tread},{P(.808f,.512f),.008f},{P(.815f,.415f),.022f},{P(.905f,.412f),.022f},{P(.918f,.545f),.02f},{P(.962f,.574f),.004f,&enamel},{P(.978f,.603f),0}}:
                        Line{{P(.795f,.5105f),0,&tread},{P(.808f,.512f),.008f},{P(.830f,.512f),.002f},{P(.880f,.512f),.01f},{P(.918f,.545f),.02f},{P(.962f,.574f),.004f,&enamel},{P(.978f,.603f),0}};
        };
        loft(k.c,{-.35f,a},-s,false,4,[&](float z){return sill(z,false);});
        loft(k.c,{a,b},-s,false,4,[&](float z){return sill(z,true);});
        loft(k.c,{b,.900f},-s,false,4,[&](float z){return sill(z,false);});
        for(float z:{a,b}) {
            auto l=trace(sill(z,true),false,4);
            l.pop_back();
            l.push_back({k.at(s*.880f,.512f,z),&tread});
            for(size_t i=0;i+1<l.size();i++) face3(k.c,k.at(s*.86f,.50f,z),l[i].p,l[i+1].p,tread,z==a?Z:Z*-1.f);
        }
        for(int i=0;i<6;i++) boss(k.c,k.at(s*.860f,.4125f,a+.09f+.106f*i),up90,.034f,.030f,.004f,{{0,0},{-.002f,.0022f}},slate,true,2);
        // Kick panel beside the feet, up to the underside of the dashboard.
        patch(k.c,6,6,X*-s,stone,[&](float u,float v){return k.at(s*(.900f+.030f*u+.010f*std::sin(PI*v)),.505f+.62f*v,.52f+.44f*u);});
    }
    // Pedals hang from above, on arms, with ribbed rubbers.
    const auto& cab=k.d.cab;
    for(int i=0;i<3;i++) {
        const bool gas=i==2;
        const Vec3 p=(gas?cab.pedalGas:cab.pedalBrake+X*(i?.0640f:-.0600f))+Vec3(0,gas?.050f:.066f,.060f);
        const Quat q=Quat::rotX(gas?.36f:.30f);
        const Vec3 out=rotate(q,-Z);
        bar(k.c,spline({p-out*.010f,p-out*.030f+Y*.060f,p+Vec3(0,.170f,.100f),p+Vec3(0,.330f,.130f)},5),X,.0055f,.0100f,pitch,8);
        boss(k.c,p,q,gas?.0260f:.0400f,gas?.0640f:.0330f,.008f,{{-.004f,-.010f},{0,-.007f},{0,.002f},{-.003f,.005f}},soot,true,3);
        for(int j=gas?-4:-2;j<=(gas?4:2);j++) boss(k.c,p+out*.0045f+rotate(q,Y)*(.0125f*j),q,gas?.0200f:.0330f,.0032f,.001f,{{0,0},{-.001f,.0024f}},slate,true,1);
    }
    boss(k.c,k.at(-.660f,.600f,.7050f),Quat::rotX(.75f),.040f,.085f,.012f,{{.006f,-.030f},{0,0},{-.004f,.004f}},slate); // rest for the left foot
    for(int j=-3;j<=3;j++) addBox(k.c,k.at(-.660f,.600f,.7050f)+rotate(Quat::rotX(.75f),Vec3(0,.021f*j,-.005f)),{.030f,.0035f,.0018f},Quat::rotX(.75f),tread);
}

// The edge of a pane at one height: the point farthest along `want`.
Vec3 rimAt(const Mesh& pane,float y,Vec3 want,Vec3 fallback) {
    float best=-1e9f; Vec3 at=fallback;
    for(size_t i=0;i+2<pane.idx.size();i+=3) for(int e=0;e<3;e++) {
        const Vec3 a=pane.verts[pane.idx[i+e]].pos,b=pane.verts[pane.idx[i+(e+1)%3]].pos;
        if((a.y>y)==(b.y>y)) continue;
        const Vec3 p=lerp(a,b,(y-a.y)/(b.y-a.y));
        if(dot(p,want)>best) { best=dot(p,want); at=p; }
    }
    return at;
}

void doorSide(Cab& k,float s) {
    Mesh& w=k.d.m.panel[s<0?PanelDoorL:PanelDoorR];
    const Mesh& glass=k.d.m.glass[s<0?GlassSideL:GlassSideR];
    const size_t v0=w.verts.size(),i0=w.idx.size();
    const Vec3 in=X*-s;
    const Quat q=doorTurn(s);
    auto at=[&](float x,float h,float z){return k.at(s*x,h,z);};
    // Painted frame round the glass with a black seal, and the painted skin behind and below it.
    auto edge=outline(glass,Z,Y,88,[](Vec3){return true;});
    const int E=int(edge.size());
    for(int r=0;r<12;r++) for(int i=0;i<E;i++) { // no dents in it
        const Vec3 a=edge[(i+E-1)%E],b=edge[(i+1)%E],mid=lerp(a,b,.5f);
        const Vec3 o=normalizeSafe(cross(b-a,X),Y);
        const Vec3 away=dot(o,mid-k.at(mid.x,1.52f,.15f))<0?o*-1.f:o;
        if(dot(edge[i]-mid,away)<0) edge[i]=mid;
    }
    for(int i=0;i<E;i++) {
        auto skirt=[&](int j) {
            const Vec3 a=edge[(j+E-2)%E],b=edge[(j+2)%E],p=edge[j%E];
            Vec3 o=normalizeSafe(cross(b-a,X),Y);
            if(dot(o,p-k.at(p.x,1.52f,.15f))<0) o=o*-1.f;
            const Vec3 from=p+o*.052f+in*.014f;
            Vec3 to=from;
            if(o.z<-.25f) to.z=std::min(from.z,-.262f);
            if(o.y<-.25f) to.y=std::min(from.y,k.g+1.206f);
            to.x=s*(wallX(to.y-k.g)-.026f);
            return std::make_pair(from,to);
        };
        const auto a=skirt(i),b=skirt(i+1);
        quad(w,a.first,b.first,b.second,a.second,enamel,in);
    }
    hem(w,edge,Z,Y,in,{{-.012f,.003f,&soot},{-.009f,.014f,&soot},{.004f,.016f,&soot},{.007f,.022f,&enamel},{.040f,.026f,&enamel},{.056f,.018f,&enamel},{.062f,-.006f,&enamel}});
    // The moulded card: ledge under the glass, a hollow for the arm, the bulge below it.
    const float za=-.256f,zb=.700f;
    auto cardAt=[&](float z,float t) { // t from the ledge down, 0..1
        const float h=lerpf(1.196f,.600f,t);
        const float arm=.014f*std::exp(-sq((h-1.055f)/.055f))*smooth((z+.22f)*6)*smooth((.66f-z)*8);
        return .8825f+arm-.004f*std::cos(6.f*t)+.010f*smooth((t-.80f)*5);
    };
    std::vector<float> zs=steps(za,zb,26);
    loft(w,zs,s,false,3,[&](float z) {
        Line l={{at(.955f,1.214f,z),0,&soot},{at(.922f,1.216f,z),.005f},{at(.914f,1.208f,z),.002f,&stone},{at(.892f,1.212f,z),.012f}};
        for(int i=0;i<=14;i++) l.push_back({at(cardAt(z,i/14.f),lerpf(1.196f,.600f,i/14.f),z),0});
        l.push_back({at(.935f,.590f,z),0}); l.push_back({at(.972f,.592f,z),0,&soot});
        return l;
    });
    for(float z:{za,zb}) {
        std::vector<Bead> ring;
        for(int i=0;i<=14;i++) ring.push_back({at(cardAt(z,i/14.f),lerpf(1.196f,.600f,i/14.f),z),&stone});
        ring.push_back({at(.970f,.592f,z),&stone}); ring.push_back({at(.955f,1.214f,z),&stone});
        fan(w,ring,stone,z==za?Z*-1.f:Z);
    }
    // The card is made of two mouldings: a parting line, plugs over the screws, the pin of the lock.
    std::vector<Vec3> seam;
    for(int i=0;i<=26;i++) { const float z=lerpf(za+.004f,zb-.004f,i/26.f),h=1.168f-.030f*smooth((.10f-z)*3); seam.push_back(at(cardAt(z,(1.196f-h)/.596f)+.0004f,h,z)); }
    bar(w,seam,in,.0012f,.0022f,soot,6);
    for(float z:{-.215f,.140f,.655f}) knob(w,at(cardAt(z,.868f)+.0005f,.679f+.128f*(z>.6f?1:z<0?1:.35f),z),in,.0085f,.0022f,slate,18);
    addCyl(w,at(.904f,1.206f,-.205f),at(.904f,1.236f,-.205f),.0050f,coal,14);
    disc(w,at(.904f,1.236f,-.205f),Y,.0050f,slate,14);
    addCyl(w,at(.904f,1.205f,-.205f),at(.904f,1.212f,-.205f),.0095f,coal,16);
    // Dark insert: from the switches in front it sweeps down and back into the arm rest.
    const auto path=spline({at(.872f,1.095f,.470f),at(.864f,1.075f,.330f),at(.856f,1.035f,.180f),at(.850f,.975f,.020f),at(.850f,.930f,-.110f),at(.858f,.915f,-.205f)},8);
    auto tips=[](float t,float d){const float e=std::min(t,1-t)/d; return e>=1?1.f:std::sqrt(std::max(.02f,1-sq(1-e)));};
    bar(w,path,in,coal,18,[&](float t){const float e=tips(t,.085f); return std::make_pair(lerpf(.018f,.030f,smooth(t*1.5f))*e,lerpf(.040f,.026f,smooth(t*1.6f))*e);});
    // Handle one closes the door with: the lower branch of the same moulding.
    const auto pull=spline({at(.862f,1.040f,.440f),at(.838f,.985f,.400f),at(.826f,.930f,.300f),at(.826f,.900f,.170f),at(.834f,.892f,.040f),at(.850f,.905f,-.080f)},7);
    bar(w,pull,in,coal,14,[&](float t){const float e=(.75f+.5f*std::sin(PI*t))*tips(t,.09f); return std::make_pair(.0125f*e,.0150f*e);});
    { // the two are one moulding: a dark shield fills the space between them
        auto high=[&](const std::vector<Vec3>& l,float z) {
            for(size_t i=0;i+1<l.size();i++) if((l[i].z>=z)!=(l[i+1].z>=z)) return lerpf(l[i].y,l[i+1].y,(z-l[i].z)/(l[i+1].z-l[i].z))-k.g;
            return z>l[0].z?l[0].y-k.g:l.back().y-k.g;
        };
        patch(w,26,6,in,pitch,[&](float u,float v){
            const float z=lerpf(-.100f,.438f,u),h=lerpf(high(pull,std::max(z,-.078f)),high(path,z),v);
            return at(cardAt(z,(1.196f-h)/.596f)-.0040f,h,z);
        });
    }
    // Release: a dished plate with a satin lever.
    const Vec3 rel=at(.8815f,.985f,.215f);
    boss(w,rel,q,.066f,.030f,.022f,{{.006f,-.004f},{.005f,.0035f},{.002f,.0045f},{-.002f,-.0100f}},pitch,true,5);
    bar(w,spline({rel+in*.002f+Z*.052f,rel+in*.013f+Z*.020f,rel+in*.015f-Z*.020f,rel+in*.010f-Z*.050f},5),in,.0040f,.0120f,zinc,12);
    // Window switches on the shoulder of the insert.
    const Quat lie=q*Quat::rotX(1.02f);
    const Vec3 sw=at(.8505f,1.1030f,.355f);
    boss(w,sw,lie,.0560f,.0200f,.010f,{{0,-.010f},{0,.002f},{-.002f,.0035f}},pitch,true,4);
    for(int i=0;i<(s<0?2:1);i++) {
        const Vec3 o=sw+Z*((s<0?i-.5f:0.f)*.044f)+rotate(lie,-Z)*.0035f;
        boss(w,o,lie,.0170f,.0115f,.003f,{{0,0},{0,.0030f},{-.002f,.0045f}},coal,true,3);
        boss(w,o+rotate(lie,Vec3(0,.004f,-.0045f)),lie,.0120f,.0030f,.002f,{{0,0},{-.001f,.0016f}},slate,true,2);
    }
    // Big bin along the bottom and a smaller one over it. Rounded ends, real depth.
    struct Bin { float a,b,h0,h1,x; };
    for(const Bin& o:{Bin{-.215f,.470f,.622f,.792f,.7920f},Bin{.120f,.560f,.822f,.888f,.8240f}}) {
        std::vector<float> at_=merged(merged(steps(o.a,o.a+.05f,7),steps(o.b-.05f,o.b,7)),steps(o.a,o.b,8));
        loft(w,at_,s,false,4,[&](float z) {
            const float e=std::min(z-o.a,o.b-z)/.05f,f=e>=1?1.f:std::sqrt(std::max(0.f,1-sq(1-e)));
            const float x=lerpf(.888f,o.x,f),xi=std::min(.888f,x+.010f);
            return Line{{at(.890f,o.h1+.002f,z),0,&stone},{at(xi+.002f,o.h1+.002f-(o.h1-o.h0-.02f)*0.f,z),0},{at(x+.0055f,o.h1+.004f,z),.003f},{at(x-.001f,o.h1+.001f,z),.004f},{at(x,o.h1-.015f,z),.008f},
                {at(x+.006f,lerpf(o.h0,o.h1,.35f),z),.03f},{at(lerpf(x,.888f,.30f),o.h0,z),.030f},{at(.892f,o.h0-.006f,z),0}};
        },[&](const Vec3& p){
            const float e=std::min(p.z-o.a,o.b-p.z)/.05f,f=e>=1?1.f:std::sqrt(std::max(0.f,1-sq(1-e)));
            return p.y-k.g>o.h1+.0015f && std::fabs(p.x)>lerpf(.888f,o.x,f)+.008f && e>.04f;});
        // Walls and floor of the pocket behind its lip.
        const float zm=.5f*(o.a+o.b),hz=.5f*(o.b-o.a)-.010f,xm=.5f*(o.x+.010f+.886f),hx=.5f*(.886f-o.x-.010f);
        boss(w,at(xm,o.h1+.003f,zm),up90,hx,hz,hx*.9f,{{0,0},{-.001f,-.004f},{-.004f,-(o.h1-o.h0)+.022f,&slate}},stone,true,4);
    }
    // A stop for a bottle and the grille of the speaker in front.
    const Vec3 sp=at(.8860f,.700f,.590f);
    boss(w,sp,q,.074f,.074f,.074f,{{.006f,-.004f},{.004f,.004f},{0,.0060f},{-.004f,.0040f}},slate,true,10);
    for(int i=-6;i<=6;i++) { const float y=i*.0105f,half=std::sqrt(std::max(0.f,sq(.066f)-y*y)); boss(w,sp+Y*y+in*.0040f,q,half,.0026f,.002f,{{0,0},{-.001f,.0022f}},pitch,true,2); }
    if(s<0) { // a parking permit and gloves are the driver's own: a folded paper in the door
        addBox(w,at(.846f,.800f,.200f),{.0016f,.070f,.095f},Quat::rotX(.05f)*Quat::rotZ(-.10f),dove);
        addBox(w,at(.853f,.790f,.215f),{.0016f,.070f,.100f},Quat::rotX(-.04f)*Quat::rotZ(-.06f),card);
    }
    weld(w,v0,i0);
    for(size_t i=v0;i<w.verts.size();i++) {
        auto& v=w.verts[i];
        if(v.col.x==1 && v.col.y==1 && v.col.z==1) { v.uv[0]=0; continue; }
        v.uv[0]=-float(lengthSq(v.col-zinc)<1e-9f?Cover::Brushed:Cover::Polymer);
    }
}

void pillars(Cab& k) {
    auto& m=k.d.m;
    const Mesh& screen=m.glass[GlassWindscreen];
    for(float s:{-1.f,1.f}) {
        const Mesh& glass=m.glass[s<0?GlassSideL:GlassSideR];
        // A pillar: from the edge of the screen to the frame of the door.
        auto W=[&](float h){return rimAt(screen,k.g+clampf(h,1.255f,1.872f),X*s,k.at(s*.86f,h,.9f));};
        auto S=[&](float h){return rimAt(glass,k.g+clampf(h,1.235f,1.845f),Z,k.at(s*.90f,h,.5f));};
        auto section=[&](float h) {
            Vec3 a=W(h),b=S(h)+Z*.030f;
            a.y=b.y=k.g+h;
            if(h<1.255f) a.z+=(1.255f-h)*1.4f;
            if(h>1.872f) a.z-=(h-1.872f)*.9f;
            if(b.z>a.z-.02f) b.z=a.z-.02f;
            const Vec3 in=normalize(Vec3(-s*.62f,0,-.78f));
            const float belly=.020f+.018f*saturate((a.z-b.z)*4.f);
            return Line{{a-X*(s*.016f)+Z*.004f,0,&soot},{a-X*(s*.018f)+in*.012f,.003f},{a+in*.020f,.004f,&stone},{lerp(a,b,.35f)+in*(.020f+belly),.05f},{lerp(a,b,.75f)+in*(.018f+belly*.7f),.03f},{b+in*(.026f+.022f*smooth((1.86f-h)*8)),.010f},{b+in*.002f-Z*.006f,0}};
        };
        loft(k.c,steps(1.150f,1.890f,22),-s,false,4,section);
        // Grab handle to climb in by, on two feet.
        auto mid=[&](float h,float off){auto l=section(h); return lerp(l[3].p,l[4].p,.45f)+normalize(Vec3(-s*.70f,0,-.71f))*off;};
        std::vector<Vec3> hold={mid(1.360f,-.006f),mid(1.385f,.030f)};
        for(float h:{1.44f,1.50f,1.56f,1.62f}) hold.push_back(mid(h,.040f));
        hold.push_back(mid(1.675f,.030f)); hold.push_back(mid(1.700f,-.006f));
        bar(k.c,spline(hold,5),X*-s,coal,14,[&](float t){const float e=.0105f+.0030f*std::pow(std::fabs(2*t-1),4.f); return std::make_pair(e,e*1.25f);});
        // B pillar with the belt.
        loft(k.c,steps(.500f,1.945f,24),-s,false,3,[&](float h) {
            const float x=wallX(h);
            auto P=[&](float in,float z){return k.at(s*(x-in),h,z);};
            const float low=.012f*smooth((1.22f-h)*9);
            return Line{{P(.004f,-.262f),0,&soot},{P(.040f+low,-.264f),.006f,&stone},{P(.058f+low,-.288f),.014f},{P(.058f+low,-.322f),.012f},{P(.030f,-.352f),.006f},{P(.004f,-.356f),0}};
        });
        const float px=wallX(1.52f)-.060f;
        const Vec3 ring=k.at(s*px,1.520f,-.304f),in=X*-s;
        boss(k.c,ring+Y*.020f,doorTurn(s),.0165f,.0300f,.014f,{{0,-.006f},{0,.006f},{-.003f,.009f}},coal,true,5);
        knob(k.c,ring+Y*.034f+in*.008f,in,.0095f,.004f,pitch,20);
        boss(k.c,ring+Y*.004f+in*.0095f,doorTurn(s),.0290f,.0070f,.006f,{{0,-.004f},{0,.0025f},{-.0020f,.0050f}},pitch,true,4);
        const float bx=wallX(.70f)-.074f;
        std::vector<Vec3> web;
        for(int i=0;i<=12;i++) { const float t=i/12.f,h=lerpf(1.520f,.640f,t); web.push_back(k.at(s*(std::min(wallX(h)-.060f-.012f*smooth((1.22f-h)*9),px+.02f)-.006f-.006f*std::sin(PI*t)),h,-.304f+.003f*std::sin(5*t))); }
        bar(k.c,web,in,.0009f,.0235f,strap,6);
        boss(k.c,k.at(s*bx,.640f,-.304f),doorTurn(s),.0320f,.0100f,.004f,{{.002f,-.004f},{0,.0045f},{-.002f,.0060f}},coal);
        const Vec3 tongue=k.at(s*(wallX(1.02f)-.083f),1.020f,-.304f);
        boss(k.c,tongue,doorTurn(s),.0270f,.0170f,.005f,{{0,-.003f},{0,.0025f},{-.002f,.0045f}},pitch);
        boss(k.c,tongue-Y*.028f,doorTurn(s),.0115f,.0150f,.002f,{{0,-.001f},{0,.0012f}},zinc);
    }
    // Ceiling: a pressed felt shell that follows the high roof.
    auto roofLine=[&](float z) {
        auto P=[&](float x,float h){return k.at(x,std::max(h,1.936f),z);};
        auto R=[&](float x,float in){return P(x,roofAt(x,z)-in);};
        const Vec3 side=P(.840f,std::min(2.02f,roofAt(.840f,z)-.030f));
        return Line{{k.at(.851f,1.898f,z),0,&lining},{side,.03f},{R(.765f,.044f),.07f},{R(.60f,.046f),.10f},{R(.30f,.036f),.10f},{R(0,.034f),0},
            {R(-.30f,.036f),.10f},{R(-.60f,.046f),.10f},{R(-.765f,.044f),.07f},{Vec3(-side.x,side.y,side.z),.03f},{k.at(-.851f,1.898f,z),0}};
    };
    loft(k.c,steps(wallZ-.020f,.200f,18),-1,false,5,roofLine);
    { // the back of the shelf
        const auto l=trace(roofLine(.200f),false,5);
        for(size_t i=0;i+1<l.size();i++) { Vec3 a=l[i].p,b=l[i+1].p; a.y=b.y=k.g+1.920f; quad(k.c,l[i].p,l[i+1].p,b,a,slate,-Z); }
    }
    // The shelf over the windscreen, open to the seats.
    auto header=[](float x){return .432f-.105f*sq(x/.80f);};
    auto shelf=[&](float x) {
        const float f=header(x),d=.020f*sq(sq(x/.835f));
        auto P=[&](float z,float h){return k.at(x,h,z);};
        return Line{{P(f-.004f,1.874f),0,&soot},{P(f-.024f,1.868f),.004f,&lining},{P(f-.062f,1.886f),.02f},{P(.095f,1.900f-d),.02f},{P(.058f,1.915f-d),.014f},{P(.046f,1.982f),.010f},{P(.060f,1.988f),.006f},{P(.070f,1.980f),.004f,&slate},{P(.082f,1.930f),.008f,&tread},{P(.205f,1.932f),0}};
    };
    loft(k.c,steps(-.835f,.835f,30),1,false,3,shelf);
    for(float x:{-.285f,.285f}) boss(k.c,k.at(x,1.975f,.130f),doorTurn(1),.074f,.045f,.012f,{{-.003f,-.007f},{0,-.004f},{0,.004f},{-.003f,.007f}},lining);
    // Visors on wire hinges, folded up under it, and the lamp between them.
    const Quat down=Quat::rotX(-HALF_PI+.02f);
    for(float s:{-1.f,1.f}) {
        const Vec3 p=k.at(s*.440f,1.884f,.232f);
        boss(k.c,p,down,.205f,.076f,.022f,{{-.004f,-.010f},{0,-.007f},{0,.004f},{-.004f,.0080f}},dove,true,5);
        addCyl(k.c,k.at(s*.180f,1.887f,.300f),k.at(s*.665f,1.887f,.300f),.0045f,coal,12);
        for(float x:{.190f,.655f}) boss(k.c,k.at(s*x,1.893f,.300f),down,.014f,.011f,.005f,{{0,-.004f},{0,.008f},{-.002f,.010f}},coal);
        boss(k.c,p-Vec3(0,.0080f,.004f),down,.068f,.040f,.008f,{{.001f,-.001f},{.0005f,.0005f},{-.0015f,.0022f}},stone,true,4); // lid of the mirror
        boss(k.c,p-Vec3(0,.0098f,-.034f),down,.022f,.0035f,.002f,{{0,0},{-.001f,.0018f}},slate);
        addBox(k.c,p-Vec3(s*.125f,.0086f,0),{.0085f,.0010f,.074f},flat,slate); // strap for papers
    }
    boss(k.c,k.at(0,1.893f,.215f),down,.090f,.055f,.014f,{{.004f,-.006f},{0,.010f},{-.005f,.014f}},dove,true,4);
    boss(k.b,k.at(0,1.8785f,.232f),down,.048f,.020f,.008f,{{0,0},{-.002f,.0020f}},Vec3(.52f,.52f,.49f));
    for(int i=-1;i<=1;i++) key(k.c,k.at(.030f*i,1.8790f,.185f),down,.011f,.0055f,.0035f,coal,.002f);
    hem(k.c,outline(screen,X,normalize(Vec3(0,.556f,-.831f)),96,[](Vec3){return true;}),X,normalize(Vec3(0,.556f,-.831f)),normalize(Vec3(0,-.831f,-.556f)),
        {{-.020f,.003f,&soot},{-.017f,.012f,&soot},{.012f,.014f,&soot}});
}

// ---- seats ------------------------------------------------------------------------------------
// A stuffed part: a front with its own relief, a flat back, both round into one edge.
template<class Relief,class Paint> void pillow(Mesh& m,Vec3 o,Vec3 r,Vec3 u,float hw,float H,float T,float taper,float ex,float ev,int nu,int nv,Relief relief,Paint color,Vec3 back,
                                              std::vector<std::vector<Vec3>>* grid=nullptr) {
    Vec3 n=normalize(cross(u,r));
    if(n.y+n.z<0) n=n*-1.f; // towards the sitter
    auto edge=[&](float x,float v){return std::pow(std::max(0.f,1-std::pow(std::fabs(x),ex)),.5f)*std::pow(std::max(0.f,1-std::pow(std::fabs(2*v-1),ev)),.5f);};
    auto spot=[&](float x,float v,bool front) {
        const float e=edge(x,v),w=hw*(1-taper*smooth((v-.45f)/.55f))*(1-.05f*sq(sq(sq(2*v-1))));
        return o+r*(x*w)+u*(H*v)+n*(front?-.5f*T+(.5f*T+relief(x,v))*e:-.5f*T-.5f*T*e);
    };
    auto sx=[&](int i){return std::sin(HALF_PI*(2.f*i/nu-1));};
    auto sv=[&](int j){return .5f+.5f*std::sin(HALF_PI*(2.f*j/nv-1));};
    for(int side=0;side<2;side++) for(int j=0;j<nv;j++) for(int i=0;i<nu;i++) {
        const bool f=!side;
        const float x=.5f*(sx(i)+sx(i+1)),v=.5f*(sv(j)+sv(j+1));
        const Vec3 a=spot(sx(i),sv(j),f),b=spot(sx(i+1),sv(j),f),c=spot(sx(i+1),sv(j+1),f),d=spot(sx(i),sv(j+1),f);
        const Vec3 way=(f?n:n*-1.f)+r*(1.2f*std::pow(x,7.f))+u*(1.2f*std::pow(2*v-1,9.f));
        quad(m,a,b,c,d,f?color(x,v):back,way);
    }
    if(grid) for(auto& line:*grid) for(auto& p:line) p=spot(p.x,p.y,true)+n*p.z;
}
void piping(Mesh& m,const std::vector<Vec3>& line,Vec3 n,float r,Vec3 color) { bar(m,line,n,r,r*1.3f,color,6); }

void seat(Cab& k,Vec3 hip,float hw,int places) {
    // Van seats: tall, flat and firm. The bench is the same thing for two.
    Mesh& c=k.c;
    auto local=[&](float x){ // -1..1 inside of the place this x belongs to
        if(places==1) return x;
        return (std::fabs(x)-.5f)*2.f*(x<0?-1.f:1.f);
    };
    const Vec3 U=normalize(Vec3(0,1,-.262f)),N=normalize(Vec3(0,.262f,1));
    const Vec3 F=normalize(Vec3(0,.115f,1)),V=normalize(Vec3(0,1,-.115f));
    const float edge=places==1?.60f:.66f;
    const auto bolster=[&](float x){const float a=std::fabs(local(x)); return smooth((a-edge+.10f)/.20f);};
    const float side=places==1?.030f:.016f;
    auto backRelief=[&](float x,float v){return side*bolster(x)*(1-.55f*smooth((v-.55f)*3))+.020f*std::exp(-sq((v-.24f)*4.4f))-.006f*sq(std::sin(v*PI*3))*(1-bolster(x))-(places==2?.016f*std::exp(-sq(x*16)):0.f);};
    auto panRelief=[&](float x,float v){return side*.75f*bolster(x)-.006f*(1-bolster(x))*std::sin(PI*v)-.005f*sq(std::sin(v*PI*2.5f))*(1-bolster(x))-(places==2?.014f*std::exp(-sq(x*16)):0.f);};
    const Vec3 bo=hip+Vec3(0,-.050f,-.102f),po=hip+Vec3(0,-.064f,-.160f);
    auto tint=[&](float x,float v){return bolster(x)<.5f && v>.03f && v<.955f?blue:tweed;};
    const float H=.665f,L=.540f;
    // Seams: one line of points each, (x, v, lift), turned into places by the pillow.
    std::vector<std::vector<Vec3>> bs,ps;
    for(int p=0;p<places;p++) for(float s:{-1.f,1.f}) {
        const float x=places==1?s*edge:(p?1:-1)*(.5f+.5f*s*edge);
        std::vector<Vec3> a,b;
        for(int i=0;i<=22;i++) { a.push_back({x,.03f+.925f*i/22,.0010f}); b.push_back({x,.05f+.900f*i/22,.0010f}); }
        bs.push_back(a); ps.push_back(b);
    }
    for(int p=0;p<places;p++) for(float v:{.345f,.665f}) {
        std::vector<Vec3> a,b;
        for(int i=0;i<=14;i++) { const float t=(2.f*i/14-1)*edge,x=places==1?t:(p?1:-1)*(.5f+.5f*t); a.push_back({x,v,.0006f}); b.push_back({x,v,.0006f}); }
        bs.push_back(a); ps.push_back(b);
    }
    pillow(c,bo,X,U,hw,H,.118f,places==1?.13f:.05f,places==1?5.f:9.f,11,places==1?34:58,34,backRelief,tint,slate,&bs);
    pillow(c,po,X,F,hw+.006f,L,.105f,-.02f,8,12,places==1?34:58,26,panRelief,tint,slate,&ps);
    for(auto& l:bs) piping(c,l,N,.0021f,welt);
    for(auto& l:ps) piping(c,l,V,.0021f,welt);
    // Head rests on two steel posts each.
    for(int p=0;p<places;p++) {
        const float x=places==1?0.f:(p?.5f:-.5f)*hw*.96f;
        const Vec3 top=bo+X*x+U*(H-.010f)-N*.052f;
        for(float s:{-1.f,1.f}) {
            addCyl(k.bright,top+X*(s*.062f)-U*.02f,top+X*(s*.062f)+U*.075f,.0062f,zinc,14);
            boss(c,top+X*(s*.062f)+U*.0060f,Quat::rotX(HALF_PI-.262f),.013f,.011f,.005f,{{0,-.006f},{0,.004f},{-.002f,.006f}},pitch);
        }
        pillow(c,top+U*.045f+N*.045f,X,U,.142f,.165f,.092f,.10f,8,8,20,16,[](float x_,float v){return .010f*(1-sq(x_))-.004f*std::exp(-sq((v-.5f)*9));},[](float,float){return tweed;},tweed);
    }
    // The hard shell behind the back.
    boss(c,bo+U*(H*.47f)-N*.114f,Quat::rotX(-.256f)*Quat::rotY(PI),hw*.86f,H*.40f,.045f,{{.006f,-.012f},{.004f,.000f},{-.006f,.007f},{-.040f,.009f}},slate,true,5);
}

void driverSeat(Cab& k) {
    const Vec3 hip=k.d.cab.hip;
    Mesh& c=k.c;
    seat(k,hip,.248f,1);
    // Sprung: a plinth on the floor, a rubber bellows, the frame of the cushion on top.
    const Vec3 p=Vec3(hip.x,k.g+carpet,hip.z+.105f);
    boss(c,p,up90,.205f,.215f,.03f,{{.014f,.001f},{.014f,.012f},{.002f,.016f},{0,.020f}},slate,true,4);
    std::vector<Ring> folds;
    for(int i=0;i<=6;i++) folds.push_back({i%2?-.014f:-.003f,.018f+.0050f*i,&pitch});
    boss(c,p,up90,.198f,.208f,.03f,folds,pitch,false,4);
    boss(c,p+Y*.047f,up90,.222f,.236f,.035f,{{-.012f,0},{0,.004f},{.006f,.014f},{.004f,.034f}},coal,true,4);
    // Side shield with the levers for height, reach and rake, and the wheel for the weight.
    for(float s:{-1.f,1.f}) {
        const Quat q=doorTurn(s*-1.f);                       // looks away from the seat
        const Vec3 o=Vec3(hip.x+s*.250f,k.g+.590f,hip.z+.060f),out=X*s;
        boss(c,o,q,.205f,.034f,.026f,{{-.006f,-.020f},{0,-.012f},{0,.006f},{-.005f,.011f}},coal,true,5);
        if(s<0) {
            for(int i=0;i<2;i++) bar(c,spline({o+out*.008f+Z*(.140f-.110f*i),o+out*.024f+Z*(.150f-.110f*i),o+out*.027f+Z*(.205f-.110f*i)-Y*.004f},4),Y,.0060f,.0085f,slate,10);
            knob(c,o+out*.010f-Z*.135f,out,.027f,.017f,slate,26);
            for(int i=0;i<13;i++) { const float a=TWO_PI*i/13; addBox(c,o+out*.018f-Z*.135f+(Y*std::cos(a)+Z*std::sin(a))*.0272f,{.0070f,.0018f,.0018f},Quat::rotX(-a),pitch); }
        } else {
            // Buckle on its stalk and the arm rest, folded down.
            bar(c,spline({o+out*.006f-Z*.120f,o+out*.022f-Z*.105f+Y*.045f,o+out*.022f-Z*.085f+Y*.090f},4),out,.0040f,.0120f,pitch,8);
            const Vec3 b=o+out*.022f-Z*.074f+Y*.118f;
            boss(c,b,q*Quat::rotZ(-.30f),.0155f,.0300f,.005f,{{-.002f,-.010f},{0,-.007f},{0,.007f},{-.002f,.010f}},coal);
            boss(c,b+Vec3(0,.0300f,.0095f),Quat::rotX(HALF_PI+.30f),.0065f,.0100f,.002f,{{0,-.003f},{-.001f,.0020f}},red);
        }
    }
    const Vec3 a=hip+Vec3(.2720f,.2150f,-.1700f);
    knob(c,a-X*.030f,X,.034f,.010f,coal,30);
    pillow(c,a+Vec3(.0060f,-.0380f,.150f)-Z*.170f+Y*.034f,X,normalize(Vec3(0,.050f,1)),.0285f,.350f,.050f,.12f,5,14,12,22,[](float x,float){return .004f*(1-x*x);},[](float,float){return foam;},coal);
    knob(c,a+X*.030f,X,.0165f,.006f,slate,24);
    // The hand brake on the floor between the seat and the bench.
    const Vec3 h=k.at(-.0400f,carpet,-.0100f);
    boss(c,h,up90,.030f,.090f,.016f,{{.006f,0},{0,.022f},{-.010f,.052f},{-.014f,.056f}},slate,true,4);
    bar(c,spline({h+Vec3(0,.045f,-.045f),h+Vec3(0,.075f,.060f),h+Vec3(0,.105f,.150f)},5),Y,.0085f,.0075f,pitch,10);
    bar(c,spline({h+Vec3(0,.098f,.130f),h+Vec3(0,.118f,.190f),h+Vec3(0,.134f,.265f)},5),Y,coal,14,[](float t){const float e=.0145f+.0020f*std::sin(9*t); return std::make_pair(e,e*.92f);});
    addCyl(c,h+Vec3(0,.134f,.265f),h+Vec3(0,.137f,.277f),.0065f,zinc,14);
    disc(c,h+Vec3(0,.137f,.277f),normalize(Vec3(0,.24f,1)),.0065f,zinc,14);
}

void bench(Cab& k) {
    const Vec3 hip=k.d.cab.hip,o(.4550f,hip.y,hip.z);
    Mesh& c=k.c;
    seat(k,o,.4100f,2);
    const Vec3 p=Vec3(o.x,k.g+carpet,hip.z+.105f);
    boss(c,p,up90,.385f,.215f,.022f,{{.010f,.001f},{.010f,.010f},{0,.014f},{0,.060f},{.012f,.066f},{.012f,.076f}},stone,true,4);
    // The box under it has a flap with a finger slot.
    boss(c,p+Vec3(0,.036f,-.0f)+Z*.2152f,Quat::rotY(PI),.330f,.0175f,.004f,{{.0025f,-.001f},{.0015f,-.001f,&soot},{0,-.001f,&soot},{0,.0025f},{-.002f,.004f}},stone,true,3);
    boss(c,p+Vec3(0,.040f,.2190f),Quat::rotY(PI),.040f,.0065f,.004f,{{.001f,0},{0,.0005f},{-.001f,-.0040f,&soot}},slate);
    for(int i=0;i<3;i++) { // buckles in the gap between cushion and back
        const Vec3 b=o+Vec3(i==0?-.385f:i==1?-.030f:.030f,.008f,-.060f+.012f*i);
        boss(c,b,Quat::rotX(-.60f)*Quat::rotY(PI),.0150f,.0280f,.005f,{{-.002f,-.010f},{0,-.007f},{0,.007f},{-.002f,.010f}},coal);
        boss(c,b+rotate(Quat::rotX(-.60f),Y)*.0275f,Quat::rotX(HALF_PI-.60f),.0095f,.0065f,.002f,{{0,-.003f},{-.001f,.0020f}},red);
    }
    // The middle belt comes over the shoulder of the bench itself.
    const Vec3 U=normalize(Vec3(0,1,-.262f)),N=normalize(Vec3(0,.262f,1)),t=o+Vec3(-.330f,-.050f,-.102f)+U*.655f-N*.050f;
    boss(c,t,Quat::rotX(HALF_PI-.262f),.036f,.026f,.010f,{{.002f,-.010f},{0,.006f},{-.004f,.010f}},pitch,true,4);
    std::vector<Vec3> web={t+U*.012f-N*.002f,t+U*.010f+N*.030f};
    for(int i=0;i<=8;i++) { const float v=.93f-.105f*i; web.push_back(o+Vec3(-.330f+.004f*i,-.050f,-.102f)+U*(.665f*v)+N*(.0045f+.020f*std::exp(-sq((v-.24f)*4.4f))+.010f*std::exp(-sq((v-.24f)*2.f)))); }
    bar(c,spline(web,3),N,.0009f,.0225f,strap,6);
}

// ---- partition and load space ---------------------------------------------------------------
void partition(Cab& k) {
    // Pressed steel, bowed back behind the seats, with a big window and a guard behind it.
    for(float s:{-1.f,1.f}) quad(k.c,k.at(s*.780f,carpet-.003f,-.300f),k.at(s*.955f,carpet-.003f,-.300f),k.at(s*.955f,carpet-.003f,-.570f),k.at(s*.780f,carpet-.003f,-.570f),tread,Y); // the floor under its foot
    const float wx=.430f,h0=1.090f,h1=1.705f;
    auto press=[](float h) {
        float z=0;
        for(float a:{.640f,.775f,.910f,1.800f,1.925f,2.050f,2.175f}) z+=.011f*smooth(1-std::fabs(h-a)/.040f);
        return z;
    };
    std::vector<float> hs={carpet,h0,h1,2.30f,2.326f};
    for(float a:{.640f,.775f,.910f,1.800f,1.925f,2.050f,2.175f}) for(int i=-4;i<=4;i++) hs.push_back(a+.010f*i);
    hs=merged(merged(hs,steps(carpet,2.18f,14)),{h0,h1,2.20f,2.22f,2.24f,2.26f,2.28f,2.315f});
    auto wall=[&](float h,float back,float x)->Vec3 {
        const float X0=wallX(h)-.004f,s=signf(x),u=std::fabs(x);
        // From the side of the car it turns back, then runs straight across.
        const float x1=std::min(.895f,X0-.025f),x2=std::min(.810f,X0-.060f);
        // The columns keep to the bends, so the edge stays smooth where the car grows narrow.
        const float a=u<wx?u:u<.76f?lerpf(wx,x2-.05f,(u-wx)/(.76f-wx)):u<.81f?x2-(.81f-u):u<.895f?lerpf(x2,x1,(u-.81f)/.085f):lerpf(x1,X0,saturate((u-.895f)/.100f));
        float z=a>x1?lerpf(-.395f,-.352f,saturate((a-x1)/std::max(.001f,X0-x1))):a>x2?lerpf(wallZ,-.395f,smooth((a-x2)/std::max(.001f,x1-x2))):wallZ;
        z-=a<x2?press(h)*smooth((x2-a)/.05f)*(h>h0-.03f && h<h1+.03f?0.f:1.f):0.f;
        return k.at(s*std::min(a,X0),std::min(h,roofAt(std::min(a,X0),z)-.030f),z-back); // its top follows the roof
    };
    std::vector<float> xs={-1.f,-.96f,-.93f,-.895f,-.875f,-.855f,-.835f,-.81f,-.79f,-.775f,-.76f};
    xs=merged(xs,steps(-.76f,-wx,5));
    { std::vector<float> r=xs; for(float& x:r) x=-x; xs=merged(xs,r); }
    xs=merged(xs,steps(-wx,wx,8));
    for(int side=0;side<2;side++) for(size_t i=0;i+1<hs.size();i++) for(size_t j=0;j+1<xs.size();j++) {
        const float cx=.5f*(xs[j]+xs[j+1]),ch=.5f*(hs[i]+hs[i+1]);
        if(std::fabs(cx)<wx && ch>h0 && ch<h1) continue;
        const float back=side?.026f:0.f;
        quad(k.c,wall(hs[i],back,xs[j]),wall(hs[i],back,xs[j+1]),wall(hs[i+1],back,xs[j+1]),wall(hs[i+1],back,xs[j]),side?sheet:stone,Vec3(cx>.80f?-.8f:cx<-.80f?.8f:0,0,1)*(side?-1.f:1.f));
    }
    const Vec3 mid=k.at(0,.5f*(h0+h1),wallZ);
    const Quat q=Quat::rotY(PI);
    boss(k.c,mid,q,wx,.5f*(h1-h0),.045f,{{.026f,-.002f},{.024f,.008f},{.010f,.012f},{-.004f,.008f},{-.006f,-.030f},{.004f,-.040f},{.024f,-.034f},{.026f,-.024f}},pitch,false,6);
    for(float sx:{-1.f,1.f}) for(float sy:{-1.f,1.f}) { // the corners outside of the rounding
        const Vec3 o=mid+Vec3(sx*wx,sy*.5f*(h1-h0),.001f);
        for(int s=0;s<2;s++) quad(k.c,o-Z*(s*.028f),o-Vec3(sx*.016f,0,s*.028f),o-Vec3(sx*.016f,sy*.016f,s*.028f),o-Vec3(0,sy*.016f,s*.028f),pitch,s?Z*-1.f:Z);
    }
    patch(k.d.m.fixedGlass,1,1,Z,Vec3(.092f,.151f,.187f),[&](float u,float v){return mid+Vec3((2*u-1)*(wx-.003f),(2*v-1)*(.5f*(h1-h0)-.003f),-.014f);});
    for(int i=1;i<=6;i++) { // guard on the side of the load
        const float h=lerpf(h0,h1,i/7.f);
        addCyl(k.bright,k.at(-wx-.020f,h,wallZ-.052f),k.at(wx+.020f,h,wallZ-.052f),.0045f,zinc,10);
    }
    for(float x:{-wx-.020f,-.15f,.15f,wx+.020f}) addCyl(k.bright,k.at(x,h0-.022f,wallZ-.060f),k.at(x,h1+.022f,wallZ-.060f),.0050f,zinc,10);
    for(float x:{-.62f,.62f}) { // coat hooks
        boss(k.c,k.at(x,1.745f,wallZ),q,.014f,.022f,.006f,{{0,-.002f},{-.001f,.004f}},coal);
        bar(k.c,spline({k.at(x,1.745f,wallZ+.004f),k.at(x,1.728f,wallZ+.030f),k.at(x,1.745f,wallZ+.045f)},4),X,.0050f,.0050f,coal,8);
    }
}

void loadSpace(Cab& k) {
    Mesh& c=k.c;
    { // the front edge of the side window, black from outside, hides the end of the partition
        const auto ph=steps(1.185f,1.945f,8);
        for(size_t j=0;j+1<ph.size();j++) {
            auto P=[&](float z,float h){return k.at(-wallX(h)+.003f,h,z);};
            quad(c,P(-.322f,ph[j]),P(-.386f,ph[j]),P(-.386f,ph[j+1]),P(-.322f,ph[j+1]),soot,-X);
        }
    }
    const float za=-.400f,zb=-2.690f;
    // Bare painted steel: skin, hoops, rails.
    const float hs[]={deckH-.02f,.66f,.73f,.80f,1.0f,1.20f,1.40f,1.60f,1.80f,1.90f,2.0f,2.1f,2.18f,2.235f};
    static const float jamb[][2]={{.56f,.810f},{1.2f,.813f},{1.6f,.812f},{1.8f,.804f},{1.9f,.770f},{2.0f,.715f},{2.1f,.610f},{2.2f,.445f}};
    auto shell=[&](float z,float in) {
        std::vector<Vec3> r;
        const bool last=z<-2.72f;
        for(float h:hs) r.push_back(k.at(last?table(jamb,8,h):wallX(h,z)-.012f-in,std::min(h,roofH(z)-(last?.155f:.090f)),z));
        const float top=roofH(z)-.012f-in;
        if(last) { for(float x:{.36f,.26f,.16f}) r.push_back(k.at(x,top-.25f*x*x,z)); r.push_back(k.at(0,top,z)); }
        else {
        r.push_back(k.at(.690f,top-.030f,z)); r.push_back(k.at(.520f,top-.012f,z)); r.push_back(k.at(.26f,top-.003f,z)); r.push_back(k.at(0,top,z));
        }
        for(int i=int(r.size())-2;i>=0;i--) { Vec3 p=r[i]; p.x=-p.x; r.push_back(p); }
        return r;
    };
    loft(c,merged(steps(za,zb,14),{-1.150f,-1.360f,-2.290f,-2.45f,-2.55f,-2.65f}),-1,false,1,[&](float z){Line l; for(Vec3 p:shell(z,0)) l.push_back({p,0,&sheet}); return l;},
        [&](const Vec3& p){const float h=p.y-k.g; return std::fabs(p.x)>.8f && ((p.x<0 && p.z>-1.150f && h>1.20f && h<1.90f) || (h<.70f && p.z>-2.29f && p.z<-1.36f));});
    auto hoop=[&](std::vector<std::pair<float,float>> s) { // (z, how far in)
        std::vector<std::vector<Vec3>> rows;
        for(auto& a:s) rows.push_back(shell(a.first,a.second));
        for(size_t j=0;j+1<rows.size();j++) for(size_t i=0;i+1<rows[j].size();i++) {
            const Vec3 a=rows[j][i],b=rows[j][i+1],d=rows[j+1][i],e=rows[j+1][i+1],mid=(a+b)*.5f;
            const float dz=s[j+1].first-s[j].first,din=s[j+1].second-s[j].second;
            Vec3 in=normalize(Vec3(-mid.x*1.2f,-(mid.y-k.g-1.35f),0));
            quad(c,a,b,e,d,sheet,in*std::fabs(dz)+Z*(dz>0?-din:din));
        }
    };
    for(float z:{-1.215f,-1.640f,-2.060f,-2.470f}) hoop({{z+.050f,.0f},{z+.034f,.034f},{z+.028f,.038f},{z-.028f,.038f},{z-.034f,.034f},{z-.050f,.0f}});
    hoop({{-2.755f,.092f},{-2.695f,.052f},{-2.680f,.050f},{-2.672f,.045f},{-2.660f,.0f}});
    for(float s:{-1.f,1.f}) {
        const Vec3 in=X*-s;
        // Rail at the height of the belt line, slotted for the straps, and one under the roof.
        for(float h:{1.160f,1.945f}) {
            const float a=wallZ-.030f,b=-2.660f,half=h<1.5f?.026f:.020f;
            loft(c,merged(steps(a,b,8),{-2.45f,-2.55f}),s,false,2,[&](float z) {
                const float x=wallX(h,z)-.004f;
                auto P=[&](float inn,float dh){return k.at(s*(x-inn),h+dh,z);};
                return Line{{P(0,half+.010f),0,&sheet},{P(.040f,half),.006f},{P(.040f,-half),.006f},{P(0,-half-.010f),0}};
            });
            if(h<1.5f) for(int i=0;i<16;i++) {
                const float z=-.62f-.129f*i;
                boss(c,k.at(s*(wallX(h,z)-.0445f),h,z),doorTurn(s),.0200f,.0070f,.0065f,{{0,0},{-.0010f,.0004f}},soot,true,4);
            }
        }
        // Wheel box, a deep pressing with a step round its foot.
        const size_t box=c.idx.size();
        boss(c,k.at(s*.735f,deckH,-1.824f),up90,.180f,.425f,.060f,{{.028f,.001f},{.027f,.006f},{.004f,.010f},{-.012f,.180f},{-.022f,.205f},{-.050f,.216f}},sheet,true,6);
        for(size_t i=box;i<c.idx.size();) { // no wall towards the wheel: it would be seen from the street
            const Vec3 a=c.verts[c.idx[i]].pos,b=c.verts[c.idx[i+1]].pos,e=c.verts[c.idx[i+2]].pos;
            if(std::min({std::fabs(a.x),std::fabs(b.x),std::fabs(e.x)})>.890f && std::min({a.y,b.y,e.y})<k.g+.76f) c.idx.erase(c.idx.begin()+i,c.idx.begin()+i+3);
            else i+=3;
        }
        patch(c,24,1,X*s,soot,[&](float u,float v){const float a=PI*u,r=lerpf(.375f,.475f,v); return k.at(s*.948f,.34f+r*std::sin(a),-1.824f+r*std::cos(a));}); // dark behind the lip of the arch
        { // between the box and the wall it is closed
            // A hump that runs out to both ends in a curve.
            const float a=-2.330f,b=-1.320f,f=deckH-.004f;
            std::vector<float> zs=merged(merged(steps(a,a+.10f,8),steps(b-.10f,b,8)),{-1.824f});
            loft(c,zs,s,false,4,[&](float z) {
                const float e=std::min(z-a,b-z)/.10f,u=e>=1?1.f:std::sqrt(std::max(.01f,1-sq(1-std::max(0.f,e))));
                const float x=lerpf(.985f,.924f,u),t=f+(.803f-f)*u;
                return Line{{k.at(s*.990f,t+.004f,z),0,&sheet},{k.at(s*x,t,z),.022f*u},{k.at(s*x,f,z),0}};
            });
        }
        for(float z:{-.553f,-1.431f,-2.295f}) boss(c,k.at(s*.669f,2.304f,z),Quat::rotX(-HALF_PI),.054f,.098f,.016f,{{.008f,0},{.006f,.030f},{0,.037f}},sheet,true,4); // under the feet of the rack
        for(float z:{-1.60f,-1.824f,-2.05f}) boss(c,k.at(s*.735f,deckH+.2155f,z),up90,.095f,.020f,.012f,{{.004f,-.001f},{-.004f,.006f}},sheet,true,4);
        // A skirting where the floor meets the wall.
        for(int e=0;e<2;e++) loft(c,e?std::vector<float>{-2.735f,-2.55f,-2.330f}:std::vector<float>{-1.320f,-1.0f,-.70f,-.375f},s,false,3,[&](float z) {
            const float x=wallX(.62f,z)-.010f;
            return Line{{k.at(s*(x+.006f),.648f,z),0,&sheet},{k.at(s*(x-.012f),.640f,z),.004f},{k.at(s*(x-.034f),deckH+.002f,z),.012f},{k.at(s*(x-.060f),deckH+.0012f,z),0}};
        });
        { // the floor runs on into the corner behind the partition
            const float X0=wallX(.60f)-.004f,x1=std::min(.895f,X0-.025f),x2=.810f;
            auto front=[&](float x){return (x>x1?lerpf(-.395f,-.352f,saturate((x-x1)/(X0-x1))):x>x2?lerpf(wallZ,-.395f,smooth((x-x2)/(x1-x2))):wallZ)-.024f;};
            const auto xs=steps(.780f,.985f,14);
            for(size_t i=0;i+1<xs.size();i++) quad(c,k.at(s*xs[i],deckH,wallZ-.030f),k.at(s*xs[i+1],deckH,wallZ-.030f),k.at(s*xs[i+1],deckH,front(xs[i+1])),k.at(s*xs[i],deckH,front(xs[i])),plyB,Y);
        }
        // Boards on the lower half of the walls, between the hoops.
        struct Bay { float a,b,h; };
        for(const Bay& o:{Bay{-1.175f,-.575f,.610f},Bay{-1.600f,-1.258f,.830f},Bay{-2.020f,-1.682f,.830f},Bay{-2.430f,-2.102f,.830f},Bay{-2.650f,-2.515f,.610f}}) {
            const float zm=.5f*(o.a+o.b),hw=.5f*(o.b-o.a)-.004f,hh=.5f*(1.115f-o.h);
            plate(c,k.at(s*(wallX(.95f,zm)-.030f),o.h+hh,zm),doorTurn(s),hw,hh,.010f,{},card);
            for(float x:{-1.f,1.f}) for(float y:{-1.f,1.f}) knob(c,k.at(s*(wallX(.95f,zm)-.030f),o.h+hh+y*(hh-.022f),zm+x*(hw-.022f)),in,.0075f,.0025f,zinc,14);
        }
        if(s>0) { // the right wall is closed: two pressed fields where the window would be
            for(int i=0;i<2;i++) {
                const float z=-.72f-.265f*i,h=1.545f;
                const Quat lean=doorTurn(s)*Quat::rotX(-.125f);
                boss(c,k.at(wallX(h,z)-.0135f,h,z),lean,.105f,.270f,.040f,{{.010f,-.002f},{0,.007f},{-.006f,.008f}},sheet,true,5);
            }
            continue;
        }
        // Inside handle of the sliding door.
        const Vec3 p=k.at(s*(wallX(.95f,-.60f)-.030f),1.010f,-.560f);
        boss(c,p,doorTurn(s),.075f,.045f,.014f,{{0,0},{0,.008f},{-.004f,.012f}},coal,true,4);
        bar(c,spline({p+in*.010f+Z*.045f,p+in*.036f+Z*.030f,p+in*.040f-Z*.040f,p+in*.034f-Z*.085f},5),in,.0065f,.0130f,pitch,12);
        // Hem of the fixed window beside it.
        const auto edge=outline(k.d.m.fixedGlass,Z,Y,64,[&](Vec3 q){return q.x*s>.5f;});
        hem(c,edge,Z,Y,in,{{-.014f,.004f,&soot},{-.011f,.016f,&soot},{.006f,.020f,&soot},{.010f,.026f,&sheet},{.040f,.024f,&sheet},{.052f,.004f,&sheet}});
    }
    // Floor: phenolic boards laid lengthwise, each a little different, with recessed rings.
    const Vec3* wood[]={&plyA,&plyB,&plyC,&plyA,&plyC,&plyB,&plyC,&plyA,&plyB,&plyA,&plyC,&plyB};
    const int B=10;
    const float half=.950f,bw=2*half/B;
    for(int i=0;i<B;i++) {
        const float x0=-half+bw*i,x1=x0+bw,cut=-1.30f-.62f*float((i*7)%5)/5.f;
        const bool arch=std::fabs(.5f*(x0+x1))>.57f; // these end at the wheel boxes
        for(int part=0;part<2;part++) {
            const float z0=part?(arch?-2.262f:cut-.0012f):wallZ-.02f,z1=part?-2.775f:arch?-1.386f:cut+.0012f;
            loft(c,{z0,z1},1,false,2,[&](float z) {
                auto P=[&](float x,float h){return k.at(x,h,z);};
                const float w=.0006f*std::sin(z*9+i);
                return Line{{P(x0+.0008f,deckH-.006f),0,wood[(i+part*5)%12]},{P(x0+.0022f+w,deckH),0},{P(x1-.0022f+w,deckH),0},{P(x1-.0008f,deckH-.006f),0}};
            });
        }
    }
    patch(c,1,1,Y,soot,[&](float u,float v){return k.at((2*u-1)*.575f,deckH-.0055f,lerpf(wallZ-.02f,-2.785f,v));});
    for(float s:{-1.f,1.f}) for(int e=0;e<2;e++) patch(c,1,1,Y,soot,[&](float u,float v){return k.at(s*lerpf(.575f,e?.940f:.962f,u),deckH-.0055f,e?lerpf(-2.262f,-2.735f,v):lerpf(wallZ-.02f,-1.386f,v));});
    for(float s:{-1.f,1.f}) for(float z:{-.760f,-1.290f,-2.420f}) {
        const Vec3 p=k.at(s*(z<-1.2f && z>-2.3f?.500f:.800f),deckH+.0008f,z);
        boss(c,p,up90,.034f,.034f,.034f,{{.004f,0},{.002f,.0020f},{-.004f,.0016f},{-.007f,.0002f,&soot}},zinc,true,7);
        sweepArc(p+Y*.0050f,normalize(Vec3(0,1,.22f)),X,normalize(Vec3(0,-.22f,1)),.0195f,0,TWO_PI,28,.0034f,.0034f,zinc,k.bright);
    }
    // Threshold of the rear doors: ribbed aluminium.
    boss(c,k.at(0,deckH-.001f,-2.745f),up90,.840f,.045f,.004f,{{0,-.03f},{0,.003f},{-.002f,.0045f}},zinc,true,2);
    for(int i=0;i<5;i++) addBox(c,k.at(0,deckH+.0050f,-2.780f+.017f*i),{.820f,.0016f,.0028f},flat,aluminium);
    // Two lamps between the hoops.
    for(float z:{-.95f,-2.27f}) {
        boss(c,k.at(0,roofH(z)-.013f,z),Quat::rotX(-HALF_PI),.085f,.030f,.010f,{{0,-.004f},{0,.012f},{-.003f,.015f}},dove,false,4);
        boss(k.b,k.at(0,roofH(z)-.024f,z),Quat::rotX(-HALF_PI),.080f,.026f,.008f,{{0,-.002f},{-.004f,.0045f}},Vec3(.45f,.45f,.43f),true,4);
    }
}

void rearDoors(Cab& k) {
    // Lining of the two rear doors. It belongs to the doors and goes with them.
    Mesh& w=k.d.m.panel[PanelTrunk];
    const size_t v0=w.verts.size(),i0=w.idx.size();
    static const float t[][2]={{.48f,-2.852f},{.70f,-2.860f},{.90f,-2.867f},{1.1f,-2.867f},{1.3f,-2.856f},{1.6f,-2.835f},{1.9f,-2.804f},{2.1f,-2.780f},{2.2f,-2.762f},{2.25f,-2.748f}};
    auto in=[&](float x,float h,float lift){
        const float w=1-3.9f*sq(std::max(0.f,h-1.95f)); // the shoulders of the opening
        return k.at(x*w,h,table(t,10,h)+.040f+.050f*std::pow(std::fabs(x)/.80f,4.f)+lift);
    };
    for(float s:{-1.f,1.f}) {
        const auto hs=std::vector<float>{.520f,.560f,.640f,.655f,1.050f,1.065f,1.215f,1.40f,1.60f,1.80f,1.925f,2.02f,2.12f,2.20f,2.235f};
        const auto xs=std::vector<float>{.008f,.045f,.070f,.082f,.20f,.35f,.50f,.62f,.715f,.727f,.770f,.800f,.812f,.818f};
        auto lift=[&](float x,float h){ // a flange round the edge, a pressed field low down
            float z=0;
            if(x>.075f && x<.722f && h>.648f && h<1.058f) z-=.014f;
            if(x<.02f || h<.57f) z-=.022f;
            if(x>.815f && h<1.95f) z+=.050f;
            if(h>1.95f) z+=.010f;
            return z;
        };
        for(size_t i=0;i+1<xs.size();i++) for(size_t j=0;j+1<hs.size();j++) {
            const float cx=.5f*(xs[i]+xs[i+1]),ch=.5f*(hs[j]+hs[j+1]);
            if(cx>.070f && cx<.770f && ch>1.215f && ch<1.925f) continue;
            auto P=[&](size_t a,size_t b){return in(s*xs[a],hs[b],lift(xs[a],hs[b]));};
            quad(w,P(i,j),P(i+1,j),P(i+1,j+1),P(i,j+1),sheet,Z);
        }
        hem(w,outline(k.d.m.glass[GlassRear],X,Y,72,[&](Vec3 p){return p.x*s>.02f;}),X,Y,Z,{{-.014f,.004f,&soot},{-.011f,.018f,&soot},{.004f,.022f,&soot},{.009f,.040f,&sheet},{.034f,.040f,&sheet},{.044f,.020f,&sheet},{.074f,.012f,&sheet}});
        { // the post between the panes as it is seen from the street, a black edge printed on the glass
            const auto ph=steps(1.195f,1.965f,8);
            for(size_t j=0;j+1<ph.size();j++) {
                auto P=[&](float x,float h){return k.at(s*x,h,table(t,10,h)+.012f);};
                quad(w,P(.004f,ph[j]),P(.074f,ph[j]),P(.074f,ph[j+1]),P(.004f,ph[j+1]),soot,-Z);
            }
        }
        // Board in the pressed field, rod of the lock, latches.
        { // a board in the pressed field, bent like the door
            const auto bx=steps(.092f,.708f,12);
            for(size_t i=0;i+1<bx.size();i++) quad(w,in(s*bx[i],.662f,-.006f),in(s*bx[i+1],.662f,-.006f),in(s*bx[i+1],1.044f,-.006f),in(s*bx[i],1.044f,-.006f),card,Z);
        }
        for(float x:{.115f,.685f}) for(float h:{.675f,1.030f}) knob(w,in(s*x,h,-.004f),Z,.0075f,.0028f,zinc,12);
    }
    addCyl(w,in(.038f,.600f,.012f),in(.038f,1.180f,.012f),.0055f,zinc,12);
    addCyl(w,in(.038f,1.180f,.012f),in(.038f,2.200f,.012f),.0055f,zinc,12);
    for(float h:{.640f,1.120f,1.700f,2.170f}) boss(w,in(.038f,h,.0f),Quat::rotY(PI),.017f,.022f,.004f,{{0,-.004f},{0,.016f},{-.003f,.020f}},coal);
    boss(w,in(.115f,1.135f,.0f),Quat::rotY(PI),.060f,.024f,.012f,{{0,-.002f},{0,.010f},{-.004f,.014f}},coal,true,4);
    bar(w,spline({in(.080f,1.135f,.014f),in(.100f,1.135f,.036f),in(.165f,1.130f,.036f)},5),Z,.0060f,.0120f,pitch,12);
    { // the seal between them. It leans with the doors, a straight one came out through the sheet near the roof
        const auto sh=steps(.545f,2.215f,16);
        const float sx[]={-.017f,-.017f,-.011f,.011f,.017f,.017f},sz[]={-.012f,.008f,.016f,.016f,.008f,-.012f};
        for(size_t j=0;j+1<sh.size();j++) for(int i=0;i<5;i++) {
            auto P=[&](int a,float h){return in(sx[a],h,sz[a]);};
            quad(w,P(i,sh[j]),P(i+1,sh[j]),P(i+1,sh[j+1]),P(i,sh[j+1]),soot,i<1?-X:i<2?normalize(Z-X):i<3?Z:i<4?normalize(Z+X):X);
        }
        const auto dh=steps(.500f,2.250f,16); // dark behind the crack, for the street
        for(size_t j=0;j+1<dh.size();j++) quad(w,in(-.045f,dh[j],-.022f),in(.045f,dh[j],-.022f),in(.045f,dh[j+1],-.022f),in(-.045f,dh[j+1],-.022f),soot,-Z);
        for(float h:{.545f,2.215f}) for(int i=1;i<4;i++) quad(w,in(sx[0],h,sz[0]),in(sx[i],h,sz[i]),in(sx[i+1],h,sz[i+1]),in(sx[5],h,sz[5]),soot,h<1?-Y:Y);
    }
    weld(w,v0,i0);
    for(size_t i=v0;i<w.verts.size();i++) {
        auto& v=w.verts[i];
        v.uv[0]=-float(lengthSq(v.col-zinc)<1e-9f?Cover::Brushed:Cover::Polymer);
    }
}
// Half of the faces of the left mirror glass looked forward, so one saw the street through it, and
// the light on both was in patches. All face the driver now, a little domed, the lower pane more.
void mirrors(Design& d) {
    for(int i:{PanelMirrorL,PanelMirrorR}) {
        Mesh& m=d.m.panel[i];
        const float s=i==PanelMirrorL?-1.f:1.f;
        auto glass=[&](uint32_t v){const Vec3 c=m.verts[v].col; return c.z>.5f && c.x<.5f;};
        for(size_t t=0;t+2<m.idx.size();t+=3) {
            if(!glass(m.idx[t])) continue;
            const Vec3 a=m.verts[m.idx[t]].pos,n=normalizeSafe(cross(m.verts[m.idx[t+1]].pos-a,m.verts[m.idx[t+2]].pos-a),Y);
            if(n.z>.5f) std::swap(m.idx[t+1],m.idx[t+2]);
        }
        const Vec3 aim=s<0?Vec3(.38f,-.03f,-.93f):Vec3(-.51f,-.025f,-.86f);
        for(auto& v:m.verts) if(v.col.z>.5f && v.col.x<.5f) {
            const float h=v.pos.y-d.g;
            const bool low=h<1.292f;
            v.nrm=normalize(aim+Vec3((v.pos.x-s*1.110f)*(low?3.f:1.2f),(h-(low?1.250f:1.395f))*(low?4.f:1.6f),0));
        }
    }
}
// The model has nothing between the trim of the front wheel arch and the edge of the front door:
// one saw the sky there. The black band of the doors goes on behind the trim.
void archGap(Design& d) {
    static const float t[][3]={{.445f,.975f,.915f},{.480f,.986f,.918f},{.511f,.999f,.925f},{.543f,1.014f,.938f},{.573f,1.031f,.950f},{.603f,1.051f,.965f},{.630f,1.074f,.977f},{.656f,1.099f,.990f},{.676f,1.120f,1.000f},{.700f,1.120f,1.005f}};
    Mesh& m=d.m.shell;
    const size_t v0=m.verts.size();
    for(float s:{-1.f,1.f}) for(size_t j=0;j+1<sizeof t/sizeof *t;j++) {
        auto P=[&](size_t a,int i){return Vec3(s*.979f,d.g+t[a][0],t[a][i]);};
        quad(m,P(j,1),P(j,2),P(j+1,2),P(j+1,1),Vec3(.032f,.036f,.042f),X*s);
    }
    for(size_t i=v0;i<m.verts.size();i++) { m.verts[i].nrm=X*(m.verts[i].pos.x<0?-1.f:1.f); m.verts[i].uv[0]=-4.f; }
}
} // namespace vanCab

template<> struct OwnCabin<CarKind::Van> {
    static constexpr Own kind = Own::Whole;
    static void build(Design& d) {
        using namespace vanCab;
        auto& m=d.m;
        Cab k{d,m.cabin,m.glow,m.metal,d.g};
        const size_t cv=m.cabin.verts.size(),ci=m.cabin.idx.size();
        steering(m.steering);
        dashSides(k);
        instruments(k);
        column(k);
        stack(k);
        floorAndSides(k);
        pillars(k);
        driverSeat(k);
        bench(k);
        partition(k);
        loadSpace(k);
        rearDoors(k);
        for(float s:{-1.f,1.f}) doorSide(k,s);
        weld(m.cabin,cv,ci);
        weld(m.steering,0,0);
        weld(m.lever,0,0);
        auto paint=[&](Vec3 c,Cover to){m.live.covers.push_back({c,int(to)});};
        paint(tweed,Cover::Cloth); paint(blue,Cover::Plaid); paint(foam,Cover::Cloth); paint(welt,Cover::Hide); paint(strap,Cover::Cloth);
        paint(lining,Cover::Hide); paint(sheet,Cover::Lacquer); // Suede is blotchy on a pale roof
        paint(plyA,Cover::Walnut); paint(plyB,Cover::Walnut); paint(plyC,Cover::Walnut);
        paint(zinc,Cover::Brushed); paint(lens,Cover::Lacquer);
    }
    static void body(Design& d) { vanCab::mirrors(d); if(d.close) vanCab::archGap(d); }
};
