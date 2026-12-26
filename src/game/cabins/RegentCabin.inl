// Regent: the cabin, after Rolls-Royce Ghost. Model assets/cars/regent.glb.
// The tub, the lining and the backs of the door cards come out of the source
// (tools/vehicles/cabins/regent.mjs); everything with an edge is drawn here.
// Heights in this file are above the road, `at()` turns them into body space.
namespace regentCab {
using dialPrint::stroke;
const Vec3 hide(.72f,.590f,.405f),fold(.61f,.490f,.325f),deep(.030f,.034f,.062f),welt(.040f,.045f,.085f);
const Vec3 wood(.235f,.094f,.028f),lining(.63f,.545f,.415f),pile(.60f,.495f,.355f),mat(.67f,.560f,.410f);
const Vec3 black(.007f,.008f,.010f),rubber(.031f,.033f,.037f);
const Vec3 chrome(.80f,.82f,.84f),satin(.44f,.46f,.48f),shade(.20f,.21f,.23f);
const Vec3 print(.90f,.91f,.88f),dim(.42f,.43f,.41f),warm(1.f,.74f,.42f),hand(1.f,.30f,.05f);

const std::pair<Vec3,Cover> table[]={
    {hide,Cover::Hide},{fold,Cover::Hide},{deep,Cover::Hide},{welt,Cover::Hide},{wood,Cover::Walnut},
    {lining,Cover::Hide},{pile,Cover::Cloth},{mat,Cover::Cloth},{black,Cover::Lacquer},{rubber,Cover::Polymer},
    {chrome,Cover::Brushed},{satin,Cover::Brushed},{shade,Cover::Brushed}
};
// The doors swing with the body panels, so their trim is tagged here.
void dress(Mesh& m) {
    for(auto& v:m.verts) for(const auto& t:table)
        if(lengthSq(v.col-t.first)<1.e-7f) {v.uv[0]=-float(t.second);break;}
}

float ease(float u) {return .5f-.5f*std::cos(PI*saturate(u));}      // samples gather at both ends
float pw(float x,float p) {return std::pow(std::max(0.f,x),p);}      // sin(PI) is a hair below zero
// A closed line round a rounded rectangle of half sizes 1, k its squareness.
Vec3 loop(float t,float k) {
    const float a=TWO_PI*t,cs=std::cos(a),sn=std::sin(a);
    const float r=std::pow(std::pow(std::fabs(cs),k)+std::pow(std::fabs(sn),k),-1/k);
    return Vec3(cs*r,sn*r,0);
}
// ---- soft shapes ----------------------------------------------------------
// A cushion: a box swollen towards an ellipsoid. `k` 2.5 is plump, 6 is firm.
void pillow(Mesh& m,Vec3 p,Vec3 half,float k,Vec3 col,Quat rot=flat,int n=7) {
    for(int i=0;i<3;++i) for(float side:{-1.f,1.f}) {
        const Vec3 a=i==0?X:i==1?Y:Z,b=i==0?Z:X,d=i==1?Z:Y;
        const size_t from=m.verts.size();
        std::vector<Vec3> nrm;
        patch(m,n,n,rotate(rot,a*side),col,[&](float u,float v) {
            auto bend=[](float t){t=2*t-1;return t*(1.28f-.28f*t*t);};
            const Vec3 q=a*side+b*bend(u)+d*bend(v);
            const Vec3 e(std::pow(std::fabs(q.x),k),std::pow(std::fabs(q.y),k),std::pow(std::fabs(q.z),k));
            const float s=std::pow(e.x+e.y+e.z,-1.f/k);
            auto grad=[&](float c,float h){return (c<0?-1.f:1.f)*std::pow(std::fabs(c),k-1)/h;};
            nrm.push_back(normalizeSafe(rotate(rot,Vec3(grad(q.x,half.x),grad(q.y,half.y),grad(q.z,half.z))),a*side));
            return p+rotate(rot,Vec3(q.x*half.x,q.y*half.y,q.z*half.z)*s);
        });
        for(size_t j=0;j<nrm.size();++j) m.verts[from+j].nrm=nrm[j];
    }
}
// A cord along a curve: piping, chrome beading, belts of the console.
template<class Curve> void cord(Mesh& m,int n,float r,Vec3 col,Curve at,int sides=5) {
    std::vector<Vec3> p(n+1);
    for(int i=0;i<=n;++i) p[i]=at(float(i)/n);
    const uint32_t base=uint32_t(m.verts.size());
    Vec3 u=normalizeSafe(cross(p[1]-p[0],Vec3(.31f,.83f,.46f)),X);
    for(int i=0;i<=n;++i) {
        const Vec3 d=normalizeSafe(p[std::min(i+1,n)]-p[std::max(i-1,0)],Z);
        u=normalizeSafe(u-d*dot(u,d),X);
        const Vec3 w=cross(d,u);
        for(int j=0;j<sides;++j) {
            const float a=TWO_PI*j/sides;
            SimpleVertex v{};
            v.nrm=u*std::cos(a)+w*std::sin(a);
            v.pos=p[i]+v.nrm*r;
            v.col=col;
            m.verts.push_back(v);
        }
    }
    for(int i=0;i<n;++i) for(int j=0;j<sides;++j) {
        const uint32_t a=base+i*sides+j,b=base+i*sides+(j+1)%sides,c=a+sides,d=b+sides;
        const Vec3 out=m.verts[a].nrm+m.verts[b].nrm;
        emitTri(m,a,b,c,out);
        emitTri(m,b,d,c,out);
    }
}
// Stitches lie on the surface: `at` gives points already lifted off it.
template<class Curve> void stitches(Mesh& m,int n,Vec3 out,Vec3 col,Curve at,float w=.0013f) {
    for(int i=0;i<n;++i) stroke(m,out,at((i+.2f)/n),at((i+.8f)/n),w,col);
}

// ---- thin lettering -------------------------------------------------------
// Strokes on a grid of 4 by 6; a space lifts the pen.
const char* glyph(char c) {
    switch(c) {
    case '0': case 'O': return "10 30 41 45 36 16 05 01 10";
    case '1': return "15 26 20";
    case '2': return "05 16 36 45 44 00 40";
    case '3': return "05 16 36 45 44 33 42 41 30 10 01/13 33";
    case '4': return "30 36 02 42";
    case '5': return "46 06 04 34 43 41 30 10 01";
    case '6': return "45 36 16 05 01 10 30 41 42 33 03";
    case '7': return "06 46 10";
    case '8': return "13 04 05 16 36 45 44 33 13 02 01 10 30 41 42 33";
    case '9': return "01 10 30 41 45 36 16 05 04 13 43";
    case 'A': return "00 26 40/12 32";
    case 'B': return "00 06 36 45 44 33 03/33 42 41 30 00";
    case 'C': return "45 36 16 05 01 10 30 41";
    case 'D': return "00 06 26 44 42 20 00";
    case 'E': return "40 00 06 46/03 33";
    case 'F': return "00 06 46/03 33";
    case 'G': return "45 36 16 05 01 10 30 41 43 23";
    case 'H': return "00 06/40 46/03 43";
    case 'I': return "20 26";
    case 'K': return "00 06/46 02/13 40";
    case 'L': return "06 00 40";
    case 'M': return "00 06 23 46 40";
    case 'N': return "00 06 40 46";
    case 'P': return "00 06 36 45 44 33 03";
    case 'R': return "00 06 36 45 44 33 03/23 40";
    case 'S': return "45 36 16 05 04 13 33 42 41 30 10 01";
    case 'T': return "20 26/06 46";
    case 'U': return "06 01 10 30 41 46";
    case 'V': return "06 20 46";
    case 'W': return "06 10 24 30 46";
    case 'X': return "00 46/06 40";
    case 'Y': return "06 23 46/23 20";
    case '%': return "00 46/05 15 16 06 05/30 40 41 31 30";
    case '/': return "00 46";
    case '-': return "13 33";
    default: return "";
    }
}
// The common emitter drops triangles under a square millimetre; these are smaller.
void hair(Mesh& m,Vec3 out,Vec3 a,Vec3 b,float width,Vec3 col) {
    const Vec3 w=normalizeSafe(cross(out,b-a),X)*(.5f*width);
    const uint32_t base=uint32_t(m.verts.size());
    for(Vec3 p:{a-w,a+w,b+w,b-w}) {SimpleVertex v{};v.pos=p;v.nrm=out;v.col=col;m.verts.push_back(v);}
    const bool turn=dot(cross(w,b-a),out)<0;
    for(int k:{0,1,2,0,2,3}) m.idx.push_back(base+(turn?(k?4-k:0):k));
}
// `h` is the height of a capital, the text is centred on p and faces -Z of q.
void write(Mesh& m,Vec3 p,Quat q,const char* text,float h,Vec3 col,float weight=.13f) {
    const float s=h/6,step=5.6f*s;
    float x=-.5f*(step*std::strlen(text)-1.6f*s);
    const Vec3 out=rotate(q,-Z);
    for(;*text;++text,x+=step) {
        const char* g=glyph(*text);
        auto pt=[&](const char* c){return p+rotate(q,Vec3(x+s*(c[0]-'0'),s*(c[1]-'0')-.5f*h,0));};
        while(*g) {
            const Vec3 a=pt(g);
            g+=2;
            if(*g==' ') {
                const Vec3 b=pt(++g),d=normalizeSafe(b-a,X)*(.36f*weight*h);
                hair(m,out,a-d,b+d,weight*h,col);
            } else if(*g=='/') ++g;
        }
    }
}
void number(Mesh& m,Vec3 p,Quat q,int n,float h,Vec3 col) { write(m,p,q,std::to_string(n).c_str(),h,col); }

// ---- the pieces -----------------------------------------------------------
struct Cab {
    Design& d;
    Mesh &c,&bright,&glow;
    float g,seatX;
    Vec3 at(float x,float y,float z) const {return {x,g+y,z};}

    // Wood ends in a rounded opening round the dials: half width at a height.
    static constexpr float woodLow=.880f,woodTop=1.020f,dialX=-.3762f;
    float faceZ(float x) const {return .470f-.040f*sq(sq(x/.76f));}
    float crown(float x) const {return 1.082f+.020f*std::exp(-sq(sq((x-dialX)/.235f)));}

