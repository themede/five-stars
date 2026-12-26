// Late A80 instrument pack and trim fitted to the mirrored d316c7
// cockpit. CarPlay animates the needles, wheel and shifter in body metres.
namespace shiden {
namespace scale=CarBody::shiden;
using dialPrint::stroke;
using dialPrint::dialNumber;
const Vec3 ink(.004f,.005f,.007f), black(.014f,.016f,.020f), hide(.052f,.054f,.062f);
const Vec3 gunmetal(.116f,.129f,.155f), carbon(.029f,.033f,.038f), steel(.47f,.51f,.57f);
const Vec3 gloss(.009f,.012f,.016f), burgundy(.36f,.018f,.026f), stitch(.66f,.043f,.025f);
const Vec3 milk(.91f,.96f,.90f), orange(1,.28f,.043f), mint(.53f,1,.63f);
void steering(CarBody::CityModel& m,Vec3 hub,Quat rot) {
    Mesh& w=m.steering;
    // The rim and spokes are the donor wheel, already flattened to its
    // local frame. Mark the inner grip and finish the recessed horn cap.
    size_t start=w.verts.size();
    for(int i=0;i<152;i++) {
        float a=TWO_PI*i/152;
        if(std::fabs(std::sin(a))<.18f || std::sin(a)<-.97f)continue;
        auto seam=[](float t,float r){return (X*std::cos(t)+Y*std::sin(t))*r+Z*.0108f;};
        addCyl(w,seam(a,.151f),seam(a+.030f,.154f),.00113f,stitch,5);
    }
    cover(w,start,Cover::Cloth);
    for(int k=0;k<3;k++){
        float a=HALF_PI+k*TWO_PI/3;
        if(k>0)pad(w,Vec3(k==1?-.095f:.095f,.000f,.010f),{.025f,.010f,.005f},.004f,black);
        for(int j=0;j<2;j++){
            Vec3 p=(X*std::cos(a+j*PI/3)+Y*std::sin(a+j*PI/3))*.038f+Z*.022f;
            disc(w,p,Z,.0036f,steel,10);
            disc(w,p+Z*.0006f,Z,.0017f,ink,6);
        }
    }
    addCyl(w,-Z*.028f,Z*.021f,.044f,carbon,48);
    disc(w,Z*.021f,Z,.044f,black,48);
    sweepArc(Z*.021f,Z,X,Y,.043f,0,TWO_PI,56,.0022f,.0012f,steel,w);
    disc(w,Z*.023f,Z,.029f,gloss,44);
    sweepArc(Z*.023f,Z,X,Y,.029f,0,TWO_PI,48,.0021f,.0016f,steel,w);
    // Inlaid split S, drawn in the wheel frame with +X to the left.
    Vec3 path[]={{-.016f,.012f,.024f},{.006f,.012f,.024f},{.014f,.001f,.024f},
                 {-.014f,-.001f,.024f},{-.006f,-.012f,.024f},{.016f,-.012f,.024f}};
    for(int i=0;i<5;i++)stroke(w,Z,path[i],path[i+1],.004f,i==2?stitch:silver);
    Vec3 axis=rotate(rot,Z);
    Mesh& c=m.cabin;
    Vec3 col=hub-axis*.123f;
    addCyl(c,hub,col,.038f,black,28);
    addCyl(c,col,hub-axis*.371f,.043f,carbon,32);
    disc(c,col,axis,.043f,black,32);
    for(float s:{-1.f,1.f}){
        Vec3 tip=col+Vec3(.199f*s,.009f,.017f);
        addCyl(c,col,tip,.006f,black,18);
        addCyl(c,tip-X*(.033f*s),tip+X*(.026f*s),.013f,carbon,24);
        disc(c,tip+X*(.026f*s),X*s,.013f,black,20);
        for(int j=0;j<3;j++)sweepArc(tip+X*(j*.008f*s),X,Y,Z,.013f,0,TWO_PI,24,.001f,.0012f,graphite,c);
    }
}
void instruments(CarBody::CityModel& m,float g) {
    auto& c=m.cabin;
    auto& b=m.glow;
    Quat q=Quat::rotX(scale::rake);
    Vec3 n=rotate(q,-Z),up=rotate(q,Y);
    auto ray=[&](float a) {return up*std::cos(a)+X*std::sin(a);};
    m.dial[0]=scale::pivot(g,0);
    m.dial[1]=scale::pivot(g,1);
    m.readout=scale::window(m.dial[0]);
    Vec3 center=m.dial[1];
    auto panel=[&](float u,float v) {
        float x=2*u-1;
        return center+X*(x*.208f)+up*lerpf(-.103f,.112f-.066f*sq(x),v)-n*.017f;
    };
    patch(c,40,10,n,carbon,panel);
    for(float side:{0.f,1.f}) {
        patch(c,36,5,up*(2*side-1),black,[&](float u,float v){
            return panel(u,side)+n*(v*.052f);
        });
    }
    const float limit=carSpec(CarKind::Shiden).engine.redlineRpm;
    for(int i=0;i<3;i++) {
        bool tach=i==1;
        float radius=tach?.0595f:.0505f;
        Vec3 p=i==2?(scale::pivot(g,2)+scale::pivot(g,3))*.5f:m.dial[i];
        Vec3 dial=p-n*.003f;
        addCyl(c,p-n*.034f,p+n*.005f,radius+.006f,black,60);
        sweepArc(p+n*.003f,n,X,up,radius+.004f,0,TWO_PI,72,.004f,.0037f,graphite,c);
        sweepArc(p+n*.006f,n,X,up,radius+.002f,0,TWO_PI,72,.002f,.0019f,steel,m.metal);
        sweepArc(p+n*.001f,n,X,up,radius,0,TWO_PI,72,.0039f,.0015f,ink,c);
        disc(b,dial-n*.001f,n,radius,Vec3(.006f,.007f,.009f),64);
        auto at=[&](float x,float y){return dial+X*x+up*y;};
        if(i<2) {
            int marks=tach?8:9;
            for(int j=0;j<=marks*5;j++) {
                float t=j/float(marks*5);
                float a=scale::sweep*(2*t-1);
                Vec3 d=ray(a);
                bool warning=tach && t*scale::rpmMax>=limit;
                Vec3 col=warning?red:milk;
                stroke(b,n,dial+d*(radius-.004f),dial+d*(radius-(j%5?.008f:.013f)),j%5?.001f:.0024f,col);
                if(warning)stroke(b,n,dial+ray(a-2*scale::sweep/(5*marks))*(radius-.006f),
                                 dial+d*(radius-.006f),.0041f,red);
                if(!(j%5))dialNumber(b,q,dial+d*(tach?.039f:.032f),j/5*(tach?1:20),tach?.250f:.154f,col);
            }
            lcdLegend(b,at(-.008f,.014f),q,tach?"RPM":"MPH",1.59f,milk);
            if(tach){
                for(int j=0;j<4;j++)dialNumber(b,q,at((j-1.5f)*.005f,.025f),j?0:1,.106f,milk);
                for(float s:{-1.f,1.f})stroke(b,n,at(-.015f,.025f+s*.002f),at(-.011f,.025f-s*.002f),.001f,milk);
            } else lcdLegend(b,at(-.009f,-.010f),q,"KM/H",1.18f,mint);
            pad(b,scale::window(p)-n*.0025f,{tach?.011f:.017f,.009f,.001f},.0009f,
                tach?Vec3(.075f,.018f,.011f):Vec3(.021f,.052f,.033f),q);
        } else {
            // Two separate short pointers pivot on either side of the divider.
            stroke(b,n,at(-.042f,0),at(.042f,0),.0016f,steel);
            for(int k=0;k<2;k++){
                Vec3 o=scale::pivot(g,2+k)-n*.003f;
                float s=k?-1.f:1.f;
                for(int j=-4;j<=4;j++){
                    float a=j*.25f*scale::auxSweep;
                    Vec3 d=X*std::sin(a)+up*(s*std::cos(a));
                    Vec3 tint=(k?j==-4:j==4)?red:milk;
                    stroke(b,n,o+d*.040f,o+d*(j%2?.036f:.032f),j%2?.0011f:.002f,tint);
                }
                lcdLegend(b,at(-.040f,.013f*s+.003f),q,k?"E":"C",1.58f,milk);
                lcdLegend(b,at(.034f,.013f*s+.003f),q,k?"F":"H",1.58f,milk);
                lcdLegend(b,at(-.011f,.022f*s+.003f),q,k?"FUEL":"TEMP",1.34f,milk);
            }
        }
    }
    for(int i=0;i<4;i++){
        Vec3 p=scale::pivot(g,i);
        disc(c,p+n*.001f,n,i<2?.006f:.0037f,gunmetal,26);
        disc(c,p+n*.0018f,n,i<2?.0049f:.003f,ink,26);
    }
    patch(m.needle,1,2,-Z,Vec3(1),[](float u,float v){
        return Vec3((2*u-1)*lerpf(.0022f,.00077f,v),-.005f+.060f*v,0);
    });
}

void stack(CarBody::CityModel& m,float g) {
    auto& c=m.cabin;
    auto& b=m.glow;
    const Quat q=scale::fascia();
    const Vec3 Xp=rotate(q,X),Yp=rotate(q,Y),n=rotate(q,-Z);
    auto at=[&](float x,float y,float d=0.f){
        return scale::vent(g)+Xp*x+Yp*y+n*d;
    };
    auto key=[&](float x,float y,float w,float h,Vec3 color,float d=.009f) {
        pad(c,at(x,y,d),{w,h,.006f},.004f,color,q);
    };
    // The long, driver-facing console tapers into the transmission
    // tunnel. Its left edge folds up to the cluster, under the column.
    auto flank=[&](float u,float v){
        float x=2*u-1;
        float y=.061f-.465f*v;
        float w=.163f-.004f*smooth((v-.137f)*4.2f);
        Vec3 p=at(x*w,std::max(y,-.290f),-.011f-.005f*sq(x));
        if(y>=-.290f)return p;
        // Flatten the yaw only below the last dial, then roll the skirt
        // down onto the transmission tunnel between the two side rails.
        float t=saturate((-y-.290f)/.114f);
        Vec3 end(x*.138f-.009f,g+.329f-.013f*sq(x),.161f);
        Vec3 mid(lerpf(p.x,end.x,.6f),g+.377f,.249f);
        return lerp(lerp(p,mid,t),lerp(mid,end,t),t);
    };
    size_t start=c.verts.size();
    patch(c,40,40,n,gunmetal,flank);
    for(float side:{0.f,1.f}) {
        patch(c,30,8,Xp*(2*side-1),hide,[&](float u,float v){
            return flank(side,u)+Xp*((2*side-1)*.010f*std::sin(HALF_PI*v))-n*(.110f*v);
        });
        for(int i=0;i<40;i++)
            addCyl(c,flank(side,i/40.f),flank(side,(i+1)/40.f),.0038f,carbon,8);
    }
    cover(c,start,Cover::Polymer);
    // Recess behind the original pair of curved vent grilles.
    pad(c,at(0,0,-.022f),{.159f,.056f,.012f},.010f,ink,q);
    for(float s:{-1.f,1.f}){
        for(int j=-3;j<=3;j++) {
            float y=.0085f*j;
            float x=s*(.116f+.233f*y);
            addBox(c,at(x,y,-.002f),{.022f+.23f*y,.0017f,.003f},q,carbon);
        }
        key(s*.119f,0,.008f,.003f,graphite,.005f);
    }
    key(-.044f,0,.021f,.017f,black,.013f);
    for(int j=0;j<3;j++){
        auto corner=[&](int k){return at(-.044f+.012f*std::sin(TWO_PI*k/3),.011f*std::cos(TWO_PI*k/3),.0196f);};
        stroke(b,n,corner(j),corner(j+1),.0021f,red);
    }
    key(.029f,.002f,.039f,.017f,gloss,.013f);
    for(float s:{-1.f,1.f})disc(b,scale::clock(g)+Yp*(s*.0035f),n,.0015f,mint,10);
    // Climate controls run down the driver side, leaving room for a
    // full-width cassette/CD head unit to their right.
    for(int i=0;i<3;i++){
        const float x=-.114f,y=-.091f-i*.078f;
        Vec3 o=at(x,y);
        auto dir=[&](float a){return Xp*std::sin(a)+Yp*std::cos(a);};
        for(int j=-9;j<=9;j++){
            Vec3 d=dir(j*.230f);
            Vec3 col=i==1?(j<0?cyan:orange):milk;
            stroke(b,n,o+d*.036f,o+d*(j%3?.033f:.030f),i==1?.004f:.0016f,col);
        }
        addCyl(c,o-n*.025f,o+n*.023f,.026f,black,36);
        disc(c,o+n*.023f,n,.027f,black,40);
        sweepArc(o+n*.021f,n,Xp,Yp,.026f,0,TWO_PI,40,.003f,.002f,steel,m.metal);
        for(int j=0;j<24;j++){
            Vec3 p=o+dir(j*TWO_PI/24)*.026f;
            addCyl(c,p-n*.003f,p+n*.019f,.00125f,graphite,5);
        }
        Vec3 d=dir(.2f-1.13f*i);
        Quat turn=q*Quat::rotZ(1.13f*i-.2f);
        pad(c,o+n*.031f,{.008f,.022f,.009f},.006f,rubber,turn);
        stroke(b,n,o+n*.040f+d*.008f,o+n*.040f+d*.019f,.0019f,milk);
    }
    for(int i=0;i<4;i++) {
        float x=-.039f+.052f*i;
        key(x,-.077f,.0245f,.015f,carbon,.001f);
        lcdLegend(b,at(x-.013f,-.073f,.0076f),q,i==0?"A/C":i==1?"AUTO":i==2?"AIR":"DEF",1.81f,milk);
        addBox(b,at(x,-.086f,.0076f),{.008f,.0011f,.0005f},q,i<2?mint:graphite);
    }
    float mid=.036f;
    pad(c,at(mid,-.169f,-.004f),{.106f,.068f,.014f},.013f,black,q);
    pad(c,at(mid,-.169f,.006f),{.101f,.064f,.007f},.006f,carbon,q);
    key(mid,-.120f,.079f,.005f,ink,.012f);
    key(mid,-.146f,.066f,.016f,gloss,.012f);
    lcdLegend(b,at(-.019f,-.141f,.0185f),q,"FM",2.30f,mint);
    for(int i=0;i<3;i++)
        dialNumber(b,q,at(.012f+i*.012f+(i==2?.004f:0),-.146f,.0185f),i==0?9:i==1?8:3,.217f,mint);
    disc(b,at(.032f,-.151f,.0186f),n,.0014f,mint,10);
    lcdLegend(b,at(.064f,-.142f,.019f),q,"ST",1.83f,mint);
    for(float s:{-1.f,1.f}){
        Vec3 p=at(mid+.082f*s,-.153f,.014f);
        addCyl(c,p,p+n*.018f,.013f,black,22);
        disc(c,p+n*.018f,n,.013f,rubber,24);
        sweepArc(p+n*.018f,n,Xp,Yp,.013f,0,TWO_PI,28,.0012f,.0013f,steel,c);
        stroke(c,n,p+n*.019f,p+n*.019f+Yp*.010f,.0014f,silver);
    }
    for(int i=0;i<6;i++) {
        float x=mid+(i-2.5f)*.030f;
        key(x,-.181f,.014f,.010f,rubber,.013f);
        dialNumber(b,q,at(x,-.181f,.0195f),i+1,.121f,milk);
    }
    key(mid,-.212f,.064f,.014f,black,.012f);
    addBox(c,at(mid,-.212f,.019f),{.054f,.003f,.001f},q,ink);
    for(float s:{-1.f,1.f})key(mid+s*.080f,-.213f,.011f,.011f,rubber,.013f);
    // Lower ashtray lid with recessed pull.
    pad(c,at(.018f,-.271f,-.003f),{.092f,.030f,.014f},.010f,black,q);
    key(.018f,-.271f,.075f,.022f,carbon,.010f);
    addBox(c,at(.018f,-.261f,.017f),{.037f,.0016f,.001f},q,steel);
}

void dashboard(CarBody::CityModel& m,float g) {
    Mesh& c=m.cabin;
    // Padded passenger fascia swept into the stack. A broad radius
    // carries the surface from the windscreen over to the glovebox.
    auto seal=[&](float x){return Vec3(x,g+.841f+.034f*sq(x/.678f),.688f-.168f*sq(x/.678f));};
    auto lip=[&](float u,float v){
        float x=.139f+.536f*u;
        float a=2.26f*v;
        return Vec3(x,g+.729f+.064f*std::cos(a)+.018f*std::sin(PI*u),
                    .319f+.056f*sq(2*u-1)-.069f*std::sin(a));
    };
    auto upper=[&](float u,float v){
        Vec3 p=lip(u,0);
        return lerp(p,seal(p.x),v)+Y*(.018f*std::sin(v*PI));
    };
    size_t start=c.verts.size();
    patch(c,45,18,Y-Z,hide,lip);
    patch(c,45,12,Y,hide,upper);
    patch(c,45,8,-Z,hide,[&](float u,float v){
        Vec3 a=lip(u,1);
        return a+Vec3(0,-.074f*v,.018f*v);
    });
    for(float side:{0.f,1.f}){
        patch(c,18,7,X*(side*2-1),carbon,[&](float u,float v){
            Vec3 a=lip(side,u);
            return lerp(a,Vec3(a.x,g+.618f,.509f),v);
        });
    }
    cover(c,start,Cover::Hide);
    for(int i=0;i<66;i++){
        auto at=[&](float u){return lip(u,.585f)-Z*.0011f;};
        addCyl(c,at(i/66.f),at((i+1)/66.f),.00135f,black,6);
        addCyl(c,at(i/66.f)-Y*.006f,at((i+.65f)/66.f)-Y*.006f,.00085f,gunmetal,6);
    }
    pad(c,{.390f,g+.547f,.390f},{.264f,.105f,.106f},.042f,black);
    pad(c,{.401f,g+.540f,.299f},{.215f,.079f,.036f},.030f,ink);
    pad(c,{.401f,g+.539f,.294f},{.210f,.074f,.035f},.028f,hide);
    pad(c,{.381f,g+.572f,.257f},{.066f,.018f,.006f},.005f,black);
    pad(c,{.381f,g+.580f,.250f},{.058f,.010f,.005f},.004f,rubber);
    disc(c,{.462f,g+.571f,.258f},-Z,.009f,steel);
    addBox(c,{.462f,g+.571f,.257f},{.005f,.0012f,.0005f},flat,ink);
    pad(c,{0,g+.565f,.516f},{.681f,.120f,.062f},.044f,carbon);
    // Lower edge runs under the three dials and joins the door vents.
    pad(c,{-.382f,g+.544f,.392f},{.257f,.064f,.039f},.030f,hide);
    pad(c,{-.362f,g+.683f,.490f},{.246f,.120f,.044f},.021f,black);
    patch(c,48,16,Y,hide,[&](float u,float v) {
        float x=-.662f+.524f*u;
        float edge=smooth((u-.78f)/.22f);
        Vec3 p(x,g+.724f+.047f*std::sin(PI*u)+.074f*edge,.411f+.060f*edge);
        return lerp(p,seal(x),v)+Y*(.021f*std::sin(PI*v));
    });
    auto rolled=[&](float u,float v){
        float a=v*HALF_PI;
        Vec3 p=scale::vent(g)+rotate(scale::fascia(),
            Vec3((2*u-1)*.171f,.051f,.004f));
        return p+Y*(.028f*std::sin(a))+Z*(.042f*(1-std::cos(a)));
    };
    start=c.verts.size();
    patch(c,36,12,Y-Z,hide,rolled);
    patch(c,36,10,Y,hide,[&](float u,float v){
        Vec3 p=rolled(u,1);
        return lerp(p,seal(p.x),v)+Y*(.018f*std::sin(v*PI));
    });
    cover(c,start,Cover::Hide);
    patch(c,30,8,-Z,black,[&](float u,float v){
        return rolled(u,0)-Y*(.171f*v)+Z*(.040f-.046f*v);
    });
    for(float t:{0.f,1.f}){
        patch(c,10,8,X*(2*t-1),hide,[&](float u,float v){
            return rolled(t,u)-Y*(.184f*v)+Z*(.031f*v);
        });
    }
    for(float s:{-1.f,1.f}){
        float x=s*.621f;
        Quat q=Quat::rotY(s*.475f)*Quat::rotX(.239f);
        Vec3 n=rotate(q,-Z),side=rotate(q,X),up=rotate(q,Y);
        Vec3 p(x,g+.683f,.265f);
        pad(c,{x,g+.652f,.382f},{.072f,.121f,.096f},.041f,hide);
        addCyl(c,p-n*.082f,p,.060f,carbon,48);
        disc(c,p,n,.050f,ink,44);
        sweepArc(p,n,side,up,.054f,0,TWO_PI,56,.012f,.009f,rubber,c);
        sweepArc(p+n*.011f,n,side,up,.053f,0,TWO_PI,56,.0017f,.0016f,gunmetal,c);
        for(int j=-4;j<=4;j++) {
            float d=j*.010f;
            addBox(c,p+up*d+n*.005f,{std::sqrt(sq(.049f)-d*d),.0019f,.005f},q,graphite);
        }
        pad(c,p+n*.011f,{.014f,.003f,.004f},.002f,steel,q);
    }
}

void tunnel(CarBody::CityModel& m,float g) {
    Mesh& c=m.cabin;
    Vec3 root=scale::boot(g);
    pad(c,{0,g+.261f,-.114f},{.139f,.083f,.542f},.045f,black);
    auto deck=[&](float u,float v) {
        float x=2*u-1;
        float slope=smooth((v-.679f)*3.114f);
        return Vec3(x*.143f-.021f*slope,g+.333f+.130f*slope-.026f*sq(sq(sq(x))),-.481f+.811f*v);
    };
    patch(c,26,32,Y,gunmetal,deck);
    for(float s:{0.f,1.f}){
        patch(c,32,5,X*(2*s-1),hide,[&](float u,float v){
            Vec3 p=deck(s,u);
            return lerp(p,Vec3(p.x,g+.186f,p.z),v)+X*((s*2-1)*.009f*std::sin(PI*v));
        });
        for(int j=0;j<36;j++)addCyl(c,deck(s,j/36.f),deck(s,(j+1)/36.f),.0035f,black,7);
    }
    pad(c,{0,g+.354f,-.310f},{.131f,.049f,.154f},.039f,hide);
    pad(c,{0,g+.393f,-.310f},{.129f,.032f,.152f},.028f,carbon);
    for(float s:{-1.f,1.f}) {
        pad(c,{.052f*s,g+.341f,-.106f},{.036f,.011f,.024f},.009f,black);
        pad(c,{.052f*s,g+.349f,-.106f},{.029f,.008f,.020f},.006f,rubber);
    }
    // The gaiter gathers along the shaft. Its narrow opening still
    // spans all seven detents including the reverse lockout.
    auto fold=[&](float a,float v){
        float f=1+.061f*std::sin(6*a+v*3)+.046f*std::sin(5*PI*v+2*a);
        return root+Vec3(std::cos(a)*(.094f-.037f*v)*f,
                         -.064f*(1-v)-.007f*sq(std::sin(v*PI*3+a)),
                         std::sin(a)*(.093f-.041f*v)*f);
    };
    size_t start=c.verts.size();
    for(int j=0;j<8;j++){
        float a=(j+.5f)*PI/4;
        patch(c,9,24,Vec3(std::cos(a),1,std::sin(a)),carbon,[&](float u,float v){return fold((j+u)*PI/4,v);});
        if(!(j%2))for(int i=0;i<18;i++)
            addCyl(c,fold(j*PI/4,i/18.f),fold(j*PI/4,(i+.61f)/18),.0012f,stitch,6);
    }
    cover(c,start,Cover::Hide);
    disc(c,root-Y*.006f,Y,.057f,black,48);
    sweepArc(root-Y*.061f,Y,X,Z,.096f,0,TWO_PI,64,.005f,.005f,steel,m.metal);
    // Engraved six-speed cap on top of the imported moving knob.
    auto& l=m.lever;
    Vec3 p(0,.136f,.008f);
    Quat q=Quat::rotX(1.301f);
    Vec3 n=rotate(q,-Z),up=rotate(q,Y);
    addCyl(l,p-n*.011f,p,.0235f,black,36);
    disc(l,p,n,.0235f,gloss,44);
    sweepArc(p,n,X,up,.0235f,0,TWO_PI,44,.0015f,.0014f,steel,l);
    p+=n*.0007f;
    stroke(l,n,p-X*.014f,p+X*.014f,.0012f,silver);
    for(int j=0;j<4;j++) {
        Vec3 a=p+X*(.009f*(j-1.5f));
        stroke(l,n,a+up*.005f,a-up*(j?.005f:0),.0012f,silver);
        if(j)for(int k=0;k<2;k++)dialNumber(l,q,a+up*(k?-.010f:.010f),2*j-1+k,.101f,silver);
        else lcdLegend(l,a+up*.012f-X*.002f,q,"R",1.18f,red);
    }
    Vec3 h(.103f,g+.354f,-.126f),end(.108f,g+.443f,.151f);
    Vec3 d=normalize(end-h);
    addCyl(c,h-d*.057f,end-d*.097f,.018f,black,24);
    addCyl(c,end-d*.166f,end,.020f,carbon,24);
    disc(c,end,d,.020f,black,22);
    addCyl(c,end,end+d*.010f,.012f,steel,22);
    disc(c,end+d*.010f,d,.012f,steel,22);
}

void door(Mesh& mesh,float s,float g){
    Vec3 n=-X*s;
    auto point=[&](float u,float v,float depth=0.f){
        float z=lerpf(-.683f,.444f,u);
        float cap=.868f-.041f*std::sin(u*PI);
        return Vec3(s*(.745f-.073f*v-.016f*sq(2*u-1)-depth),g+lerpf(.220f,cap,v),z);
    };
    size_t start=mesh.verts.size();
    patch(mesh,32,14,n,hide,[&](float u,float v){return point(u,v);});
    for(float t:{0.f,1.f}){
        patch(mesh,24,5,Y*(2*t-1),carbon,[&](float u,float v){return point(u,t,-.066f*v);});
        patch(mesh,12,4,Z*(2*t-1),black,[&](float u,float v){return point(t,u,-.071f*v);});
    }
    auto ledge=[&](float u,float v) {
        float a=PI*(v-.5f);
        float cut=.845f-.047f*std::sin(PI*u);
        return point(u,cut+(1-cut)*std::sin(a)*.93f,.048f*std::cos(a)+.005f);
    };
    patch(mesh,36,12,n+Y,carbon,ledge);
    cover(mesh,start,Cover::Hide);
    auto insert=[&](float u,float v){
        float t=.058f+.674f*u;
        float high=.745f-.061f*std::sin(u*PI);
        float low=.169f+.214f*smooth((u-.51f)*2.05f);
        return point(t,lerpf(low,high,v),.012f+.006f*std::sin(PI*v));
    };
    start=mesh.verts.size();
    patch(mesh,34,14,n,graphite,insert);
    cover(mesh,start,Cover::Perforated);
    for(int j=0;j<44;j++) {
        addCyl(mesh,ledge(j/44.f,.43f),ledge((j+.63f)/44,.43f),.00123f,stitch,6);
        addCyl(mesh,insert(j/44.f,1),insert((j+1)/44.f,1),.0031f,black,7);
    }
    // Broad rolled armrest, curved grab handle, two switches and a
    // recessed bright latch follow the moving panel rather than the tub.
    auto grip=[&](float u,float v){
        float t=smooth((u-.607f)*2.54f),a=v*TWO_PI;
        return point(.061f+.622f*u,.358f+.097f*u+.214f*t,.065f)+
            n*((.066f-.028f*t)*std::cos(a))+Y*((.037f+.010f*t)*std::sin(a));
    };
    start=mesh.verts.size();
    for(int j=0;j<4;j++){
        float a=HALF_PI*(j+.5f);
        patch(mesh,36,8,n*std::cos(a)+Y*std::sin(a),carbon,[&](float u,float v){return grip(u,(j+v)*.25f);});
    }
    cover(mesh,start,Cover::Hide);
    Vec3 latch=point(.660f,.718f,.061f);
    pad(mesh,latch,{.021f,.036f,.092f},.019f,black);
    pad(mesh,latch+n*.017f,{.008f,.025f,.077f},.007f,ink);
    addCyl(mesh,latch+n*.030f-Z*.066f,latch+n*.030f+Z*.047f+Y*.012f,.009f,steel,20);
    pad(mesh,latch+n*.030f+Z*.060f,{.010f,.015f,.012f},.008f,rubber);
    Vec3 switches=grip(.568f,.25f);
    pad(mesh,switches,{.042f,.010f,.069f},.009f,black,Quat::rotX(-.104f));
    for(float k:{-1.f,1.f}){
        Vec3 p=switches+X*(k*.018f)+Y*.009f;
        pad(mesh,p,{.014f,.011f,.030f},.006f,rubber,Quat::rotX(-.119f));
        addBox(mesh,p+Y*.020f+Z*.012f,{.008f,.001f,.002f},flat,steel);
    }
    Vec3 speaker=point(.796f,.291f,.052f);
    addCyl(mesh,speaker-n*.079f,speaker,.097f,carbon,48);
    disc(mesh,speaker,n,.097f,ink,48);
    sweepArc(speaker,n,Y,Z,.093f,0,TWO_PI,52,.006f,.006f,rubber,mesh);
    sweepArc(speaker+n*.003f,n,Y,Z,.087f,0,TWO_PI,56,.0018f,.0016f,steel,mesh);
    for(int i=-15;i<=15;i++){
        float y=.0052f*i;
        addBox(mesh,speaker+n*.003f+Y*y,{.0017f,.00135f,std::sqrt(.084f*.084f-y*y)},flat,carbon);
    }
}
} // namespace shiden

