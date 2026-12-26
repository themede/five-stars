// CityBus: the driver's place, after the Etalon A079 bus. Model assets/cars/citybus.glb.
// The passenger part, its rails and the partition come in with the body; everything the
// driver sits on, looks at and touches is made here, in body metres with y from the road.
namespace citybusCab {
using dialPrint::stroke;
using dialPrint::dialNumber;
using Path=std::vector<Vec3>;
const Vec3 desk(.158f,.165f,.172f), low(.088f,.093f,.099f), plate(.030f,.032f,.036f);
const Vec3 black(.011f,.012f,.014f), gloss(.009f,.012f,.016f), steel(.47f,.51f,.57f);
const Vec3 vinyl(.060f,.063f,.068f), welt(.024f,.026f,.029f), thread(.23f,.24f,.25f);
const Vec3 cloth(.040f,.078f,.170f), clothEdge(.066f,.074f,.090f), web(.036f,.038f,.042f);
const Vec3 cream(.740f,.723f,.620f), laminate(.330f,.352f,.365f), mat(.050f,.053f,.057f);
const Vec3 yellow(.86f,.47f,.020f), signal(.62f,.018f,.010f), leaf(.05f,.42f,.12f);
const Vec3 print(.88f,.93f,.88f), dim(.40f,.45f,.44f), dusk(.030f,.034f,.036f), brass(.60f,.41f,.14f);

// A grid with its own outward direction at every place, for shapes that go all the way round.
template<class Point,class Out>
void skin(Mesh& m,int nu,int nv,Vec3 color,Point point,Out out) {
    const uint32_t base=uint32_t(m.verts.size()),row=nu+1;
    for(int j=0;j<=nv;++j)for(int i=0;i<=nu;++i) {
        SimpleVertex v{};
        v.pos=point(float(i)/nu,float(j)/nv);
        v.col=color; v.uv[0]=v.pos.x+v.pos.z; v.uv[1]=v.pos.y;
        m.verts.push_back(v);
    }
    for(int j=0;j<nv;++j)for(int i=0;i<nu;++i) {
        const uint32_t a=base+j*row+i;
        const Vec3 n=out((i+.5f)/nu,(j+.5f)/nv);
        emitTri(m,a,a+1,a+row,n);
        emitTri(m,a+1,a+row+1,a+row,n);
    }
}
// Rings one after another; ring(u,angle) is a point, u runs along the piece.
template<class Ring> void loft(Mesh& m,int n,int k,Vec3 color,Ring ring,bool caps=true) {
    const uint32_t base=uint32_t(m.verts.size());
    std::vector<Vec3> mid(n+1);
    for(int i=0;i<=n;++i)for(int j=0;j<k;++j) {
        SimpleVertex v{};
        v.pos=ring(float(i)/n,TWO_PI*j/k);
        v.col=color; v.uv[0]=v.pos.x+v.pos.z; v.uv[1]=v.pos.y;
        m.verts.push_back(v);
        mid[i]+=v.pos*(1.f/k);
    }
    for(int i=0;i<n;++i)for(int j=0;j<k;++j) {
        const uint32_t a=base+i*k+j,b=base+i*k+(j+1)%k,c=b+k,d=a+k;
        const Vec3 out=(m.verts[a].pos+m.verts[b].pos+m.verts[c].pos+m.verts[d].pos)*.25f-(mid[i]+mid[i+1])*.5f;
        emitTri(m,a,b,c,out);
        emitTri(m,a,c,d,out);
    }
    if(caps)for(int end=0;end<2;++end) {
        const int i=end?n:0;
        const Vec3 out=end?mid[n]-mid[n-1]:mid[0]-mid[1];
        const uint32_t first=uint32_t(m.verts.size());
        SimpleVertex v{};
        v.col=color; v.pos=mid[i]; m.verts.push_back(v);
        for(int j=0;j<k;++j) {v.pos=ring(float(i)/n,TWO_PI*j/k);m.verts.push_back(v);}
        for(int j=0;j<k;++j)emitTri(m,first,first+1+j,first+1+(j+1)%k,out);
    }
}
float super(float t,float power) {return std::copysign(std::pow(std::fabs(t),power),t);}

// Corners of a bent tube, each rounded with the same radius.
Path bend(const Path& corner,float r,int steps=6) {
    Path p{corner.front()};
    for(size_t i=1;i+1<corner.size();++i) {
        const Vec3 a=corner[i-1]-corner[i],b=corner[i+1]-corner[i];
        const float k=std::min(r,.49f*std::min(length(a),length(b)));
        const Vec3 s=corner[i]+normalize(a)*k,e=corner[i]+normalize(b)*k;
        for(int j=0;j<=steps;++j) {
            const float t=float(j)/steps;
            p.push_back(lerp(lerp(s,corner[i],t),lerp(corner[i],e,t),t));
        }
    }
    p.push_back(corner.back());
    return p;
}
void hose(Mesh& m,const Path& p,float r,Vec3 color,int k=12) {
    const int n=int(p.size())-1;
    std::vector<Vec3> u(n+1),v(n+1);
    for(int i=0;i<=n;++i) {
        const Vec3 t=normalizeSafe(p[std::min(i+1,n)]-p[std::max(i-1,0)],Y);
        const Vec3 from=i?u[i-1]:std::fabs(t.y)<.9f?cross(t,Y):cross(t,X);
        u[i]=normalizeSafe(from-t*dot(from,t),X);
        v[i]=cross(t,u[i]);
    }
    loft(m,n,k,color,[&](float s,float a){
        const int i=int(s*n+.5f);
        return p[i]+(u[i]*std::cos(a)+v[i]*std::sin(a))*r;
    });
}
// A sheet with rounded corners and a soft edge. Its face is at p and looks along -Z of q.
void slab(Mesh& m,Vec3 p,Quat q,float w,float h,float r,float thick,Vec3 color,float soft=.0025f) {
    soft=std::min(soft,.45f*thick);
    r=std::max(std::min(r,.98f*std::min(w,h)),soft+.0004f);
    constexpr int quarter=6,k=4*(quarter+1);
    auto rim=[&](int j,float in) {
        const int c=j/(quarter+1);
        const float a=HALF_PI*(c+float(j%(quarter+1))/quarter);
        const float sx=c==0||c==3?1.f:-1.f,sy=c<2?1.f:-1.f;
        return Vec3(sx*(w-r)+(r-in)*std::cos(a),sy*(h-r)+(r-in)*std::sin(a),0);
    };
    const float in[]={soft,.3f*soft,0,0,.3f*soft,soft};
    const float z[]={0,.3f*soft,soft,thick-soft,thick-.3f*soft,thick};
    const uint32_t base=uint32_t(m.verts.size());
    SimpleVertex v{};
    v.col=color;
    auto put=[&](Vec3 a){v.pos=p+rotate(q,a);v.uv[0]=a.x;v.uv[1]=a.y;m.verts.push_back(v);};
    for(int i=0;i<6;++i)for(int j=0;j<k;++j)put(rim(j,in[i])+Z*z[i]);
    for(int i=0;i<5;++i)for(int j=0;j<k;++j) {
        const uint32_t a=base+i*k+j,b=base+i*k+(j+1)%k;
        const Vec3 out=rotate(q,rim(j,0)-Vec3(j/(quarter+1)==0||j/(quarter+1)==3?w-r:r-w,j/(quarter+1)<2?h-r:r-h,0)+Z*(i<2?-r*.5f:i>2?r*.5f:0.f));
        const Vec3 face=j%(quarter+1)==quarter?rotate(q,rim(j,0)+rim((j+1)%k,0)):out;
        emitTri(m,a,b,b+k,face);
        emitTri(m,a,b+k,a+k,face);
    }
    for(int back=0;back<2;++back) {
        const uint32_t f=uint32_t(m.verts.size());
        put(Z*(back?thick:0.f));
        for(int j=0;j<k;++j)put(rim(j,soft)+Z*(back?thick:0.f));
        for(int j=0;j<k;++j)emitTri(m,f,f+1+j,f+1+(j+1)%k,rotate(q,Z*(back?1.f:-1.f)));
    }
}
void ball(Mesh& m,Vec3 p,Vec3 r,Vec3 color,int k=20) {
    skin(m,k,k/2,color,[&](float u,float v){
        const float a=TWO_PI*u,b=PI*(v-.5f);
        return p+Vec3(r.x*std::cos(a)*std::cos(b),r.y*std::sin(b),r.z*std::sin(a)*std::cos(b));
    },[&](float u,float v){
        const float a=TWO_PI*u,b=PI*(v-.5f);
        return Vec3(std::cos(a)*std::cos(b),std::sin(b),std::sin(a)*std::cos(b));
    });
}
void screw(Mesh& m,Vec3 p,Vec3 n,float r=.0042f) {
    disc(m,p+n*.0009f,n,r,steel,12);
    const Vec3 a=normalizeSafe(cross(n,Y+X*.4f),X),b=cross(n,a);
    stroke(m,n,p+n*.0013f-a*r*.7f,p+n*.0013f+a*r*.7f,r*.28f,black);
    stroke(m,n,p+n*.0013f-b*r*.7f,p+n*.0013f+b*r*.7f,r*.28f,black);
}
// Signs on the switches: strokes on a grid of ten by ten.
struct Bit {signed char a,b,c,d;};
const std::vector<Bit>& sign(int i) {
    static const std::vector<Bit> all[]={
        {{-4,-3,-4,3},{-4,3,0,2},{0,2,0,-2},{0,-2,-4,-3},{1,2,5,3},{1,0,5,0},{1,-2,5,-3}},          // main beam
        {{-3,-3,3,-3},{3,-3,0,4},{0,4,-3,-3},{0,-1,0,2}},                                          // hazard
        {{-4,0,4,0},{0,-4,0,4},{-3,-3,3,3},{-3,3,3,-3}},                                           // fan
        {{-3,-4,-3,4},{-3,4,3,4},{3,4,3,-4},{3,-4,-3,-4},{0,-4,0,4}},                               // doors
        {{-4,1,-2,3},{-2,3,2,3},{2,3,4,1},{0,-4,3,2},{-3,-3,3,-3}},                                 // wiper
        {{-3,-4,-1,0},{-1,0,-3,4},{0,-4,2,0},{2,0,0,4},{3,-4,5,0},{5,0,3,4}},                       // heating
        {{-3,1,3,1},{3,1,1,4},{1,4,-1,4},{-1,4,-3,1},{0,-1,0,-4},{-3,-1,-4,-3},{3,-1,4,-3}},        // light inside
        {{-4,-2,-4,2},{-4,2,-1,2},{-1,2,3,4},{3,4,3,-4},{3,-4,-1,-2},{-1,-2,-4,-2}},                // horn, speaker
        {{-4,-2,4,-2},{-4,-2,-2,2},{-2,2,2,2},{2,2,4,-2},{-4,4,4,4}},                               // mirror
        {{-4,-3,4,-3},{4,-3,4,3},{4,3,-4,3},{-4,3,-4,-3},{-2,0,2,0}},                               // route board
        {{-2,-4,-2,0},{-2,0,1,4},{-2,0,3,0},{3,0,3,-4}},                                           // kneeling, stop
        {{-3,-2,-3,3},{-3,3,2,3},{2,3,2,-2},{2,-2,-3,-2},{2,1,4,1},{4,1,4,-3}},                     // fuel, pump
        {{0,4,0,-1},{-2,-3,0,-1},{0,-1,2,-3},{2,-3,-2,-3},{1,3,3,3},{1,1,3,1}},                     // coolant
        {{-4,-3,4,-3},{4,-3,4,2},{4,2,-4,2},{-4,2,-4,-3},{0,2,0,4},{-2,4,2,4}},                     // air tank
        {{-4,-3,2,-3},{2,-3,4,2},{4,2,1,0},{1,0,-4,0},{-4,0,-4,-3},{-2,0,-2,2},{-3,2,-1,2}}         // oil can
    };
    return all[unsigned(i)%(sizeof(all)/sizeof(all[0]))];
}

// The plan of the desk: straight in front of the driver, both ends turned towards him.
struct Plan {
    static constexpr float rake=.50f, half=.61f;
    static constexpr int count=122;
    Vec3 mid,p[2*count+1];
    static float yaw(float e) {return (e<0?-.54f:.50f)*smooth((std::fabs(e)-.318f)/.092f);}
    explicit Plan(Vec3 o):mid(o) {
        const float h=half/count;
        p[count]=o;
        for(int i=0;i<count;++i) {
            p[count+i+1]=p[count+i]+rotate(Quat::rotY(yaw((i+.5f)*h)),X)*h;
            p[count-i-1]=p[count-i]-rotate(Quat::rotY(yaw(-(i+.5f)*h)),X)*h;
        }
    }
    Vec3 line(float e) const {
        const float t=clampf((e/half+1)*count,0.f,2*count-.001f);
        const int i=int(t);
        return lerp(p[i],p[i+1],t-i);
    }
    Quat face(float e) const {return Quat::rotY(yaw(e))*Quat::rotX(rake);}
    Vec3 out(float e) const {return rotate(face(e),-Z);}
    Vec3 on(float e,float t,float lift=0.f) const {return line(e)+rotate(face(e),Vec3(0,t,-lift));}
};

struct Cab {
    Design& d;
    CarBody::CityModel& m;
    Mesh &c,&b;
    float g;
    Vec3 hip,hub,axis;
    Plan plan;
    static constexpr float e0=-.592f,e1=.572f;      // ends of the desk along its plan
    static constexpr float floorY=1.003f,podium=1.106f,coverY=1.322f;
    explicit Cab(Design& x):d(x),m(x.m),c(x.m.cabin),b(x.m.glow),g(x.g),hip(x.cab.hip),hub(x.cab.wheelHub),
        axis(rotate(x.cab.wheelRot,Z)),plan({x.cab.hip.x,x.g+1.660f,x.cab.hip.z+.655f}) {}
    Vec3 at(float x,float y,float z) const {return {x,g+y,z};}
    // The lower edge of the windscreen, from inside.
    static float glassZ(float x) {return 3.109f-.0565f*x*x;}
    // Inner sheet of the two walls beside the front seats, looking into the bus.
    static Quat wallRot(float s) {return Quat::rotY(-s*-1.f*(HALF_PI-.1415f)*1.f);}
    Vec3 wall(float s,float y,float z,float lift=0.f) const {
        const float x=(s<0?1.048f:1.027f)-.1425f*(z-2.5f);
        return at(s*x,y,z)+rotate(wallRot(s),-Z)*lift;
    }
    void signOn(Mesh& to,Vec3 p,Quat q,int i,float size,Vec3 color) const {
        for(const Bit& s:sign(i))
            stroke(to,rotate(q,-Z),p+rotate(q,Vec3(s.a,s.b,0)*(.1f*size)),p+rotate(q,Vec3(s.c,s.d,0)*(.1f*size)),.10f*size,color);
    }
    void rocker(Vec3 p,Quat q,int icon,Vec3 lamp,bool down=false) {
        auto o=[&](float x,float y,float z){return p+rotate(q,Vec3(x,y,-z));};
        slab(c,o(0,0,.0035f),q,.0150f,.0245f,.0035f,.010f,black,.0015f);
        const float tip=down?-.19f:.19f;
        pad(c,o(0,.0100f,.0055f+(down?.0015f:0.f)),{.0117f,.0108f,.0052f},.0022f,low,q*Quat::rotX(tip*.35f));
        pad(c,o(0,-.0100f,.0055f+(down?0.f:.0015f)),{.0117f,.0108f,.0052f},.0022f,low,q*Quat::rotX(tip));
        const Quat top=q*Quat::rotX(tip*.35f),foot=q*Quat::rotX(tip);
        signOn(b,o(0,.0100f,.0055f+(down?.0015f:0.f))+rotate(top,Vec3(0,-.0010f,-.0057f)),top,icon,.0118f,dim);
        const Vec3 eye=o(0,-.0100f,.0055f+(down?0.f:.0015f))+rotate(foot,Vec3(0,-.0050f,-.0057f)),wide=rotate(foot,X)*.0055f;
        stroke(b,rotate(foot,-Z),eye-wide,eye+wide,.0036f,lamp);
    }
    void button(Vec3 p,Quat q,float r,Vec3 color,int icon) {
        const Vec3 n=rotate(q,-Z);
        addCyl(c,p,p+n*.007f,r+.0045f,black,24);
        disc(c,p+n*.007f,n,r+.0045f,black,24);
        sweepArc(p+n*.007f,n,rotate(q,X),rotate(q,Y),r+.0028f,0,TWO_PI,28,.0016f,.0016f,steel,m.metal);
        addCyl(c,p,p+n*.0125f,r,color,24);
        skin(c,24,4,color,[&](float u,float v){
            const float a=TWO_PI*u;
            return p+rotate(q,Vec3(r*v*std::cos(a),r*v*std::sin(a),-.0125f-.0022f*(1-v*v)));
        },[&](float,float){return n;});
        signOn(b,p+n*.0152f,q,icon,r*1.15f,print);
    }
    void knob(Vec3 p,Quat q,float r,float deep,int marks) {
        const Vec3 n=rotate(q,-Z);
        disc(c,p+n*.0012f,n,r*1.35f,black,28);
        for(int i=0;i<marks;++i) {
            const float a=-2.2f+4.4f*i/(marks-1);
            const Vec3 t=rotate(q,Vec3(std::sin(a),std::cos(a),0));
            stroke(b,n,p+n*.0018f+t*(r*1.48f),p+n*.0018f+t*(r*1.76f),.0012f,dim);
        }
        loft(c,2,28,low,[&](float u,float a){
            const float k=r*(1-.10f*u)*(1+.035f*std::cos(14*a));
            return p+rotate(q,Vec3(k*std::cos(a),k*std::sin(a),-deep*u));
        });
        stroke(b,n,p+n*(deep+.0006f)+rotate(q,Vec3(-r*.2f,r*.3f,0)),p+n*(deep+.0006f)+rotate(q,Vec3(-r*.55f,r*.75f,0)),.0022f,print);
    }
    void louvre(Vec3 p,Quat q,float w,float h,int blades) {
        const Vec3 n=rotate(q,-Z);
        slab(c,p+n*.0050f,q,w,h,.010f,.018f,low,.0035f);
        slab(c,p+n*.0056f,q,w-.008f,h-.008f,.006f,.004f,black,.001f);
        for(int i=0;i<blades;++i)
            pad(c,p+n*.0075f+rotate(q,Y)*((i+.5f-.5f*blades)*2*(h-.010f)/blades),{w-.010f,.0024f,.0068f},.0018f,desk,q*Quat::rotX(-.45f));
        for(float x:{-.35f,.35f})pad(c,p+n*.0105f+rotate(q,X)*(x*w),{.0030f,.0075f,.0050f},.0024f,black,q);
    }

