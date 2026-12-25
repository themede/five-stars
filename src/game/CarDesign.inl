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

struct Design {
    CarBody::CityModel& m;
    const ChassisSpec& s;
    bool close, sport, van, hatch, ev, rally;
    Vec3 paint, leather, accent;
    float L,W,H,g,low,belt,front,back,screen,header,deck,roofBack,roof,rim,doorStart,doorEnd;
    VehicleCabinLocal cab;
    Design(CarBody::CityModel& model, const ChassisSpec& spec, CarKind kind, Vec3 color, bool detail)
        : m(model), s(spec), close(detail), sport(kind==CarKind::Sports), van(kind==CarKind::Van),
          hatch(kind==CarKind::Hatchback || kind==CarKind::HotHatch), ev(kind==CarKind::EV),
          rally(kind==CarKind::Rally), paint(color) {
        leather = sport ? Vec3(.37f,.105f,.067f) : ev ? Vec3(.57f,.52f,.43f) :
                  rally ? Vec3(.115f,.165f,.21f) : Vec3(.28f,.185f,.135f);
        accent = sport || kind==CarKind::HotHatch ? Vec3(.93f,.28f,.072f) : ev ? cyan : Vec3(.68f,.49f,.28f);
        L = s.bodyLength; W = .5f*s.bodyWidth; H = s.bodyHeight; g = -s.cgHeight;
        low = g+s.groundClearance;
        belt = g+(van ? 1.022f : sport ? .793f : .906f);
        front = .503f*L; back = -.457f*L;
        screen = L*(van ? .265f : sport ? .252f : .225f);
        header = L*(van ? .184f : sport ? .101f : .078f);
        deck = L*(van ? -.444f : hatch || rally ? -.419f : sport ? -.173f : -.378f);
        roofBack = L*(van ? -.43f : hatch || rally ? -.34f : sport ? -.13f : -.228f);
        // Clearance for the seated eye line on the open roadster.
        roof = g+H+(sport?.139f:0); rim = s.tyre.radius+.055f;
        doorStart = -.123f*L; doorEnd = .19f*L;
        cab = vehicleCabinLocal(s.cgHeight,s.groundClearance,s.bodyWidth);
    }
    float axle(bool f) const { return (f ? 1-s.frontWeight : -s.frontWeight)*s.wheelbase; }
    float width(float z) const {
        float taper = std::max(0.f,(std::fabs(z/L-.02f)-.34f)/.15f);
        return W*(.987f-.105f*taper*taper);
    }
    float shoulder(float z) const {
        float slope = saturate((z-screen)/(front-screen));
        float hump = 0;
        for (bool f : {false,true}) {
            float t = (z-axle(f))/(1.64f*rim);
            hump += .041f*std::exp(-t*t);
        }
        return belt + hump - .067f*(z/L) - (sport?.113f:.104f)*slope*slope;
    }
    float lower(float z) const {
        float y = low;
        for (bool f : {false,true}) {
            float dz = std::fabs(z-axle(f));
            if (dz < rim) y = g+s.tyre.radius+std::sqrt(rim*rim-dz*dz);
        }
        return y;
    }
    Vec3 flank(float side, float z, float v) const {
        float y = lerpf(lower(z),shoulder(z),v);
        float arch = saturate((lower(z)-low)*4);
        float section = -.045f*(1-v)*(1-arch)+.011f*std::sin(PI*v)-.021f*std::pow(v,8.f);
        if (sport) {
            // Pinch the waist between the two wings. The wheel lip stays
            // proud as the door tucks back in towards the sill.
            float middle = saturate((z-axle(false)-rim)*3)*saturate((axle(true)-rim-z)*3);
            section -= middle*.041f*std::sin(PI*v);
            section += .024f*std::exp(-std::pow((v-.82f)*8.f,2.f));
            section -= .018f*(1-v)*(1-v);
        }
        return {side*(width(z)+section),y,z};
    }
    // Bend lights, shut lines and radiators along the same rounded plan
    // as the wings. Limit the return to the actual available overhang.
    void fair(Mesh& part) const {
        for (auto& vertex : part.verts) {
            Vec3& p = vertex.pos;
            bool f = p.z>0;
            float end = f ? front : back;
            float sign = f ? 1.f : -1.f;
            float free = std::max(.01f,sign*(end-axle(f))-rim);
            float z = saturate(1-sign*(end-p.z)/std::max(.31f,free+.10f));
            if (z<=0) continue;
            z = z*z*(3-2*z);
            float u = saturate(std::fabs(p.x)/width(end));
            float h = saturate((p.y-low)/(shoulder(end)-low));
            float corner = u*u*(.34f+.66f*u*u);
            float nose = f ? (sport?.109f:.073f) : .052f;
            float roll = std::pow(saturate((h-.58f)/.42f),2.6f);
            float lip = std::pow(saturate((.34f-h)/.34f),2.f);
            p.z -= sign*z*(std::min(free*.61f,.167f)*corner+nose*roll+.038f*lip);
            if (f) p.y -= z*(sport?.069f:.036f)*h*h*(1-.8f*u*u);
            p.x *= 1-.055f*z*(lip+roll);
        }
        // Recompute shading at the returned corners in their new positions.
        for (SimpleVertex& v : part.verts) v.nrm = Vec3();
        for (size_t i=0;i<part.idx.size();i+=3) {
            SimpleVertex &a=part.verts[part.idx[i]], &b=part.verts[part.idx[i+1]], &c=part.verts[part.idx[i+2]];
            Vec3 n = normalizeSafe(cross(b.pos-a.pos,c.pos-a.pos),Y);
            a.nrm+=n; b.nrm+=n; c.nrm+=n;
        }
    }
    // Both wings and the hinged doors meet the same arch and sill curves.
    void sideSkin(float side, float start, float end, Mesh& dst) const {
        std::vector<float> row = {start,end};
        for (bool f : {false,true}) {
            int n = close ? 26 : 11;
            for (int i=-1;i<=n+1;++i) {
                float z = axle(f)+rim*std::sin(PI*(clampf(float(i)/n,0,1)-.5f));
                if (i>=0 && i<=n) z = lerpf(axle(f)-rim+.0006f,axle(f)+rim-.0006f,(z-axle(f)+rim)/(2*rim));
                else z += i<0 ? -.001f : .001f;
                if (z>start && z<end) row.push_back(z);
            }
        }
        for (int i=1;i<7;++i) row.push_back(lerpf(start,end,i/7.f));
        std::sort(row.begin(),row.end());
        int count = int(row.size())-1;
        patch(dst,count,close?10:5,X*side,paint,[&](float u,float v) {
            return flank(side,row[size_t(std::lround(u*count))],v);
        });
    }
    void cabin();
    void dashboard();
    void outside();
};

