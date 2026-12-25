// 1975 930-inspired cabin. All dimensions are in chassis metres except
// the steering wheel (hub-local) and selector (translated with the gear).
namespace luft {
namespace scale=CarBody::luft75;
using dialPrint::stroke;
using dialPrint::dialNumber;
const Vec3 leather(.041f,.036f,.033f),coal(.021f,.019f,.019f),bakelite(.009f,.012f,.016f);
const Vec3 brick(.34f,.065f,.036f),wine(.145f,.022f,.014f),tobacco(.206f,.056f,.027f);
const Vec3 beech(.73f,.54f,.325f),ivory(.864f,.827f,.687f),orange(.96f,.098f,.008f);
const Vec3 brushed(.47f,.51f,.57f),charcoal(.087f,.088f,.088f),dialInk(.006f,.009f,.010f);

void binnacle(CarBody::CityModel& m,Vec3 tach,CarKind kind) {
    auto& c=m.cabin;
    auto& b=m.glow;
    const Quat q=Quat::rotX(scale::rake);
    const Vec3 up=rotate(q,Y),out=rotate(q,-Z);
    auto point=[&](float x,float y,float z=0.f){return tach+X*x+up*y+out*z;};
    // The top of the rolled instrument hood flows down at both ends.
    auto hood=[&](float u,float v){
        float x=u*2-1;
        return point(.242f*x,.104f-.063f*x*x-.08f*sq(sq(x*x))-.018f*v,
                     .042f-.248f*v-.021f*x*x);
    };
    patch(c,54,8,Y,leather,hood);
    patch(c,54,5,out,coal,[&](float u,float v){
        return hood(u,0)-up*(.014f*v)+out*(.004f*std::sin(PI*v));
    });
    patch(c,54,3,-Y,bakelite,[&](float u,float v){return hood(u,v)-up*.014f;});
    patch(c,54,4,out,coal,[&](float u,float v){
        return lerp(hood(u,.294f)-up*.014f,point((2*u-1)*.241f,-.115f,-.037f),v);
    });
    for(float side:{-1.f,1.f})
        pad(c,point(side*.234f,-.075f,-.038f),{.013f,.044f,.066f},.012f,coal,q);
    m.dial[1]=tach;
    m.dial[0]=scale::gauge(tach,1);
    m.readout=m.dial[0]-up*.022f;
    for(int i=-2;i<=2;i++) {
        Vec3 p=scale::gauge(tach,i);
        const float r=i==0?.052f:std::abs(i)==1?.0425f:.034f;
        auto mark=[&](float x,float y){return p+X*x+up*y-out*.004f;};
        auto ray=[&](float a){return X*std::sin(a)+up*std::cos(a);};
        addCyl(c,p-out*.055f,p-out*.007f,r+.004f,coal,48);
        disc(b,p-out*.006f,out,r,dialInk,56);
        sweepArc(p-out*.005f,out,up,X,r+.0025f,0,TWO_PI,48,.004f,.0036f,bakelite,c);
        sweepArc(p-out*.002f,out,up,X,r,0,TWO_PI,48,.001f,.00085f,graphite,m.metal);
        if(i==0||i==1) {
            const int count=i?6:8;
            const float redline=carSpec(kind).engine.redlineRpm/scale::rpmMax;
            for(int j=0;j<=count*5;j++) {
                float t=float(j)/(5*count);
                Vec3 d=ray(scale::sweep*(2*t-1));
                Vec3 tint=!i&&t>=redline?orange:ivory;
                stroke(b,out,mark(0,0)+d*(r-.0028f),mark(0,0)+d*(r-(j%5?.006f:.010f)),
                       j%5?.00075f:.00165f,tint);
                if(j%5==0)dialNumber(b,q,mark(0,0)+d*(r-.016f),(j/5)*(i?50:1),i?.133f:.182f,ivory);
            }
            if(!i)sweepArc(p-out*.003f,out,up,X,r-.0028f,scale::sweep*(2*redline-1),scale::sweep,18,.0006f,.0016f,orange,b);
            lcdLegend(b,mark(-.009f,.013f),q,i?"KM/H":"RPM",1.37f,ivory);
            Vec3 display=i?m.readout:scale::gear(tach);
            pad(b,display-out*.0026f,{i?.0155f:.0095f,.009f,.0008f},.0006f,Vec3(.024f,.029f,.024f),q);
        } else if(i==2) {
            for(int j=0;j<60;j++){
                Vec3 d=ray(TWO_PI*j/60);
                stroke(b,out,mark(0,0)+d*.031f,mark(0,0)+d*(j%5?.029f:.025f),j%5?.0006f:.0017f,ivory);
                if(j%15==0)dialNumber(b,q,mark(0,0)+d*.020f,j?j/5:12,.125f,ivory);
            }
        } else {
            // The two combination gauges use independent, offset pivots.
            for(float sign:{-1.f,1.f}) {
                Vec3 pivot=mark(.007f*sign,0);
                for(int j=-4;j<=4;j++){
                    Vec3 d=ray(sign*(HALF_PI+j*.167f));
                    stroke(b,out,pivot+d*(r-.010f),pivot+d*(r-(j%2?.012f:.016f)),.0012f,
                           j==4&&i==-2?orange:ivory);
                }
                if(i==-2||sign>0)stroke(b,out,pivot,pivot+ray(sign*(1.38f+.29f*sign))*(r-.012f),.00145f,orange);
                disc(c,pivot+out*.006f,out,.0037f,bakelite,16);
            }
            lcdLegend(b,mark(-.008f,.005f),q,i==-1?"TEMP":"FUEL",1.08f,ivory);
            lcdLegend(b,mark(-.006f,-.011f),q,i==-1?"BAR":"OIL",1.f,ivory);
            continue;
        }
        disc(c,p+out*.0017f,out,.006f,bakelite,24);
        disc(m.metal,p+out*.0021f,out,.0026f,graphite,18);
    }
    patch(m.needle,1,2,-Z,Vec3(1),[&](float u,float v){
        return Vec3((u*2-1)*lerpf(.0018f,.00079f,v),-.009f+v*.056f,0);
    });
}
void steering(Mesh& w) {
    // Thin stitched leather rim with the early broad horn pad and two
    // recessed horizontal spokes. +Z is towards the driver in hub space.
    sweepArc({},Z,X,Y,.167f,0,TWO_PI,112,.019f,.018f,leather,w);
    for(int j=0;j<128;j++) {
        auto p=[&](float a){return (X*std::sin(a)+Y*std::cos(a))*.156f+Z*.0157f;};
        stroke(w,Z,p(TWO_PI*j/128),p(TWO_PI*(j+.54f)/128),.0011f,charcoal);
    }
    for(float sign:{-1.f,1.f}) {
        pad(w,{sign*.104f,-.012f,-.005f},{.062f,.021f,.009f},.008f,coal,Quat::rotZ(.172f*sign));
        auto arm=[&](float u,float v){
            float x=.049f+.103f*u;
            float h=.022f-.008f*u+.007f*std::sin(PI*u);
            return Vec3(sign*x,-.021f+.025f*u+h*(2*v-1),.018f-.011f*u+.006f*std::sin(PI*v));
        };
        patch(w,18,7,Z,leather,arm);
        for(float e:{0.f,1.f})patch(w,18,2,Y*(2*e-1),coal,[&](float u,float v){return arm(u,e)-Z*(.021f*v);});
        patch(w,6,3,Z,graphite,[&](float u,float v){
            return Vec3(sign*(.029f+.017f*u+.004f*v),-.045f-.114f*u,.009f-.008f*u);
        });
        pad(w,{sign*.144f,-.003f,0},{.013f,.029f,.014f},.011f,leather,Quat::rotZ(sign*.15f));
    }
    pad(w,{0,-.107f,0},{.036f,.062f,.011f},.010f,coal);
    pad(w,{0,-.105f,.008f},{.026f,.051f,.006f},.005f,leather);
    addCyl(w,-Z*.083f,Z*.014f,.045f,bakelite,40);
    disc(w,-Z*.083f,-Z,.045f,coal,40);
    pad(w,{0,.002f,.011f},{.084f,.043f,.021f},.020f,coal);
    pad(w,{0,.002f,.024f},{.079f,.039f,.015f},.014f,leather);
    // Lettering embossed into the leather rather than a modern badge.
    lcdLegend(w,{.033f,-.005f,.0394f},Quat::rotY(PI),"LUFT",4.42f,graphite);
}

// Period radio and heating controls, recessed into the horizontal fascia.
void dashControls(CarBody::CityModel& m,float g) {
    Mesh& c=m.cabin;
    Mesh& metal=m.metal;
    auto& b=m.glow;
    const Vec3 white(.72f,.702f,.606f),amber(.97f,.464f,.092f);
    auto knob=[&](Vec3 p,float radius,Vec3 color) {
        addCyl(c,p+Z*.012f,p-Z*.002f,radius+.002f,coal,28);
        sweepArc(p,-Z,X,Y,radius,0,TWO_PI,28,.0017f,.002f,graphite,metal);
        addCyl(c,p,p-Z*.018f,radius*.89f,color,26);
        disc(c,p-Z*.0181f,-Z,radius*.89f,color,26);
        for(int k=0;k<16;k++) {
            float a=TWO_PI*k/16;
            Vec3 d=(X*std::sin(a)+Y*std::cos(a))*(radius*.88f);
            addCyl(c,p+d,p+d-Z*.017f,.00086f,graphite,5);
        }
    };
    const float cx=.021f;
    // The radio has a backlit tuning scale, a moving-coil style marker,
    // twin knurled knobs, chrome surround and a row of mechanical presets.
    Vec3 radio(cx,g+.574f,.213f);
    pad(metal,radio,{.119f,.045f,.013f},.006f,brushed);
    pad(c,radio-Z*.009f,{.115f,.042f,.007f},.005f,bakelite);
    pad(b,radio+Vec3(0,.011f,-.016f),{.072f,.019f,.0014f},.001f,{.044f,.031f,.014f});
    for(int i=0;i<41;i++){
        float x=.00325f*(i-20);
        addBox(b,radio+Vec3(x,.018f,-.0183f),{.00038f,i%5?.002f:.004f,.00018f},flat,beech);
        if(!(i%10))dialNumber(b,flat,radio+Vec3(x,.006f,-.0185f),88+i/2,.099f,white);
    }
    addBox(b,radio+Vec3(-.021f,.011f,-.019f),{.00075f,.015f,.0003f},flat,orange);
    for(int i=0;i<5;i++){
        Vec3 key=radio+Vec3((i-2)*.028f,-.021f,-.022f);
        pad(c,key,{.012f,.009f,.008f},.003f,graphite);
        lcdLegend(b,key+Vec3(-.004f,-.003f,-.0084f),flat,i<2?"AM":"FM",1.02f,white);
    }
    for(float side:{-1.f,1.f}) {
        Vec3 p=radio+Vec3(.095f*side,.002f,-.017f);
        knob(p,.016f,coal);
        disc(metal,p-Z*.019f,-Z,.009f,brushed);
    }
    Vec3 heat(cx,g+.665f,.217f);
    pad(c,heat,{.110f,.038f,.021f},.005f,bakelite);
    for(int i=0;i<3;i++) {
        Vec3 p=heat+Vec3(0,.021f-i*.021f,-.022f);
        pad(c,p,{.089f,.004f,.002f},.001f,coal);
        addBox(metal,p+Y*.004f,{.087f,.0007f,.0009f},flat,graphite);
        auto tint=i==2?orange:i?white:Vec3(.15f,.45f,.79f);
        for(int j=0;j<10;j++)addBox(b,p+Vec3((j-4.5f)*.018f,.006f,-.001f),{.001f,.0012f,.0004f},flat,tint);
        Vec3 tab=p+Vec3(i==0?-.054f:i==1?.047f:-.012f,0,-.009f);
        pad(c,tab,{.014f,.006f,.011f},.003f,i==2?Vec3(.66f,.025f,.01f):graphite);
        addBox(b,tab-Z*.0112f,{.001f,.0034f,.0005f},flat,tint);
    }
    Vec3 hazard(-.129f,g+.572f,.212f);
    knob(hazard,.018f,{.59f,.019f,.005f});
    for(int i=0;i<3;i++) {
        auto corner=[&](int j){return hazard-Z*.0186f+(X*std::sin(j*TWO_PI/3)+Y*std::cos(j*TWO_PI/3))*.010f;};
        stroke(b,-Z,corner(i),corner(i+1),.0016f,ivory);
    }
    for(float x:{-.582f,-.526f,-.197f}) {
        Vec3 p(x,g+.554f,.205f);
        knob(p,.018f,bakelite);
        disc(metal,p-Z*.0185f,-Z,.006f,graphite);
    }
    // Padded glovebox with the single central turn latch. A slim grille
    // sits flush at each end, below the top roll.
    pad(c,{.389f,g+.612f,.256f},{.217f,.083f,.018f},.009f,bakelite);
    pad(c,{.389f,g+.612f,.243f},{.211f,.078f,.010f},.009f,leather);
    knob({.389f,g+.657f,.225f},.015f,bakelite);
    addBox(metal,{.389f,g+.657f,.206f},{.006f,.0012f,.0006f},flat,brushed);
    for(float sign:{-1.f,1.f}) {
        Vec3 p(sign*.629f,g+.660f,.226f);
        pad(c,p,{.029f,.048f,.029f},.006f,bakelite);
        for(int i=-4;i<=4;i++)addBox(c,p+Vec3(0,.009f*i,-.03f),{.022f,.0018f,.003f},flat,graphite);
    }
    // Row of speaker slots, clear of the instrument hood.
    for(int i=-5;i<=10;i++) {
        float x=.012f*i,v=.578f;
        float z=lerpf(.243f+.023f*sq(x/.675f),.869f-.171f*sq(x/.675f),v);
        float y=lerpf(.765f,.878f,v)+.021f*std::sin(PI*v);
        addBox(c,{x,g+y+.001f,z},{.0033f,.0011f,.04f},Quat::rotX(-.167f),bakelite);
    }
    // Low floor tunnel and the padded A/C pod used on early cars.
    pad(c,{0,g+.230f,-.152f},{.096f,.061f,.598f},.021f,coal);
    pad(c,{0,g+.319f,.161f},{.114f,.096f,.122f},.017f,leather);
    pad(c,{0,g+.365f,.044f},{.110f,.048f,.009f},.005f,bakelite);
    for(float side:{-1.f,1.f}){
        Vec3 p(side*.050f,g+.37f,.031f);
        knob(p,.023f,coal);
        addBox(metal,p-Z*.019f,{.0016f,.013f,.001f},Quat::rotZ(side*.60f),brushed);
        for(int i=-3;i<=3;i++){
            Vec3 d=X*std::sin(i*.54f)+Y*std::cos(i*.54f);
            stroke(b,-Z,p+d*.028f,p+d*.032f,.0016f,side<0?white:amber);
        }
    }
    const Vec3 gate=scale::boot(g);
    // Five folds of the gaiter contract towards the moving shaft.
    for(int k=0;k<5;k++) {
        float r=.043f+.009f*(4-k);
        Vec3 p=gate-Y*(.106f-.021f*k);
        addCyl(c,p-Y*.012f,p+Y*.012f,r,coal,36);
        disc(c,p+Y*.012f,Y,r,coal,36);
        sweepArc(p,Y,X,Z,r,0,TWO_PI,44,.009f,.008f,leather,c);
    }
    Mesh& shifter=m.lever;
    addCyl(shifter,-Y*.070f,Y*.120f,.009f,brushed,22);
    for(int i=0;i<8;i++) {
        float a=(i+.5f)*PI/4;
        patch(shifter,6,14,{std::sin(a),0,std::cos(a)},bakelite,[&](float u,float v){
            float t=(i+u)*PI/4,h=(v-.5f)*PI;
            return Vec3(.034f*std::sin(t)*std::cos(h),.133f+.036f*std::sin(h),.034f*std::cos(t)*std::cos(h));
        });
    }
    const Quat cap=Quat::rotX(1.03f);
    const Vec3 n=rotate(cap,-Z),up=rotate(cap,Y),center=Y*.133f+n*.0355f;
    disc(shifter,center,n,.023f,coal,32);
    sweepArc(center,n,X,up,.023f,0,TWO_PI,32,.0009f,.001f,brushed,shifter);
    stroke(shifter,n,center-X*.011f+n*.0005f,center+X*.011f+n*.0005f,.001f,ivory);
    for(int j=-1;j<=1;j++){
        Vec3 p=center+X*(j*.011f)+n*.0005f;
        stroke(shifter,n,p-up*.005f,p+up*.005f,.001f,ivory);
        for(int k=0;k<2;k++)dialNumber(shifter,cap,p+up*(k?-.010f:.010f),3+2*j+k,.096f,ivory);
    }
    addCyl(c,{.098f,g+.285f,-.581f},{.113f,g+.342f,-.265f},.013f,graphite,12);
    addCyl(c,{.107f,g+.325f,-.375f},{.113f,g+.348f,-.248f},.019f,bakelite,20);
    disc(metal,{.113f,g+.348f,-.248f},Z,.009f,brushed,18);
}

void seat(Mesh& c,Vec3 hip) {
    // Width follows the surviving upper seatback of the 8568d9 source:
    // broad shoulders taper to the narrow, integral rounded headrest.
    auto seatWidth=[](float v){
        return .19f+.022f*std::sin(PI*v)-.078f*smooth((v-.54f)/.312f)-.041f*smooth((v-.916f)/.084f);
    };
    auto spine=[&](float v){
        return hip+Vec3(0,-.069f+.805f*v,-.112f-.188f*v-.012f*std::sin(PI*v));
    };
    auto cushion=[&](float u,float v) {
        float x=2*u-1;
        return hip+Vec3((.119f+.012f*v)*x,-.064f+.055f*v+.015f*x*x+.006f*std::sin(PI*v)-.017f*std::pow(v,10.f),
                        -.105f+v*.491f);
    };
    auto insert=[&](float u,float v) {
        float x=2*u-1;
        return spine(.742f*v)+Vec3((.12f-.017f*v)*x,.006f,.014f+.019f*x*x+.018f*std::sin(PI*v));
    };
    const size_t fabric=c.verts.size();
    patch(c,20,20,Y,{.37f,.043f,.027f},cushion);
    patch(c,20,32,Z,{.37f,.043f,.027f},insert);
    cover(c,fabric,Cover::Plaid);
    pad(c,hip+Vec3(0,-.124f,.126f),{.198f,.073f,.269f},.052f,wine);
    patch(c,18,8,Z,brick,[&](float u,float v){
        return cushion(u,1)+Vec3(0,-v*.118f,.018f*std::sin(PI*v));
    });
    auto roll=[&](float sign,float t,float v) {
        // Both side pillows begin at the insert seam. Their noses wrap
        // around the rib cage, folding back into the rear cover.
        float a=v*PI;
        const float half=seatWidth(.742f*t);
        Vec3 p=insert(sign>0?1.f:0.f,t);
        float drop=.103f*v*v*v;
        return p+Vec3(sign*(half-std::fabs(p.x-hip.x))*std::sin(a*.72f),0,
                      (.065f+.023f*std::sin(PI*t)-.038f*smooth((t-.78f)/.22f))*std::sin(a)-drop);
    };
    for(float sign:{-1.f,1.f}){
        auto padEdge=[&](float t,float v) {
            Vec3 p=cushion(sign>0?1.f:0.f,t);
            return p+Vec3(sign*(.079f+.018f*std::sin(PI*t))*std::sin(v*PI*.72f),
                          (.113f-.056f*t)*std::sin(PI*v)-.104f*v*v*v,.007f*std::sin(PI*v));
        };
        patch(c,28,10,Y,brick,[&](float u,float v){return padEdge(u,.48f*v);});
        patch(c,28,10,X*sign,brick,[&](float u,float v){return padEdge(u,.48f+.52f*v);});
        patch(c,18,6,Z,brick,[&](float u,float v){
            return lerp(padEdge(1,u),hip+Vec3(.154f*sign,-.143f,.384f),v);
        });
        patch(c,34,11,Z,brick,[&](float u,float v){return roll(sign,u,.45f*v);});
        patch(c,34,12,X*sign,brick,[&](float u,float v){return roll(sign,u,.45f+.55f*v);});
        patch(c,12,5,Y,brick,[&](float u,float v) {
            return lerp(roll(sign,1,u),spine(.734f)+Vec3(sign*.066f,.012f,-.06f*u),v);
        });
        patch(c,25,6,-Z,wine,[&](float u,float v){
            Vec3 p=roll(sign,u,1);
            return lerp(p,spine(.742f*u)-Z*.092f,v);
        });
        for(int j=0;j<30;j++){
            float t=j/30.f,d=(j+1)/30.f;
            addCyl(c,roll(sign,t,.39f),roll(sign,d,.39f),.0032f,coal,7);
            addCyl(c,padEdge(t,.45f),padEdge(d,.45f),.0029f,coal,7);
            addCyl(c,roll(sign,t,0),roll(sign,d,0),.0029f,wine,7);
            addCyl(c,padEdge(t,0),padEdge(d,0),.0029f,wine,7);
        }
        addBox(c,hip+Vec3(.152f*sign,-.202f,.099f),{.014f,.024f,.222f},flat,graphite);
        Vec3 p=hip+Vec3(.21f*sign,.016f,-.053f);
        addCyl(c,p-X*sign*.045f,p,.041f,coal,24);
        disc(c,p+X*sign*.001f,X*sign,.041f,bakelite,24);
        disc(c,p+X*sign*.002f,X*sign,.027f,graphite,20);
    }
    for(int i=0;i<8;i++){
        float angle=PI*(i+.5f)/4;
        patch(c,6,17,{std::sin(angle),0,std::cos(angle)},brick,[&](float u,float v){
            float a=PI*(i+u)/4,t=.704f+.296f*v;
            float x=std::sin(a),z=std::cos(a);
            return spine(t)+Vec3(seatWidth(t)*std::copysign(std::pow(std::fabs(x),.69f),x),
                -.02f*std::pow(v,6.f)*x*x,-.021f+.074f*z);
        });
    }
    patch(c,18,12,Y,brick,[&](float u,float v) {
        float a=2*u-1,b=2*v-1;
        return spine(1)+Vec3(.071f*a,.012f-.028f*a*a-.016f*b*b,-.021f+.074f*b);
    });
    for(int j=0;j<36;j++){
        auto pipe=[&](float t) {
            float a=TWO_PI*t,x=std::sin(a);
            return spine(.766f)+Vec3(seatWidth(.766f)*std::copysign(std::pow(std::fabs(x),.69f),x),0,-.021f+.0745f*std::cos(a));
        };
        addCyl(c,pipe(j/36.f),pipe((j+1)/36.f),.0024f,wine,6);
    }
    for(int k=1;k<=3;k++) {
        float t=.2f*k;
        for(int i=0;i<15;i++)
            addCyl(c,insert(i/15.f,t),insert((i+1)/15.f,t),.0019f,wine,6);
    }
}
void door(Mesh& card,float sign,float g) {
    float z0=10,z1=-10;
    for(auto& v:card.verts){z0=std::min(z0,v.pos.z);z1=std::max(z1,v.pos.z);}
    float mid=.5f*(z0+z1),half=.5f*(z1-z0)-.018f;
    Vec3 inward=-sign*X;
    auto p=[&](float y,float t,float depth=0.f){return Vec3(sign*(.653f-depth),g+y,mid+t*half);};
    size_t start=card.verts.size();
    pad(card,p(.55f,0),{.020f,.336f,half},.019f,brick);
    pad(card,p(.839f,0,.019f),{.033f,.044f,half},.026f,leather);
    cover(card,start,Cover::Hide);
    start=card.verts.size();
    pad(card,p(.644f,0,.022f),{.008f,.132f,half*.956f},.007f,{.31f,.041f,.025f});
    cover(card,start,Cover::Plaid);
    start=card.verts.size();
    pad(card,p(.387f,-.028f,.043f),{.05f,.104f,half*.882f},.035f,wine);
    pad(card,p(.48f,-.028f,.064f),{.048f,.015f,half*.856f},.011f,coal);
    pad(card,p(.516f,-.278f,.064f),{.056f,.032f,half*.57f},.021f,brick);
    pad(card,p(.605f,.257f,.077f),{.030f,.103f,.027f},.017f,leather,Quat::rotX(.41f));
    pad(card,p(.698f,.31f,.05f),{.042f,.026f,.082f},.014f,coal);
    pad(card,p(.702f,.31f,.091f),{.006f,.011f,.064f},.004f,brushed);
    for(float t:{-.47f,-.35f})pad(card,p(.818f,t,.052f),{.008f,.015f,.022f},.004f,bakelite);
    cover(card,start,Cover::Hide);
    Vec3 speaker=p(.389f,.62f,.102f);
    disc(card,speaker,inward,.079f,bakelite,40);
    sweepArc(speaker,inward,Y,Z,.078f,0,TWO_PI,48,.0045f,.0052f,graphite,card);
    for(int j=-9;j<=9;j++) {
        float h=.0074f*j;
        addBox(card,speaker+Y*h+inward*.003f,{.002f,.0012f,std::sqrt(sq(.072f)-h*h)},flat,graphite);
    }
}

} // namespace luft
void Design::luft75Cabin() {
    using namespace luft;
    Mesh& c=m.cabin;
    const size_t liner=c.verts.size();
    surround(true);
    for(size_t i=liner;i<c.verts.size();i++) c.verts[i].col=coal;
    steering(m.steering);
    dashControls(m,g);
    binnacle(m,{cab.wheelHub.x,g+.734f,.280f},kind);
    Vec3 axis=rotate(cab.wheelRot,Z);
    addCyl(c,cab.wheelHub,cab.wheelHub-axis*.359f,.032f,coal,32);
    addCyl(c,cab.wheelHub-axis*.078f,cab.wheelHub-axis*.188f,.042f,bakelite,36);
    disc(c,cab.wheelHub-axis*.078f,axis,.042f,coal,36);
    // Horizontal padded dash with the instrument panel set back into it.
    auto dash=[&](float u,float v) {
        float x=.675f*(2*u-1),x2=sq(x/.675f);
        float recess=smooth((.280f-std::fabs(x-cab.wheelHub.x))/.043f);
        float h=.765f+.067f*recess;
        return Vec3(x,g+lerpf(h,.878f,v)+.021f*std::sin(v*PI),
                    lerpf(.243f+.127f*recess+.023f*x2,.869f-.171f*x2,v));
    };
    patch(c,76,15,Y,luft::leather,dash);
    // Demister slots follow the base of the curved windscreen.
    for(float sign:{-1.f,1.f}) for(int j=0;j<3;j++) {
        patch(c,24,2,Y,bakelite,[&](float u,float v) {
            float width=.125f-.004f*j;
            return dash(.5f+sign*(.256f+width*(2*u-1)),.812f+.024f*j+.011f*v)+Y*.0012f;
        });
    }
    patch(c,76,2,Y,coal,[&](float u,float v){return dash(u,.057f+.006f*v)+Y*.0012f;});
    patch(c,76,10,-Z,luft::leather,[&](float u,float v){
        return dash(u,0)-Y*(.069f*v)-Z*(.021f*std::sin(PI*v));
    });
    patch(c,76,5,-Z,coal,[&](float u,float v){
        return dash(u,0)-Y*(.069f+v*.235f)+Z*(.014f*v);
    });
    pad(c,{0,g+.526f,.346f},{.671f,.102f,.083f},.023f,coal);
    pad(c,{0,g+.479f,.260f},{.662f,.041f,.023f},.021f,brick);
    pad(c,{0,g+.523f,.237f},{.668f,.006f,.008f},.005f,bakelite);
    for(float sign:{-1.f,1.f}) {
        seat(c,{sign*std::fabs(cab.hip.x),cab.hip.y,cab.hip.z});
        door(m.panel[sign<0?PanelDoorL:PanelDoorR],sign,g);
        // Window channels, toeboard, side sill and the return around the
        // rear wheel housing. The lower window edge is at 0.876 metres.
        patch(c,14,7,X*-sign-Z,coal,[&](float u,float v){
            return Vec3(sign*(.515f+.122f*u+.051f*v),g+1.246f-.356f*u-.031f*v,
                        .319f+.358f*u-.074f*v-.021f*std::sin(PI*v));
        });
        patch(c,13,6,-Y,coal,[&](float u,float v){
            return Vec3(sign*(.449f+.139f*v),g+1.292f-.093f*v,-.927f+1.278f*u);
        });
        patch(c,9,7,X*-sign,brick,[&](float u,float v){
            return Vec3(sign*(.595f+.08f*u+.008f*v),g+.153f+.738f*v,-1.189f+.854f*u);
        });
        patch(c,10,6,X*-sign,coal,[&](float u,float v){
            return Vec3(sign*(.566f+.039f*u-.025f*v),g+.843f+.368f*v,-1.209f+.392f*u-.23f*v);
        });
        patch(c,20,5,Y,coal,[&](float u,float v){
            return Vec3(sign*(.51f+.164f*v),g+.197f+.064f*v,-1.043f+1.71f*u);
        });
        patch(c,10,5,X*-sign,coal,[&](float u,float v){
            return Vec3(sign*.649f,g+.191f+.705f*v,.191f+.602f*u);
        });
        patch(c,14,6,Y,coal,[&](float u,float v){
            return Vec3(sign*(.586f+.085f*u),g+.765f+.092f*u+.033f*v,.215f+.539f*v);
        });
        // Wiper and turn-signal stalks are fixed to the column.
        Vec3 knob=cab.wheelHub+Vec3(.167f*sign,.002f,.089f);
        addCyl(c,cab.wheelHub-axis*.128f,knob,.006f,coal);
        addCyl(c,knob-X*(.043f*sign),knob,.012f,bakelite,16);
        disc(c,knob,X*sign,.012f,coal);
    }
    patch(c,16,4,Y,coal,[&](float u,float v){return Vec3(.679f*(2*u-1),g+.191f,-1.12f+1.912f*v);});
    patch(c,12,4,-Z,coal,[&](float u,float v){return Vec3(.672f*(2*u-1),g+.185f+.423f*v,.564f);});
    for(int i=0;i<3;i++) {
        Vec3 p=(i==2?cab.pedalGas:cab.pedalBrake)+Vec3(i==0?-.083f:0,.060f,.086f);
        Quat q=Quat::rotX(.30f);
        addCyl(c,p,p+Vec3(0,-.078f,.032f),.012f,bakelite,9);
        pad(c,p,{.031f,i==2?.067f:.042f,.011f},.009f,rubber,q);
        for(int j=-2;j<=2;j++)addBox(c,p+rotate(q,{0,j*.013f,-.012f}),{.027f,.003f,.0014f},q,coal);
    }
    Vec3 mirror(0,g+1.131f,.359f);
    addCyl(c,mirror+Y*.014f,mirror+Vec3(0,.101f,.012f),.009f,coal);
    pad(c,mirror,{.117f,.033f,.017f},.013f,coal);
    patch(m.shell,1,10,-Z,{.39f,.52f,.63f},[&](float u,float v){
        float y=2*v-1;
        return mirror+Vec3((2*u-1)*(.109f-.006f*sq(y*y)),.027f*y,-.0176f);
    });
}
