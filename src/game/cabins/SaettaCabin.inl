// Saetta: the cabin, after Lamborghini Gallardo, 2004. Model assets/cars/saetta.glb.
//
// Black leather above, ochre leather below, yellow thread on the black. Two big dials under
// a double hood, three small ones on top of the middle of the dash, square vents in metal
// frames, a radio, a row of toggles, an open gate with six ways, a hand brake, deep buckets
// and a quilted bulkhead with a small window. The lining of the roof, of the pillars and of
// the window frames is the source's own (tools/vehicles/cabins/saetta.mjs), the rest is here.
//
// Metres of the body: x right, z forward, heights from the road (Room::at adds the ground).
namespace saettaCab {
using dialPrint::stroke;
// A colour is a material: see build() at the end.
const Vec3 nero(.040f,.038f,.041f), ochre(.475f,.262f,.040f), ochreHole(.455f,.248f,.036f);
const Vec3 neroHole(.046f,.044f,.047f), sky(.052f,.051f,.054f), frameBlack(.024f,.025f,.028f);
const Vec3 thread(.86f,.50f,.055f), dullThread(.090f,.060f,.030f), carpet(.031f,.031f,.034f);
const Vec3 satin(.45f,.47f,.49f), steel(.68f,.70f,.73f), slate(.125f,.130f,.140f);
const Vec3 gloss(.008f,.009f,.012f), webbing(.036f,.036f,.040f);
const Vec3 face(.0045f,.005f,.0065f), white(.88f,.92f,.95f), hot(1.f,.060f,.018f), lit(1.f,.62f,.16f);

float arch(float t) { return std::max(0.f,std::sin(PI*t)); }   // 0 .. 1 .. 0, never below
float powSign(float v,float e) { return v<0?-std::pow(-v,e):std::pow(v,e); }

// A place with a look of its own: x to the right, y up along it, n towards whoever looks at it.
struct Pen {
    Vec3 o,x,y,n; Quat q;
    Pen(Vec3 at,Quat rot) : o(at),x(rotate(rot,X)),y(rotate(rot,Y)),n(rotate(rot,-Z)),q(rot) {}
    Vec3 at(float u,float v,float d=0) const { return o+x*u+y*v+n*d; }
    Pen move(float u,float v,float d=0) const { return Pen(at(u,v,d),q); }
};

// A curved skin. Ways round (`ring`) share their vertices, so the light has no seam in it;
// `core` is any point inside the body the skin belongs to.
template<class P,class C> void skin(Mesh& m,int nu,int nv,bool ring,Vec3 col,P point,C core) {
    const uint32_t base=uint32_t(m.verts.size());
    const int cols=ring?nu:nu+1;
    for(int j=0;j<=nv;++j) for(int i=0;i<cols;++i) {
        SimpleVertex v{};
        v.pos=point(float(i)/nu,float(j)/nv);
        v.col=col;
        m.verts.push_back(v);
    }
    for(int j=0;j<nv;++j) for(int i=0;i<nu;++i) {
        const uint32_t a=base+j*cols+i,b=base+j*cols+(i+1)%cols,d=a+cols,e=b+cols;
        const Vec3 mid=(m.verts[a].pos+m.verts[b].pos+m.verts[d].pos+m.verts[e].pos)*.25f;
        const Vec3 out=mid-core((i+.5f)/nu,(j+.5f)/nv);
        emitTri(m,a,b,d,out);
        emitTri(m,b,e,d,out);
    }
}
// A cord, pipe or handle along a path.
template<class P> void hose(Mesh& m,int n,int seg,float r,Vec3 col,P path,bool caps=true) {
    auto frame=[&](float t,Vec3& a,Vec3& b) {
        const float e=.5f/n;
        const Vec3 d=normalizeSafe(path(std::min(1.f,t+e))-path(std::max(0.f,t-e)),Z);
        a=normalizeSafe(cross(d,std::fabs(d.y)<.8f?Y:X),X);
        b=cross(d,a);
    };
    skin(m,seg,n,true,col,[&](float u,float v) {
        Vec3 a,b; frame(v,a,b);
        return path(v)+(a*std::cos(TWO_PI*u)+b*std::sin(TWO_PI*u))*r;
    },[&](float,float v){return path(v);});
    if(caps) for(float t:{0.f,1.f}) {
        const Vec3 end=path(t);
        disc(m,end,normalizeSafe(end-path(t<.5f?.06f:.94f),Z),r,col,seg);
    }
}
// Thread along a seam. `out` is the way the surface looks there. The stitches are all of one
// length, however unevenly the path runs.
template<class P,class N> void sew(Mesh& m,int n,Vec3 col,P path,N out,float width=.0016f) {
    constexpr int steps=240;
    float len[steps+1]={0};
    Vec3 last=path(0.f);
    for(int i=1;i<=steps;++i) {
        const Vec3 q=path(float(i)/steps);
        len[i]=len[i-1]+length(q-last);
        last=q;
    }
    auto even=[&](float t) {
        const float want=t*len[steps];
        const int i=std::clamp(int(std::lower_bound(len,len+steps+1,want)-len),1,steps);
        return (i-1+(want-len[i-1])/std::max(1e-9f,len[i]-len[i-1]))/steps;
    };
    for(int i=0;i<n;++i) {
        const Vec3 k=out(even((i+.5f)/n))*.0008f;
        stroke(m,normalizeSafe(k,Y),path(even((i+.12f)/n))+k,path(even((i+.78f)/n))+k,width,col);
    }
}
template<size_t N> Vec3 through(const Vec3 (&p)[N],float t) {
    t=saturate(t)*(N-1);
    const int i=std::min(int(t),int(N)-2);
    const float f=t-i;
    const Vec3 a=p[std::max(i-1,0)],b=p[i],c=p[i+1],d=p[std::min(i+2,int(N)-1)];
    return (b*2+(c-a)*f+(a*2-b*5+c*4-d)*(f*f)+(b*3-a-c*3+d)*(f*f*f))*.5f;
}
template<size_t N> float along(const float (&p)[N],float t) {
    t=saturate(t)*(N-1);
    const int i=std::min(int(t),int(N)-2);
    return lerpf(p[i],p[i+1],smooth(t-i));
}
// A cushion: a rounded square in plan with a full, soft face. e: .5 square .. 1 round.
void puff(Mesh& m,const Pen& p,Vec3 half,float e,Vec3 col,int nu=36,int nv=14) {
    skin(m,nu,nv,true,col,[&](float u,float v) {
        const float a=TWO_PI*u,b=(v-.5f)*PI,c=std::pow(std::max(0.f,std::cos(b)),e);
        return p.at(half.x*powSign(std::cos(a),e)*c,half.y*powSign(std::sin(a),e)*c,half.z*powSign(std::sin(b),e));
    },[&](float,float){return p.o;});
}

// How far the face of such a cushion stands out at (x,y).
float puffFace(Vec3 half,float e,float x,float y) {
    const float c=std::pow(std::fabs(x/half.x),2/e)+std::pow(std::fabs(y/half.y),2/e);
    return half.z*std::pow(std::max(0.f,1-c),.5f*e);
}

// ---- print: figures drawn with a pen instead of the pixels of a screen --------------------
void figure(Mesh& m,const Pen& p,int digit,float h,Vec3 col) {
    const float w=h*.155f;
    auto line=[&](float a,float b,float c,float d){stroke(m,p.n,p.at(a*h,b*h),p.at(c*h,d*h),w,col);};
    auto arc=[&](float x,float y,float rx,float ry,float from,float to,int n) {
        for(int i=0;i<n;++i) {
            const float a=(from+(to-from)*(i-.06f)/n)*PI/180,b=(from+(to-from)*(i+1.06f)/n)*PI/180;
            line(x+rx*std::cos(a),y+ry*std::sin(a),x+rx*std::cos(b),y+ry*std::sin(b));
        }
    };
    switch(digit) {
    case 0: arc(0,0,.26f,.44f,0,360,12);break;
    case 1: line(-.15f,.27f,.05f,.44f);line(.05f,.50f,.05f,-.50f);break;
    case 2: arc(0,.19f,.25f,.25f,168,-38,7);line(.21f,.05f,-.25f,-.42f);line(-.28f,-.43f,.29f,-.43f);break;
    case 3: arc(0,.21f,.22f,.23f,150,-92,7);arc(0,-.20f,.26f,.24f,92,-150,7);break;
    case 4: line(.10f,-.50f,.10f,.48f);line(.12f,.46f,-.27f,-.17f);line(-.31f,-.17f,.30f,-.17f);break;
    case 5: line(.26f,.43f,-.19f,.43f);line(-.17f,.46f,-.22f,.03f);arc(-.01f,-.16f,.27f,.28f,140,-148,8);break;
    case 6: arc(0,-.17f,.25f,.27f,0,360,10);arc(.24f,-.12f,.48f,.57f,98,176,4);break;
    case 7: line(-.28f,.43f,.29f,.43f);line(.24f,.44f,-.08f,-.50f);break;
    case 8: arc(0,.22f,.20f,.21f,0,360,8);arc(0,-.20f,.25f,.24f,0,360,9);break;
    case 9: arc(0,.17f,.25f,.27f,0,360,10);arc(-.24f,.12f,.48f,.57f,-82,-4,4);break;
    }
}
void number(Mesh& m,const Pen& p,int value,float h,Vec3 col) {
    int digits[4],n=0;
    do { digits[n++]=value%10; value/=10; } while(value && n<4);
    for(int i=0;i<n;++i) figure(m,p.move((.5f*(n-1)-i)*h*.70f,0),digits[i],h,col);
}

struct Room {
    Design& d;
    CarBody::CityModel& m;
    CabinLive& live;
    Mesh &c,&glow,&metal;
    float g;
    explicit Room(Design& design) : d(design),m(design.m),live(design.m.live),c(design.m.cabin),
        glow(design.m.glow),metal(design.m.metal),g(design.g) {}
    Vec3 at(float x,float y,float z) const { return {x,g+y,z}; }

    // How wide the body is inside behind the front of the doors, at a height from the road: it
    // draws in quickly above the shoulder. Measured, with some 8 mm to spare.
    static float hullX(float y) {
        static const float w[]={.892f,.887f,.858f,.770f,.716f,.690f,.670f,.660f,.648f,.638f,.628f,.618f,.606f,.593f,.579f,.565f,.548f,.528f,.495f};
        const float t=std::clamp((y-.840f)/.020f,0.f,17.999f);
        return lerpf(w[int(t)],w[int(t)+1],t-int(t));
    }
    static float inside(float x,float y) { const float w=hullX(y); return std::clamp(x,-w,w); }
    // Lower edge of a pane at x or z: the trim starts where the glass really ends.
    Vec3 paneFoot(const Mesh& pane,float where,bool byX) const {
        Vec3 best(0,1e3f,0);
        for(size_t i=0;i<pane.idx.size();i+=3) for(int k=0;k<3;++k) {
            const Vec3 a=pane.verts[pane.idx[i+k]].pos,b=pane.verts[pane.idx[i+(k+1)%3]].pos;
            const float l=byX?a.x:a.z,r=byX?b.x:b.z;
            if((l>where)==(r>where)) continue;
            const Vec3 p=lerp(a,b,(where-l)/(r-l));
            if(p.y<best.y) best=p;
        }
        return best;
    }

    void ring(Vec3 p,const Pen& k,float r,float fat,Vec3 col,Mesh& into,int n=48) {
        sweepArc(p,k.n,k.x,k.y,r,0,TWO_PI,n,fat,fat,col,into);
    }
    // A square vent: metal frame, black throat, vanes and a knob to turn them with.
    void vent(const Pen& p,float hx,float hy) {
        auto frame=[&](float r,float depth) {
            return [=](float u,float) { const float a=TWO_PI*u;
                return p.at((hx+r)*powSign(std::cos(a),.34f),(hy+r)*powSign(std::sin(a),.34f),depth); };
        };
        // The frame is a band rolled over its edge.
        skin(c,56,6,true,satin,[&](float u,float v) {
            const float t=PI*(1.15f*v-.075f);
            const auto f=frame(.0022f-.0034f*std::cos(t),.0046f*std::sin(t)-.001f);
            return f(u,0);
        },[&](float u,float){return frame(.0022f,-.005f)(u,0);});
        skin(c,56,1,true,frameBlack,[&](float u,float v){return frame(.0058f,-.030f*v)(u,0);},[&](float,float){return p.o;});
        skin(c,56,1,true,gloss,[&](float u,float v){return frame(-.0005f,-.026f*v)(u,0);},
             [&](float u,float){return frame(.02f,-.013f)(u,0);});
        patch(c,1,1,p.n,face,[&](float u,float v){return p.at((2*u-1)*hx,(2*v-1)*hy,-.024f);});
        for(int i=0;i<4;++i) {
            const float y=hy*(-.75f+.5f*i);
            pad(c,p.at(0,y,-.007f),{hx-.0015f,.0013f,.008f},.0011f,frameBlack,p.q*Quat::rotX(.22f));
        }
        for(int i=-2;i<=2;++i) addBox(c,p.at(hx*.36f*i,0,-.019f),{.0008f,hy-.001f,.004f},p.q,slate);
        pad(c,p.at(0,-hy*.25f,.002f),{.0085f,.0045f,.004f},.0025f,satin,p.q);
        pad(c,p.at(0,-hy*.25f,.0062f),{.0012f,.0035f,.0007f},.0003f,gloss,p.q);
    }

