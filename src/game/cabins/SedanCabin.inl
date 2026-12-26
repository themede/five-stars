// Sedan: the cabin, after the Mercedes-Benz S-Class of 2013 (the body is that one: four
// bars in the grille, one brow in the lamp). Model assets/cars/executive.glb, empty inside.
//
// Everything is drawn by hand in metres of the body, heights counted from the road and
// put on it by at(). Right-hand pieces are the drawing, left-hand ones their mirror.
namespace sedanCab {
using dialPrint::stroke;
using dialPrint::dialNumber;

// Two-tone: espresso above the wood and on the rim, silk beige below it and on the seats.
const Vec3 espresso(.055f,.036f,.028f), silk(.600f,.474f,.338f), silkCut(.606f,.480f,.344f);
const Vec3 walnut(.185f,.078f,.029f), piano(.009f,.012f,.016f), chrome(.78f,.80f,.84f);
const Vec3 satin(.46f,.47f,.49f), carpet(.082f,.060f,.046f), rug(.098f,.073f,.056f);
const Vec3 lining(.655f,.590f,.490f), plastic(.034f,.030f,.029f), seam(.40f,.305f,.21f);
const Vec3 thread(.66f,.53f,.39f), mesh(.33f,.33f,.34f), webbing(.070f,.052f,.043f);
const Vec3 gun(.150f,.155f,.165f);
// Printed light.
const Vec3 night(.004f,.007f,.014f), frost(.80f,.88f,1.f), dim(.17f,.21f,.28f);
const Vec3 azure(.10f,.36f,.95f), warm(.62f,.33f,.12f), lamp(.95f,.80f,.58f);

// ---- surfaces ---------------------------------------------------------------------------
void face(Mesh& m,uint32_t a,uint32_t b,uint32_t c,bool flip) {
    Vec3 n=cross(m.verts[b].pos-m.verts[a].pos,m.verts[c].pos-m.verts[a].pos);
    if(lengthSq(n)<1.e-16f) return;
    n=normalize(flip?n*-1.f:n);
    if(flip) std::swap(b,c);
    for(uint32_t k:{a,b,c}) { m.idx.push_back(k); m.verts[k].nrm+=n; }
}
// A grid that looks along du x dv. `wrap` welds its last column to the first one, so a
// closed body has no seam in its light.
template<class F>
void skin(Mesh& m,int nu,int nv,Vec3 color,F point,bool flip=false,bool wrap=false) {
    const uint32_t base=uint32_t(m.verts.size()), row=wrap?nu:nu+1;
    for(int j=0;j<=nv;++j) for(uint32_t i=0;i<row;++i) {
        SimpleVertex v{};
        v.pos=point(float(i)/nu,float(j)/nv);
        v.col=color;
        m.verts.push_back(v);
    }
    for(int j=0;j<nv;++j) for(int i=0;i<nu;++i) {
        const uint32_t a=base+j*row+i, b=base+j*row+(wrap?(i+1)%nu:i+1);
        face(m,a,b,b+row,flip);
        face(m,a,b+row,a+row,flip);
    }
}
// A round bead along any curve: chrome, piping, handles.
template<class F>
void tube(Mesh& m,int n,float r,Vec3 color,F path,int sides=7,bool closed=false) {
    std::vector<Vec3> p(n+1), side(n+1), up(n+1);
    for(int i=0;i<=n;++i) p[i]=path(float(i)/n);
    Vec3 last;
    for(int i=0;i<=n;++i) {
        const Vec3 along=normalizeSafe(p[closed?(i+1)%n:std::min(i+1,n)]-p[closed?(i+n-1)%n:std::max(i-1,0)],Z);
        if(!i) last=std::fabs(along.y)<.8f?cross(along,Y):cross(along,X);
        side[i]=normalizeSafe(last-along*dot(last,along),X);
        up[i]=cross(along,side[i]);
        last=side[i];
    }
    skin(m,n,sides,color,[&](float u,float v){
        const int i=int(u*n+.5f);
        const float a=TWO_PI*v;
        return p[i]+(side[i]*std::cos(a)+up[i]*std::sin(a))*r;
    },true);
    if(!closed) for(int i:{0,n}) disc(m,p[i],normalizeSafe(p[i]-p[i?n-1:1],Z),r,color,sides);
}
// A flat or round hoop: half its height along n, half its thickness across.
void hoop(Mesh& m,Vec3 p,Vec3 n,Vec3 x,float r,float high,float thick,Vec3 color,int steps=32,int sides=6) {
    const Vec3 y=cross(n,x);
    skin(m,steps,sides,color,[&](float u,float v){
        const float a=TWO_PI*u,b=TWO_PI*v;
        return p+(x*std::cos(a)+y*std::sin(a))*(r+thick*std::cos(b))+n*(high*std::sin(b));
    },false,true);
}
// Catmull-Rom through every point.
template<size_t N> Vec3 through(const Vec3 (&p)[N],float t) {
    t=saturate(t)*(N-1);
    const int i=std::min(int(t),int(N)-2);
    t-=i;
    const Vec3 b=p[i],c=p[i+1],a=i?p[i-1]:b*2-c,d=i+2<int(N)?p[i+2]:c*2-b;
    return b+((c-a)+(a*2-b*5+c*4-d+(b*3-a-c*3+d)*t)*t)*(.5f*t);
}
// Half a wave over 0..1, flattened by e; exactly nothing at both ends.
float swell(float t,float e=1) {return std::pow(std::max(0.f,std::sin(PI*saturate(t))),e);}
float pw(float x,float e) {return std::copysign(std::pow(std::fabs(x),e),x);}
// The outline of a plate with round corners, i of 4k points, anticlockwise from the right.
Vec3 corner(int i,int k,float w,float h,float r) {
    const int q=(i/k)&3;
    const float a=(q+float(i%k)/(k-1))*HALF_PI;
    return Vec3((q==0||q==3?1:-1)*(w-r)+r*std::cos(a),(q<2?1:-1)*(h-r)+r*std::sin(a),0);
}
// A plate that looks along -Z of q (to the driver; q=rotX(pi/2) looks up), its face at p.
void plate(Mesh& m,Vec3 p,Quat q,float w,float h,float r,float deep,float bevel,Vec3 color,int k=6) {
    r=std::min(r,std::min(w,h)*.999f);
    const int n=4*k, steps=k>4?3:2;
    skin(m,n,2+steps,color,[&](float u,float v){
        const int j=int(v*(2+steps)+.5f);
        const float a=j<2?0.f:(j-2)*HALF_PI/steps, in=bevel*(1-std::cos(a));
        Vec3 o=corner(int(u*n+.5f)%n,k,w-in,h-in,std::max(r-in,.0002f));
        o.z=j==0?deep:bevel*(1-std::sin(a));
        return p+rotate(q,o);
    },true,true);
    const uint32_t c=uint32_t(m.verts.size());
    for(int i=-1;i<n;++i) {
        SimpleVertex v{};
        v.col=color;
        v.pos=p+rotate(q,i<0?Vec3():corner(i,k,w-bevel,h-bevel,std::max(r-bevel,.0002f)));
        m.verts.push_back(v);
    }
    for(int i=0;i<n;++i) face(m,c,c+1+i,c+1+(i+1)%n,true);
}
void frame(Mesh& m,Vec3 p,Quat q,float w,float h,float r,float bead,Vec3 color,int k=6) {
    tube(m,4*k,bead,color,[&](float u){return p+rotate(q,corner(int(u*4*k+.5f)%(4*k),k,w,h,r));},6,true);
}
// A stuffed cushion: a cube blown up to |x|^e+|y|^e+|z|^e=1, with the true normal.
void pillow(Mesh& m,Vec3 p,Vec3 half,float e,Vec3 color,Quat q=flat,int n=9) {
    for(int axis=0;axis<3;++axis) for(float s:{-1.f,1.f}) {
        const uint32_t base=uint32_t(m.verts.size());
        for(int j=0;j<=n;++j) for(int i=0;i<=n;++i) {
            const float a=std::tan((2.f*i/n-1)*.7854f), b=std::tan((2.f*j/n-1)*.7854f);
            Vec3 o=axis==0?Vec3(s,a,b):axis==1?Vec3(b,s,a):Vec3(a,b,s);
            o=o/std::pow(std::pow(std::fabs(o.x),e)+std::pow(std::fabs(o.y),e)+std::pow(std::fabs(o.z),e),1/e);
            SimpleVertex v{};
            v.pos=p+rotate(q,o*half);
            v.nrm=rotate(q,normalizeSafe(Vec3(pw(o.x,e-1)/half.x,pw(o.y,e-1)/half.y,pw(o.z,e-1)/half.z),Y));
            v.col=color;
            m.verts.push_back(v);
        }
        for(int j=0;j<n;++j) for(int i=0;i<n;++i) {
            const uint32_t a=base+j*(n+1)+i;
            uint32_t t[6]={a,a+1,a+n+2,a,a+n+2,a+n+1};
            for(int k=0;k<6;k+=3) {
                if(s<0) std::swap(t[k+1],t[k+2]);
                for(int l=0;l<3;++l) m.idx.push_back(t[k+l]);
            }
        }
    }
}
template<class F> void stitches(Mesh& m,int n,Vec3 out,Vec3 color,F path,float width=.0013f) {
    for(int i=0;i<n;++i) stroke(m,out,path(float(i)/n),path((i+.62f)/n),width,color);
}

// Small print drawn with a pen: points of a 4 x 6 grid in pairs, a gap lifts the pen. p is
// the upper left of the text, a letter is 2.6 mm x 5 mm at mm=1.
void legend(Mesh& m,Vec3 p,Quat q,const char* text,float mm,Vec3 color) {
    static const char* pen[26]={
        "002640 1232","00063645443303 3342413000","4536160501103041","00062644422000","46060040 0333","460600 0333",
        "45361605011030414323","0006 4046 0343","2026","4641301001","0006 460340","060040","0006234640","00064046",
        "100105163645413010","00063645443303","100105163645413010 2240","00063645443303 2340","453616050413334241301001",
        "0646 2620","060110304146","062046","0610243046","0046 0640","062346 2320","06460040"};
    const Vec3 x=rotate(q,X)*(.001f*mm),y=rotate(q,Y)*(.001f*mm),n=rotate(q,-Z);
    for(;*text;++text,p+=x*(*text==' '?2.6f:4.f)) {
        const char* s=*text=='/'?"0046":*text>='A'&&*text<='Z'?pen[*text-'A']:"";
        auto dot=[&](const char* c){return p+x*((c[0]-'0')*.65f)+y*((c[1]-'0')*.8333f-4.f);};
        for(;*s;) {
            if(*s==' ') {++s;continue;}
            if(s[2]&&s[2]!=' ') {
                // skin(), as the common stroke() drops anything this small.
                const Vec3 a=dot(s),b=dot(s+2),e=normalizeSafe(b-a,X)*(.00026f*mm),w=cross(n,e)*1.2f;
                skin(m,1,1,color,[&](float u,float v){return lerp(a-e,b+e,u)+w*(2*v-1);});
            }
            s+=2;
        }
    }
}

// ---- the car ----------------------------------------------------------------------------
struct Cab {
    Design& d;
    Mesh &c,&metal,&glow;
    const float g;
    const VehicleCabinLocal& cab;
    CabinLive& live;
    explicit Cab(Design& design)
        : d(design),c(d.m.cabin),metal(d.m.metal),glow(d.m.glow),g(d.g),cab(d.cab),live(d.m.live) {}
    Vec3 at(float x,float y,float z) const {return Vec3(x,g+y,z);}

    // The displays: their middles, the tilt, half a width and half a height.
    static constexpr float tilt=.30f, half=.1465f, tall=.0565f;
    Vec3 screen(int i) const {return at(i?-.0445f:-.360f,.806f,.468f);}

