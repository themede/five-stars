// =============================================================================
//  CarBody.h - the car, as the separate pieces a car is actually made of.
//
//  This was one lofted hull inside CarPlay.cpp. It had to come apart the day
//  the bodywork could: a bumper that falls off has to be its own mesh with its
//  own pivot, and a window that bursts has to be a pane rather than a band of
//  triangles in the middle of the roof.
//
//  Everything here is built in the car's OWN space - the same space the damage
//  model dents - so a deformed panel is the pristine panel with every vertex
//  pushed through `DentField::displace`, and nothing has to be transformed
//  twice or kept in sync.
//
//  Two shapes do all the work:
//
//    * the loft - cross sections swept along the length, which is the shell.
//    * a PATCH of that same loft - a window of it in (z, angle), lifted a
//      centimetre clear and given a thickness. A bonnet, a door skin and a
//      windscreen are all the same patch of the same surface, which is why
//      they sit ON the car instead of near it, at every CarKind, for free.
// =============================================================================
#pragma once
#include <vector>
#include <string>
#include <cstdint>
#include "../render/Renderer.h"
#include "../render/MeshBuilder.h"
#include "../vehicle/Chassis.h"
#include "../damage/VehicleDamage.h"
#include "cabins/CabinLive.h"

namespace pm {

Vec3 carPaint(CarKind k);

// ---------------------------------------------------------------------------
// A mesh that is re-lofted whenever the car has been dented. The pristine
// vertices are kept on the CPU and the GPU copy is a dynamic buffer: a car that
// has not been hit costs nothing at all, and one that has costs one pass over a
// few hundred vertices at the moment of the crash, not per frame.
class DeformMesh {
public:
    bool create(Renderer& gfx, const SimpleMeshData& d, const Vec3& pivot);
    void release();

    // Rebuilds from `field` if it has moved since the last time. Normals are
    // recomputed from the deformed triangles - a dent with the old normals
    // still on it reads as a decal, not as damage.
    void refresh(Renderer& gfx, const DentField& field);

    // A part that has come off stops taking the body's dents with it.
    void freeze() { m_frozen = true; }
    void thaw()   { m_frozen = false; }