    // A small round dial in its own tube, with a print of `marks` strokes.
    void smallDial(const Pen& p,float r,int marks,int redFrom,const char* name,float mm) {
        skin(c,40,3,true,nero,[&](float u,float v){const float a=TWO_PI*u;
            return p.at((r+.0055f)*std::cos(a),(r+.0055f)*std::sin(a),.004f-.075f*v);},[&](float,float){return p.o;});
        ring(p.at(0,0,.0035f),p,r+.0025f,.0030f,satin,metal,40);
        disc(glow,p.o,p.n,r,face,40);
        for(int i=0;i<=marks;++i) {
            const float a=lerpf(-1.95f,1.95f,float(i)/marks);
            const Vec3 o=p.x*std::sin(a)+p.y*std::cos(a);
            const bool big=i%2==0;
            stroke(glow,p.n,p.at(0,0,.0007f)+o*(r*.91f),p.at(0,0,.0007f)+o*(r*(big?.70f:.80f)),big?.0016f:.0012f,
                   redFrom>=0?(i>=redFrom?hot:white):i<=-redFrom-2?hot:white);
        }
        const float wide=float(std::strlen(name))*4*mm*.001f;
        lcdLegend(glow,p.at(-.5f*wide,-r*.40f,.0007f),p.q,name,mm,lit);
        disc(c,p.at(0,0,.0045f),p.n,.0042f,gloss,18);
    }
    void hand(const Pen& p,CabinLive::Reads what,float lo,float hi,float from,float to,float length,float width) {
        CabinLive::Hand h;
        h.at=p.at(0,0,.0028f);h.rot=p.q;h.reads=what;h.lo=lo;h.hi=hi;h.sweepFrom=from;h.sweepTo=to;
        h.length=length;h.width=width;h.tint=Vec3(1.f,.085f,.014f);
        live.hands.push_back(h);
    }

    void instruments();
    void dash();
    void stack();
    void tunnel();
    void gate();
    void wheel(Mesh& w,float R);
    void column();
    void pedals();
    void seat(float side);
    void door(float side);
    void shell();
    void bulkhead();
    void roof();