void Design::outside() {
    Mesh &shell=m.shell, &trim=m.metal, &interior=m.cabin;
    const float highWidth = W*(van?.89f:.771f), baseWidth = W*.935f;
    const float crest = roof-.037f;
    for (float sign : {-1.f,1.f}) {
        Vec3 side = X*sign;
        Mesh &door=m.panel[sign<0?PanelDoorL:PanelDoorR], &mirror=m.panel[sign<0?PanelMirrorL:PanelMirrorR];
        sideSkin(sign,back,doorStart-.003f,shell);
        sideSkin(sign,doorStart,doorEnd,door);
        sideSkin(sign,doorEnd+.003f,front,shell);
        for (bool f : {false,true}) {
            Vec3 center(sign*width(axle(f)),g+s.tyre.radius,axle(f));
            sweepArc(center,X,Z,Y,rim+.004f,0,PI,close?32:12,sport?.023f:.013f,rally?.029f:.015f,rally?rubber:paint,shell);
            for (float tip : {-1.f,1.f}) {
                Vec3 edge = center+Z*(tip*rim);
                addCyl(shell,edge,Vec3(sign*(width(edge.z)-.050f),low,edge.z+tip*.014f),.016f,rally?rubber:paint,8);
            }
            // Dark lined wheel wells, following the actual tyre centres.
            patch(interior,close?21:10,1,Y*-1.f,shadow,[&](float u,float v) {
                return center - side*(v*.31f) + (Z*std::cos(PI*u)+Y*std::sin(PI*u))*rim;
            });
            disc(interior,center-side*.315f,side,rim-.029f,shadow);
        }
        float sillA = axle(false)+rim, sillB = axle(true)-rim;
        pad(shell,{sign*(W-.055f),low+.015f,(sillA+sillB)*.5f},{.034f,.041f,.5f*(sillB-sillA)},.011f,graphite);
        if (sport) {
            pad(shell,{sign*(W-.052f),low+.069f,(sillA+sillB)*.5f},{.048f,.044f,.5f*(sillB-sillA)},.025f,paint);
            // Tapered brake duct feeding the rear wheel arch.
            patch(shell,5,4,side,shadow,[&](float u,float v) {
                float z = lerpf(sillA+.047f,doorStart-.035f,u);
                return flank(sign,z,.169f+(.47f-.25f*u)*v)+side*.006f;
            });
            for (int j=0;j<3;++j) {
                Vec3 p=flank(sign,sillA+.061f,.24f+j*.116f)+side*.010f;
                Vec3 q=flank(sign,doorStart-.045f,.21f+j*.068f)+side*.010f;
                addCyl(shell,p,q,.008f,graphite,6);
            }
        }
        float gripY = std::min(belt-.067f,g+.59f*H);
        Vec3 grip(sign*(W-.004f),gripY,-.020f*L);
        pad(door,grip,{.018f,.025f,.102f},.013f,shadow);
        pad(door,grip+side*.019f,{.011f,.012f,.081f},.009f,ev?paint:aluminium);
        Vec3 mp(sign*(W+.090f),belt+.023f,doorEnd-.071f);
        addCyl(mirror,mp-side*.16f-Y*.046f,mp,.025f,rubber);
        pad(mirror,mp,{.113f,.062f,.067f},.047f,paint);
        pad(mirror,mp-Z*.058f,{.098f,.052f,.014f},.013f,rubber);
        pad(mirror,mp-Z*.073f,{.087f,.044f,.004f},.003f,Vec3(.32f,.42f,.52f));
        if (close) addBox(mirror,mp+Z*.065f,{.065f,.004f,.004f},flat,amber);
        // Door caps, inner cards, recessed pulls, speaker housings.
        patch(door,12,1,Y,paint,[&](float u,float v) {
            float z = lerpf(doorStart,doorEnd,u);
            return lerp(flank(sign,z,1),Vec3(sign*(W-.119f),belt-.013f,z),v);
        });
        Vec3 card(sign*(W-.124f),.5f*(belt+low),.5f*(doorEnd+doorStart));
        pad(door,card,{.024f,.5f*(belt-low)-.012f,.5f*(doorEnd-doorStart)},.022f,graphite);
        if (close) {
            pad(door,card-side*.044f,{.024f,.152f,.37f},.022f,leather);
            pad(door,card-side*.091f,{.056f,.032f,.243f},.019f,rubber);
            pad(door,card-side*.079f+Y*.102f+Z*.114f,{.011f,.015f,.075f},.008f,aluminium);
            Vec3 speaker=card-side*.05f-Y*.13f+Z*.394f;
            disc(door,speaker,side*-1,.077f,shadow);
            sweepArc(speaker,X,Y,Z,.080f,0,TWO_PI,20,.004f,.004f,aluminium,door);
        }
        // A and C pillars, with a dark inner seal.
        Vec3 top(sign*highWidth,crest,header), bottom(sign*baseWidth,belt,screen);
        addCyl(shell,bottom,top,.047f,paint,12);
        addCyl(interior,bottom-side*.021f,top-side*.021f,.038f,rubber,10);
        Vec3 rear(sign*highWidth,crest,roofBack), aft(sign*baseWidth,shoulder(deck),deck);
        if (!sport) {
            addCyl(shell,top,rear,.042f,paint);
            patch(shell,5,5,side,paint,[&](float u,float v) {
                Vec3 a = lerp(aft,rear,v);
                return a + Z*(u*(van?.13f:.19f)) + side*(.027f*std::sin(PI*v));
            });
            addCyl(interior,aft,rear,.042f,graphite);
            Vec3 b(sign*baseWidth,shoulder(doorStart)-.018f,doorStart-.029f);
            addCyl(shell,b,Vec3(sign*highWidth,crest,b.z),.043f,shadow,8);
            addCyl(trim,b,Vec3(sign*baseWidth,belt,screen),.011f,aluminium,6);
            addCyl(shell,b,aft,.026f,paint);
            if (van) {
                patch(shell,2,2,side,paint,[&](float u,float v) {
                    return lerp(lerp(b,aft,u),lerp(Vec3(sign*highWidth,crest,b.z),rear,u),v);
                });
            }
        } else {
            Vec3 roll(sign*.36f,shoulder(deck)-.025f,deck-.024f);
            sweepArc(roll,Z,X,Y,.177f,0,PI,18,.033f,.033f,aluminium,trim);
            pad(shell,roll-Z*.121f,{.209f,.079f,.212f},.072f,paint);
        }
        if (!sport) {
            // One pane in the door, one behind it unless that side is panelled.
            const float post = doorStart-.029f, lean = .020f;
            auto pane = [&](Mesh& dst, float z0, float z1, float top0, float top1) {
                patch(dst,4,4,side,Vec3(1,1,1),[&](float u,float v) {
                    return Vec3(sign*(lerpf(baseWidth,highWidth,v)+lean*std::sin(PI*v)),
                                lerpf(belt-.010f,crest,v),lerpf(lerpf(z0,z1,u),lerpf(top0,top1,u),v));
                });
            };
            pane(m.clear[sign<0 ? GlassSideL : GlassSideR],post,screen,post,header);
            if (!van) pane(m.clear[GlassRear],deck,post,roofBack,post);
        }
        Mesh& sideGlass=m.glass[sign<0 ? GlassSideL : GlassSideR];
        addCyl(sideGlass,{sign*baseWidth,belt+.003f,doorStart},{sign*baseWidth,belt+.003f,doorEnd},.009f,Vec3(.15f,.25f,.30f),6);
    }
    if (!sport) {
        patch(shell,close?18:8,close?14:5,Y,paint,[&](float u,float v){
            float x=2*u-1;
            return Vec3(x*highWidth,crest+.037f*(1-x*x)*(.63f+.37f*std::sin(PI*v)),lerpf(roofBack,header,v));
        });
        pad(interior,{0,crest-.022f,(roofBack+header)*.5f},{highWidth,.017f,(header-roofBack)*.5f},.014f,graphite);
    }
    addCyl(shell,{-highWidth,crest,header},{highWidth,crest,header},sport?.022f:.035f,sport?graphite:paint);
    // Clear centre with an enamel border, sealing strip and slim reflections
    // on each edge. All glass-specific geometry disappears on impact.
    for (bool f : {false,true}) {
        Mesh& pane = m.glass[f?GlassWindscreen:GlassRear];
        float z = f?screen:deck, top = f?header:roofBack;
        float y = f?belt:shoulder(deck), to = !f && sport ? y+.121f : crest;
        if (!f) addCyl(shell,{-highWidth,to,top},{highWidth,to,top},.027f,paint);
        patch(m.clear[f?GlassWindscreen:GlassRear],10,5,Y+Z*(f?1.f:-1.f),Vec3(1,1,1),[&](float u,float v) {
            const float x=2*u-1, w=lerpf(baseWidth,highWidth,v)-.030f;
            return Vec3(x*w,lerpf(y,to,v),lerpf(z,top,v)+(f?1.f:-1.f)*.055f*(1-x*x)*std::sin(PI*(.25f+.60f*v)));
        });
        addCyl(pane,{-baseWidth,y,z},{baseWidth,y,z},.018f,rubber,8);
        for (float sign : {-1.f,1.f})
            addCyl(pane,{sign*(baseWidth-.047f),y,z},{sign*(highWidth-.047f),to,top},.009f,Vec3(.21f,.32f,.39f),6);
        if (close && f) for (float x : {-.43f,.23f}) {
            Vec3 origin(x,y+.014f,z);
            addCyl(pane,origin,origin+Vec3(.14f,.026f,-.027f),.009f,shadow,7);
            addCyl(pane,origin-X*.068f+Y*.027f,origin+Vec3(.44f,.058f,-.064f),.010f,rubber,6);
        }
    }
    for (bool f : {false,true}) {
        float sign = f?1.f:-1.f, end = f?front:back;
        Mesh &lid=m.panel[f?PanelHood:PanelTrunk], &bumper=m.panel[f?PanelFrontBumper:PanelRearBumper];
        Vec3 normal = Z*sign;
        // Form the bonnet, rear deck and subtle twin swage lines.
        patch(lid,close?34:14,close?24:9,Y,paint,[&](float u,float v){
            float z = lerpf(f?screen:deck,end,v), x=2*u-1, bulge=1-x*x;
            float h = .041f*bulge;
            if (f) {
                float line=(std::fabs(x)-.60f+.18f*v)/.055f;
                h+= .019f*std::exp(-line*line)*std::sin(PI*v);
                if (sport) h -= .057f*bulge*std::sin(PI*v);
            }
            return Vec3(x*(width(z)-.021f),shoulder(z)+h,z);
        });
        float top = shoulder(end), lampY = g+(f?.46f:.47f)*H;
        lampY = std::min(lampY,top-.085f);
        patch(bumper,close?32:12,close?16:7,normal,paint,[&](float u,float v) {
            float x=2*u-1;
            float w = std::fabs(flank(1,end,v).x);
            return Vec3(x*w,lerpf(low,top+.041f*(1-x*x),v),end);
        });
        Vec3 c(0,lampY,end+sign*.013f);
        // Lower air intake, deep chin and splitter wrapped around the corner.
        float throat = sport && f ? .51f : .74f;
        patch(bumper,24,4,normal,shadow,[&](float u,float v) {
            return c+X*((2*u-1)*W*(throat-.073f*v))+Y*(-.304f+.172f*v)+normal*.035f;
        });
        for (int i=0;i<2;++i) {
            float uy=low+.018f+i*.045f;
            patch(bumper,32,4,normal,i?paint:graphite,[&](float u,float v) {
                float x=2*u-1;
                return Vec3(x*(width(end)-.025f),uy+(v-.5f)*.048f+.024f*x*x,
                            end+sign*(.047f+.021f*std::sin(PI*v)-.018f*i));
            });
            patch(bumper,32,1,Y,i?paint:graphite,[&](float u,float v) {
                float x=2*u-1;
                return Vec3(x*(width(end)-.025f),uy+.024f+.024f*x*x,end+sign*lerpf(-.065f,.047f-.018f*i,v));
            });
        }
        if (f && !ev && !sport) {
            pad(bumper,c,{W*.43f,.094f,.028f},.022f,shadow);
            for (int i=-2;i<=2;++i) addBox(trim,c+normal*.034f+Y*(i*.031f),{W*.39f,.003f,.005f},flat,aluminium);
        }
        if (close) {
            for (int i=-14;i<=14;++i)
                addBox(bumper,c-Y*.224f+X*(W*i*(throat-.077f)/14.f)+normal*.040f,{.004f,.069f,.006f},flat,graphite);
            Vec3 label = c+normal*.054f-Y*(f?.200f:.033f);
            pad(bumper,label,{.206f,.053f,.009f},.008f,Vec3(.84f,.84f,.77f));
            for (int i=-3;i<=3;++i) {
                Vec3 glyph=label+normal*.010f+X*(i*.046f);
                addBox(bumper,glyph-X*.012f,{.004f,.029f,.001f},flat,shadow);
                addBox(bumper,glyph+Y*.024f,{.015f,.004f,.001f},flat,shadow);
                if (i%3) addBox(bumper,glyph+X*.012f,{.004f,.027f,.001f},flat,shadow);
                if (i%2) addBox(bumper,glyph-Y*.024f,{.015f,.004f,.001f},flat,shadow);
            }
        }
        for (float side : {-1.f,1.f}) {
            Vec3 a=c+X*(side*W*.674f);
            Mesh &lens=m.lamp[(f?0:2)+(side>0?1:0)];
            if (sport && f) {
                // Wraparound lamps and a pair of lateral brake-cooling slots.
                patch(bumper,12,4,normal,shadow,[&](float u,float v) {
                    return a + Vec3((u-.5f)*side*.32f,(v-.5f)*(.105f+.042f*u)+.068f*(u-.5f),.021f);
                });
                patch(lens,12,1,normal,Vec3(.88f,.95f,1),[&](float u,float v) {
                    return a + Vec3((u-.5f)*side*.283f,.037f+.067f*(u-.5f)+v*.011f,.029f);
                });
                for (int j=0;j<3;++j) {
                    Vec3 p=a+Vec3((j-1)*side*.080f,-.015f+(j-1)*.016f,.034f);
                    disc(lens,p,normal,.023f,Vec3(.59f,.78f,1.f),14);
                    sweepArc(p,Z,X,Y,.027f,0,TWO_PI,14,.005f,.004f,aluminium,trim);
                }
                Vec3 vent=a-Y*.211f;
                pad(bumper,vent,{.103f,.079f,.019f},.016f,shadow);
                for (int j=-1;j<=1;++j)
                    addBox(bumper,vent+Y*(.041f*j)+Z*.023f,{.092f,.006f,.007f},flat,graphite);
                addCyl(trim,c+Y*.006f+Z*.014f,c+X*(side*.049f)+Y*.025f+Z*.014f,.006f,silver,7);
                continue;
            }
            pad(bumper,a,{W*.183f,.073f,.034f},.027f,shadow);
            Vec3 light=f?Vec3(.78f,.863f,1):red;
            for (float h : {-.036f,.035f})
                pad(lens,a+normal*.036f+Y*h,{W*.155f,.009f,.012f},close?.006f:0,light);
            if (f) for (float offset : {-.077f,.061f}) {
                Vec3 p=a+X*offset+normal*.039f;
                if (close) sweepArc(p,Z,X,Y,.034f,0,TWO_PI,17,.005f,.005f,aluminium,trim);
                disc(lens,p,normal,.029f,light,close?20:8);
            }
            if (!f && !ev) {
                Vec3 tip=a-Y*.227f+normal*.061f;
                sweepArc(tip,Z,X,Y,.047f,0,TWO_PI,close?20:10,.025f,.007f,aluminium,trim);
                disc(bumper,tip,normal,.041f,shadow);
            }
        }
    }
    if (sport || rally) {
        pad(shell,{0,shoulder(back)+.065f,back+.052f},{W*.82f,.022f,.083f},.018f,paint);
        for(float side : {-1.f,1.f})
            addBox(shell,{side*.53f,shoulder(back)+.036f,back+.066f},{.012f,.022f,.044f},flat,graphite);
    }
    if (ev) for (float side : {-1.f,1.f})
        addCyl(trim,{side*W*.76f,crest,header},{side*W*.76f,crest,roofBack},.014f,silver);
}

