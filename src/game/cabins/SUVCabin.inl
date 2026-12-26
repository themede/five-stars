// SUV: the cabin, after a Land Rover Series III station wagon of the seventies.
// Model assets/cars/trail.glb.
//
// A plain working car: painted sheet metal with folded edges, bare aluminium doors held by
// rivets, square vinyl pads on tin boxes, rubber on the floor. The pillars, the rails over the
// windows and the windscreen frame come out of the source (tools/vehicles/cabins/trail.mjs),
// everything else is made here. Painted metal goes to the shell, so it takes the colour of the car.
//
// Heights below are metres over the road, x to the right, z forward.
namespace suvCab {
using dialPrint::stroke;
using dialPrint::dialNumber;
const Vec3 enamel(1,1,1), marker(.9f,.05f,.9f);
const Vec3 alloy(.56f,.58f,.60f), alloyDull(.40f,.415f,.43f), steel(.30f,.31f,.33f);
const Vec3 vinyl(.040f,.038f,.037f), pleat(.047f,.044f,.042f), piping(.016f,.016f,.017f);
const Vec3 crash(.026f,.026f,.028f), plastic(.020f,.021f,.023f), mat(.034f,.035f,.037f);
const Vec3 lining(.62f,.61f,.56f), webbing(.030f,.031f,.034f);
const Vec3 dialInk(.004f,.005f,.006f), cream(.88f,.86f,.74f), orange(1.f,.20f,.02f), redline(.95f,.05f,.02f);
const Vec3 bakelite(.013f,.013f,.014f), redKnob(.55f,.018f,.012f), yellowKnob(.80f,.47f,.025f);

// ---- tools of a tinsmith --------------------------------------------------------------------
struct Vec2 {float x,y;};
// A profile of (radius, height) turned round an axis. Going up the outside is `outward`; every
// step has its own edge, so a turned part keeps its shoulders.
void lathe(Mesh& m,Vec3 o,Vec3 axis,std::initializer_list<Vec2> profile,Vec3 col,int seg=20,bool smoothSkin=false) {
    axis=normalize(axis);
    const Vec3 u=normalizeSafe(cross(axis,std::fabs(axis.y)<.9f?Y:X),X),v=cross(axis,u);
    const Vec2* p=profile.begin();
    const int n=int(profile.size());
    auto at=[&](int i,int j){const float a=TWO_PI*j/seg;return o+axis*p[i].y+(u*std::cos(a)+v*std::sin(a))*p[i].x;};
    uint32_t shared=uint32_t(m.verts.size());
    auto ring=[&](int i){for(int j=0;j<seg;++j){SimpleVertex w{};w.pos=at(i,j);w.col=col;m.verts.push_back(w);}};
    if(smoothSkin) for(int i=0;i<n;++i) ring(i);
    for(int i=0;i+1<n;++i) {
        uint32_t a=shared+uint32_t(i*seg),b=a+uint32_t(seg);
        if(!smoothSkin) {a=uint32_t(m.verts.size());b=a+uint32_t(seg);ring(i);ring(i+1);}
        const float dr=p[i+1].x-p[i].x,dh=p[i+1].y-p[i].y;
        for(int j=0;j<seg;++j) {
            const int k=(j+1)%seg;
            const float t=TWO_PI*(j+.5f)/seg;
            const Vec3 out=(u*std::cos(t)+v*std::sin(t))*dh-axis*dr;
            emitTri(m,a+j,a+k,b+k,out);
            emitTri(m,a+j,b+k,b+j,out);
        }
    }
}
void stud(Mesh& m,Vec3 a,Vec3 b,float r,Vec3 col,int seg=16) {
    const float h=length(b-a),c=std::min(r*.22f,h*.3f);
    lathe(m,a,b-a,{{0,0},{r,0},{r,h-c},{r-c,h},{0,h}},col,seg);
}
void rivet(Mesh& m,Vec3 p,Vec3 n,float r=.0046f,Vec3 col=alloy) {
    lathe(m,p,n,{{r,0},{r*.74f,r*.42f},{0,r*.58f}},col,8,true);
}
void rivets(Mesh& m,Vec3 a,Vec3 b,int count,Vec3 n,float r=.0046f,Vec3 col=alloy) {
    for(int i=0;i<count;++i) rivet(m,lerp(a,b,count>1?float(i)/(count-1):.5f),n,r,col);
}
void bolt(Mesh& m,Vec3 p,Vec3 n,float r=.0075f,Vec3 col=steel) {
    lathe(m,p,n,{{r*1.55f,0},{r*1.55f,r*.22f},{0,r*.22f}},col,14);
    lathe(m,p+normalize(n)*(r*.22f),n,{{r,0},{r,r*.70f},{r*.8f,r*.86f},{0,r*.86f}},col,6);
}
// A slotted screw with a dished head.
void screw(Mesh& m,Vec3 p,Vec3 n,float r=.0050f,Vec3 col=alloy) {
    lathe(m,p,n,{{r,0},{r*.72f,r*.36f},{0,r*.44f}},col,10,true);
}

// A tube through given points, turned without a twist. An oval one keeps its wide side square to `flatTo`.
void tube(Mesh& m,const std::vector<Vec3>& path,float r,Vec3 col,int seg=10,float ry=0,Vec3 flatTo=Y,bool closed=false) {
    const int n=int(path.size());
    if(n<2) return;
    if(ry<=0) ry=r;
    const uint32_t base=uint32_t(m.verts.size());
    Vec3 side;
    std::vector<Vec3> along(n);
    for(int i=0;i<n;++i) {
        const Vec3 a=path[closed?(i+n-1)%n:std::max(0,i-1)],b=path[closed?(i+1)%n:std::min(n-1,i+1)];
        along[i]=normalizeSafe(b-a,Z);
        side=i?normalizeSafe(side-along[i]*dot(side,along[i]),X):normalizeSafe(cross(flatTo,along[i]),std::fabs(along[i].x)<.8f?X:Z);
        if(!i) side=normalizeSafe(side-along[i]*dot(side,along[i]),X);
        const Vec3 up=cross(along[i],side);
        // Keep the wall as thick in a bend as on the straight.
        for(int j=0;j<seg;++j) {
            const float t=TWO_PI*j/seg;
            SimpleVertex w{};
            w.pos=path[i]+side*(r*std::cos(t))+up*(ry*std::sin(t));
            w.col=col;
            m.verts.push_back(w);
        }
    }
    for(int i=0;i+(closed?0:1)<n;++i) for(int j=0;j<seg;++j) {
        const int e=(i+1)%n,k=(j+1)%seg;
        const uint32_t a=base+uint32_t(i*seg),b=base+uint32_t(e*seg);
        const Vec3 out=(m.verts[a+j].pos+m.verts[b+k].pos)*.5f-(path[i]+path[e])*.5f;
        emitTri(m,a+j,a+k,b+k,out);
        emitTri(m,a+j,b+k,b+j,out);
    }
    if(!closed) for(int e:{0,n-1}) {
        const uint32_t c=uint32_t(m.verts.size());
        const Vec3 out=along[e]*(e?1.f:-1.f);
        SimpleVertex w{};w.col=col;
        w.pos=path[e];m.verts.push_back(w);
        for(int j=0;j<seg;++j){w.pos=m.verts[base+uint32_t(e*seg+j)].pos;m.verts.push_back(w);}
        for(int j=0;j<seg;++j) emitTri(m,c,c+1+uint32_t(j),c+1+uint32_t((j+1)%seg),out);
    }
}
// The same corners, bent with a radius instead of cut.
std::vector<Vec3> bent(const std::vector<Vec3>& p,float r,int steps=5,bool closed=false) {
    std::vector<Vec3> out;
    const int n=int(p.size());
    for(int i=0;i<n;++i) {
        if(!closed && (i==0||i==n-1)) {out.push_back(p[i]);continue;}
        const Vec3 a=p[(i+n-1)%n]-p[i],b=p[(i+1)%n]-p[i];
        const float la=length(a),lb=length(b),k=std::min(r,.48f*std::min(la,lb));
        const Vec3 s=p[i]+a*(k/la),e=p[i]+b*(k/lb);
        for(int j=0;j<=steps;++j) {const float t=float(j)/steps;out.push_back(lerp(lerp(s,p[i],t),lerp(p[i],e,t),t));}
    }
    return out;
}

// Upholstery: a box with deep round edges in one smooth skin. `shape` gets the place on the
// box (-1..1 each way) and gives what to add to it, in metres of the pad.
struct Cells {int x,y,z,hidden=-1;};     // hidden: axis*2+(side is +), a face behind a board
template<class F> void pillow(Mesh& m,Vec3 c,Vec3 h,float r,Quat q,Vec3 col,Cells cells,F shape) {
    constexpr int edge=3;
    r=std::min(r,.98f*std::min(h.x,std::min(h.y,h.z)));
    const float half[3]={h.x,h.y,h.z};
    const int inner[3]={cells.x,cells.y,cells.z},count[3]={cells.x+2*edge,cells.y+2*edge,cells.z+2*edge};
    auto line=[&](int axis,int i) {
        const float core=half[axis]-r;
        if(i<edge) return -core-r*std::tan((edge-i)*(PI*.25f)/edge);
        if(i>count[axis]-edge) return core+r*std::tan((i-count[axis]+edge)*(PI*.25f)/edge);
        return lerpf(-core,core,float(i-edge)/inner[axis]);
    };
    std::unordered_map<uint64_t,uint32_t> known;
    auto vertex=[&](int i,int j,int k) {
        const uint64_t key=uint64_t(i)|uint64_t(j)<<20|uint64_t(k)<<40;
        const auto it=known.find(key);
        if(it!=known.end()) return it->second;
        Vec3 p(line(0,i),line(1,j),line(2,k));
        const Vec3 t(clampf(p.x,r-h.x,h.x-r),clampf(p.y,r-h.y,h.y-r),clampf(p.z,r-h.z,h.z-r));
        const Vec3 unit(p.x/h.x,p.y/h.y,p.z/h.z);
        p=t+normalizeSafe(p-t,Y)*r;
        SimpleVertex w{};
        w.pos=c+rotate(q,p+shape(unit));w.col=col;
        const uint32_t id=uint32_t(m.verts.size());
        m.verts.push_back(w);
        known.emplace(key,id);
        return id;
    };
    for(int a=0;a<3;++a) for(int s=0;s<2;++s) {
        if(a*2+s==cells.hidden) continue;
        const int b=(a+1)%3,d=(a+2)%3;
        const Vec3 out=rotate(q,(a==0?X:a==1?Y:Z)*(s?1.f:-1.f));
        for(int i=0;i<count[b];++i) for(int j=0;j<count[d];++j) {
            auto id=[&](int di,int dj){int v[3];v[a]=s?count[a]:0;v[b]=i+di;v[d]=j+dj;return vertex(v[0],v[1],v[2]);};
            const uint32_t p0=id(0,0),p1=id(1,0),p2=id(1,1),p3=id(0,1);
            emitTri(m,p0,p1,p2,out);
            emitTri(m,p0,p2,p3,out);
        }
    }
}
// The welt round a pad: the seam of the face looking along +axis2 (0 x, 1 y, 2 z).
void welt(Mesh& m,Vec3 c,Vec3 h,float r,Quat q,int axis,float s,float thick,Vec3 col=piping) {
    const int b=(axis+1)%3,d=(axis+2)%3;
    const float half[3]={h.x,h.y,h.z},k=r*(1-.7071f);
    std::vector<Vec3> path;
    for(int i=0;i<4;++i) for(int j=0;j<=6;++j) {
        const float a=(i+j/6.f)*HALF_PI,ca=std::cos(a),sa=std::sin(a);
        float v[3];
        v[axis]=s*(half[axis]-k);
        v[b]=(i==0||i==3?1.f:-1.f)*(half[b]-r)+ca*(r-k);
        v[d]=(i<2?1.f:-1.f)*(half[d]-r)+sa*(r-k);
        path.push_back(c+rotate(q,Vec3(v[0],v[1],v[2])));
    }
    const Vec3 n=rotate(q,axis==0?X:axis==1?Y:Z);
    tube(m,path,thick,col,6,0,n,true);
}

// A stuffed roll: oval, along x, closed with round ends.
void bolster(Mesh& m,Vec3 a,Vec3 b,float rz,float ry,Vec3 col) {
    constexpr int seg=18,cap=5;
    const float bow=std::min(rz,ry)*.8f;
    const uint32_t base=uint32_t(m.verts.size());
    for(int i=0;i<2*cap;++i) {
        const float t=HALF_PI*(i<cap?float(i)/(cap-1):float(2*cap-1-i)/(cap-1));
        const float k=std::max(.02f,std::sin(t)),off=bow*(1-std::cos(t));
        const Vec3 o=i<cap?a+X*off:b-X*off;
        for(int j=0;j<seg;++j) {
            const float w=TWO_PI*j/seg;
            SimpleVertex v{};
            v.pos=o+Vec3(0,ry*k*std::sin(w),rz*k*std::cos(w));v.col=col;
            m.verts.push_back(v);
        }
    }
    for(int i=0;i+1<2*cap;++i) for(int j=0;j<seg;++j) {
        const uint32_t p=base+uint32_t(i*seg),q=p+seg,k=uint32_t((j+1)%seg);
        const Vec3 out=(m.verts[p+j].pos+m.verts[q+k].pos)*.5f-lerp(a,b,.5f),n(i+1<cap?-1.f:i>=cap?1.f:0.f,out.y*40,out.z*40);
        emitTri(m,p+j,p+k,q+k,n);
        emitTri(m,p+j,q+k,q+j,n);
    }
}

struct Room {
    Design& d;
    CarBody::CityModel& m;
    Mesh &paint,&c,&trim,&glow;
    const float g;
    const VehicleCabinLocal& cab;
    explicit Room(Design& design):d(design),m(design.m),paint(m.shell),c(m.cabin),trim(m.metal),glow(m.glow),g(design.g),cab(design.cab) {}
    Vec3 at(float x,float y,float z) const {return Vec3(x,g+y,z);}