    // A round ball vent standing on its board: chrome ring, dark throat, a ball
    // with vanes and the pull knob that shuts it.
    void vent(Vec3 p,Quat q,float r,float turn=0) {
        const Vec3 up=rotate(q,Y),out=rotate(q,-Z),rt=rotate(q,X);
        addCyl(bright,p,p+out*.0115f,r+.0045f,chrome,44);
        sweepArc(p+out*.0115f,out,rt,up,r+.0008f,0,TWO_PI,38,.0036f,.0042f,chrome,bright);
        sweepArc(p+out*.0012f,out,rt,up,r+.0062f,0,TWO_PI,38,.0016f,.0022f,satin,bright);
        disc(c,p+out*.0014f,out,r,black,40);
        sweepArc(p+out*.0075f,out,rt,up,r*.82f,0,TWO_PI,30,.0050f,.0042f,shade,bright);
        const Vec3 aim=normalize(out+rt*turn-up*.10f),h=p+out*.0095f;
        const Vec3 side=normalize(cross(aim,up)),high=cross(side,aim);
        for(int k=-2;k<=2;++k) {
            const float y=.27f*k*r,w=std::sqrt(std::max(0.f,sq(r*.77f)-y*y));
            const Vec3 e=h+high*y;
            patch(c,6,2,aim,rubber,[&](float u,float v){return e+side*((2*u-1)*w)+high*((v-.5f)*.0036f)+aim*(.0030f*std::sin(PI*v));});
            for(float f:{-1.f,1.f}) patch(c,6,1,high*f,rubber,[&](float u,float v){return e+side*((2*u-1)*w)+high*(.0018f*f)-aim*(.0080f*v);});
        }
        addCyl(bright,h,h+aim*.0075f,.0032f,chrome,10);
        addCyl(bright,h+aim*.0065f,h+aim*.0110f,r*.175f,chrome,22);
        disc(bright,h+aim*.0110f,aim,r*.175f,chrome,22);
    }

    // ---- dash ---------------------------------------------------------
    void dash() {
        const float end=.752f;
        // Upper pad: tucked under the glass, a soft roll towards the cabin.
        auto top=[&](float u,float v) {
            const float x=(2*u-1)*lerpf(end,.812f,smooth(v*1.5f)),q=sq(x/.8f);
            const float side=smooth((std::fabs(x)-.6f)/.1f);     // the cowl comes down to the pad there
            const float z=lerpf(faceZ(end*(2*u-1))+.022f,.790f-.095f*q-.024f*side,v);
            return at(x,lerpf(crown(x),1.112f-.036f*q-.004f*side,smooth(v))-.004f*sq(q)*(1-v),z);
        };
        patch(c,72,12,Y,deep,top);
        auto roll=[&](float u,float v) {        // v 0 at the crown, 1 at the wood
            const Vec3 a=top(u,0);
            const float x=end*(2*u-1),low=g+woodTop+.0035f,t=v*PI;
            const float h=.5f*(a.y-low);
            return Vec3(a.x,low+h*(1+std::cos(t)),a.z-(.030f+.10f*(h-.030f))*std::sin(t)-.0155f*v);
        };
        patch(c,72,10,-Z,deep,roll);
        stitches(c,150,normalize(Vec3(0,.6f,-.8f)),hide,[&](float u){return roll(u,.26f)+Vec3(0,.0007f,-.0011f);});
        // Bright line, the wood with a rounded opening for the dials.
        auto face=[&](float x,float y,float lift=0) {
            const float t=(y-woodLow)/(woodTop-woodLow);
            return at(x,y,faceZ(x)-.002f+.010f*t-.0045f*std::sin(PI*saturate(t))-lift);
        };
        auto edge=[&](float v){return .202f-.045f*std::pow(std::fabs(2*v-1),5.f);};
        for(float s:{-1.f,1.f}) {
            auto panel=[&](float u,float v) {
                const float a=dialX+s*edge(v),b=s*(end-.012f);
                return face(lerpf(a,b,u),lerpf(woodLow,woodTop,v));
            };
            patch(c,s<0?18:60,14,-Z,wood,panel);
            // Turned-in edge of the opening down to the dial board.
            patch(c,2,26,X*-s,deep,[&](float u,float v){return panel(0,v)+Z*(.075f*u);});
            cord(bright,24,.0024f,chrome,[&](float t){return panel(0,t)-Z*.0004f;});
        }
        for(int k=0;k<2;++k) {
            const float y=k?woodTop+.003f:woodLow-.003f;
            cord(bright,80,.0033f,chrome,[&](float u){return face(end*(2*u-1),y,.001f);});
        }
        // Lower half: a stitched leather roll and the knee pad under it.
        auto lower=[&](float u,float v) {
            const float x=end*(2*u-1),t=v*PI;
            const float h=.046f+.006f*std::sin(PI*u);
            return at(x,woodLow-.006f-h*(1-std::cos(t)),faceZ(x)+.006f+.022f*v-.034f*pw(std::sin(t),.8f));
        };
        patch(c,64,12,-Z,hide,lower);
        for(float v:{.20f,.80f}) stitches(c,170,normalize(Vec3(0,v<.5f?.5f:-.5f,-.8f)),deep,[&](float u){return lower(u,v)+Vec3(0,v<.5f?.0006f:-.0006f,-.0010f);},.0011f);
        auto knee=[&](float u,float v) {
            const Vec3 a=lower(u,1);
            return a+Vec3(0,-.150f*v,.006f+.120f*v*v-.010f*std::sin(PI*v));
        };
        patch(c,60,8,-Z,hide,knee);
        patch(c,40,6,-Y,deep,[&](float u,float v){return lerp(knee(u,1),at(end*(2*u-1),.600f,.985f),v);});
        // Glove box: a joint all round, a press button in chrome.
        auto box=[&](float t) {
            const float w=.215f,s=4*t;
            float a,b;
            if(s<1) {a=s;b=0;} else if(s<2) {a=1;b=s-1;} else if(s<3) {a=3-s;b=1;} else {a=0;b=4-s;}
            const float x=.445f+w*(2*a-1);
            return knee(.5f+.5f*x/end,.10f+.80f*b)-Z*.0004f;
        };
        cord(c,88,.0016f,deep,box,6);
        const Vec3 key=knee(.5f+.5f*.445f/end,.15f);
        addCyl(bright,key+Z*.006f,key-Z*.006f,.0085f,chrome,24);
        disc(bright,key-Z*.006f,-Z,.0085f,chrome,24);
        // Vents at the far ends, set in the wood.
        for(float s:{-1.f,1.f}) {
            const float x=s*.672f;
            vent(face(x,.951f,.0035f),Quat::rotY(s*.13f),.040f,-s*.25f);
        }
    }

    // ---- dials --------------------------------------------------------
    void ring(Vec3 p,Quat q,float r) {
        const Vec3 up=rotate(q,Y),out=rotate(q,-Z);
        addCyl(c,p-out*.014f,p+out*.002f,r+.004f,black,56);
        disc(glow,p,out,r+.001f,Vec3(.0035f,.004f,.005f),64);
        sweepArc(p+out*.004f,out,X,up,r+.0036f,0,TWO_PI,56,.0050f,.0036f,chrome,bright);
        sweepArc(p+out*.002f,out,X,up,r+.0004f,0,TWO_PI,48,.0016f,.0012f,shade,bright);
    }
    void dials() {
        auto& live=d.m.live;
        const Quat q=Quat::rotX(.40f);
        const Vec3 up=rotate(q,Y),out=rotate(q,-Z),p0=at(dialX,.938f,.512f);
        auto f=[&](float x,float y,float z=0.f){return p0+X*x+up*y+out*z;};
        // The board: satin black, inside the opening of the wood.
        patch(c,24,8,out,deep,[&](float u,float v){return f(.222f*(2*u-1),lerpf(-.082f,.092f,v),-.010f);});
        patch(c,30,4,-Y,deep,[&](float u,float v) {
            const float x=.215f*(2*u-1);
            return lerp(at(dialX+x,woodTop+.010f,faceZ(dialX+x)+.004f),f(x,.091f,-.012f),v);
        });
        patch(c,24,3,Y,deep,[&](float u,float v) {
            const float x=.215f*(2*u-1);
            return lerp(at(dialX+x,woodLow-.002f,faceZ(dialX+x)-.002f),f(x,-.076f,-.010f),v);
        });
        const float sweep=2.25f;
        auto ray=[&](float a){return X*std::sin(a)+up*std::cos(a);};
        auto dial=[&](Vec3 p,float r,int majors,int minors,float a0,float a1,float len) {
            for(int i=0;i<=majors*minors;++i) {
                const Vec3 v=ray(lerpf(a0,a1,float(i)/(majors*minors)));
                const bool big=i%minors==0;
                stroke(glow,out,p+v*(r-.0018f)+out*.0008f,p+v*(r-(big?len:len*.56f))+out*.0008f,big?.0014f:.0007f,big?print:dim);
            }
            sweepArc(p+out*.0006f,out,up,X,r-.0014f,a0,a1,56,.0002f,.00035f,dim,glow);
        };
        auto cap=[&](Vec3 p,float r) {
            addCyl(bright,p+out*.002f,p+out*.0062f,r,satin,28);
            disc(bright,p+out*.0062f,out,r,chrome,28);
            disc(c,p+out*.0065f,out,r*.62f,black,22);
        };
        // Speed in the middle, the largest.
        const Vec3 mid=f(0,.002f),left=f(-.118f,-.007f),right=f(.118f,-.007f);
        const float R=.058f,S=.045f;
        ring(mid,q,R);
        dial(mid,R,7,4,-sweep,sweep,.0088f);
        for(int i=0;i<=7;++i) number(glow,mid+ray(lerpf(-sweep,sweep,i/7.f))*(R-.0170f)+out*.0008f,q,40*i,.0072f,print);
        write(glow,mid+up*.019f+out*.0008f,q,"KM/H",.0036f,dim);
        // A window for gear and revs, the only digits on the board.
        pad(glow,mid-up*.0275f+out*.0004f,{.0150f,.0092f,.0006f},.0005f,Vec3(.010f,.013f,.016f),q);
        d.m.readout=mid-up*.0245f+out*.0014f;
        live.texts.push_back({d.m.readout,q,CabinLive::Writes::Gear,.125f,.005f,print});
        live.texts.push_back({mid-up*.0326f+out*.0014f,q,CabinLive::Writes::Rpm,.066f,.0030f,dim});
        write(glow,mid-up*.0430f+out*.0008f,q,"RPM",.0026f,dim);
        // Power in reserve: full with the car standing, empties under load.
        ring(left,q,S);
        dial(left,S,5,4,-sweep,sweep,.0074f);
        for(int i=0;i<=5;++i) number(glow,left+ray(lerpf(-sweep,sweep,i/5.f))*(S-.0138f)+out*.0008f,q,100-20*i,.0055f,print);
        write(glow,left-up*.0170f+out*.0008f,q,"POWER",.0036f,print);
        write(glow,left-up*.0232f+out*.0008f,q,"RESERVE",.0030f,dim);
        write(glow,left-up*.0295f+out*.0008f,q,"%",.0032f,dim);
        // Fuel over temperature in one dial, a hand for each.
        ring(right,q,S);
        dial(right,S,4,2,-1.15f,1.15f,.0074f);
        dial(right,S,4,2,PI+1.15f,PI-1.15f,.0074f);
        write(glow,right+ray(-1.15f)*(S-.0125f)+out*.0008f,q,"E",.0048f,print);
        write(glow,right+ray(1.15f)*(S-.0125f)+out*.0008f,q,"F",.0048f,print);
        write(glow,right+ray(PI+1.15f)*(S-.0125f)+out*.0008f,q,"C",.0048f,print);
        write(glow,right+ray(PI-1.15f)*(S-.0125f)+out*.0008f,q,"H",.0048f,print);
        write(glow,right+up*.0165f+out*.0008f,q,"FUEL",.0032f,dim);
        write(glow,right-up*.0165f+out*.0008f,q,"TEMP",.0032f,dim);
        sweepArc(right+out*.0006f,out,up,X,S-.0030f,-1.15f,-.90f,8,.0002f,.0012f,hand,glow);
        for(Vec3 p:{mid,left,right}) cap(p,p.x==mid.x?.0070f:.0058f);
        using R_=CabinLive::Reads;
        auto needle=[&](Vec3 p,R_ what,float lo,float hi,float a0,float a1,float len,float w){
            CabinLive::Hand h;
            h.at=p+out*.0044f;h.rot=q;h.reads=what;h.lo=lo;h.hi=hi;h.sweepFrom=a0;h.sweepTo=a1;h.length=len;h.width=w;h.tint=hand;
            live.hands.push_back(h);
        };
        needle(mid,R_::Kmh,0,280,sweep,-sweep,R-.0060f,.0030f);
        needle(left,R_::Horsepower,0,520,sweep,-sweep,S-.0055f,.0026f);
        needle(right,R_::Fuel,0,1,1.15f,-1.15f,S-.0065f,.0024f);
        needle(right,R_::Coolant,50,130,PI-1.15f,PI+1.15f,S-.0065f,.0024f);
        d.m.dial[0]=mid+out*.0044f;
        d.m.dial[1]=left+out*.0044f;
        using T=CabinLive::Tells;
        const T tells[]={T::Lights,T::Brake,T::Abs,T::Traction};
        for(int i=0;i<4;++i) live.lamps.push_back({f(i%2?.062f:-.062f,i<2?.040f:-.046f,.001f),q,tells[i],.115f});
    }