void Design::cabin() {
    Mesh &c=m.cabin, &trim=m.metal;
    const float hip=cab.hip.y;
    const float floor=hip-.227f;
    addBox(c,{0,floor-.024f,.5f*(screen+deck)},{W-.067f,.023f,.5f*(screen-deck)},flat,shadow);
    addBox(c,{0,.5f*(floor+belt),deck},{W*.93f,.5f*(belt-floor),.029f},flat,graphite);
    // Build around the pelvis supplied by vehicleCabinLocal. The driver and
    // the passenger use matching stitched buckets carried on metal rails.
    for (float side : {-1.f,1.f}) {
        Vec3 seat(side*std::fabs(cab.hip.x),hip,cab.hip.z);
        Quat recline = Quat::rotX(-.203f);
        Vec3 center=seat+Vec3(0,.231f,-.190f);
        float radius=close?.045f:0;
        pad(c,seat+Vec3(0,-.106f,.125f),{.243f,.075f,.260f},radius,graphite);
        pad(c,seat+Vec3(0,-.066f,.134f),{.216f,.061f,.236f},radius,leather,Quat::rotX(-.066f));
        pad(c,center,{.240f,.307f,.061f},radius,graphite,recline);
        pad(c,center+Z*.047f,{.178f,.273f,.050f},radius,leather,recline);
        Vec3 rest=seat+Vec3(0,.610f,-.254f);
        for (float j : {-1.f,1.f}) {
            Vec3 edge=center+Vec3(j*.188f,0,.065f);
            pad(c,edge,{.056f,.270f,.085f},radius,leather,recline);
            if (!close) continue;
            pad(c,seat+Vec3(j*.195f,-.033f,.156f),{.045f,.071f,.207f},.041f,leather);
            addCyl(trim,rest+X*(j*.074f)-Y*.138f,rest+X*(j*.074f),.009f,silver);
            addCyl(c,edge+Vec3(0,-.189f,.116f),edge+Vec3(0,.186f,.039f),.0027f,accent,6);
            pad(trim,seat+Vec3(j*.152f,-.190f,.071f),{.016f,.015f,.278f},.007f,aluminium);
        }
        pad(c,rest,{.157f,.102f,.067f},radius,leather,recline);
        if (close) {
            for (int j=-2;j<=3;j++) {
                Vec3 p=center+rotate(recline,Vec3(0,j*.065f,.098f));
                addCyl(c,p-X*.131f,p+X*.131f,.0034f,leather*.58f,6);
            }
            Vec3 beltClip=seat+Vec3(-side*.250f,.005f,.037f);
            pad(c,beltClip,{.018f,.050f,.030f},.009f,rubber);
            addBox(c,beltClip+Y*.051f,{.015f,.004f,.025f},flat,red);
            addBox(c,seat+Vec3(0,-.209f,.385f),{.252f,.007f,.282f},flat,rubber);
        }
    }
    if (chassisHasRearSeats(s)) {
        float z=cab.hip.z-std::min(.95f,s.wheelbase*.28f);
        pad(c,{0,hip-.067f,z+.106f},{W*.80f,.080f,.230f},.052f,leather);
        pad(c,{0,hip+.190f,z-.153f},{W*.80f,.273f,.084f},.052f,leather,Quat::rotX(-.16f));
        for (float x : {-.365f,.365f}) pad(c,{x,hip+.5f,z-.201f},{.155f,.091f,.062f},.045f,leather);
    }
    for (float x : {-.36f,.36f}) {
        addBox(c,{x,hip+.101f,screen},{.36f,.327f,.021f},flat,rubber);
    }
    // Close the lower body and wheel tubs without putting a solid slab
    // across the passenger compartment or the open doorways.
    for (bool nose : {false,true}) {
        float a=nose?screen:back,b=nose?front:deck;
        addBox(c,{0,low+.026f,(a+b)*.5f},{W*.57f,.040f,(b-a)*.5f},flat,shadow);
    }
    if (close) dashboard();
    else addBox(c,{0,hip+.277f,.65f},{W*.89f,.102f,.18f},flat,graphite);
}

