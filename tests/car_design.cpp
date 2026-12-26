// Every car body of the game: is it whole, closed, and where its chassis is.
//
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include /DUNICODE /D_UNICODE
//       /DPM_SHADER_DIR=L\"C:/projects/person/shaders/\"
//       tests\car_design.cpp src\render\MeshBuilder.cpp src\render\AnimalMesh.cpp
//       src\anim\Skeleton.cpp src\anim\AnimalRig.cpp src\anim\AnimalGait.cpp src\game\Animal.cpp
//       src\game\CarBody.cpp src\damage\Deform.cpp src\damage\VehicleDamage.cpp
//       src\vehicle\Chassis.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//       src\gpu\Vk.cpp src\gpu\Gfx.cpp src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp src\render\ShaderUtil.cpp src\render\PostFX.cpp
//       src\render\IBL.cpp src\render\Textures.cpp src\render\SSAO.cpp
//       src\render\Shadows.cpp src\render\Png.cpp src\render\Jpeg.cpp src\core\Window.cpp
//       /Fobuild\tobj\ /Fe:build\car_design.exe
//       /link user32.lib gdi32.lib
//  Run: build\car_design.exe [-v|-vv]   -v: inward pieces and pieces with triangles
//       against their normals; -vv: also every piece wound inward
//       -only <CarKind id>   that one car
// =============================================================================
#include "../src/game/CarBody.h"
#include "../src/vehicle/Locators.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace pm;

static bool healthy(const SimpleMeshData& m) {
    if (m.idx.empty() || m.idx.size()%3) return false;
    for (uint32_t k : m.idx) {
        if (k>=m.verts.size()) return false;
        const SimpleVertex& v = m.verts[k];
        if (!std::isfinite(lengthSq(v.pos)) || !std::isfinite(lengthSq(v.col)) ||
            !std::isfinite(v.uv[0]) || !std::isfinite(v.uv[1]) ||
            !(std::fabs(lengthSq(v.nrm)-1)<.001f)) return false;
    }
    return true;
}

// A cylinder on the sill can have perfectly valid indices and still
// leave a window empty. Measure the projected opening in square metres.
static float opening(const SimpleMeshData& m, Vec3 outward) {
    float area=0;
    for(size_t i=0;i<m.idx.size();i+=3) {
        Vec3 a=m.verts[m.idx[i]].pos, b=m.verts[m.idx[i+1]].pos, c=m.verts[m.idx[i+2]].pos;
        area+=.5f*dot(outward,cross(b-a,c-a));
    }
    return area;
}

// Every vertex of a triangle must carry the same shader selector. An
// interpolation from, say, a brake rotor to a rim can pass through the
// emissive light ID and cause moving streaks on the wheel.
static bool uniformTags(const SimpleMeshData& mesh) {
    if(!healthy(mesh)) return false;
    for(size_t t=0;t<mesh.idx.size();t+=3) {
        float id=mesh.verts[mesh.idx[t]].uv[0];
        for(int k=1;k<3;++k) {
            float other=mesh.verts[mesh.idx[t+k]].uv[0];
            if((id<0 || other<0) && other!=id) return false;
        }
    }
    return true;
}

static bool cabinFinish(const SimpleMeshData& mesh) {
    if(!uniformTags(mesh)) return false;
    bool contrast=false;
    for(const auto& v:mesh.verts) {
        if(v.uv[0]>-16 || v.uv[0]<-26) return false;
        if(v.uv[0]!=mesh.verts.front().uv[0]) contrast=true;
    }
    return contrast;
}

// Intersect the forward eye ray with the mesh in body space. A glass area
// test alone cannot detect a second opaque screen or a donor steering wheel.
static float firstHit(const SimpleMeshData& m,Vec3 eye,Vec3 direction=Vec3(0,0,1)) {
    float best=100;
    for(size_t n=0;n<m.idx.size();n+=3) {
        Vec3 a=m.verts[m.idx[n]].pos-eye;
        Vec3 b=m.verts[m.idx[n+1]].pos-eye-a;
        Vec3 c=m.verts[m.idx[n+2]].pos-eye-a;
        const Vec3 q=cross(direction,c),r=cross(-a,b);
        float det=dot(b,q);
        if(std::fabs(det)<1e-10f) continue;
        float u=dot(-a,q)/det;
        float v=dot(direction,r)/det;
        float d=dot(c,r)/det;
        if(u>=0 && v>=0 && u+v<=1 && d>0) best=std::min(best,d);
    }
    return best;
}
static bool sightLine(const CarBody::CityModel& model,CarKind kind) {
    auto s=carChassis(kind);
    auto seat=vehicleCabinLocal(s.cgHeight,s.cabinClearance(),s.bodyWidth,true,s.cabForward);
    Vec3 eye=seat.hip+Vec3(0,.65f,.05f);
    // A second wheel, a donor seat back or a duplicate infotainment screen
    // can cover the instruments even if the horizontal ray is unobstructed.
    for(Vec3 target:{model.readout,model.dial[0],model.dial[1]}) {
        Vec3 ray=target-eye;
        if(!std::isfinite(lengthSq(ray)) || ray.z<.2f) return false;
        for(const auto* mesh:{&model.shell,&model.cabin,&model.metal}) {
            if(firstHit(*mesh,eye,ray)<.965f) {
                std::printf("%s obstructed instrument at %.2f %.2f %.2f\n",
                            carName(kind),target.x,target.y,target.z);
                return false;
            }
        }
    }
    float window=firstHit(model.clear[GlassWindscreen],eye);
    float hard=std::min(firstHit(model.shell,eye),firstHit(model.cabin,eye));
    if(window<1.65f && window>.20f && hard>=window-.01f) return true;
    std::printf("%s windshield %.2f opaque %.2f\n",carName(kind),window,hard);
    return false;
}
// Project the outer body into the wheel plane. Intersect triangle edges
// instead of sampling vertices so a coarse traffic mesh is tested too.
static bool wheelOpenings(const CarBody::CityModel& model,CarKind kind) {
    Vehicle car;
    car.init(kind);
    float radius=carChassis(kind).tyre.radius;
    bool ok=true;
    for(int i=0;i<WheelCount;++i) {
        Vec3 hub=car.wheelRestLocal(i);
        float side=wheelIsLeft(i)?-1.f:1.f;
        for(int angle : {30,60,90,120,150}) {
            float sy=std::sin(angle*PI/180.f),sz=std::cos(angle*PI/180.f);
            float nearest=100;
            auto scan=[&](const SimpleMeshData& m) {
                for(size_t t=0;t<m.idx.size();t+=3) {
                    Vec3 a=m.verts[m.idx[t+2]].pos-hub;
                    for(int k=0;k<3;++k) {
                        Vec3 b=m.verts[m.idx[t+k]].pos-hub;
                        float da=a.y*sz-a.z*sy,db=b.y*sz-b.z*sy;
                        if((da>0)!=(db>0)) {
                            Vec3 p=lerp(a,b,da/(da-db));
                            float r=p.y*sy+p.z*sz;
                            if(p.x*side>=0 && r>0) nearest=std::min(nearest,r);
                        }
                        a=b;
                    }
                }
            };
            scan(model.shell);
            for(const auto& panel:model.panel) scan(panel);
            float gap=nearest-radius;
            if(gap<.012f || gap>.125f) {
                std::printf("%s wheel %d at %d degrees, gap %.4f m\n",carName(kind),i,angle,gap);
                ok=false;
            }
        }
    }
    return ok;
}

