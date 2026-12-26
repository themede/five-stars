// Riviera. A low, continuous leather crash pad with the instrument pack set
// into a separate hood. Dimensions in metres above the road, +Z forward.
namespace riviera {
const Vec3 espresso(.062f,.033f,.021f),brown(.142f,.063f,.031f),saddle(.55f,.264f,.112f);
const Vec3 seam(.305f,.120f,.043f),piping(.72f,.409f,.18f),leatherBlack(.033f,.027f,.024f);
const Vec3 enamel(.005f,.009f,.014f),satin(.27f,.30f,.335f),chrome(.47f,.51f,.57f);
const Vec3 amberInk(.98f,.37f,.066f),dialInk(.006f,.008f,.009f);

void line(Mesh& mesh,Vec3 n,Vec3 a,Vec3 b,float width,Vec3 color) {
    const Vec3 d=normalizeSafe(cross(n,b-a),Y)*width;
    patch(mesh,1,1,n,color,[&](float u,float v){return lerp(a,b,u)+d*(v-.5f);});
}

void wheel(Mesh& w) {
    // The axis faces the driver in steering space. Thicken the grips at
    // nine and three while keeping their centres on the hand IK circle.
    auto grip=[](float a,float t,float extra) {
        Vec3 r=Y*std::cos(a)+X*std::sin(a);
        float f=bell((std::fabs(std::cos(a))-.09f)*5);
        return r*(.169f+(.0145f+.0025f*f+extra)*std::cos(t))
              +Z*((.018f+.003f*f+extra)*std::sin(t));
    };
    for(int j=0;j<14;j++)for(int i=0;i<8;i++) {
        float a=TWO_PI*(i+.5f)/8,t=TWO_PI*(j+.5f)/14;
        Vec3 out=(Y*std::cos(a)+X*std::sin(a))*std::cos(t)+Z*std::sin(t);
        patch(w,14,1,out,leatherBlack,[&](float u,float v){return grip((i+u)*TWO_PI/8,(j+v)*TWO_PI/14,0);});
    }
    for(int i=0;i<156;i++) {
        float a=i*TWO_PI/156;
        line(w,Z,grip(a,2.34f,.0011f),grip(a+.026f,2.38f,.0011f),.0013f,brown);
    }
    // Three dished spokes: flare at the hub and disappear into the rim.
    for(float angle:{PI,1.69f,-1.69f}) {
        const Vec3 dir=X*std::sin(angle)+Y*std::cos(angle),side=cross(dir,Z);
        auto blade=[&](float u,float v,float depth) {
            return dir*(.024f+.142f*u)+side*((2*v-1)*(.015f+.017f*sq(1-u)))
                 +Z*(depth+.021f*(1-u));
        };
        size_t start=w.verts.size();
        for(float k:{-1.f,1.f}) {
            patch(w,12,2,Z*k,graphite,[&](float u,float v){return blade(u,v,k*.004f);});
            patch(w,12,1,side*k,shadow,[&](float u,float v){return blade(u,k>0?1.f:0.f,(v-.5f)*.008f);});
        }
        cover(w,start,Cover::Brushed);
        line(w,Z,blade(.32f,.5f,.0043f),blade(.84f,.5f,.0043f),.009f,enamel);
        for(float t:{.32f,.84f}) disc(w,blade(t,.5f,.0046f),Z,.0045f,enamel,14);
        addCyl(w,dir*.142f,dir*.164f,.019f,leatherBlack,16);
    }
    addCyl(w,-Z*.036f,Z*.027f,.056f,leatherBlack,44);
    disc(w,Z*.027f,Z,.056f,shadow,44);
    sweepArc(Z*.028f,Z,X,Y,.050f,0,TWO_PI,48,.002f,.0015f,satin,w);
    for(int i=0;i<6;i++) {
        float a=TWO_PI*i/6;
        Vec3 p=Z*.028f+(X*std::sin(a)+Y*std::cos(a))*.041f;
        disc(w,p,Z,.0043f,chrome,12);
        disc(w,p+Z*.0005f,Z,.0023f,enamel,6);
    }
    addCyl(w,Z*.027f,Z*.038f,.032f,enamel,40);
    disc(w,Z*.038f,Z,.032f,leatherBlack,40);
    disc(w,Z*.0386f,Z,.0205f,{.94f,.49f,.036f},40);
    sweepArc(Z*.0389f,Z,X,Y,.018f,0,TWO_PI,40,.0004f,.0006f,brown,w);
    // An italic R for Riviera. Local +X on the wheel is the driver's left.
    auto stroke=[&](float x,float y,float u,float v) {
        line(w,Z,{-(x+y*.19f)*.001f,y*.001f,.0393f},{-(u+v*.19f)*.001f,v*.001f,.0393f},.0035f,shadow);
    };
    stroke(-6,-10,-6,11);stroke(-6,9,4,9);stroke(3,9,7,5);
    stroke(7,6,7,2);stroke(7,3,3,-1);stroke(4,-1,-6,-1);stroke(0,0,8,-10);
}

void instruments(CarBody::CityModel& m,Vec3 origin,CarKind kind) {
    auto& c=m.cabin;
    const Quat rake=Quat::rotX(CarBody::kRivieraRake);
    const Vec3 up=rotate(rake,Y),out=rotate(rake,-Z);
    auto face=[&](float x,float y,float z=0.f){return origin+X*x+up*y+out*z;};
    pad(c,face(0,0,-.065f),{.229f,.086f,.089f},.024f,espresso,rake);
    pad(c,face(0,0,.021f),{.216f,.074f,.007f},.006f,shadow,rake);
    pad(c,face(0,0,.026f),{.210f,.069f,.003f},.002f,leatherBlack,rake);
    // Deep visor with downturned corners, contrasting rolled seam and
    // a soft return over both ends of the instrument panel.
    auto brow=[&](float u,float v) {
        float t=2*u-1,edge=std::pow(t,8.f);
        return face(.233f*t,.123f-.050f*edge-.036f*v,.082f-.243f*v-.025f*t*t);
    };
    patch(c,36,6,Y,espresso,brow);
    patch(c,36,4,out,espresso,[&](float u,float v){
        return brow(u,0)-up*(v*.022f)+out*(.004f*std::sin(v*PI));
    });
    patch(c,36,4,-Y,shadow,[&](float u,float v){return brow(u,v)-up*.022f;});
    for(int i=0;i<36;i++) {
        Vec3 a=brow(i/36.f,0)-up*.016f+out*.003f;
        Vec3 b=brow((i+1)/36.f,0)-up*.016f+out*.003f;
        addCyl(c,a,b,.0014f,brown,6);
        line(c,out,a+out*.002f,lerp(a,b,.7f)+out*.002f,.0011f,piping);
    }
    patch(c,36,3,out,leatherBlack,[&](float u,float v) {
        return lerp(brow(u,.18f)-up*.022f,face((2*u-1)*.226f,.051f,.024f),v);
    });
    for(float side:{-1.f,1.f})
        pad(c,face(side*.222f,-.003f,-.005f),{.012f,.073f,.052f},.010f,espresso,rake);

    auto& b=m.glow;
    const auto scale=CarBody::gaugeScale(kind);
    const float redline=carSpec(kind).engine.redlineRpm/scale.rpm;
    const float sweep=CarBody::kRivieraSweep;
    for(int i=0;i<2;i++){
        const float side=i?1.f:-1.f;
        const Vec3 center=face(side*.076f,.002f,.031f);
        disc(b,center,out,.058f,dialInk,60);
        sweepArc(center+out*.001f,out,up,X,.059f,0,TWO_PI,64,.004f,.0032f,enamel,c);
        sweepArc(center+out*.003f,out,up,X,.056f,0,TWO_PI,64,.0012f,.0011f,satin,m.metal);
        m.dial[i]=center+out*.006f;
        for(int j=0;j<=40;j++){
            float a=(2.f*j/40-1)*sweep;
            Vec3 r=X*std::sin(a)+up*std::cos(a);
            bool major=j%5==0;
            Vec3 color=i&&j>=40*redline?red:amberInk;
            Vec3 p=center+out*.0017f;
            line(b,out,p+r*.053f,p+r*(major?.046f:.050f),major?.0016f:.00082f,color);
            if(!major)continue;
            int number=j*(i?scale.rpm/1000:scale.speed)/40;
            int count=number>99?3:number>9?2:1;
            for(int k=0;k<count;k++,number/=10) {
                Mesh glyph;
                CarBody::buildDashGlyph(number%10,glyph);
                uint32_t base=uint32_t(b.verts.size());
                for(auto v:glyph.verts) {
                    v.pos=p+r*.037f+X*(.0059f*(.5f*(count-1)-k))+rotate(rake,v.pos*.145f);
                    v.col=color;
                    v.nrm=out;
                    b.verts.push_back(v);
                }
                for(auto k:glyph.idx)b.idx.push_back(k+base);
            }
        }
        if(i)sweepArc(center+out*.002f,out,up,X,.054f,(2*redline-1)*sweep,sweep,16,.0005f,.0014f,red,b);
        lcdLegend(b,center-up*.017f-X*(i?.006f:.009f)+out*.002f,rake,i?"RPM":"KM/H",1.16f,amberInk);
        disc(c,center+out*.008f,out,.007f,shadow,24);
        disc(c,center+out*.0085f,out,.0032f,satin,18);
    }
    addBox(m.needle,{0,.019f,0},{.00125f,.030f,.00055f},flat,Vec3(1));
    m.readout=face(0,-.029f,.036f);
    pad(c,face(0,-.029f,.031f),{.022f,.013f,.003f},.002f,enamel,rake);
    pad(c,face(0,.027f,.031f),{.011f,.013f,.003f},.002f,enamel,rake);
}

// Small, fixed auxiliary instruments; the two large gauges are driven by
// the powertrain. Clock hands and sender needles use the same painted scale.
void auxiliary(CarBody::CityModel& m,Vec3 p,Quat q,float angle,float r) {
    const Vec3 up=rotate(q,Y),out=rotate(q,-Z);
    sweepArc(p,out,up,X,r,0,TWO_PI,36,.003f,.0023f,enamel,m.cabin);
    disc(m.glow,p,out,r-.001f,dialInk,32);
    for(int j=0;j<=12;j++){
        float a=(j-6)*.31f;
        Vec3 dir=X*std::sin(a)+up*std::cos(a);
        line(m.glow,out,p+out*.001f+dir*(r*.87f),p+out*.001f+dir*(r*(j%3?.75f:.65f)),.00115f,
             j>10?red:amberInk);
    }
    Vec3 d=up*std::cos(angle)+X*std::sin(angle);
    line(m.glow,out,p+out*.002f-d*.004f,p+out*.002f+d*(r*.72f),.0017f,red);
    disc(m.cabin,p+out*.003f,out,.0035f,satin,12);
    if(r>.030f) {
        // Oil can and fuel-pump pictograms on the centre pair.
        auto icon=[&](float x,float y,float u,float v){
            Vec3 o=p+out*.001f-up*.016f;
            line(m.glow,out,o+(X*x+up*y)*.001f,o+(X*u+up*v)*.001f,.0013f,amberInk);
        };
        if(angle<0){
            icon(-6,1,3,1);icon(-5,1,-4,-4);icon(-4,-4,2,-4);
            icon(2,-4,7,3);icon(7,3,9,2);icon(-1,1,-1,4);icon(-4,4,2,4);
        } else {
            icon(-5,-5,-5,5);icon(-5,5,1,5);icon(1,5,1,-5);
            icon(-7,-5,3,-5);icon(-5,0,1,0);icon(1,1,5,-3);icon(5,-3,5,3);icon(5,3,3,5);
        }
    }
}

void console(CarBody::CityModel& m,float g) {
    Mesh& c=m.cabin;
    // The raised tunnel is broad enough for the gated lever and a row
    // of rocker switches on the passenger side. Round over the leather lips.
    pad(c,{0,g+.293f,.083f},{.137f,.129f,.554f},.032f,saddle);
    pad(c,{0,g+.411f,.082f},{.128f,.021f,.531f},.018f,espresso);
    for(float sign:{-1.f,1.f}) {
        addCyl(c,{sign*.122f,g+.424f,-.39f},{sign*.122f,g+.424f,.414f},.004f,seam,10);
        pad(c,{sign*.131f,g+.347f,.172f},{.010f,.057f,.298f},.009f,brown);
    }
    pad(c,{0,g+.446f,-.169f},{.116f,.031f,.198f},.023f,saddle);
    pad(c,{0,g+.437f,.194f},{.112f,.006f,.152f},.005f,leatherBlack);
    // Cut the gate from individual webs. The shaft clears the plate in
    // all six gears, neutral and reverse, including the dead end below R.
    Vec3 gate=CarBody::rivieraGate(g);
    float dx=CarBody::kGateSpacing, dz=CarBody::kGateThrow;
    pad(c,gate,{.065f,.004f,.066f},.003f,enamel);
    for(float side:{-1.f,1.f}){
        addBox(c,gate+Vec3(0,.006f,side*(dz+.014f)),{.063f,.003f,.007f},flat,chrome);
        addBox(c,gate+Vec3(side*.053f,.006f,0),{.010f,.003f,dz+.007f},flat,chrome);
        for(int i=-1;i<=1;i++)
            addBox(c,gate+Vec3(dx*i,.006f,side*(dz*.5f+.007f)),{dx*.5f-.007f,.003f,dz*.5f},flat,chrome);
        for(float k:{-1.f,1.f})disc(c,gate+Vec3(side*.054f,.0093f,k*.044f),Y,.0034f,shadow,10);
    }
    addBox(c,gate+Vec3(-1.5f*dx,.006f,-dz*.5f-.007f),{.007f,.003f,dz*.5f},flat,chrome);
    Mesh& stick=m.lever;
    addCyl(stick,-Y*.012f,Y*.137f,.0056f,chrome,18);
    addCyl(stick,Y*.106f,Y*.129f,.010f,enamel,22);
    addSphere(stick,Y*.144f,.031f,enamel,32,18);
    const Vec3 top=Y*.144f+normalize(Y-Z)*.0308f;
    disc(stick,top,normalize(Y-Z),.012f,shadow,24);
    const Vec3 rise=normalize(Y+Z)*.006f;
    for(int i=-1;i<=1;i++) {
        Vec3 p=top+X*(i*.006f)+normalize(Y-Z)*.0003f;
        line(stick,normalize(Y-Z),p-rise,p+rise,.0011f,pearl);
    }
    line(stick,normalize(Y-Z),top-X*.006f+Y*.0005f,top+X*.006f+Y*.0005f,.0012f,pearl);
    for(int i=0;i<4;i++) {
        Vec3 p(.071f,g+.452f,.098f+i*.050f);
        pad(c,p,{.019f,.008f,.021f},.004f,shadow,Quat::rotX(.142f));
        line(m.glow,Y,p+Vec3(-.008f,.009f,0),p+Vec3(.008f,.009f,0),.002f,i==1?red:amberInk*.4f);
    }
    // Raked auxiliary panel and period push-button radio, below the vents.
    const Quat angle=Quat::rotX(.547f);
    const Vec3 n=rotate(angle,-Z),up=rotate(angle,Y),bank(0,g+.533f,.407f);
    auto control=[&](float x,float y,float z){return bank+X*x+up*y+n*z;};
    pad(c,control(0,0,-.059f),{.140f,.142f,.058f},.016f,saddle,angle);
    pad(c,control(0,0,.003f),{.118f,.124f,.009f},.006f,leatherBlack,angle);
    for(float side:{-1.f,1.f}){
        pad(c,control(side*.130f,0,.001f),{.009f,.134f,.010f},.008f,saddle,angle);
        auxiliary(m,control(side*.057f,.069f,.014f),angle,side*.7f,.042f);
        for(int j=0;j<4;j++){
            Vec3 p=control(side*(.009f+j*.013f),.011f,.013f);
            line(m.glow,n,p-X*.0045f,p+X*.0045f,.005f,j==0?red*.38f:amberInk*.40f);
        }
    }
    pad(c,control(0,-.036f,.016f),{.105f,.031f,.005f},.003f,shadow,angle);
    pad(c,control(0,-.025f,.022f),{.058f,.010f,.002f},.001f,enamel,angle);
    for(int j=-8;j<=8;j++) {
        Vec3 p=control(j*.006f,-.022f,.025f);
        line(m.glow,n,p,p-up*(j%4?.004f:.009f),.001f,j==2?red:amberInk*.56f);
    }
    for(int i=-3;i<=3;i++)
        pad(c,control(i*.016f,-.051f,.026f),{.007f,.007f,.004f},.002f,enamel,angle);
    for(float side:{-1.f,1.f}) {
        Vec3 p=control(side*.080f,-.035f,.037f);
        addCyl(c,p-n*.017f,p,.017f,satin,20);
        disc(c,p,n,.017f,shadow,24);
        line(c,n,p+n*.0004f,p+n*.0004f+up*.011f,.0016f,pearl);
        for(int j=0;j<3;j++) {
            p=control(side*(.021f+.033f*j),-.094f,.019f);
            pad(c,p,{.014f,.016f,.009f},.005f,shadow,angle);
            line(m.glow,n,p+n*.010f-X*.004f,p+n*.010f+X*.004f,.002f,j==1?red*.6f:amberInk*.51f);
        }
    }
}

void seat(Mesh& c,Vec3 hip) {
    const Quat recline=Quat::rotX(-.23f);
    const Vec3 base=hip+Vec3(0,-.103f,.125f);
    const Vec3 back=hip+Vec3(0,.241f,-.196f);
    pad(c,base,{.223f,.068f,.249f},.044f,seam);
    pad(c,back,{.215f,.282f,.059f},.049f,saddle,recline);
    for(float side:{-1.f,1.f}) {
        pad(c,base+Vec3(side*.164f,-.081f,0),{.014f,.015f,.222f},.005f,shadow);
        pad(c,base+Vec3(side*.182f,.058f,.027f),{.049f,.076f,.226f},.044f,saddle,Quat::rotX(-.081f));
        pad(c,back+Vec3(side*.182f,-.022f,.054f),{.053f,.242f,.082f},.048f,saddle,recline);
        Vec3 post=hip+Vec3(side*.072f,.502f,-.25f);
        addCyl(c,post,post+Vec3(0,.072f,-.012f),.006f,satin,10);
        addCyl(c,base+Vec3(side*.148f,.109f,-.124f),base+Vec3(side*.148f,.137f,.211f),.0025f,piping,8);
    }
    pad(c,hip+Vec3(0,.610f,-.266f),{.145f,.098f,.070f},.048f,saddle,recline);
    // Pleats across the cushion and back have a shallow crown and piping.
    for(int j=0;j<7;j++){
        pad(c,base+Vec3(0,.072f+.004f*j,-.145f+.056f*j),{.144f,.032f,.0276f},.013f,saddle);
        pad(c,back+rotate(recline,{0,-.19f+.063f*j,.048f}),{.146f,.0307f,.043f},.014f,saddle,recline);
    }
}

void door(Mesh& panel,float side,float g,float rear,float front) {
    const Vec3 in=-X*side;
    auto point=[&](float z,float y,float offset) {
        return Vec3(side*(.743f-.015f*z-offset),g+y,z);
    };
    const float len=front-rear,mid=(rear+front)*.5f;
    size_t start=panel.verts.size();
    pad(panel,point(mid,.535f,0),{.023f,.280f,len*.497f},.021f,saddle);
    // Recessed stitched pleats behind the long pull handle.
    for(int i=0;i<15;i++){
        float z=rear+(.11f+.051f*i)*len;
        pad(panel,point(z,.556f,.025f),{.010f,.127f,.025f*len},.0095f,saddle,Quat::rotX(-.13f));
    }
    pad(panel,point(mid,.773f,.007f),{.035f,.044f,len*.496f},.027f,espresso);
    patch(panel,6,1,Y,espresso,[&](float u,float v){
        return point(rear+u*len,.810f-.010f*u,.018f-v*.074f);
    });
    pad(panel,point(mid,.725f,.028f),{.011f,.011f,len*.480f},.005f,brown);
    addCyl(panel,point(rear+.047f,.708f,.036f),point(front-.047f,.708f,.036f),.002f,piping,8);
    pad(panel,point(mid,.471f,.059f),{.061f,.034f,len*.328f},.028f,saddle);
    const float z=front-.347f;
    pad(panel,point(z,.548f,.084f),{.024f,.022f,.139f},.018f,espresso,Quat::rotX(-.619f));
    pad(panel,point(z+.110f,.619f,.060f),{.042f,.032f,.052f},.023f,brown);
    pad(panel,point(z-.112f,.477f,.065f),{.041f,.031f,.052f},.021f,brown);
    cover(panel,start,Cover::Hide);
    start=panel.verts.size();
    const Vec3 latch=point(z-.055f,.657f,.041f);
    pad(panel,latch,{.008f,.023f,.080f},.006f,enamel);
    cover(panel,start,Cover::Polymer);
    start=panel.verts.size();
    addCyl(panel,latch+in*.009f-Z*.058f,latch+in*.014f+Z*.045f,.008f,satin,10);
    cover(panel,start,Cover::Brushed);
}
} // namespace riviera