void Design::dashboard() {
    Mesh &c=m.cabin, &bright=m.glow, &trim=m.metal;
    const float h = cab.hip.y;
    // Double-cowl dashboard, lower knee panels and a silver belt between
    // them. The wheel, its stalk and the pedals all use the IK locators.
    pad(c,{0,h+.295f,.704f},{W*.905f,.115f,.218f},.065f,graphite);
    pad(c,{0,h+.237f,.494f},{W*.882f,.066f,.028f},.024f,leather);
    pad(trim,{0,h+.310f,.473f},{W*.881f,.008f,.010f},.007f,aluminium);
    pad(c,{.367f,h+.140f,.570f},{.220f,.074f,.061f},.030f,rubber);
    pad(trim,{.366f,h+.181f,.500f},{.054f,.006f,.009f},.005f,aluminium);
    Vec3 column=cab.wheelHub;
    Vec3 axis=rotate(cab.wheelRot,Z);
    addCyl(c,column,column-axis*.292f,.034f,rubber,20);
    for (float sign : {-1.f,1.f}) {
        Vec3 stem=column+Vec3(sign*.162f,.014f,.084f);
        addCyl(c,column-axis*.110f,stem,.008f,rubber);
        addCyl(c,stem-X*(sign*.047f),stem,.015f,graphite);
    }
    for (Vec3 pedal : {cab.pedalBrake,cab.pedalGas}) {
        addCyl(c,pedal,pedal+Vec3(0,.194f,.051f),.010f,shadow);
        pad(trim,pedal,{.047f,.046f,.010f},.009f,aluminium);
        for (int i=-1;i<=1;++i) addBox(c,pedal+Vec3(0,i*.021f,-.011f),{.040f,.004f,.003f},flat,rubber);
    }
    // Recessed, backlit instruments. The needles are independent draw calls
    // positioned at these exact pivots and rotated from live telemetry.
    Vec3 cluster(cab.hip.x,h+.402f,.510f);
    pad(c,cluster,{.218f,.117f,.076f},.054f,shadow);
    for (int i=0;i<2;++i) {
        Vec3 origin=cluster+Vec3(i?.097f:-.097f,.006f,-.078f);
        m.dial[i]=origin-Z*.009f;
        disc(c,origin,Z*-1,.085f,Vec3(.014f,.018f,.027f),40);
        sweepArc(origin,Z,X,Y,.085f,0,TWO_PI,40,.005f,.004f,silver,trim);
        for (int n=0;n<=40;++n) {
            const float angle=(-.766f+1.532f*n/40.f)*PI;
            Vec3 ray(std::sin(angle),std::cos(angle),0);
            addBox(bright,origin+ray*(n%5?.071f:.067f)-Z*.003f,
                   {.0014f,n%5?.0031f:.008f,.001f},Quat::rotZ(-angle),i&&n>32?red:pearl);
        }
        disc(bright,origin-Z*.011f,Z*-1,.008f,cyan);
    }
    addBox(m.needle,{0,.028f,0},{.0022f,.041f,.0017f},flat,red);
    // Cross-flow vents and an inset route display. Each dial has a small
    // position mark, a knurled rim, and a separate ring of backlighting.
    for (float x : {-W*.754f, .295f, W*.754f}) {
        Vec3 p(x,h+.361f,.476f);
        pad(c,p,{.058f,.036f,.016f},.013f,shadow);
        for(int k=-2;k<=2;++k) addBox(trim,p+Vec3(0,k*.011f,-.016f),{.050f,.0016f,.0035f},flat,aluminium);
    }
    Vec3 screenP(.042f,h+.377f,.427f);
    pad(c,screenP,{.145f,.091f,.027f},.023f,shadow);
    addBox(bright,screenP-Z*.028f,{.133f,.077f,.002f},flat,Vec3(.029f,.060f,.087f));
    for(int j=-3;j<=3;++j)
        addBox(bright,screenP+Vec3(j*.034f,0,-.031f),{.0008f,.068f,.0005f},flat,Vec3(.11f,.21f,.27f));
    for(int j=-2;j<=2;++j)
        addBox(bright,screenP+Vec3(0,j*.027f,-.031f),{.126f,.0007f,.0005f},flat,Vec3(.11f,.21f,.27f));
    Vec3 prev=screenP+Vec3(-.101f,-.053f,-.034f);
    for (Vec3 bend : {Vec3(-.041f,-.053f,0),Vec3(-.041f,.012f,0),Vec3(.041f,.012f,0),Vec3(.086f,.053f,0)}) {
        Vec3 end=screenP+bend-Z*.034f;
        addCyl(bright,prev,end,.0025f,cyan,6); prev=end;
    }
    disc(bright,prev-Z*.002f,Z*-1,.007f,amber);
    pad(c,{.041f,h+.193f,.446f},{.136f,.125f,.054f},.036f,graphite);
    for(int i=0;i<3;++i) {
        Vec3 knob(.041f+(i-1)*.081f,h+.217f,.379f);
        addCyl(c,knob,knob+Z*.028f,.027f,rubber,20);
        disc(c,knob,Z*-1,.027f,graphite);
        sweepArc(knob,Z,X,Y,.026f,0,TWO_PI,24,.002f,.002f,aluminium,trim);
        addBox(bright,knob+Vec3(0,.016f,-.003f),{.002f,.006f,.002f},flat,i==2?amber:cyan);
    }
    for (int i=-3;i<=3;i++) {
        Vec3 button(.041f+i*.034f,h+.14f,.389f);
        addBox(c,button,{.014f,.012f,.009f},flat,rubber);
        addBox(bright,button-Z*.010f,{.006f,.002f,.001f},flat,i?pearl:red);
    }
    pad(c,{0,h-.056f,.011f},{.105f,.140f,.467f},.036f,graphite);
    pad(c,{0,h+.087f,-.188f},{.093f,.038f,.172f},.031f,leather);
    for(float sign : {-1.f,1.f}) {
        addCyl(trim,{sign*.087f,h+.085f,.02f},{sign*.087f,h+.085f,.39f},.005f,aluminium);
        Vec3 cup(sign*.045f,h+.086f,.054f);
        disc(c,cup,Y,.036f,shadow);
        sweepArc(cup,Y,X,Z,.038f,0,TWO_PI,20,.003f,.003f,aluminium,trim);
    }
    Vec3 stick(0,h+.082f,.208f);
    pad(c,stick,{.063f,.022f,.077f},.017f,rubber);
    addCyl(trim,stick,stick+Vec3(0,.115f,-.035f),.012f,aluminium);
    pad(c,stick+Vec3(0,.111f,-.035f),{.032f,.032f,.041f},.030f,leather);
    // Interior mirror below the screen header.
    Vec3 mirror(0,roof-.120f,header-.026f);
    addCyl(c,mirror,{0,roof-.036f,header},.011f,rubber);
    pad(c,mirror,{.132f,.042f,.016f},.014f,shadow);
    pad(trim,mirror-Z*.017f,{.121f,.034f,.004f},.003f,Vec3(.31f,.42f,.50f));
}
} // namespace cityCar

