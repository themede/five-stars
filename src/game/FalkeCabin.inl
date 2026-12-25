// The 2017 GT R layout. The fitted donor already supplies the bolsters,
// seat pads, four louvres and the bank of eight switches on the tunnel.
namespace falke {
using dialPrint::stroke;
using dialPrint::dialNumber;
namespace scale=CarBody::falke;
const Vec3 ink(.009f,.012f,.016f), hide(.042f,.045f,.052f), slate(.074f,.077f,.083f);
const Vec3 gold(1.f,.655f,.014f), steel(.47f,.51f,.57f), carbon(.032f,.036f,.042f);
const Vec3 dialBlack(.004f,.007f,.011f), frost(.85f,.91f,.98f);

void cluster(CarBody::CityModel& m,Vec3 center) {
    Mesh& b=m.glow;
    Mesh& c=m.cabin;
    const Quat q=Quat::rotX(scale::rake);
    Vec3 up=rotate(q,Y),out=rotate(q,-Z);
    auto at=[&](float x,float y,float z=0.f){return center+X*x+up*y+out*z;};
    // The brow has two raised arches and rolls down to meet the dashboard.
    auto brow=[&](float u,float v){
        float t=2*u-1,x=.187f*t;
        float h=.082f+.009f*std::sin(PI*std::fabs(t))-.102f*sq(sq(sq(t)));
        return at(x,h-.010f*v,.063f-.239f*v-.022f*t*t);
    };
    patch(c,60,8,Y,hide,brow);
    patch(c,60,4,out,slate,[&](float u,float v){
        return brow(u,0)-up*(.011f*v)+out*(.004f*std::sin(PI*v));
    });
    patch(c,60,4,-Y,ink,[&](float u,float v){return brow(u,v)-up*.011f;});
    patch(c,60,5,out,ink,[&](float u,float v){
        return lerp(brow(u,.39f)-up*.011f,at((2*u-1)*.187f,-.087f,-.037f),v);
    });
    for(float s:{-1.f,1.f})pad(c,at(.180f*s,-.054f,-.014f),{.009f,.039f,.054f},.008f,hide,q);
    pad(b,at(0,0,-.005f),{.032f,.053f,.002f},.001f,dialBlack,q);
    m.readout=at(0,.017f);
    lcdLegend(b,at(-.011f,-.001f),q,"KM/H",1.52f,frost);
    for(float sign:{-1.f,1.f}) {
        stroke(b,out,at(.019f*sign,-.032f),at(.010f*sign,-.032f),.0014f,gold);
        stroke(b,out,at(.024f*sign,.037f),at(0,.037f),.0008f,graphite);
    }
    for(int i=0;i<2;++i) {
        Vec3 p=at(i?.081f:-.081f,0);
        m.dial[i]=p;
        auto d=[&](float a){return up*std::cos(a)+X*std::sin(a);};
        addCyl(c,p-out*.054f,p-out*.004f,.060f,shadow,56);
        disc(b,p-out*.005f,out,.055f,dialBlack,64);
        sweepArc(p-out*.003f,out,up,X,.0565f,0,TWO_PI,64,.004f,.004f,steel,c);
        sweepArc(p-out*.0024f,out,up,X,.053f,0,TWO_PI,64,.001f,.0013f,ink,c);
        Vec3 face=p-out*.0035f;
        const int count=i?8:6, steps=i?5:6;
        for(int j=0;j<=count*steps;++j){
            float t=float(j)/(count*steps);
            float a=scale::sweep*(2*t-1);
            Vec3 color=i&&t>=carSpec(CarKind::Falke).engine.redlineRpm/scale::rpmMax?red:j%steps?frost:gold;
            stroke(b,out,face+d(a)*.0518f,face+d(a)*(j%steps?.047f:.043f),j%steps?.0008f:.0021f,color);
            if(!(j%steps))dialNumber(b,q,face+d(a)*.035f,j/steps*(i?1:60),i?.219f:.175f,frost);
        }
        lcdLegend(b,face-X*.009f-up*.015f,q,i?"RPM":"KM/H",1.23f,aluminium);
        sweepArc(face,out,up,X,.024f,-scale::sweep,scale::sweep,34,.0005f,.00065f,graphite,b);
        disc(c,p+out*.001f,out,.007f,steel,26);
        disc(c,p+out*.0014f,out,.005f,ink,24);
    }
    patch(m.needle,1,2,-Z,Vec3(1),[](float u,float v){
        return Vec3((u*2-1)*lerpf(.0019f,.00081f,v),-.010f+v*.060f,0);
    });
}

void wheel(Mesh& w) {
    // Variable section grips, a flattened lower chord and a yellow index.
    auto rim=[](float a,float b) {
        float x=std::sin(a),y=std::cos(a);
        float thumb=std::exp(-sq((y-.31f)*7.f));
        float r=.165f+(.020f+.004f*thumb)*std::cos(b)-.004f*thumb;
        float h=std::max(-.145f,.165f*y)+.020f*std::cos(b)*y;
        return Vec3(r*x,h,(.020f+.004f*thumb)*std::sin(b)+.006f*thumb);
    };
    for(int i=0;i<32;++i)for(int j=0;j<4;++j) {
        float a=(i+.5f)*TWO_PI/32,b=(j+.5f)*HALF_PI;
        Vec3 n=Vec3(std::sin(a),std::cos(a),0)*std::cos(b)+Z*std::sin(b);
        patch(w,4,4,n,slate,[&](float u,float v){return rim((i+u)*TWO_PI/32,(j+v)*HALF_PI);});
    }
    for(int j=0;j<4;++j) {
        float b=(j+.5f)*HALF_PI;
        patch(w,4,5,Y*std::cos(b)+Z*std::sin(b),gold,[&](float u,float v){
            float angle=(j+v)*HALF_PI;
            return rim(.093f*(u-.5f),angle)+(Y*std::cos(angle)+Z*std::sin(angle))*.0008f;
        });
    }
    for(int j=0;j<128;j++) {
        auto seam=[&](float a){return rim(a,2.26f)+Z*.0005f;};
        stroke(w,Z,seam(TWO_PI*j/128),seam(TWO_PI*(j+.57f)/128),.0011f,gold);
    }
    for(float s:{-1.f,1.f}){
        // Satin paddles, pierced bottom spoke and thumb switches.
        pad(w,{s*.119f,.017f,-.037f},{.016f,.062f,.006f},.005f,steel,Quat::rotZ(s*.185f));
        pad(w,{s*.084f,0,-.034f},{.046f,.016f,.007f},.005f,graphite);
        for(int j=0;j<(s<0?2:1);++j)
            addBox(w,{s*.111f,.054f,-.0305f},{.006f,.0013f,.0006f},Quat::rotZ(j*HALF_PI),ink);
        patch(w,14,7,Z,steel,[&](float u,float v){
            return Vec3(s*(.036f+.121f*u),-.009f-.011f*u+(.026f-.006f*u)*(2*v-1),
                        .021f-.016f*u+.005f*std::sin(PI*v));
        });
        patch(w,12,6,Z,steel,[&](float u,float v){
            return Vec3(s*(.010f+.043f*sq(1-u)+.014f*v),-.043f-.098f*u,
                        .017f+.005f*std::sin(PI*v)-.013f*u);
        });
        pad(w,{s*.096f,-.011f,.019f},{.033f,.022f,.008f},.007f,ink,Quat::rotZ(-s*.10f));
        Vec3 key(s*.092f,-.007f,.027f);
        disc(w,key,Z,.015f,graphite,20);
        disc(w,key+Z*.001f,Z,.012f,ink,20);
        for(int j=0;j<4;++j){
            float a=j*HALF_PI;
            addBox(w,key+Vec3(.010f*std::sin(a),.010f*std::cos(a),.0013f),{.002f,.0007f,.0003f},Quat::rotZ(-a),silver);
        }
        addBox(w,key+X*(s*.023f),{.004f,.010f,.002f},flat,steel);
    }
    pad(w,{0,-.127f,.007f},{.029f,.011f,.007f},.006f,steel);
    Vec3 hub(0,-.013f,.020f);
    addCyl(w,-Z*.067f,hub,.059f,shadow,44);
    disc(w,hub,Z,.060f,hide,48);
    sweepArc(hub,Z,X,Y,.056f,0,TWO_PI,52,.011f,.009f,hide,w);
    disc(w,hub+Z*.012f,Z,.053f,hide,48);
    sweepArc(hub+Z*.013f,Z,X,Y,.027f,0,TWO_PI,48,.0015f,.002f,steel,w);
    disc(w,hub+Z*.013f,Z,.026f,ink,36);
    // Brushed, swept wings around the centre of the horn.
    for(float s:{-1.f,1.f})for(int j=0;j<3;j++)
        stroke(w,Z,hub+Vec3(.001f*s,-.004f*j,.014f),hub+Vec3(s*(.021f-.004f*j),.010f-.006f*j,.014f),.0025f,silver);
}

void display(CarBody::CityModel& m,float g) {
    auto& b=m.glow;
    auto& c=m.cabin;
    const Quat q=Quat::rotX(scale::screenRake);
    const Vec3 center=scale::screen(g),out=rotate(q,-Z),up=rotate(q,Y);
    auto p=[&](float x,float y,float depth=0.f){return center+X*x+up*y+out*depth;};
    pad(c,p(0,0,-.022f),{.124f,.061f,.017f},.010f,steel,q);
    pad(c,p(0,0,-.015f),{.122f,.059f,.012f},.009f,ink,q);
    pad(b,p(0,0,-.002f),{.112f,.050f,.001f},.0009f,{.006f,.012f,.020f},q);
    lcdLegend(b,p(-.100f,.037f),q,"FALKE",2.1f,frost);
    lcdLegend(b,p(.027f,.036f),q,"PERFORMANCE",1.46f,gold);
    stroke(b,out,p(-.105f,.023f),p(.105f,.023f),.0011f,graphite);
    // Stylised long-hood coupe on the vehicle page, drawn in screen space.
    const Vec3 outline[]={{-98,-9,0},{-89,-4,0},{-70,4,0},{-56,9,0},{-42,9,0},{-27,-1,0},
                          {-4,-4,0},{7,-10,0},{6,-17,0},{-95,-17,0},{-98,-9,0}};
    auto car=[&](Vec3 a){return p(a.x*.001f,a.y*.001f);};
    for(int j=0;j<10;j++) {
        Vec3 a=outline[j],d=outline[j+1];
        if(j<8)patch(b,2,2,out,{.016f,.202f,.086f},[&](float u,float v) {
            Vec3 k=lerp(a,d,u);return car({k.x,lerpf(k.y,-17.f,v),0});
        });
        stroke(b,out,car(a)+out*.0004f,car(d)+out*.0004f,.0016f,{.12f,.96f,.44f});
    }
    patch(b,2,2,out,dialBlack,[&](float u,float v){
        return p(lerpf(-.080f+.024f*v,-.032f-.011f*v,u),-.003f+.010f*v,.0006f);
    });
    for(float x:{-.076f,-.012f}){
        disc(b,p(x,-.017f,.0007f),out,.0108f,ink,22);
        sweepArc(p(x,-.017f,.001f),out,X,up,.0072f,0,TWO_PI,24,.0005f,.0011f,frost,b);
        disc(b,p(x,-.017f,.0014f),out,.002f,steel,12);
    }
    stroke(b,out,p(-.103f,-.034f),p(.006f,-.034f),.0012f,graphite);
    for(int i=0;i<2;++i){
        const float y=.001f-.032f*i;
        lcdLegend(b,p(.025f,y+.014f),q,i?"BOOST":"RPM",1.55f,frost);
        stroke(b,out,p(.025f,y),p(.101f,y),.005f,graphite);
    }
}

void console(CarBody::CityModel& m,float g) {
    auto& c=m.cabin;
    auto& b=m.glow;
    // The louvres and the button cylinders are in the GLB. The centre
    // bar, knurling, markings and embossed keys sit on their front faces.
    for(float x:{-.125f,-.04125f,.04125f,.125f}){
        Vec3 p(x,g+.712f,.168f);
        sweepArc(p,-Z,X,Y,.040f,0,TWO_PI,44,.004f,.003f,ink,c);
        sweepArc(p-Z*.002f,-Z,X,Y,.037f,0,TWO_PI,44,.0022f,.002f,steel,m.metal);
        addBox(c,p-Z*.0015f,{.028f,.0017f,.001f},flat,steel);
        pad(c,p-Z*.004f,{.008f,.0045f,.003f},.002f,ink);
    }
    pad(c,{0,g+.644f,.183f},{.164f,.022f,.031f},.015f,ink);
    for(float s:{-1.f,1.f}){
        for(int i=0;i<4;i++) {
            Vec3 key(s*(.039f+.032f*i),g+.644f,.149f);
            pad(c,key,{.014f,.008f,.007f},.003f,steel);
            addBox(b,key-Z*.0074f,{.004f,.001f,.0005f},flat,i?frost:s<0?cyan:red);
        }
        Vec3 p(s*.155f,g+.645f,.148f);
        addCyl(c,p+Z*.021f,p,.015f,steel,22);
        disc(c,p-Z*.0005f,-Z,.013f,ink);
    }
    // Nine detents surround the yellow traction control selector.
    Vec3 d(0,g+.631f,.113f);
    addCyl(c,d+Z*.052f,d,.025f,ink,36);
    disc(c,d,-Z,.025f,ink,32);
    for(int i=-4;i<=4;i++) {
        Vec3 dir=X*std::sin(.55f*i)+Y*std::cos(.55f*i);
        stroke(b,-Z,d+dir*.020f-Z*.0006f,d+dir*.023f-Z*.0006f,.0016f,gold);
    }
    addCyl(c,d,d-Z*.019f,.016f,gold,28);
    disc(c,d-Z*.019f,-Z,.016f,gold,28);
    addBox(c,d-Z*.022f,{.004f,.014f,.004f},Quat::rotZ(.55f),ink);
    pad(c,{0,g+.324f,-.174f},{.128f,.137f,.464f},.027f,hide);
    pad(c,{0,g+.454f,-.528f},{.117f,.052f,.204f},.035f,hide);
    for(float s:{-1.f,1.f}) {
        for(int i=0;i<18;++i){
            float z=-.714f+i*.021f;
            stroke(c,Y,{s*.080f,g+.5064f,z},{s*.080f,g+.5064f,z+.014f},.0015f,gold);
        }
    }
    // Faces of the eight console buttons from the same fitted stations
    // as parts 156..163. The long axis follows the inclined console.
    const Quat keys=Quat::rotX(-.337f);
    const Vec3 n=rotate(keys,Y);
    const char* label[8]={"RACE","ESP","M","TC","ESC","E","P","S"};
    const float y[]={569,546,524,504},z[]={-124,-189,-250,-304},x[]={85,79,73,66};
    for(int k=0;k<8;k++) {
        int i=k/2;
        Vec3 p((k%2?1:-1)*x[i]*.00117f,g+.660f+(y[i]-658)*.0011f,.166f+(z[i]-50)*.0012f);
        p+=n*.008f;
        disc(c,p,n,.019f,ink,24);
        sweepArc(p,n,X,rotate(keys,Z),.019f,0,TWO_PI,26,.0012f,.0014f,k?steel:gold,c);
        float start=-.0025f;
        for(const char* letter=label[k];letter[1];++letter)start-=.0025f;
        lcdLegend(b,p+rotate(keys,Vec3(start,.0011f,.004f)),
                  Quat::rotX(1.234f),label[k],1.27f,k?frost:gold);
    }
    pad(c,{0,g+.514f,-.181f},{.036f,.013f,.054f},.012f,steel,keys);
    pad(c,{0,g+.519f,-.182f},{.034f,.012f,.052f},.011f,ink,keys);
    pad(c,{0,g+.468f,-.317f},{.025f,.029f,.022f},.015f,steel);
    pad(c,{0,g+.489f,-.317f},{.023f,.014f,.020f},.012f,hide);
}

void door(Mesh& panel,float sign,float g) {
    float lo=10,hi=-10;
    for(auto& v:panel.verts){lo=std::min(lo,v.pos.z);hi=std::max(hi,v.pos.z);}
    float mid=(hi+lo)*.5f,half=(hi-lo)*.5f-.015f;
    auto p=[&](float t,float y,float depth=0.f){return Vec3(sign*(.728f-depth),g+y,mid+half*t);};
    size_t start=panel.verts.size();
    pad(panel,p(0,.553f),{.035f,.343f,half},.031f,hide);
    pad(panel,p(0,.831f,.031f),{.041f,.059f,half},.032f,hide);
    pad(panel,p(-.12f,.504f,.055f),{.058f,.039f,.30f},.032f,slate,Quat::rotX(-.072f));
    cover(panel,start,Cover::Hide);
    start=panel.verts.size();
    auto scallop=[&](float u,float v) {
        float t=2*u-1;
        return p(.96f*t,.594f+.055f*t+.067f*t*t+v*(.167f-.085f*t*t-.042f*t),.041f+.021f*v);
    };
    patch(panel,40,5,-sign*X,carbon,scallop);
    cover(panel,start,Cover::Carbon);
    start=panel.verts.size();
    for(int j=0;j<40;j++){
        addCyl(panel,scallop(j/40.f,0),scallop((j+1)/40.f,0),.0045f,steel,8);
        addCyl(panel,scallop(j/40.f,1),scallop((j+.6f)/40,1),.0015f,gold,6);
    }
    pad(panel,p(.130f,.616f,.085f),{.020f,.134f,.023f},.016f,steel,Quat::rotX(.72f));
    pad(panel,p(.33f,.721f,.064f),{.018f,.023f,.079f},.014f,ink);
    pad(panel,p(.33f,.722f,.087f),{.009f,.009f,.057f},.008f,steel);
    Vec3 normal=-sign*X,a=p(.59f,.511f,.044f);
    disc(panel,a,normal,.084f,ink,38);
    sweepArc(a,normal,Y,Z,.083f,0,TWO_PI,40,.004f,.003f,steel,panel);
    for(int i=1;i<=12;i++)sweepArc(a+normal*.002f,normal,Y,Z,.006f*i,0,TWO_PI,28,.001f,.0011f,graphite,panel);
    cover(panel,start,Cover::Brushed);
}
} // namespace falke

