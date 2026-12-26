// Early FD Touring. This entire cabin is in body metres (+Z forward),
// except the wheel and the stick, which have their own animated frames.
namespace kairo {
namespace scale=CarBody::kairo;
using dialPrint::stroke;
using dialPrint::dialNumber;
const Vec3 ink(.004f,.005f,.007f), coal(.017f,.020f,.025f), dash(.043f,.047f,.055f);
const Vec3 leather(.55f,.324f,.153f), saddle(.38f,.201f,.097f), biscuit(.686f,.437f,.228f);
const Vec3 piping(.257f,.130f,.061f), thread(.84f,.62f,.388f), steel(.47f,.51f,.57f);
const Vec3 face(.008f,.010f,.012f), print(.90f,.94f,.87f), orange(1,.176f,.038f);
const Vec3 green(.39f,.94f,.73f), lens(.005f,.009f,.014f);
float arch(float x) {return std::sqrt(std::max(0.f,1.f-sq(x)));}

// Rounded rectangular profiles in a local 2D frame, sampled all the way
// round so that bezels, inset lenses and cushion beads join cleanly.
Vec3 oval(Vec3 a,Vec3 b,float angle,float power) {
    auto shape=[&](float t){return std::copysign(std::pow(std::fabs(t),power),t);};
    return a*shape(std::cos(angle))+b*shape(std::sin(angle));
}
void steering(Mesh& w) {
    // The first US wheels had a thick padded centre and cruise keys.
    const float r=.1645f;
    auto rim=[](float a,float v) {
        float thumb=std::exp(-sq((std::sin(a)-.247f)*9.f));
        float t=v*TWO_PI;
        return Vec3(std::cos(a),std::sin(a),0)*(.1645f+(.0197f+.005f*thumb)*std::cos(t)-.004f*thumb)
            +Z*((.020f+.003f*thumb)*std::sin(t)+.0026f*std::cos(28*a)*std::max(0.f,-std::sin(t)));
    };
    // Split the leather at the grip seams and tuck the stitches into
    // the inner diameter. The perforated sections follow both hands.
    for(int i=0;i<40;i++){
        float a=(i+.5f)*TWO_PI/40;
        for(int j=0;j<4;j++) {
            float b=(j+.5f)*HALF_PI;
            Vec3 n=Vec3(std::cos(a),std::sin(a),0)*std::cos(b)+Z*std::sin(b);
            size_t start=w.verts.size();
            patch(w,4,5,n,dash,[&](float u,float v){return rim((i+u)*TWO_PI/40,(j+v)*.25f);});
            cover(w,start,std::fabs(std::sin(a))<.59f?Cover::Perforated:Cover::Hide);
        }
        if(i%20==4||i%20==16) {
            float t=i*TWO_PI/40;
            Vec3 d(std::cos(t),std::sin(t),0);
            sweepArc(d*r,cross(d,Z),d,Z,.0201f,0,TWO_PI,24,.0012f,.0011f,coal,w);
        }
    }
    for(int i=0;i<146;++i) {
        float a=TWO_PI*i/146;
        addCyl(w,rim(a,.380f)+Z*.0007f,rim(a+.027f,.398f)+Z*.0007f,.00086f,graphite,5);
    }
    addCyl(w,-Z*.094f,Z*.018f,.052f,coal,32);
    for(float s:{-1.f,1.f}){
        Quat tilt=Quat::rotZ(-s*.143f);
        pad(w,{s*.105f,-.013f,.001f},{.056f,.027f,.020f},.018f,dash,tilt);
        pad(w,{s*.106f,-.010f,.018f},{.027f,.018f,.007f},.0065f,coal,tilt);
        for(int k=-1;k<=1;++k){
            Vec3 p=Vec3(s*.106f,-.010f,.024f)+rotate(tilt,Y)*(.010f*k);
            pad(w,p,{.021f,.0045f,.0023f},.002f,rubber,tilt);
            addBox(w,p+Z*.0023f,{.006f,.0008f,.0004f},tilt,aluminium);
            if(k==1)addBox(w,p+Z*.0023f,{.0008f,.0027f,.0004f},tilt,aluminium);
        }
        pad(w,{s*.034f,-.104f,0},{.018f,.058f,.019f},.014f,coal,Quat::rotZ(s*.22f));
    }
    auto cushion=[](float u,float v){
        float a=TWO_PI*u;
        Vec3 p=oval(X*.084f,Y*.061f,a,.638f)*v;
        p.x*=1.f+p.y*2.06f;
        return p+Y*(-.019f)+Z*(.052f-.011f*v*v-.017f*std::pow(v,14.f));
    };
    size_t start=w.verts.size();
    patch(w,72,16,Z,dash,cushion);
    for(int i=0;i<72;i++){
        Vec3 p=cushion(i/72.f,1);
        addCyl(w,p,cushion((i+1)/72.f,1),.0022f,ink,6);
        patch(w,1,3,p+Y*.019f-Z*p.z,coal,[&](float u,float v){return cushion((i+u)/72,1)-Z*(v*.047f);});
    }
    cover(w,start,Cover::Hide);
    // A three-lobed rotor medallion and a tiny recessed horn mark.
    Vec3 p(0,-.012f,.052f);
    disc(w,p,Z,.0195f,lens,40);
    sweepArc(p,Z,X,Y,.019f,0,TWO_PI,44,.001f,.0013f,steel,w);
    auto rotor=[&](float a){
        return p+Z*.0012f+(X*std::sin(a)+Y*std::cos(a))*(.013f+.0017f*std::cos(3*a));
    };
    for(int i=0;i<36;i++)stroke(w,Z,rotor(TWO_PI*i/36),rotor(TWO_PI*(i+1)/36),.0021f,aluminium);
    // Face the lettering toward the driver in this reversed local frame.
    lcdLegend(w,Vec3(.015f,-.047f,.049f),Quat::rotY(PI),"KAIRO",1.65f,graphite);
}

void cluster(CarBody::CityModel& m,float g) {
    Mesh& c=m.cabin;
    Mesh& b=m.glow;
    Quat q=Quat::rotX(scale::rake);
    Vec3 up=rotate(q,Y),n=rotate(q,-Z);
    auto ray=[&](float a){return up*std::cos(a)+X*std::sin(a);};
    m.dial[0]=scale::pivot(g,0);
    m.dial[1]=scale::pivot(g,1);
    m.readout=scale::window(m.dial[1]);
    const float redline=carSpec(CarKind::Kairo).engine.redlineRpm;
    for(int i=0;i<5;i++) {
        const Vec3 p=scale::pivot(g,i);
        const float radius[]={.060f,.043f,.024f,.027f,.026f};
        const float r=radius[i];
        Vec3 o=p-n*.003f;
        auto label=[&](float x,float y,const char* t,float h,Vec3 color){
            lcdLegend(b,o+X*x+up*y,q,t,h,color);
        };
        addCyl(c,p-n*.029f,p+n*.001f,r+.003f,coal,48);
        disc(b,o-n*.0011f,n,r,face,60);
        sweepArc(p+n*.001f,n,X,up,r+.002f,0,TWO_PI,64,.0032f,.003f,rubber,c);
        sweepArc(p+n*.003f,n,X,up,r+.001f,0,TWO_PI,64,.00095f,.001f,steel,m.metal);
        sweepArc(p,n,X,up,r-.001f,0,TWO_PI,56,.0013f,.0014f,ink,c);
        if(i<2) {
            float longTick=r-.011f;
            for(int j=0;j<=45;j++) {
                float t=j/45.f,a=scale::sweep*(2*t-1);
                Vec3 d=ray(a);
                bool warning=!i && t*scale::rpmMax>=redline;
                Vec3 color=warning?red:print;
                stroke(b,n,o+d*(r-.004f),o+d*(j%5?r-.008f:longTick),j%5?.00092f:.0022f,color);
                if(!i && warning && j>0) {
                    Vec3 prev=ray(a-2*scale::sweep/45);
                    stroke(b,n,o+prev*(r-.005f),o+d*(r-.005f),.0033f,red);
                }
                if(!(j%5))dialNumber(b,q,o+d*(i?.029f:.041f),j/5*(i?20:1),i?.135f:.229f,color);
            }
            label(-.008f,.013f,i?"MPH":"RPM",1.48f,print);
            if(!i) {
                for(int j=0;j<=3;j++)dialNumber(b,q,o+up*.025f+X*((j-1.5f)*.0042f),j?0:1,.092f,print);
                stroke(b,n,o+up*.023f-X*.012f,o+up*.027f-X*.009f,.0009f,print);
                stroke(b,n,o+up*.027f-X*.012f,o+up*.023f-X*.009f,.0009f,print);
            } else label(-.007f,-.010f,"KM/H",1.02f,green);
            pad(b,scale::window(p)-n*.0023f,{i?.016f:.010f,.0085f,.001f},.0009f,{.034f,.047f,.040f},q);
        } else {
            for(int j=-4;j<=4;j++) {
                Vec3 d=ray(scale::auxSweep*j/4);
                bool end=(i==3&&j==4)||(i==4&&j==-4);
                stroke(b,n,o+d*(r-.004f),o+d*(r-(j%2?.006f:.010f)),j%2?.001f:.0017f,end?red:print);
            }
            if(i==2) {
                label(-.010f,-.009f,"BOOST",1.17f,print);
                dialNumber(b,q,o-X*.015f+up*.004f,0,.118f,print);
                dialNumber(b,q,o+X*.015f+up*.004f,1,.118f,print);
            } else {
                label(-.017f,.005f,i==3?"C":"E",1.29f,print);
                label( .013f,.005f,i==3?"H":"F",1.29f,print);
                label(-.010f,-.009f,i==3?"TEMP":"FUEL",1.29f,print);
            }
        }
        disc(c,p+n*.0016f,n,i<2?.0061f:.0037f,steel,24);
        disc(c,p+n*.0022f,n,i<2?.0048f:.0026f,coal,24);
    }
    patch(m.needle,1,2,-Z,Vec3(1),[](float u,float v){
        return Vec3((2*u-1)*lerpf(.0022f,.00083f,v),-.010f+.066f*v,0);
    });
}

void vent(Mesh& c,Vec3 p,Quat q,float r) {
    Vec3 n=rotate(q,-Z),u=rotate(q,X),v=rotate(q,Y);
    addCyl(c,p-n*.058f,p,r+.008f,coal,40);
    disc(c,p,n,r+.005f,ink,44);
    sweepArc(p,n,u,v,r+.004f,0,TWO_PI,48,.009f,.006f,rubber,c);
    sweepArc(p+n*.008f,n,u,v,r+.003f,0,TWO_PI,48,.0012f,.0012f,graphite,c);
    for(int i=-4;i<=4;i++) {
        float y=i*r*.201f;
        addBox(c,p+v*y+n*.004f,{arch(y/r)*r,.00165f,.003f},q,dash);
    }
    pad(c,p+n*.009f,{.012f,.003f,.002f},.0017f,graphite,q);
}

void dashboard(CarBody::CityModel& m,float g) {
    auto& c=m.cabin;
    // The cowl sinks towards the centre stack. The padded hood returns
    // over the instruments, with a taller crown above the tachometer.
    Quat q=Quat::rotX(scale::rake);
    Vec3 n=rotate(q,-Z),up=rotate(q,Y),base=scale::pivot(g,0);
    auto glass=[&](float x){return Vec3(x,g+.842f+.016f*sq(x),.699f-.320f*sq(x/.695f));};
    auto brow=[&](float u){
        float x=u*2-1;
        return base+X*(x*.237f-.010f)+up*(.092f-.051f*x*x-.064f*sq(sq(sq(x))))+n*(.039f+.011f*x*x);
    };
    auto bottom=[&](float u){
        float x=u*2-1;
        return base+X*(x*.237f-.010f)-up*(.102f-.004f*x*x)+n*(.020f+.018f*x*x);
    };
    auto arc=[&](float u,float v) {
        float a=HALF_PI*v;
        return brow(u)+up*(.029f*std::sin(a))+n*(.031f*(std::cos(a)-1));
    };
    size_t start=c.verts.size();
    patch(c,64,12,up+n,dash,arc);
    patch(c,64,12,Y,dash,[&](float u,float v){
        Vec3 p=arc(u,1);
        return lerp(p,glass(p.x),v)+Y*(.012f*std::sin(PI*v));
    });
    cover(c,start,Cover::Hide);
    patch(c,64,8,-Y,coal,[&](float u,float v){
        Vec3 a=brow(u);
        return lerp(a,base+X*(a.x-base.x)+up*dot(a-base,up)-n*.019f,v);
    });
    patch(c,64,8,n,ink,[&](float u,float v){
        Vec3 a=lerp(bottom(u),brow(u),v);
        return a-n*(dot(a-base,n)+.018f);
    });
    patch(c,64,6,Y,coal,[&](float u,float v){
        Vec3 p=bottom(u);
        return p-n*((dot(p-base,n)+.019f)*v);
    });
    patch(c,64,9,n,dash,[&](float u,float v){
        return bottom(u)-up*(.083f*v)+n*(.012f*std::sin(PI*v));
    });
    for(float side:{0.f,1.f}){
        patch(c,10,8,X*(side*2-1),dash,[&](float u,float v){
            return lerp(arc(side,u),bottom(side)-up*.053f-Z*.006f+Z*(.094f*u),v);
        });
    }
    // The side bolsters, glove box and console grow from a continuous
    // cross-car surface. Sweep the right hand crash pad back to the seal.
    pad(c,{0,g+.535f,.501f},{.657f,.107f,.093f},.040f,coal);
    pad(c,{-.361f,g+.519f,.395f},{.254f,.067f,.046f},.031f,dash);
    auto top=[&](float u,float v) {
        float x=.161f+.514f*u;
        Vec3 p(x,g+.741f+.049f*std::sin(PI*u)-.049f*u*u,.365f-.030f*u+.046f*sq(2*u-1));
        return lerp(p,glass(x),v)+Y*(.045f*std::sin(HALF_PI*v)*(1-v));
    };
    start=c.verts.size();
    patch(c,48,14,Y,dash,top);
    auto curve=[&](float u,float v){
        Vec3 a=top(u,0);
        return a+Y*(.047f*(std::cos(HALF_PI*v)-1))-Z*(.048f*std::sin(HALF_PI*v));
    };
    patch(c,48,10,Y-Z,dash,curve);
    auto lip=[&](float u,float v){
        Vec3 p=curve(u,1);
        return lerp(p,Vec3(p.x,g+.611f+.016f*std::sin(PI*u),p.z+.006f),v)-Z*(.007f*std::sin(PI*v));
    };
    patch(c,48,10,-Z,dash,lip);
    cover(c,start,Cover::Hide);
    for(int i=0;i<36;i++)addCyl(c,lip(i/36.f,.935f)-Z*.001f,lip((i+1)/36.f,.935f)-Z*.001f,.0014f,graphite,6);
    // Padded glovebox with an inset finger well and recessed catch.
    pad(c,{.387f,g+.539f,.399f},{.272f,.089f,.098f},.055f,coal);
    pad(c,{.382f,g+.538f,.311f},{.226f,.078f,.039f},.028f,ink);
    pad(c,{.382f,g+.538f,.304f},{.220f,.073f,.038f},.028f,dash);
    pad(c,{.363f,g+.575f,.267f},{.050f,.016f,.009f},.008f,ink);
    pad(c,{.363f,g+.581f,.258f},{.043f,.009f,.006f},.005f,rubber);
    disc(c,{.429f,g+.578f,.264f},-Z,.009f,steel);
    addBox(c,{.429f,g+.578f,.263f},{.004f,.001f,.001f},flat,ink);
    for(float side:{-1.f,1.f}) {
        pad(c,{side*.623f,g+.618f,.425f},{.066f,.111f,.108f},.045f,dash);
        patch(c,12,12,Y-Z,dash,[&](float u,float v){
            float x=side*(.594f+.088f*u);
            return lerp(Vec3(x,g+.693f,.344f-.072f*u),glass(x),v)+Y*(.035f*std::sin(PI*v));
        });
        vent(c,{side*.609f,g+.656f,.255f},Quat::rotY(side*.329f)*Quat::rotX(.207f),.041f);
    }
    // Wide central vent housing flows into the driver's binnacle.
    auto ridge=[&](float u,float v){
        float x=lerpf(-.149f,.161f,u);
        Vec3 p(x,g+.754f+.012f*std::sin(PI*u)-.013f*u,.488f-.077f*u);
        return lerp(p,glass(x),v)+Y*(.045f*std::sin(HALF_PI*v)*(1-v));
    };
    start=c.verts.size();
    patch(c,36,14,Y,dash,ridge);
    auto edge=[&](float u,float v){
        float a=v*HALF_PI;
        return ridge(u,0)+Y*(.047f*(std::cos(a)-1))-Z*(.048f*std::sin(a));
    };
    patch(c,36,12,Y-Z,dash,edge);
    cover(c,start,Cover::Hide);
    patch(c,36,8,-Z,dash,[&](float u,float v){
        return edge(u,1)-Y*(.139f*v)-Z*(.022f*v);
    });
    patch(c,14,4,-X,dash,[&](float u,float v){
        return ridge(0,u)-Y*(.181f*v);
    });
    // Raised perimeter of the DIN stack, tapering into the passenger bolster.
    Vec3 p=scale::stack(g);
    Quat yaw=scale::stackRot();
    patch(c,18,10,-Z,coal,[&](float u,float v) {
        Vec3 a=p+rotate(yaw,Vec3(.124f,.160f-.336f*u,-.004f));
        // Turn the return down behind the rolled edge of the glove box.
        Vec3 joint(.185f,a.y-.021f+.026f*u,.381f+.030f*(1-u));
        return lerp(a,joint,v)-Z*(.005f*std::sin(PI*v));
    });
}

void console(CarBody::CityModel& m,float g) {
    auto& c=m.cabin;
    auto& b=m.glow;
    Quat q=scale::stackRot();
    Vec3 up=rotate(q,Y),n=rotate(q,-Z),right=rotate(q,X);
    auto at=[&](float x,float y,float z=0.f){
        return scale::stack(g)+right*x+up*y+n*z;
    };
    auto key=[&](float x,float y,float a,float h,Vec3 color,float z=.008f) {
        pad(c,at(x,y,z),{a,h,.006f},.004f,color,q);
    };
    // The face is yawed toward the left seat; the electronics sit on
    // its plane. Each layer has a rounded outside return into the dash.
    pad(c,at(0,-.010f,-.079f),{.152f,.212f,.075f},.046f,dash,q);
    pad(c,at(0,.001f,-.023f),{.137f,.181f,.029f},.026f,coal,q);
    pad(c,at(0,.124f,.005f),{.124f,.041f,.013f},.012f,ink,q);
    for(float s:{-1.f,1.f}){
        for(int i=-4;i<=4;i++)addBox(c,at(.061f*s+i*.011f,.124f,.019f),{.0011f,.033f,.003f},q,dash);
        for(int i=-3;i<=3;i++)addBox(c,at(.061f*s,.124f+i*.0094f,.023f),{.054f,.0019f,.003f},q,rubber);
        key(.061f*s,.124f,.014f,.0035f,graphite,.027f);
    }
    key(0,.124f,.004f,.036f,rubber,.021f);
    key(-.077f,.062f,.033f,.013f,dash);
    key(-.018f,.062f,.020f,.013f,{.34f,.013f,.008f});
    for(int i=0;i<3;i++) {
        auto point=[&](int k){return at(-.018f+.008f*std::sin(TWO_PI*k/3),.061f+.008f*std::cos(TWO_PI*k/3),.0145f);};
        stroke(b,n,point(i),point(i+1),.0012f,print);
    }
    lcdLegend(b,at(-.097f,.064f,.0145f),q,"SECURITY",1.22f,orange);
    key(.048f,.063f,.040f,.014f,lens,.009f);
    for(float y:{-.0025f,.0025f})
        disc(b,scale::clock(g)+up*y+n*.001f,n,.0014f,orange,12);
    // Rotary heater controls. Index lines and scales are independent
    // of the small illumination windows in the pushbuttons below.
    for(int i=0;i<3;i++){
        Vec3 o=at(.077f*(i-1),.002f,.008f);
        auto d=[&](float a){return up*std::cos(a)+right*std::sin(a);};
        for(int j=0;j<=24;j++){
            float a=(j-12)*.178f;
            Vec3 color=i==1?(j>11?red:cyan):print;
            stroke(b,n,o+d(a)*.035f,o+d(a)*(j%3?.033f:.030f),i==1?.0037f:.0012f,color);
        }
        addCyl(c,o,o+n*.024f,.026f,dash,28);
        disc(c,o+n*.024f,n,.026f,rubber,36);
        sweepArc(o+n*.023f,n,right,up,.025f,0,TWO_PI,36,.0025f,.0026f,graphite,c);
        disc(c,o+n*.025f,n,.021f,dash,32);
        stroke(b,n,o+n*.026f+d(i-.9f)*.010f,o+n*.026f+d(i-.9f)*.022f,.0021f,print);
    }
    for(int i=0;i<4;i++){
        float x=(i-1.5f)*.053f;
        key(x,-.044f,.024f,.009f,rubber,.012f);
        lcdLegend(c,at(x-.012f,-.041f,.0183f),q,i==0?"A/C":i==1?"AIR":i==2?"REAR":"DEF",1.46f,silver);
        disc(b,at(x+.016f,-.044f,.0184f),n,.0017f,i<2?green:graphite,10);
    }
    pad(c,at(0,-.110f,.007f),{.112f,.052f,.010f},.008f,ink,q);
    // Period double-DIN radio with cassette slot, segmented frequency
    // readout, tuning scale and two banks of six mechanical keys.
    key(0,-.077f,.078f,.012f,rubber,.016f);
    pad(c,at(0,-.077f,.022f),{.067f,.003f,.001f},.0008f,ink,q);
    key(0,-.107f,.069f,.014f,lens,.015f);
    lcdLegend(b,at(-.060f,-.103f,.022f),q,"FM",2.13f,orange);
    for(int i=0;i<4;i++)dialNumber(b,q,at(-.022f+i*.011f+(i==3?.004f:0),-.107f,.022f),i==0?1:i==3?7:0,.204f,orange);
    disc(b,at(.006f,-.112f,.022f),n,.0014f,orange,8);
    for(int i=0;i<9;i++){
        float h=.003f+.004f*sq(std::sin(.87f*i));
        pad(b,at(.027f+.0041f*i,-.114f+h,.022f),{.0011f,h,.00045f},.0004f,orange,q);
    }
    for(int i=0;i<6;i++){
        float x=.034f*(i-2.5f);
        key(x,-.140f,.0155f,.010f,dash,.016f);
        dialNumber(c,q,at(x,-.140f,.0224f),i+1,.113f,aluminium);
    }
    for(float s:{-1.f,1.f}){
        Vec3 o=at(.090f*s,-.104f,.018f);
        addCyl(c,o,o+n*.021f,.014f,rubber,24);
        disc(c,o+n*.021f,n,.014f,dash,24);
        sweepArc(o+n*.021f,n,right,up,.014f,0,TWO_PI,32,.001f,.001f,aluminium,c);
        stroke(c,n,o+n*.0215f+up*.005f,o+n*.0215f+up*.012f,.002f,steel);
    }
}

void tunnel(CarBody::CityModel& m,float g) {
    auto& c=m.cabin;
    Vec3 hub=scale::boot(g);
    pad(c,{0,g+.254f,-.128f},{.144f,.083f,.562f},.039f,coal);
    size_t start=c.verts.size();
    auto rail=[&](float u,float v) {
        float z=lerpf(-.551f,.357f,u);
        float x=(v*2-1);
        float rise=smooth((z-.114f)*4.50f);
        return Vec3(x*(.141f+.017f*rise),g+.341f+.106f*rise-.021f*sq(sq(sq(x))),z);
    };
    patch(c,32,26,Y,dash,rail);
    for(float side:{0.f,1.f}) {
        patch(c,32,8,X*(side*2-1),dash,[&](float u,float v){
            Vec3 p=rail(u,side);
            return p-Y*((p.y-g-.177f)*v)+X*((2*side-1)*.009f*std::sin(PI*v));
        });
    }
    cover(c,start,Cover::Polymer);
    pad(c,{0,g+.358f,-.317f},{.137f,.049f,.171f},.036f,coal);
    pad(c,{0,g+.389f,-.325f},{.128f,.031f,.149f},.028f,dash);
    pad(c,{0,g+.346f,-.111f},{.106f,.011f,.037f},.010f,lens);
    for(float s:{-1.f,1.f}){
        pad(c,{s*.042f,g+.353f,-.110f},{.034f,.011f,.023f},.008f,rubber);
        addBox(c,{s*.042f,g+.364f,-.104f},{.020f,.001f,.0012f},flat,steel);
    }
    // Gather the boot into a rounded rectangular collar with six radial
    // pleats, running stitches and a separate moving shaft down its throat.
    auto boot=[&](float a,float v){
        float t=.06f*std::sin(6*a+v*3.f)+.047f*std::sin(5*PI*v+2*a);
        Vec3 radial=oval(X*(.091f-.039f*v),Z*(.105f-.058f*v),a,.72f+.28f*v);
        return hub+radial*(1+t*std::sin(PI*v))-Y*(.066f*(1-v)+.007f*sq(std::sin(PI*3*v+a)));
    };
    start=c.verts.size();
    for(int i=0;i<8;i++){
        float a=PI*(i+.5f)/4;
        patch(c,10,24,Vec3(std::cos(a),1,std::sin(a)),dash,[&](float u,float v){
            return boot(PI*(i+u)/4,v);
        });
        for(int j=0;j<14;j++) {
            float angle=PI*i/4;
            addCyl(c,boot(angle,j/14.f),boot(angle,(j+.64f)/14),.00096f,graphite,5);
        }
    }
    cover(c,start,Cover::Hide);
    for(int i=0;i<64;i++)
        addCyl(m.metal,boot(TWO_PI*i/64,0),boot(TWO_PI*(i+1)/64,0),.0031f,steel,8);
    disc(c,hub-Y*.004f,Y,.053f,coal,48);
    // Offset the parking brake to the passenger side of the short throw.
    Vec3 a(.103f,g+.366f,-.136f),p(.094f,g+.421f,.119f);
    Vec3 d=normalize(p-a);
    addCyl(c,a-d*.042f,a+d*.159f,.020f,coal,20);
    addCyl(c,p-d*.149f,p,.018f,rubber,22);
    disc(c,p,d,.018f,dash,24);
    addCyl(c,p,p+d*.012f,.010f,steel,18);
    disc(c,p+d*.012f,d,.010f,steel);
    addCyl(c,p-d*.013f,p-d*.008f,.019f,steel,22);
    Mesh& stick=m.lever;
    addCyl(stick,-Y*.036f,Y*.097f,.011f,coal,28);
    addCyl(stick,Y*.042f,Y*.064f,.016f,steel,28);
    start=stick.verts.size();
    for(int i=0;i<12;i++) {
        float a=TWO_PI*(i+.5f)/12;
        patch(stick,5,18,{std::cos(a),0,std::sin(a)},dash,[&](float u,float v){
            float r=.014f+.023f*std::sin(v*PI*.844f);
            return Y*(.054f+.068f*v)+oval(X*r,Z*r,TWO_PI*(i+u)/12,.88f)-Z*(.013f*v);
        });
    }
    cover(stick,start,Cover::Perforated);
    Quat cap=Quat::rotX(1.204f);
    Vec3 n=rotate(cap,-Z),up=rotate(cap,Y),o(0,.122f,-.015f);
    disc(stick,{0,.122f,-.013f},Y,.024f,coal,32);
    o+=n*.006f;
    addCyl(stick,o-n*.014f,o,.023f,coal,32);
    disc(stick,o,n,.023f,lens,32);
    sweepArc(o,n,X,up,.023f,0,TWO_PI,36,.002f,.001f,steel,stick);
    o+=n*.0006f;
    stroke(stick,n,o-X*.014f,o+X*.014f,.0012f,silver);
    for(int j=0;j<4;j++){
        Vec3 p=o+X*((j-1.5f)*.009f);
        stroke(stick,n,p+up*(j==3?0.f:.005f),p-up*.005f,.001f,silver);
        if(j<3)for(int k=0;k<2;k++)dialNumber(stick,cap,p+up*(k?-.010f:.010f),j*2+1+k,.109f,silver);
        else lcdLegend(stick,p-up*.008f-X*.0018f,cap,"R",1.2f,red);
    }
}

void touringSeat(Mesh& c,Vec3 hip) {
    // Continuous bucket shell with lumbar swell, pinched waist and
    // rounded, integrated headrest. The centre panels sit between rolls.
    auto half=[](float v) {
        return .202f+.034f*std::sin(PI*v)-.024f*sq(std::sin(TWO_PI*v))
               -.110f*smooth((v-.525f)*3.71f)-.019f*smooth((v-.926f)*13.5f);
    };
    auto back=[&](float u,float v) {
        float x=2*u-1,k=std::fabs(x);
        float roll=std::sin(PI*smooth((k-.467f)/.533f))*(1-smooth((v-.55f)*5.55f));
        float lumbar=.022f*std::exp(-sq((v-.224f)*6.f));
        float pillow=.047f*smooth((v-.686f)*6.6f)-.024f*smooth((v-.951f)*20);
        float welt=std::exp(-sq((v-.694f)*144.f));
        float z=.027f+lumbar+pillow+roll*(.072f+.027f*sq(std::sin(PI*v*2)))
              -.010f*welt-.038f*std::pow(k,7.f)+.012f*sq(std::sin(v*PI*4.37f))*smooth((.65f-v)*9.f);
        return hip+Vec3(x*half(v),-.065f+.809f*v-.042f*sq(x)*smooth((v-.9f)*10.f),
                        -.111f-.228f*v+z);
    };
    auto pan=[&](float u,float v) {
        float x=2*u-1,k=std::fabs(x);
        float roll=std::sin(PI*smooth((k-.479f)/.521f));
        float pad=.010f*sq(std::sin(PI*(v*3.3f+.13f)));
        return hip+Vec3(x*(.209f+.017f*std::sin(PI*v)-.026f*smooth((v-.81f)/.19f)),
            -.071f+.056f*v+.084f*roll*(1-.42f*v)+pad-.052f*std::pow(v,12.f)-.022f*std::pow(k,8.f),
            -.112f+.491f*v-.038f*sq(x)*v);
    };
    auto fill=[&](auto surface,Vec3 normal,int rows,bool vertical) {
        constexpr float split[]={0,.252f,.748f,1};
        for(int i=0;i<3;i++){
            size_t start=c.verts.size();
            patch(c,i==1?24:14,rows,normal,i==1?biscuit:leather,[&](float u,float v) {
                return surface(lerpf(split[i],split[i+1],u),v);
            });
            cover(c,start,i==1?Cover::Perforated:Cover::Hide);
        }
        // Double seam on the inner edge of each bolster. The visible
        // row of short stitches sits on top of the tucked edge.
        for(float side:{-1.f,1.f}) {
            float edge=.5f+side*.248f;
            for(int j=0;j<rows;j++) {
                auto line=[&](float u,float t){return surface(u,(j+t)/rows)+normal*.0007f;};
                addCyl(c,line(edge,0),line(edge,1),.0026f,piping,6);
                addCyl(c,line(edge+.018f*side,.06f),line(edge+.018f*side,.70f),.0011f,thread,5);
            }
        }
        for(int j=1;j<=3;j++){
            float t=vertical?(j==3?.695f:j/4.37f):(j-.13f)/3.3f;
            for(int i=0;i<22;i++) {
                auto seam=[&](int k){return surface(.253f+.494f*k/22,t)+normal*.0004f;};
                addCyl(c,seam(i),seam(i+1),.00165f,saddle,6);
            }
        }
    };
    fill(back,Z,72,true);
    fill(pan,Y,48,false);
    auto rear=[&](float u,float v) {
        float x=2*u-1;
        return hip+Vec3(x*half(v)*.955f,-.065f+.809f*v-.042f*x*x*smooth((v-.9f)*10.f),
                        -.194f-.224f*v+.022f*x*x+.021f*smooth((v-.78f)*5.f));
    };
    size_t start=c.verts.size();
    patch(c,32,36,-Z,saddle,rear);
    for(float side:{0.f,1.f}){
        Vec3 d=X*(2*side-1);
        auto flank=[&](float u,float v){
            return lerp(back(side,v),rear(side,v),u)+d*(.017f*std::sin(PI*u));
        };
        patch(c,10,72,d,leather,flank);
        for(int j=0;j<54;j++)addCyl(c,flank(.25f,j/54.f),flank(.25f,(j+1)/54.f),.0022f,piping,6);
        patch(c,48,10,d,leather,[&](float u,float v) {
            Vec3 p=pan(side,u);
            return lerp(p,Vec3(p.x,hip.y-.148f,p.z),v)+d*(.009f*std::sin(PI*v));
        });
    }
    patch(c,40,10,Y,leather,[&](float u,float v){
        return lerp(back(u,1),rear(u,1),v)+Y*(.021f*std::sin(PI*v));
    });
    patch(c,44,8,Z,leather,[&](float u,float v){
        Vec3 p=pan(u,1);
        return lerp(p,Vec3(p.x,hip.y-.14f,p.z),v)+Z*(.019f*std::sin(v*PI));
    });
    pad(c,hip+Vec3(0,-.132f,.092f),{.211f,.055f,.251f},.038f,saddle);
    cover(c,start,Cover::Hide);
    float s=hip.x<0?-1.f:1.f;
    Vec3 hinge=hip+Vec3(.223f*s,-.068f,-.089f);
    disc(c,hinge,X*s,.048f,coal,32);
    disc(c,hinge+X*.005f*s,X*s,.026f,rubber,28);
    Vec3 belt=hip+Vec3(-s*.220f,.011f,-.014f);
    pad(c,belt,{.017f,.050f,.025f},.009f,coal,Quat::rotX(.302f));
    pad(c,belt+Vec3(0,.048f,.015f),{.013f,.005f,.017f},.004f,{.68f,.022f,.008f},Quat::rotX(.302f));
}

void door(Mesh& panel,float s,float g) {
    Vec3 n=-X*s;
    // Follow the rising window line. The arm rest and the speaker pod
    // share this curve, and all trim moves with the destructible door.
    auto point=[&](float u,float v,float depth=0.f){
        float cap=.820f+.036f*sq(u)-.036f*u;
        return Vec3(s*(.719f-.046f*v+.018f*std::sin(PI*u)-depth),
                    g+lerpf(.237f,cap,v),-.722f+1.118f*u);
    };
    size_t start=panel.verts.size();
    patch(panel,32,16,n,leather,[&](float u,float v){return point(u,v);});
    for(float t:{0.f,1.f}){
        patch(panel,12,4,Z*(2*t-1),saddle,[&](float u,float v){return point(t,u,-.077f*v);});
        patch(panel,24,5,Y*(2*t-1),coal,[&](float u,float v){return point(u,t,-.066f*v);});
    }
    auto inlay=[&](float u,float v){
        float a=.056f+.884f*u;
        float b=lerpf(.298f+.126f*std::sin(PI*u),.736f+.052f*std::sin(TWO_PI*u),v);
        return point(a,b,.008f+.012f*std::sin(PI*v));
    };
    patch(panel,42,12,n,biscuit,inlay);
    for(float t:{0.f,1.f})for(int i=0;i<36;i++)addCyl(panel,inlay(i/36.f,t),inlay((i+1)/36.f,t),.0023f,piping,6);
    cover(panel,start,Cover::Hide);
    auto cap=[&](float u,float v){
        float line=.800f-.105f*std::sin(PI*smooth((u-.30f)/.70f));
        float a=v*PI*.83f;
        return point(u,lerpf(line,1.f,std::sin(std::min(HALF_PI,a))),.047f*std::cos(a)+.005f);
    };
    start=panel.verts.size();
    patch(panel,42,12,n+Y,dash,cap);
    patch(panel,42,4,-Y,coal,[&](float u,float v){return cap(u,0)-n*(.055f*v)-Y*.009f*v;});
    cover(panel,start,Cover::Hide);
    for(int j=0;j<48;j++)
        addCyl(panel,cap(j/48.f,.095f)+n*.0008f,cap((j+.72f)/48,.095f)+n*.0008f,.00125f,saddle,6);
    // Scooped pull handle and paired window switches on the raised end.
    auto handle=[&](float u,float v){
        float a=v*TWO_PI;
        float h=.415f+.102f*u+.165f*smooth((u-.70f)/.30f);
        return point(.082f+.621f*u,h,.065f+.010f*std::sin(u*PI))
              +oval(n*(.065f-.029f*u),Y*(.035f+.009f*u),a,.74f);
    };
    for(int i=0;i<4;i++){
        float a=HALF_PI*(i+.5f);
        patch(panel,34,7,n*std::cos(a)+Y*std::sin(a),saddle,[&](float u,float v){
            return handle(u,(i+v)*.25f);
        });
    }
    Vec3 latch=point(.687f,.750f,.062f);
    pad(panel,latch,{.018f,.034f,.088f},.017f,coal);
    pad(panel,latch+n*.015f,{.008f,.023f,.073f},.007f,ink);
    addCyl(panel,latch+n*.027f-Z*.054f,latch+n*.028f+Z*.051f+Y*.010f,.0093f,steel,22);
    pad(panel,latch+Z*.061f+n*.026f,{.007f,.011f,.009f},.005f,rubber);
    Vec3 p=handle(.624f,.25f);
    pad(panel,p,{.041f,.006f,.061f},.005f,coal,Quat::rotX(-.10f));
    for(float i:{-1.f,1.f}){
        pad(panel,p+X*(i*.017f)+Y*.006f,{.012f,.009f,.030f},.005f,rubber,Quat::rotX(-.125f));
        addBox(panel,p+X*(i*.017f)+Y*.015f+Z*.009f,{.007f,.0007f,.0016f},flat,steel);
    }
    start=panel.verts.size();
    Vec3 o=point(.808f,.338f,.055f);
    addCyl(panel,o-n*.071f,o,.102f,saddle,48);
    disc(panel,o,n,.102f,dash,48);
    sweepArc(o,n,Y,Z,.094f,0,TWO_PI,48,.008f,.008f,coal,panel);
    sweepArc(o+n*.006f,n,Y,Z,.089f,0,TWO_PI,48,.0022f,.002f,steel,panel);
    for(int j=-15;j<=15;j++){
        float h=j*.0055f;
        addBox(panel,o+Y*h+n*.003f,{.002f,.0015f,std::sqrt(.086f*.086f-h*h)},flat,ink);
    }
    cover(panel,start,Cover::Polymer);
}
} // namespace kairo

