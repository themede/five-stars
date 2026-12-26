// Flux carries a wide, curved instrument panel and two separate touch
// surfaces. All coordinates refer to the fitted glass in the playable GLB.
void Design::fluxInstruments() {
    surround(true);
    // Close the reverse side of the single-sided door cards. Attach
    // these returns to the hinges, keeping the footwell on the body.
    for(float sign:{-1.f,1.f}){
        auto& door=m.panel[sign<0?PanelDoorL:PanelDoorR];
        patch(door,12,8,X*-sign,shadow,[&](float u,float v) {
            return Vec3(sign*(.806f-.022f*v-.009f*std::sin(PI*u)),g+.26f+.638f*v,-.20f+1.006f*u);
        });
        patch(m.cabin,6,8,Vec3(-sign,0,-.6f),rubber,[&](float u,float v){
            return Vec3(sign*(.796f-.182f*u),g+.24f+.594f*v,.502f+.396f*u);
        });
        patch(m.cabin,8,1,-Z,shadow,[&](float u,float v){
            return Vec3(sign*u*.74f,g+.18f+.609f*v,.877f);
        });
    }
    const Vec3 ice(.63f,.83f,.97f),blue(.025f,.47f,1.f),aqua(.13f,.96f,.80f);
    const Vec3 night(.006f,.014f,.024f),dim(.047f,.097f,.135f);
    auto line=[&](Vec3 normal,Vec3 a,Vec3 b,float width,Vec3 color) {
        Vec3 d=normalizeSafe(cross(normal,b-a),Y)*width;
        patch(m.glow,1,1,normal,color,[&](float u,float v){return lerp(a,b,u)+d*(v-.5f);});
    };
    const Quat rake=Quat::rotX(CarBody::kFluxRake);
    const Vec3 up=rotate(rake,Y),out=rotate(rake,-Z);
    auto glass=[&](float x,float y) {
        return Vec3(cab.wheelHub.x+x,g+.77f,.561f-.61f*x*x)+up*y;
    };
    patch(m.glow,48,2,out,night,[&](float u,float v){return glass(.425f*(u-.5f),.093f*(v-.5f));});
    m.dial[0]=glass(0,0)+out*.010f;
    m.dial[1]=glass(.093f,0)+out*.013f;
    m.readout=m.dial[0]+up*.002f;
    for(int i=0;i<2;++i) {
        Vec3 center=m.dial[i]-out*.003f;
        const float sweep=CarBody::kFluxSweep;
        sweepArc(center,out,up,X,.040f,-sweep,sweep,56,.0007f,.0013f,i?aqua:blue,m.glow);
        for(int k=0;k<=30;++k) {
            float a=sweep*(k/15.f-1);
            Vec3 ray=X*std::sin(a)+up*std::cos(a);
            line(out,center+ray*.038f,center+ray*(k%5?.036f:.033f),k%5?.0007f:.0017f,ice);
        }
    }
    addBox(m.needle,{0,.036f,0},{.0015f,.006f,.0005f},flat,Vec3(1));
    // The dash-top sport clock has a blank dial in the source.
    Vec3 clock(0,g+.828f,.737f);
    disc(m.glow,clock,out,.028f,night,36);
    for(int i=0;i<12;++i) {
        float a=TWO_PI*i/12;
        Vec3 axis=up*std::cos(a)+X*std::sin(a),c=clock+out*.001f;
        line(out,c+axis*.021f,c+axis*.025f,.0017f,i%3?ice:blue);
    }
    for(float a:{-.92f,1.1f}) line(out,clock+out*.002f,
        clock+out*.002f+(up*std::cos(a)+X*std::sin(a))*(a<0?.014f:.021f),.0017f,ice);
    lcdLegend(m.glow,m.dial[0]+up*-.021f-X*.011f,rake,"KM/H",1.45f,ice);
    lcdLegend(m.glow,m.dial[1]+up*-.021f-X*.008f,rake,"RPM",1.45f,aqua);
    const Vec3 status=glass(-.093f,0)+out*.009f;
    sweepArc(status,out,up,X,.039f,-2.31f,2.31f,48,.0006f,.0012f,dim,m.glow);
    for(float side:{-1.f,1.f})
        line(out,status+X*(side*.006f)+up*.023f,status+X*(side*.017f)+up*.006f,.0015f,ice);
    for(int j=0;j<3;++j) {
        Vec3 p=status+up*(.006f+j*.006f);
        line(out,p,p+up*.003f,.0018f,blue);
    }
    // Two narrow spokes on the donor carry the thumb controls.
    for(float sign:{-1.f,1.f}) {
        Vec3 p(sign*.093f,.012f,.004f);
        pad(m.steering,p,{.015f,.009f,.007f},.005f,shadow);
        for(int j=-2;j<=2;++j) addBox(m.steering,p+Vec3(.004f*j,0,.007f),
            {.0006f,.006f,.0007f},flat,j?graphite:silver);
    }
    // Side-by-side centre and passenger screens. Fit the break in the
    // glass at x=0.197 m. The schematic street view is decorative.
    const Quat fascia=Quat::rotX(.18f);
    const Vec3 rise=rotate(fascia,Y),normal=rotate(fascia,-Z);
    for(int i=0;i<2;++i) {
        const Vec3 center(i?.346f:.048f,g+.694f,.529f);
        auto p=[&](float x,float y,float z=0.f){return center+(X*x+rise*y+normal*z)*.001f;};
        patch(m.glow,1,1,normal,i?night:dim*.42f,[&](float u,float v){
            return p(258*u-129,89*v-44.5f);
        });
        if(!i) {
            for(int j=-4;j<=4;++j)
                line(normal,p(j*23.f-12,-43,1),p(j*23.f+26,43,1),.0014f,dim);
            for(int j=-2;j<=2;++j)
                line(normal,p(-101,j*15.f+10,1),p(127,j*15.f-9,1),.0013f,dim);
            line(normal,p(-98,-33,2),p(117,42,2),.003f,ice*.43f);
            line(normal,p(-27,-41,2.5f),p(-4,11,2.5f),.004f,blue);
            line(normal,p(-5,11,2.5f),p(64,5,2.5f),.004f,blue);
            line(normal,p(63,5,2.5f),p(78,39,2.5f),.004f,blue);
            for(float sign:{-1.f,1.f})
                line(normal,p(-19+sign*8,-23,3),p(-14,-8,3),.004f,ice);
            for(int j=0;j<3;++j) disc(m.glow,p(-114,23-23.f*j,2),normal,.006f,j?ice:blue,12);
        } else {
            // Electric drivetrain diagram on the passenger panel.
            for(float sign:{-1.f,1.f}) {
                float x=sign*62;
                line(normal,p(x,-20,1),p(x,20,1),.003f,aqua);
                line(normal,p(-40,sign*21,1),p(40,sign*21,1),.0015f,blue);
                for(float y:{-22.f,22.f}) line(normal,p(x-12,y,2),p(x+12,y,2),.010f,ice*.63f);
            }
            line(normal,p(-62,0,1),p(62,0,1),.003f,aqua);
            for(int j=-4;j<=4;++j) line(normal,p(j*9.f,-16,2),p(j*9.f,16,2),.006f,blue);
            for(int j=0;j<5;++j) line(normal,p(92,21-j*10.f,1),p(113,21-j*10.f,1),.003f,j?dim:ice);
        }
    }
    const Quat tunnel=Quat::rotX(.96f);
    const Vec3 axis=rotate(tunnel,-Z),vertical=rotate(tunnel,Y);
    const Vec3 console(0,g+.552f,.351f);
    patch(m.glow,1,1,axis,night,[&](float u,float v){
        return console+X*((u-.5f)*.155f)+vertical*((v-.5f)*.166f);
    });
    for(float sign:{-1.f,1.f}) {
        const Vec3 center=console+X*(sign*.039f)+vertical*.033f+axis*.002f;
        sweepArc(center,axis,vertical,X,.024f,-2.3f,2.3f,32,.0006f,.0014f,sign<0?blue:red,m.glow);
        for(int k=-1;k<=1;k++) line(axis,center+Vec3(k*.005f,0,0)-vertical*.006f,
            center+Vec3(k*.005f,0,0)+vertical*.006f,.0018f,ice);
    }
    for(int i=0;i<3;i++){
        Vec3 a=console-vertical*(.013f+i*.023f)+axis*.002f;
        line(axis,a-X*.055f,a+X*.055f,.004f,dim);
        line(axis,a-X*.055f,a+X*(.018f-.021f*i),.004f,blue);
        disc(m.glow,a+X*(.018f-.021f*i)+axis*.002f,axis,.004f,ice,16);
    }
}
