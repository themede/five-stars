// Muscle: the cabin, after Dodge Challenger. Model assets/cars/v8.glb.
//
// The headliner and the trim round the glass come out of the source (tools/vehicles/
// cabins/v8.mjs), everything else is built here. Points are written as (x, height above
// the road, z), `at` turns them into body space.
namespace muscleCab {
using dialPrint::stroke;
using dialPrint::dialNumber;

// ---- colours, each one tied to a material in finish() --------------------------------------
const Vec3 padTop(.050f,.051f,.054f);       // soft upper dash, belt line of the doors
const Vec3 hard(.036f,.037f,.040f);         // moulded lower dash, console, seat shields
const Vec3 deep(.014f,.015f,.017f);         // the inside of wells, slots and gaps
const Vec3 leather(.068f,.067f,.069f), pleat(.080f,.079f,.081f);
const Vec3 flame(.560f,.135f,.030f), thread(.720f,.235f,.060f), welt(.030f,.030f,.032f);
const Vec3 satin(.340f,.350f,.365f), bright_(.620f,.640f,.665f), gloss(.010f,.011f,.013f);
const Vec3 carpet(.040f,.040f,.043f), mat_(.054f,.054f,.057f), web(.062f,.062f,.065f);
const Vec3 liner(.215f,.213f,.206f), pillar(.150f,.150f,.147f), grille(.024f,.025f,.027f);
const Vec3 dialFace(.150f,.156f,.152f), dialInk(.006f,.007f,.009f), dialGrey(.10f,.11f,.115f);
const Vec3 glow(.55f,.86f,.80f), white(.80f,.86f,.92f), needleRed(.86f,.030f,.008f);

struct P2 { float x,y; };
struct Edge { float x,y,nx,ny; };
using Outline = std::vector<Edge>;

// Non-uniform cubic through the given points, t from the first one to the last.
template<size_t N> Vec3 curve(const Vec3 (&p)[N],float t) {
    const int n=int(N)-1;
    const float s=clampf(t,0,1)*n;
    const int i=std::min(int(s),n-1);
    const float f=s-i;
    const Vec3 a=p[i],b=p[i+1],d=b-a;
    const float l=std::max(length(d),1e-6f);
    auto slope=[&](Vec3 u,Vec3 v) {
        const float lu=std::max(length(u),1e-6f),lv=std::max(length(v),1e-6f);
        return (v*(lu/lv)+u*(lv/lu))*(l/(lu+lv));
    };
    const Vec3 ta=i>0?slope(a-p[i-1],d):d, tb=i+2<=n?slope(d,p[i+2]-b):d;
    const float f2=f*f,f3=f2*f;
    return a*(2*f3-3*f2+1)+ta*(f3-2*f2+f)+b*(3*f2-2*f3)+tb*(f3-f2);
}
// A surface whose outer side follows from the order of its parameters: d/du x d/dv, or the other way.
template<class F> void skin(Mesh& m,int nu,int nv,Vec3 color,F point,float side=1) {
    const uint32_t base=uint32_t(m.verts.size()),row=nu+1;
    for(int j=0;j<=nv;++j) for(int i=0;i<=nu;++i) {
        SimpleVertex v{};
        v.pos=point(float(i)/nu,float(j)/nv);
        v.col=color;
        m.verts.push_back(v);
    }
    auto tri=[&](uint32_t a,uint32_t b,uint32_t c) {
        const Vec3 p=m.verts[a].pos;
        emitTri(m,a,b,c,cross(m.verts[b].pos-p,m.verts[c].pos-p)*side);
    };
    for(int j=0;j<nv;++j) for(int i=0;i<nu;++i) {
        const uint32_t a=base+j*row+i;
        tri(a,a+1,a+row);
        tri(a+1,a+row+1,a+row);
    }
}
// Convex polygon with rounded corners, counter-clockwise; a corner is (x, y, radius).
Outline rounded(std::initializer_list<Vec3> corner,float step=.03f) {
    std::vector<Vec3> c(corner);
    Outline o;
    const int n=int(c.size());
    for(int i=0;i<n;++i) {
        const Vec3 p=c[i],a=c[(i+n-1)%n],b=c[(i+1)%n];
        Vec3 in=normalize(Vec3(p.x-a.x,p.y-a.y,0)),out=normalize(Vec3(b.x-p.x,b.y-p.y,0));
        const float turn=std::acos(clampf(dot(in,out),-1,1)),r=std::max(p.z,.0004f);
        const float cut=r*std::tan(turn*.5f);
        const Vec3 start=Vec3(p.x,p.y,0)-in*cut,nin(in.y,-in.x,0),mid=start-nin*r;
        const int arc=std::max(1,int(turn*(r<.0042f?1.3f:r<.012f?2.0f:3.2f)+.5f));
        for(int k=0;k<=arc;++k) {
            const float t=turn*k/arc;
            const Vec3 d=nin*std::cos(t)+in*std::sin(t),q=mid+d*r;
            o.push_back({q.x,q.y,d.x,d.y});
        }
        const float rb=std::max(b.z,.0004f);
        const Vec3 next=normalize(Vec3(c[(i+2)%n].x-b.x,c[(i+2)%n].y-b.y,0));
        const float cutB=rb*std::tan(std::acos(clampf(dot(out,next),-1,1))*.5f);
        const Vec3 s=Vec3(p.x,p.y,0)+out*cut,e=Vec3(b.x,b.y,0)-out*cutB;
        const int parts=int(length(e-s)/step);
        for(int k=1;k<=parts;++k) {
            const Vec3 q=lerp(s,e,float(k)/(parts+1));
            o.push_back({q.x,q.y,out.y,-out.x});
        }
    }
    return o;
}
Outline box(float x,float y,float hw,float hh,float r,float step=.03f) {
    return rounded({{x-hw,y-hh,r},{x+hw,y-hh,r},{x+hw,y+hh,r},{x-hw,y+hh,r}},step);
}
Outline circle(float x,float y,float r,int n=40) {
    Outline o;
    for(int i=0;i<n;++i) {
        const float a=TWO_PI*i/n;
        o.push_back({x+r*std::cos(a),y+r*std::sin(a),std::cos(a),std::sin(a)});
    }
    return o;
}
// Rings of (inset, height) round an outline, then `fill` more rings to its middle.
// `place` maps (x, y, height) to body space, so the same plate lies on a plane or on a dash.
template<class F> void rings(Mesh& m,const Outline& o,F place,std::initializer_list<P2> profile,Vec3 color,int fill=1) {
    float cx=0,cy=0;
    for(auto& e:o) {cx+=e.x/o.size();cy+=e.y/o.size();}
    const float e=.0004f;
    const Vec3 q=place(cx,cy,0.f);
    const float side=dot(cross(place(cx+e,cy,0.f)-q,place(cx,cy+e,0.f)-q),place(cx,cy,e)-q)<0?-1.f:1.f;
    const int n=int(o.size());
    const uint32_t base=uint32_t(m.verts.size());
    int rows=0;
    auto row=[&](auto f) {
        for(auto& k:o) {
            SimpleVertex v{};
            v.pos=f(k);
            v.col=color;
            m.verts.push_back(v);
        }
        ++rows;
    };
    P2 last{0,0};
    for(auto& p:profile) {
        row([&](const Edge& k){return place(k.x-k.nx*p.x,k.y-k.ny*p.x,p.y);});
        last=p;
    }
    for(int i=1;i<=fill;++i) row([&](const Edge& k) {
        const float t=float(i)/fill;
        return place(lerpf(k.x-k.nx*last.x,cx,t),lerpf(k.y-k.ny*last.x,cy,t),last.y);
    });
    auto tri=[&](uint32_t a,uint32_t b,uint32_t c) {
        const Vec3 p=m.verts[a].pos;
        emitTri(m,a,b,c,cross(m.verts[b].pos-p,m.verts[c].pos-p)*side);
    };
    for(int j=0;j+1<rows;++j) for(int i=0;i<n;++i) {
        const uint32_t a=base+j*n+i,b=base+j*n+(i+1)%n;
        tri(a,b,a+n);
        tri(b,b+n,a+n);
    }
}
// Half-round moulding along an outline.
template<class F> void bezel(Mesh& m,const Outline& o,F place,float w,float h,Vec3 color,float from=0) {
    rings(m,o,place,{{-w,from},{-w*.86f,from+h*.52f},{-w*.45f,from+h*.90f},{0,from+h},
                     {w*.45f,from+h*.90f},{w*.86f,from+h*.52f},{w,from}},color,0);
}
// Raised key or panel with a rolled edge.
template<class F> void key(Mesh& m,const Outline& o,F place,float h,float r,Vec3 color,int fill=1,float from=0) {
    rings(m,o,place,{{0,from},{0,from+h-r},{r*.3f,from+h-r*.3f},{r,from+h},{r*1.6f,from+h}},color,fill);
}
// Round cord along a path.
template<class P> void cord(Mesh& m,int n,P path,float r,Vec3 color,int seg=6,bool closed=false) {
    const uint32_t base=uint32_t(m.verts.size());
    Vec3 up(.31f,.83f,.47f);
    const int rows=closed?n:n+1;
    std::vector<Vec3> mid;
    for(int i=0;i<rows;++i) {
        const float t=float(i)/n,e=.25f/n;
        const Vec3 c=path(t),a=path(closed?t-e+(t<e?1:0):std::max(0.f,t-e)),b=path(closed?t+e-(t+e>1?1:0):std::min(1.f,t+e));
        const Vec3 dir=normalizeSafe(b-a,Z);
        const Vec3 s=normalizeSafe(cross(dir,up),X);
        up=cross(s,dir);
        mid.push_back(c);
        for(int k=0;k<seg;++k) {
            const float w=TWO_PI*k/seg;
            SimpleVertex v{};
            v.pos=c+(s*std::cos(w)+up*std::sin(w))*r;
            v.col=color;
            m.verts.push_back(v);
        }
    }
    for(int i=0;i<(closed?n:n);++i) for(int k=0;k<seg;++k) {
        const uint32_t a=base+i*seg+k,b=base+i*seg+(k+1)%seg,d=base+((i+1)%rows)*seg+k,e=base+((i+1)%rows)*seg+(k+1)%seg;
        const Vec3 out=(m.verts[a].pos+m.verts[b].pos)*.5f-mid[i];
        emitTri(m,a,b,d,out);
        emitTri(m,b,e,d,out);
    }
}
// Upholstered block: a rounded box with enough faces to swell in the middle.
void soft(Mesh& m,Vec3 p,Vec3 half,float r,float swell,Vec3 color,Quat rot=flat,int n=9) {
    r=std::min(r,.96f*std::min(half.x,std::min(half.y,half.z)));
    const Vec3 core=half-Vec3(r,r,r);
    auto even=[&](float t,float h) {        // half the samples in the fillets
        const float a=std::fabs(2*t-1),flat_=(h-r)/h;
        const float k=a<.5f?a*2*flat_:flat_+(1-flat_)*(a-.5f)*2;
        return (t<.5f?-1:1)*k*h;
    };
    for(int i=0;i<3;++i) for(float side:{-1.f,1.f}) {
        const Vec3 a=i==0?X:i==1?Y:Z,b=i==0?Z:X,d=i==1?Z:Y;
        patch(m,n,n,rotate(rot,a*side),color,[&](float u,float v) {
            Vec3 q=a*(dot(half,a)*side)+b*even(u,dot(half,b))+d*even(v,dot(half,d));
            const Vec3 t(clampf(q.x,-core.x,core.x),clampf(q.y,-core.y,core.y),clampf(q.z,-core.z,core.z));
            Vec3 s=t+normalizeSafe(q-t,a)*r;
            auto bulge=[&](float c,float h){const float k=c/h;return 1-k*k;};
            const float fx=bulge(s.x,half.x*1.02f),fy=bulge(s.y,half.y*1.02f),fz=bulge(s.z,half.z*1.02f);
            s+=Vec3(s.x/half.x*fy*fz,s.y/half.y*fx*fz,s.z/half.z*fx*fy)*swell;
            return p+rotate(rot,s);
        });
    }
}
template<class P,class N> void stitch(Mesh& m,int n,P path,N normal,Vec3 color=thread,float width=.0013f) {
    for(int i=0;i<n;++i) {
        const Vec3 up=normal((i+.3f)/n);
        stroke(m,up,path(float(i)/n)+up*.0009f,path((i+.62f)/n)+up*.0009f,width,color);
    }
}
// A flat working plane: x to the right, y up along it, h out of it.
struct Frame {
    Vec3 o; Quat q;
    Vec3 operator()(float x,float y,float h=0) const {return o+rotate(q,Vec3(x,y,-h));}
    Vec3 out() const {return rotate(q,-Z);}
    Vec3 up() const {return rotate(q,Y);}
};
float hump(float x,float half,float fade) {return 1-smooth((std::fabs(x)-half)/fade);}
float mph(float v) {return v;}

struct Cabin {
    Design& d;
    CarBody::CityModel& m;
    CabinLive& live;
    Mesh &c,&metal,&lit;
    const float g,seatX;
    // Lower edge of the windscreen trim out of the source: the dash runs up to it.
    static float cowlZ(float x) {const float s=x*x;return .965f-.27f*s-.875f*s*s*s*s;}
    static float cowlY(float x) {return .944f-.045f*x*x;}
    explicit Cabin(Design& design):d(design),m(design.m),live(design.m.live),c(design.m.cabin),metal(design.m.metal),
        lit(design.m.glow),g(design.g),seatX(std::fabs(design.cab.hip.x)) {}
    Vec3 at(float x,float y,float z) const {return Vec3(x,g+y,z);}

