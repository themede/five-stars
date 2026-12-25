// 1969 SportsRoof-inspired trim for the playable Comet. Body space uses
// +Z forward. The local steering frame has +Z towards the driver.
namespace comet {
namespace scale=CarBody::comet;
using dialPrint::stroke;
using dialPrint::dialNumber;
const Vec3 black(.008f,.010f,.011f),vinyl(.043f,.038f,.036f),ebony(.022f,.019f,.018f);
const Vec3 teak(.365f,.130f,.043f),burl(.237f,.075f,.021f),steel(.47f,.51f,.57f);
const Vec3 parchment(.90f,.86f,.71f),tomato(1,.096f,.026f),oxblood(.295f,.019f,.015f);
const Vec3 ink(.004f,.007f,.007f),aqua(.51f,.87f,.76f);

void steering(Mesh& w) {
    // Thin wood rim, polished perimeter and the black inner pressure ring.
    size_t start=w.verts.size();
    sweepArc({},Z,X,Y,.1695f,0,TWO_PI,112,.0165f,.0155f,teak,w);
    cover(w,start,Cover::Walnut);
    start=w.verts.size();
    sweepArc({},Z,X,Y,.179f,0,TWO_PI,112,.0014f,.0011f,steel,w);
    sweepArc(Z*.0137f,Z,X,Y,.177f,0,TWO_PI,112,.0009f,.0011f,steel,w);
    sweepArc({},Z,X,Y,.154f,0,TWO_PI,112,.007f,.0036f,black,w);
    cover(w,start,Cover::Brushed);
    // Three tapered, dished spokes with metal bezels and recessed slots.
    for(float a:{-.09f,PI+.09f,-HALF_PI}) {
        Vec3 d=X*std::cos(a)+Y*std::sin(a),l=cross(Z,d);
        auto rib=[&](float u,float v) {
            return d*(.028f+.137f*u)+l*((2*v-1)*(.029f-.016f*u))+
                   Z*(.021f-.019f*u+.003f*std::sin(PI*v));
        };
        start=w.verts.size();
        patch(w,10,6,Z,steel,rib);
        for(float s:{0.f,1.f})patch(w,10,3,l*(2*s-1),graphite,[&](float u,float v){
            return rib(u,s)-Z*(.010f*v);
        });
        patch(w,10,4,-Z,graphite,[&](float u,float v){return rib(u,v)-Z*.010f;});
        cover(w,start,Cover::Brushed);
        start=w.verts.size();
        patch(w,10,5,Z,ebony,[&](float u,float v){
            return rib(.046f+.788f*u,.109f+.782f*v)+Z*.002f;
        });
        cover(w,start,Cover::Hide);
        for(int j=0;j<3;j++){
            Vec3 p=rib(.35f+.177f*j,.5f)+Z*.003f;
            float r=.009f-.001f*j;
            disc(w,p,Z,r,black,18);
            sweepArc(p,Z,d,l,r,0,TWO_PI,24,.0012f,.00125f,steel,w);
        }
    }
    start=w.verts.size();
    addCyl(w,-Z*.077f,Z*.021f,.045f,ebony,44);
    disc(w,Z*.027f,Z,.049f,vinyl,48);
    sweepArc(Z*.019f,Z,X,Y,.046f,0,TWO_PI,52,.010f,.007f,vinyl,w);
    cover(w,start,Cover::Hide);
    sweepArc(Z*.030f,Z,X,Y,.029f,0,TWO_PI,44,.0021f,.0026f,steel,w);
    disc(w,Z*.030f,Z,.028f,black,40);
    // A cut metal star and a swept tail form the unbranded horn medallion.
    for(int j=0;j<8;j++) {
        float a=j*PI/4;
        Vec3 d=X*std::cos(a)+Y*std::sin(a);
        stroke(w,Z,Z*.031f+X*.007f,Z*.031f+X*.007f+d*(j%2?.007f:.014f),.0027f,silver);
    }
    for(int j=-1;j<=1;j++)stroke(w,Z,{.004f,.003f*j,.031f},{-.022f,.005f*j-.008f,.031f},.0023f,j?steel:tomato);
}

void instruments(CarBody::CityModel& m,float g) {
    Mesh& b=m.glow;
    Mesh& c=m.cabin;
    Quat q=Quat::rotX(scale::rake);
    Vec3 up=rotate(q,Y),n=rotate(q,-Z);
    auto ray=[&](float a){return up*std::cos(a)+X*std::sin(a);};
    m.dial[0]=scale::pivot(g,1);
    m.dial[1]=scale::pivot(g,2);
    m.readout=scale::window(m.dial[0]);
    for(int i=0;i<5;i++){
        bool clock=i==4,aux=i==0||i==3;
        Vec3 p=clock?scale::clock(g):scale::pivot(g,i);
        float r=clock?.051f:aux?.033f:.056f;
        const Vec3 face=p-n*.003f;
        auto at=[&](float x,float y){return face+X*x+up*y;};
        addCyl(c,p-n*.055f,p+n*.002f,r+.006f,ebony,56);
        sweepArc(p+n*.001f,n,X,up,r+.004f,0,TWO_PI,60,.0038f,.0036f,steel,m.metal);
        sweepArc(p,n,X,up,r,0,TWO_PI,60,.0028f,.0021f,black,c);
        disc(b,face-n*.001f,n,r,ink,56);
        if(clock) {
            for(int j=0;j<60;j++){
                Vec3 d=ray(TWO_PI*j/60);
                stroke(b,n,face+d*.047f,face+d*(j%5?.045f:.040f),j%5?.0009f:.0019f,parchment);
                if(j%5==0)dialNumber(b,q,face+d*.032f,j?j/5:12,.193f,parchment);
            }
            lcdLegend(b,at(-.009f,-.014f),q,"TIME",1.18f,steel);
        } else if(aux) {
            for(int j=-4;j<=4;j++){
                Vec3 d=ray(j*.253f);
                stroke(b,n,face+d*.030f,face+d*(j%2?.026f:.023f),.0016f,(i==0?j==4:j==-4)?tomato:parchment);
            }
            for(float s:{-1.f,1.f})
                lcdLegend(b,at(.021f*s-.002f,.005f),q,i==0?(s<0?"C":"H"):(s<0?"E":"F"),1.54f,parchment);
            lcdLegend(b,at(-.011f,-.012f),q,i==0?"TEMP":"FUEL",1.46f,aqua);
        } else {
            int count=i==1?6:8;
            for(int j=0;j<=count*5;j++){
                float t=float(j)/(5*count);
                Vec3 d=ray(scale::sweep*(2*t-1));
                Vec3 tint=i==2&&t>=carSpec(CarKind::Comet).engine.redlineRpm/scale::rpmMax?
                          tomato:j%5?aqua:parchment;
                stroke(b,n,face+d*.052f,face+d*(j%5?.0485f:.043f),j%5?.00083f:.0017f,tint);
                if(j%5==0)dialNumber(b,q,face+d*.035f,j/5*(i==1?20:1),i==1?.182f:.211f,parchment);
            }
            lcdLegend(b,at(-.008f,.014f),q,i==1?"MPH":"RPM",1.57f,aqua);
            Vec3 pos=scale::window(p);
            pad(b,pos-n*.002f,{i==1?.017f:.009f,.0088f,.001f},.0009f,{.027f,.033f,.028f},q);
            if(i==1)lcdLegend(b,at(-.008f,-.012f),q,"KM/H",.99f,steel);
        }
        disc(c,p+n*.0017f,n,aux?.004f:.006f,steel,24);
        disc(c,p+n*.0021f,n,aux?.002f:.004f,black,18);
    }
    patch(m.needle,1,2,-Z,Vec3(1),[](float u,float v){
        return Vec3((2*u-1)*lerpf(.0019f,.00069f,v),-.008f+.058f*v,0);
    });
}

void dash(CarBody::CityModel& m,float g) {
    auto& c=m.cabin;
    const Quat q=Quat::rotX(scale::rake);
    const Vec3 up=rotate(q,Y),n=rotate(q,-Z);
    // The matching recesses are cut from a single curved dash pad. Both
    // the wood insert and its bright edging follow this same section.
    for(float sign:{-1.f,1.f}) {
        Vec3 base(sign*.363f,g+.724f,.397f);
        auto edge=[&](float u,float v) {
            float t=2*u-1;
            float h=.112f-.051f*t*t-.070f*sq(sq(sq(t)));
            float bottom=-.105f+.014f*std::pow(std::fabs(t),10.f);
            return base+X*(.253f*t)+up*lerpf(bottom,h,v)+n*(.006f*t*t);
        };
        size_t start=c.verts.size();
        patch(c,62,10,n,teak,edge);
        cover(c,start,Cover::Walnut);
        for(float j:{0.f,1.f}){
            for(int k=0;k<44;k++) {
                auto p=[&](float t){return edge(t,j)+n*.002f;};
                addCyl(m.metal,p(k/44.f),p((k+1)/44.f),.0032f,steel,7);
            }
            addCyl(m.metal,edge(j,0)+n*.002f,edge(j,1)+n*.002f,.0032f,steel,10);
        }
        // Padded eyebrow, chamfered inner wall and a continuous return
        // onto the upper crash pad.
        auto lip=[&](float u,float v) {
            float a=v*HALF_PI;
            return edge(u,1)+up*(.004f+.030f*std::sin(a))+n*(.049f*std::cos(a));
        };
        patch(c,62,10,Y-Z,vinyl,lip);
        patch(c,62,4,-Y,ebony,[&](float u,float v){return lerp(edge(u,1),lip(u,0),v);});
        patch(c,62,9,Y,vinyl,[&](float u,float v){
            auto p=lip(u,1);
            return lerp(p,Vec3(p.x,g+.961f,.552f-.032f*sq(p.x/.7f)),v)+Y*(.012f*std::sin(PI*v));
        });
        patch(c,62,5,-Z,ebony,[&](float u,float v){
            return edge(u,0)-up*(.079f*v)+n*(.007f*std::sin(PI*v));
        });
        for(float side:{0.f,1.f}){
            patch(c,10,5,X*(side*2-1),vinyl,[&](float u,float v){
                return lerp(lip(side,u),edge(side,0)-up*.054f,v);
            });
        }
    }
    pad(c,{0,g+.652f,.479f},{.715f,.150f,.048f},.034f,ebony);
    pad(c,{0,g+.526f,.396f},{.686f,.058f,.055f},.025f,vinyl);
    pad(c,{0,g+.594f,.355f},{.662f,.006f,.011f},.004f,steel);
    pad(c,{.367f,g+.531f,.348f},{.214f,.047f,.010f},.009f,black);
    pad(c,{.367f,g+.531f,.340f},{.209f,.043f,.007f},.006f,vinyl);
    disc(m.metal,{.366f,g+.548f,.331f},-Z,.012f,steel);
    addBox(c,{.366f,g+.548f,.330f},{.005f,.0012f,.0008f},flat,black);
    // Horizontal chrome spears on the passenger wood panel.
    for(float side:{-1.f,1.f}) {
        for(int j=0;j<3;j++){
            Vec3 p=scale::clock(g)+X*(side*.14f)+up*((j-1)*.006f)-n*.011f;
            pad(m.metal,p,{.070f-.010f*std::abs(j-1),.0012f,.0014f},.001f,steel,q);
        }
    }
    Vec3 badge=scale::clock(g)-up*.080f-n*.011f;
    pad(c,badge,{.049f,.009f,.003f},.002f,black,q);
    lcdLegend(c,badge-X*.029f+up*.004f+n*.0034f,q,"COMET",3.01f,silver);
}

void controls(CarBody::CityModel& m,float g) {
    Mesh& c=m.cabin;
    auto& b=m.glow;
    auto knob=[&](Vec3 p,float r) {
        addCyl(c,p+Z*.032f,p,r,black,26);
        disc(c,p,-Z,r,ebony,24);
        sweepArc(p,-Z,X,Y,r,0,TWO_PI,32,.0018f,.0016f,steel,m.metal);
        for(int k=0;k<18;k++){
            Vec3 a=p+(X*std::sin(TWO_PI*k/18)+Y*std::cos(TWO_PI*k/18))*r;
            addCyl(c,a,a+Z*.017f,.00089f,graphite,5);
        }
        disc(m.metal,p-Z*.001f,-Z,r*.62f,steel,24);
        addBox(c,p-Z*.002f,{.001f,.007f,.0007f},flat,ebony);
    };
    // Recessed central grille and top pad between the two instrument pods.
    pad(c,{0,g+.688f,.410f},{.111f,.118f,.048f},.019f,vinyl);
    patch(c,12,10,Y,vinyl,[&](float u,float v){
        return lerp(Vec3((u-.5f)*.235f,g+.804f,.378f),
                    Vec3((u-.5f)*.235f,g+.963f,.555f),v)+Y*(.010f*std::sin(PI*v));
    });
    Vec3 vent(0,g+.738f,.343f);
    pad(c,vent,{.098f,.039f,.021f},.011f,steel);
    pad(c,vent-Z*.015f,{.094f,.035f,.010f},.008f,black);
    for(int i=-3;i<=3;i++)addBox(c,vent+Vec3(0,i*.0081f,-.026f),{.087f,.0016f,.003f},flat,graphite);
    for(float side:{-1.f,1.f})pad(c,vent+Vec3(.047f*side,0,-.030f),{.016f,.003f,.004f},.002f,steel);
    addBox(c,vent-Z*.030f,{.002f,.031f,.002f},flat,steel);
    size_t first=c.verts.size();
    pad(c,{0,g+.545f,.368f},{.128f,.151f,.037f},.018f,burl);
    cover(c,first,Cover::Walnut);
    for(float s:{-1.f,1.f}){
        pad(c,{.119f*s,g+.549f,.330f},{.003f,.135f,.003f},.002f,steel);
        knob({s*.094f,g+.629f,.289f},.018f);
    }
    for(float x:{-.146f,-.551f})knob({x,g+.552f,.308f},.018f);
    // A tuning needle, fine scale and five mechanical presets sit
    // behind the chrome bezel of the two-shaft radio.
    Vec3 radio(0,g+.627f,.322f);
    pad(c,radio,{.074f,.043f,.012f},.006f,steel);
    pad(c,radio-Z*.010f,{.070f,.039f,.007f},.004f,black);
    pad(b,radio+Vec3(0,.013f,-.017f),{.063f,.016f,.001f},.0009f,{.044f,.046f,.023f});
    for(int j=0;j<=40;j++) {
        float x=.00285f*(j-20);
        addBox(b,radio+Vec3(x,.020f,-.0183f),{.00035f,j%5?.0018f:.0036f,.0002f},flat,parchment);
        if(!(j%10))dialNumber(b,flat,radio+Vec3(x,.008f,-.0184f),88+j/2,.106f,parchment);
    }
    addBox(b,radio+Vec3(.016f,.013f,-.019f),{.0008f,.014f,.0004f},flat,tomato);
    for(int j=-2;j<=2;j++){
        Vec3 a=radio+Vec3(.025f*j,-.021f,-.023f);
        pad(c,a,{.010f,.009f,.012f},.003f,graphite);
        pad(c,a-Z*.011f,{.009f,.007f,.003f},.002f,steel);
    }
    Vec3 heat(0,g+.519f,.323f);
    pad(c,heat,{.096f,.049f,.011f},.005f,steel);
    pad(c,heat-Z*.008f,{.092f,.045f,.006f},.005f,black);
    for(int j=0;j<=2;j++){
        Vec3 a=heat+Vec3(0,.022f-j*.024f,-.015f);
        addBox(c,a,{.075f,.002f,.001f},flat,steel);
        for(int k=-5;k<=5;k++)
            addBox(b,a+Vec3(k*.014f,.006f,-.001f),{.001f,.0015f,.0004f},flat,j==2?(k>0?tomato:aqua):parchment);
        pad(c,a+Vec3(j==0?-.051f:j==1?.022f:-.016f,0,-.008f),{.011f,.005f,.012f},.003f,steel);
    }
    // Floor-mounted automatic. The transmission stays in D as the
    // simulation changes ratios, so only the range moves the T-handle.
    pad(c,{0,g+.369f,.366f},{.122f,.058f,.046f},.017f,ebony);
    Vec3 gate=scale::gate(g);
    pad(c,gate-Vec3(0,.110f,.037f),{.114f,.101f,.427f},.025f,vinyl);
    first=c.verts.size();
    pad(c,gate-Y*.020f-Z*.014f,{.098f,.018f,.286f},.016f,teak);
    cover(c,first,Cover::Walnut);
    for(float s:{-1.f,1.f})pad(c,gate+Vec3(.096f*s,-.005f,-.011f),{.003f,.004f,.273f},.002f,steel);
    // Sliding ashtray lid in front of the shifter.
    pad(c,gate+Vec3(0,0,.189f),{.074f,.004f,.048f},.003f,steel);
    pad(c,gate+Vec3(0,.003f,.189f),{.071f,.003f,.045f},.002f,ebony);
    pad(c,gate+Vec3(0,.008f,.152f),{.042f,.003f,.004f},.002f,steel);
    pad(c,gate-Y*.003f,{.069f,.008f,.102f},.006f,steel);
    pad(c,gate+Y*.004f,{.064f,.004f,.095f},.003f,black);
    for(float s:{-1.f,1.f})addBox(c,gate+Vec3(.018f*s,.009f,0),{.0016f,.001f,.078f},flat,steel);
    for(int j=-1;j<=1;j++){
        Vec3 a=gate+Vec3(.039f,.009f,-.028f*j);
        lcdLegend(b,a+Vec3(-.004f,0,.005f),Quat::rotX(HALF_PI),j<0?"R":j>0?"D":"N",2.51f,parchment);
    }
    pad(c,gate+Vec3(0,.006f,-.237f),{.107f,.048f,.109f},.032f,vinyl);
    pad(c,gate+Vec3(0,.046f,-.246f),{.104f,.021f,.105f},.019f,ebony);
    Mesh& l=m.lever;
    addCyl(l,{0,-.016f,0},{0,.155f,-.028f},.0084f,steel,22);
    pad(l,{0,.144f,-.026f},{.022f,.026f,.014f},.010f,steel);
    pad(l,{0,.159f,-.027f},{.059f,.017f,.018f},.012f,steel);
    pad(l,{0,.165f,-.027f},{.054f,.014f,.0185f},.011f,ebony);
    addCyl(l,{-.067f,.159f,-.027f},{-.052f,.159f,-.027f},.009f,steel,20);
    disc(l,{-.067f,.159f,-.027f},-X,.009f,graphite);
    addBox(l,{.027f,.011f,0},{.006f,.001f,.002f},flat,tomato);
}

void bucket(Mesh& c,Vec3 hip) {
    // Sections taper from the wide shoulders to an integral headrest.
    // Raised channels are part of the cushion so the piping follows the
    // seams even where the back rolls over the top.
    auto width=[](float v){
        return .207f+.017f*std::sin(PI*v)-.080f*smooth((v-.59f)/.24f)-.032f*smooth((v-.90f)/.10f);
    };
    auto spine=[&](float v){
        return hip+Vec3(0,-.084f+.828f*v,-.126f-.173f*v-.016f*std::sin(PI*v));
    };
    auto back=[&](float u,float v) {
        float x=2*u-1;
        float rib=.008f*sq(std::sin(PI*v*10))*smooth((.68f-v)*14);
        float bolster=.048f*std::sin(PI*smooth((std::fabs(x)-.55f)*2.22f))*smooth((.69f-v)*8);
        float depth=.043f+.018f*std::sin(PI*v)+bolster+rib-.028f*std::pow(std::fabs(x),12.f);
        return spine(v)+Vec3(x*width(v),-.037f*sq(x)*smooth((v-.89f)*10),depth);
    };
    auto cushion=[&](float u,float v){
        float x=2*u-1;
        float rib=.007f*sq(std::sin(8*PI*v));
        float roll=.056f*std::sin(PI*smooth((std::fabs(x)-.56f)*2.27f));
        return hip+Vec3(x*(.210f+.008f*std::sin(PI*v)),
            -.079f+.047f*v+roll*(1-.46f*v)+rib-.029f*std::pow(std::fabs(x),10.f)-.023f*std::pow(v,9.f),
            -.112f+.487f*v);
    };
    auto upholstery=[&](auto surface,Vec3 normal,int rows){
        for(int k=0;k<3;k++){
            float bounds[]={0,.206f,.794f,1};
            size_t start=c.verts.size();
            patch(c,k==1?18:12,rows,normal,k==1?Vec3(.069f,.061f,.055f):vinyl,[&](float u,float v){
                return surface(lerpf(bounds[k],bounds[k+1],u),v);
            });
            cover(c,start,k==1?Cover::Perforated:Cover::Hide);
        }
        for(float u:{.206f,.794f}) for(int j=0;j<32;j++)
            addCyl(c,surface(u,j/32.f),surface(u,(j+1)/32.f),.0025f,ebony,6);
    };
    upholstery(back,Z,60);
    upholstery(cushion,Y,48);
    auto reverse=[&](float u,float v) {
        float x=2*u-1;
        return spine(v)+Vec3(.965f*width(v)*x,-.037f*x*x*smooth((v-.89f)*10),
                             -.058f+.014f*x*x-.009f*std::sin(PI*v));
    };
    patch(c,22,32,-Z,vinyl,reverse);
    auto flank=[&](float side,float u,float v){
        return lerp(back(side,v),reverse(side,v),u)+X*((2*side-1)*.020f*std::sin(PI*u));
    };
    pad(c,hip+Vec3(0,-.132f,.116f),{.218f,.068f,.254f},.046f,ebony);
    for(float s:{0.f,1.f}){
        patch(c,10,60,X*(2*s-1),vinyl,[&](float u,float v){return flank(s,u,v);});
        patch(c,48,8,X*(2*s-1),vinyl,[&](float u,float v){
            Vec3 a=cushion(s,u);
            return lerp(a,Vec3(a.x,hip.y-.157f,a.z),v)+X*((2*s-1)*.013f*std::sin(v*PI));
        });
        for(int k=0;k<40;k++)
            addCyl(c,flank(s,.22f,k/40.f),flank(s,.22f,(k+1)/40.f),.0023f,ebony,6);
    }
    patch(c,36,10,Y,vinyl,[&](float u,float v) {
        return lerp(back(u,1),reverse(u,1),v)+Y*(.021f*std::sin(PI*v));
    });
    patch(c,42,8,Z,vinyl,[&](float u,float v){
        Vec3 a=cushion(u,1);
        return lerp(a,Vec3(a.x,hip.y-.154f,a.z),v)+Z*(.016f*std::sin(PI*v));
    });
    // Contrasting vinyl band under the headrest with fine edge welts.
    for(int i=0;i<3;i++){
        const float h[]={.646f,.653f,.695f,.702f};
        Vec3 color=i==1?Vec3(.60f,.021f,.009f):Vec3(.53f,.37f,.22f);
        auto band=[&](float v){return lerpf(h[i],h[i+1],v);};
        patch(c,48,4,Z,color,[&](float u,float v){return back(u,band(v))+Z*.0023f;});
        for(float s:{0.f,1.f})patch(c,10,4,X*(2*s-1),color,[&](float u,float v){
            return flank(s,u,band(v))+X*((2*s-1)*.0017f*std::sin(PI*u))+Z*(.0023f*(1-u));
        });
    }
    for(float s:{-1.f,1.f}){
        Vec3 hinge=hip+Vec3(s*.226f,-.05f,-.114f);
        disc(c,hinge,X*s,.041f,black,32);
        disc(c,hinge+X*(s*.003f),X*s,.026f,steel,28);
    }
}

// The imported body closes the empty interior with a horizontal skin at
// seat height. It spans the shell and both doors, above the pedal pads.
// Keep the vertical rocker faces, then fit lower footwells and new sills.
void openFootwell(Mesh& mesh,float g) {
    size_t kept=0;
    for(size_t i=0;i<mesh.idx.size();i+=3) {
        bool lid=true;
        for(int k=0;k<3;++k) {
            Vec3 p=mesh.verts[mesh.idx[i+k]].pos;
            if(std::fabs(p.y-g-.360f)>.001f || p.z<-.91f || p.z>.80f)lid=false;
        }
        if(!lid)for(int k=0;k<3;++k)mesh.idx[kept++]=mesh.idx[i+k];
    }
    mesh.idx.resize(kept);
}

void door(Mesh& panel,float sign,float g) {
    float z0=10,z1=-10;
    for(auto& v:panel.verts){z0=std::min(z0,v.pos.z);z1=std::max(z1,v.pos.z);}
    Vec3 n=-sign*X;
    float span=(z1-z0)*.5f-.009f;
    auto p=[&](float t,float h,float d=0.f){
        return Vec3(sign*(.763f-d),g+h,(z1+z0)*.5f+t*span);
    };
    size_t start=panel.verts.size();
    pad(panel,p(0,.556f),{.038f,.340f,span},.033f,vinyl);
    pad(panel,p(0,.875f,.003f),{.062f,.035f,span},.026f,ebony);
    pad(panel,p(0,.902f,-.039f),{.035f,.011f,span},.009f,black);
    pad(panel,p(0,.911f,-.045f),{.007f,.003f,span*.992f},.002f,steel);
    pad(panel,p(-.024f,.672f,.040f),{.014f,.148f,span*.901f},.013f,ebony);
    for(int k=0;k<23;k++) {
        float t=-.727f+.055f*k;
        pad(panel,p(t,.634f,.052f),{.006f,.058f,span*.026f},.005f,vinyl);
    }
    cover(panel,start,Cover::Hide);
    auto strip=[&](float u,float v,float depth) {
        float t=2*u-1;
        float y=.71f+.017f*t+.017f*t*t;
        return p(.861f*t,lerpf(y,.809f+.007f*t,v),depth+.005f*std::sin(v*PI));
    };
    start=panel.verts.size();
    patch(panel,36,7,n,burl,[&](float u,float v){return strip(u,v,.058f);});
    cover(panel,start,Cover::Walnut);
    start=panel.verts.size();
    for(float v:{0.f,1.f}){
        for(int i=0;i<20;i++)
            addCyl(panel,strip(i/20.f,v,.061f),strip((i+1)/20.f,v,.061f),.0034f,steel,8);
        addCyl(panel,strip(v,0,.060f),strip(v,1,.060f),.0034f,steel,8);
    }
    Vec3 latch=p(.297f,.770f,.064f);
    pad(panel,latch,{.010f,.023f,.072f},.009f,steel);
    pad(panel,latch+n*.010f,{.005f,.020f,.068f},.004f,black);
    addCyl(panel,latch+n*.020f-Z*.054f,latch+n*.016f+Z*.055f,.008f,silver,12);
    cover(panel,start,Cover::Brushed);
    start=panel.verts.size();
    pad(panel,p(-.188f,.498f,.093f),{.064f,.033f,span*.482f},.029f,vinyl,Quat::rotX(-.055f));
    pad(panel,p(.221f,.560f,.096f),{.047f,.091f,.040f},.031f,vinyl,Quat::rotX(.6f));
    cover(panel,start,Cover::Hide);
    start=panel.verts.size();
    Vec3 a=p(.532f,.648f,.071f);
    disc(panel,a,n,.028f,graphite,30);
    disc(panel,a+n*.003f,n,.022f,steel,30);
    Vec3 end=a+Vec3(0,-.057f,-.066f)+n*.025f;
    addCyl(panel,a+n*.008f,end,.0085f,steel,16);
    addCyl(panel,end,end+n*.026f,.013f,graphite,18);
    disc(panel,end+n*.026f,n,.013f,black,18);
    Vec3 pin=p(-.705f,.892f);
    addCyl(panel,pin,pin+.040f*Y,.005f,steel,10);
    disc(panel,pin+.040f*Y,Y,.007f,ebony,12);
    cover(panel,start,Cover::Brushed);
    start=panel.verts.size();
    Vec3 speaker=p(.58f,.407f,.055f);
    disc(panel,speaker,n,.089f,black,44);
    sweepArc(speaker,n,Y,Z,.086f,0,TWO_PI,40,.004f,.004f,graphite,panel);
    for(int j=-9;j<=9;j++){
        float h=j*.008f;
        addBox(panel,speaker+Y*h+n*.003f,{.002f,.0016f,std::sqrt(sq(.079f)-h*h)},flat,graphite);
    }
    cover(panel,start,Cover::Polymer);
}
} // namespace comet

