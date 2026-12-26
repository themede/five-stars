// Cuneo: the cabin, after Lamborghini Countach LP500 S. Model assets/cars/cuneo.glb.
//
// Modelled by hand, the source has nothing but the boot liners. Metres of the body, y from
// the road, +Z forward. Black leather above the belt, champagne hide below it: one long box
// of dials on a flat deep shelf, a ramp with two rails falling to a wide flat tunnel with an
// open dog-leg gate, one-piece seats of separate cross pads, sills as broad as an armchair.
namespace cuneoCab {
using dialPrint::stroke;
using dialPrint::dialNumber;
const Vec3 hide(.545f,.365f,.205f),hideDeep(.372f,.236f,.126f),suede(.452f,.322f,.198f);
const Vec3 black(.031f,.029f,.028f),coal(.0155f,.0160f,.0170f),carpet(.104f,.062f,.037f);
const Vec3 gloss(.005f,.009f,.014f),alu(.47f,.51f,.57f),dialInk(.0062f,.0066f,.0072f);
const Vec3 ivory(.86f,.84f,.76f),orange(.98f,.155f,.012f),thread(.70f,.54f,.355f),darkThread(.115f,.108f,.104f);
const Vec3 belt(.024f,.024f,.026f),gold(.93f,.52f,.085f);

// A surface wound by its own parameters: s=+1 faces cross(d/du,d/dv). Unlike patch() it
// may turn through any angle, as leather round a roll does.
template<class Surface>
void sheet(Mesh& m,int nu,int nv,float s,Vec3 color,Surface point) {
    const uint32_t base=uint32_t(m.verts.size()),stride=nu+1;
    for(int j=0;j<=nv;++j) for(int i=0;i<=nu;++i) {
        SimpleVertex v{};
        v.pos=point(float(i)/nu,float(j)/nv);
        v.col=color;
        v.uv[0]=v.pos.x+v.pos.z; v.uv[1]=v.pos.y+v.pos.z;
        m.verts.push_back(v);
    }
    for(int j=0;j<nv;++j) for(int i=0;i<nu;++i) {
        const uint32_t a=base+j*stride+i,b=a+1,d=a+stride,e=d+1;
        auto at=[&](uint32_t k){return m.verts[k].pos;};
        const Vec3 n1=cross(at(b)-at(a),at(d)-at(a))*s,n2=cross(at(e)-at(b),at(d)-at(b))*s;
        if(lengthSq(n1)>1.e-14f) emitTri(m,a,b,d,n1);
        if(lengthSq(n2)>1.e-14f) emitTri(m,b,e,d,n2);
    }
}
// Round cord along a curve: piping, rails, straps' edges.
template<class Curve>
void pipe(Mesh& m,int n,int segs,float r,Vec3 color,Vec3 ref,Curve p,bool closed=false) {
    sheet(m,n,segs,-1,color,[&](float u,float v) {
        const float e=.004f;
        const float a=closed?u-e:std::max(0.f,u-e),b=closed?u+e:std::min(1.f,u+e);
        auto at=[&](float t){return p(closed?t-std::floor(t):t);};
        const Vec3 t=normalizeSafe(at(b)-at(a),X),side=normalizeSafe(cross(t,ref),X),up=cross(side,t);
        return at(u)+(up*std::cos(v*TWO_PI)+side*std::sin(v*TWO_PI))*r;
    });
}
template<class Curve>
void stitch(Mesh& m,int n,float width,Vec3 color,Vec3 normal,Curve p,float part=.60f) {
    for(int i=0;i<n;++i) stroke(m,normal,p((i+.2f)/n)+normal*.0009f,p((i+.2f+part)/n)+normal*.0009f,width,color);
}
// Catmull-Rom through a row of stations.
float along(const float* k,int n,float t) {
    t=clampf(t,0,float(n-1));
    const int i=std::min(int(t),n-2);
    const float f=t-i,a=k[std::max(i-1,0)],b=k[i],c=k[i+1],d=k[std::min(i+2,n-1)];
    return b+.5f*f*(c-a+f*(2*a-5*b+4*c-d+f*(3*(b-c)+d-a)));
}
float ramp(float a,float b,float t) { return saturate((t-a)/(b-a)); }
// A rounded rectangle as one closed line, u once round. Starts at the right end of the top.
Vec3 frameLine(float u,float hw,float hh,float r) {
    u=(u-std::floor(u))*4;
    const int k=std::min(int(u),3);
    const float f=u-k,round=.36f;
    // Corner k, then the straight side to the next one, counterclockwise as the driver sees it.
    const float cx=(k==0||k==3?1.f:-1.f)*(hw-r),cy=(k<2?1.f:-1.f)*(hh-r);
    if(f<round) {
        const float a=(k+f/round)*HALF_PI;
        return Vec3(cx+r*std::cos(a),cy+r*std::sin(a),0);
    }
    const float a=(k+1)*HALF_PI,t=(f-round)/(1-round);
    const float nx=(k+1==4||k+1==3||k+1==0?1.f:-1.f)*(hw-r),ny=(k+1<2||k+1==4?1.f:-1.f)*(hh-r);
    return Vec3(lerpf(cx,nx,t)+r*std::cos(a),lerpf(cy,ny,t)+r*std::sin(a),0);
}

// ---- the windscreen and the roof as they are --------------------------------------------
// Where the edge of the glass runs: the mesh may have all its vertices in the corners.
struct Screen {
    const Mesh& m;
    float half=0,bottom=10,top=-10;
    explicit Screen(const Mesh& glass):m(glass) {
        for(const auto& v:m.verts){half=std::max(half,v.pos.x);bottom=std::min(bottom,v.pos.y);top=std::max(top,v.pos.y);}
    }
    Vec3 cut(float at,bool level,bool high) const {
        Vec3 best(0,10,0); float score=-100;
        for(size_t i=0;i<m.idx.size();i+=3) for(int k=0;k<3;k++) {
            const Vec3 a=m.verts[m.idx[i+k]].pos,b=m.verts[m.idx[i+(k+1)%3]].pos;
            const float l=level?a.y:a.x,r=level?b.y:b.x;
            if((l>at)==(r>at)) continue;
            const Vec3 p=lerp(a,b,(at-l)/(r-l));
            const float test=level?p.x:high?p.y:-p.y;
            if(test>score){score=test;best=p;}
        }
        return best;
    }
    Vec3 low(float x) const {return cut(clampf(x,-.985f*half,.985f*half),false,false);}
    Vec3 high(float x) const {return cut(x,false,true);}
    Vec3 side(float y) const {return cut(clampf(y,bottom+.006f,top-.006f),true,true);}   // the right one
};

// ---- dials ---------------------------------------------------------------------------------
constexpr float kSweep=2.27f,kRake=.215f,kRound=.0555f,kSmall=.0275f;
const Vec3 kFace(-.378f,.744f,.535f);           // between the two large dials
constexpr float kBoxLeft=-.710f,kBoxRight=.018f,kBoxTop=.871f,kBoxBottom=.652f,kBoxFront=.447f;
constexpr float kDialX[8]={-.2850f,-.2220f,-.0945f,0,.0945f,.2220f,.2850f,.3480f};

void dials(Design& d) {
    auto& m=d.m; auto& c=m.cabin; auto& b=m.glow; auto& live=m.live;
    const Quat q=Quat::rotX(kRake);
    const Vec3 up=rotate(q,Y),out=rotate(q,-Z),o=kFace+Y*d.g;
    auto face=[&](float x,float y,float z=0.f){return o+X*x+up*y+out*z;};
    auto ray=[&](float a){return X*std::sin(a)+up*std::cos(a);};
    // One plane of satin black, let into the box; every instrument stands on it in a ring.
    const float mid=.5f*(kBoxLeft+kBoxRight)-o.x,half=.5f*(kBoxRight-kBoxLeft)-.016f;
    patch(c,24,6,out,coal,[&](float u,float v){return face(mid+(2*u-1)*half,-.092f+.200f*v,-.004f);});
    using R=CabinLive::Reads;
    struct Small { R reads; float lo,hi,from,to; const char* name; float red; };
    const Small small[8]={
        {R::Coolant,40,150,1.05f,-1.05f,"OIL",.86f},{R::Coolant,40,130,1.05f,-1.05f,"TEMP",.84f},{},
        {R::Count,0,1,0,0,"VOLT",9},{},
        {R::Rpm,-1400,7600,1.05f,-1.05f,"BAR",9},{R::Fuel,0,1,1.05f,-1.05f,"FUEL",9},{R::Hour12,0,12,0,0,"",9}};
    for(int i=0;i<8;i++) {
        const bool large=i==2||i==4;
        const float r=large?kRound:kSmall;
        const Vec3 p=face(kDialX[i],large?0.f:.0215f);
        // A stepped bezel: matt outer ring, thin bright lip, then the sunken dial.
        sweepArc(p+out*.0035f,out,up,X,r+.0032f,0,TWO_PI,large?72:44,.0068f,.0034f,coal,c);
        sweepArc(p+out*.0086f,out,up,X,r+.0014f,0,TWO_PI,large?72:44,.0012f,.0011f,alu,m.metal);
        disc(b,p,out,r,dialInk,large?64:40);
        auto mark=[&](float a,float r0,float r1,float w,Vec3 col){stroke(b,out,p+out*.0009f+ray(a)*r0,p+out*.0009f+ray(a)*r1,w,col);};
        if(large) {
            const bool tach=i==4;
            const int whole=8,part=tach?5:4;
            const float redAt=tach?carSpec(d.kind).engine.redlineRpm/8000.f:9.f;
            for(int j=0;j<=whole*part;j++) {
                const float t=float(j)/(whole*part),a=kSweep*(2*t-1);
                const bool big=j%part==0;
                mark(a,r-.0028f,r-(big?.0112f:.0070f),big?.0019f:.0009f,t>=redAt-.001f?orange:ivory);
                if(big) dialNumber(b,q,p+out*.0009f+ray(a)*(r-.0180f),j/part*(tach?1:40),tach?.205f:.146f,t>=redAt-.001f?orange:ivory);
            }
            if(tach) sweepArc(p+out*.0006f,out,up,X,r-.0040f,kSweep*(2*redAt-1),kSweep,20,.0004f,.0016f,orange,b);
            lcdLegend(b,p+up*.0125f-X*(tach?.0062f:.0080f)+out*.0009f,q,tach?"RPM":"KM/H",1.05f,ivory);
            // Odometer in the speedometer, the gear engaged in the rev counter.
            const Vec3 window=p-up*.0245f;
            pad(b,window+out*.0004f,{tach?.0088f:.0165f,tach?.0078f:.0050f,.0006f},.0004f,Vec3(.018f,.018f,.019f),q);
            if(!tach) {
                const int count[5]={4,2,7,1,8};
                for(int k=0;k<5;k++) dialNumber(b,q,window+X*((k-2)*.0060f)+out*.0014f,count[k],.128f,k==4?orange:ivory);
            } else {
                m.readout=window+out*.0016f;
                live.texts.push_back({window+out*.0018f,q,CabinLive::Writes::Gear,.205f,.012f,ivory,false});
            }
            m.dial[tach]=p+out*.0045f;
            CabinLive::Hand hand;
            hand.at=p+out*.0045f; hand.rot=q; hand.reads=tach?R::Rpm:R::Kmh;
            hand.lo=0; hand.hi=tach?8000.f:320.f; hand.sweepFrom=kSweep; hand.sweepTo=-kSweep; hand.tint=orange;
            live.hands.push_back(hand);
        } else {
            const Small& s=small[i];
            CabinLive::Hand hand;
            hand.at=p+out*.0040f; hand.rot=q; hand.tint=orange; hand.length=.50f; hand.width=.72f;
            if(i==7) {
                for(int j=0;j<12;j++) mark(TWO_PI*j/12,r-.0022f,r-(j%3?.0056f:.0078f),j%3?.0010f:.0019f,ivory);
                for(int j=0;j<4;j++) dialNumber(b,q,p+out*.0009f+ray(HALF_PI*j)*(r-.0128f),j?3*j:12,.092f,ivory);
                hand.tint=ivory; hand.reads=R::Hour12; hand.length=.31f; hand.width=1.05f; live.hands.push_back(hand);
                hand.at=p+out*.0050f; hand.reads=R::Minute; hand.length=.47f; hand.width=.75f; live.hands.push_back(hand);
            } else {
                for(int j=0;j<=8;j++) {
                    const float t=j/8.f,a=-1.05f+2.10f*t;
                    mark(a,r-.0024f,r-(j%4?.0060f:.0092f),j%4?.0010f:.0019f,t>s.red||(i==6&&j==0)?orange:ivory);
                }
                if(i==1||i==0) for(int j=0;j<2;j++) dialNumber(b,q,p+out*.0009f+ray(j?.80f:-.80f)*(r-.0140f),j?(i?120:140):50,.080f,ivory);
                if(i==6) { lcdLegend(b,p+ray(-1.0f)*(r-.0135f)-up*.003f+out*.0009f,q,"E",.95f,ivory); lcdLegend(b,p+ray(1.0f)*(r-.0135f)-up*.003f-X*.002f+out*.0009f,q,"F",.95f,ivory); }
                const float w=.0021f*float(std::strlen(s.name));
                lcdLegend(b,p-up*.0165f-X*w+out*.0009f,q,s.name,1.05f,ivory);
                hand.reads=s.reads; hand.lo=s.lo; hand.hi=s.hi; hand.sweepFrom=s.from; hand.sweepTo=s.to;
                if(s.reads==R::Count) stroke(b,out,p+out*.0022f-ray(.22f)*.004f,p+out*.0022f+ray(.22f)*.0225f,.0015f,orange);
                else live.hands.push_back(hand);
            }
        }
        addCyl(c,p,p+out*.0062f,large?.0066f:.0040f,coal,20);
        disc(c,p+out*.0063f,out,large?.0066f:.0040f,coal,20);
    }
    patch(m.needle,1,3,-Z,Vec3(1),[&](float u,float v){
        return Vec3((2*u-1)*lerpf(.00165f,.00060f,v),-.0085f+.0530f*v,0);
    });
    // The rows of tell-tales under the small dials: dark lenses until something lights up.
    const Vec3 lens[8]={{.040f,.014f,.012f},{.014f,.032f,.018f},{.013f,.020f,.046f},{.042f,.028f,.010f},
                        {.014f,.032f,.018f},{.042f,.028f,.010f},{.040f,.014f,.012f},{.013f,.020f,.046f}};
    int n=0;
    for(float side:{-1.f,1.f}) {
        const float x0=side<0?-.2535f:.2850f;
        const int count=side<0?4:5;
        pad(c,face(x0,-.038f,.0006f),{side<0?.061f:.092f,.0125f,.0040f},.0030f,gloss,q);
        for(int j=0;j<count;j++) {
            const Vec3 p=face(x0+(j-.5f*(count-1))*(side<0?.0290f:.0355f),-.038f,.0050f);
            sweepArc(p,out,up,X,.0092f,0,TWO_PI,26,.0012f,.0010f,alu,m.metal);
            disc(b,p+out*.0003f,out,.0088f,lens[n%8],22);
            const bool told=(side<0&&(j==1||j==2))||(side>0&&(j==0||j==1));
            if(told) live.lamps.push_back({p+out*.0014f,q,side<0?(j==1?CabinLive::Tells::Lights:CabinLive::Tells::Brake):
                                                          (j==0?CabinLive::Tells::Abs:CabinLive::Tells::Traction),.215f});
            ++n;
        }
    }
    // Reset knob and dimmer between them.
    for(float x:{-.0465f,.0465f}) {
        addCyl(c,face(x,-.047f,-.002f),face(x,-.047f,.012f),.0055f,coal,18);
        disc(c,face(x,-.047f,.0121f),out,.0055f,gloss,18);
    }
}

// The long leather box. The frame is thick and rounded, its top lip nearer than the foot.
void box(Design& d) {
    Mesh& c=d.m.cabin;
    const float hw=.5f*(kBoxRight-kBoxLeft),hh=.5f*(kBoxTop-kBoxBottom);
    const Vec3 mid(.5f*(kBoxLeft+kBoxRight),d.g+.5f*(kBoxTop+kBoxBottom),kBoxFront);
    auto ring=[&](float u,float inset,float depth) {
        Vec3 p=frameLine(u,hw-inset,hh-inset,std::max(.021f-.55f*inset,.006f));
        // The foot of the frame stands back, and it lifts over the column.
        const float lean=.112f*(hh-p.y)*(1-saturate(depth*3.2f));
        float lift=0;
        if(p.y<-.5f*hh) lift=.016f*std::exp(-sq((mid.x+p.x-d.cab.wheelHub.x)/.085f))*(1-saturate(depth*4));
        const float fall=p.y>0?.020f*saturate(depth/.48f):0;
        return mid+Vec3(p.x,p.y+lift-fall,lean+depth);
    };
    const float in[]={0,0,0,.0012f,.0045f,.0095f,.0150f,.0185f,.0200f,.0205f,.0205f,.0210f};
    const float dz[]={.483f,.250f,.0260f,.0090f,.0022f,0,.0018f,.0060f,.0125f,.0220f,.0500f,.1080f};
    for(int part=0;part<2;part++) {
        const int a=part?5:0,n=part?6:5;
        sheet(c,144,n*2,-1,black,[&](float u,float v) {
            const float k=a+v*n;
            return ring(u,along(in,12,k),along(dz,12,k));
        });
    }
    // Two rows of thread along the edge and a welt between the lid and the front.
    pipe(c,144,6,.0021f,coal,Z,[&](float u){return ring(u,.0003f,.0275f);},true);
    // Stitches of one length: frameLine runs slower round the corners than along the sides.
    auto sew=[&](float inset,float depth,bool edge) {
        const int fine=720; float run=0,next=0,from=0;
        Vec3 last=ring(0,inset,depth);
        bool down=false;
        for(int i=1;i<=fine;i++) {
            const float u=float(i)/fine; const Vec3 p=ring(u,inset,depth);
            run+=length(p-last); last=p;
            if(run<next) continue;
            if(down) {
                const Vec3 a=ring(from,inset,depth),b=p;
                const Vec3 n=edge?-Z:normalizeSafe(cross(b-a,Z),Y);
                if(edge || a.y>mid.y-hh+.030f) stroke(c,n,a,b,edge?.0012f:.0011f,darkThread);
            }
            from=u; next=run+(down?.0032f:.0054f); down=!down;
        }
    };
    sew(.0098f,-.0009f,true);
    for(float at:{.036f,.043f}) sew(-.0008f,at,false);
    // The back of the box, seen through the windscreen.
    sheet(c,88,4,1,black,[&](float u,float v){Vec3 p=ring(u,0,.483f);return lerp(p,Vec3(mid.x,mid.y,p.z),v);});
}

// ---- the wheel, in the frame of the rim ------------------------------------------------------
void wheel(Mesh& w,float radius) {
    const float mid=radius-.0045f;      // the hands close here
    auto rim=[&](float a,float t,float grow=0.f) {
        const Vec3 r=X*std::sin(a)+Y*std::cos(a);
        return r*(mid+(.0142f+grow)*std::cos(t))+Z*((.0152f+grow)*std::sin(t));
    };
    sheet(w,112,16,1,black,[&](float u,float v){return rim(u*TWO_PI,v*TWO_PI);});
    // The seam runs round the inside of the rim, laced.
    pipe(w,128,6,.0011f,coal,Z,[&](float u){return rim(u*TWO_PI,2.62f,-.0002f);},true);
    for(int i=0;i<150;i++) {
        const float a=TWO_PI*i/150;
        const Vec3 p=rim(a,2.30f,.0008f),q=rim(a+.026f,2.94f,.0008f);
        stroke(w,normalizeSafe(p-(X*std::sin(a)+Y*std::cos(a))*mid,Z),p,q,.0012f,darkThread);
    }
    // Three flat spokes of black sheet, dished towards the driver, a hole in each.
    for(float angle:{PI,1.72f,-1.72f}) {
        const Vec3 dir=X*std::sin(angle)+Y*std::cos(angle),side=cross(Z,dir);
        auto blade=[&](float u,float v,float lift) {
            const float half=.0165f+.0150f*sq(1-u)+.0045f*sq(sq(u));
            return dir*(.022f+(mid-.032f)*u)+side*((2*v-1)*half)+Z*(.0240f*(1-smooth(u*1.10f))-.004f+lift);
        };
        for(float k:{-1.f,1.f}) {
            sheet(w,22,5,k,coal,[&](float u,float v){return blade(u,v,k*.0026f);});
            sheet(w,22,1,k,coal,[&](float u,float v){return blade(u,k>0?1.f:0.f,.0026f-.0052f*v);});
        }
        // Rolled edges catch the light, the hole is let in with a bright lip.
        for(float e:{.055f,.945f}) pipe(w,20,6,.0016f,coal,Z,[&](float t){return blade(.12f+.80f*t,e,.0030f);});
        const Vec3 hole=blade(.66f,.5f,.0030f);
        disc(w,hole+Z*.0002f,Z,.0098f,gloss,28);
        sweepArc(hole,Z,X,Y,.0100f,0,TWO_PI,30,.0010f,.0010f,coal,w);
    }
    // The small three-cornered pad, soft at the edge, a button in the middle.
    auto padAt=[&](float u,float v) {
        const float a=u*TWO_PI,r=.0465f+.0105f*std::cos(3*a+PI);
        const float t=v*HALF_PI;
        return (X*std::sin(a)+Y*std::cos(a))*(r*std::cos(t)*(1-.05f*v))+Z*(.0165f+.0215f*std::pow(std::sin(t),.62f));
    };
    sheet(w,72,12,-1,black,padAt);
    sheet(w,72,2,-1,black,[&](float u,float v){Vec3 p=padAt(u,0);p.z=lerpf(-.012f,p.z,v);return p;});
    addCyl(w,-Z*.052f,Z*.012f,.034f,coal,36);
    addCyl(w,Z*.0360f,Z*.0412f,.0225f,gloss,40);
    disc(w,Z*.0413f,Z,.0225f,gloss,40);
    sweepArc(Z*.0412f,Z,X,Y,.0220f,0,TWO_PI,44,.0012f,.0011f,gold,w);
    // The mark of the house: a wedge. +X here is the driver's left.
    const Vec3 tip(.0128f,-.0052f,.0417f),heel(-.0118f,-.0052f,.0417f),peak(-.0118f,.0074f,.0417f);
    patch(w,1,1,Z,gold,[&](float u,float v){return lerp(tip,lerp(heel,peak,v),.08f+.92f*u);});
    stroke(w,Z,lerp(tip,heel,.30f)+Vec3(0,.0012f,.0003f),lerp(tip,heel,.94f)+Vec3(0,.0020f,.0003f),.0011f,gloss);
}

void column(Design& d) {
    Mesh& c=d.m.cabin;
    const auto& cab=d.cab;
    const Vec3 axis=rotate(cab.wheelRot,Z),hub=cab.wheelHub,up=rotate(cab.wheelRot,Y);
    auto at=[&](float a,float r,float back){return hub-axis*back+(X*std::sin(a)+up*std::cos(a))*r;};
    // Shroud, then a rubber bellows into the panel under the box.
    const float r[]={.0290f,.0400f,.0455f,.0465f,.0450f},z[]={.046f,.049f,.062f,.095f,.122f};
    sheet(c,40,16,1,coal,[&](float u,float v){return at(u*TWO_PI,along(r,5,4*v),along(z,5,4*v));});
    sheet(c,40,48,1,coal,[&](float u,float v){
        return at(u*TWO_PI,.0430f+.0042f*std::cos(v*8*TWO_PI),.122f+.082f*v);
    });
    addCyl(c,hub-axis*.030f,hub-axis*.060f,.026f,coal,32);
    // Flat paddles: lights and indicators on the left, one under the other, wipers on the right.
    struct Stalk { float side,rise,reach; } stalks[]={{-1,.012f,.158f},{-1,-.020f,.128f},{1,.004f,.146f}};
    for(const auto& s:stalks) {
        const Vec3 root=hub-axis*.082f+up*s.rise+X*(s.side*.036f);
        const Vec3 tip=hub-axis*.066f+up*(s.rise+.010f)+X*(s.side*s.reach);
        addCyl(c,root,lerp(root,tip,.60f),.0052f,coal,12);
        const Vec3 head=lerp(root,tip,.78f);
        pad(c,head,{.0290f,.0088f,.0052f},.0044f,coal,cab.wheelRot*Quat::rotZ(-s.side*.09f));
        for(int k=0;k<3;k++) {
            const Vec3 p=head+X*(s.side*(.004f+.0065f*k))+axis*.0058f;
            stroke(d.m.glow,axis,p-up*.0032f,p+up*.0032f,.0011f,ivory*.42f);
        }
    }
    // Ignition lock on the shroud.
    const Vec3 lock=hub-axis*.098f+X*.043f-up*.006f;
    addCyl(c,lock-X*.010f,lock+X*.012f,.0125f,coal,24);
    disc(c,lock+X*.0121f,X,.0120f,alu,24);
    addBox(c,lock+X*.0135f,{.0016f,.0062f,.0011f},cab.wheelRot,gloss);
}

// ---- dash ------------------------------------------------------------------------------------
struct Shelf {
    const Screen& glass; float g;
    static constexpr float kY=.776f,kZ=.466f,kRise=.930f;
    Vec3 at(float u,float z01,float z0=kZ) const {
        const Vec3 e=glass.low(.79f*u)-Vec3(0,.005f,.020f);
        const float z=lerpf(z0,e.z,z01),k=ramp(kRise,e.z,z);
        const float y=k<=0?kY+.018f*ramp(kZ,kRise,z):lerpf(kY+.018f,e.y-g,k*(1.35f-.35f*k));
        return Vec3(u*lerpf(.838f,.79f,k),g+y,z);
    }
};

void ventGrille(Mesh& c,Vec3 p,Quat q,float hw,float hh,bool upright) {
    // A black frame, five vanes and a cross blade with a thumb tab.
    const Vec3 n=rotate(q,-Z),r=rotate(q,X),u=rotate(q,Y);
    pad(c,p,{hw,hh,.010f},.004f,coal,q);
    pad(c,p+n*.0096f,{hw-.0058f,hh-.0058f,.0012f},.0009f,gloss,q);
    const float lengthH=upright?hh:hw,across=upright?hw:hh;
    const int vanes=upright?4:5;
    for(int i=0;i<vanes;i++) {
        const float t=((i+.5f)/vanes*2-1)*(across-.0065f);
        const Vec3 half=upright?Vec3(.0011f,lengthH-.0070f,.0068f):Vec3(lengthH-.0070f,.0011f,.0068f);
        pad(c,p+(upright?r:u)*t+n*.0110f,half,.0009f,coal,q*(upright?Quat::rotY(.42f):Quat::rotX(.42f)));
    }
    const Vec3 bar=upright?Vec3(across-.0066f,.0017f,.0030f):Vec3(.0017f,across-.0066f,.0030f);
    for(float t:{-.36f,.36f}) pad(c,p+(upright?u:r)*(t*lengthH)+n*.0135f,bar,.0010f,coal,q);
    pad(c,p+n*.0175f+(upright?u:r)*(.36f*lengthH),{.0060f,.0060f,.0042f},.0028f,black,q);
}

void dash(Design& d,const Screen& glass) {
    Mesh& c=d.m.cabin;
    const float g=d.g;
    const Shelf shelf{glass,g};
    auto P=[&](float x,float y,float z){return Vec3(x,g+y,z);};
    // The flat top in three pieces: the box stands in the gap of the front edge.
    struct Run { float a,b,z; int n; } runs[]={{-1,kBoxLeft/.838f+.012f,Shelf::kZ,10},
        {kBoxLeft/.838f+.012f,kBoxRight/.838f-.010f,.640f,36},{kBoxRight/.838f-.010f,1,Shelf::kZ,44}};
    for(const auto& r:runs) sheet(c,r.n,30,-1,black,[&](float u,float v){return shelf.at(lerpf(r.a,r.b,u),v,r.z);});
    // The welt where the shelf begins to climb to the glass, and the slots of the demister.
    pipe(c,90,6,.0019f,coal,Y,[&](float u) {
        const float x=(2*u-1)*.985f; const Vec3 e=glass.low(.79f*x)-Vec3(0,.005f,.020f);
        return shelf.at(x,ramp(Shelf::kZ,e.z,Shelf::kRise+.004f))+Y*.0013f;
    });
    for(int i=0;i<6;i++) {
        const float mid=(i-2.5f)*.270f;
        auto slot=[&](float x,float y,float lift) {
            const float u=mid+x;
            const Vec3 e=glass.low(.79f*u)-Vec3(0,.005f,.020f);
            return shelf.at(u,ramp(Shelf::kZ,e.z,lerpf(Shelf::kRise,e.z,.42f+y)))+Y*lift;
        };
        auto edge=[&](float u,float grow,float lift) {
            const Vec3 f=frameLine(u,.098f+grow*.35f,.092f+grow,.086f);
            return slot(f.x,f.y,lift);
        };
        sheet(c,40,1,-1,gloss,[&](float u,float v){return lerp(slot(0,0,.0010f),edge(1-u,-.012f,.0010f),v);});
        sheet(c,40,1,1,gloss,[&](float u,float v){Vec3 f=frameLine(u,.098f,.080f,.074f);return slot(f.x*(1-v),f.y*(1-v),.0013f);});
        pipe(c,52,8,.0034f,coal,Y,[&](float u){return edge(u,0,.0022f);},true);
        for(int k=0;k<9;k++) {
            const float x=(k-4)*.0205f;
            stroke(c,Y,slot(x,-.066f,.0019f),slot(x,.066f,.0019f),.0032f,coal);
        }
    }
    // Rolled front edge of the shelf: black leather falls over it, then the light panels.
    auto lip=[&](float x,float v,float z0) {
        // v: 0 at the top, 1 under the roll.
        const float a=v*PI*.90f;
        return P(x,Shelf::kY-.0200f+.0200f*std::cos(a),z0-.0200f*std::sin(a)+.004f*v);
    };
    const float right0=kBoxRight-.010f,right1=.700f;
    sheet(c,46,10,1,black,[&](float u,float v){return lip(lerpf(right0,right1,u),v,Shelf::kZ);});
    stitch(c,92,.0012f,darkThread,normalize(Vec3(0,.55f,-.83f)),[&](float u){return lip(lerpf(right0+.012f,right1-.006f,u),.42f,Shelf::kZ);});
    // Passenger's side: two lids with a gap between them on a slightly inclined board.
    const Quat tilt=Quat::rotX(-.105f);
    auto board=[&](float x,float y,float out){return P(x,.665f,.474f)+rotate(tilt,Vec3(0,y,-out));};
    pad(c,board(.5f*(right0+right1),-.004f,-.018f),{.5f*(right1-right0),.074f,.020f},.010f,hideDeep,tilt);
    struct Lid { float a,b; } lids[]={{.168f,.432f},{.440f,.692f}};
    for(const auto& l:lids) {
        const float mid=.5f*(l.a+l.b),half=.5f*(l.b-l.a);
        pad(c,board(mid,.001f,.0030f),{half,.0660f,.0100f},.0065f,hide,tilt);
        for(float y:{-.0585f,.0585f}) stitch(c,int(half*230),.0012f,thread,rotate(tilt,-Z),[&](float u){return board(mid+(2*u-1)*(half-.010f),y+.001f,.0130f);});
        for(float x:{-1.f,1.f}) stitch(c,20,.0012f,thread,rotate(tilt,-Z),[&](float u){return board(mid+x*(half-.0085f),(2*u-1)*.056f,.0130f);});
    }
    // A finger pull and the lock of the glovebox.
    pad(c,board(.300f,.047f,.0145f),{.030f,.0065f,.0045f},.0035f,coal,tilt);
    addCyl(c,board(.392f,.047f,.010f),board(.392f,.047f,.0165f),.0070f,alu,22);
    disc(c,board(.392f,.047f,.0166f),rotate(tilt,-Z),.0070f,alu,22);
    addBox(c,board(.392f,.047f,.0168f),{.0008f,.0040f,.0004f},tilt,gloss);
    // The strip beside the box, over the ramp.
    pad(c,board(.0850f,.001f,.0030f),{.0745f,.0660f,.0100f},.0065f,hide,tilt);
    // Both ends of the dash are deep pods with an upright vent each.
    for(float side:{-1.f,1.f}) {
        const float x0=side<0?-.8360f:.7030f,x1=side<0?-.7130f:.8360f,mid=.5f*(x0+x1),half=.5f*(x1-x0);
        auto wrap=[&](float u,float v) { return lip(lerpf(x0,x1,u),v,.446f); };
        sheet(c,10,10,1,black,wrap);
        sheet(c,10,3,1,black,[&](float u,float v){Vec3 a=wrap(u,0),b=P(a.x,Shelf::kY,Shelf::kZ+.004f);return lerp(b,a,v);});
        pad(c,P(mid,.638f,.500f),{half,.124f,.056f},.016f,hide);
        pad(c,P(mid,.638f,.4460f),{half-.008f,.1080f,.0060f},.0050f,hide);
        for(float e:{-1.f,1.f}) stitch(c,30,.0012f,thread,-Z,[&](float u){return P(mid+e*(half-.0145f),.544f+.188f*u,.4394f);});
        ventGrille(c,P(mid,.652f,.4400f),flat,.0300f,.0560f,true);
        addCyl(c,P(mid,.572f,.4440f),P(mid,.572f,.4320f),.0085f,coal,20);
        disc(c,P(mid,.572f,.4319f),-Z,.0085f,gloss,20);
    }
    // The light panel under the box: switches for the lamps on the left of the column.
    pad(c,P(-.4310f,.6080f,.5000f),{.2610f,.0400f,.0300f},.0110f,hide);
    stitch(c,96,.0012f,thread,-Z,[&](float u){return P(-.683f+.504f*u,.5765f,.4697f);});
    const Vec3 keys[4]={{.30f,.018f,.014f},{.30f,.018f,.014f},coal,coal};
    for(int i=0;i<4;i++) {
        const Vec3 p=P(-.6620f+.0370f*i,.6120f,.4680f);
        pad(c,p,{.0158f,.0135f,.0040f},.0022f,coal);
        pad(c,p-Z*.0055f,{.0128f,.0105f,.0052f},.0030f,i<2?keys[i]:black,Quat::rotX(i%2?.17f:-.17f));
        stroke(d.m.glow,-Z,p+Vec3(-.0042f,.0010f,-.0118f),p+Vec3(.0042f,.0010f,-.0118f),.0014f,i<2?ivory*.5f:ivory*.32f);
    }
    // Everything over the knees is shut: a board from the panels to the bulkhead.
    sheet(c,20,3,1,coal,[&](float u,float v){return P(-.86f+1.72f*u,lerpf(.590f,.615f,v),lerpf(.500f,1.000f,v));});
}

// The ramp under the dash and the tunnel behind it.
constexpr float kTunnel=.164f,kGateZ=.128f;
float tunnelTop(float z) { return .562f+.036f*smooth(ramp(.18f,-.36f,z)); }

void gate(Design& d) {
    auto& m=d.m; Mesh& c=m.cabin;
    // The game's gearbox has six speeds: the dog-leg pattern of the original with one more slot.
    constexpr float dx=.0220f,dz=.0245f,s=.0062f;
    const Vec3 o(0,d.g+tunnelTop(kGateZ)+.0125f,kGateZ);
    m.live.leverAt=o;
    m.live.leverSlot[0]={-1.5f*dx,0,dz};
    m.live.leverSlot[1]={-.5f*dx,0,0};
    m.live.leverSlot[2]={-1.5f*dx,0,-dz};
    for(int k=2;k<=6;k++) m.live.leverSlot[k+1]={(k/2-1.5f)*dx,0,(k%2?-1.f:1.f)*dz};
    const float hx=1.5f*dx+s,hz=dz+s,t=.0024f;
    // Well below the slots, webs between them, then an oval collar down to the leather.
    pad(c,o-Y*.0092f,{hx+.003f,.0016f,hz+.003f},.001f,gloss);
    auto web=[&](float x0,float x1,float z0,float z1) {
        addBox(c,o+Vec3(.5f*(x0+x1),0,.5f*(z0+z1)),{.5f*(x1-x0),t,.5f*(z1-z0)},flat,alu);
    };
    for(int i=0;i<3;i++) {
        const float a=(i-1.5f)*dx+s,b=a+dx-2*s;
        web(a,b,s,hz); web(a,b,-hz,-s);
    }
    web(1.5f*dx-s,hx,-hz,-s);
    auto oval=[&](float a){return Vec3(.0615f*std::sin(a),0,.0525f*std::cos(a));};
    auto inner=[&](float a){
        const float x=std::sin(a),z=std::cos(a),k=std::min(hx/std::max(std::fabs(x),1.e-4f),hz/std::max(std::fabs(z),1.e-4f));
        return Vec3(x*k,0,z*k);
    };
    sheet(c,160,3,-1,alu,[&](float u,float v){const float a=u*TWO_PI;return o+Y*t+lerp(inner(a),oval(a),v);});
    sheet(c,96,2,-1,alu,[&](float u,float v){return o+Y*(t-.0110f*v)+oval(u*TWO_PI)*(1+.05f*v);});
    sheet(c,160,2,1,alu,[&](float u,float v){const float a=u*TWO_PI;return o+Y*(t-.0100f*(1-v))+inner(a);});
    pipe(c,96,10,.0036f,alu,Y,[&](float u){return o+Y*.0010f+oval(u*TWO_PI)*1.030f;},true);
    pipe(c,96,8,.0030f,black,Y,[&](float u){return o-Y*.0085f+oval(u*TWO_PI)*1.115f;},true);
    for(int i=0;i<4;i++) {
        const Vec3 p=o+oval(HALF_PI*(i+.5f))*.905f+Y*(t+.0004f);
        addCyl(c,p-Y*.001f,p+Y*.0012f,.0034f,alu,14);
        disc(c,p+Y*.0013f,Y,.0034f,alu,14);
        disc(c,p+Y*.0015f,Y,.0016f,gloss,6);
    }
    // Thin polished lever, a ball with the pattern on it.
    Mesh& l=m.lever;
    addCyl(l,-Y*.0075f,Y*.1080f,.0050f,alu,20);
    sweepArc(Y*.0860f,Y,X,Z,.0062f,0,TWO_PI,24,.0040f,.0018f,alu,l);
    addCyl(l,Y*.0900f,Y*.1080f,.0092f,gloss,24);
    addSphere(l,Y*.1235f,.0232f,gloss,36,24);
    const Vec3 n=normalize(Vec3(0,1,-.62f)),v=normalize(cross(X,n));
    const Vec3 cap=Y*.1235f+n*.0233f,rise=v*(dot(v,Z)>0?1.f:-1.f);
    disc(l,cap,n,.0062f,gloss,20);
    auto line=[&](float x0,float y0,float x1,float y1){stroke(l,n,cap+X*x0+rise*y0+n*.0004f,cap+X*x1+rise*y1+n*.0004f,.0008f,ivory);};
    line(-.0045f,0,.0045f,0);
    for(int i=0;i<4;i++) line((i-1.5f)*.0030f,i<3?-.0036f:0,(i-1.5f)*.0030f,.0036f);
}

void tunnel(Design& d) {
    auto& m=d.m; Mesh& c=m.cabin;
    const float g=d.g;
    auto P=[&](float x,float y,float z){return Vec3(x,g+y,z);};
    // Section from the carpet on the left over the soft edges to the carpet on the right.
    auto skin=[&](float z,float q) {
        const float top=tunnelTop(z),r=.026f,side=q<.5f?-1.f:1.f,t=std::fabs(2*q-1);   // t: 0 middle, 1 floor
        const float flatX=kTunnel-r;
        if(t<.40f) return P(side*flatX*t/.40f,top+.0035f*(1-sq(t/.40f)),z);
        if(t<.62f) {const float a=(t-.40f)/.22f*HALF_PI;return P(side*(flatX+r*std::sin(a)),top-r+r*std::cos(a),z);}
        const float k=(t-.62f)/.38f;
        return P(side*(kTunnel+.012f*k*k),lerpf(top-r,.150f,k),z);
    };
    sheet(c,40,60,1,hide,[&](float u,float v){return skin(lerpf(-.350f,.985f,u),v);});
    for(float side:{-1.f,1.f}) {
        const float q=.5f+side*.5f*.615f;
        pipe(c,60,8,.0024f,hideDeep,Y,[&](float u){return skin(lerpf(-.345f,.60f,u),q)+X*(side*.0006f);});
        stitch(c,150,.0012f,thread,Y,[&](float u){return skin(lerpf(-.340f,.225f,u),.5f+side*.5f*.385f);});
        stitch(c,150,.0012f,thread,X*side,[&](float u){return skin(lerpf(-.340f,.60f,u),.5f+side*.5f*.66f);});
        // The seam of the front piece, where the lower leather meets the footwell.
        pipe(c,26,6,.0018f,hideDeep,X,[&](float u){return skin(.232f,.5f+side*.5f*lerpf(.62f,.99f,u))+X*(side*.0004f);});
        // Heater duct: a small round vent to the feet.
        const Vec3 p=P(side*(kTunnel+.0015f),.430f,.420f);
        addCyl(c,p,p+X*(side*.008f),.030f,coal,30);
        disc(c,p+X*(side*.0081f),X*side,.0300f,gloss,30);
        for(int i=-2;i<=2;i++) addBox(c,p+Vec3(side*.0095f,i*.0098f,0),{.0022f,.0016f,std::sqrt(sq(.027f)-sq(i*.0098f))},Quat::rotZ(side*.4f),coal);
    }
    pipe(c,20,6,.0018f,hideDeep,Y,[&](float u){return skin(-.075f,.5f+.385f*(u-.5f)*1.0f)+Y*.0003f;});
    gate(d);
    // Ashtray with a ribbed lid behind the gate, the lighter beside it.
    const float az=.0230f,ay=tunnelTop(az);
    pad(c,P(-.006f,ay+.0035f,az),{.0660f,.0050f,.0270f},.0040f,alu);
    pad(c,P(-.006f,ay+.0085f,az),{.0600f,.0032f,.0215f},.0026f,coal);
    for(int i=-3;i<=3;i++) pad(c,P(-.006f,ay+.0118f,az+i*.0055f),{.0570f,.0010f,.0016f},.0008f,alu);
    addCyl(c,P(.0880f,ay+.0010f,az),P(.0880f,ay+.0075f,az),.0125f,coal,26);
    sweepArc(P(.0880f,ay+.0075f,az),Y,X,Z,.0118f,0,TWO_PI,28,.0014f,.0013f,alu,c);
    addCyl(c,P(.0880f,ay+.0070f,az),P(.0880f,ay+.0140f,az),.0085f,coal,22);
    disc(c,P(.0880f,ay+.0141f,az),Y,.0085f,gloss,22);

    // Two leather rails carry the ramp from the tunnel up under the box.
    const float foot=.218f,head=.500f;
    auto rail=[&](float t){return Vec3(0,lerpf(tunnelTop(foot)-.010f,.668f,smooth(t*.5f+.06f)*1.95f-.03f),lerpf(foot,head,t));};
    const float slope=std::atan2(rail(.8f).y-rail(.2f).y,rail(.8f).z-rail(.2f).z);
    const Quat lie=Quat::rotX(HALF_PI-slope);       // the board: +Y up the ramp, -Z out of it
    const Vec3 n=rotate(lie,-Z),climb=rotate(lie,Y);
    const Vec3 mid=P(0,0,0)+Vec3(0,.5f*(rail(.2f).y+rail(.8f).y),.5f*(rail(.2f).z+rail(.8f).z));
    auto R=[&](float x,float y,float z=0.f){return mid+X*x+climb*y+n*z;};
    pad(c,R(0,.010f,-.034f),{.128f,.158f,.030f},.004f,coal,lie);
    for(float side:{-1.f,1.f}) {
        // Each rail is a soft wedge with a nose that dies into the tunnel.
        auto body=[&](float u,float v) {
            const float t=lerpf(-.158f,.180f,u),nose=std::sqrt(saturate(1-sq(1-saturate((u+.002f)/.16f))));
            const float a=(v-.5f)*PI,h=.0290f*nose,wide=.0205f*(.55f+.45f*nose);
            const float x=std::sin(a),y=std::cos(a);
            return R(side*.1390f+wide*std::copysign(std::pow(std::fabs(x),.55f),x),t,-.030f+(h+.030f)*std::pow(std::max(y,0.f),.42f));
        };
        sheet(c,34,18,1,hide,body);
        for(float e:{.27f,.73f}) stitch(c,64,.0011f,thread,n,[&](float u){return body(.13f+.85f*u,e);});
        // Its cheek down to the tunnel.
        sheet(c,20,3,-side,hide,[&](float u,float v){
            const Vec3 p=R(side*.1590f,lerpf(-.150f,.158f,u),-.012f);
            return Vec3(p.x+side*.0045f*v,lerpf(p.y,g+.480f,v),p.z);
        });
    }
    // On the board from the top: two vents, the radio, a row of switches.
    for(float side:{-1.f,1.f}) ventGrille(c,R(side*.0560f,.1020f,.0030f),lie,.0500f,.0300f,false);
    pad(c,R(0,.0330f,.0040f),{.0930f,.0275f,.0110f},.0035f,coal,lie);
    pad(c,R(0,.0330f,.0142f),{.0895f,.0240f,.0020f},.0014f,gloss,lie);
    pad(m.glow,R(-.004f,.0400f,.0166f),{.0400f,.0092f,.0008f},.0005f,Vec3(.030f,.036f,.022f),lie);
    for(int i=0;i<=16;i++) stroke(m.glow,n,R(-.036f+.004f*i,.0452f,.0178f),R(-.036f+.004f*i,i%4?.0424f:.0402f,.0178f),.0007f,ivory*.8f);
    for(int i=0;i<5;i++) dialNumber(m.glow,lie,R(-.036f+.016f*i,.0360f,.0178f),88+4*i,.070f,ivory*.8f);
    stroke(m.glow,n,R(.0065f,.0320f,.0180f),R(.0065f,.0475f,.0180f),.0011f,orange);
    for(float side:{-1.f,1.f}) {
        const Vec3 p=R(side*.0710f,.0345f,.0160f);
        addCyl(c,p,p+n*.0045f,.0160f,coal,28);
        addCyl(c,p,p+n*.0150f,.0112f,alu,26);
        disc(c,p+n*.0151f,n,.0112f,alu,26);
        disc(c,p+n*.0154f,n,.0072f,coal,22);
        stroke(c,n,p+n*.0157f,p+n*.0157f+climb*.0066f,.0011f,ivory);
    }
    for(int i=0;i<5;i++) {
        const Vec3 p=R(-.0360f+.0160f*i,.0180f,.0175f);
        pad(c,p,{.0068f,.0046f,.0036f},.0018f,alu,lie);
    }
    for(int i=0;i<5;i++) {
        const Vec3 p=R((i-2)*.0385f,-.0300f,.0020f);
        pad(c,p,{.0172f,.0190f,.0060f},.0028f,coal,lie);
        pad(c,p+n*.0065f,{.0140f,.0155f,.0062f},.0034f,black,lie*Quat::rotX(i==1||i==3?.20f:-.20f));
        stroke(m.glow,n,p+n*.0142f-X*.0040f+climb*.0055f,p+n*.0142f+X*.0040f+climb*.0055f,.0014f,i==4?orange*.55f:ivory*.36f);
    }
    // Rubber-booted toggles for the fans at the foot of the board.
    for(int i=0;i<3;i++) {
        const Vec3 p=R((i-1)*.0560f,-.0800f,-.0030f);
        addCyl(c,p,p+n*.0050f,.0105f,alu,24);
        disc(c,p+n*.0051f,n,.0105f,alu,24);
        addCyl(c,p,p+n*.0230f+climb*(i==1?-.006f:.006f),.0036f,alu,12);
        addSphere(c,p+n*.0235f+climb*(i==1?-.006f:.006f),.0052f,alu,14,10);
    }
    // The hand brake lies along the driver's side of the tunnel.
    const Vec3 h0=P(-.1890f,.268f,.100f),h1=P(-.1900f,.342f,.330f),dir=normalize(h1-h0);
    addCyl(c,h0,h1,.0075f,alu,14);
    pipe(c,24,16,.0148f,black,Y,[&](float u){return lerp(h0+dir*.120f,h1+dir*.012f,u);});
    addSphere(c,h1+dir*.012f,.0148f,black,18,12);
    addCyl(c,h1+dir*.020f,h1+dir*.034f,.0058f,alu,14);
    disc(c,h1+dir*.0341f,dir,.0058f,alu,14);
    pad(c,h0-Vec3(-.006f,.020f,.010f),{.012f,.045f,.040f},.008f,coal);
}

// ---- seats -----------------------------------------------------------------------------------
// One leather shell from the front of the cushion to the top of the head rest. s runs along
// it, stations below are relative to the hip of the sitter.
struct Seat {
    static constexpr int N=17;
    Vec3 hip;
    Vec3 spine(float s) const {
        static const float y[N]={-.218f,-.120f,-.060f,-.036f,-.050f,-.070f,-.082f,-.070f,-.022f,.075f,.200f,.325f,.440f,.535f,.620f,.690f,.712f};
        static const float z[N]={ .448f, .490f, .482f, .425f, .315f, .190f, .070f,-.045f,-.122f,-.158f,-.176f,-.196f,-.216f,-.232f,-.230f,-.240f,-.272f};
        return hip+Vec3(0,along(y,N,s),along(z,N,s));
    }
    Vec3 normal(float s) const {
        const Vec3 t=normalizeSafe(spine(std::min(s+.05f,N-1.f))-spine(std::max(s-.05f,0.f)),Y);
        return cross(X,t);
    }
    float half(float s) const {
        static const float w[N]={.170f,.186f,.192f,.195f,.199f,.202f,.203f,.203f,.203f,.203f,.204f,.203f,.190f,.160f,.139f,.130f,.112f};
        return along(w,N,s);
    }
    float bolster(float s) const {
        static const float b[N]={.004f,.012f,.022f,.030f,.040f,.048f,.054f,.058f,.062f,.070f,.074f,.066f,.044f,.018f,.004f,.0f,.0f};
        return along(b,N,s);
    }
    float skirt(float s) const {
        static const float k[N]={.030f,.070f,.105f,.135f,.140f,.128f,.112f,.110f,.105f,.110f,.105f,.092f,.080f,.068f,.062f,.050f,.012f};
        return along(k,N,s);
    }
    static constexpr int Q=11;
    // q: 0 on the centre line, 1 at the foot of the side.
    Vec3 at(float s,float q,float lift=0.f) const {
        static const float a[Q]={0,.21f,.42f,.555f,.640f,.735f,.850f,.950f,1.f,1.f,.965f};
        static const float h[Q]={0,.0f,.0f,.05f,.52f,.93f,1.f,.76f,.20f,-.48f,-1.f};
        const float side=q<0?-1.f:1.f,k=std::fabs(q)*(Q-1),height=along(h,Q,k);
        const float back=smooth(ramp(6.6f,9.2f,s)),front=1-smooth(ramp(.6f,2.6f,s));
        const Vec3 down=normalizeSafe(Vec3(0,-(1-back)*(1-.7f*front),-back-front),Y);
        const Vec3 n=normal(s);
        const float up=height>0?height*(bolster(s)+.012f):0.f;
        return spine(s)+X*(side*along(a,Q,k)*half(s))+n*(up+lift)+down*(height<0?-height*skirt(s):0.f);
    }
};

void seat(Mesh& c,Vec3 hip,float inboard) {
    const Seat seat{hip};
    sheet(c,76,48,-1,hide,[&](float u,float v){return seat.at(u*(Seat::N-1),2*v-1);});
    // Back of the shell, and the plinth on its runners.
    sheet(c,40,8,1,hideDeep,[&](float u,float v) {
        const float s=lerpf(7.0f,Seat::N-1.f,u);
        const Vec3 a=seat.at(s,-1),b=seat.at(s,1);
        return lerp(a,b,v)-Z*(.010f*std::sin(PI*v));
    });
    pad(c,hip+Vec3(0,-.196f,.165f),{.172f,.030f,.235f},.012f,coal);
    for(float side:{-1.f,1.f}) addBox(c,hip+Vec3(side*.140f,-.222f,.150f),{.011f,.008f,.265f},flat,alu);
    // Welts: along the inside of the bolsters and over their crest.
    for(float side:{-1.f,1.f}) {
        pipe(c,90,7,.0024f,hideDeep,X,[&](float u){return seat.at(lerpf(1.2f,13.2f,u),side*.318f,.0004f);});
        pipe(c,110,7,.0026f,hideDeep,X,[&](float u){return seat.at(lerpf(.6f,15.7f,u),side*.735f,.0002f);});
    }
    // Separate pads laid across: four under the thighs, five up the back. Between them the
    // shell shows, laced across with leather cord.
    const float from[]={2.15f,3.27f,4.35f,5.47f, 8.45f,9.35f,10.20f,11.04f,11.86f},
                to[]  ={3.13f,4.21f,5.33f,6.75f, 9.21f,10.06f,10.90f,11.72f,12.72f};
    for(int i=0;i<9;i++) {
        auto cushion=[&](float u,float v) {
            const float a=2*u-1,b=2*v-1,s=lerpf(from[i],to[i],u);
            const float round=std::sqrt(std::max(0.f,1-std::pow(std::fabs(a),5.f)))*std::sqrt(std::max(0.f,1-std::pow(std::fabs(b),12.f)));
            const float crease=1-.20f*std::exp(-sq(b/.050f));
            const float taper=std::min(1.f,.985f-.004f*i);
            return seat.at(s,b*.300f*taper,-.004f+.0255f*round*crease);
        };
        sheet(c,12,26,-1,hide,cushion);
        for(float e:{.115f,.885f}) for(int k=0;k<34;k++) {
            const Vec3 a=cushion(e,(k+1.2f)/36),b=cushion(e,(k+1.8f)/36),n=seat.normal(lerpf(from[i],to[i],e));
            stroke(c,n,a+n*.0009f,b+n*.0009f,.0012f,thread);
        }
        if(i==3||i==8) continue;
        // The lacing in the valley to the next pad.
        const float gap0=to[i]-.055f,gap1=from[i+1]+.055f;
        for(int k=0;k<17;k++) for(int turn=0;turn<2;turn++) {
            const float q0=(k-8)*.0335f,q1=q0+.0165f;
            const Vec3 n=seat.normal(.5f*(gap0+gap1));
            const Vec3 a=seat.at(turn?gap1:gap0,q0*.98f,.0045f),b=seat.at(turn?gap0:gap1,q1*.98f,.0045f);
            stroke(c,n,a,b,.0030f,hideDeep);
        }
    }
    // The head rest is the top of the same shell with one soft pillow let into it.
    auto pillow=[&](float u,float v) {
        const float a=2*u-1,b=2*v-1,s=lerpf(13.35f,15.55f,u);
        const float round=std::sqrt(std::max(0.f,1-std::pow(std::fabs(a),4.f)))*std::sqrt(std::max(0.f,1-std::pow(std::fabs(b),7.f)));
        return seat.at(s,b*.52f,-.004f+.0270f*round);
    };
    sheet(c,20,30,-1,hide,pillow);
    for(float e:{.10f,.90f}) for(int k=0;k<26;k++) {
        const float s=lerpf(13.35f,15.55f,e); const Vec3 n=seat.normal(s);
        stroke(c,n,pillow(e,(k+1.2f)/28)+n*.0009f,pillow(e,(k+1.8f)/28)+n*.0009f,.0012f,thread);
    }
    // Buckle on its stalk by the tunnel.
    const Vec3 root=hip+Vec3(inboard*.176f,-.150f,-.050f),end=hip+Vec3(inboard*.182f,.052f,.052f),way=normalize(end-root);
    addCyl(c,root,end,.0052f,coal,12);
    const Quat lean=Quat::rotX(std::atan2(way.z,way.y));
    pad(c,end+way*.030f,{.0100f,.0360f,.0190f},.0060f,coal,lean);
    pad(c,end+way*.0585f,{.0068f,.0090f,.0140f},.0035f,Vec3(.52f,.020f,.012f),lean);
}

// The belt hangs from the pillar behind the seat, ready to be pulled.
void strap(Mesh& c,float side,float g) {
    auto P=[&](float x,float y,float z){return Vec3(side*x,g+y,z);};
    const Vec3 key[]={P(.640f,.985f,-.250f),P(.655f,.860f,-.268f),P(.668f,.700f,-.275f),P(.672f,.560f,-.262f),P(.668f,.470f,-.232f)};
    auto at=[&](float u,float v,float lift) {
        const float t=u*4; const int k=std::min(int(t),3);
        const Vec3 p=lerp(key[k],key[k+1],t-k);
        return p+Vec3(side*(-.10f)*(2*v-1)*.024f,0,(2*v-1)*.0235f)+Vec3(-side*lift,0,lift*.3f);
    };
    for(float k:{-1.f,1.f}) sheet(c,24,3,-k*side,belt,[&](float u,float v){return at(u,v,k*.0008f);});
    const Vec3 ring=key[0];
    pad(c,ring+Vec3(0,.012f,0),{.007f,.018f,.034f},.005f,coal);
    addCyl(c,ring+Vec3(-side*.004f,.020f,0),ring+Vec3(-side*.013f,.020f,0),.0095f,alu,20);
    disc(c,ring+Vec3(-side*.0131f,.020f,0),X*-side,.0095f,alu,20);
    const Vec3 tongue=key[2];
    pad(c,tongue+Vec3(-side*.004f,0,0),{.0032f,.016f,.0290f},.0024f,alu);
    pad(c,tongue+Vec3(-side*.006f,.012f,0),{.0050f,.010f,.0300f},.0035f,coal);
}

// ---- sills, doors, lining ----------------------------------------------------------------------
float beltLine(float z) {
    static const float y[]={.948f,.940f,.931f,.923f,.915f,.908f,.903f,.898f,.895f,.894f,.893f,.893f};
    return along(y,12,(z+.1f)*10);
}
void sill(Mesh& c,float side,float g) {
    // From the carpet by the seat over a deep soft roll to the door.
    static const float x[]={.590f,.590f,.592f,.602f,.628f,.668f,.720f,.775f,.812f,.834f,.838f};
    static const float y[]={.150f,.250f,.335f,.382f,.416f,.431f,.434f,.428f,.412f,.375f,.300f};
    auto at=[&](float z,float v) {
        const float k=v*10,front=smooth(ramp(.52f,.86f,z)),rear=smooth(ramp(-.10f,-.33f,z));
        float px=along(x,11,k),py=along(y,11,k);
        px+=.078f*front*(1-ramp(4,9,k));                    // the footwell is wider than the seat
        py=.150f+(py-.150f)*(1+.10f*rear-.05f*front);
        return Vec3(side*px,g+py,z);
    };
    sheet(c,36,32,side,hide,[&](float u,float v){return at(lerpf(-.348f,.985f,u),v);});
    pipe(c,70,7,.0024f,hideDeep,Y,[&](float u){return at(lerpf(-.340f,.930f,u),.392f)+Vec3(-side*.0004f,.0004f,0);});
    stitch(c,180,.0012f,thread,normalize(Vec3(-side*.35f,1,0)),[&](float u){return at(lerpf(-.330f,.925f,u),.440f);});
    // Rubber seal of the door and the plate to step on.
    pipe(c,60,8,.0060f,coal,Y,[&](float u){return at(lerpf(-.340f,.960f,u),.865f)+Vec3(side*.001f,.002f,0);});
    pad(c,at(.250f,.700f)+Vec3(0,.0010f,0),{.030f,.0024f,.215f},.0018f,alu,Quat::rotZ(-side*.09f));
    for(int i=-3;i<=3;i++) pad(c,at(.250f,.700f)+Vec3(side*i*.0072f,.0032f-side*side*i*.0006f,0),{.0014f,.0011f,.196f},.0009f,coal,Quat::rotZ(-side*.09f));
}

void door(Mesh& panel,float side,float g) {
    // The card: hide below, a black roll under the glass. It belongs to the door and swings.
    static const float x[]={.862f,.846f,.838f,.834f,.830f,.826f,.823f,.826f,.838f,.858f,.880f,.893f};
    static const float h[]={-.610f,-.505f,-.440f,-.360f,-.270f,-.190f,-.126f,-.088f,-.050f,-.026f,-.014f,-.006f};
    auto at=[&](float z,float k,float in=0.f){return Vec3(side*(along(x,12,k)-in),g+beltLine(z)+along(h,12,k),z);};
    const float z0=-.118f,z1=.938f;
    size_t start=panel.verts.size();
    sheet(panel,34,30,side,hide,[&](float u,float v){return at(lerpf(z0,z1,u),v*6);});
    sheet(panel,34,24,side,black,[&](float u,float v){return at(lerpf(z0,z1,u),6+v*5);});
    // The two ends of the card turn back to the skin.
    for(float z:{z0,z1}) sheet(panel,3,30,z==z0?-side:side,hideDeep,[&](float u,float v){const Vec3 p=at(z,v*11);return p+X*(side*u*std::max(0.f,.90f-std::fabs(p.x)));});
    pipe(panel,60,8,.0026f,hideDeep,Y,[&](float u){return at(lerpf(z0+.004f,z1-.004f,u),6,.0006f);});
    stitch(panel,150,.0012f,thread,X*-side,[&](float u){return at(lerpf(z0+.01f,z1-.01f,u),5.72f);});
    stitch(panel,150,.0012f,darkThread,X*-side,[&](float u){return at(lerpf(z0+.01f,z1-.01f,u),6.36f);});
    // A raised pad follows the wedge of the car: low at the front, high behind the elbow.
    auto pocket=[&](float u,float v,float lift) {
        const float z=lerpf(.040f,.820f,u),lo=lerpf(2.75f,2.35f,u),hi=lerpf(5.30f,3.75f,smooth(u));
        return at(z,lerpf(lo,hi,v),lift);
    };
    sheet(panel,40,20,side,hide,[&](float u,float v) {
        const float r=std::sqrt(std::max(0.f,1-std::pow(std::fabs(2*u-1),16.f)))*std::sqrt(std::max(0.f,1-std::pow(std::fabs(2*v-1),7.f)));
        return pocket(u,v,-.002f+.0190f*r);
    });
    for(float e:{.10f,.90f}) stitch(panel,110,.0012f,thread,X*-side,[&](float u){return pocket(.03f+.94f*u,e,.0162f);});
    // Three quilted lines across it.
    for(float e:{.37f,.64f}) pipe(panel,40,6,.0016f,hideDeep,Y,[&](float u){return pocket(.025f+.95f*u,e,.0166f);});
    cover(panel,start,Cover::Hide);
    // The strap to pull the door down with, on two plates.
    start=panel.verts.size();
    const Vec3 a=at(.150f,6.9f,.004f),b=at(.330f,6.9f,.004f);
    auto loop=[&](float u,float v,float lift) {
        return lerp(a,b,u)+X*(-side*(.004f+.026f*std::sin(PI*u)+lift))+Y*(-.012f*std::sin(PI*u)+(v-.5f)*.026f);
    };
    for(float k:{-1.f,1.f}) sheet(panel,24,3,-k*side,hide,[&](float u,float v){return loop(u,v,k*.0016f);});
    for(float v:{.13f,.87f}) stitch(panel,26,.0011f,hideDeep,X*-side,[&](float u){return loop(.05f+.9f*u,v,.0017f);});
    cover(panel,start,Cover::Hide);
    start=panel.verts.size();
    for(const Vec3& p:{a,b}) {
        pad(panel,p-X*(side*.0045f),{.0030f,.0155f,.0120f},.0022f,alu);
        addCyl(panel,p-X*(side*.0060f),p-X*(side*.0090f),.0042f,alu,14);
        disc(panel,p-X*(side*.0091f),X*-side,.0042f,alu,14);
    }
    // The bars that split the window, on the inside of its glass.
    start=panel.verts.size();
    auto pane=[&](float y,float z){return Vec3(side*(.530f+1.39f*(1.180f-y)-.13f*std::max(0.f,z-.30f)-.010f),g+y,z);};
    pipe(panel,12,10,.0085f,coal,X,[&](float u){return pane(lerpf(1.074f,1.047f,u),lerpf(-.080f,.580f,u));});
    pipe(panel,12,10,.0085f,coal,X,[&](float u){return pane(lerpf(1.150f,.900f,u),lerpf(.505f,.718f,u));});
    cover(panel,start,Cover::Polymer);
    start=panel.verts.size();
    // Release lever in its cup.
    const Vec3 cup=at(.520f,5.35f,.002f);
    pad(panel,cup,{.0052f,.0190f,.0480f},.0042f,alu);
    pad(panel,cup-X*(side*.0100f)+Z*.004f,{.0036f,.0072f,.0360f},.0032f,alu,Quat::rotY(side*.10f));
    cover(panel,start,Cover::Brushed);
    start=panel.verts.size();
    pad(panel,cup-X*(side*.0040f),{.0028f,.0145f,.0420f},.0022f,coal);
    // Speaker low in the front corner, and the crank of the split window.
    const Vec3 sp=at(.800f,4.55f,.001f);
    addCyl(panel,sp,sp-X*(side*.0080f),.0480f,coal,40);
    disc(panel,sp-X*(side*.0081f),X*-side,.0480f,coal,40);
    sweepArc(sp-X*(side*.0080f),X*-side,Y,Z,.0465f,0,TWO_PI,44,.0024f,.0022f,coal,panel);
    for(int i=-4;i<=4;i++) addBox(panel,sp+Vec3(-side*.0095f,i*.0092f,0),{.0014f,.0020f,std::sqrt(sq(.043f)-sq(i*.0092f))},flat,gloss);
    const Vec3 crank=at(.640f,4.70f,.002f);
    addCyl(panel,crank,crank-X*(side*.0120f),.0170f,coal,28);
    disc(panel,crank-X*(side*.0121f),X*-side,.0170f,coal,28);
    cover(panel,start,Cover::Polymer);
    start=panel.verts.size();
    const Vec3 arm=crank-X*(side*.0150f),knob=arm+Vec3(-side*.004f,-.030f,-.052f);
    pipe(panel,10,10,.0048f,alu,X,[&](float u){return lerp(arm,knob,u);});
    addCyl(panel,knob,knob-X*(side*.0220f),.0075f,alu,18);
    disc(panel,knob-X*(side*.0221f),X*-side,.0075f,alu,18);
    cover(panel,start,Cover::Brushed);
}

void lining(Design& d,const Screen& glass) {
    Mesh& c=d.m.cabin;
    const float g=d.g;
    auto P=[&](float x,float y,float z){return Vec3(x,g+y,z);};
    // The roof: from the frame of the windscreen back to the bulkhead, down to the doors.
    auto roof=[&](float x,float t) {
        const float a=clampf(x,-1,1);
        const Vec3 front=glass.high(.487f*a)-Vec3(0,.012f,.012f);
        const float z=lerpf(front.z,-.350f,t),crown=1.214f+.004f*std::sin(PI*t)-.010f*sq(t);
        const float fall=.046f*sq(sq(a));
        const float y=lerpf(front.y-g,crown-fall,smooth(ramp(0,.16f,t)));
        const float wide=t<.60f?lerpf(.487f,.512f,smooth(ramp(0,.10f,t))):lerpf(lerpf(.512f,.538f,smooth(ramp(.60f,.66f,t))),.462f,ramp(.645f,1,t));
        return P(a*wide,y,z);
    };
    sheet(c,44,40,-1,suede,[&](float u,float v){return roof(2*u-1,v);});
    // Header: the same soft roll before the rubber of the glass.
    sheet(c,44,8,-1,suede,[&](float u,float v) {
        const float a=lerpf(1.15f,-.10f,v)*PI,r=.0105f;
        return roof(2*u-1,0)+Vec3(0,.0015f-r*std::sin(a)*(a>PI?.6f:1.f),r*.8f+r*std::cos(a));
    });
    for(float e:{-.33f,.33f}) stitch(c,120,.0012f,thread*.7f,-Y,[&](float u){return roof(e*2,.10f+.86f*u);});
    for(float side:{-1.f,1.f}) {
        auto S=[&](float x,float y,float z){return P(side*x,y,z);};
        // Rail over the door.
        sheet(c,36,10,side,suede,[&](float u,float v) {
            // A soft roll that hides the rubber of the door from the seat.
            const float t=lerpf(.004f,.64f,u),r=.0050f+.0065f*smooth(ramp(0,.08f,u))*smooth(ramp(1,.92f,u)),a=lerpf(1.15f,-.10f,v)*PI;
            return roof(side*.985f,t)+Vec3(side*(r*.8f+r*std::cos(a)),.0015f-r*std::sin(a)*(a>PI?.6f:1.f),0);
        });
        // Windscreen pillar: between the edge of the glass and the frame of the door.
        static const float py[]={1.204f,1.165f,1.120f,1.040f,.950f,.890f};
        static const float dx[]={.512f,.550f,.592f,.679f,.777f,.845f},dz[]={.462f,.484f,.594f,.758f,.952f,1.040f};
        auto post=[&](float t,float v) {
            const float k=t*5,y=along(py,6,k);
            const Vec3 in=glass.side(g+y);
            const Vec3 a(in.x+.004f,in.y-.004f,in.z-.022f),b(along(dx,6,k)-.012f,g+y-.006f,along(dz,6,k)-.012f);
            Vec3 p=lerp(a,b,v)+Vec3(-.012f*std::sin(PI*v),0,-.020f*std::sin(PI*v))*(.32f+.68f*smooth(ramp(-.05f,.35f,t)));
            return Vec3(side*p.x,p.y,p.z);
        };
        sheet(c,30,12,-side,suede,post);
        // Corner between the shelf, the pillar and the mirror triangle.
        sheet(c,10,8,side,black,[&](float u,float v) {
            const Vec3 a=lerp(S(.838f,.792f,.930f),S(.782f,.882f,1.172f),u),b=lerp(S(.874f,.900f,.925f),S(.800f,.892f,1.165f),u);
            return lerp(a,b,v)+Vec3(0,-.006f*std::sin(PI*v),0);
        });
        sheet(c,4,12,-side,black,[&](float u,float v){return lerp(S(.800f,.430f,.985f),S(.930f,.430f,.940f),u)+Y*(.470f*v)-Z*(.040f*v);});
        // Behind the door: a trimmed quarter that closes to the narrow rear window.
        static const float fx[]={.878f,.882f,.784f,.686f,.598f,.532f},fy[]={.880f,.944f,1.026f,1.096f,1.150f,1.186f};
        static const float rx[]={.796f,.764f,.660f,.572f,.494f,.456f},ry[]={.880f,.930f,.998f,1.054f,1.112f,1.158f};
        auto quarter=[&](float u,float v) {
            const float k=v*5;
            return S(lerpf(along(fx,6,k),along(rx,6,k),u)-.010f*std::sin(PI*u),lerpf(along(fy,6,k),along(ry,6,k),u)-.004f,lerpf(-.052f,-.348f,u));
        };
        sheet(c,14,26,-side,suede,quarter);
        sheet(c,10,12,-side,hide,[&](float u,float v){return S(lerpf(.872f,.796f,u),lerpf(.300f,.880f,v),lerpf(-.052f,-.348f,u));});
        // Its back, dark behind the duct in the flank.
        sheet(c,4,2,side,coal,[&](float u,float v){return S(lerpf(.885f,.800f,u),lerpf(.300f,.885f,v),lerpf(-.010f,-.348f,u));});
        pipe(c,20,7,.0026f,hideDeep,Y,[&](float u){return quarter(u,0)+X*(-side*.0008f);});
        // Kick panel of the footwell.
        sheet(c,12,8,side,carpet,[&](float u,float v){return S(lerpf(.700f,.722f,u),lerpf(.150f,.350f,v),lerpf(.560f,1.000f,u));});
        // Coat hook and the lamp in the rail.
        addCyl(c,quarter(.35f,.86f),quarter(.35f,.86f)+Vec3(-side*.020f,-.006f,0),.0042f,alu,12);
        addSphere(c,quarter(.35f,.86f)+Vec3(-side*.021f,-.006f,0),.0062f,alu,14,10);
        // Sun visor folded up behind the header.
        const Vec3 v0=roof(side*.50f,.105f)-Y*.0105f;
        pad(c,v0,{.130f,.0075f,.0530f},.0065f,suede,Quat::rotX(-.10f));
        addCyl(c,v0+Vec3(side*.128f,.002f,.044f),v0+Vec3(side*.152f,.006f,.044f),.0040f,alu,12);
    }
    // Interior lamp between the visors.
    const Vec3 lamp=roof(0,.52f)-Y*.004f;
    pad(c,lamp,{.034f,.0070f,.0200f},.0050f,coal);
    pad(d.m.glow,lamp-Y*.0062f,{.0270f,.0028f,.0140f},.0020f,Vec3(.30f,.28f,.23f));
}

void floorAndBulkhead(Design& d) {
    Mesh& c=d.m.cabin;
    const float g=d.g;
    auto P=[&](float x,float y,float z){return Vec3(x,g+y,z);};
    sheet(c,20,24,-1,carpet,[&](float u,float v){return P((2*u-1)*.712f,.150f,-.350f+1.200f*v);});
    // Toe board, steeper where the feet rest.
    sheet(c,20,10,-1,carpet,[&](float u,float v){return P((2*u-1)*lerpf(.712f,.830f,v),.150f+.470f*v,.846f+.150f*std::pow(v,.7f));});
    for(float side:{-1.f,1.f}) {
        // Loose mats bound with leather, a rubber heel pad in the driver's.
        const Vec3 mid=P(side*.392f,.1535f,.560f);
        pad(c,mid,{.190f,.0045f,.255f},.0035f,carpet*1.28f);
        pipe(c,96,7,.0042f,black,Y,[&](float u){const Vec3 f=frameLine(u,.190f,.255f,.030f);return mid+Vec3(f.x,.0035f,f.y);},true);
        if(side<0) {
            pad(c,mid+Vec3(.008f,.0045f,-.040f),{.105f,.0032f,.120f},.0024f,coal);
            for(int i=-5;i<=5;i++) pad(c,mid+Vec3(.008f,.0078f,-.040f+i*.0195f),{.094f,.0016f,.0045f},.0012f,coal);
        }
    }
    // The passenger braces his feet on a bar, as in the original.
    pad(c,P(.395f,.262f,.848f),{.150f,.0085f,.0200f},.0065f,coal,Quat::rotX(-.50f));
    for(float x:{.285f,.505f}) addCyl(c,P(x,.225f,.905f),P(x,.258f,.852f),.0075f,alu,12);

    // Pedals: drilled aluminium on hanging arms, and a rest for the left foot.
    const Quat q=Quat::rotX(.46f);
    const Vec3 n=rotate(q,-Z),up=rotate(q,Y);
    for(int i=0;i<3;i++) {
        const Vec3 p=(i==2?d.cab.pedalGas:d.cab.pedalBrake)+Vec3(i==0?-.098f:0.f,.052f,.030f);
        const Vec3 half=i==2?Vec3(.0235f,.0580f,.0045f):Vec3(.0310f,.0330f,.0045f);
        pipe(c,16,10,.0070f,coal,X,[&](float u){return p+Vec3(0,.300f*u,.030f+.115f*u-.050f*std::sin(PI*u));});
        pad(c,p+Vec3(0,.004f,.012f),{.011f,.020f,.014f},.005f,coal,q);
        pad(c,p,half,.0032f,alu,q);
        const int rows=i==2?6:3,cols=i==2?2:3;
        for(int a=0;a<rows;a++) for(int b=0;b<cols;b++) {
            const Vec3 h=p+X*((b-.5f*(cols-1))*.0185f)+up*((a-.5f*(rows-1))*.0180f)+n*.0047f;
            sweepArc(h,n,X,up,.0050f,0,TWO_PI,16,.0010f,.0010f,alu,c);
            disc(c,h+n*.0002f,n,.0050f,gloss,14);
        }
    }
    pad(c,P(-.660f,.255f,.800f),{.030f,.080f,.012f},.008f,coal,q);
    for(int i=-3;i<=3;i++) pad(c,P(-.660f,.255f,.800f)+up*(i*.019f)+n*.0125f,{.0250f,.0035f,.0020f},.0014f,black,q);

    // The bulkhead: hide up to the shelf behind the seats, suede round the rear window.
    const float z=-.348f;
    // Its lower corners are cut as the sills are: they had come out under the car.
    auto foot=[](float u){return .150f+.028f*ramp(.735f,.799f,std::fabs(2*u-1)*.799f);};
    sheet(c,40,12,1,hide,[&](float u,float v){return P((2*u-1)*.799f,lerpf(foot(u),.880f,v),z);});
    // Rib of piping across it and three upright seams between the seats.
    for(float y:{.835f,.640f}) pipe(c,70,7,.0028f,hideDeep,Z,[&](float u){return P(-.80f+1.60f*u,y,z+.0010f);});
    for(float x:{-.150f,-.050f,.050f,.150f}) pipe(c,20,6,.0020f,hideDeep,Z,[&](float u){return P(x,.602f+.230f*u,z+.0008f);});
    // The padded roll behind the shoulders.
    sheet(c,60,14,1,black,[&](float u,float v) {
        const float a=v*PI;
        return P((2*u-1)*.797f,.872f-.032f*std::cos(a),z+.030f*std::sin(a));
    });
    stitch(c,150,.0012f,darkThread,normalize(Vec3(0,.6f,.8f)),[&](float u){return P(-.79f+1.58f*u,.872f+.0195f,z+.0245f);});
    // Around the window: from its frame out to the lining on all sides.
    const float wx=.432f,wy0=.936f,wy1=1.150f,wr=.030f;
    const Vec3 mid=P(0,.5f*(wy0+wy1),z);
    auto hole=[&](float u,float grow,float depth){Vec3 f=frameLine(u,wx+grow,.5f*(wy1-wy0)+grow,wr+grow*.6f);return mid+Vec3(f.x,f.y,depth);};
    auto wall=[&](float u,float depth) {
        // The same ray on out to where the quarters and the roof end.
        static const float ex[]={0,.803f,.771f,.668f,.580f,.502f,.464f,.300f,.150f,0},ey[]={.880f,.880f,.932f,1.002f,1.060f,1.118f,1.164f,1.198f,1.206f,1.206f};
        const Vec3 f=hole(u,0,0)-mid;
        const float fx=std::fabs(f.x),oy=mid.y-g;
        float k=1;
        for(int i=0;i<9;i++) {
            // o+f*k on the line from station i to the next.
            const float ax=ex[i],ay=ey[i]-oy,bx=ex[i+1]-ax,by=ey[i+1]-ey[i],det=fx*by-f.y*bx;
            if(std::fabs(det)<1.e-7f) continue;
            const float s=(ax*f.y-ay*fx)/det,reach=(ax*by-ay*bx)/det;
            if(s>-.002f && s<1.002f && reach>0) k=std::max(k,reach);
        }
        return mid+f*k+Z*depth;
    };
    sheet(c,128,3,-1,suede,[&](float u,float v){return lerp(hole(u,.012f,0),wall(u,0),v);});
    // Its other side, black, seen from the engine and through the slats of the wings.
    sheet(c,64,1,1,coal,[&](float u,float v){return lerp(hole(u,.012f,-.0035f),wall(u,-.0035f),v);});
    sheet(c,40,1,-1,coal,[&](float u,float v){return P((2*u-1)*.799f,lerpf(foot(u),.880f,v),z-.0035f);});
    // The front of the engine cover behind the glass: black, with slats across.
    auto lid=[&](float x){x=std::fabs(x);return x<.130f?1.117f:x<.250f?lerpf(1.117f,1.044f,(x-.130f)/.120f):x<.340f?1.040f:1.028f;};
    sheet(c,60,1,1,coal,[&](float u,float v){const float x=(2*u-1)*.470f;return P(x,lerpf(.850f,lid(x),v),-.4035f);});
    for(int i=0;i<7;i++) {
        const float y=.900f+.0285f*i,half=y<1.02f?.325f:lerpf(.255f,.130f,ramp(1.044f,1.117f,y));
        pad(c,P(0,y,-.3990f),{half,.0030f,.0085f},.0024f,coal,Quat::rotX(.50f));
    }
    sheet(c,128,8,1,black,[&](float u,float v) {
        const float a=v*PI;
        return hole(u,.012f-.020f*v,.010f*std::sin(a)-.028f*ramp(.75f,1,v));
    });
}

// Inside mirror on the header, its glass as the others.
void mirror(Design& d,const Screen& glass) {
    Mesh& c=d.m.cabin;
    const Vec3 top=glass.high(0)-Vec3(0,.020f,.018f),p=top-Vec3(0,.062f,.020f);
    addCyl(c,top+Y*.006f,p+Vec3(0,.012f,.010f),.0065f,coal,14);
    pad(c,top+Vec3(0,.004f,0),{.024f,.0060f,.018f},.005f,coal);
    addSphere(c,p+Vec3(0,.012f,.010f),.0105f,coal,18,12);
    const Quat q=Quat::rotX(.07f)*Quat::rotY(-.16f);
    auto at=[&](float x,float y,float z){return p+rotate(q,Vec3(x,y,z));};
    auto rim=[&](float u,float grow,float z){const Vec3 f=frameLine(u,.1090f+grow,.0270f+grow,.0190f+grow);return at(f.x,f.y,z);};
    sheet(c,80,12,-1,coal,[&](float u,float v){const float a=v*PI*.5f;return rim(u,.0025f-.030f*(1-std::cos(a))*.75f,-.006f+.024f*std::sin(a));});
    sheet(c,80,4,-1,coal,[&](float u,float v){return rim(u,.0025f-.0055f*v,-.006f-.0045f*std::sin(v*PI));});
    sheet(d.m.shell,72,1,1,{.39f,.52f,.63f},[&](float u,float v){const Vec3 f=frameLine(u,.1068f,.0248f,.0168f);return at(f.x*v,f.y*v,-.0072f);});
}

// ---- the body ------------------------------------------------------------------------------------
template<class Inside>
void drop(Mesh& m,Inside inside) {
    size_t k=0;
    for(size_t i=0;i<m.idx.size();i+=3) {
        if(inside(m.verts[m.idx[i]].pos) && inside(m.verts[m.idx[i+1]].pos) && inside(m.verts[m.idx[i+2]].pos)) continue;
        for(int j=0;j<3;j++) m.idx[k++]=m.idx[i+j];
    }
    m.idx.resize(k);
}
// Cut off what of these triangles lies ahead of the plane z.
template<class Inside>
void trim(Mesh& m,float z,Inside inside) {
    std::vector<uint32_t> kept;
    kept.reserve(m.idx.size());
    for(size_t i=0;i<m.idx.size();i+=3) {
        const uint32_t t[3]={m.idx[i],m.idx[i+1],m.idx[i+2]};
        const bool mine=inside(m.verts[t[0]].pos) && inside(m.verts[t[1]].pos) && inside(m.verts[t[2]].pos);
        const bool cross=mine && (m.verts[t[0]].pos.z>z || m.verts[t[1]].pos.z>z || m.verts[t[2]].pos.z>z);
        if(!cross) {kept.insert(kept.end(),t,t+3);continue;}
        uint32_t poly[4]; int n=0;
        for(int k=0;k<3;k++) {
            const uint32_t a=t[k],b=t[(k+1)%3];
            const float za=m.verts[a].pos.z,zb=m.verts[b].pos.z;
            if(za<=z) poly[n++]=a;
            if((za<=z)!=(zb<=z)) {
                SimpleVertex v=m.verts[a];
                const float f=(z-za)/(zb-za);
                v.pos=lerp(v.pos,m.verts[b].pos,f); v.nrm=normalizeSafe(lerp(v.nrm,m.verts[b].nrm,f),Y);
                poly[n++]=uint32_t(m.verts.size()); m.verts.push_back(v);
            }
        }
        for(int k=2;k<n;k++) {kept.push_back(poly[0]);kept.push_back(poly[k-1]);kept.push_back(poly[k]);}
    }
    m.idx.swap(kept);
}
// The source is made of single faces, and where only their backs can be seen the game draws
// nothing. Such faces get their other side: `see` points to whoever looks, x away from the
// middle of the car. Boxes are |x|, y from the road, z.
struct Bare { Vec3 lo,hi,see; float least; };
bool within(const Vec3& p,const Bare& b,float g) {
    const float x=std::fabs(p.x),y=p.y-g;
    return x>=b.lo.x && x<=b.hi.x && y>=b.lo.y && y<=b.hi.y && p.z>=b.lo.z && p.z<=b.hi.z;
}
template<class Shift>
void otherSide(Mesh& m,const Bare& b,float g,Shift shift) {
    const size_t n=m.idx.size();
    for(size_t i=0;i<n;i+=3) {
        const uint32_t t[3]={m.idx[i],m.idx[i+1],m.idx[i+2]};
        const Vec3 p=m.verts[t[0]].pos,q=m.verts[t[1]].pos,r=m.verts[t[2]].pos;
        if(!within(p,b,g) || !within(q,b,g) || !within(r,b,g)) continue;
        const Vec3 face=normalizeSafe(cross(q-p,r-p),Y);
        if(dot(face,normalizeSafe(Vec3(p.x<0?-b.see.x:b.see.x,b.see.y,b.see.z),Y))>-b.least) continue;
        for(int k:{0,2,1}) {
            SimpleVertex v=m.verts[t[k]];
            v.nrm=v.nrm*-1.f; v.pos=v.pos+shift(v.pos);
            m.idx.push_back(uint32_t(m.verts.size())); m.verts.push_back(v);
        }
    }
}
// Close openings of three or four edges in the paint: slips of the source, not vents.
void closeHoles(Mesh& m,const Bare& b,float g) {
    struct Edge { uint32_t a,b; };
    std::vector<Edge> all,open;
    for(size_t i=0;i<m.idx.size();i+=3) for(int k=0;k<3;k++) {
        const uint32_t a=m.idx[i+k],c=m.idx[i+(k+1)%3];
        if(m.verts[a].col.x>.2f && within(m.verts[a].pos,b,g) && within(m.verts[c].pos,b,g)) all.push_back({a,c});
    }
    auto same=[&](uint32_t a,uint32_t c){return lengthSq(m.verts[a].pos-m.verts[c].pos)<6.e-8f;};
    for(const Edge& e:all) {
        bool shared=same(e.a,e.b);
        for(const Edge& f:all) if(same(e.a,f.b) && same(e.b,f.a)) {shared=true;break;}
        if(!shared) open.push_back(e);
    }
    std::vector<char> used(open.size(),0);
    for(size_t s=0;s<open.size();s++) {
        if(used[s]) continue;
        size_t way[4]={s,0,0,0}; int n=1; bool closed=false;
        while(!closed) {
            const uint32_t end=open[way[n-1]].a;
            if(n>2 && same(end,open[s].b)) {closed=true;break;}
            size_t next=open.size();
            for(size_t i=s+1;i<open.size() && n<4;i++) if(!used[i] && same(open[i].b,end)) {next=i;break;}
            if(next==open.size()) break;
            way[n++]=next;
        }
        if(!closed) continue;
        for(int i=0;i<n;i++) used[way[i]]=1;
        for(int i=2;i<n;i++) for(int k:{0,i-1,i}) m.idx.push_back(open[way[k]].b);
    }
}
} // namespace cuneoCab

