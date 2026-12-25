// Rotate an open profile around a vertical axis. Consecutive points can
// share a height for a ledge, or a radius for a wall. Keep each rim hollow
// so that the contents of cups, bins and recessed fittings remain visible.
struct ProfilePoint { float height, radius; };
void turned(SimpleMeshData& m, Vec3 origin, Vec3 tint,
            std::initializer_list<ProfilePoint> profile, int sides=16) {
    for (int i=0; i<sides; ++i) {
        const float a=TWO_PI*i/sides, b=TWO_PI*(i+1)/sides;
        const Vec3 u(std::sin(a),0,std::cos(a)), v(std::sin(b),0,std::cos(b));
        auto at=[&](ProfilePoint p, Vec3 axis) {return origin+up*p.height+axis*p.radius;};
        for (auto p=profile.begin(); p+1!=profile.end(); ++p)
            quad(m,at(p[0],u),at(p[0],v),at(p[1],v),at(p[1],u),tint);
    }
}

#include "FixtureSurfaces.inl"

// A bent steel tube in the local YZ plane. Each pair of runs meets on
// its angle bisector, without flat end caps sticking out of the bend.
void bentRail(SimpleMeshData& m,const Wall& w,float x,float radius,Vec3 color,
              std::initializer_list<Vec3> path) {
    constexpr int sides=8;
    Vec3 previous[sides];
    for (auto p=path.begin();p!=path.end();++p) {
        Vec3 t=p==path.begin()?Vec3():normalize(*p-p[-1]);
        if (p+1!=path.end()) t+=normalize(p[1]-*p);
        const Vec3 out=normalize(cross(w.right,t));
        Vec3 ring[sides];
        for (int i=0;i<sides;++i) {
            const float a=TWO_PI*i/sides;
            ring[i]=*p+w.right*(x+radius*std::sin(a))+out*(radius*std::cos(a));
        }
        if (p!=path.begin()) for (int i=0;i<sides;++i) {
            const int j=(i+1)%sides;
            quad(m,previous[i],previous[j],ring[j],ring[i],color);
        }
        std::copy_n(ring,sides,previous);
    }
}

// Timber plank with four planed edges and end grain. 'depth' follows
// the curved seat and the rake of the back.
void seatBoard(SimpleMeshData& m, Vec3 center, Vec3 across, Vec3 depth,
               float width, Vec3 color, int strip) {
    const Vec3 normal=cross(depth,across);
    const Vec3 d=depth*width, edge=depth*.009f;
    const Vec3 n=normal*.028f, bevel=normal*.009f;
    const Vec3 rim[]={d-n+bevel,d+n-bevel,d-edge+n,-d+edge+n,
                      -d+n-bevel,-d-n+bevel,-d+edge-n,d-edge-n};
    const Vec3 left=center-across*1.27f, right=center+across*1.27f;
    for (int i=0;i<8;++i) {
        const Vec3 a=rim[i],b=rim[(i+1)%8];
        quad(m,left+a,right+a,right+b,left+b,color*(i%2?1.12f:1.f));
        if(strip>=0){
            // Side faces need an independent strip of grain across their
            // full depth. A clamped gutter would stretch one row of texels.
            const float v[]={7,11,17,95,101,105,95,17};
            const bool side=i==0||i==4;
            const float a0=side?32.f:v[i],a1=side?78.f:v[(i+1)%8];
            for(int k=0;k<4;k++){
                auto& vert=m.verts[m.verts.size()-4+k];
                FixtureSkin::uv(vert,k==1||k==2?3058.f:1134.f,
                    1032+112*strip+(k<2?a0:a1),across,a1>a0?1.f:-1.f);
            }
        }
    }
    for (int i=0;i<3;++i) {
        quad(m,left+rim[i],left+rim[i+1],left+rim[6-i],left+rim[7-i],color*.77f);
        quad(m,right+rim[7-i],right+rim[6-i],right+rim[i+1],right+rim[i],color*.77f);
        if(strip>=0) for(int k=0;k<8;k++){
            auto& vert=m.verts[m.verts.size()-8+k];
            const Vec3 d=vert.pos-center;
            FixtureSkin::uv(vert,1075.f+dot(d,depth)*800,1088+112*strip+dot(d,normal)*1080,
                            depth,dot(cross(vert.nrm,depth),normal)>0?1.f:-1.f);
        }
    }
}

