// HotHatch: the cabin, after Ford Focus Concept (2010). Model assets/cars/turbo.glb.
//
// The front seats and the rests of the bench come out of the source model
// (tools/vehicles/cabins/turbo.mjs); everything else is drawn here. Body metres, heights
// from the road through P(); the rim and the lever have their own frames.
namespace hothatchCab {
using dialPrint::stroke;
using dialPrint::dialNumber;

// Every tone below that is a material of its own is told to CabinLive::covers in build().
const Vec3 ink(.0035f,.0042f,.0055f), hard(.0190f,.0208f,.0245f), soft(.0310f,.0338f,.0395f);
const Vec3 hide(.034f,.036f,.041f), cloth(.083f,.087f,.096f), yoke(.049f,.052f,.058f), moulding(.021f,.023f,.027f);
const Vec3 gloss(.005f,.009f,.014f), satin(.27f,.30f,.335f), carpet(.0165f,.0175f,.0200f), mat(.0250f,.0265f,.0300f);
const Vec3 headliner(.225f,.232f,.240f), post(.196f,.202f,.210f), thread(.86f,.205f,.022f), webbing(.0265f,.0280f,.0320f);
const Vec3 face(.0050f,.0060f,.0085f), print(.86f,.93f,1.f), dim(.30f,.36f,.43f), ice(.20f,.66f,1.f);
const Vec3 screenBlue(.010f,.052f,.150f), screenDeep(.004f,.016f,.050f), hazard(.74f,.018f,.008f);

float power(float t,float k) { return std::copysign(std::pow(std::fabs(t),k),t); }
float hump(float t) { t=std::fabs(t); return t>=1?0.f:sq(1-t*t*t); }

// A surface whose visible side is du x dv. Loops are closed smoothly.
template<class F> void skin(Mesh& m,int nu,int nv,Vec3 color,F point,bool flip=false) {
    const uint32_t base=uint32_t(m.verts.size()),row=nu+1;
    for(int j=0;j<=nv;++j) for(int i=0;i<=nu;++i) {
        SimpleVertex v{};
        v.pos=point(float(i)/nu,float(j)/nv);
        v.col=color; v.uv[0]=v.pos.x; v.uv[1]=v.pos.z;
        m.verts.push_back(v);
    }
    for(int j=0;j<nv;++j) for(int i=0;i<nu;++i) {
        const uint32_t a=base+j*row+i,b=a+1,d=a+row,e=d+1;
        Vec3 n=cross(m.verts[e].pos-m.verts[a].pos,m.verts[d].pos-m.verts[b].pos);
        if(flip) n=n*-1.f;
        emitTri(m,a,b,d,n);
        emitTri(m,b,e,d,n);
    }
    for(int j=0;j<=nv;++j) {
        SimpleVertex &p=m.verts[base+j*row],&q=m.verts[base+j*row+nu];
        if(lengthSq(p.pos-q.pos)<1.e-10f) p.nrm=q.nrm=p.nrm+q.nrm;
    }
}
// A cord, a strip or a rail along a line. w lies across `normal`, h along it.
template<class F,class N> void bead(Mesh& m,int n,int sides,Vec3 color,F path,N normal,float w,float h,bool closed=false,float k=1.f) {
    n=std::max(3,(n*7+5)/10);
    if(sides>8) sides=8+(sides-8)/4;
    const uint32_t base=uint32_t(m.verts.size());
    std::vector<Vec3> mid(n+1);
    const float e=.25f/n;
    for(int i=0;i<=n;++i) {
        const float t=float(i)/n;
        const float a=closed?std::fmod(t-e+1.f,1.f):std::max(0.f,t-e),b=closed?std::fmod(t+e,1.f):std::min(1.f,t+e);
        mid[i]=path(closed&&i==n?0.f:t);
        const Vec3 along=normalizeSafe(path(b)-path(a),Z);
        const Vec3 across=normalizeSafe(cross(along,normal(t)),X),up=cross(across,along);
        for(int j=0;j<=sides;++j) {
            const float q=TWO_PI*j/sides;
            SimpleVertex v{};
            v.pos=mid[i]+across*(w*power(std::cos(q),k))+up*(h*power(std::sin(q),k));
            v.col=color; v.uv[0]=v.pos.x; v.uv[1]=v.pos.z;
            m.verts.push_back(v);
        }
    }
    const uint32_t row=sides+1;
    for(int i=0;i<n;++i) for(int j=0;j<sides;++j) {
        const uint32_t a=base+i*row+j,b=a+1,d=a+row;
        const Vec3 out=(m.verts[a].pos+m.verts[b].pos+m.verts[d].pos+m.verts[d+1].pos)*.25f-(mid[i]+mid[i+1])*.5f;
        emitTri(m,a,b,d,out);
        emitTri(m,b,d+1,d,out);
    }
    for(int i=0;i<=n;++i) {
        SimpleVertex &p=m.verts[base+i*row],&q=m.verts[base+i*row+sides];
        p.nrm=q.nrm=p.nrm+q.nrm;
    }
    if(closed) for(int j=0;j<=sides;++j) {
        SimpleVertex &p=m.verts[base+j],&q=m.verts[base+n*row+j];
        p.nrm=q.nrm=p.nrm+q.nrm;
    } else for(int end:{0,n}) {
        const Vec3 out=normalizeSafe(mid[end]-mid[end?n-1:1],Z);
        const uint32_t hub=uint32_t(m.verts.size());
        SimpleVertex v{}; v.pos=mid[end]; v.col=color; m.verts.push_back(v);
        for(int j=0;j<sides;++j) { v.pos=m.verts[base+end*row+j].pos; m.verts.push_back(v); }
        for(int j=0;j<sides;++j) emitTri(m,hub,hub+1+j,hub+1+(j+1)%sides,out);
    }
}
template<class F> void cord(Mesh& m,int n,Vec3 color,F path,float r,bool closed=false) {
    bead(m,n,6,color,path,[](float){return Vec3(.31f,.90f,-.30f);},r,r,closed);
}
template<class F> void stitch(Mesh& m,int n,F path,Vec3 lift,float r=.00085f,Vec3 color=thread) {
    for(int i=0;i<n;++i) addCyl(m,path((i+.18f)/n)+lift,path((i+.80f)/n)+lift,r,color,3);
}
// A plate with a rolled edge. at(p,q), both -1..1: p to the right and q up for whoever looks at it.
template<class F> void plate(Mesh& m,Vec3 color,F at,Vec3 n,float h,float r,float k=.32f,int seg=44,int rings=1) {
    seg=seg*3/4;
    const int rows=rings+4;
    const float half=.5f*std::min(length(at(1.f,0.f)-at(-1.f,0.f)),length(at(0.f,1.f)-at(0.f,-1.f)));
    const float e=std::min(.92f,r/std::max(half,1.e-5f));
    skin(m,seg,rows,color,[&](float u,float v){
        const int row=int(v*rows+.5f);
        const float a=TWO_PI*u,b=clampf((row-rings-1)/2.f,0.f,1.f)*HALF_PI;
        const float s=row<=rings?(row/(rings+.8f))*(1-e):1-e+e*std::sin(b);
        return at(s*power(std::cos(a),k),s*power(std::sin(a),k))+n*(row==rows?-.0015f:h-r*(1-std::cos(b)));
    });
}
template<class F> auto outline(F at,float k,float s=1.f) {
    return [=](float t){return at(s*power(std::cos(TWO_PI*t),k),s*power(std::sin(TWO_PI*t),k));};
}
void word(Mesh& m,Quat q,Vec3 p,const char* text,float mm,Vec3 color) {
    const float wide=(4*int(std::strlen(text))-1)*mm*.001f;
    // Printed large and shrunk: triangles this small are dropped by emitTri.
    Mesh big;
    lcdLegend(big,Vec3(-.5f*wide,1.5f*mm*.001f,-.0006f)*(20.f/mm),Quat(),text,20.f,color);
    const uint32_t base=uint32_t(m.verts.size());
    for(auto v:big.verts) { v.pos=p+rotate(q,v.pos*(mm/20.f)); v.nrm=rotate(q,v.nrm); m.verts.push_back(v); }
    for(uint32_t i:big.idx) m.idx.push_back(base+i);
}

// The outer edge of a frame round an arch: rays from its middle to where `inside` ends,
// with the ray nearest to each corner put into the corner.
template<class A,class I> std::vector<Vec3> spread(int n,A arch,Vec3 mid,I inside,std::initializer_list<Vec3> corners) {
    std::vector<Vec3> e(n+1);
    for(int i=0;i<=n;++i) {
        const Vec3 d=arch(PI*i/n)-mid;
        float lo=1,hi=2.5f;
        for(int k=0;k<20;++k) { const float t=.5f*(lo+hi); (inside(mid+d*t)?lo:hi)=t; }
        e[i]=mid+d*lo;
    }
    for(Vec3 q:corners) {
        int best=0;
        for(int i=1;i<=n;++i) if(dot(normalize(e[i]-mid),normalize(q-mid))>dot(normalize(e[best]-mid),normalize(q-mid))) best=i;
        e[best]=q;
    }
    return e;
}

struct Cab {
    Design& d;
    Mesh &c,&glow,&bright;
    const float g;
    explicit Cab(Design& design) : d(design),c(design.m.cabin),glow(design.m.glow),bright(design.m.metal),g(design.g) {}
    Vec3 P(float x,float y,float z) const { return Vec3(x,g+y,z); }

    // ---- the lines everything is hung on -------------------------------------------------
    // Lower edge of the windscreen, measured on the body.
    static float screenZ(float x) { return 1.083f-.28f*sq(x)-.39f*sq(sq(x)); }
    static float screenY(float x) { return .866f+.060f*sq(x); }
    // The crest of the dash: one hood over the dials, a second one over the screen.
    static float hoodDials(float x) { return hump((x+.36f)/.222f); }
    static float hoodScreen(float x) { return hump(x/.192f); }
    static float crestY(float x) { return .904f-.036f*smooth((std::fabs(x)-.25f)/.45f)+.036f*hoodDials(x)+.037f*hoodScreen(x); }
    static float crestZ(float x) { return .468f-.045f*hoodDials(x)-.012f*hoodScreen(x)-.030f*smooth((std::fabs(x)-.40f)/.30f); }
    // The upright face under it, from door to door: a rolled shoulder, then away from the knees.
    static float frontZ(float x,float y) {
        const float r=lerpf(.040f,.018f,smooth((std::fabs(x)-.44f)/.12f)),top=crestY(x)-.013f,h=std::max(0.f,top-y);
        return crestZ(x)-.004f-r*(1-sq(1-std::min(1.f,h/(r*1.7f))))*.42f+.034f*sq(h/(top-.735f));
    }
    // The centre stack: a plane that comes towards the driver at its foot and turns to him.
    static constexpr float turn=.105f,slope=.44f;
    static float stackHalf(float y) { return .116f+(y-.545f)*.172f; }
    Quat stackRot() const { return Quat::rotY(turn)*Quat::rotX(std::atan(slope)); }
    Vec3 stackOut() const { return rotate(stackRot(),-Z); }
    Vec3 S(float u,float y,float n=0) const {
        return P(u*std::cos(turn),y,.470f-(.825f-y)*slope-u*std::sin(turn))+stackOut()*n;
    }
    // Top of the console between the seats.
    static float deckY(float z) { return .479f+.055f*smooth((z+.02f)/.40f); }
    static float deckHalf(float z) { return .089f+.026f*smooth((z-.08f)/.26f); }

    void vent(Mesh& m,const std::function<Vec3(float,float)>& at,Vec3 n,int slats,float k=.40f) {
        plate(m,ink,at,n,.0016f,.0010f,k,48);
        auto edge=outline(at,k);
        bead(m,64,10,satin,[&](float t){return edge(t)+n*.0066f;},[&](float){return n;},.0029f,.0082f,true,.75f);
        auto inner=outline(at,k,.86f);
        bead(m,56,8,hard,[&](float t){return inner(t)+n*.0060f;},[&](float){return n;},.0026f,.0070f,true,.8f);
        const Vec3 up=normalize(at(0.f,1.f)-at(0.f,-1.f));
        for(int i=0;i<slats;++i) {
            const float q=-.80f+1.60f*(i+.5f)/slats,p=.86f*std::pow(std::max(0.f,1-std::pow(std::fabs(q)/.86f,1/k)),k);
            bead(m,6,8,moulding,[&](float t){return at(p*(2*t-1),q)+n*.0068f;},[&](float){return normalize(n+up*.62f);},.0011f,.0062f,false,.7f);
        }
        // Upright vane with the thumb tab that turns the air.
        bead(m,10,8,hard,[&](float t){return at(0.f,-.74f+1.48f*t)+n*.0088f;},[&](float){return n;},.0021f,.0040f,false,.7f);
        const Quat q=quatFromBasis(cross(up,n*-1.f),up,n*-1.f);
        pad(m,at(0.f,-.06f)+n*.0138f,{.0058f,.0076f,.0030f},.0022f,rubber,q);
        for(int i=-1;i<=1;++i) addBox(m,at(0.f,-.06f)+n*.0168f+up*(.0036f*i),{.0042f,.0006f,.0004f},q,satin);
    }