    // ---- centre of the dash -------------------------------------------
    void stack() {
        auto& live=d.m.live;
        const Quat q=Quat::rotX(.18f);
        const Vec3 up=rotate(q,Y),out=rotate(q,-Z),p0=at(0,1.014f,.452f);
        auto f=[&](float x,float y,float z=0.f){return p0+X*x+up*y+out*z;};
        auto half=[](float y){return .150f-.020f*smooth((-.09f-y)/.20f);};
        const float foot=-.330f;
        // One wooden board from the screen to the tunnel, its sides in leather.
        const float sy=-.053f,ledge=-.110f;
        patch(c,20,18,out,wood,[&](float u,float v) {
            const float y=lerpf(ledge,foot,v);
            return f(half(y)*(2*u-1),y);
        });
        auto hole=[&](float u,float v,float deepth) {   // round the frame, v 0 at its outer line
            const float s=4*u,k=s-std::floor(s);
            const int e=int(s)%4;
            const Vec3 o=e==0?Vec3(1,2*k-1,0):e==1?Vec3(1-2*k,1,0):e==2?Vec3(-1,1-2*k,0):Vec3(2*k-1,-1,0);
            const float r=std::pow(std::pow(std::fabs(o.x),7.f)+std::pow(std::fabs(o.y),7.f),-1/7.f);
            const Vec3 in(o.x*r*.1185f,sy+o.y*r*.0470f,0),rim(o.x*.150f,o.y>0?lerpf(sy,.004f,o.y):lerpf(sy,ledge,-o.y),0);
            const Vec3 p=lerp(rim,in,v);
            return f(p.x,p.y,-deepth);
        };
        patch(c,64,3,out,wood,[&](float u,float v){return hole(u,v,0);});
        for(int e=0;e<4;++e) patch(c,16,1,e==0?-X:e==1?-up:e==2?X:up,black,[&](float u,float v){return hole((e+std::min(u,.9999f))*.25f,1,.012f*v);});
        for(float s:{-1.f,1.f}) {
            patch(c,4,24,X*s,hide,[&](float u,float v) {
                const Vec3 p=f(s*half(lerpf(.004f,foot,v)),lerpf(.004f,foot,v));
                return p+Z*(u*(.620f-p.z))+X*(s*.004f*std::sin(PI*u));
            });
            cord(bright,40,.0030f,chrome,[&](float t){const float y=lerpf(.004f,foot,t);return f(s*half(y),y,.001f);});
        }
        cord(bright,20,.0030f,chrome,[&](float t){return f(.150f*(2*t-1),.004f,.001f);});

        // The screen lies behind the board; its wooden lid is folded down
        // and makes the ledge under it.
        addBox(c,f(0,sy,-.0135f),{.122f,.050f,.0015f},q,black);
        cord(bright,88,.0026f,chrome,[&](float t){const Vec3 a=loop(t,7);return f(.1185f*a.x,sy+.0470f*a.y,.0006f);});
        picture(q,f(0,sy-.0010f,-.0112f));
        const Vec3 lid=f(0,-.1155f,.0125f);
        const Quat lq=Quat::rotX(1.02f);
        pad(c,lid,{.119f,.0150f,.0034f},.0030f,wood,lq);
        cord(bright,24,.0019f,chrome,[&](float t){return lid+X*(.117f*(2*t-1))+rotate(lq,Vec3(0,-.0150f,-.0012f));});
        pad(bright,lid+rotate(lq,Vec3(0,-.0130f,-.0040f)),{.018f,.0028f,.0014f},.0012f,chrome,lq);

        // Two ball vents and the clock between them, on a bright rail.
        const float vy=-.171f;
        for(float s:{-1.f,1.f}) vent(f(s*.0915f,vy),q,.0335f,-s*.12f);
        const Vec3 clock=f(0,vy,.0060f);
        clockFace(clock,q,.0285f);

        // Organ-stop keys, seven in a row.
        for(int i=-3;i<=3;++i) {
            const Vec3 p=f(i*.0325f,-.2245f,.002f);
            pad(bright,p,{.0125f,.0052f,.0060f},.0042f,i?chrome:satin,q);
            if(i==0) {
                for(int k=0;k<3;++k) {
                    auto c3=[&](int j){return p+out*.0064f+X*(.0040f*std::sin(j*TWO_PI/3))+up*(.0040f*std::cos(j*TWO_PI/3)-.0006f);};
                    stroke(glow,out,c3(k),c3(k+1),.0009f,red);
                }
            } else stroke(glow,out,p+X*-.0035f+out*.0064f,p+X*.0035f+out*.0064f,.0007f,dim);
        }
        // Climate: a wheel each for upper, lower and air, blue to red.
        for(int i=-1;i<=1;++i) {
            const Vec3 p=f(i*.0720f,-.2730f,.001f);
            const float r=i?.0225f:.0180f;
            sweepArc(p,out,X,up,r+.0026f,0,TWO_PI,48,.0028f,.0018f,shade,bright);
            addCyl(bright,p-out*.004f,p+out*.0125f,r,chrome,44);
            for(int k=0;k<36;++k) {
                const Vec3 a=(X*std::cos(k*TWO_PI/36)+up*std::sin(k*TWO_PI/36))*(r+.0002f);
                addCyl(bright,p+a+out*.001f,p+a+out*.0105f,.0009f,satin,5);
            }
            disc(bright,p+out*.0125f,out,r,chrome,44);
            disc(c,p+out*.0128f,out,r*.80f,black,40);
            stroke(glow,out,p+out*.0131f+up*(r*.46f),p+out*.0131f+up*(r*.74f),.0014f,print);
            if(i) for(float s:{-1.f,1.f}) for(int k=0;k<5;++k) {
                const float a=s*(.55f+.30f*k);
                stroke(glow,out,p+(X*std::sin(a)+up*std::cos(a))*(r+.0062f)+out*.003f,p+(X*std::sin(a)+up*std::cos(a))*(r+.0062f+.0010f*(k+2))+out*.003f,.0011f,
                       s<0?Vec3(.10f,.36f,1.f):Vec3(1.f,.10f,.04f));
            } else write(glow,p+out*.0131f-up*.003f,q,"AUTO",.0042f,dim);
        }
        live.hands.push_back(clockHand(clock,q,CabinLive::Reads::Hour12,.0150f,.0026f));
        live.hands.push_back(clockHand(clock,q,CabinLive::Reads::Minute,.0225f,.0018f));
    }
    CabinLive::Hand clockHand(Vec3 p,Quat q,CabinLive::Reads what,float len,float w) {
        CabinLive::Hand h;
        h.at=p+rotate(q,-Z)*(what==CabinLive::Reads::Minute?.0046f:.0036f);
        h.rot=q;h.reads=what;h.lo=0;h.hi=1;h.length=len;h.width=w;h.tint=Vec3(.94f,.95f,.93f);
        return h;
    }
    void clockFace(Vec3 p,Quat q,float r) {
        const Vec3 up=rotate(q,Y),out=rotate(q,-Z);
        ring(p,q,r);
        sweepArc(p+out*.001f,out,X,up,r+.0074f,0,TWO_PI,56,.0032f,.0020f,satin,bright);
        for(int i=0;i<60;++i) {
            const Vec3 v=X*std::sin(i*PI/30)+up*std::cos(i*PI/30);
            const bool big=i%5==0;
            stroke(glow,out,p+v*(r-.0016f)+out*.0008f,p+v*(r-(big?.0050f:.0030f))+out*.0008f,big?.0011f:.0005f,big?print:dim);
        }
        for(int i=1;i<=12;++i) if(i%3==0) number(glow,p+(X*std::sin(i*PI/6)+up*std::cos(i*PI/6))*(r-.0092f)+out*.0008f,q,i,.0050f,print);
        disc(bright,p+out*.0060f,out,.0022f,chrome,18);
        addCyl(bright,p+out*.001f,p+out*.0060f,.0022f,chrome,14);
    }
    // What the screen shows: a road map, the hour and the way left in the tank.
    void picture(Quat q,Vec3 p) {
        auto& live=d.m.live;
        const Vec3 out=rotate(q,-Z);
        auto f=[&](float x,float y,float z=0.f){return p+rotate(q,Vec3(x,y,-z));};
        auto fill=[&](float x0,float y0,float x1,float y1,Vec3 col,float z=0.f) {
            patch(glow,1,1,out,col,[&](float u,float v){return f(lerpf(x0,x1,u),lerpf(y0,y1,v),z);});
        };
        fill(-.106f,.0275f,.106f,.0375f,{.014f,.018f,.024f});
        fill(-.106f,-.0375f,.040f,.0265f,{.012f,.026f,.030f});
        fill(.042f,-.0375f,.106f,.0265f,{.010f,.013f,.019f});
        // River and streets, clipped to the map by hand.
        patch(glow,16,1,out,{.010f,.060f,.110f},[&](float u,float v) {
            const float x=lerpf(-.106f,.040f,u);
            return f(x,-.020f+.010f*std::sin(26*x+1.f)+.006f*(v-.5f)-.05f*x*(u-.5f),.0002f);
        });
        const Vec3 road(.085f,.092f,.098f);
        const float streets[][4]={{-.106f,.010f,.040f,.019f},{-.106f,-.004f,.040f,.004f},{-.090f,-.037f,-.080f,.026f},{-.058f,-.037f,-.050f,.026f},
            {-.026f,-.037f,-.020f,.026f},{.008f,-.037f,.012f,.026f},{-.106f,-.032f,.040f,-.026f},{-.080f,.026f,.012f,-.037f}};
        for(const auto& s:streets) stroke(glow,out,f(s[0],s[1],.0004f),f(s[2],s[3],.0004f),.0013f,road);
        const float way[][2]={{-.086f,-.0360f},{-.0815f,-.0025f},{-.0230f,.0008f},{-.0205f,.0148f},{.0400f,.0188f}};
        for(int i=0;i<4;++i) stroke(glow,out,f(way[i][0],way[i][1],.0006f),f(way[i+1][0],way[i+1][1],.0006f),.0024f,warm*.8f);
        for(int k=0;k<2;++k) {
            const Vec3 a=f(-.0480f,-.0005f,.0008f+.0002f*k);
            stroke(glow,out,a+rotate(q,Vec3(-.005f,k?-.004f:.004f,0)),a+rotate(q,Vec3(.005f,0,0)),.0024f,print);
        }
        write(glow,f(-.083f,.0325f,.0004f),q,"NAVIGATION",.0044f,print);
        write(glow,f(.074f,.0205f,.0004f),q,"RANGE",.0040f,dim);
        write(glow,f(.0940f,.0080f,.0004f),q,"KM",.0036f,dim);
        live.texts.push_back({f(.0700f,.0080f,.0008f),q,CabinLive::Writes::Range,.150f,.0062f,print});
        live.texts.push_back({f(.0860f,.0325f,.0008f),q,CabinLive::Writes::Clock,.120f,.0052f,print});
        fill(.048f,-.0020f,.100f,-.0014f,road);
        write(glow,f(.074f,-.0100f,.0004f),q,"COOLANT",.0036f,dim);
        write(glow,f(.0900f,-.0225f,.0004f),q,"C",.0036f,dim);
        live.texts.push_back({f(.0700f,-.0225f,.0008f),q,CabinLive::Writes::Coolant,.130f,.0056f,print});
    }