void Design::falkeCabin() {
    namespace f=falke;
    Mesh& c=m.cabin;
    surround(true);
    f::wheel(m.steering);
    f::cluster(m,{cab.wheelHub.x,g+.699f,.290f});
    f::display(m,g);
    f::console(m,g);
    // Close both footwells behind the shoulders of the console.
    for(float side:{-1.f,1.f}) {
        patch(c,8,6,X*side,shadow,[&](float u,float v){
            return Vec3(side*(.128f+.045f*u),g+.167f+(.278f+.210f*u)*v,-.30f+.588f*u);
        });
    }
    Vec3 axis=rotate(cab.wheelRot,Z);
    addCyl(c,cab.wheelHub,cab.wheelHub-axis*.322f,.043f,shadow,32);
    // Full width rolled upper pad with a pocket for the twin binnacle.
    auto top=[&](float u,float v) {
        float t=2*u-1,x=.750f*t;
        float inset=smooth((.216f-std::fabs(x-cab.wheelHub.x))/.042f);
        float center=smooth((.229f-std::fabs(x))/.064f);
        float y=.783f+.026f*inset+.013f*center;
        return Vec3(x,g+lerpf(y,.921f,v)+.015f*std::sin(PI*v),
                    lerpf(.216f+.166f*inset-.026f*center,.596f-.261f*t*t,v));
    };
    patch(c,84,16,Y,f::hide,top);
    auto face=[&](float u,float v){
        return top(u,0)-Y*(.290f*v)+Z*(.071f*v-.017f*std::sin(PI*v*2));
    };
    patch(c,84,14,-Z,f::hide,face);
    const size_t band=c.verts.size();
    patch(c,84,8,-Z,f::carbon,[&](float u,float v){return face(u,.159f+.222f*v)-Z*.003f;});
    cover(c,band,Cover::Carbon);
    patch(c,84,1,-Z,f::steel,[&](float u,float v){return face(u,.379f+.016f*v)-Z*.005f;});
    for(int i=0;i<170;++i) {
        auto p=[&](float t){return top(t/170,.033f)+Y*.0011f;};
        falke::stroke(c,Y,p(float(i)),p(i+.58f),.0017f,f::gold);
    }
    pad(c,{0,g+.511f,.333f},{.72f,.100f,.092f},.064f,shadow);
    pad(c,{.393f,g+.554f,.263f},{.196f,.073f,.027f},.018f,f::hide);
    pad(c,{.396f,g+.596f,.231f},{.056f,.008f,.008f},.006f,f::steel);
    for(float sign:{-1.f,1.f}){
        Vec3 p(sign*.649f,g+.710f,.189f);
        addCyl(c,p,p+Z*.077f,.052f,f::ink,36);
        disc(c,p,-Z,.047f,f::ink,40);
        sweepArc(p,-Z,X,Y,.048f,0,TWO_PI,46,.005f,.004f,f::steel,c);
        for(int j=-1;j<=1;j++) {
            pad(c,p+Vec3(0,.017f*j,-.002f),{j?.037f:.043f,.003f,.005f},.002f,graphite);
        }
        addBox(c,p-Z*.008f,{.033f,.0014f,.001f},flat,silver);
        f::door(m.panel[sign<0?PanelDoorL:PanelDoorR],sign,g);
        // Inner quarter trim, lower side window return and floor.
        patch(c,16,6,-sign*X,f::hide,[&](float u,float v) {
            return Vec3(sign*(.551f+.159f*u),g+.162f+.738f*v,-1.367f+.735f*u);
        });
        patch(c,14,5,-sign*X,f::hide,[&](float u,float v){
            return Vec3(sign*(.542f+.161f*u-.098f*v),g+.872f+.382f*v,-1.31f+.627f*u+.055f*v);
        });
        patch(c,12,6,-sign*X,shadow,[&](float u,float v){
            return Vec3(sign*.693f,g+.139f+.747f*v,.076f+.427f*u);
        });
        patch(c,24,5,Y,shadow,[&](float u,float v){
            return Vec3(sign*(.507f+.213f*v),g+.160f+.068f*v,-1.194f+1.611f*u);
        });
        patch(c,20,6,-sign*X-Z,shadow,[&](float u,float v){
            return Vec3(sign*(.577f+.178f*u-.026f*v),g+1.239f-.321f*u-.031f*v,
                        -.095f+.345f*u-.060f*v-.017f*std::sin(v*PI));
        });
        patch(c,8,4,-Y,shadow,[&](float u,float v){
            return Vec3(sign*(.476f+.138f*v),g+1.278f-.072f*v,-.99f+.912f*u);
        });
        // Contrast shoulder webbing anchored to the outboard seat rail.
        auto belt=[&](float u,float v){
            return Vec3(sign*(.597f+.058f*u-.003f*std::sin(PI*v)),g+.282f+.810f*v,-.476f-.254f*v);
        };
        patch(c,5,14,Z,f::gold,belt);
        patch(c,5,14,-Z,f::gold,belt);
        pad(c,{sign*.625f,g+1.087f,-.724f},{.045f,.019f,.023f},.013f,shadow);
        // Seal the triangular returns at the foot of each A-pillar.
        patch(c,10,4,Y,shadow,[&](float u,float v) {
            return Vec3(sign*(.612f+u*.157f),g+.879f+.028f*u+.008f*v,.049f+.331f*v-.071f*u);
        });
        patch(c,6,5,-Z,shadow,[&](float u,float v) {
            return Vec3(sign*(.669f+u*.096f),g+.714f+.180f*v,.134f-.04f*u);
        });
        Vec3 foot=(sign<0?cab.pedalBrake:cab.pedalGas)+Vec3(0,.056f,.064f);
        const Quat rake=Quat::rotX(.30f);
        pad(c,foot,{sign<0?.055f:.033f,.061f,.009f},.008f,f::steel,rake);
        for(int j=-3;j<=3;j++)addBox(c,foot+rotate(rake,Vec3(0,j*.015f,-.01f)),{sign<0?.049f:.028f,.003f,.002f},rake,shadow);
    }
    patch(c,12,4,-Z,shadow,[&](float u,float v){return Vec3(.693f*(2*u-1),g+.154f+.479f*v,.425f);});
    patch(c,12,4,Y,shadow,[&](float u,float v){return Vec3(.690f*(2*u-1),g+.160f,-1.267f+1.707f*v);});
    pad(c,{0,g+.622f,-1.121f},{.562f,.305f,.049f},.035f,shadow);
}