    // ---- dashboard ------------------------------------------------------------------------
    // Where the upper pad draws back to let the two displays stand in front of it.
    static float niche(float x) {return smooth((x+.590f)/.062f)*smooth((.176f-x)/.062f);}
    // 1 where the wood runs low, under the displays; it climbs to the doors on both sides.
    static float low(float x) {return smooth((x+.622f)/.088f)*smooth((.415f-x)/.300f);}
    static float glassZ(float x) {return .779f-.108f*std::pow(std::fabs(x)/.692f,3.5f);}
    static float knees(float x) {return smooth((x+.60f)/.07f)*smooth((-.11f-x)/.07f);}
    Vec3 lip(float x) const {
        const float end=smooth((std::fabs(x)-.600f)/.145f);
        return at(x,.886f+.020f*niche(x)+.026f*end,.402f+.122f*niche(x)-.014f*end);
    }
    Vec3 roll(float x,float v) const {
        const float a=v*2.25f;
        return lip(x)+Vec3(0,.027f*(std::cos(a)-1),-.027f*std::sin(a));
    }
    Vec3 wood(float x,float v) const {
        const float k=low(x), end=smooth((std::fabs(x)-.640f)/.105f);
        const Vec3 a=at(x,lerpf(.838f,.740f,k),lerpf(.390f,.462f,k)-.012f*end);
        const Vec3 b=at(x,lerpf(.716f,.654f,k),lerpf(.346f,.396f,k)-.006f*end);
        const Vec3 out=normalize(Vec3(0,b.z<a.z?a.z-b.z:.01f,b.y-a.y));
        return lerp(a,b,v)+out*(.009f*std::sin(PI*v)+.002f*std::sin(PI*std::min(1.f,8*v)));
    }
    Vec3 under(float x,float v) const {
        const float k=knees(x), gap=.075f*smooth((.172f-std::fabs(x))/.022f);
        const Vec3 a=wood(x,1);
        const Vec3 p[]={a+Vec3(0,-.007f,.007f),at(x,a.y-g-.020f,a.z-.010f+.012f*k+gap),
                        at(x,lerpf(.640f,.612f,k),lerpf(.330f,.378f,k)+gap),at(x,.560f,lerpf(.338f,.425f,k)+gap),
                        at(x,lerpf(.505f,.535f,k),lerpf(.372f,.500f,k)+.5f*gap),at(x,.492f,.560f)};
        return through(p,v);
    }
    void dashboard() {
        const float W=.746f;
        auto X_=[&](float u){return W*(2*u-1);};
        // Upper pad from the glass to the lip, the roll of its edge and the niche behind the displays.
        skin(c,96,10,espresso,[&](float u,float v){
            const float x=X_(u);
            const Vec3 q=lip(x);
            Vec3 p=lerp(at(x,.957f,glassZ(x)),q,v);
            p.y+=.010f*std::sin(PI*v)*(1-.4f*niche(x));
            return p;
        });
        skin(c,96,8,espresso,[&](float u,float v){return roll(X_(u),v);});
        skin(c,96,6,espresso,[&](float u,float v){
            const float x=X_(u);
            return lerp(roll(x,1),wood(x,0)+Vec3(0,.002f,.004f),v)+Z*(.004f*std::sin(PI*v));
        });
        for(float s:{-1.f,1.f}) stitches(c,s<0?14:62,normalize(Vec3(0,.8f,-.6f)),thread,[&](float t){
            const float x=s<0?lerpf(-.735f,-.600f,t):lerpf(.190f,.735f,t);
            return roll(x,.26f)+Vec3(0,.0008f,-.0006f);
        });
        auto padAt=[&](float x,float v){
            Vec3 p=lerp(at(x,.957f,glassZ(x)),lip(x),v);
            p.y+=.010f*std::sin(PI*v)*(1-.4f*niche(x));
            return p;
        };
        tube(c,84,.0013f,plastic,[&](float u){return padAt(.735f*(2*u-1),.60f)+Y*.0002f;},4);
        for(float v:{.555f,.645f}) stitches(c,130,Y,thread,[&](float t){return padAt(.735f*(2*t-1),v)+Y*.0010f;},.0012f);
        // The band of walnut, a chrome bead on both its edges, a line of light under it.
        skin(c,120,8,walnut,[&](float u,float v){return wood(X_(u),v);});
        for(float v:{0.f,1.f}) tube(metal,120,.0028f,chrome,[&](float u){return wood(X_(u),v)+Vec3(0,v?-.001f:.001f,-.0015f);},6);
        tube(glow,96,.0014f,warm*.55f,[&](float u){return wood(X_(u),1)+Vec3(0,-.0062f,.0010f);},4);
        skin(c,84,14,silk,[&](float u,float v){return under(X_(u),v);});
        skin(c,84,1,plastic,[&](float u,float v){const float x=X_(u);return lerp(wood(x,1)+Vec3(0,.006f,.006f),under(x,.04f)+Vec3(0,-.004f,.012f),v);});
        skin(c,24,3,plastic,[&](float u,float v){const float x=X_(u);return lerp(under(x,1),at(x,.52f,.868f),v);});
        // Its ends, seen when a door is open.
        for(float s:{-1.f,1.f}) skin(c,3,30,espresso,[&](float u,float v){
            const Vec3 p=v<.2f?lerp(at(s*W,.957f,glassZ(W)),lip(s*W),v/.2f):v<.4f?roll(s*W,(v-.2f)/.2f):
                         v<.6f?wood(s*W,(v-.4f)/.2f):under(s*W,(v-.6f)/.4f);
            return lerp(p,Vec3(p.x,p.y,std::max(p.z,.640f)),u);
        },s<0);
        // Defroster slot, the grille of the middle speaker and the light sensor.
        skin(c,60,1,piano,[&](float u,float v){
            const float x=.60f*(2*u-1);
            return at(x,.9600f,glassZ(x)-.030f-.013f*v);
        });
        const Quat top=Quat::rotX(HALF_PI-.10f);
        plate(c,at(-.045f,.9585f,.655f),top,.085f,.030f,.029f,.012f,.003f,plastic);
        for(int j=-3;j<=3;++j) for(int i=-10;i<=10;++i) {
            const float x=.0075f*i+(j&1?.00375f:0),y=.0075f*j;
            if(sq(x/.079f)+sq(y/.026f)<1) disc(c,at(-.045f+x,.9590f-y*.1f,.655f+y),Y,.0022f,piano,6);
        }
        pillow(c,at(.115f,.958f,.700f),{.014f,.007f,.014f},2.2f,piano,flat,5);
        // Glove box: the seam of its lid and the push in the chrome strip.
        for(float x:{.205f,.660f}) tube(c,14,.0014f,plastic,[&](float t){return under(x,.17f+.50f*t)-Z*.0004f;},5);
        tube(c,26,.0014f,plastic,[&](float t){return under(lerpf(.205f,.660f,t),.67f)-Z*.0004f;},5);
        plate(metal,under(.432f,.13f)+Vec3(0,0,-.003f),Quat::rotX(.1f),.022f,.0045f,.0044f,.006f,.0015f,chrome);
        // Side vents in the wood, two pairs in the middle with the clock between them.
        for(float s:{-1.f,1.f}) {
            vent(on(s*.655f,.46f),.036f);
            for(float x:{.0665f,.1405f}) vent(on(s*x,.50f),.0325f);
        }
        clock(on(0,.50f));
        // Light switch and the parking brake left of the wheel, below the vent.
        const Vec3 knob=under(-.655f,.30f);
        const Quat q=Quat::rotX(.05f);
        plate(c,knob-Z*.004f,q,.034f,.030f,.012f,.02f,.003f,piano);
        addCyl(metal,knob-Z*.004f,knob-Z*.018f,.0205f,satin,32);
        disc(c,knob-Z*.0183f,-Z,.018f,piano,30);
        pad(metal,knob-Z*.021f,{.0035f,.016f,.004f},.003f,chrome,Quat::rotZ(.5f));
        for(int i=-2;i<=2;++i) disc(glow,knob+Vec3(.026f*std::sin(.52f*i),.026f*std::cos(.52f*i),-.0046f),-Z,.0011f,i==-1?Vec3(.1f,.9f,.3f):frost,8);
    }
    // A point on the wood with the turn of a plate that lies on it.
    std::pair<Vec3,Quat> on(float x,float v) const {
        const Vec3 p=wood(x,v), t=wood(x,v+.05f)-wood(x,v-.05f), r=wood(x+.01f,v)-wood(x-.01f,v);
        const Vec3 n=normalize(cross(r,t)), y=normalize(t*-1.f);
        return {p,quatFromBasis(normalize(cross(y,n*-1.f)),y,n*-1.f)};
    }
    void vent(std::pair<Vec3,Quat> place,float r) {
        const Vec3 p=place.first;
        const Quat q=place.second;
        const Vec3 n=rotate(q,-Z),x=rotate(q,X),y=rotate(q,Y);
        auto ring=[&](float radius,float depth,float a,float b,Vec3 color,Mesh& m){
            hoop(m,p+n*depth,n,x,radius,a,b,color,radius>.02f?32:20,5);
        };
        disc(c,p+n*.0024f,n,r,piano,44);
        ring(r+.0010f,.004f,.0055f,.0027f,chrome,metal);
        ring(r-.0038f,.0045f,.0040f,.0016f,satin,metal);
        // Turbine blades round a chrome boss.
        for(int i=0;i<12;++i) {
            const float a=TWO_PI*i/12;
            skin(c,2,4,satin*.34f,[&](float u,float v){
                const float b=a+.23f*(u-.5f)+.22f*v;
                return p+(x*std::cos(b)+y*std::sin(b))*(.010f+(r-.0155f)*v)+n*(.0036f+.0042f*u);
            },false);
            skin(c,2,4,satin*.34f,[&](float u,float v){
                const float b=a+.23f*(u-.5f)+.22f*v;
                return p+(x*std::cos(b)+y*std::sin(b))*(.010f+(r-.0155f)*v)+n*(.0034f+.0042f*u);
            },true);
        }
        ring(.0105f,.0070f,.0030f,.0012f,chrome,metal);
        disc(c,p+n*.0078f,n,.0098f,piano,24);
        pad(metal,p+n*.0082f,{.0062f,.0014f,.0010f},.0009f,chrome,q);
    }
    void clock(std::pair<Vec3,Quat> place) {
        const Quat q=place.second;
        const Vec3 n=rotate(q,-Z),x=rotate(q,X),y=rotate(q,Y),p=place.first+n*.0030f;
        const float r=.0235f;
        addCyl(c,p-n*.012f,p,r+.0025f,piano,40);
        disc(glow,p+n*.0003f,n,r,{.010f,.011f,.014f},44);
        sweepArc(p+n*.0008f,n,x,y,r+.0016f,0,TWO_PI,48,.0040f,.0028f,chrome,metal);
        for(int i=0;i<60;++i) {
            const float a=TWO_PI*i/60;
            const Vec3 ray=x*std::sin(a)+y*std::cos(a), o=p+n*.0007f;
            if(i%5) stroke(glow,n,o+ray*(r-.0018f),o+ray*(r-.0030f),.00035f,dim);
            else stroke(glow,n,o+ray*(r-.0018f),o+ray*(r-(i%15?.0056f:.0076f)),i%15?.0010f:.0019f,frost*.72f);
        }
        using L=CabinLive;
        live.hands.push_back({p+n*.0014f,q,L::Reads::Hour12,0,12,0,0,.0125f,.0016f,frost*.8f,false});
        live.hands.push_back({p+n*.0020f,q,L::Reads::Minute,0,60,0,0,.0190f,.0011f,frost*.8f,false});
        disc(metal,p+n*.0030f,n,.0016f,chrome,14);
    }