// A collapsed or doubled surface in an LOD can prevent one side of an
// opening from being cut. Check the actual area of its recessed backing.
static bool fittedPanels(const CarBody::CityModel& model,CarKind kind) {
    auto area=[](const SimpleMeshData& m,int side,float tag=-15.f) {
        float total=0;
        for(size_t t=0;t<m.idx.size();t+=3) {
            const auto& a=m.verts[m.idx[t]];
            if(a.uv[0]!=tag) continue;
            Vec3 b=m.verts[m.idx[t+1]].pos,c=m.verts[m.idx[t+2]].pos;
            if(side*(a.pos.x+b.x+c.x)<0) continue;
            total+=.5f*length(cross(b-a.pos,c-a.pos));
        }
        return total;
    };
    if(kind==CarKind::EV || kind==CarKind::Wagon || kind==CarKind::Sedan)
        return area(model.shell,0,-14.f)>.42f;
    if(kind==CarKind::CityBus) return area(model.shell,0)>.51f;
    const bool coupe=kind==CarKind::Sports;
    const bool classic=kind==CarKind::Hatchback;
    if(!classic && !coupe && kind!=CarKind::HotHatch && kind!=CarKind::Muscle && kind!=CarKind::Rally)
        return true;
    for(int side:{-1,1}) {
        if(area(model.panel[classic?PanelTrunk:PanelHood],side)<.036f) return false;
        if(coupe && area(model.panel[side<0?PanelDoorL:PanelDoorR],side)<.06f) return false;
    }
    return true;
}

static bool finishes(const CarBody::CityModel& model,CarKind kind) {
    if(!fittedPanels(model,kind)) {
        std::printf("%s missing fitted opening\n",carName(kind));
        return false;
    }
    if(!uniformTags(model.shell)) return false;
    for(auto& m:model.panel) if(!uniformTags(m)) return false;
    for(auto& lamp:model.lamp) for(auto& v:lamp.verts)
        if(v.uv[0]!=-7.f || !(v.uv[1]>0 && v.uv[1]<=1)) return false;
    for(auto& v:model.clear[GlassWindscreen].verts) if(v.uv[0]!=-1.f) return false;
    for(auto& v:model.clear[GlassRear].verts) if(v.uv[0]!=-2.f) return false;
    for(int panel : {PanelHood,PanelTrunk}) {
        bool band=false;
        for(auto& v:model.panel[panel].verts) band |= v.uv[0]==-13.f;
        if(band!=(kind==CarKind::Muscle)) return false;
    }
    return true;
}