    void instruments();
    void wheel(Mesh& w);
    void dashTop();
    void binnacle();
    void passengerSide();
    void stack();
    void console();
    void lever(Mesh& m);
    void seats();
    void footwell();
    void door(Mesh& m,float side,bool rear);
    void pillars();
    void hatch(const std::function<Vec3(float,float)>& lining);
    void roof();
    void tail();
    void lined(const Mesh& from,Mesh& to,Vec3 low,Vec3 high,float gap,const std::function<bool(Vec3)>& keep);
    void clear();
    void build();
};

// ---- two tubes, a colour display and two small gauges -------------------------------------
void Cab::instruments() {
    CabinLive& live=d.m.live;
    const Quat q=Quat::rotX(.25f);
    const Vec3 o=P(d.cab.hip.x,.796f,.545f),up=rotate(q,Y),n=rotate(q,-Z);
    auto at=[&](float x,float y,float h=0){return o+X*x+up*y+n*h;};
    const float lipN=.043f,wide=.182f,low=-.069f,tall=.156f;
    auto top=[&](float x){return low+tall*std::pow(std::max(0.f,1-sq(sq(x/wide))),.25f);};
    // The board round the tubes, one half to each.
    for(float s:{-1.f,1.f}) {
        const float cx=.094f*s,r=.0595f;
        auto inside=[&](float x,float y){return x*s>=0 && std::fabs(x)<=wide && y>=low && y<=top(x);};
        skin(c,104,2,hard,[&](float u,float v){
            const float a=TWO_PI*u,x=std::cos(a),y=std::sin(a);
            float lo=r,hi=.40f;
            for(int i=0;i<22;++i) { const float t=.5f*(lo+hi); (inside(cx+x*t,y*t)?lo:hi)=t; }
            const float t=lerpf(r,lo,v);
            return at(cx+x*t,y*t,lipN-.006f*v);
        });
        // A deep turned barrel with a bright ring at the mouth and one round the scale.
        for(int k=0;k<5;++k) {
            const float a=k/5.f,b=(k+1)/5.f,ra=lerpf(.0525f,r,a),rb=lerpf(.0525f,r,b);
            skin(c,64,2,k%2?ink:face,[&](float u,float v){
                const float t=TWO_PI*u,rr=lerpf(ra,rb,v);
                return at(cx+std::cos(t)*rr,std::sin(t)*rr,lipN*lerpf(a,b,v)-.001f);
            },false);
        }
        sweepArc(at(cx,0,lipN),n,X,up,r+.0012f,0,TWO_PI,72,.0034f,.0030f,moulding,c);
        sweepArc(at(cx,0,lipN+.0030f),n,X,up,r+.0006f,0,TWO_PI,72,.0009f,.0010f,satin,bright);
        sweepArc(at(cx,0,.0015f),n,X,up,.0520f,0,TWO_PI,72,.0016f,.0012f,satin,bright);
        disc(glow,at(cx,0,-.0006f),n,.0522f,face,64);
        const bool revs=s<0;
        const float sweep=2.27f,full=revs?8000.f:280.f,step=revs?1000.f:40.f;
        const int minor=revs?4:4,marks=int(full/step+.5f)*minor;
        const float redline=carSpec(CarKind::HotHatch).engine.redlineRpm;
        auto ray=[&](float a){return X*std::sin(a)+up*std::cos(a);};
        const Vec3 p=at(cx,0,.0004f);
        for(int i=0;i<=marks;++i) {
            const float t=float(i)/marks,a=sweep*(2*t-1);
            const bool major=i%minor==0,warn=revs && t*full>=redline-1;
            const Vec3 col=warn?red:print;
            stroke(glow,n,p+ray(a)*.0492f,p+ray(a)*(major?.0418f:.0455f),major?.0019f:.0009f,col);
            if(major) dialNumber(glow,q,p+ray(a)*.0335f,int(t*full/(revs?1000.f:1.f)+.5f),revs?.215f:.148f,col);
            if(warn && i<marks) for(int k=0;k<4;++k) {
                const float b=a+2*sweep/marks*k/4,e=a+2*sweep/marks*(k+1)/4;
                stroke(glow,n,p+ray(b)*.0505f,p+ray(e)*.0505f,.0020f,red);
            }
        }
        // A thin blue halo inside the numerals.
        for(int i=0;i<52;++i) {
            const float a=sweep*(2*i/52.f-1),b=sweep*(2*(i+1)/52.f-1);
            stroke(glow,n,p+ray(a)*.0255f,p+ray(b)*.0255f,.0007f,ice*.34f);
        }
        word(glow,q,p-up*.0170f,revs?"RPM":"KM/H",1.12f,dim*1.5f);
        if(revs) {
            for(int i=0;i<4;++i) dialNumber(glow,q,p-up*.0245f+X*((i-1.5f)*.0040f),i?0:1,.075f,dim*1.5f);
        }
        CabinLive::Hand hand;
        hand.at=at(cx,0,.0055f); hand.rot=q;
        hand.reads=revs?CabinLive::Reads::Rpm:CabinLive::Reads::Kmh;
        hand.hi=full; hand.sweepFrom=sweep; hand.sweepTo=-sweep; hand.tint=ice;
        live.hands.push_back(hand);
        addCyl(c,at(cx,0,.001f),at(cx,0,.0085f),.0088f,moulding,28);
        disc(c,at(cx,0,.0085f),n,.0088f,moulding,28);
        sweepArc(at(cx,0,.0085f),n,X,up,.0078f,0,TWO_PI,28,.0006f,.0007f,satin,bright);
        d.m.dial[revs?1:0]=hand.at;
    }
    patch(d.m.needle,1,3,-Z,Vec3(1),[](float u,float v){
        return Vec3((2*u-1)*lerpf(.00190f,.00065f,v),-.004f+.0505f*v,0);
    });
    // Behind everything, so that no seam opens on the engine bay.
    skin(c,40,2,ink,[&](float u,float v){const float x=lerpf(-.181f,.181f,u);return at(x,lerpf(-.09f,top(x)-.006f,v),-.004f);},true);

    // The pod between the tubes.
    auto pod=[&](float p,float k){return at(.0405f*p*(1-.05f*k),.0365f+.0250f*k,lipN-.002f);};
    plate(c,hard,pod,n,.0085f,.0035f,.26f);
    auto pane=[&](float p,float k){return at(.0365f*p,.0370f+.0210f*k,lipN+.0065f);};
    plate(c,gloss,pane,n,.0008f,.0006f,.20f);
    const float h=lipN+.0078f;
    auto bg=[&](float x0,float x1,float y0,float y1,Vec3 lo,Vec3 hi,float lift=0){
        const int rows=6;
        for(int i=0;i<rows;++i) patch(glow,1,1,n,lerp(lo,hi,(i+.5f)/rows),[&](float u,float v){
            return at(lerpf(x0,x1,u),lerpf(y0,y1,(i+v)/rows),h+lift);
        });
    };
    bg(-.0350f,.0350f,.0172f,.0568f,screenDeep,screenBlue);
    bg(-.0350f,.0350f,.0505f,.0568f,ice*.10f,ice*.20f,.0002f);
    word(glow,q,at(-.0170f,.0536f,h+.0005f),"DRIVE",.72f,print);
    stroke(glow,n,at(.0118f,.0210f,h+.0004f),at(.0118f,.0490f,h+.0004f),.0004f,ice*.55f);
    word(glow,q,at(-.0120f,.0222f,h+.0005f),"KM/H",.72f,dim*1.8f);
    word(glow,q,at(.0235f,.0222f,h+.0005f),"GEAR",.72f,dim*1.8f);
    CabinLive::Text speed;
    speed.at=at(-.0120f,.0380f,h+.0008f); speed.rot=q; speed.writes=CabinLive::Writes::Kmh;
    speed.size=.262f; speed.pitch=.0112f; speed.tint=print;
    live.texts.push_back(speed);
    CabinLive::Text gear=speed;
    gear.at=at(.0235f,.0380f,h+.0008f); gear.writes=CabinLive::Writes::Gear; gear.tint=ice; gear.size=.285f;
    live.texts.push_back(gear);
    d.m.readout=speed.at;

    // Coolant and fuel share one small window below.
    auto window=[&](float p,float k){return at(.0325f*p,-.0245f+.0205f*k,lipN-.002f);};
    plate(c,hard,window,n,.0075f,.0030f,.34f);
    auto lens=[&](float p,float k){return at(.0292f*p,-.0245f+.0172f*k,lipN+.0055f);};
    plate(c,gloss,lens,n,.0006f,.0005f,.30f);
    for(float s:{-1.f,1.f}) {
        const Vec3 p=at(.0144f*s,-.0285f,h-.0010f);
        auto ray=[&](float a){return X*std::sin(a)+up*std::cos(a);};
        for(int i=0;i<=8;++i) {
            const float a=1.12f*(i/4.f-1);
            const bool warn=s<0?i==8:i==0;
            stroke(glow,n,p+ray(a)*.0136f,p+ray(a)*(i%4?.0116f:.0098f),i%4?.0006f:.0011f,warn?red:print);
        }
        word(glow,q,p-X*.0103f-up*.0005f,s<0?"C":"E",.74f,print);
        word(glow,q,p+X*.0103f-up*.0005f,s<0?"H":"F",.74f,print);
        word(glow,q,p-up*.0068f,s<0?"TEMP":"FUEL",.60f,dim*1.7f);
        CabinLive::Hand hand;
        hand.at=p+n*.0015f; hand.rot=q; hand.reads=s<0?CabinLive::Reads::Coolant:CabinLive::Reads::Fuel;
        hand.lo=s<0?50.f:0.f; hand.hi=s<0?130.f:1.f; hand.sweepFrom=1.12f; hand.sweepTo=-1.12f;
        hand.length=.255f; hand.width=.62f; hand.tint=ice;
        live.hands.push_back(hand);
        disc(c,p+n*.0024f,n,.0026f,moulding,18);
    }
    // Warning lamps over the display.
    for(int i=0;i<4;++i) {
        CabinLive::Lamp lamp;
        lamp.at=at((i-1.5f)*.0185f,.0676f,lipN-.003f); lamp.rot=q; lamp.size=.135f;
        lamp.tells=CabinLive::Tells(i);
        live.lamps.push_back(lamp);
    }
}

// ---- the rim, in its own frame: X to the driver's left, Y up, Z to him --------------------
void Cab::wheel(Mesh& w) {
    const float R=.1755f;
    auto grip=[](float a) { // thumb rests at ten to two
        return std::exp(-sq((std::sin(a)-.46f)*7.5f));
    };
    auto rim=[&](float a,float v,float lift=0.f) {
        const float t=v*TWO_PI,k=grip(a);
        const float r=.0136f+.0017f*k+lift,z=.0168f+.0022f*k+lift;
        return Vec3(std::cos(a),std::sin(a),0)*(R+r*power(std::cos(t),.92f))+Z*(z*power(std::sin(t),.92f));
    };
    const int around=96;
    size_t start=w.verts.size();
    for(int i=0;i<around;++i) {
        const float a=(i+.5f)*TWO_PI/around;
        const bool holes=std::fabs(std::sin(a))<.47f;
        start=w.verts.size();
        patch(w,1,20,Vec3(std::cos(a),std::sin(a),0),hide,[&](float u,float v){return rim((i+u)*TWO_PI/around,v);});
        // Smooth normals of a torus: the patches are one section wide.
        for(size_t k=start;k<w.verts.size();++k) {
            Vec3 p=w.verts[k].pos,spine=normalize(Vec3(p.x,p.y,0))*R;
            w.verts[k].nrm=normalizeSafe(p-spine,Z);
        }
        for(size_t k=w.idx.size()-120;k+2<w.idx.size();k+=3) {
            const Vec3 p=w.verts[w.idx[k]].pos,q=w.verts[w.idx[k+1]].pos,r=w.verts[w.idx[k+2]].pos;
            if(dot(cross(q-p,r-p),w.verts[w.idx[k]].nrm)<0) std::swap(w.idx[k+1],w.idx[k+2]);
        }
        cover(w,start,holes?Cover::Perforated:Cover::Hide);
    }
    // Where the panels of leather meet, and the running stitch inside.
    for(float a:{.49f,PI-.49f,PI+.49f,-.49f})
        bead(w,30,6,ink,[&](float t){return rim(a,t,.0002f);},[&](float){return Vec3(-std::sin(a),std::cos(a),0);},.0007f,.0010f,true);
    for(int i=0;i<150;++i) {
        const float a=TWO_PI*i/150;
        addCyl(w,rim(a,.425f,.0004f),rim(a+.029f,.450f,.0004f),.00078f,thread,3);
    }
    // Airbag: a shield with rounded shoulders, narrower at its foot.
    const float px=-1.f; // the driver's right
    auto shield=[&](float p,float q) {
        const float half=.0665f+.0165f*q-.006f*q*q;
        return Vec3(px*p*half,-.0135f+.0590f*q,.030f+.0165f*(1-sq(p)*.62f-sq(q)*.50f));
    };
    addCyl(w,-Z*.080f,Z*.012f,.047f,hard,36);
    plate(w,moulding,[&](float p,float q){return shield(p*1.05f,q*1.05f)-Z*.0065f;},Z,.004f,.004f,.46f,60);
    plate(w,hide,shield,Z,.0050f,.0046f,.46f,64);
    auto seam=outline(shield,.46f,.80f);
    stitch(w,74,[&](float t){return seam(t)+Z*.0050f;},Z*.0002f,.00062f);
    // A plain bright bar with a dark inlay: no maker's sign.
    auto badge=[&](float p,float q){return shield(p*.26f,.20f+.085f*q)+Z*.0044f;};
    plate(w,satin,badge,Z,.0022f,.0014f,.50f,40);
    plate(w,gloss,[&](float p,float q){return badge(p*.88f,q*.66f)+Z*.0022f;},Z,.0004f,.0003f,.50f,40);
    word(w,Quat::rotY(PI),shield(0,-.62f)+Z*.0053f,"AIRBAG",.92f,Vec3(.075f,.080f,.090f));

    for(float s:{-1.f,1.f}) {
        // Satin wings run from the rim down both flanks of the shield.
        auto wing=[&](float u,float v) {
            const float t=1-u;
            const Vec3 a=Vec3(.1640f,.0215f,-.002f)*(t*t)+Vec3(.1180f,.0320f,.016f)*(2*t*u)+Vec3(.0700f,.0420f,.026f)*(u*u);
            const Vec3 b=Vec3(.1640f,-.0275f,-.002f)*(t*t)+Vec3(.0920f,-.0300f,.014f)*(2*t*u)+Vec3(.0585f,-.0920f,.020f)*(u*u);
            Vec3 p=lerp(a,b,v);
            p.z+=.0060f*std::sin(PI*v);
            return Vec3(s*p.x,p.y,p.z);
        };
        skin(w,22,14,satin,wing,s<0);
        for(float e:{0.f,1.f}) skin(w,22,2,hard,[&](float u,float v){return wing(u,e)-Z*(.012f*v);},(s>0)==(e<.5f));
        // Four-way pad with a key in the middle, lit marks round it.
        const Vec3 hub(s*.1140f,-.0020f,.0290f);
        const Quat tilt=Quat::rotY(PI-s*.06f);
        const Vec3 n=rotate(tilt,-Z),r=rotate(tilt,X),up=rotate(tilt,Y);
        addCyl(w,hub-n*.018f,hub,.0232f,hard,40);
        sweepArc(hub,n,r,up,.0226f,0,TWO_PI,44,.0016f,.0016f,moulding,w);
        disc(w,hub+n*.0002f,n,.0222f,gloss,40);
        for(int i=0;i<4;++i) {
            const float a=HALF_PI*i;
            auto sector=[&](float p,float q){
                const float ang=a+.62f*p,rad=.0147f+.0052f*q;
                return hub+r*(std::sin(ang)*rad)+up*(std::cos(ang)*rad)+n*.0010f;
            };
            plate(w,rubber,sector,n,.0022f,.0014f,.42f,28);
            const Vec3 m=hub+(r*std::sin(a)+up*std::cos(a))*.0150f+n*.0034f,o=(r*std::sin(a)+up*std::cos(a)),e=r*std::cos(a)-up*std::sin(a);
            for(float k:{-1.f,1.f}) stroke(w,n,m+o*.0016f,m+e*(.0021f*k)-o*.0008f,.0007f,silver);
        }
        addCyl(w,hub,hub+n*.0040f,.0068f,rubber,24);
        disc(w,hub+n*.0040f,n,.0068f,rubber,24);
        word(w,tilt,hub+n*.0043f,s>0?"OK":"M",.80f,silver);
        // The twin lower spoke.
        auto leg=[&](float t){
            return Vec3(s*lerpf(.0395f,.0560f,t),lerpf(-.0560f,-.1660f,t),lerpf(.0190f,-.0005f,smooth(t)));
        };
        bead(w,14,14,hard,leg,[](float){return Z;},.0190f,.0085f,false,.62f);
        bead(w,12,8,satin,[&](float t){return leg(.14f+.70f*t)+Vec3(-s*.0118f,0,.0070f);},[](float){return Z;},.0030f,.0022f,false,.8f);
    }
}

// ---- top of the dash, both hoods ---------------------------------------------------------
void Cab::dashTop() {
    auto pad_=[&](float s,float v) {
        const float xa=s*.712f,xb=s*.690f;
        const Vec3 a=P(xa,crestY(xa),crestZ(xa)+.014f),b=P(xb,screenY(xb)+.007f,screenZ(xb)-.016f);
        Vec3 p=lerp(a,b,v);
        // The hoods run out into one even plain well before the glass.
        const float hood=.036f*hoodDials(xa)+.037f*hoodScreen(xa);
        p.y+=hood*(1-smooth(v*2.1f)-(1-v))+.016f*std::sin(PI*v);
        return p;
    };
    skin(c,96,16,soft,[&](float u,float v){return pad_(2*u-1,v);},true);
    // Rolled brow, the same one from door to door.
    skin(c,96,4,soft,[&](float u,float v){
        const float x=(2*u-1)*.712f,a=HALF_PI*(1-v);
        return P(x,crestY(x)-.013f*(1-std::sin(a)),crestZ(x)+.014f-(.018f+(crestZ(x)-frontZ(x,crestY(x)-.013f)))*std::cos(a)+0.f);
    });
    // Its seam, and the slot that clears the windscreen.
    stitch(c,58,[&](float t){return pad_(lerpf(.285f,.985f,t),.085f);},Y*.0006f);
    stitch(c,13,[&](float t){return pad_(-lerpf(.820f,.985f,t),.085f);},Y*.0006f);
    auto slot=[&](float t){return pad_((2*t-1)*.80f,.905f)+Y*.0010f;};
    bead(c,60,6,ink,slot,[](float){return Y;},.0095f,.0016f,false,.6f);
    for(int i=0;i<76;++i) {
        const float t=(i+.5f)/76;
        addBox(c,slot(t)+Y*.0016f,{.0011f,.0008f,.0088f},flat,hard);
    }
    // Speaker in the middle of the plain, a light sensor beside it.
    auto grille=[&](float p,float q){return pad_(.215f*p,.600f+.115f*q)+Y*.0006f;};
    plate(c,hard,grille,Y,.0020f,.0016f,.34f,56);
    for(int j=-5;j<=5;++j) for(int i=-16;i<=16;++i) {
        const float p=(i+(j&1)*.5f)/18.f,q=j/6.4f;
        if(std::pow(std::fabs(p),3.f)+std::pow(std::fabs(q),3.f)>.86f) continue;
        disc(c,grille(p,q)+Y*.0023f,Y,.0021f,ink,6);
    }
    addCyl(c,pad_(-.44f,.80f)-Y*.002f,pad_(-.44f,.80f)+Y*.004f,.010f,gloss,20);
    disc(c,pad_(-.44f,.80f)+Y*.004f,Y,.010f,gloss,20);
    // Down into the gap at the sides and at the glass.
    for(float s:{-1.f,1.f}) {
        skin(c,16,3,hard,[&](float u,float v){
            const Vec3 p=pad_(s,u);
            return p+Vec3(s*(.011f+.017f*u)*std::sin(HALF_PI*v),-.030f*(1-std::cos(HALF_PI*v)),0);
        },s<0);
        skin(c,16,2,hard,[&](float u,float v){
            const Vec3 p=pad_(s,u)+Vec3(s*(.011f+.017f*u),-.030f,0);
            return p-Y*(.42f*v);
        },s<0);
    }
    skin(c,60,2,ink,[&](float u,float v){return pad_(2*u-1,1)-Y*(.30f*v)-Z*.004f*v;},true);
    // Foot of the pillar, between the dash and the front of the door.
    for(float s:{-1.f,1.f}) skin(c,8,4,moulding,[&](float u,float v){const float z=lerpf(.560f,.850f,u);return P(s*lerpf(.690f,.775f-.022f*smooth((z-.720f)/.1f),v),lerpf(.874f,.890f,u),z);},s<0);
}

// ---- hood over the dials, knees, column --------------------------------------------------
void Cab::binnacle() {
    const float cx=d.cab.hip.x,y0=.752f,W=.189f,H=.166f,left=-.574f,right=-.170f;
    auto arch=[&](float a,float s=1.f){return Vec3(cx-W*s*power(std::cos(a),.5f),y0+H*s*power(std::sin(a),.5f),0);};
    auto on=[&](float x,float y,float out=0){return P(x,y,frontZ(x,y)-out);};
    // The frame of the opening swells towards the driver and runs into the brow.
    const auto edge=spread(96,[&](float a){return arch(a);},Vec3(cx,y0,0),
        [&](Vec3 p){return p.x>=left && p.x<=right && p.y<=crestY(p.x)-.013f;},
        {Vec3(left,crestY(left)-.013f,0),Vec3(right,crestY(right)-.013f,0)});
    skin(c,96,6,soft,[&](float u,float v){
        const Vec3 p=lerp(arch(PI*u),edge[int(u*96+.5f)],v);
        return on(p.x,p.y,.0070f*std::sin(PI*std::min(1.f,.12f+v*.95f)));
    },true);
    // Lined throat down to the board of the tubes.
    const Quat q=Quat::rotX(.25f);
    const Vec3 o=P(cx,.796f,.545f),up=rotate(q,Y),n=rotate(q,-Z);
    auto throat=[&](float u,float v){
        const float a=PI*u;
        const Vec3 p=arch(a),s=on(p.x,p.y,.0070f*std::sin(PI*.12f));
        const Vec3 e=o-X*(.182f*power(std::cos(a),.5f))+up*(-.069f+.156f*power(std::sin(a),.5f))+n*.037f;
        return lerp(s,e,v)+Y*(.004f*std::sin(PI*v));
    };
    skin(c,96,5,moulding,throat,false);
    stitch(c,64,[&](float t){
        const float a=PI*(.10f+.80f*t);
        const Vec3 p=arch(a,1.055f);
        return on(p.x,p.y,.0068f);
    },-Z*.0006f);
    // Lower lip and the knee pad under it, from the door to the stack.
    skin(c,40,3,moulding,[&](float u,float v){
        const float x=lerpf(-.182f,.182f,u);
        const Vec3 e=o+X*x+up*(-.069f)+n*.037f;
        return lerp(e,on(cx+x*1.04f,y0,.004f),v);
    },false);
    auto knee=[&](float u,float v) {
        const float x=lerpf(-.712f,-.128f,u),a=v*1.18f;
        const float y=y0-.232f*v;
        const float z=frontZ(x,y0)-.004f-.013f*std::sin(PI*std::min(1.f,v*1.15f))+.060f*std::pow(v,3.f)+.03f*sq(std::max(0.f,a-1));
        return P(x,y,z);
    };
    skin(c,40,12,soft,knee,false);
    skin(c,40,4,hard,[&](float u,float v){return knee(u,1)+Vec3(0,-.012f*v,.150f*v);},false);
    // A lidded cubby left of the column and the light switch above it.
    auto lid=[&](float p,float k){return knee(.150f+.115f*p,.56f-.26f*k);};
    plate(c,ink,[&](float p,float k){return lid(p*1.035f,k*1.045f);},-Z,.0014f,.0006f,.22f,52,5);
    plate(c,soft,lid,-Z,.0060f,.0040f,.22f,52,5);
    plate(c,ink,[&](float p,float k){return lid(p*.26f,.70f+.13f*k)-Z*.0050f;},-Z,.0006f,.0004f,.5f,28);

    // Shroud of the column with the two stalks, start button on the right.
    const Vec3 axis=rotate(d.cab.wheelRot,Z),hub=d.cab.wheelHub,cu=rotate(d.cab.wheelRot,Y);
    auto shroud=[&](float u,float v){
        const float a=TWO_PI*u,w=lerpf(.047f,.066f,v),h=lerpf(.043f,.054f,v);
        return hub-axis*lerpf(.062f,.262f,v)+X*(w*power(std::cos(a),.62f))+cu*(h*power(std::sin(a),.62f)-.012f*v);
    };
    skin(c,48,8,hard,shroud,true);
    skin(c,48,2,moulding,[&](float u,float v){return lerp(shroud(u,0),hub-axis*.058f,v);},true);
    bead(c,48,5,ink,[&](float t){return shroud(t,.02f);},[&](float){return axis;},.0008f,.0008f,true);
    for(float s:{-1.f,1.f}) bead(c,10,5,ink,[&](float t){return shroud(s>0?0.f:.5f,t)+X*(s*.0003f);},[&](float){return cu;},.0009f,.0007f);
    for(float s:{-1.f,1.f}) {
        const Vec3 a=hub-axis*.112f+cu*.010f,b=a+X*(s*.158f)+cu*.024f+axis*.018f;
        auto stem=[&](float t){return lerp(a,b,t)+cu*(.006f*std::sin(PI*t));};
        bead(c,18,12,hard,stem,[&](float){return axis;},.0078f,.0050f,false,.8f);
        bead(c,10,14,moulding,[&](float t){return stem(.62f+.38f*t);},[&](float){return axis;},.0118f,.0066f,false,.7f);
        bead(c,4,12,satin,[&](float t){return stem(.60f+.018f*t);},[&](float){return axis;},.0112f,.0064f,false,.75f);
        for(int i=0;i<2;++i) {
            const Vec3 p=stem(.76f+.13f*i)+axis*.0070f;
            for(float k:{-1.f,1.f}) stroke(c,axis,p+X*(k*.0044f),p+X*(k*.0010f)+cu*(i?.0f:.0026f)*k,.0011f,silver);
        }
    }
    const Vec3 start=P(-.205f,.735f,frontZ(-.205f,.735f)-.016f);
    const Quat look=Quat::rotX(.18f)*Quat::rotY(-.14f);
    const Vec3 sn=rotate(look,-Z),sr=rotate(look,X),su=rotate(look,Y);
    addCyl(c,start-sn*.020f,start,.0205f,moulding,36);
    sweepArc(start,sn,sr,su,.0195f,0,TWO_PI,40,.0026f,.0024f,satin,c);
    disc(c,start+sn*.0004f,sn,.0180f,gloss,36);
    addCyl(c,start,start+sn*.0030f,.0150f,rubber,32);
    disc(c,start+sn*.0030f,sn,.0150f,rubber,32);
    word(glow,look,start+sn*.0033f+su*.0036f,"START",.72f,print);
    word(glow,look,start+sn*.0033f-su*.0040f,"STOP",.72f,ice);
}

// ---- the plain side of the dash, both ends with their tall vents ---------------------------
void Cab::passengerSide() {
    auto front=[&](float x,float v) {
        const float top=crestY(x)-.013f,y=top-(top-.735f)*v;
        return P(x,y,frontZ(x,y));
    };
    // Right of the screen hood, and the narrow piece by the driver's door.
    skin(c,40,12,soft,[&](float u,float v){return front(lerpf(.166f,.712f,u),v);},false);
    skin(c,14,16,soft,[&](float u,float v){return front(lerpf(-.712f,-.572f,u),v);},false);
    // A dark band with a bright edge divides the soft half from the lower one.
    auto waist=[&](float x,float dy=0){return front(x,1.f)-Y*dy;};
    skin(c,56,5,gloss,[&](float u,float v){
        const float x=lerpf(.140f,.712f,u);
        return waist(x,.030f*v)-Z*(.0085f*std::sin(PI*v));
    },false);
    for(float t:{0.f,.030f}) bead(c,60,8,satin,[&](float u){return waist(lerpf(.150f,.706f,u),t)-Z*.0015f;},[](float){return -Z;},.0014f,.0022f);
    auto lower=[&](float u,float v) {
        const float x=lerpf(.128f,.712f,u);
        const Vec3 p=waist(x,.032f);
        return p+Vec3(0,-.205f*v,-.013f*std::sin(PI*std::min(1.f,1.08f*v))+.046f*std::pow(v,3.f));
    };
    skin(c,34,12,soft,lower,false);
    skin(c,40,4,hard,[&](float u,float v){return lower(u,1)+Vec3(0,-.014f*v,.150f*v);},false);
    // Glove box.
    auto lid=[&](float p,float q){return lower(.505f+.395f*p*(1+.03f*q),.500f-.385f*q);};
    plate(c,ink,[&](float p,float q){return lid(p*1.013f,q*1.030f);},-Z,.0012f,.0005f,.16f,72,6);
    plate(c,soft,lid,-Z,.0064f,.0044f,.16f,72,6);
    auto well=[&](float p,float q){return lid(-.02f+.17f*p,.640f+.150f*q)-Z*.0070f;};
    plate(c,ink,well,-Z,.0008f,.0005f,.42f,36);
    bead(c,16,10,satin,[&](float t){return well(-.82f+1.64f*t,.34f)-Z*.0030f;},[](float){return -Z;},.0050f,.0028f,false,.7f);
    addCyl(c,lid(.66f,.640f)-Z*.0020f,lid(.66f,.640f)-Z*.0086f,.0068f,satin,24);
    disc(c,lid(.66f,.640f)-Z*.0086f,-Z,.0068f,satin,24);
    addBox(c,lid(.66f,.640f)-Z*.0090f,{.0006f,.0034f,.0004f},flat,ink);
    stitch(c,64,[&](float t){return front(lerpf(.186f,.560f,t),.90f);},-Z*.0004f);
    // Tall blades of air at both doors, turned a little inwards.
    for(float s:{-1.f,1.f}) {
        const Vec3 n=normalize(Vec3(-s*.20f,.13f,-1));
        auto blade=[&](float p,float q) {
            const float half=.0300f+.0055f*q-.0050f*q*q,lean=.0085f*q-.006f*sq(q);
            const float x=s*(.6440f+lean)+p*half,y=.7560f+.0830f*q;
            const float v=(crestY(x)-.013f-y)/(crestY(x)-.013f-.735f);
            const Vec3 a=front(x,clampf(v,0.f,1.f));
            const float z=lerpf(a.z,front(s*.644f,.45f).z-(x-s*.644f)*s*.20f+(y-.756f)*.12f,.82f);
            return P(x,y,z-.0045f);
        };
        // Bedded in its own raised surround.
        plate(c,moulding,[&](float p,float q){return blade(p*1.27f,q*1.095f);},n,.0035f,.0050f,.46f,56);
        vent(c,[&](float p,float q){return blade(p,q)+n*.0028f;},n,9,.46f);
    }
}

// ---- centre stack: hood and screen, blades of air, sound, climate -------------------------
void Cab::stack() {
    const Quat q=stackRot();
    const Vec3 n=stackOut(),up=rotate(q,Y),right=rotate(q,X);
    const float y1=.838f;
    // Front of the plinth, edges rolled back into both flanks.
    skin(c,20,18,hard,[&](float u,float v){
        const float y=lerpf(.545f,y1,v);
        return S((2*u-1)*(stackHalf(y)-.010f),y);
    },true);
    for(float s:{-1.f,1.f}) {
        skin(c,18,6,soft,[&](float u,float v){
            const float y=lerpf(.545f,y1,u),a=HALF_PI*v,w=stackHalf(y);
            return S(s*(w-.010f+.010f*std::sin(a)),y,-.010f*(1-std::cos(a)));
        },s>0);
        skin(c,18,3,soft,[&](float u,float v){
            const float y=lerpf(.545f,y1,u);
            const Vec3 p=S(s*stackHalf(y),y,-.010f);
            return lerp(p,P(p.x-s*.006f,y,.575f),v);
        },s>0);
    }
    // Opening under the second hood.
    const float W=.153f,H=.086f;
    auto arch=[&](float a){return Vec3(-W*power(std::cos(a),.5f),y1+H*power(std::sin(a),.5f),0);};
    auto on=[&](float x,float y,float out=0){
        const float k=smooth((y-y1)/.060f);
        return P(x,y,lerpf(S(x,y).z,frontZ(x,y),k)-out);
    };
    const auto edge=spread(84,arch,Vec3(0,y1,0),[&](Vec3 p){return std::fabs(p.x)<=.170f && p.y<=crestY(p.x)-.013f;},
        {Vec3(-.170f,crestY(-.170f)-.013f,0),Vec3(.170f,crestY(.170f)-.013f,0)});
    skin(c,84,6,soft,[&](float u,float v){
        const Vec3 p=lerp(arch(PI*u),edge[int(u*84+.5f)],v);
        return on(p.x,p.y,.0060f*std::sin(PI*std::min(1.f,.12f+v*.95f)));
    },true);
    stitch(c,44,[&](float t){const Vec3 p=arch(PI*(.15f+.70f*t));return on(p.x*1.03f,y1+(p.y-y1)*1.075f,.0062f);},-Z*.0006f);
    const Vec3 back=P(0,.872f,.548f);
    auto recess=[&](float a,float v){
        const Vec3 p=arch(a),s=on(p.x,p.y,.0060f*std::sin(PI*.12f));
        const Vec3 e=back+rotate(Quat::rotY(turn),Vec3(p.x*.90f,(p.y-y1)*1.00f-.034f,.004f));
        return lerp(s,e,v);
    };
    skin(c,84,5,moulding,[&](float u,float v){return recess(PI*u,v);},false);
    skin(c,30,3,moulding,[&](float u,float v){return lerp(recess(0,v),recess(PI,v),u);},true);
    skin(c,30,6,ink,[&](float u,float v){
        const float a=PI*u;
        const Vec3 p=recess(a,1),b=lerp(recess(0,1),recess(PI,1),.5f-.5f*std::cos(a));
        return lerp(b,p,v);
    },true);
    // The screen itself, turned to the driver, live clock in its corner.
    const Quat sq_=Quat::rotY(turn)*Quat::rotX(.26f);
    const Vec3 so=P(0,.8715f,.5290f),sn=rotate(sq_,-Z);
    auto pane=[&](float x,float y,float h=0){return so+rotate(sq_,Vec3(x,y,-h));};
    plate(c,hard,[&](float a,float b){return pane(.0675f*a,.0345f*b,-.010f);},sn,.0100f,.0040f,.20f);
    plate(c,gloss,[&](float a,float b){return pane(.0620f*a,.0300f*b,0);},sn,.0010f,.0008f,.16f);
    auto quad=[&](float x0,float y0,float x1,float y1_,Vec3 col,float h=.0014f){
        patch(glow,1,1,sn,col,[&](float u,float v){return pane(lerpf(x0,x1,u),lerpf(y0,y1_,v),h);});
    };
    for(int i=0;i<8;++i) quad(-.0585f,-.0268f+i*.0067f,.0585f,-.0268f+(i+1)*.0067f,lerp(screenDeep,screenBlue,(i+.5f)/8));
    // A map: blocks, a river, the route and the arrow of the car.
    auto road=[&](float x0,float y0,float x1,float y1_,float w,Vec3 col,float h){stroke(glow,sn,pane(x0,y0,h),pane(x1,y1_,h),w,col);};
    for(int i=0;i<5;++i) road(-.0565f+.0165f*i,-.0165f,-.0485f+.0165f*i,.0225f,.0007f,ice*.34f,.0017f);
    for(int i=0;i<4;++i) road(-.0570f,-.0125f+.0098f*i,.0275f,-.0085f+.0098f*i,.0007f,ice*.34f,.0017f);
    for(int i=0;i<8;++i) {
        auto river=[&](float t){return Vec3(-.0570f+.085f*t,.0165f-.030f*t*t+.004f*std::sin(6*t),0);};
        const Vec3 a=river(i/8.f),b=river((i+1)/8.f);
        road(a.x,a.y,b.x,b.y,.0032f,Vec3(.020f,.150f,.330f),.0016f);
    }
    road(-.0265f,-.0165f,-.0225f,.0035f,.0020f,amber,.0019f);
    road(-.0225f,.0035f,.0085f,.0055f,.0020f,amber,.0019f);
    road(.0085f,.0055f,.0125f,.0225f,.0020f,amber,.0019f);
    for(float s:{-1.f,1.f}) road(-.0255f,-.0060f,-.0255f+s*.0030f,-.0130f,.0017f,print,.0022f);
    quad(.0300f,-.0180f,.0585f,.0268f,screenDeep*.8f,.0018f);
    stroke(glow,sn,pane(.0300f,-.0180f,.002f),pane(.0300f,.0268f,.002f),.0005f,ice*.6f);
    CabinLive::Text clock;
    clock.at=pane(.0443f,.0190f,.0024f); clock.rot=sq_; clock.writes=CabinLive::Writes::Clock;
    clock.size=.118f; clock.pitch=.0050f; clock.tint=print; clock.far_=true;
    d.m.live.texts.push_back(clock);
    for(float y:{.0176f,.0204f}) disc(glow,pane(.0443f,y,.0024f),sn,.00055f,print,8);
    const char* side[]={"ROUTE","RADIO","PHONE"};
    for(int i=0;i<3;++i) {
        quad(.0318f,.0042f-.0078f*i,.0567f,.0102f-.0078f*i,i==0?ice*.30f:ice*.10f,.0020f);
        word(glow,sq_,pane(.0443f,.0072f-.0078f*i,.0023f),side[i],.66f,print);
    }
    quad(-.0585f,-.0268f,.0585f,-.0187f,ice*.09f,.0019f);
    const char* keys[]={"MAP","MENU","MUTE","INFO"};
    for(int i=0;i<4;++i) word(glow,sq_,pane(-.0440f+.0293f*i,-.0228f,.0023f),keys[i],.72f,print);
    // Thumb wheels that shut the blades, left and right of the screen.
    for(float s:{-1.f,1.f}) {
        const Vec3 o=P(s*.104f,.866f,S(s*.104f,.846f).z+.028f);
        const Quat w=Quat::rotY(turn)*Quat::rotX(.35f);
        plate(c,ink,[&](float a,float b){return o+rotate(w,Vec3(.0105f*a,.0190f*b,0));},rotate(w,-Z),.0010f,.0006f,.6f,28);
        for(int i=-5;i<=5;++i) {
            const float a=i*.26f;
            addBox(c,o+rotate(w,Vec3(0,.0175f*std::sin(a),-.0085f*std::cos(a))),{.0062f,.0014f,.0024f},w*Quat::rotX(-a),i?rubber:satin);
        }
    }

    // Blades of air down both sides of the V.
    for(float s:{-1.f,1.f}) {
        auto blade=[&](float p,float k){
            const float t=.5f+.5f*k,out=p*s*.5f+.5f; // 0 at the panel, 1 at the edge
            const float y=lerpf(lerpf(.6980f,.6660f,out),lerpf(.8130f,.8340f,out),t);
            const float w=stackHalf(y);
            return S(s*lerpf(w-.0530f,w-.0085f,out)+s*.0030f*std::sin(PI*t),y,.0005f);
        };
        vent(c,blade,n,8,.42f);
    }
    // Bright V under the panel, joining the two blades.
    bead(c,90,10,satin,[&](float t){
        const float a=PI*(.135f+.730f*t),y=.8370f-.1880f*power(std::sin(a),.34f);
        return S(-(stackHalf(y)-.0035f)*power(std::cos(a),.34f),y,.0030f);
    },[&](float){return n;},.0024f,.0050f,false,.8f);

    // Sound: a gloss shield with one big knob.
    auto board=[&](float p,float k){
        const float y=.7480f+.0800f*k;
        return S(p*(stackHalf(y)-.0590f+.004f*(1-sq(k))),y,.0055f*(1-.6f*sq(p)));
    };
    plate(c,gloss,board,n,.0050f,.0044f,.26f,60);
    auto key=[&](float p,float k,float hw,float hh,Vec3 col,float h=.0062f){
        pad(c,board(p,k)+n*h,{hw,hh,.0020f},.0013f,col,q);
        return board(p,k)+n*(h+.0023f);
    };
    bead(c,14,8,satin,[&](float t){return board(-.70f+1.40f*t,.865f)+n*.0056f;},[&](float){return n;},.0011f,.0012f);
    bead(c,14,8,ink,[&](float t){return board(-.62f+1.24f*t,.815f)+n*.0050f;},[&](float){return n;},.0014f,.0010f);
    for(int i=0;i<6;++i) {
        const Vec3 p=key(-.70f+.28f*i,.655f,.0112f,.0046f,rubber);
        dialNumber(glow,q,p,i+1,.082f,print);
    }
    const char* leftKeys[]={"CD","RADIO","AUX","PHONE"};
    const char* rightKeys[]={"INFO","CLOCK","MENU","SOUND"};
    for(int i=0;i<4;++i) for(float s:{-1.f,1.f}) {
        const float k=.375f-.275f*i;
        const Vec3 p=key(s*(.725f+.02f*i),k,.0142f,.0062f,rubber);
        const char* t=s<0?leftKeys[i]:rightKeys[i];
        word(glow,q,p,i==2&&s<0?"USB":t,.66f,print);
    }
    const Vec3 dial=board(0,-.075f)+n*.0048f;
    sweepArc(dial+n*.0012f,n,right,up,.0290f,0,TWO_PI,60,.0030f,.0040f,satin,c);
    disc(c,dial+n*.0006f,n,.0262f,ink,48);
    addCyl(c,dial,dial+n*.0120f,.0185f,moulding,48);
    sweepArc(dial+n*.0120f,n,right,up,.0168f,0,TWO_PI,48,.0018f,.0020f,satin,c);
    disc(c,dial+n*.0128f,n,.0158f,rubber,40);
    for(int i=0;i<36;++i) {
        const float a=TWO_PI*i/36;
        const Vec3 e=right*std::cos(a)+up*std::sin(a);
        addCyl(c,dial+e*.0186f+n*.002f,dial+e*.0186f+n*.0105f,.0007f,rubber,3);
    }
    word(glow,q,dial+n*.0132f,"VOL",.95f,print);
    for(float s:{-1.f,1.f}) for(float e:{-1.f,1.f}) {
        const Vec3 p=dial+right*(s*.0365f)+n*.0030f;
        stroke(glow,n,p+right*(s*.0026f),p+up*(e*.0034f)-right*(s*.0014f),.0009f,print);
    }
    const Vec3 warn=key(0,-.800f,.0135f,.0082f,Vec3(.40f,.012f,.008f));
    for(int i=0;i<3;++i) {
        auto corner=[&](int k){const float a=TWO_PI*k/3;return warn+right*(.0062f*std::sin(a))+up*(.0062f*std::cos(a)-.0012f);};
        stroke(glow,n,corner(i),corner(i+1),.0011f,Vec3(1,.42f,.34f));
    }
    // Climate: two knobs and a small display in a bright frame.
    auto tray=[&](float p,float k){
        const float y=.6070f+.0300f*k;
        return S(p*(stackHalf(y)-.0150f),y,.0030f);
    };
    plate(c,gloss,tray,n,.0040f,.0035f,.26f,60);
    auto rim=outline(tray,.26f);
    bead(c,96,10,satin,[&](float t){return rim(t)+n*.0040f;},[&](float){return n;},.0026f,.0052f,true,.8f);
    for(float s:{-1.f,1.f}) {
        const Vec3 o=tray(s*.695f,.02f)+n*.0042f;
        auto ray=[&](float a){return right*std::sin(a)+up*std::cos(a);};
        for(int i=0;i<12;++i) {
            const float a=-2.1f+4.2f*i/12,b=-2.1f+4.2f*(i+.62f)/12;
            stroke(glow,n,o+ray(a)*.0212f,o+ray(b)*.0212f,.0014f,s<0?print*.85f:i<6?ice:red);
        }
        addCyl(c,o,o+n*.0110f,.0170f,moulding,40);
        sweepArc(o+n*.0110f,n,right,up,.0154f,0,TWO_PI,40,.0018f,.0020f,satin,c);
        disc(c,o+n*.0118f,n,.0145f,rubber,36);
        for(int i=0;i<30;++i) {
            const Vec3 e=ray(TWO_PI*i/30);
            addCyl(c,o+e*.0170f+n*.001f,o+e*.0170f+n*.0098f,.0007f,rubber,3);
        }
        stroke(glow,n,o+n*.0121f+ray(s*.7f)*.0060f,o+n*.0121f+ray(s*.7f)*.0130f,.0015f,print);
        word(glow,q,o+n*.0121f-up*.004f,s<0?"FAN":"TEMP",.60f,dim*2.f);
    }
    auto glass=[&](float p,float k){return tray(.395f*p,.30f+.42f*k)+n*.0042f;};
    plate(c,ink,glass,n,.0008f,.0006f,.18f,36);
    for(int i=0;i<4;++i) patch(glow,1,1,n,lerp(screenDeep,screenBlue,(i+.5f)/4),[&](float u,float v){return glass(-.94f+1.88f*u,-.86f+1.72f*(i+v)/4)+n*.0011f;});
    for(float s:{-1.f,1.f}) {
        const Vec3 p=glass(s*.52f,.05f)+n*.0015f;
        dialNumber(glow,q,p-right*.0022f,21,.112f,print);
        word(glow,q,p+right*.0068f+up*.0014f,"C",.62f,ice);
    }
    word(glow,q,glass(0,.05f)+n*.0015f,"AUTO",.60f,ice);
    for(int i=0;i<4;++i) {
        const Vec3 o=tray(-.30f+.20f*i,-.58f)+n*.0055f;
        pad(c,o,{.0076f,.0044f,.0020f},.0012f,rubber,q);
        const char* t[]={"AC","DEF","REC","OFF"};
        word(glow,q,o+n*.0022f,t[i],.52f,print);
    }
    // A last row of plain keys on the chin.
    for(int i=0;i<5;++i) {
        const Vec3 o=S((i-2)*.0355f,.5615f,.0030f);
        pad(c,o,{.0158f,.0062f,.0035f},.0020f,moulding,q);
        if(i!=2) disc(glow,o+n*.0037f-right*.0100f,n,.0010f,i==1?amber:dim,8);
        const char* t[]={"ESP","SPORT","P","HEAT","COOL"};
        word(c,q,o+n*.0037f+right*.0015f,t[i],.60f,silver);
    }
}

// ---- console, boot, hand brake, armrest ---------------------------------------------------
void Cab::console() {
    const float zf=.352f,zb=-.445f;
    auto deck=[&](float u,float v) {
        const float z=lerpf(zb,zf,v),x=2*u-1,h=deckHalf(z);
        return P(x*h,deckY(z)-.013f*std::pow(std::fabs(x),6.f),z);
    };
    skin(c,24,40,hard,deck,true);
    for(float s:{-1.f,1.f}) {
        skin(c,40,8,soft,[&](float u,float v){
            const Vec3 p=deck(s>0?1.f:0.f,u);
            return p+Vec3(s*.013f*std::sin(HALF_PI*std::min(1.f,v*2.2f)),-(p.y-g-.215f)*v,0);
        },s<0);
        stitch(c,54,[&](float t){const Vec3 p=deck(s>0?1.f:0.f,.02f+.95f*t);return p+Vec3(s*.0092f,-.030f,0);},X*(s*.0006f));
        // Below the stack the flanks go on to the toe board.
        skin(c,20,10,soft,[&](float u,float v){
            const float z=lerpf(zf,.660f,u);
            const Vec3 a=P(s*(deckHalf(zf)+.013f),.215f,z),b=P(s*(deckHalf(zf)+.010f),lerpf(deckY(zf)-.013f,.70f,smooth(u*1.8f)),z);
            return lerp(b,a,v);
        },s<0);
    }
    skin(c,16,4,hard,[&](float u,float v){ // chin of the stack onto the deck
        const float x=2*u-1;
        return lerp(S(x*(stackHalf(.545f)-.004f),.546f),P(x*deckHalf(zf),deckY(zf)-.013f*std::pow(std::fabs(x),6.f)-.002f,zf+.010f),v);
    },false);
    // Bright frame round lever and brake.
    auto field=[&](float p,float k){
        const float z=.1700f+.1500f*k,x=p*(.0730f+.0085f*k);
        return P(x,deckY(z)+.0004f,z);
    };
    plate(c,gloss,field,Y,.0022f,.0018f,.24f,60);
    auto rim=outline(field,.24f);
    bead(c,100,10,satin,[&](float t){return rim(t)+Y*.0030f;},[](float){return Y;},.0033f,.0048f,true,.75f);
    // Leather boot: eight gathered panels, stitched along the edges.
    const Vec3 gate=P(.0265f,.5520f,.1780f);
    auto foot=[&](float a){
        const float x=.0265f+.0405f*power(std::cos(a),.45f),z=.1780f+.0590f*power(std::sin(a),.45f);
        return P(x,deckY(z)+.0030f,z);
    };
    auto boot=[&](float a,float v){
        const Vec3 b=foot(a),t=gate+Vec3(std::cos(a)*.0105f,-.0140f,std::sin(a)*.0105f);
        Vec3 p=lerp(b,t,std::pow(v,.80f));
        const float fold=std::sin(PI*v)*(.0042f*std::sin(9*a+2.2f*v)+.0032f*std::sin(17*v+2*a));
        p+=normalizeSafe(Vec3(std::cos(a),.25f,std::sin(a)),Y)*fold;
        p.y=lerpf(b.y,t.y,v)+.0040f*std::sin(PI*v);
        return p;
    };
    skin(c,54,16,hide,[&](float u,float v){return boot(TWO_PI*u,v);},true);
    for(int i=0;i<4;++i) stitch(c,15,[&](float t){return boot(HALF_PI*(i+.5f),.03f+.90f*t);},Vec3(std::cos(HALF_PI*(i+.5f)),.6f,std::sin(HALF_PI*(i+.5f)))*.0008f);
    bead(c,72,8,moulding,[&](float t){return foot(TWO_PI*t)+Y*.0008f;},[](float){return Y;},.0034f,.0030f,true);
    // Hand brake on the driver's side, in a trough of its own.
    auto trough=[&](float p,float k){const float z=.1100f+.0880f*k;return P(-.0480f+.0165f*p,deckY(z)+.0024f,z);};
    plate(c,ink,trough,Y,.0008f,.0006f,.30f,36);
    const Vec3 a=P(-.0480f,.4860f,.0180f),b=P(-.0480f,.5510f,.2030f);
    auto bar=[&](float t){return lerp(a,b,t)+Y*(.0055f*std::sin(PI*t));};
    auto upright=[](float){return Vec3(0,.94f,-.33f);};
    bead(c,16,18,hide,[&](float t){return bar(.05f+.80f*t);},upright,.0135f,.0145f,false,.82f);
    stitch(c,26,[&](float t){return bar(.08f+.74f*t);},Vec3(0,.0142f,-.0050f));
    bead(c,8,18,satin,[&](float t){return bar(.84f+.11f*t);},upright,.0140f,.0150f,false,.82f);
    addCyl(c,bar(.94f),bar(1.02f),.0060f,satin,20);
    disc(c,bar(1.02f),normalize(b-a),.0060f,satin,20);
    bead(c,36,8,hide,[&](float t){const float w=TWO_PI*t;return P(-.0480f+.0190f*std::cos(w),.4880f,.0230f+.0260f*std::sin(w));},[](float){return Y;},.0060f,.0085f,true);
    // Two cups, rubber lined.
    for(float z:{-.0450f,-.1240f}) {
        const Vec3 o=P(.0180f,deckY(z)+.0004f,z);
        sweepArc(o,Y,X,Z,.0375f,0,TWO_PI,56,.0036f,.0034f,satin,c);
        disc(c,o+Y*.0008f,Y,.0360f,ink,44);
        for(float r:{.0290f,.0205f}) sweepArc(o+Y*.0012f,Y,X,Z,r,0,TWO_PI,44,.0008f,.0022f,moulding,c);
        for(int i=0;i<3;++i) {
            const float t=TWO_PI*i/3+.5f;
            pad(c,o+Vec3(std::cos(t)*.0325f,.0030f,std::sin(t)*.0325f),{.0040f,.0030f,.0060f},.0022f,rubber,Quat::rotY(-t));
        }
    }
    // Padded armrest over the bin.
    auto rest=[&](float p,float k){const float z=-.3080f+.1290f*k;return P(p*(.0800f+.003f*k),.5520f+.010f*k-.004f*sq(k),z);};
    skin(c,56,5,soft,[&](float u,float v){
        const float t=TWO_PI*u;
        const Vec3 p=rest(.95f*power(std::cos(t),.30f),.95f*power(std::sin(t),.30f));
        return P(p.x,lerpf(.4700f,p.y-g,v),p.z);
    },true);
    bead(c,64,6,ink,[&](float t){const Vec3 p=outline(rest,.30f,.955f)(t);return p+Y*.0010f;},[](float){return Y;},.0020f,.0016f,true);
    plate(c,hide,rest,Y,.0330f,.0160f,.30f,64);
    for(float s:{-1.f,1.f}) stitch(c,32,[&](float t){return rest(s*.62f,-.80f+1.60f*t)+Y*.0332f;},Y*.0002f);
    plate(c,moulding,[&](float p,float k){return rest(.22f*p,1.012f)+Vec3(0,.0135f+.0060f*k,.0010f);},Z,.0030f,.0020f,.5f,24);
    // Air for the back seat.
    const Vec3 tailN(0,.10f,-1);
    skin(c,20,8,hard,[&](float u,float v){
        const float x=2*u-1;
        return P(x*(deckHalf(zb)+.012f*(1-v)),lerpf(.215f,deckY(zb)-.013f*std::pow(std::fabs(x),6.f),v),zb-.004f*std::sin(PI*v));
    },true);
    for(float s:{-1.f,1.f}) vent(c,[&](float p,float k){return P(s*.0420f+.0330f*p,.4170f+.0260f*k,zb-.0045f);},normalize(tailN),4,.40f);
}
// Origin at the gate, upwards.
void Cab::lever(Mesh& m) {
    addCyl(m,-Y*.040f,Y*.066f,.0068f,satin,24);
    // The neck of the boot goes with the lever and always covers the gathered part below.
    skin(m,40,8,hide,[](float u,float v){
        const float a=TWO_PI*u,r=lerpf(.0110f,.0400f,std::pow(v,1.35f))+.0010f*std::sin(9*a)*std::sin(PI*v);
        return Vec3(std::cos(a)*r,.0200f-.0440f*std::pow(v,.85f),std::sin(a)*r);
    },false);
    addCyl(m,Vec3(0,.0160f,0),Vec3(0,.0250f,0),.0118f,moulding,28);
    sweepArc(Vec3(0,.0245f,0),Y,X,Z,.0112f,0,TWO_PI,32,.0014f,.0014f,satin,m);
    // A drop that leans back into the palm: leather below, bright cap above.
    auto knob=[](float a,float v){
        const float t=v*PI*.92f+.10f,r=.0095f+.0150f*std::pow(std::sin(std::min(PI,t)),.80f);
        const float y=.0500f+.0660f*v,k=.90f;
        return Vec3(r*.95f*power(std::cos(a),k),y,-.0110f*sq(v)+r*1.10f*power(std::sin(a),k));
    };
    skin(m,40,14,hide,[&](float u,float v){return knob(TWO_PI*u,v*.66f);},true);
    skin(m,40,10,satin,[&](float u,float v){return knob(TWO_PI*u,.66f+.34f*v);},true);
    bead(m,40,6,ink,[&](float t){return knob(TWO_PI*t,.66f);},[](float){return Y;},.0010f,.0010f,true);
    stitch(m,22,[&](float t){return knob(-HALF_PI,.06f+.56f*t);},-Z*.0004f);
    disc(m,knob(0,1)*0.f+Vec3(0,.1160f,-.0110f),Y,.0150f,satin,28);
    // Seven gears and reverse, engraved.
    const Quat cap=Quat::rotX(1.12f);
    const Vec3 n=rotate(cap,-Z),up=rotate(cap,Y),o=Vec3(0,.1155f,-.0140f)+n*.0050f;
    addCyl(m,o-n*.0140f,o+n*.0020f,.0152f,satin,36);
    disc(m,o+n*.0020f,n,.0152f,gloss,36);
    sweepArc(o+n*.0020f,n,X,up,.0152f,0,TWO_PI,36,.0012f,.0011f,satin,m);
    const Vec3 p=o+n*.0024f;
    stroke(m,n,p-X*.0096f,p+X*.0096f,.0007f,silver);
    for(int i=0;i<5;++i) {
        const Vec3 e=p+X*((i-2)*.0048f);
        const bool lower=i>0&&i<4;
        stroke(m,n,e+up*.0036f,e-up*(lower?.0036f:0.f),.0007f,silver);
        if(i==0) word(m,cap,e+up*.0066f,"R",.62f,Vec3(1,.10f,.05f));
        else dialNumber(m,cap,e+up*.0066f,2*i-1,.064f,silver);
        if(lower) dialNumber(m,cap,e-up*.0066f,2*i,.064f,silver);
    }
}

// ---- what the seats of the source still lack ----------------------------------------------
void Cab::seats() {
    // Rays against the covers that came with the model, to lay seams on them.
    struct Hit { const Mesh& m; size_t end; } skinOf{c,c.idx.size()};
    auto drop=[&](Vec3 o,Vec3 dir,Vec3 miss) {
        float best=1.e9f;
        for(size_t i=0;i+2<skinOf.end;i+=3) {
            const Vec3 a=c.verts[c.idx[i]].pos,b=c.verts[c.idx[i+1]].pos,e=c.verts[c.idx[i+2]].pos;
            const Vec3 u=b-a,v=e-a,q=cross(dir,v);
            const float det=dot(u,q);
            if(std::fabs(det)<1.e-12f) continue;
            const Vec3 s=o-a;
            const float x=dot(s,q)/det;
            if(x<0||x>1) continue;
            const Vec3 r=cross(s,u);
            const float y=dot(dir,r)/det,t=dot(v,r)/det;
            if(y<0||x+y>1||t<0||t>=best) continue;
            best=t;
        }
        return best<.9f?o+dir*best:miss;
    };
    auto run=[&](std::vector<Vec3> pts,Vec3 lift,float r,Vec3 col,bool dashes) {
        for(size_t i=0;i+1<pts.size();++i) {
            if(lengthSq(pts[i+1]-pts[i])>sq(.030f)) continue;
            const Vec3 a=lerp(pts[i],pts[i+1],dashes?.16f:0.f),b=lerp(pts[i],pts[i+1],dashes?.82f:1.f);
            addCyl(c,a+lift,b+lift,r,col,dashes?3:5);
        }
    };
    std::vector<std::vector<Vec3>> back,sit;
    auto onBack=[&](int n,auto xy){
        std::vector<Vec3> v;
        for(int i=0;i<=n;++i) { const Vec3 p=xy(float(i)/n); v.push_back(drop(P(-.36f+p.x,p.y,.45f),-Z,P(0,-9.f-i,0))); }
        back.push_back(v);
    };
    auto onSeat=[&](int n,auto xz){
        std::vector<Vec3> v;
        for(int i=0;i<=n;++i) { const Vec3 p=xz(float(i)/n); v.push_back(drop(P(-.36f+p.x,.90f,p.z),-Y,P(0,-9.f-i,0))); }
        sit.push_back(v);
    };
    for(float s:{-1.f,1.f}) {
        onBack(52,[&](float t){return Vec3(s*.1395f,lerpf(.385f,.800f,t),0);});
        onBack(34,[&](float t){const float y=lerpf(.672f,.995f,t);return Vec3(s*(std::min(.116f,.062f+(y-.668f)*.36f)+.0045f),y,0);});
        onSeat(54,[&](float t){return Vec3(s*.1245f,0,lerpf(-.180f,.292f,t));});
    }
    onBack(14,[&](float t){return Vec3(lerpf(-.064f,.064f,t),.6635f,0);});
    // Flutes across the middle of the back and of the cushion.
    std::vector<std::vector<Vec3>> flute,fluteSit;
    std::swap(back,flute); std::swap(sit,fluteSit);
    for(int i=0;i<5;++i) onBack(18,[&](float t){return Vec3(lerpf(-.128f,.128f,t),.470f+.036f*i,0);});
    for(int i=0;i<5;++i) onSeat(18,[&](float t){return Vec3(lerpf(-.114f,.114f,t),0,-.080f+.046f*i);});
    for(float side:{-1.f,1.f}) {
        auto turned=[&](std::vector<Vec3> v){ for(auto& p:v) if(side>0) p.x=-p.x; return v; };
        for(auto& v:flute) run(turned(v),Vec3(0,.0003f,.0009f),.00105f,thread,true);
        for(auto& v:fluteSit) run(turned(v),Vec3(0,.0009f,0),.00105f,thread,true);
        for(auto& v:back) run(turned(v),Vec3(0,0,-.0003f),.00150f,moulding,false);
        for(auto& v:sit) run(turned(v),Vec3(0,-.0003f,0),.00150f,moulding,false);
        const float x=side*.36f;
        // Posts of the head rest, frame and rails under the cushion.
        for(float k:{-1.f,1.f}) {
            addCyl(bright,P(x+k*.050f,.985f,-.402f),P(x+k*.050f,1.060f,-.415f),.0062f,polished,16);
            addCyl(c,P(x+k*.050f,1.018f,-.408f),P(x+k*.050f,1.032f,-.410f),.0110f,moulding,18);
            pad(c,P(x+k*.175f,.243f,.030f),{.0190f,.0160f,.2700f},.0050f,hard);
            pad(c,P(x+k*.175f,.262f,.030f),{.0100f,.0060f,.2550f},.0030f,satin);
        }
        pad(c,P(x,.302f,.020f),{.2020f,.0430f,.2350f},.0300f,moulding);
        // Outer valance with the lever for height and the knob for the back.
        const float out=side;
        auto valance=[&](float p,float k){
            const float z=.0250f+out*p*.2500f,f=(z-.025f)/.25f;
            return P(x+out*(.2380f-.010f*sq(f)),.3560f+(.0480f-.010f*f)*k,z);
        };
        plate(c,moulding,valance,X*out,.0100f,.0080f,.34f,48);
        bead(c,10,12,hard,[&](float t){return P(x+out*.2560f,.3640f+.010f*t,-.060f+.160f*t);},[&](float){return X*out;},.0100f,.0055f,false,.7f);
        addCyl(c,P(x+out*.2350f,.4050f,-.170f),P(x+out*.2620f,.4050f,-.170f),.0300f,moulding,36);
        disc(c,P(x+out*.2620f,.4050f,-.170f),X*out,.0300f,moulding,36);
        for(int i=0;i<20;++i) {
            const float a=TWO_PI*i/20;
            addCyl(c,P(x+out*.2380f,.4050f+.0300f*std::cos(a),-.170f+.0300f*std::sin(a)),P(x+out*.2610f,.4050f+.0300f*std::cos(a),-.170f+.0300f*std::sin(a)),.0020f,hard,3);
        }
        sweepArc(P(x+out*.2622f,.4050f,-.170f),X,Y,Z,.0180f,0,TWO_PI,28,.0008f,.0012f,satin,c);
        // Red release on the lock that came with the seat.
        pad(c,P(x-out*.2480f,.4930f,-.0955f),{.0085f,.0040f,.0150f},.0020f,hazard,Quat::rotX(.30f));
    }
}

// ---- floor, toe board, pedals -------------------------------------------------------------
void Cab::footwell() {
    const float fy=.222f;
    skin(c,10,12,carpet,[&](float u,float v){return P((2*u-1)*.640f,fy,lerpf(-.860f,.600f,v));},true);
    skin(c,10,8,carpet,[&](float u,float v){return P((2*u-1)*.640f,lerpf(fy,.600f,v),.600f+.105f*smooth(v*.9f));},true);
    skin(c,8,2,ink,[&](float u,float v){return P((2*u-1)*.700f,lerpf(.560f,.880f,v),.690f+.02f*v);},true);
    for(float s:{-1.f,1.f}) {
        // Sill, kick panel in front of the door, trim behind it.
        skin(c,30,8,carpet,[&](float u,float v){
            const float z=lerpf(-1.260f,.640f,u);
            return P(s*(.610f+.050f*smooth(v*1.4f)),fy+.092f*v,z);
        },s<0);
        skin(c,30,4,moulding,[&](float u,float v){return P(s*(.660f+.150f*v),.3140f+.0100f*std::sin(PI*v),lerpf(-1.262f,.640f,u));},s<0);
        bead(c,24,10,satin,[&](float t){return P(s*.7050f,.3235f,lerpf(-.330f,.330f,t));},[](float){return Y;},.0115f,.0022f,false,.6f);
        skin(c,12,10,moulding,[&](float u,float v){
            const float z=lerpf(.480f,.706f,u);
            return P(s*lerpf(.662f+.010f*u,.700f-.010f*u,smooth(v*1.3f)),lerpf(fy,.640f,v),z);
        },s<0);
        skin(c,3,10,moulding,[&](float u,float v){
            return P(s*lerpf(.724f,.662f+.038f*smooth(v*1.3f),u),lerpf(fy,.560f,v),.480f+.004f*(1-u));
        },s<0);
        // What an open door shows behind the wing: the wall in front of the wheel arch.
        skin(c,6,12,moulding,[&](float u,float v){
            const float y=lerpf(.135f,.640f,v);
            return P(s*lerpf(.600f,.868f+.034f*smooth((y-.165f)/.09f),u),y,.616f+.056f*smooth((y-.400f)/.17f));
        },s>0);
        // Dark ground behind the joint of the back door, it is an open slot in the source.
        skin(c,8,2,ink,[&](float u,float v){
            const float y=lerpf(.300f,.560f,u);
            return P(s*(.815f+.170f*(y-.260f)),y,-1.060f-.840f*(y-.320f)+lerpf(-.075f,.075f,v));
        },s<0);
        skin(c,1,2,ink,[&](float u,float v){return P(s*.815f,lerpf(.250f,.345f,u),lerpf(-1.235f,-.900f,v));},s<0);
        // Ribbed mats with a bound edge.
        for(bool rear:{false,true}) {
            auto rug=[&](float p,float k){
                return rear?P(s*.360f+.200f*p,fy+.0015f,-.620f+.120f*k):P(s*.365f+(.215f-.010f*k)*p,fy+.0015f,.215f+.300f*k);
            };
            plate(c,mat,rug,Y,.0060f,.0040f,.22f,56);
            bead(c,80,6,hide,[&](float t){return outline(rug,.22f,.985f)(t)+Y*.0060f;},[](float){return Y;},.0042f,.0028f,true);
            if(rear) continue;
            for(int i=-6;i<=6;++i) bead(c,8,6,rubber,[&](float t){return rug(i*.105f,-.52f+.98f*t)+Y*.0064f;},[](float){return Y;},.0034f,.0018f);
        }
    }
    // Drilled metal pedals, three of them, and a rest for the left foot.
    const Vec3 brake=d.cab.pedalBrake,gas=d.cab.pedalGas;
    for(int i=0;i<3;++i) {
        const bool throttle=i==2;
        const Vec3 p=(throttle?gas:brake+X*(i?.064f:-.056f))+Vec3(0,.066f,.050f);
        const Quat q=Quat::rotX(.32f);
        const Vec3 n=rotate(q,-Z);
        auto pedal=[&](float a,float b){return p+rotate(q,Vec3((throttle?.0260f:.0360f)*a*(1-.06f*b),(throttle?.0640f:.0370f)*b,0));};
        bead(c,12,10,hard,[&](float t){return p+Vec3(0,.004f+.243f*t,.026f+.040f*t*t);},[](float){return Z;},.0085f,.0070f,false,.7f);
        plate(c,moulding,[&](float a,float b){return pedal(a*1.06f,b*1.05f);},n,.0040f,.0030f,.36f,40);
        plate(bright,polished,[&](float a,float b){return pedal(a,b)+n*.0040f;},n,.0030f,.0018f,.36f,40);
        for(int row=-3;row<=3;++row) for(int k=-1;k<=1;++k) {
            const float y=throttle?row*.255f:row*.40f;
            if(std::fabs(y)>.86f || (!throttle && row%2)) continue;
            const Vec3 o=pedal(k*.56f,y)+n*.0070f;
            addCyl(c,o-n*.001f,o+n*.0022f,.0058f,rubber,14);
            disc(c,o+n*.0022f,n,.0058f,rubber,14);
        }
    }
    auto foot=[&](float a,float b){return P(-.612f+.026f*a,.336f+.100f*b,.588f+.034f*b);};
    plate(c,hard,foot,normalize(Vec3(0,.32f,-1)),.0140f,.0080f,.30f,40);
    for(int i=-3;i<=3;++i) bead(c,4,6,rubber,[&](float t){return foot(-.62f+1.24f*t,i*.24f)+Vec3(0,.0045f,-.0135f);},[](float){return -Z;},.0044f,.0024f);
}

// ---- inside of a door: `rear` is the fixed one behind it ----------------------------------
void Cab::door(Mesh& panel,float s,bool rear) {
    Mesh m;
    const float za=rear?-1.300f:-.552f,zb=rear?-.592f:.612f;
    auto sill=[&](float z){return rear?.960f+(-.55f-z)*.112f:.925f-.083f*z;};
    auto glassX=[&](float z){return rear?.793f-.070f*(-.55f-z):.8085f-.130f*sq(z+.05f)-.012f*smooth((z-.35f)/.2f);};
    const Vec3 n=X*-s;
    // Depth of the card by height: a soft shoulder, a hollow middle, a skirt.
    auto card=[&](float z,float y,float out=0.f){
        const float top=sill(z),k=(y-.300f)/(top-.300f);
        float x=.7520f-.0220f*smooth((k-.70f)/.16f)*(1-smooth((k-.90f)/.12f))-.0060f*std::sin(PI*k);
        x-=.012f*smooth((.42f-k)/.30f);
        if(rear) x-=.010f+.030f*smooth((-1.0f-z)/.3f);
        return P(s*(x-out),y,z);
    };
    const bool flip=s>0; // u forward, v up: du x dv = Z x Y = -X
    auto field=[&](Vec3 col,float y0,float y1,int rows,auto extra){
        skin(m,26,rows,col,[&](float u,float v){
            const float z=lerpf(za,zb,u),lo=y0<0?.300f:y0,hi=y1<0?sill(z):y1;
            const float y=lerpf(lo,hi,v);
            return card(z,y,extra(u,v));
        },!flip);
    };
    field(hard,-1.f,.560f,10,[](float,float){return 0.f;});
    field(soft,.735f,-1.f,14,[](float,float){return 0.f;});
    // Cloth insert, let in along a rising line.
    auto lineLow=[&](float z){return .600f+.020f*smooth((z+.5f)*1.2f);};
    skin(m,26,6,cloth,[&](float u,float v){
        const float z=lerpf(za,zb,u);
        return card(z,lerpf(.556f,.738f,v),-.0040f*std::sin(PI*v));
    },!flip);
    for(float y:{.738f,.558f}) bead(m,44,6,ink,[&](float t){return card(lerpf(za,zb,t),y,.0006f);},[&](float){return n;},.0012f,.0010f);
    stitch(m,76,[&](float t){return card(lerpf(za+.02f,zb-.02f,t),.750f,.0008f);},n*.0004f);
    // Ledge under the glass, ends and foot.
    skin(m,30,4,soft,[&](float u,float v){
        const float z=lerpf(za,zb,u),a=HALF_PI*v;
        const Vec3 p=card(z,sill(z));
        const float x=std::fabs(p.x);
        return P(s*lerpf(x,glassX(z)-.022f,1-std::cos(a)),sill(z)+.0075f*std::sin(a),z);
    },!flip);
    for(float e:{0.f,1.f}) skin(m,6,16,hard,[&](float u,float v){
        const float z=e?zb:za,y=lerpf(.300f,sill(z),v);
        const Vec3 p=card(z,y);
        return P(lerpf(p.x,s*(glassX(z)-.034f),u),y,z-(e?-1:1)*.010f*u);
    },(e<.5f)==(s>0));
    skin(m,26,2,hard,[&](float u,float v){const Vec3 p=card(lerpf(za,zb,u),.300f);return P(lerpf(p.x,s*.800f,v),.300f-.004f*v,p.z);},flip);

    // Arm rest, a shelf that rises to the front and carries the switches.
    const float a0=rear?-1.230f:-.470f,a1=rear?-.690f:.285f;
    auto shelfY=[&](float t){return .618f+.012f*t+.052f*smooth((t-.62f)/.38f);};
    auto reach=[&](float t){return (rear?.050f:.066f)*std::pow(std::sin(PI*(.10f+.83f*t)),.42f);};
    auto rest=[&](float t,float v){
        const float z=lerpf(a0,a1,t),y=shelfY(t),r=reach(t);
        const Vec3 base=card(z,y);
        // v 0..1: from the card over the top, round the edge, back underneath.
        const float q=v*PI;
        const float o=r*power(std::sin(q),.55f),h=.030f*power(std::cos(q),.62f);
        return base+n*(o-.004f)+Y*(h-.026f-(v>.5f?.020f*(v-.5f)*2:0.f));
    };
    skin(m,34,13,soft,rest,flip);
    for(float t:{0.f,1.f}) skin(m,8,6,soft,[&](float u,float v){return lerp(rest(t,.5f*u),rest(t,1-.5f*u),v);},(t<.5f)==(s>0));
    stitch(m,48,[&](float t){return rest(.05f+.88f*t,.40f);},(n+Y)*.0006f);
    // Bright blade along its edge, turning up at the front.
    bead(m,40,10,satin,[&](float t){
        const float k=.34f+.64f*t;
        Vec3 p=rest(k,.52f);
        return p+n*.0030f+Y*(.052f*sq(sq(t)));
    },[&](float){return n;},.0052f,.0034f,false,.8f);
    if(!rear) {
        auto sw=[&](float p,float k){
            const float t=.815f-s*p*.135f,z=lerpf(a0,a1,t);
            const float r=reach(t);
            return card(z,shelfY(t)+.0105f)+n*(.0100f+(r-.018f)*(.5f-.5f*k));
        };
        // The panel lies on the shelf: k is up, towards the glass.
        plate(m,gloss,[&](float p,float k){return sw(p,k);},Y,.0020f,.0014f,.24f,44);
        for(int i=0;i<2;++i) for(int j=0;j<2;++j) {
            const Vec3 o=sw(-s*(-.62f+.62f*i),j?.42f:-.42f)+Y*.0040f;
            pad(m,o,{.0092f,.0040f,.0125f},.0024f,rubber,Quat::rotX(.10f));
            addBox(m,o+Y*.0042f+Z*.0050f,{.0050f,.0004f,.0008f},Quat::rotX(.10f),satin);
        }
        const Vec3 k=sw(-s*.60f,0.f)+Y*.0020f;
        addCyl(m,k,k+Y*.0075f,.0135f,moulding,28);
        disc(m,k+Y*.0075f,Y,.0135f,rubber,28);
        sweepArc(k+Y*.0072f,Y,X,Z,.0128f,0,TWO_PI,28,.0012f,.0012f,satin,m);
    }
    // Leaf-shaped bowl with the inner handle.
    const float hz=rear?-.780f:.155f,hy=rear?.832f:.806f;
    auto bowl=[&](float p,float k){
        const float z=hz-s*p*(.058f-.004f*k),y=hy+.0325f*k*(1+.16f*p*-s)-.004f*p*s;
        return card(z,y,.0020f);
    };
    plate(m,ink,bowl,n,.0010f,.0007f,.62f,48);
    auto lip=outline(bowl,.62f);
    bead(m,72,10,satin,[&](float t){return lip(t)+n*.0020f;},[&](float){return n;},.0032f,.0040f,true,.85f);
    bead(m,18,14,satin,[&](float t){
        const float z=hz+.040f-.076f*t;
        return card(z,hy+.004f-.004f*t,.0070f+.0100f*std::sin(PI*std::min(1.f,.15f+t*.85f)));
    },[&](float){return n;},.0098f,.0042f,false,.7f);
    // Speaker and pocket.
    const float sz=rear?-.720f:.395f,sy=rear?.440f:.440f,sr=rear?.066f:.084f;
    const Vec3 o=card(sz,sy,.0040f);
    addCyl(m,o-n*.030f,o,sr+.009f,hard,56);
    sweepArc(o,n,Y,Z,sr+.004f,0,TWO_PI,60,.0060f,.0062f,moulding,m);
    sweepArc(o+n*.0050f,n,Y,Z,sr,0,TWO_PI,60,.0014f,.0014f,satin,m);
    disc(m,o+n*.0014f,n,sr,ink,48);
    for(int j=-8;j<=8;++j) for(int i=-7;i<=7;++i) {
        const float a=(i+(j&1)*.5f)*sr/7.f,b=j*.87f*sr/7.f;
        if(a*a+b*b>sq(sr*.94f)) continue;
        disc(m,o+Y*b+Z*a+n*.0022f,n,sr*.050f,moulding,5);
    }
    const float p0=rear?-1.220f:-.500f,p1=rear?-.850f:.255f;
    auto pocket=[&](float u,float v){
        const float z=lerpf(p0,p1,u),y=lerpf(.306f,.452f-.020f*u,v);
        return card(z,y,.0060f+.050f*std::pow(std::sin(PI*(.04f+.92f*u)),.35f)*smooth(.35f+v*.9f)*1.f);
    };
    skin(m,40,8,hard,pocket,!flip);
    skin(m,40,2,ink,[&](float u,float v){const Vec3 p=pocket(u,1);return lerp(p,card(p.z,p.y-g-.010f,.001f),v);},!flip);
    bead(m,40,8,moulding,[&](float t){return pocket(t,1)+Y*.0010f;},[](float){return Y;},.0038f,.0034f);
    for(float t:{0.f,1.f}) skin(m,3,8,hard,[&](float u,float v){const Vec3 p=pocket(t,v);return lerp(p,card(p.z,p.y-g),u);},(t<.5f)==(s>0));

    if(!rear) {
        const Vec3 a(.784f,.880f,.332f),b(.742f,.880f,.712f),e(.703f,1.082f,.345f),f(.728f,.965f,.590f);
        auto sail=[&](float u,float v){const Vec3 p=lerp(lerp(a,b,u),lerp(e,f,u),v);return P(s*(p.x-.014f),p.y,p.z);};
        const Vec3 out=normalize(cross(sail(1,0)-sail(0,0),sail(0,1)-sail(0,0)))*(s>0?1.f:-1.f);
        skin(m,12,12,moulding,[&](float u,float v){return sail(u,v)+out*(.0045f*std::sin(PI*u)*std::sin(PI*v));},s<0);
        const Vec3 o=sail(.40f,.36f)+out*.0050f,r=normalize(sail(1,0)-sail(0,0));
        sweepArc(o,out,r,cross(out,r),.0230f,0,TWO_PI,40,.0030f,.0020f,satin,m);
        disc(m,o+out*.0010f,out,.0220f,ink,32);
        for(int j=-3;j<=3;++j) for(int i=-3;i<=3;++i) {
            const float x=(i+(j&1)*.5f)*.0056f,y=j*.0049f;
            if(x*x+y*y<sq(.0195f)) disc(m,o+r*x+cross(out,r)*y+out*.0014f,out,.0016f,moulding,6);
        }
    }
    // Doors belong to the panels, which know nothing of the cabin's materials.
    const uint32_t base=uint32_t(panel.verts.size());
    for(auto& v:m.verts) {
        if(v.uv[0]>-16.f) {
            Cover mat=Cover::Polymer;
            for(const auto& k:d.m.live.covers) if(lengthSq(v.col-k.first)<1.e-7f) mat=Cover(k.second);
            v.uv[0]=-float(mat);
        }
        panel.verts.push_back(v);
    }
    for(uint32_t i:m.idx) panel.idx.push_back(base+i);
}

// ---- the inside of the sheet metal: the same skins turned round, a finger closer -----------
void Cab::lined(const Mesh& source,Mesh& to,Vec3 low,Vec3 high,float gap,const std::function<bool(Vec3)>& keep) {
    const Mesh from=source; // may be the same mesh
    const bool panel=&to!=&c;
    for(size_t i=0;i+2<from.idx.size();i+=3) {
        const SimpleVertex v[]={from.verts[from.idx[i]],from.verts[from.idx[i+1]],from.verts[from.idx[i+2]]};
        const Vec3 mid=(v[0].pos+v[1].pos+v[2].pos)/3.f;
        if(v[0].uv[0]<=-16.f || !keep(mid-Y*g)) continue;
        const Vec3 raw=cross(v[1].pos-v[0].pos,v[2].pos-v[0].pos);
        if(lengthSq(raw)<1.e-13f) continue;
        const Vec3 out=normalize(raw),axis=P(0,.80f,clampf(mid.z,-1.55f,.25f));
        if(dot(out,mid-axis)<0) continue;
        const uint32_t base=uint32_t(to.verts.size());
        const Vec3 col=mid.y-g>1.02f?high:low;
        for(int k:{0,2,1}) {
            SimpleVertex p{};
            Vec3 n=normalizeSafe(v[k].nrm,out);
            if(dot(n,out)<.2f) n=out;
            p.pos=v[k].pos-n*gap; p.nrm=n*-1.f; p.col=col;
            p.uv[0]=panel?-float(Cover::Polymer):p.pos.x; p.uv[1]=p.pos.z;
            to.verts.push_back(p);
        }
        for(uint32_t k:{0u,1u,2u}) to.idx.push_back(base+k);
    }
}

// ---- trims of the front and the middle pillars --------------------------------------------
void Cab::pillars() {
    for(float s:{-1.f,1.f}) {
        auto bend=[](Vec3 a,Vec3 b,Vec3 e,float t){ // through b at .42
            const float k=.42f;
            return a*((t-k)*(t-1)/k)+b*(t*(t-1)/(k*(k-1)))+e*(t*(t-k)/(1-k));
        };
        auto front=[&](float t,float v) {
            t*=1.075f; // its head goes in under the lining
            const Vec3 w=bend({.704f,.880f,.850f},{.672f,1.056f,.568f},{.618f,1.284f,.046f},t);
            const Vec3 b=bend({.752f,.880f,.735f},{.697f,1.057f,.405f},{.648f,1.240f,-.060f},t);
            Vec3 p=lerp(w,b,v)+Vec3(-.80f,-.15f,-.40f)*(.012f+.016f*std::sin(PI*v));
            return P(s*p.x,p.y,p.z);
        };
        skin(c,30,8,post,front,s<0);
        for(float e:{0.f,1.f}) skin(c,30,1,moulding,[&](float u,float v){return front(u,e)+Vec3(s*.60f,.35f,.50f)*(.034f*v);},(e<.5f)==(s>0));
        // Middle pillar: dark up to the sill of the glass, the tone of the lining above it.
        auto mid=[&](float u,float y) {
            const float low=.727f,glass=.796f-.164f*(y-.920f)/.394f-.030f;
            const float x=lerpf(low,glass,smooth((y-.900f)/.070f)),half=lerpf(.062f,.058f,smooth((y-.85f)/.45f))+.034f*std::exp(-sq((y-.975f)/.050f));
            return P(s*(x+.024f*std::pow(std::fabs(2*u-1),5.f)),y,-.588f+half*(2*u-1));
        };
        skin(c,14,12,moulding,[&](float u,float v){return mid(u,lerpf(.300f,.985f,v));},s<0);
        skin(c,14,14,post,[&](float u,float v){return mid(u,lerpf(.985f,1.330f,v));},s<0);
        skin(c,1,10,gloss,[&](float u,float v){ // what the street sees behind the glass
            const float y=lerpf(.930f,1.312f,v);
            return P(s*(.796f-.164f*(y-.920f)/.394f-.026f),y,-.588f+lerpf(.050f,.035f,v)*(2*u-1));
        },s>0);
        bead(c,14,6,ink,[&](float t){return mid(t,.985f);},[&](float){return X*-s;},.0012f,.0008f);
    }
}
// Frame of the hatch: under the long lip of the roof, from the lining to the back window.
void Cab::hatch(const std::function<Vec3(float,float)>& lining) {
    static const float w[]={0,.30f,.45f,.54f,.60f,.66f,.74f,.86f,1.f};
    static const Vec3 q[]={{0,1.3140f,0},{.215f,1.3140f,0},{.330f,1.3130f,0},{.388f,1.3090f,0},{.426f,1.2930f,0},{.452f,1.2660f,0},{.482f,1.2260f,0},{.532f,1.1560f,0},{.600f,1.0500f,0}};
    auto frame=[&](float u,float v) {
        const float x=2*u-1,a=std::fabs(x);
        int i=0;
        while(i<7 && a>w[i+1]) ++i;
        Vec3 p=lerp(q[i],q[i+1],clampf((a-w[i])/(w[i+1]-w[i]),0.f,1.f));
        const float z=lerpf(-1.286f,-1.668f,v),k=(1-smooth(v*7))*(1-smooth((a-.50f)/.14f));
        p.y=lerpf(p.y,lining(p.x,-1.285f).y-g-.001f,k);
        return P(std::copysign(p.x,x),p.y-.006f*std::sin(PI*v),z);
    };
    skin(c,60,14,moulding,frame,true);
    // Back pillars, from the end of the side windows to that frame.
    for(float s:{-1.f,1.f}) {
        auto pillar=[&](float t,float v) {
            const float k=.42f;
            const Vec3 a=Vec3(.706f,.985f,-1.340f)*((t-k)*(t-1)/k)+Vec3(.660f,1.148f,-1.355f)*(t*(t-1)/(k*(k-1)))+Vec3(.640f,1.302f,-1.225f)*(t*(t-k)/(1-k));
            const Vec3 b=frame(.5f+s*.5f*lerpf(1.f,.440f,t),0);
            return lerp(P(s*a.x,a.y,a.z),b,v)+Vec3(-s*.60f,-.25f,.70f)*(.016f*std::sin(PI*v)*(1-sq(sq(t))));
        };
        // Its foot is dark like the trim round it, the light part ends in a straight joint.
        skin(c,6,8,moulding,[&](float t,float v){return pillar(.17f*t,v);},s<0);
        skin(c,20,8,post,[&](float t,float v){return pillar(lerpf(.17f,1.f,t),v);},s<0);
        bead(c,12,6,ink,[&](float v){return pillar(.17f,v);},[](float){return Z;},.0014f,.0010f);
        skin(c,22,3,ink,[&](float t,float v){return pillar(t,v)+Vec3(s*.006f,.002f,-.008f);},s>0);
    }
    bead(c,60,8,hard,[&](float t){return frame(t,.985f);},[](float){return Z;},.0060f,.0070f);
    // Third lamp's cover and the catch of the shelf cords.
    pad(c,P(0,1.3030f,-1.560f),{.0850f,.0080f,.0420f},.0070f,hard);
}

// ---- roof lining and all that hangs from it -----------------------------------------------
void Cab::roof() {
    // Heights under the skin, measured along the middle; it falls off to the sides.
    auto high=[](float z){
        static const float t[]={1.3440f,1.3680f,1.3870f,1.3990f,1.4090f,1.4140f,1.4160f,1.4150f,1.4140f,1.4120f,1.4100f,1.4020f,1.3930f,1.3840f};
        const float k=clampf(-z*10.f,0.f,12.999f);
        const int i=int(k);
        return lerpf(t[i],t[i+1],k-i)+(z>0?-.42f*z:0.f);
    };
    auto lining=[&](float x,float z){
        const float a=std::fabs(x);
        return P(x,high(z)-.024f-.065f*sq(x)-.150f*sq(sq(x))-.10f*sq(std::max(0.f,a-.45f)),z);
    };
    skin(c,28,24,headliner,[&](float u,float v){return lining((2*u-1)*.585f,lerpf(-1.298f,.026f,v));},false);
    hatch(lining);
    for(float s:{-1.f,1.f}) {
        skin(c,34,5,headliner,[&](float u,float v){
            const float z=lerpf(-1.285f,.026f,u),a=HALF_PI*v;
            const Vec3 p=lining(s*.585f,z);
            return p+Vec3(s*.052f*std::sin(a),-.052f*(1-std::cos(a)),0);
        },s>0);
        // Grab handles.
        for(float z:{-.250f,-.900f}) {
            if(s<0 && z>-.5f) continue;
            const Vec3 a=lining(s*.560f,z-.080f)-Y*.012f,b=lining(s*.560f,z+.080f)-Y*.012f;
            bead(c,20,12,post,[&](float t){return lerp(a,b,t)-Y*(.034f*std::pow(std::max(0.f,std::sin(PI*t)),.4f));},[](float){return Y;},.0085f,.0060f,false,.8f);
            for(Vec3 p:{a,b}) pad(c,p+Y*.004f,{.0120f,.0140f,.0150f},.0060f,post);
        }
        // Sun visors folded up against the lining.
        auto visor=[&](float p,float k){
            const float x=s*.315f+.165f*p,z=-.0650f-.0720f*k;
            return lining(x,z)-Y*.0060f;
        };
        plate(c,post,visor,normalize(Vec3(0,-1,-.12f)),.0130f,.0085f,.22f,48);
        plate(c,moulding,[&](float p,float k){return visor(.50f*p,.10f+.55f*k)-Y*.0130f;},-Y,.0008f,.0006f,.20f,32);
        addCyl(c,lining(s*.125f,-.012f)-Y*.010f,lining(s*.155f,-.012f)-Y*.010f,.0052f,moulding,12);
    }
    // Lamps and glasses box over the mirror.
    auto box=[&](float p,float k){return lining(.074f*p,-.120f-.095f*k)-Y*.0010f;};
    plate(c,post,box,-Y,.0160f,.0100f,.26f,48);
    for(float s:{-1.f,1.f}) {
        plate(c,Vec3(.50f,.52f,.53f),[&](float p,float k){return box(s*.52f+.33f*p,-.10f+.42f*k)-Y*.0160f;},-Y,.0014f,.0010f,.34f,28);
        pad(c,box(s*.26f,.70f)-Y*.0168f,{.0100f,.0022f,.0060f},.0014f,moulding);
    }
    // The mirror on its stalk.
    const Vec3 eye=P(0,1.184f,.236f);
    const Quat q=Quat::rotY(.24f)*Quat::rotX(-.10f);
    const Vec3 n=rotate(q,-Z);
    bead(c,14,12,hard,[&](float t){return lerp(eye+Vec3(0,.014f,.012f),P(0,1.246f,.279f),t)+Z*(.006f*std::sin(PI*t));},[](float){return Z;},.0080f,.0085f);
    pad(c,P(0,1.243f,.272f),{.0230f,.0110f,.0260f},.0080f,hard,Quat::rotX(.42f));
    auto shell=[&](float p,float k){return eye+rotate(q,Vec3(.1180f*p,.0345f*k*(1-.10f*sq(p)),0));};
    skin(c,52,6,hard,[&](float u,float v){
        const float a=TWO_PI*u,w=std::cos(HALF_PI*v);
        return shell(power(std::cos(a),.42f)*w,power(std::sin(a),.42f)*w)-n*(.020f*std::sin(HALF_PI*v));
    },false);
    bead(c,64,8,moulding,outline(shell,.42f),[&](float){return n;},.0036f,.0040f,true);
    plate(d.m.shell,Vec3(.39f,.52f,.63f),[&](float p,float k){return shell(.955f*p,.90f*k);},n,.0010f,.0006f,.42f,48);
    // Belts: anchor on the pillar, webbing down to the reel.
    for(float s:{-1.f,1.f}) {
        const Vec3 top=P(s*.657f,1.148f,-.588f),low=P(s*.708f,.420f,-.588f);
        auto strap=[&](float t){return lerp(top,low,t)+Vec3(-s*.012f*std::sin(PI*t),0,.010f*std::sin(PI*t));};
        bead(c,24,8,webbing,strap,[&](float){return Vec3(-s,0,0);},.0235f,.0012f,false,.5f);
        pad(c,top+Vec3(-s*.004f,.010f,0),{.0130f,.0420f,.0280f},.0100f,hard,Quat::rotZ(s*.09f));
        bead(c,10,8,satin,[&](float t){return top+Vec3(-s*.017f,-.018f,lerpf(-.026f,.026f,t));},[](float){return Y;},.0030f,.0036f);
        pad(c,strap(.66f)+Vec3(-s*.004f,0,0),{.0050f,.0250f,.0250f},.0040f,moulding);
        pad(c,strap(.66f)+Vec3(-s*.005f,-.034f,0),{.0016f,.0160f,.0110f},.0010f,satin);
        pad(c,low+Vec3(s*.004f,-.004f,0),{.0110f,.0180f,.0330f},.0060f,hard);
    }
}

// ---- behind the front seats ---------------------------------------------------------------
void Cab::tail() {
    // The bench is part of the source's body: give it the covers of the front seats.
    Mesh& shell=d.m.shell;
    size_t keep=0;
    for(size_t i=0;i+2<shell.idx.size();i+=3) {
        Vec3 lo(9.f),hi(-9.f);
        for(int k=0;k<3;++k) {
            const Vec3 p=shell.verts[shell.idx[i+k]].pos-Y*g;
            lo=Vec3(std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z));
            hi=Vec3(std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z));
        }
        const bool dark=shell.verts[shell.idx[i]].col.x<.10f;
        const float wide=std::max(std::fabs(lo.x),std::fabs(hi.x));
        const bool bench=dark && wide<.648f && hi.y<1.046f && lo.y>.428f && hi.z<-.750f && lo.z>-1.530f;
        // Loose ends of the donor's cabin: seat hinges, belt bolts, one wall of its tub.
        const bool scrap=dark && ((wide<.640f && lo.z>-.520f && hi.z<.130f && hi.y<.610f && lo.y>.290f) ||
            (lo.x>.555f && hi.x<.580f && hi.y<.760f));
        if(bench) {
            const uint32_t base=uint32_t(c.verts.size());
            const Vec3 mid=(lo+hi)*.5f;
            const bool back=mid.z<-1.21f;
            const float ax=std::fabs(mid.x);
            const bool inset=back?(ax>.13f && ax<.53f && mid.y>.560f && mid.y<.880f):(ax<.53f && lo.y>.520f);
            for(int k=0;k<3;++k) {
                SimpleVertex v=shell.verts[shell.idx[i+k]];
                v.col=inset?cloth:hide; v.uv[0]=v.pos.x; v.uv[1]=v.pos.z;
                c.verts.push_back(v); c.idx.push_back(base+k);
            }
        }
        if(bench || scrap) continue;
        for(int k=0;k<3;++k) shell.idx[keep++]=shell.idx[i+k];
    }
    shell.idx.resize(keep);
    // Riser and boxes under and beside the bench.
    skin(c,24,6,carpet,[&](float u,float v){return P((2*u-1)*.660f,lerpf(.220f,.470f,v),-.810f-.020f*v);},false);
    // The body draws in towards the tail and the glass comes down with it.
    auto half=[](float z){const float d=std::max(0.f,-1.75f-z);return .640f-.22f*d-.36f*sq(d);};
    auto brim=[](float z){return lerpf(.960f+(-.55f-z)*.112f+.26f*std::max(0.f,-1.52f-z),.985f,smooth((-1.64f-z)/.09f));};
    // Where the fixed card beside the bench ends; the trim of the boot takes over from its shape.
    auto card=[](float y){
        const float k=(y-.300f)/.744f;
        return .700f-.0220f*smooth((k-.70f)/.16f)*(1-smooth((k-.90f)/.12f))-.0060f*std::sin(PI*std::min(k,1.f))-.012f*smooth((.42f-k)/.30f);
    };
    for(float s:{-1.f,1.f}) {
        skin(c,30,12,moulding,[&](float u,float v){
            const float z=lerpf(-2.180f,-1.286f,u),y=lerpf(.420f,brim(z),v);
            const float x=lerpf(std::min(.655f,half(z)),half(z)+.062f*smooth((z+1.75f)/.35f),v);
            return P(s*lerpf(x,card(y),smooth((z+1.60f)/.30f)),y,z);
        },s<0);
        skin(c,1,10,moulding,[&](float u,float v){const float y=lerpf(.420f,1.040f,v);return P(s*(card(y)+.026f*u),y,-1.286f);},s<0);
        skin(c,2,10,ink,[&](float u,float v){const float y=lerpf(.420f,1.030f,v);return P(s*(card(y)+.024f),y,lerpf(-1.345f,-1.250f,u));},s<0);
        skin(c,20,3,moulding,[&](float u,float v){
            const float z=lerpf(-1.660f,-1.286f,u);
            return P(s*(lerpf(half(z)+.062f*smooth((z+1.75f)/.35f),card(1.044f),smooth((z+1.60f)/.30f))+.040f*v),brim(z)+.006f*std::sin(HALF_PI*v),z);
        },s<0);
        skin(c,8,2,moulding,[&](float u,float v){
            const float z=lerpf(-1.680f,-2.000f,u);
            return P(s*(half(z)+.004f),lerpf(.970f,lerpf(1.064f,1.030f,u),v),z);
        },s>0);
        // Belt for the outer place.
        auto strap=[&](float t){return lerp(P(s*.470f,1.022f,-1.420f),P(s*.585f,.610f,-1.150f),t)+Z*(.030f*std::sin(PI*t));};
        bead(c,18,8,webbing,strap,[](float){return Vec3(0,.35f,1);},.0225f,.0011f,false,.5f);
    }
    skin(c,12,6,hard,[&](float u,float v){return P((2*u-1)*.712f,lerpf(.420f,.995f,v),-1.534f);},false);
    // Shelf over the boot.
    skin(c,30,16,carpet,[&](float u,float v){const float z=lerpf(-1.440f,-2.190f,v);return P((2*u-1)*(half(z)+.012f),1.0020f-.012f*sq(2*u-1)+.004f*std::sin(PI*v)-.020f*smooth((-2.05f-z)/.14f),z);},false);
    bead(c,30,8,hide,[&](float t){return P((2*t-1)*.640f,1.0010f,-1.440f);},[](float){return Y;},.0060f,.0050f);
}