    // ---- displays -------------------------------------------------------------------------
    void displays() {
        const Quat q=Quat::rotX(tilt);
        const Vec3 n=rotate(q,-Z),y=rotate(q,Y);
        // One frame of piano lacquer carries both, on two feet out of the niche.
        const Vec3 mid=lerp(screen(0),screen(1),.5f);
        const float span=half+.5f*(screen(1).x-screen(0).x)+.0085f;
        plate(c,mid+n*.001f,q,span,tall+.0085f,.013f,.020f,.004f,piano,8);
        frame(metal,mid-n*.0035f,q,span+.0006f,tall+.0091f,.0135f,.0016f,satin,8);
        for(int i:{0,1}) {
            plate(glow,screen(i)+n*.0016f,q,half,tall,.006f,.001f,.0003f,night);
            plate(c,screen(i)-n*.030f-y*.040f,Quat::rotX(-.1f),.055f,.030f,.01f,.05f,.004f,plastic);
        }
        cluster(screen(0)+n*.0021f,q);
        map(screen(1)+n*.0021f,q);
    }
    void cluster(Vec3 o,Quat q) {
        using L=CabinLive;
        const Vec3 n=rotate(q,-Z),up=rotate(q,Y);
        auto p=[&](float x,float y,float z=0){return o+X*x+up*y+n*z;};
        const float reach=2.22f, redline=carSpec(d.kind).engine.redlineRpm;
        // A dusk-blue fade behind the two tubes.
        for(int i=0;i<6;++i) skin(glow,1,1,lerp(Vec3(.012f,.026f,.060f),night,i/5.f),[&](float u,float v){
            return p((2*u-1)*(half-.004f),-tall+.004f+.0085f*(i+1-v),.00005f);
        });
        for(int i:{0,1}) {
            const Vec3 m=p(i?.0885f:-.0885f,.003f,.0002f);
            const float r=.0475f, top=i?8.f:260.f;
            auto ray=[&](float a){return X*std::sin(a)+up*std::cos(a);};
            disc(glow,m,n,r+.0015f,{.006f,.010f,.019f},64);
            sweepArc(m,n,up,X,r+.0016f,-reach-.12f,reach+.12f,64,.0004f,.0012f,{.42f,.48f,.58f},glow);
            sweepArc(m,n,up,X,r-.0010f,-reach-.12f,reach+.12f,64,.0003f,.0005f,azure*.5f,glow);
            const int majors=i?8:13, minors=i?5:2;
            for(int k=0;k<=majors*minors;++k) {
                const float t=float(k)/(majors*minors), a=(2*t-1)*reach;
                const bool hot=i && t*8000>=redline-1, whole=k%minors==0;
                stroke(glow,n,m+ray(a)*(r-.0022f)+n*.0003f,m+ray(a)*(r-(whole?.0085f:.0055f))+n*.0003f,whole?.0015f:.0007f,hot?red:whole?frost:dim*2);
                if(whole) dialNumber(glow,q,m+ray(a)*(r-(i?.0140f:.0155f))+n*.0003f,int(t*top+.5f),i?.165f:k%(2*minors)?.082f:.108f,hot?red:frost);
            }
            legend(glow,m+up*.0085f-X*(i?.0055f:.0065f)+n*.0003f,q,i?"RPM":"KM/H",.95f,dim*2.6f);
            d.m.dial[i]=m+n*.0010f;
            live.hands.push_back({m+n*.0010f,q,i?L::Reads::Rpm:L::Reads::Kmh,0,i?8000.f:260.f,reach,-reach,r-.0075f,.0021f,Vec3(.75f,.88f,1.f),false});
            disc(glow,m+n*.0014f,n,.0052f,{.030f,.036f,.048f},24);
            sweepArc(m+n*.0014f,n,up,X,.0052f,0,TWO_PI,24,.0002f,.0006f,frost*.6f,glow);
        }
        d.m.readout=p(0,.018f,.0006f);
        // Between them: speed in digits, the gear, range, time; fuel and water below the tubes.
        live.texts.push_back({p(0,.018f,.0006f),q,L::Writes::Kmh,.30f,.0125f,frost,false});
        legend(glow,p(-.0065f,.0055f,.0003f),q,"KM/H",.95f,dim*2.6f);
        live.texts.push_back({p(0,-.0135f,.0006f),q,L::Writes::Gear,.26f,.012f,Vec3(.55f,.80f,1.f),false});
        frame(glow,p(0,-.0135f,.0003f),q,.0085f,.0105f,.003f,.0004f,azure*.8f,4);
        live.texts.push_back({p(0,.0465f,.0006f),q,L::Writes::Clock,.105f,.0048f,frost*.8f,false});
        live.texts.push_back({p(-.0045f,-.0365f,.0006f),q,L::Writes::Range,.115f,.0050f,frost*.8f,false});
        legend(glow,p(.0075f,-.0345f,.0003f),q,"KM",.9f,dim*2.6f);
        stroke(glow,n,p(-.030f,.0385f,.0003f),p(.030f,.0385f,.0003f),.0004f,azure*.6f);
        stroke(glow,n,p(-.030f,-.0285f,.0003f),p(.030f,-.0285f,.0003f),.0004f,azure*.6f);
        L::Bar fuel;
        fuel.from=p(.068f,-.0500f,.0005f); fuel.to=p(.108f,-.0500f,.0005f); fuel.rot=q;
        fuel.reads=L::Reads::Fuel; fuel.count=10; fuel.size=Vec3(.0016f,.0014f,.001f);
        fuel.tint=frost*.8f; fuel.off=dim*.35f;
        live.bars.push_back(fuel);
        L::Bar water=fuel;
        water.from=p(-.108f,-.0500f,.0005f); water.to=p(-.068f,-.0500f,.0005f);
        water.reads=L::Reads::Coolant; water.lo=40; water.hi=130; water.warnAt=115;
        live.bars.push_back(water);
        legend(glow,p(.1115f,-.0485f,.0003f),q,"F",.8f,dim*2.6f);
        legend(glow,p(.0620f,-.0485f,.0003f),q,"E",.8f,dim*2.6f);
        legend(glow,p(-.0645f,-.0485f,.0003f),q,"H",.8f,dim*2.6f);
        legend(glow,p(-.1140f,-.0485f,.0003f),q,"C",.8f,dim*2.6f);
        const L::Tells tells[]={L::Tells::Lights,L::Tells::Brake,L::Tells::Abs,L::Tells::Traction};
        for(int i=0;i<4;++i) live.lamps.push_back({p((i-1.5f)*.0150f,-.0490f,.0006f),q,tells[i],.105f});
        live.tank=70;
    }
    // The town from above, the way to go through it, and the bar of the music under it.
    void map(Vec3 o,Quat q) {
        const Vec3 n=rotate(q,-Z),up=rotate(q,Y);
        auto p=[&](float x,float y,float z=0){return o+X*x+up*y+n*z;};
        auto box=[&](float x0,float x1,float y0,float y1,Vec3 color,float z){
            skin(glow,1,1,color,[&](float u,float v){return p(lerpf(x0,x1,u),lerpf(y1,y0,v),z);});
        };
        const float L=-half+.004f,R=half-.004f,B=-.036f,T=.044f;
        box(L,R,B,T,{.010f,.017f,.030f},.0001f);
        // Blocks between streets that lean a little, cut by one avenue at a slant.
        for(int j=0;j<7;++j) for(int i=0;i<15;++i) {
            const float x=L+.003f+.0190f*i,y=B+.002f+.0114f*j;
            const float w=.0166f,h=.0090f,lean=.0016f*(j&1);
            const float cut=(x+.5f*w)*.62f-(y+.5f*h);
            if(std::fabs(cut+.004f)<.0085f || x+w+lean>R) continue;
            const bool park=(i==10||i==11)&&j>3;
            box(x+lean,x+lean+w,y,std::min(y+h,T-.001f),park?Vec3(.012f,.050f,.026f):Vec3(.026f,.036f,.056f)*(1+.35f*((i*7+j*5)%3)),.0002f);
        }
        skin(glow,1,1,{.012f,.045f,.105f},[&](float u,float v){return p(lerpf(L,L+.028f+.006f*v,u),lerpf(T,B,v),.0003f);});
        const Vec3 way[]={{-.020f,-.036f,0},{-.020f,-.0118f,0},{-.0175f,-.0065f,0},{.034f,.0245f,0},{.0375f,.030f,0},{.0375f,.044f,0}};
        for(int i=0;i<5;++i) {
            stroke(glow,n,p(way[i].x,way[i].y,.0004f),p(way[i+1].x,way[i+1].y,.0004f),.0040f,{.02f,.10f,.32f});
            stroke(glow,n,p(way[i].x,way[i].y,.0005f),p(way[i+1].x,way[i+1].y,.0005f),.0024f,azure);
        }
        disc(glow,p(-.020f,-.020f,.0006f),n,.0050f,{.05f,.12f,.30f},24);
        for(float s:{-1.f,1.f}) skin(glow,1,1,frost,[&](float u,float v){
            return p(-.020f+s*.0036f*v*u,-.0155f-.0078f*v+.0022f*(1-u)*v,.0007f);
        },s<0);
        // The card of the next turn.
        box(L+.004f,L+.060f,.012f,T-.004f,{.018f,.026f,.040f},.0008f);
        stroke(glow,n,p(L+.013f,.018f,.0010f),p(L+.013f,.030f,.0010f),.0024f,frost);
        stroke(glow,n,p(L+.0118f,.030f,.0010f),p(L+.024f,.030f,.0010f),.0024f,frost);
        for(float s:{-1.f,1.f}) stroke(glow,n,p(L+.0245f,.030f,.0010f),p(L+.0195f,.030f+s*.0048f,.0010f),.0020f,frost);
        dialNumber(glow,q,p(L+.040f,.029f,.0010f),250,.17f,frost);
        legend(glow,p(L+.0485f,.0305f,.0010f),q,"M",1.f,dim*2.6f);
        legend(glow,p(L+.030f,.0205f,.0010f),q,"PARK AVE",.9f,dim*2.8f);
        // Tabs above, music below.
        box(L,R,T,tall-.003f,{.012f,.018f,.028f},.0002f);
        const char* tab[]={"NAVI","RADIO","MEDIA","TEL","SEATS","CAR"};
        for(int i=0;i<6;++i) legend(glow,p(L+.010f+.0465f*i,.0510f,.0004f),q,tab[i],.95f,i?dim*2.2f:frost);
        stroke(glow,n,p(L+.009f,.0455f,.0005f),p(L+.027f,.0455f,.0005f),.0010f,azure);
        box(L,R,-tall+.003f,B,{.012f,.018f,.028f},.0002f);
        stroke(glow,n,p(-.030f,-.0435f,.0004f),p(.090f,-.0435f,.0004f),.0014f,dim*.7f);
        stroke(glow,n,p(-.030f,-.0435f,.0005f),p(.022f,-.0435f,.0005f),.0014f,frost);
        disc(glow,p(.022f,-.0435f,.0006f),n,.0019f,frost,14);
        legend(glow,p(L+.010f,-.0435f,.0004f),q,"NIGHT TRAIN",.95f,frost);
        for(int i=0;i<9;++i) {
            const float h=.0015f+.0030f*std::fabs(std::sin(2.1f*i+.6f));
            box(.103f+.0036f*i,.1055f+.0036f*i,-.0480f,-.0480f+2*h,azure*.8f,.0004f);
        }
    }

    // ---- wheel ----------------------------------------------------------------------------
    // Its own frame: +X to the driver's left, +Y up, +Z to him.
    void wheel() {
        Mesh& w=d.m.steering;
        const float R=cab.wheelRadius-.0035f;
        auto rim=[&](float a,float b,float lift=0) {
            const float thumb=bell((std::fabs(a)-1.20f)*7);
            const Vec3 ray=X*std::sin(a)+Y*std::cos(a);
            return ray*(R-.0015f*thumb+(.0135f+.0014f*thumb+lift)*std::cos(b))+Z*((.0155f+.0014f*thumb+lift)*std::sin(b));
        };
        // Leather where the hands are, walnut above and below, a chrome ring at each joint.
        const float joint[]={-2.42f,-.74f,.74f,2.42f,TWO_PI-2.42f};
        for(int i=0;i<4;++i) {
            const float a0=joint[i],a1=joint[i+1];
            const int n=int((a1-a0)*17);
            skin(w,n,16,i&1?walnut:espresso,[&](float u,float v){return rim(lerpf(a0,a1,u),v*TWO_PI);},true);
            tube(w,20,.0011f,chrome,[&](float t){return rim(a0,t*TWO_PI,.0004f);},5,true);
            if(!(i&1)) for(int k=0;k<int((a1-a0)*24);++k) {
                const float a=a0+.02f+k/24.f;
                stroke(w,rim(a,2.5f)-rim(a,2.5f+PI),rim(a,2.42f,.0004f),rim(a+.018f,2.58f,.0004f),.0012f,thread);
            }
        }
        // Column shroud behind it and the boss.
        addCyl(w,-Z*.050f,-Z*.004f,.050f,plastic,36);
        // Spokes: a chrome wing with the switch block let into it.
        for(float s:{-1.f,1.f}) {
            auto wing=[&](float u,float v) {
                const float h=lerpf(.036f,.0205f,smooth(u*1.15f));
                return Vec3(s*lerpf(.060f,.1715f,u),lerpf(-.012f,-.004f,u)+h*(1-2*v)-.006f*std::sin(PI*u),
                            .013f-.008f*u+.007f*std::sin(PI*v));
            };
            skin(w,16,8,satin,wing,s>0);
            for(float e:{0.f,1.f}) skin(w,16,2,plastic,[&](float u,float v){return wing(u,e)-Z*(.020f*v);},(s>0)!=(e<.5f));
            skin(w,16,2,plastic,[&](float u,float v){Vec3 p=wing(u,v);p.z=-.008f-.006f*u;return p;},s<0);
            for(float e:{0.f,1.f}) tube(w,14,.0019f,chrome,[&](float t){return wing(.10f+.88f*t,e)+Z*.0006f;},6);
            // The keys: a rocker each way round a middle one, and two by the rim.
            const Quat q=Quat::rotY(PI)*Quat::rotZ(s*.05f);
            const Vec3 o(s*.1115f,-.0125f,.0205f);
            plate(w,o,q,.0300f,.0205f,.0095f,.010f,.0016f,piano);
            frame(w,o+Z*.0002f,q,.0302f,.0207f,.0096f,.0010f,chrome);
            for(int i=0;i<4;++i) {
                const float a=i*HALF_PI;
                const Vec3 dir(std::sin(a),std::cos(a),0), k=o+Vec3(-s*.0085f,0,0)+dir*.0092f;
                plate(w,k+Z*.0020f,q,i&1?.0042f:.0068f,i&1?.0068f:.0042f,.0020f,.003f,.0008f,plastic,4);
                stroke(w,Z,k+Z*.0022f-cross(dir,Z)*.0018f,k+Z*.0022f+cross(dir,Z)*.0018f,.0007f,chrome);
            }
            plate(w,o+Vec3(-s*.0085f,0,.0024f),q,.0040f,.0040f,.0036f,.003f,.0008f,satin,4);
            for(float y:{-.0085f,.0085f}) {
                plate(w,o+Vec3(s*.0165f,y,.0020f),q,.0078f,.0060f,.0022f,.003f,.0008f,plastic,4);
                stroke(w,Z,o+Vec3(s*.0165f-.0022f,y,.0022f),o+Vec3(s*.0165f+.0022f,y,.0022f),.0008f,chrome);
                stroke(w,Z,o+Vec3(s*.0165f,y-.0022f,.0022f),o+Vec3(s*.0165f,y+.0022f,.0022f),.0008f,y>0?chrome:plastic);
            }
        }
        // The pad: broad shoulders, a chin; the clasp of satin metal runs round the chin.
        auto outline=[&](float a,float grow=0) {
            const float cs=std::cos(a),sn=std::sin(a);
            const float h=sn>0?.0520f:.0690f;
            Vec3 p(( .0830f+grow)*pw(cs,.62f),(h+grow)*pw(sn,.74f)-.006f,0);
            p.x*=1+1.9f*p.y;
            return p;
        };
        auto cushion=[&](float u,float v) {
            const float r=1-v;
            Vec3 p=outline(TWO_PI*u)*r;
            p.z=.0440f-.0085f*r*r-.0195f*std::pow(r,12.f)+.0016f*bell((r-.62f)*9);
            return p;
        };
        skin(w,64,18,espresso,cushion,false,true);
        skin(w,64,4,espresso,[&](float u,float v){Vec3 p=outline(TWO_PI*u);p.z=lerpf(-.004f,.0160f,v);return p*Vec3(.985f+.015f*v,.985f+.015f*v,1);},false,true);
        auto clasp=[&](float t,float b) {
            const float a=PI+.20f+t*(PI-.40f), end=swell(t,.35f);
            const Vec3 p=outline(a,.0052f), q=outline(a,.0052f+.0085f*end);
            Vec3 o=lerp(p,q,.5f-.5f*std::cos(b));
            o.z=.0165f+.0062f*std::sin(b);
            return o;
        };
        skin(w,48,10,satin,[&](float u,float v){return clasp(u,v*TWO_PI);},true);
        tube(w,48,.0010f,chrome,[&](float t){return clasp(t,1.35f)+Z*.0004f;},5);
        // An emblem of nobody: a ring with three bars, each shorter than the one above.
        const Vec3 e(0,.004f,.0445f);
        disc(w,e+Z*.0002f,Z,.0145f,piano,36);
        sweepArc(e+Z*.0004f,Z,X,Y,.0145f,0,TWO_PI,40,.0014f,.0015f,chrome,w);
        for(int i=0;i<3;++i) {
            const float x=.0086f-.0026f*i,y=.0046f-.0046f*i;
            stroke(w,Z,e+Vec3(-x,y,.0008f),e+Vec3(x,y,.0008f),.0020f,chrome);
        }

        // The column with its stalks stands still: indicators left, the selector right.
        const Vec3 axis=rotate(cab.wheelRot,Z), hub=cab.wheelHub;
        auto local=[&](float x,float y,float z){return hub+rotate(cab.wheelRot,Vec3(-x,y,z));};
        const Quat lean=cab.wheelRot;
        pillow(c,hub-axis*.130f-Y*.006f,{.062f,.054f,.085f},5,plastic,lean);
        addCyl(c,hub-axis*.10f,hub-axis*.30f,.045f,plastic,24);
        for(float s:{-1.f,1.f}) {
            const Vec3 stem[]={local(s*.045f,.018f,-.082f),local(s*.110f,.024f,-.078f),local(s*.170f,.030f,-.066f)};
            tube(c,10,.0058f,plastic,[&](float t){return through(stem,t);},10);
            const Vec3 a=stem[1],b=stem[2],dir=normalize(b-a);
            addCyl(c,a+dir*.014f,b,.0098f,plastic,16);
            sweepArc(b-dir*.010f,dir,Y,normalize(cross(dir,Y)),.0099f,0,TWO_PI,20,.0014f,.0010f,chrome,metal);
            addCyl(metal,b,b+dir*.007f,.0088f,s>0?satin:chrome,16);
            disc(s>0?c:metal,b+dir*.0072f,dir,.0086f,s>0?piano:chrome,16);
        }
        const Vec3 low[]={local(-.045f,-.022f,-.082f),local(-.095f,-.034f,-.078f),local(-.135f,-.044f,-.070f)};
        tube(c,8,.0052f,plastic,[&](float t){return through(low,t);},9);
        // Shift paddles behind the spokes turn with the wheel.
        for(float s:{-1.f,1.f}) skin(w,8,10,gun,[&](float u,float v){
            return Vec3(s*(.118f+.022f*u+.006f*std::sin(PI*v)),lerpf(.034f,-.034f,v),-.0250f-.004f*u);
        },s>0),skin(w,8,10,gun,[&](float u,float v){
            return Vec3(s*(.118f+.022f*u+.006f*std::sin(PI*v)),lerpf(.034f,-.034f,v),-.0285f-.004f*u);
        },s<0);
    }