// What src/game/cabins hands over: everything the driver reads must be seen from
// his eye with the rim straight, and the lever must stand somewhere else in every gear.
static bool ownCabin(const CarBody::CityModel& model,CarKind kind,const ChassisSpec& s) {
    const CabinLive& live=model.live;
    const auto seat=vehicleCabinLocal(s.cgHeight,s.cabinClearance(),s.bodyWidth,true,s.cabForward);
    const Vec3 eye=seat.hip+Vec3(0,.65f,.05f);
    bool ok=true;
    auto fail=[&](const char* what,int i,const Vec3& p) {
        std::printf("  %s: %s %d at %.3f %.3f %.3f\n",carName(kind),what,i,p.x,p.y-seat.hip.y,p.z);
        ok=false;
    };
    if(model.steering.idx.empty() || !healthy(model.steering)) {fail("no steering wheel",0,Vec3());return false;}
    auto wheel=model.steering;
    float radius=0;
    for(auto& v:wheel.verts) {
        radius=std::max(radius,std::hypot(v.pos.x,v.pos.y));
        v.pos=seat.wheelHub+rotate(seat.wheelRot,v.pos);
    }
    // The hands are put on a rim of this radius.
    if(std::fabs(radius-seat.wheelRadius)>.012f) fail("rim radius in mm",int(radius*1000),Vec3(seat.wheelRadius,0,0));
    if(!cabinFinish(model.steering) || !cabinFinish(model.cabin)) fail("a surface without a material",0,Vec3());
    // In view: nothing of the car between the eye and the point.
    auto seen=[&](const Vec3& p) {
        for(const SimpleMeshData* mesh:{(const SimpleMeshData*)&wheel,&model.cabin,&model.metal}) if(!mesh->idx.empty() && firstHit(*mesh,eye,p-eye)<.985f) return false;
        return true;
    };
    bool speed=false,revs=false;
    int i=0;
    for(const auto& h:live.hands) {
        speed |= h.reads==CabinLive::Reads::Kmh || h.reads==CabinLive::Reads::Mph;
        revs |= h.reads==CabinLive::Reads::Rpm;
        if(h.hi==h.lo) fail("hand with an empty scale",i,h.at);
        if(!h.far_ && !seen(h.at+rotate(h.rot,Vec3(0,0,-.002f)))) fail("hidden dial",i,h.at);
        ++i;
    }
    i=0;
    for(const auto& t:live.texts) {
        speed |= t.writes==CabinLive::Writes::Kmh || t.writes==CabinLive::Writes::Mph;
        revs |= t.writes==CabinLive::Writes::Rpm;
        const float half=(t.writes==CabinLive::Writes::Gear?.5f*.030f*t.size:t.pitch+.5f*.030f*t.size), up=.5f*.056f*t.size;
        if(!t.far_) for(float x:{-half,half}) for(float y:{-up,up}) {
            const Vec3 p=t.at+rotate(t.rot,Vec3(x,y,-.001f));
            if(!seen(p)) {fail("hidden text",i,p);break;}
        }
        ++i;
    }
    for(const auto& b:live.bars) revs |= b.reads==CabinLive::Reads::Rpm;
    if(!speed) fail("nothing shows the speed",0,Vec3());
    if(!revs && vehicleFamily(kind)!=CarKind::EV) fail("nothing shows the revs",0,Vec3());
    if(!model.lever.idx.empty()) {
        ok &= healthy(model.lever);
        const int gears=carSpec(kind).gearbox.gearCount;
        if(lengthSq(live.leverSlot[0]-live.leverSlot[1])<1.e-5f || lengthSq(live.leverSlot[2]-live.leverSlot[1])<1.e-5f)
            fail("lever does not move out of neutral",0,live.leverAt);
        for(int g=0;g<gears+2;++g) if(lengthSq(live.leverSlot[g])>sq(.09f)) fail("lever far from its gate",g-1,live.leverSlot[g]);
    }
    // Something soft behind the back and under the thighs, on both sides of the car.
    if(firstHit(model.cabin,seat.hip+Vec3(0,.35f,.05f),Vec3(0,0,-.6f))>1.f) fail("no backrest",0,seat.hip);
    if(firstHit(model.cabin,seat.hip+Vec3(0,.10f,.12f),Vec3(0,-.4f,0))>1.f) fail("no seat",0,seat.hip);
    return ok;
}

