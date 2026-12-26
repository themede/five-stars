// Hatchback: the cabin, after Fiat 500 (Nuova). Model assets/cars/mini.glb.
//
// The source has bare floor and wheel arches only, so everything here is by hand: the
// pressed and painted dash, ONE round dial in a pale pod, an open shelf under it, thin
// seats on tubes, the levers between them. The game's car is a third longer than the
// real one, so depths follow its shell and the parts keep their real sizes.
// Heights in the comments and in at() are from the road, in metres.
namespace hatchbackCab {
using dialPrint::stroke;
using dialPrint::dialNumber;

const Vec3 enamel=carPaint(CarKind::Hatchback);
const Vec3 bakelite(.70f,.635f,.485f), pale(.46f,.455f,.415f);          // wheel and knobs; the pod
const Vec3 brick(.40f,.040f,.026f), cream(.69f,.625f,.475f);            // two-tone vinyl
const Vec3 seam(.21f,.019f,.013f), creamSeam(.44f,.385f,.28f);
const Vec3 black(.017f,.018f,.019f), roll(.030f,.030f,.031f);           // hard black, padded black
const Vec3 mat(.040f,.041f,.043f), fibre(.085f,.081f,.074f), lintel(.56f,.525f,.44f);
const Vec3 tubing(.40f,.41f,.40f), steel(.47f,.51f,.57f);
const Vec3 ring(.235f,.218f,.168f), well(.012f,.013f,.014f), figure(.010f,.009f,.008f), print(.80f,.75f,.60f);

constexpr float kFloor=.357f, kTunnel=.448f;                            // heights from the road

struct Dressing { Vec3 col; Cover as; };
const Dressing dressing[]={
    {enamel,Cover::Lacquer},{bakelite,Cover::Lacquer},{pale,Cover::Polymer},{brick,Cover::Hide},{cream,Cover::Hide},
    {seam,Cover::Hide},{creamSeam,Cover::Hide},{black,Cover::Lacquer},{roll,Cover::Hide},{mat,Cover::Polymer},
    {fibre,Cover::Cloth},{lintel,Cover::Cloth},{tubing,Cover::Lacquer},{steel,Cover::Brushed}
};
// The doors are not cabin: their trim gets its material here. Bright parts stay `polished`.
void dress(Mesh& m,size_t start) {
    for(size_t i=start;i<m.verts.size();++i) for(const auto& d:dressing)
        if(lengthSq(m.verts[i].col-d.col)<1e-9f) m.verts[i].uv[0]=-float(d.as);
}

// A round bar along any path, one skin without joints. r(t) is its radius.
template<class Path,class Radius>
void bar(Mesh& m,int n,int seg,Vec3 col,Path path,Radius r) {
    const uint32_t base=uint32_t(m.verts.size());
    Vec3 side;
    for(int i=0;i<=n;i++) {
        const float t=float(i)/n,e=.25f/n;
        const Vec3 along=normalizeSafe(path(std::min(1.f,t+e))-path(std::max(0.f,t-e)),X);
        if(!i) side=cross(along,std::fabs(along.y)<.8f?Y:X);
        side=normalizeSafe(side-along*dot(side,along),X);
        const Vec3 other=cross(along,side);
        for(int k=0;k<=seg;k++) {
            const float a=TWO_PI*k/seg;
            SimpleVertex v{};
            v.pos=path(t)+(side*std::cos(a)+other*std::sin(a))*r(t);
            v.col=col; v.uv[0]=a*r(t); v.uv[1]=t;
            m.verts.push_back(v);
        }
    }
    for(int i=0;i<n;i++) for(int k=0;k<seg;k++) {
        const uint32_t a=base+i*(seg+1)+k,b=a+1,d=a+seg+1;
        const Vec3 mid=(path(float(i)/n)+path(float(i+1)/n))*.5f;
        const Vec3 out=(m.verts[a].pos+m.verts[d+1].pos)*.5f-mid;
        emitTri(m,a,b,d,out); emitTri(m,b,d+1,d,out);
    }
}
template<class Path> void bar(Mesh& m,int n,int seg,Vec3 col,float r,Path path) {
    bar(m,n,seg,col,path,[r](float){return r;});
}
// A ball or a flattened knob, `half` along the axes of q.
void knob(Mesh& m,Vec3 p,Vec3 half,Vec3 col,Quat q=flat,int n=18) {
    for(float s:{-1.f,1.f}) patch(m,n,n/2,rotate(q,Y*s),col,[&](float u,float v){
        const float a=TWO_PI*u,b=HALF_PI*v;
        return p+rotate(q,Vec3(half.x*std::cos(a)*std::cos(b),s*half.y*std::sin(b),half.z*std::sin(a)*std::cos(b)));
    });
}
// Square to a panel with round corners; n = 2 is an ellipse, 8 almost a rectangle.
Vec3 round(float a,float b,float n) {
    const float m=std::max(std::fabs(a),std::fabs(b));
    if(m<1e-5f) return Vec3();
    const float s=m/std::pow(std::pow(std::fabs(a),n)+std::pow(std::fabs(b),n),1.f/n);
    return Vec3(a*s,b*s,m);
}
// The same outline with straight rows, for seams that run across; z is 1 on the edge.
Vec3 rows(float a,float b,float n) {
    const float q=std::pow(std::fabs(b),n),free=std::max(0.f,1-q);
    return Vec3(a*std::pow(free,1.f/n),b,std::pow(std::min(1.f,std::pow(std::fabs(a),n)*free+q),1.f/n));
}
// Foot of the outer skin over the road wheel line, for what must stay inside it.
float skinX(float z,float h) {
    static const float t[][2]={{.34f,.850f},{.45f,.868f},{.70f,.882f},{.90f,.815f},{.95f,.795f},{1.02f,.755f},{1.08f,.735f}};
    int i=0; while(i<5 && h>t[i+1][0]) i++;
    const float f=std::max(0.f,(z+.15f)/.75f);
    return lerpf(t[i][1],t[i+1][1],saturate((h-t[i][0])/(t[i+1][0]-t[i][0])))-.040f*f*f;
}

// A soft line through measured points {along, height, x}: Catmull-Rom, closed or mirrored by the caller.
template<size_t N> Vec3 through(const float (&w)[N][3],float t) {
    const float f=(t-std::floor(t))*N; const int i=int(f)%int(N); const float u=f-std::floor(f);
    auto P=[&](int k){const float* q=w[(k+int(N))%int(N)];return Vec3(q[2],q[1],q[0]);};
    const Vec3 a=P(i-1),b=P(i),d=P(i+1),e=P(i+2);
    return (b*2.f+(d-a)*u+(a*2.f-b*5.f+d*4.f-e)*(u*u)+(b*3.f-a-d*3.f+e)*(u*u*u))*.5f;
}
const float doorGlass[][3]={{-.57f,1.050f,.766f},{-.40f,1.043f,.764f},{-.20f,1.044f,.757f},{0,1.046f,.750f},{.17f,1.050f,.745f},{.262f,1.062f,.739f},
    {.303f,1.092f,.728f},{.292f,1.150f,.713f},{.266f,1.200f,.703f},{.238f,1.250f,.693f},{.210f,1.300f,.683f},{.173f,1.350f,.673f},{.128f,1.384f,.669f},
    {.046f,1.401f,.668f},{-.057f,1.410f,.671f},{-.20f,1.417f,.674f},{-.40f,1.419f,.678f},{-.58f,1.415f,.681f},{-.650f,1.400f,.684f},{-.672f,1.361f,.693f},
    {-.678f,1.250f,.719f},{-.679f,1.150f,.743f},{-.674f,1.095f,.756f},{-.645f,1.061f,.764f}};
const float rearQuarter[][3]={{-1.40f,1.049f,.717f},{-1.30f,1.046f,.722f},{-1.20f,1.046f,.728f},{-1.10f,1.046f,.733f},{-1.00f,1.047f,.738f},{-.90f,1.051f,.742f},
    {-.835f,1.057f,.743f},{-.802f,1.092f,.738f},{-.790f,1.150f,.726f},{-.784f,1.200f,.716f},{-.780f,1.250f,.705f},{-.777f,1.300f,.695f},{-.776f,1.345f,.685f},
    {-.797f,1.382f,.676f},{-.850f,1.389f,.672f},{-.95f,1.383f,.668f},{-1.10f,1.362f,.665f},{-1.20f,1.339f,.665f},{-1.30f,1.303f,.667f},{-1.379f,1.250f,.674f},
    {-1.420f,1.200f,.683f},{-1.443f,1.150f,.693f},{-1.456f,1.095f,.704f},{-1.444f,1.058f,.713f}};
const float rearScreen[][3]={{-1.740f,1.207f,0},{-1.732f,1.208f,.20f},{-1.720f,1.209f,.30f},{-1.700f,1.219f,.352f},{-1.659f,1.250f,.382f},{-1.605f,1.300f,.387f},
    {-1.555f,1.350f,.377f},{-1.526f,1.383f,.350f},{-1.515f,1.400f,.301f},{-1.517f,1.407f,.20f},{-1.519f,1.410f,0},{-1.517f,1.407f,-.20f},{-1.515f,1.400f,-.301f},
    {-1.526f,1.383f,-.350f},{-1.555f,1.350f,-.377f},{-1.605f,1.300f,-.387f},{-1.659f,1.250f,-.382f},{-1.700f,1.219f,-.352f},{-1.720f,1.209f,-.30f},{-1.732f,1.208f,-.20f}};

// ---- the inside of the body -----------------------------------------------------------
struct Corner { Vec3 p,n; };
using Face=std::vector<Corner>;
template<class Side> Face cut(const Face& in,const Side& f) {
    Face out;
    for(size_t i=0;i<in.size();i++) {
        const Corner &a=in[i],&b=in[(i+1)%in.size()];
        const float fa=f(a.p),fb=f(b.p);
        if(fa>=0) out.push_back(a);
        if((fa>=0)!=(fb>=0)) {const float t=fa/(fa-fb);out.push_back({lerp(a.p,b.p,t),lerp(a.n,b.n,t)});}
    }
    return out;
}
void put(Mesh& m,const Face& f,float off,Vec3 col) {
    if(f.size()<3) return;
    const uint32_t base=uint32_t(m.verts.size());
    for(const auto& c:f) {
        SimpleVertex v{};
        const Vec3 n=normalizeSafe(c.n,Y);
        v.pos=c.p-n*off; v.col=col; v.nrm=n*-1.f;
        v.uv[0]=v.pos.x; v.uv[1]=v.pos.z;
        m.verts.push_back(v);
    }
    for(uint32_t k=1;k+1<f.size();k++) {
        const Vec3 a=m.verts[base].pos,b=m.verts[base+k].pos,c=m.verts[base+k+1].pos;
        const Vec3 n=cross(b-a,c-a);
        if(lengthSq(n)<1e-12f) continue;
        const bool turn=dot(n,f[0].n+f[k].n+f[k+1].n)>0;
        m.idx.push_back(base); m.idx.push_back(base+k+(turn?1:0)); m.idx.push_back(base+k+(turn?0:1));
    }
}
// The outer skin is one-sided. Its greenhouse once more, turned inwards and a few
// millimetres in: the lining then ends exactly where the windows do.
// Under it, right against the skin, the same in one more coat, and the frames of the
// windows in rubber: the model draws neither from inside, so every seam showed the sky.
void line(const Mesh& skin,Mesh& to,float g,float off,float low,bool door) {
    const std::vector<uint32_t> idx=skin.idx;
    const std::vector<SimpleVertex> verts=skin.verts;
    for(size_t i=0;i+2<idx.size();i+=3) {
        Face f;
        bool paint=true,frame=true;
        float top=-9,z0=9,z1=-9;
        for(int k=0;k<3;k++) {
            const auto& v=verts[idx[i+k]];
            paint&=v.col.x==1 && v.col.y==1 && v.col.z==1;
            frame&=v.uv[0]!=-float(Cover::Hide) && (std::max(v.col.x,v.col.z)<.06f || lengthSq(v.col-polished)<1e-6f);
            f.push_back({v.pos,normalizeSafe(v.nrm,Y)});
            top=std::max(top,v.pos.y-g); z0=std::min(z0,v.pos.z); z1=std::max(z1,v.pos.z);
        }
        if((!paint && !frame) || top<low || z0>.62f || z1<-1.86f) continue;
        const Vec3 c=(f[0].p+f[1].p+f[2].p)*(1/3.f);
        const Vec3 n=cross(f[1].p-f[0].p,f[2].p-f[0].p);
        const bool outer=dot(n,c-Vec3(0,g+1.02f,clampf(c.z,-1.35f,.20f)))>0;
        bool unseen=outer;                                      // from the front seats, the middle or the back
        for(float z:{.10f,-.45f,-1.10f}) unseen|=dot(n,c-Vec3(0,g+1.23f,z))>0;
        if(!unseen) continue;
        f=cut(f,[&](Vec3 p){return p.y-g-low;});
        if(frame) {put(to,f,.0008f,roll);continue;}
        put(to,f,.0014f,c.y-g>1.425f || c.z<-1.475f?lintel:enamel);
        if(!outer) continue;
        if(door) {put(to,f,off,enamel);continue;}
        // Cloth from the rail over the doors upwards and on the wide rear pillars.
        const Face ahead=cut(f,[&](Vec3 p){return p.z+1.475f;});
        put(to,cut(f,[&](Vec3 p){return -1.475f-p.z;}),off,lintel);
        put(to,cut(ahead,[&](Vec3 p){return p.y-g-1.425f;}),off,lintel);
        put(to,cut(ahead,[&](Vec3 p){return 1.425f+g-p.y;}),off,enamel);
    }
}
// The rain rail of the model stands a little inside the pillars. Its faces that look at
// the driver are painted like the lining around them.
void rail(Mesh& sh,float g) {
    for(size_t i=0,n=sh.idx.size();i+2<n;i+=3) {
        SimpleVertex v[3];
        for(int k=0;k<3;k++) v[k]=sh.verts[sh.idx[i+k]];
        const Vec3 c=(v[0].pos+v[1].pos+v[2].pos)*(1/3.f);
        if(v[0].col.x!=1 || v[0].col.y!=1 || v[0].col.z!=1 || c.y-g<1.04f || c.z>.60f || c.z<-1.70f || std::fabs(c.x)<.55f) continue;
        const Vec3 face=normalizeSafe(cross(v[1].pos-v[0].pos,v[2].pos-v[0].pos),Y);
        // A tongue a millimetre thick at its joint cuts through the lining: away with it.
        bool tongue=true;
        for(const auto& p:v) tongue&=std::fabs(p.pos.x)<.712f && p.pos.z>.41f && p.pos.z<.465f && p.pos.y-g>1.118f && p.pos.y-g<1.135f;
        if(tongue) {
            sh.idx[i+1]=sh.idx[i+2]=sh.idx[i];
            continue;
        }
        // Before and behind the door its edge lies under the closed door and shows inside only.
        const float out=face.x*(c.x>0?1.f:-1.f);
        const bool edge=out<.3f && ((c.z>.15f && face.z<-.3f) || (c.z<-.60f && c.z>-.80f && face.z>.3f));
        if(out>-.5f && !edge) continue;
        for(int k=0;k<3;k++) {
            v[k].col=enamel; v[k].uv[0]=-float(Cover::Lacquer);
            sh.idx[i+k]=uint32_t(sh.verts.size()); sh.verts.push_back(v[k]);
        }
    }
}
// Inner face of a door and of the panel behind it, distance from the middle of the car.
float wall(float z,float h) {
    const float f=std::max(0.f,(z+.15f)/.75f),b=std::max(0.f,(-z-.95f)/.45f);
    return .752f-.030f*f*f-.032f*b*b-.012f*smooth((h-.78f)/.24f);
}
float roofAt(float x,float z) {
    static const float t[][2]={{-1.5f,1.428f},{-1.2f,1.528f},{-.8f,1.564f},{-.3f,1.566f},{.1f,1.528f},{.25f,1.483f},{.30f,1.46f}};
    int i=0; while(i<5 && z>t[i+1][0]) i++;
    const float u=saturate((z-t[i][0])/(t[i+1][0]-t[i][0]));
    return lerpf(t[i][1],t[i+1][1],u)-.19f*x*x-.07f*sq(sq(x/.65f))*.4f;
}

// ---- dash --------------------------------------------------------------------------------
constexpr float kEnd=.700f, kFace=.905f, kPodX=-.360f;
float faceZ(float x) {return .474f-.040f*sq(x/kEnd);}
// v: 0 at the foot of the windscreen, .74 where the front has turned upright, 1 its lower edge.
Vec3 pressing(float g,float x,float v) {
    const float ax=std::fabs(x);
    const float back=.631f-.222f*x*x-7.2f*sq(std::max(0.f,ax-.60f)), front=faceZ(x);
    Vec3 p;
    if(v<.74f) {
        const float t=v/.74f,s=1-t;
        const float z[]={back,lerpf(back,front,.62f),front-.006f,front};
        const float h[]={1.110f-.05f*x*x,1.088f-.05f*x*x,1.066f-.03f*x*x,.992f};
        const float w[]={s*s*s,3*s*s*t,3*s*t*t,t*t*t};
        for(int i=0;i<4;i++) p+=Vec3(0,h[i],z[i])*w[i];
        // Two long ribs for the demister slots, pressed in one with the panel.
        const float rib=smooth((.185f-std::fabs(ax-.295f))/.030f);
        p.y+=.0105f*rib*bell((v-.17f)/.060f);
    } else {
        const float t=(v-.74f)/.26f;
        p=Vec3(0,lerpf(.992f,kFace,t),front+.009f*t-.0045f*bell((t-.80f)/.11f));
    }
    return {x,g+p.y,p.z};
}
Vec3 onFace(float g,float x,float h) {return pressing(g,x,.74f+.26f*(.992f-h)/(.992f-kFace));}

void dash(CarBody::CityModel& m,float g) {
    Mesh& c=m.cabin;
    patch(c,80,22,Y-Z,enamel,[&](float u,float v){return pressing(g,kEnd*(2*u-1),.74f*v);});
    patch(c,80,8,-Z,enamel,[&](float u,float v){return pressing(g,kEnd*(2*u-1),.74f+.26f*v);});
    for(float s:{-1.f,1.f}) {
        // Closed ends, a rubber lip against the door, and the slots in the ribs.
        patch(c,24,6,X*s,enamel,[&](float u,float v){
            const Vec3 p=pressing(g,s*kEnd,u);
            return lerp(p,Vec3(s*kEnd,g+.905f,.60f),v);
        });
        bar(c,30,8,roll,.0042f,[&](float t){return pressing(g,s*(kEnd+.004f),lerpf(.20f,1,t))+Z*.003f;});
        knob(c,pressing(g,s*(kEnd+.004f),.20f)+Z*.003f,{.0042f,.0042f,.0042f},roll,flat,10);
        patch(c,40,2,Y,black,[&](float u,float v){
            return pressing(g,s*(.295f+.158f*(2*u-1)),.150f+.026f*v)+Y*.0011f;
        });
        for(int i=-7;i<=7;i++) {
            const float x=s*.295f+.0205f*i;
            pad(c,(pressing(g,x,.150f)+pressing(g,x,.176f))*.5f+Y*.0006f,{.0022f,.0011f,.0052f},.0009f,enamel);
        }
        // Bright moulding along the lower edge, stopped short of the pod.
        const float a=s<0?-kEnd+.012f:kPodX+.112f, b=s<0?kPodX-.112f:kEnd-.012f;
        bar(m.metal,s<0?16:60,8,silver,.0046f,[&](float t){return onFace(g,lerpf(a,b,t),.913f)-Z*.0015f;});
        for(float x:{a,b}) knob(m.metal,onFace(g,x,.913f)-Z*.0015f,{.0046f,.0046f,.0046f},silver,flat,10);
        // Open shelf: a dark tray behind a padded roll, on both sides of the column.
        const float l=s<0?-kEnd:kPodX+.074f, r=s<0?kPodX-.074f:kEnd;
        auto lip=[&](float t){const float x=lerpf(l,r,t);return Vec3(x,g+.838f,faceZ(x)-.004f);};
        bar(c,s<0?18:64,14,roll,lip,[](float t){return .0205f*std::pow(std::max(.001f,1-std::pow(std::fabs(2*t-1),40.f)),.4f);});
        for(int i=0;i<(s<0?22:84);i++) {
            const float n=s<0?22.f:84.f,cut=.018f/(r-l);
            const Vec3 d=Vec3(0,.0148f,-.0148f);
            stroke(c,Y-Z,lip(lerpf(cut,1-cut,(i+.2f)/n))+d,lip(lerpf(cut,1-cut,(i+.75f)/n))+d,.0011f,fibre);
        }
        patch(c,20,5,Y,fibre,[&](float u,float v){
            const float x=lerpf(l,r,u);
            return Vec3(x,g+.832f+.010f*v,lerpf(faceZ(x),.652f,v));
        });
        patch(c,20,4,-Y,mat,[&](float u,float v){
            const float x=lerpf(l,r,u);
            return Vec3(x,g+.824f+.006f*v,lerpf(faceZ(x),.654f,v));
        });
        for(float e:{l,r}) patch(c,4,3,X*(e==l?1.f:-1.f),mat,[&](float u,float v){
            return Vec3(e,g+.826f+.090f*v,lerpf(faceZ(e),.654f,u));
        });
    }
    patch(c,24,4,-Z,mat,[&](float u,float v){return Vec3(kEnd*(2*u-1),g+.822f+.26f*v,.653f);});
    patch(c,24,2,-Y,mat,[&](float u,float v){
        const float x=kEnd*(2*u-1);
        return lerp(onFace(g,x,kFace),Vec3(x,g+kFace+.03f,.62f),v);
    });

    // A folded road map and a torch left on the shelf.
    pad(c,{.285f,g+.845f,.545f},{.062f,.006f,.045f},.003f,cream,Quat::rotY(.22f));
    pad(c,{.287f,g+.853f,.543f},{.060f,.003f,.043f},.002f,bakelite,Quat::rotY(.25f));
    addCyl(c,{.468f,g+.858f,.530f},{.575f,g+.858f,.552f},.0145f,brick,20);
    addCyl(c,{.445f,g+.858f,.525f},{.470f,g+.858f,.5305f},.0195f,steel,20);
    disc(c,{.445f,g+.858f,.525f},-X,.0195f,steel,20);
    disc(c,{.575f,g+.858f,.552f},X,.0145f,brick,20);
}

// Ashtray, starter lock with its key, toggles and jewels: one short row in the middle.
void switches(CarBody::CityModel& m,float g) {
    Mesh& c=m.cabin;
    auto rose=[&](Vec3 p,float r) {
        addCyl(m.metal,p+Z*.006f,p-Z*.0035f,r,silver,28);
        sweepArc(p-Z*.0035f,-Z,X,Y,r-.0016f,0,TWO_PI,28,.0016f,.0016f,silver,m.metal);
        disc(m.metal,p-Z*.0036f,-Z,r-.0012f,silver,28);
    };
    for(float x:{-.118f,-.062f,.106f}) {
        const Vec3 p=onFace(g,x,.952f);
        rose(p,.0125f);
        const Vec3 tip=p+Vec3(0,x>0?.013f:-.013f,-.030f);
        bar(c,8,14,bakelite,[&](float t){return lerp(p-Z*.003f,tip,t);},[](float t){return .0034f+.0034f*smooth(t);});
        knob(c,tip,{.0068f,.0068f,.0068f},bakelite,flat,12);
    }
    const Vec3 lock=onFace(g,-.004f,.952f);
    rose(lock,.0185f);
    addCyl(c,lock,lock-Z*.008f,.0115f,black,24);
    disc(c,lock-Z*.008f,-Z,.0115f,black,24);
    pad(m.metal,lock-Z*.020f,{.0014f,.0045f,.014f},.001f,silver);
    sweepArc(lock-Z*.041f,X,Y,Z,.0095f,0,TWO_PI,24,.0016f,.0032f,silver,m.metal);
    sweepArc(lock+Vec3(.001f,-.018f,-.044f),Z,X,Y,.0085f,0,TWO_PI,20,.0009f,.0009f,silver,m.metal);
    pad(c,lock+Vec3(.002f,-.042f,-.045f),{.0085f,.0165f,.0022f},.002f,brick);
    for(float x:{.046f,.160f}) {
        const Vec3 p=onFace(g,x,.952f);
        sweepArc(p-Z*.001f,-Z,X,Y,.0078f,0,TWO_PI,24,.0022f,.0018f,silver,m.metal);
        knob(c,p-Z*.001f,{.0068f,.0068f,.0045f},x>.1f?Vec3(.30f,.012f,.008f):Vec3(.02f,.20f,.055f),flat,14);
    }
    // The ashtray sits in the bend of the panel, tilted to both of them.
    const Vec3 a=pressing(g,0,.52f),b=pressing(g,0,.47f);
    const float tilt=std::atan2(b.y-a.y,b.z-a.z);
    const Quat q=Quat::rotX(-tilt);
    const Vec3 n=rotate(q,Y),in=rotate(q,Z);
    pad(m.metal,a+n*.0005f,{.054f,.0055f,.0250f},.005f,silver,q);
    pad(c,a+n*.0045f,{.049f,.0048f,.0205f},.0044f,black,q);
    pad(m.metal,a+n*.0095f-in*.0135f,{.013f,.0020f,.0030f},.0018f,silver,q);
    for(int i=-1;i<=1;i++) pad(c,a+n*.0092f+in*(.004f+.0055f*i),{.040f,.0009f,.0010f},.0008f,roll,q);
}

// ---- the one dial --------------------------------------------------------------------------
constexpr float kRake=.31f, kSweep=2.12f, kTop=220.f, kRevs=8000.f, kDial=.0745f;
void pod(CarBody::CityModel& m,float g,CarKind kind) {
    Mesh &c=m.cabin,&b=m.glow;
    const Quat q=Quat::rotX(kRake);
    const Vec3 up=rotate(q,Y),n=rotate(q,-Z),o(kPodX,g+.9745f,.428f);   // clear of the dash over its whole height
    auto P=[&](float x,float y,float z=0.f){return o+X*x+up*y+n*z;};
    auto ray=[&](float a){return X*std::sin(a)+up*std::cos(a);};
    // Round over the dial, squarer below, where it stands on the column.
    auto outline=[](float a) {
        const float t=std::fabs(a),e=2+2.6f*smooth((t-1.2f)/.9f);
        const float down=.087f+.013f*smooth((t-1.4f)/1.2f);
        return std::pow(std::pow(std::fabs(std::sin(a))/.0875f,e)+std::pow(std::fabs(std::cos(a))/down,e),-1.f/e);
    };
    auto skin=[&](float u,float v) {
        const float a=PI*(2*u-1),brow=.5f+.5f*std::cos(a),r=outline(a);
        const float edge=.020f+.013f*brow;
        if(v<.25f) {                        // the lip, rolled over the edge
            const float t=v/.25f*HALF_PI;
            return o+ray(a)*lerpf(kDial+.0035f,r,std::sin(t)*.62f+.38f*(v/.25f))+n*(edge-.008f*(1-std::cos(t)));
        }
        const float t=(v-.25f)/.75f;        // back into the panel, a little wider
        return o+ray(a)*(r*(1+.17f*t*t))+n*(edge-.008f-(.128f+.02f*brow)*t);
    };
    for(int k=0;k<8;k++) {
        const Vec3 out=ray(PI*((k+.5f)/4-1));
        patch(c,10,5,n+out*.35f,pale,[&](float u,float v){return skin((k+u)/8,.25f*v);});
        patch(c,10,12,out,pale,[&](float u,float v){return skin((k+u)/8,.25f+.75f*v);});
        patch(c,10,3,-out,black,[&](float u,float v){
            const float a=PI*((k+u)/4-1);
            return lerp(skin((k+u)/8,0),o+ray(a)*(kDial+.001f)-n*.001f,v);
        });
    }
    sweepArc(o+n*.0015f,n,X,up,kDial+.0002f,0,TWO_PI,72,.0030f,.0024f,silver,m.metal);
    // Cream ring for the speed, dark well inside it for the revs.
    disc(b,P(0,0),n,kDial,ring,72);
    disc(b,P(0,0,.0004f),n,.0428f,well,60);
    sweepArc(P(0,0,.0004f),n,X,up,.0430f,0,TWO_PI,60,.0004f,.0007f,print*.45f,b);
    auto tick=[&](float a,float r0,float r1,float w,Vec3 col){stroke(b,n,P(0,0,.0008f)+ray(a)*r0,P(0,0,.0008f)+ray(a)*r1,w,col);};
    for(int i=0;i<=44;i++) {
        const float a=kSweep*(2*i/44.f-1);
        tick(a,kDial-.0032f,kDial-(i%4?i%2?.0062f:.0078f:.0100f),i%4?.0008f:.0018f,figure);
        if(i%4==0) dialNumber(b,q,P(0,0,.0009f)+ray(a)*.0545f,i*5,i>=20?.128f:.150f,figure);
    }
    const float redline=carSpec(kind).engine.redlineRpm;
    for(int i=0;i<=16;i++) {
        const float a=kSweep*(2*i/16.f-1);
        const bool hot=i*500>=redline;
        tick(a,.0408f,i%2?.0386f:.0368f,i%2?.0007f:.0013f,hot?red:print);
        if(i%2==0) dialNumber(b,q,P(0,0,.0009f)+ray(a)*.0322f,i/2,.105f,hot?red:print);
    }
    sweepArc(P(0,0,.0008f),n,up,X,.0400f,kSweep*(2*redline/kRevs-1),kSweep,14,.0002f,.0010f,red,b);
    // The small print is no smaller than a millimetre a point: emitTri() drops what is.
    lcdLegend(b,P(-.0058f,.0185f,.0009f),q,"RPM",1.02f,print*.7f);
    lcdLegend(b,P(-.0078f,-.0445f,.0009f),q,"KM/H",1.02f,figure);
    // Gear in a little window under the hub, the tank under it on the ring.
    const Vec3 window=P(0,-.0205f,.0010f);
    pad(b,window-n*.0006f,{.0062f,.0072f,.0007f},.0006f,{.045f,.043f,.034f},q);
    const Vec3 tank=P(0,-.0660f,.0008f);
    for(int i=-4;i<=4;i++) {
        const Vec3 d=ray(i*.24f);
        stroke(b,n,tank+d*.0135f,tank+d*(i%4?.0118f:.0100f),i%4?.0006f:.0012f,i<-2?Vec3(.62f,.02f,.01f):figure);
    }
    lcdLegend(b,tank+X*-.0192f+up*.0065f,q,"E",1.02f,Vec3(.62f,.02f,.01f));
    lcdLegend(b,tank+X*.0162f+up*.0065f,q,"F",1.02f,figure);
    disc(c,P(0,0,.0042f),n,.0056f,black,24);
    disc(m.metal,P(0,0,.0045f),n,.0022f,silver,16);
    addCyl(c,P(0,0,.0006f),P(0,0,.0042f),.0056f,black,24);

    auto& live=m.live;
    using L=CabinLive;
    const Vec3 orange(1.f,.105f,.012f);
    live.hands.push_back({P(0,0,.0018f),q,L::Reads::Rpm,0,kRevs,kSweep,-kSweep,.60f,.80f,print});
    live.hands.push_back({P(0,0,.0030f),q,L::Reads::Kmh,0,kTop,kSweep,-kSweep,1.f,1.f,orange});
    live.hands.push_back({tank+n*.0006f,q,L::Reads::Fuel,0,1,.96f,-.96f,.20f,.62f,Vec3(.02f,.018f,.016f)});
    live.texts.push_back({window+n*.0004f,q,L::Writes::Gear,.155f,.006f,print});
    const L::Tells tells[]={L::Tells::Lights,L::Tells::Traction,L::Tells::Abs,L::Tells::Brake};
    for(int i=0;i<4;i++) {
        const float a=(i<2?-1.f:1.f)*(i==0||i==3?2.36f:2.67f);
        const Vec3 p=P(0,0,.0008f)+ray(a)*.0605f;
        disc(b,p,n,.0062f,well,20);
        sweepArc(p,n,X,up,.0062f,0,TWO_PI,20,.0005f,.0007f,figure,b);
        live.lamps.push_back({p+n*.0006f,q,tells[i],.135f});
    }
    m.dial[0]=m.dial[1]=P(0,0,.0046f);
    m.readout=window+n*.0006f;
    // One hand for all three; its length is told by CabinLive.
    patch(m.needle,1,3,-Z,Vec3(1),[](float u,float v){
        return Vec3((2*u-1)*(v<.4f?.0013f:lerpf(.0013f,.0005f,(v-.4f)/.6f)),-.012f+v*.0755f,0);
    });
}

// ---- wheel, stalks, pedals -----------------------------------------------------------------
void steering(Mesh& w) {
    // A thin moulded rim with finger rolls behind it, and two dropped spokes.
    const float R=.1795f;
    const uint32_t base=uint32_t(w.verts.size());
    const int N=144,K=14;
    auto rim=[&](int i,int k) {
        const float a=TWO_PI*i/N,b=TWO_PI*k/K;
        const Vec3 d=X*std::sin(a)+Y*std::cos(a);
        const float back=smooth(-std::sin(b)-.1f);
        const float r=.0121f+.0011f*back*std::cos(a*48);
        return d*(R+r*std::cos(b))+Z*(r*std::sin(b));
    };
    // Closed on itself both ways, so that no seam shows in the light.
    for(int i=0;i<N;i++) for(int k=0;k<K;k++) {SimpleVertex v{}; v.pos=rim(i,k); v.col=bakelite; w.verts.push_back(v);}
    for(int i=0;i<N;i++) for(int k=0;k<K;k++) {
        const int j=(i+1)%N,l=(k+1)%K;
        const uint32_t a=base+i*K+k,b=base+i*K+l,d=base+j*K+k,e=base+j*K+l;
        const float t=TWO_PI*(i+.5f)/N;
        const Vec3 out=(w.verts[a].pos+w.verts[e].pos)*.5f-(X*std::sin(t)+Y*std::cos(t))*R;
        emitTri(w,a,b,d,out); emitTri(w,b,e,d,out);
    }
    for(float s:{-1.f,1.f}) {
        // The spoke leaves the hub level and falls to twenty past eight.
        auto mid=[&](float t){return Vec3(s*lerpf(.018f,.1545f,t),-.004f-.086f*std::pow(t,1.45f),.004f-.030f*std::sin(PI*t)*(1-t)-.004f*t);};
        auto blade=[&](float u,float v,float side) {
            const float a=PI*v;
            const Vec3 along=normalizeSafe(mid(u+.01f)-mid(u-.01f),X),l=cross(Z,along)*s;
            const float half=lerpf(.0175f,.0095f,smooth(u*1.25f))+.010f*sq(sq(u))*u;
            return mid(u)+l*(-half*std::cos(a))+Z*(side*.0068f*std::sin(a));
        };
        for(float side:{-1.f,1.f}) patch(w,26,10,Z*side,bakelite,[&](float u,float v){return blade(u,v,side);});
        // Two bright wires let into the face of each spoke.
        for(float e:{-.24f,.24f}) bar(w,20,6,steel,.0013f,[&](float t){return blade(.13f+.75f*t,.5f+e,1.f)+Z*.0003f;});
    }
    // Hub: a shallow bell, a bright ring and the small horn button.
    for(float s:{0.f,1.f}) patch(w,40,10,Z,bakelite,[&](float u,float v){
        const float a=PI*(u+s),r=lerpf(.0395f,.0240f,v);
        return Vec3(r*std::cos(a),r*std::sin(a),-.022f+.040f*std::sin(HALF_PI*v));
    });
    addCyl(w,-Z*.050f,-Z*.021f,.0395f,bakelite,40);
    disc(w,-Z*.050f,-Z,.0395f,black,40);
    sweepArc(Z*.0185f,Z,X,Y,.0238f,0,TWO_PI,44,.0030f,.0024f,steel,w);
    patch(w,36,8,Z,black,[&](float u,float v){
        const float a=TWO_PI*u,b=HALF_PI*v;
        return Vec3(.0218f*std::cos(a)*std::cos(b),.0218f*std::sin(a)*std::cos(b),.0190f+.0065f*std::sin(b));
    });
    // Enamel laurel dot, nobody's badge.
    disc(w,Z*.0262f,Z,.0062f,brick,24);
    sweepArc(Z*.0258f,Z,X,Y,.0066f,0,TWO_PI,24,.0007f,.0008f,steel,w);
}
void column(CarBody::CityModel& m,const VehicleCabinLocal& cab,float g) {
    Mesh& c=m.cabin;
    const Vec3 axis=rotate(cab.wheelRot,Z),hub=cab.wheelHub;
    auto along=[&](float t){return hub-axis*t;};
    bar(c,14,28,pale,[&](float t){return along(.046f+.118f*t);},[](float t){return lerpf(.0325f,.0275f,smooth(t*1.4f));});
    disc(c,along(.046f),axis,.0325f,black,28);
    sweepArc(along(.0475f),axis,X,cross(axis,X),.0315f,0,TWO_PI,32,.0018f,.0018f,silver,m.metal);
    bar(c,8,20,black,.0190f,[&](float t){return along(.155f+.260f*t);});
    // The bell that carries it from the pod and the clamp under the shelf.
    knob(c,along(.176f)-Y*.002f,{.060f,.026f,.040f},pale,Quat::rotX(kRake),36);
    pad(c,along(.215f)+Y*.012f,{.066f,.026f,.012f},.008f,black);
    // Two thin stalks on the left, their tips inside the rim and clear of the hands.
    const Vec3 tip[]={hub+Vec3(-.138f,.046f,.074f),hub+Vec3(-.128f,-.026f,.052f)};
    for(int i=0;i<2;i++) {
        const Vec3 a=along(i?.092f:.112f)-X*.024f,b=tip[i];
        bar(m.metal,12,10,silver,.0028f,[&](float t){return lerp(a,b,t)+axis*(.010f*std::sin(PI*t));});
        const Vec3 d=normalizeSafe(b-a,X);
        bar(c,10,14,bakelite,[&](float t){return b+d*(-.006f+.034f*t);},[](float t){return .0062f*std::sqrt(std::max(.02f,1-std::pow(std::fabs(2*t-1),6.f)));});
    }
    knob(c,along(.102f)-X*.024f,{.019f,.017f,.022f},pale,Quat::rotX(-.43f),24);
}
void pedals(CarBody::CityModel& m,const VehicleCabinLocal& cab,float g) {
    Mesh& c=m.cabin;
    // Small hung pads with a rim of bright metal; the accelerator is a roller plate.
    const Vec3 brake=cab.pedalBrake+Vec3(.022f,.068f,.088f),clutch=brake-X*.108f,gas(cab.pedalGas.x+.004f,g+kFloor+.064f,.553f);
    for(int i=0;i<3;i++) {
        const Vec3 p=i==0?clutch:i==1?brake:gas;
        const Quat q=Quat::rotX(i==2?.74f:.36f);
        const float w=i==2?.0205f:.0315f,h=i==2?.060f:.0285f;
        const Vec3 n=rotate(q,-Z),up=rotate(q,Y);
        for(int side=0;side<2;side++) patch(c,20,20,side?n:-n,side?mat:steel,[&](float u,float v){
            const Vec3 r=round(std::sin(HALF_PI*(2*u-1)),std::sin(HALF_PI*(2*v-1)),3.4f);
            const float t=std::sqrt(std::max(0.f,1-sq(sq(r.z))));
            const float rib=side?.0016f*sq(std::sin(r.y*h*230))*smooth((.86f-r.z)*6):0;
            return p+X*(r.x*w)+up*(r.y*h)+n*(side?.0075f*t+rib:-.0045f*t);
        });
        if(i==2) {
            // The accelerator stands on a hinge on the floor, pushed by a rod from the board.
            const Vec3 h=p-up*.060f-n*.006f;
            addCyl(c,h-X*.024f,h+X*.024f,.0060f,steel,16);
            for(float s:{-1.f,1.f}) disc(c,h+X*(s*.024f),X*s,.0060f,steel,16);
            bar(c,8,10,tubing,.0048f,[&](float t){return lerp(p+up*.038f-n*.004f,p+up*.030f-n*.075f,t);});
            continue;
        }
        const Vec3 top(p.x+(i?-.004f:.004f),g+.775f,.622f),from=p-n*.004f+up*.008f;
        bar(c,16,12,tubing,[&](float t){return lerp(from,top,t)+Z*(.030f*std::sin(PI*t));},[](float t){return lerpf(.0062f,.0082f,t);});
    }
}

// ---- floor, tunnel and the levers between the seats ------------------------------------------

float tunnelTop(float z) {return kTunnel+.082f*smooth((z-.40f)/.15f);}
void ground(CarBody::CityModel& m,float g) {
    Mesh& c=m.cabin;
    const float back=-1.17f;
    // Ribbed rubber over the pan. The ribs run fore and aft and die out at the edges.
    for(float s:{-1.f,1.f}) {
        patch(c,104,6,Y,mat,[&](float u,float v){
            // On under the toe board, so that its corners by the wheel arch are closed.
            const float x=.095f+.575f*u,z=lerpf(back,.664f,v);
            const float in=smooth(u*22)*smooth((1-u)*22);
            return Vec3(s*x,g+kFloor+.0030f*in*sq(std::sin(x*PI/.0225f)),z);
        });
        // Heel pad pressed into the mat, sill, and the step up to it.
        pad(c,{s*.365f,g+kFloor+.002f,.395f},{.150f,.0045f,.120f},.004f,mat);
        for(int i=-5;i<=5;i++) pad(c,{s*.365f,g+kFloor+.0065f,.395f+.0205f*i},{.137f,.0018f,.0052f},.0016f,mat);
        auto sill=[&](float u,float v) {
            const float z=lerpf(-.775f,.628f,u);
            static const float q[][2]={{.660f,.356f},{.700f,.358f},{.713f,.372f},{.722f,.398f},{.745f,.4035f},{.800f,.404f},{.852f,.396f}};
            const float t=v*6; const int i=std::min(5,int(t));
            const float x=lerpf(q[i][0],q[i+1][0],t-i),h=lerpf(q[i][1],q[i+1][1],t-i);
            return Vec3(s*(x-(x>.69f?.030f*sq(std::max(0.f,(z+.15f)/.75f)):0)),g+h,z);
        };
        patch(c,24,18,Y-X*(.6f*s),enamel,sill);
        for(int i=0;i<4;i++) patch(c,24,2,Y,mat,[&](float u,float v){
            return Vec3(s*(.752f+.018f*i+.010f*v-.030f*sq(std::max(0.f,(lerpf(-.74f,.58f,u)+.15f)/.75f))),g+.4062f,lerpf(-.74f,.58f,u));
        });
        // Kick panel: from the door post round the wheel arch to the toe board.
        patch(c,16,20,-X*s-Z*.6f,roll,[&](float u,float v){
            const float a=u*HALF_PI,h=lerpf(kFloor-.004f,1.075f,v);
            const float arch=.026f*bell((h-.50f)/.16f)*std::sin(PI*u);
            return Vec3(s*(lerpf(.600f,.716f,std::cos(a))-arch),g+h,lerpf(.594f,.6565f,std::sin(a))-arch*.5f);
        });
        // Posts the door closes against: the slit beside it must not look out on the road.
        // The rear one is seen from the back seat too, so it has two sides, and a black
        // strip beyond the rubber: that part shows in the shut line from outside.
        for(int e:{0,1,2}) for(int rim=0;rim<(e?2:1);rim++) patch(c,rim?1:5,16,Z*(e==1?1.f:-1.f),rim?roll:enamel,[&](float u,float v){
            const float z=e?-.7535f-.0010f*(e-1):.5945f,h=lerpf(kFloor-.004f,e?1.049f:1.040f,v);
            const float edge=skinX(z,h)-(e?.012f:0);
            return Vec3(s*(rim?edge+.023f*u:lerpf(e?.700f:.690f,edge,u)),g+h,z);
        });
    }
    // The jamb outside the rear post: past the open edge of the door one saw through the skin.
    for(float s:{-1.f,1.f}) patch(c,2,16,-X*s,enamel,[&](float u,float v){
        const float z=lerpf(-.7540f,-.7280f,u),h=lerpf(.384f,1.049f,v);
        return Vec3(s*(skinX(z,h)+.0060f),g+h,z);
    });
    // Toe board, bulkhead behind it, both under black felt.
    patch(c,40,16,Y-Z,roll,[&](float u,float v){
        const float a=v*HALF_PI;
        // Its edge lies on the ribs of the mat and ends them in one straight line.
        return Vec3(.612f*(2*u-1),g+kFloor+.0042f+.110f*(1-std::cos(a)),.552f+.102f*std::sin(a));
    });
    patch(c,30,6,-Z,roll,[&](float u,float v){return Vec3(.612f*(2*u-1),g+lerpf(.470f,.836f,v),.6545f);});
    for(float h:{.560f,.700f}) for(float x:{-.52f,-.22f,.08f,.34f,.55f}) {
        disc(c,{x,g+h,.6535f},-Z,.0085f,black,16);
        knob(c,{x,g+h,.6530f},{.0045f,.0045f,.003f},steel,flat,10);
    }
    // Tunnel: a low rubber-covered hump that grows into the heater trunk in front.
    auto hump=[&](float u,float v) {
        const float a=PI*u,z=lerpf(back,.640f,v),top=tunnelTop(z)-kFloor;
        const float co=std::cos(a),si=std::max(0.f,std::sin(a));
        return Vec3(-.112f*std::copysign(std::pow(std::fabs(co),.55f),co),g+kFloor+top*std::pow(si,.62f),z);
    };
    for(int k=0;k<3;k++) {
        const float b[]={0,.25f,.75f,1};
        patch(c,k==1?14:9,30,k==1?Y:X*(k?1.f:-1.f)+Y*.4f,mat,[&](float u,float v){return hump(lerpf(b[k],b[k+1],u),v);});
    }
    for(float x:{-.050f,-.026f,.026f,.050f}) bar(c,40,6,mat,.0024f,[&](float t){
        const float z=lerpf(-.76f,.395f,t);
        return Vec3(x,g+tunnelTop(z)-.0008f-.0016f*sq(x/.05f),z);
    });
    // Warm air flap at the end of the trunk.
    const float at=.474f,slope=std::atan2(tunnelTop(at+.01f)-tunnelTop(at-.01f),.02f);
    const Quat tilt=Quat::rotX(-slope);
    const Vec3 flap(0,g+tunnelTop(at)+.001f,at),fn=rotate(tilt,Y),fz=rotate(tilt,Z);
    pad(c,flap,{.058f,.0050f,.036f},.0045f,black,tilt);
    pad(c,flap+fn*.0035f,{.050f,.0040f,.029f},.0036f,pale,tilt);
    for(int i=-2;i<=2;i++) pad(c,flap+fn*.0072f+fz*(.0085f*i+.004f),{.036f,.0011f,.0018f},.001f,black,tilt);
    for(float s:{-1.f,1.f}) addCyl(c,flap+X*(s*.040f)+fn*.007f+fz*.028f,flap+X*(s*.058f)+fn*.007f+fz*.028f,.0042f,steel,12);
    bar(c,8,10,steel,.0026f,[&](float t){return flap+fn*(.006f+.018f*t)-fz*(.021f+.004f*t);});
    knob(c,flap+fn*.027f-fz*.025f,{.0070f,.0070f,.0070f},bakelite,flat,12);
}
void levers(CarBody::CityModel& m,float g) {
    Mesh& c=m.cabin;
    // Gear lever: a thin cranked rod, a ball, a small rubber gaiter.
    const Vec3 foot(0,g+kTunnel,.175f);
    pad(c,foot+Y*.001f,{.043f,.0045f,.047f},.0042f,steel);
    for(int i=0;i<4;i++) {
        const float a=PI*(i+.5f)/2;
        knob(c,foot+Vec3(.034f*std::cos(a)*1.05f,.0055f,.038f*std::sin(a)*1.05f),{.0038f,.0022f,.0038f},silver*.6f,flat,8);
    }
    bar(c,24,26,roll,[&](float t){return foot+Y*(.003f+.026f*t);},[](float t){return .0345f-.010f*t+.0030f*std::cos(t*TWO_PI*3);});
    disc(c,foot+Y*.0275f,Y,.0270f,roll,26);
    auto& live=m.live;
    live.leverAt=foot;
    for(int k=0;k<12;k++) live.leverSlot[k]=k==0?Vec3(-.030f,0,.016f):k==1?Vec3():
        Vec3(((k-2)/2-1)*.015f,0,(k%2?-1.f:1.f)*.016f);
    Mesh& l=m.lever;
    auto rod=[](float t){return Vec3(.004f*std::sin(PI*t),.010f+.232f*t,-.034f*t*t);};
    bar(l,20,12,steel,[&](float t){return rod(t);},[](float t){return lerpf(.0062f,.0046f,t);});
    // The gaiter's upper folds move with the rod.
    bar(l,30,22,roll,[](float t){return Vec3(0,.022f+.044f*t,-.0012f*t);},[](float t){return lerpf(.0290f,.0078f,std::pow(t,.8f))+.0026f*(1-t)*std::cos(t*TWO_PI*4);});
    knob(l,rod(1)+Vec3(0,.012f,-.003f),{.0200f,.0205f,.0200f},black,flat,26);
    addCyl(l,rod(.94f),rod(1),.0075f,steel,16);
    const Vec3 up=normalizeSafe(Vec3(0,1,-.18f),Y),cap=rod(1)+Vec3(0,.012f,-.003f)+up*.0196f;
    disc(l,cap,up,.0095f,bakelite,24);
    for(float x:{-.0042f,0.f,.0042f}) stroke(l,up,cap+up*.0004f+Vec3(x,0,-.0045f),cap+up*.0004f+Vec3(x,0,.0045f),.0008f,black);
    stroke(l,up,cap+up*.0004f-X*.0046f,cap+up*.0004f+X*.0046f,.0008f,black);

    // Starter and choke: a pair of little levers side by side behind it.
    pad(c,{0,g+kTunnel+.002f,.062f},{.034f,.0060f,.031f},.0055f,black);
    for(float s:{-1.f,1.f}) {
        const Vec3 a(s*.0145f,g+kTunnel+.004f,.066f),b=a+Vec3(s*.002f,.060f,s<0?-.022f:-.012f);
        pad(c,a+Y*.0045f,{.0035f,.0012f,.021f},.001f,roll);
        bar(m.metal,10,8,silver,.0030f,[&](float t){return lerp(a,b,t);});
        knob(c,b+Y*.007f,{.0085f,.0115f,.0065f},s<0?brick:bakelite,Quat::rotX(-.25f),14);
    }
    // Hand brake: bracket, rod, black grip and the release button in its end.
    const Vec3 heel(0,g+kTunnel+.010f,-.300f),tip(0,g+kTunnel+.098f,-.030f);
    pad(c,heel+Vec3(0,.004f,.012f),{.021f,.020f,.050f},.010f,black);
    for(float s:{-1.f,1.f}) {
        addCyl(c,heel+Vec3(s*.020f,.012f,.010f),heel+Vec3(s*.0265f,.012f,.010f),.0075f,steel,14);
        disc(c,heel+Vec3(s*.0265f,.012f,.010f),X*s,.0075f,steel,14);
    }
    bar(m.metal,14,16,silver,.0085f,[&](float t){return lerp(heel+Y*.012f,lerp(heel,tip,.62f),t);});
    const Vec3 d=normalizeSafe(tip-heel,Z);
    bar(c,40,20,black,[&](float t){return lerp(lerp(heel,tip,.58f),tip,t);},[](float t){
        return .0132f*std::pow(std::max(.001f,1-std::pow(std::fabs(2*t-1),12.f)),.35f)+.0010f*std::cos(t*TWO_PI*7)*std::sin(PI*t);
    });
    addCyl(m.metal,tip,tip+d*.014f,.0058f,silver,16);
    disc(m.metal,tip+d*.014f,d,.0058f,silver,16);
}

// ---- seats -----------------------------------------------------------------------------------
// A cushion with a soft edge: p(x,y,out) puts it in place, x and y within half.x, half.y.
// Pleats run along y between the piped seams at x = +-inset; `band` of the far end is cream.
template<class Place>
void cushion(Mesh& c,Vec3 half,float n,float inset,float band,float rear,Vec3 backing,Vec3 out,bool twin,Place p) {
    auto soft=[](float t){return std::sin(HALF_PI*t);};
    const float seamA=inset/half.x;
    auto top=[&](float a,float b) {
        const Vec3 r=rows(a,b,n);
        const float edge=std::pow(std::max(0.f,1-std::pow(r.z,5.f)),.5f);
        const float in=smooth((seamA-std::fabs(a))/.07f)*smooth((band-b)/.05f)*smooth((b+.86f)/.12f);
        const int count=std::max(7,int(inset/.0095f)/2*2+1);
        const float pleat=.0052f*in*std::fabs(std::cos(a/seamA*HALF_PI*count));
        float ditch=.0060f*bell((std::fabs(a)-seamA)*half.x/.006f)*(b<band?1.f:0.f)+.0060f*bell((b-band)*half.y/.006f);
        if(twin) ditch=std::max(ditch,.010f*bell(a*half.x/.008f));
        const float crown=.80f+.20f*(1-r.x*r.x)*(1-r.y*r.y);
        return p(r.x*half.x,r.y*half.y,half.z*edge*crown+(pleat-ditch)*edge);
    };
    // Split at the seams so that the two colours meet in a clean line.
    const float ku=std::asin(std::min(.99f,seamA))/HALF_PI,kv=std::asin(band)/HALF_PI;
    const float us[]={-1,-ku,ku,1},vs[]={-1,kv,1};
    for(int j=0;j<2;j++) for(int i=0;i<3;i++)
        patch(c,i==1?(j?20:twin?96:56):9,j?10:22,out,j?cream:brick,[&](float u,float v){
            return top(soft(lerpf(us[i],us[i+1],u)),soft(lerpf(vs[j],vs[j+1],v)));
        });
    patch(c,18,18,out*-1.f,backing,[&](float u,float v){
        const Vec3 r=rows(soft(2*u-1),soft(2*v-1),n);
        return p(r.x*half.x,r.y*half.y,-rear*std::pow(std::max(0.f,1-std::pow(r.z,5.f)),.5f));
    });
    // Piping: around the edge and along the seams.
    bar(c,76,6,cream,.0036f,[&](float t){
        const float a=TWO_PI*t,co=std::cos(a),si=std::sin(a),r=1/std::pow(std::pow(std::fabs(co),n)+std::pow(std::fabs(si),n),1.f/n);
        return p(half.x*1.002f*r*co,half.y*1.002f*r*si,0);
    });
    for(float s:{-1.f,1.f}) bar(c,26,5,cream,.0024f,[&](float t){return top(s*seamA,lerpf(-.975f,band,t))+out*.0010f;});
    bar(c,30,5,creamSeam,.0022f,[&](float t){return top(lerpf(-.985f,.985f,t),band)+out*.0010f;});
    if(twin) bar(c,26,5,creamSeam,.0024f,[&](float t){return top(0,lerpf(-.95f,.95f,t))+out*.0010f;});
}
void seat(CarBody::CityModel& m,Vec3 hip,float g,float side) {
    Mesh& c=m.cabin;
    // Base: thin, a little higher at the knees.
    const float nose=.115f;
    auto low=[&](float x,float y,float o){return hip+Vec3(x,-.078f+nose*y+.030f*sq(sq(y/.25f))*-.35f+o,.128f+y);};
    cushion(c,{.212f,.245f,.046f},4.6f,.138f,.70f,.022f,black,Y,false,low);
    // Back: low and round-shouldered, no headrest, as thin as a deck chair.
    auto lean=[&](float y){return -.176f-.200f*(y+.27f)-.085f*sq(y+.27f)+.018f*std::cos((y+.10f)*5.f);};
    auto high=[&](float x,float y,float o){
        const float w=1-.10f*smooth((y+.02f)/.28f);
        const float hug=.030f*sq(x/.2f)*smooth((.24f-y)/.3f);
        return hip+Vec3(x*w,.246f+y,lean(y)+hug+o);
    };
    cushion(c,{.206f,.258f,.038f},4.f,.134f,.58f,.017f,brick,Z,false,high);
    // The tube: one hoop behind the back that comes down and forward as the side rails.
    for(float s:{-1.f,1.f}) {
        auto hoop=[&](float t) {
            // hinge (0) up the side to the middle of the top (1)
            const float a=t*HALF_PI;
            const float x=.196f*std::pow(std::max(0.f,std::cos(a)),.42f),y=lerpf(-.240f,.236f,std::pow(std::max(0.f,std::sin(a)),.80f));
            return high(s*x,y,-.0225f);
        };
        bar(c,40,12,tubing,.0098f,hoop);
        const Vec3 hinge=hoop(0),knee=hip+Vec3(s*.200f,-.090f,.330f);
        bar(c,30,12,tubing,[&](float t){
            const Vec3 a=hinge,b=hinge+Vec3(s*.010f,-.090f,.035f),d=hip+Vec3(s*.206f,-.128f,.120f),e=knee+Vec3(0,-.008f,.016f);
            const float q=1-t;
            return a*(q*q*q)+b*(3*q*q*t)+d*(3*q*t*t)+e*(t*t*t);
        },[](float){return .0098f;});
        // Legs to the runner, front and back, and the runner bolted to the floor.
        const float yf=g+kFloor-hip.y+.012f;
        for(float z:{-.075f,.300f}) {
            const Vec3 a=hip+Vec3(s*.203f,z<0?-.128f:-.099f,z<0?-.040f:.302f),b=hip+Vec3(s*.176f,yf,z);
            bar(c,14,10,tubing,.0082f,[&](float t){return lerp(a,b,smooth(t)*.35f+.65f*t);});
        }
        pad(c,hip+Vec3(s*.176f,yf-.002f,.115f),{.0145f,.0105f,.245f},.004f,steel);
        for(float z:{-.112f,.342f}) knob(c,hip+Vec3(s*.176f,yf+.0085f,z),{.0075f,.0045f,.0075f},steel,flat,10);
        // Hinge plate with its round cap.
        const Vec3 pin=hinge+Vec3(s*.0105f,-.012f,.006f);
        addCyl(c,pin-X*(s*.006f),pin+X*(s*.006f),.0215f,tubing,26);
        disc(c,pin+X*(s*.006f),X*s,.0215f,tubing,26);
        knob(c,pin+X*(s*.006f),{.004f,.0085f,.0085f},steel,flat,12);
    }
    for(float z:{.040f,.255f}) bar(c,10,10,tubing,.0075f,[&](float t){return hip+Vec3(.201f*(2*t-1),-.112f+.050f*z-.010f*std::sin(PI*t),z);});
    // Runner latch under the outer knee.
    const Vec3 latch=hip+Vec3(side*.150f,g+kFloor-hip.y+.045f,.335f);
    bar(m.metal,12,8,silver,.0036f,[&](float t){return latch+Vec3(-side*.02f*(1-t),-.012f*(1-t),.050f*t);});
    knob(c,latch+Z*.054f,{.0085f,.0075f,.0095f},black,flat,12);
}
void bench(CarBody::CityModel& m,float g) {
    Mesh& c=m.cabin;
    // Thin pads on the pan over the gearbox; the back is almost upright.
    cushion(c,{.585f,.216f,.048f},8.f,.500f,.70f,.02f,black,Y,true,[&](float x,float y,float o){return Vec3(x,g+.522f+.10f*y+o,-.958f+y);});
    cushion(c,{.632f,.232f,.046f},8.f,.540f,.62f,.02f,black,Z,true,[&](float x,float y,float o){return Vec3(x,g+.768f+y,-1.186f-.24f*y+o);});
    // Riser under the front edge, painted like the body, with its pressed swages.
    patch(c,60,14,Z,enamel,[&](float u,float v){
        const float x=.705f*(2*u-1),h=lerpf(kFloor-.002f,.522f,v);
        const float swage=.006f*smooth((std::fabs(x)-.13f)/.03f)*smooth((.55f-std::fabs(x))/.03f)*bell((v-.45f)*3.4f);
        return Vec3(x,g+h,-.742f-.016f*v*v+swage);
    });
    patch(c,24,4,Y,enamel,[&](float u,float v){return Vec3(.705f*(2*u-1),g+.5215f-.006f*v,lerpf(-.758f,-1.16f,v));});
    // Shelf from the top of the back to the rear window: a felt mat that follows the
    // body all round, with a bound edge in front and its ribs pressed in.
    auto shelf=[&](float u,float v) {
        const float x=.708f*(2*u-1),q=x*x;
        const float z=lerpf(-1.226f,-1.768f+.20f*q+1.50f*q*q*q,v);
        const float t=(-1.226f-z)/.542f;
        return Vec3(x,g+1.004f+.190f*t-.010f*std::sin(PI*t)-.0045f*smooth((.62f-std::fabs(x))/.02f)*sq(std::sin(t*PI*5)),z);
    };
    patch(c,36,44,Y,fibre,shelf);
    bar(c,40,10,roll,.0100f,[&](float t){return shelf(t,0)+Vec3(0,-.001f,.002f);});
    // Painted wall behind the seat with the swell of the wheel housings.
    patch(c,48,14,Z,enamel,[&](float u,float v){
        const float x=.735f*(2*u-1),h=lerpf(.505f,1.000f,v);
        const float swell=.052f*smooth((std::fabs(x)-.625f)/.06f)*(1-smooth((h-.66f)/.17f));
        return Vec3(x,g+h,lerpf(-1.176f,-1.232f,v)+swell);
    });
}

// ---- doors and the panels behind them ----------------------------------------------------------
// The card: brick below, a cream band over it, both held by a pressed frame of the skin.
template<class Skin>
void card(Mesh& m,float s,float z,float h,float hz,float hh,float split,Vec3 chrome,Skin skin) {
    auto at=[&](float a,float b,float d) {
        const Vec3 r=rows(a,b,7.f);
        return skin(z+hz*r.x,h+hh*r.y,d*std::pow(std::max(0.f,1-std::pow(r.z,14.f)),.5f));
    };
    auto soft=[](float t){return std::sin(HALF_PI*t);};
    const float ks=std::asin(split)/HALF_PI;
    patch(m,26,40,-X*s,brick,[&](float u,float v){
        const float a=soft(2*u-1),b=soft(lerpf(-1,ks,v));
        const float press=.0022f*smooth((.86f-std::fabs(a))/.05f)*smooth((split-.18f-b)/.08f)*smooth((b+.86f)/.08f);
        return at(a,b,.0105f-press*(1-std::fabs(std::cos(b*hh*PI/.034f))*.9f));
    });
    patch(m,26,8,-X*s,cream,[&](float u,float v){return at(soft(2*u-1),soft(lerpf(ks,1,v)),.0105f);});
    bar(m,34,6,chrome,.0032f,[&](float t){return at(lerpf(-.990f,.990f,t),split,.0112f);});
    bar(m,84,6,roll,.0042f,[&](float t){
        const float a=TWO_PI*t,co=std::cos(a),si=std::sin(a),r=1/std::pow(std::pow(std::fabs(co),7.f)+std::pow(std::fabs(si),7.f),1/7.f);
        return skin(z+hz*1.004f*r*co,h+hh*1.006f*r*si,.0015f);
    });
}
void door(Mesh& m,float s,float g) {
    const float z0=-.735f,z1=.582f;
    // Nothing of it may look out through the skin, which narrows upwards and to the front.
    auto skin=[&](float z,float h,float d){return Vec3(s*std::min(wall(z,h)-d,skinX(z,h)-.010f),g+h,z);};
    line(m,m,g,.0065f,1.030f,true);
    const size_t start=m.verts.size();
    // Pressed skin: a raised frame round the card, edges folded back, the ledge under the glass.
    patch(m,56,40,-X*s,enamel,[&](float u,float v){
        const float z=lerpf(z0,z1,u),h=lerpf(.408f,1.028f,v);
        const Vec3 r=round((z+.085f)/.515f,(h-.676f)/.236f,7.f);
        const float frame=.0070f*bell((r.z-1.055f)/.040f);
        const float fold=.016f*(sq(std::max(0.f,1-u*18))+sq(std::max(0.f,1-(1-u)*18))+sq(std::max(0.f,1-v*14)));
        return skin(z,h,frame-fold);
    });
    patch(m,64,8,Y-X*(.4f*s),enamel,[&](float u,float v){
        const float z=lerpf(z0,z1,u),a=v*HALF_PI,ahead=smooth((z-.10f)/.26f);
        const float glass=lerpf(.768f,.744f,smooth((z+.6f)/.75f)),h=1.028f+lerpf(.020f,.034f,ahead)*std::sin(a);
        const float in=skin(z,1.028f,0).x*s;
        return Vec3(s*lerpf(in,lerpf(glass,std::max(in+.004f,skinX(z,h)-.0095f),ahead),1-std::cos(a)),g+h,z);
    });
    for(float e:{0.f,1.f}) patch(m,3,20,Z*(e?1.f:-1.f),enamel,[&](float u,float v){
        const float z=e?z1:z0,h=lerpf(.408f,1.028f,v);
        Vec3 p=skin(z,h,-.016f);
        p.x=s*std::min(std::fabs(p.x)+.040f*u,skinX(z,h)-.0095f);
        return p;
    });
    patch(m,30,3,-Y,enamel,[&](float u,float v){return skin(lerpf(z0,z1,u),.408f,-.016f)+X*(s*.055f*v);});
    // One unbroken rubber round the glass.
    bar(m,96,8,roll,.0092f,[&](float t){const Vec3 p=through(doorGlass,t);return Vec3(s*(p.x-.0075f),g+p.y+(p.y-1.23f)*.014f,p.z+(p.z+.19f)*.007f);});
    // Along the pillar the paint ends further in than the glass: a lip of the rubber
    // reaches over that step and under the lining.
    patch(m,40,3,-X*s-Z*.5f,roll,[&](float u,float v){
        const float t=lerpf(.195f,.560f,u);
        const Vec3 p=through(doorGlass,t),along=through(doorGlass,t+.004f)-through(doorGlass,t-.004f);
        const Vec3 out=normalizeSafe(Vec3(0,-along.z,along.y),Z);
        return Vec3(s*(p.x-.0105f),g+p.y,p.z)+out*(.027f*v*std::pow(std::max(0.f,std::sin(PI*u)),.35f));
    });
    card(m,s,-.085f,.676f,.500f,.226f,.52f,polished,skin);

    const Vec3 in=-X*s;
    // Winder: rose, bent arm and an ivory knob.
    const Vec3 w=skin(.235f,.838f,.011f);
    addCyl(m,w,w+in*.012f,.0205f,polished,30);
    disc(m,w+in*.012f,in,.0205f,polished,30);
    knob(m,w+in*.013f,{.0105f,.0105f,.0105f},polished,flat,16);
    const Vec3 e=w+Vec3(0,-.082f,-.030f)+in*.026f;
    bar(m,20,12,polished,[&](float t){return lerp(w+in*.015f,e,t)+in*(.007f*std::sin(PI*t));},[](float t){return lerpf(.0088f,.0058f,t);});
    bar(m,12,16,bakelite,[&](float t){return e+in*(-.004f+.034f*t);},[](float t){return .0112f*std::pow(std::max(.001f,1-std::pow(std::fabs(2*t-1),5.f)),.45f);});
    // Door catch at the back end: plate, lever and its return.
    const Vec3 l=skin(-.430f,.842f,.011f);
    pad(m,l+in*.002f,{.004f,.0215f,.0430f},.0035f,polished);
    addCyl(m,l+in*.004f+Z*.022f,l+in*.021f+Z*.022f,.0098f,polished,20);
    bar(m,20,12,polished,[&](float t){return l+in*(.021f+.004f*std::sin(PI*t))+Vec3(0,-.012f*t*t,.026f-.092f*t);},[](float t){return .0078f*std::sqrt(std::max(.05f,1-sq(sq(std::max(0.f,2*t-1)))));});
    // Pull strap between two bright caps.
    const Vec3 a=skin(.150f,.702f,.013f),b=skin(-.170f,.702f,.013f);
    for(float side:{-1.f,1.f}) patch(m,30,4,in*side,black,[&](float u,float v){
        const float arc=std::sin(PI*u);
        return lerp(a,b,u)+in*(.004f+.034f*std::pow(std::max(0.f,arc),.8f)+.0018f*side)+Y*((v-.5f)*.027f-.010f*arc);
    });
    for(float side:{-1.f,1.f}) bar(m,30,6,black,.0021f,[&](float u){
        const float arc=std::sin(PI*u);
        return lerp(a,b,u)+in*(.004f+.034f*std::pow(std::max(0.f,arc),.8f))+Y*(side*.0135f-.010f*arc);
    });
    for(Vec3 p:{a,b}) {
        pad(m,p+in*.005f,{.0048f,.0175f,.0165f},.0045f,polished);
        knob(m,p+in*.010f,{.0025f,.0050f,.0050f},polished,flat,10);
    }
    dress(m,start);
    // The lining was made before `start`; give it its enamel too.
    dress(m,0);
}
void quarters(CarBody::CityModel& m,float g) {
    Mesh& c=m.cabin;
    for(float s:{-1.f,1.f}) {
        auto skin=[&](float z,float h,float d){return Vec3(s*(wall(z,h)-d),g+h,z);};
        patch(c,40,40,-X*s,enamel,[&](float u,float v){
            const float z=lerpf(-1.480f,-.752f,u),h=lerpf(kFloor-.004f,1.050f,v);
            const Vec3 r=round((z+1.030f)/.232f,(h-.770f)/.178f,6.f);
            return skin(z,h,.0065f*bell((r.z-1.07f)/.055f)-.014f*sq(std::max(0.f,1-(1-u)*14)));
        });
        card(c,s,-1.030f,.770f,.221f,.168f,.50f,steel,skin);
        patch(c,30,4,Y,enamel,[&](float u,float v){
            const float z=lerpf(-1.480f,-.752f,u);
            return Vec3(s*lerpf(wall(z,1.05f),lerpf(.713f,.757f,smooth((z+1.45f)/.65f)),v),g+1.050f-.012f*v*v,z);
        });
        // The rubber that the door shuts on: up the post, along the sill, up in front.
        bar(c,72,8,roll,.0082f,[&](float t){
            const float q=t*3;
            auto in=[&](float z,float h){return Vec3(s*std::min(wall(z,h)-.0015f,skinX(z,h)-.018f),g+h,z);};
            if(q<1) return in(-.7435f,lerpf(1.040f,.411f,q));
            if(q<2) return in(lerpf(-.7435f,.5860f,q-1),.4100f);
            return in(.5860f,lerpf(.411f,.985f,q-2));
        });
        knob(c,Vec3(s*(wall(-.7435f,1.04f)-.0015f),g+1.040f,-.7435f),{.0082f,.0060f,.0082f},roll,flat,12);
        bar(c,88,8,roll,.0098f,[&](float t){const Vec3 p=through(rearQuarter,t);return Vec3(s*(p.x-.0075f),g+p.y+(p.y-1.20f)*.022f,p.z+(p.z+1.10f)*.012f);});
    }
}

// ---- outside -------------------------------------------------------------------------------------
constexpr float kHatchX=.430f, kHatchZ=-.262f, kHatchL=.372f;           // the folding roof: half width, middle, half length
// The canvas over the front seats that every one of these cars had. It lies on the
// body's own roof, near and traffic model alike, so nothing pops with the distance.
void canvas(Design& d) {
    Mesh& sh=d.m.shell;
    const float g=d.g;
    struct Tile {Vec3 a,b,c;};
    std::vector<Tile> top;
    for(size_t i=0;i+2<sh.idx.size();i+=3) {
        const Tile t{sh.verts[sh.idx[i]].pos,sh.verts[sh.idx[i+1]].pos,sh.verts[sh.idx[i+2]].pos};
        const float low=std::min(t.a.y,std::min(t.b.y,t.c.y))-g;
        const float z0=std::min(t.a.z,std::min(t.b.z,t.c.z)),z1=std::max(t.a.z,std::max(t.b.z,t.c.z));
        if(low>1.36f && z1>kHatchZ-kHatchL-.02f && z0<kHatchZ+kHatchL+.02f) top.push_back(t);
    }
    auto over=[&](float x,float z) {
        float h=-9;
        for(const auto& t:top) {
            const float ux=t.b.x-t.a.x,uz=t.b.z-t.a.z,vx=t.c.x-t.a.x,vz=t.c.z-t.a.z,det=ux*vz-uz*vx;
            if(std::fabs(det)<1e-10f) continue;
            const float p=((x-t.a.x)*vz-(z-t.a.z)*vx)/det,q=((z-t.a.z)*ux-(x-t.a.x)*uz)/det;
            if(p>=-1e-4f && q>=-1e-4f && p+q<=1.0002f) h=std::max(h,t.a.y+(t.b.y-t.a.y)*p+(t.c.y-t.a.y)*q);
        }
        return h>-8?h:g+roofAt(x,z)+.0075f;
    };
    const size_t start=sh.verts.size();
    const Vec3 cloth(.040f,.039f,.038f);
    auto at=[&](float a,float b) {
        const Vec3 r=rows(a,b,8.f);
        const float edge=std::pow(std::max(0.f,1-std::pow(r.z,18.f)),.5f);
        // Two bows show through it, and the folds it is laid in lie at the back.
        const float bows=.0035f*(bell((r.y-.36f)/.05f)+bell((r.y+.22f)/.05f))+.0060f*bell((r.y+.80f)/.050f)+.0045f*bell((r.y+.67f)/.040f);
        const float x=kHatchX*r.x,z=kHatchZ+kHatchL*r.y;
        return Vec3(x,over(x,z)+.0015f+(.0080f+bows)*edge,z);
    };
    auto soft=[](float t){return std::sin(HALF_PI*t);};
    patch(sh,d.close?30:12,d.close?64:12,Y,cloth,[&](float u,float v){return at(soft(2*u-1),d.close?2*v-1:soft(2*v-1));});
    if(d.close) bar(sh,120,8,roll,.0060f,[&](float t){
        const float a=TWO_PI*t,co=std::cos(a),si=std::sin(a),r=1.004f/std::pow(std::pow(std::fabs(co),8.f)+std::pow(std::fabs(si),8.f),1/8.f);
        const float x=kHatchX*r*co,z=kHatchZ+kHatchL*r*si;
        return Vec3(x,over(x,z)+.0020f,z);
    });
    for(size_t i=start;i<sh.verts.size();++i) sh.verts[i].uv[0]=-float(Cover::Hide);
}
// The foot of the outside mirror is thicker than the door: what stood out inside goes
// back into the skin.
void mirrorFoot(Design& d) {
    for(int side:{PanelMirrorL,PanelMirrorR}) for(auto& v:d.m.panel[side].verts) {
        const float skin=.7305f-.285f*(v.pos.y-d.g-1.068f)-.067f*(v.pos.z-.414f);
        if(std::fabs(v.pos.x)<skin) v.pos.x=std::copysign(skin,v.pos.x);
    }
}

// ---- overhead -----------------------------------------------------------------------------------
void overhead(CarBody::CityModel& m,float g) {
    Mesh& c=m.cabin;
    // The rubber of the windscreen, drawn smooth over the coarse frame of the model.
    static const float w[][3]={{0,1.121f,.635f},{.15f,1.120f,.630f},{.30f,1.116f,.615f},{.42f,1.110f,.595f},{.52f,1.105f,.575f},{.585f,1.106f,.556f},
        {.614f,1.120f,.530f},{.622f,1.155f,.490f},{.618f,1.200f,.447f},{.610f,1.250f,.398f},{.594f,1.300f,.349f},{.574f,1.350f,.301f},{.550f,1.388f,.268f},
        {.500f,1.419f,.254f},{.40f,1.441f,.257f},{.30f,1.451f,.264f},{.15f,1.461f,.271f},{0,1.465f,.277f}};
    constexpr int W=18;
    auto frame=[&](float t) {
        const float f=clampf(t,0,1)*(W-1); const int i=std::min(W-2,int(f)); const float u=f-i;
        auto P=[&](int k){
            if(k<0) return Vec3(-w[1][0],w[1][1],w[1][2]);
            if(k>=W) return Vec3(-w[W-2][0],w[W-2][1],w[W-2][2]);
            return Vec3(w[k][0],w[k][1],w[k][2]);
        };
        const Vec3 a=P(i-1),b=P(i),d=P(i+1),e=P(i+2);
        return (b*2.f+(d-a)*u+(a*2.f-b*5.f+d*4.f-e)*(u*u)+(b*3.f-a-d*3.f+e)*(u*u*u))*.5f;
    };
    for(float s:{-1.f,1.f}) bar(c,72,10,roll,.0125f,[&](float t){
        const Vec3 p=frame(t),in=normalizeSafe(Vec3(-p.x*1.4f,1.285f-p.y,0),Y);
        return Vec3(s*p.x,g+p.y,p.z)+Vec3(s*in.x,in.y,0)*.004f-Vec3(0,.6f,.8f)*.006f;
    });
    bar(c,80,8,roll,.0115f,[&](float t){const Vec3 p=through(rearScreen,t);return Vec3(p.x*1.006f,g+p.y-(p.y<1.3f?.0070f:.0030f),p.z+.0055f);});
    // The opening of the folding roof: a frame let into the cloth, a bow, the latch in front.
    auto hatch=[&](float x,float z,float o){return Vec3(x,g+roofAt(x,z)-o,z);};
    for(float o:{.0095f,.0150f}) bar(c,110,8,o>.01f?bakelite:lintel*.72f,o>.01f?.0052f:.0085f,[&](float t){
        const float a=TWO_PI*t,co=std::cos(a),si=std::sin(a),r=1/std::pow(std::pow(std::fabs(co),8.f)+std::pow(std::fabs(si),8.f),1/8.f);
        const float k=o>.01f?.985f:1.f;
        return hatch(kHatchX*.94f*k*r*co,kHatchZ+kHatchL*.94f*k*r*si,o);
    });
    const Vec3 catchAt=hatch(0,kHatchZ+kHatchL*.94f-.030f,.0185f);
    pad(c,catchAt,{.034f,.0060f,.0150f},.0045f,bakelite,Quat::rotX(-.12f));
    addCyl(m.metal,catchAt,catchAt-Y*.016f,.0095f,silver,20);
    disc(m.metal,catchAt-Y*.016f,-Y,.0095f,silver,20);
    bar(m.metal,18,12,silver,[&](float t){return catchAt+Vec3(-.012f+.098f*t,-.0125f-.007f*std::sin(PI*t),-.018f*t*t);},
        [](float t){return .0060f*std::sqrt(std::max(.04f,1-std::pow(std::fabs(2*t-1),10.f)));});
    // Bows that hold the cloth up.
    for(float z:{-.250f,-.720f,-1.070f}) bar(c,44,6,lintel*.72f,.0034f,[&](float t){
        const float x=.628f*(2*t-1);
        return Vec3(x,g+roofAt(x,z)-.0125f,z);
    });
    // Folding visors, one pivot each, clipped flat to the cloth.
    for(float s:{-1.f,1.f}) {
        auto at=[&](float a,float b,float o){
            const Vec3 r=round(a,b,5.f);
            const float x=s*.325f+.150f*r.x,z=.178f+.054f*r.y;
            return Vec3(x,g+roofAt(x,z)-.030f+o*std::pow(std::max(0.f,1-std::pow(r.z,8.f)),.5f),z);
        };
        for(float side:{-1.f,1.f}) patch(c,24,12,Y*side,cream,[&](float u,float v){
            return at(std::sin(HALF_PI*(2*u-1)),std::sin(HALF_PI*(2*v-1)),.0075f*side);
        });
        bar(c,80,6,creamSeam,.0022f,[&](float t){
            const float a=TWO_PI*t,co=std::cos(a),si=std::sin(a),r=1/std::pow(std::pow(std::fabs(co),5.f)+std::pow(std::fabs(si),5.f),.2f);
            return at(.995f*r*co,.995f*r*si,0);
        });
        bar(m.metal,16,8,silver,.0030f,[&](float t){
            const float x=s*lerpf(.500f,.470f,t);
            return Vec3(x,g+lerpf(roofAt(x,.236f)-.010f,roofAt(x,.226f)-.030f,t),lerpf(.240f,.226f,t));
        });
    }
    // Small mirror with the roof lamp in its foot.
    const Vec3 p(0,g+1.392f,.222f),root(0,g+1.452f,.245f);
    pad(c,root+Vec3(0,-.004f,-.012f),{.030f,.013f,.020f},.010f,bakelite,Quat::rotX(-.42f));
    pad(c,root+Vec3(0,-.0155f,-.018f),{.021f,.0045f,.013f},.004f,cream,Quat::rotX(-.42f));
    bar(m.metal,10,10,silver,.0042f,[&](float t){return lerp(root+Vec3(0,-.012f,.002f),p+Vec3(0,.010f,.010f),t);});
    for(float side:{-1.f,1.f}) patch(side>0?c:m.shell,24,12,Z*side,side>0?pale:Vec3(.39f,.52f,.63f),[&](float u,float v){
        const Vec3 r=round(std::sin(HALF_PI*(2*u-1)),std::sin(HALF_PI*(2*v-1)),4.5f);
        const float k=side>0?1.f:.97f;
        return p+Vec3(.088f*k*r.x,.0265f*k*r.y,side>0?.014f*std::pow(std::max(0.f,1-std::pow(r.z,6.f)),.5f):-.0035f);
    });
    for(int k=0;k<72;k++) {
        auto e=[&](float t){const float a=TWO_PI*t,co=std::cos(a),si=std::sin(a),r=1/std::pow(std::pow(std::fabs(co),4.5f)+std::pow(std::fabs(si),4.5f),1/4.5f);
            return p+Vec3(.088f*r*co,.0265f*r*si,-.001f);};
        addCyl(c,e(k/72.f),e((k+1)/72.f),.0036f,pale,7);
    }
}
} // namespace hatchbackCab

template<> struct OwnCabin<CarKind::Hatchback> {
    static constexpr Own kind = Own::Whole;
    static void build(Design& d) {
        using namespace hatchbackCab;
        auto& m=d.m;
        const float g=d.g;
        for(const auto& x:dressing) m.live.covers.push_back({x.col,int(x.as)});
        m.live.covers.push_back({lintel*.72f,int(Cover::Cloth)});
        m.live.tank=40.f;
        line(m.shell,m.cabin,g,.0075f,1.000f,false);
        rail(m.shell,g);
        ground(m,g);
        dash(m,g);
        switches(m,g);
        pod(m,g,d.kind);
        steering(m.steering);
        column(m,d.cab,g);
        pedals(m,d.cab,g);
        levers(m,g);
        for(float s:{-1.f,1.f}) {
            seat(m,{s*std::fabs(d.cab.hip.x),d.cab.hip.y,d.cab.hip.z},g,s);
            door(m.panel[s<0?PanelDoorL:PanelDoorR],s,g);
        }
        bench(m,g);
        quarters(m,g);
        overhead(m,g);
    }
    static void body(Design& d) {
        hatchbackCab::canvas(d);
        if(d.close) hatchbackCab::mirrorFoot(d);
    }
};