    // ---- console --------------------------------------------------------------------------
    // The wood falls from under the vents in one sweep and runs level between the seats.
    Vec3 spine(float t) const {
        const Vec3 p[]={at(0,.652f,.398f),at(0,.640f,.372f),at(0,.594f,.350f),at(0,.558f,.322f),at(0,.534f,.262f),
                        at(0,.520f,.170f),at(0,.512f,.070f),at(0,.508f,-.040f),at(0,.506f,-.110f)};
        return through(p,t);
    }
    static float girth(float t) {return .1255f+.022f*sq(sq(1-t));}
    // A point of its top: x to the right, and the turn of a plate lying there.
    Vec3 deck(float x,float t) const {return spine(t)+X*x-Y*(.0045f*sq(x/girth(t)));}
    std::pair<Vec3,Quat> lie(float x,float t) const {
        const Vec3 a=spine(t+.012f)-spine(t-.012f);
        return {deck(x,t),Quat::rotX(std::atan2(-a.z,-a.y))};
    }
    void console() {
        skin(c,20,64,walnut,[&](float u,float v){return deck((2*u-1)*girth(v),v);});
        for(float s:{-1.f,1.f}) {
            tube(metal,60,.0030f,chrome,[&](float t){return deck(s*girth(t),t)+Vec3(s*.0012f,-.0008f,0);},7);
            tube(glow,48,.0012f,warm*.45f,[&](float t){return deck(s*girth(t),t)+Vec3(s*.0022f,-.0062f,0);},4);
            // Soft flanks down to the carpet.
            skin(c,48,10,silk,[&](float u,float v){
                Vec3 p=deck(s*girth(u),u);
                const float drop=p.y-g-.200f;
                return p+Vec3(s*(.002f+.010f*std::sin(PI*std::min(1.f,1.6f*v))-.012f*v),-.007f-(drop-.007f)*v,.030f*v*(1-u));
            },s>0);
        }
        // Climate: a lacquer strip with a row of chrome toggles, small windows at its ends.
        {
            const auto k=lie(0,.200f);
            const Vec3 n=rotate(k.second,-Z),y=rotate(k.second,Y);
            const Vec3 o=k.first+n*.0045f;
            plate(c,o,k.second,.1240f,.0175f,.0060f,.012f,.002f,piano);
            frame(metal,o-n*.0012f,k.second,.1242f,.0177f,.0061f,.0011f,chrome);
            for(int i=-3;i<=3;++i) {
                if(!i) continue;
                const Vec3 a=o+X*(.0205f*i+(i<0?.0035f:-.0035f));
                plate(metal,a+n*.0052f-y*.0010f,k.second*Quat::rotX(.22f),.0078f,.0105f,.0022f,.006f,.0016f,chrome,4);
                stroke(glow,n,a+y*.0133f-X*.0022f+n*.0004f,a+y*.0133f+X*.0022f+n*.0004f,.0007f,i==-2?azure:dim*2);
            }
            // The hazard key between them.
            plate(c,o+n*.0036f,k.second,.0098f,.0100f,.0026f,.005f,.0012f,plastic,4);
            const Vec3 a=o+n*.0039f;
            for(int i=0;i<3;++i) {
                auto tip=[&](int j){return a+(X*std::sin(j*TWO_PI/3)+y*std::cos(j*TWO_PI/3))*.0058f-y*.0010f;};
                stroke(glow,n,tip(i),tip(i+1),.0012f,red);
            }
            for(float s:{-1.f,1.f}) {
                const Vec3 w=o+X*(s*.0950f)+n*.0005f;
                plate(glow,w,k.second,.0205f,.0120f,.0030f,.0003f,.0001f,night,4);
                dialNumber(glow,k.second,w-X*.004f+n*.0003f,s<0?21:22,.215f,frost);
                disc(glow,w+X*.0068f+y*.0045f+n*.0003f,n,.0010f,frost,8);
                legend(glow,w+X*.0095f+y*.0042f+n*.0003f,k.second,"C",.95f,frost);
            }
        }
        // Radio, media, telephone, stations; the roller of the volume in the middle.
        {
            const auto k=lie(0,.335f);
            const Vec3 n=rotate(k.second,-Z);
            const Vec3 o=k.first+n*.0030f;
            plate(c,o,k.second,.0880f,.0115f,.0050f,.010f,.0018f,piano);
            frame(metal,o-n*.0010f,k.second,.0882f,.0117f,.0051f,.0010f,chrome);
            for(int i=0;i<6;++i) {
                const Vec3 a=o+X*((i<3?-.0730f:.0230f)+.0250f*(i%3))+n*.0022f;
                plate(c,a,k.second,.0112f,.0078f,.0020f,.004f,.0012f,plastic,4);
                static const char* say[]={"NAVI","RADIO","MEDIA","TEL","SEEK","MUTE"};
                float x=0; for(const char* q=say[i];*q;++q) x+=.0016f;
                legend(glow,a-X*(x-.0002f)+n*.0003f+rotate(k.second,Y)*.0004f,k.second,say[i],.80f,frost*.8f);
            }
            addCyl(metal,o-X*.0085f+n*.001f,o+X*.0085f+n*.001f,.0078f,satin,24);
            for(int i=-3;i<=3;++i) addCyl(metal,o+X*(.0024f*i-.0004f)+n*.001f,o+X*(.0024f*i+.0004f)+n*.001f,.0083f,chrome,20);
        }
        // The lid of wood over the cup holders: its joint, and the chrome lip to push.
        {
            auto edge=[&](float a){
                const Vec3 k=corner(int(a*40+.5f)%40,10,.0880f,.125f,.018f);
                return deck(k.x,.565f-k.y)+Y*.0006f;
            };
            tube(c,40,.0013f,piano,edge,5,true);
            const auto k=lie(0,.675f);
            plate(metal,k.first+Y*.0030f,k.second,.0300f,.0042f,.0040f,.005f,.0016f,chrome);
        }
        // The controller: a knurled dial under a bridge for the palm, with keys on both sides.
        {
            const auto k=lie(0,.775f);
            const Vec3 o=k.first;
            plate(c,o+Y*.0020f,k.second,.0980f,.0640f,.0300f,.012f,.0024f,piano,8);
            frame(metal,o+Y*.0008f,k.second,.0982f,.0642f,.0301f,.0014f,chrome,8);
            const Vec3 r=o+Vec3(0,.002f,.030f);
            addCyl(metal,r,r+Y*.017f,.0235f,satin,48);
            for(int i=0;i<40;++i) {
                const float a=TWO_PI*i/40;
                addCyl(metal,r+Vec3(.0236f*std::sin(a),.002f,.0236f*std::cos(a)),r+Vec3(.0236f*std::sin(a),.0150f,.0236f*std::cos(a)),.0009f,chrome,5);
            }
            sweepArc(r+Y*.0165f,Y,X,Z,.0222f,0,TWO_PI,44,.0014f,.0020f,chrome,metal);
            disc(c,r+Y*.0174f,Y,.0212f,piano,40);
            // The palm rest: a stuffed bridge on one foot that hangs over the rear of the dial,
            // a chrome band round it and a small lacquer pad for the finger on top.
            const Vec3 h=o+Vec3(0,.0375f,-.0200f);
            const Quat bow=Quat::rotX(.10f);
            pillow(c,o+Vec3(0,.012f,-.0360f),{.0300f,.0240f,.0200f},5,piano,flat,6);
            pillow(c,h,{.0400f,.0155f,.0400f},3.4f,espresso,bow,10);
            tube(metal,48,.0014f,chrome,[&](float u){
                const float a=TWO_PI*u;
                return h+rotate(bow,Vec3(.0402f*pw(std::cos(a),2/3.4f),-.0030f,.0402f*pw(std::sin(a),2/3.4f)));
            },5,true);
            const Quat up=bow*Quat::rotX(HALF_PI);
            plate(c,h+rotate(bow,Vec3(0,.0160f,.0015f)),up,.0215f,.0185f,.0060f,.003f,.0008f,piano);
            frame(metal,h+rotate(bow,Vec3(0,.0157f,.0015f)),up,.0217f,.0187f,.0061f,.0007f,satin);
            for(float s:{-1.f,1.f}) for(int i=0;i<3;++i) {
                const Vec3 a=o+Vec3(s*(.0690f-.0030f*(i==1?0.f:1.f)),.0052f,.0300f-.0290f*i);
                plate(metal,a,Quat::rotX(HALF_PI),.0148f,.0100f,.0028f,.005f,.0016f,chrome,4);
                stroke(c,Y,a+Vec3(-.0045f,.0003f,.001f),a+Vec3(.0045f,.0003f,.001f),.0012f,piano);
                if(i) stroke(c,Y,a+Vec3(0,.0003f,-.0035f),a+Vec3(0,.0003f,.0035f),.0012f,piano);
            }
        }
        armrest();
    }
    void armrest() {
        // Two lids that open like wings, on a box that reaches back to the rear seats.
        const float front=-.102f,back=-.455f,mid=.5f*(front+back),len=.5f*(front-back);
        pad(c,at(0,.378f,mid-.004f),{.1235f,.180f,len-.004f},.018f,silk);
        plate(metal,at(0,.5535f,mid),Quat::rotX(HALF_PI),.1262f,len+.001f,.018f,.0060f,.0015f,chrome,6);
        for(float s:{-1.f,1.f}) {
            pillow(c,at(s*.0625f,.5790f,mid),{.0615f,.0265f,len-.002f},6.5f,espresso,flat,14);
            stitches(c,34,Y,thread,[&](float t){return at(s*.0150f,.6052f,lerpf(front-.026f,back+.026f,t));},.0012f);
        }
        plate(metal,at(0,.5850f,front+.0010f),flat,.0130f,.0055f,.0020f,.004f,.0014f,chrome,4);
        // Its rear end: two more round vents, their own climate panel, a drawer of wood.
        const float z=back+.004f;
        plate(c,at(0,.420f,z-.010f),flat,.1150f,.115f,.020f,.020f,.004f,piano,8);
        for(float s:{-1.f,1.f}) vent({at(s*.052f,.492f,z-.0105f),flat},.0330f);
        plate(c,at(0,.4260f,z-.0125f),flat,.0960f,.0165f,.0050f,.004f,.0016f,plastic);
        for(int i=-2;i<=2;++i) if(i) plate(metal,at(.0250f*i,.4260f,z-.0165f),flat,.0082f,.0085f,.0020f,.004f,.0014f,chrome,4);
        plate(glow,at(0,.4260f,z-.0128f),flat,.0130f,.0095f,.0020f,.0002f,.0001f,night,4);
        dialNumber(glow,flat,at(0,.4260f,z-.0131f),21,.17f,frost);
        plate(c,at(0,.3560f,z-.0125f),flat,.0980f,.0400f,.0080f,.006f,.0022f,walnut);
        plate(metal,at(0,.3860f,z-.0150f),flat,.0220f,.0035f,.0034f,.004f,.0012f,chrome,4);
    }

