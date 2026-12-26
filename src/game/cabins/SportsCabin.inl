// Sports: the cabin, after Ferrari 458 Italia. Model assets/cars/gt.glb.
//
// The cockpit is the one of the source, piece by piece and unthinned: tools/vehicles/cabins/gt.mjs
// says what goes where. Here is what the source has not: the live dials, the pedals, the lining of
// the roof the source lacks, and the outside set right against the real car.
namespace sportsCab {
const Vec3 black(.031f,.032f,.035f),tan(.34f,.128f,.043f),tanHole(.31f,.116f,.039f),weave(.032f,.036f,.042f);
const Vec3 soft(.043f,.044f,.048f),plastic(.021f,.022f,.025f),dark(.010f,.011f,.013f),pipe(.019f,.018f,.019f);
const Vec3 stitch(.52f,.235f,.092f),steel(.47f,.51f,.57f),carpet(.024f,.024f,.026f),mat(.029f,.028f,.029f),lampRed(.60f,.016f,.010f);
const Vec3 yellow(.86f,.52f,.012f),blue(.030f,.13f,.46f),grip(.034f,.034f,.036f),webbing(.013f,.013f,.014f);
const Vec3 night(.003f,.005f,.009f),milk(.86f,.90f,.94f),dim(.18f,.21f,.25f),dialBlack(.006f,.005f,.004f);
const Vec3 milkPrint(.50f,.52f,.54f),dialInk(.012f,.011f,.010f);
const Vec3 scarlet(.86f,.020f,.012f),dialYellow(.96f,.60f,.018f);

// Where gt.mjs has put the face of the tach and the two panes beside it, y from the road.
const Vec3 tachAt(-.3598f,.7067f,.6072f),paneL(-.4850f,.6818f,.5897f),paneR(-.2290f,.6814f,.5898f);
constexpr float rake=.158f,faceR=.0512f,rpmMax=9000.f,sweep=2.30f,kmhMax=340.f;
// The scale of the tach stops short on the right: the gear stands under its end.
constexpr float rpmEnd=-1.72f;

struct Face {
    Vec3 o; Quat q; Vec3 right,up,out;
    Face(Vec3 at,float lean):o(at),q(Quat::rotX(lean)),right(X),up(rotate(q,Y)),out(rotate(q,-Z)) {}
    Vec3 operator()(float x,float y,float z=0) const {return o+right*x+up*y+out*z;}
    Vec3 ray(float a) const {return right*std::sin(a)+up*std::cos(a);}
};

// A stroke of the pen. dialPrint::stroke() and lcdLegend() lose everything under a square
// millimetre (emitTri), which at this size is half of every letter.
void stroke(Mesh& m,Vec3 n,Vec3 a,Vec3 b,float width,Vec3 color) {
    const Vec3 side=normalizeSafe(cross(n,b-a),X)*(width*.5f);
    const unsigned base=unsigned(m.verts.size());
    for(const Vec3& p:{a-side,b-side,b+side,a+side}) {
        SimpleVertex v{}; v.pos=p; v.nrm=n; v.col=color; v.uv[0]=p.x; v.uv[1]=p.y; m.verts.push_back(v);
    }
    if(dot(cross(b-a,side),n)>0) for(unsigned k:{0u,1u,2u,0u,2u,3u}) m.idx.push_back(base+k);
    else for(unsigned k:{0u,2u,1u,0u,3u,2u}) m.idx.push_back(base+k);
}
// Letters and figures as lines, on a field 4 wide and 6 high.
const std::vector<std::vector<float>>& letter(char c) {
    static const std::vector<std::vector<float>> digit[]={
        {{0,1.6f,0,4.4f,.5f,5.5f,1.6f,6,2.4f,6,3.5f,5.5f,4,4.4f,4,1.6f,3.5f,.5f,2.4f,0,1.6f,0,.5f,.5f,0,1.6f}},
        {{.9f,4.7f,2.3f,6,2.3f,0}},
        {{.1f,4.5f,.6f,5.6f,1.7f,6,2.5f,6,3.6f,5.4f,3.8f,4.3f,3.3f,3.2f,0,0,4,0}},
        {{.1f,5.f,.8f,5.8f,1.8f,6,2.6f,6,3.6f,5.4f,3.7f,4.3f,3.1f,3.4f,1.7f,3.15f},{1.7f,3.15f,3.2f,2.9f,3.9f,1.9f,3.7f,.7f,2.6f,0,1.6f,0,.6f,.3f,0,1.1f}},
        {{3.f,0,3.f,6,0,1.7f,4,1.7f}},
        {{3.7f,6,.7f,6,.35f,3.2f,1.4f,3.7f,2.5f,3.7f,3.6f,3,4,1.9f,3.6f,.7f,2.5f,0,1.4f,0,.5f,.3f,0,1.f}},
        {{3.4f,5.7f,2.3f,6,1.2f,5.4f,.3f,3.9f,0,2,.4f,.7f,1.5f,0,2.5f,0,3.6f,.7f,4,1.9f,3.6f,3,2.5f,3.6f,1.4f,3.5f,.4f,2.7f}},
        {{0,6,4,6,1.5f,0}},
        {{2,3.2f,.8f,3.7f,.35f,4.6f,.8f,5.6f,1.7f,6,2.3f,6,3.2f,5.6f,3.65f,4.6f,3.2f,3.7f,2,3.2f},{2,3.2f,.5f,2.7f,0,1.6f,.4f,.5f,1.5f,0,2.5f,0,3.6f,.5f,4,1.6f,3.5f,2.7f,2,3.2f}},
        {{.6f,.3f,1.7f,0,2.8f,.6f,3.7f,2.1f,4,4,3.6f,5.3f,2.5f,6,1.5f,6,.4f,5.3f,0,4.1f,.4f,3,1.5f,2.4f,2.6f,2.5f,3.6f,3.3f}}};
    static const std::vector<std::pair<char,std::vector<std::vector<float>>>> alphabet={
        {'A',{{0,0,2,6,4,0},{.75f,2.f,3.25f,2.f}}},
        {'C',{{4,4.5f,3.5f,5.5f,2.4f,6,1.6f,6,.5f,5.4f,0,4.2f,0,1.8f,.5f,.6f,1.6f,0,2.4f,0,3.5f,.5f,4,1.5f}}},
        {'E',{{3.8f,6,.1f,6,.1f,0,3.8f,0},{.1f,3.1f,3.2f,3.1f}}}, {'F',{{3.8f,6,.1f,6,.1f,0},{.1f,3.1f,3.2f,3.1f}}},
        {'H',{{0,0,0,6},{4,0,4,6},{0,3.1f,4,3.1f}}}, {'K',{{.1f,0,.1f,6},{3.8f,6,.1f,2.3f},{1.5f,3.7f,4,0}}},
        {'L',{{.2f,6,.2f,0,3.8f,0}}}, {'M',{{0,0,0,6,2,2.2f,4,6,4,0}}}, {'O',digit[0]},
        {'P',{{.1f,0,.1f,6,2.6f,6,3.8f,5.2f,3.8f,3.7f,2.6f,2.9f,.1f,2.9f}}},
        {'R',{{.1f,0,.1f,6,2.6f,6,3.8f,5.2f,3.8f,3.9f,2.6f,3.1f,.1f,3.1f},{2.2f,3.1f,4,0}}},
        {'S',{{3.8f,5.1f,3.f,5.8f,1.8f,6,.7f,5.6f,.2f,4.6f,.7f,3.7f,2,3.1f,3.4f,2.4f,3.9f,1.4f,3.3f,.4f,2.2f,0,1.f,.1f,.1f,.9f}}},
        {'T',{{0,6,4,6},{2,6,2,0}}}, {'U',{{0,6,0,1.6f,.6f,.4f,1.6f,0,2.4f,0,3.4f,.4f,4,1.6f,4,6}}}, {'/',{{.6f,-.4f,3.4f,6.4f}}}};
    if(c>='0' && c<='9') return digit[c-'0'];
    for(const auto& l:alphabet) if(l.first==c) return l.second;
    static const std::vector<std::vector<float>> none; return none;
}
// h: height of the letters, the middle of the word at "at".
void write(Mesh& m,const Face& f,Vec3 at,const char* text,float h,float pen,Vec3 color) {
    const float k=h/6,step=k*5.5f; const int n=int(std::strlen(text));
    for(int i=0;i<n;++i) for(const auto& line:letter(text[i])) {
        const Vec3 o=at+f.right*((i-.5f*(n-1))*step);
        auto p=[&](size_t j) {return o+f.right*((line[2*j]-2)*k)+f.up*((line[2*j+1]-3)*k);};
        for(size_t j=0;j+1<line.size()/2;++j) {
            const Vec3 a=p(j),b=p(j+1),d=normalizeSafe(b-a,f.up)*(pen*.42f);
            stroke(m,f.out,a-d,b+d,pen,color);
        }
    }
}
void number(Mesh& m,const Face& f,Vec3 at,int value,float h,float pen,Vec3 color) {
    write(m,f,at,std::to_string(value).c_str(),h,pen,color);
}

void instruments(CarBody::CityModel& m,float g,float redline) {
    using L=CabinLive;
    Mesh& b=m.glow; Mesh& c=m.cabin;
    const Vec3 lift=Y*g;
    // One needle for all three scales, 1 m long along +Y with a tail.
    patch(m.needle,1,3,-Z,Vec3(1),[](float u,float v) {
        return Vec3((2*u-1)*lerpf(1.f,.42f,v),-.20f+1.20f*v,0);
    });
    // ---- the yellow tach
    const Face t(tachAt+lift,rake);
    disc(b,t(0,0,.0004f),t.out,faceR,dialYellow,96);
    auto at=[&](float rpm){return lerpf(-sweep,-rpmEnd,rpm/rpmMax);};
    const int marks=int(rpmMax/1000);
    for(int i=0;i<=marks*10;++i) {
        const float a=at(i*100.f); const Vec3 d=t.ray(a);
        const bool big=i%10==0,half=i%5==0;
        stroke(b,t.out,t(0,0,.0010f)+d*(faceR-.0022f),t(0,0,.0010f)+d*(faceR-(big?.0098f:half?.0075f:.0055f)),
               big?.0019f:half?.0012f:.0006f,dialBlack);
        if(big) number(b,t,t(0,0,.0010f)+d*(faceR-.0164f),i/10,.0090f,.0017f,dialBlack);
    }
    const int red=int(redline/100);
    for(int i=red;i<marks*10;++i) stroke(b,t.out,t(0,0,.0012f)+t.ray(at(i*100.f))*(faceR-.0036f),
                                         t(0,0,.0012f)+t.ray(at(i*100.f+100))*(faceR-.0036f),.0036f,scarlet);
    write(b,t,t(0,.0150f,.0010f),"RPM",.0040f,.0007f,dialBlack);
    // The window of the gear, low on the right of the face.
    const Vec3 window=t(.0205f,-.0262f,.0016f);
    pad(b,window-t.out*.0008f,{.0122f,.0142f,.0009f},.0008f,night,t.q);
    m.live.texts.push_back({window+t.out*.0010f,t.q,L::Writes::Gear,.41f,.012f,Vec3(1.f,.93f,.80f)});
    m.live.hands.push_back({t(0,0,.0042f),t.q,L::Reads::Rpm,0,rpmMax,sweep,rpmEnd,.0430f,.0017f,Vec3(.52f,.008f,.004f)});
    addCyl(c,t(0,0,.0004f),t(0,0,.0052f),.0068f,dark,36);
    disc(c,t(0,0,.0053f),t.out,.0068f,dark,36);
    sweepArc(t(0,0,.0052f),t.out,t.right,t.up,.0064f,0,TWO_PI,36,.0006f,.0006f,steel,c);
    // ---- the two screens
    const Face l(paneL+lift,rake),r(paneR+lift,rake);
    const Vec3 print(.40f,.46f,.54f);
    for(const Face* f:{&l,&r}) {
        patch(b,1,1,f->out,night,[&](float u,float v){return (*f)((2*u-1)*.0556f,(2*v-1)*.0400f,.0006f);});
        for(float s:{-1.f,1.f}) stroke(b,f->out,(*f)(-.052f,.0368f*s,.0010f),(*f)(.052f,.0368f*s,.0010f),.0006f,dim);
    }
    // Right: the speed, a scale with its hand and the figure in the middle.
    {
        const Face o(r(.0035f,-.0020f),rake);
        const float R=.0345f,hole=.0196f;
        auto dir=[&](float kmh){return o.ray(sweep*(2*kmh/kmhMax-1));};
        for(int i=0;i<=34;++i) {
            const Vec3 d=dir(i*10.f);
            const bool big=i%5==0;
            stroke(b,o.out,o(0,0,.0010f)+d*R,o(0,0,.0010f)+d*(R-(big?.0046f:.0024f)),big?.0011f:.0006f,milk);
            if(big) number(b,o,o(0,0,.0010f)+d*(R-.0092f),i*10,.0050f,.0008f,milk);
        }
        for(int i=0;i<48;++i) stroke(b,o.out,o(0,0,.0010f)+o.ray(sweep*(i/24.f-1))*(R+.0008f),
                                     o(0,0,.0010f)+o.ray(sweep*((i+1)/24.f-1))*(R+.0008f),.0006f,print);
        m.live.hands.push_back({o(0,0,.0020f),o.q,L::Reads::Kmh,0,kmhMax,sweep,-sweep,R-.0015f,.0012f,Vec3(1.f,.05f,.02f)});
        disc(b,o(0,0,.0028f),o.out,hole,Vec3(.006f,.010f,.018f),48);
        sweepArc(o(0,0,.0028f),o.out,o.right,o.up,hole,0,TWO_PI,48,.0004f,.0005f,print,b);
        m.live.texts.push_back({o(0,.0022f,.0040f),o.q,L::Writes::Kmh,.285f,.0112f,milk});
        write(b,o,o(0,-.0118f,.0034f),"KM/H",.0036f,.0006f,print);
    }
    // Left: water, fuel, and under them the figures with the time between.
    {
        const Face p(l(.0032f,.0085f),rake);
        for(int k=0;k<2;++k) {
            const Face o(p(k?.0245f:-.0245f,0),rake);
            const float R=.0212f,s0=2.10f;
            for(int i=0;i<=8;++i) {
                const Vec3 d=o.ray(s0*(i/4.f-1));
                const Vec3 tint=k?(i<2?scarlet:milk):(i>6?scarlet:i<2?Vec3(.12f,.52f,1.f):milk);
                stroke(b,o.out,o(0,0,.0010f)+d*R,o(0,0,.0010f)+d*(R-(i%4?.0032f:.0054f)),i%4?.0009f:.0015f,tint);
            }
            for(int i=0;i<24;++i) stroke(b,o.out,o(0,0,.0010f)+o.ray(s0*(i/12.f-1))*(R+.0010f),
                                         o(0,0,.0010f)+o.ray(s0*((i+1)/12.f-1))*(R+.0010f),.0006f,print);
            m.live.hands.push_back({o(0,0,.0020f),o.q,k?L::Reads::Fuel:L::Reads::Coolant,k?0.f:50.f,k?1.f:130.f,s0,-s0,R-.0025f,.0011f,Vec3(1.f,.05f,.02f)});
            disc(b,o(0,0,.0028f),o.out,.0028f,milk,20);
            write(b,o,o(0,-.0150f,.0012f),k?"FUEL":"TEMP",.0042f,.0007f,print);
        }
        const float row=-.0350f;
        stroke(b,p.out,p(-.048f,row+.0088f,.0010f),p(.048f,row+.0088f,.0010f),.0005f,dim);
        m.live.texts.push_back({p(-.0345f,row,.0014f),p.q,L::Writes::Coolant,.165f,.0066f,milk});
        write(b,p,p(-.0226f,row-.0010f,.0010f),"C",.0042f,.0007f,print);
        m.live.texts.push_back({p(-.0010f,row,.0014f),p.q,L::Writes::Clock,.165f,.0066f,milk});
        m.live.texts.push_back({p(.0280f,row,.0014f),p.q,L::Writes::Range,.165f,.0066f,milk});
        write(b,p,p(.0425f,row-.0010f,.0010f),"KM",.0042f,.0007f,print);
        for(float y:{-.0016f,.0018f}) disc(b,p(-.0010f,row+y,.0014f),p.out,.0006f,milk,10);
        m.dial[0]=p(-.0245f,0,.002f);
    }
    // The lamps have the black strips over the screens, two on each.
    const Face sl(Vec3(-.4659f,.7410f,.6045f)+lift,.142f),sr(Vec3(-.2422f,.7414f,.6046f)+lift,.158f);
    const L::Tells tells[]={L::Tells::Lights,L::Tells::Abs,L::Tells::Traction,L::Tells::Brake};
    for(int k=0;k<4;++k) {
        const Face& f=k<2?sl:sr;
        m.live.lamps.push_back({f(k%2?.017f:-.017f,0,.0012f),f.q,tells[k],.24f});
    }
    m.dial[1]=r(.0035f,-.002f,.003f); m.readout=window+t.out*.0014f;
}

// What the driver finds on the rim: the row of shift lights, arrows of the indicators, the
// mark on the horn. Frame of the rim: +X to the left, +Z to the driver.
void rimMarks(CarBody::CityModel& m,float redline) {
    using L=CabinLive;
    Mesh& w=m.steering;
    // A black lens let into the top of the grip, over the section of the rim itself.
    const float mid=.1808f,thick=.0137f,deep=.0044f,span=.270f;
    auto lens=[&](float u,float v) {
        const float a=(2*u-1)*span,f=lerpf(-.80f,.80f,v);
        const float end=1-std::pow(std::fabs(2*u-1),8.f)*.10f;
        const float rr=mid+thick*end*std::sin(f);
        return Vec3(rr*std::sin(a),rr*std::cos(a),deep+thick*end*std::cos(f));
    };
    patch(w,40,8,Z,dark,lens);
    for(float e:{0.f,1.f}) patch(w,1,8,X*(2*e-1),dark,[&](float u,float v){
        Vec3 p=lens(e,v); return p-Z*(.004f*u)-X*((2*e-1)*.0005f*u);
    });
    const float z=deep+thick+.0007f;
    const float half=.0400f;
    m.live.bars.push_back({Vec3(half,mid-.0016f,z),Vec3(-half,mid-.0016f,z),Quat::rotY(PI),L::Reads::Rpm,redline*.66f,redline*1.01f,
                           redline*.92f,5,Vec3(.0044f,.0021f,.001f),Vec3(1.f,.13f,.02f),Vec3(1.f,.02f,.01f),Vec3(.085f,.012f,.008f),true});
    // Arrows of the indicators: there is no stalk in this car.
    for(float s:{-1.f,1.f}) {
        const Vec3 n=normalizeSafe(Vec3(-.13f*s,.30f,.946f),Z),up=normalizeSafe(Y-n*dot(Y,n),Y),out=cross(up,n)*(s*dot(cross(up,n),X)>0?1.f:-1.f);
        const Vec3 p=Vec3(.1151f*s,.0206f,-.0006f)+n*.0010f;
        stroke(w,n,p-out*.0052f,p+out*.0040f,.0014f,milkPrint);
        for(float k:{-1.f,1.f}) stroke(w,n,p+out*.0052f,p+out*.0010f+up*(.0044f*k),.0014f,milkPrint);
    }
    // A little dial on the yellow of the horn, nobody's mark.
    Face f(Vec3(0,.0017f,.0216f),0); f.right=-X; f.up=Y; f.out=Z;
    for(int i=0;i<40;++i) stroke(w,Z,f.ray(-2.2f+4.4f*i/40)*.0142f+f.o,f.ray(-2.2f+4.4f*(i+1.06f)/40)*.0142f+f.o,.0026f,dialInk);
    stroke(w,Z,f.o-f.ray(.72f)*.0030f+Z*.0002f,f.o+f.ray(.72f)*.0112f+Z*.0002f,.0026f,dialInk);
    disc(w,f.o+Z*.0003f,Z,.0034f,dialInk,24);
    // The starter, and the notches of the switch across from it.
    f.o=Vec3(.0781f,-.0828f,.0018f); write(w,f,f.o,"START",.0040f,.0007f,milkPrint);
    f.o=Vec3(-.0962f,-.0727f,.0000f);
    for(int i=0;i<5;++i) {
        const Vec3 r=f.ray(-1.25f+.625f*i); stroke(w,Z,f.o+r*.0182f,f.o+r*.0212f,.0010f,milkPrint);
    }
}

// White print of the buttons, on the console and under the dash.
void print(CarBody::CityModel& m,float g) {
    Mesh& b=m.glow; const Vec3 lift=Y*g;
    const Vec3 ink(.46f,.48f,.50f);
    const struct {Vec3 at; const char* say; float h;} keys[]={
        {{-.0414f,.3834f,.3450f},"R",.0052f},{{-.0032f,.3798f,.3627f},"AUTO",.0036f},{{.0358f,.3843f,.3450f},"LC",.0048f}};
    for(const auto& k:keys) {
        const Face f(k.at+lift,.506f);
        write(b,f,f(0,0,.0008f),k.say,k.h,k.h*.16f,ink);
    }
    // The air: rows of dashes for the fan, arrows on the flat keys, a dot on each knob.
    const struct {Vec3 at; float lean;} knobs[]={{{.0268f,.4833f,.4559f},.150f},{{-.0366f,.4813f,.4559f},.150f},{{-.0048f,.4970f,.4582f},.150f}};
    for(int k=0;k<3;++k) {
        const Face f(knobs[k].at+lift,knobs[k].lean);
        if(k<2) for(int j=-1;j<=1;++j) stroke(b,f.out,f(-.0030f,.0022f*j,.0008f),f(.0030f,.0022f*j,.0008f),.0007f,ink);
        else sweepArc(f(0,0,.0008f),f.out,f.right,f.up,.0032f,.6f,TWO_PI-.6f,18,.0004f,.0003f,ink,b);
    }
    for(float s:{-1.f,1.f}) {
        const Face f(Vec3(-.0052f+.0328f*s,.5047f,.4688f)+lift,.141f);
        stroke(b,f.out,f(-.0060f,-.0018f,.0008f),f(.0060f,-.0018f,.0008f),.0007f,ink);
        for(int j=-1;j<=1;++j) stroke(b,f.out,f(.0042f*j,.0000f,.0008f),f(.0042f*j+.0012f,.0034f,.0008f),.0007f,ink);
    }
    const Face f(Vec3(-.0050f,.4746f,.4641f)+lift,.145f);
    write(b,f,f(0,0,.0008f),"OFF",.0038f,.0006f,ink);
}

void pedals(Design& d) {
    Mesh& c=d.m.cabin; Mesh& bright=d.m.metal;
    for(int i=0;i<2;++i) {
        const Vec3 p=(i?d.cab.pedalGas:d.cab.pedalBrake)+Vec3(0,i?.056f:.062f,.052f);
        const Quat q=Quat::rotX(i?-.30f:-.36f);
        const Vec3 half=i?Vec3(.026f,.068f,.006f):Vec3(.041f,.038f,.006f);
        pad(bright,p,half,.005f,steel,q);
        pad(c,p-rotate(q,Z)*.0050f,{half.x-.004f,half.y-.004f,.0028f},.002f,plastic,q);
        const int rows=i?8:4;
        for(int j=0;j<rows;++j) for(int k=-1;k<=1;++k)
            addCyl(bright,p+rotate(q,Vec3(k*half.x*.58f,(j-.5f*(rows-1))*half.y*1.7f/rows,-.0070f)),
                   p+rotate(q,Vec3(k*half.x*.58f,(j-.5f*(rows-1))*half.y*1.7f/rows,-.0096f)),.0034f,steel,12);
        const Vec3 top=p+Vec3(i?.010f:.018f,.255f,.105f),knee=p+Vec3(0,.10f,.075f);
        addCyl(c,p+rotate(q,Vec3(0,half.y*.3f,.004f)),knee,.0085f,dark,14);
        addCyl(c,knee,top,.0085f,dark,14);
    }
}
// The lining of the source stops short between the pillar and the bulkhead: through the slot in the
// back of the seat one looked past it, out behind the engine. A corner of carpet closes it.
void corners(Design& d) {
    for(float s:{-1.f,1.f}) patch(d.m.cabin,12,4,Vec3(-.6f*s,0,.8f),carpet,[&](float u,float v) {
        const float a=sq(1-u),b=2*u*(1-u),c=u*u;
        return Vec3(s*(.720f*(a+b)+.440f*c),d.g+lerpf(.28f,.82f,v),-(.395f*a+.590f*b+.585f*c));
    });
}
// ---- the outside, near and traffic model alike --------------------------------------
template<class F> void drop(Mesh& m,const F& gone) {
    Mesh out;
    std::vector<int> to(m.verts.size(),-1);
    for(size_t i=0;i+2<m.idx.size();i+=3) {
        const auto &a=m.verts[m.idx[i]],&b=m.verts[m.idx[i+1]],&c=m.verts[m.idx[i+2]];
        if(gone(a.col,(a.pos+b.pos+c.pos)*(1/3.f),normalizeSafe(cross(b.pos-a.pos,c.pos-a.pos),Y))) continue;
        for(int k=0;k<3;++k) {
            int& j=to[m.idx[i+k]];
            if(j<0) {j=int(out.verts.size()); out.verts.push_back(m.verts[m.idx[i+k]]);}
            out.idx.push_back(unsigned(j));
        }
    }
    m.verts.swap(out.verts); m.idx.swap(out.idx);
}
// The units of the source in metres to the body: point() of Design::coupe().
Vec3 donor(const Design& d,float x,float y,float z) {
    const float drop=(.033f*bell((z+1.16f)*1.24f)+.091f*bell((z-1.49f)*1.31f))*smooth((y-.206f)/.513f)*(1-smooth((y-.84f)/.466f));
    return Vec3(x*d.s.bodyWidth/1.94f,d.g+d.s.tyre.radius+(y-.359f)*((d.d.crown-d.s.tyre.radius)/(1.297f-.359f))-drop,
                d.axle(true)-(z+1.1549f)*(d.s.wheelbase/2.6506f));
}
// The edge of the roof over the door: cap(1,t) of Design::coupe() in CarDesign.inl.
float roofRail(const Design& d,float z) {
    const float raw=(d.axle(true)-z)*(2.6506f/d.s.wheelbase)-1.1549f,t=(raw+.184f)/.818f;
    if(t<-.02f || t>1.02f) return 9.f;
    const float y=lerpf(1.135f,1.118f,t)+.050f*std::sin(saturate(t)*PI);
    return donor(d,0,y,raw).y;
}
// The skin of the wing at a height and a distance, seen from the side.
float skin(const Mesh& m,float side,float y,float z,float otherwise,unsigned from=0,unsigned to=0) {
    float best=-1;
    for(size_t i=0;i+2<m.idx.size();i+=3) {
        if(m.idx[i]>=from && m.idx[i]<to) continue;
        const Vec3 a=m.verts[m.idx[i]].pos,b=m.verts[m.idx[i+1]].pos,c=m.verts[m.idx[i+2]].pos;
        if(a.x*side<.5f) continue;
        const float det=(b.y-a.y)*(c.z-a.z)-(c.y-a.y)*(b.z-a.z);
        if(std::fabs(det)<1.e-9f) continue;
        const float u=((y-a.y)*(c.z-a.z)-(c.y-a.y)*(z-a.z))/det,v=((b.y-a.y)*(z-a.z)-(y-a.y)*(b.z-a.z))/det;
        if(u<-.001f || v<-.001f || u+v>1.001f) continue;
        best=std::max(best,side*(a.x+(b.x-a.x)*u+(c.x-a.x)*v));
    }
    return best>otherwise-.03f?best:otherwise;
}
void outside(Design& d) {
    auto& m=d.m; const float g=d.g;
    auto is=[](Vec3 a,Vec3 b){return a.x==b.x && a.y==b.y && a.z==b.z;};
    // The quarter behind the door ends on the buttress in a step: sink its edge into the skin.
    // First of all, while the patch still lies in one piece among the vertices.
    for(float s:{-1.f,1.f}) {
        auto edge=[&](float v){return donor(d,s*lerpf(.743f,.642f,v),lerpf(.972f,1.114f,v),.632f+.076f*(1-v));};
        const unsigned rows=d.close?22:9,row=6; auto& v=m.shell.verts;
        const Vec3 first=edge(0),last=edge(1);
        for(size_t k=row-1;k+rows*row<v.size();++k) if(lengthSq(v[k].pos-first)<1.e-7f && lengthSq(v[k+rows*row].pos-last)<1.e-7f) {
            const unsigned base=unsigned(k)-(row-1);
            for(unsigned j=0;j<=rows;++j) {
                const Vec3 a=v[base+j*row].pos,b=edge(float(j)/rows);
                const Vec3 to(s*(skin(m.shell,s,b.y,b.z,b.x*s,base,base+(rows+1)*row)-.0035f),b.y,b.z);
                for(unsigned i=1;i<row;++i) v[base+j*row+i].pos=lerp(a,to,i/5.f);
            }
            break;
        }
    }
    // No wing on the lid: the real tail ends in its own lip.
    drop(m.panel[PanelTrunk],[&](Vec3 col,Vec3 p,Vec3){return is(col,carbon) && p.y-g>.86f && p.z<-1.25f;});
    // The roof has the colour of the body, the frames of the windows stay black.
    // Whole patches only: a triangle of two finishes has no shader of its own.
    {
        auto& v=m.shell.verts; const auto& idx=m.shell.idx;
        std::vector<char> roof(v.size());
        for(size_t k=0;k<v.size();++k)
            roof[k]=is(v[k].col,carbon) && v[k].pos.y-g>1.f && v[k].pos.y>roofRail(d,v[k].pos.z)-.036f;
        for(bool again=true;again;) {
            again=false;
            for(size_t k=0;k+2<idx.size();k+=3) {
                char &a=roof[idx[k]],&b=roof[idx[k+1]],&c=roof[idx[k+2]];
                if((a||b||c) && !(a&&b&&c)) {a=b=c=0; again=true;}
            }
        }
        for(size_t k=0;k<v.size();++k) if(roof[k]) v[k].col=d.paint;
    }
    // No board under the nose: the bumper of the source comes down to its own tray, as the real one.
    // The traffic model has no tray there: it keeps the board, without the upright fins.
    drop(m.panel[PanelFrontBumper],[&](Vec3 col,Vec3 p,Vec3 n){
        if(d.close) return (is(col,carbon) || is(col,graphite)) && p.y-g<.24f && p.z>1.6f;
        return is(col,carbon) && std::fabs(p.x)>.78f && std::fabs(n.x)>.6f && p.y-g>.186f;
    });
    // The same at the tail: the source has its own diffuser with fins, behind the tray.
    if(d.close) drop(m.panel[PanelRearBumper],[&](Vec3 col,Vec3 p,Vec3){return (is(col,carbon) || is(col,graphite)) && p.y-g<.29f;});
    // Sills: the source has its own, in the colour of the body, under the carbon boards.
    drop(m.shell,[&](Vec3 col,Vec3 p,Vec3){return (is(col,carbon)||is(col,graphite)) && p.y-g<.34f && std::fabs(p.x)>.70f && p.z<.72f && p.z>-1.05f;});
    // Three corners at the foot of each front pillar are shaded across it: as those round them.
    for(float s:{-1.f,1.f}) {
        auto& v=m.shell.verts; std::vector<Vec3> sum(v.size());
        auto odd=[&](unsigned k){return lengthSq(v[k].pos-Vec3(s*.7335f,g+.930f,.536f))<sq(.0125f);};
        for(size_t i=0;i+2<m.shell.idx.size();i+=3) for(int a=0;a<3;++a) if(odd(m.shell.idx[i+a]))
            for(int b=1;b<3;++b) if(!odd(m.shell.idx[i+(a+b)%3])) sum[m.shell.idx[i+a]]+=v[m.shell.idx[i+(a+b)%3]].nrm;
        for(size_t k=0;k<v.size();++k) if(lengthSq(sum[k])>.01f) v[k].nrm=normalize(sum[k]);
    }
    // The recess of a shield in each front wing: close it with the skin round it.
    for(float s:{-1.f,1.f}) {
        const float y0=g+.664f,y1=g+.782f,z0=.722f,z1=.824f;
        constexpr int N=8; float a[N+1],b[N+1];
        for(int i=0;i<=N;++i) {
            const float y=lerpf(y0,y1,float(i)/N),t=float(i)/N;
            a[i]=skin(m.shell,s,y,z0,.951f-.100f*t*t); b[i]=skin(m.shell,s,y,z1,.966f-.098f*t*t);
        }
        patch(m.shell,d.close?8:2,d.close?N:4,X*s,d.paint,[&](float u,float v) {
            const float f=v*N; const int i=std::min(N-1,int(f+1.e-4f));
            const float e=std::min(std::min(u,1-u),std::min(v,1-v));
            return Vec3(s*(lerpf(lerpf(a[i],a[i+1],f-i),lerpf(b[i],b[i+1],f-i),u)+.0012f*smooth(e*8)-.0006f),lerpf(y0,y1,v),lerpf(z0,z1,u));
        });
        // Behind the front wheel the wing was open to the dash: a splash wall between them.
        for(float n:{-1.f,1.f}) patch(n<0 && d.close?m.cabin:m.shell,2,d.close?8:3,Z*n,n<0?dark:shadow,[&](float u,float v) {
            const float y=lerpf(.17f,.735f,v);
            const float x=skin(m.shell,s,g+y,.712f,.90f)-.014f;
            return Vec3(s*lerpf(.590f,x,u),g+y,.712f);
        });
    }
    // Nothing of the cabin through the slots beside the lamps and the ducts of the doors.
    patch(m.shell,4,3,Z,shadow,[&](float u,float v){return Vec3((2*u-1)*.62f,g+lerpf(.40f,.79f,v),.722f);});
    for(float s:{-1.f,1.f}) patch(m.panel[s<0?PanelDoorL:PanelDoorR],2,2,X*s,ink,[&](float u,float v){
        return Vec3(s*.790f,g+lerpf(.30f,.57f,v),lerpf(-.31f,.19f,u));
    });
    if(d.close) for(auto& v:m.cabin.verts) if(is(v.col,shadow) && v.pos.y-g>1.f) v.col=soft;
}
} // namespace sportsCab