    void reline();
    void ground();
    void engine();
    void panel();
    void dials();
    void switches();
    void cowl();
    void wheel(Mesh& w);
    void column();
    void pedals();
    void seat();
    void lever();
    void gate();
    void sideDoor();
    void rightWall();
    void overhead();
    void money();
    void live();
};

// The body is painted on both sides. Inside, a bus has light laminate and a rubber floor:
// give those triangles their own vertices, the outside keeps the enamel.
void Cab::reline() {
    // The source has a plain box where the engine cover goes.
    {
        std::vector<uint32_t> keep;
        keep.reserve(m.shell.idx.size());
        for(size_t i=0;i<m.shell.idx.size();i+=3) {
            bool box=true;
            for(int k=0;k<3;++k) {
                const Vec3 p=m.shell.verts[m.shell.idx[i+k]].pos;
                box=box && p.x>-.30f && p.x<.36f && p.y-g>.72f && p.y-g<1.36f && p.z>2.66f && p.z<3.112f;
            }
            if(!box)keep.insert(keep.end(),{m.shell.idx[i],m.shell.idx[i+1],m.shell.idx[i+2]});
        }
        m.shell.idx.swap(keep);
    }
    // The driver sees the back of the route card: plain board.
    for(size_t i=0,count=c.idx.size();i<count;i+=3) {
        const Vec3 a=c.verts[c.idx[i]].pos,e=c.verts[c.idx[i+1]].pos,f=c.verts[c.idx[i+2]].pos,p=(a+e+f)*(1.f/3);
        if(p.x<.15f || p.x>.50f || p.y-g<1.58f || p.y-g>1.87f || p.z<2.90f || normalizeSafe(cross(e-a,f-a),Y).z>.3f)continue;
        for(int k=0;k<3;++k) {
            SimpleVertex v=c.verts[c.idx[i+k]];
            v.col=Vec3(.36f,.33f,.27f); v.uv[0]=-float(Cover::Polymer);
            c.idx[i+k]=uint32_t(c.verts.size());
            c.verts.push_back(v);
        }
    }
    for(Mesh* skinned:{&m.shell,&m.panel[PanelDoorL],&m.panel[PanelDoorR]}) {
        const size_t count=skinned->idx.size();
        auto give=[&](size_t i,Vec3 color,float tag) {
            for(int k=0;k<3;++k) {
                SimpleVertex v=skinned->verts[skinned->idx[i+k]];
                v.col=color;
                if(tag<0)v.uv[0]=tag;
                skinned->idx[i+k]=uint32_t(skinned->verts.size());
                skinned->verts.push_back(v);
            }
        };
        for(size_t i=0;i<count;i+=3) {
            const uint32_t* t=&skinned->idx[i];
            const Vec3 a=skinned->verts[t[0]].pos,e=skinned->verts[t[1]].pos,f=skinned->verts[t[2]].pos;
            Vec3 p=(a+e+f)*(1.f/3);
            p.y-=g;
            const Vec3 n=normalizeSafe(cross(e-a,f-a),Y);
            if(!enamelVertex(skinned->verts[t[0]])) {
                continue;
            }
            if(p.z<-3.235f || p.z>3.125f || p.y<.58f || p.y>3.17f)continue;
            const Vec3 away(p.x,p.y-1.9f,p.z>2.6f?p.z-2.5f:p.z<-2.8f?p.z+2.7f:0.f);
            const bool floor=n.y>.55f && p.y<1.06f && std::fabs(p.x)<1.10f;
            const bool screen=p.z>1.74f && p.z<1.79f;
            const bool within=std::fabs(p.x)<.955f && p.y>.93f && p.y<3.02f && p.z<2.70f && p.z>-3.f;
            const bool across=std::fabs(n.z)>.5f && std::fabs(p.x)<1.116f && p.y>.93f && p.z<2.70f;
            // Narrow bevels that face the room are the lining's, and so is a fold behind the driver's door.
            const float outer=p.x<0?-n.x:n.x;
            const bool room=outer<-.5f && std::fabs(p.x)<1.112f && p.y>.93f && p.y<3.02f && p.z<2.70f ||
                p.x<-1.09f && p.x>-1.10f && p.y>1.60f && p.y<1.63f && p.z>1.89f && p.z<1.999f && n.z<.5f;
            if(room) {give(i,cream,0.f);continue;}
            if(!floor && !within && !across && (dot(n,away)>=-.05f || p.y<.60f || std::fabs(n.y)>.55f && std::fabs(p.x)>1.09f))continue;
            // Door jambs and the outer edges of the pillars belong to the outside.
            if(!floor && !screen && std::fabs(p.x)>1.045f && (outer>.25f || std::fabs(n.z)>.4f || std::fabs(n.y)>.7f))continue;
            if(!screen && std::fabs(p.x)>.90f && outer>.25f)continue;
            const bool front=p.y<1.53f && p.z>2.90f;
            const bool pole=within && !screen && std::fabs(p.x)<.80f && p.z>-2.95f;
            give(i,floor?mat:front?low:pole?silver*.8f:cream,floor || front?-float(Cover::Polymer):0.f);
        }
    }
}

// Rubber floor over the hump of the front axle, a raised board for the driver's feet.
void Cab::ground() {
    const float rear=1.655f,left=2.590f,right=2.440f;
    // The two front walls close in towards the windscreen; stay just inside their skin.
    auto edge=[&](float s,float z){return s*std::min(1.098f,(s<0?1.056f:1.035f)-.1425f*(z-2.5f));};
    patch(c,2,6,Y,mat,[&](float u,float v){const float z=lerpf(rear,left,v);return at(lerpf(edge(-1,z),-.10f,u),floorY,z);});
    patch(c,2,6,Y,mat,[&](float u,float v){const float z=lerpf(rear,right,v);return at(lerpf(-.10f,edge(1,z),u),floorY,z);});
    patch(c,2,1,-Z,mat,[&](float u,float v){return at(lerpf(-1.098f,1.098f,u),lerpf(.925f,floorY,v),rear);});
    patch(c,2,3,Z,mat,[&](float u,float v){return at(lerpf(.30f,edge(1,right),u),lerpf(.78f,floorY,v),right);});
    for(float x=-1.02f;x<-.20f;x+=.034f)addBox(c,at(x,floorY+.001f,.5f*(1.80f+left-.02f)),{.0042f,.0018f,.5f*(left-.02f-1.80f)},flat,low);
    for(float x=.37f;x<1.03f;x+=.034f)addBox(c,at(x,floorY+.001f,.5f*(rear+right)),{.0042f,.0018f,.5f*(right-rear)-.045f},flat,low);
    // Edges of the steps: a metal angle with a yellow strip.
    auto nosing=[&](float x0,float x1,float y,float z,float s) {
        const float x=.5f*(x0+x1),w=.5f*(x1-x0);
        pad(m.metal,at(x,y+.0015f,z-s*.019f),{w,.0035f,.022f},.003f,aluminium);
        pad(m.metal,at(x,y-.012f,z+s*.0025f),{w,.017f,.0035f},.003f,aluminium);
        addBox(c,at(x,y+.0056f,z-s*.018f),{w-.004f,.0010f,.011f},flat,yellow);
    };
    nosing(-1.09f,1.07f,floorY,rear,-1);
    nosing(.345f,1.035f,floorY,right,1);
    // The well in front of the other seat: a ribbed mat and a lining up to the shelf.
    slab(c,at(.680f,.797f,2.690f),Quat::rotX(HALF_PI),.325f,.215f,.030f,.010f,low,.003f);
    for(float x=.385f;x<.99f;x+=.034f)addBox(c,at(x,.7985f,2.690f),{.0042f,.0018f,.190f},flat,mat);
    auto lining=[&](float u,float v){
        const float z=lerpf(2.905f,3.030f,smooth(v*1.4f))+.045f*v*v;
        return at(lerpf(.300f,1.024f-.1425f*(z-2.5f),u),lerpf(.788f,1.405f,v),z);
    };
    skin(c,6,14,low,lining,[](float,float){return Y*.4f-Z;});
    // The wall goes on past the panel to the front.
    skin(c,6,4,cream,[&](float u,float v){const float z=lerpf(2.870f,3.095f,u);return at(1.021f-.1425f*(z-2.5f),lerpf(.790f,1.480f,v),z);},[](float,float){return -X;});
    for(float v:{.32f,.64f})hose(c,bend({lining(.03f,v),lining(.985f,v)},.01f,2),.0045f,black,8);
    // The board: a sloped riser, the top and the toe board up to the front wall.
    patch(c,2,3,Y-Z,mat,[&](float u,float v){const float z=lerpf(left-.01f,left+.045f,v);return at(lerpf(edge(-1,z),-.20f,u),lerpf(floorY,podium,v),z);});
    patch(c,2,3,Y,mat,[&](float u,float v){const float z=lerpf(left+.045f,2.985f,v);return at(lerpf(edge(-1,z),-.20f,u),podium,z);});
    patch(c,2,4,Y-Z,mat,[&](float u,float v){const float z=lerpf(2.985f,3.075f,v);return at(lerpf(edge(-1,z),-.20f,u),lerpf(podium,1.40f,v),z);});
    pad(m.metal,at(-.645f,podium+.0010f,left+.053f),{.360f,.0030f,.0095f},.0028f,steel,flat);
    for(float x=-.97f;x<-.32f;x+=.034f)addBox(c,at(x,podium+.001f,2.835f),{.0042f,.0018f,.150f},flat,low);
    // The left edge meets the door: a sill of sheet metal.
    pad(m.metal,wall(-1,floorY+.003f,2.32f,.026f),{.250f,.0045f,.0125f},.0035f,steel,wallRot(-1));
}

// The engine stands between the driver and the front seat under a padded cover.
void Cab::engine() {
    const float back=1.835f,front=3.060f;
    auto left=[](float z){return -.150f-.128f*smooth((z-2.50f)/.22f);};
    const float right=.318f,r=.058f;
    auto ring=[&](float z,float v,float grow) {
        // v: 0 at the floor on the left, over the top, 1 at the floor on the right.
        const float lead=smooth((z-back)/.055f),top=coverY-.030f*(1-lead)*(1-lead)-.012f*smooth((z-2.62f)/.3f)+grow;
        const float l=left(z)-grow,q=right+grow,foot=.79f;
        const float s1=top-r-foot,s2=HALF_PI*r,s3=q-l-2*r,total=2*s1+2*s2+s3;
        float t=v*total;
        const float lean=.020f;
        if(t<s1)return at(l-lean*(1-t/s1),foot+t,z);
        t-=s1;
        if(t<s2){const float a=t/r;return at(l+r-r*std::cos(a),top-r+r*std::sin(a),z);}
        t-=s2;
        if(t<s3){const float x=2*t/s3-1;return at(l+r+t,top+.010f*(1-x*x),z);}
        t-=s3;
        if(t<s2){const float a=t/r;return at(q-r+r*std::sin(a),top-r+r*std::cos(a),z);}
        t-=s2;
        return at(q+lean*t/s1,top-r-t,z);
    };
    auto z=[&](float u){return lerpf(back,front,u<.12f?u*.35f:lerpf(.042f,1.f,(u-.12f)/.88f));};
    auto away=[&](float u,float v){const Vec3 p=ring(z(u),v,0);return Vec3((p.x-.08f)*1.2f,std::max(0.f,p.y-g-1.10f)*1.5f,0);};
    skin(c,40,76,vinyl,[&](float u,float v){return ring(z(u),v,0);},away);
    skin(c,76,6,vinyl,[&](float u,float v){
        const Vec3 a=ring(back,u,0);
        return Vec3(lerpf(a.x,.08f,.12f*v),lerpf(a.y,g+1.05f,v*.95f),back-.020f*std::sin(HALF_PI*std::min(1.f,2*v)));
    },[](float,float){return -Z;});
    // Welts along the top edges, seams across and a stitched pad on top.
    for(float v:{.318f,.682f}) {
        Path line;
        for(int i=0;i<=40;++i)line.push_back(ring(lerpf(back+.012f,front,i/40.f),v,.0015f));
        hose(c,line,.0036f,welt,6);
    }
    for(float at0:{2.040f,2.300f,2.560f})for(float s:{-1.f,1.f}) {
        Path line;
        for(int i=0;i<=30;++i)line.push_back(ring(at0+s*.0045f,lerpf(.09f,.91f,i/30.f),.0002f));
        hose(c,line,.0017f,welt,5);
    }
    // Over-centre catches hold it down on both sides.
    for(float s:{-1.f,1.f})for(float zz:{1.985f,2.420f}) {
        const float x=s<0?left(zz)-.006f:right+.008f;
        slab(m.metal,at(x+s*.004f,1.120f,zz),Quat::rotY(s<0?HALF_PI:-HALF_PI),.018f,.034f,.005f,.006f,aluminium);
        pad(c,at(x+s*.011f,1.128f,zz),{.007f,.026f,.011f},.005f,black);
        hose(m.metal,bend({at(x+s*.010f,1.100f,zz-.010f),at(x+s*.012f,1.166f,zz-.010f),at(x+s*.012f,1.166f,zz+.010f),at(x+s*.010f,1.100f,zz+.010f)},.006f,3),.0022f,steel,6);
    }
    for(float zz:{1.93f,2.17f,2.43f})for(float s:{-1.f,1.f})
        for(int j=0;j<2;++j)screw(m.metal,at(s<0?left(zz+j*.05f)-.0135f:right+.0135f,.930f,zz+j*.05f),X*s);
}

// The desk in one sweep along its plan: knee panel, padded nose, recessed face, hood, top.
void Cab::panel() {
    auto E=[](float u){return lerpf(e0,e1,u);};
    auto knee=[&](float e){
        const float k=smooth((std::fabs(e)-.33f)/.26f);
        return plan.on(e,-.128f,.004f)+rotate(Quat::rotY(Plan::yaw(e)),Vec3(0,-.182f+.070f*k,.112f-.020f*k));
    };
    auto nose=[&](float e,float v){
        const float a=PI*(1.02f*v-.10f);
        return plan.on(e,-.1130f-.0155f*std::cos(a),.004f+.0210f*std::sin(a));
    };
    auto hood=[&](float e,float v){
        const float a=PI*(.86f*v-.06f);
        return plan.on(e,.1060f-.0150f*std::cos(a),.014f+.0260f*std::sin(a));
    };
    auto rear=[&](float e){
        const Vec3 p=hood(e,1);
        const float x=clampf(p.x,-.915f,.20f)+.045f*smooth((e-.30f)/.25f);
        return at(x,1.596f,glassZ(x)-.004f);
    };
    auto top=[&](float e,float v){
        const Vec3 p=hood(e,1),q=rear(e);
        return lerp(p,q,v)+Y*(.018f*std::sin(PI*v)*(1-.35f*v));
    };
    const int n=88;
    auto normal=[&](float t,float lift){return [this,E,t,lift](float u,float){return rotate(plan.face(E(u)),Vec3(0,t,-lift));};};
    skin(c,n,6,low,[&](float u,float v){
        const float e=E(u);
        return lerp(knee(e),nose(e,0),v)+plan.out(e)*(.010f*std::sin(PI*v));
    },normal(-.45f,1));
    skin(c,n,9,desk,[&](float u,float v){return nose(E(u),v);},[&](float u,float v){return rotate(plan.face(E(u)),Vec3(0,-std::cos(PI*v),-.3f-std::sin(PI*v)));});
    skin(c,n,2,low,[&](float u,float v){const float e=E(u);return lerp(nose(e,1),plan.on(e,-.0945f,0),v);},normal(1,.2f));
    skin(c,n,3,plate,[&](float u,float v){return plan.on(E(u),lerpf(-.0945f,.0905f,v),0);},normal(0,1));
    skin(c,n,2,black,[&](float u,float v){const float e=E(u);return lerp(plan.on(e,.0905f,0),hood(e,0),v);},normal(-1,.1f));
    skin(c,n,9,desk,[&](float u,float v){return hood(E(u),v);},[&](float u,float v){return rotate(plan.face(E(u)),Vec3(0,-std::cos(PI*v),-.3f-std::sin(PI*v)));});
    skin(c,n,14,desk,[&](float u,float v){return top(E(u),v);},[](float,float){return Y;});
    // Both ends are closed with the same outline carried to the front wall.
    for(float e:{e0,e1}) {
        const Vec3 side=rotate(Quat::rotY(Plan::yaw(e)),X)*(e<0?-1.f:1.f);
        auto outline=[&](float t)->Vec3 {
            if(t<.30f)return lerp(knee(e),nose(e,0),t/.30f)+plan.out(e)*(.010f*std::sin(PI*t/.30f));
            if(t<.42f)return nose(e,(t-.30f)/.12f);
            if(t<.45f)return lerp(nose(e,1),plan.on(e,-.0945f,0),(t-.42f)/.03f);
            if(t<.72f)return plan.on(e,lerpf(-.0945f,.0905f,(t-.45f)/.27f),0);
            if(t<.76f)return lerp(plan.on(e,.0905f,0),hood(e,0),(t-.72f)/.04f);
            if(t<.88f)return hood(e,(t-.76f)/.12f);
            return top(e,.45f*(t-.88f)/.12f);
        };
        skin(c,66,5,desk,[&](float u,float v){
            const Vec3 a=outline(u);
            const Vec3 f=e<0?at(-.930f,lerpf(1.36f,1.596f,smooth(u)),3.035f):at(lerpf(.175f,.215f,u),lerpf(1.36f,1.590f,smooth(u)),3.060f);
            return lerp(a,f,v);
        },[&](float,float){return side;});
        // A trim bead round the outline hides the cut edge.
        Path bead;
        for(int i=0;i<=60;++i)bead.push_back(outline(lerpf(.02f,.99f,i/60.f))+side*.0005f);
        hose(c,bead,.0042f,low,6);
    }
    {
        Path lower;
        for(int i=0;i<=n;++i)lower.push_back(knee(E(float(i)/n))+Y*.004f+plan.out(E(float(i)/n))*-.004f);
        hose(c,lower,.0085f,low,10);
    }
    // Underside back to the wall, so that nobody sees over the pedals into the body.
    skin(c,n,2,black,[&](float u,float v){const Vec3 a=knee(E(u));return lerp(a,Vec3(clampf(a.x,-.93f,.21f),g+1.372f,3.080f),v);},[](float,float){return -Y;});
    // Demister slots under the glass.
    for(int k=0;k<4;++k) {
        const float e=-.395f+.250f*k;
        for(int i=0;i<13;++i) {
            const float q=e+(i-6)*.0135f;
            stroke(c,Y,top(q,.80f)+Y*.0012f,top(q,.93f)+Y*.0012f,.0062f,black);
        }
        Path edge;
        for(int i=0;i<=8;++i)edge.push_back(top(e+(i-4)*.0235f,.775f)+Y*.0004f);
        for(int i=8;i>=0;--i)edge.push_back(top(e+(i-4)*.0235f,.955f)+Y*.0004f);
        edge.push_back(edge.front());
        hose(c,edge,.0018f,low,5);
    }
    // Knee panel: seams, louvres, screws, the bonnet and heater pulls.
    auto lowAt=[&](float e,float v,float lift){return lerp(knee(e),nose(e,0),v)+plan.out(e)*(.010f*std::sin(PI*v)+lift);};
    auto lowRot=[&](float e){
        const Vec3 up=normalize(nose(e,0)-knee(e)),x=rotate(Quat::rotY(Plan::yaw(e)),X);
        return quatFromBasis(x,up,cross(x,up));
    };
    for(float e:{-.31f,.31f}) {
        Path line;
        for(int i=0;i<=8;++i)line.push_back(lowAt(e,.03f+.94f*i/8,.0005f));
        hose(c,line,.0020f,black,5);
    }
    louvre(lowAt(-.475f,.56f,0),lowRot(-.475f),.070f,.036f,5);
    louvre(lowAt(.465f,.56f,0),lowRot(.465f),.070f,.036f,5);
    for(float e:{-.565f,-.345f,-.275f,.275f,.345f,.545f})for(float v:{.15f,.86f})screw(m.metal,lowAt(e,v,0),plan.out(e));
    for(int i=0;i<2;++i) {
        const float e=.170f+.055f*i;
        const Vec3 p=lowAt(e,.52f,0),n=plan.out(e);
        addCyl(c,p,p+n*.018f,.006f,steel,12);
        loft(c,3,16,i?signal:black,[&](float u,float a){
            const float r=.0125f*(.75f+.25f*std::sin(PI*u));
            return p+n*(.016f+.013f*u)+rotate(lowRot(e),Vec3(std::cos(a),std::sin(a),0))*r;
        });
    }
}

void Cab::dials() {
    CabinLive& live=m.live;
    struct Dial {
        float e,t,r; int marks,fine; float first,step; const char* name;
        float redFrom,redTo;            // parts of the scale
        CabinLive::Reads reads; float lo,hi,a0,a1; bool aside;
    };
    // Air: 8 bar with the pedal free, the brakes take some of it. Oil follows the revs.
    const float sweep=2.25f;
    const float red=carSpec(CarKind::CityBus).engine.redlineRpm/5000.f;
    auto turn=[&](float t){return sweep*(1-2*t);};
    const Dial all[]={
        {-.0630f,.0150f,.0545f,7,4,0,20,"KM/H",2,2,CabinLive::Reads::Kmh,0,140,turn(0),turn(1),false},
        { .0630f,.0150f,.0545f,5,5,0,10,"RPM",red,1,CabinLive::Reads::Rpm,0,5000,turn(0),turn(1),false},
        {-.1510f,-.0080f,.0265f,2,2,0,1,"11",0,.12f,CabinLive::Reads::Fuel,0,1,turn(0),turn(1),false},
        { .1510f,-.0080f,.0265f,2,2,40,40,"12",.80f,1,CabinLive::Reads::Coolant,40,120,turn(0),turn(1),false},
        {-.2700f,.0350f,.0290f,2,4,0,5,"13",0,.45f,CabinLive::Reads::Brake,0,1,turn(.78f),turn(.63f),true},
        { .2700f,.0350f,.0290f,2,4,0,5,"14",0,.12f,CabinLive::Reads::Rpm,0,2400,turn(.02f),turn(.80f),true},
        {-.2700f,-.0430f,.0290f,2,4,0,5,"13",0,.45f,CabinLive::Reads::Brake,0,1,turn(.80f),turn(.70f),true},
        { .2700f,-.0430f,.0290f,2,4,0,1,"2",2,2,CabinLive::Reads::Boost,0,1,turn(0),turn(.86f),true},
    };
    for(const Dial& k:all) {
        const Quat q=plan.face(k.e);
        const Vec3 n=rotate(q,-Z),p=plan.on(k.e,k.t,.0062f),o=p-n*.0030f;
        const bool big=k.r>.04f;
        auto ray=[&](float t){const float a=turn(t);return rotate(q,Vec3(-std::sin(a),std::cos(a),0));};
        // Bezel, deep collar and the face.
        loft(c,4,56,black,[&](float u,float a){
            const float r=k.r+(u<.4f?.0062f:.0062f-.0052f*(u-.4f)/.6f);
            return p-n*(.0070f-.0125f*std::sin(HALF_PI*std::min(1.f,u*1.6f)))+rotate(q,Vec3(std::cos(a),std::sin(a),0))*r;
        },false);
        sweepArc(p+n*.0052f,n,rotate(q,X),rotate(q,Y),k.r+.0022f,0,TWO_PI,56,.0012f,.0011f,steel,m.metal);
        skin(c,56,2,black,[&](float u,float v){
            const float a=TWO_PI*u;
            return p+n*(.0052f-.0085f*v)+rotate(q,Vec3(std::cos(a),std::sin(a),0))*(k.r+.0010f*(1-v));
        },[&](float u,float){const float a=TWO_PI*u;return rotate(q,Vec3(-std::cos(a),-std::sin(a),-.2f));});
        disc(b,o,n,k.r,dusk*.32f,56);
        if(k.redFrom<1)for(int i=0;i<14;++i)
            stroke(b,n,o+n*.0004f+ray(lerpf(k.redFrom,k.redTo,i/14.f))*(k.r*.93f),o+n*.0004f+ray(lerpf(k.redFrom,k.redTo,(i+1)/14.f))*(k.r*.93f),k.r*.075f,
                   Vec3(.95f,.05f,.02f));
        const int ticks=k.marks*k.fine;
        for(int i=0;i<=ticks;++i) {
            const bool main=!(i%k.fine);
            stroke(b,n,o+n*.0008f+ray(float(i)/ticks)*(k.r*.955f),o+n*.0008f+ray(float(i)/ticks)*(k.r*(main?.80f:.885f)),k.r*(main?.036f:.020f),print);
        }
        for(int i=0;i<=k.marks;++i)
            dialNumber(b,q,o+n*.0008f+ray(float(i)/k.marks)*(k.r*(big?.625f:.52f)),int(k.first+k.step*i),big?(k.marks>5?.150f:.178f):.112f,print);
        if(big)lcdLegend(b,o+n*.0008f+rotate(q,Vec3(-.0029f*std::strlen(k.name),.0205f,0)),q,k.name,1.45f,dim*1.3f);
        else signOn(b,o+n*.0009f-rotate(q,Y)*(k.r*.56f),q,std::atoi(k.name),.0105f,print);
        CabinLive::Hand h;
        h.at=o+n*.0036f; h.rot=q; h.reads=k.reads; h.lo=k.lo; h.hi=k.hi; h.sweepFrom=k.a0; h.sweepTo=k.a1;
        h.length=k.r*.84f; h.width=big?.0034f:.0024f; h.tint=Vec3(1.f,.22f,.03f); h.far_=k.aside;
        live.hands.push_back(h);
        if(k.reads==CabinLive::Reads::Kmh)m.dial[0]=h.at;
        if(big && k.reads==CabinLive::Reads::Rpm)m.dial[1]=h.at;
        disc(c,o+n*.0052f,n,k.r*.125f,black,20);
        disc(c,o+n*.0056f,n,k.r*.050f,low,12);
    }
    // One hand for all: a blade with a short tail.
    patch(m.needle,1,3,-Z,Vec3(1),[](float u,float v){
        const float y=-.22f+1.22f*v;
        return Vec3((u-.5f)*(y<0?1.5f:1.f-.62f*y),y,0);
    });
    // Between the two: the gear in one window, the clock in another.
    const Quat q=plan.face(0);
    for(int i=0;i<2;++i) {
        const Vec3 p=plan.on(i?.063f:-.063f,-.0135f,0);
        slab(b,p+plan.out(0)*.0046f,q,i?.0095f:.0155f,.0068f,.0015f,.001f,{.020f,.036f,.030f},.0003f);
        CabinLive::Text t;
        t.at=p+plan.out(0)*.0052f; t.rot=q; t.tint=Vec3(.62f,1.f,.55f); t.size=.165f;
        t.writes=i?CabinLive::Writes::Gear:CabinLive::Writes::Clock; t.pitch=.0066f;
        live.texts.push_back(t);
        if(i)m.readout=t.at;
    }
    // A strip of tell-tales below the big pair. Four of them are alive.
    const Vec3 strip=plan.on(0,-.0640f,0);
    slab(c,strip+plan.out(0)*.0040f,q,.123f,.0098f,.003f,.008f,black,.0012f);
    const Vec3 tint[]={{.05f,.30f,.10f},{.30f,.05f,.02f},{.32f,.16f,.02f}};
    for(int i=0;i<12;++i) {
        const float x=(i-5.5f)*.0196f;
        const Vec3 p=strip+rotate(q,Vec3(x,0,-.0044f));
        slab(b,p,q,.0082f,.0068f,.0012f,.0008f,tint[i%3]*.16f,.0002f);
        if(i==1 || i==2 || i==9 || i==10) {
            CabinLive::Lamp l;
            l.at=p+plan.out(0)*.0010f; l.rot=q; l.tells=CabinLive::Tells(i<5?i-1:i-7); l.size=.165f;
            live.lamps.push_back(l);
        } else signOn(b,p+plan.out(0)*.0008f,q,(i*5+1)%12,.0092f,tint[i%3]*1.1f);
    }
}

void Cab::switches() {
    auto on=[&](float e,float t){return plan.on(e,t,0);};
    const Vec3 green(.06f,.55f,.18f),amberLamp(.85f,.32f,.03f),off(.05f,.055f,.055f),redLamp(.85f,.05f,.02f);
    // Left: lights, wipers, heater, mirrors. Right: doors, route board, light in the saloon.
    const int left[2][5]={{0,6,4,8,5},{2,5,7,0,4}},right[2][5]={{1,9,6,2,7},{10,11,5,6,2}};
    const Vec3 lampL[2][5]={{green,off,off,off,amberLamp},{off,off,off,green,off}},lampR[2][5]={{redLamp,green,green,off,off},{off,off,off,off,amberLamp}};
    for(int row=0;row<2;++row)for(int i=0;i<5;++i) {
        const float t=.0560f-.0560f*row;
        const float a=-.5700f+.0365f*i,z=.4080f+.0355f*i;
        rocker(on(a,t),plan.face(a),left[row][i],lampL[row][i],lengthSq(lampL[row][i]-off)>.01f);
        rocker(on(z,t),plan.face(z),right[row][i],lampR[row][i],lengthSq(lampR[row][i]-off)>.01f);
    }
    // Lower row on the left: main light switch, ignition with a key, the hand brake valve.
    knob(on(-.5550f,-.0580f),plan.face(-.555f),.0150f,.020f,5);
    knob(on(-.4950f,-.0580f),plan.face(-.495f),.0150f,.020f,7);
    {
        const float e=-.4330f;
        const Quat q=plan.face(e);
        const Vec3 p=on(e,-.0580f),n=plan.out(e);
        addCyl(c,p,p+n*.009f,.0165f,black,24);
        disc(m.metal,p+n*.0092f,n,.0130f,steel,24);
        sweepArc(p+n*.009f,n,rotate(q,X),rotate(q,Y),.0150f,0,TWO_PI,24,.002f,.002f,steel,m.metal);
        slab(m.metal,p+n*.0300f,q*Quat::rotY(HALF_PI),.011f,.0065f,.0015f,.0022f,steel,.0005f);
        slab(c,p+n*.0500f,q*Quat::rotY(HALF_PI),.0120f,.0130f,.006f,.0070f,black,.0015f);
        sweepArc(p+n*.0590f-rotate(q,Y)*.010f,rotate(q,X),rotate(q,Y),n,.0110f,0,TWO_PI,20,.0011f,.0011f,steel,m.metal);
        Path tag=bend({p+n*.0600f-rotate(q,Y)*.020f,p+n*.0640f-rotate(q,Y)*.045f,p+n*.0600f-rotate(q,Y)*.066f},.01f,4);
        hose(c,tag,.0045f,signal,8);
    }
    // Door buttons: open is green, shut is red, front door and rear door, and one for the stop.
    const Vec3 colors[]={leaf,signal,leaf,signal};
    for(int i=0;i<4;++i) {
        const float e=.4070f+.0330f*i+(i>1?.0090f:0.f);
        button(on(e,-.0580f),plan.face(e),.0112f,colors[i],3);
    }
    // Hand brake: a housing with a lever that lies down over a yellow plate.
    {
        const float e=-.3560f;
        const Quat q=plan.face(e);
        const Vec3 p=on(e,-.0500f),n=plan.out(e),up=rotate(q,Y),x=rotate(q,X);
        slab(c,p+n*.0030f,q,.0210f,.0360f,.006f,.006f,yellow,.001f);
        loft(c,5,24,black,[&](float u,float a){
            const float r=.0165f*(1-.12f*u*u);
            return p+n*(.002f+.030f*u)+(x*std::cos(a)+up*std::sin(a))*r;
        });
        const Vec3 tip=p+n*.050f+up*.050f;
        hose(m.metal,bend({p+n*.022f,p+n*.036f+up*.014f,tip},.01f,5),.0048f,steel,10);
        ball(c,tip,{.0135f,.0135f,.0135f},signal,18);
    }
    // Two speech-bubble sized plates in the straight part: the horn tell-tale and a reset key.
    for(float s:{-1.f,1.f}) {
        const float e=s*.2050f;
        const Quat q=plan.face(e);
        slab(c,plan.on(e,-.0660f,.0032f),q,.0185f,.0105f,.0025f,.005f,black,.001f);
        for(int i=0;i<2;++i) {
            pad(c,plan.on(e+(i-.5f)*.0175f,-.0660f,.0045f),{.0074f,.0078f,.0030f},.0015f,low,q);
            signOn(b,plan.on(e+(i-.5f)*.0175f,-.0660f,.0077f),q,s<0?(i?2:8):(i?11:10),.0085f,dim);
        }
        for(float t:{-.0850f,.0800f})screw(m.metal,plan.on(s*.2120f,t,0),plan.out(e),.0035f);
    }
    for(float e:{-.3150f,.3150f,.5550f})for(float t:{-.0850f,.0815f})screw(m.metal,plan.on(e,t,0),plan.out(e),.0035f);
}

// Right of the driver the desk goes on as a low shelf to the other wall.
void Cab::cowl() {
    const float x0=.085f,x1=.962f;
    auto X0=[&](float u){return lerpf(x0,x1,u);};
    auto lip=[&](float x){return 2.885f-.050f*sq((x-.10f)/.86f);};
    auto roll=[&](float x,float v){
        const float a=PI*(.62f*v);
        return at(x,1.527f+.045f*std::sin(a),lip(x)+.045f*(1-std::cos(a))-.012f);
    };
    skin(c,48,10,desk,[&](float u,float v){return roll(X0(u),v);},[](float,float v){return Y*v-Z*(1-v);});
    skin(c,48,10,desk,[&](float u,float v){
        const float x=X0(u),xe=std::min(x,.925f);
        const Vec3 p=roll(x,1),q=at(xe,1.596f,glassZ(xe)-.004f);
        return lerp(p,q,v)+Y*(.012f*std::sin(PI*v));
    },[](float,float){return Y;});
    auto front=[&](float x,float v){return at(x,lerpf(1.372f,1.527f,v),lip(x)-.012f+.040f*sq(1-v));};
    skin(c,48,8,desk,[&](float u,float v){return front(X0(u),v);},[](float,float){return -Z-Y*.3f;});
    skin(c,48,3,low,[&](float u,float v){const Vec3 a=front(X0(u),0);return lerp(a,at(std::min(a.x,.935f),1.385f,3.085f),v);},[](float,float){return -Y;});
    skin(c,8,14,desk,[&](float u,float v){
        const Vec3 a=v<.6f?front(x1,v/.6f):roll(x1,(v-.6f)/.4f);
        return lerp(a,at(.930f,lerpf(1.385f,1.592f,v),3.070f),u);
    },[](float,float){return X;});
    auto rot=[&](float x,float v){
        const Vec3 up=normalize(front(x,std::min(1.f,v+.05f))-front(x,v-.05f)),r=normalize(front(x+.02f,v)-front(x-.02f,v));
        return quatFromBasis(r,up,normalize(cross(r,up)));
    };
    auto put=[&](float x,float v,float lift){return front(x,v)+rotate(rot(x,v),-Z)*lift;};
    // Tachograph in a standard slot: display, keys, the card slots.
    {
        const float x=.292f;
        const Quat q=rot(x,.53f);
        const Vec3 p=put(x,.53f,.012f),n=rotate(q,-Z);
        auto o=[&](float a,float h,float l){return p+rotate(q,Vec3(a,h,-l));};
        slab(c,o(0,0,-.004f),q,.103f,.040f,.006f,.020f,low,.003f);
        slab(c,p,q,.095f,.031f,.004f,.008f,black,.002f);
        slab(b,o(-.034f,.010f,.0006f),q,.050f,.0135f,.002f,.001f,{.030f,.052f,.040f},.0003f);
        CabinLive::Text t;
        t.at=o(-.054f,.010f,.0014f); t.rot=q; t.writes=CabinLive::Writes::Clock; t.size=.23f; t.pitch=.0095f; t.tint=Vec3(.6f,1.f,.55f); t.far_=true;
        m.live.texts.push_back(t);
        t.at=o(-.011f,.010f,.0014f); t.writes=CabinLive::Writes::Kmh; t.pitch=.0095f;
        m.live.texts.push_back(t);
        lcdLegend(b,o(.0055f,.0095f,.0012f),q,"KM/H",.72f,dim);
        for(int i=0;i<2;++i) {
            pad(c,o(-.030f+.060f*i,-.0155f,.001f),{.026f,.0035f,.0016f},.0012f,gloss,q);
            addBox(c,o(-.030f+.060f*i,-.0155f,.0028f),{.023f,.0008f,.0003f},q,low);
        }
        for(int i=0;i<4;++i) {
            pad(c,o(.032f+.0155f*i,.0100f,.0018f),{.0062f,.0085f,.0026f},.0014f,low,q);
            signOn(b,o(.032f+.0155f*i,.0100f,.0046f),q,3*i+1,.0070f,dim);
        }
        (void)n;
    }
    // Louvres, the lid of the glove box, a grab handle for the front seat.
    louvre(put(.470f,.53f,.004f),rot(.470f,.53f),.046f,.036f,5);
    louvre(put(.905f,.53f,.004f),rot(.905f,.53f),.042f,.044f,6);
    {
        const float x=.690f;
        const Quat q=rot(x,.50f);
        slab(c,put(x,.50f,.0030f),q,.150f,.060f,.014f,.010f,black,.002f);
        slab(c,put(x,.50f,.0095f),q,.1465f,.0565f,.012f,.010f,desk,.004f);
        slab(c,put(x,.50f,.0100f)+rotate(q,Y)*.034f,q,.034f,.0105f,.008f,.004f,black,.0015f);
        pad(c,put(x,.50f,.0145f)+rotate(q,Y)*.0385f,{.030f,.0050f,.0055f},.004f,low,q);
        disc(m.metal,put(x,.50f,.0102f)+rotate(q,Vec3(.060f,.034f,0)),rotate(q,-Z),.0065f,steel,20);
        addBox(c,put(x,.50f,.0106f)+rotate(q,Vec3(.060f,.034f,0)),{.0006f,.0032f,.0003f},q,black);
        for(float s:{-1.f,1.f})for(float v:{-.044f,.044f})screw(m.metal,put(x,.50f,.0096f)+rotate(q,Vec3(s*.134f,v,0)),rotate(q,-Z),.0034f);
    }
    // Demister slots as on the driver's side.
    for(int k=0;k<3;++k)for(int i=0;i<13;++i) {
        const float x=.330f+.225f*k+(i-6)*.0135f;
        auto top=[&](float v){const Vec3 p=roll(x,1),q=at(x,1.596f,glassZ(x)-.004f);return lerp(p,q,v)+Y*(.012f*std::sin(PI*v)+.0012f);};
        stroke(c,Y,top(.60f),top(.88f),.0062f,black);
    }
    // A non-slip tray in front of the route card.
    auto deck=[&](float x,float v){const Vec3 p=roll(x,1),q=at(x,1.596f,glassZ(x)-.004f);return lerp(p,q,v)+Y*(.012f*std::sin(PI*v));};
    skin(c,16,4,black,[&](float u,float v){return deck(lerpf(.235f,.560f,u),lerpf(.10f,.44f,v))+Y*.0010f;},[](float,float){return Y;});
    Path rim;
    for(int i=0;i<=64;++i) {
        const float a=TWO_PI*(i+.5f)/64;
        rim.push_back(deck(.3975f+.1660f*super(std::cos(a),.22f),.27f+.185f*super(std::sin(a),.22f))+Y*.0015f);
    }
    hose(c,rim,.0036f,low,8);
    patch(c,4,4,-Z,black,[&](float u,float v){return at(lerpf(-.330f,.350f,u),lerpf(1.200f,1.430f,v),3.078f);});
}

void Cab::wheel(Mesh& w) {
    const float R=d.cab.wheelRadius-.0020f,r=.0132f;
    // Thin hard rim with finger grips on the far side.
    skin(w,120,16,black,[&](float u,float v){
        const float a=TWO_PI*u,t=TWO_PI*v,k=r*(1+.085f*std::cos(44*a)*std::max(0.f,-std::sin(t)));
        return Vec3(std::cos(a),std::sin(a),0)*(R+k*std::cos(t)*.98f)+Z*(k*std::sin(t));
    },[](float u,float v){
        const float a=TWO_PI*u,t=TWO_PI*v;
        return Vec3(std::cos(a),std::sin(a),0)*std::cos(t)+Z*std::sin(t);
    });
    // Two broad spokes that fall away below the hands.
    for(float s:{-1.f,1.f}) {
        const Vec3 a(s*.026f,-.012f,-.026f),e(s*R*.925f,-R*.395f,-.002f);
        const Vec3 along=normalize(e-a),across=normalize(cross(Z,along));
        loft(w,12,20,low,[&](float u,float t){
            const float half=lerpf(.031f,.0175f,smooth(u*1.15f))+.007f*sq(sq(u)),thick=lerpf(.0105f,.0082f,u);
            return lerp(a,e,u)-Y*(.010f*std::sin(PI*u))+across*(half*super(std::cos(t),.75f))+Z*(thick*super(std::sin(t),.8f));
        });
        // A raised rib follows the middle of the spoke.
        loft(w,10,10,black,[&](float u,float t){
            const float k=lerpf(.20f,.86f,u);
            return lerp(a,e,k)-Y*(.010f*std::sin(PI*k))+Z*(lerpf(.0100f,.0078f,k))+across*(lerpf(.0135f,.0060f,u)*std::cos(t))+Z*(.0030f*std::sin(t));
        });
    }
    addCyl(w,-Z*.088f,-Z*.030f,.036f,black,32);
    loft(w,8,44,low,[&](float u,float a){
        const float k=.053f*(1-.16f*u*u*u);
        return Vec3(std::cos(a)*k,std::sin(a)*k,-.042f+.026f*u);
    });
    // Horn button: a dome with a bright ring and the sign.
    sweepArc(-Z*.0155f,Z,X,Y,.0385f,0,TWO_PI,48,.0016f,.0018f,steel,w);
    skin(w,40,8,black,[&](float u,float v){
        const float a=TWO_PI*u;
        return Vec3(std::cos(a),std::sin(a),0)*(.0365f*v)+Z*(-.0165f+.0085f*(1-v*v));
    },[](float,float){return Z;});
    signOn(w,Vec3(0,0,-.0072f),Quat::rotY(PI),7,.026f,steel);
}

// A short stub from the hub, a housing with the stalks, and the thick column down to the floor.
void Cab::column() {
    const Vec3 head=hub-axis*.105f,foot=at(hip.x,podium,2.955f);
    const Vec3 along=normalize(foot-head),x=X,y=normalize(cross(along,x));
    addCyl(c,hub-axis*.070f,head-axis*.010f,.036f,low,32);
    // Housing: a rounded box whose upper side follows the rim, the lower one the column.
    loft(c,14,36,low,[&](float u,float a){
        const float k=std::sin(PI*(.10f+.80f*u));
        const Vec3 p=head-along*.045f+along*(.150f*u);
        return p+x*((.040f+.019f*k)*super(std::cos(a),.7f))+y*((.034f+.014f*k)*super(std::sin(a),.7f));
    });
    const Vec3 seam=head+along*.045f;
    loft(c,1,36,black,[&](float u,float a){
        return seam+along*(.0022f*u)+x*(.0598f*super(std::cos(a),.7f))+y*(.0488f*super(std::sin(a),.7f));
    });
    // The tube, its clamp with the locking handle, the boot at the floor.
    loft(c,10,28,black,[&](float u,float a){
        const Vec3 p=lerp(head+along*.060f,foot-along*.02f,u);
        const float r=lerpf(.0400f,.0365f,u);
        return p+(x*std::cos(a)+y*std::sin(a))*r;
    });
    const Vec3 clamp=lerp(head,foot,.47f);
    loft(c,2,28,low,[&](float u,float a){return clamp+along*(.030f*u)+(x*std::cos(a)+y*std::sin(a))*.0435f;});
    addCyl(m.metal,clamp+along*.015f+x*.034f,clamp+along*.015f+x*.062f,.0065f,steel,14);
    hose(c,bend({clamp+along*.015f+x*.060f,clamp+along*.015f+x*.066f-Z*.012f+Y*.010f,clamp+x*.070f-Z*.055f+Y*.012f},.012f,5),.0062f,black,10);
    loft(c,24,30,black,[&](float u,float a){
        const float r=lerpf(.044f,.078f,u)+.0055f*std::cos(TWO_PI*5*u);
        return lerp(foot-along*.095f,foot+along*.012f,u)+(X*std::cos(a)+lerp(y,Z,u)*std::sin(a))*r;
    });
    // Stalks: lights and indicators on the left, wipers and engine brake on the right.
    for(float s:{-1.f,1.f}) {
        const Vec3 a=head+x*(s*.050f)+along*.010f,e=head+X*(s*.158f)+axis*.040f;
        const Path stem=bend({a,a+X*(s*.040f)+axis*.004f,e},.03f,6);
        hose(c,stem,.0055f,black,10);
        const Vec3 dir=normalize(e-stem[stem.size()-2]);
        loft(c,8,18,low,[&](float u,float t){
            const Vec3 up=normalize(cross(dir,axis)),side=cross(dir,up);
            const float k=.0085f+.0035f*std::sin(PI*std::min(1.f,.15f+.85f*u));
            return e-dir*.036f+dir*(.058f*u)+(up*std::cos(t)*1.15f+side*std::sin(t)*.85f)*k;
        });
        signOn(b,e+axis*.0108f,d.cab.wheelRot*Quat::rotY(PI),s<0?0:4,.0105f,dim);
    }
}

// Brake and clutch are broad treadles on arms, the accelerator stands on the floor.
void Cab::pedals() {
    const Quat q=Quat::rotX(.42f);
    for(int i=0;i<2;++i) {
        const float x=d.cab.pedalBrake.x+(i?.030f:-.072f);
        const Vec3 p=Vec3(x,d.cab.pedalBrake.y+.072f,d.cab.pedalBrake.z+.052f),n=rotate(q,-Z);
        hose(c,bend({p+Vec3(0,.010f,.014f),p+Vec3(0,.075f,.060f),Vec3(x,g+1.380f,3.000f)},.05f,7),.0105f,black,12);
        slab(m.metal,p-n*.004f,q,.044f,.040f,.008f,.006f,steel,.002f);
        slab(c,p+n*.004f,q,.042f,.038f,.007f,.009f,black,.002f);
        for(int j=-3;j<=3;++j)pad(c,p+n*.0048f+rotate(q,Y)*(j*.0102f),{.037f,.0030f,.0026f},.0018f,low,q);
    }
    const Quat gas=Quat::rotX(.62f);
    const Vec3 a=d.cab.pedalGas+Vec3(0,.020f,.030f),n=rotate(gas,-Z),up=rotate(gas,Y);
    addCyl(m.metal,a-X*.030f-n*.010f,a+X*.030f-n*.010f,.007f,steel,14);
    slab(m.metal,a+up*.098f-n*.001f,gas,.033f,.108f,.012f,.007f,steel,.002f);
    slab(c,a+up*.098f+n*.005f,gas,.031f,.104f,.011f,.007f,black,.002f);
    for(int j=-7;j<=7;++j)pad(c,a+up*(.098f+.0128f*j)+n*.0058f,{.026f,.0032f,.0026f},.0018f,low,gas);
    hose(m.metal,{a+up*.150f-n*.006f,a+up*.150f-n*.050f},.006f,steel,10);
    slab(c,Vec3(a.x,g+podium+.004f,a.z-.004f),Quat::rotX(HALF_PI),.040f,.030f,.006f,.006f,black,.001f);
    // Rest for the left foot beside the door.
    const Vec3 rest=at(-.850f,1.190f,2.905f);
    slab(c,rest,Quat::rotX(.75f),.055f,.095f,.010f,.012f,low,.003f);
    for(int j=-5;j<=5;++j)pad(c,rest+rotate(Quat::rotX(.75f),Vec3(0,j*.0155f,-.0008f)),{.047f,.0035f,.003f},.002f,black,Quat::rotX(.75f));
}

// A sprung seat: base on rails, bellows round the scissors, a broad cushion and a tall back.
void Cab::seat() {
    const float foot=g+floorY;
    const Vec3 o(hip.x,0,hip.z);
    auto p=[&](float x,float y,float z){return Vec3(o.x+x,foot+y,o.z+z);};
    for(float s:{-1.f,1.f}) {
        pad(m.metal,p(s*.150f,.011f,.055f),{.019f,.010f,.215f},.005f,steel);
        for(float z:{-.130f,.235f}) {
            pad(m.metal,p(s*.150f,.006f,z),{.034f,.006f,.024f},.004f,aluminium);
            screw(m.metal,p(s*.174f,.012f,z),Y,.006f);
        }
    }
    slab(c,p(0,.040f,.055f),Quat::rotX(HALF_PI),.178f,.205f,.030f,.022f,low,.004f);
    auto oval=[&](float a,float w,float l){return Vec3(w*super(std::cos(a),.42f),0,l*super(std::sin(a),.42f));};
    loft(c,40,56,black,[&](float u,float a){
        const float k=.0105f*std::cos(TWO_PI*4*u);
        return p(0,.040f+.125f*u,.055f)+oval(a,.150f+k,.172f+k);
    },false);
    slab(c,p(0,.205f,.060f),Quat::rotX(HALF_PI),.205f,.222f,.040f,.042f,low,.007f);
    // Weight wheel in front, height and backrest levers at the side.
    {
        const Vec3 k=p(-.085f,.183f,.282f);
        loft(c,3,28,black,[&](float u,float a){return k+Z*(.026f*u)+Vec3(std::cos(a),std::sin(a),0)*(.026f*(1+.05f*std::cos(12*a)));});
        disc(b,k+Z*.0266f,Z,.006f,dim,12);
        slab(c,p(.060f,.184f,.2835f),Quat::rotY(PI),.036f,.013f,.004f,.004f,gloss,.001f);
        for(int i=0;i<6;++i)addBox(b,p(.034f+.0105f*i,.184f,.2842f),{.0010f,i%5?.004f:.007f,.0003f},flat,print);
        for(int i=0;i<2;++i) {
            const Vec3 a=p(-.206f,.180f,.150f-.130f*i);
            hose(m.metal,bend({a,a-X*.020f,a+Vec3(-.026f,.012f,.060f)},.01f,4),.0050f,steel,8);
            ball(c,a+Vec3(-.026f,.012f,.066f),{.0095f,.0095f,.0150f},i?black:yellow,14);
        }
    }
    auto half=[](float v){return lerpf(.226f,.196f,smooth((v-.15f)*1.15f))-.050f*sq(sq(saturate((v-.80f)*5.f)));};
    auto back=[&](float u,float v) {
        const float x=2*u-1,k=std::fabs(x);
        const float roll=std::sin(PI*smooth((k-.56f)/.44f));
        const float lumbar=.020f*std::exp(-sq((v-.27f)*4.6f)),crown=.044f*sq(saturate((v-.90f)*10.f));
        const float rib=.0042f*std::fabs(std::sin(PI*v*9.f))*(1-smooth((k-.50f)*14));
        return hip+Vec3(x*half(v),-.060f+.655f*v-.018f*sq(x)*smooth((v-.85f)*7),
                        -.118f-.172f*v+.034f+lumbar+rib+.040f*roll*(1-.40f*v)-crown-.030f*std::pow(k,9.f));
    };
    auto rear=[&](float u,float v) {
        const float x=2*u-1;
        return hip+Vec3(x*half(v)*.975f,-.060f+.655f*v-.018f*sq(x)*smooth((v-.85f)*7),-.196f-.190f*v+.030f*x*x);
    };
    auto pan=[&](float u,float v) {
        const float x=2*u-1,k=std::fabs(x);
        const float roll=std::sin(PI*smooth((k-.56f)/.44f)),nose=smooth((v-.84f)/.16f);
        const float rib=.0042f*std::fabs(std::sin(PI*v*7.f))*(1-smooth((k-.50f)*14));
        return hip+Vec3(x*(.236f-.012f*nose),-.060f+.040f*v+.034f*roll*(1-.45f*v)+rib-.052f*nose*nose-.026f*std::pow(k,9.f),
                        -.128f+.455f*v-.020f*x*x*v);
    };
    // The middle is cloth, the bolsters are vinyl, with a welt between them.
    auto fill=[&](auto surface,Vec3 out,int rows) {
        constexpr float cut[]={0,.225f,.775f,1};
        for(int i=0;i<3;++i)patch(c,i==1?22:12,rows,out,i==1?cloth:clothEdge,[&](float u,float v){return surface(lerpf(cut[i],cut[i+1],u),v);});
        for(int i=1;i<3;++i) {
            Path line;
            for(int j=0;j<=rows;j+=2)line.push_back(surface(cut[i],float(j)/rows)+out*.0008f);
            hose(c,line,.0030f,welt,6);
        }
    };
    fill(back,Z,72);
    fill(pan,Y,56);
    // The other sheets share the columns of the front, so the edges meet without slits.
    auto cols=[](float u) {
        const float i=u*46;
        return i<12?.225f*i/12:i<34?.225f+.55f*(i-12)/22:.775f+.225f*(i-34)/12;
    };
    patch(c,46,24,-Z,low,[&](float u,float v){return rear(cols(u),v);});
    for(float side:{0.f,1.f}) {
        const Vec3 s=X*(2*side-1);
        patch(c,8,72,s,clothEdge,[&](float u,float v){return lerp(back(side,v),rear(side,v),u)+s*(.011f*std::sin(PI*u)*(1-std::pow(v,8.f)));});
        patch(c,56,7,s,clothEdge,[&](float u,float v){const Vec3 q=pan(side,u);return lerp(q,Vec3(q.x-s.x*.010f,foot+.192f,q.z-.010f*std::pow(u,8.f)),v)+s*(.007f*std::sin(PI*v)*(1-std::pow(u,8.f)));});
        disc(c,hip+Vec3(s.x*.2395f,-.062f,-.092f),s,.036f,black,28);
        disc(c,hip+Vec3(s.x*.2415f,-.062f,-.092f),s,.017f,low,24);
    }
    patch(c,46,7,Y,clothEdge,[&](float u,float v){u=cols(u);return lerp(back(u,1),rear(u,1),v)+Y*(.012f*std::sin(PI*v)*(1-std::pow(std::fabs(2*u-1),6.f)));});
    patch(c,46,6,Z,clothEdge,[&](float u,float v){u=cols(u);const Vec3 q=pan(u,1);return lerp(q,Vec3(q.x*(1-.042f*std::pow(std::fabs(2*u-1),8.f)),foot+.192f,q.z-.010f),v)+Z*(.010f*std::sin(PI*v)*(1-std::pow(std::fabs(2*u-1),6.f)));});
    // Headrest on two posts.
    const Vec3 rest=hip+Vec3(0,.690f,-.292f);
    const Quat lean=Quat::rotX(-.17f);
    for(float s:{-1.f,1.f})addCyl(m.metal,rest+Vec3(s*.060f,-.130f,.020f),rest+Vec3(s*.060f,-.030f,0),.0062f,steel,14);
    loft(c,30,40,clothEdge,[&](float u,float a){
        const float t=std::sin(HALF_PI*(2*u-1)),k=std::pow(std::max(0.f,1-sq(sq(sq(t)))),.42f);
        return rest+rotate(lean,Vec3(.142f*t,(.006f+.065f*k)*super(std::sin(a),.62f),(.003f+.040f*k)*super(std::cos(a),.70f)));
    });
    // The armrest on the inner side is folded up, out of the way of the lever.
    const Vec3 joint=hip+Vec3(.252f,.150f,-.165f);
    addCyl(c,joint-X*.020f,joint+X*.022f,.026f,black,24);
    disc(c,joint+X*.022f,X,.026f,low,24);
    loft(c,14,24,clothEdge,[&](float u,float a){
        const float k=std::pow(std::max(.02f,1-sq(sq(2*u-1))),.35f);
        return joint+Vec3(.006f,.018f,-.004f)+rotate(Quat::rotX(-.20f),Vec3(.024f*k*super(std::cos(a),.75f),.300f*u,.030f*k*super(std::sin(a),.75f)));
    });
    // Belt: reel and guide on the partition, a buckle beside the cushion.
    const Vec3 reel=at(-.700f,1.150f,1.800f),guide=at(-.730f,2.020f,1.812f);
    pad(c,reel,{.032f,.048f,.028f},.010f,black);
    pad(c,guide,{.030f,.022f,.018f},.009f,black);
    pad(m.metal,guide-Y*.014f+Z*.014f,{.026f,.005f,.006f},.003f,steel);
    auto strap=[&](Vec3 a,Vec3 e,Vec3 side,Vec3 out){
        for(float s:{-1.f,1.f})patch(c,2,16,out*s,web,[&](float u,float v){return lerp(a,e,v)+side*((u-.5f)*.044f)+out*(s*.0009f+.004f*std::sin(PI*v));});
    };
    strap(reel+Y*.040f+Z*.008f,guide-Y*.010f+Z*.008f,X,Z);
    strap(guide+Z*.020f-Y*.010f,at(-.712f,1.225f,1.842f),X,Z);
    pad(m.metal,at(-.716f,1.420f,1.842f),{.024f,.018f,.0025f},.002f,steel);
    pad(c,at(-.716f,1.447f,1.843f),{.026f,.012f,.006f},.004f,black);
    const Vec3 buckle=hip+Vec3(.246f,-.006f,-.045f);
    hose(c,bend({hip+Vec3(.225f,-.120f,-.080f),hip+Vec3(.250f,-.075f,-.065f),buckle},.02f,4),.0085f,black,10);
    pad(c,buckle+Y*.012f,{.0125f,.032f,.0195f},.006f,black,Quat::rotX(.25f));
    pad(c,buckle+Vec3(0,.043f,.010f),{.0090f,.0045f,.0130f},.003f,signal,Quat::rotX(.25f));
}

// The lever comes up through the cover on its own rubber bellows.
void Cab::lever() {
    CabinLive& live=m.live;
    const Vec3 o=at(-.062f,coverY+.010f,2.445f);
    slab(c,o+Y*.006f,Quat::rotX(HALF_PI),.078f,.086f,.022f,.010f,black,.003f);
    for(float x:{-1.f,1.f})for(float z:{-1.f,1.f})screw(m.metal,o+Vec3(x*.064f,.0062f,z*.072f),Y,.005f);
    loft(c,30,44,black,[&](float u,float a){
        const float k=.0052f*std::cos(TWO_PI*3*u),w=lerpf(.064f,.056f,u)+k,l=lerpf(.074f,.062f,u)+k;
        return o+Vec3(w*super(std::cos(a),.7f),.005f+.046f*u,l*super(std::sin(a),.7f));
    });
    live.leverAt=o+Y*.054f;
    Mesh& s=m.lever;
    // A rubber skirt covers the opening wherever the lever stands.
    loft(s,6,40,low,[&](float u,float a){
        const float w=lerpf(.050f,.016f,std::pow(u,.55f));
        return Vec3(w*std::cos(a),-.002f+.034f*u*u,1.06f*w*std::sin(a));
    });
    const Vec3 tip(-.018f,.318f,-.098f);
    hose(s,bend({Vec3(0,.020f,0),Vec3(0,.120f,-.004f),Vec3(-.006f,.215f,-.050f),tip},.07f,8),.0082f,steel,16);
    const Vec3 dir=normalize(tip-Vec3(-.006f,.215f,-.050f));
    const Vec3 x=normalize(cross(dir,Z)*-1.f),z=cross(x,dir);
    // A pear knob with the gate engraved on a cap.
    loft(s,18,28,black,[&](float u,float a){
        const float r=.0110f+.0178f*std::sin(PI*std::pow(u,.80f)*.93f);
        return tip+dir*(-.012f+.062f*u)+(x*std::cos(a)+z*std::sin(a))*r;
    });
    const Vec3 cap=tip+dir*.0504f;
    disc(s,cap,dir,.0135f,gloss,28);
    auto mark=[&](float a,float h){return cap+dir*.0006f+x*a+z*h;};
    stroke(s,dir,mark(-.0085f,0),mark(.0085f,0),.0010f,silver);
    for(int i=0;i<4;++i)stroke(s,dir,mark(-.0085f+.00567f*i,i?-.0060f:0.f),mark(-.0085f+.00567f*i,.0060f),.0010f,silver);
    live.leverSlot[0]=Vec3(-.036f,0,.034f);
    live.leverSlot[1]=Vec3(0,0,0);
    const float col[]={-.014f,-.014f,.004f,.004f,.022f,.022f};
    for(int i=0;i<10;++i) {
        const int k=std::min(i,5);
        live.leverSlot[i+2]=Vec3(col[k],0,k%2?-.034f:.034f);
    }
}

// Behind the driver: the half door from the partition to the rail, a shelf, coat hook, first aid.
void Cab::gate() {
    const float z=1.728f,x0=-.318f,x1=.312f,y0=1.045f,y1=1.610f;
    const Vec3 mid=at(.5f*(x0+x1),.5f*(y0+y1),z);
    const float w=.5f*(x1-x0),h=.5f*(y1-y0);
    slab(c,mid+Z*.010f,Quat::rotY(PI),w,h,.055f,.020f,laminate,.004f);
    // Aluminium channel all round, a black kick plate and a stiffening frame on this side.
    Path frame;
    for(int i=0;i<=48;++i) {
        const float a=TWO_PI*(i+.5f)/48;
        frame.push_back(mid+Vec3((w+.001f)*super(std::cos(a),.16f),(h+.001f)*super(std::sin(a),.16f),0));
    }
    hose(m.metal,frame,.0125f,aluminium,10);
    slab(c,at(.5f*(x0+x1),1.135f,z+.0135f),Quat::rotY(PI),w-.030f,.062f,.012f,.004f,black,.001f);
    slab(c,at(.5f*(x0+x1),1.420f,z+.0140f),Quat::rotY(PI),w-.050f,.120f,.030f,.005f,cloth*.8f,.0015f);
    // The passengers' side: a kick plate, a pressed field and a clip with the timetable.
    slab(c,at(.5f*(x0+x1),1.135f,z-.0135f),flat,w-.030f,.062f,.012f,.004f,black,.001f);
    slab(c,at(.5f*(x0+x1),1.415f,z-.0130f),flat,w-.050f,.150f,.030f,.004f,cream,.0015f);
    slab(c,at(.5f*(x0+x1)-.110f,1.425f,z-.0165f),flat,.082f,.110f,.004f,.004f,{.60f,.61f,.58f},.0008f);
    for(int i=0;i<9;++i)addBox(b,at(.5f*(x0+x1)-.110f-(i%3)*.006f,1.495f-.017f*i,z-.0168f),{.056f-(i%3)*.006f,.0014f,.0003f},flat,i?dusk*2.f:cloth);
    pad(m.metal,at(.5f*(x0+x1)-.110f,1.532f,z-.0190f),{.030f,.0085f,.0040f},.003f,steel);
    for(float x:{x0+.036f,x1-.036f})for(float y:{1.090f,1.180f})screw(m.metal,at(x,y,z-.0137f),-Z,.0045f);
    // Hinges on the partition, a bolt with a ring on the free side.
    for(float y:{1.160f,1.500f}) {
        addCyl(m.metal,at(x0-.018f,y-.040f,z+.012f),at(x0-.018f,y+.040f,z+.012f),.0085f,steel,16);
        slab(m.metal,at(x0+.022f,y,z+.0145f),Quat::rotY(PI),.034f,.030f,.005f,.004f,steel,.001f);
        slab(m.metal,at(x0-.052f,y,z+.0500f),Quat::rotY(PI),.032f,.030f,.005f,.004f,steel,.001f);
        for(float dy:{-.018f,.018f})screw(m.metal,at(x0+.036f,y+dy,z+.0147f),Z,.0045f);
    }
    addCyl(m.metal,at(x1-.110f,1.530f,z+.024f),at(x1+.026f,1.530f,z+.024f),.0070f,steel,14);
    for(float x:{x1-.090f,x1-.030f})pad(m.metal,at(x,1.530f,z+.020f),{.010f,.015f,.011f},.004f,aluminium);
    ball(c,at(x1-.070f,1.530f,z+.040f),{.010f,.010f,.012f},black,14);
    // The post the door shuts against stands on the floor beside the bent rail.
    hose(m.metal,bend({at(x1+.036f,floorY,z),at(x1+.036f,1.640f,z)},.02f,3),.0155f,aluminium,18);
    loft(m.metal,2,24,aluminium,[&](float u,float a){return at(x1+.036f,floorY+.012f*u,z)+Vec3(std::cos(a),0,std::sin(a))*(.034f-.008f*u);});
    ball(c,at(x1+.036f,1.644f,z),{.0185f,.0125f,.0185f},black,18);
    // The partition: a rail along the window, a clothes hook, first aid, papers in a net.
    const float pz=1.776f;
    slab(c,at(-.735f,1.250f,pz+.006f),Quat::rotY(PI),.330f,.215f,.030f,.006f,laminate,.002f);
    Path trim;
    for(int i=0;i<=48;++i) {
        const float a=TWO_PI*(i+.5f)/48;
        trim.push_back(at(-.735f+.332f*super(std::cos(a),.16f),1.250f+.217f*super(std::sin(a),.16f),pz+.006f));
    }
    hose(m.metal,trim,.0050f,aluminium,8);
    pad(c,at(-.925f,1.290f,pz+.042f),{.098f,.082f,.038f},.012f,leaf);
    slab(c,at(-.925f,1.290f,pz+.0808f),Quat::rotY(PI),.036f,.036f,.036f,.002f,{.80f,.82f,.80f},.0005f);
    addBox(c,at(-.925f,1.290f,pz+.0816f),{.022f,.0068f,.0008f},flat,leaf);
    addBox(c,at(-.925f,1.290f,pz+.0818f),{.0068f,.022f,.0008f},flat,leaf);
    pad(c,at(-.925f,1.374f,pz+.050f),{.022f,.008f,.010f},.005f,black);
    pad(c,at(-.535f,1.190f,pz+.030f),{.090f,.078f,.022f},.009f,black);
    slab(c,at(-.540f,1.262f,pz+.036f),Quat::rotY(PI)*Quat::rotX(.07f),.074f,.070f,.004f,.010f,{.55f,.56f,.52f},.001f);
    slab(c,at(-.528f,1.250f,pz+.022f),Quat::rotY(PI)*Quat::rotX(.02f),.068f,.082f,.004f,.004f,{.22f,.05f,.04f},.001f);
    hose(m.metal,bend({at(-.480f,1.470f,pz+.004f),at(-.480f,1.470f,pz+.040f),at(-.480f,1.500f,pz+.046f)},.012f,5),.0045f,steel,10);
    ball(m.metal,at(-.480f,1.503f,pz+.046f),{.0075f,.0075f,.0075f},steel,12);
}

// Money tray and ticket box on the rear of the cover, in reach of both.
void Cab::money() {
    const Vec3 o=at(.105f,coverY+.0105f,2.030f);
    const Quat up=Quat::rotX(HALF_PI);
    auto p=[&](float x,float y,float z){return o+Vec3(x,y,z);};
    slab(c,p(0,.014f,0),up,.168f,.118f,.020f,.018f,low,.005f);
    for(int i=0;i<2;++i)pad(c,p(i?.163f:-.163f,.024f,0),{.0055f,.014f,.115f},.004f,desk);
    for(int i=0;i<2;++i)pad(c,p(0,.024f,i?.113f:-.113f),{.166f,.014f,.0055f},.004f,desk);
    // Coin cups in the front, a felt well for notes with a clip behind.
    for(int i=0;i<4;++i) {
        const Vec3 k=p(-.118f+.0530f*i,.0146f,.060f);
        sweepArc(k+Y*.004f,Y,X,Z,.0232f,0,TWO_PI,28,.0055f,.0024f,black,c);
        disc(c,k+Y*.0006f,Y,.0225f,black,24);
        const int pile=3+(i*7+2)%4;
        for(int j=0;j<pile;++j) {
            const Vec3 q=k+Vec3(.0035f*std::sin(2.1f*j+i),.0012f+.0021f*j,.0035f*std::cos(1.7f*j+2*i));
            const float r=.0145f-.0014f*i;
            const Vec3 tint=i%2?steel:brass;
            addCyl(m.metal,q,q+Y*.0019f,r,tint*.8f,18);
            disc(m.metal,q+Y*.0019f,Y,r,tint,18);
        }
    }
    slab(c,p(-.060f,.0150f,-.040f),up,.088f,.050f,.008f,.003f,black,.001f);
    for(int i=0;i<4;++i)slab(c,p(-.062f+.003f*i,.0168f+.0016f*i,-.041f+.002f*i),up*Quat::rotZ(.05f*(i-1.5f)),.066f,.033f,.001f,.0010f,i%2?Vec3(.34f,.43f,.33f):Vec3(.44f,.40f,.36f),.0002f);
    pad(m.metal,p(-.060f,.0265f,-.040f),{.007f,.0022f,.046f},.0016f,steel);
    // Ticket box: two rolls on a spindle under a hood, strips hanging over the serrated edge.
    const Vec3 t=p(.102f,.014f,-.045f);
    for(float s:{-1.f,1.f})slab(c,t+Vec3(s*.056f,.036f,0),Quat::rotY(s<0?HALF_PI:-HALF_PI),.050f,.040f,.018f,.005f,signal*.75f,.0015f);
    pad(c,t+Vec3(0,.006f,0),{.056f,.006f,.050f},.003f,signal*.75f);
    addCyl(m.metal,t+Vec3(-.055f,.044f,-.004f),t+Vec3(.055f,.044f,-.004f),.0045f,steel,12);
    for(int i=0;i<2;++i) {
        const Vec3 r=t+Vec3(i?.0265f:-.0265f,.044f,-.004f);
        const Vec3 paper=i?Vec3(.60f,.66f,.44f):Vec3(.72f,.52f,.46f);
        loft(c,1,30,paper,[&](float u,float a){return r+Vec3((u-.5f)*.046f,.0285f*std::cos(a),.0285f*std::sin(a));});
        for(float s:{-1.f,1.f}) {
            sweepArc(r+X*(s*.0232f),X,Y,Z,.017f,0,TWO_PI,24,.0004f,.0006f,paper*.6f,c);
            disc(c,r+X*(s*.0234f),X*s,.0085f,brass*.4f,16);
        }
        patch(c,2,10,Z+Y*.4f,paper,[&](float u,float v){
            const float a=1.1f*std::min(1.f,v*2),k=std::max(0.f,v*2-1);
            return r+Vec3((u-.5f)*.044f,.0292f*std::cos(a)-.034f*k,.0292f*std::sin(a)+.022f*k+.006f*std::sin(PI*k));
        });
        for(int j=1;j<4;++j)stroke(c,Z+Y*.4f,r+Vec3(-.020f,.0292f*std::cos(1.1f)-.0085f*j+.0008f,.0292f*std::sin(1.1f)+.0055f*j+.0062f),r+Vec3(.020f,.0292f*std::cos(1.1f)-.0085f*j+.0008f,.0292f*std::sin(1.1f)+.0055f*j+.0062f),.0007f,paper*.45f);
    }
    pad(m.metal,t+Vec3(0,.028f,.046f),{.052f,.0018f,.0030f},.0012f,steel);
}

// The driver's own door: vinyl card, pull, latch, map pocket and the sliding window.
void Cab::sideDoor() {
    Mesh& p=m.panel[PanelDoorL];
    const Quat q=wallRot(-1);
    auto o=[&](float z,float y,float lift){return wall(-1,y,z,lift);};
    size_t start=p.verts.size();
    slab(p,o(2.485f,1.262f,.019f),q,.405f,.246f,.045f,.018f,low,.007f);
    cover(p,start,Cover::Polymer);
    start=p.verts.size();
    slab(p,o(2.485f,1.385f,.026f),q,.375f,.092f,.030f,.012f,vinyl,.006f);
    cover(p,start,Cover::Hide);
    start=p.verts.size();
    for(int i=0;i<44;++i)for(float s:{-1.f,1.f})
        stroke(p,rotate(q,-Z),o(2.140f+.0157f*i,1.385f+s*.080f,.0264f),o(2.150f+.0157f*i,1.385f+s*.080f,.0264f),.0016f,thread);
    cover(p,start,Cover::Cloth);
    start=p.verts.size();
    // Pull and arm rest in one: a bent bar with a padded middle.
    hose(p,bend({o(2.180f,1.340f,.018f),o(2.180f,1.340f,.072f),o(2.560f,1.340f,.072f),o(2.560f,1.340f,.018f)},.035f,6),.0125f,black,14);
    loft(p,2,26,low,[&](float u,float a){
        return o(2.255f+.230f*u,1.340f,.072f)+rotate(q,Vec3(0,.0150f*std::sin(a),-.0150f*std::cos(a)));
    });
    // Latch: a cup with a flap.
    slab(p,o(2.740f,1.372f,.031f),q,.062f,.032f,.014f,.008f,black,.003f);
    slab(p,o(2.740f,1.372f,.0316f),q,.050f,.022f,.010f,.003f,ink,.001f);
    cover(p,start,Cover::Polymer);
    start=p.verts.size();
    pad(p,o(2.728f,1.372f,.037f),{.034f,.0125f,.0055f},.004f,steel,q);
    cover(p,start,Cover::Brushed);
    start=p.verts.size();
    // Pocket along the lower half, with papers in it.
    skin(p,24,8,low,[&](float u,float v){
        const float a=PI*v*.62f;
        return o(2.170f+.630f*u,1.060f+.120f*v,.018f+.046f*std::sin(a)*std::pow(std::max(0.f,1-std::pow(std::fabs(2*u-1),8.f)),.4f));
    },[&](float,float){return rotate(q,-Z);});
    cover(p,start,Cover::Polymer);
    start=p.verts.size();
    slab(p,o(2.330f,1.166f,.040f),q*Quat::rotZ(.06f),.082f,.045f,.003f,.008f,{.50f,.52f,.47f},.001f);
    slab(p,o(2.560f,1.160f,.036f),q*Quat::rotZ(-.04f),.070f,.050f,.003f,.005f,{.10f,.16f,.30f},.001f);
    cover(p,start,Cover::Polymer);
    // The window: two panes in a channel; the rear one slides forward.
    const Mesh& pane=m.glass[GlassSideL];
    float z0=9,z1=-9,y0=9,y1=-9;
    for(const auto& v:pane.verts) {z0=std::min(z0,v.pos.z);z1=std::max(z1,v.pos.z);y0=std::min(y0,v.pos.y-g);y1=std::max(y1,v.pos.y-g);}
    if(z1<z0)return;
    // The pane as a plane through its corners, so that the rails run dead straight.
    auto lean=[](float y,float z){return .1425f*(z-2.5f)+.032f*(y-1.6f);};
    float off=0;
    for(const auto& v:pane.verts)off+=(v.pos.x-lean(v.pos.y-g,v.pos.z))/pane.verts.size();
    auto glass=[&](float y,float z,float lift){return at(off+lean(y,z),y,z)+rotate(q,-Z)*lift;};
    start=p.verts.size();
    const float mid=.5f*(z0+z1)-.015f,lo=y0+.044f,hi=y1-.012f;
    // How far the pane reaches at one height: the front pillar cuts its upper corner off.
    auto reach=[&](float y) {
        float a=9,e=-9;
        for(size_t i=0;i<pane.idx.size();i+=3)for(int k=0;k<3;++k) {
            const Vec3 p=pane.verts[pane.idx[i+k]].pos,q=pane.verts[pane.idx[i+(k+1)%3]].pos;
            if((p.y-g<y)==(q.y-g<y))continue;
            const float z=lerpf(p.z,q.z,(y+g-p.y)/(q.y-p.y));
            a=std::min(a,z);e=std::max(e,z);
        }
        return Vec3(std::max(a,z0)+.030f,std::min(e,z1)-.030f,0);
    };
    auto bar=[&](float ya,float za,float yb,float zb,float r,float lift,Vec3 col) {
        Path line;
        for(int i=0;i<=8;++i)line.push_back(glass(lerpf(ya,yb,i/8.f),lerpf(za,zb,i/8.f),lift));
        hose(p,line,r,col,8);
    };
    for(float y:{lo,hi})for(float l:{.006f,.018f})bar(y,reach(y).x,y,reach(y).y,.0052f,l,black);
    bar(lo,mid,hi,mid,.0085f,.007f,black);
    for(float z:{mid+.020f,z0+.036f})bar(lo+.008f,z,hi-.008f,z,.0070f,.019f,steel);
    for(float y:{lo+.012f,hi-.012f})bar(y,z0+.036f,y,mid+.020f,.0060f,.019f,steel);
    cover(p,start,Cover::Polymer);
    start=p.verts.size();
    pad(p,glass(lo+.36f*(hi-lo),mid+.004f,.032f),{.012f,.036f,.0075f},.005f,black,q);
    pad(p,glass(lo+.36f*(hi-lo)+.004f,mid+.004f,.041f),{.006f,.012f,.005f},.003f,yellow,q);
    cover(p,start,Cover::Polymer);
}

// Beside the front seat: a laminate panel with the heater below it and a rail.
void Cab::rightWall() {
    Mesh& p=m.panel[PanelDoorR];
    const Quat q=wallRot(1);
    auto o=[&](float z,float y,float lift){return wall(1,y,z,lift);};
    size_t start=p.verts.size();
    slab(p,o(2.480f,1.285f,.022f),q,.418f,.232f,.030f,.020f,cream,.004f);
    cover(p,start,Cover::Polymer);
    start=p.verts.size();
    Path trim;
    for(int i=0;i<=56;++i) {
        const float a=TWO_PI*(i+.5f)/56;
        trim.push_back(o(2.480f,1.285f,.020f)+rotate(q,Vec3(.420f*super(std::cos(a),.14f),.234f*super(std::sin(a),.14f),0)));
    }
    hose(p,trim,.0062f,aluminium,8);
    for(float z:{2.150f,2.370f,2.590f,2.810f})for(float y:{1.095f,1.475f})screw(p,o(z,y,.022f),rotate(q,-Z),.0048f);
    cover(p,start,Cover::Brushed);
    start=p.verts.size();
    slab(p,o(2.620f,1.135f,.070f),q,.225f,.075f,.014f,.052f,low,.006f);
    for(int i=0;i<26;++i)addBox(p,o(2.420f+.0160f*i,1.135f,.0705f),{.0042f,.048f,.0008f},q,black);
    hose(p,bend({o(2.175f,1.420f,.018f),o(2.175f,1.420f,.066f),o(2.745f,1.420f,.066f),o(2.745f,1.420f,.018f)},.03f,6),.0125f,yellow,14);
    for(float z:{2.175f,2.745f})slab(p,o(z,1.420f,.027f),q,.026f,.026f,.024f,.006f,black,.002f);
    cover(p,start,Cover::Polymer);
}

// Over the windscreen: blind, mirror for the saloon, microphone; a fan on the pillar.
void Cab::overhead() {
    // The windscreen leans back as it rises.
    auto screen=[](float y){return lerpf(3.070f,2.735f,saturate((y-1.62f)/1.36f));};
    // Roller blind in front of the driver.
    const float x0=-.895f,x1=-.105f,ry=2.905f,rz=screen(2.905f)-.062f;
    addCyl(c,at(x0,ry,rz),at(x1,ry,rz),.0235f,low,28);
    for(float x:{x0,x1}) {
        const float s=x<-.5f?-1.f:1.f;
        slab(c,at(x+s*.010f,ry,rz),Quat::rotY(s<0?HALF_PI:-HALF_PI),.032f,.036f,.016f,.012f,black,.003f);
        disc(m.metal,at(x+s*.0105f,ry,rz),X*s,.0080f,steel,16);
    }
    const float by=2.700f,bz=rz+.020f;
    for(float s:{-1.f,1.f})patch(c,20,8,Z*s,vinyl,[&](float u,float v){return at(lerpf(x0+.012f,x1-.012f,u),lerpf(ry-.010f,by,v),lerpf(rz+.0225f,bz,v)+s*.0008f+.004f*std::sin(PI*v));});
    hose(c,{at(x0+.006f,by,bz),at(x1-.006f,by,bz)},.0080f,black,12);
    hose(c,bend({at(-.500f,by-.004f,bz),at(-.500f,by-.052f,bz-.002f)},.01f,3),.0022f,welt,6);
    ball(c,at(-.500f,by-.062f,bz-.002f),{.0085f,.0120f,.0085f},yellow,14);
    // Large mirror on two arms: the driver sees the saloon and the doors.
    const Vec3 k=at(.075f,2.560f,2.700f);
    const Quat look=Quat::rotY(.30f)*Quat::rotX(-.16f);
    slab(c,k,look,.170f,.082f,.040f,.026f,black,.007f);
    slab(m.shell,k+rotate(look,-Z)*.0016f,look,.158f,.071f,.034f,.003f,{.39f,.52f,.63f},.001f);
    for(float s:{-1.f,1.f})
        hose(m.metal,bend({k+rotate(look,Vec3(s*.105f,.020f,.022f)),k+rotate(look,Vec3(s*.105f,.110f,.050f)),at(k.x+s*.090f,3.030f,2.640f)},.04f,6),.0062f,steel,12);
    for(float s:{-1.f,1.f})slab(c,at(k.x+s*.090f,3.022f,2.640f),Quat::rotX(-HALF_PI),.026f,.026f,.012f,.010f,black,.003f);
    // Microphone on a coiled cord, hung on the header beside the blind.
    const Vec3 mic=at(-.040f,2.800f,2.700f);
    slab(c,mic+Z*.030f,flat,.030f,.045f,.010f,.012f,low,.003f);
    pad(c,mic,{.024f,.036f,.017f},.010f,black);
    for(int i=-2;i<=2;++i)addBox(c,mic+Vec3(0,.012f+.0050f*i,-.0174f),{.014f,.0010f,.0006f},flat,low);
    Path coil;
    for(int i=0;i<=150;++i) {
        const float t=i/150.f,a=TWO_PI*19*t;
        coil.push_back(mic+Vec3(-.008f-.090f*std::sin(PI*t)*.55f+.0062f*std::cos(a),-.036f-.110f*std::sin(PI*t)+.150f*t,.020f+.0062f*std::sin(a)));
    }
    hose(c,coil,.0017f,black,5);
    // Header box with a speaker, a reading lamp and the control of the route board.
    const Vec3 box=at(-.500f,3.050f,2.420f);
    pad(c,at(-.500f,3.090f,2.420f),{.310f,.0850f,.105f},.022f,desk);
    const Vec3 s1=box+Vec3(-.200f,-.0455f,0);
    const Quat under=Quat::rotX(-HALF_PI);
    slab(c,s1,under,.070f,.070f,.066f,.004f,low,.001f);
    sweepArc(s1-Y*.0006f,Y*-1.f,X,Z,.0665f,0,TWO_PI,40,.0018f,.0022f,black,c);
    for(int i=-6;i<=6;++i) {
        const float a=i*.0092f;
        addBox(c,s1+Vec3(a,-.0006f,0),{.0022f,.0006f,std::sqrt(std::max(0.f,.0036f-a*a))},flat,black);
    }
    slab(c,box+Vec3(.020f,-.0455f,0),under,.058f,.038f,.010f,.004f,black,.001f);
    slab(b,box+Vec3(.020f,-.0462f,0),under,.048f,.028f,.008f,.001f,{.46f,.44f,.38f},.0003f);
    // Seams of the lid and two screws.
    for(float s:{-1.f,1.f}) {
        addBox(c,box+Vec3(s*.268f,-.0450f,0),{.0012f,.0008f,.082f},flat,black);
        for(float zz:{-.070f,.070f})screw(m.metal,box+Vec3(s*.286f,-.0452f,zz),Y*-1.f,.0042f);
    }
    for(int i=0;i<3;++i)rocker(box+Vec3(.135f+.036f*i,-.0440f,0),Quat::rotX(-HALF_PI),6+i,i?Vec3(.05f,.055f,.055f):Vec3(.06f,.55f,.18f));
    // The fan: clamp, stem, motor, four blades in a wire cage.
    const Vec3 post=at(-.905f,2.080f,2.905f),f=at(-.800f,2.170f,2.800f);
    const Vec3 dir=normalize(Vec3(hip.x,hip.y+.55f,hip.z)-f);
    pad(c,post,{.020f,.034f,.024f},.010f,black);
    hose(c,bend({post,post+Vec3(.040f,.010f,-.030f),f-dir*.062f-Y*.012f,f-dir*.045f},.03f,6),.0078f,black,12);
    const Vec3 fx=normalize(cross(Y,dir)),fy=cross(dir,fx);
    auto round=[&](float r,float a,float n){return f+(fx*std::cos(a)+fy*std::sin(a))*r+dir*n;};
    loft(c,8,26,low,[&](float u,float a){return round(.030f*std::sqrt(std::max(.05f,std::sin(PI*(.12f+.86f*(1-u))))),a,-.070f+.070f*u);});
    loft(c,4,20,black,[&](float u,float a){return round(.015f*(1-.55f*u*u),a,.002f+.020f*u);});
    for(int i=0;i<4;++i)for(float s:{-1.f,1.f})patch(c,6,6,dir*s,desk,[&](float u,float v){
        const float r=.013f+.056f*v,a=i*HALF_PI+(u-.5f)*(1.05f-.22f*v)+.25f*v;
        return round(r,a,.012f+(u-.5f)*.022f+s*.0005f);
    });
    for(float r:{.022f,.042f,.062f,.0770f})sweepArc(f+dir*(.032f-.012f*sq(r/.077f)),dir,fx,fy,r,0,TWO_PI,36,.0013f,.0013f,steel,m.metal);
    sweepArc(f-dir*.012f,dir,fx,fy,.0770f,0,TWO_PI,36,.0016f,.0016f,steel,m.metal);
    for(int i=0;i<16;++i) {
        const float a=TWO_PI*i/16;
        hose(m.metal,{round(.020f,a,.0320f),round(.050f,a,.0272f),round(.077f,a,.0200f),round(.0785f,a,.0040f),round(.077f,a,-.0120f),round(.045f,a,-.0240f),round(.026f,a,-.0280f)},.0010f,steel,4);
    }
}

void Cab::live() {
    CabinLive& live=m.live;
    live.tank=105.f;
    auto say=[&](Vec3 color,Cover cover){live.covers.push_back({color,int(cover)});};
    say(vinyl,Cover::Hide); say(clothEdge,Cover::Hide); say(cloth,Cover::Cloth); say(web,Cover::Cloth);
    for(Vec3 k:{desk,low,plate,black,mat,laminate,cream,yellow,signal,leaf,welt})say(k,Cover::Polymer);
    say(gloss,Cover::Lacquer); say(steel,Cover::Brushed);
}
} // namespace citybusCab

