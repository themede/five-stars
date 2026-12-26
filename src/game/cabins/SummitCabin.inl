// Summit: the cabin, after Jeep Compass, 2022. Model assets/cars/summit.glb.
//
// The hard work is the source's own cabin, brought in by tools/vehicles/cabins/summit.mjs:
// dash, wheel, console, seats, doors, pillars, roof. Here is what lives: the digital dials,
// the tablet, the lever, the lamps, and the walls behind the ends of the lowered dash.
namespace summitCab {
using dialPrint::dialNumber;
const Vec3 dash(.0210f,.0220f,.0240f), band(.0600f,.0560f,.0520f), lower(.0240f,.0250f,.0270f);
const Vec3 plastic(.0280f,.0290f,.0310f), piano(.0065f,.0075f,.0095f), brush(.1500f,.1550f,.1620f);
const Vec3 satin(.4600f,.4750f,.4900f), rimHide(.0300f,.0310f,.0330f), seat(.0360f,.0360f,.0380f);
const Vec3 insert(.0460f,.0460f,.0480f), liner(.4000f,.3900f,.3650f), carpet(.0300f,.0300f,.0320f);
const Vec3 belt(.0170f,.0175f,.0190f), mesh(.0120f,.0125f,.0135f), redKey(.4500f,.0120f,.0100f);
const Vec3 thread(.3000f,.2850f,.2600f), mirror(.3900f,.5200f,.6300f);
const Vec3 key(.0125f,.0135f,.0155f), sign(.5200f,.5350f,.5500f);
const std::pair<Vec3,Cover> covers[]={
    {dash,Cover::Hide},{band,Cover::Hide},{lower,Cover::Polymer},{plastic,Cover::Polymer},{piano,Cover::Lacquer},
    {brush,Cover::Brushed},{satin,Cover::Brushed},{rimHide,Cover::Hide},{seat,Cover::Hide},{insert,Cover::Perforated},
    {liner,Cover::Cloth},{carpet,Cover::Suede},{belt,Cover::Cloth},{mesh,Cover::Perforated},{redKey,Cover::Polymer},
    {thread,Cover::Cloth},{key,Cover::Polymer},{sign,Cover::Polymer}
};
// Light of the displays.
const Vec3 night(.004f,.006f,.010f), white(.86f,.92f,1.f), dim(.30f,.36f,.44f), line(.050f,.075f,.105f);
const Vec3 ice(.10f,.52f,.86f), hot(1.f,.060f,.025f), leaf(.12f,.70f,.32f), sand(1.f,.55f,.12f);

// Print smaller than a millimetre. patch() cannot tell which way so small a triangle looks
// and leaves half of them turned away, so these set the winding themselves.
void quad(Mesh& b,const Vec3& n,const Vec3& p0,const Vec3& p1,const Vec3& p2,const Vec3& p3,const Vec3& color) {
    const uint32_t o=uint32_t(b.verts.size());
    for(const Vec3& p:{p0,p1,p2,p3}) b.verts.push_back({p,n,color});
    const bool good=dot(cross((p1-p0)*100.f,(p2-p0)*100.f),n)>0;
    b.idx.insert(b.idx.end(),{o,o+(good?1:2),o+(good?2:1),o,o+(good?2:3),o+(good?3:2)});
}
void stroke(Mesh& b,const Vec3& n,const Vec3& from,const Vec3& to,float width,const Vec3& color) {
    const Vec3 l=normalizeSafe(cross(n,(to-from)*100.f),X)*(width*.5f);
    quad(b,n,from-l,to-l,to+l,from+l,color);
}
// A flat ring, or a part of one, looking along n; u at angle nought, v at a quarter.
void ring(Mesh& b,const Vec3& p,const Vec3& n,const Vec3& u,const Vec3& v,float r,float a0,float a1,int steps,float half,const Vec3& color) {
    auto on=[&](int i,float e){const float a=lerpf(a0,a1,float(i)/steps);return p+(u*std::cos(a)+v*std::sin(a))*(r+e);};
    for(int i=0;i<steps;++i) quad(b,n,on(i,-half),on(i+1,-half),on(i+1,half),on(i,half),color);
}
void point(Mesh& b,const Vec3& p,const Vec3& n,float r,const Vec3& color,int steps) {
    const Vec3 u=normalizeSafe(cross(n,std::fabs(n.y)<.9f?Y:X),X),v=cross(n,u);
    ring(b,p,n,u,v,r*.5f,0,TWO_PI,steps,r*.5f,color);
}
void word(Mesh& b,const Vec3& p,const Quat& q,const char* text,float mm,const Vec3& color) {
    Mesh big;
    const float k=64.f;
    lcdLegend(big,p*k,q,text,mm*k,color);
    const uint32_t o=uint32_t(b.verts.size());
    for(auto v:big.verts) { v.pos=v.pos*(1.f/k); v.nrm=rotate(q,-Z); b.verts.push_back(v); }
    for(auto i:big.idx) b.idx.push_back(o+i);
}

// The dials: one wide display behind the source's own hood, two rings and a column between.
void dials(CarBody::CityModel& m,float g) {
    using L=CabinLive;
    Mesh& b=m.glow;
    const Vec3 c(-.3467f,g+.9931f,.6846f);
    const Quat q=Quat::rotX(.079f);
    const Vec3 up=rotate(q,Y),out=rotate(q,-Z);
    auto at=[&](float x,float y,float lift=0.f){return c+X*x+up*y+out*lift;};
    patch(b,1,1,out,night,[&](float u,float v){return at((u-.5f)*.350f,(v-.5f)*.136f);});
    const float sweep=2.15f, r=.0470f;
    for(int i=0;i<2;++i) {
        const Vec3 p=at(i?.1020f:-.1020f,-.0060f,.0010f);
        m.dial[i]=p;
        auto dir=[&](float a){return X*std::sin(a)+up*std::cos(a);};
        // A soft well of light that fades towards the middle.
        for(int k=0;k<5;++k) ring(b,p,out,up,X,r-.0015f-.0030f*k,-sweep,sweep,48,.0015f,ice*(.20f*std::pow(.52f,float(k))));
        ring(b,p,out,up,X,r+.0012f,-sweep,sweep,56,.0007f,ice);
        const int big=i?6:12, small=i?5:2, count=big*small;
        const float redFrom=carSpec(CarKind::Summit).engine.redlineRpm/6000.f;
        for(int j=0;j<=count;++j) {
            const float t=float(j)/count, a=sweep*(2*t-1);
            const bool major=j%small==0, over=i && t>=redFrom-.001f;
            stroke(b,out,p+dir(a)*(r-.0010f)+out*.0006f,p+dir(a)*(r-(major?.0075f:.0042f))+out*.0006f,major?.0014f:.0007f,over?hot:major?white:dim);
            if(major && (i || j%4==0)) dialNumber(b,q,p+dir(a)*(r-.0160f)+out*.0006f,j/small*(i?1:20),i?.180f:.140f,over?hot:white);
        }
        if(i) ring(b,p+out*.0008f,out,up,X,r+.0012f,sweep*(2*redFrom-1),sweep,14,.0013f,hot);
        point(b,p+out*.0024f,out,.0060f,line,24);
        ring(b,p+out*.0026f,out,up,X,.0060f,0,TWO_PI,28,.0006f,ice);
        word(b,p+X*(i?-.0066f:-.0074f)-up*.0165f+out*.0006f,q,i?"RPM":"KM/H",i?1.15f:1.f,dim);
        L::Hand h;
        h.at=p+out*.0018f; h.rot=q; h.reads=i?L::Reads::Rpm:L::Reads::Kmh;
        h.lo=0; h.hi=i?6000.f:240.f; h.sweepFrom=sweep; h.sweepTo=-sweep; h.length=.75f; h.tint=Vec3(1.f,.16f,.06f);
        m.live.hands.push_back(h);
    }
    // Between the rings: speed in digits, the gear, the clock, what is in the tank, how warm it is.
    m.readout=at(0,.0195f,.0014f);
    for(float x:{-.0490f,.0490f}) stroke(b,out,at(x,.0560f,.0008f),at(x*.86f,-.0480f,.0008f),.0006f,line*2.f);
    L::Text speed; speed.at=m.readout; speed.rot=q; speed.writes=L::Writes::Kmh; speed.size=.44f; speed.pitch=.0185f; speed.tint=white;
    m.live.texts.push_back(speed);
    word(b,at(-.0090f,.0010f,.0008f),q,"KM/H",1.15f,dim);
    L::Text gear; gear.at=at(0,-.0150f,.0014f); gear.rot=q; gear.writes=L::Writes::Gear; gear.size=.30f; gear.tint=Vec3(.45f,.80f,1.f);
    m.live.texts.push_back(gear);
    L::Text clock; clock.at=at(0,.0395f,.0014f); clock.rot=q; clock.writes=L::Writes::Clock; clock.size=.13f; clock.pitch=.0062f; clock.tint=dim*1.6f;
    m.live.texts.push_back(clock);
    for(float y:{.0380f,.0410f}) point(b,at(0,y,.0010f),out,.0006f,dim,8);
    for(int i=0;i<2;++i) {
        const float x=i?.0065f:-.0385f;
        word(b,at(x,-.0265f,.0008f),q,i?"TEMP":"FUEL",.86f,dim);
        L::Bar bar;
        bar.from=at(x+.0016f,-.0352f,.0012f); bar.to=at(x+.0304f,-.0352f,.0012f); bar.rot=q;
        bar.reads=i?L::Reads::Coolant:L::Reads::Fuel; bar.lo=i?50.f:0.f; bar.hi=i?125.f:1.f; bar.count=8; bar.size=Vec3(.0014f,.0020f,.0003f);
        bar.tint=i?ice:leaf; if(i) bar.warnAt=113.f; bar.warn=hot; bar.off=line;
        m.live.bars.push_back(bar);
    }
    m.live.tank=60.f;
    const L::Tells tells[]={L::Tells::Lights,L::Tells::Abs,L::Tells::Traction,L::Tells::Brake};
    for(int i=0;i<4;++i) {
        L::Lamp l; l.at=at((i<2?-.0385f:.0245f)+.0140f*(i&1),.0395f,.0014f); l.rot=q; l.tells=tells[i]; l.size=.14f;
        m.live.lamps.push_back(l);
    }
}

// The tablet: streets of nowhere in particular with the way to go, the hour and the music.
void tablet(CarBody::CityModel& m,float g) {
    using L=CabinLive;
    Mesh& b=m.glow;
    const Vec3 c(.0247f,g+1.0760f,.5848f);
    const Quat q=Quat::rotX(.258f);
    const Vec3 up=rotate(q,Y),out=rotate(q,-Z);
    const float sx=1.055f,sy=1.20f;
    auto at=[&](float x,float y,float lift=0.f){return c+X*(x*sx)+up*(y*sy)+out*lift;};
    const float w=.1290f,h=.0530f;          // half of the picture, before the stretch
    // The glass is a little narrower at the top.
    patch(b,1,1,out,night,[&](float u,float v){return at((u*2-1)*(w-.0040f*v),(v*2-1)*h,.0004f);});
    // The map fills the right two thirds.
    const float x0=-.0500f,x1=.1220f,y0=-.0410f,y1=.0480f;
    const Vec3 ground(.018f,.026f,.032f),water(.012f,.060f,.105f),park(.016f,.062f,.034f),road(.060f,.075f,.090f),wide(.125f,.145f,.165f);
    auto fill=[&](std::initializer_list<std::pair<float,float>> p,const Vec3& color,float lift) {
        const uint32_t o=uint32_t(b.verts.size());
        for(auto [x,y]:p) b.verts.push_back({at(clampf(x,x0,x1),clampf(y,y0,y1),lift),out,color});
        for(uint32_t i=2;i<p.size();++i) {
            const Vec3 n=cross(b.verts[o+i-1].pos-b.verts[o].pos,b.verts[o+i].pos-b.verts[o].pos);
            if(dot(n,out)>0) b.idx.insert(b.idx.end(),{o,o+i-1,o+i}); else b.idx.insert(b.idx.end(),{o,o+i,o+i-1});
        }
    };
    // A street, cut off at the edge of the map.
    auto street=[&](float ax,float ay,float bx,float by,float width,const Vec3& color,float lift) {
        float t0=0,t1=1;
        auto cut=[&](float from,float to,float lo,float hi) {
            const float d=to-from;
            if(std::fabs(d)<1e-6f) { if(from<lo || from>hi) t1=-1; return; }
            float s=(lo-from)/d,e=(hi-from)/d; if(s>e) std::swap(s,e);
            t0=std::max(t0,s); t1=std::min(t1,e);
        };
        const float r=width*.5f;
        cut(ax,bx,x0+r,x1-r); cut(ay,by,y0+r,y1-r);
        if(t1<=t0) return;
        stroke(b,out,at(lerpf(ax,bx,t0),lerpf(ay,by,t0),lift),at(lerpf(ax,bx,t1),lerpf(ay,by,t1),lift),width,color);
    };
    fill({{x0,y0},{x1,y0},{x1,y1},{x0,y1}},ground,.0007f);
    fill({{.082f,y1},{.100f,.018f},{.094f,-.012f},{.108f,y0},{x1,y0},{x1,y1}},water,.0009f);
    fill({{-.0230f,.0130f},{.0120f,.0205f},{.0070f,.0420f},{-.0280f,.0345f}},park,.0009f);
    fill({{.0440f,-.0360f},{.0660f,-.0312f},{.0635f,-.0195f},{.0415f,-.0243f}},park,.0009f);
    // The grid stands a little askew to the river.
    const float turn=.21f,cs=std::cos(turn),sn=std::sin(turn);
    auto grid=[&](float ax,float ay,float bx,float by,float width,const Vec3& color,float lift) {
        street(ax*cs-ay*sn+.02f,ax*sn+ay*cs,bx*cs-by*sn+.02f,bx*sn+by*cs,width,color,lift);
    };
    for(int i=-6;i<=5;++i) {
        const float x=i*.0135f+(i&1?.0014f:0.f); const bool main=i==-2 || i==3;
        grid(x,-.09f,x,.09f,main?.0024f:.0012f,main?wide:road,main?.0012f:.0011f);
    }
    for(int i=-8;i<=8;++i) {
        const float y=i*.0092f+(i%3?0.f:.0012f); const bool main=i==-3 || i==4;
        grid(-.13f,y,i%4==1?.030f:.0660f,y,main?.0022f:.0010f,main?wide:road,main?.0012f:.0011f);
    }
    // Over the water by the bridge, and the road along the bank.
    grid(.060f,.0380f,.130f,.0225f,.0024f,wide,.0013f);
    street(.0780f,y1,.0955f,.0180f,.0020f,wide,.0013f); street(.0955f,.0180f,.0895f,-.0120f,.0020f,wide,.0013f); street(.0895f,-.0120f,.1035f,y0,.0020f,wide,.0013f);
    // The way: from the car, up the avenue, right, and on.
    const std::pair<float,float> way[]={{-.0270f,-.0275f},{-.0270f,.0010f},{.0405f,.0010f},{.0405f,.0380f}};
    for(int i=0;i<3;++i) grid(way[i].first,way[i].second,way[i+1].first,way[i+1].second,.0034f,ice,.0016f);
    auto spot=[&](std::pair<float,float> p,float lift){return at(p.first*cs-p.second*sn+.02f,p.first*sn+p.second*cs,lift);};
    for(int i=1;i<3;++i) point(b,spot(way[i],.0016f),out,.0017f,ice,14);
    point(b,spot(way[3],.0018f),out,.0034f,white,20); point(b,spot(way[3],.0020f),out,.0021f,hot,18);
    {
        const Vec3 p=spot(way[0],.0020f);
        point(b,p,out,.0062f,night,24); ring(b,p,out,up,X,.0062f,0,TWO_PI,28,.0005f,white);
        const Vec3 f=up*cs-X*sn,s=X*cs+up*sn;
        const uint32_t o=uint32_t(b.verts.size());
        for(const Vec3& v:{p+f*.0044f,p+s*.0030f-f*.0032f,p-f*.0018f,p-s*.0030f-f*.0032f}) b.verts.push_back({v+out*.0004f,out,white});
        const uint32_t half[2][3]={{0,1,2},{0,2,3}};
        for(const auto& k:half) {
            const Vec3 n=cross(b.verts[o+k[1]].pos-b.verts[o+k[0]].pos,b.verts[o+k[2]].pos-b.verts[o+k[0]].pos);
            const bool good=dot(n,out)>0;
            b.idx.insert(b.idx.end(),{o+k[0],o+k[good?1:2],o+k[good?2:1]});
        }
    }
    // The next turn, in a card over the corner of the map.
    pad(b,at(-.0300f,.0365f,.0022f),Vec3(.0185f,.0108f,.0003f),.0022f,Vec3(.010f,.150f,.270f),q);
    const float arrow[4][4]={{-.0420f,.0310f,-.0420f,.0395f},{-.0420f,.0395f,-.0355f,.0395f},{-.0378f,.0418f,-.0350f,.0395f},{-.0378f,.0372f,-.0350f,.0395f}};
    for(const auto& s:arrow) stroke(b,out,at(s[0],s[1],.0030f),at(s[2],s[3],.0030f),.0013f,white);
    dialNumber(b,q,at(-.0232f,.0365f,.0030f),200,.160f,white);
    // Left: a column of choices, the hour, and what is playing.
    stroke(b,out,at(x0-.0030f,y0,.0008f),at(x0-.0030f,y1,.0008f),.0005f,line*2.f);
    L::Text hour; hour.at=at(-.0890f,.0360f,.0012f); hour.rot=q; hour.writes=L::Writes::Clock; hour.size=.27f; hour.pitch=.0122f; hour.tint=white; hour.far_=true;
    m.live.texts.push_back(hour);
    for(float y:{.0330f,.0390f}) point(b,at(-.0890f,y,.0010f),out,.0010f,white,10);
    pad(b,at(-.0890f,-.0080f,.0006f),Vec3(.0327f,.0360f,.0003f),.0030f,Vec3(.012f,.017f,.024f),q);
    // A cover: hills under a low sun.
    pad(b,at(-.0890f,.0040f,.0011f),Vec3(.0158f,.0174f,.0002f),.0016f,Vec3(.20f,.070f,.045f),q);
    point(b,at(-.0850f,.0075f,.0016f),out,.0045f,sand,24);
    {
        const float hx=-.0890f,hy=-.0105f;
        for(int k=0;k<2;++k) patch(b,16,1,out,k?Vec3(.020f,.018f,.040f):Vec3(.075f,.030f,.055f),[&](float u,float v){
            const float top=k?.0060f+.0030f*std::sin(u*5.f+.6f):.0115f+.0026f*std::sin(u*7.f+2.f);
            return at(hx+(u*2-1)*.0150f,hy+.0016f+v*top,.0018f+.0002f*k);
        });
    }
    stroke(b,out,at(-.1130f,-.0185f,.0012f),at(-.0650f,-.0185f,.0012f),.0011f,line*2.f);
    stroke(b,out,at(-.1130f,-.0185f,.0014f),at(-.0930f,-.0185f,.0014f),.0011f,ice);
    point(b,at(-.0930f,-.0185f,.0016f),out,.0017f,white,14);
    for(float s:{-1.f,1.f}) {
        stroke(b,out,at(-.0890f+s*.0022f,-.0325f,.0012f),at(-.0890f+s*.0022f,-.0265f,.0012f),.0014f,white);
        for(int k=0;k<2;++k) for(float e:{-1.f,1.f})
            stroke(b,out,at(-.0890f+s*(.0140f+.0034f*k),-.0295f+e*.0028f,.0012f),at(-.0890f+s*(.0172f+.0034f*k),-.0295f,.0012f),.0009f,dim*1.8f);
    }
    // Below: six keys of light.
    stroke(b,out,at(-w+.004f,-.0440f,.0008f),at(w-.004f,-.0440f,.0008f),.0004f,line*1.6f);
    for(int i=0;i<6;++i) {
        const float x=-.1050f+.0420f*i,y=-.0490f;
        const Vec3 color=i==1?ice:dim;
        if(i==0) for(int k=0;k<3;++k) stroke(b,out,at(x-.0030f,y-.0018f+.0018f*k,.0010f),at(x+.0030f,y-.0018f+.0018f*k,.0010f),.0007f,color);
        else if(i==1) { stroke(b,out,at(x,y+.0024f,.0010f),at(x-.0024f,y-.0024f,.0010f),.0009f,color); stroke(b,out,at(x,y+.0024f,.0010f),at(x+.0024f,y-.0024f,.0010f),.0009f,color); }
        else if(i==2) for(int k=0;k<4;++k) stroke(b,out,at(x-.0027f+.0018f*k,y-.0020f,.0010f),at(x-.0027f+.0018f*k,y-.0004f+.0008f*((k*5)%4),.0010f),.0008f,color);
        else if(i==3) { ring(b,at(x,y,.0010f),out,up,X,.0022f,.6f,TWO_PI-.6f,16,.0004f,color); stroke(b,out,at(x,y,.0010f),at(x,y+.0027f,.0010f),.0008f,color); }
        else if(i==4) for(float s:{-1.f,1.f}) stroke(b,out,at(x+s*.0026f,y-.0016f*s,.0010f),at(x-s*.0004f,y+.0016f*s,.0010f),.0009f,color);
        else for(int k=0;k<3;++k) for(int n=0;n<3;++n) point(b,at(x-.0020f+.0020f*k,y-.0020f+.0020f*n,.0010f),out,.0006f,color,8);
    }
}

// Marks of light on the climate panel under the tablet, and the four letters by the lever.
void marks(CarBody::CityModel& m,float g) {
    Mesh& b=m.glow;
    const Quat q=Quat::rotX(.392f);
    const Vec3 up=rotate(q,Y),out=rotate(q,-Z),c(.0165f,g+.8440f,.5056f);
    auto at=[&](float x,float y){return c+X*x+up*y+out*.0009f;};
    for(float s:{-1.f,1.f}) dialNumber(b,q,at(s*.0640f,.0035f),22,.150f,white*.8f);
    word(b,at(-.0465f,.0060f),q,"AUTO",.95f,dim*1.3f);
    word(b,at(.0305f,.0060f),q,"A/C",.95f,dim*1.3f);
    stroke(b,out,at(-.0445f,-.0020f),at(-.0345f,-.0020f),.0011f,leaf);
    stroke(b,out,at(.0320f,-.0020f),at(.0400f,-.0020f),.0011f,line*2.f);
    for(int i=0;i<6;++i) stroke(b,out,at(-.0105f+.0042f*i,.0020f),at(-.0105f+.0042f*i,.0042f+.0009f*i),.0018f,i<3?ice:line*2.f);
    const Quat flat=Quat::rotX(PI*.5f);
    const char* gears[]={"P","R","N","D"};
    for(int i=0;i<4;++i) word(b,Vec3(-.0535f,g+.7302f,.3860f-.0200f*i),flat,gears[i],1.35f,i==3?ice:white*.6f);
}

// The start button right of the column: a polished ring and a lit word.
void starter(CarBody::CityModel& m,float g) {
    const Quat q=Quat::rotY(.13f)*Quat::rotX(.42f);
    const Vec3 u=rotate(q,X),v=rotate(q,Y),n=rotate(q,-Z),c=Vec3(-.1773f,g+.9659f,.5590f)+n*.0012f;
    sweepArc(c,n,u,v,.0142f,0,TWO_PI,36,.0014f,.0011f,silver,m.metal);
    word(m.glow,c-u*.0082f+v*.0022f+n*.0006f,q,"START",.86f,white*.8f);
    ring(m.glow,c+n*.0004f,n,u,v,.0118f,0,TWO_PI,36,.0004f,ice);
}

// The keys on the spokes of the wheel. Its own frame: x to the driver's left, z to him.
void keys(Mesh& s) {
    for(float side:{-1.f,1.f}) {
        const Quat q=Quat::rotY(-.226f*side)*Quat::rotX(-.235f);
        const Vec3 u=rotate(q,X),v=rotate(q,Y),n=rotate(q,Z),c(side*.1130f,-.0050f,.0014f);
        auto at=[&](float x,float y,float lift){return c+u*x+v*y+n*lift;};
        pad(s,at(0,0,.0006f),Vec3(.0205f,.0165f,.0016f),.0050f,key,q);
        pad(s,at(0,0,.0020f),Vec3(.0072f,.0062f,.0010f),.0030f,plastic,q);
        // Two narrow keys along the hub.
        for(float y:{-.0095f,.0095f}) pad(s,at(-side*.0265f,y*.9f,.0006f),Vec3(.0040f,.0070f,.0012f),.0020f,key,q);
        const float l=.0023f;
        auto mark=[&](float ax,float ay,float bx,float by,float k){stroke(s,n,at(ax,ay,k),at(bx,by,k),.0009f,sign);};
        for(float e:{-1.f,1.f}) {
            // Left and right of the middle: arrows. Above and below: arrows on one side, plus and minus on the other.
            mark(e*.0140f,l,e*.0162f,0,.0027f); mark(e*.0140f,-l,e*.0162f,0,.0027f);
            if(side>0) { mark(-l,e*.0105f,0,e*.0127f,.0027f); mark(l,e*.0105f,0,e*.0127f,.0027f); }
            else { mark(-l,e*.0116f,l,e*.0116f,.0027f); if(e>0) mark(0,.0116f-l,0,.0116f+l,.0027f); }
        }
        ring(s,at(0,0,.0034f),n,u,v,.0028f,0,TWO_PI,16,.0004f,sign);
        for(float y:{-.0086f,.0086f}) point(s,at(-side*.0265f,y,.0022f),n,.0010f,sign,10);
    }
    // The name of the car on the plate of the hub, in our own letters.
    const float h=.0042f,w=.0026f,gap=.0098f;
    auto line=[&](int i,float ax,float ay,float bx,float by){
        const float x=(2.5f-i)*gap;          // x runs to the left of him who reads
        stroke(s,Z,Vec3(x-ax*w,.0057f+ay*h,.0240f),Vec3(x-bx*w,.0057f+by*h,.0240f),.0011f,sign);
    };
    line(0,1,1,-1,1); line(0,-1,1,-1,0); line(0,-1,0,1,0); line(0,1,0,1,-1); line(0,1,-1,-1,-1);
    line(1,-1,1,-1,-1); line(1,-1,-1,1,-1); line(1,1,-1,1,1);
    for(int i:{2,3}) { line(i,-1.1f,-1,-1.1f,1); line(i,-1.1f,1,0,-.2f); line(i,0,-.2f,1.1f,1); line(i,1.1f,1,1.1f,-1); }
    line(4,0,1,0,-1); line(5,-1.1f,1,1.1f,1); line(5,0,1,0,-1);
}

// A plain wall from the seal of the door to behind the end of the dash. In the source the
// dash touches the body there; ours stands ten centimetres lower and nearer.
void ends(Mesh& c,float g) {
    // The middle pillar: height from the road, half width, z of its painted edge.
    const Vec3 post[]={{.622f,1.57f,-.556f},{.637f,1.54f,-.548f},{.661f,1.50f,-.532f},{.685f,1.45f,-.523f},{.7235f,1.36f,-.5166f},{.7585f,1.2426f,-.5101f},{.781f,1.16f,-.508f},{.792f,1.12f,-.506f}};
    for(float side:{-1.f,1.f}) {
        patch(c,6,10,-side*X,lower,[&](float u,float v){
            return Vec3(side*(.742f-.024f*u),g+.40f+(.70f+.09f*smooth(u*2.f))*v,.550f+.27f*u);
        });
        // Rubber along the middle pillar, over the bare paint of its edge ...
        patch(c,1,7,-side*X,plastic,[&](float u,float v){
            const Vec3 p=post[std::min(7,int(v*7.f+.5f))];
            return Vec3(side*(p.x-.0025f),g+p.y,p.z+.011f*(2*u-1));
        });
        // ... and behind the slit between the door's lining and the pillar's.
        patch(c,1,4,-side*X,plastic,[&](float u,float v){return Vec3(side*lerpf(.772f,.790f,v),g+lerpf(.30f,1.12f,v),-.535f+.075f*u);});
    }
}

// The glass of the inside mirror goes to the shell: there this colour is given a mirror's finish.
void glass(CarBody::CityModel& m) {
    auto& c=m.cabin;
    size_t kept=0;
    for(size_t i=0;i+2<c.idx.size();i+=3) {
        const bool pane=lengthSq(c.verts[c.idx[i]].col-mirror)<.0000001f;
        for(int k=0;k<3;++k) {
            if(!pane) { c.idx[kept++]=c.idx[i+k]; continue; }
            auto v=c.verts[c.idx[i+k]];
            v.col=mirror;
            m.shell.idx.push_back(uint32_t(m.shell.verts.size()));
            m.shell.verts.push_back(v);
        }
    }
    c.idx.resize(kept);
}
} // namespace summitCab

