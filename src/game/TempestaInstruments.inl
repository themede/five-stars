// Tempesta's donor includes the urethane shells, but the cluster, vents,
// switchgear and seams were printed on its original texture sheet.
void Design::tempestaInstruments() {
    Mesh& c=m.cabin;
    const Vec3 lime(.51f,.94f,.037f),thread(.31f,.58f,.022f),ice(.86f,.93f,.97f);
    const Vec3 black(.005f,.009f,.014f),alloy(.27f,.30f,.335f),slate(.053f,.065f,.079f);
    const Vec3 night(.004f,.008f,.011f),dim(.071f,.096f,.106f);
    auto line=[](Mesh& mesh,Vec3 normal,Vec3 a,Vec3 b,float width,Vec3 color) {
        Vec3 d=normalizeSafe(cross(normal,b-a),Y)*width;
        patch(mesh,1,1,normal,color,[&](float u,float v){return lerp(a,b,u)+d*(v-.5f);});
    };
    // Tapered six-sided bezels with a rolled edge and recessed face.
    auto bezel=[&](Mesh& mesh,Vec3 center,Quat rot,float w,float h,float chamfer,
                   float depth,float lip,Vec3 edge,Vec3 fill) {
        Vec3 face=rotate(rot,-Z);
        auto corner=[&](int i,float inset,float z) {
            const float x[]={-w+chamfer,w-chamfer,w,w-chamfer,-w+chamfer,-w};
            const float y[]={h,h,0,-h,-h,0};
            return center+rotate(rot,Vec3(x[i]*(1-inset/w),y[i]*(1-inset/h),-z));
        };
        for(int i=0;i<6;++i) {
            int j=(i+1)%6;
            Vec3 out=normalizeSafe(cross(corner(j,0,0)-corner(i,0,0),face),Y);
            auto band=[&](float r,float z,float s,float t,Vec3 n,Vec3 color) {
                patch(mesh,1,1,n,color,[&](float u,float v){
                    return lerp(lerp(corner(i,r,z),corner(j,r,z),u),lerp(corner(i,s,t),corner(j,s,t),u),v);
                });
            };
            band(0,-depth,0,0,out,shadow);
            band(0,0,lip*.5f,lip*.44f,face,edge);
            band(lip*.5f,lip*.44f,lip,0,face,edge*.66f);
            band(lip,0,lip*1.28f,-lip,-out,shadow);
        }
        for(int i=1;i<5;++i) {
            auto k=uint32_t(mesh.verts.size());
            for(int j:{0,i,i+1}){
                SimpleVertex v{}; v.pos=corner(j,lip*1.28f,-lip);
                v.col=fill;mesh.verts.push_back(v);
            }
            emitTri(mesh,k,k+1,k+2,face);
        }
    };

    const Quat rake=Quat::rotX(CarBody::kTempestaRake);
    const Vec3 up=rotate(rake,Y),back=rotate(rake,-Z);
    const Vec3 center(cab.wheelHub.x,g+.726f,.612f);
    auto screen=[&](float x,float y,float depth=.002f){return center+X*x+up*y+back*depth;};
    bezel(c,center,rake,.178f,.069f,.038f,.047f,.005f,slate,black);
    patch(m.glow,1,2,back,night,[&](float u,float v){
        return screen((u-.5f)*(.329f-.060f*std::fabs(2*v-1)),(v-.5f)*.124f,0);
    });
    m.dial[1]=screen(0,0,.006f);
    m.dial[0]=screen(-.094f,.002f,.006f);
    m.readout=screen(0,.002f,.006f);
    const float sweep=CarBody::kTempestaSweep;
    const float limit=carSpec(kind).engine.redlineRpm/CarBody::kTempestaMaxRpm;
    sweepArc(screen(0,0),back,up,X,.058f,-sweep,sweep,72,.00045f,.004f,dim,m.glow);
    sweepArc(screen(0,0,.003f),back,up,X,.061f,-sweep,sweep*(2*limit-1),60,.0004f,.0012f,lime,m.glow);
    sweepArc(screen(0,0,.003f),back,up,X,.058f,sweep*(2*limit-1),sweep,18,.0004f,.004f,red,m.glow);
    for(int i=0;i<=45;++i) {
        float a=(2.f*i/45-1)*sweep;
        Vec3 ray=X*std::sin(a)+up*std::cos(a),p=screen(0,0,.004f);
        bool major=i%5==0;
        line(m.glow,back,p+ray*(major?.049f:.055f),p+ray*.060f,major?.002f:.0008f,ice);
        if(!major) continue;
        Mesh digit;
        CarBody::buildDashGlyph(i/5,digit);
        uint32_t first=uint32_t(m.glow.verts.size());
        for(auto v:digit.verts) {
            v.pos=p+ray*.040f+rotate(rake,v.pos*.172f);
            v.nrm=back;v.col=i>=45*limit?red:ice;
            m.glow.verts.push_back(v);
        }
        for(auto k:digit.idx) m.glow.idx.push_back(first+k);
    }
    addBox(m.needle,{0,.0475f,0},{.0017f,.015f,.0006f},flat,red);
    lcdLegend(m.glow,screen(-.012f,-.020f),rake,"KM/H",1.65f,ice);
    lcdLegend(m.glow,screen(.074f,.024f),rake,"RPM",1.68f,ice);
    line(m.glow,back,screen(.074f,.004f),screen(.131f,.004f),.005f,dim);
    for(int k=0;k<10;k++) {
        float x=.074f+k*.00633f;
        line(m.glow,back,screen(x,.009f),screen(x,.012f),.0011f,k>7?red:ice);
    }
    for(float side:{-1.f,1.f}) {
        line(m.glow,back,screen(-.109f,side*.025f),screen(-.079f,side*.025f),.0015f,lime);
        line(m.glow,back,screen(-.109f,side*.025f),screen(-.124f,0),.0015f,lime);
        line(m.glow,back,screen(-.079f,side*.025f),screen(-.064f,0),.0015f,lime);
        line(m.glow,back,screen(side*.150f,0),screen(side*.130f,.039f),.002f,dim);
        line(m.glow,back,screen(side*.130f,.039f),screen(side*.069f,.039f),.002f,dim);
    }
    // Keep the footwell closed beneath the curved, single-sided dashboard.
    addBox(c,{0,g+.156f,.145f},{.725f,.012f,.745f},flat,shadow);
    addBox(c,{0,g+.399f,.869f},{.725f,.239f,.01f},flat,shadow);
    for(Vec3 foot:{cab.pedalBrake,cab.pedalGas}) {
        Vec3 p=foot+Y*.052f;
        addCyl(m.metal,p,p+Vec3(0,.191f,.057f),.009f,shadow,8);
        pad(m.metal,p,{.041f,.046f,.006f},.005f,alloy,rake);
        for(int k=-2;k<=2;k++)addBox(c,p+up*(.015f*k)+back*.007f,{.034f,.003f,.002f},rake,rubber);
    }
    // The cowl, upper register and the base of the glass are separate
    // islands in the donor. Close both openings below the lower seal.
    patch(c,36,5,Y,shadow,[&](float u,float v){
        float t=2*u-1;
        return Vec3(.778f*t,g+.859f+.016f*t*t-.068f*v,1.632f-.291f*t*t-.289f*v);
    });
    patch(c,32,1,-Z,rubber,[&](float u,float v){
        float t=2*u-1;
        return Vec3(.771f*t,g+.861f+.016f*t*t-.125f*v,1.632f-.291f*t*t);
    });
    pad(c,{0,g+.761f,.803f},{.139f,.041f,.027f},.012f,shadow);
    // A planar inset prevents the curved ABS mirror housing from bending
    // reflections. Keep the adjusting tab and mount on the shell.
    patch(m.shell,2,8,-Z,{.39f,.52f,.63f},[&](float u,float v){
        float k=std::fabs(2*v-1);
        return Vec3(-.003f+(2*u-1)*(.103f-.010f*k*k*k*k),g+1.118f+.032f*(2*v-1),.706f);
    });
    // Pair of recessed trapezoidal registers above the switch bank. The
    // vanes sit below the lip and terminate at the angled outer walls.
    auto vent=[&](Vec3 p,Quat rot,float width,float height,float depth) {
        const Vec3 vertical=rotate(rot,Y),horiz=rotate(rot,X),normal=rotate(rot,-Z);
        bezel(c,p,rot,width,height,.026f,depth,.005f,alloy,black);
        for(int k=-2;k<=2;k++) {
            float h=k*height*.29f;
            float span=width-.008f-std::fabs(h/height)*.026f;
            addBox(c,p+vertical*h-normal*.002f,{span,.00135f,.0032f},rot*Quat::rotX(.23f),slate);
        }
        pad(c,p+normal*.002f,{.013f,.004f,.006f},.002f,alloy,rot);
        line(c,normal,p-horiz*.009f+normal*.0082f,p+horiz*.009f+normal*.0082f,.0015f,black);
    };
    const Quat ventRake=Quat::rotX(.456f);
    pad(c,{0,g+.762f,.766f},{.161f,.054f,.042f},.019f,shadow,ventRake);
    for(float side:{-1.f,1.f}) {
        vent({side*.080f,g+.778f,.718f},ventRake,.078f,.046f,.092f);
        vent({side*.632f,g+.695f,.593f},Quat::rotY(side*.28f)*Quat::rotX(.32f),.074f,.042f,.182f);
    }
    // Continue the centre spine over the change in slope between the
    // horizontal switch row and the bottom of the register surround.
    size_t bridge=c.verts.size();
    patch(c,16,8,Vec3(0,.79f,-.61f),slate,[&](float u,float v){
        float x=2*u-1;
        return Vec3(x*(.144f+.010f*v),g+.683f+.059f*v-.007f*x*x,
                    .552f+.151f*v-.012f*std::sin(PI*v));
    });
    cover(c,bridge,Cover::Carbon);
    for(float side:{-1.f,1.f}){
        Vec3 p(side*.143f,g+.679f,.550f);
        addCyl(c,p,p+Vec3(.011f*side,.056f,.150f),.004f,alloy,10);
        // Back the interruption in the A-pillar lining above the small
        // fixed quarter window, under the two ends of the seal.
        patch(c,4,6,Vec3(-side,-.7f,-.35f),shadow,[&](float u,float v){
            float inner=.646f+.022f*v-.026f*std::sin(PI*v);
            return Vec3(side*lerpf(inner,.696f+.023f*v,u),g+1.091f-.066f*v,.776f+.149f*v);
        });
    }
    for(int k=0;k<32;k++){
        float u=k/32.f;
        Vec3 a(.167f+.365f*u,g+.661f+.012f*u,.560f+.017f*u);
        line(c,normalize(Vec3(0,1,-1)),a,a+Vec3(.007f,.00023f,.00033f),.0016f,thread);
    }
    // The console follows the slope of the original tunnel. The switch
    // plungers and start cover are visual fittings, not interactive UI.
    const Quat panel=Quat::rotX(.655f);
    const Vec3 lift=rotate(panel,Y),frontFace=rotate(panel,-Z);
    const Vec3 stack(0,g+.578f,.464f);
    auto point=[&](float x,float y,float z=0.f){return stack+X*x+lift*y+frontFace*z;};
    size_t first=c.verts.size();
    pad(c,point(0,0,-.026f),{.145f,.144f,.026f},.019f,slate,panel);
    cover(c,first,Cover::Carbon);
    for(float side:{-1.f,1.f}){
        pad(c,point(side*.141f,0,-.014f),{.006f,.141f,.017f},.004f,alloy,panel);
        line(c,frontFace,point(side*.133f,-.128f,.001f),point(side*.133f,.128f,.001f),.002f,thread);
    }
    bezel(c,point(0,.090f,.011f),panel,.126f,.042f,.020f,.024f,.004f,alloy,black);
    for(int k=-3;k<=3;++k){
        float x=k*.030f;
        pad(c,point(x,.089f,.011f),{.012f,.022f,.004f},.003f,shadow,panel);
        addCyl(c,point(x,.084f,.013f),point(x,.096f,.030f),.0045f,alloy,10);
        pad(c,point(x,.095f,.030f),{.010f,.004f,.005f},.003f,k?alloy:Vec3(.57f,.016f,.008f),panel);
        line(m.glow,frontFace,point(x-.004f,.119f,.010f),point(x+.004f,.119f,.010f),.0016f,k?ice*.5f:red);
    }
    bezel(c,point(0,.006f,.010f),panel,.126f,.037f,.019f,.015f,.004f,slate,black);
    for(int i=-1;i<=1;i++) {
        Vec3 p=point(i*.076f,.006f,.023f);
        addCyl(c,p-frontFace*.017f,p,.026f,alloy,24);
        addCyl(c,p,p+frontFace*.003f,.022f,shadow,24);
        sweepArc(p+frontFace*.004f,frontFace,lift,X,.018f,-2.2f,2.2f,28,.0006f,.0011f,i==0?ice:i<0?cyan:red,m.glow);
        line(m.glow,frontFace,p+frontFace*.004f+lift*.006f,p+frontFace*.004f+lift*.015f,.0022f,ice);
    }
    for(int k=-3;k<=3;k++){
        Vec3 p=point(k*.031f,-.055f,.004f);
        pad(c,p,{.014f,.009f,.006f},.003f,black,panel);
        line(m.glow,frontFace,p+frontFace*.0065f-X*.003f,p+frontFace*.0065f+X*.003f,.0014f,k?ice*.32f:lime);
    }
    const Quat tunnel=Quat::rotX(1.36f);
    Vec3 base(0,g+.465f,.254f);
    auto key=[&](float x,float y,float z){return base+rotate(tunnel,Vec3(x,y,-z));};
    first=c.verts.size();
    pad(c,base,{.112f,.173f,.022f},.019f,slate,tunnel);
    cover(c,first,Cover::Carbon);
    bezel(c,key(0,0,.026f),tunnel,.091f,.144f,.023f,.015f,.005f,alloy,black);
    pad(c,key(0,.048f,.039f),{.042f,.052f,.014f},.011f,alloy,tunnel);
    pad(c,key(0,.056f,.055f),{.036f,.042f,.013f},.011f,{.62f,.014f,.009f},tunnel*Quat::rotX(.16f));
    addCyl(c,key(-.040f,.095f,.045f),key(.040f,.095f,.045f),.008f,shadow,14);
    lcdLegend(m.glow,key(-.014f,.048f,.070f),tunnel,"CORSA",1.55f,ice);
    for(float side:{-1.f,1.f}) {
        for(int i=0;i<3;i++) pad(c,key(side*.058f,.073f-i*.028f,.029f),{.010f,.011f,.006f},.003f,slate,tunnel);
        pad(c,key(side*.036f,-.065f,.042f),{.006f,.042f,.019f},.005f,alloy,tunnel);
    }
    addCyl(c,key(-.040f,-.063f,.069f),key(.040f,-.063f,.069f),.011f,alloy,16);

    // Passenger trim rises toward the end register, continuing into the doors.
    for(float side:{-1.f,1.f}) {
        auto& door=m.panel[side<0?PanelDoorL:PanelDoorR];
        Vec3 in=-X*side;
        auto card=[&](float z,float h,float reach){
            return Vec3(side*(.674f+.040f*z-reach),g+h,z);
        };
        first=door.verts.size();
        patch(door,14,3,in,slate,[&](float u,float v){
            return card(.735f*u-.041f,.495f+.119f*u+.096f*v,.011f+.026f*std::sin(PI*v));
        });
        cover(door,first,Cover::Carbon);
        addCyl(door,card(-.04f,.59f,.014f),card(.695f,.710f,.014f),.003f,thread,10);
        pad(door,card(.24f,.455f,.023f),{.048f,.031f,.301f},.024f,shadow,Quat::rotX(-.084f));
        pad(door,card(.444f,.558f,.052f),{.022f,.024f,.145f},.012f,alloy,Quat::rotX(-.71f));
        pad(door,card(.367f,.612f,.050f),{.015f,.022f,.093f},.012f,black,Quat::rotX(-.17f));
        addCyl(door,card(.316f,.604f,.064f),card(.431f,.624f,.066f),.009f,alloy,10);
    }
    auto band=[&](float u,float v) {
        float h=.565f+.026f*u+.051f*v;
        return Vec3(.145f+.433f*u,g+h,.476f+.012f*u+.014f*v*v+.009f*u*v);
    };
    first=c.verts.size();
    patch(c,20,6,-Z,slate,band);
    cover(c,first,Cover::Carbon);
    for(int i=0;i<18;i++){
        Vec3 a=band(i/18.f,1),b=band((i+1)/18.f,1);
        addCyl(c,a,b,.0031f,alloy,8);
        addCyl(c,a-Y*.044f,b-Y*.044f,.0016f,thread,8);
    }
    // Raised hub, thumb rollers, flat-bottom spoke and contrast stitching.
    Mesh& wheel=m.steering;
    const Quat toDriver=Quat::rotY(PI);
    bezel(wheel,{0,-.017f,.037f},toDriver,.037f,.032f,.016f,.012f,.0028f,alloy,black);
    for(float side:{-1.f,1.f}){
        Vec3 a(side*.021f,-.007f,.039f),b(0,-.021f,.039f);
        line(wheel,Z,a,b,.004f,lime);
        if(side>0)line(wheel,Z,b,b-Y*.016f,.004f,lime);
        Vec3 p(side*.113f,-.020f,.024f);
        bezel(wheel,p,toDriver,.039f,.029f,.010f,.019f,.003f,alloy,black);
        pad(wheel,p+Z*.004f,{.014f,.008f,.005f},.003f,shadow);
        for(int i=-2;i<=2;i++)
            addBox(wheel,p+Vec3(.005f*i,0,.010f),{.001f,.006f,.001f},flat,alloy);
        for(float k:{-1.f,1.f}) {
            Vec3 v=p+X*(.024f*k);
            line(wheel,Z,v-X*.004f,v+X*.004f,.0015f,ice);
            if(k>0)line(wheel,Z,v-Y*.004f,v+Y*.004f,.0015f,ice);
        }
        Vec3 paddle=cab.wheelHub+rotate(cab.wheelRot,{side*.132f,.030f,-.065f});
        pad(c,paddle,{.010f,.051f,.004f},.003f,alloy,cab.wheelRot*Quat::rotZ(side*.34f));
        addCyl(c,paddle,cab.wheelHub+rotate(cab.wheelRot,{side*.057f,0,-.075f}),.009f,shadow,10);
    }
    pad(wheel,{0,-.125f,.017f},{.023f,.027f,.006f},.005f,black);
    pad(wheel,{0,-.122f,.025f},{.014f,.007f,.004f},.003f,{.65f,.012f,.007f});
    for(int j=0;j<124;j++) {
        auto seam=[](float a){return Vec3(.1585f*std::sin(a),.1585f*std::cos(a),.0145f);};
        float a=-2.5f+5.f*j/124;
        if(std::fabs(a)>1.41f && std::fabs(a)<1.98f)continue;
        line(wheel,Z,seam(a),seam(a+.025f),.0018f,thread);
    }
    // The upper grip has an oval section, 28 mm radially by 37 mm deep.
    sweepArc({},Z,Y,X,.1725f,-.049f,.049f,8,.0199f,.0147f,lime,wheel);
}
