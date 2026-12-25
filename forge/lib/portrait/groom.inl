// The hair: cards that grow from real roots along the way the hair lies.
// A card is a ribbon a few millimetres wide; the shader cuts it into separate
// fibres (strandCover in common.hlsli), so a thousand cards read as a head of
// hair and not as a cap. Everything is in local millimetres around C, a point
// inside the skull the whole scalp is visible from.
static std::vector<std::array<Vec3,3>> scalpSkin;               // triangles of the skull in metres, ears left out; empty for the lofted head
struct Scalp {
    static constexpr int NP=192, NT=96;
    std::vector<float> r;
    static Vec3 centre() { return Vec3(0,28,-9); }
    void init(bool f) {
        r.assign(NP*NT,0);
        std::vector<float> w(NP*NT,0);
        auto take=[&](const Vec3& at) {
            Vec3 q=local(at,f)-centre();
            float d=length(q); Vec3 n=q*(1/std::max(d,.01f));
            float x=(std::atan2(n.x,n.z)/(2*kPi)+.5f)*NP, y=(std::asin(clampf(n.y,-1,1))/kPi+.5f)*(NT-1);
            int a=int(x)%NP, b=int(y+.5f);
            r[a+b*NP]+=d; w[a+b*NP]+=1;
        };
        if (scalpSkin.empty()) for (int j=0;j<560;++j) for (int i=0;i<720;++i) take(point(i/720.f,lerpf(.40f,1.f,j/559.f),f));
        for (auto& t:scalpSkin) for (int a=0;a<=8;++a) for (int b=0;a+b<=8;++b) take(t[0]+(t[1]-t[0])*(a/8.f)+(t[2]-t[0])*(b/8.f));
        for (size_t i=0;i<r.size();++i) if (w[i]>0) r[i]/=w[i];
        for (int pass=0;pass<60;++pass) {                       // fill what no sample hit, then settle
            std::vector<float> o=r;
            for (int j=0;j<NT;++j) for (int i=0;i<NP;++i) {
                if (w[i+j*NP]>0 && pass<57) continue;
                float s=0,n=0;
                for (int y=-1;y<=1;++y) for (int x=-1;x<=1;++x) {
                    float v=o[(i+x+NP)%NP+std::clamp(j+y,0,NT-1)*NP];
                    if (v>0) { s+=v; ++n; }
                }
                if (n>0) r[i+j*NP]=s/n;
            }
        }
    }
    float radius(const Vec3& n) const {
        float x=(std::atan2(n.x,n.z)/(2*kPi)+.5f)*NP-.5f, y=(std::asin(clampf(n.y,-1,1))/kPi+.5f)*(NT-1);
        if (x<0) x+=NP;
        int i=int(x), j=std::min(int(y),NT-2); float a=x-i, b=y-j;
        auto g=[&](int p,int q){ return r[p%NP+q*NP]; };
        return lerpf(lerpf(g(i,j),g(i+1,j),a),lerpf(g(i,j+1),g(i+1,j+1),a),b);
    }
    Vec3 out(const Vec3& p) const { return normalizeSafe(p-centre(),Vec3(0,1,0)); }
    float lift(const Vec3& p) const { return length(p-centre())-radius(out(p)); }
    Vec3 on(const Vec3& p,float h) const { Vec3 n=out(p); return centre()+n*(radius(n)+h); }
};
// how far above the hairline a point of the scalp is, millimetres
inline float overHairline(const Vec3& p) {
    float az=std::abs(std::atan2(p.x/74.f,(p.z+7.f)/92.f));
    return p.y-hairline(az);
}
inline Vec3 tangentOf(const Vec3& d,const Vec3& n) { return normalizeSafe(d-n*dot(d,n),Vec3(0,0,1)); }