template<> struct OwnCabin<CarKind::Cuneo> {
    static constexpr Own kind = Own::Whole;
    static void build(Design& d) {
        using namespace cuneoCab;
        auto& live=d.m.live;
        live.tank=120.f;
        live.covers={{hide,int(Cover::Hide)},{hideDeep,int(Cover::Hide)},{black,int(Cover::Hide)},{coal,int(Cover::Polymer)},
                     {suede,int(Cover::Suede)},{carpet,int(Cover::Cloth)},{carpet*1.28f,int(Cover::Cloth)},{belt,int(Cover::Cloth)},
                     {thread,int(Cover::Cloth)},{darkThread,int(Cover::Cloth)},{gold,int(Cover::Brushed)}};
        const Screen glass(d.m.glass[GlassWindscreen]);
        dials(d);
        box(d);
        wheel(d.m.steering,d.cab.wheelRadius);
        column(d);
        dash(d,glass);
        tunnel(d);
        lining(d,glass);
        floorAndBulkhead(d);
        mirror(d,glass);
        for(float side:{-1.f,1.f}) {
            seat(d.m.cabin,{std::fabs(d.cab.hip.x)*side,d.cab.hip.y,d.cab.hip.z},-side);
            strap(d.m.cabin,side,d.g);
            sill(d.m.cabin,side,d.g);
            door(d.m.panel[side<0?PanelDoorL:PanelDoorR],side,d.g);
        }
    }
    static void body(Design& d) {
        using namespace cuneoCab;
        const float g=d.g;
        Mesh& boot=d.m.panel[PanelTrunk];
        // The outer thirds of the wing had stayed on the shell while its middle was on the lid.
        const Bare wing{{0,1.115f,-1.93f},{.90f,1.26f,-1.37f},Y,.35f};
        size_t left=0;
        for(size_t i=0;i<d.m.shell.idx.size();i+=3) {
            const uint32_t t[3]={d.m.shell.idx[i],d.m.shell.idx[i+1],d.m.shell.idx[i+2]};
            const bool mine=within(d.m.shell.verts[t[0]].pos,wing,g) && within(d.m.shell.verts[t[1]].pos,wing,g) && within(d.m.shell.verts[t[2]].pos,wing,g);
            for(int k=0;k<3;k++) if(mine) {boot.idx.push_back(uint32_t(boot.verts.size()));boot.verts.push_back(d.m.shell.verts[t[k]]);}
                                 else d.m.shell.idx[left++]=t[k];
        }
        d.m.shell.idx.resize(left);
        // It had only an underside. The upper one bulges as a wing does.
        otherSide(boot,wing,g,[&](Vec3 p) {
            const float x=std::fabs(p.x),t=saturate((-1.377f-.277f*x-p.z)/(.431f-.163f*x));
            return Y*(.052f*std::sqrt(t)*(1-t));
        });
        auto still=[](Vec3){return Vec3(0,0,0);};
        otherSide(boot,{{.840f,1.10f,-1.93f},{.900f,1.26f,-1.50f},{-1,0,0},.60f},g,still);     // end plates
        otherSide(boot,{{.450f,.965f,-1.80f},{.515f,1.175f,-1.38f},{-1,0,0},.35f},g,still);    // struts
        const Bare bare[]={
            {{.300f,.93f,-1.46f},{.560f,1.22f,-.30f},{-.5f,.85f,0},.10f},      // walls beside the engine cover
            {{.600f,.56f,-.46f},{1.00f,.90f,.12f},{.60f,.45f,.65f},.15f},      // the duct in the flank
            {{.500f,.90f,-.53f},{.930f,1.21f,-.35f},{.30f,.20f,1},.20f},        // the box above it
        };
        for(const Bare& b:bare) {otherSide(d.m.shell,b,g,still); otherSide(boot,b,g,still);}
        for(int door:{PanelDoorL,PanelDoorR}) otherSide(d.m.panel[door],{{.885f,.56f,-.20f},{1.02f,.90f,.40f},{.60f,.45f,.65f},.15f},g,still);
        // The chin: floors of its outer ducts, and dark behind the slots and the grilles.
        Mesh& chin=d.m.panel[PanelFrontBumper];
        otherSide(chin,{{0,.12f,1.90f},{.860f,.325f,2.27f},Y,.22f},g,still);
        patch(chin,1,1,Z,coal,[&](float u,float v){return Vec3((2*u-1)*.480f,g+lerpf(.130f,.375f,v),2.130f);});
        for(float side:{-1.f,1.f}) patch(chin,1,1,Z,coal,[&](float u,float v){return Vec3(side*lerpf(.440f,.785f,u),g+lerpf(.262f,.440f,v),2.050f);});
        const Vec3 satin(.022f,.024f,.027f);
        auto same=[](const Vec3& a,const Vec3& b){return a.x==b.x && a.y==b.y && a.z==b.z;};
        std::vector<Mesh*> meshes{&d.m.shell};
        for(auto& m:d.m.panel) meshes.push_back(&m);
        // The strip round the side glass and the bars that split it are black, not bright metal.
        // Whole triangles: the material is read from the colour and may not change within one.
        for(Mesh* m:{&d.m.panel[PanelDoorL],&d.m.panel[PanelDoorR],&d.m.shell}) for(size_t i=0;i<m->idx.size();i+=3) {
            SimpleVertex v[3]={m->verts[m->idx[i]],m->verts[m->idx[i+1]],m->verts[m->idx[i+2]]};
            const Vec3 c=(v[0].pos+v[1].pos+v[2].pos)*(1/3.f);
            if(v[0].col.x<.50f || v[0].col.x>.60f || v[0].col.z<.55f) continue;
            if(c.y<g+.88f || std::fabs(c.x)<.50f || c.z<-.16f || c.z>1.06f) continue;
            for(int k=0;k<3;k++) {v[k].col=satin;m->idx[i+k]=uint32_t(m->verts.size());m->verts.push_back(v[k]);}
        }
        // The lining behind the rear wheels faced away from them: from ahead one saw the road through the arch.
        for(Mesh* m:{&d.m.shell,&d.m.panel[PanelRearBumper]}) {
            const size_t n=m->idx.size();
            for(size_t i=0;i<n;i+=3) {
                const uint32_t t[3]={m->idx[i],m->idx[i+1],m->idx[i+2]};
                const Vec3 p=m->verts[t[0]].pos,q=m->verts[t[1]].pos,r=m->verts[t[2]].pos,c=(p+q+r)*(1/3.f);
                const Vec3 in=Vec3(0,g+.303f,-1.1224f)-Vec3(0,c.y,c.z);
                if(!same(m->verts[t[0]].col,carbon) || std::fabs(c.x)<.55f || length(in)>.62f || length(in)<.33f) continue;
                const Vec3 face=normalizeSafe(cross(q-p,r-p),Y);
                if(dot(face,normalizeSafe(in,Y))>-.02f) continue;
                for(int k:{0,2,1}) {SimpleVertex v=m->verts[t[k]];v.nrm=v.nrm*-1.f;m->idx.push_back(uint32_t(m->verts.size()));m->verts.push_back(v);}
            }
        }
        // Dark behind the crack between the chin and the wing.
        for(float side:{-1.f,1.f}) patch(chin,3,1,Vec3(side,0,.25f),coal,[&](float u,float v){
            const float z=lerpf(1.768f,2.010f,u);
            return Vec3(side*(.796f+.080f*(1-u)*(1-u)),g+lerpf(.240f,.2715f,v),z);
        });
        // This black is the game's carbon weave under a lacquer that turns white at a low angle.
        // The real car has none: dull in the arches and underneath, satin above.
        for(Mesh* m:meshes) {
            std::vector<char> as(m->verts.size(),0);
            for(size_t i=0;i<m->idx.size();i+=3) {
                const Vec3 c=(m->verts[m->idx[i]].pos+m->verts[m->idx[i+1]].pos+m->verts[m->idx[i+2]].pos)*(1/3.f);
                const float fore=std::hypot(c.y-g-.303f,c.z-1.3718f),aft=std::hypot(c.y-g-.303f,c.z+1.1224f);
                const char want=c.y<g+.36f || std::min(fore,aft)<.47f?1:2;
                if(as[m->idx[i]]==0 && !same(m->verts[m->idx[i]].col,carbon)) continue;
                for(int k=0;k<3;k++) {
                    uint32_t& at=m->idx[i+k];
                    if(as[at] && as[at]!=want) {const SimpleVertex v=m->verts[at];at=uint32_t(m->verts.size());m->verts.push_back(v);as.push_back(0);}
                    as[at]=want; m->verts[at].col=want==1?ventBlack:satin;
                }
            }
        }
        // The four pipes were open right through: soot a finger deep. Places as in assets/cars/pipes.
        for(float x:{-.3820f,-.3068f,.3068f,.3820f}) {
            const Vec3 gas(0,.2453f,-.9694f);
            disc(d.m.panel[PanelRearBumper],Vec3(x,g+.3141f,-1.6925f)-gas*.030f,gas,.0385f,gloss,16);
        }
        // A radiator behind the duct in each flank: one had seen the road through it.
        for(float side:{-1.f,1.f}) patch(d.m.shell,1,1,Z,coal,[&](float u,float v){return Vec3(side*lerpf(.520f,.940f,u),g+lerpf(.560f,.885f,v),-.620f);});
        closeHoles(d.m.shell,{{.860f,.50f,-1.62f},{1.10f,.74f,-.75f},Y,0},g);
        if(!d.close) return;
        // The converter had put a rear window and its frame across the middle of the head rests,
        // and the front of the engine cover reached over them: a plate before the eyes of anyone
        // who sits back. Window and cover now meet behind the bulkhead.
        Mesh& shell=d.m.shell;
        drop(shell,[&](Vec3 p){return std::fabs(p.x)<.476f && p.y>g+.836f && p.y<g+1.146f && p.z>-.322f && p.z<-.250f;});
        drop(shell,[&](Vec3 p){return std::fabs(p.x)<.350f && p.y>g+1.050f && p.y<g+1.195f && p.z>-.280f && p.z<-.274f;});
        drop(shell,[&](Vec3 p){const float x=std::fabs(p.x);return x>.300f && x<.3655f && p.y>g+1.050f && p.y<g+1.2136f && p.z>-.357f && p.z<-.294f;});
        trim(shell,-.402f,[&](Vec3 p){return std::fabs(p.x)<.372f && p.y>g+1.010f && p.y<g+1.2045f && p.z<-.255f;});
        for(auto& v:d.m.glass[GlassRear].verts) {
            v.pos.x*=.955f;
            v.pos.y=g+lerpf(.928f,1.158f,saturate((v.pos.y-g-.853f)/.274f));
            v.pos.z=-.370f;
        }
    }
};