void Design::kairoCabin() {
    namespace f=kairo;
    auto& c=m.cabin;
    // The FD donor contains two scraps of its low-poly dash in the
    // shell and the door meshes. Isolate the sloped faces by their
    // short fore/aft span and inner edge, away from the windscreen.
    for(auto* skin:{&m.shell,&m.panel[PanelDoorL],&m.panel[PanelDoorR]}) {
        size_t write=0;
        for(size_t i=0;i<skin->idx.size();i+=3) {
            bool within=true,inboard=false;
            for(int j=0;j<3;j++){
                Vec3 p=skin->verts[skin->idx[i+j]].pos;
                float x=std::fabs(p.x);
                within&=p.z>=.194f && p.z<=.234f && p.y>g+.627f && p.y<g+.957f &&
                        x>=.489f && x<.780f;
                inboard|=x<.623f;
            }
            if(!(within && inboard))for(int j=0;j<3;j++)skin->idx[write++]=skin->idx[i+j];
        }
        skin->idx.resize(write);
    }
    size_t start=c.verts.size();
    surround(true);
    for(size_t i=start;i<c.verts.size();i++)c.verts[i].col=f::coal;
    f::dashboard(m,g);
    f::cluster(m,g);
    f::steering(m.steering);
    f::console(m,g);
    f::tunnel(m,g);
    Vec3 axis=rotate(cab.wheelRot,Z);
    addCyl(c,cab.wheelHub,cab.wheelHub-axis*.389f,.037f,f::coal,32);
    Vec3 joint=cab.wheelHub-axis*.094f;
    addCyl(c,joint,joint-axis*.089f,.047f,f::dash,32);
    disc(c,joint,axis,.047f,f::coal,32);
    for(float sgn:{-1.f,1.f}){
        Vec3 stalk=joint+Vec3(sgn*.198f,.014f,.031f);
        addCyl(c,joint,stalk,.0068f,f::coal,14);
        addCyl(c,stalk-X*(sgn*.034f),stalk+X*(sgn*.031f),.014f,rubber,24);
        disc(c,stalk+X*(sgn*.031f),X*sgn,.014f,f::coal,22);
        for(int j=0;j<3;j++)sweepArc(stalk+X*(sgn*.008f*j),X,Y,Z,.014f,0,TWO_PI,22,.001f,.001f,f::coal,c);
        f::touringSeat(c,{sgn*.360f,cab.hip.y,cab.hip.z});
        f::door(m.panel[sgn<0?PanelDoorL:PanelDoorR],sgn,g);
        // Windshield edge and window belt are lower than the common
        // coupe shell, so the pillar tapers to the top of the door trim.
        auto pillar=[&](float u,float v){
            return Vec3(sgn*(.488f+.169f*u+.059f*v+.016f*std::sin(PI*u)),g+1.242f-.461f*u,
                        -.093f+.534f*u-v*(.091f+.090f*u)-.030f*std::sin(PI*v));
        };
        patch(c,24,10,-Z-X*sgn,f::dash,pillar);
        patch(c,24,3,-Z,f::ink,[&](float u,float v){
            return pillar(u,1)+Vec3(sgn*.026f*v,0,-.023f*v);
        });
        patch(c,12,9,-Z,f::coal,[&](float u,float v){
            return Vec3(sgn*(.583f+.121f*u),g+.682f+v*(.206f+.019f*u),.388f-.090f*u);
        });
        patch(c,18,8,-Y,f::coal,[&](float u,float v){
            return Vec3(sgn*(.458f+.106f*v),g+1.276f-.088f*v,-1.030f+1.016f*u);
        });
        patch(c,12,10,-X*sgn,f::dash,[&](float u,float v){
            return Vec3(sgn*(.542f+.142f*u-.103f*v),g+.802f+.427f*v,-1.293f+.582f*u-.077f*v);
        });
        patch(c,20,9,-X*sgn,f::saddle,[&](float u,float v){
            return Vec3(sgn*(.434f+.284f*u-.043f*v),g+.181f+.672f*v,-1.245f+.558f*u);
        });
        patch(c,18,6,Y,f::saddle,[&](float u,float v){
            return Vec3(sgn*(.567f+.182f*v),g+.183f+.069f*v,-1.056f+1.537f*u);
        });
        patch(c,12,8,-X*sgn,f::coal,[&](float u,float v){
            return Vec3(sgn*(.669f+.049f*u),g+.181f+.656f*v,.231f+.474f*u);
        });
        patch(c,12,6,-X*sgn,f::dash,[&](float u,float v){
            return Vec3(sgn*(.650f+.046f*u),g+.744f+.110f*v,.149f+.349f*u);
        });
        patch(c,12,5,Y,f::coal,[&](float u,float v){
            return Vec3(sgn*(.633f+.083f*v),g+.833f+.011f*v,.171f+.328f*u);
        });
        start=c.verts.size();
        pad(c,{sgn*.389f,g+.190f,.137f},{.247f,.006f,.329f},.005f,f::saddle);
        pad(c,{sgn*.397f,g+.199f,.168f},{.209f,.004f,.281f},.003f,f::dash);
        for(int j=-7;j<=7;j++)addBox(c,{sgn*.397f+.020f*j,g+.204f,.228f},{.004f,.0012f,.116f},flat,shadow);
        cover(c,start,Cover::Cloth);
    }
    patch(c,18,8,Y,f::saddle,[&](float u,float v){return Vec3(.724f*(2*u-1),g+.182f,-1.29f+1.943f*v);});
    patch(c,14,4,-Z,f::coal,[&](float u,float v){return Vec3(.716f*(2*u-1),g+.179f+.515f*v,.535f);});
    pad(c,{0,g+.461f,-1.024f},{.582f,.287f,.124f},.078f,f::dash);
    pad(c,{0,g+.770f,-1.245f},{.601f,.037f,.423f},.030f,f::coal);
    Vec3 mirror(0,g+1.114f,.168f);
    addCyl(c,mirror+Vec3(0,.023f,.004f),mirror+Vec3(0,.079f,-.099f),.007f,f::coal,16);
    pad(c,mirror,{.112f,.035f,.017f},.014f,f::coal);
    pad(m.shell,mirror-Z*.017f,{.106f,.028f,.003f},.002f,{.39f,.52f,.63f});
    // Drilled pedals. The foot anchors and camera still follow Locators.h.
    for(int i=0;i<3;i++){
        bool gas=i==2;
        Vec3 p=(gas?cab.pedalGas:cab.pedalBrake+X*(i?.062f:-.058f))+Vec3(0,.064f,.058f);
        Quat q=Quat::rotX(.307f);
        addCyl(c,p+Z*.013f,p+Vec3(0,.218f,.048f),.009f,f::coal);
        pad(c,p,{gas?.027f:.041f,gas?.064f:.045f,.008f},.006f,f::steel,q);
        for(int j=-2;j<=2;j++)for(int k=-1;k<=1;k++)
            disc(c,p+rotate(q,Vec3(.016f*k,(gas?.023f:.016f)*j,-.0085f)),rotate(q,-Z),.005f,f::ink,12);
    }
}
