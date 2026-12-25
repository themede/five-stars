// The marquee and theatre blade follow the solid envelopes in TimesSquare.cpp.
void theatreEntrance(Batches& m,const Wall& w,float half,int id) {
    const float end=half*.70f;
    const Vec3 claret(.193f,.008f,.018f), bronze(.647f,.34f,.085f), ivory(.94f,.651f,.334f);
    auto& d=m.details(w.origin);
    w.box(m.hardware,0,3.8f,2.667f,end+.011f,.408f,.046f,claret);
    signPanel(m.signs,w.at(0,3.80f,2.727f),w.out,3.102f,.51f,2,6);
    const int lamps=int(end/.235f);
    for(float s : {-1.f,1.f}) {
        w.box(m.hardware,0,3.8f+.396f*s,2.717f,end+.082f,.029f,.066f,bronze);
        w.box(d,0,3.8f+.238f*s,2.715f,end,.013f,.009f,bronze);
        for (int j=-lamps;j<=lamps;++j) {
            const Vec3 p=w.at(j*(end-.097f)/lamps,3.8f+s*.314f,2.725f);
            tube(m.lenses,p,p+w.out*.051f,.048f,ivory,8);
        }
        for(int j=-2;j<=2;++j)
            w.box(d,s*(end+1.79f)*.5f,3.80f+.066f*j,2.729f,
                  (end-1.78f)*.49f-.24f*std::abs(j),.012f,.015f,bronze);
        w.box(m.hardware,s*(end+.04f),3.8f,1.335f,.046f,.404f,1.344f,claret);
        for(int j=0;j<11;++j)
            face(m.lenses,w.at(s*(end+.09f),3.8f,.15f+j*.24f),-w.out*(.052f*s),up*.052f,ivory);
    }
    // Recessed ceiling panels with downlights outboard of the small canopy.
    w.box(m.fabric,0,3.376f,1.334f,end,.024f,1.344f,rail);
    const int cells=int(end/.65f);
    for(int i=0;i<cells;++i) {
        const float x=(i*2+1-cells)*end/cells;
        w.box(d,x,3.349f,1.39f,end/cells-.044f,.023f,1.168f,bronze*.46f);
        w.box(d,x,3.331f,1.39f,end/cells-.079f,.013f,1.123f,claret*.58f);
        for(float z : {.71f,2.027f}) {
            const Vec3 p=w.at(x,3.291f,z);
            tube(d,p,p+up*.053f,.164f,bronze,12);
            tube(m.lenses,p-up*.012f,p+up*.01f,.124f,ivory,12);
        }
    }
    // Street-side playbills use the original printed artwork without animation.
    for(int s : {-1,1}) {
        for(int j=0;j<2;++j) {
            float x=s*(2.72f+1.341f*j);
            w.box(d,x,1.308f,.193f,.644f,.827f,.082f,rail);
            w.box(d,x,1.308f,.277f,.597f,.782f,.024f,bronze);
            w.box(d,x,1.308f,.296f,.562f,.746f,.014f,cream*.82f);
            const int poster=(id+4*j+3*s)%CityScreen::posters;
            auto& panel=m.covers[poster/4];
            const size_t first=panel.verts.size();
            face(panel,w.at(x,1.308f,.313f),w.right*.521f,up*.697f,Vec3(1));
            for (int i=0;i<4;++i) {
                auto& v=panel.verts[first+i];
                v.uv[0]=.5f*(poster%2)+(i==1||i==2?.013f:.487f);
                v.uv[1]=.5f*((poster/2)%2)+(i>=2?.013f:.487f);
            }
            w.box(m.lenses,x,2.069f,.355f,.45f,.021f,.043f,ivory);
        }
        // Keep the clear width between the ropes wider than both door leaves.
        const float x=s*1.457f;
        for(float z : {.681f,1.871f}) {
            const Vec3 p=w.at(x,0,z);
            turned(d,p,bronze,{{.01f,.19f},{.057f,.171f},{.099f,.067f},
                   {.16f,.032f},{.841f,.032f},{.886f,.067f},{.907f,.036f}},12);
            FlowerGeometry::oval(d,p+up*.953f,up,.078f,.08f,bronze,10);
        }
        auto rope=[&](float t){return w.at(x,.884f-.917f*t*(1-t),.681f+1.19f*t);};
        for(int i=0;i<8;++i) tube(d,rope(i/8.f),rope((i+1)/8.f),.034f,Vec3(.39f,.007f,.019f),7);
        face(d,w.at(s*1.219f,.022f,1.289f),w.right*.017f,-w.out*.64f,bronze);
    }
    w.box(m.fabric,0,.012f,1.289f,1.292f,.009f,.646f,claret);
    // Edge-on the two-sided sign used to be a blank steel spine.
    const float blade=(half-1.7f)*w.right.x;
    w.box(m.hardware,blade,8,2.559f,.326f,4.61f,.047f,claret);
    for(int i=-2;i<=2;++i) {
        const float h=4.59f-.32f*std::abs(i);
        w.box(m.iron,blade+.126f*i,8,2.62f,.043f,h,.042f,bronze);
        w.box(m.lenses,blade+.126f*i,8,2.666f,.016f,h-.075f,.027f,ivory);
    }
    for(float s : {-1.f,1.f})
        w.box(m.hardware,blade,8+4.567f*s,1.306f,.714f,.069f,1.372f,bronze);
}

void screenFrame(Batches& m,const CityScreen& screen) {
    const Wall w{screen.center,cross(up,screen.normal),screen.normal};
    const float x=screen.width*.5f,y=screen.height*.5f;
    const Vec3 graphite(.027f,.034f,.041f);
    auto& d=m.details(w.origin);
    for(float s : {-1.f,1.f}) {
        w.box(m.hardware,s*(x+.071f),0,.004f,.069f,y+.14f,.065f,graphite);
        w.box(m.hardware,0,s*(y+.071f),.004f,x,.069f,.065f,graphite);
        face(d,w.at(s*(x+.112f),0,.071f),w.right*.011f,up*(y+.126f),silver*.71f);
        face(d,w.at(0,s*(y+.112f),.071f),w.right*x,up*.011f,silver*.71f);
        if(x<2) continue;
        for(float h=-y+.12f;h<y;h+=1.288f) {
            w.box(d,s*(x+.159f),h,-.248f,.035f,.325f,.247f,graphite);
            for(int i=-2;i<=2;++i)
                face(d,w.at(s*(x+.197f),h+.105f*i,-.249f),-w.out*(s*.193f),up*.016f,silver*.47f);
        }
    }
    if (x<2 || screen.center.y-y<4.79f) return;
    // Open-grate maintenance walk below the lower edge of the display.
    for (int i=0;i<7;++i)
        w.box(d,0,-y-.297f,-.231f+i*.122f,x+.22f,.038f,.044f,rail);
    w.box(m.hardware,0,-y-.293f,.537f,x+.255f,.082f,.047f,graphite);
    w.box(d,0,-y+.582f,.544f,x+.229f,.018f,.018f,rail);
    const int n=std::max(2,int(x*1.27f));
    for(int i=0;i<=n;++i) {
        const float u=(2.f*i/n-1)*(x+.217f);
        w.box(d,u,-y+.141f,.544f,.019f,.459f,.022f,rail);
        w.slope(d,u,-y-.912f,-.55f,-y-.322f,.49f,.044f,.041f,rail);
    }
}