// The donor's exterior stays, turned to the inside where the glass shows it.
void Cab::clear() {
    auto pillars=[](Vec3 p){return p.y>.845f && p.z>-2.26f && p.z<.04f && p.y<1.0f;};
    lined(d.m.shell,c,moulding,headliner,.010f,pillars);
    lined(d.m.panel[PanelRearBumper],c,moulding,headliner,.010f,[&](Vec3 p){
        return pillars(p);
    });
    lined(d.m.panel[PanelTrunk],d.m.panel[PanelTrunk],moulding,moulding,.010f,[](Vec3 p){return p.y>.80f && p.y<1.02f && p.z>-2.30f;});
    for(int side:{PanelDoorL,PanelDoorR})
        lined(d.m.panel[side],d.m.panel[side],moulding,moulding,.010f,[](Vec3 p){return p.y>.86f;});
}

void Cab::build() {
    auto& covers=d.m.live.covers;
    auto is=[&](Vec3 color,Cover what){covers.push_back({color,int(what)});};
    is(ink,Cover::Polymer); is(hard,Cover::Polymer); is(moulding,Cover::Polymer); is(soft,Cover::Hide);
    is(hide,Cover::Hide); is(yoke,Cover::Hide); is(cloth,Cover::Cloth); is(gloss,Cover::Lacquer); is(satin,Cover::Brushed);
    is(carpet,Cover::Cloth); is(mat,Cover::Cloth); is(headliner,Cover::Cloth); is(post,Cover::Polymer); is(thread,Cover::Cloth); is(webbing,Cover::Cloth);
    is(face,Cover::Polymer); is(rubber,Cover::Polymer); is(hazard,Cover::Polymer); is(silver,Cover::Brushed);
    d.m.live.tank=55.f;
    seats();        // first: it lays seams on the covers of the source
    tail();
    clear();
    dashTop();
    binnacle();
    instruments();
    passengerSide();
    stack();
    console();
    footwell();
    door(d.m.panel[PanelDoorL],-1,false);
    door(d.m.panel[PanelDoorR],1,false);
    door(c,-1,true);
    door(c,1,true);
    pillars();
    roof();
    wheel(d.m.steering);
    lever(d.m.lever);
    d.m.live.leverAt=P(.0265f,.5520f,.1780f);
    // Reverse, neutral, then 1-7: odd gears forward, even ones back.
    const Vec3 slots[]={{-.022f,0,.016f},{},{-.011f,0,.016f},{-.011f,0,-.016f},{0,0,.016f},{0,0,-.016f},{.011f,0,.016f},{.011f,0,-.016f},{.022f,0,.016f}};
    for(int i=0;i<12;++i) d.m.live.leverSlot[i]=i<9?slots[i]:slots[8];
}
} // namespace hothatchCab