    // ---- between the seats --------------------------------------------
    void tunnel() {
        // The wooden top runs up into the stack in one bend.
        const Quat q=Quat::rotX(.18f);
        const Vec3 join=at(0,1.014f,.452f)+rotate(q,Vec3(0,-.330f,0));
        auto spine=[&](float v) {               // v 0 at the stack, 1 at the arm rest
            const float a=smooth(v*2.6f);
            const Vec3 e=at(0,.660f,.018f);
            Vec3 p=lerp(join,e,v);
            p.y=lerpf(join.y,e.y,std::pow(a,.65f));
            return p;
        };
        auto wide=[](float v){return .130f-.008f*std::sin(PI*v);};
        patch(c,12,26,Y-Z*.4f,wood,[&](float u,float v){return spine(v)+X*(wide(v)*(2*u-1))+Y*(.003f*(1-sq(2*u-1)));});
        for(float s:{-1.f,1.f}) {
            cord(bright,30,.0032f,chrome,[&](float t){return spine(t)+X*(s*wide(t))+Y*.001f;});
            auto wall=[&](float u,float v) {    // leather flank, full length
                const float z=lerpf(.80f,-.43f,u);
                const float t=saturate((join.z-z)/(join.z-.018f));
                const float y=lerpf(spine(t).y-g-.004f,.33f,v);
                return at(s*(wide(t)+.010f*std::sin(PI*std::min(1.f,2.4f*v))-.004f*v),y,z);
            };
            patch(c,44,12,X*s,hide,wall);
            stitches(c,120,X*s,deep,[&](float u){return wall(u,.13f)+X*(s*.0010f);},.0012f);
            // Piping where the flank meets the carpet, and a carpeted foot.
            patch(c,30,3,X*s,pile,[&](float u,float v){return at(s*(.131f+.006f*v),.415f-.085f*v,lerpf(.90f,-.43f,u));});
            cord(c,40,.0032f,welt,[&](float t){return at(s*.1315f,.415f,lerpf(.90f,-.43f,t));});
        }
        patch(c,2,10,Y,fold,[&](float u,float v){return at(.1300f*(2*u-1),.6572f,lerpf(.030f,-.431f,v));});
        for(float s:{-1.f,1.f}) cord(c,24,.0026f,welt,[&](float t){return at(s*.1290f,.6572f,lerpf(.022f,-.428f,t));});
        // Covered cup holders with a split wooden lid, then the turning knob.
        for(float s:{-1.f,1.f}) {
            const Vec3 p=at(s*.047f,.6655f,.235f);
            pad(c,p,{.044f,.0048f,.062f},.0040f,wood);
            auto rim=[&](float t) {
                const float a=TWO_PI*t,cs=std::cos(a),sn=std::sin(a),k=std::pow(std::pow(std::fabs(cs),26.f)+std::pow(std::fabs(sn),26.f),-1/26.f);
                return p+Vec3(.0445f*cs*k,.0018f,.0625f*sn*k);
            };
            cord(bright,96,.0016f,chrome,rim);
            pad(bright,p+Vec3(-s*.030f,.0062f,0),{.0045f,.0022f,.016f},.0020f,chrome);
        }
        const Vec3 knob=at(0,.664f,.122f);
        disc(c,knob+Y*.0015f,Y,.040f,black,44);
        sweepArc(knob+Y*.0015f,Y,X,Z,.0405f,0,TWO_PI,56,.0022f,.0020f,chrome,bright);
        addCyl(bright,knob,knob+Y*.019f,.0235f,chrome,44);
        for(int k=0;k<40;++k) {
            const Vec3 a=(X*std::cos(k*TWO_PI/40)+Z*std::sin(k*TWO_PI/40))*.0237f;
            addCyl(bright,knob+a+Y*.004f,knob+a+Y*.016f,.0009f,satin,5);
        }
        disc(bright,knob+Y*.019f,Y,.0235f,chrome,44);
        disc(c,knob+Y*.0194f,Y,.0185f,black,40);
        crownMark(c,knob+Y*.0198f,Quat::rotX(HALF_PI),.0085f,chrome);
        for(float s:{-1.f,1.f}) for(int k=0;k<3;++k) {
            const Vec3 p=at(s*(.060f+.024f*(k==1)),.6665f,.122f+.024f*(k-1));
            pad(bright,p,{.0095f,.0036f,.0085f},.0030f,satin);
        }
        // Arm rest: two soft lids that open like wings, a wooden box below.
        for(float s:{-1.f,1.f}) {
            pillow(c,at(s*.0610f,.735f,-.170f),{.0620f,.0300f,.215f},4.2f,hide,flat,12);
            cord(c,56,.0024f,welt,[&](float t) {
                const float a=TWO_PI*t,cs=std::cos(a),sn=std::sin(a),k=std::pow(std::pow(std::fabs(cs),4.2f)+std::pow(std::fabs(sn),4.2f),-1/4.2f);
                return at(s*.0610f+.0622f*cs*k,.735f,-.170f+.2155f*sn*k);
            });
        }
        pad(c,at(0,.686f,-.180f),{.121f,.032f,.212f},.012f,wood);
        cord(bright,30,.0026f,chrome,[&](float t){return at(.121f*(2*t-1),.711f,.033f);});
        pad(bright,at(0,.700f,.034f),{.016f,.0055f,.0045f},.004f,chrome);
        // The back of the box for the rear seats: two vents and a drawer.
        patch(c,10,12,-Z,hide,[&](float u,float v){return at(.126f*(2*u-1),lerpf(.330f,.712f,v),-.432f+.022f*v-.010f*std::sin(PI*u));});
        for(float s:{-1.f,1.f}) vent(at(s*.056f,.648f,-.4255f),flat,.0300f);
        pad(c,at(0,.540f,-.4365f),{.094f,.052f,.006f},.005f,wood);
        pad(bright,at(0,.540f,-.4440f),{.020f,.0036f,.003f},.0026f,chrome);
    }
    // A plain five-pointed crown: the car's own mark, of no make.
    void crownMark(Mesh& m,Vec3 p,Quat q,float h,Vec3 col) {
        const Vec3 out=rotate(q,-Z);
        auto f=[&](float x,float y){return p+rotate(q,Vec3(x*h,y*h,0));};
        const float pt[][2]={{-1.f,-.55f},{-1.15f,.45f},{-.5f,-.05f},{0,.75f},{.5f,-.05f},{1.15f,.45f},{1.f,-.55f},{-1.f,-.55f}};
        for(int i=0;i<7;++i) stroke(m,out,f(pt[i][0],pt[i][1]),f(pt[i+1][0],pt[i+1][1]),.15f*h,col);
        stroke(m,out,f(-1.f,-.85f),f(1.f,-.85f),.15f*h,col);
    }