    // The dash as a surface: where its front lip runs, and the way back to the glass.
    float cluster(float x) const { return x>d.cab.wheelHub.x?smooth((-.100f-x)/.050f):smooth((x-d.cab.wheelHub.x+.205f)/.030f); }
    float middle(float x) const { return smooth((.158f-std::fabs(x))/.026f); }
    float tail(float x) const { return sq(saturate((std::fabs(x)-.655f)/.085f)); }
    float lipZ(float x) const { return .648f+.030f*sq(x/.74f)+std::max(.115f*cluster(x),.080f*middle(x))+.090f*tail(x); }
    float lipY(float x) const { return .802f-.006f*sq(x/.74f)-.006f*tail(x); }
};

// ---- the two big dials and what is round them ----------------------------------------------
void Room::instruments() {
    const Pen p(at(d.cab.wheelHub.x,.7015f,.742f),Quat::rotX(.28f));
    // One closed ring: outside, the rolled lip towards the driver, and the lining inside.
    auto outline=[&](float u,float grow,float depth,float drop=0) {
        const float a=TWO_PI*u,s=std::sin(a),k=std::cos(a);
        const float x=(.163f+grow)*powSign(k,.52f);
        const float hump=.013f*sq(std::sin(PI*std::min(1.f,std::fabs(x)/.136f)))-.004f;
        const float y=s>0?(.104f+grow+hump)*powSign(s,.52f):(.086f+grow)*powSign(s,.52f);
        return p.at(x,y-drop,depth);
    };
    auto reach=[&](float u){return lerpf(.012f,.060f,smooth(.55f+.62f*std::sin(TWO_PI*u)));};
    const Vec3 heart=p.at(0,0,-.05f);
    skin(c,96,9,true,nero,[&](float u,float v) {
        return outline(u,.013f-.010f*v*v,reach(u)-.300f*v,.030f*v*v);
    },[&](float,float v){return p.at(0,0,-.3f*v);});
    skin(c,96,7,true,nero,[&](float u,float v) {
        const float t=PI*v;
        return outline(u,.0065f+.0065f*std::cos(t),reach(u)+.0072f*std::sin(t));
    },[&](float u,float){return outline(u,.0065f,reach(u)-.004f);});
    skin(c,96,4,true,sky,[&](float u,float v){return outline(u,0,lerpf(reach(u),-.006f,v));},
         [&](float u,float v){return outline(u,.05f,lerpf(reach(u),-.006f,v));});
    skin(c,96,3,true,frameBlack,[&](float u,float v){const Vec3 q=outline(u,0,-.004f);
        return lerp(q,p.at(0,.004f,-.004f),v);},[&](float,float){return p.at(0,0,-.3f);});
    sew(c,96,thread,[&](float t){return outline(.5f*t,.0142f,reach(.5f*t)-.010f,.0004f);},
        [&](float t){return normalize(outline(.5f*t,.03f,0)-heart);});

    const float limit=carSpec(d.kind).engine.redlineRpm;
    const float sweep=2.36f;
    for(int i=0;i<2;++i) {
        const Pen k=p.move(i?.0675f:-.0675f,.0060f);
        const float r=.0565f;
        // A tube with a satin rim, a step and a black face.
        skin(c,64,5,true,gloss,[&](float u,float v) {
            const float a=TWO_PI*u,q=r+.0055f-.0035f*v;
            return k.at(q*std::cos(a),q*std::sin(a),.013f-.013f*v);
        },[&](float u,float){const float a=TWO_PI*u;return k.at(.09f*std::cos(a),.09f*std::sin(a),.007f);});
        skin(c,64,1,true,frameBlack,[&](float u,float v){const float a=TWO_PI*u;
            return k.at((r+.0075f)*std::cos(a),(r+.0075f)*std::sin(a),.013f-.018f*v);},[&](float,float){return k.o;});
        ring(k.at(0,0,.013f),k,r+.0060f,.0026f,satin,metal,72);
        disc(glow,k.o,k.n,r+.002f,face,64);
        sweepArc(k.at(0,0,.0006f),k.n,k.y,k.x,.0335f,-sweep,sweep,48,.0004f,.0006f,slate,glow);
        auto way=[&](float a){return k.x*std::sin(a)+k.y*std::cos(a);};
        const Vec3 top=k.at(0,0,.0010f);
        // Nine steps on both: 0..360 km/h and 0..9000 a minute.
        for(int j=0;j<=36;++j) {
            const float t=j/36.f,a=sweep*(2*t-1);
            const bool big=j%4==0,half=j%2==0;
            const Vec3 ink=i && t*9000>=limit-1?hot:white;
            stroke(glow,k.n,top+way(a)*.0545f,top+way(a)*(big?.0465f:half?.0490f:.0510f),big?.0021f:.0011f,ink);
            if(big) number(glow,Pen(top+way(a)*.0395f,k.q),i?j/4:j*10,i?.0088f:.0072f,ink);
        }
        if(i) sweepArc(top,k.n,k.y,k.x,.0532f,sweep*(2*limit/9000-1),sweep,14,.0004f,.0014f,hot,glow);
        lcdLegend(glow,k.at(i?-.0092f:-.0094f,.0205f,.0010f),k.q,i?"RPM":"KM/H",i?1.35f:1.15f,lit);
        hand(k.move(0,0,.0040f),i?CabinLive::Reads::Rpm:CabinLive::Reads::Kmh,0,i?9000.f:360.f,sweep,-sweep,.0500f,.0030f);
        m.dial[i]=k.at(0,0,.004f);
        skin(c,28,4,true,gloss,[&](float u,float v){const float a=TWO_PI*u,q=.0082f*std::cos(v*1.45f);
            return k.at(q*std::cos(a),q*std::sin(a),.0045f+.0038f*std::sin(v*1.45f));},[&](float,float){return k.o;});
        // Fuel under the speed, the coolant under the revs.
        const Pen s=k.move(0,-.0350f);
        sweepArc(s.at(0,0,.0010f),s.n,s.y,s.x,.0150f,-1.05f,1.05f,14,.0004f,.0007f,white,glow);
        for(int j=0;j<=4;++j) {
            const float a=lerpf(-1.05f,1.05f,j/4.f);
            const Vec3 o=s.x*std::sin(a)+s.y*std::cos(a);
            stroke(glow,s.n,s.at(0,0,.0011f)+o*.0172f,s.at(0,0,.0011f)+o*.0135f,.0011f,(i?j==4:j==0)?hot:white);
        }
        hand(s,i?CabinLive::Reads::Coolant:CabinLive::Reads::Fuel,i?50.f:0.f,i?130.f:1.f,1.05f,-1.05f,.0135f,.0019f);
        disc(c,s.at(0,0,.0036f),s.n,.0027f,gloss,14);
        // A pump and a thermometer.
        const Pen w=s.move(0,-.0085f,.0010f);
        auto bit=[&](float x0,float y0,float x1,float y1){stroke(glow,w.n,w.at(x0*.001f,y0*.001f),w.at(x1*.001f,y1*.001f),.0011f,lit);};
        if(i) { bit(0,-2.6f,0,3.2f);bit(0,2.4f,1.8f,2.4f);bit(0,.6f,1.8f,.6f);bit(-3,-2.6f,3,-2.6f); }
        else { bit(-2,-2.8f,-2,2.8f);bit(.8f,-2.8f,.8f,2.8f);bit(-2,2.6f,.9f,2.6f);bit(-2,.4f,.9f,.4f);bit(-2.8f,-2.6f,1.6f,-2.6f);bit(1,.4f,2.6f,-1.4f);bit(2.6f,-1.4f,2.6f,1.8f); }
    }
    // The gear and the clock in a small window below, the lamps above it between the tubes.
    const Pen w=p.move(0,-.0530f,.0015f);
    pad(c,w.at(0,0,-.002f),{.0250f,.0165f,.0035f},.003f,gloss,w.q);
    pad(glow,w.at(0,0,.0012f),{.0222f,.0138f,.0008f},.0006f,{.030f,.013f,.004f},w.q);
    CabinLive::Text gear;
    gear.at=w.at(0,.0028f,.0026f);gear.rot=w.q;gear.writes=CabinLive::Writes::Gear;gear.size=.300f;gear.tint=lit;
    live.texts.push_back(gear);
    CabinLive::Text left;
    left.at=w.at(-.0035f,-.0096f,.0026f);left.rot=w.q;left.writes=CabinLive::Writes::Range;left.size=.095f;left.pitch=.0042f;left.tint=lit*.8f;left.far_=true;
    live.texts.push_back(left);
    lcdLegend(glow,w.at(.0058f,-.0078f,.0024f),w.q,"KM",1.06f,lit*.7f);
    m.readout=gear.at;
    const CabinLive::Tells tells[]={CabinLive::Tells::Lights,CabinLive::Tells::Brake,CabinLive::Tells::Abs,CabinLive::Tells::Traction};
    pad(c,p.at(0,.0560f,-.0015f),{.0130f,.0130f,.0030f},.0025f,gloss,p.q);
    for(int i=0;i<4;++i) {
        CabinLive::Lamp lamp;
        lamp.at=p.at(i%2?.0060f:-.0060f,i<2?.0620f:.0500f,.0022f);lamp.rot=p.q;lamp.tells=tells[i];lamp.size=.17f;
        live.lamps.push_back(lamp);
    }
}

// ---- the dash from door to door ------------------------------------------------------------
void Room::dash() {
    const Mesh& screen=m.glass[GlassWindscreen];
    constexpr int N=100;
    Vec3 foot[N+1];
    float half=0;
    for(const auto& v:screen.verts) half=std::max(half,v.pos.x);
    for(int i=0;i<=N;++i) {
        const float t=2.f*i/N-1;
        foot[i]=paneFoot(screen,t*half*.965f,true)-Vec3(0,.008f,.012f);
    }
    auto glassAt=[&](float u){const float t=saturate(u)*N;const int i=std::min(int(t),N-1);return lerp(foot[i],foot[i+1],t-i);};
    auto X0=[](float u){return .740f*(2*u-1);};
    // The top: from the lip back to the glass, a little fuller in the middle.
    auto top=[&](float u,float v) {
        const Vec3 a=at(X0(u),lipY(X0(u)),lipZ(X0(u))),b=glassAt(u);
        Vec3 q=lerp(a,b,v);
        q.y=lerpf(a.y,b.y,smooth(v))+.022f*std::sin(PI*std::pow(v,.72f));
        return q;
    };
    patch(c,N,15,Y,nero,top);
    // The lip rolls over, and under it the second colour starts in a shadow gap.
    const float r=.027f;
    auto roll=[&](float u,float v) {
        const float a=2.45f*v;
        return top(u,0)+Vec3(0,r*(std::cos(a)-1),-r*std::sin(a));
    };
    skin(c,N,9,false,nero,roll,[&](float u,float){return top(u,0)-Y*r;});
    auto face0=[&](float u,float v) {
        const float x=X0(u);
        const float y=lerpf(lipY(x)-.047f,.612f,v);
        return at(x,y,lipZ(x)+.012f-.030f*std::sin(PI*std::min(1.f,v*.92f+.10f))+.045f*v*v);
    };
    auto band=[&](float u,float v) {
        const float a=std::fabs(std::fabs(X0(u))-.650f),b=std::fabs(v-.42f);
        return face0(u,v)+Z*(.050f*smooth((.049f-a)/.022f)*smooth((.262f-b)/.110f));
    };
    skin(c,N,1,false,gloss,[&](float u,float v){return lerp(roll(u,1),band(u,0)+Z*.004f,v);},[&](float u,float){return top(u,0)+Z;});
    skin(c,N,16,false,ochre,band,[&](float u,float v){return band(u,v)+Z;});
    // Knee roll and the dark underside back to the toe board.
    auto knee=[&](float u,float v) {
        const Vec3 q=band(u,1);
        const float a=PI*.62f*v;
        return q+Vec3(0,-.030f*std::sin(a)-.004f*v,-.004f*std::sin(a*1.4f)+.036f*(1-std::cos(a)));
    };
    skin(c,N,8,false,nero,knee,[&](float u,float){return band(u,1)+Vec3(0,.02f,.06f);});
    patch(c,N,3,-Y,frameBlack,[&](float u,float v){return lerp(knee(u,1),at(X0(u)*.94f,.560f,1.075f),v);});
    for(float s:{-1.f,1.f}) {
        // Seams from the pods back to the glass, and the corner between dash, door and pillar.
        sew(c,64,thread,[&](float t){return top(.5f+s*lerpf(.108f,.150f,t),.10f+.76f*t)+Y*.0004f;},[&](float){return Y;});
        sew(c,64,thread,[&](float t){return top(.5f+s*lerpf(.386f,.400f,t),.06f+.80f*t)+Y*.0004f;},[&](float){return Y;});
        patch(c,14,6,Y,nero,[&](float a,float v) {
            const Vec3 q=top(s<0?0.f:1.f,lerpf(.22f,1.f,a)),b(s*lerpf(.782f,.838f,smooth(a*1.5f)),at(0,lerpf(.846f,.858f,a),0).y,q.z+.02f*a);
            return lerp(q,b,v)-Y*(.012f*std::sin(PI*v));
        });
        // The ends, next to the doors.
        const float u=s<0?0.f:1.f;
        patch(c,10,1,X*s,nero,[&](float a,float v){return lerp(roll(u,a),top(u,0)+Vec3(0,-.012f,.012f),v);});
        patch(c,8,1,X*s,ochre,[&](float a,float v){const Vec3 q=band(u,a);return lerp(q,Vec3(q.x,q.y,1.02f),v);});
        patch(c,10,1,X*s,nero,[&](float a,float v){const Vec3 q=top(u,a);return lerp(q,Vec3(q.x,at(0,.735f,0).y,q.z),v);});
    }
    // Thread: along the lip and round the lower edge of the band.
    auto line=[&](float a,float b,int n,auto path,Vec3 out,Vec3 col) {
        sew(c,n,col,[&](float t){return path(lerpf(a,b,t));},[&](float){return out;});
    };
    const float gaps[][2]={{.030f,.108f},{.612f,.970f}};
    for(const auto& s:gaps) {
        const int n=int((s[1]-s[0])*1.476f/.0072f);
        if(n<4) continue;
        line(s[0],s[1],n,[&](float u){return roll(u,.10f);},normalize(Vec3(0,1,-.3f)),thread);
        line(s[0],s[1],n,[&](float u){return band(u,.915f)-Z*.0004f;},normalize(Vec3(0,-.25f,-1)),dullThread);
    }
    // Defroster slots along the glass, one each side of the middle.
    for(float s:{-1.f,1.f}) {
        auto slot=[&](float u,float v){return top(.5f+s*(.045f+.300f*u),.885f+.045f*v)+Y*.0016f;};
        patch(c,40,2,Y,frameBlack,slot);
        for(int i=0;i<38;++i) hose(c,1,6,.0011f,slate,[&](float t){return slot((i+.5f)/38,.1f+.8f*t)+Y*.0012f;},false);
    }
    // The passenger's bag lid: a fine joint in the leather of the top.
    auto lid=[&](float t) {
        const float a=TWO_PI*t,x=.372f+.176f*powSign(std::cos(a),.30f),v=.205f+.130f*powSign(std::sin(a),.30f);
        return top(.5f+x/1.480f,v)+Y*.0007f;
    };
    hose(c,150,5,.0013f,gloss,lid,false);
    // Glove box: a lid that stands proud of the band, a joint round it and a satin latch.
    auto box=[&](float x,float v,float out){Vec3 q=face0(.5f+x/1.480f,v);q.z-=out;return q;};
    skin(c,40,12,false,ochre,[&](float u,float v) {
        const float a=2*u-1,b=2*v-1,edge=std::pow(1-std::pow(std::fabs(a),14.f),.4f)*std::pow(1-std::pow(std::fabs(b),9.f),.4f);
        return box(.392f+.188f*a,.545f+.330f*b,.0085f*edge-.0015f);
    },[&](float u,float v){return box(.392f+.188f*(2*u-1),v,-1.f);});
    hose(c,150,5,.0016f,gloss,[&](float t){const float a=TWO_PI*t;
        return box(.392f+.1895f*powSign(std::cos(a),.16f),.545f+.336f*powSign(std::sin(a),.20f),.0002f);},false);
    sew(c,54,dullThread,[&](float t){return box(.392f+.170f*(2*t-1),.275f,.0082f);},[&](float){return normalize(Vec3(0,.25f,-1));});
    const Pen latch(box(.392f,.40f,.0082f),Quat::rotX(-.06f));
    pad(c,latch.at(0,0,.001f),{.030f,.0095f,.004f},.0035f,frameBlack,latch.q);
    pad(c,latch.at(0,.0015f,.0045f),{.0265f,.0058f,.0035f},.003f,satin,latch.q);
    // Outer vents, turned a little to the people.
    for(float s:{-1.f,1.f}) vent(Pen(box(s*.650f,.42f,.0125f),Quat::rotY(.16f*s)*Quat::rotX(.05f)),.0470f,.0360f);
    // Lights and the bonnet release to the left of the wheel.
    const Pen sw(box(-.560f,.80f,.003f),Quat::rotX(-.20f));
    for(int i=-1;i<=1;++i) {
        pad(c,sw.at(.026f*i,0,.0015f),{.0110f,.0100f,.0045f},.003f,frameBlack,sw.q);
        pad(c,sw.at(.026f*i,.0005f,.0060f),{.0085f,.0075f,.0020f},.0015f,slate,sw.q*Quat::rotX(.10f));
        stroke(glow,sw.n,sw.at(.026f*i-.003f,.0015f,.0086f),sw.at(.026f*i+.003f,.0015f,.0086f),.0013f,i?lit*.7f:hot*.6f);
    }
    // The cowl: what is between the dash and the glass, and below it down to the toe board.
    patch(c,N,1,-Z,frameBlack,[&](float u,float v){const Vec3 q=glassAt(u);return Vec3(q.x,lerpf(q.y,at(0,.72f,0).y,v),q.z);});
}

// ---- the middle: three dials, vents, radio, toggles, air --------------------------------------
void Room::stack() {
    const Pen p(at(0,.700f,.640f),Quat::rotX(.36f));
    // The body is one leather block that runs out into the tunnel at the foot.
    const float foot=-.215f,crown=.112f;
    auto hull=[&](float u,float v) { // v from the foot up
        const float hw=lerpf(.1290f,.1330f,smooth(v*1.4f)),front=.004f+.010f*smooth((.10f-v)*8);
        const float a=PI*(1-u);
        return p.at(hw*powSign(std::cos(a),.24f),lerpf(foot,crown,v),-.105f+(.105f+front)*std::pow(std::fabs(std::sin(a)),.24f));
    };
    skin(c,44,14,false,nero,hull,[&](float,float v){return p.at(0,lerpf(foot,crown,v),-.10f);});
    for(float s:{-1.f,1.f}) sew(c,46,thread,[&](float t){return p.at(s*.1245f,lerpf(-.175f,.088f,t),.0052f);},[&](float){return p.n;});
    // On top of it a pod of its own for the three dials, with a wave for each of them.
    const Pen pod=p.move(0,.1430f);
    auto outline=[&](float u,float grow,float depth,float drop=0) {
        const float a=TWO_PI*u,s=std::sin(a),x=(.1180f+grow)*powSign(std::cos(a),.42f);
        const float wave=.0075f*sq(std::cos(PI*std::min(std::fabs(x),.092f)/.0735f));
        return pod.at(x,(s>0?.0375f+grow+wave:.0370f+grow)*powSign(s,.42f)-drop,depth);
    };
    auto reach=[&](float u){return lerpf(.018f,.040f,smooth(.55f+.62f*std::sin(TWO_PI*u)));};
    skin(c,88,9,true,nero,[&](float u,float v){
        const float a=HALF_PI*v,deep=reach(u)-.200f*std::sin(a);
        return lerp(pod.at(0,-.055f,deep),outline(u,.0115f,deep),.08f+.92f*std::pow(std::max(0.f,std::cos(a)),.8f));},
         [&](float,float v){return pod.at(0,-.04f,-.20f*std::sin(HALF_PI*v)*.9f);});
    skin(c,88,7,true,nero,[&](float u,float v){const float t=PI*v;
        return outline(u,.00575f+.00575f*std::cos(t),reach(u)+.0062f*std::sin(t));},[&](float u,float){return outline(u,.00575f,reach(u)-.004f);});
    skin(c,88,3,true,sky,[&](float u,float v){return outline(u,0,lerpf(reach(u),.008f,v));},
         [&](float u,float v){return outline(u,.05f,lerpf(reach(u),.008f,v));});
    skin(c,88,2,true,frameBlack,[&](float u,float v){return lerp(outline(u,0,.010f),pod.at(0,0,.010f),v);},[&](float,float){return pod.at(0,0,-.2f);});
    sew(c,56,thread,[&](float t){return outline(.02f+.46f*t,.0132f,reach(.02f+.46f*t)-.008f);},[&](float t){return normalize(pod.y+pod.n*.2f);});
    // Dials: oil pressure, oil temperature, volts.
    const char* names[]={"BAR","OIL","V"};
    for(int i=0;i<3;++i) {
        const Pen k(pod.at(.0735f*(i-1),.0010f,.0175f),p.q);
        smallDial(k,.0275f,10,i==0?-3:i==1?9:-2,names[i],1.25f);
        if(i==0) hand(k,CabinLive::Reads::Rpm,-900,9000,1.95f,-1.95f,.0235f,.0024f);
        if(i==1) hand(k,CabinLive::Reads::Coolant,40,150,1.95f,-1.95f,.0235f,.0024f);
        if(i==2) hand(k,CabinLive::Reads::Brake,0,1,-.62f,-.34f,.0235f,.0024f); // sags a little under the stop lamps
    }
    // The plate that carries the rest: brushed, with a fine edge.
    auto plate=[&](float y,float hy,Vec3 col) {
        pad(c,p.at(0,y,.0030f),{.1165f,hy,.0055f},.0045f,satin,p.q);
        pad(c,p.at(0,y,.0050f),{.1145f,hy-.002f,.0050f},.004f,col,p.q);
    };
    for(float s:{-1.f,1.f}) vent(Pen(p.at(s*.0580f,.0545f,.0095f),p.q),.0490f,.0310f);
    // Radio: a window with the time, two milled knobs, keys and the slot.
    plate(-.0170f,.0290f,gloss);
    const Pen rd=p.move(0,-.0170f,.0100f);
    pad(glow,rd.at(0,.0075f,.0003f),{.0600f,.0135f,.0006f},.0004f,{.034f,.014f,.004f},rd.q);
    CabinLive::Text clock;
    clock.at=rd.at(-.0320f,.0075f,.0016f);clock.rot=rd.q;clock.writes=CabinLive::Writes::Clock;clock.size=.30f;clock.pitch=.0112f;clock.tint=lit;
    live.texts.push_back(clock);
    for(float y:{.0045f,.0105f}) stroke(glow,rd.n,rd.at(-.0328f,y,.0014f),rd.at(-.0312f,y,.0014f),.0016f,lit);
    lcdLegend(glow,rd.at(.0060f,.0132f,.0014f),rd.q,"FM  RADIO",1.30f,lit*.75f);
    for(int i=0;i<13;++i) stroke(glow,rd.n,rd.at(.0062f+.0038f*i,-.0025f,.0014f),
        rd.at(.0062f+.0038f*i,-.0010f+.0040f*std::fabs(std::sin(i*1.7f)),.0014f),.0022f,lit*.55f);
    for(float s:{-1.f,1.f}) {
        const Pen k=rd.move(s*.0885f,.0010f);
        skin(c,48,4,true,steel,[&](float u,float v) {
            const float a=TWO_PI*u,q=(.0150f-.0012f*v*v)*(1+.028f*(v<.9f?std::cos(24*a):0));
            return k.at(q*std::cos(a),q*std::sin(a),.0150f*v);
        },[&](float,float v){return k.at(0,0,.015f*v-.004f);});
        disc(c,k.at(0,0,.0150f),k.n,.0138f,satin,36);
        disc(c,k.at(0,0,.0153f),k.n,.0100f,gloss,32);
        stroke(glow,k.n,k.at(0,.0050f,.0160f),k.at(0,.0092f,.0160f),.0015f,white);
        ring(k.at(0,0,.0006f),k,.0180f,.0012f,slate,c,36);
    }
    for(int i=0;i<6;++i) {
        const Pen k=rd.move(-.0500f+.0200f*i,-.0175f);
        pad(c,k.at(0,0,.0010f),{.0086f,.0052f,.0022f},.0015f,slate,k.q);
        number(glow,k.move(0,0,.0036f),i+1,.0062f,white*.75f);
    }
    pad(c,rd.at(0,.0252f,.0002f),{.0560f,.0014f,.0010f},.0006f,frameBlack,rd.q);
    // Seven toggles between guard hoops.
    plate(-.0690f,.0175f,slate);
    const Pen tg=p.move(0,-.0690f,.0100f);
    for(int i=-3;i<=3;++i) {
        const Pen k=tg.move(.0302f*i,0);
        pad(c,k.at(0,0,.0004f),{.0105f,.0118f,.0014f},.0010f,gloss,k.q);
        const bool down=i==1;
        const Quat tilt=k.q*Quat::rotX(down?-.42f:.42f);
        const Vec3 up=rotate(tilt,Y),out=rotate(tilt,-Z);
        // A flat paddle that widens to its tip.
        auto bat=[&](float u,float v){const float a=TWO_PI*u,w=lerpf(.0028f,.0058f,v),h=lerpf(.0030f,.0019f,v);
            return k.at(0,down?.003f:-.003f,.001f)+k.x*(w*powSign(std::cos(a),.6f))+up*(h*powSign(std::sin(a),.6f))+out*(.0155f*v);};
        skin(c,16,5,true,steel,bat,[&](float,float v){return k.at(0,down?.003f:-.003f,.001f)+out*(.0155f*v);});
        skin(c,16,2,true,steel,[&](float u,float v){return lerp(bat(u,1),k.at(0,down?.003f:-.003f,.001f)+out*(.0155f+.0012f*v),v*.98f);},
             [&](float,float){return k.o;});
        stroke(glow,k.n,k.at(-.0030f,down?.0088f:-.0088f,.0022f),k.at(.0030f,down?.0088f:-.0088f,.0022f),.0014f,i==0?hot:lit*.8f);
        if(i<3) hose(c,12,8,.0014f,satin,[&](float t){const float a=PI*t;
            return k.at(.0151f,.0125f*std::cos(a),.0105f*std::sin(a));},false);
    }
    // Air: two dials with a window between them.
    plate(-.1200f,.0270f,gloss);
    const Pen ac=p.move(0,-.1200f,.0100f);
    for(float s:{-1.f,1.f}) {
        const Pen k=ac.move(s*.0800f,0);
        for(int i=0;i<=10;++i) {
            const float a=lerpf(-2.2f,2.2f,i/10.f);
            const Vec3 o=k.x*std::sin(a)+k.y*std::cos(a);
            stroke(glow,k.n,k.at(0,0,.0008f)+o*.0208f,k.at(0,0,.0008f)+o*.0236f,.0013f,
                   s<0?lerp(Vec3(.10f,.42f,1.f),Vec3(1.f,.10f,.03f),i/10.f):white*.75f);
        }
        skin(c,48,5,true,frameBlack,[&](float u,float v) {
            const float a=TWO_PI*u,q=.0180f-.0022f*v;
            return k.at(q*std::cos(a),q*std::sin(a),.0130f*v);
        },[&](float,float v){return k.at(0,0,.013f*v-.006f);});
        ring(k.at(0,0,.0128f),k,.0150f,.0013f,steel,c,40);
        disc(c,k.at(0,0,.0132f),k.n,.0146f,slate,36);
        pad(c,k.at(0,0,.0150f),{.0032f,.0138f,.0046f},.0022f,satin,k.q*Quat::rotZ(s*.55f));
        const Quat z=k.q*Quat::rotZ(s*.55f);
        stroke(glow,k.n,k.at(0,0,.0200f)+rotate(z,Y)*.0060f,k.at(0,0,.0200f)+rotate(z,Y)*.0115f,.0014f,white);
    }
    pad(glow,ac.at(0,.0085f,.0003f),{.0420f,.0095f,.0006f},.0004f,{.034f,.014f,.004f},ac.q);
    number(glow,ac.move(-.0240f,.0085f,.0014f),21,.0110f,lit);
    number(glow,ac.move(.0240f,.0085f,.0014f),21,.0110f,lit);
    // The fan between the two temperatures.
    for(int i=0;i<4;++i) { const float a=HALF_PI*i+.35f;
        stroke(glow,ac.n,ac.at(.0012f*std::cos(a),.0085f+.0012f*std::sin(a),.0014f),ac.at(.0062f*std::cos(a+.35f),.0085f+.0062f*std::sin(a+.35f),.0014f),.0022f,lit*.8f); }
    for(int i=-2;i<=2;++i) {
        const Pen k=ac.move(.0168f*i,-.0140f);
        pad(c,k.at(0,0,.0010f),{.0074f,.0060f,.0022f},.0015f,slate,k.q);
        stroke(glow,k.n,k.at(-.0024f,0,.0036f),k.at(.0024f,0,.0036f),.0013f,i==2?hot*.8f:white*.7f);
    }
    // Ash tray under a leather lid.
    puff(c,Pen(p.at(0,-.1715f,.0085f),p.q),{.0980f,.0165f,.0085f},.30f,ochre,60,10);
    sew(c,24,dullThread,[&](float t){return p.at(lerpf(-.088f,.088f,t),-.1600f,.0170f);},[&](float){return p.n;});
    pad(c,p.at(0,-.1755f,.0165f),{.0150f,.0030f,.0030f},.0020f,satin,p.q);
}

// ---- tunnel, hand brake, arm rest --------------------------------------------------------------
void Room::tunnel() {
    // Height and half width from the stack back to the bulkhead.
    const float h[]={.545f,.512f,.488f,.478f,.474f,.471f,.468f,.466f,.466f,.466f,.466f};
    auto high=[&](float z){return along(h,(.610f-z)/.975f);};
    auto wide=[&](float z){return lerpf(.1210f,.1280f,smooth((z-.35f)*5));};
    auto hull=[&](float u,float v) {
        const float z=lerpf(.610f,-.366f,v),a=PI*(1-u),y0=.150f,s=std::fabs(std::sin(a));
        return at((wide(z)+.018f*sq(1-s))*powSign(std::cos(a),.22f),y0+(high(z)-y0)*std::pow(s,.22f),z);
    };
    // Under the dash it runs on to the toe board, in carpet.
    skin(c,30,8,false,carpet,[&](float u,float v) {
        const float a=PI*(1-u),s=std::fabs(std::sin(a)),z=lerpf(.640f,1.040f,v),top=lerpf(.555f,.640f,v);
        return at(.1230f*powSign(std::cos(a),.24f),.150f+(top-.150f)*std::pow(s,.24f),z);
    },[&](float,float v){return at(0,.30f,lerpf(.640f,1.040f,v));});
    auto core=[&](float,float v){return at(0,.30f,lerpf(.610f,-.366f,v));};
    skin(c,24,44,false,nero,[&](float u,float v){return hull(.30f+.40f*u,v);},core);
    for(int s=0;s<2;++s) {
        skin(c,16,44,false,ochre,[&](float u,float v){return hull(s?1-.30f*u:.30f*u,v);},core);
        const float k=s?1.f:-1.f;
        // Piping where the two leathers meet, and the thread beside it.
        hose(c,60,8,.0022f,nero,[&](float t){return hull(s?.700f:.300f,.03f+.94f*t);},false);
        sew(c,110,thread,[&](float t){const float z=lerpf(.520f,-.050f,t);return at(k*(wide(z)-.021f),high(z)-.0002f,z);},[&](float){return Y;});
        sew(c,90,dullThread,[&](float t){const Vec3 q=hull(s?.835f:.165f,.02f+.94f*t);return q+X*(k*.0004f);},[&](float){return X*k;});
    }
    gate();
    // The hand brake lies beside the driver, a leather grip on a satin arm.
    const Vec3 root=at(-.0620f,.4700f,.020f),tip=at(-.0600f,.5380f,.205f);
    const Vec3 dir=normalize(tip-root);
    pad(c,at(-.0615f,.4680f,.060f),{.0220f,.0060f,.078f},.005f,frameBlack);
    pad(c,at(-.0615f,.4735f,.060f),{.0165f,.0030f,.070f},.0025f,gloss);
    for(int i=0;i<5;++i) { // the gathered boot
        const float t=i/5.f;
        const Vec3 q=root+dir*(.004f+.050f*t);
        skin(c,24,6,true,nero,[&](float u,float v) {
            const float a=TWO_PI*u,b=PI*(v-.5f),r=lerpf(.0185f,.0125f,t)+.0042f*std::cos(b);
            return q+X*(r*std::cos(a))+cross(dir,X)*(r*std::sin(a))+dir*(.0062f*std::sin(b));
        },[&](float,float){return q;});
    }
    hose(c,10,16,.0088f,satin,[&](float t){return root+dir*(.030f+.050f*t);});
    skin(c,24,18,true,neroHole,[&](float u,float v) {
        const float a=TWO_PI*u,r=lerpf(.0118f,.0142f,smooth(v))+.0008f*std::cos(v*TWO_PI*5);
        return root+dir*(.066f+.112f*v)+X*(r*std::cos(a))+cross(dir,X)*(r*1.12f*std::sin(a));
    },[&](float,float v){return root+dir*(.066f+.112f*v);});
    sew(c,18,thread,[&](float t){return root+dir*(.070f+.102f*t)-cross(dir,X)*.0162f;},[&](float){return -cross(dir,X);});
    addCyl(c,root+dir*.176f,root+dir*.183f,.0148f,satin,28);
    disc(c,root+dir*.183f,dir,.0148f,satin,28);
    addCyl(c,root+dir*.183f,root+dir*.194f,.0072f,steel,20);
    disc(c,root+dir*.194f,dir,.0072f,steel,20);
    // To its right: four rocker switches and a ring for the mirrors.
    const Pen sw(at(.0490f,.4680f,.140f),Quat::rotX(HALF_PI));
    pad(c,sw.at(0,-.020f,.0005f),{.0250f,.0700f,.0040f},.0035f,satin,sw.q);
    pad(c,sw.at(0,-.020f,.0020f),{.0232f,.0682f,.0036f},.0030f,gloss,sw.q);
    for(int i=0;i<4;++i) {
        const Pen k=sw.move(i%2?.0112f:-.0112f,.0020f-.0270f*(i/2)+.0270f,.0052f);
        pad(c,k.at(0,0,.0010f),{.0094f,.0116f,.0032f},.0022f,slate,k.q*Quat::rotX(i%2?.09f:-.09f));
        stroke(glow,k.n,k.at(-.003f,.0050f,.0056f),k.at(.003f,.0050f,.0056f),.0013f,lit*.7f);
    }
    const Pen mr=sw.move(0,-.0560f,.0056f);
    ring(mr.at(0,0,.0012f),mr,.0165f,.0016f,satin,c,36);
    skin(c,32,5,true,frameBlack,[&](float u,float v){const float a=TWO_PI*u,q=.0140f*std::cos(HALF_PI*v*.97f);
        return mr.at(q*std::cos(a),q*std::sin(a),.0062f*std::sin(HALF_PI*v));},[&](float,float){return mr.at(0,0,-.01f);});
    // Arm rest: a full leather lid over the box between the seats.
    const Pen rest(at(0,.4830f,-.200f),Quat::rotX(HALF_PI));
    puff(c,rest,{.1010f,.1420f,.0300f},.34f,nero,72,16);
    for(float s:{-1.f,1.f}) sew(c,36,thread,[&](float t){return rest.at(s*.0760f,lerpf(-.122f,.122f,t),.0291f);},[&](float){return Y;});
    pad(c,at(0,.4820f,-.0540f),{.0220f,.0075f,.0060f},.0045f,satin);
}

void Room::gate() {
    // Four ways: reverse far left and forward, then 1-2, 3-4 and 5-6. The plate is cut out of
    // webs with round ends, so the shaft of the lever really stands in a slot.
    const Vec3 o=at(-.0060f,.4850f,.3350f);
    const float dx=.0215f,dz=.0290f,slot=.0062f,thick=.0022f;
    const float end=dz+slot+.0110f,edge=1.5f*dx+slot+.0110f;
    pad(c,o-Y*.0060f,{edge+.0085f,.0075f,end+.0085f},.006f,nero);
    puff(c,Pen(o-Y*.0105f,Quat::rotX(HALF_PI)),{edge+.0200f,end+.0200f,.0095f},.24f,nero,72,8);
    pad(c,o-Y*.0008f,{edge-.001f,.0030f,end-.001f},.001f,face);
    auto bar=[&](float x0,float x1,float z0,float z1) {
        addBox(c,o+Vec3(.5f*(x0+x1),thick*.5f+.0014f,.5f*(z0+z1)),{.5f*(x1-x0),thick*.5f+.0006f,.5f*(z1-z0)},flat,steel);
    };
    auto cap=[&](float x,float z,float r){addCyl(c,o+Vec3(x,.0008f,z),o+Vec3(x,.0008f+thick+.0012f,z),r,steel,20);disc(c,o+Vec3(x,.0020f+thick,z),Y,r,steel,20);};
    for(float s:{-1.f,1.f}) {
        bar(-edge+.006f,edge-.006f,s>0?dz+slot:-end,s>0?end:-dz-slot);
        bar(s>0?1.5f*dx+slot:-edge,s>0?edge:-1.5f*dx-slot,-end+.006f,end-.006f);
        for(float k:{-1.f,1.f}) cap(s*(edge-.006f),k*(end-.006f),.006f);
        const float web=.5f*dx-slot;
        for(int i=-1;i<=1;++i) {
            bar(i*dx-web,i*dx+web,s>0?slot+web:-dz-slot-.001f,s>0?dz+slot+.001f:-slot-web);
            cap(i*dx,s*(slot+web),web);
        }
    }
    bar(-1.5f*dx-slot-.001f,-1.5f*dx+slot,-dz-slot-.001f,-slot-.0005f); // nothing behind reverse
    for(float s:{-1.f,1.f}) for(float k:{-1.f,1.f}) {
        const Vec3 q=o+Vec3(s*(edge-.0062f),.0021f+thick,k*(end-.0062f));
        disc(c,q,Y,.0032f,frameBlack,14);
        disc(c,q+Y*.0002f,Y,.0019f,satin,6);
    }
    Mesh& s=m.lever;
    addCyl(s,-Y*.0120f,Y*.0860f,.0050f,steel,20);
    skin(s,24,5,true,satin,[&](float u,float v){const float a=TWO_PI*u,r=lerpf(.0078f,.0098f,v);
        return Vec3(r*std::cos(a),.0820f+.0140f*v,r*std::sin(a));},[&](float,float v){return Y*(.082f+.014f*v);});
    const Vec3 ball=Y*.1160f;
    skin(s,40,22,true,steel,[&](float u,float v){const float a=TWO_PI*u,b=PI*(v-.5f)*.985f;
        return ball+Vec3(.0245f*std::cos(b)*std::cos(a),.0225f*std::sin(b),.0245f*std::cos(b)*std::sin(a));},[&](float,float){return ball;});
    const Pen k(ball+normalize(Vec3(0,1,-.62f))*.0227f,Quat::rotX(1.016f));
    disc(s,k.at(0,0,.0006f),k.n,.0118f,gloss,32);
    ring(k.at(0,0,.0005f),k,.0120f,.0009f,satin,s,36);
    for(int i=-1;i<=1;++i) stroke(s,k.n,k.at(.0044f*i,-.0052f,.0010f),k.at(.0044f*i,.0052f,.0010f),.0012f,white);
    stroke(s,k.n,k.at(-.0080f,0,.0010f),k.at(.0046f,0,.0010f),.0012f,white);
    stroke(s,k.n,k.at(-.0080f,-.0004f,.0010f),k.at(-.0080f,.0050f,.0010f),.0012f,white);

    live.leverAt=o;
    live.leverSlot[0]=Vec3(-1.5f*dx,0,dz);
    live.leverSlot[1]=Vec3(.5f*dx,0,0);
    for(int gear=1;gear<=10;++gear) {
        const int way=std::min(gear,6); // the box of the game has a seventh: the lever stays in sixth
        live.leverSlot[gear+1]=Vec3(((way-1)/2-.5f)*dx,0,way%2?dz:-dz);
    }
}

// ---- the wheel, in its own frame: +X to the driver's left, +Z towards him ---------------------
void Room::wheel(Mesh& w,float R) {
    auto dir=[](float a){return X*std::sin(a)+Y*std::cos(a);};
    auto rim=[&](float a,float t,float grow) {
        const float s=std::sin(a),k=std::cos(a);
        const float grip=bell(k*2.6f),thumb=bell((k-.52f)*6.5f)*std::fabs(s);
        const float fat=.0136f+.0013f*grip;
        const float in=std::max(0.f,-std::cos(t));      // the side of the hub
        const float r=R-.0150f+(fat+grow)*std::cos(t)-.0040f*thumb*in;
        return dir(a)*r+Z*((fat*1.10f+grow+.0020f*thumb)*std::sin(t));
    };
    // Smooth leather above and below, pierced leather where the hands are.
    const float cuts[]={-1.13f,1.13f,2.06f,TWO_PI-2.06f,TWO_PI-1.13f};
    for(int i=0;i<4;++i) {
        const float a0=cuts[i],a1=cuts[i+1];
        skin(w,20,std::max(12,int((a1-a0)*20)),true,i%2?neroHole:nero,
             [&](float u,float v){return rim(lerpf(a0,a1,v),TWO_PI*u,0);},[&](float,float v){return dir(lerpf(a0,a1,v))*(R-.015f);});
        hose(w,24,6,.0011f,gloss,[&](float t){return rim(a0,TWO_PI*t,.0001f);},false);
    }
    // Crossed thread on the inner side, towards the driver.
    for(int i=0;i<132;++i) {
        const float a=TWO_PI*i/132,b=a+.026f;
        const Vec3 n=normalize(Z*.8f-dir(a)*.6f);
        stroke(w,n,rim(a,2.42f,.0008f),rim(b,2.64f,.0008f),.0011f,thread);
        stroke(w,n,rim(a,2.64f,.0008f),rim(b,2.42f,.0008f),.0011f,thread);
    }
    // A full round pad with a groove round it.
    auto dome=[&](float u,float v) {
        const float a=TWO_PI*u,r=.0590f*std::sin(HALF_PI*std::min(1.f,v*1.15f));
        const float q=r/.0590f;
        return dir(a)*r+Z*(v<.87f?.0235f-.0150f*std::pow(q,3.4f)-.0014f*bell((r-.0420f)/.0022f):lerpf(.0085f,-.0300f,(v-.87f)/.13f));
    };
    skin(w,52,30,true,nero,dome,[&](float,float){return -Z*.03f;});
    disc(w,Z*.0222f,Z,.0040f,nero,20);
    sew(w,64,thread,[&](float t){const float r=.0480f;return dir(TWO_PI*t)*r+Z*(.0235f-.0150f*std::pow(r/.059f,3.4f)+.0002f);},[&](float){return Z;});
    // Its own sign: a bolt of lightning in a ring.
    addCyl(w,Z*.0200f,Z*.0252f,.0190f,satin,48);
    sweepArc(Z*.0252f,Z,X,Y,.0180f,0,TWO_PI,48,.0014f,.0014f,steel,w);
    disc(w,Z*.0256f,Z,.0172f,gloss,48);
    const Vec3 bolt[]={{-.0035f,.0125f,.0262f},{.0052f,-.0005f,.0262f},{-.0010f,.0005f,.0262f},{.0032f,-.0125f,.0262f}};
    stroke(w,Z,bolt[0],bolt[1],.0042f,thread);
    stroke(w,Z,bolt[1]+X*.0010f,bolt[2]-X*.0030f,.0034f,thread);
    stroke(w,Z,bolt[2]-X*.0022f,bolt[3],.0036f,thread);
    // Three ways to the rim: two arms a little below the middle and a split one downwards.
    auto spoke=[&](float a,float inner,float outer,float waist,float skew) {
        const Vec3 o=dir(a),s=cross(o,Z);
        auto mid=[&](float v){return o*lerpf(.0500f,R-.0170f,v)+s*(skew*(1-v)*(1-v))+Z*lerpf(.0060f,-.0010f,smooth(v));};
        auto half=[&](float v){return v<.5f?lerpf(inner,waist,smooth(2*v)):lerpf(waist,outer,smooth(2*v-1));};
        skin(w,28,16,true,nero,[&](float u,float v) {
            const float t=TWO_PI*u;
            return mid(v)+s*(half(v)*powSign(std::cos(t),.55f))+Z*(.0072f*powSign(std::sin(t),.7f));
        },[&](float,float v){return mid(v);});
        skin(w,14,16,false,satin,[&](float u,float v) {
            const float t=2*u-1,q=lerpf(.27f,.86f,v),e=std::pow(1-std::pow(std::fabs(2*v-1),8.f),.3f);
            return mid(q)+s*(t*(half(q)-.0070f)*(.35f+.65f*e))+Z*(.0064f+.0024f*std::sqrt(std::max(0.f,1-t*t*t*t))*e);
        },[&](float u,float v){return mid(v)+s*((2*u-1)*.6f*half(v))-Z;});
    };
    spoke(1.655f,.0270f,.0230f,.0155f,0);
    spoke(-1.655f,.0270f,.0230f,.0155f,0);
    spoke(PI-.225f,.0140f,.0130f,.0092f,.0040f);
    spoke(PI+.225f,.0140f,.0130f,.0092f,-.0040f);
}

void Room::column() {
    const Vec3 hub=d.cab.wheelHub,axis=rotate(d.cab.wheelRot,Z),up=rotate(d.cab.wheelRot,Y);
    // A shroud in two shells, wider towards the dash.
    auto hull=[&](float u,float v) {
        const float a=TWO_PI*u,w=lerpf(.0430f,.0560f,smooth(v)),h=lerpf(.0360f,.0490f,smooth(v));
        return hub-axis*lerpf(.036f,.270f,v)-up*(.006f+.012f*v)+X*(w*powSign(std::cos(a),.60f))+up*(h*powSign(std::sin(a),.60f));
    };
    auto core=[&](float,float v){return hub-axis*lerpf(.036f,.270f,v)-up*(.006f+.012f*v);};
    skin(c,48,12,true,frameBlack,hull,core);
    skin(c,48,2,true,frameBlack,[&](float u,float v){return lerp(hull(u,0),core(0,0)+axis*.003f*v,v*.9f);},[&](float,float){return core(0,1);});
    for(int s=0;s<2;++s) hose(c,20,5,.0012f,gloss,[&](float t){return hull(s?.5f:0.f,.02f+.9f*t);},false);
    // Stalks with flat ends.
    for(float s:{-1.f,1.f}) {
        const Vec3 a=hub-axis*.085f+X*(s*.036f)+up*.006f,b=a+X*(s*.112f)+up*.012f+axis*.018f;
        auto way=[&](float t){return lerp(a,b,t)+axis*(.010f*std::sin(PI*t));};
        skin(c,16,14,true,frameBlack,[&](float u,float v) {
            const float t=TWO_PI*u,w=lerpf(.0052f,.0098f,smooth(v*1.3f-.2f)),h=lerpf(.0052f,.0040f,v);
            return way(v)+up*(w*std::cos(t))+axis*(h*std::sin(t));
        },[&](float,float v){return way(v);});
        puff(c,Pen(way(1),d.cab.wheelRot),{.0050f,.0098f,.0042f},.8f,frameBlack,18,8);
        for(int i=0;i<3;++i) stroke(glow,axis,way(.70f+.07f*i)+axis*.0050f-up*.004f,way(.70f+.07f*i)+axis*.0050f+up*.004f,.0011f,white*.7f);
    }
    // The key in its lock on the right of the column.
    const Vec3 lock=hub-axis*.150f+X*.0545f-up*.012f;
    addCyl(c,lock-X*.010f,lock+X*.012f,.0135f,satin,28);
    disc(c,lock+X*.012f,X,.0135f,satin,28);
    disc(c,lock+X*.0123f,X,.0092f,gloss,24);
    pad(c,lock+X*.022f,{.0100f,.0100f,.0022f},.0018f,frameBlack);
    addCyl(c,lock+X*.012f,lock+X*.016f,.0030f,steel,10);
}

void Room::pedals() {
    const Quat rake=Quat::rotX(.34f);
    const Vec3 at3[]={d.cab.pedalBrake-X*.106f,d.cab.pedalBrake,d.cab.pedalGas};
    for(int i=0;i<3;++i) {
        const float hx=i==2?.0240f:.0310f,hy=i==2?.0620f:.0370f;
        const Pen p(at3[i]+Vec3(0,i==2?.066f:.076f,.026f),rake);
        // Drilled alloy plates with rubber dots on a bent steel arm.
        const Vec3 root=p.at(0,.215f,-.125f);
        hose(c,14,10,.0080f,frameBlack,[&](float t){return lerp(p.at(0,-.004f,-.009f),root,t)-p.n*(.030f*std::sin(PI*t));});
        pad(c,p.at(0,0,-.002f),{hx-.003f,hy-.003f,.0045f},.003f,frameBlack,p.q);
        pad(c,p.at(0,0,.0020f),{hx,hy,.0032f},.0028f,satin,p.q);
        const int rows=i==2?5:3,cols=2;
        for(int r=0;r<rows;++r) for(int k=0;k<cols;++k) {
            const Vec3 q=p.at((k-.5f)*hx*.95f,(r-.5f*(rows-1))*hy*(i==2?.36f:.56f),.0053f);
            disc(c,q,p.n,.0056f,gloss,16);
            sweepArc(q,p.n,p.x,p.y,.0060f,0,TWO_PI,16,.0010f,.0010f,frameBlack,c);
        }
    }
    // Rest for the left foot.
    const Pen r(at(d.cab.pedalBrake.x-.1950f+.004f,.250f,.835f),Quat::rotX(.62f));
    pad(c,r.o,{.0340f,.0900f,.0060f},.005f,satin,r.q);
    for(int i=-3;i<=3;++i) pad(c,r.at(0,.0235f*i,.0070f),{.0290f,.0052f,.0030f},.0022f,frameBlack,r.q);
}

// ---- seats ----------------------------------------------------------------------------------
void Room::seat(float side) {
    const Vec3 hip(std::fabs(d.cab.hip.x)*side,d.cab.hip.y,d.cab.hip.z);
    // Half of the cross section from the middle outwards: share of the half width, of the height
    // of the bolster and of the depth of the side wall.
    static const float sx[]={0,.30f,.545f,.625f,.735f,.850f,.945f,1.f,.992f,.950f};
    static const float sb[]={0,0,.010f,.180f,.720f,1.f,.840f,.380f,0,0};
    static const float sd[]={0,0,0,0,0,0,.030f,.170f,.560f,1.f};
    constexpr float seam=2.f/9;
    auto smoothAt=[](const float* p,float t) {
        t=saturate(t)*9;
        const int i=std::min(int(t),8);
        const float f=t-i,a=p[std::max(i-1,0)],b=p[i],k=p[i+1],e=p[std::min(i+2,9)];
        return .5f*(2*b+(k-a)*f+(2*a-5*b+4*k-e)*f*f+(3*b-a-3*k+e)*f*f*f);
    };
    // One half of the seat: a profile in the middle plane, given as (0, up, forward) from the hip.
    auto piece=[&](auto spine,auto width,auto bolster,auto depth,int pleats,int rows,bool back) {
        const Vec3 wall=back?normalize(Vec3(0,-.22f,-1)):-Y;
        const float last=back?.80f:1.f;
        auto normal=[&](float v) {
            const Vec3 t=normalizeSafe(spine(std::min(1.f,v+.01f))-spine(std::max(0.f,v-.01f)),Y);
            return Vec3(0,-t.z,t.y);
        };
        auto skinAt=[&](float t,float v,float s,float lift) { // t 0 middle .. 1 outer foot of the wall
            return hip+spine(v)+X*(s*width(v)*smoothAt(sx,t))
                  +normal(v)*(bolster(v)*smoothAt(sb,t)+lift)+wall*(depth(v)*smoothAt(sd,t));
        };
        const float wide=sx[2];
        // Insert: long pleats, round between the seams.
        auto pleat=[&](float u,float v) {
            const float f=u*pleats-std::floor(std::min(u*pleats,pleats-.001f));
            const float ends=smooth(v*16)*smooth((1-v)*16);
            return .0085f*ends*std::pow(std::max(0.f,1-std::pow(std::fabs(2*f-1),3.f)),.6f);
        };
        auto insert=[&](float u,float v) {
            const float x=2*u-1;
            const float at=v*last;
            return hip+spine(at)+X*(x*wide*width(at))+normal(at)*(pleat(u,v)+.0030f);
        };
        skin(c,pleats*6,rows-4,false,ochreHole,insert,[&](float,float v){return hip+spine(v*last)-normal(v*last)*.5f;});
        if(back) {
            auto yoke=[&](float u,float v){const float at=lerpf(last,1.f,v);
                return hip+spine(at)+X*((2*u-1)*wide*width(at))+normal(at)*(.0030f+.0050f*arch(v)*(1-sq(sq(2*u-1))));};
            skin(c,14,12,false,nero,yoke,[&](float,float v){const float at=lerpf(last,1.f,v);return hip+spine(at)-normal(at)*.5f;});
            hose(c,16,7,.0026f,ochre,[&](float t){return yoke(t,0)+normal(last)*.0010f;},false);
            sew(c,26,thread,[&](float t){return yoke(.05f+.90f*t,.085f)+normal(last)*.0003f;},[&](float){return normal(last);});
        }
        for(int i=1;i<pleats;++i) sew(c,rows*2,dullThread,[&](float t){return insert(float(i)/pleats,.07f+.86f*t);},
                                      [&](float t){return normal((.07f+.86f*t)*last);},.0015f);
        for(float s:{-1.f,1.f}) {
            skin(c,21,rows,false,nero,[&](float u,float v){return skinAt(lerpf(seam,1.f,u),v,s,0);},
                 [&](float,float v){return hip+spine(v)+X*(s*width(v)*.80f)-normal(v)*.022f;});
            // Piping on the edge of the insert and a double seam on the bolster.
            // On the back it ends where the insert does, sunk under the piping across.
            hose(c,rows,7,.0026f,ochre,[&](float t){return skinAt(seam,back?lerpf(.13f,last+.004f,t):.78f*t,s,.0022f-(back?.0050f*smooth((t-.96f)/.04f):0.f));},false);
            for(float k:{.505f,.560f}) sew(c,rows*3,thread,[&](float t){return skinAt(k,.02f+.94f*t,s,.0003f);},
                [&](float t){const float v=.02f+.94f*t;return normalizeSafe(skinAt(k,v,s,.01f)-skinAt(k*.8f,v,s,-.05f),Y);});
        }
        return skinAt;
    };
    static const Vec3 low[]={{0,-.190f,.372f},{0,-.130f,.392f},{0,-.078f,.382f},{0,-.046f,.340f},{0,-.037f,.265f},
        {0,-.046f,.165f},{0,-.060f,.065f},{0,-.068f,-.025f},{0,-.060f,-.100f},{0,-.040f,-.165f}};
    static const Vec3 high[]={{0,-.098f,-.040f},{0,-.040f,-.072f},{0,.040f,-.092f},{0,.140f,-.102f},{0,.250f,-.116f},
        {0,.360f,-.139f},{0,.450f,-.162f},{0,.512f,-.179f},{0,.548f,-.202f},{0,.556f,-.236f}};
    static const float lowW[]={.206f,.216f,.224f,.230f,.234f,.234f,.232f,.228f,.222f,.214f};
    static const float highW[]={.206f,.212f,.220f,.228f,.234f,.236f,.228f,.206f,.180f,.160f};
    static const float lowB[]={.006f,.020f,.034f,.046f,.054f,.060f,.066f,.070f,.066f,.050f};
    static const float highB[]={.030f,.058f,.078f,.090f,.096f,.090f,.066f,.036f,.012f,.002f};
    auto cushion=piece([&](float v){return through(low,v);},[&](float v){return along(lowW,v);},[&](float v){return along(lowB,v);},
          [](float v){return lerpf(.040f,.105f,smooth(v*2.6f));},6,34,false);
    auto rest=piece([&](float v){return through(high,v);},[&](float v){return along(highW,v);},[&](float v){return along(highB,v);},
          [](float v){return lerpf(.080f,.030f,smooth((v-.70f)*3.3f));},6,40,true);
    // The hard shell behind the back and the plinth under the cushion.
    skin(c,24,30,false,frameBlack,[&](float u,float v) {
        const Vec3 a=rest(1,v,-1,0),b=rest(1,v,1,0);
        return lerp(a,b,u)-Z*(.022f*std::sin(PI*u));
    },[&](float,float v){return rest(0,v,1,.1f);});
    skin(c,24,6,false,frameBlack,[&](float u,float v){return lerp(cushion(1,v*.98f,-1,0),cushion(1,v*.98f,1,0),u);},
         [&](float,float v){return cushion(0,v,1,.1f);});
    skin(c,44,6,true,frameBlack,[&](float u,float v) {
        const float a=TWO_PI*u,q=lerpf(1.f,.93f,v);
        return hip+Vec3(.205f*q*powSign(std::cos(a),.30f),lerpf(-.125f,-.215f,v),.105f+.232f*q*powSign(std::sin(a),.30f));
    },[&](float,float){return hip+Vec3(0,-.17f,.10f);});
    for(float s:{-1.f,1.f}) pad(c,hip+Vec3(s*.150f,-.2120f,.120f),{.0140f,.0080f,.275f},.004f,satin);
    // Switches of the motors on the outer side.
    const float out=side;
    pad(c,hip+Vec3(out*.2080f,-.150f,.160f),{.0060f,.0220f,.070f},.005f,gloss);
    pad(c,hip+Vec3(out*.2160f,-.146f,.178f),{.0060f,.0070f,.030f},.004f,satin);
    pad(c,hip+Vec3(out*.2160f,-.146f,.118f),{.0060f,.0160f,.0075f},.004f,satin);
    // Head rest on three struts: the holes are between them.
    const Pen h(hip+Vec3(0,.6530f,-.2120f),Quat::rotY(PI)*Quat::rotX(.12f));
    puff(c,h,{.1230f,.0760f,.0520f},.46f,nero,48,16);
    puff(c,h.move(0,0,.0320f),{.0660f,.0560f,.0275f},.44f,ochreHole,44,12);
    hose(c,64,7,.0024f,ochre,[&](float t){const float a=TWO_PI*t;
        const float x=.0665f*powSign(std::cos(a),.44f),y=.0565f*powSign(std::sin(a),.44f);
        return h.at(x,y,puffFace({.1230f,.0760f,.0520f},.46f,x,y)+.0005f);},false);
    sew(c,56,thread,[&](float t){const float a=TWO_PI*t;
        const float x=.0775f*powSign(std::cos(a),.44f),y=.0635f*powSign(std::sin(a),.44f);
        return h.at(x,y,puffFace({.1230f,.0760f,.0520f},.46f,x,y)-.0002f);},[&](float){return h.n;});
    for(int i=-1;i<=1;++i) {
        const Vec3 a=hip+Vec3(i*.0900f,.5000f,-.2060f),b=h.at(-i*.0860f,-.0400f,.0080f);
        const float w=i?.0240f:.0110f;
        skin(c,20,10,true,nero,[&](float u,float v) {
            const float t=TWO_PI*u,q=w*(1+.55f*sq(2*v-1));
            return lerp(a,b,v)+X*(q*powSign(std::cos(t),.7f))+Z*(.0200f*powSign(std::sin(t),.7f));
        },[&](float,float v){return lerp(a,b,v);});
    }
    // Buckle by the tunnel.
    const Vec3 clip=hip+Vec3(-side*.2300f,-.020f,-.030f);
    hose(c,8,8,.0060f,frameBlack,[&](float t){return clip+Vec3(0,-.120f*(1-t),-.020f*(1-t));});
    pad(c,clip+Y*.018f,{.0095f,.0290f,.0170f},.005f,frameBlack);
    pad(c,clip+Y*.0475f,{.0060f,.0020f,.0125f},.0015f,hot*.55f);
}

// ---- doors ------------------------------------------------------------------------------------
void Room::door(float side) {
    Mesh& p=m.panel[side<0?PanelDoorL:PanelDoorR];
    const Mesh& pane=m.glass[side<0?GlassSideL:GlassSideR];
    const size_t first=p.verts.size();
    const Vec3 in=X*-side;
    const float z0=-.128f,z1=1.030f;
    constexpr int N=44;
    Vec3 sill[N+1];
    for(int i=0;i<=N;++i) sill[i]=paneFoot(pane,lerpf(z0,z1,float(i)/N),false);
    auto edge=[&](float u){const float t=saturate(u)*N;const int i=std::min(int(t),N-1);const Vec3 q=lerp(sill[i],sill[i+1],t-i);
        // By the lock the skin of the door leans in over the glass: the card stays under it.
        return Vec3(std::fabs(q.x),q.y-g-.015f*(1-smooth((q.z-z0)/.42f)),q.z);};
    // Profile from the foot of the glass down, (inwards from the outer skin, height): the upper
    // roll follows the glass, the rest is level.
    auto card=[&](float u,float a,float x,float y,float lift=0) { // a: share of the height of the sill
        const Vec3 e=edge(u);
        return Vec3(side*(x-lift),g+y+a*(e.y-.875f),lerpf(z0,z1,u));
    };
    auto roll=[&](float u,float v) {
        const Vec3 e=edge(u);
        const float x0=e.x-.006f;
        // Flat ledge, then a quarter turn and a half down to the shadow gap.
        if(v<.34f) return Vec3(side*lerpf(x0,.7760f,v/.34f),g+e.y+.004f+.003f*std::sin(v/.34f*PI),e.z);
        const float t=(v-.34f)/.66f*2.30f;
        return Vec3(side*(.7760f-.0270f*std::sin(t)),g+e.y+.004f-.0420f*(1-std::cos(t)),e.z);
    };
    auto body=[&](float,float){return Vec3(side*.86f,g+.6f,.45f);};
    skin(p,N,16,false,nero,roll,[&](float u,float){const Vec3 e=edge(u);return Vec3(side*.79f,g+e.y-.045f,e.z);});
    // The big ochre field, a little hollow, then the black foot.
    auto low=[](float u){return .470f+.120f*smooth((u-.12f)*1.15f);};
    auto field=[&](float u,float v) {
        // A crease that climbs towards the nose; below it the leather stands out.
        const float y=lerpf(.816f,low(u),v),crease=.655f+.075f*u;
        return card(u,1-v,.7645f+.0040f*arch(v)-.0085f*smooth((crease-y)/.016f+.5f),y);
    };
    skin(p,N,1,false,gloss,[&](float u,float v){return lerp(roll(u,1),field(u,0)+X*(side*.004f),v);},body);
    skin(p,N,26,false,ochre,field,body);
    sew(p,120,dullThread,[&](float t){const float u=.01f+.98f*t;return field(u,(.816f-.655f-.075f*u-.011f)/(.816f-low(u)))+in*.0005f;},[&](float){return in;});
    auto lower=[&](float u,float v) {
        const float k=v*1.02f;
        return card(u,0,.7600f-.0140f*std::sin(PI*std::min(1.f,k*.9f+.08f))+.035f*sq(sq(v)),lerpf(low(u)-.003f,.300f,v));
    };
    skin(p,N,10,false,nero,lower,body);
    hose(p,N,7,.0030f,nero,[&](float t){return field(t,1)-X*(side*.0010f);},false);
    sew(p,130,thread,[&](float t){return roll(t,.62f);},[&](float){return normalize(in+Y*.4f);});
    for(float v:{.110f,.950f}) sew(p,120,dullThread,[&](float t){return field(.01f+.98f*t,v)+in*.0004f;},[&](float){return in;});
    // Edges of the card back to the outer skin, and the bare inside of the door behind it.
    for(float u:{0.f,1.f}) {
        const Vec3 out=Z*(2*u-1);
        // At the front the wing draws in above y .75, at the lock the skin of the door does.
        auto wing=[&](float x,float y){return side*std::max(std::fabs(x),u>.5f?std::min(.885f,.845f-.8f*(y-g-.800f)):std::min(.892f,hullX(y-g)));};
        patch(p,16,2,out,frameBlack,[&](float a,float v){const Vec3 q=roll(u,.34f+.66f*a);return lerp(q,Vec3(wing(q.x,q.y),q.y,q.z),v);});
        patch(p,14,2,out,frameBlack,[&](float a,float v){const Vec3 q=field(u,a);return lerp(q,Vec3(wing(q.x,q.y),q.y,q.z),v);});
        patch(p,10,2,out,frameBlack,[&](float a,float v){const Vec3 q=lower(u,a);return lerp(q,Vec3(wing(q.x,q.y),q.y,q.z),v);});
    }
    patch(p,1,1,-Y,frameBlack,[&](float u,float v){return lerp(lower(u,1),Vec3(side*.8900f,g+.300f,lerpf(z0,z1,u)),v);});

    // Arm rest: grows out of the field and rises forward into the pull.
    auto arm=[&](float u,float v) {
        const float a=TWO_PI*u,t=.5f-.5f*std::cos(PI*v),z=lerpf(-.060f,.535f,t);
        const float y=.5700f+.105f*smooth((t-.55f)*2.3f);
        const float e=std::pow(std::max(0.f,1-std::pow(std::fabs(2*t-1),7.f)),.5f),reach=.062f*e*lerpf(1.f,.62f,smooth((t-.6f)*2.6f));
        return Vec3(side*(.7700f-(reach+.004f)*std::max(0.f,.5f+.5f*powSign(std::cos(a),.62f))),
                    g+y+(.0340f-.008f*t)*(.35f+.65f*e)*powSign(std::sin(a),.70f),z);
    };
    skin(p,36,46,true,nero,arm,[&](float,float v){return Vec3(side*.752f,g+.570f+.105f*smooth((.5f-.5f*std::cos(PI*v)-.55f)*2.3f),lerpf(-.060f,.535f,.5f-.5f*std::cos(PI*v)));});
    sew(p,74,thread,[&](float t){return arm(.115f,.06f+.88f*t);},[&](float){return normalize(in*.7f+Y);});
    // The pull: a satin bow in front of the arm rest.
    auto bow=[&](float t){return Vec3(side*(.7580f-.0520f*std::pow(arch(t),.55f)),g+lerpf(.6320f,.7400f,t),lerpf(.330f,.560f,t));};
    hose(p,30,14,.0085f,satin,bow);
    for(float t:{0.f,1.f}) {
        const Vec3 q=bow(t);
        addCyl(p,Vec3(side*.7700f,q.y,q.z),Vec3(side*.7540f,q.y,q.z),.0150f,frameBlack,24);
        disc(p,Vec3(side*.7540f,q.y,q.z),in,.0150f,frameBlack,24);
    }
    // Opener in its dish.
    const Vec3 dish=Vec3(side*.7610f,g+.7480f,.300f);
    skin(p,44,5,true,frameBlack,[&](float u,float v){const float a=TWO_PI*u;
        return dish+Vec3(side*(.0075f*v*v),.0235f*(1-.35f*v)*powSign(std::sin(a),.5f),.0620f*(1-.22f*v)*powSign(std::cos(a),.5f))+in*.0065f;},
        [&](float,float){return dish-in*(-.10f);});
    patch(p,1,1,in,gloss,[&](float u,float v){return dish+in*.0012f+Vec3(0,(v-.5f)*.036f,(u-.5f)*.112f);});
    hose(p,60,7,.0024f,satin,[&](float t){const float a=TWO_PI*t;return dish+in*.0068f+Vec3(0,.0240f*powSign(std::sin(a),.5f),.0625f*powSign(std::cos(a),.5f));},false);
    skin(p,20,10,true,satin,[&](float u,float v){const float a=TWO_PI*u;
        return dish+in*(.0065f+.0060f*v)+Vec3(0,.0085f*std::cos(a),lerpf(-.046f,.040f,v))+in*(.0034f*std::sin(a));},
        [&](float,float v){return dish+in*(.0065f+.0060f*v)+Z*lerpf(-.046f,.040f,v);});
    disc(p,dish+in*.0125f+Z*.040f,Z,.0060f,satin,16);
    // Speaker: a mesh of rings of holes in a satin ring.
    const Vec3 sp=Vec3(side*.7470f,g+.3860f,.470f);
    addCyl(p,sp-in*.020f,sp+in*.0030f,.0660f,frameBlack,48);
    disc(p,sp+in*.0030f,in,.0660f,frameBlack,48);
    sweepArc(sp+in*.0030f,in,Y,Z,.0655f,0,TWO_PI,56,.0032f,.0032f,satin,p);
    for(int r=1;r<=6;++r) for(int i=0;i<6*r;++i) {
        const float a=TWO_PI*i/(6*r);
        disc(p,sp+in*.0036f+Y*(.0094f*r*std::cos(a))+Z*(.0094f*r*std::sin(a)),in,.0032f,gloss,7);
    }
    // Pocket with a gathered edge under the arm rest.
    auto pouch=[&](float t,float y,float full) { // stands out of the foot of the card, whatever shape that has here
        const float z=.130f+.215f*t,u=(z-z0)/(z1-z0),top=low(u)-.003f;
        const float e=std::pow(std::max(0.f,1-sq(sq(t))),.6f);
        const Vec3 q=lower(u,(top-y)/(top-.300f));
        return Vec3(q.x-side*(.0300f*e*full-.0030f),q.y,z);
    };
    skin(p,30,8,false,nero,[&](float u,float v) {
        return pouch(2*u-1,lerpf(.4300f,.3250f,v),std::sin(PI*(.17f+.83f*v)));
    },body);
    hose(p,30,7,.0032f,ochre,[&](float t){return pouch(1.96f*t-.98f,.4300f,std::sin(PI*.17f))-X*(side*.0010f);},false);
    // Red reflector on the edge that opens towards the traffic.
    pad(p,Vec3(side*.8200f,g+.4200f,z0-.0015f),{.0220f,.0110f,.0020f},.0015f,Vec3(.29f,.008f,.019f));
    // finishCabin does not see the doors: the colours get their materials here.
    for(size_t i=first;i<p.verts.size();++i) {
        const Vec3 k=p.verts[i].col;
        auto is=[&](Vec3 a){return lengthSq(k-a)<1e-9f;};
        if(is(Vec3(.29f,.008f,.019f))) continue;
        const Cover mat=is(satin)||is(steel)?Cover::Brushed:is(gloss)?Cover::Lacquer:is(frameBlack)||is(slate)?Cover::Polymer:
                        is(thread)||is(dullThread)||is(carpet)?Cover::Cloth:is(ochreHole)?Cover::Perforated:Cover::Hide;
        p.verts[i].uv[0]=-float(mat);
    }
}

// ---- floor, sills, toe board, quarters -----------------------------------------------------------
void Room::shell() {
    const float floor=.160f;
    patch(c,24,30,Y,carpet,[&](float u,float v){return at(.690f*(2*u-1),floor,lerpf(-.372f,.900f,v));});
    // The toe board curves up, then the bare wall behind the dash.
    auto toe=[&](float u,float v) {
        const float a=smooth(v)*1.12f;
        return at(lerpf(.690f,.735f,smooth(v*3))*(2*u-1),floor+.420f*(1-std::cos(a))*.80f+.10f*v*v,.900f+.180f*std::sin(a)/std::sin(1.12f));
    };
    patch(c,24,14,Y-Z,carpet,toe);
    patch(c,24,3,-Z,frameBlack,[&](float u,float v){const Vec3 q=toe(u,1);return Vec3(q.x,lerpf(q.y,at(0,.800f,0).y,v),q.z);});
    for(float s:{-1.f,1.f}) {
        const Vec3 in=X*-s;
        // Mats with a sewn edge.
        const Pen mat(at(s*.392f,floor+.004f,.560f),Quat::rotX(HALF_PI));
        puff(c,mat,{.205f,.300f,.0075f},.20f,carpet,60,8);
        hose(c,90,6,.0034f,nero,[&](float t){const float a=TWO_PI*t;return mat.at(.2050f*powSign(std::cos(a),.20f),.3000f*powSign(std::sin(a),.20f),.0025f);},false);
        sew(c,150,thread,[&](float t){const float a=TWO_PI*t;return mat.at(.1930f*powSign(std::cos(a),.20f),.2880f*powSign(std::sin(a),.20f),.0072f);},[&](float){return Y;});
        // Sill: carpet up the inner side, a leather roll and a brushed tread.
        auto beam=[&](float u,float v) {
            static const Vec3 w[]={{.660f,.160f,0},{.664f,.215f,0},{.670f,.262f,0},{.684f,.283f,0},{.712f,.288f,0},{.800f,.288f,0},{.885f,.284f,0},{.900f,.262f,0},{.902f,.215f,0}};
            const Vec3 q=through(w,v);
            return at(s*q.x,q.y,lerpf(-.150f,1.075f,u));
        };
        skin(c,20,24,false,nero,beam,[&](float u,float){return at(s*.80f,.18f,lerpf(-.150f,1.075f,u));});
        pad(c,at(s*.850f,.2880f,.330f),{.032f,.0022f,.300f},.0018f,satin);
        pad(c,at(s*.850f,.2895f,.330f),{.026f,.0014f,.292f},.0010f,slate);
        lcdLegend(c,at(s*.850f,.2914f,.330f),Quat::rotX(HALF_PI)*Quat::rotZ(-HALF_PI*s),"SAETTA",3.1f,steel);
        // Kick panel beside the feet.
        patch(c,10,12,in,carpet,[&](float u,float v){return at(s*lerpf(.756f,.675f,u),lerpf(.160f,.800f,v),lerpf(1.000f,1.105f,u));});
        // Behind the door: quarter trim with the belt in it.
        auto quarter=[&](float u,float v) { // u back, v up
            const float y=lerpf(.160f,.8900f,v);
            return at(s*(.7560f+.022f*sq(sq(v))-.050f*u*u),y,lerpf(-.138f,-.372f,u));
        };
        patch(c,14,20,in,nero,quarter);
        patch(c,1,12,Z,nero,[&](float u,float v){const Vec3 q=quarter(0,v);return Vec3(lerpf(q.x,s*hullX(q.y-g),u),q.y,q.z);});
        patch(c,14,3,Y,nero,[&](float u,float v){const Vec3 q=quarter(u,1);return Vec3(lerpf(q.x,s*.8100f,v),q.y+.004f*std::sin(PI*v),q.z);});
        sew(c,34,thread,[&](float t){return quarter(t,.965f)+in*.0005f;},[&](float){return in;});
        // Belt: reel cover below, webbing up to the guide on the pillar, the tongue on it.
        const Vec3 guide=at(s*.6180f,1.0350f,-.250f),reel=at(s*.7150f,.300f,-.225f);
        auto web=[&](float u,float v){return lerp(reel,guide,v)+Vec3(-s*.010f*std::sin(PI*v),0,(u-.5f)*.046f);};
        patch(c,4,24,in,webbing,web);
        patch(c,4,24,-in,webbing,web);
        pad(c,guide+Vec3(-s*.004f,.010f,0),{.0110f,.0190f,.0340f},.007f,frameBlack);
        pad(c,guide+Vec3(-s*.014f,.004f,0),{.0030f,.0060f,.0260f},.0025f,satin);
        pad(c,reel-Y*.010f,{.0200f,.0340f,.0360f},.010f,frameBlack);
        const Vec3 tongue=lerp(reel,guide,.44f)-X*(s*.0130f);
        pad(c,tongue,{.0045f,.0120f,.0285f},.003f,frameBlack);
        pad(c,tongue-Y*.022f,{.0014f,.0170f,.0125f},.0010f,steel);
    }
}

// ---- behind the seats -----------------------------------------------------------------------------
void Room::bulkhead() {
    const float z=-.3260f;   // the deck of the body ends at -.339
    // Quilted leather: full diamonds between crossed seams.
    const float pitch=.0820f;
    constexpr int cells=6,cols=108,row0=19,rows=41;
    const float dx=pitch/cells,dy=dx/.86f;
    const uint32_t base=uint32_t(c.verts.size());
    for(int j=0;j<=rows;++j) for(int i=0;i<=cols;++i) {
        const float x=(i-cols/2)*dx,y=(row0+j)*dy;
        const float a=(x+y*.86f)/pitch,b=(x-y*.86f)/pitch;
        const float h=std::fabs(std::sin(PI*a)*std::sin(PI*b))*smooth((.953f-y)/.022f)*smooth((y-.300f)/.02f);
        SimpleVertex q{};
        q.pos=at(inside(x,y),y,z+.0135f*std::pow(h,.46f));
        q.col=nero;
        c.verts.push_back(q);
    }
    for(int j=0;j<rows;++j) for(int i=0;i<cols;++i) {
        const uint32_t a=base+j*(cols+1)+i,b=a+1,t=a+cols+1,e=t+1;
        if((i-cols/2-(row0+j)+600)%cells==0) {emitTri(c,a,b,e,Z);emitTri(c,a,e,t,Z);}
        else {emitTri(c,a,b,t,Z);emitTri(c,b,e,t,Z);}
    }
    // Runs up behind the foot of the quilt: ended level with it, it let the daylight in.
    patch(c,8,2,Z,nero,[&](float u,float v){return at(.735f*(2*u-1),lerpf(.160f,.325f,v),z-.0025f*v);});
    patch(c,1,1,-Z,frameBlack,[&](float u,float v){return at(.700f*(2*u-1),lerpf(.160f,.930f,v),z-.004f);});
    for(int k=-20;k<=20;++k) for(float s:{-1.f,1.f}) {
        // Only where the seam is on the panel and can be seen: between and above the seats.
        auto seam=[&](float t){const float y=lerpf(.420f,.932f,t);return Vec3(k*pitch-s*y*.86f,y,0);};
        for(int i=0;i<56;++i) {
            const Vec3 a=seam((i+.15f)/56),b=seam((i+.80f)/56);
            const float mid=std::fabs(.5f*(a.x+b.x));
            if(mid>.170f && mid<.560f && a.y<.80f) continue;    // behind the seats
            if(std::fabs(a.x)>std::min(.72f,hullX(a.y+.01f)) || std::fabs(b.x)>std::min(.72f,hullX(b.y+.01f))) continue;
            stroke(c,Z,at(a.x,a.y,z+.0012f),at(b.x,b.y,z+.0012f),.0017f,thread);
        }
    }
    // A rolled ledge above it, back to the glass.
    const Mesh& pane=m.glass[GlassRear];
    float top=-10,back=0,front=-10;
    for(const auto& v:pane.verts) {top=std::max(top,v.pos.y);back=std::min(back,v.pos.z);front=std::max(front,v.pos.z);}
    top-=g;
    const float hole=.310f,foot=1.012f,head=top-.022f;
    auto glassZ=[&](float y){return lerpf(back,front,saturate((y-.983f)/(top-.983f)));};
    auto roofY=[](float x){return 1.2170f-.130f*x*x;};
    auto ledge=[&](float u,float v) {
        const float x=2*u-1,a=v*2;
        auto wide=[&](float y){return hullX(y)*x;};
        if(a<1) {const float t=a*PI*.75f;const float y=.947f+.0165f*(1-std::cos(t))*1.05f;return at(wide(y),y,z+.0165f*std::sin(t));}
        const float t=a-1,s0=PI*.75f;
        const float y0=.947f+.0165f*(1-std::cos(s0))*1.05f;
        const Vec3 a0=at(wide(y0),y0,z+.0165f*std::sin(s0)),a1=at(wide(foot),foot,-.398f),a2=at(wide(foot),foot,glassZ(foot)+.004f+.034f*x*x);
        return t<.6f?lerp(a0,a1,t/.6f):lerp(a1,a2,(t-.6f)/.4f);
    };
    skin(c,40,20,false,nero,ledge,[&](float u,float){return at(.690f*(2*u-1),.955f,z-.03f);});
    sew(c,190,thread,[&](float t){return ledge(.01f+.98f*t,.30f);},[&](float){return normalize(Y+Z);});
    // The lining of the roof ends over the head rests: a padded roll takes it down to the window.
    skin(c,24,10,false,sky,[&](float u,float v) {
        const float x=.525f*(2*u-1),t=smooth(v*1.1f);
        const float curl=std::max(0.f,(v-.72f)/.28f);
        return at(x,1.2120f-.130f*x*x+.007f*t-.006f*std::sin(PI*std::min(1.f,v*1.2f))+.020f*curl*curl,lerpf(-.3270f,-.2280f,std::min(1.f,v*1.15f)));
    },[&](float u,float v){return at(.525f*(2*u-1),1.32f,lerpf(-.330f,-.260f,v));});
    // The window is a hole in a padded wall. Its frame leans as the glass does.
    auto wall=[&](float x,float y){return lerpf(z+.004f,front+.006f,saturate((y-foot)/(head-foot)));};
    for(float s:{-1.f,1.f}) {
        skin(c,18,22,false,nero,[&](float u,float v) {
            const float x=lerpf(hole,.640f-.060f*v-.090f*v*v,u),y=lerpf(.968f,roofY(x),v);
            return at(s*x,y,wall(x,y)+.014f*std::sin(PI*std::min(1.f,u*1.15f))*std::sin(PI*(.12f+.8f*v)));
        },[&](float u,float v){return at(s*lerpf(hole,.6f,u),lerpf(.968f,head,v),-1.f);});
        // Its back, seen through the glass, and a shelf under the quarter window: behind the
        // bulkhead the body is open down to the road.
        patch(c,6,10,-Z,frameBlack,[&](float u,float v) {
            const float x=lerpf(hole,.640f-.060f*v-.090f*v*v,u),y=lerpf(.968f,roofY(x),v);
            return at(s*x,y,wall(x,y)-.010f);
        });
        auto shelf=[&](float u,float v) {
            static const float out[]={.680f,.688f,.716f,.710f,.709f,.732f,.746f,.758f,.780f};
            return at(s*lerpf(.470f,along(out,v),u),.943f,lerpf(-.330f,-.810f,v));
        };
        patch(c,6,16,Y,frameBlack,shelf);
        patch(c,8,2,X*s,frameBlack,[&](float u,float v){return at(s*lerpf(.500f,.476f,u),lerpf(.943f,1.010f,v),lerpf(-.440f,-.810f,u));});
        patch(c,6,16,X*-s,frameBlack,[&](float u,float v){const float y=lerpf(foot-.004f,head+.004f,v);
            return at(s*hole,y,lerpf(wall(hole,y),glassZ(y)+.004f,u));});
        hose(c,20,8,.0050f,nero,[&](float t){const float y=lerpf(foot,head,t);return at(s*hole,y,wall(hole,y)+.001f);},false);
        sew(c,26,thread,[&](float t){const float y=lerpf(foot+.012f,head-.006f,t);return at(s*(hole+.013f),y,wall(hole,y)+.0085f);},[&](float){return Z;});
    }
    patch(c,24,6,Z,nero,[&](float u,float v){const float x=(hole+.01f)*(2*u-1),y=lerpf(head,roofY(x),v);return at(x,y,wall(0,y)+.004f*std::sin(PI*v));});
    patch(c,24,3,-Y,frameBlack,[&](float u,float v){return at((hole+.01f)*(2*u-1),head,lerpf(wall(0,head),glassZ(head)+.004f,v));});
    hose(c,24,8,.0050f,nero,[&](float t){return at(hole*(2*t-1),head,wall(0,head)+.001f);},false);
}

// ---- above --------------------------------------------------------------------------------------
void Room::roof() {
    // Mirror on a stalk from the glass.
    const Vec3 mirror=at(0,1.1270f,.560f);
    const Pen p(mirror,Quat::rotX(.10f)*Quat::rotY(-.16f));
    hose(c,10,12,.0065f,frameBlack,[&](float t){return mirror+Vec3(0,.066f*t,.020f+.050f*t*t);});
    pad(c,mirror+Vec3(0,.072f,.070f),{.0240f,.0080f,.0280f},.007f,frameBlack,Quat::rotX(.42f));
    puff(c,p.move(0,0,-.012f),{.1180f,.0330f,.0200f},.36f,frameBlack,64,12);
    skin(m.shell,48,3,true,Vec3(.39f,.52f,.63f),[&](float u,float v) {
        const float a=TWO_PI*u,r=1-v;
        return p.at(.1090f*r*powSign(std::cos(a),.36f),.0265f*r*powSign(std::sin(a),.36f),.0088f);
    },[&](float,float){return p.at(0,0,-1);});
    // Lamps for reading over the mirror and the two visors.
    pad(c,at(0,1.2160f,.430f),{.0700f,.0110f,.0520f},.008f,frameBlack);
    for(float s:{-1.f,1.f}) {
        pad(c,at(s*.0330f,1.2045f,.436f),{.0240f,.0020f,.0230f},.0016f,Vec3(.42f,.41f,.38f));
        pad(c,at(s*.0330f,1.2050f,.398f),{.0120f,.0030f,.0060f},.0020f,slate);
        const Pen v(at(s*.350f,1.2020f,.545f),Quat::rotX(.17f-HALF_PI));
        puff(c,v,{.1750f,.0740f,.0085f},.22f,sky,64,8);
        hose(c,70,6,.0024f,nero,[&](float t){const float a=TWO_PI*t;return v.at(.1755f*powSign(std::cos(a),.22f),.0745f*powSign(std::sin(a),.22f));},false);
        hose(c,6,8,.0045f,frameBlack,[&](float t){return v.at(s*lerpf(.120f,.185f,t),.0700f,-.002f);});
    }
}
// ---- outside: the air intakes were flat black patches ---------------------------------------------
// A honeycomb of thin bars on a surface z(x,y), cut off where `in` says no.
template<class S,class I,class M> void honey(float x0,float x1,float y0,float y1,float cell,float bar,Vec3 out,S surface,I in,M into) {
    const float row=cell*.8660f,r=cell*.57735f;
    const Vec3 lift=normalize(out)*.0025f;
    for(int j=-1;y0+j*row<y1+row;++j) for(int i=-1;x0+i*cell<x1+cell;++i) {
        const float cx=x0+(i+((j+2)%2)*.5f)*cell,cy=y0+j*row;
        for(int k=0;k<3;++k) { // three sides each, the neighbours draw the others
            const float a=PI*(1.f/6+k/3.f),b=a+PI/3;
            float ax=cx+r*std::cos(a),ay=cy+r*std::sin(a),bx=cx+r*std::cos(b),by=cy+r*std::sin(b);
            if(!in(ax,ay)) {std::swap(ax,bx);std::swap(ay,by);}
            if(!in(ax,ay)) continue;
            if(!in(bx,by)) {
                float lo=0,hi=1;
                for(int n=0;n<8;++n) {const float t=.5f*(lo+hi);(in(lerpf(ax,bx,t),lerpf(ay,by,t))?lo:hi)=t;}
                bx=lerpf(ax,bx,lo);by=lerpf(ay,by,lo);
                if(sq(bx-ax)+sq(by-ay)<sq(.004f)) continue;
            }
            stroke(into(.5f*(ax+bx)),normalize(out),surface(ax,ay)+lift,surface(bx,by)+lift,bar,Vec3(.050f,.053f,.058f));
        }
    }
}
void outside(Design& d) {
    if(!d.close) return;
    auto& m=d.m;
    const float g=d.g;
    Mesh &nose=m.panel[PanelFrontBumper],&tail=m.panel[PanelTrunk],&shell=m.shell;
    const size_t n0=nose.verts.size(),t0=tail.verts.size(),s0=shell.verts.size();
    // The ground of every grille goes black, so that the bars stand out.
    auto deep=[&](Mesh& k,auto where) {
        for(auto& v:k.verts) if(lengthSq(v.col-Vec3(.032f,.036f,.042f))<1e-5f && where(std::fabs(v.pos.x),v.pos.y-g,v.pos.z)) v.col=Vec3(.0045f,.005f,.006f);
    };
    auto front=[](float x,float y){return 2.336f+.180f*(y-.156f)-.349f*(std::fabs(x)-.412f);};
    auto back=[](float x,float y) {
        const float q=x*x;
        if(std::fabs(x)<.470f) return -1.863f+.180f*(y-.583f)+.145f*q;
        return lerpf(-1.811f+.235f*(q-.2304f),-1.788f+.287f*(q-.2323f),(y-.607f)/.178f);
    };
    deep(nose,[&](float x,float y,float z){return x>.34f && x<.81f && y>.14f && y<.44f && std::fabs(z-front(x,y))<.006f;});
    for(Mesh* k:{&tail,&shell}) deep(*k,[&](float x,float y,float z){return x<.79f && y>.57f && y<.82f && z<-1.60f && std::fabs(z-back(x,y))<.012f;});
    // The seal over the rear window lay half inside the edge of the roof and showed in rags.
    {
        auto& idx=shell.idx;
        size_t left=0;
        for(size_t i=0;i<idx.size();i+=3) {
            bool seal=true;
            for(int k=0;k<3;++k) {
                const auto& v=shell.verts[idx[i+k]];
                const float x=std::fabs(v.pos.x);
                const bool rubber=lengthSq(v.col-Vec3(.012f,.016f,.021f))<1e-5f,frame=lengthSq(v.col-Vec3(.032f,.036f,.042f))<1e-5f && x>.20f && x<.60f;
                seal=seal && (rubber||frame) && v.pos.y-g>1.180f && v.pos.z<-.315f && v.pos.z>-.395f;
            }
            if(!seal) for(int k=0;k<3;++k) idx[left++]=idx[i+k];
        }
        idx.resize(left);
    }
    // Nose: a mesh on each side with a blade across it.
    static const float edge[][2]={{.372f,.206f},{.414f,.166f},{.704f,.166f},{.752f,.182f},{.790f,.204f},{.780f,.256f},{.758f,.370f},{.722f,.416f},{.582f,.394f},{.366f,.336f}};
    constexpr int sides=int(sizeof(edge)/sizeof(edge[0]));
    for(float s:{-1.f,1.f}) {
        auto in=[&](float x,float y) {
            x*=s;
            for(int i=0;i<sides;++i) {
                const float* a=edge[i]; const float* b=edge[(i+1)%sides];
                if((b[0]-a[0])*(y-a[1])-(b[1]-a[1])*(x-a[0])<0) return false;
            }
            return true;
        };
        auto at=[&](float x,float y){return Vec3(x,g+y,front(x,y));};
        honey(s>0?.36f:-.80f,s>0?.80f:-.36f,.150f,.430f,.0270f,.0034f,Vec3(s*.33f,-.17f,.94f),at,in,[&](float)->Mesh&{return nose;});
        auto blade=[&](float u,float v) { // round the nose of the blade from above to below
            const float x=lerpf(.372f,.782f,u),a=PI*v,deep=.040f*std::pow(std::max(0.f,1-sq(sq(2*u-1))),.4f)+.004f;
            return Vec3(s*x,g+lerpf(.262f,.286f,u)+.0075f*std::cos(a),front(x,.274f)-.002f+deep*std::pow(arch(v),.6f));
        };
        skin(nose,22,10,false,Vec3(.032f,.036f,.042f),blade,[&](float u,float){const float x=lerpf(.372f,.782f,u);return Vec3(s*x,g+lerpf(.262f,.286f,u),front(x,.274f)-.010f);});
    }
    // Tail: one long mesh between the lamps and one under each of them.
    auto at=[&](float x,float y){return Vec3(x,g+y,back(x,y));};
    honey(-.46f,.46f,.585f,.810f,.0270f,.0034f,Vec3(0,.17f,-1),at,
          [](float x,float y){return y>.594f && y<.797f && std::fabs(x)<lerpf(.426f,.444f,(y-.594f)/.2f);},[&](float)->Mesh&{return tail;});
    for(float s:{-1.f,1.f}) honey(s>0?.48f:-.78f,s>0?.78f:-.48f,.590f,.800f,.0270f,.0034f,Vec3(s*.33f,.17f,-1),at,
          [&](float x,float y){x*=s;return y>.612f+std::max(0.f,(x-.700f)*.25f) && y<.778f && x>.490f && x<lerpf(.742f,.764f,(y-.612f)/.166f);},
          [&](float x)->Mesh&{return std::fabs(x)<.656f?tail:shell;});
    auto finish=[](Mesh& k,size_t from){for(size_t i=from;i<k.verts.size();++i) k.verts[i].uv[0]=-4.f;};
    finish(nose,n0);finish(tail,t0);finish(shell,s0);
}
} // namespace saettaCab

