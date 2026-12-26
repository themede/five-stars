// Wagon: the cabin, after Audi RS6 Avant (2020). Model assets/cars/estate.glb.
//
// Proportions of the source model, 9 cm lower at the dash because the driver of the game
// sits lower; the lining of the roof and the pillars is the source's own
// (tools/vehicles/cabins/estate.mjs), everything else is made here. Heights below are
// metres from the road, k.at() puts them into the body.
namespace wagonCab {
using dialPrint::stroke;
using dialPrint::dialNumber;

// Every colour is a material of its own, see dress().
const Vec3 hide(.030f,.031f,.035f), plastic(.021f,.0225f,.026f), piano(.0045f,.005f,.0062f);
const Vec3 cognac(.300f,.118f,.049f), comb(.286f,.110f,.044f), thread(.50f,.45f,.38f), punched(.025f,.026f,.0295f);
const Vec3 twill(.036f,.039f,.044f), alloy(.52f,.545f,.58f), dusk(.25f,.265f,.29f);
const Vec3 steel(.50f,.52f,.55f), shade(.088f,.093f,.102f), cord(.275f,.248f,.209f), dark(.010f,.0105f,.012f);
const Vec3 felt(.050f,.051f,.056f), carpet(.026f,.027f,.031f), web(.034f,.035f,.040f);
const Vec3 pit(.006f,.0065f,.0075f), glassy(.012f,.014f,.018f), signal(.62f,.018f,.012f);
// Light of the screens.
const Vec3 night(.0022f,.0028f,.0040f), card(.011f,.0145f,.021f), line(.055f,.070f,.092f);
const Vec3 white(.86f,.91f,.97f), grey(.30f,.34f,.40f), ice(.10f,.42f,.80f), hot(.95f,.045f,.020f);
const Vec3 leaf(.10f,.62f,.30f), amberly(1.f,.40f,.05f);

void dress(CabinLive& live) {
    auto is=[&](Vec3 colour,Cover c){live.covers.push_back({colour,int(c)});};
    for(Vec3 c:{hide,cognac})is(c,Cover::Hide);
    for(Vec3 c:{piano,glassy})is(c,Cover::Lacquer);
    for(Vec3 c:{alloy,dusk,shade})is(c,Cover::Brushed);
    for(Vec3 c:{carpet,web,thread,cord,signal,dark})is(c,Cover::Cloth);
    for(Vec3 c:{plastic,pit})is(c,Cover::Polymer);
    is(comb,Cover::Perforated); is(punched,Cover::Perforated); is(twill,Cover::Carbon); is(felt,Cover::Suede);
}
// The doors are not finished with the cabin: theirs is told here, by the same colours.
void dress(Mesh& m,size_t from,const CabinLive& live) {
    for(size_t i=from;i<m.verts.size();++i) for(const auto& c:live.covers)
        if(lengthSq(m.verts[i].col-c.first)<1.e-7f) {m.verts[i].uv[0]=-float(c.second);break;}
}

struct Cab {
    Design& d;
    Mesh &c,&b;
    float g;
    Mesh& shine;                                // bare polished metal: bezels and edges
    Vec3 at(float x,float y,float z) const {return {x,g+y,z};}
};

// Half a wave over 0..1. The plain sine is a hair below zero at 1, and its root no number at all.
float wave(float t) {return std::max(0.f,std::sin(PI*t));}

// ---- surfaces ---------------------------------------------------------------------------
// A sheet that may roll right round: `outside` only says which of its two faces is the front.
template<class F> void sheet(Mesh& m,int nu,int nv,Vec3 outside,Vec3 colour,F f) {
    const uint32_t base=uint32_t(m.verts.size()),row=nu+1;
    for(int j=0;j<=nv;++j)for(int i=0;i<=nu;++i){
        SimpleVertex v{};
        v.pos=f(float(i)/nu,float(j)/nv);v.col=colour;m.verts.push_back(v);
    }
    auto face=[&](uint32_t a,uint32_t p,uint32_t q){
        return cross(m.verts[p].pos-m.verts[a].pos,m.verts[q].pos-m.verts[a].pos);
    };
    float turn=0;
    for(int j=0;j<nv;++j)for(int i=0;i<nu;++i){
        uint32_t a=base+j*row+i;
        turn+=dot(face(a,a+1,a+row),outside)+dot(face(a+1,a+row+1,a+row),outside);
    }
    turn=turn<0?-1.f:1.f;
    for(int j=0;j<nv;++j)for(int i=0;i<nu;++i){
        uint32_t a=base+j*row+i;
        emitTri(m,a,a+1,a+row,face(a,a+1,a+row)*turn);
        emitTri(m,a+1,a+row+1,a+row,face(a+1,a+row+1,a+row)*turn);
    }
}
// A closed skin: u runs round it, v along it. Ends are closed with a fan where asked.
// `hollow`: it is looked at from the inside.
template<class F> void hull(Mesh& m,int nu,int nv,Vec3 colour,F f,bool first=true,bool last=true,bool hollow=false) {
    const uint32_t base=uint32_t(m.verts.size());
    std::vector<Vec3> mid(nv+1,Vec3());
    for(int j=0;j<=nv;++j){
        for(int i=0;i<nu;++i){
            SimpleVertex v{};
            v.pos=f(float(i)/nu,float(j)/nv);v.col=colour;m.verts.push_back(v);mid[j]+=v.pos/float(nu);
        }
    }
    auto id=[&](int i,int j){return base+j*nu+i%nu;};
    auto face=[&](uint32_t a,uint32_t p,uint32_t q){
        return cross(m.verts[p].pos-m.verts[a].pos,m.verts[q].pos-m.verts[a].pos);
    };
    float turn=0;
    for(int j=0;j<nv;++j)for(int i=0;i<nu;++i)
        turn+=dot(face(id(i,j),id(i+1,j),id(i,j+1)),m.verts[id(i,j)].pos-mid[j]);
    turn=(turn<0)!=hollow?-1.f:1.f;
    for(int j=0;j<nv;++j)for(int i=0;i<nu;++i){
        uint32_t a=id(i,j),b=id(i+1,j),c=id(i,j+1),d=id(i+1,j+1);
        emitTri(m,a,b,c,face(a,b,c)*turn);
        emitTri(m,b,d,c,face(b,d,c)*turn);
    }
    for(int e=0;e<2;++e) if(e?last:first){
        const int j=e?nv:0;
        const Vec3 out=mid[j]-mid[e?nv-1:1];
        const uint32_t hub=uint32_t(m.verts.size());
        SimpleVertex v{};
        v.col=colour;v.pos=mid[j];m.verts.push_back(v);
        for(int i=0;i<nu;++i){v.pos=m.verts[id(i,j)].pos;m.verts.push_back(v);}
        for(int i=0;i<nu;++i)emitTri(m,hub,hub+1+i,hub+1+(i+1)%nu,out);
    }
}
// A rod along a path; the frame is carried along so that it does not twist.
template<class F> void rod(Mesh& m,int steps,int sides,float r,Vec3 colour,F path) {
    std::vector<Vec3> p(steps+1),n(steps+1),b(steps+1);
    for(int i=0;i<=steps;++i)p[i]=path(float(i)/steps);
    Vec3 up=std::fabs(normalizeSafe(p[steps]-p[0],Z).y)>.8f?X:Y;
    for(int i=0;i<=steps;++i){
        Vec3 t=normalizeSafe(p[std::min(i+1,steps)]-p[std::max(i-1,0)],Z);
        n[i]=up=normalizeSafe(up-t*dot(up,t),X);b[i]=cross(t,up);
    }
    hull(m,sides,steps,colour,[&](float u,float v){
        int i=int(v*steps+.5f);
        return p[i]+(n[i]*std::cos(TWO_PI*u)+b[i]*std::sin(TWO_PI*u))*r;
    });
}
template<class F> void stitches(Mesh& m,int count,Vec3 n,F path,float width=.0013f,Vec3 colour=thread) {
    for(int i=0;i<count;++i)stroke(m,n,path((i+.14f)/count),path((i+.80f)/count),width,colour);
}
// Through all the points of a table and never beyond them between two.
template<int N> float curve(const float (&p)[N][2],float x) {
    if(x<=p[0][0])return p[0][1];
    if(x>=p[N-1][0])return p[N-1][1];
    int i=0;
    while(i<N-2&&x>p[i+1][0])++i;
    auto slope=[&](int j){return (p[j+1][1]-p[j][1])/(p[j+1][0]-p[j][0]);};
    auto lean=[&](int j){
        if(j==0)return slope(0);
        if(j==N-1)return slope(N-2);
        float a=slope(j-1),b=slope(j);
        return a*b<=0?0.f:2*a*b/(a+b);
    };
    const float h=p[i+1][0]-p[i][0],t=(x-p[i][0])/h,s=1-t;
    return s*s*(1+2*t)*p[i][1]+t*t*(3-2*t)*p[i+1][1]+h*s*t*(s*lean(i)-t*lean(i+1));
}
// A rounded rectangle, or with `power` 2 an ellipse, by the turn u.
Vec3 oval(float u,float a,float b,float power) {
    const float t=TWO_PI*u,c=std::cos(t),s=std::sin(t);
    const float r=std::pow(std::pow(std::fabs(c),power)+std::pow(std::fabs(s),power),-1/power);
    return {a*c*r,b*s*r,0};
}
// A flat plate with rounded corners in the frame of `at`, its face towards `out`.
void plate(Mesh& m,Vec3 p,Quat q,float a,float b,float corner,float thick,Vec3 colour,float ease=.0012f,int n=6) {
    const Vec3 out=rotate(q,-Z);
    auto edge=[&](int i,float in){
        const int s=(i/n)%4;
        const float t=(float(i%n)/(n-1)+s)*HALF_PI;
        const float sx=s==0||s==3?1.f:-1.f,sy=s<2?1.f:-1.f;
        return Vec3(sx*(a-corner)+(corner-in)*std::cos(t),sy*(b-corner)+(corner-in)*std::sin(t),0);
    };
    corner=std::min(corner,.98f*std::min(a,b));
    const float e=std::min(ease,.6f*corner);
    hull(m,4*n,3,colour,[&](float u,float v){
        int i=int(u*4*n+.5f),j=int(v*3+.5f);
        return p+rotate(q,edge(i,j==3?e:j==2?.3f*e:0))-out*(j==0?thick:j==1?e:j==2?.3f*e:0.f);
    },false,true);
}

// ---- the dashboard ----------------------------------------------------------------------
// Stations across the car, x to the right. The driver's hood is a rise of the same leather.
float hood(float x) {return smooth((.214f-std::fabs(x+.36f))/.040f);}
Vec3 seal(float x) {const float t=sq(x/.71f);return {x,.940f+.022f*t*t,.914f-.14f*t-.04f*t*t};}
Vec3 lip(float x) {return {x,.903f-.006f*sq(x/.69f)+.036f*hood(x),.420f+.012f*sq(sq(x/.69f))-.034f*hood(x)};}
Vec3 crown(float x,float v) {
    const Vec3 a=lip(x),b=seal(x);
    const float rise=.036f*hood(x);
    Vec3 p=lerp(a-Y*rise,b,v);
    return p+Y*(rise*(1-smooth(v*1.75f))+.009f*std::sin(PI*std::pow(v,.6f)));
}
// The black panel: tall and turned to the driver in the middle, a low blade before the passenger.
const float bladeTop[][2]={{.168f,.8400f},{.272f,.8130f},{.70f,.8080f}};
const float bladeLow[][2]={{.160f,.7020f},{.285f,.7560f},{.70f,.7620f}};
const float bladeRun[][2]={{.165f,.3445f},{.260f,.3560f},{.45f,.3750f},{.70f,.4120f}};
Vec3 middle(float x,float y) {return {x,y,.3645f-.12f*x+.50f*(y-.770f)};}
Vec3 blade(float x,float v) {
    const float y=lerpf(curve(bladeLow,x),curve(bladeTop,x),v);
    const Vec3 a=middle(x,y);
    const Vec3 b(x,y,curve(bladeRun,x)+.30f*(y-.770f));
    return lerp(a,b,smooth((x-.150f)/.13f));
}
struct Frame {
    Vec3 o,right,up,out;
    Quat q;
    Frame(Vec3 p,Vec3 r,Vec3 u):o(p) {
        right=normalize(r);
        const Vec3 in=normalize(cross(right,u));
        up=cross(in,right);out=in*-1.f;q=quatFromBasis(right,up,in);
    }
    Vec3 operator()(float x,float y,float z=0) const {return o+right*x+up*y+out*z;}
};

void vents(const Cab& k,float a,float b,int cells) {
    // One dark slot; behind its two long blades stand the upright vanes.
    Mesh& c=k.c;
    const float y0=.8515f,y1=.8785f;
    auto p=[&](float x,float y,float in){const float z=.420f+.012f*sq(sq(x/.69f));return k.at(x,y,z+in);};
    sheet(c,24,1,-Z,pit,[&](float u,float v){return p(lerpf(a,b,u),lerpf(y0-.003f,y1+.004f,v),.048f);});
    for(float s:{0.f,1.f})sheet(c,1,1,X*(1-2*s),pit,[&](float u,float v){
        return p(s?b:a,lerpf(y0-.003f,y1+.004f,v),.050f*u+.004f);
    });
    const int vanes=int((b-a)/.0125f);
    for(int i=1;i<vanes;++i){
        const float x=lerpf(a,b,float(i)/vanes);
        addBox(c,p(x,.865f,.030f),{.0011f,.0125f,.011f},Quat::rotY(.18f),plastic);
    }
    for(int j=0;j<2;++j){
        const float y=.8588f+.0118f*j;
        sheet(c,28,1,Y,plastic,[&](float u,float v){return p(lerpf(a,b,u),y+.0014f+.0035f*v,.004f+.018f*v);});
        sheet(c,28,1,-Y,plastic,[&](float u,float v){return p(lerpf(a,b,u),y-.0014f+.0035f*v,.004f+.018f*v);});
        sheet(c,28,1,-Z,dusk,[&](float u,float v){return p(lerpf(a,b,u),y-.0014f+.0028f*v,.004f);});
    }
    for(int i=0;i<cells;++i){
        const float x=lerpf(a,b,(i+.5f)/cells);
        pad(c,p(x,.8655f,.001f),{.0065f,.0085f,.005f},.0025f,piano);
        addBox(c,p(x,.8655f,-.0045f),{.0042f,.0009f,.0006f},flat,alloy);
        if(i)pad(c,p(lerpf(a,b,float(i)/cells),.865f,.012f),{.0035f,.0135f,.012f},.002f,piano);
    }
}

void dashboard(const Cab& k) {
    Mesh& c=k.c;
    auto up=[&](Vec3 p){return p+Y*k.g;};
    const float end=.676f;
    auto x=[&](float u){return end*(2*u-1);};
    // Leather from the glass to the lip, and round it: a thin nose, tight like a welt.
    sheet(c,104,18,Y,hide,[&](float u,float v){return up(crown(x(u),v));});
    auto nose=[&](float u,float v) {
        const float a=PI*v,r=.0125f-.0055f*hood(x(u));
        return up(lip(x(u)))+Vec3(0,-r+r*std::cos(a),-.55f*r*std::sin(a));
    };
    sheet(c,104,7,-Z,hide,nose);
    sheet(c,104,1,-Y,plastic,[&](float u,float v){return nose(u,1)+Vec3(0,.004f*v,.070f*v);});
    auto seam=[&](float t){
        // On the facets of the sheet above, one row from the lip.
        const float g=(.5f+.5f*lerpf(-.665f,.665f,t)/end)*104,i=std::floor(g);
        return up(lerp(crown(x(i/104),1/18.f),crown(x((i+1)/104),1/18.f),g-i))+Y*.0009f;
    };
    stitches(c,210,Y,seam,.0012f);
    sheet(c,60,1,-Z,pit,[&](float u,float v){return up(seal(x(u)))-Y*(.30f*v)-Z*(.03f*v);});
    // Behind everything that is put on the face there is a dark wall.
    sheet(c,40,6,-Z,pit,[&](float u,float v){
        return k.at(x(u),lerpf(.60f,.925f,v),.516f);
    });
    for(float s:{-1.f,1.f})sheet(c,14,14,X*s,plastic,[&](float u,float v){
        const Vec3 top=up(crown(s*end,.72f*u));
        return Vec3(top.x,lerpf(k.g+.60f,top.y-.001f,v),top.z+(.03f*(1-v))*(1-u));
    });
    // The long line of the vents: middle to the right door, and its short piece by the left one.
    vents(k,-.146f,.140f,2);
    vents(k,.152f,.664f,3);
    vents(k,-.668f,-.588f,1);
    // Under it a sharp shelf of metal, then a brushed step that leads to the black blade.
    auto shelf=[&](float a,float b){
        auto p=[&](float u,float y,float in){
            const float q=lerpf(a,b,u);
            return k.at(q,y,.409f+.014f*sq(sq(q/.69f))-.010f*smooth((.17f-std::fabs(q))/.05f)+in);
        };
        sheet(c,60,1,Y,dusk,[&](float u,float v){return p(u,.8508f+.0004f*v,.034f*v);});
        sheet(c,40,4,-Z,alloy,[&](float u,float v){
            return p(u,.8478f+.0030f*std::cos(PI*v),-.0030f*std::sin(PI*v));
        });
        sheet(c,60,1,-Y,pit,[&](float u,float v){return p(u,.8448f,.034f*v);});
    };
    shelf(-.154f,end);
    shelf(-end,-.580f);
    sheet(c,60,5,-Z,shade,[&](float u,float v){
        const float q=lerpf(.168f,end,u);
        Vec3 a=blade(q,1)+Vec3(0,-.002f,.010f),b(q,.846f,.4225f+.012f*sq(sq(q/.69f)));
        Vec3 p=lerp(b,a,v);
        return up(p)-Z*(.004f*std::sin(PI*v));
    });
    // The blade itself, its bevelled edge and its bright outline.
    auto along=[&](float u){return lerpf(-.1545f,end,u);};
    sheet(c,80,8,-Z,piano,[&](float u,float v){return up(blade(along(u),v));});
    for(float e:{0.f,1.f}){
        sheet(c,80,1,Y*(2*e-1),piano,[&](float u,float v){return up(blade(along(u),e))+Vec3(0,(2*e-1)*.002f*v,.034f*v);});
        rod(k.shine,80,6,.0014f,steel,[&](float t){return up(blade(along(t),e))-Z*.0008f+Y*((2*e-1)*.0008f);});
    }
    for(float e:{0.f,1.f}){
        sheet(c,2,8,X*(2*e-1),piano,[&](float u,float v){return up(blade(along(e),v))+Z*(.034f*u);});
        rod(k.shine,12,6,.0014f,steel,[&](float t){return up(blade(along(e),t))-Z*.0008f;});
    }
    // Carbon let into it, framed by a hairline.
    auto inlay=[&](float u,float v){return up(blade(lerpf(.300f+.030f*(1-v),.664f,u),lerpf(.15f,.80f,v)))-Z*.0012f;};
    sheet(c,60,6,-Z,twill,inlay);
    for(float e:{0.f,1.f})rod(c,60,6,.0010f,dusk,[&](float t){return inlay(t,e);});
    for(float e:{0.f,1.f})rod(c,6,6,.0010f,dusk,[&](float t){return inlay(e,t);});
    // Below: padded roll, lid of the glove box with a shut line, and the underside.
    auto lower=[&](float q,float v) {
        const float left=smooth((-.12f-q)/.05f);
        static const float ys[][2]={{0,.765f},{.12f,.752f},{.3f,.715f},{.62f,.640f},{.82f,.590f},{1,.562f}};
        static const float zs[][2]={{0,.420f},{.12f,.392f},{.3f,.378f},{.62f,.391f},{.82f,.425f},{1,.485f}};
        return k.at(q,curve(ys,v)-.010f*left*(1-v),curve(zs,v)+.016f*sq(sq(q/.69f))+.012f*left);
    };
    for(float s:{-1.f,1.f}){
        const float a=s<0?-end:.128f,b=s<0?-.128f:end;
        sheet(c,46,18,-Z,hide,[&](float u,float v){return lower(lerpf(a,b,u),v);});
        // Shut line of the lid, and of the panel under the column.
        const float qa=s<0?-.640f:.165f,qb=s<0?-.150f:.655f;
        rod(c,84,5,.0014f,pit,[&](float t){
            const Vec3 o=oval(t,.5f*(qb-qa),.300f,18.f);
            return lower(.5f*(qa+qb)+o.x,.560f+o.y)+Z*.0007f;
        });
        sheet(c,20,4,-Y,plastic,[&](float u,float v){
            Vec3 p=lower(lerpf(a,b,u),1);
            return Vec3(p.x,p.y+.012f*v,lerpf(p.z,.80f,v));
        });
        stitches(c,s<0?68:70,-Z,[&](float t){return lower(lerpf(a+.01f,b-.01f,t),.185f)-Z*.0009f;},.0012f);
    }
    pad(c,k.at(.41f,.694f,.3785f),{.026f,.0065f,.004f},.003f,piano);
    pad(c,k.at(.41f,.694f,.3745f),{.022f,.0040f,.002f},.0015f,alloy);
    // Light switches by the door, under the short vent.
    {
        auto pn=[&](float u,float v,float o=0){return k.at(lerpf(-.672f,-.586f,u),lerpf(.778f,.838f,v),.3925f+.034f*(v-.5f)-o+.018f*(1-u));};
        sheet(c,8,6,-Z,piano,[&](float u,float v){return pn(u,v);});
        for(float e:{0.f,1.f}){
            sheet(c,8,1,Y*(2*e-1),piano,[&](float u,float v){return pn(u,e)+Z*(.05f*v);});
            sheet(c,1,6,X*(2*e-1),piano,[&](float u,float v){return pn(e,v)+Z*(.05f*u);});
            rod(c,10,6,.0014f,alloy,[&](float t){return pn(t,e);});
        }
        const Frame f(pn(.5f,.5f,.001f),pn(1,.5f)-pn(0,.5f),pn(.5f,1)-pn(.5f,0));
        for(int i=0;i<4;++i){
            const float a=-.027f+.018f*i;
            stroke(k.b,f.out,f(a-.0035f,.008f,.0006f),f(a+.0035f,.008f,.0006f),.0011f,i==1?leaf:grey);
            stroke(k.b,f.out,f(a-.0035f,.0045f,.0006f),f(a+.0025f,.0045f,.0006f),.0011f,i==1?leaf:grey);
            sweepArc(f(a-.001f,.0062f,.0006f),f.out,f.up,f.right,.0042f,-HALF_PI-1.2f,-HALF_PI+1.2f,8,.0002f,.0006f,i==1?leaf:grey,k.b);
        }
        stroke(c,f.out,f(-.036f,-.006f,.0004f),f(.036f,-.006f,.0004f),.0008f,dusk);
    }
}

// ---- screens ----------------------------------------------------------------------------
// Figures of the game's own segments, k.b is the glowing mesh.
void figure(const Cab& k,const Frame& f,float x,float y,int n,float size,Vec3 col,float z=.0006f) {
    dialNumber(k.b,f.q,f(x,y,z),n,size,col);
}
// Small print; the letters hang from the point, so lift it by half of them.
void print(const Cab& k,const Frame& f,float x,float y,const char* text,float mm,Vec3 col,bool centred=false,float z=.0006f) {
    int n=0;
    for(const char* t=text;*t;++t)++n;
    lcdLegend(k.b,f(x-(centred?.5f*(.004f*n-.001f)*mm:0),y+.0015f*mm,z),f.q,text,mm,col);
}
void slab(const Cab& k,const Frame& f,float x,float y,float a,float b,float r,Vec3 col,float z) {
    // A flat field with rounded corners: it lies on glass, nobody sees an edge.
    const uint32_t hub=uint32_t(k.b.verts.size());
    SimpleVertex v{};
    v.col=col;v.pos=f(x,y,z);k.b.verts.push_back(v);
    r=std::min(r,.98f*std::min(a,b));
    const int n=3;
    for(int i=0;i<4*n;++i){
        const int s=i/n;
        const float t=(float(i%n)/(n-1)+s)*HALF_PI,sx=s==0||s==3?1.f:-1.f,sy=s<2?1.f:-1.f;
        v.pos=f(x+sx*(a-r)+r*std::cos(t),y+sy*(b-r)+r*std::sin(t),z);k.b.verts.push_back(v);
    }
    for(int i=0;i<4*n;++i)emitTri(k.b,hub,hub+1+i,hub+1+(i+1)%(4*n),f.out);
}
template<class F> void trace(const Cab& k,const Frame& f,int n,float width,Vec3 col,float z,F p) {
    auto at=[&](int i){const Vec3 q=p(float(i)/n);return f(q.x,q.y,z);};
    for(int i=0;i<n;++i)stroke(k.b,f.out,at(i),at(i+1),width,col);
}
void arc(const Cab& k,const Frame& f,float x,float y,float r,float a0,float a1,int n,float width,Vec3 col,float z=.0006f) {
    // Angles clockwise from the top.
    sheet(k.b,n,1,f.out,col,[&](float u,float v){
        const float a=lerpf(a0,a1,u),q=r+width*(v-.5f);
        return f(x+q*std::sin(a),y+q*std::cos(a),z);
    });
}
void map(const Cab& k,const Frame& f,float x,float y,float a,float b,float z) {
    // Streets, a park, water, the way in blue and the car on it.
    slab(k,f,x,y,a,b,.004f,Vec3(.012f,.016f,.020f),z);
    auto in=[&](float u,float v){return f(x+a*.94f*u,y+b*.92f*v,z+.0003f);};
    sheet(k.b,8,4,f.out,Vec3(.010f,.045f,.026f),[&](float u,float v){return in(-.95f+.62f*u,.25f+.65f*v-.10f*u);});
    sheet(k.b,12,2,f.out,Vec3(.010f,.036f,.075f),[&](float u,float v){return in(.42f+.55f*u,-.95f+.62f*v*(.6f+.4f*std::sin(2.6f*u)));});
    auto road=[&](Vec3 p,Vec3 q,float w,Vec3 col){stroke(k.b,f.out,in(p.x,p.y)+f.out*.0002f,in(q.x,q.y)+f.out*.0002f,w,col);};
    for(int i=0;i<5;++i)road({-.9f+.42f*i,-.95f,0},{-.62f+.38f*i,.95f,0},.0009f,line);
    for(int i=0;i<4;++i)road({-.97f,-.70f+.44f*i,0},{.97f,-.52f+.40f*i,0},.0009f,line);
    road({-.97f,-.15f,0},{.97f,.50f,0},.0020f,grey*.55f);
    const Vec3 way[]={{-.10f,-.92f,0},{-.02f,-.20f,0},{.04f,.16f,0},{.52f,.33f,0},{.66f,.90f,0}};
    for(int i=0;i<4;++i)stroke(k.b,f.out,in(way[i].x,way[i].y)+f.out*.0004f,in(way[i+1].x,way[i+1].y)+f.out*.0004f,.0026f,ice);
    const Vec3 me=in(-.055f,-.50f)+f.out*.0007f;
    disc(k.b,me,f.out,.0040f,ice*.45f,18);
    const Vec3 tip=me+f.up*.0032f+f.out*.0002f,l=me-f.up*.0022f-f.right*.0024f+f.out*.0002f,r=me-f.up*.0022f+f.right*.0024f+f.out*.0002f;
    sheet(k.b,1,1,f.out,white,[&](float u,float v){return v>.5f?tip+f.right*(.0004f*u):lerp(l,r,u);});
}

void cluster(const Cab& k) {
    Mesh &c=k.c,&b=k.b;
    CarBody::CityModel& m=k.d.m;
    const float rake=.300f;
    const Vec3 mid=k.at(-.36f,.8165f,.474f);
    const Frame f(mid,X,rotate(Quat::rotX(rake),Y));
    // Housing: a funnel with cut upper corners from the thin hood down to the flat glass.
    auto outline=[&](float u,float a,float hi,float lo){
        Vec3 p=oval(u,a,1,7.f);
        const float t=p.y;
        p.x*=1-.10f*smooth((t+.1f)/1.1f);
        p.y=t>0?t*hi:t*lo;
        return p;
    };
    const float A=.156f,B=.0635f;
    auto funnel=[&](float u,float v){
        const Vec3 in=outline(u,A,B,B);
        const Vec3 out=outline(u,.188f,.108f,.080f);
        const Vec3 p=f(in.x,in.y,.001f);
        Vec3 q(mid.x+out.x,mid.y+out.y,lerpf(.394f,.386f,saturate(.5f+.5f*out.y/.1f)));
        q.y=std::min(q.y,k.g+.9225f);
        return lerp(p,q,v)+Vec3(0,0,.012f*std::sin(PI*v));
    };
    hull(c,88,7,plastic,funnel,false,false,true);
    rod(c,88,6,.0016f,dusk,[&](float t){const Vec3 p=outline(t,A,B,B);return f(p.x,p.y,.0016f);});
    // Glass, and on it three fields: the dial of the revs, the state of the car, the way.
    sheet(b,1,1,f.out,night,[&](float u,float v){return f((2*u-1)*A*.985f,(2*v-1)*B*.97f,-.0010f);});
    m.dial[0]=f(0,.004f,.001f);m.dial[1]=f(0,.004f,.001f);m.readout=f(0,.006f,.001f);
    const float R=.0535f,sweep=2.20f,cy=-.002f;
    const float limit=carSpec(k.d.kind).engine.redlineRpm,top=8000;
    auto turn=[&](float rpm){return -sweep+2*sweep*rpm/top;};
    disc(b,f(0,cy,-.0004f),f.out,R+.0045f,Vec3(.0060f,.0080f,.0115f),64);
    arc(k,f,0,cy,R+.0030f,-sweep,turn(limit),56,.0014f,grey*.8f,.0003f);
    arc(k,f,0,cy,R+.0022f,turn(limit),sweep,10,.0046f,hot,.0003f);
    arc(k,f,0,cy,.0335f,-sweep,sweep,48,.0006f,line,.0003f);
    for(int i=0;i<=40;++i){
        const float a=turn(200.f*i),r0=R-(i%5?.0040f:.0085f);
        const Vec3 dir=f.right*std::sin(a)+f.up*std::cos(a),o=f(0,cy,.0004f);
        stroke(b,f.out,o+dir*r0,o+dir*(R+.001f),i%5?.0007f:.0016f,200.f*i>=limit?hot:i%5?grey:white);
        if(i%5==0)figure(k,f,(R-.0150f)*std::sin(a),cy+(R-.0150f)*std::cos(a),i/5,.135f,200.f*i>=limit?hot:white,.0004f);
    }
    print(k,f,0,cy-.0125f,"KM/H",1.05f,grey,true);
    // Left: how much is asked and pushed. Right: the map. Both stay low, where the rim lets them be seen.
    print(k,f,-.139f,.030f,"DRIVE",1.05f,grey);
    for(int i=0;i<3;++i){
        const float y=.016f-.0165f*i;
        static const char* name[]={"LOAD","BOOST","COOL"};
        print(k,f,-.139f,y,name[i],1.05f,white);
        slab(k,f,-.0945f,y-.0065f,.0445f,.0012f,.0011f,card,.0002f);
    }
    print(k,f,-.139f,-.0370f,"RANGE",1.05f,grey);
    print(k,f,-.087f,-.0370f,"KM",1.05f,grey);
    map(k,f,.1025f,-.0060f,.0395f,.0350f,.0002f);
    print(k,f,.066f,.0360f,"HOME",1.05f,white);
    print(k,f,.123f,.0360f,"KM",1.05f,grey);
    figure(k,f,.114f,.0360f,12,.105f,white);
    print(k,f,.066f,-.0505f,"FUEL",1.05f,grey);
    // The live part.
    auto& live=m.live;
    live.tank=73;
    live.hands.push_back({f(0,cy,.0016f),f.q,CabinLive::Reads::Rpm,0,top,sweep,-sweep,R-.0005f,.0030f,Vec3(1.f,.09f,.03f)});
    live.texts.push_back({f(0,cy+.0035f,.0008f),f.q,CabinLive::Writes::Kmh,.330f,.0148f,white});
    live.texts.push_back({f(0,cy-.0255f,.0008f),f.q,CabinLive::Writes::Gear,.235f,.012f,white});
    live.texts.push_back({f(-.104f,-.0370f,.0008f),f.q,CabinLive::Writes::Range,.115f,.0056f,white});
    live.texts.push_back({f(-.0650f,.0315f,.0008f),f.q,CabinLive::Writes::Clock,.105f,.0052f,grey});
    using L=CabinLive::Reads;
    const struct {L reads;float lo,hi,warn;Vec3 tint;} rows[]={{L::Throttle,0,1,9,ice},{L::Boost,0,1,.92f,ice},{L::Coolant,40,130,115,leaf}};
    for(int i=0;i<3;++i){
        CabinLive::Bar bar;
        const float y=.016f-.0165f*i-.0065f;
        bar.from=f(-.1375f,y,.0008f);bar.to=f(-.0515f,y,.0008f);bar.rot=f.q;
        bar.reads=rows[i].reads;bar.lo=rows[i].lo;bar.hi=rows[i].hi;bar.warnAt=rows[i].warn;
        bar.count=22;bar.size={.0016f,.0012f,.0004f};bar.tint=rows[i].tint;bar.off=card;
        live.bars.push_back(bar);
    }
    CabinLive::Bar fuel;
    fuel.from=f(.088f,-.0505f,.0008f);fuel.to=f(.139f,-.0505f,.0008f);fuel.rot=f.q;
    fuel.reads=L::Fuel;fuel.lo=0;fuel.hi=1;fuel.count=12;fuel.size={.0018f,.0018f,.0004f};fuel.tint=white*.75f;fuel.off=card;
    live.bars.push_back(fuel);
    const CabinLive::Tells tells[]={CabinLive::Tells::Lights,CabinLive::Tells::Traction,CabinLive::Tells::Abs,CabinLive::Tells::Brake};
    for(int i=0;i<4;++i)live.lamps.push_back({f(-.030f+.020f*i,-.0540f,.0008f),f.q,tells[i],.135f});
    // A pointer of the outer ring only: the middle belongs to the figures.
    patch(m.needle,1,3,-Z,Vec3(1),[](float u,float v){
        return Vec3((2*u-1)*lerpf(.62f,.30f,v),lerpf(.635f,1.045f,v),0);
    });
}

void screens(const Cab& k) {
    Mesh &c=k.c,&b=k.b;
    auto up=[&](Vec3 p){return p+Y*k.g;};
    // The upper one lies flush in the black panel.
    const Vec3 o=up(middle(.006f,.7715f));
    const Frame f(o,X-Z*.12f,Y+Z*.50f);
    slab(k,f,0,0,.1420f,.0660f,.0040f,Vec3(.0032f,.0038f,.0050f),.0008f);
    sheet(b,1,1,f.out,night,[&](float u,float v){return f(.1320f*(2*u-1),.0575f*(2*v-1),.0010f);});
    rod(c,64,5,.0007f,dusk,[&](float t){const Vec3 p=oval(t,.1432f,.0672f,14.f);return f(p.x,p.y,.0006f);});
    // Rail of the pages, the map, what is playing, how the car stands.
    slab(k,f,-.1215f,0,.0095f,.0565f,.0010f,card,.0012f);
    for(int i=0;i<6;++i){
        const float y=.043f-.0172f*i;
        const Vec3 col=i==1?white:grey;
        if(i==1)slab(k,f,-.1215f,y,.0088f,.0072f,.0015f,ice*.35f,.0014f);
        if(i==0)for(int j=0;j<9;++j)slab(k,f,-.1251f+.0036f*(j%3),y-.0036f+.0036f*(j/3),.0011f,.0011f,.0003f,col,.0016f);
        if(i==1){trace(k,f,3,.0010f,col,.0018f,[&](float t){return Vec3(-.1250f+.0070f*t,y+.0030f*(t<.4f?-1.f:1.f)*(1-t*.3f),0);});}
        if(i==2)for(float s:{0.f,1.f}){disc(b,f(-.1240f+.0050f*s,y-.0028f+.0012f*s,.0017f),f.out,.0014f,col,10);stroke(b,f.out,f(-.1229f+.0050f*s,y-.0028f+.0012f*s,.0017f),f(-.1229f+.0050f*s,y+.0032f+.0012f*s,.0017f),.0008f,col);}
        if(i==3){arc(k,f,-.1215f,y,.0036f,-2.2f,2.2f,14,.0010f,col,.0016f);stroke(b,f.out,f(-.1215f,y,.0016f),f(-.1192f,y+.0022f,.0016f),.0009f,col);}
        if(i==4){slab(k,f,-.1215f,y,.0040f,.0024f,.0009f,col,.0016f);slab(k,f,-.1215f,y,.0030f,.0014f,.0006f,card,.0020f);}
        if(i==5){arc(k,f,-.1215f,y,.0026f,0,TWO_PI,14,.0010f,col,.0016f);for(int j=0;j<6;++j){const float a=j*PI/3;stroke(b,f.out,f(-.1215f+.0034f*std::sin(a),y+.0034f*std::cos(a),.0016f),f(-.1215f+.0046f*std::sin(a),y+.0046f*std::cos(a),.0016f),.0012f,col);}}
    }
    map(k,f,-.0500f,-.0045f,.0570f,.0465f,.0012f);
    slab(k,f,-.0720f,.0300f,.0320f,.0085f,.0020f,Vec3(.006f,.0085f,.013f),.0020f);
    trace(k,f,2,.0016f,white,.0026f,[&](float t){return Vec3(-.0990f+.0060f*t,.0270f+.0060f*(t>.4f?1.f:0.f),0);});
    figure(k,f,-.0800f,.0300f,250,.125f,white,.0026f);
    print(k,f,-.0660f,.0290f,"M",1.1f,grey,false,.0026f);
    print(k,f,-.1050f,.0500f,"NAVIGATION",1.05f,white,false,.0014f);
    slab(k,f,.0720f,.0215f,.0560f,.0205f,.0025f,card,.0012f);
    print(k,f,.0390f,.0335f,"MEDIA",1.05f,grey,false,.0018f);
    // Cover of the record: rings of colour, no one's picture.
    slab(k,f,.0265f,.0200f,.0095f,.0150f,.0012f,Vec3(.09f,.028f,.012f),.0016f);
    for(int i=0;i<4;++i)arc(k,f,.0265f,.0200f-.0030f,.0025f+.0020f*i,-1.5f,1.5f,14,.0011f,i%2?Vec3(.50f,.16f,.04f):Vec3(.75f,.40f,.12f),.0021f);
    print(k,f,.0390f,.0230f,"NIGHT DRIVE",1.05f,white,false,.0018f);
    slab(k,f,.0810f,.0120f,.0420f,.0006f,.0005f,line,.0016f);
    slab(k,f,.0610f,.0120f,.0220f,.0006f,.0005f,white,.0020f);
    disc(b,f(.0830f,.0120f,.0022f),f.out,.0015f,white,12);
    slab(k,f,.0720f,-.0265f,.0560f,.0250f,.0025f,card,.0012f);
    print(k,f,.0200f,-.0055f,"COOLANT",1.05f,grey,false,.0018f);
    print(k,f,.0780f,-.0055f,"OUTPUT",1.05f,grey,false,.0018f);
    stroke(b,f.out,f(.0720f,-.0060f,.0016f),f(.0720f,-.0470f,.0016f),.0005f,line);
    print(k,f,.0560f,-.0225f,"C",1.2f,grey,false,.0018f);
    auto& live=k.d.m.live;
    live.texts.push_back({f(.0370f,-.0215f,.0022f),f.q,CabinLive::Writes::Coolant,.230f,.0102f,white});
    CabinLive::Bar hp;
    hp.from=f(.0790f,-.0245f,.0022f);hp.to=f(.1220f,-.0245f,.0022f);hp.rot=f.q;hp.reads=CabinLive::Reads::Horsepower;
    hp.lo=0;hp.hi=carSpec(k.d.kind).engine.boostMax>0?320.f:260.f;hp.count=14;hp.size={.0012f,.0060f,.0004f};hp.tint=ice;hp.off=line*.5f;
    live.bars.push_back(hp);
    CabinLive::Bar revs=hp;
    revs.from=f(.0210f,-.0420f,.0022f);revs.to=f(.1220f,-.0420f,.0022f);revs.reads=CabinLive::Reads::Rpm;
    revs.hi=7500;revs.warnAt=6300;revs.count=34;revs.size={.0011f,.0022f,.0004f};revs.tint=white*.7f;
    live.bars.push_back(revs);
    live.texts.push_back({f(.1130f,.0505f,.0018f),f.q,CabinLive::Writes::Clock,.125f,.0062f,white});
}

// ---- the console ------------------------------------------------------------------------
// Its back runs from the lower screen down to the selector and on under the arm rest.
const float spineY[][2]={{-.44f,.500f},{-.06f,.5535f},{.06f,.5565f},{.130f,.5610f},{.190f,.5760f},{.222f,.5960f},{.335f,.6930f}};
const float spineX[][2]={{-.44f,.106f},{.02f,.112f},{.14f,.122f},{.25f,.129f},{.335f,.133f}};
Vec3 ridge(float x,float z) {return {x,curve(spineY,z),z};}

void console(const Cab& k) {
    Mesh &c=k.c,&b=k.b;
    auto up=[&](Vec3 p){return p+Y*k.g;};
    const float za=-.070f,zb=.3355f;
    auto z=[&](float v){return lerpf(za,zb,v);};
    // Black glass from the lower screen to the arm rest, with a metal edge all along.
    // The two cups are real holes: the glass leaves a window for each, a collar closes it.
    const float cupX=.0560f,cupR=.0365f,cell=.0405f,cupZ[2]={.1180f,.0340f};
    auto top=[&](float a,float b,float z0,float z1,int nu,int nv){
        // a and b: metres from the middle; beyond the glass they stop at its edge.
        sheet(c,nu,nv,Y,piano,[&](float u,float v){
            const float q=lerpf(z0,z1,v),w=curve(spineX,q)-.013f;
            return up(ridge(lerpf(clampf(a,-w,w),clampf(b,-w,w),u),q));
        });
    };
    top(-1,cupX-cell,za,zb,6,44);
    top(cupX+cell,1,za,zb,2,44);
    top(cupX-cell,cupX+cell,za,cupZ[1]-cell,4,4);
    top(cupX-cell,cupX+cell,cupZ[1]+cell,cupZ[0]-cell,4,1);
    top(cupX-cell,cupX+cell,cupZ[0]+cell,zb,4,20);
    for(float q:cupZ){
        sheet(c,48,2,Y,piano,[&](float u,float v){
            const float t=TWO_PI*u,a=std::cos(t),b=std::sin(t);
            const Vec3 round(a*cupR,0,b*cupR),square=round*(cell/cupR/std::max(std::fabs(a),std::fabs(b)));
            const Vec3 p=lerp(round,square,v);
            return up(ridge(cupX+p.x,q+p.z));
        });
        hull(c,40,3,web,[&](float u,float v){
            const float t=TWO_PI*u,rr=cupR-.0035f*v;
            const Vec3 p=ridge(cupX+rr*std::cos(t),q+rr*std::sin(t));
            return up(p)-Y*(.0580f*v);
        },false,false,true);
        disc(c,k.at(cupX,curve(spineY,q)-.0560f,q),Y,cupR,dark,36);
    }
    for(float s:{-1.f,1.f}) {
        auto edge=[&](float t,float in,float h){const float q=z(t);return up(ridge(s*(curve(spineX,q)-in),q))+Y*h;};
        rod(k.shine,44,6,.0020f,steel,[&](float t){return edge(t,.0125f,.0006f);});
        // Padded shoulder for the knee, and the flank down to the carpet.
        sheet(c,44,6,X*s+Y,hide,[&](float u,float v){
            const float a=HALF_PI*v;
            return edge(u,.0115f,0)+Vec3(s*.0160f*std::sin(a),.0040f*std::sin(PI*v)-.0170f*(1-std::cos(a)),0);
        });
        auto flank=[&](float u,float v){
            const float q=lerpf(-.445f,.800f,u),f=std::min(q,zb);
            const float h=curve(spineY,f)-.0165f-.02f*saturate((q-zb)*4);
            return k.at(s*(curve(spineX,f)+.0045f+.012f*v*v),lerpf(h,.225f,v),q);
        };
        sheet(c,40,14,X*s,hide,[&](float u,float v){return flank(u,v)-X*(s*.0030f*std::exp(-sq((v-.34f)/.012f)));});
        stitches(c,120,X*s,[&](float t){return flank(lerpf(.02f,.60f,t),.30f)+X*(s*.0008f);},.0012f);
    }
    // Screen for the climate, flush in the slope, with a hard edge to rest the hand on.
    const float zs=.2790f;
    const Vec3 lowEnd=ridge(0,.226f),highEnd=ridge(0,.332f);
    const Frame f(up(lerp(lowEnd,highEnd,.5f))+Vec3(0,.0010f,-.0010f),X,highEnd-lowEnd);
    (void)zs;
    slab(k,f,0,0,.1060f,.0660f,.0050f,Vec3(.0032f,.0038f,.0050f),.0020f);
    rod(c,64,5,.0008f,dusk,[&](float t){const Vec3 p=oval(t,.1072f,.0672f,14.f);return f(p.x,p.y,.0019f);});
    const Vec3 warm(.80f,.16f,.05f);
    for(float s:{-1.f,1.f}){
        const float x=s*.0700f;
        slab(k,f,x,.0130f,.0300f,.0400f,.0030f,card,.0024f);
        figure(k,f,x-.0020f,.0240f,s<0?21:22,.360f,white,.0030f);
        disc(b,f(x+.0170f,.0310f,.0030f),f.out,.0016f,white,10);
        // Red above, blue below, and where the wish stands.
        for(int i=0;i<16;++i)slab(k,f,x-.0220f+.0029f*i,.0020f,.0010f,.0018f,.0006f,lerp(ice,warm,i/15.f)*(i==(s<0?7:8)?1.f:.35f),.0030f);
        // The seat, and how much of its heat is on.
        trace(k,f,2,.0016f,s<0?warm:grey,.0030f,[&](float t){return Vec3(x-.0050f+.0085f*(t>.4f)+(t<.1f?-.0030f:0),-.0120f-.0085f*std::min(1.f,t*2)+(t>.6f?.0008f:0),0);});
        for(int i=0;i<3;++i)slab(k,f,x+.0080f,-.0190f+.0036f*i,.0035f,.0009f,.0005f,s<0&&i<2?warm:line,.0030f);
    }
    slab(k,f,0,.0130f,.0340f,.0400f,.0030f,Vec3(.0075f,.010f,.015f),.0024f);
    print(k,f,0,.0400f,"AUTO",1.35f,white,true,.0030f);
    arc(k,f,0,.0150f,.0150f,-2.2f,2.2f,34,.0012f,line,.0030f);
    arc(k,f,0,.0150f,.0150f,-2.2f,.5f,24,.0022f,ice,.0032f);
    for(int i=0;i<3;++i)sheet(b,6,2,f.out,white,[&](float u,float v){
        const float a=TWO_PI*i/3+1.05f*v+.55f*u,r=.0022f+.0068f*u;
        return f(r*std::sin(a),.0150f+r*std::cos(a),.0034f);
    });
    print(k,f,0,-.0125f,"SYNC",1.05f,grey,true,.0030f);
    for(int i=0;i<6;++i){
        const float x=-.0850f+.0340f*i;
        slab(k,f,x,-.0465f,.0150f,.0110f,.0022f,card,.0024f);
        static const char* say[]={"A/C","MAX","REAR","FRONT","AIR","OFF"};
        const char* t=i==1?"DEF":say[i];
        print(k,f,x,-.0430f,t,i==3?1.05f:1.15f,i==0?white:grey,true,.0030f);
        slab(k,f,x,-.0535f,.0060f,.0007f,.0005f,i==0?ice:line,.0030f);
    }
    // Keys on the flat: start, parking brake, drive mode; the wheel for the sound.
    auto flatAt=[&](float x,float q){return Frame(up(ridge(x,q)),X,ridge(0,q+.004f)-ridge(0,q-.004f));};
    {
        const Frame s=flatAt(-.0800f,.1500f);
        sweepArc(s(0,0,.0010f),s.out,s.right,s.up,.0168f,0,TWO_PI,40,.0022f,.0016f,steel,k.shine);
        hull(c,36,3,piano,[&](float u,float v){const float r=.0155f-(v>.9f?.0022f:0);return s(r*std::cos(TWO_PI*u),r*std::sin(TWO_PI*u),v>.9f?.0044f:.0036f*v*1.5f);},false,true);
        arc(k,s,0,.0012f,.0070f,.62f,TWO_PI-.62f,24,.0014f,hot,.0050f);
        stroke(b,s.out,s(0,.0030f,.0050f),s(0,.0095f,.0050f),.0014f,hot);
        const Frame p=flatAt(-.0370f,.1500f);
        plate(c,p(0,0,.0042f),p.q,.0165f,.0130f,.0030f,.0060f,piano);
        stroke(c,p.out,p(-.0100f,-.0070f,.0046f),p(.0100f,-.0070f,.0046f),.0014f,alloy);
        arc(k,p,0,.0020f,.0052f,0,TWO_PI,22,.0011f,hot,.0050f);
        print(k,p,0,.0020f,"P",1.15f,hot,true,.0050f);
        const Frame v=flatAt(.0720f,-.0360f);
        hull(c,40,5,alloy,[&](float u,float t){
            const int j=int(t*5+.5f);
            const float r=j<4?.0205f+(j==0?.0f:.0f)-(int(u*40+.5f)%2)*.0007f:.0190f;
            static const float h[]={0,.003f,.009f,.0145f,.0160f,.0160f};
            return v((j==5?.0165f:r)*std::cos(TWO_PI*u),(j==5?.0165f:r)*std::sin(TWO_PI*u),h[j]);
        },false,true);
        disc(c,v(0,0,.0164f),v.out,.0150f,piano,36);
        stroke(b,v.out,v(0,.0085f,.0168f),v(0,.0130f,.0168f),.0012f,white);
        sweepArc(v(0,0,.0006f),v.out,v.right,v.up,.0232f,0,TWO_PI,44,.0014f,.0014f,dusk,c);
    }
    // Two cups under the passenger's hand.
    for(int i=0;i<2;++i){
        const Frame p=flatAt(.0560f,.1180f-.0840f*i);
        const float r=.0365f;
        sweepArc(p(0,0,.0006f),p.out,p.right,p.up,r+.0012f,0,TWO_PI,52,.0022f,.0018f,steel,k.shine);
        sweepArc(p(0,0,.0002f),p.out,p.right,p.up,r-.0030f,0,TWO_PI,52,.0016f,.0024f,plastic,c);
        for(int j=0;j<4;++j){
            const float a=(j+.5f)*HALF_PI;
            pad(c,p((r-.0060f)*std::cos(a),(r-.0060f)*std::sin(a),.0006f),{.0050f,.0050f,.0012f},.0010f,plastic,p.q*Quat::rotZ(a));
        }
    }
    // Arm rest: two padded lids that part in the middle over the box.
    for(float s:{-1.f,1.f}){
        auto lid=[&](float u,float v){
            const float q=lerpf(-.4350f,-.0800f,v),end=std::min(1.f,8*std::min(v,1-v)+.02f);
            const Vec3 o=oval(u,.0535f,.0265f,3.4f);
            const float shrink=.90f+.10f*std::sqrt(end);
            const float nose=.012f*smooth((v-.86f)/.14f);
            return k.at(s*.0560f+o.x*shrink,.6000f-nose+o.y*(end>=1?1.f:std::sqrt(1-sq(1-end))),q);
        };
        hull(c,26,24,cognac,lid);
        stitches(c,64,Y,[&](float t){return k.at(s*.0560f-s*.0405f,.6262f,lerpf(-.405f,-.115f,t));},.0013f);
        stitches(c,64,Y,[&](float t){return k.at(s*.0560f+s*.0405f,.6262f,lerpf(-.405f,-.115f,t));},.0013f);
    }
    pad(c,k.at(0,.545f,-.2600f),{.1080f,.0400f,.1800f},.012f,hide);
    pad(c,k.at(0,.5760f,-.0790f),{.016f,.0050f,.006f},.003f,alloy);
    // Back of the box: air for the rear, their own small screen, the wall below.
    {
        const float zr=-.4430f;
        sheet(c,16,16,-Z,plastic,[&](float u,float v){return k.at(.1165f*(2*u-1),lerpf(.225f,.583f,v),zr-.030f+.034f*v);});
        const Frame r(k.at(0,.4900f,-.4555f),X*-1.f,Vec3(0,1,.095f));
        plate(c,r(0,0,.0040f),r.q,.1020f,.0700f,.010f,.0060f,piano);
        rod(c,60,5,.0011f,alloy,[&](float t){const Vec3 p=oval(t,.1025f,.0705f,9.f);return r(p.x,p.y,.0036f);});
        for(float s:{-1.f,1.f}){
            plate(c,r(s*.0490f,.0360f,.0046f),r.q,.0430f,.0240f,.004f,.002f,pit);
            for(int j=-2;j<=2;++j)addBox(c,r(s*.0490f,.0360f+.0090f*j,.0065f),{.0405f,.0012f,.0032f},r.q*Quat::rotX(.35f),j?plastic:dusk);
        }
        slab(k,r,0,-.0240f,.0700f,.0240f,.003f,night,.0046f);
        for(float s:{-1.f,1.f})figure(k,Frame(r(s*.0400f,-.0200f,0),X*-1.f,Vec3(0,1,.095f)),0,0,22,.30f,white,.0052f);
        arc(k,r,0,-.0230f,.0110f,-2.2f,2.2f,26,.0016f,ice,.0052f);
        print(k,r,0,-.0200f,"AUTO",1.05f,grey,true,.0052f);
    }
    // The selector: a broad low hook of leather on a metal neck, leaning to the driver.
    const float zl=.0550f,xl=-.0440f;
    {
        const Frame p=flatAt(xl,zl);
        plate(c,p(0,0,.0010f),p.q,.0330f,.0620f,.0100f,.0014f,plastic);
        rod(c,60,6,.0014f,alloy,[&](float t){const Vec3 q=oval(t,.0336f,.0626f,7.f);return p(q.x,q.y,.0012f);});
        static const char* gates[]={"R","N","D","S"};
        for(int i=0;i<4;++i)print(k,p,.0262f,.0300f-.0140f*i,gates[i],1.35f,i==2?white:grey,true,.0016f);
    }
    auto& live=k.d.m.live;
    Mesh& l=k.d.m.lever;
    live.leverAt=up(ridge(xl-.0060f,zl));
    live.leverSlot[0]=Vec3(0,.0012f,.0190f);live.leverSlot[1]=Vec3(0,.0006f,.0100f);
    for(int i=2;i<12;++i)live.leverSlot[i]=Vec3();
    hull(l,24,8,alloy,[&](float u,float v){
        const Vec3 o=oval(u,.0125f+.0040f*v,.0185f-.0020f*v,3.f);
        return Vec3(o.x,-.004f+.0420f*v,o.y-.0080f*v);
    });
    // Its grip is a plan of a wide drop, thin at the back where the palm lies.
    hull(l,44,22,hide,[&](float u,float v){
        const float q=2*v-1,e=std::sqrt(std::max(0.f,1-std::pow(std::fabs(q),3.2f)));
        const Vec3 o=oval(u,(.0235f+.0045f*smooth(.5f-.5f*q))*(.35f+.65f*e),(.0120f+.0030f*q)*e+.0004f,2.5f);
        return Vec3(o.x-.0010f,.0455f+o.y+.0065f*q-.0030f*q*q,-.0085f+.0455f*q);
    });
    rod(l,40,7,.0016f,alloy,[&](float t){
        const float a=PI*(t-.5f)*1.62f+HALF_PI;
        return Vec3(-.0010f+.0275f*std::cos(a)*1.02f,.0470f+.0060f*std::sin(a),-.0085f+.0452f*std::sin(a));
    });
    stitches(l,20,Y,[&](float t){const float q=lerpf(-.8f,.7f,t);return Vec3(-.0010f,.0455f+.0127f+.0030f*q+.0065f*q-.0030f*q*q,-.0085f+.0455f*q);},.0012f);
    pad(l,{-.0275f,.0440f,.0060f},{.0035f,.0050f,.0110f},.003f,alloy);
}

// ---- the wheel --------------------------------------------------------------------------
// In its own frame: +X to the driver's left, +Y up, +Z to him.
void wheel(const Cab& k) {
    Mesh& w=k.d.m.steering;
    const float R=k.d.cab.wheelRadius-.0044f,flatAtY=-.1440f;
    auto spine=[&](float a){
        Vec3 p(R*std::sin(a),R*std::cos(a),0);
        // The lower chord: level, with short arcs into the sides.
        const float over=flatAtY-p.y;
        if(over>-.022f)p.y=over>.022f?flatAtY:flatAtY-over+sq(over+.022f)/.088f;
        return p;
    };
    auto rim=[&](float a,float t,float lift=0) {
        const Vec3 p=spine(a),dir=normalizeSafe(spine(a+.01f)-spine(a-.01f),X);
        const Vec3 out(-dir.y,dir.x,0);
        const float y=std::cos(a),side=std::fabs(std::sin(a));
        const float thumb=std::exp(-sq((y-.44f)*6.f))*side;
        const float r=.0137f+.0010f*side+lift;
        return p+out*((r-.0004f)*std::cos(t)-.0035f*thumb*saturate(-std::cos(t)))+Z*((r+.0022f+.0024f*thumb)*std::sin(t));
    };
    // Smooth leather above and below, perforated where the hands lie, welts between.
    const float cuts[]={-.72f,.72f,2.02f,TWO_PI-2.02f,TWO_PI-.72f};
    for(int i=0;i<4;++i){
        const float a0=cuts[i],a1=cuts[i+1];
        const bool grip=i==1||i==3;
        hull(w,18,grip?26:i==2?36:30,grip?punched:hide,[&](float u,float v){return rim(lerpf(a0,a1,v),TWO_PI*u);},false,false);
        sweepArc(spine(a1),normalizeSafe(spine(a1+.01f)-spine(a1-.01f),X),Z,normalizeSafe(spine(a1),Y),.0148f,0,TWO_PI,22,.0009f,.0010f,plastic,w);
    }
    // Cross stitches along the inner side.
    for(int i=0;i<150;++i){
        const float a=TWO_PI*i/150,t=PI*.80f;
        if(std::fabs(std::fabs(std::sin(a))-1)<.030f)continue;
        const Vec3 n=normalizeSafe(rim(a,t)-spine(a),Z);
        stroke(w,n,rim(a,t-.15f)+n*.0007f,rim(a+.030f,t+.15f)+n*.0007f,.0011f,thread);
    }
    // The hub: a hexagon, wider than high, in a crisp bevel.
    auto hexagon=[&](float u,float s,float grow=0){
        static const Vec3 q[]={{.0480f,.0430f,0},{.0735f,.0060f,0},{.0420f,-.0560f,0},{-.0420f,-.0560f,0},{-.0735f,.0060f,0},{-.0480f,.0430f,0}};
        const float t=u*6;
        const int i=int(t)%6;
        const float e=t-int(t);
        // Corners rounded by a short quadratic turn.
        const Vec3 a=q[i],b=q[(i+1)%6],before=q[(i+5)%6],after=q[(i+2)%6];
        const float r=.16f;
        Vec3 p=lerp(a,b,e);
        if(e<r){const float h=.5f+.5f*e/r;const Vec3 l=lerp(before,a,1-r),m2=lerp(a,b,r);p=lerp(lerp(l,a,h),lerp(a,m2,h),h);}
        else if(e>1-r){const float h=.5f*(e-1+r)/r;const Vec3 l=lerp(a,b,1-r),m2=lerp(b,after,r);p=lerp(lerp(l,b,h),lerp(b,m2,h),h);}
        return p*s+normalizeSafe(p,Y)*grow;
    };
    hull(w,72,9,hide,[&](float u,float v){
        static const float s[]={.90f,1.02f,1.03f,1.025f,1.0f,.975f,.955f,.80f,.42f,.12f};
        static const float h[]={-.030f,-.012f,.000f,.0085f,.0150f,.0180f,.0186f,.0215f,.0245f,.0250f};
        const int j=int(v*9+.5f);
        return hexagon(u,s[j])+Vec3(0,-.002f,h[j]+.004f);
    });
    rod(w,72,6,.0011f,dusk,[&](float t){return hexagon(t,.955f)+Vec3(0,-.002f,.0230f);});
    // No one's sign: one hexagon inside another.
    for(int j=0;j<2;++j)rod(w,48,6,j?.0009f:.0016f,j?dusk:alloy,[&](float t){
        const float a=TWO_PI*(std::floor(t*6)+0)/6,b2=a+PI/3,e=t*6-std::floor(t*6),r=j?.0075f:.0150f;
        const Vec3 p=lerp(Vec3(std::sin(a),std::cos(a),0),Vec3(std::sin(b2),std::cos(b2),0),t>=1?1.f:e)*r;
        return p+Vec3(0,.0010f,.0296f);
    });
    for(float s:{-1.f,1.f}){
        // Cross spokes: a black glass field with keys, held by a metal wing that dives under the rim.
        auto wing=[&](float u,float v,float o=0){
            const float x=lerpf(.058f,.1705f,u),mid=.0100f-.020f*sq(u),half=lerpf(.0315f,.0165f,smooth(u))+o;
            return Vec3(s*x,mid+half*(2*v-1),.0135f-.0100f*u*u+.0030f*std::sin(PI*v));
        };
        sheet(w,18,10,Z,piano,[&](float u,float v){return wing(u,v);});
        sheet(w,18,10,-Z,plastic,[&](float u,float v){return wing(u,v)-Z*(.0190f*std::sin(PI*v)+.002f);});
        for(float e:{0.f,1.f})rod(w,18,7,.0021f,alloy,[&](float t){return wing(t,e,.0006f);});
        const float x0=s*.0985f;
        pad(w,{x0,.0085f,.0140f},{.0060f,.0110f,.0060f},.0040f,alloy);
        for(int i=-3;i<=3;++i)addBox(w,{x0,.0085f+.0026f*i,.0199f-.0004f*i*i*.4f},{.0048f,.0005f,.0006f},flat,plastic);
        for(int i=0;i<2;++i)for(float t:{-1.f,1.f}){
            const Vec3 p(x0+s*(i?.0230f:-.0200f),.0085f+t*.0085f-(i?.003f:0),.0140f-(i?.0022f:0));
            pad(w,p,{.0095f,.0062f,.0026f},.0020f,plastic);
            if(i==0&&t>0){addBox(w,p+Z*.0028f,{.0028f,.0006f,.0004f},flat,thread);addBox(w,p+Z*.0028f,{.0006f,.0028f,.0004f},flat,thread);}
            else if(i==0)addBox(w,p+Z*.0028f,{.0028f,.0006f,.0004f},flat,thread);
            else for(int j=0;j<2;++j)addBox(w,p+Vec3(.0015f*(2*j-1),0,.0028f),{.0006f,.0022f-.0008f*j,.0004f},Quat::rotZ(.5f*t),thread);
        }
        // Red key of the sport mode on the right, the assistant's on the left.
        disc(w,{s*.1430f,-.0060f,.0098f},Z,.0062f,s<0?signal:plastic,22);
        sweepArc({s*.1430f,-.0060f,.0094f},Z,X,Y,.0066f,0,TWO_PI,24,.0010f,.0008f,alloy,w);
        // Two lower spokes that end in the flat of the rim.
        auto leg=[&](float u,float v,float o=0){
            const float y=lerpf(-.0500f,-.1400f,u),x=lerpf(.0270f,.0330f,u)+(.0085f-.0015f*u+o)*(2*v-1);
            return Vec3(s*x,y,.0125f-.0130f*u+.0035f*std::sin(PI*v));
        };
        sheet(w,12,7,Z,alloy,[&](float u,float v){return leg(u,v);});
        sheet(w,12,7,-Z,plastic,[&](float u,float v){return leg(u,v)-Z*(.014f*std::sin(PI*v)+.001f);});
        // Paddle of cast metal behind the spoke, taller than the hub.
        auto paddle=[&](float u,float v,float o){
            const float h=2*v-1;
            const float in=.0860f+.0060f*h*h,out=.1290f-.0190f*sq(h+.15f)-.003f*h;
            return Vec3(s*lerpf(in,out,u),.0130f+.0430f*h,-.0340f-.0040f*sq(2*u-1)+o);
        };
        sheet(w,6,14,Z,dusk,[&](float u,float v){return paddle(u,v,.0020f);});
        sheet(w,6,14,-Z,dusk,[&](float u,float v){return paddle(u,v,-.0025f);});
        for(float e:{0.f,1.f}){
            sheet(w,1,14,X*(s*(2*e-1)),dusk,[&](float u,float v){return paddle(e,v,.0020f-.0045f*u);});
            sheet(w,6,1,Y*(2*e-1),dusk,[&](float u,float v){return paddle(u,e,.0020f-.0045f*v);});
        }
        pad(w,{s*.0780f,.0060f,-.0350f},{.0260f,.0130f,.0050f},.004f,plastic);
        addBox(w,paddle(.62f,.80f,.0024f),{.0042f,.0007f,.0004f},flat,pit);
        if(s<0)addBox(w,paddle(.62f,.80f,.0024f),{.0007f,.0042f,.0004f},flat,pit);
    }
    pad(w,{0,-.1405f,.0030f},{.0230f,.0085f,.0150f},.005f,alloy);
    addBox(w,{0,-.1405f,.0182f},{.0150f,.0010f,.0005f},flat,signal);
    hull(w,36,2,plastic,[&](float u,float v){return oval(u,.0500f,.0440f,2.4f)+Vec3(0,-.004f,lerpf(-.0560f,-.0150f,v));},true,false);
}

void column(const Cab& k) {
    Mesh& c=k.c;
    const auto& cab=k.d.cab;
    const Vec3 fore=rotate(cab.wheelRot,-Z),up=rotate(cab.wheelRot,Y);
    auto p=[&](float x,float y,float s){return cab.wheelHub+X*x+up*y+fore*s;};
    hull(c,40,7,plastic,[&](float u,float v){
        static const float a[]={.046f,.053f,.055f,.056f,.057f,.058f,.060f,.062f},h[]={.036f,.041f,.043f,.044f,.045f,.047f,.050f,.052f};
        const int j=int(v*7+.5f);
        const Vec3 o=oval(u,a[j],h[j],3.f);
        return p(o.x,o.y-.008f,j==0?.0600f:lerpf(.0635f,.2600f,(j-1)/6.f));
    },true,false);
    rod(c,30,5,.0009f,pit,[&](float t){const Vec3 o=oval(t,.0565f,.0445f,3.f);return p(o.x,std::max(o.y,-.004f)-.008f,.130f);});
    for(float s:{-1.f,1.f}){
        // Stalks: flat, thicker at the end, with a ring to turn.
        hull(c,16,14,plastic,[&](float u,float v){
            const Vec3 o=oval(u,.0075f+.0035f*smooth((v-.45f)*3),.0052f+.0030f*smooth((v-.45f)*3),2.6f);
            const float e=v>.95f?.75f:1.f;
            return p(s*lerpf(.045f,.1640f,v),o.x*e+.012f+.016f*v,.0790f+o.y*e-.012f*v);
        });
        for(int i=0;i<2;++i)hull(c,16,1,i?alloy:dusk,[&](float u,float v){
            const Vec3 o=oval(u,.0116f,.0087f,2.6f);
            const float t=(i?.900f:.640f)+(i?.020f:.012f)*v;
            return p(s*lerpf(.045f,.1640f,t),o.x+.012f+.016f*t,.0790f+o.y-.012f*t);
        },true,true);
    }
}

// ---- seats ------------------------------------------------------------------------------
// Honeycomb: a pillow for every cell of a hexagonal net laid over `on(a,b)`, metres along and
// up the panel; the net is cut at b0..b1 and at half(b) to each side. The thread lies in the seams.
template<class On,class Half> void honeycomb(Mesh& m,float b0,float b1,float wide,float puff,int dashes,int rings,Vec3 outside,On on,Half half) {
    const float side=wide/std::sqrt(3.f),step=1.5f*side;
    auto pin=[&](float a,float b){b=clampf(b,b0,b1);const float h=half(b);return Vec3(clampf(a,-h,h),b,0);};
    auto point=[&](Vec3 p){return on(p.x,p.y);};
    auto normal=[&](Vec3 p){
        const float e=.004f;
        const Vec3 n=cross(on(p.x+e,p.y)-on(p.x-e,p.y),on(p.x,p.y+e)-on(p.x,p.y-e));
        return normalizeSafe(dot(n,outside)<0?n*-1.f:n,outside);
    };
    const int rows=int((b1-b0)/step)+2;
    for(int j=-1;j<=rows;++j)for(int i=-9;i<=9;++i){
        const float ca=(i+(j&1?.5f:0.f))*wide,cb=.5f*(b0+b1)+(j-.5f*rows)*step;
        if(cb<b0-side||cb>b1+side||std::fabs(ca)>half(clampf(cb,b0,b1))+.6f*wide)continue;
        const uint32_t base=uint32_t(m.verts.size());
        static const float near3[]={0,.52f,.84f,1},far2[]={0,.70f,1},high3[]={1.f,.90f,.50f,0},high2[]={1.f,.78f,0};
        const float *ring=rings==3?near3:far2,*rise=rings==3?high3:high2;
        auto put=[&](float a,float b,float h){
            const Vec3 p=pin(a,b);
            // Flat again at the border, where the panel is sewn to its neighbour.
            const float rim=std::min(half(p.y)-std::fabs(p.x),std::min(p.y-b0,b1-p.y));
            SimpleVertex v{};
            v.pos=point(p)+normal(p)*(puff*h*smooth(rim/.012f));v.col=comb;m.verts.push_back(v);
        };
        put(ca,cb,1);
        auto corner=[&](int n,float s){
            // Twelve points round: corners and the middles between them; a corner points up.
            const float a=(n/2)*PI/3,c=(n/2+1)*PI/3;
            Vec3 p(std::sin(a),std::cos(a),0),q(std::sin(c),std::cos(c),0);
            return (n%2?(p+q)*.5f:p)*(side*s);
        };
        for(int r=1;r<=rings;++r)for(int n=0;n<12;++n){const Vec3 q=corner(n,ring[r]);put(ca+q.x,cb+q.y,rise[r]);}
        auto id=[&](int r,int n){return base+1+(r-1)*12+n%12;};
        for(int n=0;n<12;++n){
            emitTri(m,base,id(1,n),id(1,n+1),outside);
            for(int r=1;r<rings;++r){
                emitTri(m,id(r,n),id(r,n+1),id(r+1,n),outside);
                emitTri(m,id(r,n+1),id(r+1,n+1),id(r+1,n),outside);
            }
        }
        for(int e=0;e<3;++e){
            const Vec3 p=corner(2*e,1),q=corner(2*e+2,1);
            for(int t=0;t<dashes;++t){
                const Vec3 a=lerp(p,q,(t+.18f)/dashes)+Vec3(ca,cb,0),b=lerp(p,q,(t+.80f)/dashes)+Vec3(ca,cb,0);
                bool inside=true;
                for(Vec3 x:{a,b})inside&=x.y>b0+.004f&&x.y<b1-.004f&&std::fabs(x.x)<half(x.y)-.004f;
                if(!inside)continue;
                const Vec3 n=normal((a+b)*.5f);
                stroke(m,n,point(a)+n*.0008f,point(b)+n*.0008f,.0015f,thread);
            }
        }
    }
}

struct Bucket {
    float x;                                    // middle of the seat
    const Cab& k;
    // Backrest: spine, half of the insert, half of the whole, height of the bolsters; by the height.
    static float spine(float y) {
        static const float p[][2]={{.34f,-.142f},{.45f,-.150f},{.60f,-.196f},{.80f,-.270f},{.95f,-.328f},{1.05f,-.357f},{1.13f,-.353f},{1.205f,-.343f},{1.265f,-.352f}};
        return curve(p,y);
    }
    static float insert(float y) {
        static const float p[][2]={{.40f,.128f},{.60f,.134f},{.78f,.146f},{.90f,.142f},{.985f,.118f}};
        return curve(p,y);
    }
    static float outer(float y) {
        static const float p[][2]={{.34f,.222f},{.50f,.234f},{.68f,.252f},{.82f,.262f},{.91f,.260f},{.985f,.242f},{1.035f,.196f},{1.085f,.158f},{1.15f,.150f},{1.205f,.144f},{1.245f,.122f},{1.262f,.094f},{1.270f,.060f}};
        return curve(p,y);
    }
    static float wingHeight(float y) {
        static const float p[][2]={{.34f,.044f},{.50f,.066f},{.70f,.080f},{.84f,.070f},{.95f,.040f},{1.05f,.008f},{1.27f,.0f}};
        return curve(p,y);
    }
    static float roll(float y) {return .036f-.010f*smooth((y-.95f)/.12f);}
    static constexpr float topY=1.270f;
    // Front of the back at x from its middle.
    static float front(float x,float y) {
        const float a=insert(std::min(y,.985f)),w=outer(y),ax=std::fabs(x),h=wingHeight(y);
        const float peak=lerpf(a,w,.62f);
        const float rise=ax<a?.10f*h*sq(ax/a):h*(.10f+.90f*smooth((ax-a)/(peak-a)));
        const float seam=.0055f*std::exp(-sq((ax-a)/.0045f))*(1-smooth((y-.93f)/.05f));
        const float neck=.0060f*std::exp(-sq((y-1.046f)/.0055f))*smooth((w-ax)/.02f);
        const float yoke=.0050f*std::exp(-sq((y-.985f)/.0050f))*smooth((a+.03f-ax)/.03f);
        // The head lies in a shallow hollow between two cheeks.
        const float cheek=.012f*smooth((y-1.00f)/.12f)*smooth((ax-.045f)/.080f)*(1-smooth((y-1.21f)/.05f));
        return spine(y)+rise-seam-neck-yoke+cheek;
    }
    Vec3 back(float t,float y) const {
        // t -1..1 across; the last tenth on each side turns the edge.
        const float w=outer(y),r=std::min(roll(y),.9f*w),s=t<0?-1.f:1.f,a=std::fabs(t),f=.86f;
        const float top=smooth((y-1.225f)/(topY-1.225f));
        float px=a<f?a/f*(w-r):w-r+r*std::sin((a-f)/(1-f)*HALF_PI);
        const float drop=a<f?0:r*(1-std::cos((a-f)/(1-f)*HALF_PI));
        return k.at(x+s*px,y,front(px,y)-drop-.034f*top*top);
    }
    Vec3 shell(float t,float y) const {
        // The hard back: one bowed plate, hollow for the knees behind.
        const float w=outer(y)-.004f,h=saturate((y-.34f)/.93f);
        const float deep=.150f-.066f*h-.030f*smooth((y-1.02f)/.12f);
        const float bow=.030f*(1-sq(t)*sq(t));
        return k.at(x+w*t,y,spine(y)-deep-bow+.016f*std::exp(-sq((y-.66f)/.13f)-sq(t*1.7f)));
    }
    static float seatY(float z) {
        static const float p[][2]={{-.22f,.360f},{-.12f,.373f},{.02f,.392f},{.16f,.421f},{.26f,.440f},{.33f,.447f},{.38f,.443f}};
        return curve(p,z);
    }
    static float seatIn(float z) {static const float p[][2]={{-.2f,.128f},{.0f,.142f},{.38f,.158f}};return curve(p,z);}
    static float seatOut(float z) {static const float p[][2]={{-.22f,.214f},{-.05f,.232f},{.25f,.236f},{.385f,.226f}};return curve(p,z);}
    static float seatTop(float px,float z) {
        const float a=seatIn(z),w=seatOut(z),ax=std::fabs(px);
        const float h=lerpf(.064f,.013f,smooth((z+.05f)/.40f)),peak=lerpf(a,w,.58f);
        const float rise=ax<a?.08f*h*sq(ax/a):h*(.08f+.92f*smooth((ax-a)/(peak-a)));
        const float seam=.0055f*std::exp(-sq((ax-a)/.0045f));
        const float cross=.0055f*std::exp(-sq((z-.262f)/.0048f))*smooth((a-ax)/.01f);
        return seatY(z)+rise-seam-cross;
    }
    Vec3 cushion(float t,float z) const {
        const float w=seatOut(z),r=.034f,s=t<0?-1.f:1.f,a=std::fabs(t),f=.86f;
        const float px=a<f?a/f*(w-r):w-r+r*std::sin((a-f)/(1-f)*HALF_PI);
        const float drop=a<f?0:r*(1-std::cos((a-f)/(1-f)*HALF_PI));
        return k.at(x+s*px,seatTop(px,z)-drop,z);
    }
};

void bucket(const Cab& k,float x) {
    Mesh& c=k.c;
    const Bucket s{x,k};
    const float in=x<0?1.f:-1.f;                // towards the tunnel
    auto over=[&](int i,int n,float a,float b){return lerpf(a,b,float(i)/n);};
    (void)over;
    // Back: honeycomb in the middle, smooth wings, yoke and head rest in one skin.
    const float y0=.40f,y1=.985f,y2=Bucket::topY;
    honeycomb(c,y0,y1,.0480f,.0062f,4,3,Z,[&](float a,float y){return k.at(x+a,y,Bucket::front(a,y));},[](float y){return Bucket::insert(y);});
    for(float q:{-1.f,1.f})sheet(c,16,38,Z,cognac,[&](float u,float v){
        const float y=lerpf(y0-.06f,y1,v),w=Bucket::outer(y),r=Bucket::roll(y),from=Bucket::insert(y)*.86f/(w-r);
        return s.back(q*lerpf(from,1,u),y);
    });
    auto ys=[&](float v){return lerpf(y1,y2,1-std::pow(1-v,1.35f));};
    sheet(c,42,28,Z,cognac,[&](float u,float v){return s.back(2*u-1,ys(v));});
    // Sides and the hard shell behind.
    for(float q:{-1.f,1.f})sheet(c,4,38,X*q,hide,[&](float u,float v){
        const float y=lerpf(y0-.06f,y2,1-std::pow(1-v,1.2f));
        const Vec3 a=s.back(q,y),b=s.shell(q,y);
        return lerp(a,b,u)+X*(q*.004f*std::sin(PI*u));
    });
    // A sewn seam down each side, a hand behind the edge.
    for(float q:{-1.f,1.f})stitches(c,96,X*q,[&](float t){
        const float y=lerpf(.42f,1.215f,t);
        return lerp(s.back(q,y),s.shell(q,y),.25f)+X*(q*.0046f);
    },.0014f);
    sheet(c,16,30,-Z,plastic,[&](float u,float v){return s.shell(2*u-1,lerpf(y0-.06f,y2,1-std::pow(1-v,1.2f)));});
    sheet(c,24,6,Y,cognac,[&](float u,float v){return lerp(s.back(2*u-1,y2),s.shell(2*u-1,y2),v)+Y*(.006f*std::sin(PI*v));});
    // Piping where the wings meet the honeycomb, and round the shell.
    for(float q:{-1.f,1.f}){
        stitches(c,60,Z,[&](float t){const float y=lerpf(.43f,.97f,t),a=Bucket::insert(y)+.0085f;return k.at(x+q*a,y,Bucket::front(a,y)+.0010f);},.0014f);
        rod(c,38,5,.0021f,plastic,[&](float t){return s.shell(q,lerpf(y0,1.262f,t));});
        rod(c,38,5,.0017f,cord,[&](float t){const float y=lerpf(y0,1.20f,t);return s.back(q*.972f,y)+Vec3(q*.0006f,0,.0004f);});
    }
    stitches(c,24,Z,[&](float t){const float q=lerpf(-.100f,.100f,t);return k.at(x+q,.9935f,Bucket::front(q,.9935f)+.0010f);},.0014f);
    stitches(c,26,Z,[&](float t){const float q=lerpf(-.115f,.115f,t);return k.at(x+q,1.055f,Bucket::front(q,1.055f)+.0010f);},.0014f);
    // Net pocket of the shell, with a metal line above it.
    sheet(c,12,8,-Z,web,[&](float u,float v){return s.shell(.70f*(2*u-1),lerpf(.46f,.70f,v))-Z*(.006f+.012f*std::sin(PI*v)*std::sin(PI*u));});
    rod(c,24,6,.0032f,hide,[&](float t){return s.shell(.70f*(2*t-1),.702f)-Z*.007f;});
    rod(c,24,5,.0013f,alloy,[&](float t){return s.shell(.62f*(2*t-1),.985f)-Z*.0012f;});

    // Cushion: honeycomb, wings, then the smooth roll under the thighs.
    honeycomb(c,-.200f,.262f,.0480f,.0062f,4,3,Y,[&](float a,float z){return k.at(x+a,Bucket::seatTop(a,z),z);},[](float z){return Bucket::seatIn(z);});
    for(float q:{-1.f,1.f})sheet(c,15,28,Y,cognac,[&](float u,float v){
        const float z=lerpf(-.215f,.345f,v),w=Bucket::seatOut(z),from=Bucket::seatIn(z)*.86f/(w-.034f);
        return s.cushion(q*lerpf(from,1,u),z);
    });
    sheet(c,24,10,Y,cognac,[&](float u,float v){
        const float z=lerpf(.262f,.345f,v),a=Bucket::seatIn(z)*(2*u-1);
        return k.at(x+a,Bucket::seatTop(a,z),z);
    });
    auto nose=[&](float u,float v){
        // The first row dives under the cushion, so that the seam between them never opens.
        if(v<=0)return s.cushion(2*u-1,.336f)-Y*.0045f;
        const Vec3 p=s.cushion(2*u-1,.345f);
        const float a=(v-1/9.f)*2.25f,r=.043f;
        return p+Vec3((x-p.x)*.05f*v*v,-r*(1-std::cos(a)),r*std::sin(a));
    };
    sheet(c,36,9,Y+Z,cognac,nose);
    stitches(c,30,Y,[&](float t){const float q=lerpf(-.135f,.135f,t);return k.at(x+q,Bucket::seatTop(q,.2715f)+.0010f,.2715f);},.0014f);
    for(float q:{-1.f,1.f}){
        stitches(c,46,Y,[&](float t){const float z=lerpf(-.12f,.335f,t),a=Bucket::seatIn(z)+.0085f;return k.at(x+q*a,Bucket::seatTop(a,z)+.0010f,z);},.0014f);
        // Side of the cushion down to the trim that hides the frame.
        sheet(c,30,6,X*q,cognac,[&](float u,float v){
            const Vec3 a=s.cushion(q,lerpf(-.215f,.345f,u));
            return Vec3(a.x-q*.006f*v,lerpf(a.y,k.g+.335f,v),a.z);
        });
        auto base=[&](float u,float v,float o=0){
            const float z=lerpf(-.245f,.352f,u);
            const float hi=.350f+.055f*smooth((.42f-u)/.42f),lo=.272f+.012f*u;
            return k.at(x+q*(.226f+.010f*std::sin(PI*v)+.004f*std::sin(PI*u)+o),lerpf(lo,hi,v),z);
        };
        sheet(c,24,6,X*q,plastic,[&](float u,float v){return base(u,v);});
        sheet(c,24,2,Y,plastic,[&](float u,float v){return base(u,1)-X*(q*.030f*v);});
        rod(c,24,6,.0013f,dusk,[&](float t){return base(t,.96f,.0006f);});
        if(q!=in){
            // Switches of the seat on the door's side: the seat, the back, the lumbar cross.
            for(int i=0;i<2;++i){
                const Vec3 p=base(.60f-.26f*i,.50f,.007f);
                pad(c,p,{.006f,i?.018f:.0065f,i?.0065f:.027f},.005f,alloy);
            }
            disc(c,base(.80f,.5f,.0035f),X*q,.0125f,pit,24);
            sweepArc(base(.80f,.5f,.004f),X*q,Y,Z,.0125f,0,TWO_PI,28,.0012f,.0010f,dusk,c);
        }
        // Rails.
        pad(c,k.at(x+q*.165f,.2460f,.060f),{.0150f,.0125f,.3100f},.004f,dusk);
        pad(c,k.at(x+q*.165f,.2620f,.030f),{.0110f,.0100f,.2350f},.003f,pit);
    }
    sheet(c,16,3,Z,plastic,[&](float u,float v){const Vec3 p=nose(u,1);return Vec3(x+(p.x-x)*.96f,lerpf(p.y,k.g+.275f,v),p.z-.050f*v);});
    sheet(c,8,4,-Z,pit,[&](float u,float v){return k.at(x+.215f*(2*u-1),lerpf(.262f,.42f,v),-.262f);});
    sheet(c,8,4,-Y,pit,[&](float u,float v){return k.at(x+.225f*(2*u-1),.270f,lerpf(-.262f,.350f,v));});
    // Buckle by the tunnel, belt from the slider of the B pillar to the sill.
    const Vec3 lock=k.at(x+in*.236f,.462f,-.150f);
    rod(c,8,10,.0090f,plastic,[&](float t){return lock+Vec3(0,-.135f*(1-t)-.02f,-.030f*(1-t));});
    pad(c,lock,{.0095f,.0290f,.0170f},.005f,plastic,Quat::rotX(.18f));
    pad(c,lock+Vec3(0,.0285f,-.002f),{.0060f,.0030f,.0120f},.002f,signal);
    auto belt=[&](float u,float v){
        const float w=.0230f*(2*u-1);
        static const float ys2[][2]={{0,1.150f},{.5f,.700f},{1,.300f}};
        return k.at(-in*(.6480f+.030f*std::sin(PI*v*.8f)),curve(ys2,v),-.4550f+w+.020f*v);
    };
    sheet(c,2,16,X*in,web,belt);
    sheet(c,2,16,X*-in,web,belt);
    // Behind the slot of the slider the pillar is hollow, and the street showed through.
    sheet(c,4,6,X*in,pit,[&](float u,float v){const float y=lerpf(1.070f,1.270f,v);return k.at(-in*(.6460f+.018f*smooth(u*1.6f)-.50f*(y-1.167f)),y,lerpf(-.541f,-.395f,u));});
    sheet(c,2,2,X*in-Y*.5f,pit,[&](float u,float v){const float y=lerpf(1.305f,1.356f,v);return k.at(-in*(.5830f-.50f*(y-1.335f)),y,lerpf(-.430f,-.3765f,u));});
    pad(c,k.at(-in*.6560f,.625f,-.4430f),{.0040f,.0230f,.0290f},.003f,alloy);
    pad(c,k.at(-in*.6500f,.592f,-.4430f),{.0060f,.0150f,.0280f},.004f,plastic);
}

// The bench: two shaped places, a narrower one between with the arm rest folded into it.
void bench(const Cab& k) {
    Mesh& c=k.c;
    static const float sp[][2]={{.40f,-1.105f},{.52f,-1.125f},{.70f,-1.180f},{.88f,-1.243f},{.985f,-1.286f},{1.020f,-1.312f}};
    auto place=[&](float a){return std::fabs(a)<.128f?0.f:1.f;};
    (void)place;
    auto wing=[&](float x){
        // Height of the sides of an outer place, 0 in its middle and in the centre of the bench.
        const float a=std::fabs(x),m2=std::fabs(a-.375f);
        return a<.135f?0.f:smooth((m2-.135f)/.060f)*(a>.375f?1.f:.60f)*smooth((a-.135f)/.02f);
    };
    auto groove=[&](float x){const float a=std::fabs(x);return .0065f*std::exp(-sq((a-.131f)/.0045f));};
    auto front=[&](float x,float y){
        const float low=smooth((1.00f-y)/.12f);
        return curve(sp,y)+(.046f*wing(x)+.010f*smooth((.131f-std::fabs(x))/.03f))*low-groove(x);
    };
    auto half=[](float){return .1330f;};
    const float top=1.012f;
    for(float s:{-1.f,1.f}){
        honeycomb(c,.500f,.905f,.0520f,.0055f,3,2,Z,[&](float a,float y){return k.at(s*.375f+a,y,front(s*.375f+a,y));},half);
        honeycomb(c,-1.090f,-.745f,.0520f,.0055f,3,2,Y,[&](float a,float z){
            const float x=s*.375f+a;
            return k.at(x,.4720f+.040f*(z+1.12f)/.45f+.034f*wing(x),z);
        },half);
    }
    auto seatAt=[&](float x,float z){return .4720f+.040f*(z+1.12f)/.45f+.034f*wing(x)*(1-.4f*smooth((z+.80f)/.12f))-groove(x)+.006f*smooth((.131f-std::fabs(x))/.03f);};
    // Everything round the honeycomb, in strips that leave its field open.
    auto strip=[&](float x0,float x1,int n){
        sheet(c,n,18,Z,cognac,[&](float u,float v){const float x=lerpf(x0,x1,u),y=lerpf(.42f,top,v);return k.at(x,y,front(x,y));});
        sheet(c,n,14,Y,cognac,[&](float u,float v){const float x=lerpf(x0,x1,u),z=lerpf(-1.14f,-.700f,v);return k.at(x,seatAt(x,z),z);});
    };
    // A skin a finger's breadth deeper, for the seams between the pieces.
    sheet(c,40,12,Z,cognac,[&](float u,float v){const float x=.668f*(2*u-1),y=lerpf(.43f,1.008f,v);return k.at(x,y,front(x,y)-.007f);});
    strip(-.242f,.242f,44);
    for(float s:{-1.f,1.f}){
        strip(s*.508f,s*.672f,12);
        sheet(c,24,8,Z,cognac,[&](float u,float v){const float x=s*lerpf(.242f,.508f,u),y=lerpf(.905f,top,v);return k.at(x,y,front(x,y));});
        sheet(c,24,6,Z,cognac,[&](float u,float v){const float x=s*lerpf(.242f,.508f,u),y=lerpf(.42f,.500f,v);return k.at(x,y,front(x,y));});
        sheet(c,24,4,Y,cognac,[&](float u,float v){const float x=s*lerpf(.242f,.508f,u),z=lerpf(-.745f,-.700f,v);return k.at(x,seatAt(x,z),z);});
        stitches(c,34,Z,[&](float t){const float y=lerpf(.52f,.98f,t),x=s*.1400f;return k.at(x,y,front(x,y)+.0010f);},.0014f);
        stitches(c,24,Z,[&](float t){const float x=s*lerpf(.255f,.495f,t);return k.at(x,.914f,front(x,.914f)+.0010f);},.0014f);
        stitches(c,26,Y,[&](float t){const float x=s*lerpf(.255f,.495f,t);return k.at(x,seatAt(x,-.737f)+.0010f,-.737f);},.0014f);
        // Ends of the bench.
        sheet(c,8,12,X*s,cognac,[&](float u,float v){const float y=lerpf(.42f,top,v);return k.at(s*.672f,y,front(s*.672f,y)-.100f*u);});
    }
    const float w=.672f;
    sheet(c,70,7,Y+Z,cognac,[&](float u,float v){
        const float x=w*(2*u-1),a=v*2.05f,r=.040f;
        return k.at(x,seatAt(x,-.700f)-r*(1-std::cos(a)),-.700f+r*std::sin(a));
    });
    sheet(c,40,4,Z,plastic,[&](float u,float v){return k.at(w*(2*u-1),lerpf(.462f,.225f,v),-.672f-.022f*v);});
    // Rounded upper edge, then the carpeted back towards the luggage.
    sheet(c,70,6,Y,cognac,[&](float u,float v){
        const float x=w*(2*u-1),a=PI*v,r=.034f;
        return k.at(x,top+.021f*std::sin(a),front(x,top)-r+r*std::cos(a));
    });
    sheet(c,20,8,-Z,carpet,[&](float u,float v){return k.at(w*(2*u-1),lerpf(top,.58f,v),curve(sp,top)-.068f+.045f*v);});
    // Arm rest folded away: its loop, and a parting line above.
    pad(c,k.at(0,.900f,front(0,.900f)+.004f),{.0330f,.0085f,.0040f},.003f,plastic);
    pad(c,k.at(0,.900f,front(0,.900f)+.0070f),{.0260f,.0040f,.0020f},.0015f,alloy);
    stitches(c,18,Z,[&](float t){const float x=lerpf(-.105f,.105f,t);return k.at(x,.935f,front(x,.935f)+.0010f);},.0014f);
    // Head rests: low caps astride the back.
    for(int i=-1;i<=1;++i){
        const float x=.375f*i,hw=i?.128f:.104f,hh=i?.066f:.050f;
        const Vec3 p=k.at(x,1.040f+hh,-1.337f);
        hull(c,28,16,cognac,[&](float u,float v){
            const float q=2*v-1,e=std::pow(std::max(0.f,1-std::pow(std::fabs(q),4.f)),.35f);
            const Vec3 o=oval(u,.040f*(.4f+.6f*e),hh*e+.001f,2.8f);
            return p+Vec3(hw*q,o.y,o.x+.014f*sq(q)-.18f*o.y);
        });
        stitches(c,i?22:18,Z,[&](float t){const float q=lerpf(-.80f,.80f,t);return p+Vec3(hw*q,-hh*.62f,.0400f+.014f*sq(q)+.111f*hh);},.0014f);
    }
    for(float s:{-1.f,1.f})for(int i=0;i<2;++i){
        const Vec3 p=k.at(s*(.165f+.09f*i-(i?0:.0f)),.500f,-1.096f);
        pad(c,p,{.0140f,.0240f,.0090f},.005f,plastic,Quat::rotX(-.5f));
        pad(c,p+Vec3(0,.0200f,.0120f),{.0100f,.0030f,.0040f},.002f,signal,Quat::rotX(-.5f));
    }
}

// ---- doors ------------------------------------------------------------------------------
void grille(Mesh& m,Vec3 p,Vec3 n,float r,Vec3 colour) {
    // A round plate of metal with a net of small holes, in a dark ring.
    disc(m,p,n,r,colour,44);
    sweepArc(p-n*.0004f,n,Y,Z,r+.0020f,0,TWO_PI,48,.0036f,.0030f,plastic,m);
    sweepArc(p+n*.0008f,n,Y,Z,r-.0010f,0,TWO_PI,48,.0010f,.0010f,alloy,m);
    const float step=.0088f;
    for(int j=-14;j<=14;++j)for(int i=-14;i<=14;++i){
        const float z=(i+(j&1?.5f:0.f))*step,y=j*step*.866f;
        if(z*z+y*y<sq(r-.0065f))disc(m,p+n*.0006f+Vec3(0,y,z),n,.0027f,pit,6);
    }
}
// `s` is the side, z0..z1 the length of the card, `rise` how much higher its window sits.
void doorCard(const Cab& k,Mesh& m,float s,float z0,float z1,float rise,bool front) {
    const Vec3 in=X*-s;
    auto z=[&](float u){return lerpf(z0,z1,u);};
    // How far the arm rest stands out at a place along the door.
    const float a0=front?-.440f:z0+.02f,a1=front?.385f:z1-.085f;
    auto arm=[&](float q){return smooth((q-a0)/.10f)*smooth((a1-q)/.16f);};
    auto at=[&](float x,float y,float q){return k.at(s*x,y+rise,q);};
    auto wall=[&](float y,float q){
        static const float p[][2]={{.32f,.716f},{.45f,.706f},{.64f,.697f},{.735f,.690f},{.80f,.696f},{.880f,.6880f},{.950f,.6860f}};
        return curve(p,y)+.006f*smooth((q-.45f)/.25f);
    };
    // Shoulder in black leather, sewn along.
    sheet(m,36,7,in+Y,hide,[&](float u,float v){
        // Slimmer at its front end, where the skin of the door comes in.
        const float a=HALF_PI*v,q=z(u),slim=front?smooth((q-.56f)/.13f):0.f;
        return at(wall(.945f,q)+(.040f-.022f*slim)*(1-std::sin(a)),.945f+(.064f-.018f*slim)*std::cos(a),q);
    });
    // The rubber that wipes the glass closes the crack between the card and the sill of the body.
    sheet(m,36,2,in,plastic,[&](float u,float v){
        const float q=z(u),slim=front?smooth((q-.56f)/.13f):0.f,top=front?1.0245f-.018f*slim:1.0375f-.028f*(q+.58f)-rise;
        return at(wall(.945f,q)+.040f-.022f*slim+.0035f*v,lerpf(1.0080f-.018f*slim,top,v),q);
    });
    stitches(m,int(130*(z1-z0)),in,[&](float t){const float q=z(lerpf(.01f,.99f,t));return at(wall(.945f,q)+.0008f,.955f,q)+in*.0022f;},.0013f);
    // The band: carbon between two lines of metal, sinking to the front.
    auto band=[&](float u,float v){const float q=z(u),lo=.892f-.004f*u;return at(wall(.93f,q)+.0030f,lerpf(lo,.9435f,v),q);};
    sheet(m,36,2,in,twill,[&](float u,float v){return band(u,v);});
    for(float e:{0.f,1.f})rod(m,36,5,.0015f,alloy,[&](float t){return band(t,e)+in*.0022f;});
    sheet(m,36,1,Y,pit,[&](float u,float v){return band(u,0)+in*(.004f*v);});
    // A dark skin behind the joints of shoulder, band and panel.
    sheet(m,36,3,in,pit,[&](float u,float v){const float q=z(u),y=lerpf(.880f,.957f,v);return at(wall(y,q)+.0065f,y,q);});
    // Leather panel above the arm rest.
    auto panel=[&](float u,float v){const float q=z(u),y=lerpf(.728f,.8895f,v);return at(wall(y,q)-.0045f*std::sin(PI*v),y,q);};
    sheet(m,36,7,in,cognac,panel);
    stitches(m,int(105*(z1-z0)),in,[&](float t){return panel(lerpf(.02f,.98f,t),.90f)+in*.0010f;},.0013f);
    // Arm rest: grows out of the panel, falls back below.
    auto rest=[&](float u,float v){
        const float q=z(u),h=arm(q),a=wave(v);
        const float y=.728f-.0756f*v+.010f*h*a*(v<.5f?1.f:-.3f);
        return at(lerpf(wall(.728f,q),wall(.652f,q),v)-(.012f+.066f*h)*(.72f*std::pow(a,.55f)+.28f*a),y,q);
    };
    sheet(m,52,14,in,hide,rest);
    stitches(m,int(120*(a1-a0-.10f)),in+Y*.6f,[&](float t){const float q=lerpf(a0+.06f,a1-.09f,t);return rest((q-z0)/(z1-z0),.34f)+(in+Y)*.0009f;},.0013f);
    // Below it hard trim with a pocket, and the big speaker.
    auto low=[&](float u,float v){const float q=z(u),y=lerpf(.328f,.655f,v);return at(wall(y,q),y,q);};
    sheet(m,32,9,in,plastic,low);
    const float p0=front?-.400f:z0+.035f,p1=front?.285f:z1-.200f;
    auto pocket=[&](float u,float v){
        const float q=lerpf(p0,p1,u),e=std::pow(wave(u),.30f);
        const float y=.352f+.108f*v+.010f*std::sin(PI*u);
        return at(wall(y,q)-(.012f+.034f*std::sin(HALF_PI*std::min(1.f,v*1.25f)))*e,y,q);
    };
    sheet(m,32,6,in,hide,pocket);
    sheet(m,32,1,Y,pit,[&](float u,float v){const Vec3 p=pocket(u,1);return lerp(p,at(wall(.455f,z(0)),0,0)+Vec3(0,p.y-k.g-rise,p.z),v)-Y*(.012f*v);});
    rod(m,32,5,.0018f,dusk,[&](float t){return pocket(t,1)+in*.0004f;});
    const float zs=front?.485f:z1-.105f;
    grille(m,at(wall(.490f,zs)-.0050f,front?.492f:.480f,zs),in,front?.0900f:.0740f,dusk);
    // Handle in its dish.
    const float zh=front?.300f:z1-.170f;
    const Frame f(at(wall(.822f,zh)-.0060f,.826f,zh),Z*(-s),Y);
    // Its frame looks into the car: right is towards the tail on the left door.
    plate(m,f(0,0,.0016f),f.q,.0620f,.0270f,.0200f,.0040f,pit);
    rod(m,56,6,.0017f,alloy,[&](float t){const Vec3 p=oval(t,.0625f,.0275f,3.6f);return f(p.x,p.y,.0018f);});
    hull(m,16,18,alloy,[&](float u,float v){
        const float q=2*v-1,e=std::pow(std::max(0.f,1-q*q*q*q),.4f);
        const Vec3 o=oval(u,.0085f*(.45f+.55f*e),.0032f*e+.0004f,2.6f);
        return f(.0490f*q,o.x-.0010f,.0078f+o.y+.0030f*(1-q*q));
    });
    // Switches of the windows on the arm rest.
    const int count=front&&s<0?4:1;
    const float zw=front?.145f:z1-.310f;
    const float uw=(zw-z0)/(z1-z0);
    const Vec3 top=rest(uw,.22f);
    const Frame w(top+Y*.0020f,Z*(-s)*1.f,rest(uw,.10f)-rest(uw,.34f));
    plate(m,w(0,0,.0026f),w.q,count>1?.0560f:.0300f,.0195f,.0050f,.0060f,piano);
    for(int i=0;i<count;++i){
        const float x=count>1?(i/2?-.0200f:.0200f):0,y=count>1?(i%2?-.0085f:.0085f):0;
        pad(m,w(x,y,.0050f),{count>1?.0110f:.0130f,.0062f,.0030f},.0024f,plastic,w.q);
        addBox(m,w(x,y-.0050f,.0076f),{count>1?.0085f:.0100f,.0009f,.0005f},w.q,alloy);
    }
    // Front and rear ends of the card, as full as the arm rest where that comes to its end.
    for(float e:{0.f,1.f})sheet(m,1,44,Z*(2*e-1),plastic,[&](float u,float v){
        const float y=lerpf(.328f,.985f,v),a=wave(clampf((.728f-y)/.0756f,0,1)),full=.012f*(.72f*std::pow(a,.55f)+.28f*a);
        return at(wall(std::min(y,.95f),z(e))-(full+.0065f)*(1-u)+(.075f-(front&&e>.5f?.050f*smooth((y-.72f)/.18f):0.f))*u,y,z(e));
    });
}

// ---- the room itself --------------------------------------------------------------------
void room(const Cab& k) {
    Mesh& c=k.c;
    const auto& cab=k.d.cab;
    // Carpet from the bench to the pedals, up over the sills, and up the toe board.
    sheet(c,40,22,Y,carpet,[&](float u,float v){
        const float x=.800f*(2*u-1),a=std::fabs(x);
        return k.at(x,.2250f+.112f*smooth((a-.600f)/.062f)+.010f*smooth((a-.67f)/.03f),lerpf(-.800f,.640f,v));
    });
    sheet(c,24,10,-Z+Y,carpet,[&](float u,float v){
        static const float ys[][2]={{0,.225f},{.2f,.245f},{.6f,.420f},{1,.720f}},zs[][2]={{0,.580f},{.2f,.632f},{.6f,.745f},{1,.815f}};
        return k.at(.800f*(2*u-1),curve(ys,v),curve(zs,v));
    });
    for(float s:{-1.f,1.f}){
        const Vec3 in=X*-s;
        // Foot well sides ahead of the door, sill plate, lower half of the B post.
        sheet(c,6,12,in,plastic,[&](float u,float v){return k.at(s*(.692f+.004f*std::sin(PI*u)),lerpf(.228f,.930f,v),lerpf(.700f,.860f,u));});
        sheet(c,4,12,-Z,pit,[&](float u,float v){return k.at(s*lerpf(.690f,.800f-.062f*smooth((v-.55f)/.40f),u),lerpf(.330f,.945f,v),.724f);});
        plate(c,k.at(s*.700f,.3490f,.130f),quatFromBasis(Z,X*-1.f,Y*-1.f),.330f,.0200f,.006f,.0040f,plastic);
        addBox(c,k.at(s*.700f,.3497f,.130f),{.0035f,.0008f,.300f},flat,dusk);
        sheet(c,10,24,in,hide,[&](float u,float v){
            const float z=lerpf(-.590f,-.472f,u),y=lerpf(.335f,1.036f,v);
            return k.at(s*(.706f-.026f*std::sin(PI*u)*(1-.6f*smooth((y-.99f)/.04f))-.014f*smooth((y-.62f)/.3f)+.008f*smooth((y-1.f)/.03f)),y,z);
        });
        // Black strip between the lining of the front pillar and the glass: enamel shone through there.
        sheet(c,12,1,in,pit,[&](float u,float v){
            static const float ix[][2]={{.34f,.606f},{.372f,.615f},{.508f,.648f},{.670f,.686f}},iy[][2]={{.34f,1.212f},{.372f,1.193f},{.508f,1.112f},{.670f,1.001f}};
            static const float ox[][2]={{.34f,.622f},{.372f,.632f},{.508f,.666f},{.670f,.704f}},oy[][2]={{.34f,1.235f},{.372f,1.217f},{.508f,1.133f},{.670f,1.022f}};
            const float q=lerpf(.670f,.340f,u);
            return k.at(s*lerpf(curve(ix,q),curve(ox,q),v),lerpf(curve(iy,q),curve(oy,q),v),q+.003f*v);
        });
        // Mat with a sewn edge.
        const float x0=s*.365f;
        plate(c,k.at(x0,.2325f,.370f),quatFromBasis(X,Z,Y*-1.f),.205f,.225f,.045f,.0060f,web);
        rod(c,60,5,.0021f,cord,[&](float t){const Vec3 p=oval(t,.2010f,.2210f,9.f);return k.at(x0+p.x,.2332f,.370f+p.y);});
        plate(c,k.at(x0,.2325f,-.610f),quatFromBasis(X,Z,Y*-1.f),.200f,.055f,.020f,.0060f,web);
        // Side of the bench by the rear door, up to the C pillar.
        sheet(c,10,18,in+Z,hide,[&](float u,float v){
            const float z=lerpf(-1.193f,-1.420f,u),y=lerpf(.330f,1.052f,v);
            return k.at(s*lerpf(.7060f,.6660f+.030f*smooth((y-.86f)/.17f),smooth(u*1.7f)),y,z);
        });
        doorCard(k,c,s,-1.205f,-.586f,.0180f,false);
    }
    // Pedals: brushed plates with rubber studs, and a rest for the left foot.
    for(int i=0;i<3;++i){
        const float wide=i==0?.050f:i==1?.0270f:.0340f,high=i==1?.0720f:i==0?.0420f:.0720f;
        const Vec3 foot=i==0?cab.pedalBrake+Vec3(.010f,.074f,.066f):i==1?cab.pedalGas+Vec3(0,.066f,.066f):k.at(-.610f,.318f,.612f);
        const Quat q=Quat::rotX(i==2?.52f:.34f);
        const Vec3 out=rotate(q,-Z);
        if(i<2)rod(c,8,10,.0085f,pit,[&](float t){return foot+Vec3(0,.030f+.200f*t,.012f+.070f*t+.030f*t*t);});
        plate(c,foot,q,wide,high,.0090f,.0070f,alloy,.002f);
        const int nx=i==0?4:2,ny=i==0?3:5;
        for(int a=0;a<nx;++a)for(int b2=0;b2<ny;++b2){
            const Vec3 p=foot+rotate(q,Vec3((a-(nx-1)*.5f)*2*wide/(nx+.35f),(b2-(ny-1)*.5f)*2*high/(ny+.4f),0));
            plate(c,p+out*.0024f,q,.0078f,.0046f,.0040f,.0030f,pit,.001f,3);
        }
    }
}

// Lining of the roof: the source's own shape, what hangs on it is made here.
const float liner[][2]={{-1.95f,1.300f},{-1.40f,1.377f},{-1.00f,1.393f},{-.60f,1.4085f},{-.20f,1.392f},{0,1.3595f},{.10f,1.3405f},{.20f,1.3230f}};
void roof(const Cab& k) {
    Mesh& c=k.c;
    // Blind of the glass roof in its frame.
    auto pane=[&](float x,float z,float in=0){return k.at(x,curve(liner,z)-.0050f-.110f*x*x-in,z);};
    sheet(c,20,30,-Y,glassy,[&](float u,float v){return pane(.355f*(2*u-1),lerpf(-1.130f,-.215f,v));});
    rod(c,120,6,.0048f,felt,[&](float t){const Vec3 p=oval(t,.3600f,.4620f,16.f);return pane(p.x,-.6725f+p.y,-.0010f);});
    // Lamps and switches ahead of it.
    for(float s:{-1.f,1.f}){
        // Sun shields, folded up.
        hull(c,40,8,felt,[&](float u,float v){
            static const float e[]={.96f,.99f,1,1,1,1,1,.99f,.96f};
            const int j=int(v*8+.5f);
            const Vec3 p=oval(u,.1720f*e[j],.0720f*e[j],6.f);
            const float z=.0980f+p.y;
            return k.at(s*.345f+p.x,curve(liner,z)-.0040f-.120f*sq(s*.345f+p.x)-.0140f*v,z);
        });
        rod(c,12,8,.0045f,plastic,[&](float t){const float x=lerpf(.180f,.518f,t);return k.at(s*x,curve(liner,.160f)-.0120f-.120f*x*x,.166f);});
        // Handles over the doors.
        for(float z:{-.080f,-.880f})rod(c,26,9,.0085f,felt,[&](float t){
            const float h=std::pow(wave(t),.35f);
            return k.at(s*(.563f-.030f*h),(z>-.5f?1.300f:1.330f)-.016f*h,z-.125f+.200f*t);
        });
    }
}

// The mirror without a frame, on a slim housing that lies along the glass.
void mirror(const Cab& k) {
    Mesh& c=k.c;
    hull(c,28,10,plastic,[&](float u,float v){
        const float end=std::sqrt(std::max(0.f,1-sq(sq(sq(2*v-1)))));
        const Vec3 o=oval(u,lerpf(.064f,.036f,v)*(.55f+.45f*end),lerpf(.0290f,.0130f,v)*(.35f+.65f*end),3.2f);
        return k.at(o.x,lerpf(1.3350f,1.2600f,v)+o.y,lerpf(.060f,.365f,v));
    });
    rod(c,8,12,.0085f,plastic,[&](float t){return k.at(-.004f*t,lerpf(1.2620f,1.2220f,t),lerpf(.3380f,.3120f,t)-.006f*wave(t));});
    // Turned half way from the tail to the driver's eye.
    const Vec3 n=normalize(Vec3(-.70f,-.22f,-1.68f));
    const Frame f(k.at(-.004f,1.2150f,.2960f),Vec3(1.68f,0,-.70f),Y-n*n.y);
    auto rim=[&](float u,float s,float z){const Vec3 p=oval(u,.1180f*s,.0325f*s,4.2f);return f(p.x,p.y+.0025f*(1-sq(p.x/.118f)),z);};
    hull(c,56,5,plastic,[&](float u,float v){
        static const float s[]={.45f,.80f,.95f,.995f,1.f,.985f},h[]={-.0250f,-.0225f,-.0160f,-.0060f,-.0008f,.0006f};
        const int j=int(v*5+.5f);
        return rim(u,s[j],h[j]);
    },true,false);
    // The one finish that mirrors lives in the shell. A trace of a curve, so that it holds
    // a piece of the street and not one flat tone.
    hull(k.d.m.shell,56,4,{.39f,.52f,.63f},[&](float u,float v){const float s=.985f*(1-.70f*v);return rim(u,s,.0006f+.0040f*(1-s*s));},false,true);
}

// Behind the bench: a flat carpeted room between the wheel housings, two rails, the cover rolled up.
void luggage(const Cab& k) {
    Mesh& c=k.c;
    static const float side[][2]={{-2.440f,.545f},{-2.200f,.592f},{-1.990f,.590f},{-1.900f,.540f},{-1.340f,.530f}};
    static const float sill[][2]={{-2.440f,.500f},{-2.340f,.560f},{-2.150f,.655f},{-1.900f,.690f},{-1.340f,.725f}};
    const float za=-2.420f,zb=-1.325f,floorY=.6050f;
    auto z=[&](float v){return lerpf(za,zb,v);};
    sheet(c,20,30,Y,carpet,[&](float u,float v){return k.at((curve(side,z(v))+.004f)*(2*u-1),floorY,z(v));});
    for(float s:{-1.f,1.f}){
        const Vec3 in=X*-s;
        auto wall=[&](float q,float v){
            static const float out[][2]={{0,0},{.50f,.05f},{.72f,.22f},{.90f,.74f},{1,1}},up[][2]={{0,0},{.50f,.56f},{.72f,.78f},{.90f,.955f},{1,1}};
            return k.at(s*lerpf(curve(side,q),curve(sill,q),curve(out,v)),lerpf(floorY-.002f,1.0530f-.045f*smooth((-2.270f-q)/.110f),curve(up,v)),q);
        };
        sheet(c,40,20,in,carpet,[&](float u,float v){return wall(z(u),v);});
        // Hard ledge under the side window.
        sheet(c,40,3,Y,plastic,[&](float u,float v){const Vec3 p=wall(z(u),1);return p+Vec3(s*.050f*v*(1-smooth((-2.200f-z(u))/.100f)),.0020f-.004f*v,0);});
        sheet(c,40,3,in,plastic,[&](float u,float v){return wall(z(u),lerpf(.90f,1.f,v))+in*.0030f+Y*.0015f;});
        // Rail with a groove and four eyes to lash the load to.
        const float x=s*.440f;
        pad(c,k.at(x,floorY+.0010f,-1.8650f),{.0170f,.0050f,.4700f},.003f,alloy);
        addBox(c,k.at(x,floorY+.0061f,-1.8650f),{.0052f,.0005f,.4640f},flat,pit);
        for(float q:{-1.500f,-2.230f}){
            pad(c,k.at(x,floorY+.0080f,q),{.0150f,.0060f,.0230f},.004f,dusk);
            sweepArc(k.at(x,floorY+.0140f,q),X,Y,Z,.0170f,0,PI,16,.0028f,.0028f,alloy,c);
        }
        // Lamp, bag hook and a net on the wall behind the wheel.
        const Vec3 p=wall(-2.080f,.40f);
        for(int i=0;i<2;++i)rod(c,20,6,.0028f,web,[&](float t){return wall(lerpf(-2.300f,-1.960f,t),.28f+.30f*i)+in*(.006f+.012f*std::sin(PI*t));});
        for(int i=0;i<=14;++i)for(int j=0;j<2;++j)rod(c,3,4,.0012f,web,[&](float t){
            const float a=i/14.f+(j?-.07f:.07f)*(2*t-1);
            return wall(lerpf(-2.300f,-1.960f,saturate(a)),.28f+.30f*t)+in*(.006f+.012f*std::sin(PI*saturate(a)));
        });
        (void)p;
        pad(c,wall(-1.450f,.60f)+in*.004f,{.0060f,.0110f,.0240f},.003f,plastic);
        addBox(k.b,wall(-1.450f,.60f)+in*.0105f,{.0005f,.0070f,.0190f},flat,Vec3(.42f,.40f,.36f));
    }
    // Sill of the opening in a ribbed plate.
    pad(c,k.at(0,.5990f,-2.4300f),{.5250f,.0110f,.0260f},.006f,plastic);
    for(int i=-1;i<=1;++i)addBox(c,k.at(0,.6104f,-2.4300f+.0130f*i),{.4600f,.0009f,.0032f},flat,alloy);
    // Cassette of the cover behind the bench, its edge with a grip.
    hull(c,32,2,plastic,[&](float u,float v){const Vec3 o=oval(u,.0370f,.0310f,2.6f);return k.at(lerpf(-.590f,.590f,v),.9900f+o.y,-1.4350f+o.x);});
    for(float s:{-1.f,1.f})pad(c,k.at(s*.6100f,.9900f,-1.4350f),{.0260f,.0350f,.0420f},.010f,pit);
    sheet(c,24,2,Y,web,[&](float u,float v){return k.at(.560f*(2*u-1),1.0100f+.002f*v,-1.4500f-.0380f*v);});
    pad(c,k.at(0,1.0110f,-1.4930f),{.5650f,.0055f,.0090f},.004f,plastic);
    pad(c,k.at(0,1.0090f,-1.5080f),{.0750f,.0040f,.0120f},.0035f,plastic);
}

void tailgate(const Cab& k,const CabinLive& live) {
    Mesh& m=k.d.m.panel[PanelTrunk];
    const size_t from=m.verts.size();
    auto p=[&](float u,float v,float in=0){
        const float x=(.560f-.036f*smooth((v-.70f)/.30f))*(2*u-1),y=lerpf(.612f,1.0400f,v);
        return k.at(x,y,-2.4480f+.030f*smooth((v-.55f)/.45f)+.250f*x*x+.012f*std::sin(PI*v)+in);
    };
    sheet(m,30,14,Z,plastic,[&](float u,float v){return p(u,v);});
    sheet(m,30,2,Y,plastic,[&](float u,float v){return p(u,1)-Z*(.030f*v)+Y*(.004f*v);});
    for(float t:{0.f,1.f})sheet(m,2,14,X*(2*t-1),plastic,[&](float u,float v){return p(t,v)-Z*(.050f*u);});
    sheet(m,24,6,Z,carpet,[&](float u,float v){return p(lerpf(.10f,.90f,u),lerpf(.16f,.72f,v),.0040f*std::pow(wave(u)*wave(v),.2f));});
    pad(m,p(.72f,.14f)+Z*.002f,{.0520f,.0140f,.0060f},.005f,pit);
    pad(m,p(.72f,.14f)+Z*.007f,{.0460f,.0045f,.0030f},.002f,alloy);
    dress(m,from,live);
}

void build(Design& d) {
    const Cab k{d,d.m.cabin,d.m.glow,d.g,d.m.metal};
    dress(d.m.live);
    dashboard(k);
    cluster(k);
    screens(k);
    console(k);
    wheel(k);
    column(k);
    for(float x:{-.36f,.36f})bucket(k,x);
    bench(k);
    room(k);
    roof(k);
    mirror(k);
    luggage(k);
    for(float s:{-1.f,1.f}){
        Mesh& m=d.m.panel[s<0?PanelDoorL:PanelDoorR];
        const size_t from=m.verts.size();
        doorCard(k,m,s,-.482f,.712f,0,true);
        dress(m,from,d.m.live);
    }
    tailgate(k,d.m.live);
}
// The strip every car gets behind its rear bumper runs on into both tail pipes here: it ends
// at their sleeves instead, so that one looks down an empty pipe.
void clearPipes(Design& d) {
    if(!d.close) return;
    for(Mesh& m:d.m.panel) {
        const float sleeve=.499f;
        auto inPipe=[&](uint32_t i){
            const SimpleVertex& v=m.verts[i];
            const Vec3 c=cityCar::graphite;
            return v.col.x==c.x&&v.col.y==c.y&&v.col.z==c.z&&std::fabs(v.pos.x)>.525f&&std::fabs(v.pos.x)<.70f&&
                   v.pos.z<-2.400f&&v.pos.y>d.g+.240f&&v.pos.y<d.g+.370f;
        };
        size_t kept=0;
        for(size_t i=0;i+2<m.idx.size();i+=3) {
            const uint32_t a=m.idx[i],b=m.idx[i+1],c=m.idx[i+2];
            if(inPipe(a)||inPipe(b)||inPipe(c)) continue;
            m.idx[kept++]=a;m.idx[kept++]=b;m.idx[kept++]=c;
        }
        m.idx.resize(kept);
        for(SimpleVertex& v:m.verts) {
            const Vec3 c=cityCar::graphite;
            if(v.col.x==c.x&&v.col.y==c.y&&v.col.z==c.z&&std::fabs(v.pos.x)>sleeve&&std::fabs(v.pos.x)<.525f&&
               v.pos.z<-2.400f&&v.pos.y>d.g+.240f&&v.pos.y<d.g+.370f) v.pos.x=v.pos.x<0?-sleeve:sleeve;
        }
    }
}
} // namespace wagonCab

template<> struct OwnCabin<CarKind::Wagon> {
    static constexpr Own kind = Own::Whole;
    static void build(Design& d) { wagonCab::build(d); }
    static void body(Design& d) { wagonCab::clearPipes(d); }
};