    void finish() {
        auto is=[&](Vec3 color,Cover what){live.covers.push_back({color,int(what)});};
        is(padTop,Cover::Hide); is(hard,Cover::Polymer); is(deep,Cover::Polymer); is(leather,Cover::Hide);
        is(pleat,Cover::Perforated); is(flame,Cover::Hide); is(thread,Cover::Cloth); is(welt,Cover::Hide);
        is(satin,Cover::Brushed); is(bright_,Cover::Brushed); is(gloss,Cover::Lacquer); is(carpet,Cover::Cloth);
        is(mat_,Cover::Cloth); is(web,Cover::Cloth); is(liner,Cover::Suede); is(pillar,Cover::Polymer);
        is(grille,Cover::Polymer); is(dialInk,Cover::Polymer); is(white,Cover::Polymer);
        is(Vec3(.62f,.03f,.02f),Cover::Polymer);
    }
    void dress(Mesh& part,size_t from) const {     // the doors: their mesh is finished as bodywork
        for(size_t i=from;i<part.verts.size();++i) {
            Cover mat=Cover::Polymer;
            for(auto& k:live.covers) if(lengthSq(part.verts[i].col-k.first)<1e-7f) mat=Cover(k.second);
            part.verts[i].uv[0]=-float(mat);
        }
    }
    // The source closes its body with a tub: a wall behind the front seats, a lid over the
    // rear ones, pieces of a seat and of a lever. Only the playable model drops them.
    void clearSource() {
        Mesh& s=m.shell;
        size_t kept=0;
        for(size_t i=0;i<s.idx.size();i+=3) {
            bool tub=true;
            for(int k=0;k<3;++k) {
                const auto& v=s.verts[s.idx[i+k]];
                const float y=v.pos.y-g;
                if(lengthSq(v.col-Vec3(.012f,.016f,.021f))>1e-6f || std::fabs(v.pos.x)>.875f ||
                   y<.27f || y>1.075f || v.pos.z<-2.1f || v.pos.z>.70f) {tub=false;break;}
            }
            if(!tub) for(int k=0;k<3;++k) s.idx[kept++]=s.idx[i+k];
        }
        s.idx.resize(kept);
        // The scoop of the bonnet is open to the road: a dark tray behind its mouth, part of the bonnet.
        Mesh& lid=m.panel[PanelHood];
        const size_t from=lid.verts.size();
        const float x1=.238f,zf=1.935f,zr=1.560f,low=.884f,high=.988f;
        skin(lid,4,4,deep,[&](float u,float v){return at(lerpf(-x1,x1,u),low,lerpf(zf,zr,v));},1);
        skin(lid,4,2,deep,[&](float u,float v){return at(lerpf(-x1,x1,u),lerpf(low,high,v),zr);},1);
        for(float e:{-1.f,1.f}) skin(lid,6,2,deep,[&](float u,float v){const float z=lerpf(zf,zr,u);return at(e*x1,lerpf(low,lerpf(.890f,.975f,smooth((zf-z)*5)),v),z);},-e);
        dress(lid,from);
        // The body turns its paint in round the side windows; from the seats that lip is a black seal.
        SimpleVertex seal{};
        for(auto& v:s.verts) if(lengthSq(v.col-Vec3(.012f,.016f,.021f))<1e-6f) {seal=v;break;}
        for(size_t i=0;i<s.idx.size();i+=3) {
            Vec3 mid,p[3];
            for(int k=0;k<3;++k) {p[k]=s.verts[s.idx[i+k]].pos;mid+=p[k]/3.f;}
            const float y=mid.y-g,ax=std::fabs(mid.x);
            if(ax<.50f || ax>.90f || y<.93f || y>1.36f || mid.z<-1.36f || mid.z>.66f) continue;
            const Vec3 n=normalizeSafe(cross(p[1]-p[0],p[2]-p[0]),Y);
            if(dot(n,normalize(at(0,1.02f,clampf(mid.z,-.9f,.2f))-mid))<.10f) continue;
            for(int k=0;k<3;++k) {
                SimpleVertex v=s.verts[s.idx[i+k]];
                v.col=seal.col;v.uv[0]=seal.uv[0];v.uv[1]=seal.uv[1];
                s.idx[i+k]=uint32_t(s.verts.size());
                s.verts.push_back(v);
            }
        }
    }

    // ---- dash ------------------------------------------------------------------------------
    // 1 behind the instrument hood, where the slab steps back to make room for the dials.
    float bay(float x) const {return hump(x-d.cab.wheelHub.x,.198f,.034f);}
    static constexpr float half=.750f;
    Vec3 upper(float x,float v) const {             // the rolled pad, cowl to underside
        const float k=bay(x),e=saturate((std::fabs(x)-.712f)/.038f),round=.030f*(1-std::sqrt(1-e*e));
        const float zc=cowlZ(x)+.008f,yc=cowlY(x)-.004f;
        const Vec3 p[]={{0,yc+.012f,zc+.022f},{0,.914f,lerpf(zc,.560f,.55f)},{0,.897f,.560f},{0,.888f,.506f},{0,.868f,.470f},
                        {0,.842f,.460f},{0,.818f,.467f},{0,.804f,.488f},{0,.800f,.522f}};
        Vec3 q=curve(p,v);
        const float forward=smooth((v-.12f)*4);
        return at(x,q.y,q.z+(k*.098f+round)*forward);
    }
    float shoulder(float s,float v) const {return s*lerpf(.806f,half,smooth(v*5.5f));}
    Vec3 lower(float x,float v) const {             // from under the pad to the toe board
        const float k=bay(x),e=saturate((std::fabs(x)-.712f)/.038f);
        const Vec3 p[]={{0,.803f,.520f},{0,.796f,.497f},{0,.782f,.490f},{0,.740f,.483f},{0,.690f,.484f},{0,.640f,.496f},
                        {0,.592f,.518f},{0,.560f,.548f},{0,.545f,.600f},{0,.542f,.700f},{0,.548f,.800f}};
        Vec3 q=curve(p,v);
        if(q.y>.708f) {                             // a shelf under the dials
            const float over=q.y-.708f;
            q.y=lerpf(q.y,.708f+.05f*over,k);
            q.z=lerpf(q.z,.487f+1.15f*over,k);
        }
        return at(x,q.y,q.z+.028f*(1-std::sqrt(1-e*e)));
    }
    // (x, height above the road) on the face of the lower dash, h out of it.
    Vec3 fascia(float x,float y,float h) const {
        auto v=[&](float want) {
            float lo=.18f,hi=.72f;
            for(int i=0;i<18;++i) {const float t=(lo+hi)*.5f;(lower(x,t).y-g>want?lo:hi)=t;}
            return lo;
        };
        const float t=v(y);
        const Vec3 p=lower(x,t),dv=lower(x,t+.01f)-lower(x,t-.01f);
        return p+normalize(cross(X,dv))*h;
    }
    void dash() {
        skin(c,84,32,padTop,[&](float u,float v){return upper(shoulder(2*u-1,v),v);},1);
        skin(c,76,26,hard,[&](float u,float v){return lower(half*(2*u-1),v);},1);
        for(float s:{-1.f,1.f}) {                   // the ends, towards the doors
            skin(c,26,4,padTop,[&](float u,float v) {
                const float w=.22f+.78f*u;
                const Vec3 a=upper(shoulder(s,w),w);
                return lerp(a,Vec3(s*(half+.004f),a.y,std::max(a.z,.660f)),v);
            },-s);
            skin(c,26,4,hard,[&](float u,float v) {
                const Vec3 a=lower(s*half,u);
                return lerp(a,Vec3(s*(half+.004f),a.y,std::max(a.z,.660f)),v);
            },-s);
        }
        // Bright line in the groove under the roll, from the doors to the hood and the stack.
        auto line=[&](float a,float b,int n) {
            cord(metal,n,[&](float t){return lower(lerpf(a,b,t),.112f)-Z*.0015f;},.0026f,bright_,8);
        };
        line(-.746f,-.585f,12);
        line(.170f,.746f,40);
        // Seam of the pad and its stitching, a hand's breadth behind the edge.
        auto seam=[&](float a,float b,int n) {
            auto run=[&](float dv){return [=](float t){const float x=lerpf(a,b,t);return upper(x*1.0f,.418f+dv);};};
            cord(c,n,run(0),.0011f,welt,5);
            stitch(c,n*3,run(.012f),[](float){return normalize(Vec3(0,1,-.55f));});
        };
        seam(-.128f,.736f,70);
        seam(-.736f,-.602f,10);
        // Defroster slots along the glass.
        for(int i=-9;i<=9;++i) if(i) {
            const float x=.066f*i;
            auto face=[&](float px,float py,float h){return upper(px,.085f-py)+Y*h;};
            key(c,box(x,0,.026f,.012f,.004f),face,.0012f,.0008f,deep,1,.0008f);
        }
        // Speaker in the middle of the slab, a light sensor beyond it.
        auto lid=[&](float x,float y,float h){return upper(x,y)+Y*h;};
        const Outline cloth=rounded({{-.082f,.170f,.016f},{.082f,.170f,.016f},{.088f,.262f,.016f},{-.088f,.262f,.016f}});
        bezel(c,cloth,lid,.0024f,.0022f,hard,.0004f);
        rings(c,cloth,lid,{{.0010f,.0012f},{.004f,.0024f}},grille,3);
        for(int i=-12;i<=12;++i) skin(c,1,5,deep,[&](float u,float v){return lid(.0062f*i+.0014f*(2*u-1),lerpf(.181f,.252f,v),.0036f);},1);
        pad(c,upper(0,.105f)+Y*.002f,{.011f,.0055f,.011f},.0052f,gloss);
        passenger();
        vents();
        for(float s:{-1.f,1.f}) skin(c,4,4,hard,[&](float u,float v){return at(s*lerpf(.700f,.856f,u),.884f+.010f*v,lerpf(.600f,.840f,v));},-s);     // the corner by the pillar
        // Knee panel under the column.
        auto low=[&](float x,float y,float h){return fascia(x,y,h);};
        const Outline knee=rounded({{-.560f,.578f,.018f},{-.205f,.578f,.018f},{-.198f,.688f,.018f},{-.585f,.688f,.018f}});
        rings(c,knee,low,{{-.0035f,.0008f},{.004f,.0008f}},deep,0);
        rings(c,knee,low,{{0,.0006f},{.0004f,.0034f},{.0018f,.0052f},{.0046f,.0060f},{.012f,.0060f}},hard,6);
    }
    void passenger() {
        auto face=[&](float x,float y,float h){return fascia(x,y,h);};
        // Glove box lid: a gap, the lid standing proud of it, a latch in its own dish.
        const Outline lid=rounded({{.188f,.590f,.016f},{.678f,.590f,.016f},{.598f,.742f,.016f},{.182f,.742f,.016f}});
        rings(c,lid,face,{{-.0035f,.0008f},{.004f,.0008f}},deep,0);
        rings(c,lid,face,{{0,.0006f},{.0004f,.0034f},{.0018f,.0052f},{.0046f,.0060f},{.012f,.0060f}},hard,9);
        const Outline dish=box(.420f,.716f,.046f,.0125f,.0125f);
        bezel(metal,dish,[&](float x,float y,float h){return fascia(x,y,h+.0055f);},.0022f,.0024f,bright_);
        rings(c,dish,[&](float x,float y,float h){return fascia(x,y,h+.0066f);},{{0,0},{.003f,.0002f}},deep,2);
        key(metal,box(.420f,.719f,.040f,.0065f,.006f),[&](float x,float y,float h){return fascia(x,y,h+.0068f);},.0045f,.0026f,satin,2);
        // Brushed spear between the bright line and the lid.
        const Outline spear=rounded({{.196f,.7575f,.006f},{.545f,.7575f,.006f},{.545f,.7785f,.006f},{.196f,.7785f,.006f}});
        rings(c,spear,face,{{-.0022f,.0006f},{.002f,.0006f}},deep,0);
        key(c,spear,face,.0026f,.0016f,satin,8);
    }
    // Louvred outlet: bright frame, black throat, vanes, a tab to steer them.
    template<class F> void outlet(F face,float x,float y,float hw,float hh,int vanes) {
        const Outline o=box(x,y,hw,hh,hh*.42f);
        rings(c,o,face,{{-.0085f,-.002f},{-.0080f,.003f},{-.0060f,.0062f},{-.0035f,.0072f},{0,.0072f}},hard,0);
        bezel(metal,o,face,.0036f,.0040f,satin,.0056f);
        rings(c,o,face,{{.0028f,.0076f},{.0036f,.0040f},{.0040f,.0012f},{.006f,.0010f}},deep,1);
        for(int i=0;i<vanes;++i) {
            const float t=(i+.5f)/vanes*2-1,py=y+t*(hh-.0045f),w=hw-.0050f-(std::fabs(t)>.7f?.006f:0.f);
            skin(c,6,3,grille,[&](float u,float v){return face(x+(2*u-1)*w,py+.0021f-.0050f*v,.0066f-.0040f*std::fabs(2*v-1)*(v<.5f?1.f:.35f));},vaneSide(face,x,y));
        }
        for(float s:{-.5f,.5f}) key(c,box(x+s*hw,y,.0008f,hh-.006f,.0004f),face,.0058f,.0004f,deep);
        key(c,box(x,y,.0095f,.0052f,.0026f),face,.0100f,.0016f,hard);
        key(metal,box(x,y,.0062f,.0011f,.0006f),face,.0006f,.0003f,satin,1,.0100f);
    }
    template<class F> static float vaneSide(F face,float x,float y) {
        const float e=.0004f;
        const Vec3 q=face(x,y,0.f);
        return dot(cross(face(x+e,y,0.f)-q,face(x,y-e,0.f)-q),face(x,y,e)-q)<0?-1.f:1.f;
    }
    void vents() {
        auto face=[&](float x,float y,float h){return fascia(x,y,h);};
        for(float s:{-1.f,1.f}) outlet(face,s*.671f,.742f,.052f,.030f,5);
        // Lamp switch and dimmer beside the column, release of the bonnet below them.
        const Frame f{fascia(-.655f,.660f,.0f),Quat::rotX(-.12f)};
        bezel(metal,circle(0,0,.0225f),f,.0022f,.003f,satin,.001f);
        rings(c,circle(0,0,.0215f),f,{{0,.002f},{.001f,.0018f}},deep,1);
        knob(f,0,0,.0165f,.017f);
        for(int i=-2;i<=2;++i) {
            const float a=.52f*i;
            stroke(lit,f.out(),f(.0186f*std::sin(a),.0186f*std::cos(a),.0024f),f(.0206f*std::sin(a),.0206f*std::cos(a),.0024f),.0012f,glow);
        }
    }
    // Turned knob with a rubbered skirt, satin crown and a white mark.
    void knob(const Frame& f,float x,float y,float r,float h,Vec3 mark=white) {
        Outline o;
        const int n=54;
        for(int i=0;i<n;++i) {
            const float a=TWO_PI*i/n,k=r*(i%3==0?.965f:1.f);
            o.push_back({x+k*std::cos(a),y+k*std::sin(a),std::cos(a),std::sin(a)});
        }
        rings(c,o,f,{{-.0012f,0},{0,h*.12f},{.0004f,h*.80f},{.0014f,h*.86f}},hard,0);
        rings(metal,circle(x,y,r-.0012f,36),f,{{0,h*.84f},{.0006f,h*.96f},{.0026f,h}},satin,0);
        rings(c,circle(x,y,r-.0036f,36),f,{{0,h},{.0012f,h-.0014f},{.003f,h-.0016f}},gloss,1);
        stroke(lit,f.out(),f(x,y+r*.34f,h-.0012f),f(x,y+r*.70f,h-.0012f),.0017f,mark);
    }

