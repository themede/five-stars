// Meridian's steering plate, grips, seat, shell and tunnel come from the
// GTR asset. Fit the instruments in chassis space and switches in hub space.
void Design::meridianInstruments() {
    const Vec3 carbonWeave(.032f,.036f,.042f),papaya(.98f,.245f,.012f);
    const Vec3 ice(.19f,.75f,1),white(.92f,.96f,1),blue(.018f,.14f,.65f);
    const Vec3 green(.02f,.59f,.12f),black(.006f,.007f,.009f),brass(.73f,.44f,.13f);
    const Quat tilt=Quat::rotX(CarBody::kMeridianRake);
    const Vec3 up=rotate(tilt,Y),out=rotate(tilt,-Z);
    const Vec3 center(cab.wheelHub.x,g+.782f,.657f);
    auto face=[&](float x,float y,float depth=.002f){ return center+X*x+up*y+out*depth; };
    auto& b=m.glow;
    auto line=[&](Vec3 p,Vec3 q,float width,Vec3 col) {
        Vec3 normal=normalizeSafe(cross(q-p,out),X)*width;
        patch(b,1,1,out,col,[&](float u,float v){return lerp(p,q,u)+normal*(v-.5f);});
    };
    // A shallow crescent display with a short moving cursor on the arc.
    pad(m.cabin,face(0,0,-.048f),{.158f,.077f,.046f},.023f,carbonWeave,tilt);
    pad(m.cabin,face(0,0,-.005f),{.149f,.066f,.006f},.005f,black,tilt);
    patch(b,2,14,out,{.004f,.009f,.014f},[&](float u,float v){
        float f=2*v-1;
        return face((2*u-1)*(.144f-.017f*sq(f*f)),.061f*f);
    });
    m.dial[1]=face(0,0,.008f);
    m.dial[0]=face(0,-.006f,.008f);
    m.readout=face(.062f,-.009f,.008f);
    const float sweep=CarBody::kMeridianSweep;
    const Vec3 pivot=face(0,-.085f,.004f);
    for(int i=0;i<60;i++) {
        const float a=sweep*(i/30.f-1),step=sweep/30;
        const Vec3 color=i>=54?red:i>=46?papaya:Vec3(.14f,.29f,.39f);
        patch(b,2,1,out,color,[&](float u,float v){
            float t=a+u*step*.84f;
            return pivot+(X*std::sin(t)+up*std::cos(t))*(.135f+.006f*v);
        });
        if(i%6==0) {
            Vec3 ray=X*std::sin(a)+up*std::cos(a);
            line(pivot+ray*.130f,pivot+ray*.134f,.0016f,white);
        }
    }
    addBox(m.needle,{0,.135f,0},{.0025f,.009f,.00045f},flat,papaya);
    addBox(m.needle,{0,.136f,-.0006f},{.001f,.007f,.0004f},flat,white);
    for(float side:{-1.f,1.f}) {
        line(face(side*.027f,.018f,.004f),face(side*.027f,-.032f,.004f),.0015f,papaya);
        line(face(side*.028f,-.032f,.004f),face(side*.104f,-.032f,.004f),.001f,ice);
    }
    lcdLegend(b,face(-.011f,.026f,.004f),tilt,"RPM",1.9f,white);
    lcdLegend(b,face(.049f,-.025f,.004f),tilt,"KM/H",1.74f,white);
    lcdLegend(b,face(-.078f,.006f,.004f),tilt,"BAR",1.9f,ice);
    line(face(-.088f,-.008f,.004f),face(-.039f,-.008f,.004f),.004f,shadow);
    for(int i=0;i<9;i++){
        float x=-.088f+i*.0061f;
        line(face(x,-.004f,.004f),face(x,-.001f,.004f),.0008f,white);
    }
    // The plate faces +Z in wheel coordinates, with +X on the driver's left.
    Mesh& w=m.steering;
    const Quat front=Quat::rotY(PI);
    auto key=[&](float x,float y,float r,Vec3 color) {
        Vec3 p(-x,y,.010f);
        addCyl(w,p-Z*.015f,p,r+.003f,black,24);
        addCyl(w,p,p+Z*.0015f,r+.001f,graphite,24);
        disc(w,p+Z*.0015f,Z,r+.001f,graphite,24);
        addCyl(w,p+Z*.0015f,p+Z*.005f,r,color,24);
        disc(w,p+Z*.0052f,Z,r,color,24);
    };
    auto legend=[&](float x,float y,const char* text,float mm) {
        lcdLegend(w,{-x,y,.007f},front,text,mm,white);
    };
    // Raised rotary switches with contrasting pointers and engraved scales.
    auto selector=[&](float x,float y,float angle,Vec3 col) {
        Vec3 p(-x,y,.010f);
        addCyl(w,p-Z*.017f,p,.0255f,black,32);
        sweepArc(p,Z,X,Y,.023f,0,TWO_PI,36,.0013f,.0013f,col,w);
        for(int i=-5;i<=5;i++){
            Quat q=Quat::rotZ(i*.46f);
            addBox(w,p+Z*.001f+rotate(q,Y*.0197f),{.0007f,.0019f,.0006f},q,white);
        }
        addCyl(w,p,p+Z*.013f,.016f,graphite,24);
        disc(w,p+Z*.0132f,Z,.016f,ink,24);
        Quat q=Quat::rotZ(angle);
        pad(w,p+Z*.017f,{.0048f,.015f,.004f},.002f,col,q);
        addBox(w,p+Z*.0213f+rotate(q,Y*.008f),{.001f,.006f,.0004f},q,white);
    };
    for(float side:{-1.f,1.f}) {
        pad(w,{side*.114f,.004f,-.058f},{.023f,.074f,.004f},.003f,carbonWeave,Quat::rotZ(side*.12f));
        addCyl(w,{0,0,-.07f},{side*.113f,0,-.060f},.007f,graphite);
        for(float y:{-.027f,.059f}) {
            Vec3 screw(side*.073f,y,.008f);
            addCyl(w,screw-Z*.014f,screw,.0036f,aluminium,12);
            disc(w,screw+Z*.0002f,Z,.002f,ink,6);
        }
    }
    addCyl(w,-Z*.094f,-Z*.024f,.048f,shadow,32);
    addCyl(w,-Z*.068f,-Z*.055f,.051f,brass,32);
    addCyl(m.cabin,cab.wheelHub+Vec3(0,-.032f,.065f),face(0,-.167f,-.09f),.057f,shadow,24);
    pad(w,{0,.097f,.004f},{.070f,.009f,.008f},.005f,black);
    for(int i=0;i<CarBody::kMeridianLeds;i++)
        addBox(w,CarBody::meridianLed(i),{.0038f,.002f,.00055f},flat,i<5?Vec3(.016f,.115f,.041f):i<9?Vec3(.24f,.094f,.005f):Vec3(.16f,.012f,.009f));
    selector(-.036f,.038f,-.48f,ice);
    selector(.036f,.038f,.87f,papaya);
    key(-.087f,.028f,.011f,red); key(.087f,.028f,.011f,green);
    key(-.087f,.000f,.008f,blue); key(.087f,.000f,.008f,papaya);
    key(-.026f,-.015f,.008f,white); key(.026f,-.015f,.008f,blue);
    key(-.066f,-.060f,.012f,papaya); key(.066f,-.060f,.0165f,red);
    legend(-.097f,.046f,"DRS",1.85f); legend(.073f,.046f,"IPAS",1.8f);
    legend(-.078f,-.037f,"PIT",1.7f); legend(.045f,-.035f,"START",1.7f);
    pad(w,{0,-.059f,.000f},{.041f,.014f,.006f},.004f,black);
    legend(-.032f,-.064f,"MERIDIAN",2.05f);
    addBox(w,{0,-.070f,.0066f},{.031f,.0008f,.0003f},flat,papaya);

    // Two centre outlets, one by the driver. The rings sit just inside
    // the octagonal recesses of the original instrument panel.
    auto outlet=[&](float x,float y,float z) {
        Vec3 p(x,g+y,z);
        addCyl(m.cabin,p+Z*.033f,p,.036f,carbonWeave,36);
        disc(m.cabin,p-Z*.0004f,-Z,.031f,black,36);
        sweepArc(p-Z*.001f,-Z,Y,X,.033f,0,TWO_PI,40,.003f,.003f,graphite,m.metal);
        sweepArc(p-Z*.003f,-Z,Y,X,.0295f,0,TWO_PI,40,.001f,.0009f,aluminium,m.metal);
        for(int i=0;i<9;i++) {
            const float a=TWO_PI*i/9;
            auto spoke=[&](float t){return X*std::sin(t)+Y*std::cos(t);};
            patch(m.cabin,6,2,-Z,graphite,[&](float u,float v) {
                return p+spoke(a+.48f*u+.15f*v)*(.008f+.021f*u)-Z*(.001f+.003f*v);
            });
        }
        addCyl(m.cabin,p,p-Z*.006f,.010f,graphite,20);
        pad(m.metal,p-Z*.007f,{.007f,.0016f,.001f},.0007f,aluminium);
    };
    outlet(-.049f,.648f,.679f);
    outlet(.058f,.648f,.679f);
    outlet(-.580f,.659f,.781f);
    // Slim, tilted switch console. Red emergency cut-off and extinguisher
    // controls are mechanically separate from the smaller selector bank.
    const Quat slant=Quat::rotX(CarBody::kMeridianConsoleTilt);
    const Vec3 controlNormal=rotate(slant,-Z);
    auto console=[&](float x,float y,float z=0.f) {
        return CarBody::meridianConsole(g)+rotate(slant,Vec3(x,y,-z));
    };
    pad(m.cabin,console(0,0,-.059f),{.080f,.159f,.055f},.018f,carbonWeave,slant);
    pad(m.cabin,console(0,0),{.069f,.141f,.008f},.007f,shadow,slant);
    auto control=[&](float x,float y,float r,Vec3 col) {
        Vec3 p=console(x,y,.008f);
        addCyl(m.cabin,p,p+controlNormal*.005f,r+.0035f,black,22);
        addCyl(m.cabin,p+controlNormal*.005f,p+controlNormal*.012f,r,col,22);
        disc(m.cabin,p+controlNormal*.012f,controlNormal,r,col,22);
        sweepArc(p+controlNormal*.006f,controlNormal,X,up,r+.001f,0,TWO_PI,24,.001f,.0015f,graphite,m.metal);
    };
    control(-.030f,.108f,.015f,red);
    control(.030f,.108f,.015f,amber);
    lcdLegend(b,console(-.046f,.076f,.009f),slant,"STOP",2,white);
    lcdLegend(b,console(.014f,.076f,.009f),slant,"FIRE",2,white);
    pad(m.cabin,console(0,.019f,.009f),{.060f,.045f,.004f},.003f,black,slant);
    patch(b,1,1,controlNormal,{.006f,.018f,.029f},[&](float u,float v) {
        return console((u-.5f)*.109f,.018f+.041f*v,.014f);
    });
    patch(b,1,1,controlNormal,graphite,[&](float u,float v) {
        return console((u-.5f)*.1f,.020f+.004f*v,.015f);
    });
    lcdLegend(b,console(-.048f,.035f,.016f),slant,"RPM",2.4f,ice);
    for(int col=0;col<3;col++) {
        const float x=(col-1)*.036f,y=-.004f;
        pad(m.cabin,console(x,y,.015f),{.015f,.015f,.004f},.003f,rubber,slant);
        addBox(b,console(x,y+.010f,.0192f),{.0075f,.0008f,.0002f},slant,papaya);
        const char* names[]={"MAP","PIT","DRS"};
        lcdLegend(b,console(x-.010f,y-.006f,.0194f),slant,names[col],1.8f,white);
    }
    for(float side:{-1.f,1.f}){
        float x=.030f*side;
        control(x,-.069f,.019f,graphite);
        sweepArc(console(x,-.069f,.020f),controlNormal,X,up,.017f,0,TWO_PI,28,.0012f,.0013f,aluminium,m.metal);
        addBox(m.cabin,console(x,-.069f,.024f),{.004f,.016f,.005f},slant*Quat::rotZ(.4f*side),black);
        for(float y:{-.125f,.128f}) {
            Vec3 p=console(.059f*side,y,.009f);
            disc(m.metal,p,controlNormal,.003f,aluminium,8);
            disc(m.cabin,p+controlNormal*.0004f,controlNormal,.0017f,ink,6);
        }
    }
    lcdLegend(b,console(-.049f,-.116f,.009f),slant,"BRAKE",1.85f,white);
    lcdLegend(b,console(.012f,-.116f,.009f),slant,"AERO",1.85f,white);

    // The broad A pillars connect the canopy frame to the two high sills.
    // Interpolate the varying depth of the wraparound screen at each side.
    for(float sign:{-1.f,1.f}) {
        const Vec3 inward=-X*sign;
        auto pillar=[&](float u,float v) {
            Vec3 a(.705f-.171f*v,.773f+.372f*v,.968f-.641f*v);
            Vec3 d(.635f-.165f*v,.747f+.411f*v,1.198f-.705f*v);
            Vec3 p=lerp(a,d,u);
            p.x=sign*(p.x-.009f*std::sin(PI*u)+.014f*std::sin(PI*v));
            p.y+=g;
            return p;
        };
        patch(m.cabin,10,24,inward-Z,carbonWeave,pillar);
        patch(m.cabin,10,3,-Y,ink,[&](float u,float v){
            return lerp(pillar(u,1),Vec3((.405f-.025f*u)*sign,g+1.169f,.50f+.07f*u),v);
        });
        // Close the rear quarter and sill. The back of the short racing
        // door is only a thin external skin below the sliding window.
        patch(m.cabin,14,9,inward,carbonWeave,[&](float u,float v) {
            return Vec3(sign*(.682f+.041f*u-.035f*v),g+.124f+v*.622f,-.476f+.613f*u);
        });
        patch(m.cabin,14,6,inward,rubber,[&](float u,float v) {
            return Vec3(sign*(.686f+.024f*u-.012f*v),g+.106f+v*.214f,-.471f+1.493f*u);
        });
        patch(m.cabin,15,8,Y,ink,[&](float u,float v) {
            return Vec3(sign*(.451f+.288f*v),g+.138f+.025f*sq(v),-.444f+1.509f*u);
        });
        patch(m.cabin,12,8,inward,carbonWeave,[&](float u,float v) {
            return Vec3(sign*(.643f+.058f*u-.183f*v),g+.694f+v*.455f,
                        -.487f+(.501f-.155f*v)*u);
        });
        patch(m.cabin,20,8,inward-Y,shadow,[&](float u,float v) {
            return Vec3(sign*(.449f+.096f*v),g+1.174f-.09f*sq(v),-.446f+.881f*u);
        });
        patch(m.cabin,16,7,inward-Z,shadow,[&](float u,float v){
            float x=.578f+.15f*v;
            return Vec3(sign*x,g+.39f+.376f*u,.705f+.33f*v-.042f*std::sin(PI*u));
        });
        patch(m.cabin,12,7,Y,shadow,[&](float u,float v) {
            return lerp(Vec3(sign*(.564f+.149f*u),g+.732f,.786f),pillar(1-u,0),v);
        });
        patch(m.cabin,16,6,inward,carbonWeave,[&](float u,float v){
            return Vec3(sign*(.72f+.017f*v),g+.215f+.547f*v,.544f+.574f*u);
        });
        // The end of the footbox sits behind the front suspension.
        patch(m.cabin,12,7,-Z,shadow,[&](float u,float v) {
            return Vec3(sign*(.44f+.31f*u),g+.134f+.57f*v,1.071f);
        });
        auto& door=m.panel[sign<0?PanelDoorL:PanelDoorR];
        addCyl(door,{sign*.665f,g+.719f,-.249f},{sign*.710f,g+.75f,.972f},.016f,graphite,12);
        addCyl(door,{sign*.661f,g+.692f,-.245f},{sign*.702f,g+.725f,.879f},.003f,papaya,9);
        addCyl(door,{sign*.71f,g+.676f,.31f},{sign*.665f,g+.604f,.259f},.011f,papaya,10);
        addCyl(door,{sign*.665f,g+.604f,.259f},{sign*.704f,g+.668f,.173f},.011f,papaya,10);
    }
    // A narrow woven spar follows the taper of the passenger fascia.
    auto spar=[&](float u,float v) {
        return Vec3(.128f+.535f*u,g+.571f+.048f*v+.045f*u,
                    .673f+.219f*u-.019f*u*u-.021f*v+.014f*std::sin(PI*u));
    };
    patch(m.cabin,24,4,-Z,carbonWeave,spar);
    patch(m.cabin,24,1,Y,shadow,[&](float u,float v){return spar(u,1)+Z*(.1f*v);});
    patch(m.cabin,24,1,-Y,ink,[&](float u,float v){return spar(u,0)+Z*(.12f*v);});
    patch(m.cabin,24,1,-Z,papaya,[&](float u,float v){return spar(u,.1f+.055f*v)-Z*.001f;});
    for(float t:{.05f,.93f})disc(m.metal,spar(t,.62f)-Z*.002f,-Z,.0045f,graphite,8);
    // Retaining bands on the transverse fire bottle, a pressure gauge,
    // hose and safety pull. The footwell deliberately remains unoccupied.
    const Vec3 tank(.412f,g+.202f,.804f);
    for(float sign:{-1.f,1.f}) {
        Vec3 p=tank+X*(.129f*sign);
        sweepArc(p,X,Y,Z,.093f,0,TWO_PI,40,.011f,.0028f,graphite,m.metal);
        pad(m.metal,p-Z*.092f,{.015f,.016f,.004f},.003f,aluminium);
        disc(m.cabin,p-Z*.0965f,-Z,.005f,shadow,6);
    }
    addCyl(m.metal,tank-X*.203f,tank-X*.284f,.019f,brass,16);
    Vec3 valve=tank-X*.232f;
    addCyl(m.metal,valve,valve+Y*.057f,.012f,aluminium);
    disc(m.cabin,valve+Y*.057f-Z*.016f,-Z,.023f,ink,24);
    disc(m.cabin,valve+Y*.057f-Z*.017f,-Z,.019f,white,24);
    addBox(m.cabin,valve+Y*.06f-Z*.018f,{.0015f,.012f,.0007f},Quat::rotZ(-.74f),red);
    addCyl(m.cabin,valve-X*.044f,{.123f,g+.297f,.793f},.009f,rubber,10);
    addCyl(m.cabin,{.123f,g+.297f,.793f},{.170f,g+.369f,.876f},.009f,rubber,10);
    // Pedal faces in the same frame as the driver's IK targets.
    for(int i=0;i<2;i++){
        Vec3 p=i?cab.pedalGas:cab.pedalBrake;
        p.y+=.048f;
        addCyl(m.cabin,p,p+Vec3(0,.172f,.102f),.012f,shadow);
        pad(m.metal,p,{i?.028f:.044f,.057f,.005f},.004f,graphite,tilt);
        for(int j=-2;j<=2;j++)addBox(m.cabin,p+up*(j*.019f)+out*.006f,{i?.022f:.037f,.004f,.002f},tilt,rubber);
    }
}