void Design::rivieraCabin() {
    using namespace riviera;
    auto& c=m.cabin;
    const size_t lining=c.verts.size();
    surround(true);
    for(size_t i=lining;i<c.verts.size();++i)
        if(c.verts[i].pos.y<g+.91f) c.verts[i].col=espresso;
    addBox(c,{0,g+.145f,.215f},{.734f,.010f,.645f},flat,espresso);
    wheel(m.steering);
    console(m,g);
    const Vec3 cluster(cab.wheelHub.x,g+.708f,.570f);
    instruments(m,cluster,kind);
    const Quat rake=Quat::rotX(CarBody::kRivieraRake);
    const Vec3 up=rotate(rake,Y),out=rotate(rake,-Z);
    const Vec3 axis=rotate(cab.wheelRot,Z);
    addCyl(c,cab.wheelHub,cab.wheelHub-axis*.292f,.034f,shadow,28);
    addCyl(c,cab.wheelHub-axis*.062f,cab.wheelHub-axis*.157f,.051f,leatherBlack,28);
    for(float sign:{-1.f,1.f}){
        auxiliary(m,cluster+X*(.172f*sign)+out*.032f,rake,sign*.42f,.028f);
        Vec3 tip=cab.wheelHub+Vec3(sign*.177f,.003f,.078f);
        addCyl(c,cab.wheelHub-axis*.102f,tip,.006f,satin,12);
        addCyl(c,tip-X*(sign*.050f),tip,.013f,shadow,14);
        disc(c,tip,X*sign,.013f,leatherBlack,14);
        for(int k=1;k<=4;k++)
            addCyl(c,tip-X*(sign*.005f*k),tip-X*(sign*(.005f*k+.002f)),.014f,graphite,14);
        seat(c,{std::fabs(cab.hip.x)*sign,cab.hip.y,cab.hip.z});
        Mesh& card=m.panel[sign<0?PanelDoorL:PanelDoorR];
        float lo=1,hi=-1;
        for(auto& v:card.verts){lo=std::min(lo,v.pos.z);hi=std::max(hi,v.pos.z);}
        door(card,sign,g,lo+.009f,hi-.009f);
        // Inner posts connect the roof lining to the actual windscreen
        // corners on this very shallow, wide greenhouse.
        patch(c,16,5,Vec3(-sign,-.2f,-.5f),espresso,[&](float u,float v){
            return Vec3(sign*(.506f+.184f*u+.075f*v+.023f*std::sin(PI*u)),
                        g+1.163f-.342f*u-.018f*v,.331f+.635f*u-.061f*v-.045f*std::sin(PI*v));
        });
        patch(c,10,2,Vec3(-sign,0,-1),shadow,[&](float u,float v){
            return Vec3(sign*(.496f+.238f*u),g+.877f-.015f*u-.123f*v,1.187f-.281f*u);
        });
        patch(c,6,4,Vec3(-sign,0,-.7f),espresso,[&](float u,float v){
            return Vec3(sign*(.648f+.125f*u),g+.806f+.019f*v,.484f+.508f*v-.112f*u);
        });
        patch(c,3,4,Vec3(-sign,0,-.7f),shadow,[&](float u,float v){
            return Vec3(sign*(.747f-.062f*u),g+.244f+.565f*v,.566f+.369f*u);
        });
        Vec3 foot(sign*.379f,g+.169f,.310f);
        size_t carpet=c.verts.size();
        pad(c,foot,{.223f,.006f,.354f},.004f,brown);
        cover(c,carpet,Cover::Cloth);
    }
    for(int i=0;i<3;i++) {
        Vec3 p=(i==2?cab.pedalGas:cab.pedalBrake)+Vec3(i==0?-.107f:0.f,.060f,.024f);
        addCyl(c,p,p+Vec3(0,.195f,.074f),.009f,shadow,8);
        pad(m.metal,p,{.035f,.048f,.010f},.008f,satin,rake);
        for(int j=-3;j<=3;j++) addBox(c,p+up*(j*.010f)+out*.011f,{.030f,.003f,.001f},rake,shadow);
    }
    // Curved top and lower roll share a common tangent along the padded
    // nose. The shelf wraps into both door caps at the base of the glass.
    auto dash=[&](float u,float v){
        float x=2*u-1;
        // Return the roll behind the binnacle. A full-width crash pad
        // would pass through both dials when viewed from the driver's eye.
        float recess=smooth((.250f-std::fabs(.735f*x-cluster.x))/.042f);
        return Vec3(.735f*x,g+.786f+.027f*v-.015f*x*x+.012f*std::sin(v*PI),
                    .478f+.565f*v-.092f*x*x+.224f*recess*(1-v));
    };
    patch(c,44,9,Y,espresso,dash);
    // Flush demister grilles follow the surface instead of floating
    // above the leather on the two different depths of the shelf.
    for(float side:{-1.f,1.f}) {
        auto slot=[&](float u,float v) {
            return dash(.5f+side*(.093f+.218f*u),.560f+v*.060f)+Y*.002f;
        };
        patch(c,24,2,Y,leatherBlack,slot);
        for(int i=0;i<27;i++)
            line(c,Y,slot((i+.15f)/27,.11f)+Y*.0005f,slot((i+.52f)/27,.89f)+Y*.0005f,.003f,shadow);
    }
    patch(c,44,12,-Z,espresso,[&](float u,float v){
        float a=v*PI;
        return dash(u,0)+Vec3(0,.064f*(std::cos(a)-1),-.033f*std::sin(a));
    });
    patch(c,44,1,-Z,brown,[&](float u,float v){
        return dash(u,0)+Vec3(0,-.128f-.021f*v,.009f);
    });
    patch(c,44,6,-Z,saddle,[&](float u,float v){
        return dash(u,0)+Vec3(0,-.149f-.183f*v,.026f+.013f*v-.010f*std::sin(PI*v));
    });
    patch(c,36,1,-Y,seam,[&](float u,float v){
        return dash(u,0)+Vec3(0,-.332f,.039f+.283f*v);
    });
    for(int j=0;j<44;j++) {
        Vec3 a=dash(j/44.f,0),b=dash((j+1)/44.f,0);
        Vec3 d(0,-.135f,.006f);
        addCyl(c,a+d,b+d,.003f,brown,8);
        for(int k=0;k<3;k++) {
            Vec3 p(0,-.029f,-.030f);
            line(c,-Z,lerp(a,b,k/3.f)+p,lerp(a,b,(k+.69f)/3.f)+p,.0015f,seam);
        }
    }
    // Rounded, recessed rectangular vents with a common surround.
    auto vent=[&](Vec3 p,float radius,int count,Quat rot) {
        Vec3 normal=rotate(rot,-Z),along=rotate(rot,X),vertical=rotate(rot,Y);
        pad(c,p,{radius,.047f,.020f},.014f,leatherBlack,rot);
        float step=(radius-.006f)*2/count;
        for(int i=0;i<count;i++){
            Vec3 a=p+along*((i+.5f-.5f*count)*step)+normal*.020f;
            pad(c,a,{step*.5f-.002f,.038f,.004f},.003f,enamel,rot);
            for(int j=-3;j<=3;j++)
                addBox(c,a+vertical*(.0093f*j)+normal*.006f,{step*.5f-.006f,.0013f,.004f},rot*Quat::rotX(.25f),graphite);
            pad(c,a+normal*.011f,{.011f,.003f,.004f},.002f,satin,rot);
        }
    };
    vent({0,g+.722f,.433f},.145f,3,Quat::rotX(.08f));
    for(float sign:{-1.f,1.f})
        vent({sign*.656f,g+.702f,.353f},.056f,1,Quat::rotY(.19f*sign));
    // The passenger glovebox follows the curved lower dash.
    pad(c,{.373f,g+.552f,.459f},{.208f,.076f,.017f},.015f,seam,Quat::rotY(.137f));
    pad(c,{.372f,g+.552f,.453f},{.204f,.072f,.015f},.013f,saddle,Quat::rotY(.137f));
    pad(c,{.378f,g+.591f,.432f},{.057f,.014f,.007f},.005f,espresso);
    pad(c,{.378f,g+.592f,.425f},{.041f,.004f,.003f},.002f,satin);
    // Inside mirror: ball joint and planar reflecting face on a thin rim.
    Vec3 mirror(0,g+1.084f,.368f);
    addCyl(c,mirror+Y*.023f,mirror+Vec3(0,.094f,.066f),.010f,shadow);
    pad(c,mirror+Vec3(0,.094f,.064f),{.036f,.013f,.041f},.010f,shadow,Quat::rotX(.32f));
    pad(c,mirror,{.122f,.038f,.018f},.013f,leatherBlack);
    patch(m.shell,1,8,-Z,{.39f,.52f,.63f},[&](float u,float v){
        float k=2*v-1;
        return mirror+Vec3((2*u-1)*(.115f-.005f*sq(k*k)),.031f*k,-.0185f);
    });
}