void CarBody::buildCityModel(CarKind kind, const ChassisSpec& spec, const Vec3& paint,
                             bool detailed, CityModel& out) {
    out = CityModel();
    cityCar::Design d(out,spec,kind,paint,detailed);
    d.outside();
    d.cabin();
    d.fair(out.shell);
    d.fair(out.metal);
    for (SimpleMeshData& p : out.panel) d.fair(p);
    for (SimpleMeshData& p : out.lamp) d.fair(p);
    for (SimpleMeshData* p : {&out.shell,&out.cabin,&out.metal,&out.glow,&out.needle}) finishMesh(*p,0);
    for (SimpleMeshData& p : out.panel) finishMesh(p,0);
    for (SimpleMeshData& p : out.glass) finishMesh(p,0);
    for (SimpleMeshData& p : out.clear) finishMesh(p,0);
    for (SimpleMeshData& p : out.lamp) finishMesh(p,0);
}

CarBody::CityDoor CarBody::cityDoor(CarKind kind, const ChassisSpec& spec, bool left) {
    CityModel none;
    const cityCar::Design d(none,spec,kind,Vec3(),false);
    const float side = left ? -1.f : 1.f;
    CityDoor r;
    // The same lines outside() builds the handle, the pull and the sill from.
    r.grip = Vec3(side*(d.W+.024f),std::min(d.belt-.067f,d.g+.59f*d.H),-.020f*d.L);
    r.pull = Vec3(side*(d.W-.203f),.5f*(d.belt+d.low)+.102f,.5f*(d.doorEnd+d.doorStart)+.114f);
    r.sill = Vec3(side*(d.W-.055f),d.low+(d.sport?.113f:.056f),0);
    r.hingeZ = d.doorEnd;
    r.rearZ = d.doorStart;
    r.floorY = d.cab.hip.y-.226f;
    if (!d.sport) {
        r.roofY = d.roof-.037f-.042f;
        r.roofX = d.W*(d.van?.89f:.771f)+.042f;
    }
    return r;
}