void parkBench(Batches& m,const Wall& w) {
    const Vec3 oak(.335f,.148f,.058f), iron(.058f,.104f,.083f);
    for (int i=0;i<9;++i) {
        const bool back=i>=5;
        const float j=back ? float(i-5) : float(i-2);
        const float rake=back ? .14f+.036f*j : .075f*j;
        const Vec3 axis=normalize(back ? up-w.out*rake : w.out+up*rake);
        const Vec3 center=back ? w.at(0,.53f+j*.103f,-.233f-.018f*j-.001f*j*j)
                              : w.at(0,.435f+.004f*j*j,.012f+j*.115f);
        seatBoard(m.hasFixtureSkin?m.fixtureSkin:m.timber,center,w.right,axis,back?.047f:.053f,
                  oak*(.89f+.06f*((i*7)%5)),m.hasFixtureSkin?i:-1);
        const Vec3 n=cross(axis,w.right)*(back?-1.f:1.f);
        for (float x : {-.99f,.99f}) {
            const Vec3 p=center+w.right*x;
            tube(m.hardware,p+n*.027f,p+n*.032f,.012f,silver,8);
        }
    }
    for (float x : {-.99f,.99f}) {
        for (float s : {-1.f,1.f}) {
            const Vec3 base=w.at(x,0,s*.24f);
            turned(m.hardware,base,iron,{{0,.079f},{.026f,.079f},{.042f,.048f},{.084f,.043f}},10);
            tube(m.hardware,base+up*.048f,w.at(x,.405f,s*.167f),.043f,iron);
        }
        w.box(m.hardware,x,.39f,.01f,.042f,.029f,.262f,iron);
        tube(m.hardware,w.at(x,.37f,-.251f),w.at(x,.868f,-.359f),.038f,iron);
        bentRail(m.hardware,w,x,.029f,iron,
            {w.at(0,.39f,.26f),w.at(0,.53f,.28f),w.at(0,.593f,.257f),
             w.at(0,.633f,.204f),w.at(0,.65f,.116f),w.at(0,.65f,-.299f)});
        tube(m.hardware,w.at(x,.398f,-.19f),w.at(x,.625f,.125f),.018f,iron);
    }
    tube(m.hardware,w.at(-1,.29f,-.19f),w.at(1,.29f,-.19f),.022f,iron);
}

// Use the same ordered treads as the foot solver. The original boxes still
// determine where people can walk. All handrails remain over the side walls.
void plazaSteps(Batches& m, const std::vector<CityBox>& boxes) {
    const Vec3 x(1,0,0),z(0,0,1);
    const Vec3 red(.83f,.012f,.021f), frame(.15f,.17f,.18f);
    float previous=0;
    int i=0;
    for (const CityBox& b : boxes) {
        if (!b.tread) continue;
        const float y=b.center.y+b.half.y, run=2*b.half.z, width=b.half.x;
        Wall w{Vec3(b.center.x,0,b.center.z-b.half.z),x,z};
        // Ruby glass panels with narrow gaskets and a recessed light strip.
        const float half=width/8;
        for (int k=0; k<8; ++k) {
            const float mid=(2*k-7)*half;
            const Vec3 tint=red*(.88f+.055f*((i+3*k)%4));
            face(m.fabric,w.at(mid,(previous+y)*.5f,-.003f),-x*(half-.006f),
                 up*((y-previous)*.5f-.005f),tint);
            face(m.lenses,w.at(mid,y-.046f,-.006f),-x*(half-.009f),up*.014f,Vec3(1,.021f,.012f));
            face(m.hardware,w.at(mid,y-.013f,-.005f),-x*(half-.004f),up*.009f,frame);
            face(m.fabric,w.at(mid,y+.001f,run*.5f),x*(half-.005f),-z*(run*.5f-.004f),tint);
        }
        for (float d : {.045f,.077f})
            face(m.hardware,w.at(0,y+.002f,d),x*width,-z*.006f,frame);
        for (float s : {-1.f,1.f}) {
            const float cx=s*(width+.10f);
            const Vec3 a=w.at(cx,previous+.88f,0), d=w.at(cx,y+.88f,run);
            // Sloping, framed side panels replace the sawtooth silhouette.
            for (float side : {-1.f,1.f}) {
                const float edge=cx+side*.099f;
                const float l=side>0 ? run : 0, r=run-l;
                const float h0=side>0 ? y : previous, h1=side>0 ? previous : y;
                quad(m.hardware,w.at(edge,0,l),w.at(edge,0,r),
                     w.at(edge,h1+.88f,r),w.at(edge,h0+.88f,l),Vec3(.22f,.285f,.32f));
                const Vec3 offset=x*(side*.105f);
                tube(m.lenses,a+offset-up*.099f,d+offset-up*.099f,.011f,red,6);
            }
            if (!i) face(m.hardware,w.at(cx,.44f,0),-x*.099f,up*.44f,frame);
            w.slope(m.hardware,cx,previous+.88f,0,y+.88f,run,.109f,.022f,frame);
            tube(m.hardware,a+up*.137f,d+up*.137f,.037f,silver,12);
            if (!(i%2)) {
                tube(m.hardware,a-up*.077f,a+up*.14f,.024f,silver);
                w.box(m.hardware,cx,(previous+.87f)*.5f,.016f,.106f,(previous+.87f)*.5f,.014f,frame);
                const Vec3 bolt=w.at(cx,previous+.672f,.016f);
                tube(m.hardware,bolt-x*.112f,bolt+x*.112f,.033f,silver,10);
            }
        }
        previous=y;
        ++i;
    }
}