template<> struct OwnCabin<CarKind::HotHatch> {
    static constexpr Own kind = Own::Whole;
    static void build(Design& d) { hothatchCab::Cab(d).build(); }
    static void body(Design& d) {
        // The source leaves a slot under the duct of the front bumper: one looked through the car.
        if(!d.close) return;
        Mesh& m=d.m.panel[PanelFrontBumper];
        const size_t start=m.verts.size();
        for(float s:{-1.f,1.f}) {
            auto wall=[&](float x,float y){return Vec3(s*x,d.g+y,std::max(1.651f-.742f*std::max(0.f,x-.560f),1.478f));};
            hothatchCab::skin(m,10,3,hothatchCab::ink,[&](float u,float v){return wall(lerpf(.050f,.835f,u),lerpf(.150f,.300f,v));},s<0);
            hothatchCab::skin(m,4,6,hothatchCab::ink,[&](float u,float v){const float y=lerpf(.250f,.530f,v);return wall(lerpf(.760f,.875f-.120f*std::max(0.f,y-.420f),u),y);},s<0);
        }
        cover(m,start,Cover::Polymer);
        // The driver looks at the bonnet a little from below, and it has no underside: the wipers
        // and louvres hung in the air. A dark wall under its rear edge, just outside the glass.
        static const float edge[][3]={{0,.968f,.947f},{.20f,.970f,.947f},{.30f,.967f,.947f},{.35f,.959f,.947f},{.40f,.951f,.947f},{.45f,.939f,.945f},
            {.50f,.923f,.942f},{.55f,.907f,.938f},{.60f,.887f,.935f},{.65f,.862f,.934f},{.70f,.866f,.931f},{.74f,.872f,.901f}};
        const int last=int(sizeof edge/sizeof edge[0])-1;
        Mesh& shell=d.m.shell;
        const size_t under=shell.verts.size();
        for(float s:{-1.f,1.f}) hothatchCab::skin(shell,last,2,hothatchCab::ink,[&](float u,float v){
            const float* e=edge[int(u*last+.5f)];
            const float drop=.105f*v;
            return Vec3(s*e[0],d.g+e[2]-.002f-drop,e[1]+1.25f*drop);
        },s<0);
        cover(shell,under,Cover::Polymer);
    }
};