    // ---- instruments -----------------------------------------------------------------------
    static constexpr float rake=.36f;
    Frame cluster() const {return {at(d.cab.wheelHub.x,.793f,.520f),Quat::rotX(rake)};}
    void instruments() {
        const Frame f=cluster();
        const Vec3 n=f.out();
        // The hood: a trapezoid with soft corners, rolled lip, black inside. It overhangs at
        // the top, stands almost flush at its foot, and dies away in the pad behind.
        const Vec3 line[]={{-.2225f,-.092f,0},{-.2140f,-.050f,0},{-.1990f,.012f,0},{-.1835f,.066f,0},{-.1690f,.0945f,0},{-.1390f,.1080f,0},
                           {-.080f,.1115f,0},{0,.1125f,0},{.080f,.1115f,0},{.1390f,.1080f,0},{.1690f,.0945f,0},{.1835f,.066f,0},
                           {.1990f,.012f,0},{.2140f,-.050f,0},{.2225f,-.092f,0}};
        auto hood=[&](float u,float off,float h) {
            const Vec3 p=curve(line,u),t=normalize(curve(line,std::min(1.f,u+.004f))-curve(line,std::max(0.f,u-.004f)));
            const Vec3 side(-t.y,t.x,0);
            const float reach=lerpf(.40f,1.f,smooth((p.y+.085f)/.17f));
            return f(p.x+side.x*off,p.y+side.y*off,h>0?h*reach:h);
        };
        const Vec3 lip[]={{0,-.002f,0},{0,.030f,0},{.0004f,.060f,0},{.0022f,.0715f,0},{.0068f,.0775f,0},{.0125f,.0750f,0},{.0165f,.0655f,0}};
        skin(c,96,12,deep,[&](float u,float v){const Vec3 q=curve(lip,v*.5f);return hood(u,q.x,q.y);},-1);
        skin(c,96,12,padTop,[&](float u,float v){const Vec3 q=curve(lip,.5f+v*.5f);return hood(u,q.x,q.y);},-1);
        skin(c,96,16,padTop,[&](float u,float v) {
            const Vec3 a=hood(u,.0165f,.0655f);
            const float top=smooth((a.y-g-.74f)/.10f);
            const Vec3 b(a.x*1.0f,g+lerpf(a.y-g-.012f,.895f,top),.665f);
            return lerp(a,b,v)+Y*(.016f*top*std::sin(PI*v)*(1-v*.4f));
        },-1);
        auto crest=[&](float t){return hood(.13f+.74f*t,.0158f,.0668f);};
        stitch(c,96,crest,[&](float){return normalize(n*.75f+Y*.65f);});
        // Black panel behind the dials.
        const Outline plate=rounded({{-.2235f,-.094f,.004f},{.2235f,-.094f,.004f},{.1720f,.1135f,.044f},{-.1720f,.1135f,.044f}});
        rings(c,plate,f,{{0,-.0015f},{.004f,-.001f}},gloss,3);
        struct Dial { float x,y,r; } dial[4]={{-.1535f,-.012f,.0365f},{-.0590f,-.002f,.0545f},{.0590f,-.002f,.0545f},{.1535f,-.012f,.0365f}};
        const float sweep=2.25f,small=1.02f,top=8000.f,vmax=180.f;
        const float red0=carSpec(CarKind::Muscle).engine.redlineRpm/top;
        for(int i=0;i<4;++i) {
            const Dial k=dial[i];
            const bool big=i==1||i==2;
            const Frame p{f(k.x,k.y,0),f.q};
            // Cup, bright ring, white face with a grey track, all standing on the black panel.
            rings(c,circle(0,0,k.r+.0052f,64),p,{{-.0012f,0},{0,.008f},{.0012f,.0110f},{.0034f,.0112f}},hard,0);
            rings(metal,circle(0,0,k.r+.0022f,64),p,{{-.0012f,.0106f},{-.0006f,.0124f},{.0006f,.0130f},{.0018f,.0122f},{.0026f,.0098f}},bright_,0);
            rings(c,circle(0,0,k.r,64),p,{{0,.0112f},{.0006f,.0014f}},deep,0);
            rings(lit,circle(0,0,k.r-.0003f,64),p,{{0,.0012f},{.004f,.0012f}},dialFace,2);
            auto ray=[&](float a,float r,float h=.0016f){return p(-r*std::sin(a),r*std::cos(a),h);};
            auto arc=[&](float a0,float a1,float r,float w,Vec3 color,float h) {
                skin(lit,30,1,color,[&](float u,float v){return ray(lerpf(a0,a1,u),r+w*(v-.5f),h);},1);
            };
            if(big) {
                const bool speed=i==2;
                const int major=speed?9:8,minor=speed?4:5;
                arc(sweep,-sweep,k.r-.0040f,.0008f,dialGrey,.0014f);
                if(!speed) arc(lerpf(sweep,-sweep,red0),-sweep,k.r-.0066f,.0046f,needleRed,.0014f);
                for(int j=0;j<=major*minor;++j) {
                    const float a=lerpf(sweep,-sweep,float(j)/(major*minor));
                    const bool whole=j%minor==0;
                    stroke(lit,n,ray(a,k.r-.0042f),ray(a,k.r-(whole?.0125f:.0085f)),whole?.0021f:.0009f,dialInk);
                    if(whole) dialNumber(lit,p.q,ray(a,k.r-(speed?.0212f:.0205f),.0018f),j/minor*(speed?20:1),speed?.154f:.235f,dialInk);
                }
                lcdLegend(lit,p(speed?-.0052f:-.0052f,.0205f,.0018f),p.q,speed?"MPH":"RPM",.98f,dialInk);
                // The display window: road speed in one, the gear in the other.
                const Outline w=box(0,-.0305f,speed?.0165f:.0105f,.0082f,.0024f);
                bezel(c,w,p,.0011f,.0012f,hard,.0014f);
                rings(lit,w,p,{{0,.0018f},{.001f,.0018f}},Vec3(.010f,.022f,.024f),1);
                if(speed) lcdLegend(lit,p(-.0050f,-.0425f,.0018f),p.q,"KM/H",.70f,dialInk);
                else lcdLegend(lit,p(-.0050f,-.0425f,.0018f),p.q,"GEAR",.70f,dialInk);
                live.texts.push_back({p(0,-.0305f,.0024f),p.q,speed?CabinLive::Writes::Kmh:CabinLive::Writes::Gear,speed?.205f:.225f,.0088f,glow});
            } else {
                const bool fuel=i==3;
                arc(small,-small,k.r-.0040f,.0007f,dialGrey,.0014f);
                arc(fuel?small:-small*.76f,fuel?small*.76f:-small,k.r-.0060f,.0036f,needleRed,.0014f);
                for(int j=0;j<=8;++j) {
                    const float a=lerpf(small,-small,j/8.f);
                    stroke(lit,n,ray(a,k.r-.0040f),ray(a,k.r-(j%4?.0075f:.0112f)),j%4?.0009f:.0018f,dialInk);
                }
                lcdLegend(lit,ray(small+.10f,k.r-.0165f,.0018f)-X*.0012f,p.q,fuel?"E":"C",1.30f,dialInk);
                lcdLegend(lit,ray(-small-.10f,k.r-.0165f,.0018f)-X*.0018f,p.q,fuel?"F":"H",1.30f,dialInk);
                // Pump and thermometer, drawn.
                const Vec3 o=p(0,-.0165f,.0018f),ux=X,uy=f.up();
                if(fuel) {
                    stroke(lit,n,o-uy*.0045f,o+uy*.0045f,.0058f,dialInk);
                    stroke(lit,n,o+uy*.0012f+n*.0002f,o+uy*.0034f+n*.0002f,.0036f,dialFace);
                    stroke(lit,n,o+ux*.0045f-uy*.0034f,o+ux*.0045f+uy*.0030f,.0009f,dialInk);
                    stroke(lit,n,o+ux*.0026f+uy*.0042f,o+ux*.0046f+uy*.0028f,.0009f,dialInk);
                } else {
                    stroke(lit,n,o-uy*.001f,o+uy*.0058f,.0022f,dialInk);
                    disc(lit,o-uy*.0024f,n,.0024f,dialInk,14);
                    for(int j=0;j<2;++j) stroke(lit,n,o+uy*(.0028f+.0022f*j),o+uy*(.0028f+.0022f*j)+ux*.0030f,.0007f,dialInk);
                    for(float s:{-1.f,1.f}) stroke(lit,n,o-uy*.0052f+ux*(s*.0055f),o-uy*.0052f+ux*(s*.0018f),.0009f,dialInk);
                }
            }
            CabinLive::Hand hand;
            hand.at=p(0,0,.0046f);
            hand.rot=p.q;
            hand.tint=needleRed;
            hand.reads=i==0?CabinLive::Reads::Coolant:i==1?CabinLive::Reads::Rpm:i==2?CabinLive::Reads::Mph:CabinLive::Reads::Fuel;
            hand.lo=i==0?50.f:0.f;
            hand.hi=i==0?130.f:i==1?top:i==2?vmax:1.f;
            hand.sweepFrom=big?sweep:small;
            hand.sweepTo=-hand.sweepFrom;
            hand.length=big?1.f:.66f;
            hand.width=big?1.f:.80f;
            live.hands.push_back(hand);
            const float hub=big?.0074f:.0050f;
            rings(c,circle(0,0,hub,32),p,{{0,.0052f},{.0004f,.0080f},{.0018f,.0090f}},hard,1);
            rings(metal,circle(0,0,hub*.60f,28),p,{{0,.0090f},{.0004f,.0098f},{.0010f,.0100f}},bright_,1);
        }
        m.dial[0]=f(dial[2].x,dial[2].y,.006f);
        m.dial[1]=f(dial[1].x,dial[1].y,.006f);
        m.readout=f(dial[2].x,dial[2].y-.0305f,.003f);
        patch(m.needle,1,3,-Z,Vec3(1),[](float u,float v){return Vec3((u*2-1)*lerpf(.00165f,.00062f,v),-.0125f+.0575f*v,0);});
        using T=CabinLive::Tells;
        live.lamps.push_back({f(-.1130f,.0400f,.002f),f.q,T::Lights,.150f});
        live.lamps.push_back({f(.1130f,.0400f,.002f),f.q,T::Brake,.150f});
        live.lamps.push_back({f(0,.0560f,.002f),f.q,T::Abs,.140f});
        live.lamps.push_back({f(0,-.0600f,.002f),f.q,T::Traction,.140f});
        live.tank=70.f;
        column(f);
    }
    void column(const Frame&) {
        const Vec3 axis=rotate(d.cab.wheelRot,Z),hub=d.cab.wheelHub;
        const Vec3 up=rotate(d.cab.wheelRot,Y);
        // Two-piece shroud: oval, wider than high, flaring towards the dash.
        auto shroud=[&](float u,float v) {
            const float a=u*TWO_PI,r=lerpf(.047f,.066f,smooth(v));
            return hub-axis*lerpf(.052f,.265f,v)+X*(r*1.10f*std::cos(a))+up*(r*.86f*std::sin(a)-.012f*v);
        };
        skin(c,40,12,hard,shroud,1);
        skin(c,40,3,deep,[&](float u,float v){const Vec3 a=shroud(u,0);return lerp(a,hub-axis*.050f,v);},-1);
        for(float s:{0.f,.5f}) cord(c,14,[&](float t){return shroud(s,t);},.0014f,deep,5);
        // One stalk on the left as in the real car, a short lever of the cruise control on the right.
        auto stalk=[&](float s,float reach,float thick) {
            const Vec3 a=hub-axis*.105f+X*(s*.045f),b=a+X*(s*reach)+axis*.030f+up*.022f;
            cord(c,8,[&](float t){return lerp(a,b,t)+axis*(.010f*std::sin(PI*t));},thick,hard,10);
            const Vec3 dir=normalize(b-a);
            const Quat turn=Quat::rotY(s*-.18f)*Quat::rotZ(s*.16f);
            soft(c,b,{.026f,thick*1.25f,thick*1.15f},thick*.9f,.0010f,hard,turn,6);
            cord(metal,3,[&](float t){return b+dir*lerpf(.0245f,.0275f,t);},thick*1.02f,satin,14);
            const Vec3 e1=normalize(cross(dir,axis)),e2=cross(dir,e1);
            skin(metal,14,2,satin,[&](float u,float v){return b+dir*.0275f+(e1*std::cos(u*TWO_PI)+e2*std::sin(u*TWO_PI))*(thick*1.02f*(1-v));},1);
            for(int j=0;j<3;++j) stroke(lit,axis,b-dir*(.013f-.009f*j)+axis*(thick*1.2f+.0012f)-up*.003f,b-dir*(.013f-.009f*j)+axis*(thick*1.2f+.0012f)+up*.003f,.0011f,white);
        };
        stalk(-1,.108f,.0082f);
        stalk(1,.070f,.0070f);
        // Key barrel on the dash, right of the column.
        const Frame f{fascia(-.150f,.655f,0),Quat::rotX(-.06f)};
        bezel(metal,circle(0,0,.0190f,40),f,.0034f,.0055f,satin,.001f);
        rings(c,circle(0,0,.0180f,40),f,{{0,.005f},{.002f,.0066f},{.004f,.0066f}},hard,1);
        key(c,box(0,0,.0014f,.0072f,.0008f),f,.0006f,.0002f,deep,1,.0066f);
        for(int i=0;i<3;++i) stroke(lit,f.out(),f(.0136f*std::sin(-.9f+.9f*i),.0136f*std::cos(-.9f+.9f*i),.0070f),f(.0160f*std::sin(-.9f+.9f*i),.0160f*std::cos(-.9f+.9f*i),.0070f),.0012f,white);
    }