void Design::cometCabin() {
    namespace f=comet;
    auto& c=m.cabin;
    size_t start=c.verts.size();
    for(auto* mesh:{&m.shell,&m.panel[PanelDoorL],&m.panel[PanelDoorR]})
        f::openFootwell(*mesh,g);
    surround(true);
    for(size_t i=start;i<c.verts.size();++i)c.verts[i].col=f::ebony;
    f::dash(m,g);
    f::instruments(m,g);
    f::controls(m,g);
    f::steering(m.steering);
    const Vec3 axis=rotate(cab.wheelRot,Z);
    addCyl(c,cab.wheelHub,cab.wheelHub-axis*.376f,.039f,shadow,32);
    addCyl(c,cab.wheelHub-axis*.074f,cab.wheelHub-axis*.172f,.045f,f::ebony,32);
    disc(c,cab.wheelHub-axis*.074f,axis,.0455f,shadow,32);
    Vec3 end=cab.wheelHub+Vec3(-.194f,.007f,.072f);
    addCyl(c,cab.wheelHub-axis*.119f,end,.005f,f::steel,12);
    pad(c,end,{.021f,.010f,.011f},.009f,f::black);
    for(float sgn:{-1.f,1.f}) {
        f::bucket(c,{sgn*std::fabs(cab.hip.x),cab.hip.y,cab.hip.z});
        f::door(m.panel[sgn<0?PanelDoorL:PanelDoorR],sgn,g);
        // Quarter liners wrap the rear wheel wells. The sill and kick
        // panel stay in the body while the padded door swings out.
        patch(c,12,8,X*-sgn,f::vinyl,[&](float u,float v){
            return Vec3(sgn*(.540f+.201f*u-.019f*v),g+.173f+.765f*v,-1.381f+.625f*u);
        });
        patch(c,16,6,Y,f::ebony,[&](float u,float v){
            return Vec3(sgn*(.547f+.216f*v),g+.187f+.062f*v,-1.194f+1.663f*u);
        });
        patch(c,12,6,X*-sgn,f::vinyl,[&](float u,float v){
            return Vec3(sgn*(.711f+.040f*u),g+.185f+.728f*v,.241f+.413f*u);
        });
        // Tuck the ends under the roof lining and the door cap. The two
        // glass edges have different rakes and meet at the padded return.
        auto pillar=[&](float u,float v) {
            float x=lerpf(.599f,.711f,u)+lerpf(.070f,.101f,u)*v;
            float z=lerpf(.067f,.547f,u)-.176f*v+.056f*std::sin(PI*u);
            return Vec3(sgn*(x-.024f*std::sin(PI*v)),g+1.309f-.428f*u,z-.027f*std::sin(PI*v));
        };
        patch(c,22,10,-Z-X*sgn,f::vinyl,pillar);
        patch(c,22,4,-Z,f::black,[&](float u,float v) {
            return pillar(u,1)+Vec3(sgn*.038f*v,0,-.012f*v);
        });
        // Bridge the windscreen seal and the inside of the pillar.
        patch(c,12,6,-Z,f::ebony,[&](float u,float v) {
            return Vec3(sgn*(.546f+.164f*u),g+.871f+v*(.110f+.047f*u),.509f-.067f*u);
        });
        patch(c,12,8,Y,f::ebony,[&](float u,float v) {
            return Vec3(sgn*(.674f+.139f*v),g+.884f+.031f*v,.261f+.298f*u);
        });
        patch(c,12,5,-sgn*X,f::vinyl,[&](float u,float v) {
            return Vec3(sgn*(.666f+.041f*v),g+.338f+.555f*v,.261f+.317f*u);
        });
        patch(c,18,4,Y,f::ebony,[&](float u,float v) {
            return Vec3(sgn*lerpf(.695f,sgn<0?.816f:.849f,v),g+.360f,-.894f+1.669f*u);
        });
        patch(c,18,5,-X*sgn,f::ebony,[&](float u,float v) {
            return Vec3(sgn*(.650f+.046f*v),g+.191f+.169f*v,-.894f+1.669f*u);
        });
        patch(c,16,5,-Y,f::ebony,[&](float u,float v){
            return Vec3(sgn*(.492f+.193f*v),g+1.299f-.093f*v,-.991f+1.087f*u);
        });
        patch(c,12,8,-sgn*X,f::ebony,[&](float u,float v) {
            return Vec3(sgn*(.545f+.148f*u-.049f*v),g+.908f+.344f*v,-1.332f+.428f*u-.074f*v);
        });
        pad(c,{sgn*.671f,g+.684f,.435f},{.056f,.136f,.074f},.027f,f::vinyl);
        patch(c,10,10,Y-Z,f::vinyl,[&](float u,float v) {
            return Vec3(sgn*(.605f+.130f*u),g+.793f+.174f*v,.388f+.161f*v-.052f*u);
        });
        pad(c,{sgn*.670f,g+.663f,.361f},{.041f,.054f,.016f},.011f,f::black);
        for(int i=-4;i<=4;i++)addBox(c,{sgn*.670f,g+.663f+.010f*i,.344f},{.035f,.0021f,.004f},flat,graphite);
        start=c.verts.size();
        pad(c,{sgn*.368f,g+.194f,.129f},{.269f,.006f,.294f},.005f,f::oxblood);
        for(int i=-9;i<=9;i++)addBox(c,{sgn*.368f+i*.023f,g+.201f,.173f},{.002f,.001f,.202f},flat,{.146f,.009f,.006f});
        cover(c,start,Cover::Cloth);
        Vec3 foot=(sgn<0?cab.pedalBrake:cab.pedalGas)+Vec3(0,.051f,.108f);
        Quat pitch=Quat::rotX(.336f);
        float hw=sgn<0?.065f:.024f;
        pad(c,foot,{hw,.054f,.009f},.008f,f::steel,pitch);
        for(int j=-3;j<=3;j++)
            addBox(c,foot+rotate(pitch,Vec3(0,j*.014f,-.010f)),{hw-.006f,.004f,.002f},pitch,f::ebony);
    }
    // Close the returns between the floor and the bulkheads.
    patch(c,12,4,-Y,f::ebony,[&](float u,float v){return Vec3(.706f*(2*u-1),g+.173f,-.906f+1.688f*v);});
    patch(c,18,4,Y,f::ebony,[&](float u,float v){return Vec3(.737f*(2*u-1),g+.185f,-1.31f+1.812f*v);});
    patch(c,12,4,-Z,f::ebony,[&](float u,float v){return Vec3(.741f*(2*u-1),g+.178f+.469f*v,.508f);});
    pad(c,{0,g+.338f,-.992f},{.579f,.101f,.273f},.071f,f::vinyl);
    pad(c,{0,g+.611f,-1.174f},{.576f,.279f,.067f},.050f,f::vinyl,Quat::rotX(-.222f));
    Vec3 mirror(0,g+1.114f,.287f);
    addCyl(c,mirror,mirror+Vec3(0,.108f,-.081f),.008f,f::steel,12);
    pad(c,mirror,{.114f,.035f,.017f},.014f,f::ebony);
    pad(m.shell,mirror-Z*.017f,{.106f,.028f,.003f},.002f,{.39f,.52f,.63f});
}
