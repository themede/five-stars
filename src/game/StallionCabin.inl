// Stallion, model year 2019. The moving rim, seat shells, dash, air
// registers, transmission tunnel and door panels come from c3be29.
// All driver displays and controls below use metres in vehicle space.
namespace stallion {
namespace scale=CarBody::stallion;
using dialPrint::dialNumber;
using dialPrint::stroke;
const Vec3 metal(.47f,.51f,.57f),piano(.009f,.012f,.016f),charcoal(.038f,.039f,.043f);
const Vec3 white(.86f,.94f,1.f),tick(.69f,.79f,.89f),scarlet(.996f,.025f,.013f);
const Vec3 black(.003f,.005f,.008f),ice(.16f,.61f,1.f),wine(.49f,.010f,.007f);

void gauges(CarBody::CityModel& m,Vec3 center) {
    Mesh& b=m.glow;
    Mesh& c=m.cabin;
    const Quat q=Quat::rotX(scale::rake);
    const Vec3 up=rotate(q,Y),out=rotate(q,-Z);
    auto p=[&](float x,float y,float z=0.f){return center+X*x+up*y+out*z;};
    // Double brow with a shallow saddle over the trip computer.
    auto arch=[&](float u,float v) {
        float t=2*u-1;
        return p(.183f*t,.078f+.018f*sq(std::sin(PI*t))-.097f*sq(sq(sq(t)))-.007f*v,
                 .051f-.163f*v-.022f*sq(t));
    };
    patch(c,60,8,Y,charcoal,arch);
    patch(c,60,5,out,shadow,[&](float u,float v){
        return arch(u,0)+out*(.004f*std::sin(PI*v))-up*(.012f*v);
    });
    patch(c,60,4,-Y,piano,[&](float u,float v){return arch(u,v)-up*.012f;});
    patch(c,60,6,out,piano,[&](float u,float v){
        return lerp(arch(u,.52f)-up*.012f,p(.183f*(2*u-1),-.094f,-.042f),v);
    });
    for(float sign:{-1.f,1.f})pad(c,p(sign*.173f,-.059f,-.012f),{.011f,.043f,.052f},.010f,shadow,q);
    pad(c,p(0,0,-.014f),{.036f,.058f,.011f},.008f,piano,q);
    pad(b,p(0,0,-.002f),{.031f,.051f,.001f},.0008f,{.004f,.011f,.024f},q);
    m.readout=p(0,.020f);
    lcdLegend(b,p(-.009f,.0045f),q,"KM/H",1.17f,white);
    stroke(b,out,p(-.024f,.035f),p(.024f,.035f),.0011f,ice);
    stroke(b,out,p(-.024f,-.031f),p(.024f,-.031f),.0011f,ice);
    for(int i=0;i<2;++i) {
        Vec3 hub=p(i?.088f:-.088f,0);
        m.dial[i?0:1]=hub; // Tach on the left, ground speed on the right.
        auto dir=[&](float a){return X*std::sin(a)+up*std::cos(a);};
        addCyl(c,hub-out*.064f,hub-out*.006f,.063f,shadow,52);
        disc(b,hub-out*.0045f,out,.058f,black,64);
        sweepArc(hub-out*.004f,out,up,X,.0605f,0,TWO_PI,72,.0055f,.0035f,metal,m.metal);
        sweepArc(hub-out*.002f,out,up,X,.0575f,0,TWO_PI,64,.0025f,.0017f,graphite,c);
        Vec3 face=hub-out*.0034f;
        const float limit=carSpec(CarKind::Stallion).engine.redlineRpm/scale::rpmMax;
        for(int j=0;j<=40;++j) {
            float t=j/40.f;
            Vec3 d=dir(scale::sweep*(2*t-1));
            Vec3 col=!i&&t>=limit?scarlet:j%5?tick:white;
            stroke(b,out,face+d*.055f,face+d*(j%5?.050f:.046f),j%5?.0009f:.0022f,col);
            if(!(j%5))dialNumber(b,q,face+d*.037f,j/5*(i?20:1),i?.188f:.221f,white);
        }
        if(!i)sweepArc(face,out,up,X,.054f,(2*limit-1)*scale::sweep,scale::sweep,24,.0005f,.0013f,scarlet,b);
        lcdLegend(b,face-X*.008f+up*.015f,q,i?"MPH":"RPM",1.43f,tick);
        if(i)lcdLegend(b,face-X*.017f-up*.016f,q,"GROUND SPEED",.766f,tick);
        else for(int j=0;j<3;++j)
            stroke(b,out,face+X*(j*.005f-.008f)-up*.018f,face+X*(j*.005f-.004f)-up*.011f,.003f,scarlet);
        disc(c,hub+out*.001f,out,.0075f,metal,32);
        disc(c,hub+out*.0014f,out,.0058f,piano,32);
    }
    patch(m.needle,1,2,-Z,Vec3(1),[](float u,float v){
        return Vec3((u*2-1)*lerpf(.00195f,.0008f,v),-.009f+.061f*v,0);
    });
}

void wheel(Mesh& w) {
    // The donor's spokes already turn with the contact points. Separate
    // inserts bring back the control pads and the centre horn surround.
    Vec3 hub(0,-.013f,.011f);
    addCyl(w,hub-Z*.030f,hub,.065f,charcoal,56);
    disc(w,hub,Z,.065f,charcoal,56);
    sweepArc(hub,Z,X,Y,.061f,0,TWO_PI,64,.005f,.005f,shadow,w);
    sweepArc(hub+Z*.003f,Z,X,Y,.032f,0,TWO_PI,48,.002f,.0018f,metal,w);
    disc(w,hub+Z*.003f,Z,.031f,piano,44);
    // Three enamel slashes on the horn pad, shared with the face of the tach.
    for(int j=0;j<3;j++) {
        float x=.012f*(j-1);
        stroke(w,Z,hub+Vec3(x+.006f,-.015f,.004f),hub+Vec3(x-.006f,.015f,.004f),
               .0085f,j==0?Vec3(.05f,.27f,.65f):j==1?silver:wine);
    }
    for(float sign:{-1.f,1.f}) {
        Vec3 key(.100f*sign,-.012f,.001f);
        pad(w,key-Z*.011f,{.031f,.017f,.013f},.007f,piano);
        disc(w,key+Z*.003f,Z,.0127f,graphite,24);
        disc(w,key+Z*.0036f,Z,.0099f,piano,24);
        for(int j=0;j<4;j++){
            float a=HALF_PI*j;
            addBox(w,key+Vec3(.008f*std::sin(a),.008f*std::cos(a),.0042f),
                   {.0018f,.00055f,.0003f},Quat::rotZ(-a),silver);
        }
        for(float s:{-1.f,1.f}) {
            Vec3 k=key+X*(sign*.0215f)+Y*(.006f*s);
            pad(w,k,{.006f,.005f,.004f},.002f,shadow);
            addBox(w,k+Z*.004f,{.003f,.0006f,.0004f},flat,silver);
        }
        Vec3 lower(sign*.086f,-.046f,.002f);
        pad(w,lower-Z*.008f,{.026f,.012f,.011f},.006f,piano,Quat::rotZ(.20f*sign));
        for(int i=-1;i<=1;i++){
            addBox(w,lower+Vec3(.014f*i,.003f*i*sign,.0034f),{.003f,.001f,.0004f},flat,metal);
        }
        pad(w,{sign*.116f,.017f,-.048f},{.014f,.053f,.005f},.004f,metal,Quat::rotZ(.24f*sign));
        addBox(w,{sign*.097f,.003f,-.044f},{.025f,.011f,.006f},flat,graphite);
    }
}

void centerStack(CarBody::CityModel& m,float g) {
    Mesh& b=m.glow;
    Mesh& c=m.cabin;
    const Quat aq=Quat::rotX(scale::auxRake);
    const Vec3 normal=rotate(aq,-Z),ay=rotate(aq,Y);
    for(int i=0;i<2;i++){
        Vec3 p=scale::aux(g,i);
        disc(b,p-normal*.002f,normal,.0234f,black,40);
        sweepArc(p,normal,X,ay,.0245f,0,TWO_PI,42,.0026f,.0018f,metal,m.metal);
        for(int j=-5;j<=5;j++){
            Vec3 d=ay*std::cos(j*.209f)+X*std::sin(j*.209f);
            stroke(b,normal,p+d*.021f-normal*.001f,p+d*(j%5?.018f:.015f)-normal*.001f,
                   .0011f,j==5?scarlet:white);
        }
        lcdLegend(b,p-X*.006f-ay*.009f,aq,i?"HP":"TEMP",.918f,tick);
        disc(c,p+normal*.001f,normal,.0033f,metal);
        // The two larger air registers straddle the auxiliary gauges.
        Vec3 v((i?1:-1)*.122f,g+.801f,.372f);
        disc(c,v,normal,.034f,piano,42);
        sweepArc(v,normal,X,ay,.0358f,0,TWO_PI,48,.0031f,.0028f,metal,m.metal);
        for(int k=-1;k<=1;k++)
            pad(c,v+ay*(.013f*k)+normal*.004f,{k?.027f:.031f,.0026f,.0045f},.002f,graphite,aq);
        pad(c,v+normal*.009f,{.017f,.0025f,.0016f},.0014f,metal,aq);
    }
    // Recessed, landscape eight-inch display. Static separators frame
    // the live time, temperature, power and rev bar.
    Quat q=Quat::rotX(scale::screenRake);
    Vec3 screen=scale::screen(g);
    auto p=[&](float x,float y,float depth=0.f){return screen+rotate(q,Vec3(x,y,-depth));};
    Vec3 n=rotate(q,-Z);
    pad(c,p(0,0,-.019f),{.122f,.064f,.014f},.010f,metal,q);
    pad(c,p(0,0,-.012f),{.119f,.062f,.010f},.007f,piano,q);
    pad(b,p(0,0,-.0012f),{.099f,.055f,.0007f},.0006f,{.005f,.024f,.062f},q);
    auto rect=[&](float x,float y,float w,float h,Vec3 color) {
        addBox(b,p(x,y),{w,h,.0002f},q,color);
    };
    rect(0,.042f,.098f,.012f,{.006f,.013f,.028f});
    rect(0,-.041f,.098f,.012f,{.006f,.013f,.028f});
    rect(0,.029f,.098f,.0006f,ice);
    rect(0,-.029f,.098f,.00055f,ice);
    rect(0,.001f,.0004f,.022f,{.057f,.158f,.255f});
    lcdLegend(b,p(-.088f,.045f,.0007f),q,"STALLION",1.65f,white);
    for(float y:{.039f,.045f})disc(b,p(.065f,y,.0006f),n,.0011f,white,8);
    for(int i=0;i<2;i++){
        lcdLegend(b,p(i?.021f:-.073f,.018f,.0005f),q,i?"COOLANT":"ENGINE",1.52f,ice);
        lcdLegend(b,p(i?.071f:-.032f,-.008f,.0005f),q,i?"C":"HP",1.57f,tick);
    }
    lcdLegend(b,p(-.090f,-.039f,.0005f),q,"RPM",1.42f,tick);
    for(int i=0;i<29;i++)rect(-.064f+.0054f*i,-.041f,.0023f,.0028f,graphite);

    // Knurled volume and tune knobs, climate keys and aircraft toggles.
    auto knob=[&](Vec3 a,float r,Vec3 edge){
        addCyl(c,a+Z*.017f,a,r,piano,24);
        for(int k=0;k<24;k++){
            Vec3 d=X*std::sin(k*TWO_PI/24)+Y*std::cos(k*TWO_PI/24);
            addCyl(c,a+d*r,a+Z*.011f+d*r,.0007f,graphite,4);
        }
        disc(c,a,-Z,r,piano,30);
        sweepArc(a,-Z,X,Y,r,0,TWO_PI,32,.0016f,.0014f,metal,m.metal);
        addBox(b,a+Vec3(0,r*.68f,-.0006f),{.00085f,r*.133f,.0004f},flat,edge);
    };
    for(float s:{-1.f,1.f}){
        knob({s*.105f,g+.628f,.300f},.019f,white);
        knob({s*.078f,g+.579f,.298f},.015f,s<0?ice:scarlet);
        pad(c,{s*.131f,g+.653f,.350f},{.007f,.126f,.010f},.005f,metal,Quat::rotX(.343f));
    }
    for(int j=-3;j<=3;j++){
        Vec3 a(j*.020f,g+.617f,.329f);
        pad(c,a,{.009f,.008f,.006f},.003f,piano);
        stroke(b,-Z,a+Vec3(-.003f,0,-.0064f),a+Vec3(.003f,0,-.0064f),.0011f,white);
    }
    for(int row=0;row<2;++row)for(int j=-2;j<=2;++j) {
        Vec3 a(j*.022f,g+.586f-row*.015f,.312f-row*.004f);
        pad(c,a,{.010f,.006f,.005f},.002f,piano);
        addBox(b,a-Z*.0052f,{.003f,.00065f,.0003f},flat,j==0?ice:white);
    }
    for(int j=0;j<4;++j){
        Vec3 a(-.031f+.030f*j,g+.537f,.293f);
        pad(c,a,{.012f,.014f,.009f},.004f,piano);
        pad(c,a-Z*.010f,{.0075f,.010f,.005f},.004f,metal,Quat::rotX(-.35f));
        addBox(b,a+Vec3(0,-.009f,-.0145f),{.004f,.001f,.0004f},flat,j?white:scarlet);
    }
    Vec3 start(-.081f,g+.538f,.290f);
    disc(c,start,-Z,.017f,wine,32);
    sweepArc(start,-Z,X,Y,.017f,0,TWO_PI,38,.002f,.002f,metal,m.metal);
    lcdLegend(b,start+Vec3(-.010f,.002f,-.001f),flat,"START",1.f,white);
}

void selector(CarBody::CityModel& m,float g) {
    const Vec3 gate=scale::gate(g);
    Mesh& c=m.cabin;
    pad(c,gate-Y*.048f,{.070f,.009f,.079f},.008f,metal);
    pad(c,gate-Y*.042f,{.063f,.007f,.073f},.006f,piano);
    for(int i=0;i<5;i++) {
        float h=-.032f+.009f*i;
        sweepArc(gate+Y*h,Y,X,Z,.051f-i*.005f,0,TWO_PI,36,.006f,.006f,charcoal,c);
    }
    pad(c,gate-Y*.001f,{.028f,.008f,.036f},.007f,piano);
    // A ball on a short automatic selector. No manual H-pattern on the
    // knob: the drivetrain has separate reverse, neutral and drive ranges.
    auto& sh=m.lever;
    addCyl(sh,Y*-.038f,Y*.041f,.011f,metal,24);
    sweepArc(Y*.026f,Y,X,Z,.013f,0,TWO_PI,32,.007f,.004f,piano,sh);
    for(int i=0;i<8;i++){
        float a=(i+.5f)*PI*.25f;
        patch(sh,5,16,{std::sin(a),0,std::cos(a)},wine,[&](float u,float v){
            float t=(i+u)*PI*.25f,h=(v-.5f)*PI;
            return Vec3(.034f*std::sin(t)*std::cos(h),.062f+.034f*std::sin(h),.034f*std::cos(t)*std::cos(h));
        });
    }
    const Quat q=Quat::rotX(.99f);
    Vec3 n=rotate(q,-Z),p=Y*.062f+n*.033f;
    disc(sh,p,n,.015f,piano,28);
    sweepArc(p,n,X,rotate(q,Y),.015f,0,TWO_PI,30,.0009f,.001f,metal,sh);
    lcdLegend(sh,p+rotate(q,Vec3(-.0085f,.003f,-.001f)),q,"S/C",1.46f,silver);
}
} // namespace stallion

