// Arco: the cabin, after Lamborghini Countach LPI 800-4. Model assets/cars/arco.glb.
//
// The source has a rim and a black hull and nothing else, so everything here is drawn by
// hand. The car is all flat facets, hexagons and Y shapes: `plate`, `well` and `hoop`
// below make bevelled ones from an outline, `loft` the longer angular bodies.
// Metres; y from the road until `P` lifts it to the body.
namespace arcoCab {
using dialPrint::stroke;
using dialPrint::dialNumber;
using Poly=std::vector<Vec3>;

const Vec3 coal(.036f,.037f,.040f);     // black leather
const Vec3 night(.025f,.026f,.029f);    // black suede: top of the dash, roof
const Vec3 rosso(.37f,.017f,.014f);     // red leather
const Vec3 seam(.60f,.035f,.025f);      // red thread on black
const Vec3 thread(.060f,.006f,.006f);   // dark thread and piping on red
const Vec3 jet(.014f,.015f,.017f);      // hard black plastic
const Vec3 weave(.043f,.046f,.052f);    // carbon
const Vec3 gun(.175f,.185f,.200f);      // dark satin metal
const Vec3 steel(.47f,.51f,.57f);
const Vec3 piano(.0065f,.0070f,.0080f); // gloss black
const Vec3 flame(.72f,.012f,.007f);     // the flap over the start button
const Vec3 carpet(.028f,.027f,.029f);
const Vec3 holes(.040f,.041f,.044f);    // perforated leather of the rim

const Vec3 milk(.80f,.88f,.95f), dim(.17f,.20f,.23f), glass(.004f,.006f,.010f);
const Vec3 gold(1.f,.36f,.04f), hot(1.f,.045f,.012f), ice(.20f,.62f,.95f);

const std::vector<std::pair<Vec3,int>>& materials() {
    static const std::vector<std::pair<Vec3,int>> all={
        {coal,int(Cover::Hide)},{night,int(Cover::Suede)},{rosso,int(Cover::Hide)},{seam,int(Cover::Cloth)},
        {thread,int(Cover::Cloth)},{jet,int(Cover::Polymer)},{weave,int(Cover::Carbon)},{gun,int(Cover::Brushed)},
        {steel,int(Cover::Brushed)},{piano,int(Cover::Lacquer)},{flame,int(Cover::Lacquer)},{carpet,int(Cover::Cloth)},
        {holes,int(Cover::Perforated)}};
    return all;
}
// The doors are not part of m.cabin: their materials are written into the vertices.
void tag(Mesh& m,size_t start) {
    for(size_t i=start;i<m.verts.size();i++) {
        Cover c=Cover::Polymer;
        for(const auto& k:materials()) if(lengthSq(m.verts[i].col-k.first)<1e-7f) c=Cover(k.second);
        m.verts[i].uv[0]=-float(c);
    }
}

// ---- shapes ---------------------------------------------------------------------------
Vec3 middle(const Poly& p) {
    Vec3 c(0,0,0);
    for(const Vec3& q:p) c+=q;
    return c*(1.f/float(p.size()));
}
Poly shift(Poly p,Vec3 d) { for(Vec3& q:p) q+=d; return p; }
Poly inset(Poly p,float by) {
    const Vec3 c=middle(p);
    for(Vec3& q:p) q+=normalizeSafe(c-q,Y)*by;
    return p;
}
void sheet(Mesh& m,const Poly& p,Vec3 n,Vec3 col) {
    const uint32_t b=uint32_t(m.verts.size());
    auto put=[&](Vec3 at){SimpleVertex v{};v.pos=at;v.col=col;v.uv[0]=at.x;v.uv[1]=at.y;m.verts.push_back(v);};
    put(middle(p));
    for(const Vec3& q:p) put(q);
    const uint32_t k=uint32_t(p.size());
    for(uint32_t i=0;i<k;i++) emitTri(m,b,b+1+i,b+1+(i+1)%k,n);
}
// Facets between two outlines of the same count. They look along n, and away from the
// middle (side 1), towards it (-1) or neither (0).
void wall(Mesh& m,const Poly& a,const Poly& b,Vec3 n,float side,Vec3 col,bool closed=true) {
    const Vec3 c=(middle(a)+middle(b))*.5f;
    const size_t k=a.size();
    for(size_t i=0;i+(closed?0:1)<k;i++) {
        const size_t j=(i+1)%k;
        const Vec3 mid=(a[i]+a[j]+b[i]+b[j])*.25f;
        const Vec3 out=n+normalizeSafe(mid-c,n)*side;
        patch(m,1,1,out,col,[&](float u,float v){return lerp(lerp(a[i],a[j],u),lerp(b[i],b[j],u),v);});
    }
}
void plate(Mesh& m,const Poly& p,Vec3 n,float high,float bevel,Vec3 col) {
    const Poly t=shift(inset(p,bevel),n*high);
    wall(m,p,t,n*.5f,1,col);
    sheet(m,t,n,col);
}
void well(Mesh& m,const Poly& p,Vec3 n,float deep,Vec3 col,Vec3 bed) {
    const Poly t=shift(inset(p,deep*.12f),-n*deep);
    wall(m,p,t,n*.05f,-1,col);
    sheet(m,t,n,bed);
}
void hoop(Mesh& m,const Poly& p,Vec3 n,float wide,float high,Vec3 col) {
    const Poly a=shift(inset(p,wide*.25f),n*high), b=shift(inset(p,wide*.75f),n*high), c=inset(p,wide);
    wall(m,p,a,n*.5f,1,col);
    wall(m,a,b,n,0,col);
    wall(m,b,shift(c,-n*high),n*.5f,-1,col);
}
// What is left of an outline round a hole in it; the counts may differ.
void frame(Mesh& m,const Poly& a,const Poly& b,Vec3 n,Vec3 col) {
    const size_t A=a.size(),B=b.size();
    auto turn=[&](const Poly& p){
        Vec3 s(0,0,0);
        const Vec3 c=middle(p);
        for(size_t i=0;i<p.size();i++) s+=cross(p[i]-c,p[(i+1)%p.size()]-c);
        return dot(s,n)>0;
    };
    const bool same=turn(a)==turn(b);
    auto bt=[&](size_t j){j%=B;return same?b[j]:b[B-1-j];};
    size_t j0=0;
    for(size_t j=1;j<B;j++) if(lengthSq(bt(j)-a[0])<lengthSq(bt(j0)-a[0])) j0=j;
    for(size_t i=0,j=0;i<A||j<B;) {
        const Vec3 p=a[i%A],q=bt(j0+j),p1=a[(i+1)%A],q1=bt(j0+j+1);
        const bool outer=j>=B || (i<A && lengthSq(p1-q)<=lengthSq(p-q1));
        const uint32_t k=uint32_t(m.verts.size());
        for(const Vec3& at:{p,q,outer?p1:q1}) {SimpleVertex v{};v.pos=at;v.col=col;v.uv[0]=at.x;v.uv[1]=at.y;m.verts.push_back(v);}
        emitTri(m,k,k+1,k+2,n);
        if(outer) i++; else j++;
    }
}
// A stuffed pad: rounded over its edge and a little domed.
void pillow(Mesh& m,const Poly& p,Vec3 n,float high,float soft,Vec3 col) {
    Poly last=p;
    const int steps=6;
    for(int i=1;i<=steps;i++) {
        const float a=HALF_PI*i/steps;
        const Poly next=shift(inset(p,soft*(1-std::cos(a))),n*(high*std::sin(a)));
        wall(m,last,next,n*(.2f+1.6f*i/steps),1,col);
        last=next;
    }
    const Poly mid=shift(inset(last,length(last[0]-middle(last))*.45f),n*(high*.14f));
    wall(m,last,mid,n*3,1,col);
    sheet(m,mid,n,col);
}
void loft(Mesh& m,const std::vector<Poly>& s,Vec3 col,bool closed=true,bool caps=true) {
    for(size_t i=0;i+1<s.size();i++) wall(m,s[i],s[i+1],Vec3(0,0,0),1,col,closed);
    if(!caps) return;
    const Vec3 d=normalizeSafe(middle(s.back())-middle(s.front()),Z);
    sheet(m,s.front(),-d,col);
    sheet(m,s.back(),d,col);
}
// Long hexagon lying on its side; k is how much of the width the flat top keeps.
Poly hexa(Vec3 c,Vec3 x,Vec3 y,float rx,float ry,float k=.56f) {
    return {c+x*rx,c+x*(rx*k)+y*ry,c-x*(rx*k)+y*ry,c-x*rx,c-x*(rx*k)-y*ry,c+x*(rx*k)-y*ry};
}
// Rectangle without corners.
Poly octa(Vec3 c,Vec3 x,Vec3 y,float w,float h,float cut) {
    return {c+x*w+y*(h-cut),c+x*(w-cut)+y*h,c-x*(w-cut)+y*h,c-x*w+y*(h-cut),
            c-x*w-y*(h-cut),c-x*(w-cut)-y*h,c+x*(w-cut)-y*h,c+x*w-y*(h-cut)};
}
Poly bar(Vec3 a,Vec3 b,Vec3 n,float w) {
    const Vec3 s=normalizeSafe(cross(n,b-a),X)*w;
    return {a+s,b+s,b-s,a-s};
}
template<class F> void line(Mesh& m,F at,int n,float r,Vec3 col,int sides=6) {
    for(int i=0;i<n;i++) addCyl(m,at(float(i)/n),at(float(i+1)/n),r,col,sides);
}
template<class F> void stitches(Mesh& m,F at,int n,float r,Vec3 col) {
    for(int i=0;i<n;i++) addCyl(m,at((i+.18f)/n),at((i+.80f)/n),r,col,4);
}
// Values between keys, smooth in between (Catmull-Rom over the index).
float keys(float t,std::initializer_list<std::pair<float,float>> list) {
    const auto* k=list.begin();
    const int n=int(list.size());
    int i=0;
    while(i<n-2 && t>k[i+1].first) i++;
    const float a=saturate((t-k[i].first)/(k[i+1].first-k[i].first));
    const float p0=k[std::max(0,i-1)].second,p1=k[i].second,p2=k[i+1].second,p3=k[std::min(n-1,i+2)].second;
    return .5f*(2*p1+(p2-p0)*a+(2*p0-5*p1+4*p2-p3)*a*a+(3*p1-p0-3*p2+p3)*a*a*a);
}
// Lettering in strokes with cut corners, on a grid of 4 by 6. The LCD letters of the shared
// tools lose every pixel under a millimetre, and this display is all small print.
void print(Mesh& m,Vec3 p,Quat q,const char* text,float high,Vec3 col,int align=0,float bold=1.f) {
    static const struct {char c; const char* strokes;} abc[]={
        {'A',"0004264440 0242"},{'B',"00063645443303 3342413000"},{'C',"4536160501103041"},{'D',"00063645413000"},{'E',"46060040 0333"},
        {'F',"460600 0333"},{'G',"45361605011030414323"},{'H',"0006 4046 0343"},{'I',"2026"},{'K',"0006 460340"},{'L',"060040"},
        {'M',"0006234640"},{'N',"00064046"},{'O',"103041453616050110"},{'P',"00063645443303"},{'R',"00063645443303 2340"},
        {'S',"453616050413334241301001"},{'T',"0646 2026"},{'U',"060110304146"},{'V',"062046"},{'W',"0610233046"},{'X',"0046 0640"},
        {'Y',"062346 2320"},{'Z',"06460040"},{'/',"0046"},{'-',"1333"},{'+',"0343 2125"},
        {'0',"103041453616050110"},{'1',"142620"},{'2',"05163645440040"},{'3',"0516364544334241301001 1333"},{'4',"30360242"},
        {'5',"4606033342413010"},{'6',"453616050110304142331302"},{'7',"064610"},{'8',"133344453616050413 1302011030414233"},{'9',"011030414536160504133344"}};
    const float k=high/6,step=5.7f*k,w=.52f*k*bold;
    const Vec3 x=rotate(q,X),y=rotate(q,Y),n=rotate(q,-Z);
    const int count=int(std::strlen(text));
    p-=x*(align<0?0.f:(align?1.f:.5f)*(count*step-1.7f*k));
    p-=y*(high*.5f);
    auto quad=[&](Vec3 a,Vec3 b) {
        const Vec3 d=normalizeSafe(b-a,x)*w,side=cross(n,d);
        const uint32_t base=uint32_t(m.verts.size());
        for(const Vec3& at:{a-d+side,b+d+side,b+d-side,a-d-side}) {
            SimpleVertex v{};
            v.pos=at;v.nrm=n;v.col=col;v.uv[0]=at.x;v.uv[1]=at.y;
            m.verts.push_back(v);
        }
        // Drawn from the side the normal looks to.
        const bool flip=dot(cross(b+d+side-(a-d+side),b+d-side-(a-d+side)),n)<0;
        for(uint32_t i:{0u,flip?2u:1u,flip?1u:2u,0u,flip?3u:2u,flip?2u:3u}) m.idx.push_back(base+i);
    };
    for(;*text;++text,p+=x*step) for(const auto& l:abc) if(l.c==*text) {
        bool pen=false; Vec3 last;
        for(const char* s=l.strokes;*s;) {
            if(*s==' ') {pen=false;++s;continue;}
            const Vec3 at=p+x*(k*float(s[0]-'0'))+y*(k*float(s[1]-'0'));
            if(pen) quad(last,at);
            last=at;pen=true;s+=2;
        }
        break;
    }
}
struct Face {
    Vec3 o,x,y,n; Quat q;
    Face(Vec3 at,Quat r):o(at),x(rotate(r,X)),y(rotate(r,Y)),n(rotate(r,-Z)),q(r) {}
    Vec3 at(float a,float b,float h=0) const {return o+x*a+y*b+n*h;}
};
// Squares of leather pulled down along their seams. at(a,b,h): the ground of the
// cushion in metres and h out of it.
template<class F> void quilt(Mesh& m,F at,float a0,float b0,int cols,int rows,float p,float puff,Vec3 out,Vec3 col,Vec3 yarn) {
    const int fine=6;
    patch(m,cols*fine,rows*fine,out,col,[&](float u,float v){
        const float a=u*cols,b=v*rows;
        const float s=std::fabs(std::sin(PI*a)*std::sin(PI*b));
        return at(a0+a*p,b0+b*p,puff*std::pow(s,.42f));
    });
    for(int i=0;i<=cols;i++) stitches(m,[&](float t){return at(a0+i*p,b0+t*rows*p,.0008f);},rows*5,.0008f,yarn);
    for(int j=0;j<=rows;j++) stitches(m,[&](float t){return at(a0+t*cols*p,b0+j*p,.0008f);},cols*5,.0008f,yarn);
}
// Air vent: a long hexagon with a Y of vanes over upright fins and a hexagon in the middle.
void vent(Mesh& c,const Face& f,float rx,float ry) {
    const Poly rim=hexa(f.o,f.x,f.y,rx,ry), in=inset(rim,.0085f);
    hoop(c,rim,f.n,.0085f,.0050f,piano);
    well(c,in,f.n,.034f,jet,ink);
    for(int i=-3;i<=3;i++) {
        const float y=i*ry*.235f, w=rx*(1-.44f*std::fabs(y)/ry)*.86f;
        plate(c,{f.at(w,y+.0012f,-.008f),f.at(-w,y+.0012f,-.008f),f.at(-w,y-.0016f,-.0065f),f.at(w,y-.0016f,-.0065f)},f.n,.0012f,.0006f,weave);
        sheet(c,{f.at(w,y+.0012f,-.008f),f.at(-w,y+.0012f,-.008f),f.at(-w*.94f,y+.0040f,-.026f),f.at(w*.94f,y+.0040f,-.026f)},f.y,jet);
    }
    const float arm=.0042f;
    for(float s:{-1.f,1.f}) plate(c,bar(f.at(0,0,-.004f),f.at(s*rx*.50f,ry*.80f,-.004f),f.n,arm),f.n,.006f,.0018f,weave);
    plate(c,bar(f.at(0,0,-.004f),f.at(0,-ry*.84f,-.004f),f.n,arm),f.n,.006f,.0018f,weave);
    plate(c,hexa(f.at(0,0,.001f),f.x,f.y,.0120f,.0104f,.5f),f.n,.005f,.0022f,piano);
    addBox(c,f.at(0,0,.0064f),{.0052f,.0009f,.0005f},f.q,seam);
}
// A key with a hexagon outline: base, cap and a printed line on it.
void hexKey(Mesh& c,Mesh& lit,const Face& f,float x,float y,float rx,float ry,const char* text,Vec3 tint,float mm=1.f) {
    plate(c,hexa(f.at(x,y),f.x,f.y,rx,ry,.62f),f.n,.0032f,.0012f,piano);
    plate(c,hexa(f.at(x,y,.0032f),f.x,f.y,rx-.0030f,ry-.0026f,.62f),f.n,.0042f,.0020f,jet);
    if(!text) return;
    print(lit,f.at(x,y,.0078f),f.q,text,.0044f*mm,tint);
}
} // namespace arcoCab
namespace arcoCab {
// ---- the rim, in its own frame: +X to the driver's left, +Z to him -------------------
constexpr float kRim=.1700f;    // to the middle of the tube; its outside is wheelRadius
float rimAt(float a) {
    const float s=std::sin(a);
    if(s>-.3f) return kRim;
    const float flatten=.1290f/-s, k=.0045f;    // the flat bottom, its corners rounded
    return -k*std::log(std::exp(-kRim/k)+std::exp(-flatten/k));
}
void steering(CarBody::CityModel& m) {
    Mesh& w=m.steering;
    auto spine=[](float a){return (X*std::cos(a)+Y*std::sin(a))*rimAt(a);};
    // Thicker where the thumbs lie, 27 to 31 mm; the corners of the flat bottom are slim.
    auto tube=[&](float a,float b,float grow){
        const Vec3 t=normalize(spine(a+.004f)-spine(a-.004f)), out=normalize(cross(t,Z));
        const float grip=bell((std::fabs(std::cos(a))-.94f)*9.f)*smooth((std::sin(a)+.45f)*5);
        const float r=.0137f+.0013f*grip+grow, d=.0149f+.0009f*grip+grow;
        const float cb=std::cos(b),sb=std::sin(b);
        // Slightly squared section, as if wrapped over a flat ring.
        const float q=std::pow(std::pow(std::fabs(cb),2.5f)+std::pow(std::fabs(sb),2.5f),-.4f);
        return spine(a)+out*(r*q*cb)+Z*(d*q*sb);
    };
    struct Part {float a,b;Vec3 col;};
    const float d=PI/180;
    const Part parts[]={{-24*d,46*d,holes},{46*d,134*d,night},{134*d,204*d,holes},{204*d,336*d,coal}};
    for(const Part& p:parts) {
        const int n=int((p.b-p.a)/d*.6f);
        for(int k=0;k<4;k++) {
            const float b=HALF_PI*(k+.5f);
            for(int i=0;i<n;i+=6) {
                const float a0=lerpf(p.a,p.b,float(i)/n),a1=lerpf(p.a,p.b,std::min(1.f,float(i+6)/n)),am=(a0+a1)*.5f;
                patch(w,std::min(6,n-i),4,(X*std::cos(am)+Y*std::sin(am))*std::cos(b)+Z*std::sin(b),p.col,
                      [&](float u,float v){return tube(lerpf(a0,a1,u),HALF_PI*(k+v),0);});
            }
        }
        // A sunk seam where two leathers meet.
        line(w,[&](float t){return tube(p.a,t*TWO_PI,.0002f);},20,.0009f,jet,5);
    }
    // Stitched along the inside, away from the palms.
    for(const Part& p:parts)
        stitches(w,[&](float t){return tube(lerpf(p.a,p.b,t),PI-.55f,.0004f);},int((p.b-p.a)/d*.62f),.0009f,seam);

    // Shield of the airbag: a broad hexagon, narrower below, in two steps.
    auto shield=[](float k,float z){
        Poly p={{.066f,.012f,0},{.047f,.043f,0},{-.047f,.043f,0},{-.066f,.012f,0},{-.040f,-.047f,0},{.040f,-.047f,0}};
        for(Vec3& q:p) q=q*k+Z*z;
        return p;
    };
    loft(w,{shield(.80f,-.030f),shield(1.f,-.012f),shield(1.f,.010f)},jet,true,false);
    sheet(w,shield(.80f,-.030f),-Z,jet);
    hoop(w,shield(1.f,.010f),Z,.005f,.0025f,piano);
    plate(w,shield(.925f,.008f),Z,.014f,.012f,coal);
    // No badge: a small hexagon with a Y cut in it.
    const Vec3 e=Z*.0222f+Y*.004f;
    plate(w,hexa(e,Y,X,.0170f,.0150f,.5f),Z,.0022f,.0014f,piano);
    hoop(w,hexa(e+Z*.0022f,Y,X,.0150f,.0132f,.5f),Z,.0016f,.0008f,steel);
    for(int k=0;k<3;k++) {
        const float a=HALF_PI+PI/3+k*TWO_PI/3;
        plate(w,bar(e+Z*.0022f,e+Z*.0022f+(X*std::cos(a)+Y*std::sin(a))*.0105f,Z,.0014f),Z,.0009f,.0004f,steel);
    }
    // Creases of the pad.
    for(float s:{-1.f,1.f}) {
        const Vec3 a(s*.036f,.030f,.0224f),b(s*.027f,-.034f,.0224f);
        stitches(w,[&](float t){return lerp(a,b,t);},12,.0007f,seam);
    }

    // Spokes: two forked arms and a split foot, satin metal over black.
    for(float s:{-1.f,1.f}) {
        auto arm=[&](float x0,float y0,float x1,float y1,float w0,float w1,float z0,float z1,Vec3 col){
            const Vec3 a(s*x0,y0,z0),b(s*x1,y1,z1);
            const Vec3 side=normalize(cross(Z,b-a));
            Poly in={a+side*w0,a-side*w0,a-side*w0-Z*.012f,a+side*w0-Z*.012f};
            Poly out={b+side*w1,b-side*w1,b-side*w1-Z*.010f,b+side*w1-Z*.010f};
            loft(w,{in,out},col);
        };
        arm(.050f,.016f,.160f,.022f,.0100f,.0075f,.006f,.004f,gun);
        arm(.050f,-.012f,.158f,-.022f,.0095f,.0075f,.004f,.003f,gun);
        arm(.052f,.002f,.160f,.000f,.020f,.026f,-.003f,-.004f,jet);
        arm(.018f,-.040f,.046f,-.123f,.0085f,.0070f,.004f,.002f,gun);
        // The controls sit in the fork.
        const Face f(Vec3(s*.098f,.000f,-.001f),Quat::rotY(PI));
        plate(w,octa(f.o,X,Y,.026f,.0165f,.007f),Z,.0062f,.0025f,piano);
        for(float k:{-1.f,1.f}) {
            plate(w,hexa(f.o+Vec3(k*.0125f,0,.0062f),X,Y,.0098f,.0100f,.5f),Z,.0036f,.0018f,jet);
            addBox(w,f.o+Vec3(k*.0125f,0,.0100f),{.0036f,.0006f,.0003f},flat,milk*.6f);
            if((s>0)==(k>0)) addBox(w,f.o+Vec3(k*.0125f,0,.0100f),{.0006f,.0036f,.0003f},flat,milk*.6f);
        }
    }
    plate(w,{Vec3(.046f,-.112f,.002f),Vec3(.030f,-.098f,.002f),Vec3(-.030f,-.098f,.002f),Vec3(-.046f,-.112f,.002f),
             Vec3(-.040f,-.122f,.002f),Vec3(.040f,-.122f,.002f)},Z,.004f,.003f,gun);
    addCyl(w,-Z*.050f,-Z*.028f,.036f,jet,32);
}
// Shift blades and stalks stay with the column.
void column(Mesh& c,Mesh& lit,Vec3 hub,Quat rot) {
    auto P=[&](float x,float y,float z){return hub+rotate(rot,Vec3(x,y,z));};
    const Vec3 n=rotate(rot,Z);
    auto shroud=[&](float k,float z,float up){
        Poly p;
        for(Vec3 q:Poly{{.052f,-.010f,0},{.040f,.034f,0},{-.040f,.034f,0},{-.052f,-.010f,0},{-.036f,-.046f,0},{.036f,-.046f,0}})
            p.push_back(P(q.x*k,q.y*k+up,z));
        return p;
    };
    loft(c,{shroud(.90f,-.046f,0),shroud(1.12f,-.066f,0),shroud(1.18f,-.150f,-.004f),shroud(1.40f,-.300f,-.020f)},jet);
    for(float s:{-1.f,1.f}) {
        // A blade as long as a hand, bent towards the rim.
        const Poly root={P(s*.050f,.012f,-.050f),P(s*.050f,-.024f,-.050f),P(s*.104f,-.034f,-.042f),P(s*.110f,.030f,-.042f)};
        const Poly leaf={P(s*.110f,.030f,-.042f),P(s*.104f,-.034f,-.042f),P(s*.139f,-.046f,-.035f),P(s*.151f,.000f,-.034f),P(s*.146f,.062f,-.036f),P(s*.120f,.074f,-.040f)};
        for(const Poly& p:{root,leaf}) {
            plate(c,p,n,.0030f,.0014f,weave);
            plate(c,shift(p,-n*.0002f),-n,.0020f,.0010f,jet);
        }
        // Its printed plus and minus, right and left.
        const Vec3 o=P(s*.132f,.034f,-.0345f), x=rotate(rot,X), y=rotate(rot,Y);
        stroke(lit,n,o-x*.0055f,o+x*.0055f,.0018f,milk*.8f);
        if(s<0) stroke(lit,n,o-y*.0055f,o+y*.0055f,.0018f,milk*.8f);
        // Stalk under it.
        const Vec3 a=P(s*.046f,-.030f,-.092f),b=P(s*.150f,-.052f,-.082f),t=P(s*.196f,-.058f,-.072f);
        addCyl(c,a,b,.0058f,jet,14);
        addCyl(c,b,t,.0088f,jet,18);
        disc(c,t,normalize(t-b),.0088f,gun,18);
        for(int j=0;j<2;j++) {
            const Vec3 r=lerp(b,t,.42f+.22f*j),e=normalize(t-b),u=normalize(cross(e,Y));
            sweepArc(r,e,u,cross(e,u),.0088f,0,TWO_PI,20,.0011f,.0012f,gun,c);
        }
    }
}

// ---- the instrument display ----------------------------------------------------------
const float kRake=.40f;
void instruments(Design& d) {
    CarBody::CityModel& m=d.m;
    Mesh &c=m.cabin,&b=m.glow;
    const Face f(Vec3(d.cab.wheelHub.x,d.g+.694f,.702f),Quat::rotX(kRake));
    const float wide=.142f,high=.0585f;
    const Vec3 n=f.n;
    plate(c,octa(f.at(0,0,-.006f),f.x,f.y,wide+.014f,high+.010f,.030f),n,.005f,.002f,piano);
    hoop(c,octa(f.at(0,0,-.001f),f.x,f.y,wide+.009f,high+.006f,.027f),n,.005f,.0035f,gun);
    sheet(b,octa(f.at(0,0,.0006f),f.x,f.y,wide,high,.024f),n,glass);
    auto at=[&](float x,float y,float h=.0014f){return f.at(x,y,h);};
    auto ray=[&](float a){return f.y*std::cos(a)+f.x*std::sin(a);};
    // Centre: revs round a hexagon that holds the gear, speed below.
    const float top=9000,red_=carSpec(CarKind::Arco).engine.redlineRpm,sweep=2.10f,R=.0505f;
    const Vec3 o=at(0,-.0045f);
    const Vec3 face(.012f,.016f,.022f);
    disc(b,o-n*.0004f,n,R+.0015f,face,60);
    for(int i=0;i<90;i++) {
        const float t=i/90.f,a=lerpf(-sweep,sweep,t),a1=lerpf(-sweep,sweep,t+.72f/90);
        const bool over=t*top>=red_;
        stroke(b,n,o+ray(a)*(R-.0011f),o+ray(a1)*(R-.0011f),.0022f,over?hot:gold*(.45f+.55f*t));
    }
    for(int i=0;i<=18;i++) {
        const float t=i/18.f,a=lerpf(-sweep,sweep,t);
        const bool big=!(i&1);
        stroke(b,n,o+ray(a)*(R-.0035f),o+ray(a)*(R-(big?.0085f:.0060f)),big?.0015f:.0009f,t*top>=red_?hot:milk);
        const char digit[2]={char('0'+i/2),0};
        if(big) print(b,o+ray(a)*(R-.0136f),f.q,digit,.0062f,t*top>=red_?hot:milk);
    }
    const Vec3 heart=o+f.y*.0065f;
    const Poly core=hexa(heart+n*.0004f,f.y,f.x,.0215f,.0195f,.5f);
    sheet(b,core,n,glass);
    for(size_t i=0;i<6;i++) stroke(b,n,core[i]+n*.0003f,core[(i+1)%6]+n*.0003f,.0011f,gold*.8f);
    print(b,at(0,-.0455f),f.q,"KM/H",.0034f,dim*2.6f);

    // Wings: fuel on the left, coolant on the right, each a hexagon with its own hand.
    for(float s:{-1.f,1.f}) {
        const Vec3 p=at(s*.0975f,-.0030f);
        const Poly ring_=hexa(p-n*.0004f,f.x,f.y,.0315f,.0290f,.52f);
        sheet(b,ring_,n,face);
        for(size_t i=0;i<6;i++) stroke(b,n,ring_[i]+n*.0003f,ring_[(i+1)%6]+n*.0003f,.0009f,dim*1.4f);
        for(int i=0;i<=8;i++) {
            const float t=i/8.f,a=lerpf(-1.75f,1.75f,t);
            const bool bad=s<0?i<1:i>7;
            stroke(b,n,p+ray(a)*.0222f,p+ray(a)*(i%4?.0195f:.0172f),i%4?.0008f:.0014f,bad?hot:milk);
        }
        m.live.hands.push_back({p+n*.0014f,f.q,s<0?CabinLive::Reads::Fuel:CabinLive::Reads::Coolant,
            s<0?0.f:40.f,s<0?1.f:130.f,1.75f,-1.75f,.0215f,.55f,s<0?gold:ice});
        disc(b,p+n*.0018f,n,.0032f,dim,16);
        print(b,p-f.y*.0150f,f.q,s<0?"FUEL":"TEMP",.0042f,dim*2.8f);
        // Y shaped struts tie the wings to the dial.
        for(float k:{-1.f,1.f}) {
            stroke(b,n,at(s*.0660f,-.003f),at(s*.0590f,-.003f+k*.030f),.0010f,gold*.55f);
        }
        m.dial[s<0?0:1]=p;
    }
    print(b,at(-.0940f,-.0505f),f.q,"SPORT",.0046f,gold);
    print(b,at(.0940f,-.0505f),f.q,"AUTO",.0046f,ice);
    print(b,at(-.0840f,-.0398f),f.q,"KM",.0036f,dim*2.6f);
    m.readout=o;
    using L=CabinLive;
    const Quat q=f.q;
    m.live.hands.push_back({o+n*.0012f,q,L::Reads::Rpm,0,top,sweep,-sweep,R-.0010f,1.f,Vec3(1.f,.10f,.02f)});
    m.live.texts.push_back({heart+n*.0024f,q,L::Writes::Gear,.40f,.016f,milk});
    m.live.texts.push_back({at(0,-.0315f,.0024f),q,L::Writes::Kmh,.30f,.0134f,milk});
    m.live.texts.push_back({at(-.1010f,-.0398f,.0020f),q,L::Writes::Range,.130f,.0060f,milk});
    m.live.texts.push_back({at(.0960f,-.0398f,.0020f),q,L::Writes::Clock,.135f,.0062f,milk});
    m.live.bars.push_back({at(-.052f,.0515f,.0020f),at(.052f,.0515f,.0020f),q,L::Reads::Rpm,3000,red_,red_*.88f,15,
        Vec3(.0025f,.0016f,.001f),gold,hot,Vec3(.030f,.022f,.016f)});
    const L::Tells tells[]={L::Tells::Lights,L::Tells::Brake,L::Tells::Abs,L::Tells::Traction};
    for(int i=0;i<4;i++) m.live.lamps.push_back({at((i<2?-.119f:.076f)+.0215f*(i%2)+(i<2?.018f:0),.0330f,.0020f),q,tells[i],.150f});
    // A hand that starts outside the hexagon of the gear.
    patch(m.needle,1,2,-Z,Vec3(1),[](float u,float v){return Vec3((2*u-1)*lerpf(.0019f,.0007f,v),lerpf(.60f,1.f,v),0);});
}
} // namespace arcoCab
namespace arcoCab {
// ---- the dash -------------------------------------------------------------------------
// One wing from door to door. Its edge drops towards the doors, where the glass is low.
float lipY(float x) { return .796f-.045f*smooth((std::fabs(x)-.40f)/.36f); }
float lipZ(float x) { return .648f+.030f*sq(x/.78f); }
Vec3 foot(float x) { return Vec3(x,.816f+.019f*sq(x/.76f),1.494f-.163f*x*x); }     // of the windscreen
Vec3 belt(float z);                     // lower edge of the side glass, with the doors
const float kEnd=.772f;                 // where the doors begin
const float kLeft=-.585f,kRight=-.198f; // the gap for the instruments

void dashboard(Design& d) {
    Mesh& c=d.m.cabin;
    const float g=d.g;
    auto top=[&](float x,float v){
        const Vec3 b=foot(x);
        return Vec3(x,g+lerpf(lipY(x),b.y,v)+.013f*std::sin(PI*v)*(1-sq(sq(x/.80f))),lerpf(lipZ(x),b.z,v));
    };
    // Skin of the top. Behind the hood of the instruments it starts further in.
    auto skin=[&](float x0,float x1,float v0,int n){
        patch(c,n,20,Y,night,[&](float u,float v){return top(lerpf(x0,x1,u),lerpf(v0,1.f,v));});
    };
    skin(-kEnd,kLeft+.038f,0,7); skin(kLeft,kRight,.13f,12); skin(kRight-.034f,kEnd,0,29);
    // Corners in front of the doors, up to the point of the side glass.
    for(float s:{-1.f,1.f}) {
        auto corner=[&](float u,float v){
            const Vec3 a=top(s*lerpf(kEnd,.766f,v),lerpf(.47f,1.f,v));
            const float z=lerpf(1.030f,1.322f,v);
            Vec3 b=z<1.17f?belt(z):lerp(Vec3(.854f,.822f,1.17f),Vec3(.835f,.849f,1.322f),(z-1.17f)/.152f);
            b=Vec3(s*(b.x+.004f),g+b.y-lerpf(.024f,.003f,smooth((z-1.035f)/.06f)),z);
            return lerp(a,b,u);
        };
        patch(c,8,16,Y,night,corner);
        patch(c,8,1,-Z,night,[&](float u,float v){return corner(u,0)-Y*(.080f*v);});
        // Defroster of the side glass: three slots in a hexagon.
        Face f(top(s*.655f,.24f),Quat());
        f.y=normalize(top(s*.655f,.30f)-top(s*.655f,.18f));
        f.n=normalize(cross(f.y,top(.70f,.24f)-top(.61f,.24f)));
        if(s<0) f.n=normalize(cross(f.y,top(-.61f,.24f)-top(-.70f,.24f)));
        if(f.n.y<0) f.n=-f.n;
        f.x=normalize(cross(f.n,f.y));
        f.o+=f.n*.0008f;
        hoop(c,hexa(f.o,f.x,f.y,.034f,.017f),f.n,.004f,.0025f,jet);
        sheet(c,hexa(f.at(0,0,.0004f),f.x,f.y,.031f,.0145f),f.n,ink);
        for(int j=-1;j<=1;j++) plate(c,bar(f.at(-.022f,j*.0078f),f.at(.022f,j*.0078f),f.n,.0013f),f.n,.0020f,.0004f,gun);
    }
    // The defroster along the glass.
    auto slot=[&](float x,float v,float h){return top(x,v)+Y*h;};
    patch(c,36,1,Y,ink,[&](float u,float v){return slot(lerpf(-.52f,.52f,u),.925f+.030f*v,.0012f);});
    for(float v:{.922f,.958f}) line(c,[&](float u){return slot(lerpf(-.525f,.525f,u),v,.0006f);},30,.0026f,jet);
    for(int i=0;i<=40;i++) {
        const float x=lerpf(-.51f,.51f,i/40.f);
        addCyl(c,slot(x,.924f,.0022f),slot(x,.956f,.0022f),.0011f,jet,4);
    }
    // Creases from the vents to the corners of the glass, the middle field with a Y in it.
    for(float s:{-1.f,1.f}) {
        auto crease=[&](float t){return top(s*lerpf(.150f,.470f,t),lerpf(.17f,.905f,t))+Y*.0004f;};
        line(c,crease,24,.0024f,jet);
        for(float e:{-.007f,.007f}) stitches(c,[&](float t){return crease(t)+X*(s*e)+Y*.0008f;},64,.0010f,seam);
        auto fork=[&](float t){return top(s*lerpf(.004f,.235f,t),lerpf(.50f,.905f,t))+Y*.0004f;};
        stitches(c,fork,40,.0010f,seam);
    }
    stitches(c,[&](float t){return top(0,lerpf(.27f,.50f,t))+Y*.0008f;},18,.0010f,seam);

    // What one sees from the seat, from the lip down: a rolled edge, a carbon blade set back,
    // a red bolster, the panel over the knees.
    auto roll=[&](float x,float t){
        const float a=lerpf(HALF_PI,-.72f,t);
        return Vec3(x,g+lipY(x)-.021f+.021f*std::sin(a),lipZ(x)-.021f*std::cos(a));
    };
    auto blade=[&](float x,float t){return Vec3(x,g+lipY(x)-lerpf(.036f,.079f,t),lipZ(x)+lerpf(-.005f,.013f,t));};
    auto bolster=[&](float x,float t){
        const float a=lerpf(1.32f,-1.05f,t);
        return Vec3(x,g+lipY(x)-.150f+.074f*std::sin(a),lipZ(x)+.033f-.058f*std::cos(a));
    };
    auto under=[](float x){return x>.13f?.708f:.775f;};     // the lid of the glove box stands steeper
    auto knees=[&](float x,float t){return lerp(Vec3(x,g+lipY(x)-.213f,lipZ(x)+.012f),Vec3(x,g+.440f,under(x)),t);};
    auto stuffed=[&](float x,float b,float h){      // b: metres down the bolster
        const float t=b/.156f,a=lerpf(1.32f,-1.05f,t);
        return bolster(x,t)+normalize(Vec3(0,std::sin(a)/.074f,-std::cos(a)/.058f))*h;
    };
    const Vec3 toMe=normalize(Y*.45f-Z);
    struct Span {float a,b;int n;};
    for(const Span& p:{Span{-kEnd,kLeft,8},Span{kRight-.002f,-.140f,3},Span{.140f,kEnd,28}}) {
        auto x=[&](float u){return lerpf(p.a,p.b,u);};
        patch(c,p.n,8,toMe,night,[&](float u,float v){return roll(x(u),v);});
        patch(c,p.n,1,-Z-Y,jet,[&](float u,float v){return lerp(roll(x(u),1),blade(x(u),0),v);});
        patch(c,p.n,2,-Z,weave,[&](float u,float v){return blade(x(u),v);});
        patch(c,p.n,12,-Z+Y*.2f,rosso,[&](float u,float v){return bolster(x(u),v);});
        patch(c,p.n,1,Y-Z,jet,[&](float u,float v){return lerp(blade(x(u),1)+Y*.001f,bolster(x(u),0),v);});
        patch(c,p.n,1,-Y-Z*.1f,jet,[&](float u,float v){return lerp(bolster(x(u),1),knees(x(u),0),v);});
        patch(c,p.n,4,-Z-Y*.3f,coal,[&](float u,float v){return knees(x(u),v);});
        for(float e:{.10f,.16f}) stitches(c,[&](float t){return roll(x(t),e+.36f)-Z*.0005f;},int((p.b-p.a)/.009f),.0010f,seam);
        if(p.b<.2f) for(float e:{.24f,.29f}) stitches(c,[&](float t){return bolster(x(t),e)-Z*.0005f;},int((p.b-p.a)/.009f),.0010f,thread);
        line(c,[&](float t){return blade(x(t),.93f)-Z*.0010f;},p.n*2,.0014f,gun);
    }
    // The squares of the seats again in front of the passenger, between two welts.
    quilt(c,[&](float a,float b,float h){return stuffed(a,b,h+.0010f);},.198f,.0105f,9,3,.045f,.0070f,-Z+Y*.2f,rosso,thread);
    for(float x:{.198f,.603f}) line(c,[&](float t){return stuffed(x,lerpf(.002f,.154f,t),.0012f);},14,.0028f,thread);
    for(float b:{.0105f,.1455f}) line(c,[&](float t){return stuffed(lerpf(.198f,.603f,t),b,.0008f);},24,.0022f,thread);
    // Under the instruments only a slim bolster is left for the column to pass.
    patch(c,16,8,-Z+Y*.2f,coal,[&](float u,float v){
        const float a=lerpf(1.32f,-1.05f,v),x=lerpf(kLeft,kRight,u);
        return Vec3(x,g+.6100f+.034f*std::sin(a),lipZ(x)+.033f-.050f*std::cos(a));
    });
    patch(c,16,4,-Z-Y*.3f,coal,[&](float u,float v){return knees(lerpf(kLeft,kRight,u),v);});
    // Closed below and at the ends.
    patch(c,24,4,-Y,jet,[&](float u,float v){const float x=lerpf(-kEnd,kEnd,u);return Vec3(x,g+.440f-.010f*v,lerpf(under(x),.965f,v));});
    for(float s:{-1.f,1.f}) {
        auto side=[&](float t){
            const float x=s*kEnd;
            return t<.25f?roll(x,t*4):t<.40f?blade(x,(t-.25f)/.15f):t<.75f?bolster(x,(t-.40f)/.35f):knees(x,(t-.75f)*4);
        };
        patch(c,32,2,X*s,jet,[&](float u,float v){const Vec3 p=side(u);return lerp(p,Vec3(p.x,p.y,1.12f),v);});
        // The same section closes both wings beside the hood.
        const float e=s<0?kRight-.002f:kLeft;
        patch(c,32,1,-X*-s,coal,[&](float u,float v){
            Vec3 p=side(u);
            const float low=lipY(e)-lipY(s*kEnd),near_=lipZ(e)-lipZ(s*kEnd);
            p=Vec3(e,p.y+low,p.z+near_);
            return lerp(p,Vec3(e,p.y,.760f),v);
        });
    }

    // Lid of the glove box: a facet with cut corners, its latch a hexagon.
    {
        const Vec3 a=knees(.46f,.10f),b=knees(.46f,.90f),y=normalize(a-b),n=normalize(cross(X,y));
        const Vec3 o=(a+b)*.5f+n*.0012f;
        const float h=length(a-b)*.5f;
        const Vec3 out=n.z<0?n:-n;
        plate(c,octa(o,X,y,.232f,h,.030f),out,.0060f,.0040f,rosso);
        const Poly in=octa(o+out*.0062f,X,y,.214f,h-.018f,.026f);
        for(size_t i=0;i<8;i++) stitches(c,[&](float t){return lerp(in[i],in[(i+1)%8],t);},std::max(2,int(length(in[i]-in[(i+1)%8])/.009f)),.0009f,thread);
        plate(c,hexa(o+y*(h*.42f)+out*.006f,X,y,.026f,.0125f),out,.0040f,.0025f,gun);
        plate(c,hexa(o+y*(h*.42f)+out*.0100f,X,y,.019f,.0080f),out,.0010f,.0008f,piano);
    }
    // Small raised hexagons in the carbon in front of the passenger, one row, filling up.
    for(int i=0;i<15;i++) {
        const float x=.232f+.0225f*i;
        const Vec3 a=blade(x,.46f),n=normalize(cross(blade(x,.1f)-blade(x,.9f),X))*1.f;
        const Vec3 out=n.z<0?n:-n;
        const float r=.0078f-.00028f*i;
        plate(c,hexa(a+out*.0004f,X,normalize(blade(x,0)-blade(x,1)),r,r*.87f,.5f),out,.0022f,.0012f,i<3?gun:jet);
    }

    // Vents at both ends, set into angular pods and turned to the seats.
    for(float s:{-1.f,1.f}) {
        const Face f(Vec3(s*.676f,g+.718f,.628f),Quat::rotY(s*.34f)*Quat::rotX(.10f));
        const Poly mouth=hexa(f.o,f.x,f.y,.079f,.047f,.60f);
        Poly back;      // its roof runs out in the skin of the dash
        for(const Vec3& p:mouth) {
            const float z=p.z+.130f,v=(z-lipZ(p.x))/(foot(p.x).z-lipZ(p.x));
            back.push_back(Vec3(p.x,p.y>f.o.y+.01f?top(p.x,v).y-.0015f:p.y+.004f,z));
        }
        wall(c,mouth,back,Vec3(0,0,0),1,night);
        hoop(c,mouth,f.n,.0145f,.0070f,coal);
        frame(c,inset(mouth,.012f),hexa(f.at(0,0,.0010f),f.x,f.y,.0630f,.0345f),f.n,jet);
        vent(c,Face(f.at(0,0,.0010f),f.q),.0630f,.0345f);
        const Poly e=inset(mouth,.0065f);
        for(size_t i=0;i<6;i++) stitches(c,[&](float t){return lerp(e[i],e[(i+1)%6],t)+f.n*.0072f;},int(length(e[i]-e[(i+1)%6])/.009f),.0009f,seam);
    }
}

// Hood over the display: seven facets, a sharp lip, falling into the dash.
void hood(Design& d) {
    Mesh& c=d.m.cabin;
    const float g=d.g,x0=d.cab.wheelHub.x;
    auto ring_=[&](std::initializer_list<Vec3> half){       // right half, from below; mirrored
        Poly p;
        for(const Vec3& q:half) p.push_back(Vec3(x0+q.x,g+q.y,q.z));
        for(auto i=half.end();i!=half.begin();) {--i;p.push_back(Vec3(x0-i->x,g+i->y,i->z));}
        return p;
    };
    const Poly lip=ring_({{.190f,.622f,.655f},{.186f,.742f,.646f},{.138f,.803f,.628f},{.040f,.811f,.622f}});
    const Poly mid=ring_({{.193f,.640f,.760f},{.190f,.764f,.760f},{.132f,.836f,.752f},{.034f,.846f,.748f}});
    const Poly end=ring_({{.193f,.690f,1.06f},{.176f,.778f,1.06f},{.100f,.812f,1.09f},{.026f,.818f,1.12f}});
    const Poly in =ring_({{.178f,.624f,.652f},{.174f,.738f,.644f},{.131f,.795f,.627f},{.038f,.802f,.621f}});
    const Poly bed=ring_({{.160f,.628f,.682f},{.158f,.728f,.716f},{.120f,.763f,.728f},{.036f,.766f,.729f}});
    const Vec3 none(0,0,0);
    wall(c,lip,mid,none,1,coal,false);
    wall(c,mid,end,none,1,night,false);
    wall(c,lip,in,-Z,0,weave,false);
    wall(c,in,bed,none,-1,jet,false);
    // Thread along the facets and the lip.
    for(size_t i=0;i+1<lip.size();i++) {
        const Vec3 a=lerp(lip[i],mid[i],.10f),b=lerp(lip[i+1],mid[i+1],.10f),up=normalizeSafe((a+b)*.5f-(middle(lip)+Y*-.02f),Y)*.0008f;
        stitches(c,[&](float t){return lerp(a,b,t)+up;},std::max(3,int(length(a-b)/.0095f)),.0010f,seam);
        line(c,[&](float t){return lerp(lip[i],lip[i+1],t);},1,.0016f,jet);
    }
    for(size_t i=1;i+1<lip.size();i++) line(c,[&](float t){return lerp(lip[i],mid[i],t);},1,.0013f,jet);
    // Under the display the panel comes forward to the column, with the keys for lamps and menu.
    const Poly sill={Vec3(x0-.178f,g+.624f,.652f),Vec3(x0-.160f,g+.629f,.683f),Vec3(x0+.160f,g+.629f,.683f),Vec3(x0+.178f,g+.624f,.652f)};
    sheet(c,sill,Y-Z*.4f,jet);
    for(float s:{-1.f,1.f}) {
        const Face f(Vec3(x0+s*.1865f-s*.004f,g+.690f,.6485f),Quat::rotX(.0f));
        for(int j=0;j<3;j++) plate(c,hexa(f.at(0,(j-1)*.026f),f.x,f.y,.0068f,.0105f,.5f),f.n,.0040f,.0018f,j==0?gun:piano);
    }
}
} // namespace arcoCab
namespace arcoCab {
// ---- the middle: vents, the slope with the screen, the tunnel ------------------------
const Vec3 kSlope(0,.752f,.628f);       // its upper end; it falls at 50 degrees
const float kTilt=.873f,kLong=.444f;
void screen(CarBody::CityModel& m,const Face& f,float w,float h) {
    Mesh& b=m.glow;
    const Vec3 n=f.n;
    auto rect=[&](float x,float y,float a,float e,Vec3 col,float up=.0006f){
        sheet(b,{f.at(x-a,y-e,up),f.at(x+a,y-e,up),f.at(x+a,y+e,up),f.at(x-a,y+e,up)},n,col);
    };
    auto rim=[&](const Poly& p,float r,Vec3 col){for(size_t i=0;i<p.size();i++) stroke(b,n,p[i],p[(i+1)%p.size()],r,col);};
    rect(0,0,w,h,glass,0);
    // Status line: clock in the middle.
    rect(0,h-.0125f,w,.0004f,dim);
    print(b,f.at(-w+.006f,h-.0066f,.001f),f.q,"LTE",.0040f,dim*2.4f,-1);
    for(int i=0;i<4;i++) rect(w-.018f+i*.0035f,h-.0085f+i*.0007f,.0010f,.0012f+i*.0007f,milk*.7f);
    m.live.texts.push_back({f.at(0,h-.0065f,.0016f),f.q,CabinLive::Writes::Clock,.140f,.0064f,milk});
    // Seven hexagons: the main menu.
    const float r=.0225f,dy=.0400f;
    const Vec3 mid=f.at(0,.0235f,.0010f);
    const char* names[]={"CAR","NAVI","MEDIA","PHONE","TRIP","SOUND","SETUP"};
    for(int i=0;i<7;i++) {
        const float a=HALF_PI+(i-1)*PI/3;
        const Vec3 o=i?mid+(f.x*std::cos(a)+f.y*std::sin(a))*dy*1.03f:mid;
        const Poly p=hexa(o,f.x,f.y,r,r*.866f,.5f);
        sheet(b,p,n,i?Vec3(.016f,.020f,.026f):Vec3(.115f,.034f,.004f));
        for(size_t k=0;k<6;k++) stroke(b,n,p[k]+n*.0003f,p[(k+1)%6]+n*.0003f,.0009f,i?dim*1.2f:gold);
        print(b,o-f.y*.0085f+n*.0006f,f.q,names[i],.0042f,i?milk*.75f:milk);
        // One sign each out of a few strokes.
        auto s=[&](float x0,float y0,float x1,float y1,Vec3 col=milk){
            stroke(b,n,o+f.x*x0*.001f+f.y*y0*.001f+n*.0006f,o+f.x*x1*.001f+f.y*y1*.001f+n*.0006f,.0011f,col);
        };
        switch(i) {
        case 0: s(-10,1,-7,5);s(-7,5,-1,8);s(-1,8,4,7);s(4,7,10,4);s(10,4,10,1);s(10,1,-10,1);break;     // a wedge on wheels
        case 1: s(0,10,-5,0);s(-5,0,0,3);s(0,3,5,0);s(5,0,0,10);break;
        case 2: s(-3,1,-3,9);s(-3,9,4,10);s(4,10,4,2);s(-5,1,-3,1);s(2,2,4,2);break;
        case 3: s(-3,0,-3,10);s(-3,10,3,10);s(3,10,3,0);s(3,0,-3,0);s(-1,2,1,2);break;
        case 4: s(-6,1,-1,10);s(6,1,1,10);s(0,2,0,4);s(0,6,0,8);break;
        case 5: for(int k=-2;k<=2;k++) s(k*3.f,5.f-(k%2?2:4),k*3.f,5.f+(k%2?2:4));break;
        default: for(int k=0;k<3;k++) {s(-6,2+k*3.5f,6,2+k*3.5f,dim*2);s(-3.f+k*3,1+k*3.5f,-3.f+k*3,3+k*3.5f);} break;
        }
    }
    // Climate: two temperatures, the fan between them.
    rect(0,-.0420f,w-.004f,.0004f,dim);
    for(float s:{-1.f,1.f}) {
        print(b,f.at(s*.050f,-.0555f,.001f),f.q,"21",.0112f,milk);
        stroke(b,n,f.at(s*.050f-.0070f,-.0660f,.001f),f.at(s*.050f+.0070f,-.0660f,.001f),.0014f,s<0?ice:hot);
    }
    for(int i=0;i<7;i++) rect(-.0195f+i*.0065f,-.0585f+i*.0006f,.0020f,.0020f+i*.0006f,i<4?ice:dim);
    print(b,f.at(0,-.0490f,.001f),f.q,"AUTO",.0044f,milk*.8f);
    rect(0,-.0725f,w-.004f,.0004f,dim);
    // Bottom row of touch fields.
    const char* low[]={"A/C","DEF","LIFT","MENU"};
    for(int i=0;i<4;i++) {
        const float x=(i-1.5f)*.0345f;
        rect(x,-.0830f,.0152f,.0068f,Vec3(.018f,.022f,.028f));
        print(b,f.at(x,-.0830f,.0012f),f.q,low[i],.0046f,i==0?ice:milk*.75f);
    }
}
void middlePart(Design& d) {
    CarBody::CityModel& m=d.m;
    Mesh &c=m.cabin,&b=m.glow;
    const float g=d.g;
    // Pod of the two vents, a wedge growing out of the dash.
    {
        const Quat q=Quat::rotX(.24f);
        const Face f(Vec3(0,g+.7985f,.6225f),q);
        auto front=[&](float k,float h){
            return Poly{f.at(.1600f*k,-.045f*k,h),f.at(.1540f*k,.004f*k,h),f.at(.1180f*k,.0400f*k,h),
                        f.at(-.1180f*k,.0400f*k,h),f.at(-.1540f*k,.004f*k,h),f.at(-.1600f*k,-.045f*k,h)};
        };
        const Poly a=front(1,0);
        const Poly e={{.165f,g+.700f,.96f},{.150f,g+.785f,.98f},{.095f,g+.806f,1.00f},{-.095f,g+.806f,1.00f},{-.150f,g+.785f,.98f},{-.165f,g+.700f,.96f}};
        wall(c,a,e,Vec3(0,0,0),1,night,false);
        hoop(c,a,f.n,.0060f,.0035f,weave);
        const Poly o=inset(a,.004f);
        const Vec3 up=(o[2]+o[3])*.5f,down=(o[5]+o[0])*.5f;
        for(float s:{-1.f,1.f}) {
            const Vec3 at=f.at(s*.0750f,-.0015f,.0012f);
            frame(c,s>0?Poly{o[0],o[1],o[2],up,down}:Poly{down,up,o[3],o[4],o[5]},hexa(at,f.x,f.y,.0640f,.0330f),f.n,jet);
        }
        for(size_t i=0;i<5;i++) {
            const Vec3 up=normalizeSafe((a[i]+a[i+1])*.5f-f.o,Y)*.0008f;
            const Vec3 p=lerp(a[i],e[i],.03f),r=lerp(a[i+1],e[i+1],.03f);
            stitches(c,[&](float t){return lerp(p,r,t)+up;},int(length(p-r)/.0095f),.0010f,seam);
        }
        for(size_t i=1;i<5;i++) line(c,[&](float t){return lerp(a[i],e[i],t*.75f)+Y*.0004f;},1,.0014f,jet);
        for(float s:{-1.f,1.f}) vent(c,Face(f.at(s*.0750f,-.0015f,.0012f),q),.0640f,.0330f);
        // Hazard lights: a small red key under the meeting point of the two.
        const Face k(f.at(0,.0195f,.0014f),q);
        plate(c,{k.at(-.0150f,.0110f),k.at(.0150f,.0110f),k.at(.0060f,-.0075f),k.at(-.0060f,-.0075f)},k.n,.0046f,.0020f,jet);
        for(int i=0;i<3;i++) {
            auto p=[&](int j){return k.at(.0052f*std::sin(TWO_PI*j/3),.0040f+.0050f*std::cos(TWO_PI*j/3),.0052f);};
            stroke(b,k.n,p(i),p(i+1),.0010f,hot);
        }
    }
    const Face f(Vec3(0,g+kSlope.y,kSlope.z),Quat::rotX(kTilt));
    auto half=[](float s){return lerpf(.150f,.128f,smooth(s/kLong));};
    auto at=[&](float x,float s,float h=0){return f.at(x,-s,h);};
    // Bed of the slope and the hard plate on it with cut corners.
    patch(c,2,14,f.n,coal,[&](float u,float v){return at((2*u-1)*half(v*kLong),v*kLong,0);});
    const Poly deck={at(.100f,.006f),at(.112f,.022f),at(.112f,.232f),at(.100f,.262f),at(.100f,.400f),at(.082f,.428f),
                     at(-.082f,.428f),at(-.100f,.400f),at(-.100f,.262f),at(-.112f,.232f),at(-.112f,.022f),at(-.100f,.006f)};
    // Not convex, but every corner is seen from its middle.
    plate(c,deck,f.n,.0070f,.0035f,weave);
    // The portrait screen stands a little out of it.
    const float w=.0750f,h=.0960f;
    const Face s0(at(0,.124f,.0070f),f.q);
    plate(c,octa(s0.o,f.x,f.y,w+.013f,h+.013f,.014f),f.n,.0085f,.0040f,piano);
    hoop(m.metal,octa(s0.at(0,0,.0085f),f.x,f.y,w+.0075f,h+.0075f,.0085f),f.n,.0030f,.0014f,steel);
    screen(m,Face(s0.at(0,0,.0092f),f.q),w,h);

    // Below it: four keys, the start button under its flap, the gear keys beside it.
    const char* row[]={"STAB","LIFT","DAMP","TRAC"};
    for(int i=0;i<4;i++) hexKey(c,b,Face(at(0,.262f,.0070f),f.q),(i-1.5f)*.0445f,0,.0205f,.0125f,row[i],i==2?gold:milk*.8f);
    {
        const Face k(at(0,.336f,.0070f),f.q);
        const Poly pit=hexa(k.o,f.y,f.x,.0360f,.0330f,.5f);
        hoop(c,pit,k.n,.0060f,.0050f,gun);
        sheet(c,inset(pit,.004f),k.n,jet);
        addCyl(c,k.at(0,0,0),k.at(0,0,.0070f),.0165f,piano,28);
        disc(c,k.at(0,0,.0070f),k.n,.0165f,piano,28);
        sweepArc(k.at(0,0,.0070f),k.n,k.x,k.y,.0140f,0,TWO_PI,30,.0010f,.0012f,steel,m.metal);
        print(b,k.at(0,.0032f,.0078f),k.q,"START",.0044f,milk);
        print(b,k.at(0,-.0038f,.0078f),k.q,"STOP",.0040f,hot);
        // The flap stands open on its hinge at the upper side: a red bridge with a cut-out.
        const Face o(k.at(0,.0300f,.0060f),f.q*Quat::rotX(-1.05f));
        auto leaf=[&](float up){return Poly{o.at(.0235f,.000f,up),o.at(.0250f,.030f,up),o.at(.0140f,.046f,up),o.at(-.0140f,.046f,up),o.at(-.0250f,.030f,up),o.at(-.0235f,.000f,up)};};
        plate(c,leaf(.0015f),o.n,.0030f,.0030f,flame);
        plate(c,leaf(.0015f),-o.n,.0030f,.0030f,flame);
        for(float s:{-1.f,1.f}) plate(c,{o.at(s*.0235f,0,.004f),o.at(s*.0250f,.030f,.004f),o.at(s*.0200f,.030f,.004f),o.at(s*.0185f,0,.004f)},o.n,.0080f,.0014f,flame);
        addCyl(c,k.at(-.0270f,.0300f,.0060f),k.at(.0270f,.0300f,.0060f),.0034f,gun,14);
        for(float s:{-1.f,1.f}) disc(m.metal,k.at(s*.0270f,.0300f,.0060f),k.x*s,.0034f,steel,14);
        // Gears by key: R, P and M.
        for(float s:{-1.f,1.f}) {
            const Face e(at(s*.0670f,.336f,.0070f),f.q);
            hexKey(c,b,e,0,.0170f,.0200f,.0140f,s<0?"R":"M",s<0?hot:milk,1.5f);
            hexKey(c,b,e,0,-.0170f,.0200f,.0140f,s<0?"P":"EPB",milk,s<0?1.5f:1.05f);
        }
    }
    // The three moods of the car, a rocker with a light over each.
    {
        const Face k(at(0,.402f,.0070f),f.q);
        plate(c,{k.at(.070f,.010f),k.at(.060f,-.012f),k.at(-.060f,-.012f),k.at(-.070f,.010f)},k.n,.0060f,.0030f,piano);
        const char* mood[]={"ROAD","SPORT","TRACK"};
        for(int i=0;i<3;i++) {
            const float x=(i-1)*.038f;
            plate(c,octa(k.at(x,-.001f,.0060f),k.x,k.y,.0160f,.0072f,.004f),k.n,.0030f,.0020f,jet);
            print(b,k.at(x,-.0010f,.0094f),k.q,mood[i],.0046f,i==1?gold:milk*.6f);
        }
    }

    // Rails down both sides, on along the tunnel: carbon over red leather.
    const float back=-.315f;
    const Vec3 low=at(0,kLong);     // about .467 high at z .288
    auto spine=[&](float s,float t){        // t 0..1 down the slope, 1..2 along the tunnel
        if(t<=1) return at(s*half(t*kLong),t*kLong);
        const float k=t-1;
        return Vec3(s*lerpf(.128f,.122f,k),low.y-.016f*smooth(k*3),lerpf(low.z,back,k));
    };
    auto across=[&](float t){return t<=1?f.n:normalize(lerp(f.n,Y,smooth((t-1)*5)));};
    for(float s:{-1.f,1.f}) {
        auto edge=[&](float t,float in,float up){return spine(s,t)-X*(s*in)+across(t)*up;};
        const int n=44;
        auto strip=[&](float in0,float up0,float in1,float up1,Vec3 out,Vec3 col){
            patch(c,n,1,out,col,[&](float u,float v){return edge(2*u,lerpf(in0,in1,v),lerpf(up0,up1,v));});
        };
        strip(-.004f,-.004f,.001f,.013f,X*s,weave);
        strip(.001f,.013f,.013f,.016f,Y-Z*.6f,weave);
        strip(.013f,.016f,.022f,.001f,X*-s+Y*.4f,weave);
        line(c,[&](float t){return edge(2*t,.0232f,.0012f);},n,.0014f,seam);
        // Flank down to the floor. The dash and the seat cover its ends.
        auto flank=[&](float t,float v){
            const Vec3 a=edge(t,-.003f,-.004f);
            return Vec3(a.x+s*(.010f*std::sin(PI*v)-.004f*v),lerpf(a.y,g+.150f,v),a.z);
        };
        patch(c,36,8,X*s,coal,[&](float u,float v){return flank(2*u,v);});
        patch(c,12,6,X*s,jet,[&](float u,float v){return Vec3(s*.148f,lerpf(g+.700f,g+.150f,v),lerpf(.600f,.965f,u));});
        // Knee pad: red squares that follow the slope, in a welt.
        const float q=.046f;
        auto on=[&](float a,float b,float h){       // a along the slope, b down from the rail
            const float t=(a+b*.55f)/kLong;
            const Vec3 e=edge(t,-.003f,-.004f);
            return flank(t,b/(e.y-g-.150f))+X*(s*(h+.0010f));
        };
        quilt(c,on,.130f,.030f,5,3,q,.0075f,X*s,rosso,thread);
        for(int e=0;e<4;e++) line(c,[&](float t){return e<2?on(.130f+t*5*q,.030f+e*3*q,.0010f):on(.130f+(e-2)*5*q,.030f+t*3*q,.0010f);},10,.0030f,coal);
    }

    // The tunnel: switches of the windows, a tray, the armrest.
    const float tray0=(low.z-.196f)/(low.z-back),tray1=(low.z-.020f)/(low.z-back);
    auto lid=[&](float u,float v){return lerp(spine(-1,1+v),spine(1,1+v),u)+Y*.0006f;};
    patch(c,4,10,Y,coal,[&](float u,float v){return lid(u,v*tray0);});
    patch(c,4,14,Y,coal,[&](float u,float v){return lid(u,lerpf(tray1,1,v));});
    const float y0=low.y-.0100f;
    {
        const Face k(Vec3(0,y0+.0060f,.232f),Quat::rotX(1.44f));
        plate(c,hexa(k.o,k.x,k.y,.094f,.032f,.72f),k.n,.0060f,.0035f,piano);
        for(int i=0;i<4;i++) {
            const float x=(i-1.5f)*.0385f;
            const Face t(k.at(x,0,.0060f),k.q*Quat::rotX(i%3?.16f:-.12f));
            plate(c,octa(t.o,t.x,t.y,.0135f,.0190f,.005f),t.n,.0085f,.0045f,i%3?jet:gun);
            addBox(b,t.at(0,.0070f,.0087f),{.0042f,.0006f,.0003f},t.q,milk*.7f);
        }
    }
    {
        const Vec3 o(0,low.y-.0145f,.108f);
        const Poly tray=octa(o,X,Z,.083f,.072f,.026f);
        hoop(c,tray,Y,.008f,.0060f,gun);
        frame(c,{lid(0,tray0),lid(1,tray0),lid(1,(tray0+tray1)*.5f),lid(1,tray1),lid(0,tray1),lid(0,(tray0+tray1)*.5f)},inset(tray,.004f),Y,coal);
        well(c,inset(tray,.007f),Y,.030f,jet,carpet);
        for(int i=0;i<9;i++) for(int j=0;j<5;j++) {     // rubber mat with hexagons
            const float x=(i-4)*.0165f,z=(j-2)*.0190f+(i&1?.0095f:0);
            if(std::fabs(x)+std::fabs(z)<.098f && std::fabs(z)<.052f) plate(c,hexa(o+Vec3(x,-.0298f,z),X,Z,.0088f,.0076f,.5f),Y,.0026f,.0014f,weave);
        }
    }
    {
        // Armrest: a pillow with two rows of squares, black flanks.
        auto pillow=[&](float a,float e,float h){       // a across, e from the front
            const float x=a/.092f,t=e/.300f;
            return Vec3(a,low.y+.030f+.012f*t-.010f*sq(sq(x))+h,.020f-e);
        };
        quilt(c,pillow,-.092f,.010f,4,6,.046f,.0070f,Y,rosso,thread);
        const Vec3 n0(0,0,0);
        auto edge=[&](float y){return Poly{Vec3(.094f,y,.020f),Vec3(.112f,y-.012f,.002f),Vec3(.112f,y-.006f,back+.012f),Vec3(-.112f,y-.006f,back+.012f),Vec3(-.112f,y-.012f,.002f),Vec3(-.094f,y,.020f)};};
        const Poly t=edge(low.y+.031f),l=shift(edge(low.y+.031f),Y*-.052f);
        wall(c,l,t,n0,1,coal);
        sheet(c,t,Y,coal);
        for(size_t i=0;i<6;i++) if(i!=2) line(c,[&](float u){return lerp(t[i],t[(i+1)%6],u);},1,.0022f,seam);
        plate(c,hexa(Vec3(0,low.y+.013f,.0175f),X,Y,.030f,.0105f),-Z,.0050f,.0030f,gun);
    }
}
} // namespace arcoCab
namespace arcoCab {
// ---- seats: a thin carbon shell with red squares and black bolsters -------------------
void bucket(Mesh& c,Vec3 h,float inboard) {     // h: the hip; inboard: the side of the tunnel
    const float p=.046f;
    // Back. v runs from the crease to the top of the head, .71 m.
    const float tall=.710f;
    auto half=[](float v){return keys(v,{{0.f,.205f},{.12f,.219f},{.30f,.232f},{.50f,.236f},{.62f,.222f},{.72f,.172f},{.80f,.136f},{.92f,.126f},{1.f,.104f}});};
    auto spine=[&](float v){
        const float y=tall*v-.012f;
        return Vec3(h.x,h.y+y,h.z-.050f-.206f*y+.030f*smooth((v-.70f)/.22f));
    };
    auto swell=[](float v){return keys(v,{{0.f,.052f},{.15f,.082f},{.34f,.088f},{.50f,.074f},{.64f,.052f},{.76f,.020f},{.88f,.012f},{1.f,.004f}});};
    auto back=[&](float u,float v){
        const float a=std::fabs(u),t=saturate((a-.50f)/.50f);
        const float bump=t<.58f?smooth(t/.58f):1-.80f*sq((t-.58f)/.42f);
        Vec3 q=spine(v);
        q.x+=u*half(v);
        q.z+=swell(v)*bump-.012f*sq(sq(v))*sq(u);
        return q;
    };
    auto shell=[&](float u,float v){
        Vec3 q=spine(v);
        q.x+=u*(half(v)+.007f);
        q.z+=-.058f+.030f*sq(sq(u))*(1-.6f*v)+(swell(v)*.20f)*sq(sq(u))-.012f*std::sin(PI*v);
        return q;
    };
    // The leather in three fields so that the colour changes on a seam.
    for(float s:{-1.f,1.f}) patch(c,14,40,Z+Y*.1f-X*(s*.15f),coal,[&](float u,float v){return back(s*lerpf(.50f,1.f,u),v);});
    patch(c,10,40,Z+Y*.1f,coal,[&](float u,float v){return back(lerpf(-.50f,.50f,u),v);});
    // Edges: carbon lip from leather to shell, all round.
    for(float s:{-1.f,1.f}) {
        patch(c,40,3,X*s,weave,[&](float u,float v){return lerp(back(s,u),shell(s,u),v)+X*(s*.005f*std::sin(PI*v));});
        line(c,[&](float t){return back(s,t)+X*(s*.0010f);},40,.0034f,rosso);
    }
    patch(c,16,3,Y,weave,[&](float u,float v){return lerp(back(2*u-1,1),shell(2*u-1,1),v)+Y*(.006f*std::sin(PI*v));});
    line(c,[&](float t){return back(2*t-1,1)+Y*.001f;},14,.0034f,rosso);
    patch(c,20,40,-Z,weave,[&](float u,float v){return shell(2*u-1,v);});
    // Squares over the spine, up to the shoulders.
    auto on=[&](float a,float b,float lift){        // metres across, metres up from the crease
        const float v=b/tall;
        Vec3 q=back(a/half(v),v);
        return q+Vec3(0,.2018f,.9794f)*(lift+.0012f);
    };
    quilt(c,on,-2.5f*p,.030f,5,9,p,.0085f,Z+Y*.1f,rosso,thread);
    // Two seams over each bolster, its red welt where it meets the squares.
    for(float s:{-1.f,1.f}) {
        line(c,[&](float t){return back(s*.50f,lerpf(.03f,.68f,t))+Z*.0010f;},30,.0026f,rosso);
        for(float e:{.735f,.790f}) stitches(c,[&](float t){return back(s*e,lerpf(.05f,.70f,t))+Z*.0009f;},46,.0010f,seam);
        for(float v:{.26f,.50f}) line(c,[&](float t){return back(s*lerpf(.50f,1.f,t),v)+Z*.0004f;},12,.0011f,jet);
    }
    // Slots for a harness and the pad of the head.
    for(float s:{-1.f,1.f}) {
        const Vec3 o=back(s*.36f,.700f)+Z*.0014f,y=normalize(back(s*.36f,.73f)-back(s*.36f,.67f)),n=normalize(cross(y,X));
        const Vec3 out=n.z>0?n:-n;
        const Poly e=octa(o,X,y,.036f,.0135f,.007f);
        hoop(c,e,out,.0060f,.0050f,gun);
        sheet(c,shift(inset(e,.004f),out*.0008f),out,ink);
    }
    {
        const Vec3 o=back(0,.868f)+Z*.001f,y=normalize(back(0,.93f)-back(0,.80f)),n=normalize(cross(y,X));
        const Vec3 out=n.z>0?n:-n;
        const Poly e={o+X*.086f+y*.046f,o+X*.060f+y*.060f,o-X*.060f+y*.060f,o-X*.086f+y*.046f,o-X*.094f-y*.020f,o-X*.064f-y*.056f,o+X*.064f-y*.056f,o+X*.094f-y*.020f};
        pillow(c,e,out,.0170f,.0200f,rosso);
        const Poly in=shift(inset(e,.0205f),out*.0178f);
        for(size_t i=0;i<8;i++) stitches(c,[&](float t){return lerp(in[i],in[(i+1)%8],t);},int(length(in[i]-in[(i+1)%8])/.009f)+1,.0009f,thread);
        // Embossed: a hexagon with a Y.
        const Poly m=hexa(o+out*.0196f,X,y,.0190f,.0165f,.5f);
        for(size_t i=0;i<6;i++) line(c,[&](float t){return lerp(m[i],m[(i+1)%6],t);},1,.0011f,thread);
        for(int k=0;k<3;k++) {const float a=HALF_PI+PI/3+k*TWO_PI/3;const Vec3 q=o+out*.0197f;line(c,[&](float t){return q+(X*std::cos(a)+y*std::sin(a))*(.0135f*t);},1,.0011f,thread);}
    }

    // Cushion, from the crease to the knees.
    const float deep=.455f;
    auto wide=[](float v){return keys(v,{{0.f,.204f},{.2f,.216f},{.55f,.226f},{.85f,.220f},{1.f,.196f}});};
    auto seat=[&](float u,float v){
        const float a=std::fabs(u),t=saturate((a-.52f)/.48f);
        const float bump=t<.55f?smooth(t/.55f):1-.85f*sq((t-.55f)/.45f);
        const float lift=keys(v,{{0.f,.050f},{.3f,.058f},{.7f,.044f},{1.f,.010f}});
        const float nose=smooth((v-.86f)/.14f);
        return Vec3(h.x+u*wide(v),h.y-.014f+.034f*v*v+lift*bump-.052f*nose*nose,h.z-.060f+deep*v-.010f*nose*sq(u));
    };
    for(float s:{-1.f,1.f}) patch(c,14,30,Y-X*(s*.15f)+Z*.1f,coal,[&](float u,float v){return seat(s*lerpf(.52f,1.f,u),v);});
    patch(c,10,30,Y+Z*.2f,coal,[&](float u,float v){return seat(lerpf(-.52f,.52f,u),v);});
    auto pan=[&](float a,float b,float lift){const float v=b/deep;return seat(a/wide(v),v)+Y*(lift+.0012f);};
    quilt(c,pan,-2.5f*p,.024f,5,8,p,.0085f,Y+Z*.05f,rosso,thread);
    for(float s:{-1.f,1.f}) {
        line(c,[&](float t){return seat(s*.52f,lerpf(.03f,.92f,t))+Y*.0010f;},24,.0026f,rosso);
        for(float e:{.735f,.790f}) stitches(c,[&](float t){return seat(s*e,lerpf(.04f,.90f,t))+Y*.0009f;},34,.0010f,seam);
        // Shell under it: comes up to the leather at the sides.
        patch(c,24,6,X*s,weave,[&](float u,float v){
            const Vec3 a=seat(s,u);
            return Vec3(a.x+s*(.008f*std::sin(PI*v)-.045f*v*v),lerpf(a.y,h.y-.118f+.022f*u,v),a.z);
        });
        line(c,[&](float t){return seat(s,t)+X*(s*.001f);},24,.0032f,rosso);
    }
    patch(c,14,6,Z-Y*.1f,weave,[&](float u,float v){
        const Vec3 a=seat(2*u-1,1);
        return Vec3(lerpf(a.x,h.x+(2*u-1)*.152f,v),lerpf(a.y,h.y-.096f,v),a.z+.010f*std::sin(PI*v)-.030f*v*v);
    });
    // A tongue of the shell in front, with the cut of a hexagon.
    const Face k(seat(0,1)+Vec3(0,-.036f,.0040f),Quat::rotY(PI));
    plate(c,hexa(k.o,X,Y,.062f,.0150f,.70f),Z,.0060f,.0035f,gun);
    sheet(c,hexa(k.o+Z*.0062f,X,Y,.050f,.0090f,.70f),Z,jet);
    // Rails and the box that carries it.
    pad(c,{h.x,h.y-.150f,h.z+.130f},{.150f,.040f,.190f},.012f,jet);
    for(float s:{-1.f,1.f}) {
        pad(c,{h.x+s*.158f,h.y-.196f,h.z+.140f},{.018f,.018f,.250f},.005f,gun);
        pad(c,{h.x+s*.158f,h.y-.178f,h.z+.140f},{.011f,.006f,.262f},.003f,steel);
    }
    // Switches on the outer flank, the buckle on the inner one.
    const float o=-inboard;
    {
        const Vec3 q=Vec3(h.x+o*.224f,h.y-.052f,h.z+.200f);
        plate(c,{q+Vec3(0,.018f,-.066f),q+Vec3(0,.018f,.050f),q+Vec3(0,.000f,.070f),q+Vec3(0,-.018f,.050f),q+Vec3(0,-.018f,-.066f),q+Vec3(0,.000f,-.082f)},X*o,.0080f,.0040f,piano);
        for(float z:{-.040f,.022f}) plate(c,octa(q+Vec3(o*.0080f,0,z),Z,Y,.021f,.0065f,.003f),X*o,.0055f,.0025f,gun);
    }
    const Vec3 r(h.x+inboard*.222f,h.y-.040f,h.z-.028f);
    const Quat tip=Quat::rotX(.20f);
    pad(c,r-Y*.030f,{.008f,.050f,.014f},.004f,jet,tip);
    pad(c,r+Vec3(0,.034f,.007f),{.0130f,.034f,.022f},.006f,jet,tip);
    pad(c,r+Vec3(0,.068f,.014f),{.0085f,.004f,.0150f},.003f,flame,tip);
}

// ---- doors ------------------------------------------------------------------------------
// Lower edge of the side glass, from the back to the front.
Vec3 belt(float z) {
    static const Vec3 at[]={{.722f,.942f,-.215f},{.728f,.934f,-.160f},{.736f,.924f,-.084f},{.746f,.913f,-.005f},{.755f,.901f,.080f},{.766f,.888f,.176f},
        {.779f,.873f,.282f},{.789f,.859f,.380f},{.797f,.850f,.451f},{.804f,.840f,.522f},{.814f,.827f,.617f},{.825f,.812f,.728f},{.836f,.797f,.838f},
        {.845f,.787f,.925f},{.851f,.793f,1.020f},{.854f,.807f,1.089f},{.854f,.822f,1.170f}};
    const int n=int(sizeof(at)/sizeof(*at));
    int i=0;
    while(i<n-2 && z>at[i+1].z) i++;
    return lerp(at[i],at[i+1],saturate((z-at[i].z)/(at[i+1].z-at[i].z)));
}
const float kBack=-.205f,kFront=1.085f,kSill=.372f;
void door(Mesh& m,float s,float g) {
    const size_t start=m.verts.size();
    const Vec3 in=-X*s;
    // A place on the lining: along the car, from the sill (0) to the ledge (1), and inwards.
    auto at=[&](float z,float v,float up=0){
        const Vec3 b=belt(z);
        const float ledge=lerpf(.058f,.034f,smooth((z-.30f)/.32f));
        const float x=keys(v,{{0.f,.796f},{.30f,b.x+.004f},{.62f,b.x-.012f},{.86f,b.x-ledge+.006f},{1.f,b.x-ledge}});
        return Vec3(s*(x-up),g+lerpf(kSill,b.y-.030f,v),z);
    };
    auto z=[](float u){return lerpf(kBack,kFront,u);};
    // Ledge under the glass: black leather, rolled over.
    patch(m,40,10,in+Y,coal,[&](float u,float v){
        const Vec3 b=belt(z(u)),e=at(z(u),1);
        const float a=HALF_PI*v;
        return Vec3(lerpf(s*(b.x-.004f),e.x,std::sin(a)),g+b.y-.007f-.023f*(1-std::cos(a)),z(u));
    });
    patch(m,40,24,in,coal,[&](float u,float v){return at(z(u),v);});
    // Its back near the lock: seen from outside through the gap of the door.
    patch(m,10,10,X*s,jet,[&](float u,float v){return at(lerpf(kBack,.12f,u),v*.95f,-.012f);});
    patch(m,40,2,-Y,jet,[&](float u,float v){return at(z(u),0)+X*(s*.105f*v)-Y*.012f*v;});
    for(float e:{0.f,1.f}) patch(m,12,3,Z*(2*e-1),jet,[&](float u,float v){const Vec3 p=at(z(e),u);return p+X*(s*(.100f)*v);});
    for(float e:{.930f,.905f}) stitches(m,[&](float t){return at(lerpf(kBack+.01f,.66f,t),e,.0006f);},92,.0010f,seam);

    // The frame of the glass at the back, over the painted sheet metal.
    {
        static const Vec3 post[]={{.616f,1.120f,-.128f},{.671f,1.036f,-.145f},{.701f,.985f,-.153f},{.741f,.912f,-.164f}};
        auto rim=[&](float t,float x,float zz){
            const float k=t*3;
            const int i=std::min(2,int(k));
            const Vec3 p=lerp(post[i],post[i+1],k-i);
            return Vec3(s*(p.x-x),g+p.y,p.z+zz);
        };
        patch(m,12,2,in+Z*.4f,coal,[&](float u,float v){return rim(u,lerpf(.027f,.019f,v),lerpf(.021f,-.020f,v));});
        patch(m,12,1,Z+in*.2f,jet,[&](float u,float v){return rim(u,lerpf(.027f,-.002f,v),lerpf(.021f,.027f,v));});
    }

    // Red field with squares, a long arrow head pointing forwards.
    auto field=[&](float a,float b,float lift){return at(a,b,.0012f+lift);};
    {
        const float p=.046f;
        // Rows shrink with the ledge, so count in shares of the height.
        const int cols=11,rows=3,fine=6;
        auto q=[&](float a,float b,float lift){
            const float zz=kBack+.034f+a*p,lean=.050f*b/rows;
            return field(zz+lean,lerpf(.590f,.862f,b/rows),lift);
        };
        patch(m,cols*fine,rows*fine,in,rosso,[&](float u,float v){
            const float a=u*cols,b=v*rows;
            return q(a,b,.0085f*std::pow(std::fabs(std::sin(PI*a)*std::sin(PI*b)),.42f));
        });
        for(int i=1;i<cols;i++) stitches(m,[&](float t){return q(float(i),t*rows,.0008f);},rows*5,.0008f,thread);
        for(int j=1;j<rows;j++) stitches(m,[&](float t){return q(t*cols,float(j),.0008f);},cols*5,.0008f,thread);
        for(int e=0;e<4;e++) line(m,[&](float t){return e<2?q(t*cols,e?float(rows):0.f,.001f):q(e==2?0.f:float(cols),t*rows,.001f);},e<2?26:6,.0030f,coal);
    }
    // Carbon blade over the whole length: pull handle, armrest and trim in one, rising forwards.
    auto wing=[&](float t){
        const float zz=lerpf(kBack+.012f,.640f,t);
        const float v=keys(t,{{0.f,.455f},{.35f,.475f},{.62f,.540f},{.80f,.655f},{1.f,.800f}});
        const float out=keys(t,{{0.f,.052f},{.20f,.066f},{.55f,.066f},{.78f,.046f},{1.f,.010f}});
        const float thick=keys(t,{{0.f,.034f},{.55f,.034f},{.80f,.026f},{1.f,.012f}});
        const Vec3 o=at(zz,v);
        return Poly{Vec3(o.x,o.y+thick,zz),Vec3(o.x-s*out*.82f,o.y+thick*.80f,zz),Vec3(o.x-s*out,o.y+thick*.20f,zz),
                    Vec3(o.x-s*out*.86f,o.y-thick*.62f,zz),Vec3(o.x-s*out*.30f,o.y-thick,zz),Vec3(o.x+s*.01f,o.y-thick,zz)};
    };
    const int n=26;
    for(int i=0;i<n;i++) {
        const Poly a=wing(float(i)/n),b=wing(float(i+1)/n);
        for(int k=0;k<5;k++) {
            const Vec3 mid=(a[k]+a[k+1]+b[k]+b[k+1])*.25f,c=(middle(a)+middle(b))*.5f;
            const bool soft=k==0 && i<17;
            patch(m,1,1,normalizeSafe(mid-c,Y),soft?coal:k==1||k==0?weave:k==2?weave:rosso,[&](float u,float v){return lerp(lerp(a[k],a[k+1],u),lerp(b[k],b[k+1],u),v);});
        }
    }
    sheet(m,wing(0),-Z,jet); sheet(m,wing(1),Z,jet);
    line(m,[&](float t){return wing(t)[2]-X*(s*.0008f);},26,.0016f,seam);
    stitches(m,[&](float t){return lerp(wing(t*.64f)[0],wing(t*.64f)[1],.86f)+Y*.0010f;},54,.0010f,seam);
    // The grip: a slot cut through where the blade climbs.
    {
        const Poly a=wing(.68f),b=wing(.90f);
        const Vec3 p=lerp(a[1],a[2],.5f),q=lerp(b[1],b[2],.5f),y=normalize(cross(normalize(q-p),X*s))*(s>0?1.f:-1.f);
        const Vec3 up=y.y>0?y:-y;
        const Poly slot={p+up*.0085f,q+up*.0060f,q-up*.0060f,p-up*.0085f};
        hoop(m,shift(slot,in*.0010f),in,.0030f,.0030f,gun);
        sheet(m,shift(inset(slot,.002f),in*.0016f),in,ink);
    }
    // Lever of the lock in a hexagonal dish, two keys behind it.
    {
        const Vec3 o=at(.505f,.905f,.001f);
        const Vec3 y=normalize(at(.505f,1.f)-at(.505f,.8f)),x=normalize(at(.56f,.905f)-at(.45f,.905f));
        const Vec3 nn=normalize(cross(x,y)),out=dot(nn,in)>0?nn:-nn;
        const Poly dish=hexa(o,x,y,.066f,.0225f,.70f);
        hoop(m,dish,out,.0055f,.0050f,gun);
        sheet(m,shift(inset(dish,.0045f),out*.0006f),out,jet);
        plate(m,{o+x*.050f+y*.0040f+out*.003f,o+x*.040f+y*.0095f+out*.003f,o-x*.034f+y*.0070f+out*.003f,o-x*.034f-y*.0050f+out*.003f,o+x*.044f-y*.0065f+out*.003f},out,.0090f,.0040f,steel);
    }
    for(int i=0;i<2;i++) {
        const Poly w=wing(.40f+.075f*i),v=wing(.455f+.075f*i);
        const Vec3 o=(lerp(w[0],w[1],.50f)+lerp(v[0],v[1],.50f))*.5f+Y*.0005f;
        plate(m,octa(o,X,Z,.0155f,.0180f,.005f),Y,.0065f,.0035f,piano);
        addBox(m,o+Y*.0068f+Z*.006f,{.0050f,.0004f,.0007f},flat,milk*.5f);
    }
    // Speaker behind a hexagonal grille, low in front, and the pocket behind it.
    {
        const float zz=.505f,v=.255f;
        const Vec3 o=at(zz,v,.002f);
        const Vec3 y=normalize(at(zz,v+.1f)-at(zz,v-.1f)),x=Z,nn=normalize(cross(x,y)),out=dot(nn,in)>0?nn:-nn;
        plate(m,hexa(o,x,y,.105f,.091f,.5f),out,.0085f,.0060f,coal);
        hoop(m,hexa(o+out*.0085f,x,y,.090f,.078f,.5f),out,.0060f,.0035f,gun);
        sheet(m,hexa(o+out*.0090f,x,y,.085f,.0735f,.5f),out,jet);
        const float e=.0098f;
        for(int i=-9;i<=9;i++) for(int j=-9;j<=9;j++) {
            const float a=i*e*1.5f*.98f,b=(j+(i&1)*.5f)*e*1.70f;
            if(std::fabs(b)>.066f || std::fabs(a)*.866f+std::fabs(b)*.5f>.0660f) continue;
            sheet(m,hexa(o+x*a+y*b+out*.0094f,x,y,e*.80f,e*.70f,.5f),out,ink);
        }
    }
    {
        auto lip=[&](float t,float v,float o){return at(lerpf(kBack+.030f,.375f,t),lerpf(.035f,.300f,v),o);};
        patch(m,20,4,in,rosso,[&](float u,float v){return lip(u,v,.026f*std::sin(PI*.5f*(v*.5f+.5f)));});
        patch(m,20,2,Y,jet,[&](float u,float v){return lip(u,1,.026f*(1-v));});
        for(float e:{0.f,1.f}) patch(m,2,4,Z*(2*e-1),coal,[&](float u,float v){return lip(e,v,.026f*u*std::sin(PI*.5f*(v*.5f+.5f)));});
        line(m,[&](float t){return lip(t,1,.0265f);},20,.0030f,coal);
        for(float e:{.80f,.70f}) stitches(m,[&](float t){return lip(t,e,.0268f*std::sin(PI*.5f*(e*.5f+.5f)));},56,.0010f,thread);
    }
    tag(m,start);
}
} // namespace arcoCab
namespace arcoCab {
// Outline of the windscreen's left or right post and the glass of the door, from the foot
// of the windscreen up and back (x for the right side, y from the road).
const Vec3 kPost[]={{.760f,.832f,1.406f},{.743f,.861f,1.354f},{.727f,.887f,1.306f},{.703f,.935f,1.223f},{.676f,.983f,1.127f},
    {.644f,1.033f,1.010f},{.609f,1.084f,.880f},{.582f,1.117f,.773f},{.556f,1.151f,.666f}};
const Vec3 kPane[]={{.834f,.849f,1.311f},{.801f,.885f,1.241f},{.785f,.904f,1.206f},{.769f,.922f,1.171f},{.738f,.958f,1.098f},
    {.707f,.997f,1.002f},{.677f,1.039f,.872f},{.650f,1.075f,.738f},{.630f,1.097f,.632f}};
const Vec3 kRail[]={{.630f,1.097f,.632f},{.617f,1.109f,.555f},{.603f,1.127f,.424f},{.596f,1.142f,.240f},{.595f,1.146f,.083f},{.598f,1.140f,-.076f},{.612f,1.121f,-.106f},{.637f,1.087f,-.137f}};
const Vec3 kRear[]={{.637f,1.087f,-.137f},{.671f,1.036f,-.145f},{.701f,.985f,-.153f},{.728f,.934f,-.160f}};
template<size_t N> Vec3 along(const Vec3 (&p)[N],float t) {
    const float k=saturate(t)*(N-1);
    const int i=std::min(int(k),int(N)-2);
    return lerp(p[i],p[i+1],k-i);
}
float roofY(float x,float z) { return keys(z,{{-.34f,1.138f},{-.10f,1.168f},{.20f,1.182f},{.48f,1.180f},{.705f,1.166f}})-.050f*sq(x/.56f)*(.45f+.55f*smooth((.70f-z)*3)); }

void tub(Design& d) {
    CarBody::CityModel& m=d.m;
    Mesh& c=m.cabin;
    const float g=d.g;
    auto P=[&](float x,float y,float z){return Vec3(x,g+y,z);};
    const float floor=.150f,wall_=.965f,back=-.330f;

    // ---- floor, mats, toe board
    patch(c,18,18,Y,carpet,[&](float u,float v){return P(lerpf(-.66f,.66f,u),floor,lerpf(back-.03f,.80f,v));});
    patch(c,18,8,Y*.5f-Z,carpet,[&](float u,float v){
        const float a=v*1.02f;
        return P(lerpf(-.72f,.72f,u),floor+.300f*std::pow(a,1.25f),lerpf(.780f,wall_-.008f,std::pow(a,.80f)));
    });
    patch(c,12,2,-Z,jet,[&](float u,float v){return P(lerpf(-.80f,.80f,u),lerpf(.38f,.745f,v),wall_);});
    for(float s:{-1.f,1.f}) {
        // Mat with a bound edge; under the heels a plate of hexagons.
        const Poly mat={P(s*.158f,floor,.16f),P(s*.158f,floor,.60f),P(s*.185f,floor,.735f),P(s*.560f,floor,.735f),P(s*.615f,floor,.60f),P(s*.615f,floor,.16f)};
        plate(c,mat,Y,.0085f,.0050f,coal);
        const Poly e=shift(inset(mat,.007f),Y*.0085f);
        for(size_t i=0;i<6;i++) line(c,[&](float t){return lerp(e[i],e[(i+1)%6],t);},1,.0036f,seam);
        const Vec3 o=P(s*.375f,floor+.0088f,s<0?.560f:.600f);
        plate(c,octa(o,X,Z,.150f,.085f,.030f),Y,.0035f,.0020f,gun);
        for(int i=-7;i<=7;i++) for(int j=-4;j<=4;j++) {
            const float a=i*.0195f,b=(j+(i&1)*.5f)*.0225f;
            if(std::fabs(a)<.140f && std::fabs(b)<.070f && std::fabs(a)+std::fabs(b)<.178f) plate(c,hexa(o+Vec3(a,.0036f,b),X,Z,.0098f,.0085f,.5f),Y,.0020f,.0012f,jet);
        }

        // ---- the wide sill: carpet at the foot, carbon on top with a red stitched pad
        const std::pair<float,float> cut[]={{.640f,floor-.004f},{.648f,.300f},{.664f,.338f},{.690f,.354f},{.800f,.362f},{.880f,.330f},{.950f,.240f}};
        const Vec3 skin[]={rosso,coal,coal,weave,weave,jet};
        for(int i=0;i<6;i++) {
            const auto a=cut[i],b=cut[i+1];
            const Vec3 out=normalize(Vec3(-s*(b.second-a.second),std::max(.02f,b.first-a.first),0));
            patch(c,30,i==0?6:3,i>3?Y:out,skin[i],[&](float u,float v){
                const float zz=lerpf(back-.02f,1.02f,u);
                // Rises towards the back, where the tank is, and closes in on the wheel in front.
                const float up=.045f*smooth((-.02f-zz)*3.4f),nar=.030f*smooth((zz-.66f)*3.4f);
                const float k=i==0?v*.5f:1.f;
                return P(s*(lerpf(a.first,b.first,v)-nar*(i<4?1:0)),lerpf(a.second,b.second,v)+up*(i==0?v:1)+0*k,zz);
            });
        }
        auto lip=[&](float t){const float zz=lerpf(-.16f,.64f,t);return P(s*.672f,.3495f+.045f*smooth((-.02f-zz)*3.4f),zz);};
        for(float e:{-.004f,.007f}) stitches(c,[&](float t){return lip(t)+X*(s*e)+Y*(e*.5f);},84,.0010f,seam);
        // The seal the door closes on.
        auto seal=[&](float t,float y){
            const float zz=lerpf(-.20f,1.02f,t);
            return P(s*.8035f,y+.045f*smooth((-.02f-zz)*3.4f),zz);
        };
        patch(c,24,1,-X*s,jet,[&](float u,float v){return seal(u,lerpf(.352f,.386f,v));});
        patch(c,24,1,X*s,jet,[&](float u,float v){return seal(u,lerpf(.352f,.386f,v))+X*(s*.004f);});
        // Tread plate: hexagons thinning out to the front.
        for(int i=0;i<17;i++) for(int j=0;j<3;j++) {
            const float r=.0132f-.0005f*i;
            plate(c,hexa(P(s*(.716f+.0235f*j+(i&1?.0118f:0)),.3562f+.0018f*j,.100f+.0215f*i),Z,X,r,r*.87f,.5f),Y,.0022f,.0014f,i<2?steel:gun);
        }
        // Side of the footwell, with a rest for the left foot and a hexagon to hold on to.
        patch(c,12,8,X*-s,carpet,[&](float u,float v){return P(s*lerpf(.640f,.602f,smooth(u)),lerpf(floor,.400f,v),lerpf(.62f,wall_,u));});
        patch(c,14,8,-X*s-Z*.3f,coal,[&](float u,float v){
            return P(s*lerpf(lerpf(.690f,kEnd-.002f,smooth(v*1.6f)),.606f,smooth(u)),lerpf(.330f,.740f,v),lerpf(.665f,wall_,u));
        });
    }
    {   // rest for the left foot
        const Face f(P(-.6000f,.268f,.772f),Quat::rotX(.62f));
        plate(c,octa(f.o,f.x,f.y,.0285f,.100f,.013f),f.n,.012f,.006f,gun);
        for(int i=-3;i<=3;i++) plate(c,hexa(f.at(0,i*.0245f,.012f),f.x,f.y,.0175f,.0072f,.62f),f.n,.0030f,.0015f,jet);
    }
    // Pedals: drilled plates of satin metal, the brake wide, the other hinged at the floor.
    for(int i=0;i<2;i++) {
        const bool gas=i==1;
        const Vec3 p=(gas?d.cab.pedalGas:d.cab.pedalBrake)+Vec3(0,gas?.070f:.074f,.052f);
        const Face f(p,Quat::rotX(gas?.44f:.36f));
        const float w=gas?.0270f:.0410f,h=gas?.0800f:.0380f;
        addCyl(c,p-f.n*.010f,p+Vec3(0,.250f,.075f),.0095f,jet,14);
        plate(c,octa(f.at(0,0,-.006f),f.x,f.y,w,h,.012f),f.n,.0095f,.0025f,gun);
        plate(c,octa(f.at(0,0,-.006f),f.x,f.y,w,h,.012f),-f.n,.0050f,.0020f,jet);
        for(int a=-3;a<=3;a++) for(int b=-4;b<=4;b++) {
            const float x=a*.0165f,y=(b+(a&1)*.5f)*.0190f;
            if(std::fabs(x)>w-.0078f || std::fabs(y)>h-.0085f) continue;
            plate(c,hexa(f.at(x,y,.0034f),f.x,f.y,.0072f,.0062f,.5f),f.n,.0026f,.0014f,jet);
        }
    }

    // ---- wall to the engine, leaning back, with the small window on top
    auto rear=[&](float y){return y<.80f?lerpf(back+.030f,back-.012f,(y-floor)/(.80f-floor)):lerpf(back-.012f,-.316f,(y-.80f)/.33f);};
    auto broad=[](float y){return keys(y,{{.15f,.690f},{.60f,.700f},{.82f,.690f},{.92f,.640f},{1.13f,.535f}});};
    auto at=[&](float x,float y,float o=0){return P(x,y,rear(y)+o);};
    patch(c,18,14,Z,carpet,[&](float u,float v){const float y=lerpf(floor-.01f,.835f,v);return at((2*u-1)*broad(y),y);});
    const float w0=.345f,w1=.300f,y0=.905f,y1=1.040f;      // the window: wide below
    const Poly hole={at(w0,y0+.030f),at(w1,y1),at(-w1,y1),at(-w0,y0+.030f),at(-w0+.045f,y0),at(w0-.045f,y0)};
    {
        // Frame round the window in black suede, from the shelf to the roof.
        const Poly out={at(broad(.955f),.955f),at(broad(1.142f),1.142f),at(-broad(1.142f),1.142f),at(-broad(.955f),.955f),at(-broad(.830f),.830f),at(broad(.830f),.830f)};
        wall(c,out,hole,Z,0,night);
        hoop(c,shift(hole,Z*.001f),Z,-.016f,.0070f,piano);
        // A raised frame round it and a rib to each corner of the roof.
        const Poly wide=inset(hole,-.040f);
        wall(c,wide,shift(inset(hole,-.031f),Z*.011f),Z*.5f,1,weave);
        wall(c,shift(inset(hole,-.031f),Z*.011f),shift(inset(hole,-.003f),Z*.007f),Z,0,weave);
        wall(c,shift(inset(hole,-.003f),Z*.007f),hole,Z*.3f,-1,jet);
        for(float s:{-1.f,1.f}) {
            const Vec3 a=at(s*.352f,1.066f,.003f),b=at(s*.470f,1.128f,.003f),q=at(s*.398f,.925f,.003f),r=at(s*.610f,.868f,.003f);
            for(const auto& e:{std::pair<Vec3,Vec3>{a,b},std::pair<Vec3,Vec3>{q,r}}) {
                line(c,[&](float t){return lerp(e.first,e.second,t);},1,.0030f,jet);
                for(float k:{-.0075f,.0075f}) stitches(c,[&](float t){return lerp(e.first,e.second,t)+Y*k+Z*.0008f;},int(length(e.first-e.second)/.0095f),.0010f,seam);
            }
        }
        const Poly deep=shift(inset(hole,.004f),Z*-.040f);
        wall(c,shift(hole,Z*.002f),deep,Z*.05f,-1,jet);
        const Poly e=shift(inset(hole,-.050f),Z*.0015f);
        for(size_t i=0;i<6;i++) stitches(c,[&](float t){return lerp(e[i],e[(i+1)%6],t);},int(length(e[i]-e[(i+1)%6])/.0095f),.0010f,seam);
    }
    // Behind the glass: the engine under its louvres, dark, the cross of struts over it.
    {
        const float z0=-.400f,z1=-1.16f;
        patch(c,10,10,Y,ink,[&](float u,float v){return P(lerpf(-.42f,.42f,u),lerpf(.800f,.770f,v),lerpf(z0,z1,v));});
        patch(c,6,4,Z,ink,[&](float u,float v){return P(lerpf(-.42f,.42f,u),lerpf(.76f,1.13f,v),z1);});
        patch(c,8,6,-Y,ink,[&](float u,float v){return P(lerpf(-.42f,.42f,u),lerpf(1.150f,1.020f,v),lerpf(z0,z1,v));});
        for(float s:{-1.f,1.f}) patch(c,8,4,X*-s,ink,[&](float u,float v){return P(s*.42f,lerpf(.76f,1.15f,v),lerpf(z0,z1,u));});
        for(float s:{-1.f,1.f}) {
            const std::vector<Poly> head={{P(s*.075f,.800f,-.50f),P(s*.090f,.868f,-.50f),P(s*.205f,.852f,-.50f),P(s*.225f,.790f,-.50f)},
                                          {P(s*.075f,.790f,-1.02f),P(s*.090f,.850f,-1.02f),P(s*.205f,.835f,-1.02f),P(s*.225f,.780f,-1.02f)}};
            loft(c,head,rosso);
            for(int i=0;i<9;i++) plate(c,{P(s*.098f,.8675f-.0019f*i,-.525f-.055f*i),P(s*.198f,.8535f-.0019f*i,-.525f-.055f*i),P(s*.198f,.8525f-.0019f*i,-.552f-.055f*i),P(s*.098f,.8665f-.0019f*i,-.552f-.055f*i)},Y,.007f,.003f,jet);
            for(int i=0;i<6;i++) addCyl(c,P(s*.070f,.815f,-.54f-.085f*i),P(0,.862f,-.54f-.085f*i),.017f,gun,14);
            addCyl(c,P(s*.38f,.935f,-.43f),P(s*-.10f,.915f,-1.00f),.013f,weave,14);
        }
        pad(c,P(0,.868f,-.755f),{.042f,.020f,.270f},.016f,gun);
        plate(c,hexa(P(0,.930f,-.722f),X,Z,.045f,.039f,.5f),Y,.010f,.004f,gun);
    }
    // Shelf and the pads of the wall: red squares behind each seat, a carbon spine with a Y.
    {
        const std::vector<Poly> sec=[&]{
            std::vector<Poly> l;
            for(float x:{-.655f,-.20f,.20f,.655f}) l.push_back({at(x,.755f),at(x,.775f,.050f),at(x,.812f,.060f),at(x,.838f,.040f),at(x,.846f)});
            return l;
        }();
        for(size_t i=0;i+1<sec.size();i++) for(int k=0;k<4;k++) {
            const Poly &a=sec[i],&b=sec[i+1];
            patch(c,12,1,k==0?Z-Y:k==1?Z:k==2?Z+Y:Y,i==1?weave:coal,[&](float u,float v){return lerp(lerp(a[k],b[k],u),lerp(a[k+1],b[k+1],u),v);});
        }
        for(float x0:{-.655f,.20f}) for(float y:{.788f,.800f}) stitches(c,[&](float t){return at(x0+.455f*t,y,lerpf(.0535f,.0575f,(y-.788f)/.012f));},48,.0010f,seam);
        for(float s:{-1.f,1.f}) {
            auto on=[&](float a,float b,float o){return at(s*.400f+a,.330f+b,.012f+o);};
            quilt(c,on,-4.5f*.046f,0,9,9,.046f,.0080f,Z,rosso,thread);
            const Poly e={on(-.207f,0,0),on(.207f,0,0),on(.207f,.414f,0),on(-.207f,.414f,0)};
            for(size_t i=0;i<4;i++) line(c,[&](float t){return lerp(e[i],e[(i+1)%4],t);},8,.0050f,coal);
            wall(c,shift(inset(e,-.006f),Z*-.012f),e,Z*.3f,1,coal);
        }
        const Poly spine={at(.155f,.19f,.004f),at(.155f,.60f,.004f),at(.115f,.690f,.004f),at(.115f,.750f,.004f),at(-.115f,.750f,.004f),at(-.115f,.690f,.004f),at(-.155f,.60f,.004f),at(-.155f,.19f,.004f)};
        plate(c,spine,Z,.018f,.012f,weave);
        const Vec3 o=at(0,.615f,.0225f);
        for(int k=0;k<3;k++) {
            const float a=HALF_PI+PI/3+k*TWO_PI/3;
            plate(c,bar(o,o+(X*std::cos(a)+Y*std::sin(a))*(k==1?.085f:.100f),Z,.0095f),Z,.0090f,.0045f,gun);
        }
        plate(c,hexa(o,X,Y,.0230f,.0200f,.5f),Z,.0120f,.0050f,piano);
    }

    // ---- posts, rails and the corners behind the doors
    for(float s:{-1.f,1.f}) {
        auto side=[&](Vec3 p,float in,float down=0,float aft=0){return P(s*(p.x-in),p.y-down,p.z-aft);};
        // Windscreen post, faceted: a ridge between the two glasses. Its foot goes into the dash.
        const auto boot=[](float u){return Y*(-.030f*sq(saturate(1-u*11)));};
        patch(c,24,4,-X*s-Z,night,[&](float u,float v){
            return lerp(side(along(kPost,u),lerpf(.006f,.027f,smooth((u-.50f)*2.6f)),.004f-.004f*smooth((u-.55f)*2.6f),.006f),side(lerp(along(kPost,u),along(kPane,u),.45f),.020f,.012f,.020f),v)+boot(u);
        });
        patch(c,24,4,-X*s-Z*.3f,coal,[&](float u,float v){
            return lerp(side(lerp(along(kPost,u),along(kPane,u),.45f),.020f,.012f,.020f),side(along(kPane,u),.006f,.004f,.002f),v)+boot(u);
        });
        stitches(c,[&](float t){t*=.955f;return side(lerp(along(kPost,t),along(kPane,t),.42f),.0205f,.0118f,.0202f);},75,.0010f,seam);
        // Rail over the door up to the edge of the roof lining.
        auto hem=[&](float t){
            const Vec3 r=along(kRail,t);
            const float zz=r.z+lerpf(.028f,-.013f,t);     // straight across from the rail
            return P(s*lerpf(.556f,.530f,smooth(t*3)),roofY(.545f,zz)-.0002f,zz);
        };
        patch(c,24,6,-Y-X*s,night,[&](float u,float v){
            const Vec3 a=side(along(kRail,u),.005f,.004f,0);
            return lerp(a,hem(u),v)-Y*(.014f*std::sin(PI*v)*(1-smooth((u-.62f)*3)));
        });
        // Where post, header and rail meet.
        patch(c,8,2,-Y-X*s-Z*.3f,night,[&](float u,float v){
            const Vec3 a=side(lerp(kPost[8],kPane[8],u),lerpf(.026f,.006f,u),.004f+.022f*std::sin(PI*u),.004f);
            return lerp(a,lerp(hem(.04f),side(along(kRail,.04f),.005f,.004f),u)-Y*.0015f,v);
        });
        // Post behind the door, down to the sill, and the corner to the wall.
        auto front=[&](float t){        // 0 at the roof
            if(t<.36f) return side(along(kRear,t/.36f),.008f,.003f,.004f);
            const float k=(t-.36f)/.64f;
            return P(s*lerpf(.716f,.700f,k),lerpf(.931f,.330f,k),-.196f+.004f*k);
        };
        patch(c,4,6,X*s,jet,[&](float u,float v){return P(s*.742f,lerpf(.340f,.920f,v),lerpf(-.198f,-.345f,u));});
        patch(c,3,3,Z,coal,[&](float u,float v){return P(s*lerpf(.700f,.770f,u),lerpf(.860f,lerpf(.937f,.908f,u),v),-.199f);});
        auto aft=[&](float t){const float y=lerpf(1.115f,.330f,t);return at(s*broad(y)*.985f,y,.002f);};
        // Its top row is straight and goes 5 mm up behind the filler, or the sky shows between them.
        patch(c,30,8,-X*s+Z*.5f,coal,[&](float u,float v){return lerp(front(u),aft(u),v)-X*(s*.010f*std::sin(PI*v)*smooth(u*6))+Y*(.005f*saturate(1-u*30));});
        patch(c,4,4,-Y-X*s,night,[&](float u,float v){return lerp(lerp(hem(1),front(0),u)+Z*.010f+Y*.002f,lerp(at(s*.520f,1.140f,.002f),aft(0),u),v);});
        // Belt: from a hexagonal guide on the post to the sill, with its tongue.
        {
            const Vec3 a=P(s*.655f,.935f,-.232f),b=P(s*.684f,.415f,-.205f);
            const Vec3 y=normalize(a-b),nn=normalize(cross(y,Z)),out=nn.x*s<0?nn:-nn;
            plate(c,hexa(a,Z,y,.040f,.024f,.55f),out,.0140f,.0060f,jet);
            sheet(c,octa(a+out*.0143f,Z,y,.026f,.0055f,.003f),out,ink);
            for(float k:{-1.f,1.f}) patch(c,2,24,out*k,k>0?rosso:thread,[&](float u,float v){return lerp(a,b,v)+Z*((u-.5f)*.046f)+out*(.0160f+.010f*std::sin(PI*v));});
            const Vec3 t=lerp(a,b,.34f)+out*.0250f;
            plate(c,octa(t,Z,y,.030f,.016f,.007f),out,.0060f,.0030f,jet);
            plate(m.metal,octa(t-y*.030f,Z,y,.0115f,.0170f,.004f),out,.0024f,.0010f,steel);
            pad(c,b,{.014f,.030f,.030f},.008f,jet);
        }
    }

    // ---- roof: suede, with the slatted glass panel in the middle
    const Poly pane={P(.130f,0,.500f),P(.172f,0,.380f),P(.205f,0,-.170f),P(.150f,0,-.262f),P(-.150f,0,-.262f),P(-.205f,0,-.170f),P(-.172f,0,.380f),P(-.130f,0,.500f)};
    auto lift=[&](Poly p,float o){for(Vec3& q:p) q.y=g+roofY(q.x,q.z)+o;return p;};
    auto lining=[&](float x0,float x1,float z0,float z1,int nx,int nz){
        patch(c,nx,nz,-Y,night,[&](float u,float v){const float x=lerpf(x0,x1,u),zz=lerpf(z0,z1,v);return P(x,roofY(x,zz),zz);});
    };
    lining(-.560f,.560f,-.335f,.700f,24,24);
    patch(c,24,2,-Z-Y*.2f,jet,[&](float u,float v){const float x=(2*u-1)*.556f;return P(x,lerpf(roofY(x,.700f),1.171f-.020f*sq(x/.556f)-.004f,v)-.006f*std::sin(PI*v),lerpf(.690f,.703f-.037f*sq(x/.556f),v));});
    {
        const Poly o=lift(pane,-.0015f),i=lift(inset(pane,.022f),-.0150f),k=lift(inset(pane,.030f),-.0040f);
        wall(c,o,i,-Y*.6f,1,weave);
        wall(c,i,k,-Y*.4f,-1,jet);
        for(int j=0;j<5;j++) {      // five panes that darken by themselves
            const float z1=.455f-.138f*j,z0=z1-.124f;
            auto w=[&](float zz){return keys(zz,{{-.262f,.122f},{-.17f,.172f},{.38f,.140f},{.50f,.102f}});};
            const Poly p=lift({P(w(z0),0,z0),P(w(z1),0,z1),P(-w(z1),0,z1),P(-w(z0),0,z0)},-.0055f);
            plate(c,p,-Y,.0045f,.0030f,Vec3(.012f,.017f,.024f));
        }
        const Poly e=lift(inset(pane,-.011f),-.0008f);
        for(size_t n=0;n<8;n++) stitches(c,[&](float t){Vec3 q=lerp(e[n],e[(n+1)%8],t);q.y=g+roofY(q.x,q.z)-.0008f;return q;},std::max(3,int(length(e[n]-e[(n+1)%8])/.0095f)),.0010f,seam);
    }
    for(float s:{-1.f,1.f}) {       // visors
        const Poly v={P(s*.165f,1.158f,.668f),P(s*.500f,1.139f,.648f),P(s*.505f,1.141f,.548f),P(s*.478f,1.148f,.522f),P(s*.215f,1.165f,.522f),P(s*.180f,1.164f,.560f)};
        plate(c,v,-Y,.0100f,.0060f,coal);
        const Poly e=shift(inset(v,.013f),-Y*.0103f);
        for(size_t n=0;n<6;n++) stitches(c,[&](float t){return lerp(e[n],e[(n+1)%6],t);},int(length(e[n]-e[(n+1)%6])/.0095f)+1,.0009f,seam);
    }
    {   // lamps and keys over the mirror
        const Face f(P(0,1.161f,.610f),Quat::rotX(-HALF_PI+.10f));
        plate(c,hexa(f.o,f.x,f.y,.092f,.040f,.68f),f.n,.0130f,.0070f,jet);
        for(float s:{-1.f,1.f}) plate(c,hexa(f.at(s*.046f,0,.0130f),f.x,f.y,.0205f,.0170f,.5f),f.n,.0025f,.0020f,Vec3(.30f,.31f,.32f));
        for(int i=-1;i<=1;i++) plate(c,octa(f.at(0,i*.0135f,.0130f),f.x,f.y,.0150f,.0052f,.002f),f.n,.0035f,.0018f,i?piano:flame);
    }
    {   // mirror: a flat hexagon on a short stalk
        const Vec3 o=P(0,1.092f,.640f);
        const Quat q=Quat::rotY(-.16f)*Quat::rotX(-.10f);
        const Face f(o,q);
        addCyl(c,f.at(0,.012f,-.012f),P(0,1.160f,.705f),.0075f,jet,14);
        const Poly e=hexa(f.o,f.x,f.y,.122f,.0335f,.84f);
        loft(c,{shift(inset(e,.012f),f.n*-.022f),shift(e,f.n*-.008f),shift(e,f.n*.004f)},jet,true,true);
        sheet(m.shell,shift(inset(e,.0045f),f.n*.0052f),f.n,{.39f,.52f,.63f});
    }
}
} // namespace arcoCab

template<> struct OwnCabin<CarKind::Arco> {
    static constexpr Own kind = Own::Whole;
    static void build(Design& d) {
        namespace a=arcoCab;
        CarBody::CityModel& m=d.m;
        m.live.tank=70.f;
        for(const auto& k:a::materials()) m.live.covers.push_back(k);
        a::tub(d);
        a::dashboard(d);
        a::hood(d);
        a::instruments(d);
        a::middlePart(d);
        a::steering(m);
        a::column(m.cabin,m.glow,d.cab.wheelHub,d.cab.wheelRot);
        for(float s:{-1.f,1.f}) {
            a::bucket(m.cabin,Vec3(s*std::fabs(d.cab.hip.x),d.cab.hip.y,d.cab.hip.z),-s);
            a::door(m.panel[s<0?PanelDoorL:PanelDoorR],s,d.g);
        }
    }
    static void body(Design&) {}
};