    // ---- wheel and column ---------------------------------------------
    void wheel() {
        Mesh& w=d.m.steering;
        const float R=.1825f,t=.0122f;
        auto rim=[&](float a,float b,float lift=0) {
            const float grip=std::exp(-sq((std::fabs(a)-1.25f)*5.5f));
            const float r=t+lift+.0014f*grip;
            const Vec3 dir=X*std::sin(a)+Y*std::cos(a);
            return dir*(R+r*std::cos(b))+Z*(1.12f*r*std::sin(b));
        };
        for(int i=0;i<16;++i) for(int j=0;j<4;++j) {
            const float a=(i+.5f)*TWO_PI/16-PI,b=(j+.5f)*HALF_PI;
            const Vec3 n=(X*std::sin(a)+Y*std::cos(a))*std::cos(b)+Z*std::sin(b);
            patch(w,8,4,n,deep,[&](float u,float v){return rim((i+u)*TWO_PI/16-PI,(j+v)*HALF_PI);});
        }
        stitches(w,150,Z,hide,[&](float u){return rim(u*TWO_PI-PI,2.25f,.0008f);},.0011f);
        // Three slim spokes: two level ones with the buttons, one below.
        auto spoke=[&](float ang,float r0,float w0,float w1,Vec3 col,float drop) {
            const Vec3 along=X*std::sin(ang)+Y*std::cos(ang),across=cross(Z,along);
            auto s=[&](float u,float v,float lift=0) {
                const float h=lerpf(w0,w1,smooth(u));
                return along*lerpf(r0,R-.006f,u)+across*(h*(2*v-1))+Z*(.013f-drop*u*u+lift+.0045f*std::sin(PI*v));
            };
            patch(w,14,8,Z,col,[&](float u,float v){return s(u,v);});
            for(float e:{0.f,1.f}) {
                patch(w,14,3,across*(2*e-1),shade,[&](float u,float v){return s(u,e)-Z*(.020f*v*(1-.5f*u));});
                cord(w,14,.0013f,chrome,[&](float u){return s(u,e)+Z*.0004f;},6);
            }
            patch(w,14,6,-Z,shade,[&](float u,float v){return s(u,v)-Z*(.020f*(1-.5f*u)+.0045f*std::sin(PI*v));});
        };
        for(float s:{-1.f,1.f}) spoke(s*(HALF_PI+.06f),.055f,.0230f,.0125f,black,.012f);
        spoke(PI,.055f,.0210f,.0130f,black,.012f);
        for(float s:{-1.f,1.f}) {
            // A round cluster on each side: a ball in a ring, two keys above.
            const Vec3 p(s*.1010f,-.0055f,.0150f);
            addCyl(w,p-Z*.010f,p+Z*.0015f,.0185f,black,36);
            disc(w,p+Z*.0015f,Z,.0185f,black,36);
            sweepArc(p+Z*.0015f,Z,X,Y,.0185f,0,TWO_PI,44,.0020f,.0016f,chrome,w);
            addCyl(w,p,p+Z*.0050f,.0082f,chrome,28);
            disc(w,p+Z*.0050f,Z,.0082f,chrome,28);
            for(int k=0;k<4;++k) {
                const float a=(k+.5f)*HALF_PI;
                const Vec3 b=p+(X*std::cos(a)+Y*std::sin(a))*.0128f;
                addCyl(w,b,b+Z*.0036f,.0034f,satin,16);
                disc(w,b+Z*.0036f,Z,.0034f,chrome,16);
            }
            const Vec3 b(s*.1360f,-.0085f,.0110f);
            for(float e:{-1.f,1.f}) {
                const Vec3 o=b+Y*(.0062f*e);
                addCyl(w,o-Z*.004f,o+Z*.0045f,.0046f,satin,18);
                disc(w,o+Z*.0045f,Z,.0046f,chrome,18);
            }
        }
        // The round pad: leather, a bright ring, the car's own mark.
        addCyl(w,-Z*.036f,Z*.012f,.0600f,deep,56);
        sweepArc(Z*.0125f,Z,X,Y,.0600f,0,TWO_PI,64,.0042f,.0030f,chrome,w);
        patch(w,56,12,Z,deep,[&](float u,float v) {
            return (X*std::sin(TWO_PI*u)+Y*std::cos(TWO_PI*u))*(.0582f*v)+Z*(.0305f-.0165f*std::pow(v,3.2f));
        });
        stitches(w,64,Z,hide,[&](float u){return (X*std::sin(TWO_PI*u)+Y*std::cos(TWO_PI*u))*.0470f+Z*.0227f;},.0010f);
        addCyl(w,Z*.026f,Z*.0318f,.0165f,chrome,40);
        disc(w,Z*.0318f,Z,.0165f,chrome,40);
        disc(w,Z*.0322f,Z,.0142f,black,40);
        crownMark(w,Vec3(0,.0005f,.0326f),Quat::rotY(PI),.0078f,chrome);
        // Column with its shroud, the lamp stalk on the left.
        const auto& cab=d.cab;
        const Vec3 ax=rotate(cab.wheelRot,Z),h=cab.wheelHub,side=rotate(cab.wheelRot,X),up=rotate(cab.wheelRot,Y);
        addCyl(c,h-ax*.034f,h-ax*.26f,.036f,deep,36);
        addCyl(c,h-ax*.046f,h-ax*.115f,.0465f,deep,40);
        disc(c,h-ax*.046f,ax,.0465f,black,40);
        sweepArc(h-ax*.046f,ax,X,up,.0465f,0,TWO_PI,48,.0018f,.0016f,satin,bright);
        const Vec3 l0=h-ax*.080f+side*.044f+up*.008f,l1=h-ax*.068f+side*.150f+up*.030f;
        addCyl(bright,l0,l1,.0042f,chrome,16);
        pillow(c,l1,{.024f,.0085f,.0075f},3.2f,black,Quat::rotZ(-.20f),6);
        addCyl(bright,l1+side*.021f+up*.0044f,l1+side*.026f+up*.0055f,.0062f,chrome,18);
    }
    // R, N and D on the right-hand stalk: it is the lever of this car.
    void selector() {
        auto& live=d.m.live;
        const auto& cab=d.cab;
        const Vec3 ax=rotate(cab.wheelRot,Z),h=cab.wheelHub,side=rotate(cab.wheelRot,X),up=rotate(cab.wheelRot,Y);
        Mesh& l=d.m.lever;
        const Vec3 root=h-ax*.080f-side*.044f+up*.008f,tip=-side*.112f+up*.024f+ax*.012f;
        live.leverAt=root;
        addCyl(l,-tip*.05f,tip,.0046f,chrome,18);
        pillow(l,tip,{.0255f,.0090f,.0080f},3.2f,black,Quat::rotZ(.20f),7);
        const Vec3 e=normalize(tip);
        addCyl(l,tip+e*.022f,tip+e*.028f,.0068f,chrome,22);
        disc(l,tip+e*.028f,e,.0068f,chrome,22);
        for(int i=0;i<12;++i) live.leverSlot[i]=up*(i==0?.0085f:i==1?0.f:-.0085f);
        // The letters beside the stalk, on the shroud.
        const Quat q=cab.wheelRot*Quat::rotY(PI);
        const char* names[]={"R","N","D"};
        for(int i=0;i<3;++i) write(c,h-ax*.0452f-side*.034f+up*(.0100f-.0100f*i),q,names[i],.0052f,chrome,.15f);
    }

