// Coachwork for the Veyron-based Monarque. The source GLB has glazing and
// the outer shell only. Work in chassis metres and keep the wheel hub-local.
namespace monarque {
namespace scale=CarBody::monarque;
const Vec3 midnight(.025f,.035f,.056f),blueHide(.053f,.078f,.112f);
const Vec3 parchment(.728f,.508f,.301f),butter(.91f,.727f,.48f),welt(.365f,.172f,.065f);
const Vec3 steel(.455f,.493f,.531f),edge(.795f,.835f,.869f),dial(.83f,.809f,.714f);
const Vec3 enamel(.007f,.012f,.023f),azure(.011f,.121f,.304f),oxblood(.65f,.015f,.003f);

using dialPrint::stroke;
using dialPrint::dialNumber;
void instruments(CarBody::CityModel& m,Vec3 origin,CarKind kind) {
    auto& c=m.cabin;
    auto& b=m.glow;
    const Quat q=Quat::rotX(scale::rake);
    const Vec3 up=rotate(q,Y),out=rotate(q,-Z);
    auto face=[&](float x,float y,float depth=0.f){return origin+X*x+up*y+out*depth;};
    // One leather hood rises over the tach, then rolls down at both ends.
    auto brow=[&](float u,float v) {
        float x=2*u-1;
        float h=.112f-.045f*sq(x)-.065f*sq(sq(x*x));
        return face(x*.206f,h-.017f*v,.046f-.229f*v-.017f*x*x);
    };
    patch(c,52,9,Y,midnight,brow);
    patch(c,52,5,out,blueHide,[&](float u,float v) {
        return brow(u,0)-up*(.013f*v)+out*(.004f*std::sin(PI*v));
    });
    patch(c,52,5,-Y,enamel,[&](float u,float v){return brow(u,v)-up*.013f;});
    patch(c,52,3,out,enamel,[&](float u,float v){
        return lerp(brow(u,.286f)-up*.012f,face((2*u-1)*.206f,-.112f,-.024f),v);
    });
    for(int k=0;k<60;k++) {
        Vec3 a=brow(k/60.f,0)-up*.007f+out*.0044f;
        Vec3 d=brow((k+.63f)/60.f,0)-up*.007f+out*.0044f;
        stroke(c,out,a,d,.001f,parchment);
    }
    for(float s:{-1.f,1.f}) {
        pad(c,face(.199f*s,-.051f,-.041f),{.009f,.057f,.062f},.007f,midnight,q);
        pad(c,face(.116f*s,-.087f,-.031f),{.084f,.021f,.035f},.013f,enamel,q);
    }
    m.dial[1]=face(0,0,.008f);
    const float drop=.034f;
    m.dial[0]=face(scale::spacing,-drop,.008f);
    m.readout=face(scale::spacing,-drop-.022f,.007f);
    const float sweep=scale::sweep;
    for(int index:{-1,1,0}) {
        bool tach=index==0;
        float r=tach?.063f:.047f;
        const Vec3 p=face(index*scale::spacing,tach?0.f:-drop);
        addCyl(c,p-out*.033f,p,r+.006f,midnight,64);
        disc(b,p,out,r,dial,72);
        sweepArc(p,out,up,X,r+.002f,0,TWO_PI,64,.005f,.004f,steel,m.metal);
        sweepArc(p+out*.003f,out,up,X,r+.0004f,0,TWO_PI,64,.002f,.0016f,edge,m.metal);
        sweepArc(p+out*.001f,out,up,X,r-.003f,0,TWO_PI,64,.00055f,.0007f,enamel,c);
        const int majors=tach?9:index<0?6:7;
        const float redline=carSpec(kind).engine.redlineRpm/scale::rpmMax;
        for(int i=0;i<=majors*5;i++) {
            const float f=float(i)/(majors*5);
            const float a=(2*f-1)*sweep;
            Vec3 ray=X*std::sin(a)+up*std::cos(a);
            const Vec3 start=p+out*.0013f;
            const Vec3 tint=tach && f>=redline ? oxblood : enamel;
            stroke(b,out,start+ray*(r-.005f),start+ray*(r-(i%5?.009f:.013f)),i%5?.0009f:.0018f,tint);
            if(i%5==0) {
                int label=(i/5)*(tach?1:index<0?200:60);
                dialNumber(b,q,start+ray*(r-(tach?.021f:.0168f)),label,tach?.195f:.129f,tint);
            }
        }
        if(tach)sweepArc(p+out*.002f,out,up,X,r-.005f,(2*redline-1)*sweep,sweep,22,.0007f,.002f,oxblood,b);
        lcdLegend(b,p+out*.002f+up*(tach?.018f:.011f)-X*(index<0?.005f:.009f),q,
                  tach?"RPM":index<0?"PS":"KM/H",tach?1.5f:1.15f,enamel);
        disc(c,p+out*.009f,out,.0068f,enamel,24);
        disc(m.metal,p+out*.0096f,out,.004f,edge,20);
    }
    // Recessed LCDs occupy only the unswept sectors of the dials.
    pad(b,face(0,-.031f,.002f),{.011f,.012f,.001f},.0008f,enamel,q);
    pad(b,face(scale::spacing,-drop-.022f,.002f),{.017f,.009f,.001f},.0008f,enamel,q);
    pad(b,face(0,-.055f,.002f),{.028f,.006f,.001f},.0008f,enamel,q);
    patch(m.needle,1,2,-Z,Vec3(1),[&](float u,float v){
        return Vec3((2*u-1)*lerpf(.0025f,.0008f,v),-.009f+.066f*v,0);
    });
}
void wheel(Mesh& w) {
    const Vec3 leather(.043f,.045f,.051f);
    // Oval cross section and raised thumb rests on the inner rim.
    auto rim=[&](float a,float b,float lift=0.f) {
        float grip=std::exp(-sq((std::fabs(a)-1.18f)*6));
        Vec3 dir=X*std::sin(a)+Y*std::cos(a);
        float r=.165f-.004f*grip+(.020f+lift+.004f*grip)*std::cos(b);
        return dir*r+Z*((.022f+lift+.005f*grip)*std::sin(b));
    };
    for(int i=0;i<12;i++)for(int j=0;j<4;j++) {
        float a=(i+.5f)*TWO_PI/12-PI,t=(j+.5f)*HALF_PI;
        Vec3 normal=(X*std::sin(a)+Y*std::cos(a))*std::cos(t)+Z*std::sin(t);
        patch(w,9,4,normal,leather,[&](float u,float v){
            return rim((i+u)*TWO_PI/12-PI,(j+v)*HALF_PI);
        });
    }
    for(int k=0;k<128;k++) {
        float a=k*TWO_PI/128-PI;
        stroke(w,Z,rim(a,2.05f,.0008f),rim(a+.026f,2.13f,.0008f),.0015f,parchment);
    }
    patch(w,6,12,Z,butter,[&](float u,float v){return rim((u-.5f)*.069f,v*PI,.0009f);});
    const size_t spokes=w.verts.size();
    for(float sign:{-1.f,1.f}) {
        // Mirrored, sculpted alloy wings with a narrow brushed lip.
        auto spoke=[&](float u,float v) {
            float h=.033f-.018f*std::sin(u*PI);
            return Vec3(sign*(.055f+.105f*u),.006f+.014f*u+h*(2*v-1),.013f-.009f*u+.009f*std::sin(v*PI));
        };
        patch(w,14,8,Z,steel,spoke);
        for(float e:{0.f,1.f})patch(w,14,2,Y*(2*e-1),graphite,[&](float u,float v){
            return spoke(u,e)-Z*(.019f*v);
        });
        patch(w,14,1,Z,edge,[&](float u,float v){return spoke(u,.81f+.08f*v)+Z*.0008f;});
        patch(w,10,6,Z,steel,[&](float u,float v){
            float x=lerpf(.024f,.046f,u)+(.006f+.009f*u)*(2*v-1);
            return Vec3(sign*x,-.061f-.098f*u,.017f-.014f*u+.004f*std::sin(v*PI));
        });
        // Keep the paddle shoulders behind the rim, clear of the auxiliary dials.
        pad(w,{sign*.134f,-.013f,-.048f},{.015f,.058f,.005f},.004f,steel,Quat::rotZ(sign*.134f));
        addCyl(w,{0,0,-.05f},{sign*.134f,-.013f,-.049f},.006f,graphite);
    }
    cover(w,spokes,Cover::Brushed);
    addCyl(w,-Z*.049f,Z*.017f,.071f,midnight,56);
    disc(w,Z*.0175f,Z,.070f,midnight,56);
    sweepArc(Z*.018f,Z,X,Y,.069f,0,TWO_PI,64,.0036f,.0033f,edge,w);
    patch(w,48,9,Z,midnight,[&](float u,float v){
        return (X*std::sin(TWO_PI*u)+Y*std::cos(TWO_PI*u))*(.066f*v)+Z*(.032f-.012f*v*v);
    });
    // Oval marque medallion. Use the fictional initial of the in-game car.
    const size_t badge=w.verts.size();
    for(int i=0;i<2;i++)patch(w,44,4,Z,i?azure:edge,[&](float u,float v){
        float a=TWO_PI*u;
        return Vec3((.031f-.002f*i)*std::cos(a)*v,(.019f-.002f*i)*std::sin(a)*v,.033f+.0006f*i);
    });
    Vec3 points[]={{-.017f,-.009f,.0345f},{-.015f,.009f,.0345f},{0,-.003f,.0345f},{.015f,.009f,.0345f},{.017f,-.009f,.0345f}};
    for(int k=0;k<4;k++) stroke(w,Z,points[k],points[k+1],.0032f,edge);
    cover(w,badge,Cover::Lacquer);
}

// The console is a single inclined escutcheon with a rounded crown. Its
// clock hands are rendered by CarPlay from the world time of day.
void vent(CarBody::CityModel& m,Vec3 p,Quat q,float r) {
    Vec3 up=rotate(q,Y),out=rotate(q,-Z);
    addCyl(m.cabin,p-out*.018f,p,r+.005f,enamel,36);
    disc(m.cabin,p,out,r+.004f,enamel,44);
    sweepArc(p,out,X,up,r+.004f,0,TWO_PI,48,.005f,.004f,graphite,m.metal);
    sweepArc(p+out*.003f,out,X,up,r+.0025f,0,TWO_PI,48,.004f,.0025f,edge,m.metal);
    sweepArc(p+out*.002f,out,X,up,r-.0015f,0,TWO_PI,48,.0015f,.0015f,steel,m.metal);
    for(int j=-3;j<=3;j++){
        float h=.22f*j*r;
        float half=std::sqrt(sq(r-.003f)-h*h);
        addBox(m.cabin,p+up*h+out*.003f,{half,.0017f,.0023f},q,graphite);
        addBox(m.metal,p+up*h+out*.0054f,{half,.00055f,.0005f},q,steel);
    }
    pad(m.metal,p+out*.007f,{.012f,.0036f,.002f},.0018f,edge,q);
}
void console(CarBody::CityModel& m,float g) {
    auto& c=m.cabin;
    auto& alloy=m.metal;
    auto& b=m.glow;
    const Quat q=Quat::rotX(scale::consoleTilt);
    const Vec3 up=rotate(q,Y),out=rotate(q,-Z),clock=scale::clock(g);
    auto f=[&](float x,float y,float z=0.f){return clock+X*x+up*y+out*z;};
    auto width=[](float v){return .113f-.021f*sq(std::sin(v*PI))+.008f*v;};
    auto edgePoint=[&](float x,float v,float z){
        const float cap=.063f-.041f*sq(x)-.036f*std::pow(x,8.f);
        return f(x*width(v),lerpf(cap,-.492f,v),z);
    };
    patch(alloy,44,20,out,steel,[&](float u,float v){return edgePoint(2*u-1,v,-.009f);});
    for(float side:{-1.f,1.f}) {
        patch(c,26,10,side*X+out,midnight,[&](float u,float v){
            return edgePoint(side,u,-.012f)+X*(side*.031f*std::sin(v*HALF_PI))-out*(.113f*sq(v));
        });
        for(int i=0;i<28;i++) {
            Vec3 p=edgePoint(side,i/28.f,-.008f),d=edgePoint(side,(i+1)/28.f,-.008f);
            addCyl(alloy,p,d,.004f,edge,10);
            addCyl(c,p+X*(side*.009f)-out*.006f,d+X*(side*.009f)-out*.006f,.0027f,azure,8);
        }
    }
    // Return the arch into the upper dash and round both shoulders.
    patch(c,48,6,Y,midnight,[&](float u,float v){
        return edgePoint(2*u-1,0,-.011f)+Z*(.215f*v)-Y*(.059f*v*v);
    });
    for(int i=0;i<36;i++)addCyl(alloy,edgePoint(i/18.f-1,0,-.008f),edgePoint((i+1)/18.f-1,0,-.008f),.004f,edge,10);
    // Fine circular tool marks on the turned aluminium fascia.
    for(int j=0;j<34;j++)for(int i=-6;i<=6;i++){
        float x=.014f*(i+.5f*(j%2)),y=.045f-j*.014f;
        if((y>.009f && std::fabs(x)>.065f) || (std::fabs(x)>.082f&&y<-.11f))continue;
        patch(alloy,7,1,out,{.495f,.528f,.56f},[&](float u,float v){
            float a=u*3.2f+.62f*j;
            return f(x,y,-.00875f)+(X*std::cos(a)+up*std::sin(a))*(.006f+.0009f*v);
        });
    }
    disc(b,clock-out*.005f,out,.029f,enamel,48);
    sweepArc(clock-out*.005f,out,X,up,.0315f,0,TWO_PI,52,.005f,.004f,graphite,alloy);
    sweepArc(clock-out*.001f,out,X,up,.030f,0,TWO_PI,52,.002f,.002f,edge,alloy);
    for(int i=0;i<12;i++) {
        Vec3 d=X*std::sin(i*PI/6)+up*std::cos(i*PI/6);
        stroke(b,out,clock-out*.003f+d*.026f,clock-out*.003f+d*(i%3?.023f:.020f),.0016f,dial);
    }
    disc(alloy,clock+out*.002f,out,.0028f,edge,18);
    for(float side:{-1.f,1.f})vent(m,f(side*.059f,-.074f,-.001f),q,.039f);
    disc(c,f(0,-.074f,-.006f),out,.014f,enamel,32);
    disc(b,f(0,-.074f,-.005f),out,.011f,oxblood,24);
    for(int i=0;i<3;i++) {
        auto corner=[&](int j){return f(0,-.074f,-.004f)+(X*std::sin(j*TWO_PI/3)+up*std::cos(j*TWO_PI/3))*.007f;};
        stroke(b,out,corner(i),corner(i+1),.0012f,dial);
    }
    for(int row=0;row<2;row++) {
        float y=-.172f-.103f*row;
        // Two horizontal capsules for audio and climate control.
        patch(c,28,12,out,enamel,[&](float u,float v){
            float h=2*v-1;
            return f((2*u-1)*(.046f+.034f*std::sqrt(std::max(0.f,1-h*h))),y+.034f*h,-.004f);
        });
        for(float sign:{-1.f,1.f}) {
            Vec3 p=f(sign*.051f,y,-.002f);
            sweepArc(p,out,X*sign,up,.033f,-HALF_PI,HALF_PI,24,.002f,.002f,edge,alloy);
            addCyl(alloy,p,p+out*.013f,.022f,steel,36);
            disc(alloy,p+out*.013f,out,.022f,edge,36);
            disc(c,p+out*.0136f,out,.017f,graphite,32);
            disc(alloy,p+out*.014f,out,.0144f,steel,28);
            for(int k=0;k<24;k++) {
                Vec3 a=(X*std::sin(k*PI/12)+up*std::cos(k*PI/12))*.022f;
                addCyl(alloy,p+a,p+a+out*.012f,.001f,graphite,5);
            }
            addCyl(alloy,f(-.05f,y+sign*.033f,-.002f),f(.05f,y+sign*.033f,-.002f),.002f,edge,8);
        }
        lcdLegend(b,f(-.018f,y-.004f,-.002f),q,row?"CLIMA":"STEREO",1.58f,dial);
        for(int i=-3;i<=3;i++)
            addBox(alloy,f(i*.017f,y-.048f,-.005f),{.006f,.004f,.005f},q,graphite);
    }
    for(int i=-2;i<=2;i++){
        Vec3 p=f(.031f*i,-.38f,-.003f);
        addCyl(alloy,p,p+out*.008f,.011f,graphite,22);
        disc(alloy,p+out*.008f,out,.010f,edge,22);
        addBox(c,p+out*.009f,{.005f,.001f,.0006f},q,midnight);
    }
    // The tunnel curves up to the centre stack, with a polished selector,
    // a stitched gaiter and a pair of inset switches.
    pad(c,{0,g+.275f,.189f},{.136f,.124f,.44f},.047f,parchment);
    pad(c,{0,g+.359f,.294f},{.105f,.056f,.335f},.024f,midnight);
    pad(alloy,{0,g+.414f,.36f},{.093f,.006f,.231f},.005f,steel);
    const Vec3 lever(0,g+.425f,.402f);
    sweepArc(lever,Y,X,Z,.073f,0,TWO_PI,52,.005f,.005f,edge,alloy);
    for(int i=0;i<8;i++) {
        float a=i*PI/4;
        patch(c,10,9,X*std::sin(a)+Z*std::cos(a)+Y,midnight,[&](float u,float v){
            float t=a+(u-.5f)*PI/4;
            return lever+Y*(.075f*v)+(X*std::sin(t)+Z*std::cos(t))*(.071f-.051f*v+.004f*std::cos(2*PI*u)*std::sin(PI*v));
        });
    }
    addCyl(alloy,lever+Y*.066f,lever+Y*.113f,.021f,steel,32);
    pad(c,lever+Y*.116f,{.038f,.035f,.044f},.032f,midnight);
    sweepArc(lever+Y*.117f,Y,X,Z,.039f,0,TWO_PI,36,.005f,.002f,edge,alloy);
    pad(alloy,lever+Y*.148f,{.028f,.005f,.029f},.004f,edge);
    for(float x:{-.047f,.047f}){
        Vec3 p(x,g+.427f,.207f);
        disc(c,p,Y,.026f,enamel,30);
        sweepArc(p,Y,X,Z,.025f,0,TWO_PI,32,.003f,.002f,edge,alloy);
        disc(c,p+Y*.003f,Y,.018f,x<0?oxblood:graphite,28);
    }
    pad(c,{0,g+.419f,-.068f},{.122f,.052f,.176f},.037f,parchment);
}

void seat(Mesh& c,Vec3 hip) {
    // The centre cushion and two rolled bolsters meet on the same curves.
    // X and Z on the cushion become X and Y at the stitched backrest seam.
    auto base=[&](float x,float u){
        float h=-.068f+.042f*u+.016f*x*x+.012f*std::sin(PI*u)-.027f*std::pow(u,12.f);
        return hip+Vec3(x*(.121f+.023f*u),h,-.131f+.472f*u);
    };
    auto back=[&](float x,float v){
        const float shoulder=std::exp(-sq((v-.68f)*6.f));
        const float crown=smooth((v-.71f)/.29f);
        float width=.121f-.011f*std::sin(v*PI)+.012f*shoulder-.032f*crown;
        float z=-.13f-.161f*v-.026f*std::sin(v*PI)+.025f*x*x+.032f*crown;
        return hip+Vec3(width*x,-.074f+.806f*v-.025f*crown*x*x,z);
    };
    pad(c,hip+Vec3(0,-.118f,.085f),{.209f,.064f,.249f},.050f,midnight);
    const size_t quilt=c.verts.size();
    patch(c,24,28,Y,butter,[&](float u,float v){return base(u*2-1,v);});
    patch(c,22,27,Z,butter,[&](float u,float v){return back(u*2-1,v*.711f);});
    cover(c,quilt,Cover::Quilted);
    patch(c,24,13,Z,parchment,[&](float u,float v){return back(u*2-1,.711f+.289f*v);});
    patch(c,24,11,-Z,midnight,[&](float u,float v){return back(u*2-1,v)-Z*.069f;});
    patch(c,24,8,Y,parchment,[&](float u,float v){
        return back(2*u-1,1)-Z*(.069f*v)+Y*(.017f*std::sin(PI*v));
    });
    patch(c,22,6,Z,parchment,[&](float u,float v){
        return base(2*u-1,1)-Y*(v*.102f)+Z*(.018f*std::sin(PI*v));
    });
    for(float side:{-1.f,1.f}) {
        auto bolster=[&](float u,float v) {
            float a=v*PI;
            float height=.043f+.059f*sq(1-u);
            return base(side,u)+X*(side*(.082f+.015f*std::sin(PI*u))*std::sin(a*.72f))
                     +Y*(height*std::sin(a)-.107f*v*v*v);
        };
        patch(c,28,12,Y,parchment,[&](float u,float v){return bolster(u,.46f*v);});
        patch(c,28,12,X*side,parchment,[&](float u,float v){return bolster(u,.46f+.54f*v);});
        patch(c,6,14,Z,parchment,[&](float u,float v){
            return lerp(bolster(1,v),base(side,1)-Y*.102f,u);
        });
        auto wing=[&](float u,float v) {
            float cap=smooth((u-.665f)/.22f);
            float width=.104f-.058f*cap+.019f*std::exp(-sq((u-.568f)*7.f));
            return back(side,u)+X*(side*width*std::sin(PI*v))+
                   Z*((.092f-.082f*cap)*std::sin(TWO_PI*v)-.069f*v);
        };
        patch(c,32,12,Z,parchment,[&](float u,float v){return wing(u,v*.32f);});
        patch(c,32,9,X*side,parchment,[&](float u,float v){return wing(u,.32f+v*.21f);});
        patch(c,32,12,-Z,midnight,[&](float u,float v){return wing(u,.53f+v*.47f);});
        patch(c,5,12,Y,parchment,[&](float u,float v){
            return lerp(wing(1,v),back(side,1)-Z*(.069f*v),u);
        });
        for(int i=0;i<34;i++){
            float a=i/34.f,d=(i+1)/34.f;
            addCyl(c,back(side,a),back(side,d),.0024f,welt,6);
            addCyl(c,base(side,a),base(side,d),.0022f,welt,6);
            addCyl(c,wing(a,.36f),wing(d,.36f),.0027f,midnight,7);
            addCyl(c,bolster(a,.36f),bolster(d,.36f),.0027f,midnight,7);
        }
        // Seat rails and harness guides.
        addBox(c,hip+Vec3(.14f*side,-.194f,.095f),{.017f,.027f,.263f},flat,graphite);
        Vec3 port=back(.6f*side,.728f);
        pad(c,port+Z*.003f,{.040f,.018f,.009f},.008f,steel);
        pad(c,port+Z*.011f,{.035f,.012f,.005f},.004f,enamel);
    }
    Vec3 crest=back(0,.884f)+Z*.004f;
    Vec3 points[]={{-.029f,-.015f,0},{-.024f,.015f,0},{0,-.005f,0},{.024f,.015f,0},{.029f,-.015f,0}};
    for(int j=0;j<4;j++)stroke(c,Z,crest+points[j],crest+points[j+1],.003f,welt);
}
void door(Mesh& card,float sign,float g) {
    float z0=3,z1=-3;
    for(auto& v:card.verts) {z0=std::min(z0,v.pos.z);z1=std::max(z1,v.pos.z);}
    const Vec3 n=X*-sign;
    // Sweep the door card inwards to meet the dash, following the side
    // glass and its sloping lower edge. The bright spear doubles as a pull.
    auto p=[&](float u,float h,float depth=0.f) {
        return Vec3(sign*(.778f-.069f*u+.018f*std::sin(PI*u)-depth),
                    g+h+.048f*u,lerpf(z0+.013f,z1-.015f,u));
    };
    size_t start=card.verts.size();
    patch(card,30,12,n,parchment,[&](float u,float v){return p(u,.192f+.663f*v);});
    patch(card,30,7,n,midnight,[&](float u,float v){return p(u,.764f+.130f*v,.021f*std::sin(PI*v)+.005f);});
    patch(card,30,4,Y,midnight,[&](float u,float v){return p(u,.894f-.024f*v,-.051f*v+.005f);});
    cover(card,start,Cover::Hide);
    start=card.verts.size();
    patch(card,30,12,n,butter,[&](float u,float v){
        float bow=std::sin(PI*u);
        return p(.03f+.94f*u,.532f+.181f*bow*(2*v-1),.014f*bow+.005f);
    });
    cover(card,start,Cover::Quilted);
    start=card.verts.size();
    for(int i=0;i<28;i++) {
        float u=i/28.f,v=(i+1)/28.f;
        auto arc=[&](float t){
            return p(.03f+.94f*t,.532f+.181f*std::sin(PI*t),.022f);
        };
        addCyl(card,arc(u),arc(v),.006f,steel,9);
        addCyl(card,p(u,.782f,.014f),p(v,.782f,.014f),.002f,parchment,7);
    }
    cover(card,start,Cover::Brushed);
    start=card.verts.size();
    pad(card,p(.445f,.451f,.042f),{.058f,.035f,(z1-z0)*.365f},.032f,midnight,Quat::rotY(-sign*.055f));
    cover(card,start,Cover::Hide);
    start=card.verts.size();
    for(int i=0;i<16;i++) {
        auto pull=[&](float t){return p(.51f+.168f*t,.477f+.197f*t,.043f+.028f*std::sin(t*PI));};
        addCyl(card,pull(i/16.f),pull((i+1)/16.f),.013f,edge,12);
    }
    for(float u:{.38f,.43f})pad(card,p(u,.49f,.058f),{.017f,.005f,.021f},.003f,steel);
    cover(card,start,Cover::Brushed);
    disc(card,p(.815f,.384f,.014f),n,.077f,graphite,40);
    sweepArc(p(.815f,.384f,.014f),n,Y,Z,.078f,0,TWO_PI,44,.003f,.004f,steel,card);
}

} // namespace monarque