    // ---- wheel, in its own frame: +X to the driver's left, +Z to him --------------------------
    void wheel() {
        Mesh& w=m.steering;
        w.verts.clear();
        w.idx.clear();
        // Leather rim with thumb swells above the spokes; the hands close on a circle of .180.
        auto rim=[](float a,float b) {
            const float up=std::sin(a),thumb=std::exp(-sq((up-.36f)*5.2f));
            const float rr=.0148f+.0006f*thumb,rz=.0156f+.0022f*thumb;
            const float r=.1800f+rr*std::cos(b);
            return Vec3(r*std::cos(a),r*std::sin(a),rz*std::sin(b)-.002f*thumb*std::cos(b));
        };
        skin(w,112,16,welt,[&](float u,float v){return rim(u*TWO_PI,v*TWO_PI);},1);
        for(int s=0;s<4;++s) {                       // the seams where the leather is joined
            const float a=(s<2?.62f:-.72f)*(s%2?1.f:-1.f)+(s%2?0.f:PI);
            cord(w,18,[&](float t){const float b=t*TWO_PI;const Vec3 q=rim(a,b);return q+normalize(Vec3(std::cos(a)*std::cos(b),std::sin(a)*std::cos(b),std::sin(b)))*.0002f;},.0010f,deep,5,true);
        }
        for(int j=0;j<150;++j) {
            auto p=[&](float t){return rim(t*TWO_PI/150,2.42f)+Vec3(0,0,.0006f);};
            const float a=j*TWO_PI/150;
            stroke(w,normalize(Vec3(-std::cos(a)*.75f,-std::sin(a)*.75f,.66f)),p(float(j)),p(j+.55f),.0013f,thread);
        }
        // Side spokes: a broad dished arm, satin insert, two banks of keys on its shoulder.
        for(float s:{-1.f,1.f}) {
            auto arm=[&](float u,float v,float lift) {
                const float x=lerpf(.040f,.170f,u),drop=-.010f-.020f*u*u;
                const float halfW=lerpf(.034f,.0200f,smooth(u*1.15f))+.010f*smooth((u-.80f)*5);
                const float t=2*v-1;
                return Vec3(s*x,drop+halfW*t,lerpf(.020f,.004f,smooth(u))+.0055f*(1-t*t*t*t)+lift);
            };
            skin(w,20,12,hard,[&](float u,float v){return arm(u,v,0);},s);
            skin(w,20,12,hard,[&](float u,float v){return arm(u,v,-.017f-.004f*std::sin(PI*v));},-s);
            for(float e:{0.f,1.f}) skin(w,20,3,hard,[&](float u,float v){return arm(u,e,-.017f*v);},s*(e>0?-1.f:1.f)*-1.f);
            auto on=[&](float x,float y,float h) {const float u=saturate((x-.040f)/.130f);const Vec3 q=arm(u,.5f,0);return Vec3(s*x,q.y+y,q.z+h);};
            const Outline shell=rounded({{.068f,-.0190f,.006f},{.140f,-.0135f,.006f},{.140f,.0125f,.006f},{.068f,.0190f,.006f}});
            rings(w,shell,on,{{-.0016f,-.001f},{-.0006f,.0018f},{.0014f,.0026f},{.003f,.0022f}},satin,0);
            rings(w,shell,on,{{.0026f,.0022f},{.004f,.0018f}},gloss,4);
            for(int i=0;i<2;++i) for(int j=0;j<2;++j) {
                const float x=.0870f+.0290f*i,y=.0066f-.0132f*j;
                key(w,box(x,y,.0122f,.0052f,.0024f),on,.0026f,.0012f,hard,1,.0020f);
                const Vec3 q=on(x,y,.0050f);
                stroke(w,Z,q-X*.0026f,q+X*.0026f,.0009f,white);
                if((i+j)%2) stroke(w,Z,q-Y*.0024f,q+Y*.0024f,.0009f,white);
            }
        }
        // Lower spoke: two bright legs with a slot between them.
        for(float s:{-1.f,1.f}) {
            auto leg=[&](float u,float v,float lift) {
                const float y=lerpf(-.044f,-.172f,u),mid=s*lerpf(.0300f,.0170f,smooth(u)),t=2*v-1;
                return Vec3(mid+t*lerpf(.0150f,.0098f,u),y,lerpf(.018f,.002f,smooth(u))+.0036f*(1-t*t)+lift);
            };
            skin(w,14,8,satin,[&](float u,float v){return leg(u,v,0);},1);
            skin(w,14,8,hard,[&](float u,float v){return leg(u,v,-.015f);},-1);
            for(float e:{0.f,1.f}) skin(w,14,2,hard,[&](float u,float v){return leg(u,e,-.015f*v);},e>0?1.f:-1.f);
        }
        const Frame face{{0,0,.016f},Quat::rotY(PI)};       // x to his right, y up, h to him
        // The airbag cover: a broad shield, seam round it, round emblem in a bright ring.
        const Outline shield=rounded({{-.038f,-.060f,.026f},{.038f,-.060f,.026f},{.070f,.004f,.034f},{.050f,.054f,.030f},{-.050f,.054f,.030f},{-.070f,.004f,.034f}},.012f);
        rings(w,shield,face,{{-.002f,-.030f},{-.001f,.006f},{.0012f,.0125f},{.0050f,.0175f},{.0100f,.0204f},{.0160f,.0220f}},padTop,4);
        rings(w,shield,face,{{-.0055f,-.026f},{-.0050f,.001f},{-.002f,.004f},{0,.003f}},hard,0);
        cord(w,90,[&](float t){const auto& e=shield[size_t(t*shield.size())%shield.size()];return face(e.x-e.nx*.0085f,e.y-e.ny*.0085f,.0196f);},.0007f,deep,4,true);
        const Frame badge{face(0,.002f,.0225f),face.q};
        rings(w,circle(0,0,.0215f,44),badge,{{-.0010f,-.001f},{-.0004f,.0020f},{.0008f,.0026f},{.0020f,.0020f}},bright_,0);
        rings(w,circle(0,0,.0200f,44),badge,{{0,.0014f},{.002f,.0016f}},gloss,1);
        // V and 8, struck.
        const Vec3 bz=badge.out();
        auto cut=[&](P2 a,P2 b){stroke(w,bz,badge(a.x,a.y,.0022f),badge(b.x,b.y,.0022f),.0021f,bright_);};
        cut({-.0125f,.0072f},{-.0068f,-.0076f}); cut({-.0068f,-.0076f},{-.0012f,.0072f});
        for(float y:{.0070f,.0f,-.0072f}) cut({.0028f,y},{.0110f,y});
        for(float x:{.0032f,.0106f}) cut({x,.0078f},{x,-.0080f});
        // Back of the hub down to the column.
        skin(w,36,4,hard,[&](float u,float v){const float a=u*TWO_PI,r=lerpf(.058f,.044f,v);return Vec3(r*std::cos(a),r*std::sin(a),lerpf(-.012f,-.056f,v));},-1);
    }

    // ---- centre stack ------------------------------------------------------------------------
    static constexpr float lean=.345f;
    Frame stack() const {return {at(0,.655f,.4185f),Quat::rotX(lean)};}     // the middle of its face
    void centre() {
        const Frame f=stack();
        // Six-sided face, widest at the screen; side walls run back into the dash.
        const Outline hex=rounded({{-.104f,-.158f,.014f},{.104f,-.158f,.014f},{.156f,.012f,.026f},{.140f,.152f,.016f},{-.140f,.152f,.016f},{-.156f,.012f,.026f}});
        rings(c,hex,f,{{-.004f,-.150f},{-.0035f,-.004f},{-.002f,.004f}},hard,0);
        rings(c,hex,f,{{-.0025f,.0030f},{-.0010f,.0078f},{.0024f,.0098f},{.0070f,.0098f},{.0100f,.0080f},{.0108f,.0030f}},satin,0);
        rings(c,hex,f,{{.0100f,.0034f},{.016f,.0034f}},hard,3);
        // Outlets.
        for(float s:{-1.f,1.f}) outlet(f,s*.0655f,.1115f,.0535f,.0245f,5);
        screen(Frame{f(0,.0335f,.0040f),f.q});
        for(float s:{-1.f,1.f}) for(int i=0;i<4;++i) {
            const Outline o=box(s*(.1215f-.0018f*std::abs(i-1.5f)),.0615f-.0187f*i,.0125f,.0074f,.0026f);
            key(c,o,f,.0062f,.0018f,gloss,1,.0034f);
            const Vec3 q=f(s*.1215f,.0615f-.0187f*i,.0100f);
            stroke(lit,f.out(),q-X*.0042f,q+X*.0042f,.0011f,white);
            if(i==3 && s<0) stroke(lit,f.out(),q-f.up()*.0032f,q+f.up()*.0032f,.0011f,white);
        }
        // Volume and tuning either side of the disc slot.
        const Outline deck=box(0,-.0430f,.1080f,.0135f,.0060f);
        rings(c,deck,f,{{-.001f,.0034f},{.001f,.0050f},{.003f,.0050f}},gloss,3);
        key(c,box(0,-.0400f,.0590f,.0016f,.0010f),f,.0004f,.0002f,deep,3,.0052f);
        for(int i=-2;i<=2;++i) {
            key(c,box(.0235f*i,-.0500f,.0098f,.0038f,.0016f),f,.0030f,.0010f,hard,1,.0050f);
            stroke(lit,f.out(),f(.0235f*i-.003f,-.0500f,.0083f),f(.0235f*i+.003f,-.0500f,.0083f),.0009f,white);
        }
        for(float s:{-1.f,1.f}) knob(Frame{f(s*.0870f,-.0430f,.0050f),f.q},0,0,.0132f,.0150f);
        // Row of rockers, the hazard lamps in the middle.
        for(int i=-2;i<=2;++i) {
            const float x=.0370f*i,y=-.0745f;
            const Outline o=box(x,y,.0160f,.0088f,.0030f);
            rings(c,o,f,{{-.0014f,.0034f},{0,.0044f}},deep,0);
            key(c,o,f,.0068f,.0022f,hard,1,.0034f);
            const Vec3 q=f(x,y,.0106f),u=f.up(),n=f.out();
            if(i==0) {
                const Vec3 a=q+u*.0052f,b=q-u*.0036f-X*.0056f,e=q-u*.0036f+X*.0056f;
                for(auto& s:{std::pair<Vec3,Vec3>{a,b},{b,e},{e,a}}) stroke(lit,n,s.first,s.second,.0014f,red);
            } else {
                stroke(lit,n,q-X*.0044f-u*.0022f,q+X*.0044f-u*.0022f,.0010f,white);
                stroke(lit,n,q-X*.0030f+u*.0014f,q+X*.0030f+u*.0014f,.0010f,i<0?amber:white);
            }
        }
        // Three climate rotaries with their printed collars.
        for(int i=-1;i<=1;++i) {
            const Frame k{f(.0660f*i,-.1160f,.0034f),f.q};
            rings(c,circle(0,0,.0282f,48),k,{{-.0006f,0},{.0006f,.0016f},{.002f,.0018f}},gloss,1);
            bezel(metal,circle(0,0,.0288f,48),k,.0015f,.0030f,satin);
            knob(k,0,0,.0205f,.0200f);
            for(int j=-4;j<=4;++j) {
                const float a=.50f*j;
                const Vec3 tint=i<0?(j<0?Vec3(.10f,.35f,1.f):j>0?Vec3(1.f,.10f,.03f):white):white;
                stroke(lit,k.out(),k(.0232f*std::sin(a),.0232f*std::cos(a),.0022f),k(.0258f*std::sin(a),.0258f*std::cos(a),.0022f),.0013f+.0002f*(i==0?std::abs(j):0),tint);
            }
        }
    }
    void screen(const Frame& f) {
        const Outline o=box(0,0,.1000f,.0500f,.0060f);
        rings(c,o,f,{{-.0030f,-.0006f},{-.0020f,.0036f},{.001f,.0050f},{.0035f,.0040f},{.0042f,.0022f}},gloss,0);
        const Outline glass=box(0,0,.0955f,.0455f,.0025f);
        rings(lit,glass,f,{{0,.0022f},{.002f,.0022f}},Vec3(.010f,.016f,.026f),2);
        auto bar=[&](float x,float y,float w,float h,Vec3 color,float up=.0025f) {
            rings(lit,box(x,y,w,h,std::min(.0012f,h*.4f)),f,{{0,up},{h*.3f,up}},color,1);
        };
        auto say=[&](float x,float y,const char* t,float mm,Vec3 color){lcdLegend(lit,f(x,y,.0030f),f.q,t,mm,color);};
        const Vec3 ice(.30f,.62f,.95f),dim(.055f,.085f,.13f),pale(.60f,.72f,.85f);
        bar(0,.0385f,.0935f,.0055f,Vec3(.022f,.036f,.058f));
        say(-.0890f,.0410f,"RADIO",1.10f,pale);
        say(.0140f,.0410f,"FM",1.10f,ice);
        live.texts.push_back({f(.0760f,.0385f,.0032f),f.q,CabinLive::Writes::Clock,.130f,.0062f,pale});
        // Station: a tuning scale with its marker and six presets.
        dialNumber(lit,f.q,f(-.0560f,.0165f,.0030f),104,.430f,white);
        disc(lit,f(-.0265f,.0076f,.0030f),f.out(),.0014f,white,10);
        dialNumber(lit,f.q,f(-.0160f,.0165f,.0030f),3,.430f,white);
        say(.0040f,.0110f,"STEREO",.80f,pale);
        for(int i=0;i<=48;++i) stroke(lit,f.out(),f(-.0860f+.00358f*i,-.0050f,.0028f),f(-.0860f+.00358f*i,i%6?-.0082f:-.0112f,.0028f),.0008f,i%6?dim*2.f:pale);
        stroke(lit,f.out(),f(.0300f,-.0030f,.0031f),f(.0300f,-.0130f,.0031f),.0018f,Vec3(1,.36f,.06f));
        for(int i=0;i<6;++i) {
            const float x=-.0770f+.0308f*i;
            bar(x,-.0290f,.0138f,.0092f,i==3?Vec3(.05f,.17f,.33f):Vec3(.024f,.038f,.060f));
            dialNumber(lit,f.q,f(x,-.0290f,.0031f),i+1,.190f,i==3?white:pale);
        }
        // Spectrum on the right.
        for(int i=0;i<11;++i) for(int j=0;j<2+int(3.4f+2.6f*std::sin(i*1.9f)+1.7f*std::cos(i*.8f));++j)
            bar(.0400f+.0046f*i,.0082f+.0032f*j,.0017f,.0011f,lerp(ice,Vec3(1,.36f,.06f),j/7.f));
    }