    void lining();
    void bulkhead();
    void floors();
    void shelf();
    void binnacle();
    void auxiliary();
    void column();
    void rim();
    void pedals();
    void seatBox();
    void frontSeat(float x,float half);
    void secondRow();
    void benches();
    void levers();
    void door(Mesh& skin,Mesh& soft,float side,float z0,float z1,bool front);
    void tailDoor();
    void roofInside();
    void posts();
    void exhaust();
    void build();
};

// Pieces of the source come in with the cabin; painted ones belong to the shell.
void Room::lining() {
    std::vector<uint32_t> moved(c.verts.size(),~0u);
    size_t kept=0;
    for(size_t i=0;i<c.idx.size();i+=3) {
        const bool body=lengthSq(c.verts[c.idx[i]].col-marker)<1e-4f;
        for(int k=0;k<3;++k) {
            const uint32_t v=c.idx[i+k];
            if(!body) {c.idx[kept++]=v;continue;}
            if(moved[v]==~0u) {
                moved[v]=uint32_t(paint.verts.size());
                SimpleVertex w=c.verts[v];
                w.col=enamel;
                paint.verts.push_back(w);
            }
            paint.idx.push_back(moved[v]);
        }
    }
    c.idx.resize(kept);
    // Nothing points at them any more; a colour of the cabin keeps them out of the way.
    for(size_t i=0;i<moved.size();++i) if(moved[i]!=~0u) c.verts[i].col=plastic;
}

// The painted wall between the engine and the feet, with the two fresh-air flaps under the glass.
void Room::bulkhead() {
    const float zTop=.598f,zLow=.632f;
    auto wall=[&](float x0,float x1,float y0,float y1,float z) {
        patch(paint,6,3,-Z,enamel,[&](float u,float v){return at(lerpf(x0,x1,u),lerpf(y0,y1,v),z);});
    };
    // Vent band: metal round two openings.
    const float vx0=.085f,vx1=.715f,vy0=1.158f,vy1=1.226f;
    wall(-.90f,.90f,1.10f,vy0,zTop);
    wall(-.90f,.90f,vy1,1.262f,zTop);
    patch(paint,6,5,-Y-Z,enamel,[&](float u,float v) {
        const float a=v*HALF_PI;
        return at(lerpf(-.90f,.90f,u),1.262f+.022f*std::sin(a),zTop-.052f*(1-std::cos(a)));
    });
    wall(-vx0,vx0,vy0,vy1,zTop);
    pad(paint,at(0,1.270f,.5645f),{.880f,.0280f,.0365f},.008f,enamel);
    pad(paint,at(0,1.226f,.582f),{.058f,.0450f,.0200f},.007f,enamel);
    for(float s:{-1.f,1.f}) {
        pad(paint,at(s*.820f,1.226f,.582f),{.072f,.0450f,.0200f},.007f,enamel);
        for(float x:{0.f,.820f}) for(float e:{-1.f,1.f}) if(s>0||x>0) bolt(trim,at(s*x+e*.034f,1.208f,.5620f),-Z,.0062f);
        for(int i=0;i<4;++i) screw(paint,at(s*(.16f+.17f*i),1.266f,.5280f),-Z,.0050f,alloyDull);
    }
    for(float s:{-1.f,1.f}) {
        wall(s*vx1,s*.90f,vy0,vy1,zTop);
        const float x0=s*vx0,x1=s*vx1,cx=.5f*(x0+x1),cy=.5f*(vy0+vy1),hx=.5f*(vx1-vx0),hy=.5f*(vy1-vy0);
        // The return of the opening, the seal on it, the flap a finger's width open behind the gauze.
        for(float e:{-1.f,1.f}) {
            patch(c,4,2,Y*-e,shadow,[&](float u,float v){return at(lerpf(x0,x1,u),cy+e*hy,lerpf(zTop,.630f,v));});
            patch(c,2,2,X*-e,shadow,[&](float u,float v){return at(cx+e*hx,lerpf(vy0,vy1,u),lerpf(zTop,.630f,v));});
        }
        patch(paint,12,4,-Z,enamel,[&](float u,float v) {
            return at(lerpf(x0,x1,u),lerpf(vy0,vy1,v),.627f-.010f*std::sin(PI*v)*sq(std::sin(PI*3*u)));
        });
        tube(c,bent({at(cx-hx,vy0,zTop-.002f),at(cx+hx,vy0,zTop-.002f),at(cx+hx,vy1,zTop-.002f),at(cx-hx,vy1,zTop-.002f)},.016f,5,true),
             .0052f,rubber,8,0,Z,true);
        for(int i=1;i<52;++i) addBox(c,at(cx-hx+2*hx*i/52.f,cy,zTop+.009f),{.0008f,hy,.0007f},flat,steel);
        for(int i=1;i<6;++i) addBox(c,at(cx,vy0+2*hy*i/6.f,zTop+.0098f),{hx,.0008f,.0007f},flat,steel);
        rivets(paint,at(cx-hx+.03f,vy1+.017f,zTop),at(cx+hx-.03f,vy1+.017f,zTop),9,-Z,.0040f,enamel);
        // The lever of the flap: a quadrant with a notched slot and a black knob.
        const float lx=s*.300f;
        pad(paint,at(lx,1.140f,zTop-.004f),{.030f,.013f,.005f},.004f,enamel);
        addBox(c,at(lx,1.140f,zTop-.0094f),{.021f,.0034f,.0006f},flat,shadow);
        for(float e:{-1.f,1.f}) screw(trim,at(lx+e*.025f,1.140f,zTop-.009f),-Z,.0036f);
        tube(trim,bent({at(lx+s*.006f,1.140f,zTop-.006f),at(lx+s*.006f,1.146f,zTop-.036f),at(lx+s*.006f,1.158f,zTop-.056f)},.012f),.0040f,alloy,8);
        lathe(c,at(lx+s*.006f,1.156f,zTop-.053f),Vec3(0,.55f,-.83f),{{0,0},{.0055f,0},{.0105f,.006f},{.0115f,.013f},{.0085f,.020f},{0,.022f}},bakelite,16,true);
    }

    // Footwells: an upright panel, the slope to the floor, two pressed ribs in each.
    for(float s:{-1.f,1.f}) {
        const float x0=s*.150f,x1=s*.895f;
        wall(std::min(x0,x1),std::max(x0,x1),.735f,1.10f,zLow);
        patch(paint,6,4,Y-Z,enamel,[&](float u,float v) {
            const float t=v*v*(3-2*v);
            return at(lerpf(x0,x1,u),lerpf(.735f,.596f,v),lerpf(zLow,.552f,lerpf(v,t,.35f)));
        });
        patch(paint,3,4,X*-s,enamel,[&](float u,float v) {      // cheek of the slope, towards the gearbox
            const float t=v*v*(3-2*v);
            return at(x0,lerpf(.735f,.596f,v),lerpf(lerpf(zLow,.552f,lerpf(v,t,.35f)),.634f,u));
        });
        patch(paint,6,2,-Y,enamel,[&](float u,float v){return at(lerpf(x0,x1,u),1.10f,lerpf(zTop,zLow,v));});
        for(float y:{.800f,.880f}) if(s>0) tube(paint,{at(.235f,y,zLow+.001f),at(.80f,y,zLow+.001f)},.013f,enamel,8,.0055f,Z);
        for(int i=0;i<3;++i) {
            const float x=s*(.300f+.215f*i);
            tube(paint,{at(x,.710f,.622f),at(x,.622f,.572f)},.012f,enamel,8,.0055f,X);
        }
        rivets(paint,at(s*.185f,.912f+.03f,zLow),at(s*.86f,.912f+.03f,zLow),12,-Z,.0042f,enamel);
        // Side of the footwell. The door closes against the rubber on its edge.
        patch(paint,4,8,X*-s,enamel,[&](float u,float v){return at(s*.880f,lerpf(.590f,1.282f,v),lerpf(.500f,.640f,u));});
        patch(paint,2,8,-Z,enamel,[&](float u,float v){return at(s*lerpf(.880f,.915f,u),lerpf(.590f,1.230f,v),.500f+.004f*u);});
        tube(c,{at(s*.886f,.610f,.497f),at(s*.886f,1.215f,.497f)},.0075f,rubber,8);
        rivets(paint,at(s*.880f,.66f,.527f),at(s*.880f,1.16f,.527f),7,X*-s,.0042f,enamel);
        pad(paint,at(s*.877f,.79f,.580f),{.004f,.052f,.030f},.003f,enamel);    // cover of the door pillar's socket
        for(float a:{-1.f,1.f}) for(float b:{-1.f,1.f}) screw(paint,at(s*.873f,.79f+a*.043f,.580f+b*.022f),X*-s,.0036f,alloyDull);
    }
    // Closing plate over the gearbox, bolted on.
    wall(-.165f,.165f,.590f,.745f,zLow-.001f);
    pad(paint,at(0,.915f,.622f),{.158f,.195f,.026f},.012f,enamel);
    for(float s:{-1.f,1.f}) for(int i=0;i<4;++i) bolt(paint,at(s*.143f,.775f+.088f*i,.5962f),-Z,.0056f,alloyDull);
    // A plate with the numbers of the car, too small to read.
    pad(trim,at(0,.868f,.5950f),{.046f,.0280f,.0014f},.001f,alloy);
    for(float a:{-1.f,1.f}) for(float b:{-1.f,1.f}) rivet(trim,at(a*.041f,.868f+b*.0230f,.5938f),-Z,.0026f,steel);
    for(int i=0;i<4;++i) addBox(c,at(-.006f+.004f*(i%2),.8820f-.0095f*i,.5934f),{.026f+.003f*(i%3),.0012f,.0002f},flat,steel);
    // Fuse box and the loom along the driver's side, a flasher can beside it.
    pad(c,at(-.720f,1.000f,.606f),{.058f,.036f,.022f},.008f,bakelite);
    pad(c,at(-.720f,1.000f,.583f),{.051f,.029f,.004f},.003f,plastic);
    for(int i=0;i<4;++i) addBox(c,at(-.750f+.020f*i,1.000f,.5786f),{.0060f,.021f,.0008f},flat,shadow);
    stud(trim,at(-.815f,1.000f,.630f),at(-.815f,1.000f,.575f),.017f,alloy,20);
    tube(c,bent({at(-.870f,1.050f,.618f),at(-.60f,1.050f,.618f),at(-.44f,1.045f,.612f),at(-.115f,1.045f,.590f)},.05f),.0085f,rubber,8);
    for(int i=0;i<4;++i) pad(trim,at(-.84f+.085f*i,1.050f,.616f),{.005f,.011f,.011f},.003f,alloy);
}

// Alloy plates with pressed ribs and a rubber mat in each footwell, the gearbox cover between.
void Room::floors() {
    for(float s:{-1.f,1.f}) {
        const float x0=.140f,x1=.900f;
        patch(c,8,6,Y,alloyDull,[&](float u,float v){return at(s*lerpf(x0,x1,u),.598f,lerpf(.200f,.556f,v));});
        for(int i=0;i<4;++i) screw(trim,at(s*.868f,.598f,.27f+.085f*i),Y,.0050f);
        // Sill under the door with its tread.
        patch(paint,10,3,Y,enamel,[&](float u,float v){return at(s*lerpf(.895f,.950f,v),lerpf(.598f,.590f,v),lerpf(-.262f,.560f,u));});
        pad(trim,at(s*.905f,.600f,.150f),{.013f,.0035f,.380f},.003f,alloy);
        for(int i=0;i<7;++i) screw(trim,at(s*.905f,.6035f,-.19f+.112f*i),Y,.0040f);
        // The mat: a flat border, ribs across the feet, a lip up the slope.
        const float mx=s*.520f;
        pad(c,at(mx,.6015f,.392f),{.318f,.0050f,.142f},.0045f,mat);
        for(int i=0;i<17;++i) pad(c,at(mx,.6070f,.268f+.0152f*i),{.292f,.0026f,.0048f},.0022f,mat);
        patch(c,10,4,Y-Z,mat,[&](float u,float v){return at(mx+.318f*(2*u-1),.6060f+.052f*v,.530f+.036f*v);});
        patch(c,10,1,Y,mat,[&](float u,float v){return at(mx+.318f*(2*u-1),.658f,.566f+.030f*v);});
    }
    // Cover of the gearbox: a pressed tin with sloping sides and a flange screwed to the floor.
    auto cover=[&](float u,float v) {
        const float t=2*u-1,a=std::fabs(t);
        const float flat=.082f,z=lerpf(.205f,.632f,v);
        const float top=lerpf(.688f,.735f,smooth(v));
        const float k=smooth((a-.52f)/.48f);
        return at((t<0?-1.f:1.f)*(a<.52f?flat*a/.52f:lerpf(flat,.158f,(a-.52f)/.48f)),lerpf(top,.601f,k*k*.35f+k*.65f),z);
    };
    patch(paint,40,12,Y,enamel,cover);
    for(float s:{-1.f,1.f}) {
        pad(paint,at(s*.166f,.601f,.40f),{.014f,.003f,.165f},.002f,enamel);
        for(int i=0;i<5;++i) screw(trim,at(s*.170f,.604f,.262f+.068f*i),Y,.0046f);
    }
    // Rubber over the cover, with a hump for each lever.
    patch(c,24,10,Y,mat,[&](float u,float v){return cover(.20f+.60f*u,.10f+.66f*v)+Y*.0045f;});
    for(float e:{0.f,1.f}) {
        patch(c,24,1,e?Z:-Z,mat,[&](float u,float v){return cover(.20f+.60f*u,.10f+.66f*e)+Y*(.0045f*v);});
        patch(c,1,10,X*(2*e-1),mat,[&](float u,float v){return cover(.20f+.60f*e,.10f+.66f*v)+Y*(.0045f*u);});
    }

    // Behind the seats the floor is one ribbed alloy sheet between the wheel boxes.
    patch(c,16,20,Y,alloyDull,[&](float u,float v){return at(.945f*(2*u-1),.600f,lerpf(-2.470f,-.270f,v));});
    for(int i=-7;i<=7;++i) {
        const float x=.0735f*i;
        tube(c,{at(x,.6005f,-2.430f),at(x,.6005f,-1.150f)},.0125f,alloyDull,8,.0052f,Y);
    }
    pad(c,at(0,.6035f,-.500f),{.780f,.0050f,.190f},.0045f,mat);
    for(int i=0;i<21;++i) pad(c,at(0,.6090f,-.660f+.0160f*i),{.750f,.0026f,.0050f},.0022f,mat);
    for(float s:{-1.f,1.f}) {
        pad(paint,at(s*.905f,.606f,-.690f),{.030f,.007f,.330f},.005f,enamel);
        pad(trim,at(s*.880f,.612f,-.640f),{.011f,.003f,.250f},.002f,alloy);
    }
    pad(trim,at(0,.602f,-2.445f),{.47f,.004f,.016f},.003f,alloy);
    for(int i=0;i<9;++i) screw(trim,at(-.42f+.105f*i,.606f,-2.445f),Y,.0044f);
}

// The parcel shelf: a tin tray across the car, padded along both edges, open to the front.
void Room::shelf() {
    const float zEdge=.462f,yTop=1.112f,yLow=.990f;
    // Upper ledge under the vents, its front edge rolled over a steel lip.
    patch(paint,20,5,Y,enamel,[&](float u,float v){return at(lerpf(-.880f,.880f,u),lerpf(yTop+.010f,1.120f,v),lerpf(zEdge,.599f,v));});
    patch(paint,20,3,-Y,enamel,[&](float u,float v){return at(lerpf(-.880f,.880f,u),lerpf(yTop+.002f,1.112f,v),lerpf(zEdge,.630f,v));});
    patch(paint,20,4,-Z,enamel,[&](float u,float v){return at(lerpf(-.880f,.880f,u),yTop-.004f+.014f*v,zEdge-.0045f*std::sin(PI*v));});
    rivets(paint,at(-.82f,1.1212f,.585f),at(.82f,1.1212f,.585f),25,Y,.0040f,enamel);
    auto roll=[&](float x0,float x1,float y,float z,float rx,float ry) {
        const Vec3 a=at(x0,y,z),b=at(x1,y,z);
        bolster(c,a,b,rx,ry,crash);
        // The seam of the cover runs along the back of the roll.
        tube(c,{a+Vec3(.012f,ry*.80f,rx*.62f),b+Vec3(-.012f,ry*.80f,rx*.62f)},.0016f,piping,6);
    };
    roll(-.150f,.852f,yTop-.004f,zEdge-.004f,.027f,.021f);
    roll(-.852f,-.560f,yTop-.004f,zEdge-.004f,.027f,.021f);
    // Tray, its back wall is the bulkhead. A lip turned up in front holds what lies on it.
    const float l=.095f,r=.852f;
    for(float s:{-1.f,1.f}) {
        const float a=s>0?l:-.852f,b=s>0?r:-.560f;
        patch(c,10,4,Y,mat,[&](float u,float v){return at(lerpf(a,b,u),lerpf(yLow-.022f,yLow-.030f,v),lerpf(zEdge,.630f,v));});
        patch(paint,10,3,-Y,enamel,[&](float u,float v){return at(lerpf(a,b,u),yLow-.036f,lerpf(zEdge,.630f,v));});
        patch(paint,10,2,-Z,enamel,[&](float u,float v){return at(lerpf(a,b,u),lerpf(yLow-.036f,yLow+.004f,v),zEdge-.001f);});
        roll(a,b,yLow-.002f,zEdge-.004f,.024f,.021f);
        // Valance under the tray, folded back to the bulkhead.
        patch(paint,10,4,-Z,enamel,[&](float u,float v) {
            const float t=v*HALF_PI;
            return at(lerpf(a,b,u),yLow-.036f-.030f*std::sin(t),zEdge+.012f*(1-std::cos(t))+.010f*v);
        });
        rivets(paint,at(a+.03f,yLow-.052f,zEdge+.006f),at(b-.03f,yLow-.052f,zEdge+.006f),s>0?12:5,Vec3(0,-.25f,-1),.0042f,enamel);
        patch(paint,10,2,-Y,enamel,[&](float u,float v){return at(lerpf(a,b,u),yLow-.066f,lerpf(zEdge+.022f,.630f,v));});
        for(float e:{0.f,1.f}) {     // ends of the tray
            const float x=e?b:a;
            const bool wallEnd=std::fabs(x)>.85f;
            pad(paint,at(x,.5f*(yTop+yLow)-.014f,.548f),{.0045f,.5f*(yTop-yLow)+.016f,.080f},.003f,enamel);
            if(!wallEnd) for(int i=0;i<3;++i) rivet(paint,at(x+(x>0?.005f:-.005f),1.015f+.034f*i,.500f),X*(x>0?1.f:-1.f),.0040f,enamel);
        }
    }
    // Brackets that carry the tray in the middle.
    for(float x:{.480f}) {
        patch(paint,6,6,X,enamel,[&](float u,float v){return at(x+.004f,lerpf(yLow-.030f,yTop-.004f,v),lerpf(.505f+.055f*sq(2*v-1),.631f,u));});
        patch(paint,6,6,-X,enamel,[&](float u,float v){return at(x-.004f,lerpf(yLow-.030f,yTop-.004f,v),lerpf(.505f+.055f*sq(2*v-1),.631f,u));});
        patch(paint,1,8,-Z,enamel,[&](float u,float v){return at(x-.004f+.008f*u,lerpf(yLow-.030f,yTop-.004f,v),.505f+.055f*sq(2*v-1));});
    }
    // The passenger's grab rail on the ledge.
    tube(c,bent({at(.235f,1.118f,.505f),at(.235f,1.158f,.500f),at(.655f,1.158f,.500f),at(.655f,1.118f,.505f)},.030f,6),.0095f,bakelite,14);
    for(float x:{.235f,.655f}) {
        pad(trim,at(x,1.1225f,.505f),{.021f,.0030f,.016f},.0025f,alloy);
        for(float s:{-1.f,1.f}) screw(trim,at(x+s*.014f,1.1255f,.505f),Y,.0038f);
    }
}

// Two round dials in a black box that stands on the ledge before the driver.
void Room::binnacle() {
    const float x0=cab.wheelHub.x,rake=.36f;
    const Quat q=Quat::rotX(rake);
    const Vec3 up=rotate(q,Y),out=rotate(q,-Z),mid=at(x0,1.196f,.470f);
    auto p=[&](float x,float y,float z=0){return mid+X*x+up*y+out*z;};
    // Housing: one round-cornered box, a brow over the glass. It sits flat on the ledge.
    const size_t first=c.verts.size();
    const float hw=.158f,hh=.074f;
    pillow(c,p(0,.002f,-.062f),{hw,hh+.004f,.058f},.022f,q,plastic,{8,4,4},[](Vec3){return Vec3();});
    patch(c,30,8,Y,plastic,[&](float u,float v) {
        const float t=2*u-1,e=std::pow(std::fabs(t),8.f);
        return p(hw*t,hh+.012f-.026f*e-.004f*v,.040f-.112f*v-.010f*t*t);
    });
    patch(c,30,3,out,plastic,[&](float u,float v) {
        const float t=2*u-1,e=std::pow(std::fabs(t),8.f);
        return p(hw*t,hh+.012f-.026f*e-.010f*v,.040f-.010f*t*t+.002f*std::sin(PI*v));
    });
    patch(c,30,3,-Y,shadow,[&](float u,float v) {
        const float t=2*u-1,e=std::pow(std::fabs(t),8.f);
        return p(hw*t,hh+.002f-.026f*e,.040f-.010f*t*t-.044f*v);
    });
    for(float s:{-1.f,1.f}) {   // cheeks under the ends of the brow
        patch(c,8,5,X*s,plastic,[&](float u,float v){return p(s*(hw+.001f),lerpf(hh-.012f,-hh+.018f,v),lerpf(.030f*(1-v)*(1-v),-.080f,u));});
        patch(c,8,5,X*-s,shadow,[&](float u,float v){return p(s*(hw-.005f),lerpf(hh-.012f,-hh+.018f,v),lerpf(.030f*(1-v)*(1-v),-.080f,u));});
        patch(c,1,10,out,plastic,[&](float u,float v){return p(s*(hw+.001f-.006f*u),lerpf(hh-.012f,-hh+.018f,v),.030f*(1-v)*(1-v));});
        screw(trim,p(s*(hw-.014f),-hh+.016f,-.0035f),out,.0040f);
        screw(trim,p(s*(hw-.014f),hh-.020f,-.0035f),out,.0040f);
    }
    for(size_t i=first;i<c.verts.size();++i) c.verts[i].pos.y=std::max(c.verts[i].pos.y,g+1.1185f);
    const float R=.0535f,sweep=2.30f,maxRpm=5000.f,maxMph=90.f;
    const float limit=carSpec(CarKind::SUV).engine.redlineRpm/maxRpm;
    for(int i=0;i<2;++i) {
        const Vec3 o=p(i?.0655f:-.0655f,-.002f,-.001f);
        lathe(trim,o-out*.004f,out,{{R+.0070f,0},{R+.0070f,.0065f},{R+.0052f,.0092f},{R+.0014f,.0072f},{R+.0004f,.0020f}},alloy,56);
        disc(glow,o-out*.0022f,out,R+.0014f,dialInk,56);
        const Vec3 f=o-out*.0014f;
        auto ray=[&](float a){return up*std::cos(a)+X*std::sin(a);};
        const int major=i?5:9;
        for(int j=0;j<=major*5;++j) {
            const float t=float(j)/(major*5);
            const Vec3 e=ray(sweep*(2*t-1));
            const bool big=j%5==0;
            stroke(glow,out,f+e*(R-.0022f),f+e*(R-(big?.0095f:.0060f)),big?.0019f:.0010f,i&&t>=limit?redline:cream);
            if(big&&(i||j%10==0||j==45)) dialNumber(glow,q,f+e*(R-.0165f),i?j/5:j/5*10,i?.205f:.165f,cream);
        }
        if(i&&limit<1) sweepArc(f,out,up,X,R-.0030f,sweep*(2*limit-1),sweep,14,.0004f,.0011f,redline,glow);
        lcdLegend(glow,f+up*.0185f-X*(i?.0085f:.0080f),q,i?"RPM":"MPH",1.35f,cream);
        CabinLive::Hand h;
        h.at=o+out*.0014f;h.rot=q;
        h.reads=i?CabinLive::Reads::Rpm:CabinLive::Reads::Mph;
        h.lo=0;h.hi=i?maxRpm:maxMph;h.sweepFrom=sweep;h.sweepTo=-sweep;
        h.tint=Vec3(.95f,.30f,.05f);
        m.live.hands.push_back(h);
        lathe(c,o-out*.001f,out,{{.0072f,0},{.0066f,.0042f},{0,.0050f}},bakelite,22);
        m.dial[i]=h.at;
        // Small windows low in each dial: kilometres an hour on the left, the gear on the right.
        const Vec3 w=o-up*.0265f;
        pad(glow,w-out*.0016f,{i?.0070f:.0128f,.0066f,.0007f},.0006f,{.022f,.024f,.022f},q);
        CabinLive::Text t;
        t.at=w+out*.0002f;t.rot=q;t.size=i?.200f:.170f;t.pitch=.0076f;t.tint=cream;
        t.writes=i?CabinLive::Writes::Gear:CabinLive::Writes::Kmh;
        m.live.texts.push_back(t);
        if(!i) {m.readout=w;lcdLegend(glow,w-up*.0098f-X*.0072f+out*.0004f,q,"KM/H",.82f,cream);}
    }
    patch(m.needle,1,3,-Z,Vec3(1),[](float u,float v){return Vec3((2*u-1)*lerpf(.0019f,.0007f,v),-.010f+.056f*v,0);});
    // Warning lamps between the dials: jewels in thin chrome rings.
    const CabinLive::Tells tells[]={CabinLive::Tells::Lights,CabinLive::Tells::Brake,CabinLive::Tells::Abs,CabinLive::Tells::Traction};
    for(int i=0;i<4;++i) {
        const Vec3 o=p(i%2?.0098f:-.0098f,i<2?.0560f:-.0560f,-.0035f);
        lathe(trim,o,out,{{.0072f,0},{.0072f,.0022f},{.0056f,.0030f},{.0052f,.0012f}},alloy,18);
        disc(c,o+out*.0013f,out,.0054f,i==0?Vec3(.02f,.09f,.035f):i==1?Vec3(.13f,.012f,.008f):Vec3(.12f,.055f,.008f),18);
        CabinLive::Lamp l;l.at=o+out*.0030f;l.rot=q;l.tells=tells[i];l.size=.115f;
        m.live.lamps.push_back(l);
    }
    // Feet of the box on the ledge.
    for(float s:{-1.f,1.f}) pad(c,at(x0+s*.120f,1.126f,.535f),{.018f,.010f,.030f},.005f,plastic);
}

// Fuel and water in a small panel at the left end of the shelf, the switches in a row below.
void Room::auxiliary() {
    const float cx=-.030f,rake=.26f;
    const Quat q=Quat::rotX(rake);
    const Vec3 up=rotate(q,Y),out=rotate(q,-Z),mid=at(cx,1.034f,.442f);
    auto p=[&](float x,float y,float z=0){return mid+X*x+up*y+out*z;};
    pad(c,p(0,0,-.014f),{.118f,.062f,.014f},.009f,plastic,q);
    pad(paint,at(cx,1.036f,.505f),{.108f,.070f,.048f},.008f,enamel);
    for(float s:{-1.f,1.f}) for(float e:{-1.f,1.f}) screw(trim,p(s*.108f,e*.052f,.0002f),out,.0036f);
    for(int i=0;i<2;++i) {
        const float R=.0245f,sweep=.92f;
        const Vec3 o=p(i?.076f:.020f,.024f,.001f);
        lathe(trim,o-out*.001f,out,{{R+.0055f,0},{R+.0055f,.0050f},{R+.0040f,.0070f},{R+.0010f,.0054f},{R,.0018f}},alloy,40);
        disc(glow,o+out*.0009f,out,R+.0010f,dialInk,40);
        const Vec3 f=o+out*.0016f,hub=f-up*.0085f;
        auto ray=[&](float a){return up*std::cos(a)+X*std::sin(a);};
        for(int j=0;j<=8;++j) {
            const Vec3 e=ray(sweep*(j/4.f-1));
            const bool big=j%4==0;
            stroke(glow,out,hub+e*.0265f,hub+e*(big?.0200f:.0228f),big?.0018f:.0011f,(i?j==8:j==0)?redline:cream);
        }
        lcdLegend(glow,f+X*-.0188f-up*.0030f,q,i?"C":"E",1.05f,cream);
        lcdLegend(glow,f+X*.0158f-up*.0030f,q,i?"H":"F",1.05f,cream);
        lcdLegend(glow,f-X*.0085f-up*.0125f,q,i?"TEMP":"FUEL",1.05f,cream);
        CabinLive::Hand h;
        h.at=hub+out*.0016f;h.rot=q;h.reads=i?CabinLive::Reads::Coolant:CabinLive::Reads::Fuel;
        h.lo=i?40.f:0.f;h.hi=i?130.f:1.f;h.sweepFrom=sweep;h.sweepTo=-sweep;h.length=.50f;h.width=.75f;h.tint=Vec3(.95f,.30f,.05f);
        m.live.hands.push_back(h);
        lathe(c,hub,out,{{.0045f,0},{.0040f,.0032f},{0,.0038f}},bakelite,16);
    }
    m.live.tank=70.f;
    // Toggle switches with chromed collars, and the key.
    for(int i=0;i<4;++i) {
        const Vec3 o=p(-.022f+.0325f*i,-.036f,.0005f);
        lathe(trim,o,out,{{.0092f,0},{.0092f,.0022f},{.0060f,.0040f},{.0052f,.0100f},{0,.0104f}},alloy,18);
        const Vec3 tip=normalize(out+up*(i==1?.75f:-.75f));
        lathe(trim,o+out*.008f,tip,{{.0022f,0},{.0027f,.010f},{.0040f,.018f},{.0036f,.0225f},{0,.0240f}},alloy,12,true);
        lcdLegend(glow,o-up*.0145f-X*.0065f+out*.0004f,q,i==0?"LAMP":i==1?"WIPE":i==2?"FAN":"HEAT",.74f,cream);
    }
    const Vec3 lock=p(-.080f,.022f,.0005f);
    lathe(trim,lock,out,{{.0150f,0},{.0150f,.0030f},{.0118f,.0052f},{0,.0052f}},alloy,28);
    addBox(c,lock+out*.0055f,{.0013f,.0068f,.0004f},q,shadow);
    pad(trim,lock+out*.017f,{.0012f,.0062f,.0120f},.001f,alloy,q);
    pad(c,lock+out*.033f,{.0026f,.0120f,.0085f},.0024f,bakelite,q);
    tube(trim,bent({lock+out*.036f-up*.011f,lock+out*.038f-up*.030f,lock+out*.034f-up*.047f},.01f),.0010f,alloy,6);
    pad(c,lock+out*.034f-up*.060f,{.0100f,.0150f,.0020f},.0018f,Vec3(.19f,.085f,.032f),q);
    // Cold start: a pull knob on a chromed stalk.
    const Vec3 choke=p(-.080f,-.036f,.0005f);
    lathe(trim,choke,out,{{.0088f,0},{.0088f,.0024f},{.0034f,.0036f},{.0030f,.0150f}},alloy,18);
    lathe(c,choke+out*.014f,out,{{0,0},{.0070f,0},{.0115f,.0050f},{.0115f,.0110f},{.0080f,.0150f},{0,.0158f}},bakelite,22);
}

void Room::column() {
    const Vec3 axis=rotate(cab.wheelRot,Z),hub=cab.wheelHub;
    // Outer tube down to the bulkhead, a rubber boot where it goes through, the bracket to the ledge.
    const Vec3 foot=hub-axis*.345f;
    lathe(c,hub-axis*.030f,-axis,{{.0185f,0},{.0185f,.016f},{.0250f,.022f},{.0250f,.330f},{0,.330f}},bakelite,26);
    lathe(c,foot+axis*.055f,-axis,{{.0250f,0},{.0330f,.004f},{.0330f,.014f},{.0400f,.020f},{.0400f,.030f},{.0480f,.036f},{.0480f,.052f},{0,.052f}},rubber,26);
    // Shroud round the switches: two halves of a moulding, screwed from below.
    const Quat q=cab.wheelRot;
    const Vec3 s=hub-axis*.098f;
    pillow(c,s,{.047f,.036f,.044f},.017f,q,plastic,{3,3,3},[](Vec3){return Vec3();});
    pad(c,s,{.0476f,.0009f,.0400f},.0006f,shadow,q);
    // Indicators and dip switch on the left, wipers on the right, thin stalks with paddle ends.
    for(float e:{-1.f,1.f}) {
        const Vec3 a=s+X*(e*.040f)+axis*.010f,b=hub+Vec3(e*.128f,.010f,.062f),d=hub+Vec3(e*.165f,.016f,.060f);
        tube(c,bent({a,lerp(a,b,.4f)+Y*.004f,b,d},.03f),.0046f,bakelite,10);
        pillow(c,d+X*(e*.004f),{.016f,.0085f,.0050f},.0045f,Quat::rotZ(e*.16f)*Quat::rotX(-.35f),plastic,{2,1,1},[](Vec3){return Vec3();});
        stroke(glow,rotate(Quat::rotX(-.35f),-Z),d+Vec3(e*-.006f,.0010f,-.0062f),d+Vec3(e*.012f,.0040f,-.0062f),.0010f,cream);
    }
    // The clamp that hangs the column under the ledge.
    const Vec3 k=hub-axis*.178f;
    pad(trim,k+Y*.004f,{.034f,.030f,.010f},.006f,steel,q);
    for(float e:{-1.f,1.f}) bolt(trim,k+X*(e*.0295f)+rotate(q,Vec3(0,-.024f,.010f)),axis,.0050f);
}

// A big black rim, thin as a finger, on three pairs of steel rods; +Z looks at the driver.
void Room::rim() {
    Mesh& w=m.steering;
    const float R=.1838f,r=.0122f;
    // Round to the palm, waved for the fingers behind.
    constexpr int around=216,section=14;
    const uint32_t base=uint32_t(w.verts.size());
    for(int i=0;i<around;++i) for(int j=0;j<section;++j) {
        const float a=TWO_PI*i/around,b=TWO_PI*j/section,behind=clampf(-std::sin(b)*1.6f-.1f,0,1);
        const Vec3 e(std::cos(a),std::sin(a),0);
        const float k=r-.0011f*behind*(1-std::cos(TWO_PI*36*i/around));
        SimpleVertex q{};
        q.pos=e*(R+k*std::cos(b))+Z*(k*std::sin(b));q.col=bakelite;
        w.verts.push_back(q);
    }
    for(int i=0;i<around;++i) for(int j=0;j<section;++j) {
        const uint32_t p=base+uint32_t(i*section),q=base+uint32_t((i+1)%around*section),k=uint32_t((j+1)%section);
        const float a=TWO_PI*(i+.5f)/around,b=TWO_PI*(j+.5f)/section;
        const Vec3 out=Vec3(std::cos(a),std::sin(a),0)*std::cos(b)+Z*std::sin(b);
        emitTri(w,p+j,q+j,q+k,out);
        emitTri(w,p+j,q+k,p+k,out);
    }
    for(int k=0;k<3;++k) {
        const float a=k==0?-.30f:k==1?PI+.30f:-HALF_PI;
        const Vec3 e(std::cos(a),std::sin(a),0),t(-e.y,e.x,0);
        for(float s:{-1.f,-.34f,.34f,1.f}) {
            const Vec3 a0=e*.034f+t*(s*.0135f)+Z*.0060f,a1=e*.086f+t*(s*.0150f)+Z*.0070f,a2=e*(R-.004f)+t*(s*.0205f);
            tube(w,bent({a0,a1,a2},.05f,6),.00235f,alloy,8);
        }
        // The socket that takes the four rods into the rim, and a clip that ties them.
        pillow(w,e*(R-.0135f),{.0060f,.0255f,.0070f},.0052f,Quat::rotZ(a),bakelite,{1,3,1},[](Vec3){return Vec3();});
        pillow(w,e*.108f+Z*.0050f,{.0036f,.0190f,.0040f},.0030f,Quat::rotZ(a),steel,{1,3,1},[](Vec3){return Vec3();});
    }
    // Boss with a black horn button in a chromed ring.
    lathe(w,-Z*.034f,Z,{{.0235f,0},{.0260f,.010f},{.0400f,.026f},{.0430f,.036f},{.0420f,.046f},{.0355f,.052f},{0,.052f}},bakelite,44,true);
    lathe(w,Z*.0165f,Z,{{.0350f,0},{.0350f,.0032f},{.0318f,.0052f},{.0300f,.0030f}},alloy,44);
    lathe(w,Z*.0165f,Z,{{.0298f,0},{.0290f,.0048f},{.0240f,.0082f},{.0140f,.0102f},{0,.0108f}},plastic,40,true);
    // A plain trumpet pressed into the button.
    const Vec3 n=Z*.0277f;
    stroke(w,Z,n+Vec3(.0105f,0,0),n+Vec3(-.0010f,0,0),.0017f,steel);
    stroke(w,Z,n+Vec3(-.0010f,0,-.0001f),n+Vec3(-.0080f,.0042f,-.0006f),.0015f,steel);
    stroke(w,Z,n+Vec3(-.0010f,0,-.0001f),n+Vec3(-.0080f,-.0042f,-.0006f),.0015f,steel);
    stroke(w,Z,n+Vec3(-.0080f,.0048f,-.0006f),n+Vec3(-.0080f,-.0048f,-.0006f),.0015f,steel);
}

void Room::pedals() {
    const Vec3 brake=cab.pedalBrake,gas=cab.pedalGas;
    for(int i=0;i<3;++i) {
        const Vec3 o=i==2?gas+Vec3(0,.030f,.022f):brake+Vec3(i?0:-.125f,.034f,.018f);
        const Quat q=Quat::rotX(.42f);
        const Vec3 h=i==2?Vec3(.026f,.047f,.006f):Vec3(.036f,.029f,.007f);
        auto p=[&](float x,float y,float z){return o+rotate(q,Vec3(x,y,z));};
        // Hanging arm out of a slot in the bulkhead.
        const Vec3 top=at(o.x+(i==2?.012f:0),.905f,.630f);
        tube(c,bent({top,at(top.x,.860f,.592f),p(0,.02f,.030f),p(0,0,.008f)},.05f,6),i==2?.0070f:.0085f,steel,8,i==2?.0045f:.0050f,X);
        pad(c,at(top.x,.905f,.628f),{.020f,.040f,.004f},.003f,rubber);
        pad(trim,p(0,0,.008f),{h.x-.002f,h.y-.002f,.004f},.003f,steel,q);
        pad(c,p(0,0,0),h,.0052f,rubber,q);
        const int bars=i==2?6:4;
        for(int k=0;k<bars;++k) pad(c,p(0,(k-.5f*(bars-1))*(i==2?.0140f:.0125f),-h.z),{h.x-.006f,.0036f,.0028f},.0022f,mat,q);
    }
}

// One long painted locker under the front seats: battery, tools, fuel.
void Room::seatBox() {
    const float zf=.232f,zb=-.286f,top=.708f,hx=.878f;
    auto fold=[&](float a) {return Vec3(0,.014f*std::sin(a)-.014f,-.014f+.014f*std::cos(a));};
    patch(paint,24,4,-Y*0.f+Z,enamel,[&](float u,float v){return at(lerpf(-hx,hx,u),lerpf(.598f,top-.014f,v),zf);});
    patch(paint,24,6,Y+Z,enamel,[&](float u,float v){return at(lerpf(-hx,hx,u),top,zf)+fold(v*HALF_PI);});
    patch(paint,24,6,Y,enamel,[&](float u,float v){return at(lerpf(-hx,hx,u),top,lerpf(zf-.014f,zb+.014f,v));});
    patch(paint,24,4,Y-Z,enamel,[&](float u,float v){const Vec3 f=fold(v*HALF_PI);return at(lerpf(-hx,hx,u),top+f.y,zb-f.z);});
    patch(paint,24,4,-Z,enamel,[&](float u,float v){return at(lerpf(-hx,hx,u),lerpf(.598f,top-.014f,v),zb);});
    for(float s:{-1.f,1.f}) {
        patch(paint,6,4,X*s,enamel,[&](float u,float v){return at(s*hx,lerpf(.598f,top-.006f,v),lerpf(zb,zf,u));});
        // Corner angle, a row of rivets, a pressed panel in the front and the lid of a tool locker outboard.
        for(float x:{.245f,.800f}) pad(paint,at(s*x,.651f,zf+.002f),{.0085f,.040f,.004f},.003f,enamel);
        rivets(paint,at(s*.200f,.690f,zf),at(s*.850f,.690f,zf),11,Z,.0042f,enamel);
        rivets(paint,at(s*.200f,.612f,zf),at(s*.850f,.612f,zf),11,Z,.0042f,enamel);
        tube(paint,bent({at(s*.285f,.630f,zf),at(s*.765f,.630f,zf),at(s*.765f,.672f,zf),at(s*.285f,.672f,zf)},.014f,4,true),.0060f,enamel,8,.0042f,Z,true);
        pad(paint,at(s*.767f,.7100f,-.045f),{.090f,.0040f,.180f},.0035f,enamel);
        for(int i=0;i<4;++i) rivet(paint,at(s*.850f,.7142f,-.19f+.095f*i),Y,.0040f,enamel);
        pad(trim,at(s*.705f,.7165f,-.045f),{.013f,.0030f,.022f},.0025f,alloy);
        tube(trim,bent({at(s*.705f,.719f,-.061f),at(s*.705f,.728f,-.057f),at(s*.705f,.728f,-.033f),at(s*.705f,.719f,-.029f)},.008f,4),.0026f,alloy,8);
    }
    // Rubber on the back wall, for the heels of those behind.
    pad(c,at(0,.655f,zb-.004f),{.60f,.036f,.004f},.003f,mat);
}

// A square pad on a tin box, another one on a bent tube: `half` is half its width.
void Room::frontSeat(float x,float half) {
    const float sideways=x<-.1f?-1.f:x>.1f?1.f:0.f;
    const Quat qc=Quat::rotX(-.060f),qb=Quat::rotX(-.215f);
    const Vec3 hc(half,.0470f,.2300f),hb(half,.2050f,.0440f);
    const Vec3 cc=at(x,.7600f,.0420f),cb=at(x,1.0320f,-.2960f);
    // Pleats run fore and aft between two plain bolsters; the middle gives under the weight.
    const int folds=sideways?7:4;
    auto fluted=[&](float across,float along) {
        const float a=std::fabs(across),in=smooth((.76f-a)*14)*smooth((.86f-std::fabs(along))*12);
        return -.0052f*in*std::pow(std::fabs(std::cos(PI*folds*(across/.76f+1)*.5f)),10.f);
    };
    auto crown=[](float a,float b){return (1-sq(a))*(1-sq(b));};
    pillow(c,cc,hc,.0260f,qc,pleat,{sideways?35:20,1,10,2},[&](Vec3 u) {
        if(u.y<.999f) return Vec3(0,0,.010f*(std::fabs(u.z)>.999f?std::copysign(crown(u.x,u.y),u.z):0.f));
        return Vec3(0,.0100f*crown(u.x,u.z)-.0120f*bell((u.z+.35f)*2.2f)*(1-sq(sq(u.x)))+fluted(u.x,u.z),0);
    });
    welt(c,cc,hc,.0260f,qc,1,1.f,.0032f);
    welt(c,cc,hc,.0260f,qc,1,-1.f,.0032f);
    pillow(c,cb,hb,.0240f,qb,pleat,{sideways?35:20,10,1,4},[&](Vec3 u) {
        if(u.z<.999f) return Vec3(0,.012f*(u.y>.999f?crown(u.x,u.z):0.f),u.z<-.999f?-.004f*crown(u.x,u.y):0.f);
        return Vec3(0,0,.0125f*crown(u.x,u.y)-.0110f*bell((u.y+.15f)*1.7f)*(1-sq(sq(u.x)))+fluted(u.x,u.y));
    });
    welt(c,cb,hb,.0240f,qb,2,1.f,.0032f);
    welt(c,cb,hb,.0240f,qb,2,-1.f,.0032f);
    // Board under the cushion, pan behind the back.
    pad(c,cc+rotate(qc,Vec3(0,-.0455f,0)),{half-.0065f,.0085f,.2235f},.004f,plastic,qc);
    auto back=[&](float a,float b,float e){return cb+rotate(qb,Vec3(a,b,e));};
    pad(c,back(0,0,-.0445f),{half-.0062f,.1988f,.0082f},.0055f,plastic,qb);
    for(int i=0;i<2;++i) for(float s:{-1.f,1.f}) screw(trim,back(s*(half-.034f),i?.155f:-.150f,-.0532f),rotate(qb,-Z),.0046f);
    // The frame: one tube bent round the back, its feet hinged to the box.
    const float w=half-.050f;
    tube(c,bent({at(x-w,.716f,-.232f),back(-w,-.215f,-.0600f),back(-w,.140f,-.0600f),back(w,.140f,-.0600f),back(w,-.215f,-.0600f),at(x+w,.716f,-.232f)},.045f,6),
         .0105f,bakelite,12);
    for(float s:{-1.f,1.f}) {
        pad(trim,at(x+s*w,.7205f,-.235f),{.020f,.012f,.024f},.005f,steel);
        bolt(trim,at(x+s*(w+.020f),.7240f,-.235f),X*s,.0060f);
        // Runners.
        if(sideways) pad(trim,at(x+s*(half-.045f),.7105f,.0300f),{.012f,.0035f,.2300f},.003f,steel);
    }
}

// Three more square pads across the car, on a box between the wheel boxes.
void Room::secondRow() {
    const float zf=-.700f,zb=-1.150f,top=.795f,hx=.592f;
    pad(paint,at(0,.5f*(.598f+top),.5f*(zf+zb)),{hx,.5f*(top-.598f),.5f*(zf-zb)},.012f,enamel);
    rivets(paint,at(-hx+.04f,top-.022f,zf),at(hx-.04f,top-.022f,zf),15,Z,.0042f,enamel);
    rivets(paint,at(-hx+.04f,.620f,zf),at(hx-.04f,.620f,zf),15,Z,.0042f,enamel);
    for(float s:{-1.f,0.f,1.f}) tube(paint,bent({at(s*.385f-.150f,.655f,zf),at(s*.385f+.150f,.655f,zf),at(s*.385f+.150f,.745f,zf),at(s*.385f-.150f,.745f,zf)},.018f,4,true),
                                     .0065f,enamel,8,.0045f,Z,true);
    for(int k=-1;k<=1;++k) {
        const float x=k*.3945f,half=.1930f;
        const Quat qc=Quat::rotX(-.045f),qb=Quat::rotX(-.150f);
        const Vec3 hc(half,.0440f,.2150f),hb(half,.1900f,.0400f),cc=at(x,.8430f,-.9000f),cb=at(x,1.0850f,-1.1500f);
        auto crown=[](float a,float b){return (1-sq(a))*(1-sq(b));};
        auto fluted=[&](float across,float along) {
            const float in=smooth((.76f-std::fabs(across))*14)*smooth((.86f-std::fabs(along))*12);
            return -.0048f*in*std::pow(std::fabs(std::cos(PI*6*(across/.76f+1)*.5f)),10.f);
        };
        pillow(c,cc,hc,.0250f,qc,pleat,{28,1,8,2},[&](Vec3 u) {
            return u.y<.999f?Vec3():Vec3(0,.0110f*crown(u.x,u.z)+fluted(u.x,u.z),0);
        });
        welt(c,cc,hc,.0250f,qc,1,1.f,.0031f);
        pillow(c,cb,hb,.0230f,qb,pleat,{28,8,1,4},[&](Vec3 u) {
            return std::fabs(u.z)<.999f?Vec3():Vec3(0,0,u.z>0?.0110f*crown(u.x,u.y)+fluted(u.x,u.y):-.004f*crown(u.x,u.y));
        });
        welt(c,cb,hb,.0230f,qb,2,1.f,.0031f);
        const float w=half-.045f;
        auto back=[&](float a,float b,float e){return cb+rotate(qb,Vec3(a,b,e));};
        pad(c,back(0,0,-.0405f),{half-.0060f,.1840f,.0076f},.0050f,plastic,qb);
        pad(c,cc+rotate(qc,Vec3(0,-.0425f,0)),{half-.0065f,.0085f,.2085f},.004f,plastic,qc);
        tube(c,bent({at(x-w,.800f,-1.125f),back(-w,-.200f,-.0560f),back(-w,.130f,-.0560f),back(w,.130f,-.0560f),back(w,-.200f,-.0560f),at(x+w,.800f,-1.125f)},.04f,5),
             .0100f,bakelite,10);
        for(float s:{-1.f,1.f}) pad(trim,at(x+s*w,.8000f,-1.125f),{.018f,.010f,.020f},.004f,steel);
    }
}

// Two benches along the sides of the load space, face to face.
void Room::benches() {
    for(float s:{-1.f,1.f}) {
        const float z=-1.870f,hz=.530f;
        const Vec3 hc(.168f,.0360f,hz),cc=at(s*.665f,.9150f,z),hb(.0320f,.1150f,hz),cb=at(s*.818f,1.0920f,z);
        const Quat qb=Quat::rotZ(-s*.10f);
        auto soft=[](float a,float b){return (1-std::pow(std::fabs(a),6.f))*(1-std::pow(std::fabs(b),10.f));};
        auto seams=[](float t){float v=0;for(float k:{-.34f,.34f}) v+=bell((t-k)*42);return v;};   // three places
        pillow(c,cc,hc,.0230f,flat,pleat,{5,1,48,2},[&](Vec3 u){return u.y<.999f?Vec3():Vec3(0,(.0090f-.0090f*seams(u.z))*soft(u.x,u.z),0);});
        welt(c,cc,hc,.0230f,flat,1,1.f,.0031f);
        pillow(c,cb,hb,.0210f,qb,pleat,{1,4,48,s>0?1:0},[&](Vec3 u){return u.x*-s<.999f?Vec3():Vec3(-s*(.0085f-.0085f*seams(u.z))*soft(u.y,u.z),0,0);});
        welt(c,cb,hb,.0210f,qb,0,-s,.0031f);
        // Boards, the angle that carries them, legs to the floor and gussets on the wheel box.
        pad(c,at(s*.665f,.8800f,z),{.162f,.0060f,hz-.0062f},.004f,plastic);
        pad(c,cb+rotate(qb,X*(s*.0325f)),{.0075f,.1095f,hz-.0056f},.004f,plastic,qb);
        pad(trim,at(s*.512f,.8600f,z),{.0050f,.0160f,hz-.004f},.003f,alloy);
        pad(trim,at(s*.530f,.8740f,z),{.0220f,.0030f,hz-.004f},.002f,alloy);
        for(float t:{-1.f,0.f,1.f}) {
            const float lz=z+t*(hz-.060f);
            tube(trim,bent({at(s*.520f,.868f,lz),at(s*.520f,.640f,lz),at(s*.548f,.606f,lz)},.03f,4),.0110f,alloy,12);
            pad(trim,at(s*.556f,.6045f,lz),{.022f,.0040f,.022f},.003f,alloy);
            bolt(trim,at(s*.566f,.6085f,lz),Y,.0052f);
            pad(trim,at(s*.560f,.8715f,lz),{.050f,.0035f,.014f},.003f,alloy);
        }
        rivets(trim,at(s*.507f,.8600f,z-hz+.05f),at(s*.507f,.8600f,z+hz-.05f),12,X*-s,.0042f,alloy);
        for(float t:{-1.f,1.f}) pad(trim,at(s*.846f,.985f,z+t*(hz-.10f)),{.014f,.090f,.018f},.006f,steel);
        // A cover on the box in front of the bench.
        pad(paint,at(s*.655f,.8765f,-1.200f),{.062f,.0035f,.107f},.003f,enamel);
        for(float e:{-1.f,1.f}) for(float k:{-1.f,1.f}) screw(trim,at(s*.655f+e*.050f,.8800f,-1.200f+k*.094f),Y,.0044f);
    }
}

// The long gear lever, the short ones of the transfer box with their coloured knobs, the hand brake.
void Room::levers() {
    // Main lever: origin where it comes out of its gaiter. The knob ends by the driver's right hand.
    const Vec3 gate=at(-.012f,.7300f,.4300f);
    Mesh& l=m.lever;
    const Vec3 knob(-.052f,.292f,-.170f);
    tube(l,bent({Vec3(0,-.030f,.004f),Vec3(0,.070f,.006f),Vec3(-.024f,.165f,-.090f),knob},.090f,9),.0082f,alloy,14);
    const Vec3 k=normalize(Vec3(-.10f,.86f,-.50f));
    lathe(l,knob-k*.012f,k,{{0,0},{.0105f,0},{.0125f,.008f},{.0225f,.026f},{.0255f,.040f},{.0230f,.053f},{.0145f,.061f},{0,.0635f}},bakelite,30,true);
    const Vec3 face=knob+k*.0520f;
    {   // The shift pattern engraved in the top: four speeds and reverse.
        const Vec3 px=normalize(cross(k,cross(X,k))),pz=normalize(cross(px,k));
        auto s=[&](float x,float z){return face+k*(-.0003f-14.f*(x*x+z*z)*.40f)+px*x+pz*z;};
        const float d=pz.z>0?1.f:-1.f;
        for(float x:{-.0055f,0.f,.0055f}) stroke(l,k,s(x,-.0056f),s(x,.0056f),.0011f,cream);
        stroke(l,k,s(-.0055f,0),s(.0055f,0),.0011f,cream);
        (void)d;
    }
    m.live.leverAt=gate;
    const float a=.023f,b=.026f;
    const Vec3 slot[]={{a*1.05f,0,-b},{0,0,0},{-a,0,b},{-a,0,-b},{0,0,b},{0,0,-b}};
    for(int i=0;i<12;++i) m.live.leverSlot[i]=slot[std::min(i,5)];
    // Gaiters: rubber bellows with a flange under a screwed ring.
    auto gaiter=[&](Vec3 o,float r,float h,int rings) {
        lathe(trim,o-Y*.004f,Y,{{r+.016f,0},{r+.016f,.0040f},{r+.004f,.0052f}},alloy,30);
        for(int i=0;i<6;++i) {const float t=TWO_PI*(i+.5f)/6;screw(trim,o+Vec3(std::cos(t),0,std::sin(t))*(r+.0105f)+Y*.0006f,Y,.0032f,steel);}
        for(int i=0;i<rings;++i) {
            const float t=float(i)/rings,w=lerpf(r,r*.36f,std::pow(t,.8f)),y=h*t,e=h/rings;
            lathe(c,o+Y*y,Y,{{w-.004f,0},{w,.30f*e},{w-.001f,.62f*e},{lerpf(w,r*.36f,.30f)-.004f,1.02f*e}},rubber,28,true);
        }
        lathe(c,o+Y*(h*.98f),Y,{{r*.36f,0},{r*.34f,.010f},{0,.011f}},rubber,24);
    };
    // The bellows of the long lever: its foot is screwed down, the upper folds ride with the lever.
    const Vec3 root=at(-.012f,.7120f,.4300f);
    lathe(trim,root-Y*.004f,Y,{{.082f,0},{.082f,.0040f},{.068f,.0052f}},alloy,36);
    for(int i=0;i<8;++i) {const float t=TWO_PI*(i+.5f)/8;screw(trim,root+Vec3(std::cos(t),0,std::sin(t))*.0755f+Y*.0006f,Y,.0032f,steel);}
    for(int i=0;i<2;++i) lathe(c,root+Y*(.0115f*i),Y,{{.062f-.004f*i,0},{.066f-.005f*i,.0040f},{.065f-.005f*i,.0085f},{.057f-.006f*i,.0125f}},rubber,32,true);
    lathe(c,root+Y*.0225f,Y,{{.056f,0},{.030f,.0015f},{0,.0015f}},rubber,32);
    for(int i=0;i<4;++i) {
        const float w=.040f-.0072f*i,y=.0060f+.0115f*i;
        lathe(l,Y*y,Y,{{w-.005f,0},{w,.0038f},{w-.001f,.0080f},{w-.0110f,.0122f}},rubber,28,true);
    }
    lathe(l,Y*.0510f,Y,{{.0140f,0},{.0125f,.0090f},{0,.0100f}},rubber,20);
    // High and low range: a short bent lever with a red ball.
    gaiter(at(.072f,.7040f,.3650f),.026f,.030f,3);
    tube(trim,bent({at(.072f,.715f,.365f),at(.074f,.795f,.360f),at(.082f,.880f,.292f)},.05f,7),.0068f,alloy,12);
    auto ball=[&](Vec3 o,Vec3 dir,float r,Vec3 col) {
        dir=normalize(dir);
        lathe(c,o-dir*r*.95f,dir,{{0,0},{r*.44f,0},{r*.62f,r*.26f},{r*.94f,r*.68f},{r,r*1.0f},{r*.92f,r*1.38f},{r*.66f,r*1.72f},{r*.34f,r*1.90f},{0,r*1.96f}},col,26,true);
    };
    ball(at(.084f,.892f,.283f),Vec3(.06f,.80f,-.60f),.0195f,redKnob);
    // Four-wheel drive: a plunger that is pushed straight down, with a yellow knob and its spring.
    tube(trim,{at(.060f,.712f,.480f),at(.060f,.850f,.486f)},.0058f,alloy,10);
    for(int i=0;i<9;++i) sweepArc(at(.060f,.752f+.0082f*i,.4815f+.0004f*i),Y,X,Z,.0098f,0,TWO_PI,16,.0018f,.0016f,steel,trim);
    lathe(c,at(.060f,.7135f,.480f),Y,{{.021f,0},{.021f,.006f},{.012f,.018f},{.012f,.036f},{0,.036f}},rubber,20);
    ball(at(.060f,.862f,.4865f),Vec3(0,1,.04f),.0175f,yellowKnob);

    // Hand brake: a flat bar out of the front of the seat box, its release button in the grip.
    const Vec3 p0=at(-.152f,.690f,.236f),p1=at(-.152f,.762f,.300f),p2=at(-.150f,.845f,.455f);
    pad(trim,at(-.152f,.688f,.240f),{.021f,.024f,.010f},.005f,steel);
    for(float s:{-1.f,1.f}) bolt(trim,at(-.152f+s*.013f,.672f,.2495f),Z,.0045f);
    tube(trim,bent({p0,p1,lerp(p1,p2,.45f)},.05f,6),.0100f,steel,12,.0060f,X);
    const Vec3 e=normalize(p2-p1);
    lathe(c,lerp(p1,p2,.40f),e,{{0,0},{.0105f,0},{.0135f,.006f},{.0138f,.030f},{.0125f,.052f},{.0140f,.078f},{.0135f,.092f},{.0105f,.098f},{0,.098f}},bakelite,22,true);
    stud(trim,lerp(p1,p2,.40f)+e*.096f,lerp(p1,p2,.40f)+e*.108f,.0060f,alloy,14);
    // Its plate with the instructions for the levers, without a word on it.
    pad(trim,at(.108f,.7000f,.262f),{.024f,.0016f,.018f},.001f,alloy);
}

// The inside of a door: the aluminium skin, a folded frame riveted to it, the lock and the pull.
void Room::door(Mesh& skin,Mesh& soft,float side,float z0,float z1,bool front) {
    const Vec3 in=X*-side;
    const float y0=.560f,y1=1.206f;
    // `depth` is measured from the skin towards the seats.
    auto p=[&](float z,float y,float depth){return at(side*(.914f-depth),y,z);};
    size_t start=skin.verts.size();
    // The skin with a shallow cross pressed into it for stiffness.
    patch(skin,26,20,in,alloyDull,[&](float u,float v) {
        const float a=2*u-1,b=2*v-1;
        const float rib=.0060f*std::max(bell((a-b)*7),bell((a+b)*7))*smooth((.80f-std::fabs(a))*7)*smooth((.80f-std::fabs(b))*7);
        return p(lerpf(z0+.004f,z1-.004f,u),lerpf(y0,y1,v),.002f+rib);
    });
    // Folded box sections round the edge. Each has its own lip, with rivets down the middle.
    const float w=.030f,t=.0150f,zm=.5f*(z0+z1),hz=.5f*(z1-z0),ym=.5f*(y0+y1),hy=.5f*(y1-y0);
    auto section=[&](Vec3 a,Vec3 h){pad(skin,a,h,.0045f,alloy);};
    section(p(zm,y0+w,t*.5f),{t,w,hz});
    section(p(z0+w,ym,t*.5f),{t*.98f,hy,w});
    section(p(z1-w,ym,t*.5f),{t*.98f,hy,w});
    section(p(zm,1.076f,.0165f),{.0175f,.024f,hz});
    for(float y:{y0+w,1.078f}) rivets(skin,p(z0+.085f,y,y>1?.0340f:t*1.5f),p(z1-.085f,y,y>1?.0340f:t*1.5f),front?9:7,in,.0044f,alloy);
    for(float z:{z0+w,z1-w}) rivets(skin,p(z,y0+.10f,t*1.48f),p(z,1.03f,t*1.48f),6,in,.0044f,alloy);
    cover(skin,start,Cover::Brushed);
    // Gussets in the corners.
    start=skin.verts.size();
    for(float a:{-1.f,1.f}) for(float b:{0.f,1.f}) {
        const Vec3 o=p(zm+a*(hz-.052f),b>0?1.060f:y0+.052f,t*1.5f+.0006f);
        const Vec3 e=Z*(-a*.070f),f=Y*(b>0?-.070f:.070f);
        patch(skin,4,4,in,alloy,[&](float u,float v){return o+e*(u*(1-.55f*v))+f*(v*(1-.55f*u))+in*(.0014f);});
        rivet(skin,o+e*.18f+f*.18f+in*.0014f,in,.0044f);
        rivet(skin,o+e*.62f+f*.13f+in*.0014f,in,.0044f);
        rivet(skin,o+e*.13f+f*.62f+in*.0014f,in,.0044f);
    }
    cover(skin,start,Cover::Brushed);
    // Waist: a capping of the same black vinyl as the rail, the sill of the sliding panes above it.
    start=soft.verts.size();
    pillow(soft,p(zm,1.146f,.026f),{.027f,.047f,hz-.006f},.0180f,flat,crash,{2,3,12},[](Vec3){return Vec3();});
    welt(soft,p(zm,1.146f,.026f),{.027f,.047f,hz-.006f},.0180f,flat,0,-side,.0022f);
    cover(soft,start,Cover::Hide);
    start=skin.verts.size();
    pad(skin,p(zm,1.2060f,.024f),{.028f,.0105f,hz-.004f},.004f,alloy);
    cover(skin,start,Cover::Brushed);
    start=soft.verts.size();
    for(float dx:{-.0085f,.0085f}) pad(soft,p(zm,1.2170f,.024f+dx),{.0038f,.0040f,hz-.030f},.002f,rubber);
    // Rubber round the edge of the door.
    tube(soft,bent({p(z0+.004f,y0+.004f,.026f),p(z1-.004f,y0+.004f,.026f),p(z1-.004f,1.196f,.026f),p(z0+.004f,1.196f,.026f)},.030f,5,true),.0060f,rubber,8,0,X,true);
    // Catch of the sliding panes, on the strip where they meet.
    const float cz=front?.030f:-.678f;
    pillow(soft,at(side*.8840f,1.335f,cz),{.0090f,.0210f,.0110f},.0060f,Quat::rotZ(side*.10f),bakelite,{1,1,1},[](Vec3){return Vec3();});
    pillow(soft,at(side*.8740f,1.338f,cz+.016f),{.0050f,.0065f,.0190f},.0045f,Quat::rotZ(side*.10f),bakelite,{1,1,1},[](Vec3){return Vec3();});
    cover(soft,start,Cover::Polymer);
    // The lock: a black case on a plate at the rear edge, a lever that is pulled inwards.
    start=soft.verts.size();
    const float lz=z0+.115f,ly=.985f;
    pad(soft,p(lz,ly,.0290f),{.0100f,.040f,.062f},.006f,plastic);
    pillow(soft,p(lz+.012f,ly+.004f,.0440f),{.0080f,.0110f,.050f},.0072f,Quat::rotX(-.10f),bakelite,{1,1,4},[](Vec3){return Vec3();});
    stud(soft,p(lz-.036f,ly+.020f,.036f),p(lz-.036f,ly+.020f,.050f),.0085f,bakelite,16);
    cover(soft,start,Cover::Polymer);
    start=skin.verts.size();
    pad(skin,p(lz,ly,.0215f),{.0030f,.052f,.074f},.002f,alloy);
    for(float a:{-1.f,1.f}) for(float b:{-1.f,1.f}) screw(skin,p(lz+a*.065f,ly+b*.044f,.0245f),in,.0040f,steel);
    // Pull: a bent rod, and the strap that stops the door from flying open.
    const float hx=zm+(front?.070f:.030f);
    tube(skin,bent({p(hx-.085f,.935f,.012f),p(hx-.085f,.935f,.056f),p(hx+.085f,.935f,.056f),p(hx+.085f,.935f,.012f)},.024f,5),.0068f,alloy,12);
    for(float a:{-1.f,1.f}) {
        pad(skin,p(hx+a*.085f,.935f,.0125f),{.0030f,.021f,.016f},.002f,alloy);
        for(float b:{-1.f,1.f}) screw(skin,p(hx+a*.085f,.935f+b*.0145f,.0155f),in,.0034f,steel);
    }
    cover(skin,start,Cover::Brushed);
    start=soft.verts.size();
    if(front) {
        tube(soft,bent({p(z1-.030f,.800f,.024f),p(z1-.018f,.800f,.036f),p(z1+.006f,.800f,.030f)},.012f,4),.0150f,webbing,8,.0025f,X);
        // A pocket for papers: rubberised cloth between two strips.
        pillow(soft,p(zm+.040f,.730f,.034f),{.0180f,.075f,hz-.150f},.0150f,flat,vinyl,{1,4,10},[&](Vec3 u){return Vec3(-side*(u.x*-side>.9f?.012f*(1-sq(u.z))*(1-u.y)*.5f:0.f),0,0);});
        welt(soft,p(zm+.040f,.730f,.034f),{.0180f,.075f,hz-.150f},.0150f,flat,0,-side,.0024f);
    }
    cover(soft,start,Cover::Hide);
}

// The door in the tail: the same sheet and rivets, a lock case and the bar one pulls it shut by.
void Room::tailDoor() {
    const float z=-2.452f,hx=.485f,y0=.640f,y1=1.150f;
    patch(c,20,14,Z,alloyDull,[&](float u,float v) {
        const float a=2*u-1,b=2*v-1;
        const float rib=.0060f*std::max(bell((a-b)*7),bell((a+b)*7))*smooth((.80f-std::fabs(a))*7)*smooth((.80f-std::fabs(b))*7);
        return at(hx*a,lerpf(y0,y1,v),z+rib);
    });
    const float w=.028f,t=.014f;
    pad(c,at(0,y0+w,z+t*.5f),{hx,w,t},.0045f,alloy);
    pad(c,at(0,y1-w,z+t*.5f),{hx,w,t},.0045f,alloy);
    for(float s:{-1.f,1.f}) {
        pad(c,at(s*(hx-w),.5f*(y0+y1),z+t*.49f),{w,.5f*(y1-y0),t},.0045f,alloy);
        rivets(c,at(s*(hx-w),y0+.09f,z+t*1.48f),at(s*(hx-w),y1-.09f,z+t*1.48f),6,Z);
    }
    for(float y:{y0+w,y1-w}) rivets(c,at(-hx+.08f,y,z+t*1.5f),at(hx-.08f,y,z+t*1.5f),9,Z);
    pad(c,at(.395f,.985f,z+.030f),{.056f,.044f,.012f},.006f,plastic);
    tube(trim,bent({at(.395f,.985f,z+.038f),at(.395f,.985f,z+.062f),at(.310f,.978f,z+.066f)},.015f,5),.0068f,alloy,12);
}

// Under the roof: white sheet with pressed swages and three bows, a lamp, visors, the mirror.
void Room::roofInside() {
    // The skin of the source dips and waves here; this one hangs a finger under it.
    auto height=[](float z){const float k=(z+.340f)*9.f,ramp=.2031f/9.f*(k>1?k:k<-1?0.f:.25f*sq(k+1));return 1.868f-ramp;};
    const float z0=-2.440f,z1=.292f,half=.790f;
    auto place=[&](float x,float z){const float a=std::fabs(x)/half;return at(x,height(z)-.012f*std::pow(a,6.f),z);};
    patch(c,14,26,-Y,suvCab::lining,[&](float u,float v){return place(half*(2*u-1),lerpf(z0,z1,v));});
    for(float s:{-1.f,1.f}) {    // folded flange along the gutter
        patch(c,2,26,X*s-Y,suvCab::lining,[&](float u,float v){const float z=lerpf(z0,z1,v);return place(s*half,z)+Vec3(s*.012f*u,.018f*u,0);});
        for(int i=0;i<24;++i) {const float z=lerpf(z0+.06f,z1-.05f,i/23.f);rivet(c,place(s*.772f,z),-Y,.0042f,suvCab::lining);}
    }
    for(int i=-3;i<=3;++i) for(int part=0;part<3;++part) {    // swages between the bows
        const float a=part==0?-2.340f:part==1?-1.660f:-1.060f,b=part==0?-1.840f:part==1?-1.180f:-.420f;
        std::vector<Vec3> line;
        for(int k=0;k<=4;++k) line.push_back(place(.205f*i,lerpf(a,b,k/4.f)));
        tube(c,line,.0150f,suvCab::lining,8,.0060f,Y);
    }
    for(float z:{-1.750f,-1.120f,-.310f}) {    // bows: a hat section riveted to the skin
        auto bow=[&](float t,float e,float dy){const float x=.785f*t;return place(x,z)+Vec3(0,-dy-.006f*std::pow(std::fabs(t),8.f),e);};
        patch(c,16,1,-Y,suvCab::lining,[&](float u,float v){return bow(2*u-1,lerpf(-.020f,.020f,v),.0150f);});
        for(float s:{-1.f,1.f}) {
            patch(c,16,1,Vec3(0,-.5f,s),suvCab::lining,[&](float u,float v){return bow(2*u-1,s*lerpf(.020f,.025f,v),.0150f-.0135f*v);});
            patch(c,16,1,-Y,suvCab::lining,[&](float u,float v){return bow(2*u-1,s*lerpf(.025f,.043f,v),.0015f);});
            for(int i=0;i<9;++i) rivet(c,bow(-.90f+.225f*i,s*.034f,.0015f),-Y,.0040f,suvCab::lining);
        }
    }
    // Lamp on the front bow: a chromed frame, a ribbed milky glass, a tumbler.
    const Vec3 lamp=place(0,-.310f)-Y*.0150f;
    pad(trim,lamp-Y*.0040f,{.060f,.0050f,.0270f},.004f,alloy);
    pillow(c,lamp-Y*.0120f+X*-.008f,{.044f,.0090f,.0210f},.0080f,flat,cream,{3,1,1},[](Vec3){return Vec3();});
    for(int i=-3;i<=3;++i) addBox(c,lamp-Y*.0210f+X*(-.008f+.0105f*i),{.0016f,.0010f,.0170f},flat,cream);
    pad(c,lamp-Y*.0110f+X*.0500f,{.0045f,.0050f,.0080f},.003f,bakelite);

    // Visors lie folded up against the slope of the roof, on a bent rod with a clip at the free end.
    const Quat tilt=Quat::rotX(.200f);
    for(float s:{-1.f,1.f}) {
        const Vec3 o=at(s*.385f,height(.165f)-.0250f,.165f);
        pillow(c,o,{.200f,.0095f,.0720f},.0088f,tilt,crash,{4,1,2},[](Vec3){return Vec3();});
        welt(c,o,{.200f,.0095f,.0720f},.0088f,tilt,1,-1.f,.0018f);
        auto p=[&](float x,float y,float z){return o+rotate(tilt,Vec3(x,y,z));};
        tube(trim,bent({p(-.215f,.018f,.066f),p(-.215f,.004f,.066f),p(-.180f,0,.066f),p(.180f,0,.066f),p(.215f,.004f,.066f),p(.215f,.018f,.066f)},.012f,4),.0040f,alloy,8);
        for(float e:{-1.f,1.f}) {
            pad(trim,p(e*.215f,.0190f,.066f),{.0120f,.0030f,.0150f},.002f,alloy,tilt);
            for(float k:{-1.f,1.f}) screw(trim,p(e*.215f,.0162f,.066f+k*.0095f),-Y,.0030f,steel);
        }
    }

    // Mirror on a stalk from the top of the windscreen frame.
    const Vec3 o=at(-.010f,1.612f,.262f);
    const Quat q=Quat::rotY(.16f)*Quat::rotX(.10f);
    tube(c,bent({at(-.010f,1.706f,.330f),at(-.010f,1.678f,.305f),o+Vec3(0,.012f,.018f)},.03f,5),.0062f,bakelite,10);
    pad(c,at(-.010f,1.706f,.334f),{.022f,.016f,.008f},.005f,bakelite);
    pillow(c,o+rotate(q,Vec3(0,0,.004f)),{.100f,.0265f,.0120f},.0115f,q,plastic,{8,2,1},[](Vec3){return Vec3();});
    patch(paint,12,5,rotate(q,-Z),{.39f,.52f,.63f},[&](float u,float v) {
        const float a=2*u-1,b=2*v-1;
        return o+rotate(q,Vec3(.0935f*a*(1-.03f*b*b),.0208f*b*(1-.10f*sq(sq(sq(a)))),-.0086f));
    });

    // The hooks that hold the windscreen up: a hinged eye and a wing nut in each corner.
    for(float s:{-1.f,1.f}) {
        const Vec3 k=at(s*.735f,1.268f,.5265f);
        pad(trim,k,{.017f,.016f,.0060f},.004f,steel);
        tube(trim,{k+Vec3(0,.002f,-.004f),k+Vec3(0,.030f,-.0400f)},.0052f,alloy,10);
        const Vec3 up=normalize(Vec3(0,.028f,-.036f)),nut=k+Vec3(0,.024f,-.0325f);
        lathe(trim,nut,up,{{0,0},{.0100f,0},{.0085f,.010f},{0,.011f}},alloy,14);
        for(float e:{-1.f,1.f}) pillow(trim,nut+up*.0100f+X*(e*.0135f),{.0085f,.0075f,.0022f},.0020f,Quat::rotZ(e*.5f)*Quat::rotX(-.9f),alloy,{1,1,1},[](Vec3){return Vec3();});
    }
}

// Door posts in painted sheet, with the belts of the front seats on them.
void Room::posts() {
    for(float s:{-1.f,1.f}) {
        const Vec3 in=X*-s;
        // Behind the front door, and behind the rear one down to the wheel box.
        pad(paint,at(s*.872f,.910f,-.3080f),{.062f,.315f,.0430f},.008f,enamel);
        pad(paint,at(s*.905f,1.000f,-1.1250f),{.040f,.240f,.0360f},.008f,enamel);
        rivets(paint,at(s*.810f,.66f,-.2780f),at(s*.810f,1.18f,-.2780f),7,in,.0042f,enamel);
        rivets(paint,at(s*.865f,.86f,-1.1250f),at(s*.865f,1.20f,-1.1250f),6,in,.0042f,enamel);
        // The outer edge of the wheel box is lit like the wall beside it in the source, a white
        // corner by the door. A folded strip lies over it.
        pad(paint,at(s*.8968f,.8803f,-1.0240f),{.0148f,.0026f,.0690f},.0012f,enamel,Quat::rotX(-.0366f));
        rivets(paint,at(s*.8968f,.8844f,-.9750f),at(s*.8968f,.8810f,-1.0700f),3,Y,.0036f,enamel);
        // The skin under the rear side windows: a rail and a row of rivets over a pressed swage.
        rivets(paint,at(s*.8705f,1.180f,-1.250f),at(s*.8705f,1.180f,-2.330f),18,in,.0042f,enamel);

        // Belt: a reel on the post, a loop at the shoulder, webbing between, a plate waiting on it.
        const float z=-.3080f,x=s*.8010f;
        pillow(c,at(x-s*.006f,.705f,z),{.0240f,.0400f,.0340f},.0100f,flat,plastic,{1,2,2},[](Vec3){return Vec3();});
        pad(trim,at(s*.8085f,.755f,z),{.0030f,.0200f,.0200f},.002f,steel);
        bolt(trim,at(s*.8055f,.765f,z),in,.0062f);
        const float yTop=1.470f;
        auto strap=[&](Vec3 a,Vec3 b,float w){
            const Vec3 along=normalizeSafe(b-a,Y),across=Z;
            for(float e:{-1.f,1.f}) patch(c,2,10,in*e,webbing,[&](float u,float v){return lerp(a,b,v)+across*(w*(2*u-1))+in*(e*.0009f+.0020f*std::sin(PI*v));});
            for(float e:{-1.f,1.f}) tube(c,{a+across*(e*w)+in*.0004f,b+across*(e*w)+in*.0004f},.0013f,webbing,6);
            (void)along;
        };
        strap(at(x-s*.0100f,.742f,z),at(x-s*.0135f,yTop-.004f,z),.0225f);
        strap(at(x-s*.0190f,yTop-.004f,z),at(x-s*.0190f,.800f,z),.0225f);
        // Loop: a chromed slot on a swivelling plate.
        pad(trim,at(x+s*.0050f,yTop+.040f,z),{.0030f,.0300f,.0150f},.002f,steel);
        bolt(trim,at(x+s*.0020f,yTop+.050f,z),in,.0072f);
        tube(trim,bent({at(x-s*.0160f,yTop+.018f,z-.032f),at(x-s*.0160f,yTop+.018f,z+.032f),at(x-s*.0160f,yTop-.006f,z+.032f),at(x-s*.0160f,yTop-.006f,z-.032f)},.009f,4,true),.0038f,alloy,8,0,Y,true);
        tube(trim,{at(x,yTop+.034f,z),at(x-s*.0160f,yTop+.018f,z)},.0060f,steel,8,.0030f,Z);
        // Tongue halfway down, its black heel holds it on the webbing.
        const float ty=1.055f;
        pillow(c,at(x-s*.0205f,ty,z),{.0070f,.0130f,.0310f},.0060f,flat,bakelite,{1,1,2},[](Vec3){return Vec3();});
        pad(trim,at(x-s*.0215f,ty-.030f,z),{.0014f,.0220f,.0120f},.001f,alloy);
        // The end goes to the sill; the buckle stands beside the seat box lid.
        pad(trim,at(x-s*.0150f,.7920f,z),{.0060f,.0110f,.0260f},.003f,steel);
        const Vec3 b=at(s*.1650f,.735f,-.235f);
        tube(c,{b-Y*.030f,b+Vec3(-s*.002f,.055f,.020f)},.0110f,webbing,8,.0030f,Z);
        pillow(c,b+Vec3(-s*.003f,.075f,.027f),{.0105f,.0270f,.0170f},.0060f,Quat::rotX(.33f),bakelite,{1,2,1},[](Vec3){return Vec3();});
        pad(c,b+Vec3(-s*.003f,.0985f,.0350f),{.0062f,.0060f,.0110f},.003f,redKnob,Quat::rotX(.33f));
    }
}

// The source has no exhaust. The long station wagon lets its pipe out on the left, between the
// mud flap and the step; assets/cars/pipes/SUV.txt names the same end for the smoke.
void Room::exhaust() {
    const Vec3 scale(.150f,.136f,.124f),end=at(-.516f,.345f,-2.520f),out=normalize(Vec3(0,-.174f,-.985f));
    const auto line=bent({at(end.x,.470f,-1.920f),at(end.x,.383f,-2.040f),end-out*.180f,end-out*.050f},.060f,6);
    tube(trim,line,.0245f,scale,18);
    // The open end: a wall two and a half millimetres thick, soot inside.
    lathe(trim,end-out*.052f,out,{{.0245f,0},{.0245f,.0512f},{.0238f,.0520f},{.0226f,.0520f},{.0220f,.0512f}},scale,18);
    lathe(c,end-out*.0008f,out,{{.0220f,0},{.0220f,-.0480f},{0,-.0480f}},shadow,18);
    // Hung from the floor on a strap, with a clamp round the pipe.
    const Vec3 hold=end-out*.200f;
    lathe(trim,hold-out*.011f,out,{{.0245f,0},{.0268f,0},{.0268f,.022f},{.0245f,.022f}},steel,18);
    pad(trim,hold+Y*.0440f,{.0100f,.0220f,.0016f},.0010f,steel);
    bolt(trim,hold+Vec3(0,.034f,-.0016f),Z*-1.f,.0050f);
}

void Room::build() {
    lining();
    bulkhead();
    floors();
    shelf();
    binnacle();
    auxiliary();
    column();
    rim();
    pedals();
    seatBox();
    for(float s:{-1.f,1.f}) frontSeat(s*.4050f,.2360f);
    frontSeat(0,.1560f);
    secondRow();
    benches();
    levers();
    for(float s:{-1.f,1.f}) {
        Mesh& panel=m.panel[s<0?PanelDoorL:PanelDoorR];
        door(panel,panel,s,-.262f,.580f,true);
        door(c,c,s,-1.092f,-.350f,false);
    }
    tailDoor();
    roofInside();
    posts();
    exhaust();
    using C=Cover;
    m.live.covers={
        {alloy,int(C::Brushed)},{alloyDull,int(C::Brushed)},{steel,int(C::Brushed)},{vinyl,int(C::Hide)},{pleat,int(C::Hide)},
        {piping,int(C::Hide)},{crash,int(C::Hide)},{plastic,int(C::Polymer)},{mat,int(C::Polymer)},{rubber,int(C::Polymer)},
        {bakelite,int(C::Lacquer)},{redKnob,int(C::Lacquer)},{yellowKnob,int(C::Lacquer)},{webbing,int(C::Cloth)},{suvCab::lining,int(C::Polymer)},
        {cream,int(C::Lacquer)},{shadow,int(C::Polymer)}
    };
}

// The car in traffic had the shared dashboard, deeper than this car has room for: it stood out
// over the bonnet in front of the upright windscreen. Plain boxes where the near car has its parts.
void distant(Design& d) {
    auto drop=[](Mesh& m,std::initializer_list<Vec3> colours) {
        size_t kept=0;
        for(size_t i=0;i<m.idx.size();i+=3) {
            bool out=false;
            for(Vec3 k:colours) out|=lengthSq(m.verts[m.idx[i]].col-k)<1e-6f;
            if(!out) for(int k=0;k<3;++k) m.idx[kept++]=m.idx[i+k];
        }
        m.idx.resize(kept);
    };
    drop(d.m.cabin,{d.leather,graphite});
    drop(d.m.metal,{silver});
    Mesh &c=d.m.cabin,&painted=d.m.shell;
    auto box=[&](Mesh& m,float x,float y,float z,Vec3 h,Vec3 col,float lean=0){addBox(m,{x,d.g+y,z},h,Quat::rotX(lean),col);};
    box(painted,0,.930f,.625f,{.880f,.345f,.012f},enamel);
    box(painted,0,1.105f,.535f,{.870f,.012f,.080f},enamel);
    box(c,0,1.108f,.458f,{.855f,.020f,.026f},crash);
    box(c,0,.988f,.458f,{.855f,.020f,.024f},crash);
    box(c,d.cab.wheelHub.x,1.196f,.520f,{.158f,.074f,.060f},plastic,.36f);
    box(painted,0,.655f,-.027f,{.878f,.053f,.259f},enamel);
    for(int i=-1;i<=1;++i) {
        const float x=.405f*i,half=i?.236f:.156f;
        box(c,x,.760f,.042f,{half,.047f,.230f},vinyl,-.060f);
        box(c,x,1.032f,-.296f,{half,.205f,.044f},vinyl,-.215f);
        box(c,.3945f*i,.843f,-.900f,{.193f,.044f,.215f},vinyl,-.045f);
        box(c,.3945f*i,1.085f,-1.150f,{.193f,.190f,.040f},vinyl,-.150f);
        if(!i) continue;
        box(c,.665f*i,.915f,-1.870f,{.168f,.036f,.530f},vinyl);
        box(c,.818f*i,1.092f,-1.870f,{.032f,.115f,.530f},vinyl);
        box(d.m.metal,.512f*i,.865f,-1.870f,{.006f,.014f,.526f},alloy);
        box(d.m.metal,.520f*i,.730f,-1.400f,{.011f,.130f,.011f},alloy);
        box(d.m.metal,.520f*i,.730f,-2.340f,{.011f,.130f,.011f},alloy);
    }
    box(painted,0,.697f,-.925f,{.592f,.098f,.225f},enamel);
}
} // namespace suvCab

template<> struct OwnCabin<CarKind::SUV> {
    static constexpr Own kind = Own::Whole;
    static void build(Design& d) { suvCab::Room(d).build(); }
    static void body(Design& d) { if(!d.close) suvCab::distant(d); }
};
