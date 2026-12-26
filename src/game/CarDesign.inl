// Included in CarBody.cpp so damage panels, gauges and trim share the same
// primitive emitters and winding rules as the existing car parts.
namespace cityCar {
using Mesh = SimpleMeshData;
const Vec3 X(1,0,0), Y(0,1,0), Z(0,0,1);
const Vec3 shadow(.022f,.027f,.033f), rubber(.052f,.060f,.070f);
const Vec3 graphite(.103f,.115f,.133f), aluminium(.55f,.60f,.64f);
const Vec3 silver(.79f,.82f,.85f), pearl(.96f,.87f,.70f);
const Vec3 cyan(.26f,.82f,1.f), amber(1.f,.41f,.09f), red(1.f,.047f,.012f);
const Quat flat = Quat::identity();

// Surface patch in metres. Use a separate patch at every actual crease.
template<class Surface>
void patch(Mesh& m, int nu, int nv, Vec3 outside, Vec3 color, Surface point) {
    const uint32_t base = uint32_t(m.verts.size()), stride = nu+1;
    for (int j=0;j<=nv;++j) for (int i=0;i<=nu;++i) {
        SimpleVertex v{};
        v.pos = point(float(i)/nu,float(j)/nv);
        v.col = color;
        v.uv[0] = std::fabs(outside.x)>.5f ? v.pos.z : v.pos.x;
        v.uv[1] = std::fabs(outside.y)>.5f ? v.pos.z : v.pos.y;
        m.verts.push_back(v);
    }
    for (int j=0;j<nv;++j) for (int i=0;i<nu;++i) {
        uint32_t a = base + j*stride+i, b = a+1, d = a+stride;
        emitTri(m,a,b,d,outside);
        emitTri(m,b,b+stride,d,outside);
    }
}
// Rounded hard trim and deeply padded upholstery use the same bevel with
// different radii. Face samples cluster at the tangent of the fillet.
void pad(Mesh& m, Vec3 p, Vec3 half, float r, Vec3 c, Quat rot=flat) {
    r = std::min(r,.94f*std::min(half.x,std::min(half.y,half.z)));
    if (r<=0) { addBox(m,p,half,rot,c); return; }
    Vec3 core = half-Vec3(r,r,r);
    auto coordinate = [r](float t, float h) {
        return t<.2f ? -h : t>.8f ? h : t<.5f ? -h+r : h-r;
    };
    for (int i=0;i<3;++i) for (float side : {-1.f,1.f}) {
        Vec3 a = i==0 ? X : i==1 ? Y : Z;
        Vec3 b = i==0 ? Z : X, d = i==1 ? Z : Y;
        patch(m,3,3,rotate(rot,a*side),c,[&](float u,float v) {
            Vec3 q = a*(dot(half,a)*side)+b*coordinate(u,dot(half,b))+d*coordinate(v,dot(half,d));
            Vec3 t(clampf(q.x,-core.x,core.x),clampf(q.y,-core.y,core.y),clampf(q.z,-core.z,core.z));
            return p+rotate(rot,t+normalizeSafe(q-t,a)*r);
        });
    }
}
void disc(Mesh& m, Vec3 center, Vec3 normal, float r, Vec3 color, int segments=20) {
    Vec3 u = normalizeSafe(cross(normal,Y),X), v = cross(normal,u);
    uint32_t base = uint32_t(m.verts.size());
    for (int i=-1; i<segments; ++i) {
        float a = TWO_PI*i/segments;
        SimpleVertex p{}; p.col = color;
        p.pos = i<0 ? center : center + u*(r*std::cos(a))+v*(r*std::sin(a));
        m.verts.push_back(p);
    }
    for (int i=0;i<segments;++i) emitTri(m,base,base+1+i,base+1+(i+1)%segments,normal);
}

// The fallback body drawings share chassis coordinates and surface tools.
// Heights are above the pavement. Greenhouse stations are fractions of length.
struct Drawing {
    float waist, nose, tail, crown, cowl, peak, rear, foot, roofWidth, flare;
};
Drawing drawing(CarKind k) {
    switch(k) {
    case CarKind::Hatchback: return {.890f,.615f,.940f,1.43f,.218f,.076f,-.315f,-.431f,.785f,.046f};
    case CarKind::HotHatch:  return {.885f,.548f,.988f,1.38f,.245f,.057f,-.272f,-.434f,.737f,.081f};
    case CarKind::Sports:    return {.800f,.550f,.882f,1.310f,.169f,.029f,-.191f,-.367f,.716f,.101f};
    case CarKind::Muscle:    return {.935f,.694f,.901f,1.36f,.160f,.014f,-.162f,-.365f,.716f,.105f};
    case CarKind::Rally:     return {.895f,.631f,.981f,1.42f,.211f,.092f,-.294f,-.407f,.775f,.083f};
    case CarKind::Van:       return {1.145f,.894f,1.165f,2.35f,.306f,.166f,-.420f,-.449f,.87f,.031f};
    case CarKind::EV:        return {.875f,.505f,.858f,1.42f,.286f,.047f,-.151f,-.406f,.726f,.058f};
    case CarKind::Sedan:     return {.919f,.640f,.941f,1.46f,.206f,.041f,-.195f,-.335f,.738f,.046f};
    case CarKind::Wagon:     return {.941f,.650f,.973f,1.52f,.206f,.053f,-.339f,-.440f,.763f,.053f};
    case CarKind::SUV:       return {1.127f,.912f,1.128f,1.85f,.233f,.122f,-.36f,-.430f,.811f,.075f};
    case CarKind::BoxTruck:  return {1.36f,1.05f,1.58f,1.91f,.284f,.228f,-.404f,-.435f,.77f,.043f};
    case CarKind::CityBus:   return {1.61f,1.20f,1.56f,3.24f,.474f,.415f,-.437f,-.455f,.91f,.032f};
    default: return drawing(CarKind::Hatchback);
    }
}
float smooth(float t) { t=saturate(t); return t*t*(3-2*t); }
float bell(float t) { return std::exp(-t*t); }
const Vec3 ink(.009f,.011f,.016f), carbon(.032f,.036f,.042f), bright(.83f,.91f,1);
const Vec3 smokedLens(.026f,.041f,.058f), polished(.53f,.57f,.60f);
const Vec3 roofGlass(.012f,.029f,.037f), ventBlack(.008f,.010f,.014f);

struct BodyForm;
struct Design {
    CarBody::CityModel& m;
    const ChassisSpec& s;
    CarKind kind;
    Drawing d;
    bool close, sport, muscle, hot, rally, ev, van, suv, wagon, sedan;
    float L,W,g,low,front,back,screen,deck,header,roofBack,roof,belt,rim,doorStart,doorEnd;
    Vec3 paint=Vec3(1), leather, accent;
    VehicleCabinLocal cab;
    Design(CarBody::CityModel& model,const ChassisSpec& spec,CarKind k,bool detail)
      : m(model),s(spec),kind(k),d(drawing(vehicleFamily(k))),close(detail),sport(vehicleFamily(k)==CarKind::Sports),
        muscle(vehicleFamily(k)==CarKind::Muscle),hot(k==CarKind::HotHatch),rally(k==CarKind::Rally),
        ev(vehicleFamily(k)==CarKind::EV),van(k==CarKind::Van || commercialCab(k)),suv(vehicleFamily(k)==CarKind::SUV),
        wagon(k==CarKind::Wagon),sedan(vehicleFamily(k)==CarKind::Sedan) {
        L=s.bodyLength; W=s.bodyWidth*.5f; g=-s.cgHeight;
        low=g+s.groundClearance; belt=g+d.waist;
        cab=vehicleCabinLocal(s.cgHeight,s.cabinClearance(),s.bodyWidth,true,s.cabForward);
        rim=s.tyre.radius+(suv || rally?.074f:sport?.037f:.047f);
        front=.495f*L-bow(true); back=-.495f*L+bow(false);
        screen=L*d.cowl; header=L*d.peak; roofBack=L*d.rear;
        deck=std::max(back+.03f,L*d.foot); roof=g+d.crown;
        doorStart=std::max(axle(false)+rim+.03f,-L*(muscle || hot?.169f:.105f));
        doorEnd=std::min(axle(true)-rim-.032f,.153f*L);
        accent=cockpitStyle(kind).light;
        leather=cockpitStyle(kind).hide;
    }
    float axle(bool f) const {return (f?1-s.frontWeight:-s.frontWeight)*s.wheelbase;}
    float bow(bool f) const {
        float room=.495f*L-std::fabs(axle(f))-rim;
        return std::min(room*.76f,f?(van || suv || muscle?.194f:.318f):.206f);
    }
    float tyreGap(float z) const {return std::min(std::fabs(z-axle(true)),std::fabs(z-axle(false)));}
    float width(float z) const {
        float flare=bell(tyreGap(z)/(1.62f*rim));
        float tuck=(sport?.105f:muscle?.068f:van?.025f:.043f)*(1-flare);
        float end=z>0?front:back;
        float taper=smooth(1-std::fabs(end-z)/(.15f*L));
        return W*(1-tuck-(van || suv?.024f:.066f)*taper);
    }
    float lower(float z) const {
        float gap=tyreGap(z);
        return gap<rim ? g+s.tyre.radius+std::sqrt(std::max(0.f,rim*rim-gap*gap)) : low;
    }
    // Raised haunches, descending hood and the upward sweep into the tail.
    float rail(float z) const {
        float n=saturate((z-screen)/(front-screen)), t=saturate((screen-z)/(screen-back));
        float y=belt-.033f*z/L + .055f*smooth(t);
        y=lerpf(y,g+d.nose+(sport?.035f:.025f),n*n*n);
        y=lerpf(y,g+d.tail,t*t*t);
        float hump=bell((z-axle(false))/(rim*1.5f))+.73f*bell((z-axle(true))/(rim*1.45f));
        return y+d.flare*hump;
    }
    float radius(float z) const {
        return (sport?.061f:van?.054f:.081f) - (sport?.018f:.011f)*bell(tyreGap(z)/(.85f*rim));
    }
    Vec3 side(float sign,float z,float t) const {
        float rad=radius(z), hi=rail(z), y=lerpf(lower(z),hi-rad,t);
        float h=saturate((y-low)/(hi-low));
        float line=.71f-.105f*z/L;
        float waist=smooth((z-axle(false)-rim)*3)*smooth((axle(true)-rim-z)*3);
        float x=width(z)-.064f*sq(1-h)+.011f*std::sin(PI*h)
              +.016f*bell((h-line)*(van?5.f:12.f))+.020f*bell((h-.121f)*14)
              -waist*(sport?.071f:ev?.033f:.018f)*bell((h-.40f-.09f*z)*4);
        if (sport && z>doorStart && z<doorEnd) {
            float path=(z-doorStart)/(doorEnd-doorStart);
            float depth=smooth((z-doorStart-.036f)*12)*smooth((doorStart+.468f-z)*3.8f);
            x-=.057f*depth*bell((t-.457f)*4.6f);
            x+=.021f*bell((t-.79f+.128f*path)*19.f)*std::sin(PI*path);
        }
        return {sign*x,y,z};
    }
    Vec3 roll(float sign,float z,float t) const {
        Vec3 a=side(sign,z,1);
        float angle=t*HALF_PI, r=radius(z);
        return a+Vec3(-sign*r*(1-std::cos(angle)),r*std::sin(angle),0);
    }
    // Plan curvature is independent of longitudinal crown. The final section
    // is reused verbatim by the bumper, so both meet even at the corners.
    Vec3 top(bool f,float u,float t) const {
        float z=lerpf(f?screen:deck,f?front:back,t);
        Vec3 edge=roll(1,z,1);
        float ax=std::fabs(u), a=1-u*u;
        float mid=f?lerpf(belt+.043f,g+d.nose,t*(.33f+.67f*t)):
                    lerpf(rail(deck)+.022f,g+d.tail+.018f,smooth(t));
        float y=lerpf(edge.y,mid,a*a);
        if (f) {
            y+=.022f*bell((ax-.57f+.23f*t)*12)*std::sin(PI*t);
            if (muscle) y+=.057f*bell(u*2.37f)*std::sin(PI*t);
            if (sport) y-=.017f*a*a*std::sin(PI*t)+.045f*bell((ax-.418f)*9)*t*(1-t);
        } else if (sport) {
            y+=.027f*bell((ax-.72f)*5.f)*sq(1-t);
        }
        float depth=(bow(f)*(1-std::pow(ax,f&&sport?1.08f:5.f))-(sport&&f?.035f:.070f)*a)*t*t;
        return {u*edge.x,y,z+(f?depth:-depth)};
    }
    // End cap: blend from a rolled leading edge into a proud impact beam,
    // recess in the lower valance and a final turned-in undertray lip.
    Vec3 face(bool f,float u,float t) const {
        float sign=f?1.f:-1.f, z=f?front:back;
        Vec3 q=top(f,u,1), edge=side(1,z,t);
        float a=1-u*u, rad=radius(z);
        float dy=rad*(1-(sport && f?.56f:.23f)*a);
        float y=lerpf(low,q.y-dy,t);
        float r=bow(f);
        float dz=(1-std::pow(std::fabs(u),f&&sport?1.08f:5.f))*r;
        float curve=a*(.008f*bell((t-.62f)*4)-.012f*bell((t-.28f)*7)-.029f*sq(1-t));
        float x=lerpf(width(z)-.021f*(1-t),edge.x,std::pow(u,8.f));
        if(sport && f) {
            float keel=1-saturate(std::fabs(u)*1.84f);
            curve-=a*.059f*(1-t)+keel*.068f*smooth((.86f-t)*5);
            y+=std::fabs(u)*a*.052f*t;
        }
        return {u*x,y,z+sign*(dz+curve)};
    }
    Vec3 brow(bool f,float u,float t) const {
        Vec3 a=face(f,u,1),b=top(f,u,1);
        float angle=t*HALF_PI;
        return {lerpf(a.x,b.x,1-std::cos(angle)),lerpf(a.y,b.y,std::sin(angle)),
                lerpf(a.z,b.z,1-std::cos(angle))};
    }
    void bodySide(float sign);
    void endCap(bool f);
    void lighting(bool f,float sign);
    void greenhouse();
    void cabin(bool imported=false);
    void surround(bool sealsOnly=false);
    template<class Transform> bool assemble(GltfModel& model, Transform transform);
    void arches(float outer);
    Vec3 formPoint(Vec3 p,const BodyForm& f) const;
    void wingsAndSills(const BodyForm& f);
    void lowerBumpers(const BodyForm& f);
    void roofRails();
    void commercialBody();
    void bodyInserts();
    void equipment();
    void plates();
    void trimTube(Mesh& dst,Vec3 a,Vec3 b,float radius,Vec3 color) const {
        addCyl(dst,a,b,radius,color,close?12:6);
    }
    void coachwork();
    bool fleet(const std::string& root);
    bool coupe(const std::string& root);
    void dashboard(bool instrumentsOnly=false);
    void vorticeInstruments();
    void fluxInstruments();
    void tempestaInstruments();
    void fiammaInstruments();
    void meridianInstruments();
    void monarqueCabin();
    void luft75Cabin();
    void falkeCabin();
    void stallionCabin();
    void cometCabin();
    void kairoCabin();
    void shidenCabin();
    void rivieraCabin();
    void fascia(Vec3 cluster,Vec3 screenP,bool instrumentsOnly);
    void outside() { bodySide(-1); bodySide(1); endCap(true); endCap(false); greenhouse(); }
};

void Design::bodySide(float sign) {
    Mesh &door=m.panel[sign<0?PanelDoorL:PanelDoorR], &mirror=m.panel[sign<0?PanelMirrorL:PanelMirrorR];
    Vec3 out=X*sign;
    auto skin=[&](Mesh& part,float lo,float hi) {
        std::vector<float> stations{lo,hi};
        int n=int((hi-lo)*(close?30:9));
        for(int j=1;j<n;++j) {
            float z=lerpf(lo,hi,float(j)/n);
            if (tyreGap(z)>rim+.01f) stations.push_back(z);
        }
        for(bool f:{true,false}) {
            float z=axle(f);
            if(z<lo || z>hi) continue;
            int steps=close?36:14;
            stations.push_back(z-rim-.0002f);
            for(int i=0;i<=steps;++i) stations.push_back(z+(rim-.00001f)*std::cos(PI*i/steps));
            stations.push_back(z+rim+.0002f);
        }
        std::sort(stations.begin(),stations.end());
        int count=int(stations.size())-1;
        auto pos=[&](float u){return stations[int(u*count+.5f)];};
        patch(part,count,close?32:9,out,paint,[&](float u,float v){return side(sign,pos(u),v);});
        patch(part,count,close?9:4,out+Y,paint,[&](float u,float v){return roll(sign,pos(u),v);});
    };
    skin(m.shell,back,doorStart);
    skin(door,doorStart,doorEnd);
    skin(m.shell,doorEnd,front);
    for(bool f:{true,false}) {
        float center=axle(f);
        int n=close?38:16;
        auto arch=[&](float u,float v){
            float a=lerpf(.008f,PI-.008f,u);
            float z=center+rim*std::cos(a);
            Vec3 p=side(sign,z,0);
            return p+Vec3(0,std::sin(a),std::cos(a))*v;
        };
        patch(m.cabin,n,1,Y*-1,shadow,[&](float u,float v){return arch(u,0)-out*(v*.39f);});
        patch(m.cabin,n,1,out,ink,[&](float u,float v){
            Vec3 p=arch(u,0)-out*.32f;
            return lerp(p,Vec3(p.x,low,center),v);
        });
        patch(m.shell,n,close?5:2,out,suv||rally?carbon:paint,[&](float u,float v){
            return arch(u,v*(suv?.042f:rally?.028f:.015f))+out*(.004f+.007f*std::sin(PI*v));
        });
    }
    float za=axle(false)+rim+.006f,zb=axle(true)-rim-.006f;
    patch(m.shell,close?30:10,4,out,carbon,[&](float u,float v){
        Vec3 p=side(sign,lerpf(za,zb,u),0);
        float kick=sport?.054f*sq(1-u):0;
        return p+out*(.032f+.021f*std::sin(PI*v))+Y*lerpf(-.012f,.049f+kick,v);
    });
    if(close) {
        for(float z:{doorStart,doorEnd}) {
            patch(door,1,25,out,ink,[&](float u,float v){
                float q=z+.0048f*(z==doorStart?u:-u);
                return side(sign,q,v)+out*.0024f;
            });
            patch(door,1,9,out+Y,ink,[&](float u,float v){
                return roll(sign,z+.0048f*(z==doorStart?u:-u),v)+(out+Y)*.0017f;
            });
        }
        patch(door,20,10,out*-1,rubber,[&](float u,float v){
            return side(sign,lerpf(doorStart,doorEnd,u),v)-out*.029f;
        });
        for(float z:{doorStart,doorEnd}) patch(door,1,20,Z*(z==doorEnd?1.f:-1.f),graphite,
            [&](float u,float v){return side(sign,z,v)-out*(u*.029f);});
        Vec3 handle=side(sign,doorStart+.152f,.890f);
        pad(door,handle,{.009f,.014f,.083f},.008f,ink);
        pad(door,handle+out*.009f,{.010f,.011f,.081f},.009f,ev||sport?paint:aluminium);
    }
    if (sport) {
        // A recessed air channel ahead of the driven axle.
        auto duct=[&](float u,float v){
            float z=lerpf(doorStart+.045f,doorStart+.416f,u)+.071f*(1-v)*(1-u);
            float h=.133f+.133f*u+(.609f-.26f*u-.31f*std::pow(u,3.f))*v;
            return side(sign,z,h)+out*(.008f+.022f*bell(u*8));
        };
        patch(door,22,10,out,ink,duct);
        patch(door,24,3,out,carbon,[&](float u,float v){
            return duct(u,.13f*v)+out*(.004f+.007f*v);
        });
        patch(door,24,4,out,paint,[&](float u,float v){
            return duct(u,.964f+.113f*v)+out*(.002f+.019f*std::sin(PI*v));
        });
        patch(door,4,18,out,carbon,[&](float u,float v){
            return duct(.194f*u,v)+out*(.004f+.018f*sq(1-u));
        });
        if(close) for(int i=0;i<3;++i) {
            patch(door,16,2,out,graphite,[&](float u,float v){
                return duct(.086f+u*.784f,.25f+.216f*i+.038f*v)+out*(.009f+.005f*v);
            });
        }
    }
    if (!(sport||muscle||hot)) {
        float z=std::max(axle(false)-.025f,deck+.065f);
        patch(m.shell,1,18,out,ink,[&](float u,float v){return side(sign,z+.005f*u,v)+out*.003f;});
        if(close) {
            Vec3 handle=side(sign,z+.137f,.835f);
            pad(m.shell,handle,{.014f,.014f,.077f},.009f,ev?paint:aluminium);
        }
    }
    Vec3 base=roll(sign,doorEnd-.089f,.79f);
    Vec3 hub=base+out*.209f+Y*(van?.203f:.092f)-Z*.043f;
    addCyl(mirror,base-Y*.023f,hub-out*.023f,.019f,shadow,9);
    auto pod=[&](float a,float b){
        float t=a*TWO_PI, h=lerpf(-.47f,HALF_PI,b);
        return hub+(out*(.129f*std::cos(t))+Y*((van?.124f:.055f)*std::sin(t)+.012f*std::cos(t)))*std::cos(h)
                  +Z*(.081f*std::sin(h));
    };
    int count=close?32:12;
    for(int i=0;i<count;++i) {
        float t=(i+.5f)*TWO_PI/count;
        patch(mirror,1,close?8:3,out*std::cos(t)+Y*std::sin(t)+Z*.43f,
              t<PI && !van ? paint:shadow,[&](float u,float v){return pod((i+u)/count,v);});
    }
    patch(mirror,count,1,Z*-1,Vec3(.29f,.36f,.41f),[&](float u,float v){
        return lerp(pod(u,0),hub-Z*.037f,v);
    });
}

// All the optics live in the local coordinates of the stamped panel.
// Lens borders, reflectors and light guides follow the exact same surface.
void Design::lighting(bool f,float sign) {
    Mesh& base=m.panel[f?PanelFrontBumper:PanelRearBumper];
    Mesh& lamp=m.lamp[(f?0:2)+(sign>0)];
    Mesh& frame=base;
    Vec3 n=Z*(f?1.f:-1.f);
    int count=close?36:14;
    auto lens=[&](float u,float v,float offset) {
        float end=saturate(4*u*(1-u));
        float cap=std::sqrt(std::max(0.f,1-sq(saturate(1-14*std::min(u,1-u)))));
        float h=(v-.5f)*(.16f+.84f*cap);
        if(!f) {
            float x=lerpf(ev||sport||hot?.0f:.392f,.955f,u);
            float y=.775f+(sport?.051f:.096f)*(1-sq(1-u));
            return face(false,sign*x,y+h*(van?.267f:.175f))-Z*offset;
        }
        // Shift the outer edge upward. The inboard tip tapers across
        // the grille, the vertical cut follows the fender at the outside.
        float inner=sport?.182f:ev?.0f:hot?.347f:sedan?.42f:muscle?.534f:van?.576f:.509f;
        float taper=sport?.126f:ev?0.f:hot?.105f:muscle||suv?.0f:.043f;
        float x=lerpf(inner+taper*(v-.5f),.953f-(sport?.079f:.034f)*sq(1-v),u);
        float height=sport?.23f:ev?.232f:hot?.244f:rally?.338f:suv?.222f:van?.322f:.258f;
        float y=sport?.797f+.088f*u:muscle?.809f:suv?.839f:van?.747f:.757f+.077f*u;
        float scale=sport?.316f+.67f*smooth(3*u):ev?.372f+.628f*smooth((u-.36f)*2):.90f+.1f*end;
        return face(true,sign*x,y+height*h*scale)+Z*offset;
    };
    patch(frame,count,close?8:3,n,ink,[&](float u,float v){return lens(u,v,.0042f);});
    patch(frame,count,4,n,f?smokedLens:Vec3(.20f,.012f,.014f),
        [&](float u,float v){return lens(.025f+.95f*u,.127f+.746f*v,.006f);});
    if (close && f) {
        // Recessed rectangular matrix modules with a lit leading bevel.
        int chips=ev?11:sport?7:muscle?3:sedan?4:suv?2:5;
        for(int i=0;i<chips;++i) {
            float left=.156f+.71f*i/chips;
            auto module=[&](float u,float v,float h) {
                return lens(left+u*.566f/chips,.29f+.396f*v,h);
            };
            patch(frame,4,3,n,graphite,[&](float u,float v){return module(u,v,.0074f);});
            patch(frame,4,2,n,ink,[&](float u,float v){return module(.076f+.848f*u,.10f+.80f*v,.0082f);});
            patch(lamp,3,2,n,Vec3(.241f,.313f,.356f),[&](float u,float v){
                return module(.105f+.79f*u,.156f+.381f*v,.0092f);
            });
        }
    }
    int guides=f?(suv||rally?2:1):(sedan||wagon||suv?2:1);
    for(int i=0;i<guides;++i) {
        patch(lamp,count,2,n,f?bright:Vec3(1,.032f,.008f),[&](float u,float v){
            float x=lerpf(.049f,.948f,u);
            float h=f?.769f-(sport?.21f:muscle||ev?0.f:.52f)*sq(saturate(1-u*6)):guides==1?.361f:.176f;
            if(f && (sedan||wagon)) h=.118f+.313f*sq(saturate((u-.785f)*5));
            if(i) h=f?.108f:.61f;
            return lens(x,h+v*(f?.146f:guides==1?.295f:.193f),.0093f);
        });
    }
    if (close && f && !ev) patch(frame,3,1,n,amber,[&](float u,float v){
        return lens(.889f+.043f*u,.264f+.39f*v,.008f);
    });
}

// Express the face, surround and digits in the local frame of the plinth.
static void registration(Mesh& panel,Vec3 p,Quat rot,float w,float h,unsigned number,bool detail) {
    auto point=[&](float x,float y,float z) { return p+rotate(rot,{x*w,y*h,z}); };
    pad(panel,p,{.5f*w,.5f*h,.013f},.009f,ink,rot);
    pad(panel,point(0,0,-.013f),{.481f*w,.43f*h,.004f},.003f,Vec3(.75f,.78f,.74f),rot);
    if(!detail) return;
    static constexpr unsigned digits[]={63,6,91,79,102,109,125,7,127,111};
    static constexpr int dx[]={0,1,1,0,-1,-1,0},dy[]={2,1,-1,-2,-1,1,0};
    for(int i=5;i>=0;--i,number/=10) {
        unsigned mask=digits[number%10];
        for(int j=0;j<7;++j) if(mask&(1u<<j)) {
            Vec3 q=point((i-2.5f)*.131f+.036f*dx[j],.14f*dy[j],-.018f);
            addBox(panel,q,dx[j]?Vec3(.008f*w,.143f*h,.001f):Vec3(.040f*w,.029f*h,.001f),rot,ink);
        }
    }
    for(float side:{-1.f,1.f}) disc(panel,point(.438f*side,.20f,-.0175f),rotate(rot,-1.f*Z),.004f,graphite,8);
}

void Design::endCap(bool f) {
    Mesh &lid=m.panel[f?PanelHood:PanelTrunk], &beam=m.panel[f?PanelFrontBumper:PanelRearBumper];
    Vec3 normal=Z*(f?1.f:-1.f);
    int n=close?80:32, rows=close?32:12;
    patch(lid,n,rows,Y,paint,[&](float u,float t){return top(f,2*u-1,t);});
    patch(beam,n,close?25:12,normal,paint,[&](float u,float v){return face(f,2*u-1,v);});
    patch(beam,n,close?9:4,normal+Y,paint,[&](float u,float v){return brow(f,2*u-1,v);});
    auto frontEdge=[&](float x,float t,float depth){
        return face(f,x,t)+normal*depth;
    };
    // A single continuous undertray follows the bumper round both corners.
    patch(beam,n,4,normal,carbon,[&](float u,float v){
        float x=2*u-1;
        return frontEdge(x,v*(sport?.116f:.077f),.005f+.032f*sq(1-v)) + X*(x*.012f*(1-v));
    });
    patch(beam,n,2,Y,shadow,[&](float u,float v){
        float x=2*u-1;
        return frontEdge(x,.021f,.004f+(sport?.099f:.026f)*v)+X*(x*.022f*v);
    });
    if(f && (sport||muscle)) {
        // Satin carbon hood spear or a pair of full length racing stripes.
        if(sport) patch(lid,32,rows,Y,carbon,[&](float u,float v) {
            return top(true,(2*u-1)*lerpf(.48f,.189f,v),v)+Y*.0026f;
        });
        for(float side:{-1.f,1.f}) {
            if(muscle) patch(lid,8,rows,Y,shadow,[&](float u,float v){
                return top(f,side*(.033f+.202f*u),v)+Y*.003f;
            });
            if(sport) {
                auto vent=[&](float u,float v){
                    return top(true,side*(.041f+u*lerpf(.302f,.207f,v)),.063f+.321f*v+.035f*u)+Y*.005f;
                };
                patch(lid,8,10,Y,ink,vent);
                for(int j=0;j<4;++j) patch(lid,8,1,Y,graphite,[&](float u,float v) {
                    return vent(.071f+.86f*u,(j+.38f+.13f*v)/4)+Y*.0028f;
                });
            }
        }
    }
    if(f && rally) {
        // A forward-facing bonnet scoop between the two pressed ribs.
        auto scoop=[&](float x,float v) {
            Vec3 p=top(true,x*(.247f+.051f*v),.19f+.345f*v);
            return p+Y*(.006f+.081f*v*(1-std::pow(x,8.f)));
        };
        patch(lid,22,12,Y,paint,[&](float u,float v){return scoop(2*u-1,v);});
        patch(lid,22,3,Z,ink,[&](float u,float v){
            float x=u*2-1;
            return lerp(top(true,.298f*x,.535f),scoop(x,1),v);
        });
        for(float sign:{-1.f,1.f}) {
            patch(lid,3,rows,Y,Vec3(.80f,.47f,.091f),[&](float u,float v){
                return top(true,sign*(.706f-.163f*v+.048f*u),v)+Y*.0037f;
            });
        }
    }
    if (close) {
        for(float sign:{-1.f,1.f}) patch(lid,1,rows,Y,shadow,[&](float u,float v){
            float t=v*(f?.991f:.928f);
            return top(f,sign*((sport&&f?.60f:f?.73f:.78f)-t*(f&&sport?.388f:f?.20f:0)+.006f*u),t)+Y*.0026f;
        });
    }
    // The center intake changes rake and height with the cooling package.
    float left=f?(ev?.74f:sport?.30f:muscle?.792f:hot?.664f:.51f):.78f;
    float right=f?(ev?.53f:sport?.14f:muscle?.91f:hot?.34f:.42f):.64f;
    float bottom=f?.094f:.076f, high=f?(ev?.35f:muscle?.586f:sport?.79f:suv?.88f:sedan?.89f:.749f):.367f;
    auto opening=[&](float u,float v,float h){
        float w=lerpf(left,right,v)-.026f*std::pow(std::fabs(2*v-1),8.f);
        float t=lerpf(bottom,high,v)+.025f*(2*v-1)*(1-u*u);
        return frontEdge(u*w,t,h);
    };
    patch(beam,n/2,16,normal,ink,[&](float u,float v){return opening(2*u-1,v,.004f);});
    if(f && (muscle||hot||wagon||sedan||suv)) {
        float span=muscle?.817f:hot?.538f:sedan?.424f:.512f;
        patch(beam,36,8,normal,ink,[&](float u,float v){
            return frontEdge((2*u-1)*span,lerpf(muscle?.565f:.653f,muscle?.964f:.885f,v),.0046f);
        });
        if(hot||wagon||sedan) {
            patch(beam,36,1,normal,hot?red:polished,[&](float u,float v){
                return frontEdge((2*u-1)*span,.713f+.025f*v,.008f);
            });
        }
    }
    if(f && (suv||sedan||van)) {
        int bars=suv?7:van?3:17;
        for(int j=0;j<bars;++j) {
            patch(beam,van?26:3,van?3:14,normal,polished,[&](float u,float v){
                float x=(j+.5f+(suv?.32f:.19f)*(u-.5f))/bars;
                float depth=.009f+.007f*std::sin(PI*(van?v:u));
                return van?opening(1.88f*u-.94f,(j+.56f+.164f*v)/bars,depth)
                          :opening(1.89f*x-.945f,.066f+.904f*v,depth);
            });
        }
        for(float sign:{-1.f,1.f}) patch(beam,2,18,normal,polished,[&](float u,float v){
            return opening(sign*(.98f+.038f*u),v,.009f);
        });
    } else if(close && !sport) for(int j=1;j<8;++j) {
        patch(beam,32,1,normal,sedan||wagon?graphite:carbon,[&](float u,float v){
            return opening(1.94f*u-.97f,(j+.18f*v)/8,.007f);
        });
    }
    for(float sign:{-1.f,1.f}) {
        lighting(f,sign);
        if(f) {
            auto intake=[&](float u,float v,float h){
                float inner=sport?.215f-.156f*v:muscle?.84f:hot?.734f-.22f*v:.597f+.024f*v;
                float outer=sport?.935f-.107f*v:.925f-.022f*v;
                float t=lerpf(.102f+.037f*u,.563f-(ev?.17f:.029f)*u,v);
                if (sport) t=lerpf(.054f+.057f*u,.661f-.082f*u-.288f*std::pow(u,4.f),v);
                return frontEdge(sign*lerpf(inner,outer,u),t,h);
            };
            patch(beam,32,18,normal,ink,[&](float u,float v){return intake(u,v,.005f);});
            if(sport) {
                patch(beam,5,9,normal,carbon,[&](float u,float v){
                    return frontEdge(sign*lerpf(.871f+.062f*v,.906f+.065f*v,u),.249f+.439f*v,.006f);
                });
            }
            if(close) {
                // Border the radiator mesh with a turned-in lip. The return
                // has real depth so it catches a highlight in side views.
                for(float side:{0.f,1.f}) {
                    patch(beam,24,4,normal,carbon,[&](float u,float v){
                        float y=side+(1-2*side)*.113f*v;
                        return intake(u,y,.008f+.024f*(1-v));
                    });
                    patch(beam,24,1,normal,side==1?paint:shadow,[&](float u,float v){
                        float y=side-(1-2*side)*.049f*v;
                        return intake(u,y,.032f*(1-v)+.002f);
                    });
                }
                for(int j=1;j<(sport?12:5);++j) {
                    patch(beam,12,2,normal,graphite,[&](float u,float v){
                        return sport?intake((j+.155f*v)/12,.086f+.834f*u,.009f+.004f*v):
                                intake(.053f+.89f*u,(j+.13f*v)/5,.008f+.004f*v);
                    });
                }
            }
        } else if (!ev) {
            Vec3 p=frontEdge(sign*.558f,.217f,.017f);
            float r=sport||muscle?.057f:.039f;
            addCyl(beam,p+Z*.053f,p,r,aluminium,20);
            disc(beam,p,normal,r,ink,20);
            sweepArc(p,normal,X,Y,r,0,TWO_PI,24,.004f,.004f,silver,m.metal);
        }
    }
    if(!f) {
        Vec3 p=frontEdge(0,.529f,.007f);
        unsigned number=0;
        for(int i=0;i<6;++i) number=10*number+(i*7+int(kind)*3+i*i*2)%10;
        registration(beam,p,flat,.408f,.112f,number,close);
    }
}

void Design::greenhouse() {
    int n=close?36:16, rows=close?16:6;
    Vec3 tint(.083f,.140f,sport?.169f:.245f);
    auto canopy=[&](float x,float t) {
        float z=lerpf(roofBack,header,t);
        float hump=1-sq(2*t-1);
        float arc=1-x*x;
        return Vec3(x*W*(d.roofWidth+.027f*hump),roof-.066f*x*x-.043f*(1-hump),
                    z+.097f*(2*t-1)*arc);
    };
    patch(m.shell,n,rows,Y,hot||ev||sport?carbon:paint,[&](float u,float v){return canopy(2*u-1,v);});
    for(bool f:{false,true}) {
        float sign=f?1.f:-1.f;
        Vec3 outside=Z*sign+Y*.48f;
        auto screenPoint=[&](float x,float t) {
            Vec3 p=lerp(top(f,x,0),canopy(x,f?1.f:0.f),t);
            p.z+=sign*.051f*(1-x*x)*std::sin(PI*t);
            p.x+=x*.014f*std::sin(PI*t);
            return p;
        };
        Mesh& pane=m.glass[f?GlassWindscreen:GlassRear];
        patch(pane,n,rows,outside,f?Vec3(.125f,.207f,sport?.40f:.56f):tint,[&](float u,float v){
            return screenPoint(2*u-1,v);
        });
        for(float edge:{0.f,1.f}) {
            patch(m.shell,n,2,outside,ink,[&](float u,float v){
                return screenPoint(2*u-1,edge?1-.064f*v:.071f*v)+outside*.004f;
            });
        }
        for(float side:{-1.f,1.f}) {
            patch(m.shell,4,rows,outside,shadow,[&](float u,float v){
                return screenPoint(side*(1-(f?.103f:.155f)*u),v)+outside*.003f;
            });
            patch(m.shell,4,rows,outside,ev||sport?carbon:paint,[&](float u,float v){
                return screenPoint(side*(1-(f?.067f:.125f)*u),v)+outside*.005f;
            });
        }
        if(f && close) for(float x:{-.49f,.40f}) {
            Vec3 p=screenPoint(x-.32f,.077f)+outside*.017f;
            Vec3 q=screenPoint(x+.39f,.127f)+outside*.017f;
            addCyl(m.cabin,p,q,.008f,shadow,7);
            addCyl(m.cabin,lerp(p,q,.52f),screenPoint(x+.344f,.01f),.006f,carbon,7);
        }
    }
    for(float sign:{-1.f,1.f}) {
        Vec3 out=X*sign;
        float seam=(doorStart-deck)/(screen-deck), hinge=(doorEnd-deck)/(screen-deck);
        auto window=[&](float u,float v,float gap) {
            float z=lerpf(deck,screen,u);
            Vec3 p=lerp(roll(sign,z,1),canopy(sign,u),v);
            return p+out*(gap+.014f*std::sin(PI*v));
        };
        float post=van?seam:std::min(seam*.79f,sport?.295f:.129f);
        auto band=[&](Mesh& part,float a,float b,Vec3 col,float offset){
            patch(part,std::max(3,int((b-a)*n)),rows,out,col,[&](float u,float v) {
                return window(lerpf(a,b,u),v,offset);
            });
        };
        Mesh& door=m.panel[sign<0?PanelDoorL:PanelDoorR];
        band(m.shell,0,post,paint,0);
        if (seam>post) band(m.fixedGlass,post,seam,tint,0);
        band(m.glass[sign<0?GlassSideL:GlassSideR],seam,hinge,tint,0);
        band(m.fixedGlass,hinge,1,tint,0);
        if(!sport && !muscle) {
            band(m.shell,seam-.022f,seam,ink,.003f);
            band(door,seam,seam+.023f,ink,.003f);
        }
        band(m.shell,.954f,1,ev||sport?carbon:paint,.002f);
        band(m.shell,.941f,.954f,ink,.002f);
        band(m.shell,post,post+.019f,ink,.003f);
        patch(m.shell,n,2,out,ev||sport?ink:paint,[&](float u,float v){
            return window(u,1-.097f*v,.003f);
        });
        patch(m.shell,n,2,out,ink,[&](float u,float v){return window(u,.047f*v,.004f);});
        if(ev || (close && (sedan||wagon||suv))) {
            patch(m.metal,n,1,out,aluminium,[&](float u,float v){
                return window(u,.019f*v,.006f);
            });
        }
        if(suv||wagon) {
            Vec3 a=canopy(.90f*sign,.033f), b=canopy(.90f*sign,.94f);
            addCyl(m.shell,a,a+Y*.082f,.021f,carbon);
            addCyl(m.shell,b,b+Y*.082f,.021f,carbon);
            addCyl(m.metal,a+Y*.082f,b+Y*.082f,.018f,aluminium);
        }
    }
    if(sport || rally || hot) {
        Mesh& wing=m.panel[PanelTrunk];
        float z=back+.095f,h=rail(z)+(sport?.236f:.151f);
        if(!sport) { z=roofBack; h=roof+.026f; }
        for(float sign:{-1.f,1.f}) {
            Vec3 p=sport?top(false,.69f*sign,.80f):canopy(sign*.78f,.055f);
            Vec3 q(p.x,h,z);
            patch(wing,3,1,X*sign,carbon,[&](float u,float v){return lerp(p,q,v)+Z*((u-.5f)*.079f);});
            patch(wing,3,1,X*-sign,carbon,[&](float u,float v){return lerp(p,q,v)+Z*((u-.5f)*.079f);});
            if(sport) pad(wing,{sign*W*.946f,h,z},{.007f,.056f,.113f},.005f,carbon,Quat::rotX(.18f));
        }
        pad(wing,{0,h,z},{W*(sport?.95f:.837f),.015f,.101f},.013f,carbon,Quat::rotX(.14f));
    }
}

// Every moving or breakable part is a named group. A group can contain
// several finishes, so concatenate its primitives before validating it.
template<class Transform>
bool Design::assemble(GltfModel& model, Transform transform) {
    struct Destination {const char* role; Mesh* mesh;};
    Destination parts[]={
        {"shell",&m.shell},{"inside",&m.cabin},{"metal",&m.metal},{"steer",&m.steering},{"lever",&m.lever},
        // Out of tools/vehicles/cabins: metres of this body already, y from the road.
        {"cab",&m.cabin},{"cab_door_l",&m.panel[PanelDoorL]},{"cab_door_r",&m.panel[PanelDoorR]},
        {"door_l",&m.panel[PanelDoorL]},{"door_r",&m.panel[PanelDoorR]},
        {"mirror_l",&m.panel[PanelMirrorL]},{"mirror_r",&m.panel[PanelMirrorR]},
        {"hood",&m.panel[PanelHood]},{"boot",&m.panel[PanelTrunk]},
        {"nose",&m.panel[PanelFrontBumper]},{"tail",&m.panel[PanelRearBumper]},
        {"beam_l",&m.lamp[0]},{"beam_r",&m.lamp[1]},
        {"stop_l",&m.lamp[2]},{"stop_r",&m.lamp[3]},
        {"screen",&m.glass[GlassWindscreen]},{"fixed",&m.fixedGlass},
        {"rear",&m.glass[GlassRear]},{"side_l",&m.glass[GlassSideL]},{"side_r",&m.glass[GlassSideR]}
    };
    for(auto& part:model.parts) for(const auto& dest:parts) if(part.name==dest.role) {
        Mesh& dst=*dest.mesh;
        uint32_t first=uint32_t(dst.verts.size());
        for(auto& v:part.verts) {
            if(part.name.rfind("cab",0)==0) v.pos.y+=g;
            else if(&dst!=&m.steering && &dst!=&m.lever) transform(v);
            dst.verts.push_back(v);
        }
        for(uint32_t i:part.idx)dst.idx.push_back(i+first);
        break;
    }
    for(const auto& dest:parts) if(dest.mesh->idx.empty()) {
        if(dest.mesh==&m.steering || dest.mesh==&m.lever) continue;
        if(kind==CarKind::Sports && (dest.mesh==&m.glass[GlassRear] || dest.mesh==&m.glass[GlassSideL] ||
                     dest.mesh==&m.glass[GlassSideR])) continue;
        if(kind!=CarKind::Sports && (dest.mesh==&m.fixedGlass || dest.mesh==&m.cabin || dest.mesh==&m.metal)) continue;
        m=CarBody::CityModel();
        return false;
    }
    return true;
}

void Design::arches(float outer) {
    for(bool f:{true,false}) for(float sign:{-1.f,1.f}) {
        Vec3 out=X*sign;
        Vec3 center=Vec3(sign*outer,g+s.tyre.radius,axle(f));
        int seg=close?36:14;
        patch(m.cabin,seg,1,out,ink,[&](float u,float v){
            float a=PI*u;
            Vec3 p=center-out*.244f;
            return lerp(Vec3(p.x,low,p.z),p+(Y*std::sin(a)+Z*std::cos(a))*(s.tyre.radius+.062f),v);
        });
        // The outer return belongs to the fender, the inboard wall to
        // the cabin. Close the gap behind the tyre under full steering.
        Mesh& returnLip=fleetVariant(kind)?m.shell:m.cabin;
        patch(returnLip,seg,1,Y*-1,ink,[&](float u,float v) {
            float a=PI*u;
            return center+(Y*std::sin(a)+Z*std::cos(a))*(s.tyre.radius+.042f)-out*(.245f*v);
        });
    }
}

#include "CarSurfaces.inl"
#include "CarInserts.inl"
#include "CarForm.inl"

// Small engraved legends on the two LCDs. Units are millimetres per pixel.
static void lcdLegend(Mesh& mesh,Vec3 p,Quat q,const char* text,float mm,Vec3 color) {
    static const struct {char code; int rows[5];} alphabet[]={
        {'A',{2,5,7,5,5}}, {'B',{6,5,6,5,6}}, {'C',{7,4,4,4,7}}, {'H',{5,5,7,5,5}}, {'K',{5,5,6,5,5}},
        {'D',{6,5,5,5,6}}, {'E',{7,4,6,4,7}}, {'F',{7,4,6,4,4}}, {'G',{7,4,5,5,7}},
        {'I',{7,2,2,2,7}}, {'L',{4,4,4,4,7}}, {'N',{5,7,7,7,5}}, {'T',{7,2,2,2,2}},
        {'M',{5,7,7,5,5}}, {'O',{7,5,5,5,7}}, {'P',{6,5,6,4,4}}, {'R',{6,5,6,5,5}},
        {'S',{7,4,7,1,7}}, {'/',{1,1,2,4,4}}, {'U',{5,5,5,5,7}}, {'V',{5,5,5,5,2}}, {'Y',{5,5,2,2,2}}
    };
    for(;*text;++text,p+=rotate(q,X)*(mm*.004f)) for(auto& c:alphabet) if(*text==c.code)
        for(int j=0;j<5;++j) for(int i=0;i<3;++i) if(c.rows[j]&(4>>i)) {
            patch(mesh,1,1,rotate(q,-Z),color,[&](float u,float v){
                return p+rotate(q,Vec3(i+u+.1f*(v-j),v-j,0)*(.001f*mm));
            });
        }
}

#include "VorticeInstruments.inl"
#include "FluxInstruments.inl"
#include "TempestaInstruments.inl"
#include "RivieraCabin.inl"
#include "FiammaInstruments.inl"
#include "MeridianInstruments.inl"
namespace dialPrint {
void stroke(Mesh& mesh,Vec3 n,Vec3 a,Vec3 b,float width,Vec3 color) {
    Vec3 lateral=normalizeSafe(cross(n,b-a),X)*width;
    patch(mesh,1,1,n,color,[&](float u,float v){return lerp(a,b,u)+lateral*(v-.5f);});
}
void dialNumber(Mesh& b,Quat q,Vec3 pos,int number,float size,Vec3 color) {
    int count=number>=1000?4:number>=100?3:number>=10?2:1;
    for(int k=0;k<count;k++,number/=10) {
        Mesh glyph;
        CarBody::buildDashGlyph(number%10,glyph);
        uint32_t base=uint32_t(b.verts.size());
        for(auto v:glyph.verts) {
            v.pos=pos+X*(size*.039f*(.5f*(count-1)-k))+rotate(q,v.pos*size);
            v.col=color;v.nrm=rotate(q,-Z);b.verts.push_back(v);
        }
        for(auto i:glyph.idx)b.idx.push_back(i+base);
    }
}
}
#include "MonarqueCabin.inl"
#include "Luft75Cabin.inl"
#include "FalkeCabin.inl"
#include "StallionCabin.inl"
#include "CometCabin.inl"
#include "KairoCabin.inl"
#include "ShidenCabin.inl"
#include "cabins/OwnCabin.inl"

bool Design::fleet(const std::string& root) {
    if (kind==CarKind::Sports || root.empty()) return false;
    if(const auto* variant=fleetVariant(kind)) {
        GltfModel model;
        std::string error;
        if(!loadGltf(root+"\\cars\\"+variant->file+(close?".glb":"-traffic.glb"),model,error)) return false;
        // Both assets already use the wheelbase and origin in FleetData.
        if(!assemble(model,[&](SimpleVertex& v) {v.pos.y+=g;})) return false;
        finishSurfaces(m,close);
        arches(W-.080f);
        if(close && kind==CarKind::Vortice && !m.steering.idx.empty()) vorticeInstruments();
        else if(close && kind==CarKind::Flux && !m.steering.idx.empty()) fluxInstruments();
        else if(close && kind==CarKind::Tempesta && !m.steering.idx.empty()) tempestaInstruments();
        else if(close && kind==CarKind::Fiamma && !m.steering.idx.empty()) fiammaInstruments();
        else if(close && kind==CarKind::Meridian && !m.steering.idx.empty()) meridianInstruments();
        else if(close && kind==CarKind::Stallion && !m.steering.idx.empty()) stallionCabin();
        else if(close && kind==CarKind::Shiden && !m.steering.idx.empty()) shidenCabin();
        else cabin(true);
        fitOwnBody(*this);
        return true;
    }
    // Source dimensions in metres after normalization by prepare-fleet.
    // Width excludes mirrors. The two wheel centres determine longitudinal
    // scale and origin independently of bumper length and weight balance.
    struct Fit { const char* file; float width, hub, top, frontZ, rearZ, height; };
    static const Fit fit[] = {
        {"mini",1.984f,.377f,2.002f,1.454f,-1.293f,1.57f},
        {"turbo",1.803f,.324f,1.426f,1.253f,-1.406f,1.42f},
        {}, // Coupe has a separate hardtop and staggered axles.
        {"v8",1.682f,.335f,1.302f,1.358f,-1.232f,1.40f},
        {"stage",1.815f,.315f,1.429f,1.252f,-1.279f,1.46f},
        {"cargo",1.476f,.271f,1.912f,1.444f,-1.287f,2.35f},
        {"volt",1.774f,.335f,1.261f,1.381f,-1.361f,1.40f},
        {"executive",1.592f,.299f,1.264f,1.465f,-1.204f,1.45f},
        {"estate",1.719f,.343f,1.343f,1.368f,-1.233f,1.50f},
        {"trail",1.559f,.336f,1.772f,1.586f,-1.037f,1.91f},
        {"boxtruck",1.396f,.233f,1.729f,1.623f,-1.079f,2.96f},
        {"citybus",1.562f,.265f,2.196f,1.399f,-.969f,3.24f}
    };
    static_assert(sizeof(fit)/sizeof(fit[0])==kOriginalCars);
    if (unsigned(kind)>=kOriginalCars) return false;
    const Fit& a=fit[int(kind)];
    GltfModel model;
    std::string error;
    if (!loadGltf(root+"\\cars\\"+a.file+(close?".glb":"-traffic.glb"),model,error)) return false;
    const float sx=s.bodyWidth/a.width, sy=(a.height-s.tyre.radius)/(a.top-a.hub);
    const float sz=s.wheelbase/(a.frontZ-a.rearZ);
    if (!assemble(model,[&](SimpleVertex& v) {
        v.pos=Vec3(v.pos.x*sx,g+s.tyre.radius+(v.pos.y-a.hub)*sy,axle(true)+(v.pos.z-a.frontZ)*sz);
        v.nrm=normalizeSafe(Vec3(v.nrm.x/sx,v.nrm.y/sy,v.nrm.z/sz),Y);
    })) return false;
    coachwork();
    if (!commercialCab(kind)) arches(W-.080f);
    cabin(true);
    fitOwnBody(*this);
    return true;
}

// Coordinates of the two axles and the windscreen header are measured in
// the authored, Y-up mesh. Fit both axles before adding the hardtop. The
// same transform is used for all panels, so their panel gaps stay intact.
bool Design::coupe(const std::string& root) {
    if(kind!=CarKind::Sports || root.empty()) return false;
    GltfModel gt;
    std::string error;
    if(!loadGltf(root+(close?"\\cars\\gt.glb":"\\cars\\gt-traffic.glb"),gt,error)) return false;
    const float sx=s.bodyWidth/1.94f, sy=(d.crown-s.tyre.radius)/(1.297f-.359f);
    const float sz=s.wheelbase/2.6506f;
    // The source has staggered wheels. Reduce the vertical clearance over
    // the rear axle while retaining the cockpit headroom and sill height.
    auto drop=[&](float y,float z){
        return (.033f*bell((z+1.16f)*1.24f)+.091f*bell((z-1.49f)*1.31f))*
               smooth((y-.206f)/.513f)*(1-smooth((y-.84f)/.466f));
    };
    auto point=[&](float x,float y,float z){
        return Vec3(x*sx,g+s.tyre.radius+(y-.359f)*sy-drop(y,z),axle(true)-(z+1.1549f)*sz);
    };
    if (!assemble(gt,[&](SimpleVertex& v) {
        float y=v.pos.y,z=-v.pos.z;
        v.pos=point(v.pos.x,y,z);
        float dy=(drop(y+.001f,z)-drop(y-.001f,z))*500;
        float dz=(drop(y,z+.001f)-drop(y,z-.001f))*500;
        float ny=v.nrm.y/(sy-dy);
        v.nrm=normalizeSafe(Vec3(v.nrm.x/sx,ny,(v.nrm.z-ny*dz)/sz),Y);
    })) return false;
    // Close the original badge recess with a flush continuation of the
    // bonnet. The front frame and the wheel tubs hide the inside faces.
    patch(m.panel[PanelHood],6,6,Y,paint,[&](float u,float v) {
        return point((u-.5f)*.055f,.570f+.036f*v-.0025f*v*v,lerpf(-2.13f,-2.062f,v));
    });
    arches(.881f);
    for(float sign:{-1.f,1.f}) {
        // Shallow aerofoil sections behind the mouth of the bumper.
        Mesh& frontPanel=m.panel[PanelFrontBumper];
        // Narrow daytime blade on the inner edge of the existing LED row.
        // The quadratic rise follows the curved bed behind the clear cover.
        Mesh& drl=m.lamp[sign<0?0:1];
        patch(drl,close?26:10,2,Vec3(sign*.27f,.76f,.61f),bright,[&](float u,float v) {
            return point(sign*(.722f+.064f*u+.0085f*v),.675f+.107f*u-.009f*u*u+.002f*v,
                         -1.802f+.229f*u+.035f*u*u+.009f*(v-.5f)-.003f*std::sin(v*PI));
        });
        for(int row=0;row<4;++row) {
            patch(frontPanel,18,2,Z,carbon,[&](float u,float v) {
                float x=.074f+(.476f+.019f*row)*u;
                return point(sign*x,.262f+.035f*row+.007f*v,-2.192f+.313f*x*x+.009f*v);
            });
        }
        patch(frontPanel,18,6,Z,ink,[&](float u,float v) {
            float x=.70f*u;
            return point(sign*x,.209f+.201f*v,-2.142f+.298f*x*x);
        });
        if (close) {
            // Seat a polished bezel against the donor's projector, behind
            // the clear lens. Keep the two LED rows independent of it.
            Vec3 center=point(sign*.677f,.609f,-1.856f);
            sweepArc(center,Z,X,Y,.034f,0,TWO_PI,36,.003f,.0023f,polished,frontPanel);
            disc(frontPanel,center+Z*.0008f,Z,.0315f,ink,36);
            Mesh& light=m.lamp[sign<0?0:1];
            patch(light,32,5,Z,Vec3(.149f,.243f,.364f),[&](float u,float v){
                float angle=u*TWO_PI;
                return center+(X*std::cos(angle)+Y*std::sin(angle))*(.026f*v)+Z*(.002f+.009f*(1-v*v));
            });
            sweepArc(center+Z*.003f,Z,X,Y,.027f,0,TWO_PI,36,.0015f,.0013f,silver,light);
            disc(light,center+Vec3(-.007f,.009f,.011f),Z,.0043f,bright,10);
        }
    }
    // Fit the light guides together with their housings and reflectors.
    coachwork();
    // The donor is a targa. The first row follows the screen frame, the
    // last one sits across the two buttresses. Add a curved carbon roof
    // with a returned edge, a rear screen and glass in each opening.
    int n=close?48:18, rows=close?22:9;
    auto cap=[&](float x,float t){
        float a=x*x;
        float end=lerpf(1.238f-.062f*a-.041f*a*a,1.191f-.031f*a-.042f*a*a,t);
        float width=lerpf(.629f,.643f,t)+.011f*std::sin(t*PI);
        float y=end+(.080f-.030f*a)*std::sin(t*PI);
        return point(width*x,y,lerpf(-.184f,.634f,t));
    };
    patch(m.shell,n,rows,Y,carbon,[&](float u,float v){return cap(2*u-1,v);});
    patch(m.cabin,n,rows,Y*-1,shadow,[&](float u,float v){return cap(2*u-1,v)-Y*.035f;});
    for(float sign:{-1.f,1.f}) {
        auto rail=[&](float v){return cap(sign,v)-Y*.031f;};
        patch(m.shell,rows,5,X*sign,carbon,[&](float u,float v){
            return lerp(cap(sign,u),rail(u),v)+X*(sign*.006f*std::sin(PI*v));
        });
        auto window=[&](float u,float v){
            Vec3 a=point(sign*(.813f-.045f*u+.014f*std::sin(PI*u)),
                         .814f+.111f*std::pow(u,1.55f),lerpf(-.675f,.481f,u));
            Vec3 b=rail(.012f+.976f*u);
            return lerp(a,b,v)+X*(sign*.022f*std::sin(PI*v));
        };
        patch(m.glass[sign<0?GlassSideL:GlassSideR],rows,12,X*sign,Vec3(.092f,.151f,.187f),window);
        patch(m.shell,5,rows,X*sign,paint,[&](float u,float v){
            Vec3 p=window(1,v);
            return lerp(p,point(sign*lerpf(.743f,.642f,v),lerpf(.972f,1.114f,v),.632f+.076f*(1-v)),u);
        });
        patch(m.shell,1,rows,X*sign,shadow,[&](float u,float v){return window(.965f+.035f*u,v)+X*(sign*.003f);});
        patch(m.shell,4,rows,X*sign,shadow,[&](float u,float v){
            return window(.046f*u,v)+X*(sign*.003f)+Z*(.058f*sq(1-u)*std::sin(PI*v));
        });
        patch(m.shell,rows,1,X*sign,carbon,[&](float u,float v){return window(u,1-.075f*v)+X*(sign*.004f);});
    }
    patch(m.glass[GlassRear],n,8,Z*-1,Vec3(.085f,.15f,.29f),[&](float u,float v){
        float x=2*u-1;
        return lerp(point(x*.583f,.975f,.656f),cap(x,1),v);
    });
    for(float t:{0.f,1.f}) patch(m.shell,n,1,Z*(1-2*t),carbon,[&](float u,float v){
        return cap(2*u-1,t)-Y*(.035f*v);
    });
    // Arched two-element wing. Its uprights are attached to the moving lid.
    Mesh& wing=m.panel[PanelTrunk];
    auto blade=[&](float x,float t) {
        return point(.928f*x,1.151f+.019f*x*x+.026f*t+.013f*std::sin(t*PI),
                     1.917f+.078f*x*x+.191f*t);
    };
    for(float sign:{-1.f,1.f}) {
        for(float wall:{-1.f,1.f}) patch(wing,n,7,Y*wall,carbon,[&](float u,float v){
            float x=sign*u;
            return blade(x,v)+Y*(.008f*wall);
        });
        for(float e:{0.f,1.f}) patch(wing,n,1,Z*(1-2*e),carbon,[&](float u,float v){
            return blade(sign*u,e)+Y*(.016f*v-.008f);
        });
        Vec3 foot=point(.508f*sign,.936f,1.807f), tip=blade(sign*.551f,.51f);
        addCyl(wing,foot,tip,.016f,carbon,10);
        addCyl(wing,foot-Z*.165f,tip-Z*.031f,.014f,carbon,10);
        pad(wing,blade(sign,.5f),{.007f,.049f,.119f},.006f,carbon,Quat::rotX(.14f));
    }
    // The donor cockpit came in with the body, only its instruments are ours.
    if(close) { if(ownCabin(kind)!=Own::No) buildOwnCabin(*this); else dashboard(true); }
    fitOwnBody(*this);
    return true;
}

// Project the lower edge and both uprights of the windscreen into the
// interior. Intersect edges instead of taking the nearest vertex, since
// some of the screens have almost all their vertices at the four corners.
void Design::surround(bool sealsOnly) {
    const auto& screenMesh=m.glass[GlassWindscreen];
    Vec3 lo(10.f),hi(-10.f);
    for(const auto& v:screenMesh.verts) {
        lo.x=std::min(lo.x,v.pos.x); lo.y=std::min(lo.y,v.pos.y);
        hi.x=std::max(hi.x,v.pos.x); hi.y=std::max(hi.y,v.pos.y);
    }
    if(hi.x-lo.x<.55f || hi.y-lo.y<.14f) return;
    auto edge=[&](float at,int side,bool upper=false) {
        Vec3 best(0,10,0);
        float score=-100;
        for(size_t i=0;i<screenMesh.idx.size();i+=3) for(int k=0;k<3;k++) {
            Vec3 a=screenMesh.verts[screenMesh.idx[i+k]].pos;
            Vec3 b=screenMesh.verts[screenMesh.idx[i+(k+1)%3]].pos;
            float l=side?a.y:a.x, r=side?b.y:b.x;
            if((l>at)==(r>at)) continue;
            Vec3 p=lerp(a,b,(at-l)/(r-l));
            float test=side ? p.x*side : upper?p.y:-p.y;
            if(test>score) {score=test;best=p;}
        }
        return best;
    };
    constexpr int samples=32;
    Vec3 sill[samples+1];
    for(int j=0;j<=samples;j++) {
        float u=float(j)/samples;
        Vec3 p=edge(lerpf(lo.x,hi.x,.035f+.93f*u),0);
        if(p.y>hi.y) return;
        sill[j]=p-Y*(sealsOnly?.004f:.021f)-Z*.019f;
    }
    // Close the gap without allowing the padded brow to cross the bonnet.
    const float h=cab.hip.y;
    if(fleetVariant(kind)) {
        // Exterior roof skins are one-sided. Line the inside all the way
        // to the upper glass seal instead of leaving sky above the frame.
        Vec3 brow[samples+1];
        for(int i=0;i<=samples;++i) {
            const float u=lerpf(.10f,.90f,float(i)/samples);
            brow[i]=edge(lerpf(lo.x,hi.x,u),0,true)-Vec3(0,.009f,.009f);
        }
        patch(m.cabin,samples,5,Y*-1,rubber,[&](float u,float v){
            Vec3 p=brow[int(u*samples+.5f)];
            Vec3 q((u-.5f)*1.31f*W,g+s.bodyHeight-.046f,cab.hip.z-.48f);
            return lerp(p,q,v)+Y*(.008f*std::sin(PI*v));
        });
        patch(m.cabin,samples,2,Z*-1,graphite,[&](float u,float v){
            return brow[int(u*samples+.5f)]-Y*(.020f*v);
        });
    }
    patch(m.cabin,samples,6,Y,graphite,[&](float u,float v) {
        Vec3 p=sill[int(u*samples+.5f)];
        Vec3 q((2*u-1)*W*.766f,h+.362f,sealsOnly?.791f:.607f+s.cabForward);
        return lerp(q,p,v)+Y*(.013f*std::sin(v*PI));
    });
    patch(m.cabin,samples,1,Z*-1,shadow,[&](float u,float v){
        return sill[int(u*samples+.5f)]-Y*(.26f*v);
    });
    if(sealsOnly) return;
    for(int side:{-1,1}) {
        Vec3 guide[samples+1];
        for(int j=0;j<=samples;j++){
            Vec3 p=edge(lerpf(lo.y,hi.y,.06f+.88f*j/samples),side);
            guide[j]=p-Vec3(side*.007f,.009f,.025f);
            if(p.y>hi.y) return;
        }
        patch(m.cabin,samples,6,Vec3(-side*.75f,0,-1),rubber,[&](float u,float v) {
            Vec3 p=guide[int(u*samples+.5f)];
            return p+Vec3(side*(.080f*v-.019f),-.009f*v,-.043f*std::sin(PI*v));
        });
        // Line the inside of the moving door up to the window sill. The
        // return to the toe board closes the sight line below the mirror.
        auto& panel=m.panel[side<0?PanelDoorL:PanelDoorR];
        const auto& glass=m.glass[side<0?GlassSideL:GlassSideR];
        float z0=10,z1=-10,base=10;
        for(auto& v:panel.verts) {
            z0=std::min(z0,v.pos.z);
            z1=std::max(z1,v.pos.z);
        }
        for(auto& v:glass.verts) base=std::min(base,v.pos.y);
        const float inner=side*(W*.747f);
        const float sillY=std::min(base+.012f,h+.53f);
        const float foot=h-.112f;
        if(z1-z0<.36f || sillY<foot+.15f) continue;
        Vec3 doorCenter(inner,(sillY+foot)*.5f,(z0+z1)*.5f);
        pad(panel,doorCenter,{.021f,(sillY-foot)*.5f,(z1-z0)*.5f-.022f},.019f,graphite);
        const auto& decor=trimFor(kind);
        size_t first=panel.verts.size();
        pad(panel,doorCenter+Vec3(-side*.019f,.006f,0),
            {.016f,(sillY-foot)*.32f,(z1-z0)*.407f},.014f,leather);
        cover(panel,first,decor.cushion);
        first=panel.verts.size();
        pad(panel,{inner-side*.028f,sillY-.049f,doorCenter.z},
            {.008f,decor.halfHeight*.00049f,(z1-z0)*.42f},.005f,decor.inlay);
        cover(panel,first,decor.band);
        addBox(panel,{inner-side*.037f,sillY-.049f+decor.halfHeight*.00049f,doorCenter.z},
            {.0015f,.0016f,(z1-z0)*.414f},flat,aluminium);
        pad(panel,{inner-side*.051f,doorCenter.y-.012f,doorCenter.z},
            {.046f,.031f,(z1-z0)*.254f},.027f,leather);
        Vec3 latch(inner-side*.041f,sillY-.097f,lerpf(z0,z1,.643f));
        pad(panel,latch,{.017f,.027f,.072f},.013f,ink);
        addCyl(panel,latch-X*(side*.017f)-Z*.054f,latch-X*(side*.021f)+Z*.041f,.009f,polished,10);

        Vec3 corner=guide[0];
        Vec3 inside(-float(side),0,-.45f);
        float rear=std::min(z1-.05f,.43f+s.cabForward);
        // Window ledge and the triangular end cap between the two pieces
        // of glazing. The ledge moves with the door, the end cap stays put.
        patch(panel,2,2,Y,rubber,[&](float u,float v){
            return Vec3(inner+side*(u*.077f-.017f),sillY-.004f*u,lerpf(z0+.03f,z1-.022f,v));
        });
        patch(m.cabin,4,4,inside,graphite,[&](float u,float v) {
            Vec3 outer=lerp(Vec3(inner+side*.059f,sillY+.006f,rear-.065f),corner,u);
            Vec3 innerEdge=lerp(Vec3(inner-side*.017f,sillY-.022f,rear-.019f),
                                Vec3(side*W*.615f,h+.354f,.612f+s.cabForward),u);
            return lerp(outer,innerEdge,v);
        });
        patch(m.cabin,8,2,inside,graphite,[&](float u,float v) {
            Vec3 a(inner,sillY,rear), b=corner+X*(side*.019f);
            return lerp(a,b,u)-Y*((sillY-foot+.14f)*v);
        });
        patch(m.cabin,4,2,inside,rubber,[&](float u,float v) {
            Vec3 p=lerp(corner,Vec3(side*W*.664f,h+.355f,.554f+s.cabForward),u);
            return p-Y*((sillY-foot+.14f)*v);
        });
    }
}

void Design::cabin(bool imported) {
    const Own own=imported && close?ownCabin(kind):Own::No;
    if(own==Own::Whole) { buildOwnCabin(*this); return; }
    Mesh &c=m.cabin, &trim=m.metal;
    const float hip=cab.hip.y;
    const float floor=hip-.227f;
    const bool coach=imported && kind==CarKind::CityBus;
    const bool delivery=imported && kind==CarKind::BoxTruck;
    const float aft=coach?1.865f:delivery?.378f:deck;
    addBox(c,{0,floor-.024f,.5f*(screen+aft)},{W*.69f,.023f,.5f*(screen-aft)},flat,shadow);
    // The tail tapers and curves in at the corners. Keep the rear
    // bulkhead inside that return, clear of both wheel openings.
    float bulkhead = imported ? std::max(deck,-1.56f) : std::max(deck,back+.196f);
    if (!coach) addBox(c,{0,.5f*(floor+belt),delivery?aft:bulkhead},{imported ? W*.616f : width(bulkhead)-.135f,.5f*(belt-floor),.022f},flat,graphite);
    if(imported && close && !coach) {
        // The back of the dashboard cannot rely on the one-sided outer
        // bonnet to hide the pavement between the toe board and the doors.
        const float z=s.cabForward+.81f;
        patch(c,14,2,-Z,shadow,[&](float u,float v) {
            return Vec3((2*u-1)*W*.77f,floor+v*.55f,z);
        });
        for(float side:{-1.f,1.f})
            patch(c,8,2,X*-side,rubber,[&](float u,float v){
                return Vec3(side*W*(.744f+.03f*u),floor+v*.52f,z-.54f*u);
            });
    }
    if(own==Own::OnFloor) { buildOwnCabin(*this); return; }
    if(imported && close && kind==CarKind::Kairo) {
        kairoCabin();
        return;
    }
    if(imported && close && kind==CarKind::Comet) {
        cometCabin();
        return;
    }
    if(imported && close && kind==CarKind::Falke) {
        falkeCabin();
        return;
    }
    if(imported && close && kind==CarKind::Luft75) {
        luft75Cabin();
        return;
    }
    if(imported && close && kind==CarKind::Monarque) {
        monarqueCabin();
        return;
    }
    if(imported && close && kind==CarKind::Riviera) {
        rivieraCabin();
        return;
    }
    // Build around the pelvis supplied by vehicleCabinLocal. The driver and
    // the passenger use matching stitched buckets carried on metal rails.
    for (float side : {-1.f,1.f}) {
        if(coach && side>0) continue; // front steps for boarding
        if(imported && close && kind==CarKind::Tempesta) continue; // donor buckets
        Vec3 seat(side*std::fabs(cab.hip.x),hip,cab.hip.z);
        Quat recline = Quat::rotX(-.203f);
        Vec3 center=seat+Vec3(0,.231f,-.190f);
        float radius=close?.045f:0;
        pad(c,seat+Vec3(0,-.106f,.125f),{.243f,.075f,.260f},radius,graphite);
        size_t insert=c.verts.size();
        pad(c,seat+Vec3(0,-.066f,.134f),{.216f,.061f,.236f},radius,leather,Quat::rotX(-.066f));
        if(close) cover(c,insert,trimFor(kind).cushion);
        pad(c,center,{.240f,.307f,.061f},radius,graphite,recline);
        insert=c.verts.size();
        pad(c,center+Z*.047f,{.178f,.273f,.050f},radius,leather,recline);
        if(close) cover(c,insert,trimFor(kind).cushion);
        Vec3 rest=seat+Vec3(0,.610f,-.254f);
        for (float j : {-1.f,1.f}) {
            Vec3 edge=center+Vec3(j*.188f,0,.065f);
            pad(c,edge,{.056f,.270f,.085f},radius,leather,recline);
            addCyl(trim,rest+X*(j*.074f)-Y*.138f,rest+X*(j*.074f),.009f,silver);
            if (!close) continue;
            pad(c,seat+Vec3(j*.195f,-.033f,.156f),{.045f,.071f,.207f},.041f,leather);
            addCyl(c,edge+Vec3(0,-.189f,.116f),edge+Vec3(0,.186f,.039f),.0027f,accent,6);
            pad(trim,seat+Vec3(j*.152f,-.190f,.071f),{.016f,.015f,.278f},.007f,aluminium);
        }
        const auto& style=cockpitStyle(kind);
        const bool bucket=style.angular()||style.layout==Cluster::Central||style.rim==Rim::Race;
        if(bucket) {
            pad(c,rest-Y*.076f,{.170f,.175f,.071f},radius,leather,recline);
            for(float side:{-1.f,1.f}) {
                Vec3 tab=rest+Vec3(side*.080f,-.149f,.084f);
                pad(c,tab,{.045f,.024f,.008f},.008f,shadow,recline);
                if(close) addCyl(c,tab-X*.032f+Z*.011f,tab+X*.032f+Z*.011f,.009f,accent*.62f);
            }
        } else pad(c,rest,{style.retro()?.138f:.172f,.102f,.067f},radius,leather,recline);
        if (close) {
            for (int j=-2;j<=3;j++) {
                Vec3 p=center+rotate(recline,Vec3(0,j*.065f,.098f));
                if(bucket) {
                    Vec3 q=center+rotate(recline,Vec3(j*.049f-.024f,.012f,.098f));
                    addCyl(c,q-Y*.201f+Z*.041f,q+Y*.201f-Z*.041f,.003f,j==0||j==1?accent:leather*.55f,6);
                } else addCyl(c,p-X*.131f,p+X*.131f,.0034f,leather*.58f,6);
            }
            Vec3 beltClip=seat+Vec3(-side*.250f,.005f,.037f);
            pad(c,beltClip,{.018f,.050f,.030f},.009f,rubber);
            addBox(c,beltClip+Y*.051f,{.015f,.004f,.025f},flat,red);
            addBox(c,seat+Vec3(0,-.209f,.385f),{.252f,.007f,.282f},flat,rubber);
        }
    }
    if (!coach && chassisHasRearSeats(s)) {
        float z=cab.hip.z-std::min(.95f,s.wheelbase*.28f);
        pad(c,{0,hip-.067f,z+.106f},{W*.80f,.080f,.230f},.052f,leather);
        pad(c,{0,hip+.190f,z-.153f},{W*.80f,.273f,.084f},.052f,leather,Quat::rotX(-.16f));
        for (float x : {-.365f,.365f}) pad(c,{x,hip+.5f,z-.201f},{.155f,.091f,.062f},.045f,leather);
    }
    if(imported && close) surround();
    else {
        float cowl=belt-.052f;
        addBox(c,{0,(floor+cowl)*.5f,screen},{W*.65f,(cowl-floor)*.5f,.021f},flat,rubber);
    }
    // Close the lower body and wheel tubs without putting a solid slab
    // across the passenger compartment or the open doorways.
    if (!imported) for (bool nose : {false,true}) {
        float a=nose?screen:back,b=nose?front:deck;
        addBox(c,{0,low+.026f,(a+b)*.5f},{W*.57f,.040f,(b-a)*.5f},flat,shadow);
    }
    if (close) dashboard();
    else addBox(c,{0,hip+.277f,.65f+s.cabForward},{W*.756f,.102f,.18f},flat,graphite);
}

#include "CarConsole.inl"
#include "CarFascia.inl"

void Design::dashboard(bool instrumentsOnly) {
    Mesh &c=m.cabin, &bright=m.glow, &trim=m.metal;
    const auto& decor=trimFor(kind);
    const float h = cab.hip.y;
    // Build the whole dash in its own space, then mount it in the cab.
    auto c0=c.verts.size(), t0=trim.verts.size(), b0=bright.verts.size();
    const Vec3 offset(0,0,s.cabForward);
    if (!instrumentsOnly) {
        pad(c,{0,h+.267f,.668f},{W*.796f,.103f,.178f},.065f,graphite);
        pad(c,{0,h+.237f,.494f},{W*.79f,.066f,.028f},.024f,leather);
        pad(trim,{0,h+.310f,.473f},{W*.785f,.008f,.010f},.007f,aluminium);
        pad(c,{.367f,h+.140f,.570f},{.220f,.074f,.061f},.030f,rubber);
        pad(trim,{.366f,h+.181f,.500f},{.054f,.006f,.009f},.005f,aluminium);
    }
    Vec3 column=cab.wheelHub-offset;
    Vec3 axis=rotate(cab.wheelRot,Z);
    addCyl(c,column,column-axis*.292f,.034f,rubber,20);
    for (float sign : {-1.f,1.f}) {
        Vec3 stem=column+Vec3(sign*.162f,.014f,.084f);
        addCyl(c,column-axis*.110f,stem,.008f,rubber);
        addCyl(c,stem-X*(sign*.047f),stem,.015f,graphite);
    }
    for (Vec3 pedal : {cab.pedalBrake,cab.pedalGas}) {
        pedal=pedal-offset;
        addCyl(c,pedal,pedal+Vec3(0,.194f,.051f),.010f,shadow);
        pad(trim,pedal,{.047f,.046f,.010f},.009f,aluminium);
        for (int i=-1;i<=1;++i) addBox(c,pedal+Vec3(0,i*.021f,-.011f),{.040f,.004f,.003f},flat,rubber);
    }
    // Recessed, backlit instruments. The needles are independent draw calls
    // positioned at these exact pivots and rotated from live telemetry.
    const auto& style=cockpitStyle(kind);
    const bool classic=style.retro();
    const bool racing=style.angular()||style.layout==Cluster::Central;
    const bool round=classic||style.layout==Cluster::Pods||style.layout==Cluster::Central;
    Vec3 cluster(cab.hip.x,h+style.height-(style.rim==Rim::Square?.035f:.016f),
                 instrumentsOnly?.478f:.525f);
    auto scale=CarBody::gaugeScale(kind);
    float redline=carSpec(kind).engine.redlineRpm/scale.rpm;
    const Vec3 face=kind==CarKind::Hatchback?Vec3(.087f,.045f,.024f):
                    ev?Vec3(.008f,.041f,.068f):Vec3(.014f,.018f,.027f);
    const Vec3 edge=style.light;
    if(style.digital()) {
        const float span=style.layout==Cluster::Tablet?.179f:.225f;
        pad(c,cluster-Z*.022f,{span,.081f,.038f},.019f,shadow);
        pad(trim,cluster-Z*.058f,{span-.008f,.073f,.005f},.005f,graphite);
        addBox(bright,cluster-Z*.064f,{span-.014f,.067f,.001f},flat,Vec3(.006f,.013f,.024f));
        for(int i=0;i<2;i++) {
            const bool wide=style.layout==Cluster::Wide;
            Vec3 center=cluster+Vec3(i?.077f:-.077f,wide?-.052f:.006f,-.069f);
            m.dial[i]=center+offset;
            addBox(bright,center+Z*.003f,{.066f,.004f,.001f},flat,edge*.11f);
            for(int k=0;k<=12;++k)
                addBox(bright,center+Vec3((k-6)*.011f,.017f,0),{.001f,k%3?.003f:.007f,.0006f},flat,k>9&&i?red:edge);
        }
        if(style.layout!=Cluster::Wide) for(float sign:{-1.f,1.f}) {
            Vec3 p=cluster+Vec3(sign*.087f,-.035f,-.067f);
            addBox(bright,p,{.044f,.0015f,.001f},Quat::rotZ(sign*.14f),edge);
        }
    } else if(round) {
        pad(c,cluster+Z*.038f,{.190f,.074f,.064f},.045f,rubber);
    } else {
        pad(c,cluster,{.215f,.110f,.076f},van?.021f:ev?.033f:.067f,shadow);
    }
    // Padded instrument visor with a rolled lip. Its leading edge curves
    // down into the fascia at the sides of the gauge binnacle.
    if(!classic && !style.digital()) {
        auto visor=[&](float t,float u) {
            float x=t*2-1, arch=style.angular()?std::min(1.f,2.8f*(1-std::fabs(x))):1-sq(x*x);
            float y=.049f+arch*decor.brow*.001f-.044f*u;
            return cluster+Vec3(.223f*x,y,-.108f+.040f*sq(x)+.284f*u);
        };
        patch(c,44,8,Y,racing?rubber:graphite,visor);
        patch(c,44,4,Z*-1,racing?rubber:graphite,[&](float t,float v){
            return visor(t,0)-Y*(.017f*v)-Z*(.004f*std::sin(PI*v));
        });
        patch(c,44,3,Y*-1,shadow,[&](float t,float u){
            return visor(t,.6f*u)-Y*.017f;
        });
        if(!van) for(int i=0;i<51;++i) {
            Vec3 p=visor((i+.14f)/51,0)-Vec3(0,.007f,.004f);
            Vec3 q=visor((i+.80f)/51,0)-Vec3(0,.007f,.004f);
            addCyl(c,p,q,.0008f,racing||muscle?edge:aluminium,5);
        }
    }
    for (int i=0;i<2 && !style.digital();++i) {
        float sign=i?1.f:-1.f;
        float radius=i?style.tachRadius:style.speedRadius;
        const bool primary=racing && (i==(style.speedRadius>style.tachRadius?0:1));
        float shift=style.layout==Cluster::Five?.081f:radius+.009f;
        if(racing) shift=primary?.027f:style.speedRadius+style.tachRadius-.017f;
        Vec3 origin=cluster+Vec3(sign*shift,primary?.011f:.006f,-.078f);
        size_t cStart=c.verts.size(),tStart=trim.verts.size(),bStart=bright.verts.size();
        m.dial[i]=origin-Z*.009f+offset;
        if(round || primary) {
            addCyl(c,origin+Z*.002f,origin+Z*.135f,.096f,rubber,56);
            sweepArc(origin-Z*.005f,Z,X,Y,.092f,0,TWO_PI,64,.009f,.005f,classic?polished:graphite,trim);
        }
        const Vec3 dialFace=primary && (kind==CarKind::Sports||kind==CarKind::Fiamma)?
            Vec3(.77f,.34f,.014f):classic?Vec3(.023f,.018f,.014f):face;
        disc(c,origin,Z*-1,.085f,dialFace,48);
        if(!ev) sweepArc(origin,Z,X,Y,.085f,0,TWO_PI,48,.005f,.004f,van?graphite:silver,trim);
        const int marks=i && scale.rpm==5000?5:8;
        for (int n=0;n<=40;++n) {
            const float angle=(-.766f+1.532f*n/40.f)*PI;
            Vec3 ray(std::sin(angle),std::cos(angle),0);
            bool major=n%(40/marks)==0;
            addBox(bright,origin+ray*(major?.067f:.071f)-Z*.003f,
                   {.0014f,major?.008f:.0031f,.001f},Quat::rotZ(-angle),i&&n>=40*redline?red:ev?cyan:van?amber:pearl);
        }
        // Numerals follow the same angular sweep as the live needles.
        // Draw each lit segment as one thin quad in the dial plane.
        static const int mask[]={63,6,91,79,102,109,125,7,127,111};
        static const int sx[]={0,1,1,0,-1,-1,0};
        static const int sy[]={2,1,-1,-2,-1,1,0};
        for(int mark=0;mark<=marks;++mark) {
            float angle=(-.766f+1.532f*mark/marks)*PI;
            Vec3 center=origin+(X*std::sin(angle)+Y*std::cos(angle))*.052f-Z*.003f;
            int number=mark*(i?scale.rpm/1000:scale.speed)/marks;
            int count=number>=100?3:number>=10?2:1;
            Vec3 colour=i && mark>=marks*redline ? red : van?pearl:Vec3(.57f,.74f,.85f);
            for(int j=0;j<count;j++,number/=10) {
                Vec3 digit=center+X*((.5f*(count-1)-j)*.0079f);
                for(int k=0;k<7;k++) if(mask[number%10]&(1<<k)) {
                    Vec3 p=digit+Vec3(sx[k]*.0026f,sy[k]*.0026f,0);
                    Vec3 span=sx[k]?Vec3(.00059f,.00248f,0):Vec3(.00265f,.00059f,0);
                    patch(bright,1,1,Z*-1,colour,[&](float u,float v) {
                        return p+Vec3((2*u-1)*span.x,(2*v-1)*span.y,0);
                    });
                }
            }
        }
        Vec3 ring=i && (rally||muscle) ? red : edge;
        sweepArc(origin-Z*.002f,Z,Y,X,.078f,-.766f*PI,.766f*PI,48,.001f,.001f,ring,bright);
        disc(trim,origin-Z*.012f,Z*-1,.0095f,polished,24);
        disc(c,origin-Z*.013f,Z*-1,.0075f,graphite,24);
        disc(bright,origin-Z*.014f,Z*-1,.0035f,edge);
        auto resize=[&](Mesh& part,size_t start) {
            for(size_t n=start;n<part.verts.size();++n) {
                Vec3& v=part.verts[n].pos;
                v.x=origin.x+(v.x-origin.x)*radius/.085f;
                v.y=origin.y+(v.y-origin.y)*radius/.085f;
            }
        };
        resize(c,cStart);resize(trim,tStart);resize(bright,bStart);
    }
    addBox(m.needle,{0,.028f,0},{.0022f,.041f,.0017f},flat,red);
    // Put the live display at the edge of the driver's reach, including
    // the offset seating of the bus. All text is part of the actual cab.
    Vec3 screenP(cab.hip.x+decor.lcdX*.001f,h+decor.lcdY*.001f,
                 instrumentsOnly?.410f:.439f);
    const bool integrated=style.layout==Cluster::Wide;
    if(integrated) screenP=cluster+Vec3(0,.015f,-.044f);
    const auto cs=c.verts.size(),ts=trim.verts.size(),bs=bright.verts.size();
    m.readout=screenP+offset-Z*.034f;
    readoutPanel(m,kind,screenP);
    auto scaleDisplay=[&](Mesh& mesh,size_t start) {
        for(size_t i=start;i<mesh.verts.size();++i) {
            auto& p=mesh.verts[i].pos;
            p.x=screenP.x+(p.x-screenP.x)*style.display;
            p.y=screenP.y+(p.y-screenP.y)*style.display;
        }
    };
    scaleDisplay(c,cs);scaleDisplay(trim,ts);scaleDisplay(bright,bs);
    fascia(cluster,screenP,instrumentsOnly);
    if (instrumentsOnly) return;
    const bool work=style.layout==Cluster::Work;
    const bool luxury=kind==CarKind::Regent || kind==CarKind::Sedan || kind==CarKind::Monarque;
    if(!style.digital()) {
        const float x=work?screenP.x:.018f;
        const float w=work?.182f:classic?.117f:luxury?.155f:.135f;
        size_t bank=c.verts.size();
        pad(c,{x,h+.189f,.452f},{w,.134f,.050f},classic?.009f:.026f,classic?decor.inlay:graphite);
        cover(c,bank,classic?decor.band:decor.dash);
        const int knobs=work?1:classic?0:luxury || style.angular()?2:3;
        for(int i=0;i<knobs;++i) {
            const float r=work?.036f:luxury?.022f:.026f;
            Vec3 knob(x+(i-(knobs-1)*.5f)*(luxury?.204f:style.angular()?.142f:.084f),
                      h+(style.angular()?.174f:.214f),.374f);
            addCyl(c,knob,knob+Z*.031f,r,rubber,28);
            disc(c,knob,-Z,r,graphite);
            sweepArc(knob,Z,X,Y,r,0,TWO_PI,24,.003f,.002f,aluminium,trim);
            sweepArc(knob-Z*.003f,Z,Y,X,r*.81f,-2.2f,2.2f,24,.0008f,.0013f,i?amber:cyan,bright);
            if(work) for(float side:{-1.f,1.f})
                for(int j=0;j<3;++j){
                    Vec3 key=knob+Vec3(side*(.066f+j*.040f),0,.012f);
                    pad(c,key,{.017f,.029f,.018f},.005f,shadow);
                    addBox(bright,key-Z*.019f,{.009f,.002f,.001f},flat,j?edge:red);
                }
        }
        if(classic) {
            for(int i=0;i<3;++i){
                Vec3 slot(x,h+.145f+i*.033f,.397f);
                addBox(c,slot,{.084f,.006f,.007f},flat,shadow);
                pad(trim,slot+Vec3((i-1)*.042f,0,-.013f),{.012f,.010f,.009f},.004f,polished);
            }
        } else if(!style.angular()){
            int count=work?4:luxury?3:2;
            for (int i=-count;i<=count;i++) {
                Vec3 key(x+i*(w/(count+1)),h+.147f,.393f);
                pad(c,key,{.016f,.012f,.011f},.002f,rubber);
                addBox(bright,key-Z*.012f,{.006f,.002f,.001f},flat,i?pearl:red);
            }
        }
    }
    const size_t tunnel=c.verts.size();
    pad(c,{0,h-.056f,.011f},{luxury?.148f:work?.082f:.109f,style.angular()?.178f:.140f,.467f},.036f,
        luxury || classic || style.angular()?decor.inlay:graphite);
    cover(c,tunnel,decor.band);
    pad(c,{0,h+.087f,-.188f},{.093f,.038f,.172f},.031f,leather);
    for(float sign : {-1.f,1.f}) {
        addCyl(trim,{sign*.087f,h+.085f,.02f},{sign*.087f,h+.085f,.39f},.005f,aluminium);
        Vec3 cup(sign*.045f,h+.086f,.054f);
        disc(c,cup,Y,.036f,shadow);
        sweepArc(cup,Y,X,Z,.038f,0,TWO_PI,20,.003f,.003f,aluminium,trim);
    }
    Vec3 stick(0,h+(style.angular()?.125f:.082f),.208f);
    pad(c,stick,{.063f,.022f,.077f},.017f,rubber);
    if(luxury) {
        addCyl(trim,stick,stick+Y*.050f,.038f,polished,32);
        disc(c,stick+Y*.051f,Y,.035f,shadow,32);
        sweepArc(stick+Y*.052f,Y,X,Z,.030f,0,TWO_PI,32,.001f,.001f,edge,bright);
    } else if(style.angular()||style.digital()) {
        for(int j=-1;j<=1;++j)
            pad(trim,stick+Vec3(j*.037f,.026f,.008f),{.014f,.006f,.027f},.005f,j?graphite:edge);
    } else {
        addCyl(trim,stick,stick+Vec3(0,.115f,-.035f),.012f,aluminium);
        pad(c,stick+Vec3(0,.111f,-.035f),{.032f,.032f,.041f},.030f,leather);
    }
    for(;c0<c.verts.size();++c0) c.verts[c0].pos+=offset;
    for(;t0<trim.verts.size();++t0) trim.verts[t0].pos+=offset;
    for(;b0<bright.verts.size();++b0) bright.verts[b0].pos+=offset;
    // Interior mirror below the screen header.
    // The pickup's cab sits ahead of the sedan roof stations. Follow
    // the actual upper glass edge so its mirror is above the tablet.
    Vec3 mount(0,roof-.036f,header);
    if(kind==CarKind::Vector) {
        mount=Vec3(0,g+s.bodyHeight-.08f,cab.hip.z+.24f);
        for(const auto& v:m.glass[GlassWindscreen].verts)
            if(std::fabs(v.pos.x)<.35f && v.pos.y>mount.y) mount={0,v.pos.y,v.pos.z};
    }
    Vec3 mirror=mount-Vec3(0,.084f,.026f);
    addCyl(c,mirror,mount,.011f,rubber);
    pad(c,mirror,{.132f,.042f,.016f},.014f,shadow);
    pad(trim,mirror-Z*.017f,{.121f,.034f,.004f},.003f,Vec3(.31f,.42f,.50f));
}
} // namespace cityCar