    // ---- console ----------------------------------------------------------------------------
    static constexpr float gateZ=.150f,deckY=.512f;
    static float deck(float z) {return deckY-.010f*smooth((z-.10f)*4)+.004f*smooth((-z-.05f)*6);}
    void console() {
        // One moulding from the stack to between the seats, wider at the front.
        auto width=[](float z){return .1180f+.0140f*smooth((z-.16f)*5.5f)-.0040f*smooth((-z-.30f)*6);};
        auto body=[&](float u,float v) {
            const float z=lerpf(.420f,-.560f,v),w=width(z),y=deck(z)-.052f*smooth((-z-.44f)*9);
            const Vec3 p[]={{-w-.004f,.215f,0},{-w,.330f,0},{-w,y-.040f,0},{-w+.004f,y-.013f,0},{-w+.016f,y-.001f,0},{-w*.45f,y,0},
                            {w*.45f,y,0},{w-.016f,y-.001f,0},{w-.004f,y-.013f,0},{w,y-.040f,0},{w,.330f,0},{w+.004f,.215f,0}};
            const Vec3 q=curve(p,u);
            return at(q.x,q.y,z);
        };
        skin(c,44,24,hard,body,1);
        skin(c,20,8,hard,[&](float u,float v){const Vec3 a=body(.06f+.88f*u,1);return lerp(a,Vec3(a.x,g+.215f,a.z-.012f*std::sin(PI*v)),v);},1);
        // Leather flanks where the knees rest, stitched along the top.
        for(float s:{-1.f,1.f}) {
            auto flank=[&](float x,float y,float h){const float z=x;return at(s*(width(z)+h+.0010f*(1-0)),y,z);};
            const Outline o=rounded({{.02f,.330f,.02f},{.395f,.330f,.02f},{.395f,.470f,.02f},{.02f,.470f,.02f}});
            rings(c,o,flank,{{0,-.001f},{.002f,.0040f},{.006f,.0064f},{.014f,.0072f}},leather,5);
            stitch(c,44,[&](float t){return at(s*(width(lerpf(.035f,.385f,t))+.0078f),.461f,lerpf(.035f,.385f,t));},[&](float){return X*s;});
        }
        auto top=[&](float x,float y,float h){return at(x,deck(y)+h,y);};
        // Bright-edged plate: tray, gate and cup holders under one outline.
        const Outline plate=rounded({{-.070f,-.128f,.018f},{.070f,-.128f,.018f},{.094f,-.030f,.030f},{.094f,.190f,.030f},{.078f,.286f,.016f},{-.078f,.286f,.016f},{-.094f,.190f,.030f},{-.094f,-.030f,.030f}},.025f);
        rings(c,plate,top,{{-.0080f,-.002f},{-.0070f,.0035f},{-.0045f,.0066f},{-.0010f,.0072f},{.0020f,.0062f},{.0030f,.0030f}},satin,0);
        rings(c,plate,top,{{.0022f,.0032f},{.008f,.0030f}},gloss,5);
        // Tray in front with a rubber mat.
        const Outline tray=box(0,.2520f,.058f,.0225f,.010f);
        rings(c,tray,top,{{-.003f,.0032f},{-.001f,.0052f},{.001f,.0050f},{.0024f,-.010f}},hard,0);
        rings(c,tray,top,{{.002f,.0036f},{.006f,.0036f}},deep,2);
        for(int i=-4;i<=4;++i) key(c,box(.0118f*i,.2520f,.0014f,.0165f,.0010f),top,.0012f,.0006f,mat_,1,.0036f);
        // Gate.
        const Outline gate=rounded({{-.043f,gateZ-.066f,.012f},{.050f,gateZ-.066f,.012f},{.050f,gateZ+.070f,.012f},{-.043f,gateZ+.070f,.012f}});
        bezel(metal,gate,top,.0024f,.0030f,bright_,.0030f);
        rings(c,gate,top,{{.0018f,.0040f},{.003f,.0040f}},gloss,2);
        const Outline slot=box(-.006f,gateZ+.001f,.0125f,.0520f,.0110f);
        bezel(c,slot,top,.0020f,.0024f,satin,.0040f);
        rings(c,slot,top,{{0,.0048f},{.0008f,.0044f}},deep,2);
        const char* range[]={"P","R","N","D"};
        for(int i=0;i<4;++i) {
            const float z=gateZ+.0420f-.0280f*i;
            lcdLegend(lit,top(.0205f,z,.0046f)+Vec3(0,0,.0028f),Quat::rotX(HALF_PI),range[i],2.10f,i==0?amber:white);
            stroke(lit,Y,top(.0100f,z,.0046f),top(.0160f,z,.0046f),.0012f,white);
        }
        // Two cup holders side by side: rims, wells, three fingers in each.
        for(float s:{-1.f,1.f}) {
            const Outline cup=circle(s*.0405f,-.0590f,.0345f,48);
            bezel(metal,cup,top,.0028f,.0036f,bright_,.0030f);
            rings(c,cup,top,{{.001f,.0052f},{.0016f,.0010f},{.0024f,.0006f}},deep,1);
            rings(c,circle(s*.0405f,-.0590f,.0240f,40),top,{{0,.0008f},{.0006f,.0020f},{.0016f,.0022f}},hard,1);
            for(int i=0;i<3;++i) {
                const float a=TWO_PI*i/3+.5f;
                const Vec3 q=top(s*.0405f+.0285f*std::cos(a),-.0590f+.0285f*std::sin(a),.0030f);
                pad(c,q,{.0032f,.0022f,.0058f},.0016f,hard,Quat::rotY(-a));
            }
        }
        // Armrest: a padded lid on a hinge, a latch at the front edge.
        soft(c,at(0,.553f,-.312f),{.1080f,.0300f,.1720f},.026f,.0060f,leather,Quat::rotX(-.030f),11);
        pad(c,at(0,.520f,-.312f),{.1100f,.0110f,.1690f},.006f,welt,Quat::rotX(-.030f));
        for(float s:{-1.f,1.f}) stitch(c,34,[&](float t){return at(s*.079f,.5905f-.004f*sq(2*t-1),lerpf(-.455f,-.168f,t))+Y*(.0103f*(t-.5f)*-.9f*0-.0089f*(1-t)*0);},[](float){return Y;});
        pad(c,at(0,.5290f,-.1360f),{.024f,.0085f,.0070f},.004f,hard);
        pad(metal,at(0,.5290f,-.1295f),{.017f,.0022f,.0020f},.0015f,satin);
        // Behind it, for the rear bench: an outlet pair and an ashtray.
        const Frame back{at(0,.405f,-.5735f),Quat::rotY(PI)};
        outlet(back,0,0,.056f,.022f,4);
        key(c,box(0,-.070f,.052f,.024f,.006f),back,.006f,.003f,hard,2);
        key(metal,box(0,-.054f,.018f,.0028f,.002f),back,.0026f,.001f,satin,1,.006f);
        // Hand brake is a pedal in this car; its release sits under the dash.
        pad(c,at(-.560f,.580f,.500f),{.020f,.007f,.012f},.005f,hard);
        lever();
    }
    void lever() {
        Mesh& l=m.lever;
        l.verts.clear();
        l.idx.clear();
        live.leverAt=at(-.006f,deckY,gateZ);
        // Automatic: reverse is forward of neutral, drive behind it, for all eight ratios.
        for(int i=0;i<12;++i) live.leverSlot[i]=Vec3(0,0,i==0?.0140f:i==1?-.0140f:-.0420f);
        // Shaft and collar.
        cord(l,6,[](float t){return Vec3(0,lerpf(-.012f,.078f,t),-.004f*t);},.0072f,bright_,16);
        auto ring=[&](float y,float r,float h,Vec3 color) {
            skin(l,26,5,color,[&](float u,float v){const float a=u*TWO_PI,b=(v-.5f)*PI;return Vec3((r*.6f+r*.4f*std::cos(b))*std::cos(a),y+h*std::sin(b),(r*.6f+r*.4f*std::cos(b))*std::sin(a)-.003f);},-1);
        };
        ring(.0050f,.0150f,.0050f,hard);
        ring(.0660f,.0150f,.0060f,satin);
        // Pistol grip: seen from the side a butt with a palm swell and a beak over the hand,
        // flat cheeks with cut grooves, a satin strap down the front and the back.
        const Vec3 line[]={{.0165f,.0700f,-.0040f},{.0185f,.0840f,-.0045f},{.0170f,.1050f,-.0050f},{.0190f,.1280f,-.0085f},{.0225f,.1530f,-.0120f},
                           {.0240f,.1750f,-.0140f},{.0228f,.1920f,-.0135f},{.0182f,.2030f,-.0130f},{.0120f,.2076f,-.0126f}};   // half depth, height, middle in z
        const Vec3 cheek[]={{.0120f,0,0},{.0135f,0,0},{.0122f,0,0},{.0135f,0,0},{.0158f,0,0},{.0168f,0,0},{.0158f,0,0},{.0126f,0,0},{.0080f,0,0}};
        auto grip=[&](float u,float v) {
            const Vec3 p=curve(line,v);
            const float a=u*TWO_PI,ca=std::cos(a),sa=std::sin(a);
            const float w=curve(cheek,v).x;
            auto pow_=[](float t){return (t<0?-1.f:1.f)*std::pow(std::fabs(t),.72f);};
            float x=w*pow_(ca);
            const bool face=std::fabs(ca)>.62f&&v>.16f&&v<.70f;
            if(face) {const float k=std::fmod(v*22.f,1.f);x*=1-.085f*smooth((.30f-std::fabs(k-.5f))*7);}
            return Vec3(x,p.y,p.z+p.x*pow_(sa));
        };
        skin(l,40,80,leather,grip,-1);
        for(float s:{-1.f,1.f}) {
            skin(l,6,36,satin,[&](float u,float v){const float end=std::sqrt(std::max(0.f,1-sq(sq(sq(2*v-1)))));Vec3 q=grip((s>0?.25f:.75f)+(u-.5f)*.125f*end,.05f+.80f*v);q.z+=s*(-.0004f+.0016f*(1-sq(sq(2*u-1)))*end);return q;},-1);
        }
        for(float s:{-1.f,1.f}) for(float y:{.092f,.182f}) disc(l,{s*(y>.1f?.0166f:.0136f),y,y>.1f?-.0135f:-.0045f},X*s,.0030f,bright_,14);
        const Frame cap{{0,.2066f,-.0126f},Quat::rotX(HALF_PI)};
        rings(l,box(0,0,.0092f,.0132f,.0078f),cap,{{0,-.002f},{.0004f,.0012f},{.0016f,.0024f},{.004f,.0032f}},satin,2);
        // Release button under the thumb, on the driver's side.
        const Frame b{{-.0163f,.1885f,-.0125f},Quat::rotZ(.16f)*Quat::rotY(HALF_PI)};
        key(l,box(0,0,.0075f,.0060f,.0050f),b,.0058f,.0022f,satin,2,-.003f);
        rings(l,box(0,0,.0088f,.0073f,.0060f),b,{{-.0012f,-.003f},{-.0004f,.0016f},{.0010f,.0016f}},welt,0);
    }