// A passer-by has a third of the player's cards.
inline int crowd(int n) { return lead?n:int(n*.34f); }
inline void groom(bool f) {
    With scope;
    G.shade = kShadeStrand; G.group = 64;                   // rays skip the cards: the paint knows how deep one lies
    G.dens = .42f;
    static const int COLS=96, ROWS=48;                          // one atlas cell per card
    const bool red=f&&lead;                                     // the woman of the crowd is dark, her tint does the rest
    const Vec3 dark=red?Vec3(.33f,.145f,.072f):Vec3(.160f,.106f,.078f);
    const Vec3 mid =red?Vec3(.53f,.255f,.118f):Vec3(.275f,.188f,.136f);
    const Vec3 lite=red?Vec3(.72f,.400f,.205f):Vec3(.420f,.300f,.215f);
    auto sc=std::make_shared<Scalp>(); sc->init(f);
    auto tone=std::make_shared<std::vector<float>>(COLS*ROWS,.5f);      // the shade of the lock a card belongs to
    G.paint = [=](const S& s, M& m) {
        float cu=s.u*COLS, cv=s.v*ROWS; int card=int(cu)+int(cv)*COLS; float t=cv-std::floor(cv);
        float h=lerpf(hf(card,11,5),(*tone)[card%(COLS*ROWS)],f?.80f:.45f), g=hf(card,3,29);
        h=.5f+(h-.5f)*(f?.42f:.62f);                                     // a lock is one colour, not a bundle of straws
        Vec3 c=h<.5f?lerp(dark,mid,h*2):lerp(mid,lite,(h-.5f)*(h-.5f)*3.f);
        c=c*((f?.95f:.88f)+(f?.10f:.24f)*g); c=c*lerpf(.80f,1.f,sst(0,.16f,t));
        // deep in the layers little sky gets through; on top a lock is lit
        Vec3 at=local(s.P,f); float up=sc->lift(at), deep=sst(-1.f,f?9.f:9.f,up);
        if (f) deep=std::max(deep,sst(34,6,overHairline(at))*sst(20,45,at.y));      // nothing lies over the first hairs of the forehead
        m.c=c*lerpf(.62f,1.f,deep); m.ao=lerpf(.40f,1.f,deep); m.h=0; m.r=.70f;
    };
    Piece locks; locks.W=.70f; locks.H=.60f;
    int serial=0;
    // One card along `path`. `flat` is the way out of the head, `width` its half width.
    auto card=[&](const std::vector<Vec3>& path,const std::vector<Vec3>& outw,float width,float twist,float len,int seed,float shade=-1) {
        const int n=(int)path.size()-1; const uint32_t first=(uint32_t)locks.v.size();
        const int cell=serial++%(COLS*ROWS); (*tone)[cell]=shade<0?hf(seed,17,3):shade; const float u0=(cell%COLS+.12f)/COLS, v0=(cell/COLS+.06f)/ROWS;
        for (int j=0;j<=n;++j) {
            float t=float(j)/n;
            Vec3 along=normalizeSafe(path[std::min(j+1,n)]-path[std::max(j-1,0)],Vec3(0,1,0));
            Vec3 o=outw[j], side=normalizeSafe(cross(along,o),Vec3(1,0,0)), nn=cross(side,along);
            float a=twist*(.4f+.6f*t); side=side*std::cos(a)+nn*std::sin(a);
            float r=width*lerpf(.80f,1.f,sst(0,.3f,t))*lerpf(1.f,.62f,sst(.55f,1.f,t));
            for (int k=0;k<2;++k) {
                float e=k?1.f:-1.f; Vtx q;
                q.rootToTip=t; q.lockLength=len; q.across=float(1+seed%500)+(k?.9f:.02f);
                q.p=world(path[j]+side*(e*r),f);
                q.n=normalizeSafe(o*.80f+side*(e*(f?.16f:.42f))+cross(side,along)*.15f,o);
                q.u=u0+k*.76f/COLS; q.v=v0+t*.88f/ROWS; q.a=q.u*locks.W; q.b=q.v*locks.H;
                locks.v.push_back(q);
            }
            if (j) { uint32_t a=first+2*j-2; locks.ix.insert(locks.ix.end(),{a,a+1,a+3,a,a+3,a+2}); }
        }
    };
    // Hair lies in locks, not hair by hair: a few hundred guides are grown, and
    // every card follows the nearest one, side by side at the root, together at the tip.
    struct Guide { Vec3 root; std::vector<Vec3> p; float len; };
    std::vector<Guide> guides;
    auto follow=[&](Vec3 root,float width,float tight,float round,int seed) {
        const Guide* g=nullptr; float best=1e9f;
        for (const Guide& q:guides) { float d=length(q.root-root); if (d<best) { best=d; g=&q; } }
        if (!g) return;
        const float shade=hf(int(g-guides.data()),23,9);
        Vec3 off=root-g->root; const int n=(int)g->p.size()-1; const float e=saturate(best/9.f), cut=.80f+.20f*hf(seed,5,12);
        std::vector<Vec3> p,o;
        for (int j=0;j<=n;++j) {
            float t=float(j)/n, at=t*cut*n; int k=std::min(n-1,int(at));
            const Vec3 &A=g->p[std::max(0,k-1)],&B=g->p[k],&C=g->p[k+1],&D=g->p[std::min(n,k+2)];
            Vec3 q(Loft::cr(A.x,B.x,C.x,D.x,at-k),Loft::cr(A.y,B.y,C.y,D.y,at-k),Loft::cr(A.z,B.z,C.z,D.z,at-k));
            q=q+off*lerpf(1.f,tight,sst(0,.75f,t))+Vec3(hf(seed,1,13)-.5f,hf(seed,2,13)-.5f,hf(seed,3,13)-.5f)*((f?9.f:5.f)*t*t);
            float h=std::max(.4f,sc->lift(q)+round*(std::sqrt(1-e*e)-.7f)*sst(0,.3f,t)+(f?.9f:1.6f)*(hf(seed,4,13)-.5f));
            if (!j) h=-1; q=sc->on(q,h); p.push_back(q); o.push_back(sc->out(q));
        }
        card(p,o,width,(hf(seed,41,7)-.5f)*(f?.35f:.9f),clampf(g->len/110.f,.05f,.5f),seed,shade);
    };
    // Growth: from the root, each step goes along the lie of the hair, stands up
    // at the root and settles, and never enters the layer it lies on.
    auto grow=[&](Vec3 root,float len,float layer,float rise,float curl,float wave,int steps,auto flow,float width,float stiff,int seed,bool guide=false) {
        std::vector<Vec3> p(1,sc->on(root,-1.f)), o(1,sc->out(root));
        Vec3 d=normalizeSafe(o[0]*(.5f+rise)+tangentOf(flow(root),o[0]),o[0]);
        const float ph=wave>0 ? 7.f*noise(root*.055f+Vec3(3,1,f?9.f:2.f))+.7f*(hf(seed,5,1)-.5f) : 0;
        for (int j=1;j<=steps;++j) {
            float t=float(j)/steps, step=len/steps; Vec3 q=p.back(), n=sc->out(q), fl=tangentOf(flow(q),n), side=cross(n,fl);
            float h=sc->lift(q);
            Vec3 want=fl+n*(rise*(1-2.1f*t)+clampf((layer-h)*.10f,-.9f,.9f));
            if (wave>0) { float a=ph+2*kPi*len*t/wave; want=want+side*(curl*std::cos(a))+n*(.55f*curl*std::sin(a)); }
            d=normalizeSafe(lerp(d,normalizeSafe(want,fl),stiff),fl); q=q+d*step;
            float floor_=lerpf(.3f,std::min(layer,3.5f)*.6f,sst(0,.4f,t)); if (sc->lift(q)<floor_) q=sc->on(q,floor_);
            p.push_back(q); o.push_back(sc->out(q));
        }
        if (guide) { guides.push_back({root,p,len}); return; }
        card(p,o,width,(hf(seed,41,7)-.5f)*1.0f,clampf(len/110.f,.05f,.5f),seed);
    };
    // roots: a spiral over the sphere, jittered
    auto roots=[&](int count,auto take) {
        for (int i=0;i<count;++i) {
            float y=1-1.68f*(i+.5f)/count, a=i*2.39996323f, q=std::sqrt(std::max(0.f,1-y*y));
            Vec3 n(std::cos(a)*q,y,std::sin(a)*q);
            n=normalize(n+Vec3(hf(i,1,2)-.5f,hf(i,2,3)-.5f,hf(i,3,4)-.5f)*(2.2f/std::sqrt((float)count)));
            Vec3 p=sc->on(Scalp::centre()+n,0); float over=overHairline(p);
            if (over>-1.5f) take(i,p,over);
        }
    };
    const int S1=lodDiv(9,4);
    const float wide=(LOD==0?1.f:LOD==1?1.45f:2.3f)*(lead?1.f:LOD==0?1.75f:1.f);   // fewer cards, each wider
    if (!f) {
        const Vec3 whorl(9,97,-64);
        auto flow=[=](const Vec3& p) {
            Vec3 n=normalizeSafe(p-Vec3(0,28,-9),Vec3(0,1,0)), r=tangentOf(p-whorl,n);
            Vec3 d=r+cross(n,r)*(.45f*sst(70,10,length(p-whorl)));
            float top=sst(52,78,p.y);
            d=lerp(d,Vec3(.95f,.30f,.18f),.78f*top*sst(5,58,p.z));  // the front is brushed up and to one side
            d=d+Vec3(0,-.9f,-.35f)*(1-top);                       // down and a little back at the sides
            return d; };
        auto topOf=[](const Vec3& p) { float edge=52-20*sst(-20,-80,p.z); return sst(edge-9,edge+13,p.y+9*noise(p*.05f)); };
        roots(900,[&](int i,Vec3 p,float) {
            float top=topOf(p), front=sst(20,72,p.z)*top; if (top<.12f) return;
            float len=lerpf(18,lerpf(48,74,front)*(.75f+.5f*hf(i,6,6)),top), layer=lerpf(1.5f,1.6f+(5.f+4.5f*front)*hf(i,7,7),top);
            grow(p,len,layer,lerpf(.25f,.60f+.45f*front,top),1.05f*top,44.f+18*hf(i,4,4),S1+5,flow,0,.55f,i,true); });
        roots(lodDiv(crowd(6700),800),[&](int i,Vec3 p,float) {
            if (topOf(p)<.10f+.25f*hf(i,8,8)) return;                                       // the fade under it is in the paint
            follow(p,(1.2f+1.0f*hf(i,2,8))*wide,.22f,3.2f,i); });
    } else {
        const Vec3 knot(0,30,-104);
        auto flow=[=](const Vec3& p) {
            Vec3 d=normalizeSafe(knot-p,Vec3(0,0,-1));
            float front=sst(5,70,p.z)*sst(48,82,p.y)*lerpf(.55f,1.f,sst(4,30,overHairline(p))), side=p.x>7?1.f:-1.f;
            d=d+Vec3(side*.95f*sst(0,10,std::abs(p.x-7)),.05f,-.05f)*front;                 // off a parting to one side, over the temples
            d=d+Vec3(0,.38f,0)*sst(35,0,p.y);
            return d; };
        roots(760,[&](int i,Vec3 p,float over) {
            float way=length(p-knot); if (way<34) return;
            float len=way*(1.04f+.10f*hf(i,6,6)), h=hf(i,7,7);          // every lock runs all the way into the knot
            float layer=1.0f+(2.3f+1.6f*sst(30,90,p.y)+3*sst(-20,-80,p.z))*h; layer*=lerpf(.08f,1.f,sst(0,46,over));
            grow(p,len,layer,(.30f+.15f*sst(40,95,p.y))*lerpf(.12f,1.f,sst(0,34,over)),.36f,96.f+40*hf(i,4,4),S1+10,flow,0,.42f,i,true); });
        roots(lodDiv(crowd(6000),700),[&](int i,Vec3 p,float over) {
            // the edge is sparse and fine, and thickens over a finger's breadth
            float in=p.z>-10?sst(-2,17,over+5*(hf(i,3,8)-.5f)):1.f; if (hf(i,9,8)>.10f+.95f*in) return;
            follow(p,(1.1f+1.0f*hf(i,2,8))*lerpf(.42f,1.f,in)*wide,.62f,2.4f*in,i); });
        // the knot: locks wound round each other at the back of the head
        const Vec3 bc(0,30,-104), br(52,49,36);
        for (int i=0,n=lodDiv(crowd(900),120);i<n;++i) {
            float a0=hf(i,1,61)*2*kPi, r0=.18f+.86f*std::sqrt(hf(i,2,61)), turn=(1.3f+1.3f*hf(i,3,61)), ph=a0*3+4*r0; std::vector<Vec3> p,o;
            const int st=S1+3; float bulge=.86f+.22f*hf(i,4,61);
            for (int j=0;j<=st;++j) {
                float t=float(j)/st, a=a0+turn*t, r=clampf(r0+.16f*std::sin(ph+5*t)+.10f*(t-.5f),.05f,1.12f);
                float z=std::sqrt(std::max(0.f,1.25f-r*r)); float rope=1+.09f*std::sin(3*a+7*r);
                Vec3 e(std::cos(a)*r,std::sin(a)*r,-z*.95f); Vec3 q=bc+Vec3(e.x*br.x,e.y*br.y,e.z*br.z)*(bulge*rope); q.z+=44.f*r*r;
                p.push_back(q); o.push_back(normalizeSafe(Vec3(e.x/br.x,e.y/br.y,e.z/br.z),Vec3(0,0,-1)));
            }
            card(p,o,(2.6f+2.2f*hf(i,5,61))*wide,(hf(i,6,61)-.5f)*1.1f,.25f,i+77);
        }
        // locks that came loose at the temples and the nape
        for (int i=0,n=lodDiv(crowd(150),24);i<n;++i) {
            float sg=(i&1)?1.f:-1.f, lock=float((i/2)%4), a=hf(i,1,71), b=hf(i,2,71); bool nape=lock==3 && i%5==0; if (lock==3 && !nape) continue; std::vector<Vec3> p,o; const int st=lodDiv(30,9);
            Vec3 root=nape?Vec3(sg*(22+26*a),-34-14*b,-78):Vec3(sg*(60+3*lock),58-10*lock+6*a,40-13*lock+6*b);
            float len=nape?46+30*b:92+26*lock+22*b, ph=lock*2.1f+(sg>0?1.3f:0), amp=(nape?3.f:6.5f);
            Vec3 q0=sc->on(root,nape?0.f:3.f);
            for (int j=0;j<=st;++j) {
                float t=float(j)/st, s=t*len; float w=2*kPi*s/(74+9*lock)+ph+.5f*(b-.5f);
                Vec3 q=q0+Vec3(sg*(11*sst(0,.35f,t)+3*t),-s*.95f,nape?-6*t:-9*t);
                q=q+Vec3(sg*std::sin(w)*amp*t,0,std::cos(w)*amp*sst(0,.4f,t));
                q=q+Vec3((a-.5f)*5,0,(b-.5f)*5)*sst(0,.3f,t)*lerpf(1.f,.45f+1.2f*a,t);
                if (sc->lift(q)<2.f && q.y>-30) q=sc->on(q,2.f);
                p.push_back(q); o.push_back(normalizeSafe(Vec3(sg,0,.45f),Vec3(1,0,0)));
            }
            card(p,o,(.7f+.9f*b)*wide,(a-.5f)*1.6f,nape?.5f:.95f,i+177,.35f+.4f*hf((int)lock,int(sg)+2,5));
        }
    }
    // Single hairs that left their lock and stand in the light round the head.
    roots(lodDiv(crowd(f?620:380),40),[&](int i,Vec3 p,float over) {
        if (over<6 || (!f && p.y<56)) return;
        Vec3 stray(hf(i,1,91)-.5f,hf(i,2,91)-.35f,hf(i,3,91)-.5f);
        auto fl=[&](const Vec3& q) { Vec3 to=f?Vec3(0,30,-104)-q:Vec3(.8f,.4f,.2f); return normalizeSafe(to,Vec3(0,0,-1))+stray*1.5f; };
        grow(p,(f?80.f:26.f)*(.5f+.8f*hf(i,4,91)),(f?5.f:9.f)+(f?9.f:6.f)*hf(i,5,91),.55f,.75f,f?46.f:24.f,S1+4,fl,(.30f+.25f*hf(i,6,91))*wide,.38f,i+9001); });
    // the hairline: short fine hairs that break its edge
    for (int i=0,n=lodDiv(crowd(f?1500:420),60);i<n;++i) {
        float az=(hf(i,21,4)-.5f)*2*(f?1.25f:.95f), y=hairline(std::abs(az))+(f?(hf(i,19,7)*hf(i,18,7)-.12f)*26:(hf(i,19,7)-.35f)*7);
        Vec3 way=normalize(Vec3(std::sin(az)*74,y-28,std::cos(az)*92)); Vec3 p=sc->on(Scalp::centre()+way,0);
        for (int k=0;k<4;++k) { p.y+=(y-p.y); p=sc->on(p,0); }
        auto fl=[&](const Vec3& q){ return f?Vec3((q.x>7?1.f:-1.f)*.42f,.80f,-.65f)+Vec3(hf(i,3,3)-.5f,0,0)*.5f:Vec3(.5f,.95f,.05f)+Vec3(hf(i,3,3)-.5f,0,hf(i,4,3)-.5f); };
        grow(p,(f?34.f:15.f)*(.6f+.8f*hf(i,6,3)),(f?.8f:1.5f)+(f?2.4f:3.f)*hf(i,7,3),f?.12f:.5f,.35f,f?55.f:30.f,std::min(S1,6),fl,(f?.55f+.5f*hf(i,8,3):1.0f+.8f*hf(i,8,3))*wide,.6f,i+31);
    }
    // Drawn from both sides (GpuMesh::twoSided): a card's normal is the head's.
    finalizePiece(locks);
}
