// Bezel and graphics around live telemetry. Draw in millimetres on
// the face of the console, before the model-specific display scaling.
static void readoutPanel(CarBody::CityModel& model, CarKind kind, Vec3 p) {
    const auto& style=cockpitStyle(kind);
    const Vec3 bg(.005f,.010f,.016f), shade(.018f,.025f,.034f), light=style.light;
    auto& c=model.cabin;
    auto& lit=model.glow;
    auto& metal=model.metal;
    auto xy=[&](float x,float y,float z=-32.f) {return p+Vec3(x,y,z)*.001f;};
    auto stripe=[&](float x,float y,float width,float height,Vec3 color,float a=0) {
        addBox(lit,xy(x,y),Vec3(width,height,.64f)*.0005f,Quat::rotZ(a),color);
    };
    auto screen=[&](float w,float h,float r,Vec3 surround) {
        pad(c,xy(0,0,0),{w+.011f,h+.010f,.027f},r,surround);
        pad(metal,xy(0,0,-24),{w+.004f,h+.004f,.004f},.003f,graphite);
        addBox(lit,xy(0,0,-29),{w,h,.0018f},flat,bg);
    };
    auto ring=[&](float x,float y,float r,int n,Vec3 color) {
        sweepArc(xy(x,y,-32),Z,Y,X,r*.001f,-2.34f,2.34f,n,.0006f,.002f,color,lit);
    };
    auto switchBank=[&](float x,float y,int count,float step,bool vertical) {
        for(int j=0;j<count;++j){
            Vec3 pos=xy(x+(vertical?0:j*step),y+(vertical?j*step:0),-22);
            pad(c,pos,{.016f,.011f,.009f},.003f,graphite);
            addBox(lit,pos-Z*.010f,{.006f,.0012f,.0005f},flat,j==0?red:light*.52f);
        }
    };
    // Two deep analogue recesses in an oval binnacle.
    if(kind==CarKind::Hatchback || kind==CarKind::Comet || kind==CarKind::Saetta) {
        for(int i=0;i<2;++i) {
            float r=i?.074f:.091f;
            Vec3 face=xy(i?93.f:-53.f,4,-30);
            addCyl(c,face,face+Z*.075f,r,shadow,48);
            disc(lit,face-Z*.001f,-Z,r-.005f,bg,44);
            sweepArc(face,Z,Y,X,r-.003f,0,TWO_PI,48,.004f,.004f,polished,metal);
            ring(i?93.f:-53.f,4,(r-.013f)*1000,36,light);
        }
        lcdLegend(lit,xy(-66,-29),flat,"KM/H",2.3f,light);
    } else if(style.retro()) {
        // Early cars get a smoked trip window and a mechanical radio below.
        screen(.136f,.067f,.006f,kind==CarKind::Luft75?shadow:style.hide*.7f);
        for(int i=-2;i<=2;++i) stripe(28,i*14.f,1.9f,10,light*.61f);
        for(float s:{-1.f,1.f}) {
            Vec3 cap=xy(153*s,0,-13);
            addCyl(c,cap,cap+Z*.035f,.017f,rubber,24);
            disc(metal,cap-Z*.001f,-Z,.011f,graphite,24);
        }
        lcdLegend(lit,xy(-63,-28),flat,"KM/H",2.4f,light);
    } else if(style.layout==Cluster::Work || kind==CarKind::SUV || kind==CarKind::Summit) {
        const bool bus=kind==CarKind::CityBus;
        const float width=bus?.201f:kind==CarKind::BoxTruck?.175f:.142f;
        screen(.127f,.066f,.008f,graphite);
        pad(c,xy(0,0,13),{width,.099f,.031f},.011f,rubber);
        for(float side:{-1.f,1.f}) {
            if(width>.15f) switchBank(side*(width*1000-22),-47,4,31,true);
            else {
                Vec3 knob=xy(side*157,0,-32);
                addCyl(c,knob,knob+Z*.049f,.021f,shadow,20);
                sweepArc(knob,Z,X,Y,.018f,0,TWO_PI,24,.003f,.002f,aluminium,metal);
                addBox(lit,knob-Z*.002f,{.0015f,.009f,.0007f},flat,light);
            }
        }
        switchBank(-107,-82,bus?8:6,bus?31.f:43.f,false);
        stripe(25,1,1.6f,104,light*.35f);
        lcdLegend(lit,xy(-62,-30),flat,"KM/H",2.3f,light);
    } else if(style.angular() || style.layout==Cluster::Central) {
        const bool squared=style.rim==Rim::Square;
        const int edges=squared?8:6;
        Vec3 pivot=xy(76,4,-24);
        pad(c,xy(-48,0,0),{.101f,.083f,.027f},.016f,shadow);
        addBox(lit,xy(-48,0,-29),{.088f,.069f,.0017f},flat,bg);
        addCyl(c,pivot,pivot+Z*.065f,.086f,shadow,edges);
        disc(lit,pivot-Z*.006f,-Z,.071f,shade,edges);
        sweepArc(pivot-Z*.004f,Z,X,Y,.076f,0,TWO_PI,edges,.003f,.003f,graphite,metal);
        ring(78,6,51,edges,light);
        lcdLegend(lit,xy(-66,-28),flat,"KM/H",2.5f,light);
        for(float side:{-1.f,1.f}) for(int i=0;i<5;++i)
            stripe(-43+side*76,i*12.f-14,6,9,(i==4?red:light)*.62f);
    } else if(style.digital()) {
        if(style.layout==Cluster::Tablet) screen(.136f,.081f,.008f,shadow);
        stripe(22,5,1.5f,75,light*.38f);
        lcdLegend(lit,xy(-57,-25),flat,"KM/H",1.73f,pearl);
        ring(82,6,39,32,light*.62f);
    } else {
        const bool touring=kind==CarKind::Sedan || kind==CarKind::Regent;
        screen(touring?.177f:.144f,.079f,touring?.009f:.023f,rubber);
        if(touring) for(float s:{-1.f,1.f}) {
            stripe(s*133,3,1,113,light*.46f);
            for(int j=-2;j<=2;j++) stripe(s*150,22.f*j,11,2.5f,light*.62f);
        }
        ring(-45,3,62,36,light*.35f);
        ring(81,6,47,28,light);
        lcdLegend(lit,xy(-59,-26),flat,"KM/H",1.9f,light);
        if(!touring) for(float s:{-1.f,1.f})switchBank(s*163,-47,4,31,true);
    }
    if(!style.retro()) stripe(0,62,234,4,light*.11f);
}