    // ---- front seats -------------------------------------------------------------------------
    void seat(float sx) {
        const Vec3 hip(sx*seatX,d.cab.hip.y,d.cab.hip.z);
        const float outer=sx;
        const float tilt=.225f;
        const Vec3 up(0,std::cos(tilt),-std::sin(tilt)),fwd(0,std::sin(tilt),std::cos(tilt));
        // The back: r runs from the cushion to the crown (0...86) and over it.
        const float tall=.640f;
        auto wide=[](float v){return .2200f+.0140f*std::sin(PI*saturate(v*1.1f))-.0420f*smooth((v-.70f)/.34f);};
        auto inner=[](float v){return .1330f-.0100f*smooth((v-.72f)/.28f);};
        auto spine=[&](float r,float& shut,float& v) {
            v=std::min(r/.86f,1.f);
            const float k=r>.86f?(r-.86f)/.14f:0.f;
            shut=std::cos(k*HALF_PI*.985f);
            return hip+up*(-.090f+tall*v+.034f*std::sin(k*HALF_PI))+fwd*(-.118f-.010f*std::sin(PI*v));
        };
        auto bolster=[&](float v){return .044f*smooth((v+.05f)*6)*(1-.62f*smooth((v-.66f)*3.4f));};
        auto front=[&](float x,float r) {
            float shut,v;
            const Vec3 o=spine(r,shut,v);
            const float n=inner(v),t=x/n;
            const float ribs=smooth((v-.055f)*30)*(1-smooth((v-.690f)*40));
            const float rib=.0085f*std::sqrt(std::fabs(std::sin(PI*(v-.055f)/.0635f)))*ribs;
            const float h=.004f+(.012f*std::sin(PI*saturate(v*.95f+.05f))*(1-.4f*t*t)+rib)*(1-sq(sq(sq(t))));
            return o+X*(x*lerpf(.90f,1.f,shut))+fwd*((h+.045f)*shut-.045f);
        };
        auto flank=[&](float s,float t,float r) {      // from the insert round the side to the middle of the back
            float shut,v;
            const Vec3 o=spine(r,shut,v);
            const float n=inner(v),w=wide(v),b=bolster(v);
            const Vec3 p[]={{n,.004f,0},{n+.006f,-.001f,0},{lerpf(n,w,.42f),b*.72f,0},{lerpf(n,w,.74f),b+.006f,0},{w-.004f,b*.62f-.002f,0},
                            {w+.004f,-.018f,0},{w-.002f,-.062f,0},{w-.030f,-.094f,0},{w*.52f,-.104f,0},{0,-.106f,0}};
            const Vec3 q=curve(p,t);
            return o+X*(s*q.x*lerpf(.90f,1.f,shut))+fwd*((q.y+.045f)*shut-.045f);
        };
        // Colour bands up the back: leather, the stripe across the shoulders, leather.
        const float cut[]={0,.640f,.735f,1.f};
        for(int k=0;k<3;++k) {
            const float a=cut[k],b=cut[k+1];
            const Vec3 body=k==1?flame:leather;
            skin(c,k==0?12:14,k==0?82:k==1?4:16,k==0?pleat:body,[&](float u,float v){return front(lerpf(-1.f,1.f,u)*inner(std::min(lerpf(a,b,v)/.86f,1.f)),lerpf(a,b,v));},1);
            for(float s:{-1.f,1.f}) skin(c,16,k==0?24:k==1?4:16,body,[&](float u,float v){return flank(s,.62f*u,lerpf(a,b,v));},s);
            for(float s:{-1.f,1.f}) skin(c,8,k==0?12:k==1?4:12,k==1?flame:hard,[&](float u,float v){return flank(s,.62f+.38f*u,lerpf(a,b,v));},s);
        }
        for(int k=1;k<3;++k) for(float s:{-1.f,1.f}) {
            cord(c,16,[&](float t){return front(t*s*inner(cut[k]/.86f),cut[k])+fwd*.0004f;},.0016f,welt,5);
            cord(c,20,[&](float t){return flank(s,.62f*t,cut[k])+fwd*.0004f;},.0016f,welt,5);
        }
        for(float s:{-1.f,1.f}) {
            cord(c,40,[&](float t){return flank(s,.045f,.02f+.93f*t);},.0024f,welt,5);        // piping of the insert
            cord(c,40,[&](float t){return flank(s,.50f,.02f+.95f*t);},.0024f,welt,5);         // and of the edge
            stitch(c,88,[&](float t){return flank(s,.135f,.03f+.60f*t)+fwd*.0002f;},[&](float){return normalize(fwd-X*(s*.55f));});
        }
        // Back shell: a framed panel and a pocket with an elastic edge.
        auto behind=[&](float x,float y,float h){float shut,v;const Vec3 o=spine(y,shut,v);return o+X*x-fwd*(.1055f+h);};
        const Outline panel=rounded({{-.150f,.100f,.030f},{.150f,.100f,.030f},{.158f,.600f,.030f},{-.158f,.600f,.030f}},.05f);
        bezel(c,panel,behind,.0032f,.0034f,welt,-.0008f);
        const Outline sack=rounded({{-.128f,.130f,.026f},{.128f,.130f,.026f},{.134f,.395f,.024f},{-.134f,.395f,.024f}},.05f);
        rings(c,sack,behind,{{0,-.001f},{.002f,.006f},{.007f,.010f},{.014f,.012f}},leather,3);
        cord(c,14,[&](float t){return behind(lerpf(-.122f,.122f,t),.388f,.0115f+.0020f*std::sin(PI*t));},.0034f,welt,6);
        // The cushion: r along the seat, then down over its nose.
        auto base=[&](float r,Vec3& n) {
            const float flat_=.455f,R=.060f;
            const float v=std::min(r/.74f,1.f);
            const float a=r>.74f?std::min((r-.74f)/.17f,1.f)*1.75f:0.f,down=r>.91f?(r-.91f)/.09f*.040f:0.f;
            const float y=-.092f+.044f*v+.010f*sq(v);
            n=Vec3(0,std::cos(a),std::sin(a));
            Vec3 p=hip+Vec3(0,y,-.120f+flat_*v);
            p+=Vec3(0,-R*(1-std::cos(a)),R*std::sin(a));
            return p+Vec3(0,-std::sin(1.75f),-.18f)*down;
        };
        auto thigh=[](float v){return .2160f+.0130f*std::sin(PI*saturate(v));};
        auto seatTop=[&](float x,float r) {
            Vec3 n;
            const Vec3 o=base(r,n);
            const float v=std::min(r/.74f,1.f),t=x/.1330f;
            const float ribs=smooth((r-.115f)*40)*(1-smooth((r-.700f)*30));
            const float rib=.0085f*std::sqrt(std::fabs(std::sin(PI*(r-.115f)/.0735f)))*ribs;
            return o+X*x+n*(.006f+(.008f*std::sin(PI*v)*(1-.4f*t*t)+rib)*(1-sq(sq(sq(t)))));
        };
        auto seatSide=[&](float s,float t,float r) {
            Vec3 n;
            const Vec3 o=base(r,n);
            const float w=thigh(r),b=.034f*smooth((r-.04f)*9)*(1-.70f*smooth((r-.66f)*5));
            const Vec3 p[]={{.1330f,.006f,0},{.1390f,.001f,0},{lerpf(.133f,w,.45f),b*.74f,0},{lerpf(.133f,w,.76f),b+.004f,0},{w-.003f,b*.60f-.006f,0},
                            {w+.004f,-.030f,0},{w+.002f,-.066f,0},{w-.010f,-.098f,0}};
            const Vec3 q=curve(p,t);
            return o+X*(s*q.x)+n*q.y;
        };
        skin(c,12,84,pleat,[&](float u,float v){return seatTop((2*u-1)*.1330f,v);},-1);
        for(float s:{-1.f,1.f}) {
            skin(c,16,34,leather,[&](float u,float v){return seatSide(s,u,v);},-s);
            cord(c,40,[&](float t){return seatSide(s,.050f,.03f+.95f*t);},.0024f,welt,5);
            cord(c,40,[&](float t){return seatSide(s,.66f,.03f+.95f*t);},.0024f,welt,5);
            stitch(c,60,[&](float t){return seatSide(s,.175f,.06f+.62f*t);},[&](float){return normalize(Y-X*(s*.5f));});
        }
        // Plinth, shields with the switches of the seat, rails.
        soft(c,hip+Vec3(0,-.166f,.100f),{.196f,.040f,.225f},.020f,0,hard,flat,6);
        for(float s:{-1.f,1.f}) {
            soft(c,hip+Vec3(s*.226f,-.138f,.040f),{.0140f,.040f,.205f},.013f,.002f,hard,flat,8);
            pad(metal,hip+Vec3(s*.168f,-.2130f,.080f),{.018f,.010f,.250f},.004f,satin);
            const Vec3 hinge=hip+Vec3(s*.2290f,-.062f,-.118f);
            const Frame f{hinge+X*(s*.012f),Quat::rotY(-s*HALF_PI)};
            key(c,circle(0,0,.036f,40),f,.006f,.003f,hard,1);
            bezel(metal,circle(0,0,.0175f,32),f,.0016f,.0022f,satin,.006f);
        }
        {
            const Frame f{hip+Vec3(outer*.2400f,-.134f,.090f),Quat::rotY(-outer*HALF_PI)};
            key(c,box(0,0,.046f,.0095f,.008f),f,.007f,.003f,gloss,1);
            key(metal,box(.004f,.0005f,.028f,.0045f,.004f),f,.006f,.002f,satin,1,.007f);
            key(metal,box(-.066f,.010f,.0060f,.022f,.005f),f,.010f,.003f,satin,1);
        }
        // Head restraint: broad, thick, a little narrower at the top, on two bright posts.
        const Vec3 rest=hip+up*.672f+fwd*-.128f;
        const Quat turn=Quat::rotX(-tilt+.10f);
        {
            const size_t from=c.verts.size();
            soft(c,rest,{.1360f,.0860f,.0520f},.040f,.0090f,leather,turn,12);
            for(size_t i=from;i<c.verts.size();++i) {
                Vec3& p=c.verts[i].pos;
                const float h=dot(p-rest,up);
                p.x=hip.x+(p.x-hip.x)*(1-.85f*(h+.086f));
            }
            const Outline edge=rounded({{-.121f,-.071f,.030f},{.121f,-.071f,.030f},{.121f,.071f,.030f},{-.121f,.071f,.030f}},.02f);
            cord(c,48,[&](float t){const float k=t*edge.size();const auto &a=edge[size_t(k)%edge.size()],&b=edge[(size_t(k)+1)%edge.size()];const float f=k-std::floor(k),y=lerpf(a.y,b.y,f);
                return rest+rotate(turn,Vec3(lerpf(a.x,b.x,f)*(1-.85f*(y+.086f)),y,.0452f));},.0024f,welt,5,true);
        }
        for(float s:{-1.f,1.f}) {
            addCyl(metal,hip+up*.555f+fwd*-.150f+X*(s*.064f),rest+X*(s*.064f)-up*.060f,.0062f,bright_,16);
            const Frame f{hip+up*.5790f+fwd*-.160f+X*(s*.064f),Quat::rotX(HALF_PI)};
            (void)f;
        }
        // Buckle on its stalk beside the tunnel.
        const Vec3 clip=hip+Vec3(-outer*.2330f,-.020f,-.050f);
        cord(c,8,[&](float t){return clip+Vec3(0,-.120f*(1-t),-.030f*(1-t));},.0080f,web,8);
        pad(c,clip+Vec3(0,.024f,.004f),{.0115f,.0340f,.0220f},.007f,hard,Quat::rotX(-.16f));
        pad(c,clip+Vec3(0,.058f,-.001f),{.0070f,.0040f,.0150f},.002f,Vec3(.62f,.03f,.02f),Quat::rotX(-.16f));
    }

    // ---- rear bench ----------------------------------------------------------------------------
    void bench() {
        // Two sculpted places with a low pad between them.
        const float place=.345f;
        auto shape=[&](float x,float scale) {
            const float a=std::fabs(x),mid=hump(a,.085f,.085f),in=1-smooth((std::fabs(a-place)-.130f)/.035f);
            const float side=smooth((a-.500f)/.060f)*(1-smooth((a-.600f)/.055f));
            return scale*(mid*.020f+side*.026f+.010f*(1-in)*(1-mid)-.008f*in);
        };
        auto ribbed=[&](float x,float r,float a,float b,float pitch) {
            const float t=(std::fabs(x)-place)/.132f;
            return (std::fabs(t)<1?std::sqrt(1-sq(sq(t))):0.f)*.0080f*std::sqrt(std::fabs(std::sin(PI*(r-a)/pitch)))*smooth((r-a)*40)*(1-smooth((r-b)*40));
        };
        auto cushion=[&](float x,float r) {
            const float v=std::min(r/.72f,1.f),a=r>.72f?std::min((r-.72f)/.18f,1.f)*1.62f:0.f,down=r>.90f?(r-.90f)/.10f*.080f:0.f,R=.050f;
            const Vec3 n(0,std::cos(a),std::sin(a));
            const Vec3 o=at(x,.436f+.030f*v-R*(1-std::cos(a))-down,-1.135f+.405f*v+R*std::sin(a)+.004f*down);
            return o+n*(shape(x,1-.3f*v)+ribbed(x,r,.16f,.66f,.0835f));
        };
        auto back=[&](float x,float r) {
            const float v=std::min(r/.76f,1.f),k=r>.76f?(r-.76f)/.24f:0.f;
            const float crown=.052f*(1-smooth((std::fabs(std::fabs(x)-place)-.080f)/.080f));      // the restraints grow out of it
            const float lean_=.255f;
            const Vec3 up(0,std::cos(lean_),-std::sin(lean_)),f(0,std::sin(lean_),std::cos(lean_));
            const float a=k*PI*.62f,R=.044f;
            const Vec3 o=at(x,.430f,-1.105f)+up*((.490f+crown)*v+R*std::sin(a))-f*(R*(1-std::cos(a)));
            const Vec3 n=f*std::cos(a)+up*std::sin(a);
            return o+n*(shape(x,1.25f-.5f*v)+.010f*std::sin(PI*v)+ribbed(x,r,.10f,.52f,.0700f));
        };
        const float band[]={-.655f,-.478f,-.212f,.212f,.478f,.655f};
        for(int i=0;i<5;++i) {
            const Vec3 color=i%2?pleat:leather;
            const int nu=i==2?14:i%2?10:9;
            skin(c,nu,i%2?70:30,color,[&](float u,float v){return cushion(lerpf(band[i],band[i+1],u),v);},-1);
            skin(c,nu,i%2?70:30,color,[&](float u,float v){return back(lerpf(band[i],band[i+1],u),v);},1);
            if(i) {
                cord(c,36,[&](float t){return cushion(band[i],t);},.0024f,welt,5);
                cord(c,36,[&](float t){return back(band[i],t*.98f);},.0024f,welt,5);
            }
        }
        for(float s:{-1.f,1.f}) {
            skin(c,40,5,leather,[&](float u,float v){const Vec3 a=cushion(s*.655f,u);return lerp(a,Vec3(s*.668f,g+.300f,a.z),v);},s);
            // Buckles in the gap between the back and the cushion.
            for(float x:{.150f,.200f}) {
                pad(c,at(s*x,.474f,-1.040f),{.0110f,.0290f,.0160f},.006f,hard,Quat::rotX(.5f));
                pad(c,at(s*x,.4985f,-1.0262f),{.0066f,.0034f,.0110f},.002f,Vec3(.62f,.03f,.02f),Quat::rotX(.5f));
            }
        }
        // Folding armrest, shut, with its pull.
        soft(c,at(0,.670f,-1.137f),{.0780f,.1350f,.0260f},.020f,.0050f,leather,Quat::rotX(-.255f),10);
        pad(c,at(0,.7900f,-1.1420f),{.0200f,.0100f,.0080f},.004f,welt,Quat::rotX(-.255f));
        // Shelf under the rear glass, with two speakers and the shoulder of the seat back.
        auto shelf=[&](float x,float v) {
            const float z=lerpf(-1.255f,-1.845f,v),y=lerpf(.930f,1.030f,smooth(v*1.35f));
            return at(x,y+.022f*smooth((std::fabs(x)-.600f)*7)*(1-v)+.004f*std::sin(PI*v),z);
        };
        skin(c,32,10,hard,[&](float u,float v){return shelf((2*u-1)*.750f,v);},1);
        skin(c,24,2,pillar,[&](float u,float v){const float x=(2*u-1)*.700f;return at(x,lerpf(1.020f,1.080f-.030f*x*x,v),-1.800f+.120f*x*x);},1);
        for(float s:{-1.f,1.f}) {
            auto on=[&](float x,float y,float h){return shelf(x,saturate((-1.255f-y)/.605f))+Y*h;};
            Outline o;
            for(int i=0;i<44;++i) {const float a=TWO_PI*i/44;o.push_back({s*.420f+.112f*std::cos(a),-1.560f+.066f*std::sin(a),std::cos(a),std::sin(a)});}
            bezel(c,o,on,.0050f,.0050f,hard);
            rings(c,o,on,{{.002f,.0040f},{.008f,.0060f},{.030f,.0090f}},grille,3);
            for(int i=-5;i<=5;++i) {const float x=s*.420f+.0190f*i,w=.058f*std::sqrt(1-sq(i*.0190f/.112f));skin(c,1,6,deep,[&](float u,float v){return on(x+.0016f*(2*u-1),-1.560f+w*(2*v-1),.0098f);},1);}
        }
    }