    // ---- seats ----------------------------------------------------------------------------
    struct Seat {
        Vec3 hip; float w,wing; bool rear;
        float lean() const {return rear?.300f:.262f;}
        Vec3 out() const {return Vec3(0,std::sin(lean()),std::cos(lean()));}
        // The line up the middle of the back, v past 1 rounds the shoulders off.
        Vec3 back(float v) const {
            const float h=-.085f+.640f*v;
            return hip+Vec3(0,h,-.128f-std::tan(lean())*(h+.085f)+(rear?.012f:.024f)*bell((v-.32f)*3.4f));
        }
        float breadth(float v) const {return w*(.930f+.085f*bell((v-.58f)*2.6f)-.050f*smooth((v-.72f)*3.6f));}
        // How far the face stands before that line: soft in the middle, wings at the sides.
        float front(float x,float v) const {
            const float t=std::min(1.f,std::fabs(x)/breadth(v));
            const float side=std::pow(std::max(0.f,1-std::pow(t,5.f)),.42f);
            return .040f*side+wing*bell((t-.765f)*6.2f)*(.35f+.65f*smooth(v*3.f))*(1-.55f*smooth((v-.70f)*3.2f));
        }
        Vec3 cushion(float x,float u) const {
            const float t=std::min(1.f,std::fabs(x)/(w*1.0f));
            const float side=std::pow(std::max(0.f,1-std::pow(t,5.f)),.42f);
            const float nose=std::max(0.f,u-.88f)/.12f;
            return hip+Vec3(x,-.108f+.046f*u+.040f*side+.72f*wing*bell((t-.79f)*6.f)*(1-.45f*u)-.044f*(1-std::sqrt(std::max(0.f,1-nose*nose))),
                            -.150f+(rear?.500f:.535f)*u);
        }
    };
    void seat(const Seat& s) {
        const Vec3 n=s.out(), hip=s.hip;
        const float k=.55f;     // half of the pleated middle in halves of the back
        // Back: one closed body, its shell behind in dark leather.
        auto body=[&](float a,float row,float grow) {
            row=row<.66f?row/.66f*.86f:.86f+(row-.66f)/.34f*.14f;
            const float main=.86f, q=saturate((row-main)/(1-main))*HALF_PI;
            const float v=std::min(row/main,1.f), shut=1-std::cos(q);
            const float t=TWO_PI*a, cs=std::cos(t), sn=std::sin(t);
            const float w=s.breadth(v)-.075f*shut+grow;
            const float x=w*pw(cs,.5f);
            const float depth=sn>0?s.front(x*s.breadth(v)/w,v):-(.052f+grow)*pw(-sn,.45f);
            return s.back(v)+X*x+n*(depth*(1-shut))+Vec3(0,.056f*std::sin(q),-.008f*std::sin(q));
        };
        skin(c,30,30,silk,[&](float u,float v){return body(.5f*u,v,0);},true);
        skin(c,18,26,espresso,[&](float u,float v){return body(.5f+.5f*u,v,.0025f);},true);
        tube(c,60,.0030f,espresso,[&](float t){
            const bool left=t<.5f;
            const float r=left?t*2:2-2*t;
            return body(left?.5f:0.f,r*.998f,.0022f);
        },6);
        // Pleats: rolls across the back, each one a soft wave between two seams.
        auto pleats=[&](float x,float t,int count){
            const float wave=std::pow(std::fabs(std::sin(PI*count*t)),.55f);
            return .0105f*wave*(1-std::pow(std::fabs(x),7.f));
        };
        auto chest=[&](float x,float t) {
            const float v=.085f+.715f*t, X0=x*k*s.breadth(v);
            return s.back(v)+X*X0+n*(s.front(X0,v)+.0015f+pleats(x,t,8));
        };
        skin(c,8,64,silkCut,[&](float u,float v){return chest(2*u-1,v);});
        auto lap=[&](float x,float t) {
            const float u=.105f+.590f*t;
            return s.cushion(x*k*s.w,u)+Y*(.0015f+pleats(x,t,6));
        };
        for(float e:{-1.f,1.f}) {
            tube(c,40,.0022f,seam,[&](float t){return chest(e,t)+n*.0006f;},6);
            tube(c,30,.0022f,seam,[&](float t){return lap(e,t)+Y*.0006f;},6);
        }
        for(float t:{0.f,1.f}) tube(c,14,.0022f,seam,[&](float u){return chest(2*u-1,t)+n*.0006f;},6);
        tube(c,14,.0022f,seam,[&](float u){return lap(2*u-1,1)+Y*.0006f;},6);
        // Cushion: the top with its nose, the thigh piece parted by a seam, the skirt below.
        skin(c,30,26,silk,[&](float u,float v){return s.cushion((2*u-1)*s.w,1-v);});
        skin(c,8,48,silkCut,[&](float u,float v){return lap(2*u-1,1-v);});
        tube(c,30,.0016f,seam,[&](float t){return s.cushion((2*t-1)*s.w*.985f,.735f)+Y*.0003f;},5);
        for(float e:{-1.f,1.f}) skin(c,20,5,silk,[&](float u,float v){
            Vec3 p=s.cushion(e*s.w,u);
            return p+Vec3(e*(.010f*std::sin(PI*v)-.012f*v),-.098f*v,0);
        },e<0);
        skin(c,24,6,silk,[&](float u,float v){
            Vec3 p=s.cushion((2*u-1)*s.w,1);
            return p+Vec3(-(2*u-1)*.012f*v,-.082f*v,.012f*std::sin(PI*v)-.020f*v);
        });
        headrest(s);
        if(s.rear) return;
        // Under it: a valance, the rails, the buckle on the side of the console.
        const float in=hip.x>0?-1.f:1.f;
        pad(c,hip+Vec3(0,-.178f,.100f),{s.w-.030f,.036f,.215f},.014f,plastic);
        for(float e:{-1.f,1.f}) {
            pad(c,hip+Vec3(e*.165f,-.214f,.080f),{.018f,.011f,.285f},.004f,plastic);
            pad(metal,hip+Vec3(e*.165f,-.2045f,.080f),{.008f,.003f,.280f},.002f,satin);
        }
        const Vec3 b=hip+Vec3(in*(s.w+.004f),-.028f,-.115f);
        tube(c,8,.0085f,plastic,[&](float t){return b+Vec3(0,-.130f*(1-t),-.012f*(1-t));},8);
        plate(c,b+Vec3(0,.022f,0),Quat::rotX(-.2f),.0125f,.0240f,.0045f,.016f,.003f,plastic,4);
        plate(c,b+Vec3(0,.0410f,-.0005f),Quat::rotX(-.2f),.0085f,.0050f,.0020f,.002f,.001f,red*.6f,4);
        // For those behind: a screen in the back rest, a pocket under it.
        const Quat q=Quat::rotX(-s.lean());
        auto spot=[&](float v,float off){return s.back(v)-n*off;};
        plate(c,spot(.760f,.0600f),q,.1300f,.0830f,.012f,.020f,.004f,piano,8);
        const Vec3 glassy=spot(.762f,.0606f), rise=rotate(q,Y);
        plate(glow,glassy,q,.1190f,.0690f,.004f,.0002f,.0001f,{.006f,.010f,.020f});
        frame(metal,spot(.760f,.0595f),q,.1302f,.0832f,.0121f,.0012f,satin,8);
        for(int i=0;i<4;++i) legend(glow,glassy-n*.0004f+rise*.050f+X*(-.095f+.055f*i),q,i==0?"FILM":i==1?"MUSIC":i==2?"MAP":"SEAT",1.5f,i?dim*2:frost);
        for(int i=0;i<3;++i) plate(glow,glassy-n*.0004f-rise*.012f+X*(-.074f+.074f*i),q,.034f,.040f,.003f,.0002f,.0001f,i==0?Vec3(.025f,.055f,.11f):i==1?Vec3(.07f,.032f,.012f):Vec3(.016f,.045f,.034f));
        skin(c,14,12,espresso,[&](float u,float v){
            const float x=(1-2*u)*.165f, h=.10f+.36f*v;
            return s.back(h)+X*x-n*(.0560f+.016f*swell(u,.4f)*swell(.12f+.80f*v,.5f));
        });
        tube(c,14,.0030f,seam,[&](float u){
            return s.back(.46f)+X*((1-2*u)*.165f)-n*(.0565f+.016f*swell(u,.4f)*.50f);
        },6);
    }
    void headrest(const Seat& s) {
        const Vec3 n=s.out(), up(0,n.z,-n.y);
        const Vec3 base=s.back(1)+Y*.052f, o=base+up*.093f+n*.018f;
        const Quat q=Quat::rotX(-s.lean()*.75f);
        for(float e:{-1.f,1.f}) addCyl(metal,base+X*(e*.062f)-up*.050f+n*.012f,base+X*(e*.062f)+up*.034f+n*.018f,.0062f,chrome,12);
        // The rest itself has ears that lean forward; the loose pillow is tied over it.
        skin(c,36,18,silk,[&](float u,float v){
            const float t=TWO_PI*u, b=PI*(v-.5f), cb=std::pow(std::max(0.f,std::cos(b)),b<0?.26f:.42f);
            const float x=.1420f*pw(std::cos(t),.60f)*cb*(1-.10f*smooth(-std::sin(b)));
            const float z=.0400f*pw(std::sin(t),.72f)*cb+.034f*std::pow(std::fabs(x)/.142f,3.f);
            return o+rotate(q,Vec3(x,.0800f*pw(std::sin(b),.62f),z));
        },false,true);
        const Vec3 p=o+rotate(q,Vec3(0,-.006f,.0560f));
        pillow(c,p,{.1180f,.0700f,.0290f},2.7f,silkCut,q,9);
        for(float e:{-1.f,1.f}) tube(c,24,.0020f,seam,[&](float t){
            const float a=PI*(t-.5f);
            return p+rotate(q,Vec3(.118f*std::cos(a)*e,.070f*std::sin(a),0));
        },5);
        skin(c,3,12,silk,[&](float u,float v){
            const float a=lerpf(.10f,PI-.35f,v);
            return o+rotate(q,Vec3((2*u-1)*.017f,.0815f*std::sin(a)+.0015f,.046f*std::cos(a)+.004f));
        },true);
    }
    void seats() {
        for(float x:{-1.f,1.f}) {
            seat({Vec3(x*std::fabs(cab.hip.x),cab.hip.y,cab.hip.z),.2480f,.062f,false});
            seat({Vec3(x*.3700f,cab.hip.y+.004f,cab.hip.z-.800f),.2550f,.040f,true});
        }
        rearMiddle();
    }
    void rearMiddle() {
        // The arm rest is folded down out of the back: wood on it, two cups under a lid.
        const float z=cab.hip.z-.800f;
        const Quat q=Quat::rotX(HALF_PI);
        pillow(c,at(0,.560f,z+.045f),{.1040f,.0400f,.2150f},7,silk,Quat::rotX(-.03f),14);
        plate(c,at(0,.6030f,z+.095f),q*Quat::rotX(-.03f),.0800f,.1080f,.0160f,.006f,.0024f,walnut,8);
        frame(metal,at(0,.6016f,z+.095f),q*Quat::rotX(-.03f),.0803f,.1083f,.0162f,.0018f,chrome,8);
        tube(c,12,.0012f,piano,[&](float t){return at(lerpf(-.078f,.078f,t),.6034f,z+.085f);},5);
        plate(metal,at(0,.6050f,z+.185f),q*Quat::rotX(-.03f),.0180f,.0036f,.0035f,.003f,.0012f,chrome,4);
        // The hollow it came from and the cushion above.
        skin(c,6,10,espresso,[&](float u,float v){return at((2*u-1)*.150f,lerpf(.955f,.380f,v),lerpf(z-.350f,z-.205f,v));},true);
        pillow(c,at(0,.880f,z-.288f),{.1150f,.0900f,.0500f},4.5f,silk,Quat::rotX(-.30f),10);
        // The middle of the bench and its front down to the carpet, all across.
        skin(c,20,12,silk,[&](float u,float v){
            const float x=2*u-1;
            return at(x*.150f,.420f+.012f*std::sin(PI*v)-.030f*sq(v)-.100f*std::pow(std::fabs(x),7.f)-.030f*smooth((v-.93f)*14),lerpf(z-.170f,z+.340f,v));
        },true);
        skin(c,40,6,silk,[&](float u,float v){return at((2*u-1)*.700f,lerpf(.395f,.205f,v),z+.335f-.050f*v);},true);
        for(float s:{-1.f,1.f}) for(float x:{.092f,.110f}) {
            if(x>.1f&&s>0) continue;
            plate(c,at(s*x,.445f,z-.105f),Quat::rotX(.55f),.0115f,.0230f,.0040f,.018f,.003f,plastic,4);
            plate(c,at(s*x,.4640f,z-.0945f),Quat::rotX(.55f),.0080f,.0045f,.0020f,.004f,.001f,red*.6f,4);
        }
    }