    // ---- armchairs ----------------------------------------------------
    // One shape for all four: a deep cushion and a back with raised sides,
    // drawn as whole surfaces so that nothing has an edge the hide has not.
    // (a, b) of a square goes to a rounded outline; the rim, from m = .8 to 1,
    // rolls over by a quarter turn and `drop` is how far it has gone down.
    struct Soft {float x,y,drop;};
    static Soft soften(float a,float b,float q) {
        const float m=std::max(std::fabs(a),std::fabs(b));
        if(m<1e-5f) return {a,b,0};
        const float rho=lerpf(m,std::pow(std::pow(std::fabs(a),5.f)+std::pow(std::fabs(b),5.f),.2f),smooth((m-.52f)/.40f));
        const float e=std::max(0.f,(m-.80f)/.20f)*HALF_PI;
        const float R=m<=.80f?m/.80f*(1-q):1-q+q*std::sin(e);
        return {a/rho*R,b/rho*R,1-std::cos(e)};
    }
    void chair(Vec3 h,bool rear) {
        const float W=rear?.284f:.262f;
        auto flute=[](float s) {                // five soft channels in the middle
            return std::fabs(s)>.48f?0.f:std::sqrt(std::fabs(std::sin(PI*5*(s/.96f+.5f))))-.55f*smooth((.48f-std::fabs(s))/.03f);
        };
        auto cushion=[&](float s,float u) {
            const Soft p=soften(s,std::max(0.f,2*u-1),.20f);
            const float a=std::fabs(s),z=u<.5f?2*u-1:p.y;
            const float side=.030f*smooth((a-.53f)/.20f)*(1-.55f*smooth((u-.50f)/.4f));
            const float soft=.0050f*flute(s)*smooth((u-.05f)/.1f)*smooth((.86f-u)/.10f);
            return h+Vec3(W*p.x,-.082f+.050f*u+side+soft+.012f*std::sin(PI*u)*(1-a)-.052f*p.drop,
                          .118f+.262f*z+.012f*(1-s*s)*smooth(2*u-1));
        };
        // Round the free edge: up one side, across, down the other.
        auto brim=[](float t,float m,float& s,float& v) {
            if(t<.36f) {s=-m;v=lerpf(.02f,.5f+.5f*m,t/.36f);}
            else if(t<.64f) {s=m*lerpf(-1.f,1.f,(t-.36f)/.28f);v=.5f+.5f*m;}
            else {s=m;v=lerpf(.5f+.5f*m,.02f,(t-.64f)/.36f);}
        };
        auto on=[&](auto& surface,float t,float m){float s,v;brim(t,m,s,v);return surface(s,v);};
        patch(c,52,22,Y,hide,[&](float u,float v){return cushion(2*u-1,v);});
        for(int e=0;e<3;++e) {
            const float t0=e==0?0.f:e==1?.36f:.64f,t1=e==0?.36f:e==1?.64f:1.f;
            patch(c,24,4,e==0?-X:e==1?Z:X,fold,[&](float u,float v) {
                const Vec3 p=on(cushion,lerpf(t0,t1,u),1.f);
                const Vec3 o=normalizeSafe(Vec3(p.x-h.x,0,(p.z-h.z-.10f)*(e==1)),Z);
                return Vec3(p.x,lerpf(p.y,h.y-.158f,v),p.z)+o*(.006f*std::sin(PI*v));
            });
        }
        cord(c,84,.0030f,welt,[&](float t){return on(cushion,t,.945f)+Y*.0020f;});
        for(float s:{-1.f,1.f}) cord(c,30,.0024f,welt,[&](float t){return cushion(s*.500f,.02f+.87f*t)+Y*.0020f;});
        cord(c,24,.0024f,welt,[&](float t){return cushion(1.f*t-.500f,.885f)+Vec3(0,.0014f,.0004f);});

        const float H=rear?.610f:.600f,lean=rear?.225f:.200f,thick=rear?.070f:.088f;
        auto back=[&](float s,float v) {
            const Soft p=soften(s,std::max(0.f,2*v-1),.20f);
            const float a=std::fabs(s),yy=.5f*H*(1+(v<.5f?2*v-1:p.y));
            const float w=W*(.93f+.07f*std::sin(PI*saturate(v*1.25f))-.10f*smooth((v-.60f)/.40f));
            const float side=.044f*smooth((a-.53f)/.21f)*std::sin(PI*saturate(.12f+v*.80f));
            const float soft=.0050f*flute(s)*smooth((v-.06f)/.08f)*smooth((.665f-v)/.05f);
            const float upper=.013f*smooth((v-.70f)/.03f)*(1-smooth((a-.45f)/.35f));
            const float lumbar=.022f*std::exp(-sq((v-.27f)/.20f))*(1-a*a*.6f);
            return h+Vec3(w*p.x,-.075f+yy,-.142f-lean*yy/.6f+side+soft+upper+lumbar-.050f*p.drop);
        };
        // The shell behind: the same outline, flat across.
        auto shell=[&](float s,float v) {
            const Vec3 a=back(s,v);
            const float yy=a.y-h.y+.075f;
            return Vec3(a.x,a.y,h.z-.150f-lean*yy/.6f-thick+.026f*sq(sq(s))+.030f*smooth((v-.80f)/.20f));
        };
        patch(c,52,32,Z,hide,[&](float u,float v){return back(2*u-1,v);});
        for(int e=0;e<3;++e) {
            const float t0=e==0?0.f:e==1?.36f:.64f,t1=e==0?.36f:e==1?.64f:1.f;
            patch(c,28,5,e==0?-X:e==1?Y:X,fold,[&](float u,float v) {
                const float t=lerpf(t0,t1,u);
                const Vec3 p=lerp(on(back,t,1.f),on(shell,t,1.f),v);
                return p+(e==1?Y:X*(e?1.f:-1.f))*(.006f*std::sin(PI*v)*(e==1?1.f:1.f));
            });
        }
        patch(c,rear?16:32,rear?12:24,-Z,fold,[&](float u,float v){return shell(2*u-1,v);});   // the rear ones stand against a wall
        cord(c,96,.0030f,welt,[&](float t){return on(back,t,.945f)+Z*.0014f;});
        for(float s:{-1.f,1.f}) cord(c,36,.0024f,welt,[&](float t){return back(s*.500f,.02f+.665f*t)+Z*.0016f;});
        cord(c,24,.0026f,welt,[&](float t){return back(1.f*t-.500f,.690f)+Z*.0024f;});
        // Head rest: a plump pillow on two bright posts.
        const float top=h.y-.075f+H;
        const Vec3 rest(h.x,top+.078f,h.z-.158f-lean*(H+.05f)/.6f);
        const Quat tilt=Quat::rotX(-.10f);
        const float rw=rear?.128f:.134f;
        for(float s:{-1.f,1.f}) addCyl(bright,{h.x+s*.052f,top-.02f,rest.z+.004f},{h.x+s*.052f,top+.03f,rest.z+.004f},.0062f,chrome,14);
        pillow(c,rest,{rw,.074f,.052f},3.4f,hide,tilt,10);
        cord(c,64,.0024f,welt,[&](float t){const Vec3 a=loop(t,3.4f);return rest+rotate(tilt,Vec3((rw+.0005f)*a.x,.0745f*a.y,0));});
        if(rear) return;
        // Plinth, switches on its outer side, belt buckle on the inner.
        const float o=h.x<0?-1.f:1.f;
        pad(c,h+Vec3(0,-.188f,.112f),{.222f,.044f,.232f},.022f,deep);
        for(float s:{-1.f,1.f}) pad(bright,h+Vec3(s*.165f,-.238f,.112f),{.016f,.010f,.262f},.006f,satin);
        pad(c,h+Vec3(o*.2660f,-.118f,.135f),{.0065f,.022f,.080f},.0055f,wood);
        for(int k=0;k<3;++k) pillow(bright,h+Vec3(o*.2740f,-.114f,.085f+.048f*k),{.0060f,.0085f,k==1?.021f:.012f},3.f,chrome,flat,4);
        const Vec3 b=h+Vec3(-o*.2620f,-.050f,-.075f);
        addCyl(c,b-Y*.070f,b,.0085f,black,12);
        pad(c,b+Y*.022f,{.0100f,.030f,.0170f},.007f,black,Quat::rotX(.12f));
        pad(c,b+Vec3(0,.052f,.0035f),{.0060f,.0030f,.0110f},.0024f,oxblood(),Quat::rotX(.12f));
        // A folded table of wood and a pocket in the back.
        const Vec3 low=shell(0,.44f),high=shell(0,.80f);
        Vec3 tn=normalize(cross(X,high-low));
        if(tn.z>0) tn=-tn;
        auto tray=[&](float x,float v,float off){return lerp(low,high,v)+X*x+tn*off;};
        auto leaf=[&](float t,float k,float off){const Vec3 a=loop(t,8);return tray(.168f*k*a.x,.5f+.5f*k*a.y,off);};
        patch(c,80,1,tn,wood,[&](float u,float v){return leaf(u,1-v,.0140f);});
        for(int e=0;e<4;++e) patch(c,20,1,e==0?X:e==1?Y:e==2?-X:-Y,wood,[&](float u,float v){return leaf((e-.5f+u)*.25f,1,.0140f-.032f*v);});
        cord(bright,80,.0028f,chrome,[&](float t){return leaf(t,1,.0140f);});
        pad(bright,tray(0,.93f,.0170f),{.020f,.0050f,.0040f},.0035f,chrome,Quat::rotX(-.30f));
        auto face=[&](float x,float v,float off){Vec3 p=shell(0,v);return p+X*x-Z*off;};
        auto bag=[&](float u,float v){return face(.180f*(2*u-1),.07f+.31f*v,.008f+.018f*pw(std::sin(PI*u),.5f)*(.35f+.65f*v));};
        patch(c,22,8,-Z,fold,bag);
        patch(c,22,2,Y,deep,[&](float u,float v){const Vec3 p=bag(u,1);return lerp(p,face(.180f*(2*u-1),.38f,.002f),v);});
        cord(c,28,.0030f,welt,[&](float t){return bag(t,1)-Z*.0005f;});
    }
    static Vec3 oxblood() {return Vec3(.34f,.010f,.008f);}