    // ---- doors and quarters --------------------------------------------------------------------
    // Section from the glass down to the sill: x is the distance from the middle of the car.
    static Vec3 lining(float y0,float t) {
        const Vec3 p[]={{.832f,y0+.002f,0},{.806f,y0+.006f,0},{.774f,y0-.002f,0},{.757f,y0-.022f,0},{.752f,y0-.052f,0},{.758f,y0-.100f,0},{.768f,.780f,0},
                        {.770f,.700f,0},{.763f,.610f,0},{.762f,.500f,0},{.770f,.390f,0},{.788f,.318f,0},{.822f,.284f,0}};
        return curve(p,t);
    }
    // Distance out of the lining at a height: for things that sit on it.
    static float liningX(float y0,float y) {
        float lo=.30f,hi=1;
        for(int i=0;i<18;++i) {const float t=(lo+hi)*.5f;(lining(y0,t).y>y?lo:hi)=t;}
        return lining(y0,lo).x;
    }
    // Armrest that grows out of the lining: t along it, u round its section.
    template<class R> static Vec3 rest(R reach,float y0,float s,float z,float u) {
        const Vec3 k=reach(z);      // how far it stands out, height of its top, thickness
        const float x=liningX(y0,k.y);
        const Vec3 p[]={{x+.010f,k.y+.016f,0},{x-.006f,k.y+.010f,0},{x-k.x*.40f,k.y+.0015f,0},{x-k.x*.80f,k.y+.001f,0},{x-k.x,k.y-.012f,0},
                        {x-k.x*.97f,k.y-k.z*.55f,0},{x-k.x*.66f,k.y-k.z*.86f,0},{x-.004f,k.y-k.z*1.08f,0},{x+.014f,k.y-k.z*1.16f,0}};
        const Vec3 q=curve(p,u);
        return Vec3(s*q.x,q.y,z);
    }
    void door(float s) {
        Mesh& p=m.panel[s<0?PanelDoorL:PanelDoorR];
        const size_t from=p.verts.size();
        const float z0=-.706f,z1=.606f,sill=.965f;
        auto wall=[&](float z,float t) {
            Vec3 q=lining(sill-.004f*smooth((z-.480f)*9),t);
            q.x+=.030f*smooth((z-.420f)*9);      // makes way for the end of the dash
            const float glass=lerpf(.813f,.779f,smooth((z-.470f)*8));      // the skin leans in above the belt
            return at(s*std::min(q.x,lerpf(.850f,glass,smooth((q.y-.915f)*32))),q.y,z);
        };
        const float cut[]={0,.375f,.5f,1.f};
        const Vec3 tone[]={padTop,leather,hard};
        for(int k=0;k<3;++k)
            skin(p,30,k==1?4:14,tone[k],[&](float u,float v){return wall(lerpf(z0,z1,u),lerpf(cut[k],cut[k+1],v));},-s);
        for(float e:{0.f,1.f}) skin(p,30,3,hard,[&](float u,float v){const Vec3 a=wall(e>0?z1:z0,u);return Vec3(lerpf(a.x,lerpf(s*.860f,a.x,smooth((a.y-g-.905f)*40)),v),a.y,a.z+(e>0?.006f:-.004f)*v);},(e>0?1.f:-1.f)*s*-1.f);
        // The lining of the source door skin is open below the glass: a strip closes it.
        auto on=[&](float z,float y,float h) {
            const float x=liningX(sill,y)+.030f*smooth((z-.420f)*9);
            return at(s*(x-h),y,z);
        };
        // Padded insert with pleats that run on from the seats.
        const Outline insert=rounded({{-.655f,.735f,.020f},{.150f,.735f,.020f},{.215f,.842f,.030f},{-.655f,.868f,.024f}});
        rings(p,insert,on,{{-.003f,.000f},{.001f,.001f}},welt,0);
        rings(p,insert,on,{{0,.000f},{.002f,.006f},{.007f,.0105f},{.016f,.0125f}},leather,6);
        for(int i=0;i<2;++i) stitch(p,120,[&](float t){const float z=lerpf(-.640f,.150f,t);return on(z,.8545f-.0120f*t-.0080f*i,.0128f);},[&](float){return X*-s;});
        // The long armrest with its pull.
        auto reach=[](float z) {
            const float in=smooth((.400f-z)*6.5f);
            return Vec3(.004f+.094f*in-.012f*smooth((-z-.52f)*6),.640f+.036f*smooth((.36f-z)*1.8f),.030f+.075f*in);
        };
        auto arm=[&](float z,float u){Vec3 q=rest(reach,sill,s,z,u);return at(q.x,q.y,q.z);};
        skin(p,40,12,leather,[&](float u,float v){return arm(lerpf(z0,.402f,u),v*.5f);},-s);
        skin(p,40,8,hard,[&](float u,float v){return arm(lerpf(z0,.402f,u),.5f+v*.5f);},-s);
        skin(p,14,3,hard,[&](float u,float v){const Vec3 a=arm(z0,u);return lerp(a,arm(z0,u>.5f?1.f:0.f),v);},s);
        cord(p,60,[&](float t){return arm(lerpf(z0+.004f,.398f,t),.5f);},.0022f,welt,6);
        stitch(p,130,[&](float t){return arm(lerpf(z0+.01f,.36f,t),.375f);},[&](float){return Y;});
        auto rest_=[&](float z,float x,float h) {      // on top of the armrest, x from the lining inwards
            const Vec3 k=reach(z);
            return at(s*(liningX(sill,k.y)-x),k.y+.0020f+h,z);
        };
        // Window switches and mirror stick in a bright-edged pod, then a grab cup.
        const Outline pod=rounded({{.070f,.018f,.008f},{.262f,.018f,.008f},{.262f,.064f,.012f},{.070f,.078f,.012f}});
        rings(p,pod,rest_,{{-.0030f,-.002f},{-.0022f,.0026f},{0,.0040f},{.0022f,.0034f}},satin,0);
        rings(p,pod,rest_,{{.0018f,.0030f},{.004f,.0030f}},gloss,3);
        for(int i=0;i<2;++i) {
            const Outline k=box(.108f+.034f*i,.045f,.0125f,.0150f,.004f);
            rings(p,k,rest_,{{0,.0030f},{.0008f,.0080f},{.0030f,.0096f},{.0060f,.0080f}},hard,1);
        }
        key(p,box(.182f,.034f,.0095f,.0065f,.003f),rest_,.0036f,.0014f,hard,1,.0030f);
        key(p,box(.182f,.054f,.0095f,.0065f,.003f),rest_,.0036f,.0014f,hard,1,.0030f);
        if(s<0) {
            key(p,circle(.226f,.043f,.0135f,30),rest_,.0045f,.0018f,hard,1,.0030f);
            key(p,circle(.226f,.043f,.0070f,24),rest_,.0060f,.0018f,satin,1,.0072f);
        }
        const Outline cup=rounded({{-.200f,.020f,.012f},{.030f,.020f,.012f},{.030f,.066f,.014f},{-.200f,.070f,.014f}});
        rings(p,cup,rest_,{{-.0040f,-.001f},{-.0030f,.0030f},{0,.0042f},{.0026f,.0030f},{.0036f,.0012f}},hard,0);
        rings(p,cup,rest_,{{.0030f,.0016f},{.006f,.0014f}},deep,3);
        // Release: satin oval dish with a chromed lever, the lock above it.
        const Outline dish=box(.292f,.790f,.0560f,.0225f,.0220f);
        rings(p,dish,on,{{-.0060f,.000f},{-.0050f,.0060f},{-.0020f,.0090f},{.0010f,.0082f},{.0026f,.0050f}},satin,0);
        rings(p,dish,on,{{.0020f,.0056f},{.0040f,.0022f},{.008f,.0018f}},deep,2);
        key(p,rounded({{.250f,.7820f,.006f},{.332f,.7845f,.006f},{.332f,.7985f,.006f},{.250f,.8000f,.006f}}),on,.0130f,.0040f,bright_,2,.0020f);
        addCyl(p,at(s*.806f,.955f,-.560f),at(s*.806f,.990f,-.560f),.0042f,satin,14);
        disc(p,at(s*.806f,.990f,-.560f),Y,.0042f,satin,14);
        // Speaker in the lower front corner, map pocket behind it.
        const Outline round=circle(.370f,.440f,.0820f,56);
        rings(p,round,on,{{-.0060f,-.001f},{-.0050f,.0050f},{-.0015f,.0078f},{.002f,.0064f}},hard,0);
        rings(p,round,on,{{.0016f,.0060f},{.006f,.0066f},{.030f,.0098f}},grille,3);
        bezel(p,round,on,.0016f,.0016f,satin,.0066f);
        for(int i=-9;i<=9;++i) {
            const float y=.0082f*i,w=std::sqrt(std::max(0.f,sq(.0755f)-y*y));
            skin(p,10,1,deep,[&](float u,float v){return on(.370f+w*(2*u-1),.440f+y+.0019f*(2*v-1),.0112f-.0030f*sq(2*u-1)*sq(w/.0755f));},s);
        }
        const Outline pocket=rounded({{-.600f,.352f,.020f},{.215f,.352f,.020f},{.240f,.490f,.030f},{-.600f,.515f,.024f}});
        rings(p,pocket,on,{{-.0040f,-.001f},{-.0030f,.0140f},{.0010f,.0200f},{.006f,.0215f},{.012f,.0180f}},hard,0);
        rings(p,pocket,on,{{.010f,.0190f},{.013f,.0060f},{.018f,.0040f}},deep,4);
        skin(p,30,8,hard,[&](float u,float v){const float z=lerpf(-.592f,.224f,u);return on(z,lerpf(.352f,.452f+.010f*u,v),.0230f+.0060f*std::sin(PI*v));},s*1.f);
        // Reflector at the rear edge, a warm lamp under the armrest.
        key(p,box(-.660f,.420f,.014f,.030f,.005f),on,.0050f,.0020f,Vec3(.62f,.03f,.02f),1);
        dress(p,from);
    }
    void quarter(float s) {
        // Fixed side trim from the door to the rear seat; its top follows the small window.
        const float za=-.712f,zb=-1.260f,tail=-1.880f;
        auto sill=[](float z){return .9680f+.1020f*smooth((-z-.600f)/.60f)-.0450f*smooth((-z-1.420f)*2.4f);};
        auto wall=[&](float z,float t) {
            Vec3 q=lining(sill(z),t);
            const float in=smooth((-z-.92f)*3.6f);
            q.x-=in*.105f*smooth((t-.24f)*3.4f);
            const float skin_=lerpf(.807f,.790f,smooth((-z-.80f)*4))-.060f*smooth((-z-1.35f)*2.2f);
            q.x=std::min(q.x,lerpf(.850f,skin_,smooth((q.y-.915f)*32)));       // under the glass and the roof pillar
            q.x=lerpf(q.x,std::min(q.x,.628f),smooth((-z-1.165f)*40)*smooth((.740f-q.y)*25));     // and clear of the wheel
            return at(s*q.x,q.y,z);
        };
        const float cut[]={0,.375f,.5f,1.f};
        const Vec3 tone[]={padTop,leather,hard};
        for(int k=0;k<3;++k)
            skin(c,k>1?26:36,k==1?4:14,tone[k],[&](float u,float v){return wall(lerpf(za,k>1?zb:tail,u),lerpf(cut[k],cut[k+1],v));},s);
        skin(c,24,3,hard,[&](float u,float v){const Vec3 a=wall(za,u);return Vec3(lerpf(a.x,lerpf(s*.860f,a.x,smooth((a.y-g-.905f)*40)),v),a.y,a.z+.002f*v);},s);
        // Rubber seal behind the gap of the door.
        skin(c,2,16,deep,[&](float u,float v){const float y=lerpf(.300f,.966f,v);return at(s*lerpf(liningX(.958f,y)+.020f,.795f,smooth((y-.925f)*40)),y,lerpf(-.680f,-.800f,u));},-s);
        skin(c,16,2,hard,[&](float u,float v){return lerp(wall(za,u*.26f),at(s*.795f,.900f,za),v)+Vec3(0,0,.001f);},s);
        skin(c,1,2,hard,[&](float u,float v){return at(s*lerpf(.780f,.819f,u),lerpf(.900f,.981f,v),za+.0015f);},s);
        // Front edge of the door: the same seal, and a corner piece up to the trim of the windscreen pillar.
        skin(c,2,12,deep,[&](float u,float v){const float y=lerpf(.262f,.900f,v);return at(s*std::min(liningX(.958f,y)+.052f,.835f),y,lerpf(.588f,.655f,u));},s);
        skin(c,14,6,pillar,[&](float u,float v) {
            const float z=lerpf(.505f,.665f,u),y=lerpf(.860f,.985f-.028f*smooth((z-.540f)*12),v);
            return at(s*(lerpf(.812f,.795f,smooth((z-.520f)*12.5f))-.5f*std::max(0.f,y-.968f)),y,z);
        },s);
        // Behind the rear wing: seen from outside through the arch and the gap of the bumper.
        skin(c,8,5,deep,[&](float u,float v){return at(s*.618f,lerpf(.300f,.985f,v),lerpf(-1.190f,-2.420f,u));},s);
        // From the sill of the window up to the trim of the rear pillar.
        skin(c,20,4,pillar,[&](float u,float v) {
            const float z=lerpf(-1.112f,tail,u);
            const Vec3 a=wall(z,0)+Vec3(-s*.006f,-.004f,0);
            return lerp(a,at(s*lerpf(.742f,.690f,smooth((-1.36f-z)*2.2f)),1.122f-.030f*smooth((-1.112f-z)*5)-.044f*smooth((-1.42f-z)*2.4f),z),v);
        },-s);
        // Armrest of the rear seat, belt with its guide, a lamp.
        auto arm=[&](float z,float u) {
            const float in=.105f*smooth((-z-.92f)*3.6f),face=liningX(sill(z),.655f)-in;
            const float out=std::max(face-.694f,.004f)*smooth((-.722f-z)*9);
            const Vec3 q=rest([&](float){return Vec3(.004f+out,.655f,.030f+.60f*out);},sill(z),s,z,u);
            return at(q.x-s*in,q.y,q.z);
        };
        skin(c,36,16,leather,[&](float u,float v){return arm(lerpf(-.732f,-1.200f,u),v*.5f);},s);
        skin(c,36,14,hard,[&](float u,float v){return arm(lerpf(-.732f,-1.200f,u),.5f+v*.5f);},s);
        cord(c,30,[&](float t){return arm(lerpf(-.734f,-1.190f,t),.5f);},.0022f,welt,6);
        belt(s);
    }
    template<class P> void strap(int n,P path,Vec3 across) {      // webbing, seen from both sides
        for(float e:{-1.f,1.f}) skin(c,3,n,web,[&](float u,float v) {
            const Vec3 a=path(v);
            return a+across*(2*u-1);
        },e);
    }
    void belt(float s) {
        // Front belt: out of the quarter trim, through the loop on the shoulder, down to the sill.
        const Vec3 guide=at(s*.752f,1.004f,-.770f),reel=at(s*.7440f,.700f,-.800f),foot=at(s*.7340f,.300f,-.640f);
        strap(14,[&](float t){return lerp(guide+Vec3(-s*.010f,-.020f,.010f),foot,t)+Vec3(-s*(.012f*std::sin(PI*t)+.004f),0,0);},Z*.0230f);
        (void)reel;
        soft(c,guide+Vec3(-s*.004f,0,0),{.0120f,.0260f,.0380f},.010f,.002f,hard,flat,7);
        pad(c,guide+Vec3(-s*.015f,-.012f,0),{.0030f,.0040f,.0270f},.002f,deep);
        pad(c,foot,{.0100f,.0220f,.0280f},.006f,hard);
        // Rear belt over the shoulder of the bench.
        const Vec3 top=at(s*.560f,.972f,-1.330f),low=at(s*.590f,.480f,-1.050f);
        strap(20,[&](float t) {
            const Vec3 p[]={{0,.968f,-1.330f},{0,.985f,-1.292f},{0,.955f,-1.236f},{0,.800f,-1.170f},{0,.620f,-1.118f},{0,.480f,-1.060f}};
            const Vec3 q=curve(p,t);
            return at(lerpf(top.x,low.x,t),q.y+.004f,q.z+.006f);
        },X*.0230f);
        pad(c,top+Vec3(0,.004f,-.010f),{.0340f,.0120f,.0220f},.006f,hard);
    }