int main(int argc,char** argv) {
    int only=-1;
    for(int i=1;i+1<argc;++i) if(!std::strcmp(argv[i],"-only")) only=std::atoi(argv[i+1]);
    static_assert((int)CarKind::Hatchback == 0 && (int)CarKind::EV == 6 && (int)CarKind::SUV==9 &&
                  (int)CarKind::BoxTruck==10 && (int)CarKind::CityBus==11);
    int failures=0;
    for(int i=0;i<CarBody::kDashGlyphs;i++) {
        SimpleMeshData glyph;
        CarBody::buildDashGlyph(i,glyph);
        if(!healthy(glyph)) ++failures;
    }
    for (int k=0; k<(int)CarKind::Count; ++k) {
        if (only>=0 && k!=only) continue;
        CarKind kind = (CarKind)k;
        ChassisSpec s = carChassis(kind);
        VehicleCabinLocal cab = vehicleCabinLocal(s.cgHeight,s.cabinClearance(),s.bodyWidth,true,s.cabForward);
        Vehicle car;
        car.init(kind);
        SimpleMeshData steering;
        CarBody::buildSteeringWheel(cab.wheelRadius,steering,kind);
        if(!cabinFinish(steering)) {
            std::printf("%s steering finish FAIL\n",carName(kind));
            ++failures;
        }
        if (!std::strcmp(carName(kind),"?")) ++failures;
        for (bool close : {false,true}) {
            CarBody::CityModel model;
            CarBody::buildCityModel(kind,s,carPaint(kind),close,model);
            bool ok=healthy(model.shell) && healthy(model.metal) && healthy(model.cabin);
            for (const auto& p : model.panel) ok &= healthy(p);
            ok &= healthy(model.fixedGlass);
            for (int i=0;i<GlassCount;++i) {
                const auto& p=model.clear[i];
                Vec3 n=i==GlassWindscreen?Vec3(0,0,1):i==GlassRear?Vec3(0,0,-1):
                       i==GlassSideL?Vec3(-1,0,0):Vec3(1,0,0);
                ok &= healthy(p) && opening(p,n)>.075f;
            }
            // Test both axles against the actual wheel hub positions. A
            // complete wheel opening has painted metal past both tangents.
            float tail=0, nose=0;
            bool enamel=false, trim=false;
            for (const auto& v : model.shell.verts) {
                tail=std::min(tail,v.pos.z);
                nose=std::max(nose,v.pos.z);
                enamel |= v.uv[0]==-1;
                trim |= v.uv[0]==-2;
            }
            ok &= enamel && trim;
            for (int i=0;i<WheelCount;i++) {
                Vec3 hub=car.wheelRestLocal(i);
                ok &= tail<hub.z-s.tyre.radius-.055f && nose>hub.z+s.tyre.radius+.055f;
            }
            for (const auto& p : model.lamp) ok &= healthy(p);
            if (close) {
                // Each light guide must stay on the corresponding fascia.
                // Sample the lens bed rather than the axis-aligned car bounds.
                for(int i=0;i<2;i++) {
                    const auto& fascia=model.panel[PanelFrontBumper];
                    float minX=10.f, maxX=0;
                    for (const auto& point:model.lamp[i].verts) {
                        float x=point.pos.x*(i==0?-1.f:1.f);
                        minX=std::min(minX,x);
                        maxX=std::max(maxX,x);
                        float gap=10.f;
                        for (const auto& v:fascia.verts) if (v.uv[0]==-5)
                            gap=std::min(gap,lengthSq(point.pos-v.pos));
                        ok &= gap<.025f*.025f;
                    }
                    ok &= minX>=0 && maxX-minX>.19f;
                }
                SimpleMeshData brakes;
                CarBody::buildCityCaliper(s.tyre.radius,s.tyre.width,kind,brakes);
                ok &= healthy(brakes);
                for(const auto& v:brakes.verts) {
                    float y=v.pos.y,z=v.pos.z;
                    ok &= y*y+z*z<sq(.78f*s.tyre.radius);
                    ok &= std::fabs(v.pos.x)<s.tyre.width*.425f;
                }
                ok &= healthy(model.glow) && healthy(model.needle);
                ok &= model.dial[0].x<cab.hip.x && model.dial[1].x>cab.hip.x;
                ok &= model.dial[0].z>cab.wheelHub.z;
            } else ok &= model.glow.idx.empty() && model.needle.idx.empty();
            SimpleMeshData wheel;
            CarBody::buildCityWheel(s.tyre.radius,s.tyre.width,close,wheel,kind);
            ok &= uniformTags(wheel);
            float r=0;
            bool alloy=false, tread=false, rotor=false, machined=false;
            for (const SimpleVertex& v : wheel.verts) {
                r=std::max(r,std::sqrt(v.pos.y*v.pos.y+v.pos.z*v.pos.z));
                alloy |= v.uv[0]==-3;
                rotor |= v.uv[0]==-9;
                machined |= v.uv[0]==-8;
                tread |= v.uv[0]>=0;
            }
            ok &= alloy && tread && rotor && machined;
            ok &= std::fabs(r-s.tyre.radius)<1e-4f;
            if (!ok) ++failures;
            std::printf("%s  detailed %d  %s\n",carName(kind),int(close),ok?"ok":"FAIL");
        }
    }
    // The unbranded coupe has separate high and low detail resources.
    // A missing or unrecognised GLB would otherwise silently use the loft.
    for (bool close : {false,true}) {
        CarBody::CityModel gt;
        ChassisSpec s=carChassis(CarKind::Sports);
        CarBody::buildCityModel(CarKind::Sports,s,Vec3(.2f,.4f,.8f),close,gt,"assets");
        size_t tris=0;
        auto check=[&](const SimpleMeshData& p) {
            tris+=p.idx.size()/3;
            return healthy(p);
        };
        bool ok=check(gt.shell) && check(gt.cabin) && check(gt.metal) && check(gt.fixedGlass);
        for (auto& m:gt.panel) ok &= check(m);
        for (auto& m:gt.clear) ok &= check(m);
        for (auto& m:gt.lamp) ok &= check(m);
        ok &= finishes(gt,CarKind::Sports);
        ok &= wheelOpenings(gt,CarKind::Sports);
        if(close) ok &= sightLine(gt,CarKind::Sports) && cabinFinish(gt.cabin);
        if(close && gt.live.on) ok &= ownCabin(gt,CarKind::Sports,s);
        ok &= opening(gt.clear[GlassWindscreen],Vec3(0,0,1))>.24f;
        for (int i=0;i<2;++i) {
            float sign=i?1.f:-1.f;
            ok &= opening(gt.clear[i?GlassSideR:GlassSideL],Vec3(sign,0,0))>.16f;
            for(auto& v:gt.lamp[i].verts) ok &= v.pos.z>1.30f && v.pos.x*sign>.48f;
        }
        if (close) ok &= tris>140000 && healthy(gt.glow) && healthy(gt.needle);
        else ok &= tris>21000 && tris<35000;
        std::printf("GT detail %d  %zu triangles  %s\n",int(close),tris,ok?"ok":"FAIL");
        if(!ok) ++failures;
    }
    // Inspect the playable and traffic versions, including the moving
    // panels. A missing resource would silently select the procedural body.
    for (int k=0; k<(int)CarKind::Count; ++k) {
        CarKind kind=CarKind(k);
        if(kind==CarKind::Sports || (only>=0 && k!=only)) continue;
        ChassisSpec s=carChassis(kind);
        size_t previous=0;
        for(bool close : {true,false}) {
            CarBody::CityModel model;
            CarBody::buildCityModel(kind,s,Vec3(.2f,.4f,.8f),close,model,"assets");
            bool ok=healthy(model.cabin) && healthy(model.metal);
            size_t tris=0;
            auto check=[&](const SimpleMeshData& mesh) {
                tris+=mesh.idx.size()/3;
                ok &= healthy(mesh);
            };
            check(model.shell);
            ok &= finishes(model,kind);
            ok &= wheelOpenings(model,kind);
            if(close) ok &= sightLine(model,kind) && cabinFinish(model.cabin);
            if(kind==CarKind::Riviera && close) {
                ok &= healthy(model.lever) && cabinFinish(model.lever);
                int gears=carSpec(kind).gearbox.gearCount;
                ok &= gears==6;
                for(int gear=-1;gear<=gears;gear++) {
                    Vec3 slot=CarBody::rivieraSlot(gear);
                    for(int other=-1;other<gear;other++)
                        ok &= lengthSq(slot-CarBody::rivieraSlot(other))>.0004f;
                    // The 11.2 mm shaft must clear the visible gate plate,
                    // hitting the recessed base instead in every detent.
                    for(float x:{-.006f,.006f}) for(float z:{-.006f,.006f}) {
                        Vec3 p=CarBody::rivieraGate(-s.cgHeight)+slot+Vec3(x,.025f,z);
                        float hit=firstHit(model.cabin,p,Vec3(0,-1,0));
                        ok &= hit>.019f && hit<.023f;
                    }
                }
            } else if((kind==CarKind::Luft75 || kind==CarKind::Kairo || kind==CarKind::Shiden) && close) {
                auto position=kind==CarKind::Shiden?CarBody::shiden::slot:
                              kind==CarKind::Kairo?CarBody::kairo::slot:CarBody::luft75::slot;
                ok &= healthy(model.lever) && cabinFinish(model.lever);
                const int gears=carSpec(kind).gearbox.gearCount;
                ok &= gears==6;
                for(int gear=-1;gear<=gears;gear++) {
                    const Vec3 slot=position(gear);
                    ok &= lengthSq(slot)<sq(.046f);
                    for(int other=-1;other<gear;other++)
                        ok &= lengthSq(slot-position(other))>sq(.015f);
                }
            } else if((kind==CarKind::Stallion || kind==CarKind::Comet) && close) {
                auto selector=kind==CarKind::Comet?CarBody::comet::selector:CarBody::stallion::selector;
                ok &= healthy(model.lever) && cabinFinish(model.lever);
                ok &= selector(-1).z>selector(0).z && selector(0).z>selector(1).z;
                for(int gear=2;gear<=carSpec(kind).gearbox.gearCount;++gear)
                    ok &= lengthSq(selector(gear)-selector(1))<1.e-9f;
            } else if(!model.live.on) ok &= model.lever.idx.empty();
            if(close && model.live.on) ok &= ownCabin(model,kind,s);
            if((kind==CarKind::Vortice || kind==CarKind::Flux || kind==CarKind::Tempesta ||
                kind==CarKind::Riviera || kind==CarKind::Fiamma || kind==CarKind::Meridian ||
                kind==CarKind::Monarque || kind==CarKind::Luft75 || kind==CarKind::Falke ||
                kind==CarKind::Stallion || kind==CarKind::Comet || kind==CarKind::Kairo ||
                kind==CarKind::Shiden) && close) {
                // The wheel is authored in its own frame and must leave the
                // two live readouts visible with the steering centred.
                const auto seat=vehicleCabinLocal(s.cgHeight,s.cabinClearance(),s.bodyWidth,true,s.cabForward);
                ok &= cabinFinish(model.steering);
                auto wheel=model.steering;
                float radius=0;
                for(auto& v:wheel.verts) {
                    radius=std::max(radius,std::hypot(v.pos.x,v.pos.y));
                    v.pos=seat.wheelHub+rotate(seat.wheelRot,v.pos);
                }
                ok &= std::fabs(radius-seat.wheelRadius)<.012f;
                const Vec3 eye=seat.hip+Vec3(0,.65f,.05f);
                for(Vec3 p:{model.readout,model.dial[0],model.dial[1]}) {
                    ok &= p.z>seat.wheelHub.z && std::fabs(p.x-seat.wheelHub.x)<.16f;
                    ok &= firstHit(wheel,eye,p-eye)>=1.f;
                }
                if(kind==CarKind::Riviera) {
                    // Inspect the print at the major divisions, even when
                    // the hubs are visible underneath the crash pad.
                    const Quat rake=Quat::rotX(CarBody::kRivieraRake);
                    for(auto center:model.dial) for(int i=0;i<=8;i++) {
                        float a=(i*.25f-1)*CarBody::kRivieraSweep;
                        Vec3 p=center+rotate(rake,Vec3(std::sin(a)*.037f,std::cos(a)*.037f,0));
                        if(firstHit(wheel,eye,p-eye)<1 || firstHit(model.cabin,eye,p-eye)<.99f) {
                            std::printf("Riviera obstructed dial %.3f mark %d\n",center.x,i);
                            ok=false;
                        }
                    }
                }
                if(kind==CarKind::Fiamma) {
                    // The screen and dash are fitted in different frames.
                    // Check for daylight between the upper dash and the cowl.
                    for(float x:{-.42f,-.20f,-.09f,.03f,.24f,.48f}) {
                        Vec3 origin(x,.97f-s.cgHeight,.891f);
                        const float hit=firstHit(model.cabin,origin,Vec3(0,-1,0));
                        ok &= hit>.10f && hit<.26f;
                    }
                    for(float x:{eye.x,-eye.x}) {
                        const float headrest=firstHit(model.cabin,Vec3(x,eye.y,eye.z),Vec3(0,0,-1));
                        ok &= headrest>.11f && headrest<.18f;
                    }
                    const Quat rake=Quat::rotX(CarBody::kFiammaRake);
                    for(int mark=0;mark<=9;mark++) {
                        float a=(mark/4.5f-1)*CarBody::kFiammaSweep;
                        Vec3 ray=model.dial[1]+rotate(rake,Vec3(std::sin(a)*.0345f,std::cos(a)*.0345f,0))-eye;
                        if(firstHit(wheel,eye,ray)<1 || firstHit(model.cabin,eye,ray)<.99f) {
                            std::printf("Fiamma obstructed tachometer at %d\n",mark);
                            ok=false;
                        }
                    }
                }
                if(kind==CarKind::Shiden) {
                    namespace scale=CarBody::shiden;
                    const Quat q=Quat::rotX(scale::rake);
                    const Vec3 survey=eye+Vec3(-eye.x,.06f,-.33f);
                    for(int i=0;i<2;i++){
                        int count=i?8:9;
                        for(int j=0;j<=count;j++){
                            float a=scale::sweep*(2.f*j/count-1.f);
                            Vec3 p=model.dial[i]+rotate(q,Vec3(std::sin(a),std::cos(a),0))*(i?.039f:.032f);
                            if(firstHit(wheel,eye,p-eye)<1 || firstHit(model.cabin,eye,p-eye)<.99f){
                                std::printf("Shiden hidden dial %d mark %d\n",i,j);
                                ok=false;
                            }
                        }
                    }
                    for(float x:{-.021f,.021f}){
                        Vec3 p=scale::clock(-s.cgHeight)+rotate(scale::fascia(),Vec3(x,0,0));
                        if(firstHit(model.cabin,survey,p-survey)<.995f){
                            std::printf("Shiden hidden clock %.3f\n",x);
                            ok=false;
                        }
                    }
                    for(float sign:{-1.f,1.f}){
                        const auto& panel=model.panel[sign<0?PanelDoorL:PanelDoorR];
                        for(float z:{-.50f,-.29f,.07f})for(float h:{.31f,.56f,.77f}){
                            float hit=firstHit(panel,Vec3(0,h-s.cgHeight,z),Vec3(sign,0,0));
                            if(hit<.53f || hit>.747f){
                                std::printf("Shiden door liner %.0f at %.2f,%.2f hit %.3f\n",sign,h,z,hit);
                                ok=false;
                            }
                        }
                    }
                }
                if(kind==CarKind::Kairo) {
                    namespace scale=CarBody::kairo;
                    const Quat q=Quat::rotX(scale::rake);
                    const Vec3 survey=eye+Vec3(-eye.x,.06f,-.33f);
                    for(int i=0;i<2;i++)for(int j=0;j<=9;j++) {
                        float a=scale::sweep*(2.f*j/9-1);
                        Vec3 p=model.dial[i]+rotate(q,Vec3(std::sin(a),std::cos(a),0))*(i?.029f:.041f);
                        if(firstHit(wheel,eye,p-eye)<1 || firstHit(model.cabin,eye,p-eye)<.99f) {
                            std::printf("Kairo obstructed dial %d mark %d\n",i,j);
                            ok=false;
                        }
                    }
                    for(float x:{-.016f,.016f}) {
                        Vec3 p=scale::clock(-s.cgHeight)+rotate(scale::stackRot(),Vec3(x,0,0));
                        if(firstHit(model.cabin,survey,p-survey)<.99f){
                            std::printf("Kairo hidden clock %.3f\n",x);
                            ok=false;
                        }
                    }
                    for(float x:{-.103f,-.035f,.035f,.103f})for(float y:{.103f,.145f}){
                        Vec3 p=scale::stack(-s.cgHeight)+rotate(scale::stackRot(),Vec3(x,y,-.026f));
                        if(firstHit(model.cabin,survey,p-survey)<.995f){
                            std::printf("Kairo hidden vent at %.3f, %.3f\n",x,y);
                            ok=false;
                        }
                    }
                    for(float sign:{-1.f,1.f}){
                        const auto& panel=model.panel[sign<0?PanelDoorL:PanelDoorR];
                        Vec3 edge(sign*.526f,.905f-s.cgHeight,.301f);
                        if(firstHit(model.shell,survey,edge-survey)<1 || firstHit(panel,survey,edge-survey)<1){
                            std::printf("Kairo old dash fragment at %.3f\n",edge.x);
                            ok=false;
                        }
                        for(float z:{-.54f,-.22f,.05f})for(float h:{.36f,.59f,.79f}){
                            float hit=firstHit(panel,Vec3(0,h-s.cgHeight,z),Vec3(sign,0,0));
                            if(hit<.54f || hit>.738f){
                                std::printf("Kairo door liner %.0f at %.2f,%.2f hit %.3f\n",sign,h,z,hit);
                                ok=false;
                            }
                        }
                    }
                }
                if(kind==CarKind::Comet) {
                    namespace scale=CarBody::comet;
                    const Quat q=Quat::rotX(scale::rake);
                    const Vec3 survey=eye+Vec3(-eye.x,.06f,-.33f);
                    ok &= firstHit(model.cabin,survey,scale::clock(-s.cgHeight)-survey)>.99f;
                    for(int range:{-1,0,1}) {
                        Vec3 p=scale::gate(-s.cgHeight)+scale::selector(range)+Vec3(0,.065f,0);
                        Vec3 down(0,-1,0);
                        float plate=firstHit(model.cabin,p,down);
                        if(plate<.054f || plate>.060f || firstHit(model.shell,p,down)<plate) {
                            std::printf("Comet hidden selector plate in range %d\n",range);
                            ok=false;
                        }
                    }
                    for(float sign:{-1.f,1.f}) {
                        const auto& panel=model.panel[sign<0?PanelDoorL:PanelDoorR];
                        // The donor's shiny horizontal skin must not cover
                        // the carpet or move into the footwell with the door.
                        for(float x:{.18f,.39f,.61f}) {
                            Vec3 p(sign*x,.449f-s.cgHeight,.198f),down(0,-1,0);
                            float mat=firstHit(model.cabin,p,down);
                            if(mat<.23f || mat>.26f || firstHit(model.shell,p,down)<mat ||
                               firstHit(panel,p,down)<mat) {
                                std::printf("Comet covered footwell at %.2f\n",p.x);
                                ok=false;
                            }
                        }
                        for(float z:{-.43f,0.f,.20f}) {
                            float hit=firstHit(panel,Vec3(0,.65f-s.cgHeight,z),Vec3(sign,0,0));
                            if(hit<.56f || hit>.78f){
                                std::printf("Comet door liner %.0f at %.2f hit %.3f\n",sign,z,hit);
                                ok=false;
                            }
                        }
                    }
                    for(int i=0;i<2;++i) {
                        int count=i?8:6;
                        for(int j=0;j<=count;++j) {
                            float a=scale::sweep*(2.f*j/count-1.f);
                            Vec3 p=model.dial[i]+rotate(q,Vec3(std::sin(a),std::cos(a),0))*.035f;
                            if(firstHit(wheel,eye,p-eye)<1||firstHit(model.cabin,eye,p-eye)<.99f) {
                                std::printf("Comet obstructed dial %d mark %d\n",i,j);
                                ok=false;
                            }
                        }
                    }
                }
                if(kind==CarKind::Stallion) {
                    namespace scale=CarBody::stallion;
                    const Quat q=Quat::rotX(scale::rake);
                    const Vec3 survey=eye+Vec3(-eye.x,.06f,-.33f);
                    // The liner must close the opening from the inside,
                    // before a ray reaches the outer door skin.
                    for(float sign:{-1.f,1.f}) {
                        const auto& panel=model.panel[sign<0?PanelDoorL:PanelDoorR];
                        for(float z:{-.48f,-.21f,.06f})for(float y:{.47f,.67f,.84f}) {
                            float hit=firstHit(panel,Vec3(0,y-s.cgHeight,z),Vec3(sign,0,0));
                            if(hit<.64f || hit>.811f){
                                std::printf("Stallion door liner %.0f at %.2f,%.2f hit %.3f\n",sign,y,z,hit);
                                ok=false;
                            }
                        }
                    }
                    for(Vec3 p:{scale::aux(-s.cgHeight,0),scale::aux(-s.cgHeight,1),scale::screen(-s.cgHeight)}) {
                        if(firstHit(model.cabin,survey,p-survey)<.99f || firstHit(model.shell,survey,p-survey)<.99f){
                            std::printf("Stallion hidden console gauge %.3f %.3f\n",p.x,p.y);
                            ok=false;
                        }
                    }
                    for(int i=0;i<2;++i)for(int j=0;j<=8;++j) {
                        float a=scale::sweep*(j*.25f-1);
                        Vec3 p=model.dial[i]+rotate(q,Vec3(std::sin(a),std::cos(a),0))*.037f;
                        if(firstHit(wheel,eye,p-eye)<1 || firstHit(model.cabin,eye,p-eye)<.99f) {
                            std::printf("Stallion obstructed dial %d mark %d\n",i,j);
                            ok=false;
                        }
                    }
                }
                if(kind==CarKind::Falke) {
                    namespace scale=CarBody::falke;
                    const Quat q=Quat::rotX(scale::rake);
                    const Vec3 survey=eye+Vec3(-eye.x,.06f,-.33f);
                    const Vec3 selector(0,.631f-s.cgHeight,.094f);
                    ok &= firstHit(model.shell,survey,selector-survey)>=1;
                    ok &= firstHit(model.cabin,survey,scale::screen(-s.cgHeight)-survey)>=.99f;
                    for(int i=0;i<2;++i){
                        const int count=i?8:6;
                        for(int j=0;j<=count;++j) {
                            float a=scale::sweep*(2.f*j/count-1.f);
                            Vec3 p=model.dial[i]+rotate(q,Vec3(std::sin(a),std::cos(a),0))*.035f;
                            if(firstHit(wheel,eye,p-eye)<1 || firstHit(model.cabin,eye,p-eye)<.99f) {
                                std::printf("Falke obstructed dial %d mark %d\n",i,j);
                                ok=false;
                            }
                        }
                    }
                    // The original four metallic vent rings must be in the
                    // detailed resource, separate from the dashboard trim.
                    for(float x:{-.125f,-.04125f,.04125f,.125f}) {
                        Vec3 center(x,.712f-s.cgHeight,.207f);
                        // Check the diameter of the rear barrel, away
                        // from the separate trim rings on its front lip.
                        for(int j=0;j<8;++j) {
                            float a=TWO_PI*j/8;
                            Vec3 target=center+Vec3(std::cos(a)*.038f,std::sin(a)*.038f,.008f);
                            float gap=1;
                            for(auto& v:model.cabin.verts)
                                if(v.uv[0]==-22)gap=std::min(gap,lengthSq(v.pos-target));
                            if(gap>sq(.012f)) {
                                std::printf("Falke vent %.3f missing sector %d, gap %.4f\n",x,j,std::sqrt(gap));
                                ok=false;
                            }
                        }
                    }
                }
                if(kind==CarKind::Luft75) {
                    namespace scale=CarBody::luft75;
                    const Quat q=Quat::rotX(scale::rake);
                    for(int i=0;i<=1;i++){
                        int count=i?6:8;
                        for(int j=0;j<=count;j++){
                            float a=(2.f*j/count-1)*scale::sweep;
                            Vec3 d=rotate(q,Vec3(std::sin(a),std::cos(a),0));
                            Vec3 p=scale::gauge(model.dial[1],i)+d*(i?.0265f:.036f);
                            if(firstHit(wheel,eye,p-eye)<1 || firstHit(model.cabin,eye,p-eye)<.99f) {
                                std::printf("Luft75 obstructed dial %d mark %d\n",i,j);
                                ok=false;
                            }
                        }
                    }
                }
                if(kind==CarKind::Monarque) {
                    namespace scale=CarBody::monarque;
                    const Quat q=Quat::rotX(scale::rake);
                    for(int dial:{-1,0,1}) {
                        const int count=dial<0?6:dial>0?7:9;
                        for(int mark=0;mark<=count;mark++) {
                            float a=(2.f*mark/count-1)*scale::sweep;
                            Vec3 d=rotate(q,Vec3(std::sin(a),std::cos(a),0));
                            Vec3 pivot=dial?model.dial[0]+Vec3((dial-1)*scale::spacing,0,0):model.dial[1];
                            Vec3 p=pivot+d*(dial?.0302f:.042f);
                            if(firstHit(wheel,eye,p-eye)<1 || firstHit(model.cabin,eye,p-eye)<.99f) {
                                std::printf("Monarque obstructed dial %d mark %d\n",dial,mark);
                                ok=false;
                            }
                        }
                    }
                    Vec3 clock=scale::clock(-s.cgHeight);
                    Vec3 survey=eye+Vec3(-eye.x,.06f,-.33f);
                    ok &= firstHit(model.cabin,survey,clock-survey)>.99f;
                    ok &= std::fabs(CarBody::clockHandAngle(15.f,12.f)+HALF_PI)<.00001f;
                    ok &= std::fabs(CarBody::clockHandAngle(15.5f,1.f)+PI)<.00001f;
                }
                if(kind==CarKind::Meridian) {
                    const Quat tilt=Quat::rotX(CarBody::kMeridianRake);
                    for(int i=-6;i<=6;i++) {
                        float a=CarBody::kMeridianSweep*i/6.f;
                        Vec3 ray=model.dial[1]+rotate(tilt,Vec3(.137f*std::sin(a),.137f*std::cos(a)-.085f,0))-eye;
                        if(firstHit(wheel,eye,ray)<1 || firstHit(model.cabin,eye,ray)<.99f) {
                            std::printf("Meridian obstructed RPM band at %d\n",i);
                            ok=false;
                        }
                    }
                }
                if(kind==CarKind::Tempesta || kind==CarKind::Riviera || kind==CarKind::Fiamma ||
                   kind==CarKind::Meridian || kind==CarKind::Monarque || kind==CarKind::Luft75 || kind==CarKind::Falke ||
                   kind==CarKind::Stallion || kind==CarKind::Comet || kind==CarKind::Kairo ||
                   kind==CarKind::Shiden) {
                    // Check the full three-digit speed and the gear indicator
                    // against the paddles, steering column and instrument hood.
                    bool classic=kind==CarKind::Riviera;
                    bool fiamma=kind==CarKind::Fiamma;
                    bool meridian=kind==CarKind::Meridian;
                    Quat q=Quat::rotX(classic?CarBody::kRivieraRake:fiamma?CarBody::kFiammaRake:CarBody::kTempestaRake);
                    if(meridian) q=Quat::rotX(CarBody::kMeridianRake);
                    Vec3 gear=classic?model.readout+rotate(q,Vec3(0,.056f,0)):model.dial[0];
                    if(kind==CarKind::Monarque) {
                        q=Quat::rotX(CarBody::monarque::rake);
                        gear=CarBody::monarque::gear(model.dial[1]);
                    }
                    if(kind==CarKind::Luft75) {
                        q=Quat::rotX(CarBody::luft75::rake);
                        gear=CarBody::luft75::gear(model.dial[1]);
                    }
                    if(kind==CarKind::Falke) {
                        q=Quat::rotX(CarBody::falke::rake);
                        gear=CarBody::falke::gear(model.readout);
                    }
                    if(kind==CarKind::Stallion){
                        q=Quat::rotX(CarBody::stallion::rake);
                        gear=CarBody::stallion::gear(model.readout);
                    }
                    if(kind==CarKind::Comet){
                        q=Quat::rotX(CarBody::comet::rake);
                        gear=CarBody::comet::window(model.dial[1]);
                    }
                    if(kind==CarKind::Kairo){
                        q=Quat::rotX(CarBody::kairo::rake);
                        gear=CarBody::kairo::window(model.dial[0]);
                    }
                    if(kind==CarKind::Shiden){
                        q=Quat::rotX(CarBody::shiden::rake);
                        gear=CarBody::shiden::window(model.dial[1]);
                    }
                    for(int i=0;i<2;i++) for(float x:{-1.f,1.f}) for(float y:{-1.f,1.f}) {
                        float halfWidth=classic?(i?.0055f:.0187f):(i?.0085f:.028f);
                        if(fiamma) halfWidth=i?.0074f:.025f;
                        float halfHeight=classic?.010f:fiamma?.0136f:.0155f;
                        if(meridian) {
                            halfWidth=i?.011f:.024f;
                            halfHeight=i?.019f:.012f;
                        }
                        if(kind==CarKind::Monarque) {
                            halfWidth=i?.0053f:.0139f;
                            halfHeight=i?.0098f:.0073f;
                        }
                        if(kind==CarKind::Luft75) {
                            halfWidth=i?.0043f:.0125f;
                            halfHeight=i?.008f:.0065f;
                        }
                        if(kind==CarKind::Falke || kind==CarKind::Stallion) {
                            halfWidth=i?.006f:.019f;
                            halfHeight=.010f;
                        }
                        if(kind==CarKind::Comet) {
                            halfWidth=i?.0043f:.014f;
                            halfHeight=i?.0076f:.0069f;
                        }
                        if(kind==CarKind::Kairo) {
                            halfWidth=i?.0043f:.0126f;
                            halfHeight=i?.0076f:.0065f;
                        }
                        if(kind==CarKind::Shiden) {
                            halfWidth=i?.0045f:.0138f;
                            halfHeight=i?.0082f:.0069f;
                        }
                        Vec3 p=(i?gear:model.readout)+rotate(q,Vec3(halfWidth*x,halfHeight*y,0));
                        for(const auto* mesh:{&wheel,&model.cabin,&model.metal}) {
                            if(firstHit(*mesh,eye,p-eye)<.99f) {
                                std::printf("%s obstructed %s corner %.0f %.0f\n",carName(kind),i?"gear":"speed",x,y);
                                ok=false;
                            }
                        }
                    }
                }
            } else if(!close) ok &= model.steering.idx.empty() && !model.live.on;
            for(auto& m:model.panel) check(m);
            for(auto& m:model.clear) check(m);
            if(!model.fixedGlass.idx.empty()) check(model.fixedGlass);
            // CarPlay takes the hinge from the leading edge of the door.
            // A rocker or roof strip in this group changes the entire swing.
            for (bool right : {false,true}) {
                float sign=right ? 1.f : -1.f;
                float low=10.f, high=-10.f;
                for (const auto& v:model.panel[right?PanelDoorR:PanelDoorL].verts) {
                    low=std::min(low,v.pos.z);
                    high=std::max(high,v.pos.z);
                    ok &= sign*v.pos.x>.36f;
                }
                ok &= high-low>.63f && high-low<1.65f;
                for (const auto& v:model.panel[right?PanelMirrorR:PanelMirrorL].verts)
                    ok &= sign*v.pos.x>.53f;
            }
            if(close) ok &= healthy(model.glow) && healthy(model.needle);
            else ok &= model.glow.idx.empty() && model.needle.idx.empty();
            for(int i=0;i<4;i++) {
                auto& m=model.lamp[i];
                check(m);
                bool head=i<2,right=(i&1)!=0;
                Vec3 mount=vehicleLampLocal(s,head,right);
                float nearest=100.f;
                for(auto& v:m.verts) {
                    nearest=std::min(nearest,lengthSq(v.pos-mount));
                    ok &= (right?1:-1)*v.pos.x>=-.04f && (head?1:-1)*v.pos.z>1.0f;
                }
                if(nearest>sq(.12f)) {
                    std::printf("lamp %d is %.3f m from mount ",i,std::sqrt(nearest));
                    ok=false;
                }
            }
            float frontArea=opening(model.clear[GlassWindscreen],Vec3(0,0,1));
            float leftArea=opening(model.clear[GlassSideL],Vec3(-1,0,0));
            float rightArea=opening(model.clear[GlassSideR],Vec3(1,0,0));
            ok &= frontArea>.20f && leftArea>.065f && rightArea>.065f;
            ok &= close ? tris>15000 : tris<previous/2 && tris<25000;
            previous=tris;
            std::printf(" %s %d  %zu  %.2f/%.2f/%.2f %s\n",carName(kind),int(close),tris,
                        frontArea,leftArea,rightArea,ok?"ok":"FAIL");
            if(!ok) ++failures;
        }
    }
    return failures ? 1 : 0;
}