void Design::shidenCabin(){
    namespace f=shiden;
    auto& c=m.cabin;
    size_t start=c.verts.size();
    surround(true);
    for(size_t i=start;i<c.verts.size();i++)c.verts[i].col=f::black;
    f::dashboard(m,g);
    f::instruments(m,g);
    f::steering(m,cab.wheelHub,cab.wheelRot);
    f::stack(m,g);
    f::tunnel(m,g);
    for(float side:{-1.f,1.f}){
        f::door(m.panel[side<0?PanelDoorL:PanelDoorR],side,g);
        Vec3 inward=-X*side;
        auto post=[&](float u,float v){
            return Vec3(side*(.497f+.141f*u+.080f*v),g+1.168f-.367f*u,
                        .025f+.577f*u-.132f*v-.024f*std::sin(PI*v));
        };
        patch(c,22,9,inward-Z,f::hide,post);
        patch(c,20,3,-Z,f::black,[&](float u,float v){return post(u,1)+Vec3(side*.023f*v,0,-.017f*v);});
        patch(c,12,8,-Z,f::hide,[&](float u,float v){
            return Vec3(side*(.545f+.141f*u),g+.677f+(.181f+.023f*u)*v,.506f-.092f*u);
        });
        patch(c,18,5,-Y,f::carbon,[&](float u,float v){
            return Vec3(side*(.462f+.116f*v),g+1.278f-.141f*v,-.943f+1.017f*u);
        });
        patch(c,14,10,inward,f::black,[&](float u,float v){
            return Vec3(side*(.517f+.191f*u-.101f*v),g+.846f+.341f*v,-1.329f+.677f*u-.074f*v);
        });
        patch(c,16,8,inward,f::hide,[&](float u,float v){
            return Vec3(side*(.433f+.283f*u-.050f*v),g+.173f+.724f*v,-1.290f+.639f*u);
        });
        patch(c,12,8,inward,f::carbon,[&](float u,float v){
            return Vec3(side*(.662f+.042f*u),g+.168f+.696f*v,.278f+.370f*u);
        });
        patch(c,14,6,Y,f::black,[&](float u,float v){
            return Vec3(side*(.558f+.193f*v),g+.178f+.069f*v,-1.040f+1.550f*u);
        });
        // Matching mats, seat mounts and belt receivers.
        start=c.verts.size();
        pad(c,{side*.384f,g+.188f,.196f},{.227f,.006f,.291f},.005f,f::carbon);
        pad(c,{side*.384f,g+.194f,.196f},{.216f,.004f,.279f},.003f,f::black);
        for(int j=0;j<13;j++)addBox(c,{side*.384f,g+.199f,.098f+j*.017f},{.128f,.001f,.003f},flat,f::carbon);
        cover(c,start,Cover::Cloth);
        pad(c,{side*.361f,g+.228f,-.197f},{.195f,.048f,.246f},.030f,f::black);
        pad(c,{side*.154f,g+.389f,-.278f},{.017f,.052f,.029f},.008f,shadow,Quat::rotX(.217f));
        pad(c,{side*.154f,g+.441f,-.267f},{.013f,.005f,.017f},.004f,red,Quat::rotX(.217f));
    }
    patch(c,16,8,Y,f::carbon,[&](float u,float v){return Vec3(.732f*(2*u-1),g+.177f,-1.301f+1.830f*v);});
    patch(c,14,6,-Z,f::black,[&](float u,float v){return Vec3(.715f*(2*u-1),g+.171f+.489f*v,.515f);});
    pad(c,{0,g+.485f,-.967f},{.591f,.269f,.123f},.059f,f::black);
    pad(c,{0,g+.791f,-1.284f},{.602f,.046f,.476f},.042f,f::carbon);
    for(int i=0;i<3;i++){
        Vec3 p=(i==2?cab.pedalGas:cab.pedalBrake+X*(i?.056f:-.064f))+Vec3(0,.062f,.050f);
        Quat angle=Quat::rotX(.335f);
        addCyl(c,p+Z*.010f,p+Vec3(0,.229f,.054f),.009f,f::black,12);
        pad(c,p,{i==2?.028f:.042f,i==2?.065f:.044f,.009f},.008f,f::steel,angle);
        for(int k=-3;k<=3;k++)addBox(c,p+rotate(angle,Vec3(0,k*(i==2?.016f:.011f),-.010f)),
            {i==2?.023f:.035f,.0036f,.0012f},angle,f::carbon);
    }
    Vec3 mirror(0,g+1.103f,.166f);
    addCyl(c,mirror+Y*.023f,mirror+Vec3(0,.078f,-.088f),.008f,f::black,12);
    pad(c,mirror,{.116f,.034f,.016f},.014f,f::black);
    pad(m.shell,mirror-Z*.016f,{.109f,.028f,.003f},.002f,{.39f,.52f,.63f});
}
