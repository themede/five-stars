// Physical dashboard components in seat-relative coordinates. Vehicle telemetry
// uses the two primary instruments and display built by dashboard().
void Design::fascia(Vec3 cluster, Vec3 screenP, bool instrumentsOnly) {
    Mesh &c=m.cabin, &trim=m.metal, &bright=m.glow;
    const auto& style=cockpitStyle(kind);
    const float h=cab.hip.y;
    const Vec3 edge=style.light;
    const bool wood=style.retro() || kind==CarKind::Regent;
    const Vec3 bezel=wood?polished:style.angular()?aluminium:graphite;
    auto vent=[&](Vec3 p,float r) {
        if(style.vent==Vent::Round || style.vent==Vent::Turbine || style.vent==Vent::Hex) {
            bool hex=style.vent==Vent::Hex;
            int count=hex?6:36;
            addCyl(c,p,p+Z*.063f,r*1.14f,rubber,count);
            disc(c,p-Z*.003f,Z*-1,r,shadow,count);
            sweepArc(p-Z*.006f,Z,Y,X,r,0,TWO_PI,count,.006f,.004f,polished,trim);
            if(style.vent==Vent::Turbine) {
                for(int j=0;j<9;++j) {
                    float a=TWO_PI*j/9;
                    Vec3 point=p+Vec3(std::cos(a)*r*.54f,std::sin(a)*r*.54f,-.009f);
                    addBox(trim,point,{r*.397f,.0021f,.004f},Quat::rotZ(a+.206f),aluminium);
                }
                disc(trim,p-Z*.014f,Z*-1,r*.28f,bezel,20);
            } else {
                for(int j=-2;j<=2;++j)
                    addBox(trim,p+Vec3(0,j*r*.281f,-.009f),{r*(.83f-.045f*j*j),.0018f,.0045f},flat,aluminium);
                pad(trim,p-Z*.014f,{.013f,.004f,.003f},.002f,polished);
            }
            return;
        }
        float width=style.vent==Vent::Box?.052f:.075f;
        float height=style.vent==Vent::Blade?.024f:.043f;
        pad(trim,p+Z*.016f,{width+.005f,height+.005f,.023f},.009f,bezel);
        pad(c,p,{width,height,.011f},.007f,shadow);
        for(int j=-2;j<=2;++j)
            addBox(trim,p+Vec3(0,j*height*.33f,-.012f),{width*.938f,.0015f,.0035f},flat,aluminium);
        addBox(trim,p-Z*.017f,{.014f,.003f,.005f},flat,polished);
    };
    auto auxiliary=[&](Vec3 p,float r,float angle){
        addCyl(c,p,p+Z*.10f,r+.007f,rubber,28);
        disc(c,p-Z*.002f,Z*-1,r,shadow);
        sweepArc(p-Z*.004f,Z,X,Y,r,0,TWO_PI,32,.004f,.003f,polished,trim);
        for(int i=-4;i<=4;++i) {
            const float a=i*.435f;
            addBox(bright,p+Vec3(std::sin(a)*r*.77f,std::cos(a)*r*.77f,-.005f),
                   {.0009f,.0035f,.0008f},Quat::rotZ(-a),i>2?red:pearl);
        }
        addBox(bright,p+Vec3(std::sin(angle)*r*.31f,std::cos(angle)*r*.31f,-.008f),
               {.0013f,r*.418f,.001f},Quat::rotZ(-angle),edge);
        disc(trim,p-Z*.011f,Z*-1,.004f,aluminium);
    };
    if(style.layout==Cluster::Five) {
        auxiliary(cluster+Vec3(-.205f,.011f,-.066f),.038f,-.57f);
        auxiliary(cluster+Vec3(.216f,.014f,-.066f),.042f,.63f);
        auxiliary(cluster+Vec3(.210f,-.066f,-.071f),.029f,-.21f);
    }
    if(style.layout==Cluster::Work) {
        // Truck and bus switch banks flank the main binnacle.
        for(int k=0;k<(commercialCab(kind)?7:4);++k) {
            Vec3 p=cluster+Vec3((k-3)*.036f,.098f,-.084f);
            pad(c,p,{.014f,.010f,.009f},.003f,graphite);
            addBox(bright,p-Z*.010f,{.008f,.002f,.001f},flat,k==0?red:k<3?amber:edge*.47f);
        }
    }
    if(style.angular()||style.layout==Cluster::Central) {
        // Recessed shift light rail, continuous instrument surround and
        // two separate banks of starter / mode switches.
        const Vec3 l=cluster+Vec3(0,.104f,-.113f);
        pad(c,l,{.101f,.010f,.008f},.005f,shadow);
        for(int k=-6;k<=6;++k)
            addBox(bright,l+Vec3(k*.014f,0,-.009f),{.0045f,.003f,.001f},flat,
                   (k>3?red:k>0?amber:edge)*.51f);
        if(!instrumentsOnly) {
            for(float side:{-1.f,1.f}) {
                Vec3 p=screenP+Vec3(side*(.166f*style.display+.012f),.058f,-.012f);
                Vec3 q=p+Vec3(side*.028f,-.057f,0);
                addCyl(trim,p,q,.006f,polished,6);
                addCyl(trim,q,q+Vec3(-side*.036f,-.096f,0),.006f,polished,6);
            }
            for(int k=-3;k<=3;++k) {
                Vec3 p=screenP+Vec3(k*.032f,-.103f,-.018f);
                pad(c,p,{.013f,.020f,.014f},.005f,k?rubber:red);
                addCyl(trim,p-Z*.009f,p+Vec3(0,.017f,-.027f),.0037f,polished,8);
            }
        }
    }
    if(instrumentsOnly) return;
    // Make the trim meet the raised ends of the dash. The rail turns in
    // toward the doors and has a rolled lower edge and a narrow reveal.
    const Trim& decor=trimFor(kind);
    const float rise=decor.rise*.001f, half=decor.halfHeight*.001f;
    auto rail=[&](float u,float v){
        const float t=2*u-1;
        float lift=rise*t*t*(.35f+.65f*t*t);
        float wrap=std::fabs(t);
        return Vec3(t*W*.783f,h+.301f+lift+half*(2*v-1),
            .447f-.055f*wrap*wrap*wrap+.013f*sq(2*v-1));
    };
    size_t inlay=c.verts.size();
    patch(c,44,6,-Z,decor.inlay,rail);
    for(float v:{0.f,1.f}) {
        patch(c,44,2,v?Y:-Y,decor.inlay*.72f,[&](float u,float t){
            return rail(u,v)+Z*(.044f*t);
        });
        patch(trim,44,1,-Z,polished,[&](float u,float t){
            return rail(u,v)+Y*(.003f*(t-.5f))-Z*.002f;
        });
    }
    cover(c,inlay,decor.band);
    if(decor.band==Cover::Walnut || decor.band==Cover::Lacquer || decor.band==Cover::Carbon) {
        patch(bright,44,1,-Z,edge*.22f,[&](float u,float t){
            return rail(u,.015f)+Y*(.0016f*t)-Z*.0024f;
        });
    }
    if(style.vent==Vent::Ribbon) {
        for(int i=0;i<3;++i)
            addBox(trim,{0,h+.365f+.009f*i,.455f},{W*.77f,.0016f,.011f},flat,graphite);
        addBox(bright,{0,h+.355f,.441f},{W*.77f,.001f,.001f},flat,edge*.51f);
    } else {
        for(float side:{-1.f,1.f}) vent({side*W*.746f,h+.384f,.438f},.048f);
        if(style.vent==Vent::Turbine) {
            for(int i=-1;i<=1;++i)vent({.05f+.112f*i,h+.522f,.530f},.043f);
        } else if(style.angular()||style.retro()) {
            for(float side:{-1.f,1.f})
                vent({.028f+side*.074f,h+(style.retro()?.458f:.505f),.523f},.049f);
        } else vent({.298f,h+.392f,.466f},.052f);
    }
    if(style.retro()) {
        // Knurled radio controls and a thin, backlit tuning scale.
        Vec3 radio=screenP-Y*.075f;
        pad(trim,radio,{.129f,.031f,.026f},.007f,polished);
        pad(c,radio-Z*.026f,{.089f,.019f,.003f},.002f,rubber);
        for(int i=-12;i<=12;++i)
            addBox(bright,radio+Vec3(.0066f*i,.006f,-.030f),{.00065f,i%3?.003f:.006f,.0006f},flat,Vec3(.77f,.42f,.13f));
        addBox(bright,radio+Vec3(.027f,0,-.031f),{.001f,.015f,.0007f},flat,red);
        for(float side:{-1.f,1.f}) {
            Vec3 p=radio+X*(side*.108f);
            addCyl(c,p,p-Z*.048f,.016f,graphite,20);
            sweepArc(p-Z*.047f,Z,X,Y,.014f,0,TWO_PI,20,.002f,.002f,polished,trim);
        }
    }
    if(style.digital()) {
        const bool tablet=style.layout==Cluster::Tablet;
        Vec3 panel=tablet?screenP-Y*.133f:Vec3(.032f,h+.355f,.427f);
        pad(c,panel+Z*.008f,{.147f*style.display,tablet?.153f:.104f,.028f},.012f,shadow);
        if(!tablet) {
            // A pair of physical temperature selectors above the audio bank.
            for(float sign:{-1.f,1.f}) {
                Vec3 p=panel+Vec3(sign*.063f,.052f,-.022f);
                addCyl(trim,p,p-Z*.016f,.025f,graphite,28);
                sweepArc(p-Z*.017f,Z,Y,X,.026f,-2.30f,2.30f,28,.0016f,.0018f,sign>0?red:cyan,bright);
            }
            addBox(bright,panel+Vec3(0,.050f,-.024f),{.002f,.03f,.001f},flat,edge*.34f);
        }
        for(int i=0;i<4;++i) {
            float width=(.08f+.017f*(i%3))*style.display;
            Vec3 line=panel+Vec3(0,-.023f*i,-.022f);
            addBox(bright,line,{width,.0018f,.0006f},flat,edge*.54f);
            disc(bright,line+X*((i-1.5f)*.023f)-Z*.002f,Z*-1,.005f,pearl);
        }
    }
    if(kind==CarKind::Regent || kind==CarKind::Riviera) {
        auxiliary({.319f,h+.413f,.437f},.038f,.88f);
        for(float side:{-1.f,1.f})vent({.319f+side*.115f,h+.415f,.453f},.041f);
    }
}
