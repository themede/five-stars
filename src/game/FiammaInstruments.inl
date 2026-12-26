// The Fiamma donor contains the switchgear, binnacle and flat-bottomed
// wheel. The original instrument graphics are replaced by live telemetry.
void Design::fiammaInstruments() {
    const Quat rake=Quat::rotX(CarBody::kFiammaRake);
    const Vec3 up=rotate(rake,Y),out=rotate(rake,-Z);
    const Vec3 screen(cab.wheelHub.x,g+.684f,.590f);
    const Vec3 yellow(.98f,.54f,.008f),night(.004f,.008f,.012f),dim(.049f,.073f,.086f);
    const Vec3 white(.91f,.94f,.96f),dark(.006f,.005f,.004f),ice(.32f,.72f,.95f);
    auto face=[&](float x,float y,float depth=.002f) {return screen+X*x+up*y+out*depth;};
    auto& b=m.glow;
    auto line=[&](Vec3 p,Vec3 q,float w,Vec3 color){
        Vec3 half=normalizeSafe(cross(out,q-p),X)*(.5f*w);
        patch(b,1,1,out,color,[&](float u,float v){return lerp(p,q,u)+half*(v*2-1);});
    };
    pad(m.cabin,face(0,0,-.015f),{.163f,.065f,.014f},.012f,ink,rake);
    patch(b,2,6,out,night,[&](float u,float v){
        float t=2*v-1;
        return face((2*u-1)*(.156f-.010f*sq(t*t)),.056f*t,0);
    });
    // Yellow dial with a separate opaque centre for the gear character.
    m.dial[1]=face(0,0,.006f);
    m.dial[0]=face(0,0,.008f);
    m.readout=face(.092f,.003f,.006f);
    disc(b,face(0,0,.001f),out,.053f,yellow,72);
    disc(b,face(0,0,.002f),out,.019f,night,44);
    const float sweep=CarBody::kFiammaSweep,limit=carSpec(kind).engine.redlineRpm/CarBody::kFiammaMaxRpm;
    sweepArc(face(0,0),out,up,X,.052f,-sweep,sweep*(2*limit-1),60,.00035f,.0012f,white,b);
    sweepArc(face(0,0),out,up,X,.050f,sweep*(2*limit-1),sweep,15,.00035f,.003f,red,b);
    for(int i=0;i<=45;i++){
        float a=sweep*(2.f*i/45-1);
        Vec3 ray=X*std::sin(a)+up*std::cos(a),center=face(0,0,.0035f);
        line(center+ray*.051f,center+ray*(i%5?.047f:.043f),i%5?.00095f:.002f,dark);
        if(i%5)continue;
        Mesh glyph;
        CarBody::buildDashGlyph(i/5,glyph);
        uint32_t first=uint32_t(b.verts.size());
        for(auto v:glyph.verts) {
            v.pos=center+ray*.0345f+rotate(rake,v.pos*.181f);
            v.nrm=out;v.col=dark;b.verts.push_back(v);
        }
        for(auto j:glyph.idx)b.idx.push_back(first+j);
    }
    addBox(m.needle,{0,.035f,0},{.0023f,.0165f,.00055f},flat,dark);
    addBox(m.needle,{0,.035f,-.0007f},{.0014f,.0165f,.00025f},flat,red);
    lcdLegend(b,face(-.008f,-.026f),rake,"RPM",1.54f,dark);
    lcdLegend(b,face(.080f,-.018f),rake,"KM/H",1.63f,white);
    lcdLegend(b,face(-.122f,.024f),rake,"RPM",1.48f,white);
    lcdLegend(b,face(-.122f,-.004f),rake,"BAR",1.48f,ice);
    for(float y:{.009f,-.018f}) {
        line(face(-.123f,y),face(-.067f,y),.0045f,dim);
        for(int j=0;j<=8;j++){
            float x=-.123f+j*.007f;
            line(face(x,y+.004f),face(x,y+(j%4?.006f:.008f)),.0008f,white);
        }
    }
    for(float sign:{-1.f,1.f}){
        line(face(sign*.048f,.044f),face(sign*.135f,.044f),.001f,dim);
        line(face(sign*.056f,.036f),face(sign*.125f,.036f),.0014f,red);
        line(face(sign*.125f,.036f),face(sign*.143f,.012f),.0014f,red);
        line(face(sign*.143f,.012f),face(sign*.143f,-.023f),.001f,dim);
        line(face(sign*.143f,-.023f),face(sign*.122f,-.043f),.001f,dim);
    }
    // LED lenses, switches and the centre cap are in the same frame as
    // the steering mesh. CarPlay uses these positions for the lit segments.
    auto& w=m.steering;
    pad(w,{0,.150f,.014f},{.056f,.006f,.004f},.003f,ink);
    for(int i=0;i<CarBody::kFiammaLeds;i++)
        addBox(w,CarBody::fiammaLed(i),{.00345f,.0021f,.0005f},flat,i<7?Vec3(.17f,.009f,.008f):dim);
    const size_t badge=w.verts.size();
    const Vec3 cap(0,0,.030f);
    disc(w,cap,Z,.025f,ink,40);
    disc(w,cap+Z*.0005f,Z,.022f,yellow,40);
    // The local X axis points left from the driver's seat.
    auto stamp=[&](float x,float y,float xx,float yy) {
        Vec3 p=cap+Vec3(-x,y,.001f),q=cap+Vec3(-xx,yy,.001f);
        Vec3 d=normalizeSafe(cross(Z,q-p),Y)*.0021f;
        patch(w,1,1,Z,ink,[&](float u,float v){return lerp(p,q,u)+d*(2*v-1);});
    };
    stamp(-.007f,-.012f,-.002f,.012f);
    stamp(-.003f,.010f,.011f,.010f);
    stamp(-.005f,.002f,.007f,.002f);
    cover(w,badge,Cover::Lacquer);

    // The hollow donor bezel has no mirror surface. Fit a complete
    // reflecting insert and thin, rounded housing to the original stem.
    pad(m.cabin,{0,g+1.081f,.731f},{.113f,.026f,.014f},.011f,ink);
    patch(m.shell,1,8,-Z,{.39f,.52f,.63f},[&](float u,float v){
        float h=2*v-1;
        return Vec3((.106f-.005f*sq(h*h))*(2*u-1),g+1.081f+.0205f*h,.7165f);
    });
    // The shortened console and full-size windscreen meet along a curved
    // shelf. Raise the driver's side behind the instrument binnacle.
    auto fascia=[&](float u,float v) {
        float x=2*u-1,arch=std::exp(-sq((x+.57f)*3.2f));
        float h=.731f-.009f*x*x+.045f*arch;
        return Vec3(.67f*x,g+h+(.795f+.013f*x*x-h)*v+.018f*std::sin(PI*v),
                    lerpf(.615f+.039f*x*x,1.547f-.485f*x*x,v));
    };
    const Vec3 suede(.050f,.046f,.049f);
    auto lip=[&](float u,float v){
        return fascia(u,0)-Y*(.102f*v)-Z*(.016f*std::sin(PI*std::sqrt(v)));
    };
    patch(m.cabin,52,16,Y,suede,fascia);
    patch(m.cabin,52,9,-Z,suede,lip);
    patch(m.cabin,52,1,-Z,{.39f,.012f,.009f},[&](float u,float v){
        return lip(u,.15f+.017f*v)-Z*.001f;
    });
    // Rising rubber seal at the windscreen and recessed demister slots.
    patch(m.cabin,52,5,-Z,rubber,[&](float u,float v){
        return fascia(u,1)+Vec3(0,.048f*v,-.045f*v);
    });
    for(float sign:{-1.f,1.f}) {
        auto demister=[&](float u,float v) {
            float end=std::min(1.f,.4f+16.f*std::min(u,1-u));
            return fascia(.5f+sign*(.022f+.37f*u),.815f+(.051f*v-.0255f)*end);
        };
        patch(m.cabin,32,4,Y,ink,[&](float u,float v){return demister(u,v)+Y*.0014f;});
        for(float row:{.30f,.70f})patch(m.cabin,32,1,Y,graphite,[&](float u,float v){
            return demister(u,row+.066f*v)+Y*.0022f;
        });
    }
    // Recess the directional blades inside the four original alloy rings.
    for(Vec3 p:{Vec3(-.597f,.612f,.510f),Vec3(-.0857f,.641f,.492f),
                Vec3(.082f,.641f,.496f),Vec3(.597f,.612f,.510f)}) {
        p.y+=g;
        disc(m.cabin,p+Z*.004f,-Z,.027f,ink,28);
        for(int i=-2;i<=2;i++) {
            float y=i*.0085f;
            addBox(m.cabin,p+up*y,{std::sqrt(sq(.024f)-y*y),.0013f,.0025f},rake,graphite);
        }
        addBox(m.metal,p+out*.003f,{.007f,.0023f,.002f},rake,aluminium);
    }
    addBox(m.cabin,{0,g+.268f,.612f},{.112f,.052f,.162f},flat,ink);
    for(float sign:{-1.f,1.f}) {
        patch(m.cabin,12,5,Vec3(-sign,0,-.5f),rubber,[&](float u,float v){
            return Vec3(sign*(.67f-.078f*u),g+.218f+.526f*v,.425f+.709f*u);
        });
    }
}