    const GpuMesh& gpu() const { return m_mesh; }
    const Vec3& pivot() const { return m_pivot; }
    bool valid() const { return m_mesh.indexCount > 0; }

private:
    SimpleMeshData m_base;                 // the shape it left the factory with
    std::vector<SimpleVertex> m_work;
    GpuMesh  m_mesh;
    Vec3     m_pivot;
    uint32_t m_version = 0xFFFFFFFFu;
    bool     m_frozen = false;
};

namespace CarBody {

// Local coordinates follow the chassis. A traffic instance uses the same
// panels but merges stationary pieces and skips the close-up instruments.
struct CityModel {
    SimpleMeshData shell, metal, cabin, glow, needle, fixedGlass;
    SimpleMeshData steering; // optional, in the local wheel frame
    SimpleMeshData lever;    // optional, origin at the selector gate
    SimpleMeshData panel[PanelCount], glass[GlassCount], lamp[LampCount];
    // The panes themselves, drawn see-through after everything opaque. `glass`
    // holds only what is solid about them.
    SimpleMeshData clear[GlassCount];
    Vec3 dial[2];
    Vec3 readout;
    CabinLive live;          // of a car with a cabin of its own, cabins/OwnCabin.inl
};
// Speed, gear and status glyphs are uploaded once. Only their transforms
// and tints change with telemetry.
constexpr int kRpmBar=16;
constexpr int kDashGlyphs=kRpmBar+1;
inline float clockHandAngle(float hours,float period) { return -TWO_PI*std::fmod(hours,period)/period; }
namespace shiden {
constexpr float rake=.308f,sweep=2.36f,auxSweep=1.0472f;
constexpr float rpmMax=8000.f,speedMax=180.f*1.609344f,tankLiters=70.f;
inline Vec3 pivot(float g,int i) {
    // Left speedometer, central tach and the two needles in the right cup.
    return Vec3(-.360f,g+.712f,.418f)+rotate(Quat::rotX(rake),
        Vec3(i==0?-.122f:i==1?0.f:.122f,i==1?0.f:i==2?-.014f:i==3?-.022f:-.018f,0));
}
inline Vec3 window(Vec3 dial) { return dial+rotate(Quat::rotX(rake),Vec3(0,-.024f,0)); }
inline Quat fascia() { return Quat::rotY(.332f)*Quat::rotX(.314f); }
inline Vec3 vent(float g) { return {-.004f,g+.733f,.376f}; }
inline Vec3 clock(float g) { return vent(g)+rotate(fascia(),Vec3(.029f,.002f,-.020f)); }
inline Vec3 boot(float g) { return {-.024f,g+.399f,.041f}; }
inline Vec3 slot(int gear) {
    if(!gear)return Vec3();
    if(gear<0)return {-.039f,0,.022f};
    return {((gear-1)/2-1)*.020f,0,(gear%2?1.f:-1.f)*.022f};
}
}
namespace kairo {
constexpr float rake=.302f, sweep=2.39f, rpmMax=9000.f, speedMax=180.f*1.609344f;
constexpr float tankLiters=76.f, auxSweep=1.06f;
inline Vec3 pivot(float g,int i) {
    // Tach, speed, boost, coolant and fuel share the inclined backplate.
    constexpr float x[]={0,-.109f,-.170f,.092f,.146f};
    constexpr float y[]={0,-.013f,-.061f,-.024f,-.052f};
    return Vec3(-.360f,g+.708f,.425f)+rotate(Quat::rotX(rake),Vec3(x[i],y[i],0));
}
inline Vec3 window(Vec3 p) {return p+rotate(Quat::rotX(rake),Vec3(0,-.024f,0));}
inline Quat stackRot() {return Quat::rotY(.286f)*Quat::rotX(.362f);}
inline Vec3 stack(float g) {return {-.009f,g+.578f,.366f};}
inline Vec3 clock(float g) {return stack(g)+rotate(stackRot(),Vec3(.048f,.063f,-.016f));}
inline Vec3 boot(float g) {return {-.033f,g+.411f,.028f};}
inline Vec3 slot(int gear) {
    if(!gear)return Vec3();
    if(gear<0)return {.039f,0,-.022f};
    return {((gear-1)/2-1)*.020f,0,(gear%2?1.f:-1.f)*.022f};
}
}
namespace comet {
constexpr float rake=.242f, sweep=2.31f, rpmMax=8000.f, speedMax=120.f*1.609344f;
constexpr float tankLiters=20.f*3.7854118f;
inline Vec3 pivot(float g,int i) {
    // Order from the left window: coolant, MPH, RPM, fuel.
    float x=i==0?-.166f:i==1?-.069f:i==2?.069f:.166f;
    return Vec3(-.36f,g+.726f,.378f)+rotate(Quat::rotX(rake),Vec3(x,(i==0||i==3)?-.051f:0,0));
}
inline Vec3 window(Vec3 center) { return center+rotate(Quat::rotX(rake),Vec3(0,-.028f,0)); }
inline Vec3 clock(float g) { return {.366f,g+.736f,.375f}; }
inline Vec3 gate(float g) { return {0,g+.415f,.017f}; }
inline Vec3 selector(int gear) { return {0,0,gear<0?.028f:gear>0?-.028f:0}; }
}
namespace stallion {
constexpr float rake=.25f, sweep=2.34f, rpmMax=8000.f, speedMax=160.f*1.609344f;
constexpr float screenRake=.260f, auxRake=.24f;
inline Vec3 gear(Vec3 readout) { return readout+rotate(Quat::rotX(rake),Vec3(0,-.037f,0)); }
inline Vec3 aux(float g,int i) { return {(i?1:-1)*.0352f,g+.799f,.378f}; }
inline Vec3 screen(float g) { return {0,g+.693f,.356f}; }
inline Vec3 gate(float g) { return {0,g+.579f,.142f}; }
inline Vec3 selector(int gear) { return {0,0,gear<0?.019f:gear>0?-.019f:0}; }
}
namespace falke {
constexpr float rake=.253f, sweep=2.34f, speedMax=360.f, rpmMax=8000.f;
constexpr float screenRake=.19f;
inline Vec3 screen(float g) { return {0,g+.854f,.164f}; }
inline Vec3 gear(Vec3 speed) { return speed+rotate(Quat::rotX(rake),Vec3(0,-.031f,0)); }
}
namespace luft75 {
constexpr float rake=.226f, sweep=2.35f, rpmMax=8000.f, speedMax=300.f;
// Five separate instrument cans have staggered heights, so the main
// scales remain visible inside the rim at the existing driver's eye.
inline Vec3 gauge(Vec3 tach,int i) {
    const int k=std::abs(i);
    return tach+rotate(Quat::rotX(rake),Vec3(i*(k==2?.080f:.1f),k==2?-.076f:k?-.018f:0,0));
}
inline Vec3 gear(Vec3 tach) { return tach+rotate(Quat::rotX(rake),Vec3(0,-.027f,0)); }
inline Vec3 boot(float g) { return {0,g+.408f,-.073f}; }
inline Vec3 slot(int gear) {
    if(!gear)return Vec3();
    if(gear<0)return {-.038f,0,.022f};
    return {((gear-1)/2-1)*.020f,0,(gear%2?1.f:-1.f)*.022f};
}
}
// Monarque: the three gauges and the console clock share one tapered
// pointer mesh. Only the pivot, scale and rotation change at runtime.
namespace monarque {
constexpr float rake=.248f, sweep=2.285f, spacing=.117f;
constexpr float speedMax=420.f, rpmMax=9000.f, psMax=1200.f;
constexpr float consoleTilt=.437f;
inline Vec3 clock(float ground) { return {0,ground+.829f,.742f}; }
inline Vec3 gear(Vec3 tach) { return tach+rotate(Quat::rotX(rake),Vec3(0,-.031f,0)); }
}
constexpr float kVorticeRake=.205f;
constexpr float kVorticeSweep=2.38f;
constexpr float kVorticeMaxRpm=9000.f;
constexpr float kVorticeScreenRake=.953f;
inline Vec3 vorticeScreen(float floor) { return {.001f,floor+.603f,.634f}; }
constexpr float kFluxRake=.254f;
constexpr float kFluxSweep=2.31f;
constexpr float kTempestaRake=.29f;
constexpr float kTempestaSweep=2.42f;
constexpr int kTempestaMaxRpm=9000;
constexpr float kFiammaRake=.165f;
constexpr float kFiammaSweep=2.42f;
constexpr int kFiammaMaxRpm=9000;
constexpr int kFiammaLeds=10;
constexpr float kMeridianRake=.212f;
constexpr float kMeridianSweep=1.17f;
constexpr int kMeridianLeds=12;
constexpr float kMeridianConsoleTilt=.18f;
inline Vec3 meridianConsole(float ground) { return {.016f,ground+.462f,.525f}; }
inline Vec3 meridianLed(int i) {
    return {(.5f*(kMeridianLeds-1)-i)*.0105f,.097f,.013f};
}
// Hub-local coordinates of the light strip in the carbon rim.
inline Vec3 fiammaLed(int i) { return {(.5f*(kFiammaLeds-1)-i)*.0099f,.150f,.019f}; }
constexpr float kRivieraRake=.275f;
constexpr float kRivieraSweep=2.36f;
constexpr float kGateSpacing=.024f;
constexpr float kGateThrow=.032f;
inline Vec3 rivieraGate(float floor) { return {-.029f,floor+.441f,.177f}; }
// Existing six-speed transmission with reverse to the left of first.
inline Vec3 rivieraSlot(int gear) {
    if(!gear) return {kGateSpacing*.5f,0,0};
    if(gear<0) return {-1.5f*kGateSpacing,0,kGateThrow};
    return {((gear-1)/2-.5f)*kGateSpacing,0,(gear%2?1.f:-1.f)*kGateThrow};
}
void buildDashGlyph(int code, SimpleMeshData& out);
struct GaugeScale { int speed, rpm; };
inline GaugeScale gaugeScale(CarKind kind) {
    kind=vehicleFamily(kind);
    if(commercialCab(kind)) return {160,5000};
    if(kind==CarKind::Van || kind==CarKind::SUV) return {200,5000};
    if(kind==CarKind::Sports || kind==CarKind::Muscle) return {320,8000};
    if(kind==CarKind::EV) return {240,16000};
    return {240,8000};
}
void buildCityModel(CarKind kind, const ChassisSpec& spec, const Vec3& paint,
                    bool detailed, CityModel& out, const std::string& assetRoot = {});
// A front door of that model, body space, shut: what a hand and a foot need of it.
struct CityDoor {
    Vec3  grip, pull, sill;         // the handle outside, the one inside, the top of the sill
    float hingeZ = 0.0f, rearZ = 0.0f;
    float floorY = 0.0f;            // the carpet
    float roofY = 1.0e6f;           // under the roof; far up on the open car
    float roofX = 0.0f;             // its edge, from the middle of the car
};
CityDoor cityDoor(CarKind kind, const ChassisSpec& spec, bool left);
void buildCityWheel(float radius, float width, bool detailed, SimpleMeshData& out,
                    CarKind kind = CarKind::Hatchback);
void buildCityCaliper(float radius, float width, CarKind kind, SimpleMeshData& out);

// The shell: the hull, the fender arches and the greenhouse frame. Everything
// that is welded on and stays.
void buildShell(const ChassisSpec& s, const Vec3* wheelLocal, const Vec3& paint,
                SimpleMeshData& out);

// Chrome that is not paint: bumpers' extra bars, the grille, the spear, the
// headlight bezels. Drawn with the metal material so it actually mirrors.
void buildChrome(const ChassisSpec& s, SimpleMeshData& out);

// One bolted-on panel, in body space, around the geometry the damage model
// gave it. `pivot` comes back as the point it swings or falls from.
void buildPanel(const ChassisSpec& s, int panelId, const PanelGeom& g, const Vec3& paint,
                SimpleMeshData& out, Vec3& pivot);

// One window, as a patch of the greenhouse lifted clear of it.
void buildPane(const ChassisSpec& s, int glassId, SimpleMeshData& out);

// One lamp: a lens set into a dark housing. Its own mesh rather than part of
// the shell, because a lamp is emissive until the moment somebody breaks it.
void buildLamp(const ChassisSpec& s, const LampGeom& g, SimpleMeshData& out);

void buildWheel(float radius, float width, SimpleMeshData& out);
void buildSteeringWheel(float radius, SimpleMeshData& out, CarKind kind = CarKind::Sports);

} // namespace CarBody
} // namespace pm