void Design::stallionCabin() {
    stallion::wheel(m.steering);
    stallion::gauges(m,{cab.wheelHub.x,g+.738f,.435f});
    stallion::centerStack(m,g);
    stallion::selector(m,g);
    Vec3 axis=rotate(cab.wheelRot,Z);
    addCyl(m.cabin,cab.wheelHub,cab.wheelHub-axis*.315f,.040f,shadow,32);
    // Recessed passenger plaque uses the fleet name.
    Vec3 plaque(.383f,g+.786f,.377f);
    pad(m.cabin,plaque,{.076f,.019f,.005f},.004f,stallion::metal);
    pad(m.cabin,plaque-Z*.005f,{.073f,.016f,.001f},.0008f,stallion::piano);
    lcdLegend(m.cabin,plaque+Vec3(-.054f,.003f,-.0064f),flat,"STALLION",2.28f,silver);
    for(int j=0;j<3;++j){
        Vec3 p=plaque+Vec3(.032f+j*.009f,0,-.0064f);
        dialPrint::stroke(m.cabin,-Z,p-Y*.010f,p+Vec3(.006f,.010f,0),.005f,stallion::scarlet);
    }
    // Cover the gap between the glass cowl and each pillar shoe. These
    // returns stay on the body, clear of the door's sweep.
    Mesh& c=m.cabin;
    for(float side:{-1.f,1.f}) {
        // Set the backing behind the original rim so it does not cross
        // the driver's line of sight to the outer air register.
        patch(c,14,8,-Z,stallion::charcoal,[&](float u,float v) {
            return Vec3(side*(.503f+.255f*u),g+.710f+.268f*v,.476f-.057f*u+.019f*v);
        });
        patch(c,12,6,Y,stallion::charcoal,[&](float u,float v) {
            return Vec3(side*(.512f+.242f*u),g+.974f+.011f*v,.468f+.169f*v-.038f*u);
        });
        patch(c,12,7,-X*side,shadow,[&](float u,float v) {
            return Vec3(side*(.731f+.018f*u),g+.321f+.656f*v,.244f+.288f*u);
        });
        // Slim outer vents have a single metal tab across the vanes.
        Vec3 vent(side*.625f,g+.759f,side<0?.363f:.317f);
        pad(c,vent,{.050f,.025f,.021f},.018f,stallion::metal);
        pad(c,vent-Z*.016f,{.046f,.021f,.011f},.010f,stallion::piano);
        for(int j=-1;j<=1;j++) {
            addBox(c,vent+Vec3(0,.010f*j,-.027f),{.036f,.0018f,.002f},flat,graphite);
        }
        pad(c,vent-Z*.030f,{.014f,.003f,.003f},.002f,stallion::metal);
    }
    // The passenger crash pad rolls down over the brushed fascia.
    // Sections run from its underside to the top of the glovebox brow.
    auto edge=[&](float u,float t) {
        float crown=std::sin(PI*u);
        float a=t*PI;
        float z=.366f-.063f*u*u+.034f*(1-smooth(u*7.f));
        float y=.854f-.019f*smooth(u*7.f)-.012f*smooth((u-.82f)*6);
        return Vec3(.145f+.536f*u,g+y-(.028f+.008f*crown)*std::cos(a),
                    z-.035f*std::sin(a));
    };
    patch(c,48,12,-Z,stallion::charcoal,edge);
    patch(c,48,9,Y,stallion::charcoal,[&](float u,float v) {
        auto a=edge(u,1);
        return a+Vec3(0,.027f*std::sin(v*HALF_PI),.211f*v);
    });
    patch(c,48,5,-Y,shadow,[&](float u,float v) {
        return edge(u,0)+Vec3(0,-.008f*v,.096f*v);
    });
    for(float u:{0.f,1.f})patch(c,12,3,X*(2*u-1),stallion::charcoal,[&](float t,float v) {
        auto a=edge(u,t);
        return lerp(a,Vec3(a.x,a.y,edge(u,0).z+.074f),v);
    });
    for(int j=0;j<64;j++){
        auto p=[&](float t){return edge(t,.474f)-Z*.0009f;};
        dialPrint::stroke(c,-Z,p(j/64.f),p((j+.6f)/64),.00125f,stallion::wine);
    }
    // Reflective surface follows the original mirror housing.
    Vec3 mirror(0,g+1.171f,.133f);
    pad(c,mirror+Z*.017f,{.129f,.039f,.018f},.014f,shadow);
    addCyl(c,mirror+Z*.032f,mirror+Vec3(0,.123f,-.018f),.010f,shadow,14);
    pad(m.shell,mirror-Z*.004f,{.121f,.032f,.005f},.004f,{.39f,.52f,.63f},Quat::rotX(.065f));
}
