// Rally: the cabin, after Subaru Impreza WRX STI. Model assets/cars/stage.glb.
//
// The skin of the dash with the silver arc, the frames of the dials and of the stack, the
// buckets and the rear bench come refined out of the source (tools/vehicles/cabins/stage.mjs)
// and are where the numbers below expect them. Heights are metres above the road.
namespace rallyCab {
using dialPrint::stroke;
using dialPrint::dialNumber;
using L=CabinLive;
// The first seven are the colours of stage.mjs.
const Vec3 soft(.040f,.043f,.048f), satin(.40f,.42f,.45f), frame(.075f,.080f,.088f), black(.017f,.019f,.023f);
const Vec3 hide(.046f,.049f,.056f), suede(.020f,.047f,.155f), thread(.52f,.020f,.022f);
const Vec3 hard(.034f,.037f,.042f), carpet(.026f,.028f,.033f), lining(.150f,.156f,.168f), grip(.030f,.032f,.037f);
const Vec3 gloss(.008f,.010f,.014f), steel(.47f,.50f,.55f), belt(.021f,.023f,.029f), rubberMat(.016f,.018f,.021f);
const Vec3 milk(.90f,.93f,.96f), cherry(1.f,.050f,.030f), glowRed(1.f,.10f,.05f), ice(.55f,.82f,1.f), dark(.004f,.005f,.007f);
constexpr float sweep=2.27f;

// A flat place to put things on: x right, y up along it, z out of it towards the eye.
struct Face {
    Vec3 o; Quat q;
    Vec3 at(float x,float y,float z=0.f) const {return o+rotate(q,Vec3(x,y,-z));}
    Vec3 n() const {return rotate(q,-Z);}
    Vec3 r() const {return rotate(q,X);}
    Vec3 u() const {return rotate(q,Y);}
};
// A surface that shows its front to `eye`, however it bends.
template<class S> void skin(Mesh& m,int nu,int nv,Vec3 color,Vec3 eye,S point) {
    const uint32_t base=uint32_t(m.verts.size()), row=nu+1;
    for(int j=0;j<=nv;++j) for(int i=0;i<=nu;++i) {
        SimpleVertex v{}; v.pos=point(float(i)/nu,float(j)/nv); v.col=color;
        v.uv[0]=v.pos.x; v.uv[1]=v.pos.y;
        m.verts.push_back(v);
    }
    for(int j=0;j<nv;++j) for(int i=0;i<nu;++i) {
        const uint32_t a=base+j*row+i;
        const Vec3 to=eye-(m.verts[a].pos+m.verts[a+row+1].pos)*.5f;
        emitTri(m,a,a+1,a+row,to);
        emitTri(m,a+1,a+row+1,a+row,to);
    }
}
// A round bar along any path, with round-looking ends. radius(t) in metres.
template<class P,class R> void bar(Mesh& m,int n,int around,Vec3 color,P path,R radius,bool ends=true) {
    const uint32_t base=uint32_t(m.verts.size());
    Vec3 side=normalizeSafe(cross(path(.01f)-path(0.f),std::fabs((path(.01f)-path(0.f)).y)>.005f?X:Y),X);
    for(int i=0;i<=n;++i) {
        const float t=float(i)/n;
        const Vec3 p=path(t), d=normalizeSafe(path(std::min(1.f,t+.01f))-path(std::max(0.f,t-.01f)),Z);
        side=normalizeSafe(side-d*dot(side,d),X);
        const Vec3 other=cross(d,side);
        for(int j=0;j<around;++j) {
            const float a=TWO_PI*j/around;
            SimpleVertex v{}; v.pos=p+(side*std::cos(a)+other*std::sin(a))*radius(t); v.col=color;
            v.uv[0]=v.pos.x; v.uv[1]=v.pos.y;
            m.verts.push_back(v);
        }
        const uint32_t now=base+i*around, was=now-around;
        if(i) for(int q=0;q<around;++q) {
            const uint32_t w=(q+1)%around;
            const float mid=TWO_PI*(q+.5f)/around;
            const Vec3 out=side*std::cos(mid)+other*std::sin(mid);
            emitTri(m,was+q,was+w,now+q,out);
            emitTri(m,was+w,now+w,now+q,out);
        }
    }
    if(!ends) return;
    for(float t:{0.f,1.f}) {
        const Vec3 d=normalizeSafe(path(t>0?1.f:.01f)-path(t>0?.99f:0.f),Z)*(t>0?1.f:-1.f);
        disc(m,path(t),d,radius(t)*.995f,color,around);
    }
}
template<class P> void bar(Mesh& m,int n,int around,Vec3 color,P path,float r,bool ends=true) {
    bar(m,n,around,color,path,[r](float){return r;},ends);
}
// Stitches along a path on a surface.
template<class P> void stitches(Mesh& m,int count,P path,float r=.0009f,Vec3 color=thread) {
    for(int i=0;i<count;++i) {
        const Vec3 a=path((i+.18f)/count),b=path((i+.80f)/count),d=normalizeSafe(b-a,Z);
        const Vec3 u=normalizeSafe(cross(d,std::fabs(d.y)<.9f?Y:X),X),w=cross(d,u);
        const uint32_t base=uint32_t(m.verts.size());
        for(int j=0;j<6;++j) {
            const float t=TWO_PI*(j%3)/3+.5f;
            SimpleVertex v{}; v.pos=(j<3?a:b)+(u*std::cos(t)+w*std::sin(t))*(r*1.15f); v.col=color;
            m.verts.push_back(v);
        }
        for(int j=0;j<3;++j) {
            const float t=TWO_PI*(j+.5f)/3+.5f;
            const Vec3 out=u*std::cos(t)+w*std::sin(t);
            emitTri(m,base+j,base+(j+1)%3,base+3+j,out); emitTri(m,base+(j+1)%3,base+3+(j+1)%3,base+3+j,out);
        }
    }
}
// A smooth line through given points.
template<int N> Vec3 through(const Vec3 (&p)[N],float t) {
    const float s=saturate(t)*(N-1);
    const int i=std::min(int(s),N-2);
    const float u=s-i;
    const Vec3 a=p[std::max(0,i-1)],b=p[i],c=p[i+1],d=p[std::min(N-1,i+2)];
    return (b*2.f+(c-a)*u+(a*2.f-b*5.f+c*4.f-d)*(u*u)+(b*3.f-a-c*3.f+d)*(u*u*u))*.5f;
}
template<int N> float along(const float (&x)[N],const float (&y)[N],float at) {
    if(at<=x[0]) return y[0];
    for(int i=1;i<N;++i) if(at<=x[i]) return lerpf(y[i-1],y[i],smooth((at-x[i-1])/(x[i]-x[i-1]))*.35f+.65f*(at-x[i-1])/(x[i]-x[i-1]));
    return y[N-1];
}

// ---- in front of the driver ---------------------------------------------------------------
void dials(CarBody::CityModel& m,float g) {
    Mesh &c=m.cabin,&b=m.glow;
    const Face f{Vec3(-.3636f,g+.8757f,.5330f),Quat::rotX(.335f)};
    const Vec3 n=f.n(),r=f.r(),u=f.u();
    auto ray=[&](float a){return u*std::cos(a)+r*std::sin(a);};
    // Behind the frame of the source: a black plate, and the two gaps beside the tach for the lamps.
    skin(c,24,8,gloss,f.at(0,0,1),[&](float a,float v){return f.at(.176f*(2*a-1),lerpf(-.075f,.075f,v),-.006f);});
    // Under the hood of the dials, for a look in through the windscreen.
    skin(c,8,3,black,f.at(0,3,0),[&](float a,float v){return Vec3(lerpf(-.715f,-.180f,a),g+.8950f,lerpf(.548f,.830f,v));});
    skin(c,4,4,soft,f.at(0,3,0),[&](float a,float v){return Vec3(lerpf(-.505f,-.375f,a),g-.0065f+lerpf(lerpf(.977f,.999f,a),lerpf(.963f,.975f,a),v),lerpf(.568f,.652f,v));});
    struct Dial {float x,y,r;} const dial[]={{-.0992f,-.0165f,.0385f},{0,0,.0525f},{.1002f,-.0165f,.0385f}};
    const float red=carSpec(CarKind::Rally).engine.redlineRpm;
    for(int i=0;i<3;++i) {
        const auto& d=dial[i];
        auto at=[&](float x,float y,float z=0.f){return f.at(d.x+x,d.y+y,z);};
        const Vec3 o=at(0,0,-.003f);
        disc(b,o,n,d.r,Vec3(.006f,.006f,.008f),64);
        // A lit red ring round every scale, the sign of the car after dark.
        sweepArc(at(0,0,-.0022f),n,r,u,d.r-.0011f,0,TWO_PI,52,.0008f,.0008f,glowRed*.62f,b);
        sweepArc(at(0,0,-.001f),n,r,u,d.r+.0014f,0,TWO_PI,56,.0040f,.0014f,steel,m.metal);
        auto tick=[&](float a,float from,float to,float w,Vec3 tint){
            stroke(b,n,o+n*.0008f+ray(a)*from,o+n*.0008f+ray(a)*to,w,tint);
        };
        if(i==1) {
            constexpr int top=9;
            for(int j=0;j<=top*5;++j) {
                const float rpm=j*200.f,a=lerpf(-sweep,sweep*.86f,j/float(top*5));
                const bool hot=rpm>=red;
                tick(a,d.r-.0040f,d.r-(j%5?.0085f:.0125f),j%5?.0010f:.0021f,hot?cherry:milk);
                if(hot && j<top*5) for(int k=0;k<5;++k) {
                    const float s=sweep*1.86f/(top*25);
                    stroke(b,n,o+n*.0006f+ray(a+k*s)*(d.r-.0032f),o+n*.0006f+ray(a+(k+1)*s)*(d.r-.0032f),.0024f,cherry);
                }
                if(j%5==0) dialNumber(b,f.q,o+n*.0008f+ray(a)*(d.r-.0195f),j/5,.200f,hot?cherry:milk);
            }
            lcdLegend(b,at(-.0062f,.0150f),f.q,"RPM",.92f,milk*.8f);
            // Window with the gear and the speed in digits.
            pad(b,at(0,-.0290f,-.0012f),{.0215f,.0082f,.0009f},.0006f,Vec3(.040f,.010f,.008f),f.q);
            stroke(b,n,at(-.0095f,-.0350f,.0002f),at(-.0095f,-.0230f,.0002f),.0006f,cherry*.5f);
            m.live.texts.push_back({at(.0050f,-.0290f,.0006f),f.q,L::Writes::Kmh,.205f,.0088f,Vec3(1.f,.36f,.26f)});
            m.live.texts.push_back({at(-.0152f,-.0290f,.0006f),f.q,L::Writes::Gear,.205f,.0088f,Vec3(1.f,.80f,.70f)});
            lcdLegend(b,at(-.0048f,-.0420f),f.q,"KM/H",.72f,milk*.7f);
            m.live.hands.push_back({at(0,0,.0042f),f.q,L::Reads::Rpm,0,9000,sweep,-sweep*.86f,1.f,1.f,cherry});
            m.dial[1]=o; m.readout=at(0,-.0290f);
        } else if(i==2) {
            for(int j=0;j<=24;++j) {
                const float a=lerpf(-sweep,sweep,j/24.f);
                tick(a,d.r-.0030f,d.r-(j%4?.0065f:.0098f),j%4?.0009f:.0018f,milk);
                if(j%4==0) dialNumber(b,f.q,o+n*.0008f+ray(a)*(d.r-.0160f),j*10,.112f,milk);
            }
            lcdLegend(b,at(-.0062f,-.0190f),f.q,"KM/H",.88f,milk*.8f);
            m.live.hands.push_back({at(0,0,.0042f),f.q,L::Reads::Kmh,0,240,sweep,-sweep,.70f,.9f,cherry});
            m.dial[0]=o;
        } else {
            // Fuel above, coolant below: two short hands that meet on the left.
            for(int k=0;k<2;++k) {
                const float s=k?-1.f:1.f;
                for(int j=0;j<=8;++j) {
                    const float a=(k?PI:0.f)+s*lerpf(-1.05f,1.05f,j/8.f);
                    const bool warn=k?j==8:j==0;
                    tick(a,d.r-.0030f,d.r-(j%4?.0062f:.0096f),j%4?.0010f:.0019f,warn?cherry:milk);
                }
                m.live.hands.push_back({at(0,s*.0030f,.0042f),k?f.q*Quat::rotZ(PI):f.q,k?L::Reads::Coolant:L::Reads::Fuel,
                                        k?50.f:0.f,k?130.f:1.f,1.05f*s,-1.05f*s,.66f,.8f,cherry});
            }
            stroke(b,n,at(-d.r+.006f,0,-.002f),at(-.008f,0,-.002f),.0008f,milk*.4f);
            stroke(b,n,at(.008f,0,-.002f),at(d.r-.006f,0,-.002f),.0008f,milk*.4f);
            lcdLegend(b,at(-.0235f,.0085f),f.q,"E",1.2f,cherry);
            lcdLegend(b,at(.0205f,.0085f),f.q,"F",1.2f,milk);
            lcdLegend(b,at(-.0235f,-.0085f),f.q,"C",1.2f,ice);
            lcdLegend(b,at(.0205f,-.0085f),f.q,"H",1.2f,cherry);
            lcdLegend(b,at(-.0070f,.0165f),f.q,"FUEL",.88f,milk*.8f);
            lcdLegend(b,at(-.0070f,-.0135f),f.q,"TEMP",.88f,milk*.8f);
        }
        addCyl(c,at(0,0,-.002f),at(0,0,.0052f),i==1?.0078f:.0058f,black,32);
        disc(c,at(0,0,.0054f),n,i==1?.0078f:.0058f,gloss,32);
        sweepArc(at(0,0,.0052f),n,r,u,i==1?.0078f:.0058f,0,TWO_PI,32,.0006f,.0006f,frame,c);
    }
    const L::Tells tells[]={L::Tells::Lights,L::Tells::Brake,L::Tells::Traction,L::Tells::Abs};
    for(int i=0;i<4;++i) {
        // Two above, two below, in the gaps between the rings where the rim leaves them free.
        const float x=(i<2?-1.f:1.f)*(i%3?.0585f:.0660f),y=i%3?-.0470f:.0300f;
        m.live.lamps.push_back({f.at(x,y,-.002f),f.q,tells[i],i%3?.170f:.150f});
    }
    // One light above the tach says when to change up.
    L::Bar shift{f.at(-.0001f,.0605f,.004f),f.at(.0001f,.0605f,.004f),f.q,L::Reads::Rpm,6350,6350.1f,0,1,Vec3(.0052f,.0024f,.001f)};
    shift.off=Vec3(.09f,.012f,.010f); shift.warn=cherry*1.3f;
    pad(c,f.at(0,.0605f,-.001f),{.0095f,.0050f,.0045f},.0030f,black,f.q);
    m.live.bars.push_back(shift);
    // The hand, .042 long, for every dial.
    patch(m.needle,1,3,-Z,Vec3(1),[](float a,float v){
        return Vec3((2*a-1)*lerpf(.00125f,.00045f,v),-.009f+.051f*v,0);
    });
}

void wheel(CarBody::CityModel& m,const VehicleCabinLocal& cab) {
    Mesh& w=m.steering;
    const float R=cab.wheelRadius;
    auto ring=[&](float a,float b){
        // Thicker at ten and two, where the thumbs hook in; round and slim in between.
        const float knuckle=std::exp(-sq((std::fabs(std::sin(a*.5f+PI*.25f))-.89f)*12.f))*(std::sin(a)>0?1.f:0.f);
        const float side=.0136f+.0020f*knuckle, deep=.0150f+.0016f*knuckle;
        const Vec3 d=X*std::cos(a)+Y*std::sin(a);
        return d*(R-.0040f+side*std::cos(b))+Z*(deep*std::sin(b));
    };
    // Smooth leather at the top and the bottom, perforated where the hands are.
    const float cutAt[]={.62f,2.52f,3.62f,5.80f,.62f+TWO_PI};
    for(int part=0;part<4;++part) {
        const float a0=cutAt[part],a1=cutAt[part+1];
        const int n=int((a1-a0)*22);
        const uint32_t base=uint32_t(w.verts.size());
        const size_t start=base;
        for(int i=0;i<=n;++i) for(int j=0;j<14;++j) {
            SimpleVertex v{}; v.pos=ring(lerpf(a0,a1,float(i)/n),TWO_PI*j/14); v.col=grip;
            w.verts.push_back(v);
        }
        for(int i=0;i<n;++i) for(int j=0;j<14;++j) {
            const float a=lerpf(a0,a1,(i+.5f)/n),b=TWO_PI*(j+.5f)/14;
            const Vec3 out=(X*std::cos(a)+Y*std::sin(a))*std::cos(b)+Z*std::sin(b);
            const uint32_t p=base+i*14+j,q=base+i*14+(j+1)%14;
            emitTri(w,p,q,p+14,out); emitTri(w,q,q+14,p+14,out);
        }
        cover(w,start,part%2?Cover::Perforated:Cover::Hide);
        const Vec3 d=X*std::cos(a0)+Y*std::sin(a0);
        sweepArc(d*(R-.0040f),cross(Z,d),d,Z,.0147f,0,TWO_PI,20,.0007f,.0006f,black,w);
    }
    // The seam runs on the inside of the rim, a stitch a centimetre.
    const size_t seam=w.verts.size();
    for(int i=0;i<104;++i) {
        const float a=TWO_PI*i/104;
        for(float s:{-1.f,1.f}) {
            const Vec3 p=ring(a,PI-.20f)*1.f,q=ring(a+.030f,PI-.52f);
            if(s>0) addCyl(w,p,q,.00085f,thread,4);
        }
    }
    cover(w,seam,Cover::Cloth);
    // Two spokes sideways and a forked one down. They dive from the rim to the hub.
    auto spoke=[&](float angle,float r0,float r1,float w0,float w1,float lift,Vec3 color,float slant=0.f){
        const Vec3 d=X*std::cos(angle)+Y*std::sin(angle),e=cross(Z,d);
        for(float face:{1.f,-1.f}) patch(w,12,6,Z*face,face>0?color:black,[&](float u,float v){
            const float x=lerpf(r0,r1,u),y=2*v-1,half=lerpf(w0,w1,u)+.004f*sq(sq(2*u-1));
            const float depth=-.0165f*(1-smooth((x-.040f)/(R-.046f)*1.10f))+lift;
            return d*x+e*(y*half+slant*u)+Z*(depth+face*.0065f*std::sqrt(std::max(0.f,1-y*y*.94f)));
        });
    };
    for(float s:{-1.f,1.f}) {
        const float a=s>0?-.10f:PI+.10f;
        spoke(a,.040f,R-.006f,.0235f,.0155f,0,black);
        spoke(a,.114f,R-.014f,.0085f,.0065f,.0030f,satin);
        // Buttons on the spoke: the radio at the left thumb, the cruise at the right.
        const Vec3 d=X*std::cos(a)+Y*std::sin(a);
        const Quat q=Quat::rotZ(s>0?-.10f:.10f);
        const Vec3 k=d*.0905f+Y*.0165f+Z*.0010f;
        pad(w,k,{.0205f,.0105f,.0080f},.0055f,black,q);
        for(int j=-1;j<=1;++j) {
            pad(w,k+rotate(q,Vec3(j*.0125f,.0005f,.0080f)),{.0052f,.0062f,.0022f},.0018f,hard,q);
            const Vec3 p=k+rotate(q,Vec3(j*.0125f,.0005f,.0104f));
            const size_t mark=w.verts.size();
            stroke(w,Z,p-X*.0022f,p+X*.0022f,.0009f,milk*.75f);
            if(j>0) stroke(w,Z,p-Y*.0022f,p+Y*.0022f,.0009f,milk*.75f);
            cover(w,mark,Cover::Lacquer);
        }
        spoke(-HALF_PI+s*.15f,.046f,R-.004f,.0088f,.0068f,.0008f,satin,s*.0060f);
    }
    spoke(-HALF_PI,.040f,.112f,.0190f,.0100f,-.0040f,black);
    // Horn pad: a round leather dome with a plain ring in it. No maker's sign.
    auto dome=[&](float a,float v){
        const float squash=1+.055f*std::cos(3*(a-HALF_PI+PI));
        const float r=.0600f*squash*std::sin(v*HALF_PI);
        return Vec3(r*std::cos(a),r*std::sin(a),-.0190f+.0330f*std::pow(std::max(0.f,std::cos(v*HALF_PI)),.52f));
    };
    size_t pad0=w.verts.size();
    skin(w,64,14,hide,Vec3(0,0,.4f),[&](float u,float v){return dome(u*TWO_PI,.02f+.98f*v);});
    disc(w,Vec3(0,0,.0139f),Z,.0030f,hide,24);
    cover(w,pad0,Cover::Hide);
    addCyl(w,Vec3(0,0,-.040f),Vec3(0,0,-.0185f),.0600f,black,56);
    pad0=w.verts.size();
    for(int i=0;i<64;++i) {
        auto line=[&](float t){const float a=TWO_PI*t; Vec3 p=dome(a,.70f); return p+normalizeSafe(Vec3(p.x,p.y,.05f),Z)*.0006f;};
        addCyl(w,line((i+.2f)/64),line((i+.8f)/64),.0008f,thread,4);
    }
    cover(w,pad0,Cover::Cloth);
    addCyl(w,Vec3(0,0,.006f),Vec3(0,0,.0152f),.0190f,black,40);
    disc(w,Vec3(0,0,.0154f),Z,.0190f,gloss,40);
    sweepArc(Vec3(0,0,.0152f),Z,X,Y,.0190f,0,TWO_PI,48,.0016f,.0013f,steel,w);
    for(int k=0;k<3;++k) {
        // Three peaks, the car's own sign.
        const float x=(k-1)*.0082f,h=k==1?.0078f:.0050f;
        stroke(w,Z,Vec3(x-.0050f,-.0052f,.0157f),Vec3(x,h,.0157f),.0014f,k==1?thread:steel);
        stroke(w,Z,Vec3(x,h,.0157f),Vec3(x+.0050f,-.0052f,.0157f),.0014f,k==1?thread:steel);
    }

    // The column, its shroud and the two stalks stay with the car.
    Mesh& c=m.cabin;
    const Vec3 hub=cab.wheelHub,back=rotate(cab.wheelRot,-Z),up=rotate(cab.wheelRot,Y);
    addCyl(c,hub+back*.030f,hub+back*.075f,.030f,black,32);
    for(float s:{-1.f,1.f}) skin(c,28,12,hard,hub+back*.12f+up*(s*.4f),[&](float u,float v){
        const float a=PI*u,t=.058f+.235f*v,w0=.052f+.020f*smooth(v*1.4f),h=(s>0?.036f:.044f)+.018f*smooth(v*1.5f);
        const float close=1-.45f*sq(sq(1-v));
        return hub+back*t+X*(std::cos(a)*w0*close)+up*(s*std::sin(a)*h*close-.004f);
    });
    disc(c,hub+back*.0590f-up*.004f,-back,.036f,black,36);
    for(int i=0;i<30;++i) for(float s:{-1.f,1.f}) {
        auto edge=[&](float v){const float w0=.052f+.020f*smooth(v*1.4f),close=1-.45f*sq(sq(1-v));
            return hub+back*(.058f+.235f*v)+X*(s*(w0*close+.0002f))-up*.004f;};
        addCyl(c,edge(i/30.f),edge((i+1)/30.f),.0009f,black,4);
    }
    for(float s:{-1.f,1.f}) {
        const Vec3 root=hub+back*.085f+X*(s*.030f)+up*.008f;
        const Vec3 pts[]={root,root+X*(s*.045f)+up*.002f,root+X*(s*.100f)+up*.006f-back*.004f,root+X*(s*.142f)+up*.010f-back*.012f};
        auto way=[&](float t){return through(pts,t);};
        bar(c,16,14,black,way,[](float t){return .0062f+.0042f*smooth((t-.30f)*2.2f)-.0010f*smooth((t-.93f)*14);});
        const Vec3 tip=way(1.f),d=normalizeSafe(way(1.f)-way(.97f),X);
        for(int k=0;k<2;++k) sweepArc(way(k?.80f:.64f),d,up,cross(d,up),.0106f,0,TWO_PI,24,.0012f,.0007f,frame,c);
        const Vec3 mark=way(.72f)-back*.0105f+up*.001f;
        const size_t ink0=c.verts.size();
        stroke(c,-back,mark-X*.004f,mark+X*.004f,.0009f,milk*.7f);
        stroke(c,-back,mark-X*.004f+up*.003f,mark+X*.002f+up*.003f,.0009f,milk*.7f);
        cover(c,ink0,Cover::Lacquer);
        disc(c,tip+d*.0004f,d,.0080f,hard,20);
    }
    // The key, right of the column, with a leather tag on its ring.
    const Vec3 lock=hub+back*.150f+X*.069f-up*.006f;
    addCyl(c,lock-X*.020f,lock+X*.006f,.0165f,black,30);
    sweepArc(lock+X*.006f,X,Y,Z,.0140f,0,TWO_PI,30,.0018f,.0022f,steel,m.metal);
    pad(c,lock+X*.0170f,{.0120f,.0030f,.0100f},.0028f,gloss);
    pad(c,lock+Vec3(.0230f,-.020f,0),{.0020f,.0150f,.0085f},.0018f,thread);
}

// ---- the middle ---------------------------------------------------------------------------
void stack(CarBody::CityModel& m,float g) {
    Mesh &c=m.cabin,&b=m.glow;
    // Head unit in the upper opening of the frame.
    const Face f{Vec3(.0011f,g+.8850f,.4270f),Quat::rotX(.455f)};
    const Vec3 n=f.n();
    pad(c,f.at(0,0,-.010f),{.1110f,.0575f,.0090f},.0050f,black,f.q);
    pad(c,f.at(0,.0105f,-.001f),{.0905f,.0390f,.0030f},.0026f,gloss,f.q);
    pad(b,f.at(0,.0105f,.0022f),{.0830f,.0330f,.0006f},.0004f,Vec3(.006f,.010f,.018f),f.q);
    // On the screen: the route, a turn, and the split of the drive as two bars.
    auto s=[&](float x,float y){return f.at(x,.0105f+y,.0032f);};
    for(int i=0;i<=8;++i) stroke(b,n,s(-.081f,-.028f+i*.0069f),s(.004f,-.028f+i*.0069f+(i%2?.004f:-.003f)),.0005f,Vec3(.05f,.09f,.15f));
    for(int i=0;i<7;++i) stroke(b,n,s(-.076f+i*.0125f,-.031f),s(-.071f+i*.0118f,.031f),.0005f,Vec3(.05f,.09f,.15f));
    const Vec3 road[]={{-.066f,-.031f,0},{-.055f,-.012f,0},{-.030f,-.008f,0},{-.024f,.010f,0},{-.006f,.016f,0},{.003f,.031f,0}};
    auto way=[&](float t){const Vec3 p=through(road,t); return s(p.x,p.y)+n*.0003f;};
    for(int i=0;i<30;++i) stroke(b,n,way(i/30.f),way((i+1.05f)/30.f),.0034f,Vec3(.10f,.42f,.95f));
    for(int k=0;k<3;++k) {
        const Vec3 p=way(.36f)+n*.0004f;
        const float a=k*TWO_PI/3+.5f,q=(k+1)*TWO_PI/3+.5f;
        patch(b,1,1,n,milk,[&](float u,float v){return lerp(p,lerp(p+(f.r()*std::sin(a)+f.u()*std::cos(a))*.0048f,p+(f.r()*std::sin(q)+f.u()*std::cos(q))*.0048f,u),v);});
    }
    stroke(b,n,s(.0075f,-.032f),s(.0075f,.032f),.0006f,ice*.35f);
    lcdLegend(b,s(.0145f,.0245f),f.q,"BOOST",1.25f,ice*.8f);
    lcdLegend(b,s(.0145f,.0035f),f.q,"OIL",1.25f,ice*.8f);
    lcdLegend(b,s(.0145f,-.0205f),f.q,"KM",1.25f,ice*.8f);
    m.live.bars.push_back({s(.0165f,.0125f),s(.0755f,.0125f),f.q,L::Reads::Boost,0,1.1f,.90f,14,Vec3(.0017f,.0024f,.001f)});
    m.live.bars.push_back({s(.0165f,-.0085f),s(.0755f,-.0085f),f.q,L::Reads::Coolant,50,130,112,14,Vec3(.0017f,.0024f,.001f)});
    m.live.texts.push_back({s(.0570f,-.0235f),f.q,L::Writes::Range,.185f,.0082f,milk});
    // Keys under the screen between the two knobs.
    for(int i=0;i<6;++i) {
        const float x=(i-2.5f)*.0240f;
        pad(c,f.at(x,-.0420f,.0010f),{.0108f,.0066f,.0040f},.0022f,hard,f.q);
        if(i==0) lcdLegend(b,f.at(x-.0044f,-.0408f,.0053f),f.q,"FM",1.05f,milk*.7f);
        else if(i==5) lcdLegend(b,f.at(x-.0044f,-.0408f,.0053f),f.q,"CD",1.05f,milk*.7f);
        else dialNumber(b,f.q,f.at(x,-.0420f,.0053f),i,.105f,milk*.7f);
    }
    for(float side:{-1.f,1.f}) {
        const Vec3 p=f.at(side*.0880f,-.0420f,0);
        addCyl(c,p,p+n*.0150f,.0115f,black,30);
        disc(c,p+n*.0150f,n,.0115f,hard,30);
        sweepArc(p+n*.0146f,n,f.r(),f.u(),.0110f,0,TWO_PI,30,.0010f,.0009f,steel,m.metal);
        stroke(b,n,p+n*.0154f+f.u()*.0040f,p+n*.0154f+f.u()*.0095f,.0012f,milk);
    }
    // Behind the louvres of the source: darkness, and blades across.
    const Face v{Vec3(.0011f,g+.7880f,.3835f),Quat::rotX(.35f)};
    pad(c,v.at(0,0,-.040f),{.1080f,.0460f,.0050f},.0030f,dark,v.q);
    for(float side:{-1.f,1.f}) {
        for(int i=0;i<5;++i) pad(c,v.at(side*.0525f,-.0264f+i*.0132f,-.0120f),{.0470f-.0010f*(4-i),.0014f,.0090f},.0012f,black,v.q*Quat::rotX(-.42f));
        for(float e:{-1.f,1.f}) pad(c,v.at(side*.0525f+e*.0480f,0,-.0140f),{.0022f,.0360f,.0120f},.0020f,black,v.q);
        for(float e:{-1.f,1.f}) pad(c,v.at(side*.0525f,e*.0365f,-.0130f),{.0500f,.0022f,.0120f},.0020f,black,v.q);
        pad(c,v.at(side*.0525f,0,-.0020f),{.0070f,.0060f,.0050f},.0024f,frame,v.q);
        for(int i=-1;i<=1;++i) addBox(c,v.at(side*.0525f,i*.0026f,.0032f),{.0040f,.0005f,.0004f},v.q,black);
    }
    pad(c,v.at(0,0,-.0060f),{.0052f,.0370f,.0090f},.0030f,black,v.q);

    // Three round knobs low in the arc, the middle one lower, and the hazard key over it.
    struct Knob {float x,y,r;} const knob[]={{-.0663f,.6894f,.0290f},{.0011f,.6690f,.0240f},{.0666f,.6894f,.0290f}};
    for(int i=0;i<3;++i) {
        const Face k{Vec3(knob[i].x,g+knob[i].y,.3520f),Quat::rotX(.10f)};
        const Vec3 kn=k.n(); const float r=knob[i].r;
        addCyl(c,k.at(0,0,-.030f),k.at(0,0,.0055f),r+.0052f,black,44);
        disc(c,k.at(0,0,.0055f),kn,r+.0052f,gloss,44);
        sweepArc(k.at(0,0,.0052f),kn,k.r(),k.u(),r+.0052f,0,TWO_PI,48,.0011f,.0011f,frame,c);
        for(int j=-7;j<=7;++j) {
            const float a=j*.30f;
            const Vec3 d=k.r()*std::sin(a)+k.u()*std::cos(a);
            const Vec3 tint=i==0?lerp(Vec3(.16f,.45f,1.f),Vec3(1.f,.10f,.05f),(j+7)/14.f):milk*(.35f+.045f*(j+7));
            stroke(b,kn,k.at(0,0,.0061f)+d*(r+.0014f),k.at(0,0,.0061f)+d*(r+.0040f),i==0?.0034f:.0014f,tint);
        }
        // Scalloped rim, satin cap with a mark.
        const uint32_t base=uint32_t(c.verts.size());
        constexpr int seg=72;
        for(int e=0;e<4;++e) for(int j=0;j<seg;++j) {
            const float a=TWO_PI*j/seg,rr=(r-.0024f)*(1+.030f*std::cos(9*a))*(e<2?1.f:e==2?.965f:.80f);
            SimpleVertex q{}; q.col=hard;
            q.pos=k.at(rr*std::sin(a),rr*std::cos(a),e==0?.005f:e==1?.0185f:e==2?.0215f:.0225f);
            c.verts.push_back(q);
        }
        for(int e=0;e<3;++e) for(int j=0;j<seg;++j) {
            const float a=TWO_PI*(j+.5f)/seg;
            const Vec3 out=(k.r()*std::sin(a)+k.u()*std::cos(a))*(e<2?1.f:.1f)+kn*(e<1?0.f:1.f);
            const uint32_t p=base+e*seg+j,q=base+e*seg+(j+1)%seg;
            emitTri(c,p,q,p+seg,out); emitTri(c,q,q+seg,p+seg,out);
        }
        addCyl(c,k.at(0,0,.0200f),k.at(0,0,.0240f),r*.70f,satin,40);
        skin(c,40,5,satin,k.at(0,0,1),[&](float u,float w){return k.at(r*.70f*w*std::sin(TWO_PI*u),r*.70f*w*std::cos(TWO_PI*u),.0240f+.0026f*(1-w*w));});
        const float a=i==0?-.9f:i==1?.6f:1.5f;
        const Vec3 d=k.r()*std::sin(a)+k.u()*std::cos(a);
        stroke(b,kn,k.at(0,0,.0229f)+d*(r*.73f),k.at(0,0,.0229f)+d*(r*.90f),.0022f,cherry);
    }
    const Face h{Vec3(.0011f,g+.7170f,.3560f),Quat::rotX(.12f)};
    pad(c,h.at(0,0,.0015f),{.0290f,.0125f,.0060f},.0040f,black,h.q);
    for(int k=0;k<3;++k) for(float t:{1.f,.55f}) {
        auto p=[&](int j){return h.at(.0098f*t*std::sin(TWO_PI*j/3),-.0014f+.0092f*t*std::cos(TWO_PI*j/3),.0081f);};
        stroke(b,h.n(),p(k),p(k+1),.0012f,cherry);
    }
    // Under the knobs the arc ends over a small shelf with a lighter and a socket in its back.
    pad(c,{.0011f,g+.6080f,.4100f},{.0820f,.0320f,.0600f},.0100f,black);
    for(float s:{-1.f,1.f}) {
        const Vec3 p(.0011f+s*.0330f,g+.6040f,.3500f);
        sweepArc(p,-Z,X,Y,.0135f,0,TWO_PI,32,.0020f,.0018f,frame,c);
        addCyl(c,p+Z*.004f,p-Z*(s<0?.0070f:.0010f),.0118f,s<0?hard:dark,28);
        disc(c,p-Z*(s<0?.0071f:.0011f),-Z,.0118f,s<0?hard:dark,28);
        if(s<0) stroke(m.glow,-Z,p+Vec3(-.0045f,0,-.0076f),p+Vec3(.0045f,0,-.0076f),.0012f,amber);
    }
    pad(c,{.0011f,g+.5800f,.3480f},{.0740f,.0045f,.0080f},.0036f,hard);
}

// On top of the dash: a hooded display, and the boost gauge on it.
void topDisplay(CarBody::CityModel& m,float g) {
    Mesh &c=m.cabin,&b=m.glow;
    const Face f{Vec3(.0050f,g+.9720f,.5220f),Quat::rotX(.62f)};
    skin(c,20,6,black,Vec3(0,g+1.2f,0),[&](float u,float v){return Vec3(.005f+(2*u-1)*lerpf(.150f,.178f,v),g+lerpf(.938f,.992f,v),lerpf(.470f,.640f,v));});
    pad(c,f.at(0,0,-.004f),{.1180f,.0200f,.0060f},.0045f,gloss,f.q);
    pad(b,f.at(0,0,.0018f),{.1120f,.0155f,.0006f},.0004f,Vec3(.012f,.004f,.004f),f.q);
    m.live.texts.push_back({f.at(0,0,.0030f),f.q,L::Writes::Clock,.300f,.0140f,Vec3(1.f,.34f,.22f)});
    for(float s:{-1.f,1.f}) disc(b,f.at(0,s*.0042f,.0030f),f.n(),.0012f,Vec3(1.f,.34f,.22f),10);
    m.live.texts.push_back({f.at(-.0740f,0,.0030f),f.q,L::Writes::Coolant,.240f,.0108f,Vec3(1.f,.34f,.22f)});
    lcdLegend(b,f.at(-.0590f,.0050f,.0030f),f.q,"C",1.3f,Vec3(1.f,.34f,.22f));
    m.live.bars.push_back({f.at(.0480f,0,.0030f),f.at(.1040f,0,.0030f),f.q,L::Reads::Throttle,0,1,2,12,Vec3(.0016f,.0050f,.001f),
                           Vec3(1.f,.34f,.22f),cherry,Vec3(.10f,.02f,.015f)});

    // The gauge the driver looks at on a stage: boost, in a can of its own at the foot of the glass.
    const Face k{Vec3(-.108f,g+1.0170f,.6350f),Quat::rotY(-.36f)*Quat::rotX(.20f)};
    const Vec3 n=k.n();
    constexpr float r=.0290f;
    skin(c,24,10,black,Vec3(-.10f,g+1.3f,.60f),[&](float u,float v){
        const float a=TWO_PI*u;
        return Vec3(-.108f,g+.9860f,.650f)+Vec3(std::cos(a)*lerpf(.040f,.018f,smooth(v)),.030f*v,std::sin(a)*lerpf(.040f,.018f,smooth(v)));
    });
    skin(c,44,8,black,Vec3(-.108f,g+1.017f,.25f),[&](float u,float v){
        const float a=TWO_PI*u,t=v*HALF_PI;
        return k.at((r+.0052f)*std::cos(a),(r+.0052f)*std::sin(a),.012f-.004f*std::sin(t));
    });
    bar(c,14,44,black,[&](float t){return k.at(0,0,lerpf(-.046f,.0090f,t));},[&](float t){return (r+.0050f)*std::sqrt(std::max(.02f,1-sq(sq(1-t))));});
    disc(b,k.at(0,0,.0096f),n,r,Vec3(.006f,.006f,.008f),56);
    sweepArc(k.at(0,0,.0100f),n,k.r(),k.u(),r+.0020f,0,TWO_PI,56,.0036f,.0030f,frame,c);
    sweepArc(k.at(0,0,.0102f),n,k.r(),k.u(),r-.0010f,0,TWO_PI,56,.0006f,.0006f,glowRed*.6f,b);
    for(int j=0;j<=20;++j) {
        const float a=lerpf(-2.2f,2.2f,j/20.f);
        const Vec3 d=k.r()*std::sin(a)+k.u()*std::cos(a);
        const bool hot=j>16;
        stroke(b,n,k.at(0,0,.0103f)+d*(r-.0025f),k.at(0,0,.0103f)+d*(r-(j%5?.0060f:.0088f)),j%5?.0009f:.0018f,hot?cherry:milk);
        if(j%5==0) dialNumber(b,k.q,k.at(0,0,.0103f)+d*(r-.0135f),j/5*5,.110f,hot?cherry:milk);
    }
    lcdLegend(b,k.at(-.0088f,-.0125f,.0103f),k.q,"BOOST",.95f,milk*.85f);
    m.live.hands.push_back({k.at(0,0,.0140f),k.q,L::Reads::Boost,0,1.25f,2.2f,-2.2f,.52f,.8f,cherry,true});
    disc(c,k.at(0,0,.0146f),n,.0048f,gloss,24);
}

// Slats behind the openings for the side windows and in the vents at the ends of the dash.
void sideVents(CarBody::CityModel& m,float g) {
    Mesh& c=m.cabin;
    for(float s:{-1.f,1.f}) {
        const Face f{Vec3(s*.661f,g+.8560f,.4950f),Quat::rotX(.10f)};
        pad(c,f.at(0,0,-.035f),{.0620f,.0420f,.0050f},.0030f,dark,f.q);
        for(int i=-2;i<=2;++i) pad(c,f.at(-s*.006f,i*.0125f,-.0080f),{.0430f,.0012f,.0085f},.0010f,black,f.q*Quat::rotX(-.32f));
        pad(c,f.at(-s*.006f,0,.0010f),{.0065f,.0055f,.0050f},.0022f,frame,f.q);
        // Tweeters in the corners of the dash top.
        const Face w{Vec3(s<0?-.681f:.648f,g+.9335f,.5630f),Quat::rotX(HALF_PI-.34f)};
        addCyl(c,w.at(0,0,-.012f),w.at(0,0,.0012f),.0355f,hard,44);
        disc(c,w.at(0,0,.0013f),w.n(),.0350f,dark,44);
        sweepArc(w.at(0,0,.0014f),w.n(),w.r(),w.u(),.0345f,0,TWO_PI,44,.0016f,.0020f,frame,c);
        for(int i=-5;i<=5;++i) {const float y=i*.0058f; addBox(c,w.at(0,y,.0018f),{std::sqrt(std::max(0.f,sq(.0330f)-y*y)),.0016f,.0010f},w.q,black);}
        // What stands between the end of the dash and the door.
        skin(c,4,8,hard,Vec3(s*.5f,g+.85f,0),[&](float u,float v){return Vec3(s*lerpf(.640f,.752f,u),g+lerpf(.560f,.795f,v),.5050f);});
        skin(c,4,10,hard,Vec3(0,g+.85f,.3f),[&](float u,float v){
            const float y=lerpf(.560f,.905f,v),arc=smooth((y-.790f)/.040f);
            return Vec3(s*(lerpf(.7270f,.7310f,arc)+.004f*u),g+y,lerpf(lerpf(.408f,.440f,arc),.560f,u));});
    }
}

// Switches low on the left: mirrors, fog lamps, the light of the dials.
void switches(CarBody::CityModel& m,float g) {
    Mesh& c=m.cabin;
    const Face f{Vec3(-.6640f,g+.7110f,.4200f),Quat::rotX(-.02f)*Quat::rotY(-.10f)};
    pad(c,f.at(0,0,-.004f),{.0480f,.0225f,.0080f},.0040f,black,f.q);
    for(int i=0;i<3;++i) {
        const float x=(i-1)*.0300f;
        pad(c,f.at(x,0,.0040f),{.0132f,.0165f,.0036f},.0026f,hard,f.q*Quat::rotX(i==1?.10f:-.06f));
        if(i==0) {
            addCyl(c,f.at(x,0,.004f),f.at(x,0,.0125f),.0080f,black,24); disc(c,f.at(x,0,.0126f),f.n(),.0080f,frame,24);
            stroke(m.glow,f.n(),f.at(x,.0020f,.0130f),f.at(x,.0066f,.0130f),.0012f,amber);
        } else for(int k=0;k<3;++k) stroke(m.glow,f.n(),f.at(x-.0045f,.0030f+.0030f*k,.0088f),f.at(x+(i==1?.0045f:.0045f-.0025f*k),.0030f+.0030f*k,.0088f),.0010f,amber);
    }
}

// The middle of the car between the seats. top(z) is its height, wide(z) half its width.
struct Tunnel {
    float g;
    float top(float z) const {
        static const float zs[]={-.62f,-.50f,-.20f,-.02f,.12f,.215f,.300f,.365f},ys[]={.455f,.470f,.478f,.482f,.494f,.512f,.556f,.606f};
        return g+along(zs,ys,z);
    }
    // The deck lies in a shallow trough between two rounded rails; x from -1 to 1.
    static float rail(float x) {x=std::fabs(x); return .0105f*smooth((x-.72f)*9.f)-.0060f*smooth((x-.92f)*12.f);}
    float wide(float z) const {
        static const float zs[]={-.62f,-.20f,.12f,.26f,.365f},ws[]={.098f,.106f,.110f,.104f,.086f};
        return along(zs,ws,z);
    }
};
void console(CarBody::CityModel& m,float g) {
    Mesh& c=m.cabin;
    const Tunnel t{g};
    const Vec3 eye(0,g+1.4f,-.1f);
    // Deck in strips, so that the cups and the tray are real holes in it.
    auto deck=[&](float x0,float x1,float z0,float z1,Vec3 color){
        skin(c,std::max(4,int((x1-x0)*150)),std::max(3,int((z1-z0)*40)),color,eye,[&](float u,float v){
            const float z=lerpf(z0,z1,v),x=lerpf(x0,x1,u)*t.wide(z)/.110f;
            return Vec3(x,t.top(z)+t.rail(x/t.wide(z)),z);
        });
    };
    constexpr float well0=-.020f,well1=-.190f,wx0=-.082f,wx1=.006f;
    deck(-.110f,.110f,well0,.365f,hard);
    deck(-.110f,wx0,well1,well0,hard); deck(wx1,.110f,well1,well0,hard);
    deck(-.110f,.110f,-.62f,well1,hard);
    auto hole=[&](float x,float z,float y){return Vec3(x*t.wide(z)/.110f,t.top(z)-y,z);};
    for(float x:{wx0,wx1}) skin(c,2,8,black,Vec3((wx0+wx1)*.5f,g+.6f,(well0+well1)*.5f),[&](float u,float v){return hole(x,lerpf(well1,well0,v),.058f*u);});
    for(float z:{well0,well1}) skin(c,8,2,black,Vec3((wx0+wx1)*.5f,g+.6f,(well0+well1)*.5f),[&](float u,float v){return hole(lerpf(wx0,wx1,u),z,.058f*v);});
    skin(c,4,8,rubberMat,eye,[&](float u,float v){return hole(lerpf(wx0,wx1,u),lerpf(well1,well0,v),.056f);});
    for(int k=0;k<2;++k) {
        const Vec3 cup(-.0375f,g+.4660f,-.0625f-.085f*k);
        sweepArc(cup,Y,X,Z,.0385f,0,TWO_PI,48,.0065f,.0032f,hard,c);
        sweepArc(cup+Y*.0068f,Y,X,Z,.0385f,0,TWO_PI,48,.0010f,.0022f,frame,c);
        for(int j=0;j<3;++j) {const float a=TWO_PI*j/3+.5f; pad(c,cup+Vec3(std::cos(a)*.0335f,-.008f,std::sin(a)*.0335f),{.0060f,.0100f,.0060f},.0040f,rubberMat);}
    }
    for(float x:{wx0-.0015f,wx1+.0015f}) bar(c,14,8,frame,[&](float s){return hole(x,lerpf(well1,well0,s),-.0008f);},.0018f);
    for(float z:{well0,well1}) bar(c,8,8,frame,[&](float s){return hole(lerpf(wx0,wx1,s),z,-.0008f);},.0018f);
    // Sides down to the carpet, with a soft pad where the knee leans.
    for(float s:{-1.f,1.f}) {
        skin(c,40,8,hard,Vec3(s*.6f,g+.45f,0),[&](float u,float v){
            const float z=lerpf(-.62f,.365f,u),y=t.top(z)+t.rail(1.f);
            const float roundEdge=.006f*std::sin(std::min(1.f,v*8)*HALF_PI);
            return Vec3(s*(t.wide(z)+roundEdge+.010f*v),lerpf(y,g+.270f,v),z+.040f*v*smooth((z-.24f)*8));
        });
        bar(c,40,6,black,[&](float u){const float z=lerpf(-.60f,.355f,u); return Vec3(s*t.wide(z)*.735f,t.top(z)+.0006f,z);},.0011f);
        size_t start=c.verts.size();
        skin(c,18,8,hide,Vec3(s*.6f,g+.5f,.20f),[&](float u,float v){
            const float z=lerpf(.085f,.330f,u),y=lerpf(t.top(z)-.020f,t.top(z)-.085f,v);
            const float round=std::sqrt(std::max(0.f,1-sq(sq(2*u-1))))*std::sqrt(std::max(0.f,1-sq(sq(2*v-1))));
            return Vec3(s*(t.wide(z)+.0095f+.0100f*round+.006f*v),y,z);
        });
        cover(c,start,Cover::Hide);
    }
    // Silver surround of the lever, in line with the arc.
    skin(c,56,6,satin,eye,[&](float u,float v){
        const float a=TWO_PI*u,r=lerpf(.60f,1.f,v)*std::pow(std::pow(std::fabs(std::cos(a)),5.f)+std::pow(std::fabs(std::sin(a)),5.f),-.2f);
        const float x=.0665f*r*std::cos(a),z=.1600f+.0930f*r*std::sin(a);
        return Vec3(x,t.top(z)+.0048f-.0046f*smooth((v-.72f)*3.6f),z);
    });
    const Vec3 root(0,t.top(.165f)+.0060f,.165f);
    auto collar=[&](float s){
        const float a=TWO_PI*s,r=.0560f*std::pow(std::pow(std::fabs(std::cos(a)),3.2f)+std::pow(std::fabs(std::sin(a)),3.2f),-1/3.2f);
        const float x=r*std::cos(a),z=root.z+r*std::sin(a); return Vec3(x,t.top(z)+.0050f,z);
    };
    bar(c,64,8,black,collar,.0046f,false);
    // Leather boot, gathered into folds round the stick.
    auto fold=[&](float a,float v){
        const float pull=1-smooth(v*1.08f);
        const float f=1+(.030f*std::sin(3*a+v*4.f)+.028f*std::sin(5.5f*PI*v+2.f*std::sin(a+.7f)))*std::sin(PI*v);
        const float square=std::pow(std::pow(std::fabs(std::cos(a)),2+1.2f*pull)+std::pow(std::fabs(std::sin(a)),2+1.2f*pull),-1/(2+1.2f*pull));
        const float r=lerpf(.0145f,.0555f,pull)*f*square;
        return Vec3(std::cos(a)*r,.0780f*v,std::sin(a)*r);
    };
    // The lower part is held by the collar, the upper one goes with the lever.
    constexpr float part=.40f;
    size_t start=c.verts.size();
    for(int upper=0;upper<2;++upper) {
        Mesh& b=upper?m.lever:c;
        const Vec3 o=upper?Vec3():root;
        const float v0=upper?.24f:0.f,v1=upper?1.f:part;
        const size_t first=b.verts.size();
        for(int j=0;j<8;++j) {
            const float a=(j+.5f)*PI/4;
            skin(b,6,upper?16:8,hide,o+Vec3(std::cos(a)*.5f,.35f,std::sin(a)*.5f),[&](float u,float v){return o+fold((j+u)*PI/4,lerpf(v0,v1,v));});
        }
        if(!upper) skin(b,40,2,hide,o+Y,[&](float u,float v){const Vec3 p=fold(TWO_PI*u,part); return o+Vec3(p.x*(1-.8f*v),p.y-.002f*v,p.z*(1-.8f*v));});
        cover(b,first,Cover::Hide);
        const size_t sewn=b.verts.size();
        for(int j=0;j<4;++j) stitches(b,upper?12:6,[&](float v){const float a=j*HALF_PI+PI/4; return o+fold(a,lerpf(v0+.02f,v1-.03f,v))+Vec3(std::cos(a),.6f,std::sin(a))*.0007f;},.0009f);
        cover(b,sewn,Cover::Cloth);
    }
    // The lever itself stands in its slot: short, a chromed collar to lift for reverse, a leather ball.
    Mesh& l=m.lever;
    bar(l,8,16,steel,[](float s){return Vec3(0,lerpf(.060f,.112f,s),-.004f*s);},.0058f);
    bar(l,8,24,steel,[](float s){return Vec3(0,lerpf(.074f,.094f,s),-.0032f);},[](float s){return .0118f+.0026f*sq(sq(2*s-1));});
    start=l.verts.size();
    auto knob=[&](float a,float v){
        const float p=v*PI,rr=.0235f*std::pow(std::max(0.f,std::sin(p)),.80f)*(v<.5f?1.f:1-.18f*smooth((v-.5f)*2));
        return Vec3(0,.1240f,-.0045f)+Vec3(std::cos(a)*rr,.0265f*std::cos(p),std::sin(a)*rr*1.06f);
    };
    for(int j=0;j<4;++j) skin(l,9,18,grip,Vec3(std::cos((j+.5f)*HALF_PI),.16f,std::sin((j+.5f)*HALF_PI)),[&](float u,float v){return knob((j+u)*HALF_PI,v);});
    cover(l,start,Cover::Perforated);
    for(int j=0;j<2;++j) stitches(l,12,[&](float s){const float a=j*PI; return knob(a,.18f+.66f*s)*1.0f+Vec3(std::cos(a)*.0006f,0,0);},.0008f);
    const Face cap{Vec3(0,.1492f,-.0055f),Quat::rotX(1.42f)};
    addCyl(l,cap.at(0,0,-.006f),cap.at(0,0,.0006f),.0150f,steel,36);
    disc(l,cap.at(0,0,.0008f),cap.n(),.0138f,gloss,36);
    start=l.verts.size();
    stroke(l,cap.n(),cap.at(-.0085f,0,.0012f),cap.at(.0062f,0,.0012f),.0009f,milk);
    for(int j=0;j<4;++j) {
        const float x=-.0085f+.0049f*j;
        stroke(l,cap.n(),cap.at(x,.0045f,.0012f),cap.at(x,j?-.0045f:0.f,.0012f),.0009f,milk);
        if(!j) lcdLegend(l,cap.at(x-.0010f,.0062f,.0012f),cap.q,"R",.62f,cherry);
        else for(int k=0;k<2;++k) dialNumber(l,cap.q,cap.at(x,k?-.0072f:.0072f,.0012f),2*j-1+k,.055f,milk);
    }
    cover(l,start,Cover::Lacquer);
    m.live.leverAt=root;
    m.live.leverSlot[0]=Vec3(-.0230f,0,.0125f);
    for(int gear=1;gear<=6;++gear) m.live.leverSlot[gear+1]=Vec3(((gear-1)/2-1)*.0115f,0,(gear%2?1.f:-1.f)*.0125f);
    for(int i=8;i<12;++i) m.live.leverSlot[i]=m.live.leverSlot[7];

    // Behind the lever: the drive mode ring and the switch of the centre differential.
    const Vec3 ring(-.028f,t.top(.022f)+.0010f,.022f);
    addCyl(c,ring-Y*.010f,ring+Y*.0040f,.0285f,black,44);
    sweepArc(ring+Y*.0040f,Y,X,Z,.0275f,0,TWO_PI,44,.0010f,.0012f,steel,m.metal);
    addCyl(c,ring,ring+Y*.0170f,.0205f,hard,40);
    for(int j=0;j<30;++j) {const float a=TWO_PI*j/30; addCyl(c,ring+Vec3(std::cos(a)*.0205f,.005f,std::sin(a)*.0205f),ring+Vec3(std::cos(a)*.0205f,.0160f,std::sin(a)*.0205f),.0011f,black,5);}
    disc(c,ring+Y*.0172f,Y,.0195f,satin,40);
    disc(c,ring+Y*.0176f,Y,.0150f,gloss,40);
    const Quat lie=Quat::rotX(HALF_PI);
    for(int j=0;j<3;++j) {
        const float a=(j-1)*.95f;
        disc(m.glow,ring+Vec3(std::sin(a)*.0110f,.0180f,std::cos(a)*.0110f),Y,.0018f,j==2?cherry:milk*.4f,12);
    }
    lcdLegend(m.glow,ring+Vec3(-.0018f,.0180f,-.0010f),lie,"S",1.6f,cherry);
    const Vec3 sw(.052f,t.top(.030f)+.0010f,.030f);
    pad(c,sw,{.0170f,.0050f,.0235f},.0040f,black);
    pad(c,sw+Y*.0060f,{.0105f,.0050f,.0165f},.0032f,hard,Quat::rotX(-.16f));
    stroke(m.glow,Y,sw+Vec3(-.0045f,.0128f,.0100f),sw+Vec3(.0045f,.0128f,.0100f),.0012f,amber);
    stroke(m.glow,Y,sw+Vec3(0,.0128f,.0055f),sw+Vec3(0,.0128f,.0145f),.0012f,amber);
    stroke(m.glow,Y,sw+Vec3(-.0045f,.0114f,-.0105f),sw+Vec3(.0045f,.0114f,-.0105f),.0012f,amber);

    // Tall hand brake on the right of the tunnel, leather with a red seam and a chromed button.
    const Vec3 hb[]={Vec3(.058f,g+.470f,-.200f),Vec3(.058f,g+.524f,-.128f),Vec3(.058f,g+.590f,-.052f),Vec3(.058f,g+.664f,.022f)};
    auto arm=[&](float s){return through(hb,s);};
    start=c.verts.size();
    skin(c,20,10,hide,eye,[&](float u,float v){
        const float a=TWO_PI*u,q=1-v;
        return Vec3(.058f,t.top(-.170f)+.0010f,-.160f)+Vec3(std::cos(a)*(.0125f+.0135f*q),.044f*v,std::sin(a)*(.0145f+.0400f*q)+.026f*v);
    });
    cover(c,start,Cover::Hide);
    bar(c,10,16,black,[&](float s){return arm(s*.50f);},.0095f);
    start=c.verts.size();
    bar(c,26,20,hide,[&](float s){return arm(lerpf(.40f,.965f,s));},[](float s){return .0145f+.0022f*std::sin(PI*s)-.0030f*smooth((s-.92f)*12);});
    cover(c,start,Cover::Hide);
    stitches(c,24,[&](float s){return arm(lerpf(.43f,.93f,s))+Vec3(0,-.0148f,.0075f);},.0008f);
    const Vec3 end=arm(1.f),ax=normalizeSafe(arm(1.f)-arm(.95f),Z);
    addCyl(c,end-ax*.016f,end-ax*.004f,.0125f,steel,28);
    disc(c,end-ax*.004f,ax,.0125f,steel,28);
    addCyl(c,end-ax*.004f,end+ax*.008f,.0072f,steel,22);
    disc(c,end+ax*.008f,ax,.0072f,steel,22);

    // Padded box to rest the elbow on, its lid stitched all round.
    auto lid=[&](float u,float v,float up){
        const float x=2*u-1,z=2*v-1,e=std::sqrt(std::max(0.f,1-sq(sq(sq(x)))))*std::sqrt(std::max(0.f,1-sq(sq(sq(z)))));
        return Vec3(x*.0860f,g+.5150f+up*(.0100f+.0240f*e),-.385f+z*.125f);
    };
    pad(c,{0,g+.4900f,-.385f},{.0860f,.0280f,.1260f},.0120f,hard);
    start=c.verts.size();
    skin(c,22,26,hide,eye,[&](float u,float v){return lid(u,v,1.f);});
    for(float s:{0.f,1.f}) skin(c,22,3,hide,Vec3((2*s-1)*.6f,g+.53f,-.385f),[&](float u,float v){return lerp(lid(s,u,1.f),lid(s,u,0.f)+Y*.0010f,v);});
    for(float s:{0.f,1.f}) skin(c,22,3,hide,Vec3(0,g+.53f,-.385f+(2*s-1)*.6f),[&](float u,float v){return lerp(lid(u,s,1.f),lid(u,s,0.f)+Y*.0010f,v);});
    cover(c,start,Cover::Hide);
    for(float s:{.10f,.90f}) stitches(c,30,[&](float v){return lid(s,.06f+.88f*v,1.f)+Y*.0006f;});
    pad(c,{0,g+.5190f,-.2580f},{.0200f,.0060f,.0050f},.0030f,black);
    // Air for the back seats at the end of it.
    pad(c,{0,g+.410f,-.622f},{.0880f,.0560f,.0060f},.0050f,black);
    for(int i=-2;i<=2;++i) pad(c,{0,g+.425f+i*.0100f,-.6290f},{.0620f,.0014f,.0040f},.0012f,frame);
}

// ---- doors --------------------------------------------------------------------------------
// The inside of a door: s is its side, z along the car, y up. front: it swings.
void door(Mesh& m,float s,float g,bool front) {
    const Vec3 in=-X*s,eye(0,g+.80f,front?0.f:-.85f);
    const float z0=front?-.445f:-1.300f,z1=front?.500f:-.505f;
    auto sill=[&](float z){return g+(front?.9725f-.0277f*z:.9700f-.0290f*(z+.5f));};
    // Distance of the lining from the middle of the car; the back wheel pushes it in.
    auto wall=[&](float z){return .7400f-(front?.006f*sq(z*1.8f):.052f*smooth((-1.05f-z)*4.2f));};
    auto at=[&](float z,float y,float out=0.f){return Vec3(s*(wall(z)-out),y,z);};
    const float low=g+(front?.375f:.300f);
    size_t start=m.verts.size();
    // Lower half, hard and slightly hollow.
    skin(m,30,12,hard,eye,[&](float u,float v){const float z=lerpf(z0,z1,u); return at(z,lerpf(low,g+.700f,v),.004f*std::sin(PI*v)-.012f*(1-smooth(v*3)));});
    cover(m,start,Cover::Polymer);
    // Soft top that rolls over to the glass.
    start=m.verts.size();
    auto roll=[&](float z,float v){
        const float a=v*HALF_PI,top=sill(z);
        return Vec3(s*(wall(z)-.010f+.041f*(1-std::cos(a))),top-.044f+.044f*std::sin(a),z);
    };
    skin(m,30,8,soft,eye+Y*.6f,[&](float u,float v){return roll(lerpf(z0,z1,u),v);});
    skin(m,30,3,soft,eye,[&](float u,float v){const float z=lerpf(z0,z1,u); return lerp(at(z,sill(z)-.066f,.001f),roll(z,0),v);});
    skin(m,30,2,soft,Vec3(0,g+.2f,eye.z),[&](float u,float v){const float z=lerpf(z0,z1,u); return at(z,sill(z)-.066f,.001f-.012f*v);});
    cover(m,start,Cover::Polymer);
    for(float z:{z0,z1}) skin(m,8,2,soft,Vec3(s*.7f,g+.9f,z+(z>z0?1.f:-1.f)),[&](float u,float v){return lerp(roll(z,u),Vec3(s*(wall(z)+.030f),sill(z)-.060f,z),v);});
    // Suede panel between the soft top and the armrest, with its seam.
    auto panel=[&](float u,float v){
        const float z=lerpf(z0+.015f,z1-.015f,u);
        return at(z,lerpf(g+.695f,sill(z)-.062f,v),-.004f+.012f*std::pow(std::max(0.f,std::sin(PI*v)),.6f));
    };
    start=m.verts.size();
    skin(m,30,12,suede,eye,panel);
    cover(m,start,Cover::Suede);
    start=m.verts.size();
    stitches(m,front?84:70,[&](float t){return panel(t,.90f)+in*.0007f;});
    cover(m,start,Cover::Cloth);
    // Armrest: broad at the back, and at the front it climbs into the pull.
    const float a0=z0+(front?.045f:.170f),a1=front?.265f:-.560f;
    auto rest=[&](float u,float b){
        const float climb=smooth((u-.58f)*2.4f),end=std::sqrt(std::max(0.f,1-std::pow(std::fabs(2*u-1),11.f)));
        const float y=g+.660f+.018f*u+(front?.108f:.045f)*climb;
        const float deep=(.068f-.022f*climb)*end;
        const float k=std::cos(b),q=std::sin(b),tall=(q>0?.020f:.105f-.052f*climb)*(.35f+.65f*end);
        // Flat on top for the elbow, round below.
        return at(lerpf(a0,a1,u),y+tall*q,deep*std::pow(std::max(0.f,k),q>0?.55f:.95f)-.006f);
    };
    start=m.verts.size();
    skin(m,40,8,hide,eye+Y*1.2f,[&](float u,float v){return rest(u,HALF_PI*v);});
    skin(m,40,9,hard,Vec3(0,g+.35f,eye.z),[&](float u,float v){return rest(u,-HALF_PI*v);});
    cover(m,start,Cover::Hide);
    start=m.verts.size();
    stitches(m,front?62:50,[&](float t){return rest(.03f+.94f*t,.42f)+(in+Y*.6f)*.0006f;});
    cover(m,start,Cover::Cloth);
    // The silver arc of the dash goes on along the door and thins out to the back.
    auto arc=[&](float u,float v){
        const float z=lerpf(z0+.030f,z1-(front?.012f:.052f),u);
        const float rise=front?smooth((z+.02f)/.46f):0.f;
        const float y=g+.7480f+.1180f*rise+.012f*u,half=(.0085f+.0165f*rise)*(1-.6f*sq(sq(1-u)));
        const float w=2*v-1;
        return at(z,y+half*w,.0075f+.0075f*std::sqrt(std::max(0.f,1-w*w)));
    };
    start=m.verts.size();
    skin(m,44,8,satin,eye,arc);
    cover(m,start,Cover::Polymer);
    // Handle in a bowl over it.
    const float hz=front?.165f:-.660f;
    const Vec3 bowl=at(hz,sill(hz)-.103f+(front?.004f:0.f),.0030f);
    start=m.verts.size();
    auto cupAt=[&](float a,float v){
        const float e=std::pow(std::fabs(std::cos(a)),.55f)*(std::cos(a)<0?-1.f:1.f),h=std::pow(std::fabs(std::sin(a)),.70f)*(std::sin(a)<0?-1.f:1.f);
        return bowl+Vec3(0,h*.0255f*v,e*.0620f*v)+in*(.0070f-.0110f*(1-sq(sq(v))));
    };
    skin(m,40,6,black,eye,[&](float u,float v){return cupAt(TWO_PI*u,.02f+.98f*v);});
    disc(m,cupAt(0,0),in,.0020f,black,12);
    cover(m,start,Cover::Polymer);
    start=m.verts.size();
    bar(m,48,8,satin,[&](float t){return cupAt(TWO_PI*t,1.f);},.0024f,false);
    const Vec3 pull[]={bowl+Vec3(0,.004f,.050f),bowl+Vec3(0,.006f,.020f)+in*.0075f,bowl+Vec3(0,.004f,-.014f)+in*.0115f,bowl+Vec3(0,-.001f,-.044f)+in*.0100f};
    bar(m,18,14,steel,[&](float t){return through(pull,t);},[](float t){return .0050f+.0032f*smooth(t*1.5f);});
    cover(m,start,Cover::Brushed);
    pad(m,bowl+Vec3(0,.0115f,.044f)+in*.0040f,{.0045f,.0050f,.0085f},.0030f,front?thread*.8f:hard);
    // Window keys on the armrest: four at the driver, one elsewhere.
    const float kz=front?-.040f:-.760f,ku=(kz-a0)/(a1-a0);
    const Vec3 keys=rest(ku,1.05f)+Y*.0010f;
    const int count=front && s<0?4:1;
    pad(m,keys+Vec3(0,.0005f,0),{.0235f,.0040f,count>1?.0560f:.0270f},.0030f,gloss,Quat::rotX(-.05f));
    for(int i=0;i<count;++i) {
        const Vec3 p=keys+Vec3((i<2?1.f:-1.f)*(count>1?.0110f:0.f),.0055f,count>1?(i%2?.0150f:-.0200f):0.f);
        pad(m,p,{count>1?.0082f:.0120f,.0042f,.0130f},.0028f,hard,Quat::rotX(-.16f));
        addBox(m,p+Vec3(0,.0050f,.0060f),{.0042f,.0004f,.0007f},Quat::rotX(-.16f),milk*.5f);
    }
    if(count>1) for(float k:{-1.f,1.f}) pad(m,keys+Vec3(k*.0095f,.0050f,.0400f),{.0060f,.0030f,.0060f},.0022f,hard);
    // Speaker low in front, a pocket behind it.
    if(front) {
        const Vec3 sp=at(.345f,g+.4950f,.0060f);
        addCyl(m,sp-in*.020f,sp+in*.0040f,.0810f,hard,56);
        disc(m,sp+in*.0035f,in,.0800f,dark,56);
        start=m.verts.size();
        sweepArc(sp+in*.0045f,in,Y,Z,.0800f,0,TWO_PI,48,.0040f,.0036f,frame,m);
        for(int i=-13;i<=13;++i) {
            const float y=i*.0057f,h=std::sqrt(std::max(0.f,sq(.0770f)-y*y));
            addBox(m,sp+in*.0052f+Y*y,{.0016f,.0013f,h},flat,black);
        }
        for(int i=-13;i<=13;i+=2) {
            const float z=i*.0057f,h=std::sqrt(std::max(0.f,sq(.0770f)-z*z));
            addBox(m,sp+in*.0046f+Z*z,{.0014f,h,.0011f},flat,black);
        }
        sweepArc(sp+in*.0066f,in,Y,Z,.0300f,0,TWO_PI,24,.0010f,.0010f,frame,m);
        cover(m,start,Cover::Polymer);
    }
    auto lip=[&](float u,float v){
        const float z=lerpf(front?-.395f:-1.020f,front?.235f:-.560f,u),e=std::sqrt(std::max(0.f,1-std::pow(std::fabs(2*u-1),8.f)));
        return at(z,g+lerpf(.392f,front?.540f:.470f,v)-.018f*(1-e),(.010f+.030f*smooth(v*1.6f))*e);
    };
    start=m.verts.size();
    skin(m,30,8,hard,eye,lip);
    bar(m,30,8,hard,[&](float t){return lip(t,1.f);},.0032f);
    skin(m,30,2,dark,eye+Y*2.f,[&](float u,float v){const Vec3 a=lip(u,.93f); return lerp(a,Vec3(s*(wall(a.z)+.002f),a.y,a.z),v);});
    cover(m,start,Cover::Polymer);
    // The edges go back to the steel, so that an open door has a thickness.
    for(float z:{z0,z1}) {
        skin(m,3,14,hard,Vec3(s*.72f,g+.7f,z>z0?z+1.f:z-1.f),[&](float u,float v){
            const float y=lerpf(low,sill(z)-.030f,v); return Vec3(s*lerpf(wall(z)-.004f,.800f,u),y,z);});
    }
    skin(m,20,3,hard,Vec3(s*.74f,g-1.f,(z0+z1)*.5f),[&](float u,float v){return Vec3(s*lerpf(wall(z0)+.008f,.810f,v),low,lerpf(z0,z1,u));});
}

// ---- the shell from inside ----------------------------------------------------------------
void floorAndSides(Design& d,float g) {
    Mesh& c=d.m.cabin;
    const Vec3 up(0,g+1.6f,0);
    // Carpet with the tunnel in it, up the toe board to the bulkhead.
    skin(c,28,16,carpet,up,[&](float u,float v){
        const float x=(2*u-1)*.735f,z=lerpf(-1.12f,.640f,v);
        const float hump=.105f*(1-smooth((std::fabs(x)-.105f)/.060f));
        return Vec3(x,g+.283f+hump+.020f*smooth((-.60f-z)*6)*smooth((-z-.60f)*2),z);
    });
    skin(c,28,9,carpet,Vec3(0,g+1.1f,-.6f),[&](float u,float v){
        const float x=(2*u-1)*.735f,hump=.105f*(1-smooth((std::fabs(x)-.105f)/.060f))*(1-smooth(v*1.4f));
        return Vec3(x,g+.283f+hump+.55f*v,.640f+.215f*std::sin(HALF_PI*std::min(1.f,v*1.35f)));
    });
    skin(c,16,4,black,Vec3(0,g+.8f,-1.f),[&](float u,float v){return Vec3((2*u-1)*.735f,g+lerpf(.82f,.965f,v),.852f);});
    // Under the front of the bench.
    skin(c,16,5,carpet,Vec3(0,g+.6f,.4f),[&](float u,float v){return Vec3((2*u-1)*.735f,g+lerpf(.283f,.400f,v),-.700f-.03f*v);});
    for(float s:{-1.f,1.f}) {
        // Kick panel, scuff plate, and the post the belt comes out of.
        skin(c,8,16,hard,Vec3(0,g+.6f,.2f),[&](float u,float v){const float y=v<.25f?lerpf(.281f,.336f,v*4):lerpf(.336f,.880f,(v-.25f)/.75f),h=clampf((y-.281f)/.082f,0.f,1.f);
            const float x=std::min(.724f,.700f+.110f*(1-std::sqrt(1-h*h))); return Vec3(s*(x-.030f*smooth(u*1.2f)),g+y,lerpf(.468f,.870f,u));});
        skin(c,12,6,hard,Vec3(0,g+1.2f,-.2f),[&](float u,float v){
            const float z=lerpf(-1.10f,.680f,u),a=v*HALF_PI; // runs on behind the kick panel, over the painted sill
            return Vec3(s*(.700f+.110f*(1-std::cos(a))),g+.281f+.082f*std::sin(a),z);
        });
        pad(c,{s*.7560f,g+.3600f,.020f},{.0150f,.0036f,.280f},.0030f,frame,Quat::rotZ(s*.35f));
        // Sill trim outside of the plate up to the opening.
        skin(c,30,2,black,Vec3(0,g+2.f,0),[&](float u,float v){return Vec3(s*lerpf(.806f,.835f,v),g+.3630f,lerpf(-.42f,.68f,u));});
        // B post: broad at the foot, narrow above the belt line, leaning in with the glass.
        auto post=[&](float w,float y){
            const float t=saturate((y-.955f)/.405f),lowT=1-smooth((y-.45f)/.40f);
            const float x=y<.955f?.7360f-.004f*lowT:lerpf(.7360f,.5650f,t)-.010f*std::sin(PI*t);
            const float half=lerpf(.0640f,.0480f,smooth((y-.70f)/.30f))+.016f*lowT;
            return Vec3(s*(x-.0150f*(1-sq(sq(w)))),g+y,-.480f+w*half-.012f*t);
        };
        size_t start=c.verts.size();
        skin(c,10,16,hard,Vec3(0,g+.6f,-.48f),[&](float u,float v){return post(2*u-1,lerpf(.280f,.905f,v));});
        cover(c,start,Cover::Polymer);
        start=c.verts.size();
        skin(c,10,16,lining,Vec3(0,g+1.1f,-.48f),[&](float u,float v){return post(2*u-1,lerpf(.905f,1.392f,v));});
        for(float w:{-1.f,1.f}) skin(c,2,12,black,Vec3(s*.6f,g+1.1f,-.48f+w),[&](float u,float v){const Vec3 p=post(w,lerpf(.905f,1.376f,v)); return p+X*(s*u*lerpf(.034f,.012f,v));});
        cover(c,start,Cover::Cloth);
        bar(c,10,6,black,[&](float t){return post(2*t-1,.905f);},.0018f);
        // Belt: a slotted guide on a slider, the webbing down to the sill, the tongue on it.
        const Vec3 guide=post(0,1.205f)-X*(s*.020f);
        pad(c,post(0,1.200f)-X*(s*.004f),{.0050f,.0850f,.0150f},.0040f,hard,Quat::rotZ(s*.42f));
        pad(c,guide,{.0070f,.0170f,.0330f},.0060f,hard,Quat::rotZ(s*.42f));
        pad(c,guide-X*(s*.0060f),{.0040f,.0045f,.0265f},.0030f,steel,Quat::rotZ(s*.42f));
        const Vec3 web[]={guide-Vec3(s*.0060f,.004f,0),post(.05f,1.00f)-X*(s*.012f),post(.10f,.800f)-X*(s*.012f),post(.16f,.560f)-X*(s*.012f),post(.20f,.345f)-X*(s*.010f)};
        start=c.verts.size();
        for(float side:{-1.f,1.f}) skin(c,3,34,belt,Vec3(side<0?0.f:s*2.f,g+.9f,-.48f),[&](float u,float v){const Vec3 p=through(web,v); return p+Vec3(-s*.0012f*-side,0,(2*u-1)*.0235f);});
        cover(c,start,Cover::Cloth);
        const Vec3 tongue=through(web,.62f)-X*(s*.0030f);
        pad(c,tongue,{.0045f,.0170f,.0290f},.0035f,black);
        pad(c,tongue-Vec3(s*.002f,.0260f,0),{.0014f,.0150f,.0120f},.0010f,steel);
        pad(c,web[4]-Vec3(0,.010f,0),{.0090f,.0170f,.0300f},.0060f,hard);
    }
}

void aloft(Design& d,float g) {
    Mesh& c=d.m.cabin;
    // Edge of the side glass, front to back, and the height of the roof lining along the middle.
    static const float zs[]={-1.05f,-1.00f,-.90f,-.80f,-.60f,-.40f,-.30f,-.20f,-.10f,0.f,.10f,.20f,.30f,.40f,.46f};
    static const float ex[]={.619f,.603f,.584f,.580f,.579f,.584f,.588f,.592f,.598f,.612f,.635f,.663f,.692f,.723f,.755f};
    static const float ey[]={1.272f,1.303f,1.342f,1.353f,1.358f,1.357f,1.354f,1.349f,1.338f,1.316f,1.272f,1.216f,1.153f,1.085f,1.020f};
    auto edge=[&](float s,float z){return Vec3(s*(along(zs,ex,z)-.012f),g+along(zs,ey,z)+.002f,z);};
    static const float rz[]={-1.300f,-1.200f,-1.05f,-.80f,-.50f,-.20f,0.f,.12f,.215f},ry[]={1.338f,1.362f,1.395f,1.415f,1.420f,1.412f,1.392f,1.366f,1.336f};
    const Vec3 below(0,g+.75f,-.45f);
    size_t start=c.verts.size();
    // Roof lining: it meets the glass at the sides, the header in front and the back window.
    auto roof=[&](float x,float z){
        const float half=z>.10f?lerpf(edge(1,.10f).x,.500f,(z-.10f)/.115f):z<-1.0f?lerpf(edge(1,-1.f).x,.520f,(-1.f-z)/.30f):edge(1,z).x;
        const float side=z>.10f?lerpf(edge(1,.10f).y,g+1.338f,(z-.10f)/.115f):z<-1.f?lerpf(edge(1,-1.f).y,g+1.322f,(-1.f-z)/.30f):edge(1,z).y;
        const float a=std::fabs(x),mid=g+along(rz,ry,z);
        return Vec3(x*half,lerpf(mid-.010f*a*a,side,std::pow(a,5.f)),z);
    };
    skin(c,36,30,lining,below,[&](float u,float v){return roof(2*u-1,lerpf(-1.300f,.215f,v));});
    cover(c,start,Cover::Cloth);
    start=c.verts.size();
    skin(c,40,3,lining,Vec3(0,g+1.1f,-.3f),[&](float u,float v){return roof(2*u-1,-1.300f)+Vec3(0,.024f*v,-.012f*v);});
    cover(c,start,Cover::Cloth);
    for(float s:{-1.f,1.f}) {
        // Rubber that holds the door glass, from the pillar over the head to the back.
        bar(c,36,8,black,[&](float t){const float z=lerpf(-1.04f,.10f,t); return edge(s,z)+Vec3(s*.004f,-.001f,0);},.0050f);
        const Vec3 tail[]={edge(s,-1.04f)+Vec3(s*.004f,-.001f,0),{s*.632f,g+1.231f,-1.098f},{s*.676f,g+1.150f,-1.156f},{s*.718f,g+1.055f,-1.200f},{s*.738f,g+.985f,-1.216f}};
        bar(c,18,8,black,[&](float t){return through(tail,t);},.0050f);
        // A pillar between the screen and the door.
        const Vec3 screen[]={{s*.706f,g+1.020f,.612f},{s*.678f,g+1.102f,.475f},{s*.635f,g+1.200f,.332f},{s*.578f,g+1.292f,.196f},{s*.500f,g+1.342f,.118f}};
        const Vec3 pane[]={{s*.744f,g+.985f,.455f},{s*.711f,g+1.085f,.392f},{s*.668f,g+1.180f,.255f},{s*.622f,g+1.272f,.098f},{s*.588f,g+1.332f,-.060f}};
        start=c.verts.size();
        auto pillar=[&](float u,float v){
            const Vec3 a=through(screen,v)-Vec3(s*.004f,.008f,.014f),b=through(pane,v)-Vec3(s*.010f,0,0);
            return lerp(a,b,u)+normalizeSafe(Vec3(-s*.62f,-.10f,-.78f),X)*(.024f*std::pow(std::max(0.f,std::sin(PI*u)),.8f)+.019f*smooth(u*1.7f)*smooth(v*3.f)*(1-.4f*smooth((v-.88f)*7.f)));
        };
        skin(c,14,34,lining,Vec3(0,g+1.05f,-.35f),pillar);
        skin(c,14,5,lining,Vec3(0,g+1.1f,-.35f),[&](float u,float v){
            return lerp(pillar(u,0),lerp(Vec3(s*.690f,g+.938f,.672f),Vec3(s*.733f,g+.926f,.442f),u)-X*(s*.010f*std::sin(PI*u)),v);
        });
        cover(c,start,Cover::Cloth);
        bar(c,30,8,black,[&](float t){return pillar(1.f,t)+Vec3(s*.001f,0,.002f);},.0050f);
        start=c.verts.size();
        // C pillar: from the last side window to the back glass, down to the shelf.
        const Vec3 fore[]={{s*.744f,g+.955f,-1.222f},{s*.722f,g+1.050f,-1.205f},{s*.682f,g+1.150f,-1.160f},{s*.632f,g+1.235f,-1.098f},{s*.594f,g+1.310f,-1.000f}};
        const Vec3 aft[]={{s*.650f,g+.985f,-1.780f},{s*.612f,g+1.080f,-1.700f},{s*.590f,g+1.150f,-1.560f},{s*.555f,g+1.240f,-1.410f},{s*.500f,g+1.330f,-1.275f}};
        skin(c,14,24,lining,Vec3(0,g+1.05f,-.7f),[&](float u,float v){
            return lerp(through(fore,v)-X*(s*.010f),through(aft,v)-Vec3(s*.014f,.002f,-.006f),u)-X*(s*.016f*std::sin(PI*u));
        });
        cover(c,start,Cover::Cloth);
        // Grab handle over the door and a hook beside the back one.
        for(float z:{-.140f,-.800f}) {
            auto on=[&](float k,float drop){Vec3 p=roof(s*.90f,z+k); return p+Vec3(-s*drop*.55f,-drop,0);};
            const Vec3 pts[]={on(.082f,.001f),on(.070f,.030f),on(.030f,.038f),on(-.030f,.038f),on(-.070f,.030f),on(-.082f,.001f)};
            start=c.verts.size();
            bar(c,30,12,lining*.85f,[&](float t){return through(pts,t);},[](float t){return .0085f+.0022f*sq(2*t-1);});
            cover(c,start,Cover::Polymer);
        }
        // Sun visor folded against the lining, its clip and a mirror flap.
        start=c.verts.size();
        auto visor=[&](float u,float v,float side){
            const float x=lerpf(.085f,.470f,u),z=lerpf(.055f,.192f,v),e=std::sqrt(std::max(0.f,1-sq(sq(sq(2*u-1)))))*std::sqrt(std::max(0.f,1-sq(sq(2*v-1))));
            return Vec3(s*x,roof(s*x/.52f,z).y-.0125f-.0070f*side*e,z);
        };
        for(float side:{1.f,-1.f}) skin(c,22,8,lining,Vec3(s*.27f,g+(side>0?.6f:2.4f),.10f),[&](float u,float v){return visor(u,v,side);});
        cover(c,start,Cover::Cloth);
        start=c.verts.size();
        skin(c,12,5,lining*.8f,Vec3(s*.27f,g+.6f,.10f),[&](float u,float v){return visor(lerpf(.32f,.70f,u),lerpf(.20f,.72f,v),1.f)-Y*.0020f;});
        for(int e=0;e<4;++e) bar(c,8,6,lining*.85f,[&](float t){
            const float a=e%2?float(e/2):t,b=e%2?t:float(e/2); return visor(lerpf(.32f,.70f,a),lerpf(.20f,.72f,b),1.f)-Y*.0014f;},.0016f);
        cover(c,start,Cover::Polymer);
        // Side curtain of the shelf: speakers in it.
        const Vec3 sp(s*.390f,g+1.0900f,-1.500f);
        addCyl(c,sp-Y*.010f,sp+Y*.0040f,.0800f,black,44);
        disc(c,sp+Y*.0042f,Y,.0770f,dark,44);
        for(int i=-8;i<=8;++i) {const float z=i*.0090f; addBox(c,sp+Vec3(0,.0050f,z),{std::sqrt(std::max(0.f,sq(.0760f)-z*z)),.0010f,.0022f},flat,hard);}
        sweepArc(sp+Y*.0050f,Y,X,Z,.0780f,0,TWO_PI,48,.0020f,.0026f,hard,c);
    }
    // Shelf behind the bench with the third stop lamp's box on it.
    start=c.verts.size();
    skin(c,24,14,carpet,Vec3(0,g+2.f,-1.2f),[&](float u,float v){
        const float z=lerpf(-1.745f,-1.300f,v),half=lerpf(.610f,.705f,v);
        return Vec3((2*u-1)*half,g+1.0800f-.012f*sq(sq(v))+.003f*std::sin(PI*v),z);
    });
    skin(c,24,3,carpet,Vec3(0,g+1.0f,0),[&](float u,float v){return Vec3((2*u-1)*lerpf(.705f,.740f,v),g+1.068f-.075f*v,-1.300f+.010f*std::sin(HALF_PI*v));});
    cover(c,start,Cover::Cloth);
    // Bolsters over the wheel arches, beside the bench.
    start=c.verts.size();
    for(float s:{-1.f,1.f}) {
        static const float by[]={.290f,.425f,.462f,.478f,.640f,.775f,.905f,1.020f},bz[]={-.735f,-.715f,-.850f,-1.020f,-1.095f,-1.150f,-1.202f,-1.290f};
        skin(c,8,28,hide,Vec3(s*.3f,g+1.2f,.4f),[&](float u,float v){
            const float k=v*7; const int i=std::min(6,int(k)); const float f=k-i;
            return Vec3(s*lerpf(.545f,.752f,u),g+lerpf(by[i],by[i+1],f)-.004f+.007f*std::sin(PI*u),lerpf(bz[i],bz[i+1],f)-.012f+.012f*std::sin(PI*u));
        });
    }
    cover(c,start,Cover::Hide);
    pad(c,{0,g+1.0980f,-1.640f},{.0800f,.0160f,.0400f},.0100f,hard);
    // Cross-piece over the screen, lamp for maps, mirror.
    start=c.verts.size();
    skin(c,40,5,lining,Vec3(0,g+.9f,-.3f),[&](float u,float v){
        const float x=2*u-1,z=.215f-.060f*x*x;
        return Vec3(x*.505f,g+1.336f+.006f*x*x-.010f*(1-std::cos(HALF_PI*v))+.014f*v,z+.022f*v);
    });
    cover(c,start,Cover::Cloth);
    pad(c,{0,g+1.3660f,.075f},{.0640f,.0150f,.0600f},.0120f,lining*.8f);
    for(float s:{-1.f,1.f}) {
        pad(c,{s*.0300f,g+1.3510f,.060f},{.0230f,.0030f,.0260f},.0020f,milk*.62f);
        pad(c,{s*.0300f,g+1.3505f,.105f},{.0100f,.0030f,.0070f},.0020f,hard);
    }
    const Vec3 mirror(0,g+1.2560f,.205f);
    const Vec3 foot(0,g+1.3180f,.262f);
    bar(c,8,12,black,[&](float t){return lerp(mirror+Z*.012f,foot,t);},.0070f);
    pad(c,foot,{.0170f,.0120f,.0100f},.0080f,black,Quat::rotX(-.9f));
    const Quat tilt=Quat::rotY(-.16f)*Quat::rotX(-.06f);
    pad(c,mirror,{.1200f,.0330f,.0160f},.0140f,black,tilt);
    pad(d.m.shell,mirror+rotate(tilt,Vec3(0,.001f,-.0150f)),{.1130f,.0270f,.0022f},.0016f,Vec3(.39f,.52f,.63f),tilt);
}

void pedals(Design& d,float g) {
    Mesh& c=d.m.cabin;
    const auto& cab=d.cab;
    for(int i=0;i<3;++i) {
        const bool gas=i==2;
        const Vec3 p=(gas?cab.pedalGas:cab.pedalBrake+X*(i?.066f:-.050f))+Vec3(0,gas?.070f:.078f,.045f);
        const Quat q=Quat::rotX(gas?.42f:.36f);
        const Vec3 pts[]={p+rotate(q,Vec3(0,.010f,.012f)),p+Vec3(0,.090f,.070f),p+Vec3(gas?.012f:0.f,.190f,.098f),p+Vec3(gas?.016f:0.f,.300f,.095f)};
        bar(c,14,12,black,[&](float t){return through(pts,t);},.0080f);
        const Vec3 half(gas?.0270f:.0400f,gas?.0720f:.0360f,.0045f);
        pad(c,p,half+Vec3(.0030f,.0030f,.0010f),.0050f,black,q);
        pad(c,p+rotate(q,Vec3(0,0,-.0035f)),half,.0038f,steel,q);
        const int nx=gas?2:3,ny=gas?5:3;
        for(int a=0;a<nx;++a) for(int b=0;b<ny;++b) {
            const Vec3 k=p+rotate(q,Vec3((a-(nx-1)*.5f)*(gas?.0230f:.0240f),(b-(ny-1)*.5f)*(gas?.0260f:.0210f),-.0080f));
            addCyl(c,k,k+rotate(q,-Z)*.0032f,.0062f,rubberMat,16);
            disc(c,k+rotate(q,-Z)*.0032f,rotate(q,-Z),.0062f,rubberMat,16);
        }
    }
    // A plate for the resting foot, ribbed mats with a red hem.
    const Quat q=Quat::rotX(.60f);
    const Vec3 rest(cab.hip.x-.296f,g+.395f,.610f);
    pad(c,rest,{.0300f,.1050f,.0060f},.0050f,steel,q);
    for(int i=-3;i<=3;++i) pad(c,rest+rotate(q,Vec3(0,i*.0280f,-.0070f)),{.0235f,.0060f,.0030f},.0024f,rubberMat,q);
    for(float s:{-1.f,1.f}) {
        auto mat=[&](float u,float v){return Vec3(s*lerpf(.160f,.655f,u),g+.2905f+.0010f*std::sin(PI*u),lerpf(.120f,.630f,v));};
        size_t start=c.verts.size();
        skin(c,12,14,belt,Vec3(s*.4f,g+2.f,.3f),mat);
        cover(c,start,Cover::Cloth);
        start=c.verts.size();
        const float r=.0024f;
        for(float e:{0.f,1.f}) {
            bar(c,14,6,thread*.75f,[&](float t){return mat(e,t);},r);
            bar(c,14,6,thread*.75f,[&](float t){return mat(t,e);},r);
        }
        cover(c,start,Cover::Cloth);
        if(s<0) {
            pad(c,{-.330f,g+.2925f,.300f},{.1050f,.0024f,.0900f},.0020f,rubberMat);
            for(int i=-7;i<=7;++i) pad(c,{-.330f,g+.2955f,.300f+i*.0112f},{.0960f,.0018f,.0028f},.0014f,rubberMat);
        }
    }
}

// Rails, sills and buckles of the two buckets that came with the model.
void seatParts(Design& d,float g) {
    Mesh& c=d.m.cabin;
    for(float s:{-1.f,1.f}) {
        const float x=s*.3680f;
        for(float k:{-1.f,1.f}) {
            pad(c,{x+k*.1750f,g+.2960f,-.050f},{.0110f,.0090f,.2500f},.0040f,frame);
            for(float z:{-.270f,.175f}) pad(c,{x+k*.1750f,g+.3120f,z},{.0190f,.0190f,.0260f},.0060f,black);
        }
        // Side cover with the lever of the backrest, on the door side.
        pad(c,{x+s*.2120f,g+.3850f,-.100f},{.0120f,.0420f,.1900f},.0110f,hard);
        const Vec3 lv[]={Vec3(x+s*.2260f,g+.3920f,-.230f),Vec3(x+s*.2310f,g+.4000f,-.180f),Vec3(x+s*.2320f,g+.4080f,-.110f)};
        bar(c,10,12,black,[&](float t){return through(lv,t);},.0085f);
        sweepArc(Vec3(x+s*.2270f,g+.3850f,.010f),X,Y,Z,.0230f,0,TWO_PI,30,.0070f,.0050f,black,c);
        // Buckle on a stiff stalk beside the tunnel.
        const Vec3 foot(x-s*.2180f,g+.3700f,-.235f),head(x-s*.2160f,g+.4950f,-.200f);
        bar(c,8,10,belt,[&](float t){return lerp(foot,head,t);},.0085f);
        const Quat q=Quat::rotX(.27f);
        pad(c,head+Y*.012f,{.0130f,.0320f,.0230f},.0070f,black,q);
        pad(c,head+rotate(q,Vec3(0,.0420f,.0020f)),{.0085f,.0040f,.0150f},.0030f,cherry*.8f,q);
    }
}

void build(Design& d) {
    auto& live=d.m.live;
    const auto name=[&](Vec3 color,Cover what){live.covers.push_back({color,int(what)});};
    name(soft,Cover::Polymer); name(satin,Cover::Polymer); name(frame,Cover::Polymer); name(black,Cover::Polymer);
    name(hide,Cover::Hide); name(suede,Cover::Suede); name(thread,Cover::Cloth); name(thread*.75f,Cover::Cloth);
    name(hard,Cover::Polymer); name(carpet,Cover::Cloth); name(lining,Cover::Cloth); name(lining*.8f,Cover::Polymer); name(lining*.85f,Cover::Polymer);
    name(grip,Cover::Hide); name(gloss,Cover::Lacquer); name(steel,Cover::Brushed); name(belt,Cover::Cloth); name(rubberMat,Cover::Polymer);
    name(dark,Cover::Polymer); name(cherry*.8f,Cover::Lacquer); name(milk*.62f,Cover::Lacquer);
    const float g=d.g;
    dials(d.m,g);
    wheel(d.m,d.cab);
    stack(d.m,g);
    topDisplay(d.m,g);
    sideVents(d.m,g);
    switches(d.m,g);
    console(d.m,g);
    for(float s:{-1.f,1.f}) {
        door(d.m.panel[s<0?PanelDoorL:PanelDoorR],s,g,true);
        door(d.m.cabin,s,g,false);
    }
    floorAndSides(d,g);
    aloft(d,g);
    pedals(d,g);
    seatParts(d,g);
}
// Outside: the pipe came in the red of the tail lamps. It is steel, with a rolled lip.
void exhaust(Design& d) {
    const Vec3 chrome(.53f,.57f,.60f);
    for(Mesh& m:d.m.panel) for(auto& v:m.verts)
        if(v.pos.z<-2.10f && v.pos.y<d.g+.36f && v.col.x>.25f && v.col.y<.03f) v.col=chrome;
    if(d.close) sweepArc({-.3640f,d.g+.2735f,-2.3660f},-Z,X,Y,.0440f,0,TWO_PI,40,.0050f,.0034f,chrome,d.m.panel[PanelRearBumper]);
}

// The side skirts are painted like the body. The model had them in black rubber, through
// which the painted sill behind stuck out in ragged wedges.
// The marks of the materials are set later from the colours, so the colour is all to change.
void skirts(Design& d) {
    Mesh& m=d.m.shell; const Vec3 rubber=cityCar::carbon;
    for(size_t k=0;k+2<m.idx.size();k+=3) {
        float out=0,in=9,low=9,high=-9,back=9,front=-9; bool dark=true;
        for(int j=0;j<3;++j) {
            const auto& v=m.verts[m.idx[k+j]]; dark=dark && length(v.col-rubber)<.002f;
            out=std::max(out,fabsf(v.pos.x)); in=std::min(in,fabsf(v.pos.x)); low=std::min(low,v.pos.y-d.g); high=std::max(high,v.pos.y-d.g); back=std::min(back,v.pos.z); front=std::max(front,v.pos.z);
        }
        if(!dark || low<.165f || high>.3125f || back<-1.056f || back>.72f || front>.758f) continue;
        if(out<.868f) {
            // The sill behind the skirt shows above it as a light wedge: only its outer face, the inner one is seen from the seats.
            const Vec3 a=m.verts[m.idx[k]].pos,n=cross(m.verts[m.idx[k+1]].pos-a,m.verts[m.idx[k+2]].pos-a);
            if(in<.810f || low<.228f || n.x*a.x<=0) continue;
        } else if(front>.752f) continue;
        for(int j=0;j<3;++j) {
            SimpleVertex v=m.verts[m.idx[k+j]]; v.col=d.paint;
            m.idx[k+j]=(uint32_t)m.verts.size(); m.verts.push_back(v);
        }
    }
}
} // namespace rallyCab

template<> struct OwnCabin<CarKind::Rally> {
    static constexpr Own kind = Own::Whole;
    static void build(Design& d) {rallyCab::build(d);}
    static void body(Design& d) {rallyCab::exhaust(d); rallyCab::skirts(d);}
};
