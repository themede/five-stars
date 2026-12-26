// The centre screen is the actual sloping panel (island 510). A side
// elevation of the car sits over the live rev strip rendered by CarPlay.
static void vorticeConsole(Mesh& lcd,float ground) {
    const Vec3 origin=CarBody::vorticeScreen(ground);
    const Quat rake=Quat::rotX(CarBody::kVorticeScreenRake);
    const Vec3 normal=rotate(rake,-Z),up=rotate(rake,Y);
    const Vec3 light(.43f,.57f,.68f),edge(.93f,.29f,.019f),dark(.016f,.026f,.045f);
    auto p=[&](float x,float y,float depth=0.f){return origin+(X*x+up*y+normal*depth)*.001f;};
    auto stroke=[&](float x,float y,float x2,float y2,float w,Vec3 col,float layer=1.f) {
        Vec3 a=p(x,y,layer),b=p(x2,y2,layer),side=normalizeSafe(cross(normal,b-a),Y)*(.001f*w);
        patch(lcd,1,1,normal,col,[&](float u,float v){return lerp(a,b,u)+side*(v-.5f);});
    };
    patch(lcd,1,1,normal,dark,[&](float u,float v){return p((u-.5f)*150,(v-.5f)*107);});
    for(int i=-6;i<=6;++i) stroke(i*10.f,-23,i*10.f,25,.45f,light*.14f,.25f);
    for(int i=-2;i<=2;++i) stroke(-66,i*10.f,66,i*10.f,.45f,light*.14f,.25f);
    lcdLegend(lcd,p(-61,39,1),rake,"CORSA",1.95f,edge);
    lcdLegend(lcd,p(43,38,1),rake,"RPM",1.6f,light);
    stroke(-66,27,66,27,1,edge);
    stroke(-62,-34,62,-34,5,light*.16f);
    for(int i=-5;i<=5;++i) stroke(12.f*i,-41,12.f*i,-44,1.3f,i>3?red:light);
    const int roofline[][2]={{-60,-9},{-55,-3},{-33,3},{-7,16},{13,17},{36,10},{56,9},
        {59,5},{56,-7},{49,-10},{-58,-10},{-60,-9}};
    for(size_t i=1;i<sizeof(roofline)/sizeof(*roofline);++i) {
        auto a=roofline[i-1],b=roofline[i];
        stroke(float(a[0]),float(a[1]),float(b[0]),float(b[1]),1.7f,edge);
    }
    stroke(-31,2,25,8,1.2f,light); stroke(-19,-6,27,4,1.8f,edge);
    stroke(5,14,9,6,1.2f,light); stroke(26,5,16,-6,2,edge);
    stroke(-53,-4,-45,-2,2,light); stroke(46,5,57,5,2,red);
    for(float x:{-36.f,36.f}) {
        disc(lcd,p(x,-8,1.3f),normal,.011f,dark,24);
        sweepArc(p(x,-8,1.5f),normal,up,X,.009f,0,TWO_PI,28,.0003f,.0009f,light,lcd);
        disc(lcd,p(x,-8,1.6f),normal,.003f,edge);
    }
}

