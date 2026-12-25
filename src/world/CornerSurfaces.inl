// Pixel coordinates correspond to tools/corner/Surfaces.cs. All props in
// this set use the same unique-UV material and one additional draw call.
namespace CornerSkin {
using FixtureSkin::uv;
const Vec3 white(1.f);

// Wrap a lathed profile with a continuous vertical chart. A vertex on
// either side of a seam keeps the same smooth normal but a distinct U.
struct Ring { float y,r,v; };
void wrap(SimpleMeshData& mesh,const Wall& w,std::initializer_list<Ring> rings,
          float x,float width,int steps,int repeats=1,float phase=-.5f) {
    for(int i=0;i<steps*repeats;i++){
        auto radial=[&](int j){
            const float a=TWO_PI*(float(j)/(steps*repeats)+phase);
            return w.out*std::cos(a)+w.right*std::sin(a);
        };
        const Vec3 left=radial(i),right=radial(i+1);
        auto pos=[&](Vec3 d,Ring p){return w.origin+up*p.y+d*p.r;};
        for(auto p=rings.begin();p+1!=rings.end();++p){
            const auto first=mesh.verts.size();
            quad(mesh,pos(left,p[0]),pos(right,p[0]),pos(right,p[1]),pos(left,p[1]),white);
            for(int k=0;k<4;++k){
                const bool next=k==1||k==2;
                auto& v=mesh.verts[first+k];
                const Vec3 d=next?right:left;
                v.nrm=normalize(d*(p[1].y-p[0].y)-up*(p[1].r-p[0].r));
                uv(v,x+width*(1.f-float(i%steps+int(next))/steps),p[k>=2].v,cross(d,up));
            }
        }
    }
}

// Concentric rings are shared across the joint, including at the crown.
// Use one center vertex rather than collapsing the innermost quad's edge.
struct Band {float radius,height,texels,slope;};
void crown(SimpleMeshData& mesh,const Wall& w,std::initializer_list<Band> bands,
           float cx,float cy,float centerHeight,float seed,bool dough=false) {
    constexpr int sides=40;
    for(auto p=bands.begin();p!=bands.end();++p){
        const auto first=uint32_t(mesh.verts.size());
        for(int i=0;i<sides;i++){
            const float a=TWO_PI*i/sides,si=std::sin(a),co=std::cos(a);
            const Vec3 d=w.right*si+w.out*co;
            const float lobe=std::sin(a*5+seed)+.83f*std::sin(11*a-seed)+.59f*std::sin(17*a+seed);
            float r=p->radius,y=p->height;
            if(dough){
                r*=1+.015f*lobe;
                y+=r*(.009f*lobe+.014f*std::sin(a*8+r*110+seed));
            }
            SimpleVertex v{};
            v.pos=w.origin+up*y+d*r;
            v.nrm=normalize(up+d*p->slope);
            v.col=white;
            uv(v,cx-p->texels*si,cy+p->texels*co,normalize(cross(w.out,v.nrm)));
            mesh.verts.push_back(v);
            if(p!=bands.begin()){
                const uint32_t a0=first+i,b=first+(i+1)%sides;
                mesh.idx.insert(mesh.idx.end(),{a0-sides,b-sides,b,a0-sides,b,a0});
            }
        }
    }
    const auto last=uint32_t(mesh.verts.size());
    SimpleVertex v{};
    v.pos=w.origin+up*centerHeight; v.nrm=up; v.col=white;
    uv(v,cx,cy,-w.right);
    mesh.verts.push_back(v);
    for(int i=0;i<sides;i++)
        mesh.idx.insert(mesh.idx.end(),{last,last-sides+i,last-sides+(i+1)%sides});
}

void biscuit(Batches& m,const Wall& w,Vec3 dish,float seed){
    const Vec3 axis=w.out*std::cos(seed)+w.right*std::sin(seed);
    crown(m.cornerSkin,Wall{dish,cross(up,axis),axis},
          {{.064f,.0129f,498,6},{.0671f,.0163f,483,4},{.0674f,.0221f,467,2},
           {.0647f,.0278f,444,.67f},{.058f,.031f,397,.34f},{.047f,.033f,312,.14f},
           {.034f,.034f,226,.09f},{.019f,.035f,128,.04f}},512,512,.0358f,seed,true);
}
void coffee(Batches& m,const Wall& frame,Vec3 center) {
    const Wall w{center,frame.right,frame.out};
    auto& mesh=m.cornerSkin;
    wrap(mesh,w,{{0,.041f,1006},{.004f,.043f,977},{.037f,.0465f,770}},1050,972,40);
    wrap(mesh,w,{{.097f,.0535f,257},{.133f,.057f,23}},1050,972,40);
    // Sleeve has its own thickness and rolled edges.
    wrap(mesh,w,{{.035f,.046f,756},{.0356f,.048f,747},{.098f,.0553f,283},
                 {.0986f,.0533f,273}},1050,972,40);
    wrap(mesh,w,{{.131f,.0566f,1983},{.133f,.061f,1912},{.1363f,.061f,1780},
                 {.137f,.059f,1733},{.143f,.059f,1530},{.145f,.0608f,1480},
                 {.146f,.0606f,1440},{.148f,.055f,1360}},2830,220,10,4);
    crown(mesh,w,{{.055f,.148f,363,1.88f},{.053f,.156f,351,1.32f},{.051f,.158f,338,.1f},
          {.042f,.158f,277,-.16f},{.04f,.157f,264,-1.5f},{.038f,.152f,252,-1.1f},
          {.036f,.151f,239,0}},2428,1667,.151f,0);
}

void panel(Batches& m,Vec3 a,Vec3 b,Vec3 c,Vec3 d,Vec3 col,int j,int folds,
           bool ivory,float top,float bottom){
    if(!m.hasCornerSkin){
        quad(m.fabric,a,b,c,d,col);
        quad(m.fabric,b,a,d,c,col*.72f);
        return;
    }
    const int fabric=ivory?0:col.z>col.y?4:col.y>col.x?2:col.y>.2f?3:1;
    auto& mesh=m.cornerSkin;
    auto first=mesh.verts.size();
    quad(mesh,a,b,c,d,white);
    quad(mesh,b,a,d,c,white);
    for(int k=0;k<8;k++){
        auto& v=mesh.verts[first+k];
        const bool next=(k%4==1||k%4==2)!=(k>=4);
        uv(v,2048+204.f*fabric+6+192.f*(j+int(next))/folds,k%4>=2?top:bottom,
           normalize(a-b),k>=4?-1.f:1.f);
    }
}

void stave(Batches& m,const Wall& w,int j){
    auto& mesh=m.cornerSkin;
    const auto first=mesh.verts.size();
    w.box(mesh,0,.457f,0,.027f,.352f,.014f,white);
    for(auto k=first;k<mesh.verts.size();++k){
        auto& v=mesh.verts[k];
        const Vec3 p=v.pos-w.origin;
        const bool end=std::fabs(v.nrm.y)>.5f;
        const Vec3 t=end?-w.right:cross(v.nrm,up);
        const float vertical=end?62+v.nrm.y*dot(p,w.out)*1000:338-(p.y-.457f)*889;
        uv(v,72+80*((j*7)%12)+dot(p,t)*1090,1024+vertical,t);
    }
}
void bin(Batches& m,const Wall& w) {
    auto& mesh=m.cornerSkin;
    wrap(mesh,w,{{0,.264f,2028},{.018f,.291f,1964},{.088f,.291f,1824},
                 {.114f,.266f,1777},{.135f,.266f,1724}},18,988,14,4);
    wrap(mesh,w,{{.77f,.267f,2034},{.789f,.302f,2005},{.822f,.306f,1965},
                 {.858f,.296f,1924},{.91f,.264f,1863},{.943f,.219f,1801},
                 {.953f,.182f,1756},{.943f,.168f,1741},{.917f,.164f,1727}},18,988,20,3);
    // Two-sided printed band, with four repeats so either approach reads.
    wrap(mesh,w,{{.411f,.278f,1252},{.414f,.287f,1248},{.61f,.287f,1039},
                 {.613f,.278f,1034}},2052,1016,32,2,-.125f);
    for(float y:{.411f,.61f})
        wrap(mesh,w,{{y,.287f,1990},{y+.005f,.288f,1972}},12,998,16,4);
}

// The grate is still open geometry. Project each top onto a common casting
// so the lettering, pitting and polish run continuously across the bars.
void iron(Batches& m,const Wall& w,float x,float y,float z,float a,float b,float c,Vec3 tint){
    if(!m.hasCornerSkin){w.box(m.hardware,x,y,z,a,b,c,tint);return;}
    auto& mesh=m.cornerSkin;
    const auto first=mesh.verts.size();
    w.box(mesh,x,y,z,a,b,c,white);
    for(auto j=first;j<mesh.verts.size();j++){
        auto& v=mesh.verts[j];
        const Vec3 p=v.pos-w.origin;
        if(std::fabs(v.nrm.y)>.5f)
            uv(v,1536-1000*dot(p,w.right),1334+1000*dot(p,w.out)*v.nrm.y,-w.right);
        else {
            const Vec3 t=cross(v.nrm,up);
            uv(v,1536+dot(p,t)*994,1322-p.y*900,t);
        }
    }
}
void leaf(Batches& m,Vec3 p,Vec3 d,int kind,float scale){
    const Vec3 x=cross(up,d);
    auto& mesh=m.cornerSkin;
    const float width[]={.06f,.43f,.7f,.89f,.98f,1,.91f,.83f,.62f,.45f,.26f,.034f};
    constexpr int n=11;
    const uint32_t base=uint32_t(mesh.verts.size());
    for(int i=0;i<=n;i++)for(int j=-1;j<=1;j++){
        const float v=float(i)/n,h=std::sin(v*PI);
        const float side=j*width[i]*(.96f+.1f*std::sin(i*2.28f+kind+j));
        const float bend=.003f+.004f*(1-h)+.003f*h*(1-std::abs(j))+.002f*side*std::sin(i*.7f);
        SimpleVertex a{};
        a.pos=p+(d*(.108f*(v-.46f))+x*(.029f*side+.006f*h))*scale+up*bend;
        a.nrm=normalize(up+x*(j*.19f)-d*(.24f*(v-.5f))); a.col=white;
        uv(a,1194+341*kind-147*side,1669+358*v,normalize(cross(d,a.nrm)));
        mesh.verts.push_back(a);
        if(i&&j>=0){
            const auto k=base+i*3+j+1;
            mesh.idx.insert(mesh.idx.end(),{k,k-3,k-4,k,k-4,k-1});
        }
    }
    tube(m.hardware,p-d*(.05f*scale)+up*.006f,p-d*(.067f*scale)+up*.003f,.00093f,walnut,4);
}
} // namespace CornerSkin