    // ---- doors --------------------------------------------------------
    // One drawing for the four of them. z0 is the end at the seat back, z1
    // the hinge of the front pair; the card of the source lies right behind.
    void door(Mesh& m,float s,float z0,float z1,bool front) {
        const Vec3 n=X*-s;
        const float L=z1-z0;
        auto skin=[&](float u,float y,float lift=0) {   // u along, y from the road
            const float h=saturate((y-.30f)/.74f);
            const float x=(front?.752f:.738f)-.010f*std::sin(PI*h)+(h>.9f?.018f*(h-.9f)*10:0)-.010f*std::sin(PI*u);
            return at(s*(x-lift),y,lerpf(z0,z1,u));
        };
        // Main card, then the leather roll under the window.
        patch(m,30,22,n,hide,[&](float u,float v){return skin(.004f+.992f*u,lerpf(.300f,1.000f,v));});
        for(float e:{0.f,1.f}) patch(m,2,20,Z*(2*e-1),fold,[&](float u,float v){return skin(e?.996f:.004f,lerpf(.300f,1.030f,v),-.030f*u);});
        auto cap=[&](float u,float v) {
            const float a=lerpf(-HALF_PI,HALF_PI*1.15f,v);
            return skin(.002f+.996f*u,1.016f+.034f*std::sin(a),.026f*std::cos(a)*1.1f)+X*(s*(front?.052f:.070f)*smooth((v-.70f)/.30f));
        };
        patch(m,34,14,n+Y*.6f,deep,cap);
        stitches(m,int(90*L),normalize(n+Y*.4f),hide,[&](float u){return cap(u,.60f)+(n+Y*.4f)*.0011f;},.0012f);
        // Wood at the height of the dash, bright lines above and below.
        const float w0=.900f,w1=.975f;
        auto plank=[&](float u,float v) {
            const float y=lerpf(w0+.016f*(1-u)*front,w1,v);
            return skin(.012f+.976f*u,y,.007f+.0045f*std::sin(PI*v));
        };
        patch(m,30,8,n,wood,plank);
        for(float e:{0.f,1.f}) {
            cord(m,32,.0030f,chrome,[&](float t){return plank(t,e);});
            patch(m,1,8,Z*(2*e-1),wood,[&](float u,float v){return plank(e,v)-n*(.012f*u);});
        }
        // Arm rest: a long soft roll that swells towards the elbow.
        const float a0=.04f,a1=front?.76f:.80f;
        auto arm=[&](float u,float b) {
            const float e=pw(std::sin(PI*u),.35f);
            const float t=lerpf(a0,a1,u);
            const Vec3 o=skin(t,.722f+.018f*u,.018f);
            return o+n*(.062f*e*std::cos(b))+Y*(.036f*e*std::sin(b));
        };
        for(int j=0;j<4;++j) {
            const float b=-HALF_PI+(j+.5f)*PI/4;
            patch(m,34,5,n*std::cos(b)+Y*std::sin(b),j<1?fold:hide,[&](float u,float v){return arm(ease(u),-HALF_PI+(j+v)*PI/4);});
        }
        cord(m,40,.0028f,welt,[&](float t){return arm(ease(t),-.62f);});
        // Switches in a wooden plate on its front part.
        const Vec3 plate=arm(.70f,HALF_PI*.94f)+Y*.0010f;
        pad(m,plate,{.0270f,.0042f,front?.066f:.034f},.0036f,wood);
        for(int k=0;k<(front?4:1);++k) {
            const Vec3 p=plate+Vec3((k%2?.0115f:-.0115f)*front,.0062f,front?.026f*(k<2?-1.f:1.f):0.f);
            pillow(m,p,{.0078f,.0048f,.0165f},3.f,chrome,Quat::rotX(-.12f),4);
        }
        // A bright bar to pull the door by, level, on two feet.
        const float pz=skin(front?.52f:.56f,0).z,pl=front?.105f:.080f;
        auto pull=[&](float t){return skin((pz+pl*(2*t-1)-z0)/L,.838f,.034f+.006f*std::sin(PI*t));};
        cord(m,16,.0066f,chrome,pull,10);
        for(float e:{0.f,1.f}) disc(m,pull(e),Z*(2*e-1),.0066f,chrome,10);
        for(float e:{.04f,.96f}) {
            const Vec3 p=pull(e);
            addCyl(m,p,p-n*.034f,.0058f,chrome,14);
            addCyl(m,p-n*.034f,p-n*.029f,.0130f,satin,22);
            disc(m,p-n*.029f,n,.0130f,chrome,22);
        }
        // The latch: a small lever in a round dish set into the wood.
        const Vec3 latch=skin(front?.80f:.84f,.9385f,.0135f);
        disc(m,latch-n*.003f,n,.0275f,black,40);
        sweepArc(latch,n,Y,Z,.0280f,0,TWO_PI,48,.0040f,.0030f,chrome,m);
        pillow(m,latch+n*.0050f-Z*.004f,{.0050f,.0060f,.0245f},3.f,chrome,flat,6);
        // Speaker grille and the pocket below the arm.
        const Vec3 sp=skin(front?.80f:.82f,.520f,.006f);
        disc(m,sp,n,.0660f,black,48);
        sweepArc(sp+n*.001f,n,Y,Z,.0670f,0,TWO_PI,60,.0044f,.0032f,chrome,m);
        for(int i=-9;i<=9;++i) {
            const float y=.0066f*i,w=std::sqrt(std::max(0.f,sq(.0635f)-y*y));
            addBox(m,sp+n*.0022f+Y*y,{.0012f,.0014f,w},flat,satin);
        }
        auto pocket=[&](float u,float v) {
            const float e=pw(std::sin(PI*u),.30f);
            const float t=lerpf(.05f,front?.66f:.68f,u);
            return skin(t,lerpf(.345f,.560f+.020f*u,v),(.012f+.034f*v*v)*e);
        };
        patch(m,30,10,n,fold,[&](float u,float v){return pocket(ease(u),v);});
        patch(m,30,3,Y,deep,[&](float u,float v){const Vec3 p=pocket(ease(u),1);return lerp(p,Vec3(s*(front?.752f:.738f),p.y-.006f,p.z),v);});
        cord(m,34,.0036f,welt,[&](float t){return pocket(ease(t),1);});
        stitches(m,int(80*L),n,hide,[&](float u){return pocket(u,.91f)+n*.0012f;},.0012f);
        // Pale carpet on the foot of the door.
        patch(m,24,3,n,pile,[&](float u,float v){return skin(.010f+.980f*u,lerpf(.296f,.372f,v),.0085f);});
        cord(m,30,.0028f,welt,[&](float t){return skin(.010f+.980f*t,.372f,.0085f);});
        if(!front) {    // rubber lip under the glass
            patch(m,20,2,n,rubber,[&](float u,float v){return at(s*(.812f-.004f*v),lerpf(1.035f,1.092f,v),lerpf(z0,z1,u));});
            return;
        }
        // The umbrella lies in a leather tube along the card, its wooden grip
        // and bright cap looking out of the front end.
        auto tube=[&](float z){return Vec3(s*(.744f-.012f*smooth((z-.20f)/.3f)),g+.636f,z);};
        const float r=.0190f;
        for(int j=0;j<3;++j) {
            const float b=(j-1)*1.05f;
            patch(m,20,6,n*std::cos(b)+Y*std::sin(b),deep,[&](float u,float v){
                const float a=b+(v-.5f)*1.05f;
                return tube(lerpf(-.10f,.395f,u))+n*(r*std::cos(a)*smooth(u*6))+Y*(r*std::sin(a));
            });
        }
        const Vec3 mouth=tube(.395f),along=normalize(tube(.44f)-tube(.395f));
        sweepArc(mouth,along,Y,n,r,0,TWO_PI,36,.0035f,.0030f,chrome,m);
        disc(m,mouth,along,r,black,28);
        addCyl(m,mouth,mouth+along*.070f,.0125f,wood,28);
        addCyl(m,mouth+along*.008f,mouth+along*.018f,.0138f,chrome,28);
        addCyl(m,mouth+along*.066f,mouth+along*.082f,.0146f,chrome,28);
        disc(m,mouth+along*.082f,along,.0146f,chrome,28);
    }