template<> struct OwnCabin<CarKind::Sports> {
    static constexpr Own kind = Own::Whole;
    static void build(Design& d) {
        using namespace sportsCab;
        auto& live=d.m.live;
        const auto cover=[&](Vec3 c,Cover t){live.covers.push_back({c,int(t)});};
        cover(black,Cover::Hide); cover(tan,Cover::Hide); cover(tanHole,Cover::Perforated); cover(weave,Cover::Carbon);
        cover(soft,Cover::Suede); cover(plastic,Cover::Polymer); cover(dark,Cover::Polymer); cover(pipe,Cover::Hide);
        cover(stitch,Cover::Cloth); cover(steel,Cover::Brushed); cover(carpet,Cover::Cloth); cover(mat,Cover::Cloth); cover(lampRed,Cover::Lacquer);
        cover(yellow,Cover::Lacquer); cover(blue,Cover::Lacquer); cover(grip,Cover::Hide); cover(webbing,Cover::Cloth);
        cover(milkPrint,Cover::Polymer); cover(dialInk,Cover::Lacquer);
        live.tank=86.f;
        instruments(d.m,d.g,carSpec(CarKind::Sports).engine.redlineRpm);
        rimMarks(d.m,carSpec(CarKind::Sports).engine.redlineRpm);
        print(d.m,d.g);
        pedals(d);
        corners(d);
    }
    static void body(Design& d) { sportsCab::outside(d); }
};