    // ---- doors ----------------------------------------------------------------------------
    // Lower edge of the side glass, right side.
    static float beltY(float z) {return lerpf(.955f,.999f,smooth((.351f-z)/.72f))-.009f*smooth((z-.360f)/.09f);}
    struct Card {float z0,z1,wood0,wood1,arm0,arm1; bool front;};
    // How far the card is drawn back: at the dash end in front, over the wheel behind.
    static float retreat(const Card& k,float z,float y) {
        if(k.front) return .046f*smooth((z-.340f)/.040f)*smooth((.952f-y)/.020f);
        return -.091f*smooth((-1.130f-z)/.11f)*smooth((.800f-y)/.13f);
    }
    static Vec3 woodEdge(const Card& k,float z) {    // x: upper edge, y: lower
        if(k.front) {
            const float t=saturate((.345f-z)/.765f);
            return {lerpf(.838f,.902f,smooth(t*1.25f)),lerpf(.716f,.838f,std::pow(t,.80f))-.026f*std::sin(PI*t),0};
        }
        const float t=saturate((k.wood0-z)/(k.wood0-k.wood1));
        return {.902f+.004f*std::sin(PI*t),lerpf(.838f,.880f,sq(t))-.050f*std::sin(PI*std::pow(t,.8f)),0};
    }
    void door(Mesh& m,const Card& k,float s,Mesh& bright) {
        const float len=k.z0-k.z1;
        auto zAt=[&](float u){return k.z0-len*u;};
        auto put=[&](float x,float y,float z){return at(s*(x+retreat(k,z,y)),y,z);};
        const bool flip=s<0;
        const int n=int(len*42);
        // Roll of dark leather under the glass, down to the wood.
        auto top=[&](float z,float v){
            const float b=beltY(z);
            const Vec3 p[]={{.777f,b+.003f,0},{.748f,b-.001f,0},{.722f,b-.016f,0},{.714f,b-.045f,0},{.7165f,woodEdge(k,z).x,0}};
            const Vec3 q=through(p,v);
            return put(q.x,q.y,z);
        };
        skin(m,n,10,espresso,[&](float u,float v){return top(zAt(u),v);},flip);
        stitches(m,n,normalize(Vec3(-s,.5f,0)),thread,[&](float t){
            const float z=zAt(.01f+.98f*t),b=beltY(z);
            return put(.7195f,b-.0185f,z)+Vec3(-s*.0012f,.0006f,0);
        });
        auto band=[&](float z,float v) {
            const Vec3 e=woodEdge(k,z);
            return put(.7165f+.0075f*v-.0060f*std::sin(PI*v),lerpf(e.x,e.y,v),z);
        };
        skin(m,n,8,walnut,[&](float u,float v){return band(zAt(u),v);},flip);
        for(float v:{0.f,1.f}) tube(bright,n,.0026f,chrome,[&](float u){return band(zAt(u),v)+Vec3(-s*.0014f,v?-.001f:.001f,0);},6);
        // Beige below: a hollow for the elbow, then the arm rest grows out of it.
        auto grow=[&](float z){return smooth((k.arm0-z)/.13f)*smooth((z-k.arm1)/.09f);};
        auto lower=[&](float z,float v) {
            const float a=grow(z),y=woodEdge(k,z).y;
            const Vec3 p[]={{.7240f,y-.002f,0},{.7370f,lerpf(y,.690f,.45f),0},{lerpf(.7385f,.7300f,a),lerpf(.665f,.690f,a),0},
                            {lerpf(.7390f,.6720f,a),lerpf(.650f,.682f,a),0},{lerpf(.7395f,.6360f,a),lerpf(.630f,.664f,a),0},
                            {lerpf(.7400f,.6330f,a),lerpf(.605f,.632f,a),0},{lerpf(.7405f,.6620f,a),lerpf(.580f,.592f,a),0},
                            {lerpf(.7410f,.7180f,a),lerpf(.555f,.556f,a),0},{.7420f,.505f,0}};
            const Vec3 q=through(p,v);
            return put(q.x,q.y,z);
        };
        skin(m,n,24,silk,[&](float u,float v){return lower(zAt(u),v);},flip);
        stitches(m,int(n*.8f),normalize(Vec3(-s*.6f,.8f,0)),thread,[&](float t){return lower(lerpf(k.arm0-.10f,k.arm1+.07f,t),.505f)+Vec3(-s*.0012f,.0012f,0);});
        // Behind, it ends before the wheel house.
        tube(m,n,.0022f,seam,[&](float u){return lower(zAt(k.front?u:.79f*u),1);},5);
        // The foot: pocket with a lip, carpet at the bottom.
        auto foot=[&](float z,float v){
            const float a=smooth((k.arm0+(k.front?-.10f:.05f)-z)/.10f)*smooth((z-k.arm1+.02f)/.10f);
            const Vec3 p[]={{.7420f,.503f,0},{.7460f,.450f,0},{lerpf(.7480f,.7440f,a),.400f,0},{lerpf(.7500f,.6960f,a),lerpf(.375f,.396f,a),0},
                            {lerpf(.7510f,.6920f,a),lerpf(.350f,.378f,a),0},{lerpf(.7530f,.7080f,a),.320f,0},{.7560f,.264f,0}};
            const Vec3 q=through(p,v);
            return put(q.x,q.y,z);
        };
        skin(m,n,14,espresso,[&](float u,float v){return foot(zAt(u),v);},flip);
        // The ends of the card, from its face to the post behind it: one saw the street there.
        for(float z:{k.z0,k.z1}) {
            if(!k.front && z==k.z1) continue;
            skin(m,1,40,plastic,[&](float u,float v){
                const float q=v*4;
                const Vec3 p=q<1?top(z,q):q<2?band(z,q-1):q<3?lower(z,q-2):foot(z,q-3);
                return Vec3(s*lerpf(s*p.x,std::max(s*p.x,.750f+retreat(k,z,p.y-g)),u),p.y,p.z);
            },(z==k.z0)==(s>0));
        }
        // Seat-shaped switches in chrome high on the wood, the handle behind them.
        const Quat side=Quat::rotY(s*HALF_PI);
        auto on=[&](float z,float v){return band(z,v)+X*(-s*.0010f);};
        const float zs=k.front?.215f:-.640f;
        {
            const Vec3 o=on(zs,.44f);
            plate(m,o-X*(s*.0008f),side,.0560f,.0265f,.0100f,.004f,.0014f,piano);
            pillow(bright,o+Vec3(-s*.0060f,-.0080f,.0080f),{.0050f,.0060f,.0180f},3.2f,chrome,Quat::rotX(-.06f),5);
            pillow(bright,o+Vec3(-s*.0060f,.0040f,-.0150f),{.0050f,.0155f,.0055f},3.2f,chrome,Quat::rotX(.22f),5);
            pillow(bright,o+Vec3(-s*.0060f,.0205f,-.0200f),{.0048f,.0040f,.0055f},2.6f,chrome,Quat::rotX(.22f),4);
            for(int i=0;i<3;++i) plate(bright,o+Vec3(-s*.0030f,-.0125f+.0125f*i,.0390f),side,.0055f,.0045f,.0014f,.003f,.0008f,satin,4);
        }
        {
            const float zh=k.front?.045f:-.815f;
            const Vec3 o=on(zh,.50f);
            plate(m,o-X*(s*.0004f),side,.0600f,.0215f,.0200f,.004f,.0016f,piano,8);
            frame(bright,o-X*(s*.0010f),side,.0602f,.0217f,.0201f,.0013f,chrome,8);
            const Vec3 grip[]={o+Vec3(-s*.004f,0,.048f),o+Vec3(-s*.017f,.0010f,.030f),o+Vec3(-s*.021f,.0010f,-.010f),o+Vec3(-s*.018f,0,-.044f)};
            skin(bright,18,10,chrome,[&](float u,float v){
                const Vec3 p=through(grip,u);
                const float a=TWO_PI*v,end=swell(clampf(u,.03f,.97f),.3f);
                return p+Vec3(.0032f*std::cos(a),.0085f*end*std::sin(a),0);
            },true);
        }
        // Windows and mirrors on the arm rest, a grip let into its face.
        const float zw=k.front?.035f:-.835f;
        {
            const Vec3 a=lower(zw,.385f),o(a.x+s*.018f,a.y+.0035f,a.z);
            const Quat q=Quat::rotX(HALF_PI);
            plate(m,o,q,.0215f,k.front?.0780f:.0340f,.0100f,.012f,.0020f,piano,6);
            for(int i=0;i<(k.front?4:1);++i) {
                const Vec3 b=o+Vec3(k.front?(i&1?-.0095f:.0095f):0.f,.0045f,k.front?(i<2?-.012f:-.050f):0.f);
                plate(bright,b,q*Quat::rotX(.10f),.0075f,.0145f,.0024f,.006f,.0022f,satin,4);
            }
            if(k.front) {
                addCyl(m,o+Vec3(0,.0005f,.048f),o+Vec3(0,.0070f,.048f),.0110f,plastic,24);
                sweepArc(o+Vec3(0,.0070f,.048f),Y,X,Z,.0106f,0,TWO_PI,24,.0010f,.0010f,chrome,bright);
                for(float e:{-1.f,1.f}) plate(bright,o+Vec3(e*.0080f,.0024f,.0240f),q,.0055f,.0050f,.0014f,.003f,.0008f,satin,4);
            }
        }
        // The speaker under it: pierced metal in a chrome ring.
        const float zp=k.front?.262f:-.582f, rp=k.front?.054f:.050f, yp=k.front?.4460f:.560f;
        {
            const Vec3 o=put(k.front?.7390f:.7360f,yp,zp)-X*(s*.0040f), out=X*-s;
            skin(m,40,5,mesh,[&](float u,float v){
                const float a=TWO_PI*u,r=rp*(1-v);
                return o+Vec3(-s*(.0030f+.0045f*(1-sq(1-v))),r*std::sin(a),r*std::cos(a));
            },!flip,true);
            for(int j=-8;j<=8;++j) for(int i=-8;i<=8;++i) {
                const float a=(i+.5f*(j&1))*rp/6.2f,b=j*rp/7.0f,r=std::sqrt(a*a+b*b)/rp;
                if(r<.90f) disc(m,o+Vec3(-s*(.0036f+.0045f*(1-r*r)),b,a),out,rp*.050f,piano,5);
            }
            sweepArc(o,out,Y,Z,rp+.001f,0,TWO_PI,44,.0052f,.0032f,chrome,bright);
            skin(m,40,1,espresso,[&](float u,float v){
                const float a=TWO_PI*u,r=rp+.004f+.004f*v;
                return o+Vec3(s*(.002f+.010f*v),r*std::sin(a),r*std::cos(a));
            },flip,true);
        }
        // A lamp to see the way out by.
        plate(bright,put(.7535f,.300f,k.front?-.310f:-.950f)-X*(s*.0030f),side,.0200f,.0065f,.0030f,.004f,.0012f,lamp,4);
    }
    void doors() {
        const Card front{.584f,-.434f,.345f,-.434f,.300f,-.432f,true}, rear{-.505f,-1.320f,-.505f,-1.225f,-.655f,-1.075f,false};
        for(float s:{-1.f,1.f}) {
            Mesh card;
            door(card,front,s,card);
            // Both ends of the card out to the skin of the door, and its bottom.
            const float skinX[][2]={{.264f,.868f},{.300f,.866f},{.400f,.848f},{.500f,.856f},{.600f,.868f},{.700f,.884f},{.800f,.884f},{.850f,.866f},{.900f,.828f},{.955f,.776f}};
            auto shell=[&](float y){
                int i=0; while(i<8&&y>skinX[i+1][0]) ++i;
                return lerpf(skinX[i][1],skinX[i+1][1],saturate((y-skinX[i][0])/(skinX[i+1][0]-skinX[i][0])))-.010f;
            };
            for(float z:{front.z0,front.z1}) skin(card,2,16,plastic,[&](float u,float v){
                const float y=lerpf(beltY(z)-.004f,.266f,v);
                return at(s*lerpf(.7450f+retreat(front,z,y),std::max(shell(y),.7450f+retreat(front,z,y)),u),y,z);
            },(z>0)==(s>0));
            skin(card,20,1,plastic,[&](float u,float v){
                const float z=lerpf(front.z0,front.z1,u);
                return at(s*lerpf(.7560f+retreat(front,z,.264f),.862f,v),.265f,z);
            },s<0);
            // The corner before the glass carries the high speaker, a rose of metal.
            const Vec3 a=at(s*.7640f,.944f,.572f),b=at(s*.7540f,.950f,.352f),t=at(s*.7360f,1.050f,.352f);
            skin(card,8,8,espresso,[&](float u,float v){return lerp(lerp(a,b,u),t,v)-X*(s*.006f*std::sin(PI*u)*(1-v));},s>0);
            skin(card,1,6,espresso,[&](float u,float v){const Vec3 p=lerp(b,t,v);return Vec3(s*lerpf(s*p.x,lerpf(.782f,.758f,v),u),p.y,p.z);},s>0);
            const Vec3 n=normalize(Vec3(-s*.983f,-.177f,.040f)),r=normalize(cross(n,Y)),up=cross(r,n);
            const Vec3 o=lerp(lerp(a,b,.72f),t,.32f)+n*.0062f;
            addCyl(card,o-n*.012f,o,.0220f,satin,32);
            sweepArc(o,n,r,up,.0212f,0,TWO_PI,32,.0020f,.0020f,chrome,card);
            disc(card,o+n*.0004f,n,.0200f,piano,30);
            for(int i=0;i<9;++i) {
                auto blade=[&](float q){const float w=TWO_PI*i/9+1.3f*q;return o+n*(.0012f+.0012f*q)+(r*std::cos(w)+up*std::sin(w))*(.004f+.0155f*q);};
                for(int j=0;j<4;++j) stroke(card,n,blade(j/4.f),blade((j+1)/4.f),.0024f,satin);
            }
            finishCabin(card,d.kind,false,&live);
            Mesh& panel=d.m.panel[s<0?PanelDoorL:PanelDoorR];
            const uint32_t base=uint32_t(panel.verts.size());
            panel.verts.insert(panel.verts.end(),card.verts.begin(),card.verts.end());
            for(uint32_t i:card.idx) panel.idx.push_back(base+i);
            door(c,rear,s,metal);
            // The roll under the glass runs on and dies away beside the shelf.
            skin(c,5,8,espresso,[&](float u,float v){
                const float z=lerpf(rear.z1+.002f,-1.410f,u),b=beltY(z);
                const Vec3 p[]={{.777f,b+.003f,0},{.748f,b-.001f,0},{.722f,b-.016f,0},{.714f,b-.045f,0}};
                const Vec3 q=through(p,v);
                return at(s*(q.x+.036f*u*u),q.y,z);
            },s<0);
            // Past the rear door the card meets the back of the bench.
            skin(c,2,16,espresso,[&](float u,float v){
                const float y=lerpf(.990f,.300f,v),x=.735f+retreat(rear,rear.z1,y);
                return at(s*lerpf(x+.005f,.560f,u),y,rear.z1+.004f);
            },s<0);
        }
    }