    // ---- floor, pillars, roof -----------------------------------------
    void room() {
        // Carpet over the whole pan: footwells, the slope under the pedals.
        const float floor=.345f;
        for(float s:{-1.f,1.f}) {
            patch(c,14,26,Y-Z*.3f,pile,[&](float u,float v) {
                const float z=lerpf(-.80f,.985f,v),rise=smooth((z-.62f)/.36f);
                return at(s*lerpf(.125f,.775f,u),floor-.012f+.250f*rise*(z>.62f)-.030f*smooth((u-.93f)/.07f),z);
            });
            // Sill: pale leather over the edge of the pan, a bright tread.
            patch(c,26,5,X*-s+Y,fold,[&](float u,float v) {
                const float a=v*HALF_PI;
                return at(s*(.700f+.060f*std::sin(a)),.318f+.050f*(1-std::cos(a))*0+.052f*std::sin(a),lerpf(-.46f,.93f,u));
            });
            // Side of the footwell in front of the door, and the kick panel.
            patch(c,10,12,X*-s,hide,[&](float u,float v){return at(s*(.758f-.012f*u),lerpf(.30f,1.048f,v),lerpf(.560f,.99f,u));});
            // Deep pile mats with a piped edge, front and rear.
            for(int row=0;row<2;++row) {
                const Vec3 p=at(s*.405f,floor-.004f,row?-.600f:.300f);
                const Vec3 half(row?.235f:.225f,.010f,row?.125f:.270f);
                pad(c,p,half,.008f,mat);
                cord(c,72,.0050f,welt,[&](float t) {
                    const float a=TWO_PI*t,cs=std::cos(a),sn=std::sin(a),k=std::pow(std::pow(std::fabs(cs),9.f)+std::pow(std::fabs(sn),9.f),-1/9.f);
                    return p+Vec3(half.x*cs*k,.0050f,half.z*sn*k);
                });
            }
        }
        // Bulkhead above the pedals.
        patch(c,24,6,-Z,deep,[&](float u,float v){return at(.775f*(2*u-1),lerpf(.52f,1.045f,v),.930f);});
        // Pedals: bright plates with rubber bars.
        for(int i=0;i<2;++i) {
            const Vec3 p=(i?d.cab.pedalGas:d.cab.pedalBrake)+Vec3(0,.054f,.060f);
            const Quat q=Quat::rotX(.40f);
            addCyl(c,p+rotate(q,Vec3(0,.02f,.004f)),p+Vec3(0,.200f,.085f),.0085f,rubber,12);
            pad(bright,p,{i?.027f:.046f,i?.064f:.036f,.0055f},.005f,satin,q);
            for(int k=-3;k<=3;++k) addBox(c,p+rotate(q,Vec3(0,k*(i?.0170f:.0096f),-.0064f)),{i?.021f:.039f,.0030f,.0016f},q,rubber);
        }
        for(float s:{-1.f,1.f}) {
            const Vec3 n=X*-s;
            // Reading lamps on the pillars: a bright ring, frosted glass.
            const Vec3 lamps[]={at(s*.700f,1.270f,-.372f),at(s*.660f,1.290f,-1.150f)};
            for(int k=0;k<2;++k) {
                const Vec3 dir=normalize(n+Vec3(0,-.10f,k?.35f:.0f));
                const Vec3 p=onLining(lamps[k]-dir*-.25f,-dir,lamps[k])+dir*.004f;
                addCyl(bright,p-dir*.012f,p+dir*.006f,.0265f,chrome,40);
                disc(bright,p+dir*.006f,dir,.0265f,chrome,40);
                disc(glow,p+dir*.0072f,dir,.0195f,warm*.55f,36);
                sweepArc(p+dir*.0068f,dir,Y,normalizeSafe(cross(dir,Y),Z),.0205f,0,TWO_PI,44,.0022f,.0016f,satin,bright);
            }
            // Belt: down the pillar from its loop into a slot by the seat.
            auto belt=[&](float t){const float y=lerpf(1.170f,.470f,t);return onLining(at(s*.45f,y,-.372f),X*s,at(s*.735f,y,-.372f))+n*.006f;};
            std::vector<Vec3> way;
            for(int i=0;i<=16;++i) way.push_back(belt(i/16.f));
            patch(c,2,16,n,deep,[&](float u,float v){return way[int(v*16+.5f)]+Z*(.046f*(u-.5f))+n*(.0014f*std::sin(PI*u));});
            pillow(c,way[0]+n*.004f,{.0110f,.0170f,.0330f},3.5f,fold,flat,6);
            pad(bright,way[0]+n*.012f-Y*.004f,{.0040f,.0060f,.0270f},.0034f,satin);
            pad(c,way[16]+n*.002f,{.0060f,.0110f,.0330f},.005f,rubber);
        }
    }
    // Where a ray first meets the donor's lining; `other` when it does not.
    Vec3 onLining(Vec3 from,Vec3 dir,Vec3 other) const {
        float best=3;
        for(size_t i=0;i+2<roofIdx.size();i+=3) {
            const Vec3 a=roofPos[roofIdx[i]]-from,b=roofPos[roofIdx[i+1]]-from-a,e=roofPos[roofIdx[i+2]]-from-a;
            const Vec3 q=cross(dir,e),r=cross(-a,b);
            const float det=dot(b,q);
            if(std::fabs(det)<1e-10f) continue;
            const float u=dot(-a,q)/det,v=dot(dir,r)/det,t=dot(e,r)/det;
            if(u>=0 && v>=0 && u+v<=1 && t>.01f) best=std::min(best,t);
        }
        return best<3?from+dir*best:other;
    }
    std::vector<Vec3> roofPos;
    std::vector<uint32_t> roofIdx;
    void remember() {
        // The lining of the source stands a hair above the metal of the roof: down with it.
        for(auto& v:c.verts) if(lengthSq(v.col-lining)<1.e-7f) v.pos.y-=.004f*smooth((v.pos.y-g-1.40f)/.08f);
        for(const auto& v:c.verts) roofPos.push_back(v.pos);
        for(size_t i=0;i+2<c.idx.size();i+=3) if(lengthSq(c.verts[c.idx[i]].col-lining)<1.e-7f)
            for(int k=0;k<3;++k) roofIdx.push_back(c.idx[i+k]);
    }
    void roof() {
        auto up=[&](float x,float z){return onLining(at(x,1.20f,z),Y,at(x,1.52f,z));};
        // Mirror on a short arm, the panel with the lamp keys behind it.
        const Vec3 mirror=at(0,1.392f,.165f);
        addCyl(c,mirror+Vec3(0,.018f,.012f),at(0,1.475f,.200f),.0075f,rubber,14);
        pillow(c,mirror,{.128f,.0340f,.0170f},4.f,black,flat,10);
        patch(d.m.shell,12,6,-Z,{.39f,.52f,.63f},[&](float u,float v) {
            const float a=2*u-1,b=2*v-1;
            return mirror+Vec3(.1190f*a*(1-.05f*b*b),.0275f*b*(1-.14f*a*a),-.0176f);
        });
        const Vec3 pod=up(0,.060f);
        pillow(c,pod-Y*.004f,{.098f,.0170f,.070f},4.f,lining,flat,10);
        for(int k=-1;k<=1;++k) pillow(bright,pod+Vec3(.040f*k,-.0205f,-.022f),{.0135f,.0040f,.0075f},3.f,chrome,flat,4);
        for(float s:{-1.f,1.f}) {
            const Vec3 l=pod+Vec3(s*.050f,-.0195f,.022f);
            sweepArc(l,Y,X,Z,.0170f,0,TWO_PI,36,.0020f,.0018f,chrome,bright);
            disc(glow,l-Y*.0008f,-Y,.0160f,warm*.55f,30);
            // Sun visors in the cloth of the roof, a bright hinge pin.
            const Vec3 a=up(s*.33f,.105f),b=up(s*.33f,-.030f);
            const float pitch=std::atan2(a.y-b.y,a.z-b.z);
            pad(c,lerp(a,b,.5f)-Y*.012f,{.180f,.0085f,.072f},.0080f,lining,Quat::rotX(-pitch));
            addCyl(bright,a+Vec3(-s*.170f,-.010f,0),a+Vec3(s*.170f,-.010f,0),.0036f,satin,12);
            // Grab handles above the doors.
            for(int k=0;k<2;++k) {
                const float z=k?-.86f:-.12f;
                const Vec3 p=up(s*.545f,z);
                cord(c,22,.0090f,hide,[&](float t){return p+Vec3(-s*.010f,-.006f-.034f*pw(std::sin(PI*t),.4f),.088f*(2*t-1));},10);
                for(float e:{-1.f,1.f}) pillow(bright,p+Vec3(-s*.010f,-.008f,e*.088f),{.0110f,.0100f,.0110f},3.f,chrome,flat,4);
            }
        }
        // A sky of small lights in the lining: fixed seed, not a grid.
        uint32_t seed=0x51f3a9u;
        auto rnd=[&]{seed=seed*1664525u+1013904223u;return float(seed>>8)/16777216.f;};
        for(int i=0;i<330;++i) {
            const float x=.50f*(2*rnd()-1),z=lerpf(-1.26f,-.24f,rnd()),k=rnd();
            const Vec3 p=up(x,z)-Y*.0012f;
            const float r=.0009f+.0010f*k*k;
            hair(glow,-Y,p-Z*r,p+Z*r,2*r,Vec3(.80f,.88f,1.f)*(.35f+.65f*k));
        }
    }

    // ---- rear ---------------------------------------------------------
    void lounge() {
        const float z=d.cab.hip.z-std::min(.95f,d.s.wheelbase*.28f);
        for(float s:{-1.f,1.f}) chair({s*.424f,d.cab.hip.y,z+.004f},true);
        // The broad arm rest between them, wood on its front half.
        pillow(c,at(0,.560f,z+.110f),{.134f,.150f,.250f},7.f,fold,flat,8);
        pillow(c,at(0,.722f,z+.060f),{.128f,.034f,.190f},4.2f,hide,flat,9);
        cord(c,60,.0026f,welt,[&](float t){const Vec3 a=loop(t,4.2f);return at(.1284f*a.x,.722f,z+.060f+.1905f*a.y);});
        pad(c,at(0,.712f,z+.300f),{.112f,.0070f,.058f},.006f,wood);
        cord(bright,64,.0022f,chrome,[&](float t){const Vec3 a=loop(t,9);return at(.1125f*a.x,.7145f,z+.300f+.0585f*a.y);});
        const Quat lean=Quat::rotX(-.36f);
        const Vec3 mid=at(0,.850f,z-.228f);
        pillow(c,mid,{.136f,.235f,.070f},5.f,hide,lean,9);
        cord(c,70,.0026f,welt,[&](float t){const Vec3 a=loop(t,5);return mid+rotate(lean,Vec3(.1364f*a.x,.2354f*a.y,.004f));});
        // Under the cushions, and the wall that closes their backs.
        patch(c,30,4,Z,pile,[&](float u,float v){return at(.770f*(2*u-1),lerpf(.330f,.470f,v),z+.335f+.010f*v);});
        pillow(c,at(0,.800f,z-.384f),{.725f,.272f,.038f},8.f,fold,flat,9);   // clear of the chair backs
        const float lip=z-.432f;
        auto shelf=[&](float u,float v) {       // follows the step of the tub under the glass
            const float q=lerpf(lip,-2.100f-.040f*(1-sq(2*u-1)),v),t=std::max(0.f,(-1.80f-q)/.24f);
            const float half=.770f-.170f*smooth((-1.80f-q)/.22f);
            return at(half*(2*u-1),1.083f+.026f*smooth((-1.69f-q)/.10f)+.0030f*t+.0095f*sq(sq(t)),q);
        };
        patch(c,24,44,Y,deep,shelf);
        patch(c,40,6,Y+Z,deep,[&](float u,float v){const float a=v*HALF_PI;return at(.770f*(2*u-1),1.061f+.022f*std::cos(a),lip+.016f*std::sin(a));});
        patch(c,40,1,Z,deep,[&](float u,float v){return at(.770f*(2*u-1),1.061f-.060f*v,lip+.016f);});
        cord(c,60,.0030f,hide,[&](float t){return at(.765f*(2*t-1),1.0580f,lip+.0172f);});
        stitches(c,150,Y,hide,[&](float u){return shelf(.06f+.88f*u,.030f)+Y*.0008f;},.0013f);
        // Speakers in the shelf, slotted metal in a bright ring.
        for(float s:{-1.f,1.f}) {
            const Vec3 p=at(s*.360f,1.0850f,-1.585f);
            disc(c,p,Y,.074f,black,44);
            for(int k=-6;k<=6;++k) {
                const float x=.0105f*k,w=std::sqrt(sq(.073f)-x*x);
                addBox(bright,p+Vec3(x,.0012f,0),{.0030f,.0012f,w},flat,satin);
            }
            sweepArc(p+Y*.0010f,Y,X,Z,.0755f,0,TWO_PI,48,.0030f,.0030f,chrome,bright);
        }
        // The corners between the chairs and the pillars, padded and piped.
        for(float s:{-1.f,1.f}) {
            const Vec3 p=at(s*.735f,.800f,z-.215f);
            pillow(c,p,{.052f,.265f,.120f},4.f,fold,Quat::rotX(-.10f),7);
        }
    }
};

void build(Design& d) {
    auto& m=d.m;
    m.live.tank=82.f;
    for(const auto& t:table) m.live.covers.push_back({t.first,int(t.second)});
    Cab k{d,m.cabin,m.metal,m.glow,d.g,d.cab.hip.x};
    k.remember();
    // One hand for all dials: a tapered blade with a short tail, tip at 1.
    patch(m.needle,1,3,-Z,Vec3(1),[](float u,float v){return Vec3((u-.5f)*lerpf(1.f,.34f,v),-.16f+1.16f*v,0);});
    k.dash();
    k.dials();
    k.stack();
    k.tunnel();
    k.wheel();
    k.selector();
    for(float s:{-1.f,1.f}) {
        k.chair({s*.3900f,d.cab.hip.y,d.cab.hip.z},false);
        Mesh& panel=m.panel[s<0?PanelDoorL:PanelDoorR];
        k.door(panel,s,-.282f,.575f,true);
        dress(panel);
        k.door(m.cabin,s,-1.185f,-.470f,false);
    }
    k.room();
    k.roof();
    k.lounge();
}
} // namespace regentCab

template<> struct OwnCabin<CarKind::Regent> {
    static constexpr Own kind = Own::Whole;
    static void build(Design& d) {regentCab::build(d);}
    static void body(Design&) {}
};