void CarBody::buildDashGlyph(int code, SimpleMeshData& out) {
    using namespace cityCar;
    out=SimpleMeshData();
    // 5x7 pixel lettering on the instrument LCD. A run is one quad.
    if(code==kRpmBar) {
        patch(out,1,1,Z*-1,Vec3(1),[](float u,float v){return Vec3(u,v-.5f,0);});
        finishMesh(out,0);
        return;
    }
    static constexpr unsigned char rows[kRpmBar][7]={
        {14,17,17,17,17,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
        {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
        {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
        {14,17,17,15,1,1,14},{17,25,25,21,19,19,17},{30,17,17,30,20,18,17},
        {0,6,21,5,21,6,16},{14,17,21,21,17,21,14},
        {14,17,10,10,14,17,17},{31,4,4,4,4,4,4}
    };
    if(code<0 || code>=kDashGlyphs) return;
    for(int y=0;y<7;++y) for(int x=0;x<5;){
        if(!(rows[code][y]&(16>>x))) {++x;continue;}
        int start=x;
        while(x<5 && (rows[code][y]&(16>>x))) ++x;
        patch(out,1,1,Z*-1,Vec3(1),[&](float u,float v) {
            return Vec3((start-2.5f+u*(x-start))*.006f,(2.5f-y+v)*.008f,0);
        });
    }
    finishMesh(out,0);
}

CarBody::CityDoor CarBody::cityDoor(CarKind kind, const ChassisSpec& spec, bool left) {
    CityModel none;
    const cityCar::Design d(none,spec,kind,false);
    const float side = left ? -1.f : 1.f;
    CityDoor r;
    // The same lines bodySide() cuts the door, its handle and the sill from. An
    // imported body is fitted over them, so there they are close, not exact.
    r.grip = d.side(side,d.doorStart+.152f,.890f)+Vec3(side*.019f,0,0);
    r.pull = Vec3(side*(d.W-.203f),.5f*(d.belt+d.low)+.102f,.5f*(d.doorEnd+d.doorStart)+.114f);
    r.sill = Vec3(side*(d.W-.055f),d.low+(d.sport?.113f:.056f),0);
    r.hingeZ = d.doorEnd;
    r.rearZ = d.doorStart;
    r.floorY = d.cab.hip.y-.226f;
    r.roofY = d.roof-.079f;
    r.roofX = d.W*d.d.roofWidth;
    return r;
}

void CarBody::buildCityModel(CarKind kind, const ChassisSpec& spec, const Vec3& paint,
                             bool detailed, CityModel& out, const std::string& assetRoot) {
    out = CityModel();
    cityCar::Design d(out,spec,kind,detailed);
    bool imported=d.fleet(assetRoot) || d.coupe(assetRoot);
    if (!imported) {
        d.outside();
        d.cabin();
    }

    // Reserve untinted white for enamel during construction. Mark the finish
    // before substituting the user's colour so even a black repaint keeps
    // its highlights and the hardware keeps its own colour in traffic.
    auto finishPaint = [&](SimpleMeshData& mesh, bool bands=false) {
        for (auto& v : mesh.verts) {
            if(v.uv[0]<=-16.f) continue; // upholstered door liner
            bool lacquer = v.col.x==1 && v.col.y==1 && v.col.z==1;
            auto isColor=[&](Vec3 c){return v.col.x==c.x && v.col.y==c.y && v.col.z==c.z;};
            v.uv[0] = lacquer ? (bands ? -13.f : -1.f) : isColor(cityCar::carbon) ? -4.f :
                      isColor(cityCar::smokedLens) ? -5.f : isColor(cityCar::polished) ? -6.f :
                      isColor(Vec3(.29f,.008f,.019f)) || isColor(Vec3(.384f,.009f,.002f)) ? -11.f :
                        isColor(Vec3(.39f,.52f,.63f)) ? -12.f :
                        isColor(cityCar::roofGlass) ? -14.f : isColor(cityCar::ventBlack) ? -15.f : -2.f;
            if (lacquer) { v.col=paint; v.uv[1]=v.pos.y + spec.cgHeight; }
        }
    };
    bool bands = kind==CarKind::Muscle && imported;
    if(detailed) {
        cityCar::finishCabin(out.cabin,kind,false,&out.live);
        cityCar::finishCabin(out.steering,kind,true,&out.live);
        cityCar::finishCabin(out.lever,kind,false,&out.live);
    }
    finishPaint(out.shell,bands);
    for (int i=0; i<PanelCount; ++i)
        finishPaint(out.panel[i],bands && (i==PanelHood || i==PanelTrunk));
    for (int i=0;i<LampCount;++i) for (auto& v:out.lamp[i].verts) {
        v.uv[0]=-7.f;
        // Dark blue projector glass transmits less than a running light.
        v.uv[1]=i<2 && v.col.x<.32f ? .38f : 1.f;
    }
    for (int i=0;i<GlassCount;++i)
        for (auto& v:out.glass[i].verts)
            v.uv[0]=i==GlassWindscreen ? -1.f : i==GlassRear ? -2.f : 0.f;
    for (auto& v:out.fixedGlass.verts) v.uv[0]=0;
    for (int i=0;i<GlassCount;++i) { out.clear[i]=std::move(out.glass[i]); out.glass[i]=SimpleMeshData(); }
    for (SimpleMeshData* p : {&out.shell,&out.cabin,&out.steering,&out.lever,&out.metal,&out.glow,&out.needle,&out.fixedGlass}) finishMesh(*p,0);
    for (SimpleMeshData& p : out.panel) finishMesh(p,0);
    for (SimpleMeshData& p : out.clear) finishMesh(p,0);
    for (SimpleMeshData& p : out.lamp) finishMesh(p,0);
}

namespace cityCar {
struct WheelStyle { int spokes; float radius, blade, twist; bool split; Vec3 alloy; };
WheelStyle wheelStyle(CarKind kind) {
    static const WheelStyle styles[] = {
        { 8,.611f,.023f, .000f,false,aluminium },    // pressed-steel compact
        { 5,.751f,.014f, .120f,true, silver },
        { 5,.778f,.018f, .101f,true, Vec3(.323f,.356f,.414f) },
        { 5,.736f,.037f, .000f,false,Vec3(.26f,.27f,.28f) },
        {12,.698f,.013f,.016f,false,Vec3(.87f,.57f,.18f) },
        { 8,.585f,.029f,.000f,false,aluminium },
        { 5,.769f,.059f,.293f,false,silver },
        {10,.728f,.011f,.042f,true, aluminium },
        { 5,.754f,.018f,.167f,true, Vec3(.47f,.51f,.54f) },
        { 6,.573f,.041f, .000f,false,Vec3(.52f,.493f,.42f) },
        { 6,.589f,.036f, .000f,false,aluminium },
        {10,.606f,.028f, .000f,false,silver }
    };
    static_assert(sizeof(styles)/sizeof(styles[0])==kOriginalCars);
    if(const auto* v=fleetVariant(kind)) {
        Vec3 metal=v->rim>.755f ? Vec3(.185f,.21f,.249f) :
                   v->rim<.70f ? silver : Vec3(.412f,.44f,.48f);
        return {v->spokes,v->rim,v->blade,v->twist,v->split,metal};
    }
    return styles[unsigned(kind)<kOriginalCars?int(kind):0];
}
} // namespace cityCar

void CarBody::buildCityCaliper(float r, float width, CarKind kind, SimpleMeshData& m) {
    using namespace cityCar;
    m = SimpleMeshData();
    float lip=wheelStyle(kind).radius*r;
    kind=vehicleFamily(kind);
    bool race=kind==CarKind::Sports || kind==CarKind::HotHatch || kind==CarKind::Muscle || kind==CarKind::Wagon;
    Vec3 enamel=race ? Vec3(.92f,.055f,.016f) : kind==CarKind::EV ? cyan : graphite;
    for(float sign:{-1.f,1.f}) {
        Vec3 axis=X*sign;
        Vec3 hub=axis*(.323f*width);
        auto arc=[&](float u,float v,float depth) {
            float t=lerpf(-.485f,.751f,u);
            float taper=.066f*std::pow(std::fabs(2*u-1),8.f);
            float radius=lip*lerpf(.496f+taper,.859f-taper,v);
            return hub+(Y*std::sin(t)-Z*std::cos(t))*radius+axis*depth;
        };
        patch(m,18,4,axis,enamel,[&](float u,float v){
            return arc(u,v,.002f+.008f*std::sin(PI*v));
        });
        for (float edge:{0.f,1.f}) patch(m,18,1,Z*(1-2*edge),enamel,[&](float u,float v){
            return arc(u,edge,.002f-v*.063f);
        });
        for (float edge:{0.f,1.f}) patch(m,2,1,Y*(2*edge-1),enamel,[&](float u,float v){
            return arc(edge,u,.002f-v*.063f);
        });
        for (float t:{.15f,.85f}) disc(m,arc(t,.50f,.011f),axis,.006f,graphite,8);
        patch(m,9,1,axis,silver,[&](float u,float v){
            return arc(.32f+u*.36f,.44f+.066f*v,.012f);
        });
    }
    for(auto& v:m.verts) v.uv[0]=-2;
    finishMesh(m,0);
}

void CarBody::buildCityWheel(float r, float width, bool detailed, SimpleMeshData& m, CarKind kind) {
    using namespace cityCar;
    m = SimpleMeshData();
    auto style=wheelStyle(kind);
    const int n = detailed?72:24;
    const float lip=style.radius*r;
    const bool steel=kind==CarKind::Hatchback || kind==CarKind::Van || kind==CarKind::SUV || commercialCab(kind);
    const bool utility=kind==CarKind::SUV || kind==CarKind::Rally;
    // Revolve the tyre section, closing the UV seam with a duplicate ring.
    // The driving radius is the tread, independent of rim size.
    struct Ring { float axial, radius; };
    const Ring section[]={{.34f,style.radius-.02f},{.474f,style.radius+.012f},
                          {.50f,.846f},{.464f,.947f},{.382f,.991f},{.31f,1.f},{0,1.f}};
    for (float side : {-1.f,1.f}) {
        int steps=detailed?6:4;
        for(int j=0;j<=steps;++j) {
            Ring ring=section[!detailed && j>=3 ? j==3?5:6 : j];
            for(int i=0;i<=n;++i) {
                float t=TWO_PI*float(i)/n;
                Vec3 ray=Y*std::cos(t)+Z*std::sin(t);
                SimpleVertex v{};
                v.pos=X*(side*ring.axial*width)+ray*(ring.radius*r);
                float rimFade=smooth((ring.radius-style.radius)/.13f);
                v.col=Vec3(.037f,.040f,.044f)*(.61f+.39f*rimFade);
                v.uv[0]=t*r; v.uv[1]=side*(ring.axial*width+(1-ring.radius)*r);
                m.verts.push_back(v);
                if (!i || !j) continue;
                uint32_t d=uint32_t(m.verts.size())-1,a=d-n-2;
                Vec3 out=X*side+ray;
                emitTri(m,a,a+1,d,out);
                emitTri(m,a,d,d-1,out);
            }
        }
        if (detailed) {
            for(float x : {.105f,.274f})
                sweepArc(X*(side*width*x),X,Y,Z,r-.0015f,0,TWO_PI,n,.003f,.0015f,shadow,m);
            for(float q:{.833f,.862f})
                sweepArc(X*(side*.498f*width),X,Y,Z,q*r,0,TWO_PI,n,.0016f,.0011f,rubber,m);
            // Stagger the shoulder blocks on opposite sides of the tyre.
            // Keep the loaded tread at exactly the physics radius.
            if (utility) for(int j=0;j<44;++j) {
                float t=(j+(side>0?.5f:0.f))*TWO_PI/44;
                const size_t start=m.verts.size();
                patch(m,3,2,Y*std::cos(t)+Z*std::sin(t),rubber,[&](float u,float v) {
                    float a=t+.109f*u+.035f*v;
                    float radius=r*(.998f-.039f*v*v);
                    return X*(side*width*(.298f+.168f*v))+(Y*std::cos(a)+Z*std::sin(a))*radius;
                });
                // Continue the tyre's cylindrical mapping across the raised blocks.
                // The default X projection would give the inner side negative material IDs.
                for(size_t k=start;k<m.verts.size();++k) {
                    auto& v=m.verts[k];
                    float a=std::atan2(v.pos.z,v.pos.y);
                    if(a<t-PI) a+=TWO_PI;
                    v.uv[0]=a*r;
                    v.uv[1]=v.pos.x+side*(r-std::hypot(v.pos.y,v.pos.z));
                }
            }
        }
    }
    size_t first=m.verts.size();
    auto finish=[&](float material) {
        while(first<m.verts.size()) m.verts[first++].uv[0]=material;
    };
    for (float side : {-1.f,1.f}) {
        Vec3 a=X*side, hub=a*(width*.433f);
        disc(m,a*(width*.22f),a,lip*1.05f,shadow,n);
        finish(-2.f);
        Vec3 rotor=a*(width*.249f);
        disc(m,rotor,a,lip*.792f,Vec3(.52f,.496f,.459f),n);
        finish(-9.f);
        if (detailed) {
            disc(m,rotor+a*.002f,a,lip*.423f,graphite,n);
            for(float t:{.464f,.557f,.701f,.752f}) {
                patch(m,n,1,a,Vec3(.263f,.264f,.267f),[&](float u,float v){
                    float angle=TWO_PI*u;
                    return rotor+a*.0009f+(Y*std::sin(angle)+Z*std::cos(angle))*(lip*t+.0016f*v);
                });
            }
            if(!steel) for(int j=0;j<20;++j) for(int k=0;k<3;++k) {
                float angle=TWO_PI*j/20+k*.052f;
                Vec3 p=rotor+(Y*std::sin(angle)+Z*std::cos(angle))*(lip*(.504f+k*.079f));
                disc(m,p+a*.0017f,a,.0031f,ink,6);
            }
        }
        finish(-9.f);
        // A continuous inner barrel is visible between the spokes.
        if (detailed) for(int i=0;i<n;++i) {
            float t=TWO_PI*(i+.5f)/n;
            patch(m,1,1,(Y*std::cos(t)+Z*std::sin(t))*-1,graphite,[&](float u,float v) {
                float th=TWO_PI*(i+u)/n;
                return hub+(Y*std::cos(th)+Z*std::sin(th))*(lip-.008f)-a*(width*.216f*v);
            });
        }
        finish(-3.f);
        sweepArc(hub,X,Y,Z,lip,0,TWO_PI,n,.012f,.009f,aluminium,m);
        if(detailed)
            sweepArc(hub+a*.009f,X,Y,Z,lip-.009f,0,TWO_PI,n,.002f,.0026f,silver,m);
        finish(-8.f);
        disc(m,hub+a*.011f,a,lip*.289f,style.alloy,n);
        disc(m,hub+a*.014f,a,lip*.122f,shadow,n);
        int forks=style.split?2:1;
        for (int i=0;i<style.spokes;++i) for (int j=0;j<forks;++j) {
            float angle=TWO_PI*i/style.spokes;
            float offset=style.split ? (j?1.f:-1.f) : 0.f;
            auto blade=[&](float u,float v) {
                float t=angle+side*(style.twist*v+offset*(.075f+.104f*v));
                Vec3 ray=Y*std::cos(t)+Z*std::sin(t);
                float breadth=style.blade*lerpf(.64f,1.f,v);
                float relief=steel?.009f:.022f;
                float face=std::sin(PI*u);
                return hub+ray*(lip*(.195f+.811f*v))+cross(a,ray)*((2*u-1)*breadth)
                     +a*(.006f+.007f*face-.003f*v-relief*std::sin(PI*v));
            };
            patch(m,detailed?5:2,detailed?6:2,a,style.alloy,blade);
            finish(-3.f);
            if (detailed && !steel) {
                // Narrow machined bevel along the cast spoke.
                patch(m,2,6,a,silver,[&](float u,float v){
                    return blade(.056f+.145f*u,.135f+.839f*v)+a*.0011f;
                });
                finish(-8.f);
            }
            if (detailed) for(float edge : {0.f,1.f}) {
                Vec3 outward=cross(a,Y*std::cos(angle)+Z*std::sin(angle))*(edge*2-1);
                patch(m,1,6,outward,graphite,[&](float u,float v){return blade(edge,v)-a*(.014f*u);});
            }
        }
        finish(-3.f);
        if (steel) {
            // Dished pressed centre with a ring of recessed ventilation holes.
            patch(m,n,4,a,style.alloy,[&](float u,float v) {
                return hub+a*(.012f+.009f*std::sin(PI*v))+
                    (Y*std::cos(u*TWO_PI)+Z*std::sin(u*TWO_PI))*(lip*(.27f+.624f*v));
            });
            int holes=utility?6:12;
            for(int j=0;j<holes;j++) {
                float t=TWO_PI*j/holes;
                Vec3 p=hub+a*.022f+(Y*std::cos(t)+Z*std::sin(t))*(lip*.67f);
                disc(m,p,a,lip*(utility?.146f:.098f),ink,detailed?18:8);
            }
            finish(-3.f);
        }
        if (detailed) {
            int bolts=commercialCab(kind)?8:kind==CarKind::Hatchback?4:kind==CarKind::Van?6:5;
            for(int j=0;j<bolts;++j) {
                float t=TWO_PI*j/bolts;
                Vec3 p=hub+(Y*std::cos(t)+Z*std::sin(t))*(lip*.206f);
                disc(m,p+a*.014f,a,.011f,ink,12);
                addCyl(m,p+a*.014f,p+a*.021f,.0078f,aluminium,6);
            }
            sweepArc(hub+a*.015f,X,Y,Z,lip*.119f,0,TWO_PI,32,.002f,.002f,silver,m);
            disc(m,hub+a*.016f,a,lip*.088f,graphite,24);
            // A short valve at the inner edge of the rim.
            Vec3 valve=hub+(Y*.897f+Z*.442f)*(lip-.017f);
            addCyl(m,valve,valve+a*.014f,.0045f,rubber,8);
            finish(-8.f);
        }
    }
    finishMesh(m,0);
}