template<> struct OwnCabin<CarKind::Summit> {
    static constexpr Own kind = Own::Whole;
    static void build(Design& d) {
        using namespace summitCab;
        auto& m=d.m;
        const float g=d.g;
        for(const auto& c:covers) m.live.covers.push_back({c.first,int(c.second)});
        // A floor under the hairline between the armrest and its panel of switches.
        for(float side:{-1.f,1.f}) patch(m.panel[side<0?PanelDoorL:PanelDoorR],1,1,Y,plastic,[&](float u,float v){
            return Vec3(side*lerpf(.688f,.716f,u),g+.873f,lerpf(.18f,.37f,v));
        });
        // The doors' inside came with the doors: the same materials there.
        for(int side:{PanelDoorL,PanelDoorR}) for(auto& v:m.panel[side].verts)
            for(const auto& c:covers) if(lengthSq(v.col-c.first)<.0000001f) v.uv[0]=-float(c.second);
        patch(m.needle,1,3,-Z,Vec3(1),[](float u,float v){return Vec3((u*2-1)*lerpf(.0015f,.0005f,v),.010f+v*.050f,0);});
        dials(m,g);
        tablet(m,g);
        marks(m,g);
        starter(m,g);
        keys(m.steering);
        ends(m.cabin,g);
        glass(m);
        m.live.leverAt=Vec3(.0042f,g+.7651f,.3844f);
        m.live.leverSlot[0]=Vec3(0,0,.006f);
        for(int i=2;i<12;++i) m.live.leverSlot[i]=Vec3(0,0,-.006f);
    }
    static void body(Design&) {}
};