    // ---- floor, pedals, roof ---------------------------------------------------------------------
    void floor() {
        const float y0=.222f;
        auto ground=[&](float x,float z) {
            const float tunnel=.105f*hump(x,.085f,.075f)*smooth((-z-.30f)*5);
            const float heel=.078f*smooth((-z-.700f)*16);
            const float edge=.055f*smooth((std::fabs(x)-.715f)/.070f);
            return at(x,y0+std::max(tunnel,heel)+edge,z);
        };
        skin(c,40,32,carpet,[&](float u,float v){return ground((2*u-1)*.800f,lerpf(.645f,-1.180f,v));},1);
        // Toe board and bulkhead, up to behind the dash.
        skin(c,30,14,carpet,[&](float u,float v) {
            const Vec3 p[]={{0,y0,.606f},{0,y0+.030f,.650f},{0,y0+.150f,.735f},{0,y0+.300f,.805f},{0,y0+.480f,.840f},{0,.935f,.850f}};
            Vec3 q=curve(p,v);
            const float x=(2*u-1)*.815f;
            q.y+=.056f*smooth((std::fabs(x)-.715f)/.070f)*saturate(1-v*5);
            return at(x,q.y,std::min(q.z,std::max(cowlZ(std::min(.8f,std::fabs(x)))-.004f,.640f)+.2f*(1-v)));
        },-1);
        for(float s:{-1.f,1.f}) {
            // Kick panel between the door and the bulkhead.
            skin(c,10,16,hard,[&](float u,float v){return at(s*(.800f-.018f*std::sin(PI*u)),lerpf(y0,.930f,v),lerpf(.600f,.870f,u));},s);
            skin(c,10,16,hard,[&](float u,float v){return at(s*lerpf(.800f,.856f,u),lerpf(y0,.925f,v),.630f);},-s);
            key(c,box(.690f,.560f,.036f,.052f,.010f),[&](float x,float y,float h){return at(s*(.788f-h),y,x);},.006f,.003f,hard,2);
            // Sill with a scuff plate.
            skin(c,40,8,hard,[&](float u,float v) {
                const Vec3 p[]={{.772f,.236f,0},{.784f,.276f,0},{.802f,.290f,0},{.842f,.290f,0},{.858f,.264f,0}};
                const Vec3 q=curve(p,v);
                return at(s*q.x,q.y,lerpf(.634f,-.716f,u));
            },-s);
            key(metal,box(-.050f,.826f,.420f,.014f,.006f),[&](float x,float y,float h){return at(s*y,.2895f+h,x);},.0022f,.0012f,satin,2);
            for(int i=0;i<3;++i) stroke(c,Y,at(s*(.8185f+.0070f*i),.2922f,-.44f),at(s*(.8185f+.0070f*i),.2922f,.34f),.0022f,deep);
            // Mats, bound at the edge.
            const float mx=s*.440f;
            const Outline rug=rounded({{mx-.250f,.085f,.040f},{mx+.250f,.085f,.040f},{mx+.255f,.590f,.030f},{mx-.255f,.590f,.030f}},.05f);
            auto lay=[&](float x,float z,float h){return ground(x,z)+Y*h;};
            rings(c,rug,lay,{{-.001f,0},{0,.0050f},{.004f,.0066f},{.010f,.0060f}},welt,0);
            rings(c,rug,lay,{{.009f,.0062f},{.014f,.0066f}},mat_,4);
            const float bx=s*.390f;
            const Outline rear=rounded({{bx-.200f,-.690f,.030f},{bx+.200f,-.690f,.030f},{bx+.200f,-.430f,.030f},{bx-.200f,-.430f,.030f}},.05f);
            rings(c,rear,lay,{{-.001f,0},{0,.0050f},{.004f,.0066f},{.010f,.0060f}},welt,0);
            rings(c,rear,lay,{{.009f,.0062f},{.014f,.0066f}},mat_,4);
        }
        pedals();
    }
    void pedals() {
        // Bright pads with rubber bars; the arms go up behind the dash.
        auto pedal=[&](Vec3 at_,float hw,float hh,float pitch,int bars,bool hung) {
            const Frame f{at_,Quat::rotX(pitch)};
            rings(metal,box(0,0,hw,hh,.010f),f,{{0,-.006f},{0,.001f},{.0012f,.0030f},{.004f,.0034f}},satin,1);
            for(int i=0;i<bars;++i) {
                const float y=((i+.5f)/bars*2-1)*(hh-.006f);
                key(c,box(0,y,hw-.007f,.0032f,.0028f),f,.0036f,.0014f,deep,1,.0032f);
            }
            rings(c,box(0,0,hw-.002f,hh-.002f,.009f),[&](float x,float y,float h){return f(x,y,-.007f-h);},{{0,0},{.004f,.004f}},hard,1);
            if(hung) cord(c,10,[&](float t){const Vec3 p[]={f(0,hh*.2f,-.010f),f(0,hh*1.6f,-.030f),at_+Vec3(0,.200f,.110f),at_+Vec3(.004f,.330f,.150f)};return curve(p,t);},.0085f,hard,8);
        };
        pedal(d.cab.pedalBrake+Vec3(.012f,.066f,.074f),.050f,.032f,.42f,4,true);
        pedal(d.cab.pedalGas+Vec3(0,.066f,.066f),.024f,.066f,.40f,8,true);
        // Rest for the left foot, and the foot of the parking brake above it.
        const Frame f{at(-.690f,.330f,.640f),Quat::rotX(.62f)};
        key(c,box(0,0,.034f,.095f,.012f),f,.012f,.005f,hard,1);
        for(int i=-4;i<=4;++i) key(c,box(0,.0190f*i,.026f,.0042f,.003f),f,.0030f,.0012f,deep,1,.012f);
        pedal(at(-.665f,.485f,.610f),.030f,.022f,.30f,3,true);
    }
    void roof() {
        // Visors folded against the header, a lamp console, the mirror, grab handles.
        for(float s:{-1.f,1.f}) {
            const Quat q=Quat::rotZ(-s*.055f)*Quat::rotX(.300f);
            const Vec3 o=at(s*.335f,1.2870f,.080f);
            soft(c,o,{.1850f,.0085f,.0720f},.008f,.002f,liner,q,10);
            addCyl(c,o+rotate(q,Vec3(-s*.175f,.002f,.069f)),o+rotate(q,Vec3(s*.190f,.002f,.069f)),.0058f,pillar,12);
            pad(c,o+rotate(q,Vec3(s*.190f,.001f,.069f)),{.012f,.0085f,.009f},.005f,pillar,q);
            pad(c,o+rotate(q,Vec3(0,-.0095f,-.050f)),{.030f,.0016f,.006f},.001f,pillar,q);
            // Grab handle above the door.
            const Vec3 a=at(s*.622f,1.2920f,-.110f),b=at(s*.622f,1.2920f,-.290f);
            cord(c,18,[&](float t){return lerp(a,b,t)+Vec3(-s*.018f,-.026f,0)*std::pow(saturate(std::sin(PI*t)),.35f);},.0078f,pillar,10);
            for(const Vec3& e:{a,b}) pad(c,e,{.012f,.013f,.020f},.007f,pillar,Quat::rotZ(-s*.70f));
        }
        const Frame up{at(0,1.3440f,-.070f),Quat::rotX(-HALF_PI+.060f)};     // x to the right, y to the tail, h down
        const Outline o=rounded({{-.075f,-.095f,.022f},{.075f,-.095f,.022f},{.062f,.105f,.022f},{-.062f,.105f,.022f}});
        rings(c,o,up,{{-.002f,-.012f},{0,.008f},{.004f,.0155f},{.012f,.0185f},{.018f,.0185f}},pillar,3);
        for(float s:{-1.f,1.f}) {
            const Outline lens=box(s*.034f,-.045f,.0235f,.0290f,.0080f);
            bezel(c,lens,up,.0022f,.0024f,hard,.0180f);
            rings(c,lens,up,{{.001f,.0190f},{.005f,.0205f}},Vec3(.80f,.86f,.92f),2);
            key(c,box(s*.034f,-.0070f,.0120f,.0050f,.002f),up,.0040f,.0014f,hard,1,.0180f);
        }
        key(c,box(0,.0540f,.0480f,.0330f,.0100f),up,.0040f,.0020f,pillar,2,.0180f);
        pad(c,up(0,.0300f,.0230f),{.0130f,.0020f,.0040f},.001f,hard);
        // Mirror on the glass, turned a little to the driver.
        const Quat q=Quat::rotY(-.16f)*Quat::rotX(.10f);
        const Vec3 mirror=at(0,1.2280f,.2050f);
        soft(c,mirror,{.1290f,.0370f,.0170f},.0150f,.004f,hard,q,12);
        const Frame glass{mirror+rotate(q,Vec3(0,0,-.0200f)),q};
        const size_t from=m.shell.verts.size();
        rings(m.shell,rounded({{-.1180f,-.0290f,.014f},{.1180f,-.0290f,.014f},{.1200f,.0290f,.014f},{-.1200f,.0290f,.014f}}),glass,{{0,.0008f},{.002f,.0012f}},Vec3(.39f,.52f,.63f),2);
        (void)from;
        cord(c,8,[&](float t){return lerp(mirror+Vec3(0,.010f,.014f),at(0,1.2760f,.2200f),t);},.0080f,hard,10);
        pad(c,at(0,1.2770f,.2200f),{.018f,.018f,.006f},.005f,hard,Quat::rotX(1.94f));
        key(c,box(0,-.0325f,.0100f,.0030f,.002f),glass,.0030f,.001f,gloss);
        // Inside of the third brake lamp.
        soft(c,at(0,1.2560f,-1.3950f),{.1020f,.0230f,.0200f},.012f,.002f,pillar,flat,7);
    }
    void build() {
        finish();
        clearSource();
        floor();
        dash();
        instruments();
        wheel();
        centre();
        console();
        for(float s:{-1.f,1.f}) {seat(s);door(s);quarter(s);}
        bench();
        roof();
    }
};
} // namespace muscleCab

template<> struct OwnCabin<CarKind::Muscle> {
    static constexpr Own kind = Own::Whole;
    static void build(Design& d) { muscleCab::Cabin(d).build(); }
    static void body(Design&) {}
};