    // ---- floor, posts, roof ---------------------------------------------------------------
    void floor() {
        const float y=.205f;
        skin(c,18,18,carpet,[&](float u,float v){
            const float x=(2*u-1)*.735f,z=lerpf(.630f,-1.100f,v);
            return at(x,y+.055f*bell(x/.105f)*smooth((-.30f-z)/.15f),z);
        });
        // The toe board and the bulkhead behind the dash.
        skin(c,24,12,carpet,[&](float u,float v){
            const Vec3 p[]={at(0,.560f,.872f),at(0,.440f,.846f),at(0,.330f,.772f),at(0,.240f,.690f),at(0,y,.628f)};
            Vec3 q=through(p,v);
            q.x=(2*u-1)*lerpf(.588f,.735f,smooth((.86f-q.z)/.23f));
            return q;
        });
        for(float s:{-1.f,1.f}) {
            // Kick panel, sill with its tread plate, the post between the doors down to it.
            skin(c,14,16,espresso,[&](float u,float v){
                const float z=lerpf(.872f,.592f,u),h=lerpf(.940f,y-.002f,v),k=smooth((.86f-z)/.23f);
                return at(s*(lerpf(.588f,.738f,k)-.055f*k*smooth((.300f-h)/.045f)),h,z);
            },s<0);
            skin(c,3,16,plastic,[&](float u,float v){
                const float h=lerpf(.940f,y-.002f,v);
                return at(s*lerpf(.738f-.055f*smooth((.300f-h)/.045f),.845f-.085f*smooth((h-.800f)/.140f),u),h,.592f+.004f*u);
            },s<0);
            // The corner where the dash, the post and the high speaker meet.
            skin(c,1,1,espresso,[&](float u,float v){
                const Vec3 p=lerp(lerp(at(.690f,.9565f,.700f),at(.746f,.9555f,.632f),u),lerp(at(.690f,.9550f,.560f),at(.776f,.9545f,.548f),u),v);
                return Vec3(s*p.x,p.y,p.z);
            },s<0);
            for(int k:{0,1}) {
                const float a=k?-.500f:.600f,b=k?-1.130f:-.500f;
                skin(c,20,8,plastic,[&](float u,float v){
                    const Vec3 p[]={{.683f,y-.003f,0},{.6835f,.236f,0},{.694f,.2545f,0},{.725f,.2612f,0},{.800f,.2608f,0},{.862f,.2600f,0}};
                    const Vec3 q=through(p,v);
                    return at(s*q.x,q.y,lerpf(a,b,u));
                },s>0);
                plate(metal,at(s*.745f,.2640f,.5f*(a+b)),Quat::rotX(HALF_PI),.0260f,.5f*(a-b)-.060f,.0080f,.0025f,.0010f,satin);
                for(int j=-9;j<=9;++j) addBox(c,at(s*.745f,.2643f,.5f*(a+b)+.024f*j),{.0190f,.0003f,.0016f},flat,plastic);
            }
            // Rugs with a stitched edge, a rest for the left foot.
            for(int k:{0,1}) {
                const float mid=k?-.545f:.330f,l=k?.105f:.285f,w=k?.205f:.225f;
                plate(c,at(s*(k?.385f:.395f),y+.0110f,mid),Quat::rotX(HALF_PI),w,l,.040f,.010f,.004f,rug,8);
                frame(c,at(s*(k?.385f:.395f),y+.0098f,mid),Quat::rotX(HALF_PI),w,l,.040f,.0030f,espresso,8);
            }
        }
        plate(c,at(-.640f,.310f,.700f),Quat::rotX(.80f),.048f,.110f,.012f,.020f,.004f,plastic);
        for(int i=-3;i<=3;++i) pad(c,at(-.640f,.310f,.700f)+rotate(Quat::rotX(.80f),Vec3(0,.025f*i,-.0015f)),{.038f,.0055f,.0025f},.002f,espresso,Quat::rotX(.80f));
    }
    void pedals() {
        for(int i:{0,1}) {
            const Vec3 p=(i?cab.pedalGas:cab.pedalBrake)+Vec3(0,.052f,.060f);
            const Quat q=Quat::rotX(i?.48f:.40f);
            const float w=i?.0270f:.0480f,h=i?.0720f:.0340f;
            const Vec3 arm[]={p+Vec3(0,i?-.02f:.0f,.014f),p+Vec3(.004f,.120f,.075f),p+Vec3(.008f,.260f,.170f)};
            tube(c,10,.0085f,plastic,[&](float t){return through(arm,t);},8);
            plate(metal,p,q,w,h,.0080f,.010f,.0026f,satin,5);
            for(int j=-3;j<=3;++j) {
                const Vec3 k=p+rotate(q,Vec3(0,j*h*.26f,-.0014f));
                pad(c,k,{w*.80f,h*.065f,.0022f},.0016f,plastic,q);
            }
        }
    }
    // Two lines along the right side of the car: the edge of the roof lining (and of both
    // screens), and the edge of the side glass. The posts and the rail are what lies between.
    struct Rail {Vec3 a,b;};
    static const std::vector<Rail>& rails() {
        static const std::vector<Rail> r={
            {{.694f,.958f,.690f},{.760f,.950f,.600f}}, {{.704f,.990f,.606f},{.760f,.972f,.520f}},
            {{.699f,1.036f,.540f},{.756f,1.010f,.440f}}, {{.683f,1.098f,.438f},{.748f,1.056f,.346f}},
            {{.647f,1.183f,.300f},{.719f,1.124f,.240f}}, {{.607f,1.268f,.150f},{.686f,1.199f,.105f}},
            {{.586f,1.312f,.070f},{.664f,1.244f,.010f}}, {{.566f,1.352f,-.014f},{.645f,1.283f,-.080f}},
            {{.557f,1.374f,-.120f},{.631f,1.318f,-.185f}}, {{.555f,1.384f,-.280f},{.622f,1.334f,-.300f}},
            {{.555f,1.390f,-.440f},{.612f,1.343f,-.440f}}, {{.555f,1.390f,-.620f},{.614f,1.342f,-.620f}},
            {{.555f,1.382f,-.820f},{.620f,1.328f,-.820f}}, {{.553f,1.366f,-1.000f},{.632f,1.295f,-.994f}},
            {{.550f,1.346f,-1.170f},{.669f,1.224f,-1.148f}}, {{.543f,1.318f,-1.330f},{.687f,1.184f,-1.216f}},
            {{.522f,1.292f,-1.470f},{.709f,1.134f,-1.278f}}, {{.546f,1.256f,-1.522f},{.732f,1.074f,-1.330f}},
            {{.560f,1.222f,-1.582f},{.748f,1.020f,-1.352f}}, {{.574f,1.184f,-1.650f},{.752f,.992f,-1.420f}},
            {{.590f,1.132f,-1.762f},{.748f,.986f,-1.560f}}, {{.601f,1.092f,-1.852f},{.716f,1.000f,-1.730f}},
            {{.590f,1.066f,-1.900f},{.640f,1.030f,-1.880f}}};
        return r;
    }
    static Vec3 railAt(float t,bool glassEdge) {
        const auto& r=rails();
        t=clampf(t,0,float(r.size()-1));
        const int n=int(r.size()),i=std::min(int(t),n-2);
        t-=i;
        auto p=[&](int k){k=std::clamp(k,0,n-1);return glassEdge?r[k].b:r[k].a;};
        const Vec3 a=p(i-1),b=p(i),e=p(i+1),f=p(i+2);
        return b+((e-a)+(a*2-b*5+e*4-f+(b*3-a-e*3+f)*t)*t)*(.5f*t);
    }
    Vec3 side(float s,float t,bool glassEdge) const {const Vec3 p=railAt(t,glassEdge);return at(s*p.x,p.y,p.z);}
    // The lining across the car at row t of the rail (7: the header, 16: over the rear glass).
    Vec3 roof(float x,float t) const {
        static const float crown[]={1.3530f,1.3860f,1.4080f,1.4170f,1.4170f,1.4150f,1.4100f,1.3930f,1.3620f,1.3300f};
        const Vec3 e=railAt(t,false);
        const float k=clampf(t-7,0,9);
        const int i=std::min(int(k),8);
        const float top=lerpf(crown[i],crown[i+1],k-i), w=std::fabs(x);
        const float ahead=.066f*(1-smooth(k*.5f))-.018f*smooth(k-8);
        return at(x*e.x,top-(top-e.y)*std::pow(w,2.7f),e.z+ahead*(1-w*w*w));
    }
    void lineRoof() {
        skin(c,30,44,lining,[&](float u,float v){return roof(2*u-1,7+9*v);},true);
        skin(c,30,1,lining,[&](float u,float v){return roof(2*u-1,7)+Vec3(0,-.006f,.022f)*(1-v);},true);
        for(float s:{-1.f,1.f}) {
            skin(c,76,6,lining,[&](float u,float v){
                const float t=22*u;
                const Vec3 a=side(s,t,false),b=side(s,t,true);
                const Vec3 in=normalize(Vec3(-s*.8f,-.55f,0));
                const float w=1.06f*v-.06f;
                return lerp(a,b,w)+in*(.014f*std::sin(PI*std::max(w,0.f)));
            },s<0);
            // From the edge of the lining out to the pane behind the rear door, down to the shelf
            // behind it, and down past the corner of the dash in front.
            skin(c,20,1,plastic,[&](float u,float v){return side(s,12.4f+4.4f*u,true)+Vec3(s*.011f,.004f,0)*v;},s<0);
            skin(c,24,1,espresso,[&](float u,float v){
                Vec3 p=side(s,16.75f+4.05f*u,true)+Vec3(s*.003f,.006f,0);
                p.y=std::min(p.y,g+1.006f+.040f*smooth((-1.335f-p.z)/.020f));
                return lerp(p,at(s*std::min(s*p.x+.004f,.750f),.958f,p.z),v);
            },s<0);
            skin(c,12,1,espresso,[&](float u,float v){
                const Vec3 p=u<.3f?lerp(side(s,0,false),side(s,0,true),u/.3f):side(s,(u-.3f)/.7f*2.2f,true);
                return p+Vec3(s*.022f*smooth(u/.3f),-(.030f+.045f*u),.004f)*v;
            },s<0);
            tube(c,90,.0040f,plastic,[&](float u){return side(s,.8f+17.0f*u,true)+Vec3(-s*.002f,.001f,0);},6);
            // The post between the doors, narrow above, with the belt out of its slot.
            auto post=[&](float u,float v) {
                const Vec3 p[]={at(s*.7480f,.205f,0),at(s*.7440f,.560f,0),at(s*.7440f,.930f,0),at(s*.7540f,1.000f,0),at(s*.6900f,1.150f,0),at(s*.6120f,1.342f,0)};
                Vec3 q=through(p,1-v);
                const float h=q.y-g, up=smooth((h-.98f)/.36f);
                const float a=lerpf(-.4100f,-.4340f,up),b=lerpf(-.5180f,-.5480f,up);
                q.z=lerpf(a,b,u);
                q.x-=s*.016f*swell(u,.6f);
                return q;
            };
            skin(c,10,24,lining,[&](float u,float v){return post(u,.0f+.36f*v);},s<0);
            skin(c,10,20,espresso,[&](float u,float v){return post(u,.36f+.64f*v);},s<0);
            const Vec3 loop=post(.5f,.200f)+Vec3(-s*.010f,0,0);
            plate(c,loop+Vec3(-s*.002f,.004f,0),Quat::rotY(s*HALF_PI)*Quat::rotX(.34f),.0340f,.0230f,.0120f,.012f,.004f,plastic);
            const Vec3 strap[]={loop+Vec3(-s*.0080f,-.004f,0),post(.5f,.42f)+Vec3(-s*.016f,0,.004f),post(.5f,.66f)+Vec3(-s*.012f,0,.006f),post(.5f,.90f)+Vec3(-s*.006f,0,.010f)};
            for(bool flip:{false,true}) skin(c,2,18,webbing,[&](float u,float v){
                return through(strap,v)+Vec3(-s*(flip?0.f:.0014f),0,(1-2*u)*.0230f);
            },(s<0)!=flip);
            plate(metal,through(strap,.62f)+X*(-s*.0040f),Quat::rotY(s*HALF_PI),.0260f,.0130f,.0040f,.004f,.0012f,satin,4);
            // Grab handles over the doors.
            for(float t:{8.9f,12.2f}) {
                if(s<0&&t<10) continue;
                auto rail=[&](float u){return lerp(side(s,t-.62f+1.24f*u,false),side(s,t-.62f+1.24f*u,true),.42f)+Vec3(-s*.012f,-.010f,0);};
                tube(c,18,.0082f,lining,[&](float u){return rail(u)+Vec3(-s*.024f,-.016f,0)*swell(u,.35f);},9);
                for(float u:{.02f,.98f}) pillow(c,rail(u),{.012f,.010f,.016f},2.8f,lining,flat,5);
            }
        }
        // The blind of the glass roof in its frame, with a pull.
        const float a=8.55f,b=12.4f;
        auto blind=[&](float u,float v){return roof((2*u-1)*.70f,lerpf(a,b,v))-Y*.0050f;};
        skin(c,20,24,lining*.93f,blind,true);
        tube(c,96,.0055f,lining*.80f,[&](float t){
            const float k=4*t-int(std::min(4*t,3.999f));
            const int q=std::min(int(4*t),3);
            return (q==0?blind(k,0):q==1?blind(1,k):q==2?blind(1-k,1):blind(0,1-k))+Y*.001f;
        },6,true);
        pillow(c,blind(.5f,.05f)-Y*.004f,{.045f,.005f,.010f},3,lining*.80f,flat,6);
        // Visors with their mirrors' covers.
        for(float s:{-1.f,1.f}) {
            const Vec3 p=roof(s*.60f,7.05f),r=roof(s*.60f,8.15f);
            const Quat q=Quat::rotX(-std::atan2(r.y-p.y,p.z-r.z)*-1.f);
            pillow(c,lerp(p,r,.52f)-Y*.0150f,{.1750f,.0085f,.0700f},6,lining*.95f,q,8);
            addCyl(c,lerp(p,r,.06f)+Vec3(-s*.150f,-.012f,0),lerp(p,r,.06f)+Vec3(s*.150f,-.012f,0),.0045f,plastic,8);
        }
        overhead();
    }
    void overhead() {
        // Lamps and keys over the mirror, the mirror itself.
        const Vec3 a=roof(0,7.25f),b=roof(0,8.25f);
        const float pitch=std::atan2(b.y-a.y,a.z-b.z);
        const Quat q=Quat::rotX(-HALF_PI)*Quat::rotX(-pitch);
        const Vec3 o=lerp(a,b,.5f)-Y*.0160f, n=rotate(q,-Z);
        plate(c,o,q,.1050f,.0720f,.0260f,.022f,.007f,lining,8);
        plate(c,o+n*.0016f,q,.0880f,.0560f,.0180f,.004f,.0014f,piano,8);
        for(float s:{-1.f,1.f}) {
            const Vec3 l=o+rotate(q,Vec3(s*.0560f,.0140f,0))+n*.0024f;
            disc(glow,l,n,.0165f,lamp*.42f,30);
            sweepArc(l,n,rotate(q,X),rotate(q,Y),.0172f,0,TWO_PI,32,.0016f,.0018f,chrome,metal);
            for(int i=0;i<3;++i) plate(c,o+rotate(q,Vec3(s*(.0200f+.0230f*i),-.0330f,0))+n*.0036f,q,.0095f,.0075f,.0020f,.004f,.0012f,plastic,4);
        }
        plate(c,o+rotate(q,Vec3(0,.0140f,0))+n*.0034f,q,.0250f,.0140f,.0040f,.004f,.0014f,plastic,4);
        for(int i:{-1,1}) stroke(glow,n,o+rotate(q,Vec3(i*.012f-.004f,.014f,0))+n*.0037f,o+rotate(q,Vec3(i*.012f+.004f,.014f,0))+n*.0037f,.0008f,dim*2);
        const Vec3 m=at(0,1.2050f,.1300f);
        const Quat face=Quat::rotX(-.06f);
        addCyl(c,m+Vec3(0,.022f,.016f),at(0,1.272f,.170f),.0105f,plastic,14);
        plate(c,m,face,.1220f,.0340f,.0240f,.024f,.006f,plastic,8);
        plate(d.m.shell,m+rotate(face,-Z)*.0008f,face,.1160f,.0285f,.0200f,.001f,.0002f,Vec3(.39f,.52f,.63f),8);
    }
    void rearEnd() {
        // The shelf under the rear glass with its speakers, the third brake light.
        auto shelf=[&](float x,float v) {
            const float z=lerpf(-1.262f,-1.965f,v), w=z>-1.55f?.752f:lerpf(.752f,.600f,std::pow((-1.55f-z)/.415f,1.5f));
            const float pull=.090f*sq(sq(x))*smooth((v-.55f)*2.2f);
            return at(x*w,.972f+.012f*smooth(v*3)+.076f*std::pow(v,2.4f),z+pull);
        };
        skin(c,30,22,espresso,[&](float u,float v){return shelf(2*u-1,v);});
        skin(c,30,1,plastic,[&](float u,float v){return shelf(2*u-1,1)+Vec3(0,.010f,-.050f)*v;});
        tube(c,60,.0013f,plastic,[&](float u){return shelf(.95f*(2*u-1),.16f)+Y*.0002f;},4);
        for(float v:{.135f,.185f}) stitches(c,96,Y,thread,[&](float t){return shelf(.95f*(2*t-1),v)+Y*.0008f;},.0012f);
        for(float s:{-1.f,1.f}) {
            plate(c,shelf(s*.20f,.40f)+Y*.0040f,Quat::rotX(HALF_PI),.0230f,.0300f,.0080f,.006f,.0020f,plastic,4);
            const Vec3 o=shelf(s*.52f,.50f)+Y*.0050f;
            const Vec3 n=normalize(Vec3(0,1,.10f));
            disc(c,o,n,.0660f,mesh,40);
            sweepArc(o,n,X,normalize(cross(n,X)),.0665f,0,TWO_PI,44,.0040f,.0034f,satin,metal);
            for(int j=-7;j<=7;++j) for(int i=-7;i<=7;++i) {
                const float a=(i+.5f*(j&1))*.0085f,b=j*.0080f;
                if(a*a+b*b<sq(.061f)) disc(c,o+X*a+normalize(cross(n,X))*b+n*.0005f,n,.0024f,piano,6);
            }
        }
        plate(c,at(0,1.056f,-1.900f),Quat::rotX(-.10f),.1500f,.0130f,.0060f,.030f,.003f,plastic);
        // Between the seats' backs and the shelf, and down behind the bench.
        skin(c,30,8,espresso,[&](float u,float v){
            return at((2*u-1)*.740f,lerpf(.976f,.200f,v),lerpf(-1.262f,-1.088f,v));
        },true);
    }
    void materials() {
        const std::pair<Vec3,Cover> list[]={{espresso,Cover::Hide},{silk,Cover::Hide},{silkCut,Cover::Perforated},{walnut,Cover::Walnut},
            {piano,Cover::Lacquer},{chrome,Cover::Brushed},{satin,Cover::Brushed},{gun,Cover::Brushed},{satin*.34f,Cover::Polymer},{carpet,Cover::Cloth},{rug,Cover::Cloth},
            {lining,Cover::Suede},{lining*.93f,Cover::Suede},{lining*.95f,Cover::Suede},{lining*.80f,Cover::Suede},{plastic,Cover::Polymer},
            {seam,Cover::Hide},{thread,Cover::Cloth},{mesh,Cover::Brushed},{webbing,Cover::Cloth},{red*.6f,Cover::Polymer},{lamp,Cover::Polymer}};
        for(const auto& k:list) live.covers.push_back({k.first,int(k.second)});
    }
    void everything() {
        materials();
        dashboard();
        displays();
        wheel();
        console();
        seats();
        doors();
        floor();
        pedals();
        lineRoof();
        rearEnd();
        // One hand of unit length for the dials and the clock.
        skin(d.m.needle,1,3,Vec3(1),[](float u,float v){return Vec3((2*u-1)*.5f*lerpf(1.15f,.55f,v),lerpf(1.f,-.12f,1-v),0);},true);
    }
};

// ---- the outside ------------------------------------------------------------------------
// The black frames round all the glass came with their backs to the street, so one looked
// past the panes into the cabin; the joint of the roof and both screen posts were open.
void outside(Design& d) {
    const float g=d.g;
    auto& m=d.m;
    auto at=[&](float s,Vec3 p){return Vec3(s*p.x,g+p.y,p.z);};
    auto turn=[&](Mesh& mesh) {
        const size_t count=mesh.idx.size();
        for(size_t i=0;i+2<count;i+=3) {
            const uint32_t a=mesh.idx[i],b=mesh.idx[i+1],c=mesh.idx[i+2];
            const Vec3 col=mesh.verts[a].col;
            if(col.x>.02f || col.z>.03f) continue;
            const Vec3 p=mesh.verts[a].pos,mid=(p+mesh.verts[b].pos+mesh.verts[c].pos)/3.f;
            if(mid.y-g<.935f || mid.z>.60f || std::fabs(mid.x)<.13f&&mid.z>-.5f) continue;
            const Vec3 n=cross(mesh.verts[b].pos-p,mesh.verts[c].pos-p);
            if(lengthSq(n)<sq(1.6e-4f) || dot(n,mid-Vec3(0,g+.75f,clampf(mid.z,-1.15f,-.2f)))>=0) continue;
            const uint32_t base=uint32_t(mesh.verts.size());
            for(uint32_t k:{a,c,b}) {
                SimpleVertex v=mesh.verts[k];
                v.nrm=normalizeSafe(n*-1.f,Y);
                mesh.verts.push_back(v);
            }
            for(uint32_t k=0;k<3;++k) mesh.idx.push_back(base+k);
        }
    };
    turn(m.shell);
    for(auto& panel:m.panel) turn(panel);
    // The joint between the roof and the rail over the doors: paint falls into it from both
    // sides, a black line at its bottom.
    static const Vec3 roof[]={{.571f,1.356f,-.005f},{.563f,1.382f,-.090f},{.552f,1.406f,-.188f},{.532f,1.431f,-.431f},{.522f,1.431f,-.655f},{.522f,1.424f,-1.020f},{.533f,1.380f,-1.242f},{.542f,1.325f,-1.412f}};
    static const Vec3 rail[]={{.596f,1.340f,-.010f},{.587f,1.367f,-.100f},{.577f,1.391f,-.193f},{.557f,1.416f,-.436f},{.547f,1.416f,-.659f},{.547f,1.409f,-1.025f},{.558f,1.364f,-1.246f},{.567f,1.309f,-1.417f}};
    // The post of the windscreen: from the edge of the pane to the paint.
    static const Vec3 pane[]={{.571f,1.355f,-.005f},{.593f,1.312f,.078f},{.613f,1.270f,.157f},{.652f,1.185f,.306f},{.689f,1.097f,.447f},{.705f,1.033f,.551f},{.708f,.986f,.614f},{.692f,.964f,.673f}};
    static const Vec3 post[]={{.596f,1.340f,-.010f},{.613f,1.304f,.062f},{.630f,1.268f,.133f},{.669f,1.185f,.278f},{.707f,1.095f,.409f},{.729f,1.033f,.502f},{.742f,.993f,.578f},{.750f,.964f,.642f}};
    const int n=d.close?42:7;
    for(float s:{-1.f,1.f}) {
        auto lineOn=[&](const Vec3 (&a)[8],const Vec3 (&b)[8],float u,float w,float deep) {
            const float k=u*7; const int i=std::min(int(k),6);
            const Vec3 p=lerp(lerp(a[i],a[i+1],k-i),lerp(b[i],b[i+1],k-i),w);
            return at(s,p-Vec3(.4f,.9f,0)*deep);
        };
        const Vec3 black(.012f,.016f,.021f);
        const float w[]={0.f,.34f,.66f,1.f};
        for(int j=0;j<3;++j) patch(m.shell,n,1,Vec3(s*.4f,.9f,0),j==1?black:d.paint,[&](float u,float v){
            const float q=lerpf(w[j],w[j+1],v);
            return lineOn(roof,rail,u,q,j==1||(j==0)==(v>.5f)?.0045f:0.f);
        });
        patch(m.shell,n,2,Vec3(s*.6f,.6f,.5f),black,[&](float u,float v){return lineOn(pane,post,u,v,.003f*std::sin(PI*v)+.0010f);});
        // The slits of the rear door and of the nose went right through: dark behind them.
        static const Vec3 slit[]={{.899f,.268f,-1.127f},{.903f,.340f,-1.131f},{.906f,.440f,-1.149f},{.909f,.500f,-1.168f},{.916f,.600f,-1.223f},{.918f,.650f,-1.266f},{.918f,.700f,-1.315f},
                                  {.913f,.750f,-1.376f},{.888f,.800f,-1.429f},{.862f,.850f,-1.474f},{.840f,.900f,-1.506f},{.820f,.930f,-1.514f},{.805f,.960f,-1.514f},{.788f,.992f,-1.508f}};
        patch(m.shell,d.close?40:13,1,X*s,black,[&](float u,float v){
            const Vec3 p=through(slit,u),k=normalize(through(slit,u+.02f)-through(slit,u-.02f));
            return at(s,Vec3(p.x-.016f,p.y,p.z)+normalize(Vec3(0,-k.z,k.y))*(.018f*(2*v-1)));
        });
        patch(m.shell,1,1,X*s,black,[&](float u,float v){return at(s,Vec3(.908f,lerpf(.655f,.700f,v),lerpf(1.345f,1.410f,u)));});
        // The bright line round the side windows.
        static const Vec3 day[]={{.766f,1.050f,.396f},{.725f,1.155f,.257f},{.686f,1.225f,.118f},{.652f,1.297f,-.032f},{.632f,1.355f,-.194f},{.623f,1.367f,-.310f},{.613f,1.380f,-.438f},{.611f,1.380f,-.661f},
                                 {.628f,1.348f,-1.002f},{.671f,1.272f,-1.196f},{.706f,1.193f,-1.316f},{.735f,1.125f,-1.399f},{.763f,1.055f,-1.481f},{.787f,.999f,-1.512f}};
        if(d.close) tube(m.metal,52,.0034f,chrome,[&](float t){return at(s,through(day,t)+Vec3(.0010f,-.0030f,0));},6);
        // Wheel houses: wider and deeper than the shared lip, or the cabin shows past the tyre.
        for(bool front:{true,false}) {
            const float z=d.axle(front),y=d.s.tyre.radius,r=.396f,in=.586f;
            // As far out as the lip of the wing reaches at that angle.
            auto out=[&](float a){return front?.866f+.054f*std::max(0.f,std::sin(a)):.884f+.058f*std::max(0.f,std::sin(a));};
            auto ring=[&](float a,float rr,float x){return at(s,{x,y+rr*std::sin(a),z+rr*std::cos(a)});};
            const int steps=d.close?40:9;
            for(int i=0;i<steps;++i) {
                const float a=lerpf(-.42f,PI+.42f,float(i)/steps),b=lerpf(-.42f,PI+.42f,float(i+1)/steps),c=.5f*(a+b);
                patch(m.shell,1,1,Vec3(0,-std::sin(c),-std::cos(c)),shadow,[&](float u,float v){const float k=lerpf(a,b,u);return ring(k,r,lerpf(in,out(k),v));});
                patch(m.shell,1,1,X*s,shadow,[&](float u,float v){return ring(lerpf(a,b,u),lerpf(.225f,r,v),in);});
            }
        }
    }
}
} // namespace sedanCab

template<> struct OwnCabin<CarKind::Sedan> {
    static constexpr Own kind = Own::Whole;
    static void build(Design& d) { sedanCab::Cab(d).everything(); }
    static void body(Design& d) { sedanCab::outside(d); }
};