void Design::monarqueCabin() {
    using namespace monarque;
    Mesh& c=m.cabin;
    const size_t lining=c.verts.size();
    surround(true);
    for(size_t i=lining;i<c.verts.size();i++)c.verts[i].col=midnight;
    // Extend the carpet under the pedal box and up to the scuttle.
    patch(c,12,6,Y,midnight,[&](float u,float v) {
        return Vec3(.762f*(2*u-1),g+.161f+.022f*v,-.58f+1.652f*v);
    });
    patch(c,12,5,-Z,midnight,[&](float u,float v){
        return Vec3(.758f*(2*u-1),g+.146f+.535f*v,1.028f);
    });
    // The rear-view mirror hangs from the roof seam just inside the glass.
    addCyl(c,{0,g+1.197f,.651f},{0,g+1.133f,.624f},.011f,shadow,14);
    pad(c,{0,g+1.125f,.613f},{.112f,.027f,.014f},.012f,midnight);
    patch(m.shell,2,10,-Z,{.39f,.52f,.63f},[&](float u,float v) {
        float h=2*v-1;
        return Vec3((.104f-.005f*sq(h*h))*(2*u-1),g+1.125f+.020f*h,.5985f);
    });
    for(int i=0;i<2;i++) {
        Vec3 p=(i?cab.pedalGas:cab.pedalBrake)+Vec3(0,.054f,.063f);
        Quat q=Quat::rotX(.386f);
        addCyl(c,p,p+Vec3(0,.165f,.075f),.014f,graphite,10);
        pad(m.metal,p,{i?.028f:.045f,.064f,.006f},.005f,steel,q);
        for(int j=-2;j<=2;j++)
            addBox(c,p+rotate(q,Vec3(0,j*.021f,-.006f)),{i?.023f:.038f,.004f,.002f},q,enamel);
    }
    wheel(m.steering);
    instruments(m,{cab.wheelHub.x,g+.714f,.748f},kind);
    console(m,g);
    const Vec3 axis=rotate(cab.wheelRot,Z);
    addCyl(c,cab.wheelHub,cab.wheelHub-axis*.322f,.046f,midnight,28);
    addCyl(c,cab.wheelHub-axis*.054f,cab.wheelHub-axis*.169f,.055f,shadow,28);
    auto dash=[&](float u,float v) {
        float x=(2*u-1)*.756f,t=x/.756f;
        const float cavity=smooth((.253f-std::fabs(x-cab.wheelHub.x))/.041f);
        const float stack=smooth((.165f-std::fabs(x))/.038f);
        float corner=smooth((std::fabs(x)-.592f)/.155f);
        float z=.624f+.269f*cavity+.186f*stack+.044f*t*t;
        return Vec3(x,g+.793f+.083f*corner+.034f*v-.006f*t*t+.022f*std::sin(PI*v),lerpf(z,1.282f-.20f*t*t,v));
    };
    patch(c,72,14,Y,midnight,dash);
    auto roll=[&](float u,float v) {
        float a=v*PI;
        return dash(u,0)+Vec3(0,.064f*(std::cos(a)-1),-.032f*std::sin(a));
    };
    patch(c,72,12,-Z,blueHide,roll);
    patch(c,72,6,-Z,parchment,[&](float u,float v) {
        return dash(u,0)+Vec3(0,-.128f-.209f*v,.019f+.076f*sq(v)-.018f*std::sin(PI*v));
    });
    patch(c,72,2,-Z,midnight,[&](float u,float v){
        return dash(u,0)+Vec3(0,-.125f-.025f*v,-.003f);
    });
    patch(m.metal,72,1,-Z,steel,[&](float u,float v){
        return dash(u,0)+Vec3(0,-.131f-.006f*v,-.004f);
    });
    for(int i=0;i<164;i++) {
        Vec3 a=roll(i/164.f,.307f)-Z*.0013f,d=roll((i+.68f)/164,.307f)-Z*.0013f;
        stroke(c,-Z,a,d,.0014f,butter);
    }
    for(float sign:{-1.f,1.f}) {
        seat(c,{sign*std::fabs(cab.hip.x),cab.hip.y,cab.hip.z});
        door(m.panel[sign<0?PanelDoorL:PanelDoorR],sign,g);
        // Inner rear quarter and headliner close the single-sided shell.
        patch(c,22,9,X*-sign,midnight,[&](float u,float v){
            return Vec3(sign*(.707f+.08f*u-.139f*v),g+.19f+.994f*v,-.705f+(.567f-.109f*v)*u);
        });
        patch(c,20,8,-Y,midnight,[&](float u,float v){
            return Vec3(sign*(.478f+.148f*v),g+1.235f-.062f*sq(v),-.646f+1.305f*u);
        });
        patch(c,14,5,Y,midnight,[&](float u,float v){
            return Vec3(sign*(.535f+.246f*v),g+.187f+.033f*v,-.63f+1.61f*u);
        });
        patch(c,8,6,X*-sign,midnight,[&](float u,float v){
            return Vec3(sign*.751f,g+.143f+.361f*v,-.623f+1.529f*u);
        });
        size_t weave=c.verts.size();
        pad(c,{sign*.38f,g+.178f,.344f},{.234f,.013f,.428f},.010f,blueHide);
        cover(c,weave,Cover::Cloth);
        vent(m,{sign*.661f,g+.722f,.619f},Quat::rotY(sign*.095f),.039f);
        patch(c,22,6,Vec3(-sign,-.1f,-.5f),midnight,[&](float u,float v){
            return Vec3(sign*(.563f+.108f*u+.059f*v+.033f*std::sin(PI*u)),g+1.202f-.308f*u-.035f*v,
                        .581f+.506f*u-.122f*v-.046f*std::sin(PI*v));
        });
        patch(c,14,6,-Y,midnight,[&](float u,float v){
            return Vec3(sign*(.461f+.166f*u),g+1.185f-.029f*u,.368f+.316f*v);
        });
        // The scuttle and door liner overlap only beyond the speaker.
        patch(c,10,4,X*-sign,midnight,[&](float u,float v){
            return Vec3(sign*.75f,g+.161f+.68f*v,.696f+.371f*u);
        });
        patch(c,12,5,-Z,midnight,[&](float u,float v){
            return Vec3(sign*(.599f+.16f*u),g+.294f+.56f*v,.964f);
        });
    }
}