void CarBody::buildCityWheel(float r, float width, bool detailed, SimpleMeshData& m) {
    using namespace cityCar;
    m = SimpleMeshData();
    const int n = detailed?42:20;
    // Rounded tread shoulder, recessed rotor and twin-spoke road rim.
    sweepArc({},X,Y,Z,.842f*r,0,TWO_PI,n,width*.50f,.158f*r,rubber,m);
    for(float side : {-1.f,1.f}) {
        Vec3 a=X*side, hub=a*(width*.442f);
        disc(m,a*(width*.26f),a,.745f*r,graphite,n);
        disc(m,a*(width*.295f),a,.531f*r,Vec3(.295f,.300f,.315f),n);
        sweepArc(hub,X,Y,Z,.676f*r,0,TWO_PI,n,.015f,.016f,aluminium,m);
        disc(m,hub+a*.006f,a,.158f*r,silver,n);
        disc(m,hub+a*.008f,a,.089f*r,shadow,n);
        for(int i=0;i<5;i++) {
            float angle=TWO_PI*i/5.f;
            Vec3 ray=Y*std::cos(angle)+Z*std::sin(angle);
            for(float offset : {-1.f,1.f})
                addBox(m,hub+ray*(r*.38f)+cross(a,ray)*(.018f*offset),
                       {.010f,.297f*r,.012f},Quat::rotX(angle+side*.16f*offset),silver);
            if (detailed) disc(m,hub+ray*(r*.123f)+a*.013f,a,.006f,graphite,8);
        }
    }
    finishMesh(m,0);
}