// The instrument glass on the donor is untextured. Fit the live cluster to
// the tilted recess between its two end caps, under the original visor.
void Design::vorticeInstruments() {
    vorticeConsole(m.glow,g);
    const Quat rake=Quat::rotX(CarBody::kVorticeRake);
    const Vec3 up=rotate(rake,Y), back=rotate(rake,-Z);
    const Vec3 center(cab.wheelHub.x,g+.716f,.674f);
    const Vec3 ink(.006f,.010f,.015f), ice(.70f,.84f,.91f), gold(.94f,.38f,.023f);
    auto face=[&](float x,float y,float depth) { return center+X*x+up*y+back*depth; };
    auto tile=[&](Vec3 p,float width,float height,Vec3 color,float angle=0.f) {
        Quat q=rake*Quat::rotZ(angle);
        patch(m.glow,1,1,back,color,[&](float u,float v){
            return p+rotate(q,Vec3(width*(u-.5f),height*(v-.5f),0));
        });
    };
    m.readout=face(0,0,.006f);
    m.dial[0]=face(-.098f,-.003f,.005f);
    m.dial[1]=face(0,0,.005f);
    pad(m.cabin,center-back*.005f,{.163f,.057f,.005f},.004f,ink,rake);
    disc(m.glow,face(0,0,.001f),back,.063f,ink,64);
    sweepArc(center,back,up,X,.064f,0,TWO_PI,72,.002f,.0018f,aluminium,m.metal);
    const float sweep=CarBody::kVorticeSweep;
    const float limit=carSpec(kind).engine.redlineRpm/CarBody::kVorticeMaxRpm;
    sweepArc(face(0,0,.002f),back,up,X,.058f,-sweep,sweep*(2*limit-1),60,.0006f,.0016f,gold,m.glow);
    sweepArc(face(0,0,.002f),back,up,X,.058f,sweep*(2*limit-1),sweep,20,.0006f,.003f,red,m.glow);
    for(int i=0;i<=45;++i) {
        float a=(2.f*i/45-1)*sweep;
        Vec3 ray=X*std::sin(a)+up*std::cos(a);
        bool major=i%5==0;
        Vec3 color=i>=45*limit?red:ice;
        tile(face(0,0,.003f)+ray*(major?.052f:.0535f),major?.002f:.001f,major?.008f:.004f,color,-a);
        if(!major) continue;
        SimpleMeshData digit;
        CarBody::buildDashGlyph(i/5,digit);
        uint32_t first=uint32_t(m.glow.verts.size());
        for(auto v:digit.verts) {
            v.pos=face(0,0,.003f)+ray*.040f+rotate(rake,v.pos*.185f);
            v.nrm=back;
            v.col=color;
            m.glow.verts.push_back(v);
        }
        for(auto k:digit.idx) m.glow.idx.push_back(first+k);
    }
    addBox(m.needle,{0,.041f,0},{.00145f,.016f,.0006f},flat,red);
    sweepArc(face(0,0,.003f),back,up,X,.022f,0,TWO_PI,40,.0004f,.0008f,gold,m.glow);
    for(float sign:{-1.f,1.f}) {
        for(float y:{-.034f,.034f}) tile(face(sign*.109f,y,.002f),.072f,.0012f,ice*.35f);
        tile(face(sign*.073f,.0f,.002f),.0015f,.046f,gold*.6f);
    }
    tile(face(.109f,.010f,.002f),.068f,.006f,ice*.08f);
    lcdLegend(m.glow,face(-.112f,-.024f,.004f),rake,"KM/H",1.85f,ice);
    lcdLegend(m.glow,face(.097f,-.026f,.004f),rake,"RPM",1.9f,ice);
    for(int i=0;i<11;++i) tile(face(.075f+i*.0068f,.020f,.003f),.0012f,i%5?.003f:.006f,i>8?red:ice);

    // Bridge the headliner to the rake of the glass, and close the
    // narrow slot along its lower seal.
    patch(m.cabin,32,1,Y,shadow,[&](float u,float v){
        float t=2*u-1;
        return Vec3(.748f*t,g+.832f+.060f*t*t,1.58f-.24f*t*t-.32f*v);
    });
    // Follow the passenger-side crease in the fascia. The return at the
    // bottom tucks back into the dash, above the original aluminium strip.
    auto insert=[&](float u,float v) {
        float end=saturate((u-.87f)/.13f);
        float z=.678f-.019f*u+.012f*v+.015f*v*v;
        return Vec3(.165f+u*.431f+.015f*v,g+.609f+.026f*end+(.042f-.018f*end)*v,z+.009f*end);
    };
    patch(m.cabin,40,6,-Z,{.62f,.148f,.014f},insert);
    for(float v:{0.f,1.f}) {
        patch(m.cabin,40,1,v==0?-Y:Y,{.30f,.068f,.006f},[&](float u,float t){
            return insert(u,v)+Z*(t*.034f);
        });
        for(int i=0;i<76;++i)
            addCyl(m.cabin,insert(i/76.f,.12f+.74f*v)-Z*.001f,insert((i+.61f)/76,.12f+.74f*v)-Z*.001f,
                   .0008f,gold,5);
    }
    for(float u:{0.f,1.f}) patch(m.cabin,3,1,u==0?-X:X,rubber,[&](float v,float t){
        return insert(u,v)+Z*(t*.034f);
    });
    // The seam follows the rolled front lip of the actual binnacle.
    for(float sign:{-1.f,1.f}) {
        patch(m.cabin,18,6,Vec3(-sign,0,-.4f),rubber,[&](float u,float v){
            Vec3 a(.742f-.204f*u,.846f+.344f*u,1.362f-.662f*u);
            Vec3 b(.821f-.207f*u,.846f+.344f*u,.893f-.421f*u);
            Vec3 p=lerp(a,b,v);
            return Vec3(sign*(p.x-.032f*std::sin(v*PI)),p.y+g,p.z);
        });
        Vec3 line[]={{0,.838f,.593f},{.074f,.832f,.595f},{.119f,.825f,.598f},
                     {.126f,.822f,.599f},{.151f,.785f,.609f},{.180f,.744f,.621f}};
        for(int i=1;i<6;++i) {
            auto at=[&](float u) {
                Vec3 p=lerp(line[i-1],line[i],u);
                return Vec3(cab.wheelHub.x+p.x*sign,g+p.y,p.z);
            };
            int n=std::max(1,int(length(at(0)-at(1))/.006f));
            for(int j=0;j<n;++j) addCyl(m.cabin,at(float(j)/n),at((j+.68f)/n),.001f,gold,5);
        }
        // Inset V on the moving hub, in the wheel frame.
        addCyl(m.steering,{sign*.009f,.008f,.017f},{0,-.011f,.019f},.0019f,gold,8);
    }
}