template<> struct OwnCabin<CarKind::Saetta> {
    static constexpr Own kind = Own::Whole;
    static void build(Design& d) {
        using namespace saettaCab;
        Room r(d);
        // One unit hand: a slim blade with a tail, turned about its boss.
        patch(d.m.needle,1,3,-Z,Vec3(1),[](float u,float v) {
            const float y=lerpf(-.20f,1.f,v);
            return Vec3((u-.5f)*lerpf(1.25f,.42f,saturate(y)),y,0);
        });
        r.shell();
        r.bulkhead();
        r.roof();
        r.dash();
        r.stack();
        r.tunnel();
        r.instruments();
        r.wheel(d.m.steering,d.cab.wheelRadius);
        r.column();
        r.pedals();
        for(float s:{-1.f,1.f}) { r.seat(s); r.door(s); }
        auto& covers=d.m.live.covers;
        auto is=[&](Vec3 c,Cover k){covers.push_back({c,int(k)});};
        for(Vec3 c:{nero,ochre}) is(c,Cover::Hide);
        for(Vec3 c:{neroHole,ochreHole}) is(c,Cover::Perforated);
        for(Vec3 c:{thread,dullThread,carpet,webbing}) is(c,Cover::Cloth);
        for(Vec3 c:{satin,steel}) is(c,Cover::Brushed);
        for(Vec3 c:{frameBlack,slate,hot*.55f,white,Vec3(.42f,.41f,.38f)}) is(c,Cover::Polymer);
        for(Vec3 c:{gloss,face}) is(c,Cover::Lacquer);
        is(sky,Cover::Suede);
        d.m.live.tank=80;
    }
    static void body(Design& d) { saettaCab::outside(d); }
};