namespace citybusCab {
// Outside mirrors. The source has the housings on the doors but no glass in them, and the
// model carried a pair of flat plates in mid-air: the housing goes to the part that breaks
// off, the glass into its rear face.
void mirrors(Design& d) {
    for(int side=0;side<2;++side) {
        Mesh &door=d.m.panel[side?PanelDoorR:PanelDoorL],&mirror=d.m.panel[side?PanelMirrorR:PanelMirrorL];
        const Vec3 lo=side?Vec3(1.095f,d.g+2.20f,2.57f):Vec3(-1.300f,d.g+1.59f,2.71f);
        const Vec3 hi=side?Vec3(1.350f,d.g+2.83f,2.71f):Vec3(-1.045f,d.g+2.04f,2.85f);
        Mesh box;
        std::vector<uint32_t> rest;
        Vec3 out(0,0,0),mid(0,0,0);
        float area=0;
        for(size_t i=0;i<door.idx.size();i+=3) {
            Vec3 p[3];
            bool in=true;
            for(int k=0;k<3;++k) {
                const auto& v=door.verts[door.idx[i+k]];
                p[k]=v.pos;
                in=in && lengthSq(v.col-Vec3(.032f,.036f,.042f))<1e-4f && v.pos.x>lo.x && v.pos.x<hi.x && v.pos.y>lo.y && v.pos.y<hi.y && v.pos.z>lo.z && v.pos.z<hi.z;
            }
            if(!in) {rest.insert(rest.end(),{door.idx[i],door.idx[i+1],door.idx[i+2]});continue;}
            for(int k=0;k<3;++k) {
                box.idx.push_back(uint32_t(box.verts.size()));
                box.verts.push_back(door.verts[door.idx[i+k]]);
            }
            const Vec3 n=cross(p[1]-p[0],p[2]-p[0]);
            if(n.z<-.80f*length(n)) {
                out+=n;
                mid+=(p[0]+p[1]+p[2])*(length(n)/3);
                area+=length(n);
            }
        }
        if(area<.01f)continue;
        door.idx.swap(rest);
        mirror=std::move(box);
        out=normalize(out);
        mid=mid*(1/area);
        const Vec3 x=normalize(cross(Y,out*-1.f)),y=cross(out*-1.f,x);
        float w=0,h=0,lift=-1;
        for(const auto& v:mirror.verts) {
            const Vec3 q=v.pos-mid;
            w=std::max(w,std::fabs(dot(q,x))); h=std::max(h,std::fabs(dot(q,y))); lift=std::max(lift,dot(q,out));
        }
        const Vec3 glass(.39f,.52f,.63f);
        const Quat q=quatFromBasis(x,y,out*-1.f);
        const Vec3 at=mid+out*(lift+.0015f);
        if(d.close)slab(mirror,at,q,w-.012f,h-.014f,.022f,.004f,glass,.0008f);
        else patch(mirror,1,1,out,glass,[&](float u,float v){return at+x*((2*u-1)*(w-.012f))+y*((2*v-1)*(h-.014f));});
    }
}
// The end of the exhaust is closed on the model: a dark face inside its bevel reads as the bore.
void bore(Design& d) {
    const Vec3 end(-1.0151f,d.g+.3175f,-.1146f),axis(-.9876f,-.1352f,-.0803f),soot(.006f,.006f,.007f);
    Mesh& s=d.m.shell;
    for(size_t i=0,count=s.idx.size();i<count;i+=3) {
        const Vec3 a=s.verts[s.idx[i]].pos,e=s.verts[s.idx[i+1]].pos,f=s.verts[s.idx[i+2]].pos;
        if(lengthSq((a+e+f)*(1.f/3)-end)>sq(.030f) || dot(normalizeSafe(cross(e-a,f-a),Y),axis)<.95f)continue;
        for(int k=0;k<3;++k) {
            SimpleVertex v=s.verts[s.idx[i+k]];
            v.col=soot; v.uv[0]=-float(Cover::Polymer);
            s.idx[i+k]=uint32_t(s.verts.size());
            s.verts.push_back(v);
        }
    }
}
} // namespace citybusCab

template<> struct OwnCabin<CarKind::CityBus> {
    static constexpr Own kind = Own::Whole;
    static void build(Design& d) {
        citybusCab::Cab cab(d);
        cab.reline();
        cab.live();
        cab.ground();
        cab.engine();
        cab.panel();
        cab.dials();
        cab.switches();
        cab.cowl();
        cab.wheel(d.m.steering);
        cab.column();
        cab.pedals();
        cab.seat();
        cab.lever();
        cab.gate();
        cab.money();
        cab.sideDoor();
        cab.rightWall();
        cab.overhead();
    }
    static void body(Design& d) {
        citybusCab::mirrors(d);
        if(d.close)citybusCab::bore(d);
    }
};
