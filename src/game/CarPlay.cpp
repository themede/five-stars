#include "CarPlay.h"
#include "../world/LandHeight.h"
#include "CrashCar.h"
#include "RouteDriver.h"
#include "../world/Highway.h"
#include "CarBody.h"
#include "CarCockpit.h"
#include "CarAsset.h"
#include "../world/Water.h"
#include "../world/StreetWater.h"
#include "../render/MeshBuilder.h"
#include "../weapon/Ballistics.h"
#include <cmath>
#include <algorithm>

namespace pm {


// ================================ setup =====================================
CarPlay::CarPlay(bool newCar, const std::string& vehicle) : m_crash(newCar ? new CrashCar : nullptr), m_named(vehicle), m_car(m_crash ? m_crash->car() : m_own) {}
CarPlay::~CarPlay() = default;

bool CarPlay::init(Renderer& gfx, CarKind kind, const Vec3& groundPos, float yaw) {
    m_gfx = &gfx;
    m_kind = kind;
    m_customPaint = false;
    m_paint = carPaint(kind);
    if (m_crash) {
        m_namedFor = kind;
        if (!m_crash->make(&gfx, m_named, kind, m_error, m_paint, m_assetRoot, groundPos, yaw)) return false;
    } else {
        m_stock = carSetup(kind);
        const CarSetup now = tunedSetup(m_stock, parts[(int)kind].on);
        m_car.init(now.pt, now.ch, true);
        m_car.place(groundPos, yaw);
    }
    buildMeshes(gfx);
    m_loc.evaluate(m_car);
    return m_crash || m_shell.valid() || m_assetBody.valid();
}

void CarPlay::buildMeshes(Renderer& gfx) {
    releaseMeshes();
    m_screen = Windscreen();
    if (m_crash) fitScreen();
    rebuildCockpit();

    Vec3 wheelLocal[WheelCount];
    for (int i = 0; i < WheelCount; ++i) wheelLocal[i] = m_car.wheelRestLocal(i);

    // The damage model is set up first: it owns where the panels and the panes
    // are, and the meshes are built around ITS geometry rather than a second
    // copy of the same numbers.
    m_dmg.init(m_car.spec, wheelLocal, 0xDA11A6E0u);
    m_baseDrag = m_car.spec.dragArea;
    for (int i = 0; i < PanelCount; ++i) m_panelPiece[i] = -1;
    for (int i = 0; i < WheelCount; ++i) m_wheelPiece[i] = -1;

    const Vec3 paint = m_customPaint ? m_paint : carPaint(m_kind);
    if (!m_customPaint) m_paint = paint;
    SimpleMeshData d;
    Vec3 pivot;

    m_useAsset = false;
    m_assetWheels = false;
    CarAsset asset;
    std::string aerr;
    const std::string path = carAssetPath(m_kind, m_assetRoot);
    if (!m_crash && !path.empty() && loadCarAsset(path, m_car.spec, asset, aerr) && asset.valid() && !asset.starterMesh) {
        m_useAsset = m_assetBody.create(gfx, asset.body, Vec3());
        if (m_useAsset && asset.hasWheels) {
            m_assetWheels = true;
            for (int i = 0; i < WheelCount; ++i) {
                m_assetWheel[i] = gfx.createSimpleMesh(asset.wheel[i].verts, asset.wheel[i].idx);
                m_assetWheelFit[i] = asset.wheelFit[i];
            }
            m_wheelMesh = gfx.createSimpleMesh(asset.wheel[0].verts, asset.wheel[0].idx);
        }
    }

    if (!m_useAsset) {
        CarBody::CityModel model;
        CarBody::buildCityModel(m_kind,m_car.spec,paint,true,model,m_assetRoot);
        if (m_crash) {
            // Its seats are the shell's. Of the old cabin only the dash is wanted.
            const Vec3 hub = cockpitFor(m_car.spec.cgHeight, m_car.spec.cabinClearance(), m_car.spec.bodyWidth, true, m_car.spec.cabForward).wheelHub;
            std::vector<uint32_t> dash;
            for (size_t t = 0; t + 2 < model.cabin.idx.size(); t += 3) {
                bool ahead = true;
                for (int k = 0; k < 3; ++k) {
                    const Vec3 at = model.cabin.verts[model.cabin.idx[t + (size_t)k]].pos - hub;
                    ahead &= at.z > -0.02f && at.z < 0.55f && at.y > -0.35f && at.y < 0.10f && std::fabs(at.x + hub.x) < 0.42f * m_car.spec.bodyWidth;
                }
                if (ahead) for (int k = 0; k < 3; ++k) dash.push_back(model.cabin.idx[t + (size_t)k]);
            }
            model.cabin.idx.swap(dash);
        }
        m_interiorMesh = gfx.createSimpleMesh(model.cabin.verts,model.cabin.idx);
        if (!m_crash && !model.fixedGlass.idx.empty())
            m_fixedGlass = gfx.createSimpleMesh(model.fixedGlass.verts,model.fixedGlass.idx);
        m_displayMesh = gfx.createSimpleMesh(model.glow.verts,model.glow.idx);
        m_needleMesh = gfx.createSimpleMesh(model.needle.verts,model.needle.idx);
        for (int i=0;i<2;++i) m_dial[i] = model.dial[i];
        m_readout=model.readout;
        m_live=m_crash?CabinLive():std::move(model.live);
        if(!m_crash && !model.lever.idx.empty())
            m_gearLever=gfx.createSimpleMesh(model.lever.verts,model.lever.idx);
        if (!m_crash && !model.steering.idx.empty()) {
            m_steerMesh=gfx.createSimpleMesh(model.steering.verts,model.steering.idx);
            m_importedSteering=true;
        }
        for(int code=0;code<CarBody::kDashGlyphs;++code) {
            CarBody::buildDashGlyph(code,d);
            m_glyph[code]=gfx.createSimpleMesh(d.verts,d.idx);
        }

        // The new car has its own body, and only wants the dash and the rim.
        if (!m_crash) {
        m_shell.create(gfx,model.shell,Vec3());
        m_chrome.create(gfx,model.metal,Vec3());
        for (int i = 0; i < PanelCount; ++i) {
            pivot = m_dmg.panelGeom(i).pivot;
            if (i==PanelDoorL || i==PanelDoorR) {
                // The front wing can shorten a door on a short wheelbase.
                // Hinge at the actual leading edge of its outer skin.
                pivot.z = model.panel[i].verts.front().pos.z;
                for (const auto& v : model.panel[i].verts) pivot.z=std::max(pivot.z,v.pos.z);
                pivot.x = (i==PanelDoorL ? -.49f : .49f)*m_car.spec.bodyWidth;
            }
            m_panelMesh[i].create(gfx,model.panel[i],pivot);
        }
        for (int i = 0; i < GlassCount; ++i) {
            m_paneMesh[i].create(gfx,model.glass[i],m_dmg.paneGeom(i).center);
            if (!model.clear[i].idx.empty())
                m_clearMesh[i] = gfx.createSimpleMesh(model.clear[i].verts,model.clear[i].idx);
            if (i == GlassWindscreen) m_screen.fit(model.clear[i].verts, model.clear[i].idx);
        }
        for (int i = 0; i < LampCount; ++i) {
            m_lampMesh[i].create(gfx,model.lamp[i],m_dmg.lampGeom(i).pos);
        }
        }
    }
    if (!m_assetWheels && !m_crash) {
        CarBody::buildCityWheel(m_car.spec.tyre.radius, m_car.spec.tyre.width, true, d, m_kind);
        m_wheelMesh = gfx.createSimpleMesh(d.verts, d.idx);
        CarBody::buildCityCaliper(m_car.spec.tyre.radius, m_car.spec.tyre.width, m_kind, d);
        m_caliperMesh = gfx.createSimpleMesh(d.verts, d.idx);
    }
    if (!m_steerMesh.indexCount) {
        CarBody::buildSteeringWheel(m_pit.wheelRadius,d,m_kind);
        m_steerMesh = gfx.createSimpleMesh(d.verts, d.idx);
    }
    if (m_crash) {
        SimpleMeshData step;
        MeshBuilder::buildBox(Vec3(0.15f, 0.02f, 0.19f), Vec3(0.10f, 0.10f, 0.11f), step);
        m_tread = gfx.createSimpleMesh(step.verts, step.idx);
    }
}

void CarPlay::releaseMeshes() {
    m_shell.release();
    m_chrome.release();
    for (int i = 0; i < PanelCount; ++i) m_panelMesh[i].release();
    for (int i = 0; i < GlassCount; ++i) { m_paneMesh[i].release(); m_clearMesh[i].release(); }
    for (int i = 0; i < LampCount; ++i) m_lampMesh[i].release();
    m_assetBody.release();
    for (int i = 0; i < WheelCount; ++i) m_assetWheel[i].release();
    m_wheelMesh.release();
    m_caliperMesh.release();
    m_steerMesh.release();
    m_tread.release();
    m_gearLever.release();
    m_importedSteering=false;
    m_live=CabinLive();
    m_interiorMesh.release();
    m_fixedGlass.release();
    m_displayMesh.release();
    m_needleMesh.release();
    for(auto& glyph:m_glyph) glyph.release();
    m_useAsset = false;
    m_assetWheels = false;
}

void CarPlay::repair() {
    m_dmg.reset();
    if (m_crash) { m_crash->repair(); return; }
    for (int i = 0; i < PanelCount; ++i) {
        m_panelPiece[i] = -1;
        m_panelMesh[i].thaw();
    }
    for (int i = 0; i < WheelCount; ++i) {
        m_wheelPiece[i] = -1;
        m_car.setTyreInflation(i, 1.0f);
        m_car.setWheelCamber(i, 0.0f);
        m_car.setWheelLost(i, false);
    }
    m_car.spec.dragArea = m_baseDrag;
    refreshMeshes();
}

void CarPlay::fitParts() {
    if (m_crash) return;
    m_car.retune(tunedSetup(m_stock, partsHere().on));
    m_baseDrag = m_car.spec.dragArea;
    m_car.spec.dragArea = m_baseDrag * m_dmg.dragScale();
}

void CarPlay::rebuildCockpit() {
    const ChassisSpec& s = m_car.spec;
    m_pit = cockpitFor(s.cgHeight, s.cabinClearance(), s.bodyWidth, true, s.cabForward);
    m_cabinShift = Vec3();
    if (m_crash) {
        // Behind the rim this body has, and under its roof: a tall man sitting
        // up is 0.92 m from the seat to the top of his hair.
        m_cabinShift = m_crash->rimAt() - m_pit.wheelHub;
        m_cabinShift.y = std::min(m_cabinShift.y, m_crash->roof() - 0.92f - m_pit.hip.y);
        m_pit.hip += m_cabinShift;
        m_pit.pedal[0] += m_cabinShift;
        m_pit.pedal[1] += m_cabinShift;
        m_pit.wheelHub = m_crash->rimAt();
        m_pit.wheelRadius = m_crash->rimRadius();
    }
    m_loc.bind(s);
}

void CarPlay::setDriverRig(HumanRig* rig, const HumanRig* meshRig) {
    m_rig = rig;
    m_meshRig = meshRig ? meshRig : rig;
    if (!rig) return;
    m_seated.init(rig);
    m_entry.init(rig);
    m_seatScratch.init(rig->skel);
    m_beside.init(rig);
    m_besidePose.init(rig->skel);
    m_driverPose.init(rig->skel);
}

// How far the rim is turned. Roughly 300 degrees lock to lock, which is what
// makes the hands visibly work rather than twitch.
static const float kRimLock = 2.6f;

static float rimSteerNorm(const Vehicle& car) {
    const float maxLock = car.spec.steerMax > 1.0e-4f ? car.spec.steerMax : 1.0e-4f;
    return clampf(car.steerAngle() / maxLock, -1.0f, 1.0f);
}
static float rimAngle(const Vehicle& car) { return rimSteerNorm(car) * kRimLock; }

Mat4 CarPlay::steeringMatrix() const {
    const Quat rot = m_car.rotation() * m_pit.wheelRot * SeatedPose::rimTurn(rimAngle(m_car));
    const Vec3 pos = m_car.position() + rotate(m_car.rotation(), m_pit.wheelHub);
    return matFromQuatPos(rot, pos);
}

void CarPlay::release() {
    releaseMeshes();
    if (m_crash) m_crash->release();
    m_gfx = nullptr;
}

void CarPlay::setPaint(const Vec3& rgb) {
    m_paint = rgb;
    m_customPaint = true;
    if (m_crash) { m_crash->paint(m_gfx, rgb); return; }
    if (m_gfx) buildMeshes(*m_gfx);
}

void CarPlay::setKind(CarKind k) {
    m_walk.stop();
    if (!m_driving) m_entry.reset();
    const Vec3 p = m_car.position();
    const float yaw = quatYawOf(m_car.rotation());
    m_kind = k;
    m_look = nullptr;
    m_customPaint = false;
    m_paint = carPaint(k);
    if (m_crash) m_crash->make(m_gfx, k == m_namedFor ? m_named : std::string(), k, m_error, m_paint, m_assetRoot, Vec3(p.x, Land::streetAt(p.x, p.z), p.z), yaw);
    else {
        m_stock = carSetup(k);
        const CarSetup now = tunedSetup(m_stock, parts[(int)k].on);
        m_car.init(now.pt, now.ch, true);
        m_car.place(Vec3(p.x, Land::streetAt(p.x, p.z), p.z), yaw);
    }
    if (m_gfx) buildMeshes(*m_gfx);
    else m_loc.bind(m_car.spec);
    m_loc.evaluate(m_car);
}

void CarPlay::setOwn(CarKind k, const CarSetup& s, const Vec3& ground, float yaw, const Vec3& paint,
                     std::function<void(Renderer&, const CarPlay&, bool)> look) {
    m_walk.stop();
    // Until now it stood in the road for the others: this frame it is still among the things in the way, and no door
    // would open for a car standing inside itself.
    m_movers.erase(std::remove_if(m_movers.begin(), m_movers.end(), [&](const MovingHull& m) {
        const Vec3 q = rotate(conjugate(m.rot), ground - m.center);
        return std::fabs(q.x) < m.half.x && std::fabs(q.z) < m.half.z;
    }), m_movers.end());
    if (m_crash) {                             // the crash engine has bodies of its own: the nearest of them, in this paint
        setKind(k);
        m_crash->place(ground, yaw);
        setPaint(paint);
        return;
    }
    m_kind = k;
    m_customPaint = true;
    m_paint = paint;
    m_stock = s;
    m_curbParts = TuneSet();
    if (!look) parts[(int)k] = TuneSet();      // somebody else's: nobody has put anything into it
    m_car.init(s.pt, s.ch, true);
    m_car.place(ground, yaw);
    if (m_gfx) buildMeshes(*m_gfx);
    else m_loc.bind(m_car.spec);
    repair();
    m_loc.evaluate(m_car);
    m_look = std::move(look);
}
void CarPlay::breakGlass(uint8_t panes) {
    static const int pane[4] = { GlassWindscreen, GlassRear, GlassSideL, GlassSideR };
    for (int i = 0; i < 4; ++i) if (panes >> i & 1) m_dmg.glassGone(pane[i]);
}
void CarPlay::setBlocks(const std::vector<SolidBox>* b) { m_blocks = b; if (m_crash) m_crash->setBlocks(b); else m_car.setBlocks(b); }
void CarPlay::setBarriers(IBarrier* b) { if (m_crash) m_crash->setBarriers(b); else m_car.setBarriers(b); }
void CarPlay::setMovers(const MovingHull* hulls, int count) { m_movers.assign(hulls, hulls + count); if (m_crash) m_crash->setMovers(hulls, count); }
void CarPlay::place(const Vec3& at, float yaw) { if (m_crash) m_crash->place(at, yaw); else m_car.place(at, yaw); }
void CarPlay::push(const Vec3& j, const Vec3& at) { if (m_crash) m_crash->push(j, at); else m_car.addImpulse(j, at); }
const std::vector<BodyImpact>& CarPlay::impacts() const { return m_crash ? m_crash->impacts() : m_car.impacts(); }
float CarPlay::severity() const { return m_crash ? m_crash->severity() : m_dmg.severity(); }

void CarPlay::setGround(const Ground* g) {
    m_ground = g;
    if (m_crash) { m_crash->setGround(g); return; }
    if (g) m_car.setGroundHeightFn(&Ground::heightCb, const_cast<Ground*>(g));
    else   m_car.setGroundHeightFn(nullptr, nullptr);
}

void CarPlay::setDecks(GroundProbe* p) {
    m_decks = p;
    if (p) m_car.setGroundHeightFn(&GroundProbe::cb, p);
}

void CarPlay::attachToWorld(TestWorld& world) {
    m_world = &world;
    m_worldBox = (int)world.boxes.size();
    // Thin metal, so rounds punch through the doors the way they should - the
    // box is refreshed from the real body every frame in update().
    world.addBox(m_car.position(), Vec3(m_car.spec.bodyWidth * 0.5f,
                                        m_car.spec.bodyHeight * 0.5f,
                                        m_car.spec.bodyLength * 0.5f),
                 Surface::ThinMetal);
}

// ================================ frame =====================================
void CarPlay::update(float dt, const CarInput& in, float grip, const Vec3& wind) {
    m_car.setGrip(grip);
    m_car.setWind(wind);
    m_wind = wind;

    if (m_water) {
        const Vec3 p = m_car.position();
        if (m_water->stillDepth(p.x, p.z) > 0.02f) {
            const WaterSample s = m_water->sample(p.x, p.z);
            m_car.setWater(s.height, m_water->settings.density,
                           m_water->transport(p.x, p.z));
        } else {
            m_car.clearWater();
        }
    }

    // Each corner reads the ground it is actually on, so one wheel in the
    // sand and three on the road is four different mu / rolling numbers,
    // not a fudge on the whole car.
    if (m_ground) {
        const Quat q = m_car.rotation();
        const Vec3 o = m_car.position();
        for (int i = 0; i < WheelCount; ++i) {
            const WheelState& w = m_car.wheel(i);
            const Vec3 p = w.contact ? w.contactPoint
                                     : o + rotate(q, m_car.wheelRestLocal(i));
            DeckHit deck;
            const bool onDeck = m_decks && m_decks->decks &&
                                m_decks->decks->below(p.x, p.z, m_decks->refY + m_decks->reach, deck);
            const GroundFeel feel = onDeck ? groundFeel(Surface::Concrete) : m_ground->sample(p.x, p.z).feel;
            m_car.setWheelGrip(i, feel.traction);
            m_car.setWheelRoll(i, feel.roll);
            m_car.setWheelSink(i, feel.sink);
        }
    }

    if (m_street) m_wheelWater.feel(m_car, *m_street, dt);
    else          m_wheelWater.clear(m_car);

    CarInput use = in;
    // Asked to stop to let the driver out.
    if (m_wantOut && m_driving && std::fabs(m_car.speedKmh()) < 2.5f) beginOut();
    if (m_wantOut) {
        use.throttle = use.handbrake = 0.0f;
        use.brake = 1.0f;
        use.gearRequest = kGearKeep;
    }
    if (!m_driving || m_entry.active()) {
        // Nobody at the wheel, or a door still open: the handbrake is on and it
        // stays where it is.
        use = CarInput();
        use.handbrake = 1.0f;
        use.gearRequest = 0;
    }
    // What is wrong with the car reaches the chassis as INPUT and as tyres, not
    // as a fudge on the output: a dying engine is a smaller throttle, a flat is
    // a softer tyre, a bent front is a steering wheel that is no longer
    // straight. The physics never learns that any of it is damage.
    m_brakeLight = damp(m_brakeLight, saturate(use.brake + use.handbrake * 0.7f), 22.0f,
                        std::max(dt, 1.0e-5f));
    if (!m_crash) applyDamage(dt, use);
    // A grille under the surface is a drowned motor. Flooded cabins stay
    // dead until the water has left the bay - the key being on is not a
    // restart.
    if (m_car.intakeWet() || m_car.flood() > 0.22f)
        use.ignition = false;
    if (m_crash) m_crash->update(dt, use);
    else m_car.update(dt, use);
    m_loc.evaluate(m_car);
    const float litres = m_street ? m_wheelWater.push(m_car, *m_street, m_streetWho) : 0.0f;
    m_wet.update(dt, std::fabs(m_car.speed()), litres, m_rain, m_driving);

    if (m_water && m_car.waterFraction() > 0.03f) {
        const Vec3 p = m_car.position();
        const float hy = m_water->heightAt(p.x, p.z);
        const Vec3 at(p.x, hy, p.z);
        const float spd = length(m_car.velocity());
        const float frac = m_car.waterFraction();
        if (m_prevWaterFrac < 0.10f && frac > 0.16f)
            m_water->splash(at, saturate(spd / 9.0f) * frac);
        if (spd > 1.6f)
            m_water->wake(at, m_car.velocity(), frac * saturate(spd / 10.0f), dt);
        if (frac > 0.45f)
            m_water->bubbles(at, m_car.velocity(), frac * 0.35f, dt);
    }
    m_prevWaterFrac = m_car.waterFraction();

    // What the bodywork ran into, in the car's own frame.
    const Quat qInv = conjugate(m_car.rotation());
    for (size_t i = 0; i < m_car.impacts().size(); ++i) {
        const BodyImpact& im = m_car.impacts()[i];
        const Vec3 localPoint = rotate(qInv, im.point - m_car.position());
        const Vec3 localDir = rotate(qInv, im.dir);
        // A glancing blow at speed is a scrape down the flank; a square one is
        // a crash. The normal against the travel direction is what tells them
        // apart, and they leave very different marks.
        const float head = std::fabs(dot(normalizeSafe(m_car.velocity(), im.dir), im.normal));
        if (head < 0.35f) m_dmg.scrape(localPoint, localDir, im.energy);
        else              m_dmg.impact(localPoint, localDir, im.energy, im.radius);
    }

    // Sliding along a wall below the crash threshold never made an impact, so
    // it used to leave the paint alone. The contact list is that slide.
    for (size_t i = 0; i < m_car.contacts().size(); ++i) {
        const BodyContact& c = m_car.contacts()[i];
        if (c.kind != BodyContactKind::Scrape || c.energy < 80.0f) continue;
        const Vec3 localPoint = rotate(qInv, c.point - m_car.position());
        const Vec3 localDir = rotate(qInv, c.dir);
        m_dmg.scrape(localPoint, localDir, c.energy);
    }

    // The acceleration the body inside actually feels, smoothed so one stiff
    // suspension step does not throw the driver around.
    if (dt > 1.0e-5f) {
        const Vec3 raw = (m_car.velocity() - m_prevVel) * (1.0f / dt);
        m_accel = dampV(m_accel, clampLength(raw, 30.0f), 14.0f, dt);
    }
    m_prevVel = m_car.velocity();

    poseDriver(dt, use);

    // A hanging door swings on the acceleration the car has just measured, so
    // this has to come after it, not next to the impacts that tore it loose.
    if (m_crash) {
        // The door in the driver's hand is the shell's to turn.
        const float open = m_entry.doorAngle();
        m_crash->door(true, m_leftDoor ? open : 0.0f);
        m_crash->door(false, m_leftDoor ? 0.0f : open);
        m_crash->rim(m_pit.wheelRot * SeatedPose::rimTurn(rimAngle(m_car)));
        m_crash->lights(m_lightsOn, m_brakeLight > 0.25f);
        if (m_gfx) m_crash->upload(*m_gfx);
    } else {
        m_dmg.update(dt, rotate(qInv, m_accel), std::fabs(m_car.speed()));
        drainDamageEvents();
        refreshMeshes();
    }

    updateEffects(dt);

    if (m_world && m_worldBox >= 0 && m_worldBox < (int)m_world->boxes.size()) {
        const SolidBox h = hull();
        m_world->boxes[m_worldBox].mn = h.center - h.half;
        m_world->boxes[m_worldBox].mx = h.center + h.half;
    }
}

SolidBox CarPlay::hull() const {
    // The trace world only has axis aligned boxes, so the bodywork is the
    // box that contains the car whichever way it is pointing.
    const MovingHull h = bodyHull();
    const Vec3 x = rotate(h.rot, Vec3(h.half.x, 0, 0));
    const Vec3 y = rotate(h.rot, Vec3(0, h.half.y, 0));
    const Vec3 z = rotate(h.rot, Vec3(0, 0, h.half.z));
    const Vec3 ext(std::fabs(x.x) + std::fabs(y.x) + std::fabs(z.x),
                   std::fabs(x.y) + std::fabs(y.y) + std::fabs(z.y),
                   std::fabs(x.z) + std::fabs(y.z) + std::fabs(z.z));
    SolidBox b;
    b.center = h.center;
    b.half = ext;
    return b;
}

MovingHull CarPlay::bodyHull() const {
    const ChassisSpec& s = m_car.spec;
    const float boxY = (s.bodyHeight + s.groundClearance) * 0.5f - s.cgHeight;
    MovingHull h;
    h.center = m_car.position() + rotate(m_car.rotation(), Vec3(0.0f, boxY, 0.0f));
    h.half = Vec3(s.bodyWidth * 0.5f,
                  (s.bodyHeight - s.groundClearance) * 0.5f,
                  s.bodyLength * 0.5f);
    h.rot = m_car.rotation();
    h.vel = m_car.velocity();
    h.angVel = m_car.angularVel();
    h.mass = s.mass;
    return h;
}

// ================================ damage ====================================
// Everything the damage model knows, turned into things the chassis already
// understood before any of this existed.
void CarPlay::applyDamage(float dt, CarInput& use) {
    for (int i = 0; i < WheelCount; ++i) {
        m_car.setTyreInflation(i, m_dmg.tyre(i).inflation);
        m_car.setWheelCamber(i, m_dmg.tyre(i).camber);
        m_car.setWheelLost(i, m_dmg.tyre(i).lost);
    }

    // A folded nose and a door standing open are not slippery.
    m_car.spec.dragArea = m_baseDrag * m_dmg.dragScale();

    if (m_dmg.engineDead()) {
        use.throttle = 0.0f;
        use.ignition = false;               // it has stopped, and it stays stopped
    } else {
        use.throttle *= m_dmg.powerScale();
    }

    // A bent front end: the driver holds a correction all the way home.
    if (m_dmg.steerBias() != 0.0f) {
        const float maxLock = std::max(m_car.spec.steerMax, 1.0e-4f);
        use.steer = clampf(use.steer + m_dmg.steerBias() / maxLock, -1.0f, 1.0f);
    }
}

// Where a panel is drawn. The mesh is in body space, so a panel that swings has
// to be taken to its pivot, rotated, and put back - and a panel that has come
// off entirely is taken to its own centre and handed to the debris system's
// transform instead.
Mat4 CarPlay::panelMatrix(int i) const {
    const PanelDamage& p = m_dmg.panel(i);
    const Mat4 body = m_car.bodyMatrix();
    const Vec3 pivot = m_panelMesh[i].pivot();

    // A door the driver is working is opened by their hand, not by the
    // damage hinge. The two never fight: a hanging panel still uses damage.
    const bool entryDoor = p.state == PanelState::Attached &&
                           ((i == PanelDoorL && m_leftDoor) ||
                            (i == PanelDoorR && !m_leftDoor));
    if (entryDoor && m_entry.doorAngle() > 1.0e-4f) {
        const Quat swing = Quat::axisAngle(m_dmg.panelGeom(i).hingeAxis,
                                           m_entry.doorAngle());
        return matTranslate(pivot * -1.0f) * matFromQuatPos(swing, pivot) * body;
    }

    if (p.state == PanelState::Attached || p.hinge <= 1.0e-4f) return body;
    return matTranslate(pivot * -1.0f) * matFromQuatPos(m_dmg.panelSwing(i), pivot) * body;
}

void CarPlay::drainDamageEvents() {
    if (m_dmg.events().empty()) return;
    const Quat q = m_car.rotation();
    const Vec3 origin = m_car.position();

    for (size_t e = 0; e < m_dmg.events().size(); ++e) {
        const DamageEvent& ev = m_dmg.events()[e];
        switch (ev.type) {
        case DamageEventType::PanelLost: {
            const int i = ev.index;
            if (i < 0 || i >= PanelCount) break;
            m_panelMesh[i].freeze();            // it keeps the dents it left with
            if (!m_debris) break;

            // It leaves with the car's velocity plus whatever the hinge or the
            // impact was doing to it - which is why a bumper knocked off at
            // speed stays with the car for a moment before falling behind.
            const PanelGeom& g = m_dmg.panelGeom(i);
            const Vec3 worldCenter = origin + rotate(q, g.center);
            DebrisPiece piece;
            piece.pos = worldCenter;
            piece.rot = q;
            piece.half = Vec3(std::max(g.half.x, 0.03f), std::max(g.half.y, 0.03f),
                              std::max(g.half.z, 0.03f));
            piece.mass = g.mass;
            piece.restitution = 0.12f;
            piece.friction = 0.66f;
            piece.kind = (i == PanelMirrorL || i == PanelMirrorR) ? DebrisKind::Trim
                                                                 : DebrisKind::Panel;
            piece.source = i;
            piece.meshId = i;          // this one is drawn by us, not as a box
            piece.life = 40.0f;
            piece.vel = m_car.velocity() + rotate(q, ev.dir) * clampf(ev.value, 0.5f, 6.0f) +
                        Vec3(0.0f, 0.6f, 0.0f);
            piece.angVel = Vec3(rnd01() - 0.5f, rnd01() - 0.5f, rnd01() - 0.5f) * 7.0f;
            m_panelPiece[i] = m_debris->spawn(piece);
            break;
        }
        case DamageEventType::WheelLost: {
            const int i = ev.index;
            if (i < 0 || i >= WheelCount || !m_debris) break;
            // The wheel leaves at the speed that corner was travelling, which is
            // why one torn off in a spin goes somewhere interesting.
            const WheelState& w = m_car.wheel(i);
            DebrisPiece piece;
            piece.pos = w.pos;
            piece.rot = w.rot;
            piece.half = Vec3(m_car.spec.tyre.width * 0.5f, m_car.spec.tyre.radius,
                              m_car.spec.tyre.radius);
            piece.mass = 22.0f;
            piece.restitution = 0.38f;          // rubber, unlike a door
            piece.friction = 0.75f;
            piece.kind = DebrisKind::Panel;
            piece.source = PanelCount + i;      // not a panel, do not draw it as one
            piece.meshId = PanelCount + i;
            piece.life = 40.0f;
            piece.vel = m_car.velocity() + cross(m_car.angularVel(), w.pos - m_car.position()) +
                        Vec3(0.0f, 1.2f, 0.0f);
            piece.angVel = rotate(m_car.rotation(), Vec3(w.omega * 0.6f, 0.0f, 0.0f)) +
                           Vec3(rnd01() - 0.5f, rnd01() - 0.5f, rnd01() - 0.5f) * 3.0f;
            m_wheelPiece[i] = m_debris->spawn(piece);
            break;
        }
        case DamageEventType::LampBroken: {
            const int i = ev.index;
            if (i < 0 || i >= LampCount || !m_debris) break;
            const LampGeom& lg = m_dmg.lampGeom(i);
            // A handful of lens fragments, thrown the way the lamp faces.
            m_debris->spawnShards(origin + rotate(q, lg.pos),
                                  rotate(q, Vec3(lg.half.x, 0.0f, 0.0f)),
                                  rotate(q, Vec3(0.0f, lg.half.y, 0.0f)),
                                  rotate(q, Vec3(0.0f, 0.0f, signf(lg.pos.z))),
                                  1.8f, 10, lerp(lg.color, Vec3(1, 1, 1), 0.5f));
            break;
        }
        case DamageEventType::GlassShattered: {
            const int i = ev.index;
            if (i < 0 || i >= GlassCount || !m_debris) break;
            const PaneGeom& pg = m_dmg.paneGeom(i);
            // The shards start where the pane was, in world space, and they are
            // thrown along its own normal: a side window sprays sideways.
            m_debris->spawnShards(origin + rotate(q, pg.center),
                                  rotate(q, pg.u), rotate(q, pg.v),
                                  rotate(q, pg.normal),
                                  2.2f + saturate(std::fabs(m_car.speed()) / 25.0f) * 3.0f,
                                  34, Vec3(0.72f, 0.82f, 0.86f));
            break;
        }
        default:
            break;
        }
    }
    m_dmg.clearEvents();
}

// How much light each lamp is putting out: 1 while it works and is switched on,
// 0 once it is a hole in the front of the car.
static float lampOutput(const VehicleDamage& dmg, int i, bool headlights, float brake) {
    if (dmg.lamp(i).broken) return 0.0f;
    if (dmg.lampGeom(i).head) return headlights ? 1.0f : 0.0f;
    // Tail lights: a glow with the lights on, and the full lamp under braking,
    // which is the one lamp on a car that answers the controls.
    return std::max(headlights ? 0.30f : 0.0f, brake);
}

int CarPlay::collectLights(PunctualLight* out, int maxOut) const {
    if (!out || maxOut <= 0) return 0;
    const Quat q = m_car.rotation();
    const Vec3 o = m_car.position();
    int n = 0;
    for (int i = 0; i < LampCount && n < maxOut; ++i) {
        const float lit = lampOutput(m_dmg, i, m_lightsOn, m_brakeLight);
        if (lit <= 0.01f) continue;
        const LampGeom& lg = m_dmg.lampGeom(i);
        Vec3 at = o + rotate(q, lg.pos), way = rotate(q, lg.dir);
        if (m_crash && !m_crash->lamp(lg.head, i == LampHeadL || i == LampTailL, at, way)) continue;
        // A brake light is SEEN in daylight, it does not light anything: twenty
        // watts of red against the sun. So the lens still glows in the draw,
        // but the lamp only casts once it is dark enough to matter.
        if (!lg.head && !m_lightsOn) continue;
        PunctualLight p;
        // Cast from a little way in front of the lens, or the beam lights the
        // bodywork it is bolted to more than the road.
        p.position = at + way * 0.12f;
        p.direction = way;
        p.color = lg.color;
        p.intensity = lg.intensity * lit;
        p.range = lg.range;
        p.innerDeg = lg.outerDeg * (lg.head ? 0.15f : 0.45f);      // a bright middle, or the ground at the bumper burns
        p.outerDeg = lg.outerDeg;
        p.castsShadow = lg.head;
        out[n++] = p;
    }
    return n + exhaust.lights(out + n, maxOut - n);
}

void CarPlay::refreshMeshes() {
    if (!m_gfx) return;
    const DentField& f = m_dmg.dents();
    m_assetBody.refresh(*m_gfx, f);
    m_shell.refresh(*m_gfx, f);
    m_chrome.refresh(*m_gfx, f);
    for (int i = 0; i < PanelCount; ++i) {
        if (m_dmg.panel(i).state == PanelState::Detached) continue;
        m_panelMesh[i].refresh(*m_gfx, f);
    }
    // A lamp housing follows the fold it is sitting in - a headlight that has
    // been pushed into the wing should not stay square while the wing is not.
    for (int i = 0; i < LampCount; ++i) m_lampMesh[i].refresh(*m_gfx, f);
    // Glass does not dent. It is either in the frame or it is on the road, so
    // the panes are never re-lofted - only drawn or not drawn.
}

bool CarPlay::containsPoint(const Vec3& worldPos, float margin) const {
    const ChassisSpec& s = m_car.spec;
    const Vec3 local = rotate(conjugate(m_car.rotation()), worldPos - m_car.position());
    const float yLo = -s.cgHeight - margin;
    const float yHi = -s.cgHeight + s.bodyHeight + margin;
    return std::fabs(local.x) <= s.bodyWidth * 0.5f + margin &&
           std::fabs(local.z) <= s.bodyLength * 0.5f + margin &&
           local.y >= yLo && local.y <= yHi;
}

bool CarPlay::takeBullet(const Vec3& worldPos, const Vec3& worldDir, float energy) {
    if (!containsPoint(worldPos, 0.30f)) return false;
    if (m_crash) { m_crash->bullet(worldPos, worldDir, energy); return true; }
    const Quat qi = conjugate(m_car.rotation());
    m_dmg.bullet(rotate(qi, worldPos - m_car.position()), rotate(qi, worldDir), energy);
    drainDamageEvents();
    refreshMeshes();
    return true;
}

bool CarPlay::takeBlast(const Vec3& worldCenter, float energy, float radius) {
    if (!containsPoint(worldCenter, radius)) return false;
    if (m_crash) { m_crash->blast(worldCenter, energy, radius); return true; }
    const Quat qi = conjugate(m_car.rotation());
    m_dmg.blast(rotate(qi, worldCenter - m_car.position()), energy, radius);
    drainDamageEvents();
    refreshMeshes();
    return true;
}

// ========================== rubber and smoke ================================
// `WheelState::skid` is already the answer to "is this patch past its limit",
// so neither of these is a driving effect bolted on top - they are the tyre
// model drawing itself. Ring buffers mean old rubber and old smoke fade out on
// their own and nothing ever grows without bound.
float CarPlay::rnd01() {
    m_rng = m_rng * 1664525u + 1013904223u;
    return (float)((m_rng >> 8) & 0xFFFFFF) / 16777216.0f;
}

void CarPlay::updateEffects(float dt) {
    if (m_marks.empty()) m_marks.resize(180);

    for (int i = 0; i < WheelCount; ++i) {
        const WheelState& w = m_car.wheel(i);
        const Vec3 p = w.contactPoint + Vec3(0.0f, 0.012f, 0.0f);
        // Water keeps the tread cool: a wet slide leaves a faint line and no
        // smoke, one through a puddle leaves nothing.
        const float wet = std::max(m_wetRoad, saturate(m_car.wheelWater(i) / 1.5f));
        if (!w.contact || w.skid < 0.30f || m_car.wheelWater(i) > 1.0f) { m_marking[i] = false; m_smokeTimer[i] = 0.0f; continue; }

        // ---- marks ----
        if (!m_marking[i]) {
            m_lastMark[i] = p;
            m_marking[i] = true;
        } else if (lengthXZ(p - m_lastMark[i]) >= 0.10f) {
            Mark& m = m_marks[m_markNext];
            m_markNext = (m_markNext + 1) % (int)m_marks.size();
            m.a = m_lastMark[i];
            m.b = p;
            m.life = 1.0f;
            m.strength = saturate(w.skid) * (1.0f - 0.75f * wet);
            m_lastMark[i] = p;
        }

        // ---- smoke ----
        // Rate follows how hard the tyre is being abused, so a gentle slide
        // wisps and a burnout boils.
        if (w.skid < 0.55f || wet > 0.45f) continue;
        // More of them and thinner the faster it goes, each somewhere along the way of
        // this frame: a trail and not a string of balls.
        const float going = length(m_car.velocity()), thin = 1.0f / (1.0f + 0.05f * going);
        m_smokeTimer[i] += dt * std::max(w.skid - 0.4f, std::min(0.02f * going, 0.35f)) * (46.0f + 7.0f * std::min(going, 28.0f));
        while (m_smokeTimer[i] >= 1.0f) {
            m_smokeTimer[i] -= 1.0f;
            CarExhaust::Puff puff;
            puff.pos = p - m_car.velocity() * (dt * rnd01()) + Vec3((rnd01() - 0.5f) * 0.18f, 0.05f, (rnd01() - 0.5f) * 0.18f);
            // Thrown backwards out of the contact patch, then it rises.
            puff.vel = m_car.velocity() * (going > 3.0f ? 0.18f * rnd01() : -0.10f) + Vec3((rnd01() - 0.5f) * 1.1f, 0.25f + rnd01() * 0.5f, (rnd01() - 0.5f) * 1.1f);
            puff.col = Vec3(0.60f, 0.61f, 0.645f) * (0.90f + 0.16f * rnd01());
            puff.life = 1.4f + rnd01() * 1.5f;
            puff.from = 0.12f + 0.010f * std::min(going, 25.0f); puff.to = 0.80f + 0.80f * rnd01();
            puff.alpha = 0.30f * thin * saturate((w.skid - 0.45f) * 2.2f);
            puff.rise = 0.45f; puff.windy = 0.45f;
            puff.rnd = rnd01();
            exhaust.puff(puff);
        }
    }

    // Steam out of a burst radiator, then oil smoke, then whatever is burning.
    // White from the water, grey from the oil, black from what burns.
    const float boil = m_dmg.smokeRate();
    if (boil > 0.01f) {
        const bool fire = m_dmg.onFire();
        const float steam = saturate((0.45f - m_dmg.radiator()) / 0.45f), oil = saturate((0.60f - m_dmg.engineHealth()) / 0.60f);
        const Vec3 colour = fire ? Vec3(0.045f, 0.042f, 0.040f) : (Vec3(0.88f, 0.89f, 0.91f) * steam + Vec3(0.20f, 0.20f, 0.21f) * oil) / std::max(steam + oil, 0.01f);
        m_engineSmoke += dt * boil * (m_dmg.onFire() ? 30.0f : 10.0f);
        const Quat q = m_car.rotation();
        const Vec3 vent = m_dmg.panelGeom(PanelHood).center + Vec3(0.0f, 0.05f, 0.0f);
        while (m_engineSmoke >= 1.0f) {
            m_engineSmoke -= 1.0f;
            CarExhaust::Puff puff;
            puff.pos = m_car.position() + rotate(q, vent) + Vec3((rnd01() - 0.5f) * 0.5f, 0.0f, (rnd01() - 0.5f) * 0.4f);
            // It leaves with the car and then goes straight up, which is what
            // makes a smoking car look like it is still moving under its own
            // steam rather than trailing a smoke machine.
            puff.vel = m_car.velocity() * 0.28f +
                       Vec3((rnd01() - 0.5f) * 0.5f, 1.1f + rnd01() * 1.5f,
                            (rnd01() - 0.5f) * 0.5f);
            puff.col = colour * (0.9f + 0.2f * rnd01());
            puff.life = 1.8f + rnd01() * 1.7f;
            puff.from = 0.16f; puff.to = 0.9f + 0.6f * rnd01() + (fire ? 0.5f : 0.0f);
            puff.alpha = fire ? 0.62f : 0.42f;
            puff.rise = 0.9f; puff.drag = 1.3f; puff.windy = 0.5f;
            puff.rnd = rnd01();
            exhaust.puff(puff);
        }
    } else {
        m_engineSmoke = 0.0f;
    }

    for (size_t i = 0; i < m_marks.size(); ++i)
        m_marks[i].life = std::max(m_marks[i].life - dt / 16.0f, 0.0f);

    // What comes out at the back. The engine's own count of bangs lights the flames.
    const Engine& eng = m_car.pt().engine();
    const EngineAudio& heard = eng.audio();
    ExhaustEngine e;
    e.id = 1; e.kind = m_kind;
    e.pos = m_car.position(); e.vel = m_car.velocity(); e.rot = m_car.rotation(); e.cg = m_car.spec.cgHeight;
    e.revs = heard.rpmNorm; e.throttle = std::max(heard.throttle, 0.0f); e.load = heard.load; e.boost = heard.boost;
    e.coolant = eng.coolantC(); e.firing = eng.running(); e.cranking = eng.cranking(); e.pops = heard.pops;
    exhaust.feed(e);
}

void CarPlay::drawEffects(Renderer& gfx) {
    bool anyMark = false;
    for (size_t i = 0; i < m_marks.size() && !anyMark; ++i) anyMark = m_marks[i].life > 0.0f;
    if (anyMark) {
        const float halfW = m_car.spec.tyre.width * 0.34f;
        gfx.lineClear();
        for (size_t i = 0; i < m_marks.size(); ++i) {
            const Mark& m = m_marks[i];
            if (m.life <= 0.0f) continue;
            const float a = m.life * m.life * m.strength * 0.8f;
            // Three lines across the tread: one would be a scratch, three read
            // as a tyre's worth of rubber.
            const Vec3 side = normalizeSafe(cross(Vec3(0, 1, 0), m.b - m.a), Vec3(1, 0, 0)) * halfW;
            for (int k = -1; k <= 1; ++k) {
                const Vec3 o = side * (float)k;
                gfx.line(m.a + o, m.b + o, Vec3(0.03f, 0.03f, 0.035f), a);
            }
        }
        gfx.lineFlush(true);
    }

    exhaust.draw(gfx);
}

// ================================ player ====================================
bool CarPlay::nearDoor(const Vec3& feet, float* outDist) const {
    // From anywhere beside the car: the walk to the door is part of getting in.
    const Vec3 q = rotate(conjugate(m_car.rotation()), feet - m_car.position());
    const float x = std::max(std::fabs(q.x) - 0.5f * m_car.spec.bodyWidth, 0.0f);
    const float z = std::max(std::fabs(q.z) - 0.5f * m_car.spec.bodyLength, 0.0f);
    const float d = std::sqrt(x * x + z * z);
    if (outDist) *outDist = d;
    return d < 2.2f;
}

Doorway CarPlay::makeDoorway(bool leftSide) const {
    Doorway d;
    const ChassisSpec& s = m_car.spec;
    const Quat q = m_car.rotation();
    const Vec3 o = m_car.position();
    auto W = [&](const Vec3& local) { return o + rotate(q, local); };

    CarBody::CityDoor door;
    Vec3 hinge, axis(0, leftSide ? 1.0f : -1.0f, 0);
    float open = 1.10f;
    bool there = true;
    if (m_crash) there = m_crash->doorway(leftSide, door, hinge, axis, open) && !m_crash->doorOff(leftSide);
    if (!m_crash || (!there && door.hingeZ == 0.0f)) {
        const int pid = leftSide ? PanelDoorL : PanelDoorR;
        door = CarBody::cityDoor(m_kind, s, leftSide);
        hinge = m_dmg.panelGeom(pid).pivot;
        axis = m_dmg.panelGeom(pid).hingeAxis;
        if (!m_crash) there = m_dmg.panel(pid).state != PanelState::Detached;
        else door.roofY = 1.0e6f;               // a bus: nothing is known of its frame
    }
    const float side = leftSide ? -1.0f : 1.0f;
    const Vec3 stand = W(Vec3(door.grip.x + side * 0.42f, -s.cgHeight, door.grip.z - 0.30f));
    d.groundY = m_decks ? m_decks->height(stand.x, stand.z) : m_ground ? m_ground->heightAt(stand.x, stand.z) : o.y - s.cgHeight;
    if (m_decks) {
        d.ground = &GroundProbe::cb;
        d.groundUser = m_decks;
    } else if (m_ground) {
        d.ground = &Ground::heightCb;
        d.groundUser = const_cast<Ground*>(m_ground);
    }
    d.standSpot = Vec3(stand.x, d.groundY, stand.z);
    d.bodyRot = q;
    d.leftSide = leftSide;
    d.hinge = W(hinge);
    d.hingeAxis = normalizeSafe(rotate(q, axis), Vec3(0, 1, 0));
    d.handleOuter = W(door.grip);
    d.handleInner = W(door.pull);
    d.sill = W(Vec3(door.sill.x, door.sill.y, m_pit.hip.z));
    d.floorY = W(Vec3(door.sill.x, door.floorY, m_pit.hip.z)).y;
    d.doorLen = hinge.z - door.rearZ;
    if (d.floorY - d.groundY > 0.62f) d.treadY = d.groundY + 0.48f * (d.floorY - d.groundY);
    if (door.roofY < 1.0e5f) {
        d.roofY = W(Vec3(side * door.roofX, door.roofY, m_pit.hip.z)).y;
        d.roofIn = std::fabs(door.grip.x) - door.roofX;
        d.roofGrab = W(Vec3(side * door.roofX, door.roofY, m_pit.hip.z));
    } else d.roofGrab = W(Vec3(door.sill.x, door.pull.y + 0.2f, m_pit.hip.z));
    d.openAngle = there ? std::min(open, std::min(m_doorRoom, reachableOpening(d))) : 0.0f;
    return d;
}

void CarPlay::poseDriver(float dt, const CarInput& use) {
    if (!m_rig) {
        if (!m_driverBones.empty()) m_driverBones.clear();
        return;
    }

    const Quat q = m_car.rotation();
    const Vec3 o = m_car.position();
    SeatRig sr;
    sr.bodyRot = q;
    sr.hip = o + rotate(q, m_pit.hip);
    sr.wheelHub = o + rotate(q, m_pit.wheelHub);
    sr.wheelRot = q * m_pit.wheelRot;
    sr.wheelRadius = m_pit.wheelRadius;
    sr.pedal[0] = o + rotate(q, m_pit.pedal[0]);
    sr.pedal[1] = o + rotate(q, m_pit.pedal[1]);
    sr.steerAngle = rimAngle(m_car);
    sr.steerNorm = rimSteerNorm(m_car);
    sr.throttle = saturate(use.throttle);
    sr.brake = saturate(use.brake + use.handbrake);
    sr.accel = m_accel;
    sr.grip = m_fingers;
    sr.elbows = true;
    // Entry blends onto the real seated pose, so the two cannot share a
    // buffer: writing the seat into the output and then blending onto itself
    // is a teleport with extra steps.
    // Nor into the last pose of the climb while handOver() lets go of it.
    Pose& seat = m_driving && !m_entry.active() ? m_driverPose : m_seatScratch;
    m_seated.update(sr, dt, seat);

    if (m_entry.active()) {
        // By the far door the seat beside it comes first.
        SeatRig by = sr;
        EntryVia via;
        if (!m_leftDoor) {
            const Vec3 over = rotate(q, Vec3(-2.0f * m_pit.hip.x, 0, 0));
            by.hip += over;
            by.pedal[0] = o + rotate(q, Vec3(-m_pit.hip.x - 0.11f, m_pit.pedal[0].y + 0.06f, m_pit.pedal[0].z - 0.06f));
            by.pedal[1] = o + rotate(q, Vec3(-m_pit.hip.x + 0.11f, m_pit.pedal[0].y + 0.06f, m_pit.pedal[0].z - 0.02f));
            by.wheel = false;
            by.footPitch = 0.1f;
            by.throttle = by.brake = 0.0f;
            m_beside.update(by, dt, m_besidePose);
            via.rig = &by;
            via.seated = &m_besidePose;
        }
        m_entry.update(dt, makeDoorway(m_leftDoor), sr, m_seatScratch, m_driverPose, via);
        m_driving = m_entry.inSeat();
        if (!m_entry.active() && !m_driving) m_handOver = 0.26f;
        // The car goes from under somebody beside it: they let go of it, or are
        // thrown if it went at any speed.
        const float speed = length(m_car.velocity());
        if (m_entry.canWalkOff() && speed > 0.45f && m_entry.cancel()) {
            m_handOver = 0.26f;
            m_thrown = speed > 1.6f;
        }
    } else if (m_entry.doorAngle() > 0.0f) {
        Pose none;
        m_entry.update(dt, makeDoorway(m_leftDoor), sr, seat, none);
    }

    if (m_driving || m_entry.active()) {
        const float meshScale = (m_meshRig && m_meshRig->scale > 0.01f)
                              ? m_rig->scale / m_meshRig->scale : 1.0f;
        m_driverPose.skinningMatrices(m_meshRig->skel, meshScale, m_driverBones);
    } else if (!m_driverBones.empty()) {
        m_driverBones.clear();
    }
}

bool CarPlay::enter() {
    if (m_driving || m_entry.active()) return false;
    if (m_car.speedKmh() > 6.0f) return false;      // not onto a moving car
    m_driving = true;
    m_leftDoor = true;
    m_walk.stop();
    return true;
}

namespace { constexpr float kDoorEnough = 0.62f; }  // radians a body gets through

bool CarPlay::noDoors() const {
    CarBody::CityDoor d;
    Vec3 h, a;
    float o;
    return m_crash && !m_crash->doorway(true, d, h, a, o) && !m_crash->doorway(false, d, h, a, o);
}

Vec3 CarPlay::busDoor() const {
    const ChassisSpec& s = m_car.spec;
    float z = 0.5f * s.bodyLength - 1.5f;
    if (m_crash) {
        const VehicleDef& def = m_crash->hybrid().def;
        float front = -1.0e6f;
        for (const PartDef& part : def.parts)
            if (part.kind == PartKind::SlideDoor && part.side > 0) front = std::max(front, def.toBody(part.center).z);
        if (front > -1.0e5f) z = front;
    }
    Vec3 p = m_car.position() + rotate(m_car.rotation(), Vec3(0.5f * s.bodyWidth + 0.45f, -s.cgHeight, z));
    if (m_ground) p.y = m_ground->heightAt(p.x, p.z);
    return p;
}

bool CarPlay::beginBoard(const Vec3& feet) {
    if (m_driving || m_entry.active() || m_walk.on()) return false;
    if (std::fabs(m_car.speedKmh()) > 6.0f) return false;
    if (!m_rig) {
        m_driving = true;
        return true;
    }
    const NearSolids near_ = around();
    const Vec3 half(0.5f * m_car.spec.bodyWidth, 0, 0.5f * m_car.spec.bodyLength);
    if (noDoors())
        return m_walk.plan(feet, busDoor(), m_car.position(), quatYawOf(m_car.rotation()), half, near_);
    for (const bool left : { true, false }) {
        m_doorRoom = 2.0f;
        const Doorway d = makeDoorway(left);
        if (d.openAngle > 0.05f) {
            m_doorRoom = near_.doorRoom(d);
            if (m_doorRoom < kDoorEnough) continue;
        }
        if (!near_.free(d.standSpot, 0.20f)) continue;
        if (!m_walk.plan(feet, d.standSpot, m_car.position(), quatYawOf(m_car.rotation()), half, near_)) continue;
        m_leftDoor = left;
        return true;
    }
    return false;
}

Vec3 CarPlay::approach(float dt, const CharacterState& who, const Pose& pose, int& gait) {
    if (!m_walk.on()) return Vec3();
    if (std::fabs(m_car.speedKmh()) > 6.0f) { m_walk.stop(); return Vec3(); }
    const Vec3 dir = m_walk.steer(dt, who.pos, gait);
    if (m_walk.lost()) { m_walk.stop(); return Vec3(); }
    if (!m_walk.there()) return dir;
    m_walk.stop();
    m_handOver = 0.0f;
    if (noDoors()) { m_driving = true; return Vec3(); }
    m_entry.beginEnter(makeDoorway(m_leftDoor), who.pos, who.yaw, &pose, who.velocity, !m_leftDoor);
    return Vec3();
}

void CarPlay::cancelBoard() {
    if (m_walk.on()) { m_walk.stop(); return; }
    if (m_entry.active() && m_entry.cancel()) m_handOver = 0.26f;
}

bool CarPlay::leave() {
    if (!m_driving) return false;
    if (m_wantOut) { m_wantOut = false; return false; }
    m_wantOut = true;                       // update() starts it once the car stands
    return true;
}

void CarPlay::beginOut() {
    m_wantOut = false;
    if (!m_rig || noDoors()) {
        m_outAt = noDoors() ? busDoor() : m_car.doorPoint(true);
        putOut();
        m_steppedOut = true;
        m_outTold = false;
        return;
    }
    // The driver's door, the other if that one is blocked, and if both are the
    // one that gives more: nobody is ever shut in.
    if (!m_entry.active()) {
        float room[2] = { 0, 0 };
        for (int i = 0; i < 2; ++i) {
            m_doorRoom = 2.0f;
            const Doorway d = makeDoorway(i == 0);
            room[i] = d.openAngle < 0.05f ? 2.0f : around().doorRoom(d);
            const Vec3 out = d.standSpot + rotate(m_car.rotation(), Vec3(0, 0, 0.35f));
            if (!around().free(out, 0.18f)) room[i] *= 0.4f;
        }
        m_leftDoor = room[0] >= kDoorEnough || room[0] >= room[1];
        m_doorRoom = std::max(m_leftDoor ? room[0] : room[1], kDoorEnough);
    }
    const Pose now = m_driverPose;
    m_entry.beginExit(makeDoorway(m_leftDoor), &now, !m_leftDoor && !m_entry.active());
    m_driving = false;
}

Vec3 CarPlay::putOut() {
    const Vec3 spot = m_car.doorPoint(m_leftDoor);
    m_driving = m_wantOut = m_thrown = false;
    m_handOver = 0.0f;
    m_walk.stop();
    m_entry.reset();
    return spot;
}

bool CarPlay::consumeThrown(Vec3& vel) {
    if (!m_thrown) return false;
    m_thrown = false;
    vel = m_car.velocity();
    return true;
}

void CarPlay::handOver(float dt, Pose& pose) {
    if (m_handOver <= 0.0f || !m_rig) return;
    blendBodies(*m_rig, pose, m_driverPose, smoothstep01(m_handOver / 0.26f), pose);
    m_handOver -= dt;
}

CharacterState CarPlay::cameraState() const {
    CharacterState cs;
    const Vec3 p = m_car.position();
    // The arm expects feet level: the street, or the bridge the car is on.
    cs.pos = Vec3(p.x, m_decks ? std::max(p.y - m_car.spec.cgHeight, 0.0f) : 0.0f, p.z);
    cs.yaw = quatYawOf(m_car.rotation());
    cs.velocity = Vec3(m_car.velocity().x, 0.0f, m_car.velocity().z);
    cs.speed = lengthXZ(cs.velocity);
    cs.maxSpeed = 60.0f;
    // The camera widens the FOV and lets the arm out with speedNorm. A car
    // reaches 30 m/s where the character tops out at 6, so the scale is its own.
    cs.speedNorm = saturate(cs.speed / 30.0f);
    cs.angVel = m_car.angularVel().y;
    cs.accelFwd = 0.0f;
    return cs;
}

// ================================ render ====================================
// The hands, digits and lamps of a cabin that describes its own, CabinLive.h.
void CarPlay::drawLive(Renderer& gfx, const Mat4& body, float clockHours) const {
    using R = CabinLive::Reads;
    using W = CabinLive::Writes;
    using T = CabinLive::Tells;
    const Engine& engine = m_car.pt().engine();
    const float kmh = std::fabs(m_car.speedKmh()), rpm = m_car.out().engineRpm;
    const float fuel = 1.f - saturate(engine.fuelUsedL() / std::max(1.f, m_live.tank));
    auto read = [&](R what) {
        switch (what) {
        case R::Kmh:        return kmh;
        case R::Mph:        return kmh / 1.609344f;
        case R::Rpm:        return rpm;
        case R::Coolant:    return engine.coolantC();
        case R::Fuel:       return fuel;
        case R::Boost:      return engine.boostBar() / std::max(.01f, engine.spec().boostMax);
        case R::Kilowatts:  return std::max(0.f, engine.powerOutKW());
        case R::Horsepower: return std::max(0.f, engine.powerOutKW()) / .74569987f;
        case R::Throttle:   return engine.throttle();
        case R::Brake:      return m_brakeLight;
        default:            return 0.f;
        }
    };
    for (const auto& h : m_live.hands) {
        float angle;
        if (h.reads == R::Hour12)      angle = CarBody::clockHandAngle(clockHours, 12.f);
        else if (h.reads == R::Minute) angle = CarBody::clockHandAngle(clockHours, 1.f);
        else angle = lerpf(h.sweepFrom, h.sweepTo, saturate((read(h.reads) - h.lo) / (h.hi - h.lo)));
        gfx.drawStatic(m_needleMesh, matScale(Vec3(h.width, h.length, 1)) * matFromQuatPos(h.rot * Quat::rotZ(angle), h.at) * body, h.tint, false);
    }
    auto glyph = [&](int code, const Vec3& at, const Quat& rot, float size, const Vec3& tint) {
        gfx.drawStatic(m_glyph[code], matScale(Vec3(size)) * matFromQuatPos(rot, at) * body, tint, false);
    };
    for (const auto& t : m_live.texts) {
        // The driver faces +Z, so his right is +X; digits are laid from the right.
        auto place = [&](float x) { return t.at + rotate(t.rot, Vec3(x, 0, 0)); };
        if (t.writes == W::Gear) {
            const int gear = m_car.out().gear;
            glyph(gear < 0 ? 11 : gear == 0 ? 10 : std::min(gear, 9), t.at, t.rot, t.size, gear < 0 ? Vec3(1.f, .44f, .06f) : t.tint);
            continue;
        }
        if (t.writes == W::Clock) {
            const int minutes = int(std::fmod(clockHours + 24.f, 24.f) * 60.f);
            for (int i = 0; i < 4; ++i) {
                const int v = i < 2 ? minutes / 60 : minutes % 60;
                glyph(i % 2 ? v % 10 : v / 10, place(((float)i - 1.5f) * t.pitch + (i < 2 ? -.18f : .18f) * t.pitch), t.rot, t.size, t.tint);
            }
            continue;
        }
        const float shown = t.writes == W::Kmh ? kmh : t.writes == W::Mph ? kmh / 1.609344f : t.writes == W::Rpm ? std::floor(rpm / 50.f) * 50.f :
                            t.writes == W::Coolant ? engine.coolantC() : t.writes == W::Percent ? fuel * 100.f : fuel * 420.f;
        int v = std::clamp(int(shown + .5f), 0, 9999), n = v > 999 ? 4 : v > 99 ? 3 : v > 9 ? 2 : 1;
        for (int i = 0; i < n; ++i, v /= 10) glyph(v % 10, place((.5f * (float)(n - 1) - (float)i) * t.pitch), t.rot, t.size, t.tint);
    }
    for (const auto& l : m_live.lamps) {
        const bool lit = l.tells == T::Lights ? m_lightsOn : l.tells == T::Brake ? m_brakeLight > .15f :
                         l.tells == T::Abs ? m_car.absWorking() : m_car.tcsWorking() || m_car.escWorking();
        if (!lit) continue;
        const Vec3 tint = l.tells == T::Lights ? Vec3(.1f, 1, .45f) : l.tells == T::Brake ? Vec3(1, .04f, .01f) : Vec3(1.f, .44f, .06f);
        glyph(12 + int(l.tells), l.at, l.rot, l.size, tint);
    }
    for (const auto& b : m_live.bars) {
        const float value = read(b.reads);
        const Mat4 frame = b.onWheel ? steeringMatrix() : body;
        for (int i = 0; i < b.count; ++i) {
            const float t = b.count > 1 ? (float)i / (float)(b.count - 1) : 0.f;
            const float at = lerpf(b.lo, b.hi, ((float)i + .5f) / (float)b.count);
            const Vec3 tint = value < at ? b.off : at >= b.warnAt ? b.warn : b.tint;
            // The bar glyph is one wide, one high, from its left end.
            const Vec3 p = lerp(b.from, b.to, t) - rotate(b.rot, Vec3(b.size.x, 0, 0));
            gfx.drawStatic(m_glyph[CarBody::kRpmBar], matScale(Vec3(2 * b.size.x, 2 * b.size.y, 1)) * matFromQuatPos(b.rot, p) * frame, tint, false);
        }
    }
}

void CarPlay::drawInstruments(Renderer& gfx, const Mat4& body, float clockHours) const {
    if (m_live.on) { drawLive(gfx, body, clockHours); return; }
    const Vec3 white(1,1,1);
    const int speed=std::min(999,int(std::fabs(m_car.speedKmh())+.5f));
    const int gear=m_car.out().gear;
    const int digits=speed>99?3:speed>9?2:1;
    const Vec3 icy(.62f,.92f,1.f), amber(1.f,.44f,.06f);
    const float rpm=saturate(m_car.out().engineRpm/std::max(1.f,m_car.pt().engine().spec().redlineRpm));
    if(m_importedSteering && m_kind==CarKind::Shiden) {
        namespace scale=CarBody::shiden;
        const float ground=-m_car.spec.cgHeight;
        const Quat q=Quat::rotX(scale::rake);
        const Vec3 scarlet(1.f,.036f,.010f),lcd(.64f,1.f,.66f);
        auto hand=[&](int index,float angle,float size){
            auto tr=matFromQuatPos(q*Quat::rotZ(angle),scale::pivot(ground,index));
            gfx.drawStatic(m_needleMesh,matScale(Vec3(.65f+.35f*size,size,1))*tr*body,scarlet,false);
        };
        auto angle=[](float t){return scale::sweep*(1-2*saturate(t));};
        hand(0,angle(std::fabs(m_car.speedKmh())/scale::speedMax),.833f);
        hand(1,angle(m_car.out().engineRpm/scale::rpmMax),1);
        float temp=saturate((m_car.pt().engine().coolantC()-40.f)/90.f);
        float used=saturate(m_car.pt().engine().fuelUsedL()/scale::tankLiters);
        hand(2,scale::auxSweep*(1-2*temp),.715f);
        hand(3,PI+scale::auxSweep*(1-2*used),.715f);
        auto digit=[&](int code,Quat rot,Vec3 p,float size,Vec3 tint){
            gfx.drawStatic(m_glyph[code],matScale(Vec3(size))*matFromQuatPos(rot,p)*body,tint,false);
        };
        for(int i=0,v=speed;i<digits;i++,v/=10)
            digit(v%10,q,m_readout+Vec3(.010f*(.5f*(digits-1)-i),0,0),.24f,lcd);
        digit(gear<0?11:gear==0?10:std::min(gear,9),q,scale::window(m_dial[1]),.29f,gear<0?amber:white);
        auto icon=[&](int code,float x,Vec3 tint) {
            digit(code,q,m_dial[1]+rotate(q,Vec3(x,-.011f,0)),.16f,tint);
        };
        if(m_lightsOn)icon(12,-.026f,{.1f,1,.45f});
        if(m_brakeLight>.15f)icon(13,-.014f,scarlet);
        if(m_car.absWorking())icon(14,.014f,amber);
        if(m_car.tcsWorking() || m_car.escWorking())icon(15,.026f,amber);
        const int minutes=int(std::fmod(clockHours+24.f,24.f)*60);
        const Quat panel=scale::fascia();
        for(int i=0;i<4;i++) {
            int value=i<2?minutes/60:minutes%60;
            float x=(i-1.5f)*.012f+(i<2?-.002f:.002f);
            digit(i%2?value%10:value/10,panel,scale::clock(ground)+rotate(panel,Vec3(x,0,0)),.28f,lcd);
        }
        return;
    }
    if(m_importedSteering && m_kind==CarKind::Kairo) {
        namespace scale=CarBody::kairo;
        const float g=-m_car.spec.cgHeight;
        const auto& engine=m_car.pt().engine();
        const Quat q=Quat::rotX(scale::rake);
        const Vec3 pointer(1.f,.038f,.009f),lcd(.64f,1.f,.81f),orange(1,.176f,.038f);
        auto needle=[&](int index,float value,float size) {
            float angle=(index<2?scale::sweep:scale::auxSweep)*(1-2*saturate(value));
            auto tr=matFromQuatPos(q*Quat::rotZ(angle),scale::pivot(g,index));
            gfx.drawStatic(m_needleMesh,matScale(Vec3(.5f+.5f*size,size,1))*tr*body,pointer,false);
        };
        needle(0,m_car.out().engineRpm/scale::rpmMax,1);
        needle(1,std::fabs(m_car.speedKmh())/scale::speedMax,.70f);
        // The simulated turbo provides manifold boost but no oil pressure.
        needle(2,engine.boostBar()/std::max(.01f,engine.spec().boostMax),.35f);
        needle(3,(engine.coolantC()-40.f)/90.f,.409f);
        needle(4,1-engine.fuelUsedL()/scale::tankLiters,.391f);
        auto digit=[&](int code,Quat rot,Vec3 p,float size,Vec3 tint) {
            gfx.drawStatic(m_glyph[code],matScale(Vec3(size))*matFromQuatPos(rot,p)*body,tint,false);
        };
        for(int i=0,v=speed;i<digits;i++,v/=10)
            digit(v%10,q,m_readout+Vec3(.009f*(.5f*(digits-1)-i),0,0),.227f,lcd);
        digit(gear<0?11:gear==0?10:std::min(9,gear),q,scale::window(m_dial[0]),.268f,gear<0?amber:lcd);
        auto icon=[&](int code,float x,Vec3 tint) {
            digit(code,q,m_dial[0]+rotate(q,Vec3(x,-.012f,0)),.156f,tint);
        };
        if(m_lightsOn)icon(12,-.026f,{.1f,1,.45f});
        if(m_brakeLight>.15f)icon(13,-.014f,pointer);
        if(m_car.absWorking())icon(14,.014f,amber);
        if(m_car.tcsWorking() || m_car.escWorking())icon(15,.026f,amber);
        const int minutes=int(std::fmod(clockHours+24.f,24.f)*60);
        const Quat stack=scale::stackRot();
        for(int i=0;i<4;i++) {
            int value=i<2?minutes/60:minutes%60;
            float x=(i-1.5f)*.010f+(i<2?-.002f:.002f);
            digit(i%2?value%10:value/10,stack,scale::clock(g)+rotate(stack,Vec3(x,0,0)),.239f,orange);
        }
        return;
    }
    if(m_importedSteering && m_kind==CarKind::Comet) {
        namespace scale=CarBody::comet;
        const float ground=-m_car.spec.cgHeight;
        const Quat q=Quat::rotX(scale::rake);
        const Vec3 orange(1,.09f,.024f),ivory(.92f,.85f,.68f);
        auto hand=[&](Vec3 p,float angle,float size,Vec3 tint) {
            auto tr=matFromQuatPos(q*Quat::rotZ(angle),p);
            gfx.drawStatic(m_needleMesh,matScale(Vec3(.52f+.48f*size,size,1))*tr*body,tint,false);
        };
        auto angle=[](float value){return scale::sweep*(1-2*saturate(value));};
        hand(m_dial[0],angle(std::fabs(m_car.speedKmh())/scale::speedMax),1,orange);
        hand(m_dial[1],angle(m_car.out().engineRpm/scale::rpmMax),1,orange);
        float temp=saturate((m_car.pt().engine().coolantC()-40.f)/90.f);
        float fuel=1.f-saturate(m_car.pt().engine().fuelUsedL()/scale::tankLiters);
        hand(scale::pivot(ground,0),1.012f*(1-2*temp),.566f,orange);
        hand(scale::pivot(ground,3),1.012f*(1-2*fuel),.566f,orange);
        Vec3 clock=scale::clock(ground);
        hand(clock,CarBody::clockHandAngle(clockHours,12.f),.52f,ivory);
        hand(clock+rotate(q,Vec3(0,0,-.0008f)),CarBody::clockHandAngle(clockHours,1.f),.85f,ivory);
        auto digit=[&](int code,Vec3 p,float size,Vec3 tint){
            gfx.drawStatic(m_glyph[code],matScale(Vec3(size))*matFromQuatPos(q,p)*body,tint,false);
        };
        for(int i=0,v=speed;i<digits;i++,v/=10)
            digit(v%10,m_readout+Vec3(.010f*(.5f*(digits-1)-i),0,0),.24f,ivory);
        digit(gear<0?11:gear==0?10:std::min(gear,9),scale::window(m_dial[1]),.267f,gear<0?amber:ivory);
        auto icon=[&](int code,int dial,float x,Vec3 tint){
            digit(code,m_dial[dial]+rotate(q,Vec3(x,-.012f,0)),.15f,tint);
        };
        if(m_lightsOn)icon(12,0,-.0175f,{.1f,1,.45f});
        if(m_brakeLight>.15f)icon(13,0,.0175f,orange);
        if(m_car.absWorking())icon(14,1,-.0175f,amber);
        if(m_car.tcsWorking() || m_car.escWorking())icon(15,1,.0175f,amber);
        return;
    }
    if(m_importedSteering && m_kind==CarKind::Stallion) {
        namespace scale=CarBody::stallion;
        const float ground=-m_car.spec.cgHeight;
        const Quat q=Quat::rotX(scale::rake);
        const Vec3 pointer(1,.044f,.012f);
        auto hand=[&](Vec3 p,Quat tilt,float angle,float size) {
            auto tr=matFromQuatPos(tilt*Quat::rotZ(angle),p);
            gfx.drawStatic(m_needleMesh,matScale(Vec3(.52f+.48f*size,size,1))*tr*body,pointer,false);
        };
        auto angle=[](float value){return scale::sweep*(1-2*saturate(value));};
        hand(m_dial[1],q,angle(m_car.out().engineRpm/scale::rpmMax),1);
        hand(m_dial[0],q,angle(std::fabs(m_car.speedKmh())/scale::speedMax),1);
        const float temp=m_car.pt().engine().coolantC();
        const float hp=std::max(0.f,m_car.pt().engine().powerOutKW()/.74569987f);
        const Quat aux=Quat::rotX(scale::auxRake);
        hand(scale::aux(ground,0),aux,1.045f*(1-2*saturate((temp-40)/90)),.382f);
        hand(scale::aux(ground,1),aux,1.045f*(1-2*saturate(hp/800)),.382f);
        auto digit=[&](int code,Quat tilt,Vec3 p,float size,Vec3 tint){
            gfx.drawStatic(m_glyph[code],matScale(Vec3(size))*matFromQuatPos(tilt,p)*body,tint,false);
        };
        for(int i=0,v=speed;i<digits;i++,v/=10)
            digit(v%10,q,m_readout+Vec3(.013f*(.5f*(digits-1)-i),0,0),.343f,white);
        digit(gear<0?11:gear==0?10:std::min(9,gear),q,scale::gear(m_readout),.324f,gear<0?amber:white);
        auto icon=[&](int code,float x,Vec3 tint){
            digit(code,q,m_readout+rotate(q,Vec3(x,.024f,0)),.159f,tint);
        };
        if(m_lightsOn)icon(12,-.018f,{.1f,1,.45f});
        if(m_brakeLight>.15f)icon(13,-.006f,pointer);
        if(m_car.absWorking())icon(14,.006f,amber);
        if(m_car.tcsWorking() || m_car.escWorking())icon(15,.018f,amber);
        const Quat tilt=Quat::rotX(scale::screenRake);
        auto screen=[&](float x,float y){return scale::screen(ground)+rotate(tilt,Vec3(x,y,-.001f));};
        const int minutes=int(std::fmod(clockHours+24.f,24.f)*60);
        for(int i=0;i<4;i++){
            const int v=i<2?minutes/60:minutes%60;
            digit(i%2?v%10:v/10,tilt,screen(.051f+.008f*i+(i>1?.004f:0),.042f),.187f,icy);
        }
        for(int j=0;j<2;j++){
            int v=std::min(999,int(std::max(0.f,j?temp:hp)+.5f));
            for(int i=0;i<3;i++,v/=10) {
                digit(v%10,tilt,screen((j?.058f:-.043f)-.014f*i,-.006f),.362f,white);
                if(v<10)break;
            }
        }
        if(rpm>.001f)gfx.drawStatic(m_glyph[CarBody::kRpmBar],
            matScale(Vec3(.156f*rpm,.0058f,1))*matFromQuatPos(tilt,screen(-.066f,-.041f))*body,rpm>.94f?pointer:icy,false);
        return;
    }
    if(m_importedSteering && m_kind==CarKind::Falke) {
        namespace scale=CarBody::falke;
        const Quat q=Quat::rotX(scale::rake);
        const Vec3 yellow(1.f,.69f,.017f);
        auto pointer=[&](Vec3 pivot,float value) {
            const float a=scale::sweep*(1.f-2.f*saturate(value));
            gfx.drawStatic(m_needleMesh,matFromQuatPos(q*Quat::rotZ(a),pivot)*body,{1,.06f,.01f},false);
        };
        pointer(m_dial[0],std::fabs(m_car.speedKmh())/scale::speedMax);
        pointer(m_dial[1],m_car.out().engineRpm/scale::rpmMax);
        auto digit=[&](int code,Vec3 p,float size,Vec3 tint){
            gfx.drawStatic(m_glyph[code],matScale(Vec3(size))*matFromQuatPos(q,p)*body,tint,false);
        };
        for(int v=speed,i=0;i<digits;i++,v/=10)
            digit(v%10,m_readout+Vec3(.013f*(.5f*(digits-1)-i),0,0),.35f,white);
        digit(gear<0?11:gear==0?10:std::min(gear,9),scale::gear(m_readout),.347f,yellow);
        auto icon=[&](int id,float x,Vec3 color) {
            digit(id,m_readout+rotate(q,Vec3(x,.029f,0)),.181f,color);
        };
        if(m_lightsOn) icon(12,-.017f,{.13f,1,.5f});
        if(m_brakeLight>.15f) icon(13,-.005f,{1,.04f,.01f});
        if(m_car.absWorking()) icon(14,.005f,amber);
        if(m_car.tcsWorking() || m_car.escWorking()) icon(15,.017f,amber);
        const Quat tilt=Quat::rotX(scale::screenRake);
        auto bar=[&](float value,float y,Vec3 color) {
            if(value<.001f)return;
            Vec3 p=scale::screen(-m_car.spec.cgHeight)+rotate(tilt,Vec3(.025f,y,-.001f));
            gfx.drawStatic(m_glyph[CarBody::kRpmBar],matScale(Vec3(.076f*value,.005f,1))*matFromQuatPos(tilt,p)*body,color,false);
        };
        bar(rpm,.001f,rpm>.95f?Vec3(1,.04f,.01f):yellow);
        bar(saturate(m_car.out().boostBar/2.f),-.031f,icy);
        return;
    }
    if(m_importedSteering && m_kind==CarKind::Luft75) {
        namespace dial=CarBody::luft75;
        const Quat tilt=Quat::rotX(dial::rake);
        const Vec3 vermilion(1,.096f,.016f);
        auto point=[&](Vec3 p,float x,float y,float z=0.f){return p+rotate(tilt,Vec3(x,y,z));};
        auto hand=[&](Vec3 p,float angle,float length,Vec3 color) {
            auto tr=matFromQuatPos(tilt*Quat::rotZ(angle),p);
            gfx.drawStatic(m_needleMesh,matScale(Vec3(.55f+.45f*length,length,1))*tr*body,color,false);
        };
        auto angle=[](float v){return dial::sweep*(1.f-2.f*saturate(v));};
        hand(m_dial[1],angle(m_car.out().engineRpm/dial::rpmMax),1,vermilion);
        hand(m_dial[0],angle(std::fabs(m_car.speedKmh())/dial::speedMax),.824f,vermilion);
        const Vec3 clock=dial::gauge(m_dial[1],2);
        hand(clock,CarBody::clockHandAngle(clockHours,12.f),.36f,white);
        hand(point(clock,0,0,-.0009f),CarBody::clockHandAngle(clockHours,1.f),.57f,white);
        float temperature=saturate((m_car.pt().engine().coolantC()-40.f)/90.f);
        hand(point(dial::gauge(m_dial[1],-1),-.007f,0),2.23f-temperature*1.32f,.54f,vermilion);
        auto digit=[&](int code,Vec3 p,float size,Vec3 color) {
            auto tr=matScale(Vec3(size))*matFromQuatPos(tilt,p);
            gfx.drawStatic(m_glyph[code],tr*body,color,false);
        };
        for(int i=0,v=speed;i<digits;i++,v/=10)
            digit(v%10,m_readout+Vec3(.009f*(.5f*(digits-1)-i),0,0),.229f,white);
        digit(gear<0?11:gear==0?10:std::min(9,gear),dial::gear(m_dial[1]),.283f,gear<0?amber:white);
        Vec3 lamps=dial::gauge(m_dial[1],-1);
        if(m_lightsOn) digit(12,point(lamps,-.007f,.022f),.18f,{.15f,1,.42f});
        if(m_brakeLight>.15f) digit(13,point(lamps,.007f,.022f),.18f,vermilion);
        if(m_car.absWorking()) digit(14,point(lamps,-.007f,-.023f),.18f,amber);
        if(m_car.tcsWorking()||m_car.escWorking()) digit(15,point(lamps,.007f,-.023f),.18f,amber);
        return;
    }
    if(m_importedSteering && m_kind==CarKind::Monarque) {
        namespace scale=CarBody::monarque;
        const Quat q=Quat::rotX(scale::rake);
        auto pointer=[&](Vec3 pivot,Quat tilt,float angle,float length,float width,Vec3 color){
            const auto tr=matFromQuatPos(tilt*Quat::rotZ(angle),pivot);
            gfx.drawStatic(m_needleMesh,matScale(Vec3(width,length,1))*tr*body,color,false);
        };
        auto gauge=[&](Vec3 center,float value,float size) {
            pointer(center,q,scale::sweep*(1-2*saturate(value)),size,size,{.92f,.038f,.009f});
        };
        gauge(m_dial[1],m_car.out().engineRpm/scale::rpmMax,1.f);
        gauge(m_dial[0],std::fabs(m_car.speedKmh())/scale::speedMax,.746f);
        // The original scale is graduated in metric horsepower (PS).
        gauge(m_dial[0]-Vec3(2*scale::spacing,0,0),m_car.pt().engine().powerOutKW()/(.73549875f*scale::psMax),.746f);
        auto digit=[&](int code,Vec3 p,float size,Vec3 color){
            gfx.drawStatic(m_glyph[code],matScale(Vec3(size))*matFromQuatPos(q,p)*body,color,false);
        };
        for(int i=0,v=speed;i<digits;i++,v/=10)
            digit(v%10,m_readout+Vec3(.010f*(.5f*(digits-1)-i),0,0),.257f,white);
        digit(gear<0?11:gear==0?10:std::min(9,gear),scale::gear(m_dial[1]),.347f,gear<0?amber:white);
        auto indicator=[&](int code,float x,Vec3 color) {
            digit(code,m_dial[1]+rotate(q,Vec3(x,-.055f,0)),.188f,color);
        };
        if(m_lightsOn) indicator(12,-.021f,{.12f,1,.45f});
        if(m_brakeLight>.15f) indicator(13,-.007f,{1,.04f,.008f});
        if(m_car.absWorking()) indicator(14,.007f,amber);
        if(m_car.tcsWorking()||m_car.escWorking()) indicator(15,.021f,amber);
        const Vec3 clock=scale::clock(-m_car.spec.cgHeight);
        const Quat slope=Quat::rotX(scale::consoleTilt);
        pointer(clock,slope,CarBody::clockHandAngle(clockHours,12.f),.32f,.88f,white);
        pointer(clock+rotate(slope,Vec3(0,0,-.001f)),slope,CarBody::clockHandAngle(clockHours,1.f),.44f,.57f,white);
        return;
    }
    if(m_importedSteering && m_kind==CarKind::Meridian) {
        const Quat rake=Quat::rotX(CarBody::kMeridianRake);
        auto point=[&](float x,float y) { return m_dial[1]+rotate(rake,Vec3(x,y,0)); };
        auto digit=[&](int code,Vec3 p,float size,Vec3 tint) {
            gfx.drawStatic(m_glyph[code],matScale(Vec3(size))*matFromQuatPos(rake,p)*body,tint,false);
        };
        float angle=CarBody::kMeridianSweep*(1-2*rpm);
        gfx.drawStatic(m_needleMesh,matFromQuatPos(rake*Quat::rotZ(angle),point(0,-.085f))*body,white,false);
        for(int v=speed,i=0;i<digits;i++,v/=10)
            digit(v%10,m_readout+Vec3(.017f*(.5f*(digits-1)-i),0,0),.43f,white);
        digit(gear<0?11:gear==0?10:std::min(9,gear),m_dial[0],.69f,gear<0?amber:white);
        const float boost=saturate(m_car.out().boostBar/2.f);
        if(boost>.001f) {
            auto bar=matScale(Vec3(.049f*boost,.004f,1))*matFromQuatPos(rake,point(-.088f,-.008f));
            gfx.drawStatic(m_glyph[CarBody::kRpmBar],bar*body,icy,false);
        }
        if(m_lightsOn) digit(12,point(-.084f,-.027f),.21f,{.14f,1,.48f});
        if(m_brakeLight>.15f) digit(13,point(-.071f,-.027f),.21f,{1,.08f,.025f});
        if(m_car.absWorking()) digit(14,point(-.058f,-.027f),.21f,amber);
        if(m_car.tcsWorking()||m_car.escWorking()) digit(15,point(-.045f,-.027f),.21f,amber);
        const Quat slant=Quat::rotX(CarBody::kMeridianConsoleTilt);
        const Vec3 console=CarBody::meridianConsole(-m_car.spec.cgHeight);
        int engine=std::clamp(int(m_car.out().engineRpm+.5f),0,9999);
        for(int i=0;i<4 && (!i || engine);i++,engine/=10) {
            const auto p=console+rotate(slant,Vec3(.042f-i*.0135f,.041f,-.017f));
            auto display=matScale(Vec3(.35f))*matFromQuatPos(slant,p);
            gfx.drawStatic(m_glyph[engine%10],display*body,rpm>.94f?amber:white,false);
        }
        if(rpm>.001f) {
            const auto p=console+rotate(slant,Vec3(-.05f,.022f,-.017f));
            auto fill=matScale(Vec3(.10f*rpm,.004f,1))*matFromQuatPos(slant,p);
            gfx.drawStatic(m_glyph[CarBody::kRpmBar],fill*body,rpm>.93f?amber:icy,false);
        }
        const Mat4 wheel=steeringMatrix();
        for(int i=0;i<CarBody::kMeridianLeds && rpm*CarBody::kMeridianLeds>=i+.8f;i++) {
            Vec3 p=CarBody::meridianLed(i)+Vec3(.0038f,0,.0012f);
            auto light=matScale(Vec3(.0076f,.004f,1))*matFromQuatPos(Quat::rotY(PI),p);
            gfx.drawStatic(m_glyph[CarBody::kRpmBar],light*wheel,i<5?Vec3(.1f,1,.27f):i<9?amber:Vec3(1,.03f,.008f),false);
        }
        return;
    }
    if(m_importedSteering && m_kind==CarKind::Fiamma) {
        const Quat rake=Quat::rotX(CarBody::kFiammaRake);
        const float angle=CarBody::kFiammaSweep*(1-2*saturate(m_car.out().engineRpm/CarBody::kFiammaMaxRpm));
        gfx.drawStatic(m_needleMesh,matFromQuatPos(rake*Quat::rotZ(angle),m_dial[1])*body,white,false);
        auto point=[&](float x,float y){return m_dial[1]+rotate(rake,Vec3(x,y,0));};
        auto digit=[&](int code,Vec3 p,float size,Vec3 tint) {
            gfx.drawStatic(m_glyph[code],matScale(Vec3(size))*matFromQuatPos(rake,p)*body,tint,false);
        };
        for(int v=speed,i=0;i<digits;++i,v/=10)
            digit(v%10,m_readout+Vec3(.018f*(.5f*(digits-1)-i),0,0),.46f,white);
        digit(gear<0?11:gear==0?10:std::min(gear,9),m_dial[0],.485f,gear<0?amber:white);
        auto bar=[&](float value,float y,Vec3 tint) {
            if(value<.001f)return;
            Mat4 matrix=matScale(Vec3(.056f*value,.0045f,1))*matFromQuatPos(rake,point(-.123f,y));
            gfx.drawStatic(m_glyph[CarBody::kRpmBar],matrix*body,tint,false);
        };
        bar(rpm,.009f,rpm>.94f?Vec3(1,.025f,.008f):amber);
        bar(saturate(m_car.out().boostBar/2.f),-.018f,icy);
        if(m_lightsOn) digit(12,point(-.115f,-.034f),.202f,{.14f,1,.48f});
        if(m_brakeLight>.15f) digit(13,point(-.101f,-.034f),.202f,{1,.08f,.025f});
        if(m_car.absWorking()) digit(14,point(-.087f,-.034f),.202f,amber);
        if(m_car.tcsWorking() || m_car.escWorking()) digit(15,point(-.073f,-.034f),.202f,amber);
        const Mat4 wheel=steeringMatrix();
        for(int i=0;i<CarBody::kFiammaLeds && rpm>=(i+.8f)/CarBody::kFiammaLeds;i++) {
            Vec3 p=CarBody::fiammaLed(i)+Vec3(.00345f,0,.001f);
            Mat4 light=matScale(Vec3(.0069f,.004f,1))*matFromQuatPos(Quat::rotY(PI),p);
            gfx.drawStatic(m_glyph[CarBody::kRpmBar],light*wheel,i<7?Vec3(1,.033f,.006f):icy,false);
        }
        return;
    }
    if(m_importedSteering && m_kind==CarKind::Tempesta) {
        const Quat rake=Quat::rotX(CarBody::kTempestaRake);
        float angle=CarBody::kTempestaSweep*(1-2*saturate(m_car.out().engineRpm/CarBody::kTempestaMaxRpm));
        gfx.drawStatic(m_needleMesh,matFromQuatPos(rake*Quat::rotZ(angle),m_dial[1])*body,white,false);
        auto display=[&](int code,Vec3 pos,float size,Vec3 tint) {
            auto glyph=matScale(Vec3(size))*matFromQuatPos(rake,pos);
            gfx.drawStatic(m_glyph[code],glyph*body,tint,false);
        };
        for(int v=speed,i=0;i<digits;++i,v/=10)
            display(v%10,m_readout+Vec3(.020f*(.5f*(digits-1)-i),0,0),.53f,white);
        display(gear<0?11:gear==0?10:std::min(gear,9),m_dial[0],.55f,gear<0?amber:white);
        const Vec3 origin=m_dial[1]+rotate(rake,Vec3(.074f,.004f,0));
        if(rpm>.002f) {
            Mat4 fill=matScale(Vec3(.057f*rpm,.005f,1))*matFromQuatPos(rake,origin);
            gfx.drawStatic(m_glyph[CarBody::kRpmBar],fill*body,rpm>.94f?Vec3(1,.04f,0):Vec3(.55f,1,.045f),false);
        }
        auto warning=[&](int code,int slot,Vec3 tint) {
            display(code,origin+rotate(rake,Vec3(.005f+slot*.015f,-.024f,0)),.22f,tint);
        };
        if(m_lightsOn) warning(12,0,{.14f,1,.48f});
        if(m_brakeLight>.15f) warning(13,1,{1,.08f,.025f});
        if(m_car.absWorking()) warning(14,2,amber);
        if(m_car.tcsWorking() || m_car.escWorking()) warning(15,3,amber);
        return;
    }
    if(m_importedSteering && (m_kind==CarKind::Flux || m_kind==CarKind::Riviera)) {
        const bool classic=m_kind==CarKind::Riviera;
        const Quat rake=Quat::rotX(classic?CarBody::kRivieraRake:CarBody::kFluxRake);
        const float sweep=classic?CarBody::kRivieraSweep:CarBody::kFluxSweep;
        const auto limit=CarBody::gaugeScale(m_kind);
        const float values[]={float(speed)/limit.speed,m_car.out().engineRpm/limit.rpm};
        const Vec3 blue(.09f,.65f,1.f);
        for(int i=0;i<2;++i) {
            const float angle=sweep*(1-2*saturate(values[i]));
            auto matrix=matFromQuatPos(rake*Quat::rotZ(angle),m_dial[i]);
            gfx.drawStatic(m_needleMesh,matrix*body,classic?Vec3(1,.087f,.008f):i?blue:white,false);
        }
        auto digit=[&](Vec3 p,int code,float size,Vec3 tint) {
            gfx.drawStatic(m_glyph[code],matScale(Vec3(size))*matFromQuatPos(rake,p)*body,tint,false);
        };
        if(classic) {
            auto point=[&](float x,float y){return m_readout+rotate(rake,{x,y,0});};
            for(int v=speed,i=0;i<digits;++i,v/=10)
                digit(point(.0135f*(.5f*(digits-1)-i),0),v%10,.346f,amber);
            digit(point(0,.056f),gear<0?11:gear==0?10:std::min(gear,9),.36f,amber);
            if(m_lightsOn) digit(point(-.008f,.032f),12,.21f,{.14f,1,.48f});
            if(m_brakeLight>.15f) digit(point(.008f,.032f),13,.21f,{1,.08f,.025f});
            if(m_car.absWorking()) digit(point(-.008f,.077f),14,.21f,amber);
            if(m_car.tcsWorking() || m_car.escWorking()) digit(point(.008f,.077f),15,.21f,amber);
            return;
        }
        for(int v=speed,i=0;i<digits;++i,v/=10)
            digit(m_readout+Vec3(.018f*(.5f*(digits-1)-i),0,0),v%10,.46f,white);
        digit(m_dial[1],gear<0?11:gear==0?10:std::min(gear,9),.43f,gear<0?amber:icy);
        const Vec3 lights=m_readout+Vec3(-.105f,-.007f,-.01f);
        if(m_lightsOn) digit(lights,12,.36f,{.14f,1,.48f});
        if(m_brakeLight>.15f) digit(lights+Vec3(.024f,0,0),13,.34f,{1,.08f,.025f});
        if(m_car.absWorking()) digit(lights+Vec3(0,-.018f,-.005f),14,.29f,amber);
        if(m_car.tcsWorking() || m_car.escWorking()) digit(lights+Vec3(.024f,-.018f,-.005f),15,.29f,amber);
        return;
    }
    if(m_importedSteering && m_kind==CarKind::Vortice) {
        const Quat rake=Quat::rotX(CarBody::kVorticeRake);
        float angle=CarBody::kVorticeSweep*(1-2*saturate(m_car.out().engineRpm/CarBody::kVorticeMaxRpm));
        gfx.drawStatic(m_needleMesh,matFromQuatPos(rake*Quat::rotZ(angle),m_dial[1])*body,white,false);
        auto display=[&](int code,Vec3 pos,float size,Vec3 tint) {
            Mat4 glyph=matScale(Vec3(size))*matFromQuatPos(rake,pos);
            gfx.drawStatic(m_glyph[code],glyph*body,tint,false);
        };
        for(int v=speed,i=0;i<digits;++i,v/=10)
            display(v%10,m_dial[0]+Vec3(.022f*(.5f*(digits-1)-i),0,0),.57f,white);
        display(gear<0?11:gear==0?10:std::min(gear,9),m_readout,.53f,gear<0?amber:white);
        if(rpm>.002f) {
            Vec3 pos=m_readout+rotate(rake,Vec3(.075f,.010f,0));
            Mat4 fill=matScale(Vec3(.068f*rpm,.006f,1))*matFromQuatPos(rake,pos);
            gfx.drawStatic(m_glyph[CarBody::kRpmBar],fill*body,rpm>.94f?Vec3(1,.04f,0):amber,false);
            const Quat screen=Quat::rotX(CarBody::kVorticeScreenRake);
            Vec3 start=CarBody::vorticeScreen(-m_car.spec.cgHeight)+rotate(screen,Vec3(-.062f,-.034f,-.002f));
            Mat4 revs=matScale(Vec3(.124f*rpm,.005f,1))*matFromQuatPos(screen,start);
            gfx.drawStatic(m_glyph[CarBody::kRpmBar],revs*body,rpm>.94f?Vec3(1,.04f,0):amber,false);
        }
        auto warning=[&](int code,int slot,Vec3 tint) {
            display(code,m_readout+rotate(rake,Vec3(.081f+.018f*slot,-.014f,0)),.23f,tint);
        };
        if(m_lightsOn) warning(12,0,{.14f,1,.48f});
        if(m_brakeLight>.15f) warning(13,1,{1,.08f,.025f});
        if(m_car.absWorking()) warning(14,2,amber);
        if(m_car.tcsWorking() || m_car.escWorking()) warning(15,3,amber);
        return;
    }
    auto scale=CarBody::gaugeScale(m_kind);
    const auto& cockpit=cockpitStyle(m_kind);
    float lcd=cockpit.display;
    float readings[] = { m_car.speedKmh()/scale.speed, m_car.out().engineRpm/scale.rpm };
    for (int i=0;i<2;++i) {
        float angle = (.766f-1.532f*saturate(readings[i]))*PI;
        float size=(i?cockpit.tachRadius:cockpit.speedRadius)/.085f;
        Mat4 pivot = matScale(Vec3(size))*matFromQuatPos(Quat::rotZ(angle),m_dial[i]);
        if(cockpit.digital()) {
            float value=saturate(readings[i]);
            if(value<=.001f)continue;
            Vec3 origin=m_dial[i]-Vec3(.066f,0,0);
            Mat4 fill=matScale(Vec3(.132f*value,.007f,1.f))*matTranslate(origin);
            gfx.drawStatic(m_glyph[CarBody::kRpmBar],fill*body,cockpit.light,false);
            continue;
        }
        gfx.drawStatic(m_needleMesh,pivot*body,white,false);
    }
    if(rpm>.002f) {
        Mat4 bar=matScale(Vec3(.234f*rpm*lcd,.007f*lcd,1.f))*matTranslate(m_readout+Vec3(-.117f,.062f,0)*lcd);
        Vec3 colour=rpm>.94f?Vec3(1,.065f,.014f):rpm>.78f?amber:icy;
        gfx.drawStatic(m_glyph[CarBody::kRpmBar],bar*body,colour,false);
    }
    auto draw=[&](int code,float x,float y,float scale,Vec3 tint) {
        Mat4 glyph=matScale(Vec3(scale*lcd))*matTranslate(m_readout+Vec3(x,y,0)*lcd);
        gfx.drawStatic(m_glyph[code],glyph*body,tint,false);
    };
    for(int v=speed,i=0;i<digits;++i,v/=10)
        draw(v%10,-.043f+.038f*(.5f*(digits-1)-i),.012f,1.f,icy);
    draw(gear<0?11:gear==0?10:std::min(gear,9),.082f,.009f,.76f,gear<0?amber:white);
    if(m_lightsOn) draw(12,-.094f,-.052f,.44f,{.14f,1,.48f});
    if(m_brakeLight>.15f) draw(13,-.061f,-.052f,.42f,{1,.08f,.025f});
    if(m_car.absWorking()) draw(14,.059f,-.052f,.38f,amber);
    if(m_car.tcsWorking() || m_car.escWorking()) draw(15,.098f,-.052f,.38f,amber);
}

void CarPlay::draw(Renderer& gfx, bool shadowPass, float clockHours) const {
    if (m_look) { m_look(gfx, *this, shadowPass); return; }
    const Mat4 body = m_car.bodyMatrix();
    if (m_crash) {
        m_crash->draw(gfx, shadowPass);
        for (const bool left : { true, false }) {
            const Doorway d = makeDoorway(left);
            if (!m_tread.indexCount || d.treadY < d.groundY || noDoors()) continue;
            const Quat q = m_car.rotation();
            const float side = left ? -1.0f : 1.0f, rear = d.doorLen;
            // Where evaluateIn puts the outer foot: under the back of the door.
            Vec3 at = rotate(conjugate(q), d.hinge - m_car.position());
            const Vec3 grip = rotate(conjugate(q), d.handleOuter - m_car.position());
            const float hipZ = m_pit.hip.z;
            at = Vec3(grip.x + side * 0.02f, 0.48f * (d.floorY - d.groundY) - m_car.spec.cgHeight - 0.02f,
                      hipZ + std::max(0.05f, at.z - rear + 0.24f - hipZ) + 0.05f);
            // A cab over its axle is climbed by the hub: no plate there.
            bool hub = false;
            for (int i = 0; i < WheelCount; ++i)
                hub |= std::fabs(m_car.wheelRestLocal(i).z - at.z) < m_car.spec.tyre.radius + 0.19f;
            if (hub) continue;
            if (!shadowPass) {
                gfx.setSurface(nullptr);
                gfx.setMaterial(Materials::polymer());
            }
            gfx.drawStatic(m_tread, matTranslate(at) * body, Vec3(1, 1, 1), shadowPass);
        }
        drawCabin(gfx, shadowPass, matTranslate(m_cabinShift) * body, clockHours);
        return;
    }

    if (!shadowPass) {
        Material paint;
        paint.roughness = 0.22f;
        paint.metallic = m_useAsset ? 0.f : .19f;
        paint.vehicleFinish = !m_useAsset;
        paint.clearCoat = true;
        paint.reflectance = 0.52f;
        gfx.setMaterial(paint);
        // Preserve factory lacquer. The generic painted-metal scan includes
        // rust and pitting. Real collision scuffs come from DeformMesh.
        gfx.setSurface(nullptr);
    }
    if (m_useAsset && m_assetBody.valid()) {
        gfx.drawStatic(m_assetBody.gpu(), body, m_customPaint ? m_paint : Vec3(1, 1, 1), shadowPass);
    } else {
        gfx.drawStatic(m_shell.gpu(), body, Vec3(1, 1, 1), shadowPass);
    }

    if (m_chrome.valid()) {
        if (!shadowPass) {
            Material chrome;
            chrome.roughness = 0.14f;
            chrome.metallic = 1.0f;
            chrome.reflectance = 0.92f;
            gfx.setMaterial(chrome);
            gfx.setSurface(nullptr);
        }
        gfx.drawStatic(m_chrome.gpu(), body, Vec3(1, 1, 1), shadowPass);
        if (!shadowPass) {
            Material paint;
            paint.roughness = 0.22f;
            paint.metallic = .19f;
            paint.vehicleFinish = true;
            paint.clearCoat = true;
            paint.reflectance = 0.52f;
            gfx.setMaterial(paint);
            gfx.setSurface(nullptr);
        }
    }

    // The bolted-on panels. Three states, three matrices: on the car, hanging
    // off it, or lying wherever the debris system has put it. An imported
    // body is one piece, so the lofted panels stay off camera.
    for (int i = 0; i < PanelCount && !m_useAsset; ++i) {
        if (!m_panelMesh[i].valid()) continue;
        const PanelState st = m_dmg.panel(i).state;
        if (st == PanelState::Detached) {
            if (!m_debris) continue;
            const int slot = m_panelPiece[i];
            if (slot < 0 || slot >= m_debris->count()) continue;
            const DebrisPiece& pc = m_debris->piece(slot);
            // The slot may have been recycled for somebody else's wreckage.
            if (!pc.active || pc.source != i) continue;
            gfx.drawStatic(m_panelMesh[i].gpu(),
                           matTranslate(m_dmg.panelGeom(i).center * -1.0f) * pc.matrix(),
                           Vec3(1, 1, 1), shadowPass);
        } else {
            int joint = i;
            if (st == PanelState::Attached && (i==PanelMirrorL || i==PanelMirrorR)) {
                int door = i==PanelMirrorL ? PanelDoorL : PanelDoorR;
                if (m_dmg.panel(door).state != PanelState::Detached) joint = door;
            }
            gfx.drawStatic(m_panelMesh[i].gpu(), panelMatrix(joint), Vec3(1, 1, 1), shadowPass);
        }
    }

    if (!shadowPass) gfx.queueGlass(m_fixedGlass, body);
    for (int i = 0; i < GlassCount && !m_useAsset && !shadowPass; ++i) {
        if (m_dmg.glass(i).shattered) continue;
        bool side = i==GlassSideL || i==GlassSideR;
        int door = i==GlassSideL ? PanelDoorL : PanelDoorR;
        if (side && m_dmg.panel(door).state==PanelState::Detached) continue;
        if (m_paneMesh[i].valid()) gfx.drawStatic(m_paneMesh[i].gpu(), side ? panelMatrix(door) : body, Vec3(1, 1, 1), shadowPass);
        gfx.queueGlass(m_clearMesh[i], side ? panelMatrix(door) : body);
    }

    // The lamps. A lit one is emissive and is what the bloom bleeds from; a
    // broken one is the same mesh with nothing behind it, which reads as a
    // socket rather than as a painted-over patch.
    for (int i = 0; i < LampCount; ++i) {
        if (!m_lampMesh[i].valid()) continue;
        const LampGeom& lg = m_dmg.lampGeom(i);
        int bumper = lg.head ? PanelFrontBumper : PanelRearBumper;
        if (m_dmg.panel(bumper).state == PanelState::Detached) continue;
        const float lit = lampOutput(m_dmg, i, m_lightsOn, m_brakeLight);
        if (!shadowPass) {
            Material m;
            m.roughness = m_dmg.lamp(i).broken ? 0.75f : 0.14f;
            m.reflectance = 0.6f;
            m.vehicleFinish = true;
            float running = m_dmg.lamp(i).broken ? 0.f : lg.head ? (vehicleFamily(m_kind)==CarKind::Sports?2.f:1.04f) : .21f;
            m.emissive = std::max(running, lit * (lg.head ? 24.0f : 9.0f));
            gfx.setMaterial(m);
        }
        const Vec3 tint = m_dmg.lamp(i).broken ? Vec3(0.16f, 0.16f, 0.17f)
                                               : lerp(Vec3(1, 1, 1), lg.color, 0.6f);
        gfx.drawStatic(m_lampMesh[i].gpu(), panelMatrix(bumper), tint, shadowPass);
    }

    if (!shadowPass) {
        Material rubber;
        rubber.roughness = 0.88f;
        rubber.vehicleFinish = !m_assetWheels;
        rubber.reflectance = 0.35f;
        gfx.setMaterial(rubber);
        // Kenney wheels already have a rim and a tyre. The rubber scan
        // painted over both and the corner became a black ring.
        gfx.setSurface(m_assetWheels ? nullptr : m_rubberSurf);
    }
    for (int i = 0; i < WheelCount; ++i) {
        // A corner that has let go is drawn by the debris system instead, from
        // the same mesh: a wheel lying on the road is still a wheel.
        if (m_dmg.tyre(i).lost) {
            if (!m_debris) continue;
            const int slot = m_wheelPiece[i];
            if (slot < 0 || slot >= m_debris->count()) continue;
            const DebrisPiece& pc = m_debris->piece(slot);
            if (!pc.active || pc.source != PanelCount + i) continue;
            gfx.drawStatic(m_wheelMesh, pc.matrix(), Vec3(1, 1, 1), shadowPass);
            continue;
        }
        // A flat tyre is a smaller, wider tyre. Squashing it along the world
        // vertical would be more correct and would also rotate with the wheel,
        // so the flat spot would travel around the tread - this reads right
        // from every angle and needs no special case for a spinning wheel.
        const float infl = m_car.tyreInflation(i);
        const float squash = m_car.tyreRadius(i) / std::max(m_car.spec.tyre.radius, 0.01f);
        Mat4 w = m_car.wheelMatrix(i);
        const GpuMesh* mesh = &m_wheelMesh;
        if (m_assetWheels && m_assetWheel[i].indexCount > 0) {
            mesh = &m_assetWheel[i];
            const Vec3 rest = m_car.wheelRestLocal(i);
            const Vec3 live = rotate(conjugate(m_car.rotation()),
                                     m_car.wheel(i).pos - m_car.position());
            const Vec3 vis = m_assetWheelFit[i] + (live - rest);
            const Vec3 world = m_car.position() + rotate(m_car.rotation(), vis);
            w = matFromQuatPos(m_car.wheel(i).rot, world);
        }
        if (infl <= 0.995f)
            w = matScale(Vec3(lerpf(1.22f, 1.0f, infl), squash, squash)) * w;
        gfx.drawStatic(*mesh, w, Vec3(1, 1, 1), shadowPass);
        // Each rear suspension corner carries a pair of tyres on a common hub.
        if(commercialCab(m_kind) && !wheelIsFront(i) && !m_assetWheels) {
            const float shift=(wheelIsLeft(i)?1.f:-1.f)*(m_car.spec.tyre.width+.016f);
            gfx.drawStatic(*mesh,matTranslate(Vec3(shift,0,0))*w,Vec3(1),shadowPass);
        }
        if (m_caliperMesh.indexCount && !shadowPass) {
            // The caliper rides the upright. Cancel only wheel spin, keeping
            // steering, suspension travel, camber and body roll.
            const WheelState& wheel = m_car.wheel(i);
            Mat4 mount = matFromQuatPos(wheel.rot * Quat::rotX(-wheel.spin), wheel.pos);
            gfx.drawStatic(m_caliperMesh, mount, Vec3(1), false);
        }
    }

    drawCabin(gfx, shadowPass, body, clockHours);
}

// The crash engine's car brings its own windscreen, as built.
void CarPlay::fitScreen() {
    m_screen = Windscreen();
    const VehicleShell& s = m_crash->shell();
    for (int i = 0, slot = s.slot("windscreen"); i < s.pieceCount(); ++i) {
        const ShellPiece& p = s.piece(i);
        if (p.slot == slot && p.look == ShellLook::Glass && !p.crack) { m_screen.fit(p.mesh.verts, p.mesh.idx); if (m_screen.ok) return; }
    }
}

void CarPlay::queueRain(CarRain& layer, const Vec3& eye, const Renderer& gfx) const {
    CarRain::Car c;
    c.toWorld = m_car.bodyMatrix();
    c.ground = -m_car.spec.cgHeight;
    c.water = m_wet;
    if (m_crash) {
        const VehicleShell& s = m_crash->shell();
        const int slot = s.slot("windscreen");
        bool there = false;
        for (int i = 0; i < s.pieceCount(); ++i) there |= s.piece(i).slot == slot && s.visible(i) && s.piece(i).look == ShellLook::Glass;
        if (m_screen.ok && there) c.screen = &m_screen;
        if (!layer.begin(c, eye, gfx)) return;
        for (int i = 0; i < s.pieceCount(); ++i) {
            const ShellPiece& p = s.piece(i);
            if (!s.visible(i) || p.crack || p.over >= 0) continue;
            if (p.look == ShellLook::Paint || p.look == ShellLook::Glass) layer.add(s.gpu(i), p.look == ShellLook::Glass, s.matrix(i));
        }
        return;
    }
    if (!m_useAsset && m_screen.ok && !m_dmg.glass(GlassWindscreen).shattered) c.screen = &m_screen;
    if (!layer.begin(c, eye, gfx)) return;
    if (m_useAsset) { layer.add(m_assetBody.gpu(), false); return; }
    // What hangs open is taken from the car to where it hangs, then back.
    const Quat q = m_car.rotation();
    const Mat4 toCar = matTranslate(m_car.position() * -1.0f) * matFromQuatPos(conjugate(q), Vec3());
    layer.add(m_shell.gpu(), false);
    for (int i = 0; i < PanelCount; ++i) {
        const PanelState st = m_dmg.panel(i).state;
        if (st == PanelState::Detached || !m_panelMesh[i].valid()) continue;
        int joint = i;
        if (st == PanelState::Attached && (i == PanelMirrorL || i == PanelMirrorR)) {
            const int door = i == PanelMirrorL ? PanelDoorL : PanelDoorR;
            if (m_dmg.panel(door).state != PanelState::Detached) joint = door;
        }
        layer.add(m_panelMesh[i].gpu(), false, panelMatrix(joint) * toCar);
    }
    for (int i = 0; i < GlassCount; ++i) {
        const bool side = i == GlassSideL || i == GlassSideR;
        const int door = i == GlassSideL ? PanelDoorL : PanelDoorR;
        if (m_dmg.glass(i).shattered || (side && m_dmg.panel(door).state == PanelState::Detached)) continue;
        layer.add(m_clearMesh[i], true, side ? panelMatrix(door) * toCar : Mat4::identity());
    }
}

void CarPlay::drawCabin(Renderer& gfx, bool shadowPass, const Mat4& body, float clockHours) const {
    if (m_interiorMesh.indexCount) {
        const Vec3 white(1,1,1);
        if (!shadowPass) {
            Material cabin = Materials::polymer();
            cabin.roughness = .66f;
            cabin.vehicleFinish = true;
            gfx.setSurface(nullptr);
            gfx.setMaterial(cabin);
        }
        gfx.drawStatic(m_interiorMesh,body,white,shadowPass);
        if(m_gearLever.indexCount) {
            const int gear=m_car.out().gear;
            const float ground=-m_car.spec.cgHeight;
            Vec3 slot;
            if(m_live.on)
                slot=m_live.leverAt+m_live.leverSlot[std::clamp(gear+1,0,11)];
            else if(m_kind==CarKind::Shiden)
                slot=CarBody::shiden::boot(ground)+CarBody::shiden::slot(gear);
            else if(m_kind==CarKind::Kairo)
                slot=CarBody::kairo::boot(ground)+CarBody::kairo::slot(gear);
            else if(m_kind==CarKind::Comet)
                slot=CarBody::comet::gate(ground)+CarBody::comet::selector(gear);
            else if(m_kind==CarKind::Luft75)
                slot=CarBody::luft75::boot(ground)+CarBody::luft75::slot(gear);
            else if(m_kind==CarKind::Stallion)
                slot=CarBody::stallion::gate(ground)+CarBody::stallion::selector(gear);
            else slot=CarBody::rivieraGate(ground)+CarBody::rivieraSlot(gear);
            gfx.drawStatic(m_gearLever,matTranslate(slot)*body,white,shadowPass);
        }
        if (!shadowPass) {
            Material instrument;
            instrument.roughness = .29f;
            instrument.emissive = 1.6f;
            gfx.setMaterial(instrument);
            gfx.drawStatic(m_displayMesh,body,white,false);
            drawInstruments(gfx,body,clockHours);
        }
    }
    // The rim turns with the steering, and the driver's hands are placed on the
    // same angles - so watching the hands is watching the input.
    if (!shadowPass) {
        Material trim;
        trim.roughness = 0.62f;
        trim.reflectance = 0.40f;
        trim.vehicleFinish = true;
        gfx.setMaterial(trim);
        gfx.setSurface(nullptr);
    }
    if (!m_crash) gfx.drawStatic(m_steerMesh, steeringMatrix(), Vec3(1, 1, 1), shadowPass);
    if (!shadowPass) gfx.setSurface(nullptr);
}

void CarPlay::debugDraw(Renderer& gfx) const {
    for (int i = 0; i < WheelCount; ++i) {
        const WheelState& w = m_car.wheel(i);
        const Vec3 col = w.contact ? lerp(Vec3(0.2f, 1.0f, 0.4f), Vec3(1.0f, 0.3f, 0.1f), w.skid)
                                   : Vec3(0.4f, 0.4f, 0.9f);
        // Spring length, and the load as a bar on top of the contact patch.
        gfx.line(m_car.position() + rotate(m_car.rotation(), Vec3(0, 0, 0)), w.pos,
                 Vec3(0.35f, 0.35f, 0.4f), 0.4f);
        gfx.lineCircle(w.contactPoint + Vec3(0, 0.01f, 0), m_car.spec.tyre.width * 0.5f, col);
        const float bar = w.load / std::max(m_car.spec.mass * 9.81f, 1.0f) * 2.0f;
        gfx.line(w.contactPoint, w.contactPoint + Vec3(0, bar, 0), col, 0.8f);

        // The force actually leaving the contact patch, in the patch's own
        // plane: watching these is how you see understeer happen.
        const Vec3 wf = rotate(m_car.rotation() * Quat::rotY(w.steer), Vec3(0, 0, 1));
        const Vec3 wr = normalizeSafe(cross(w.contactNormal, wf), m_car.right());
        const Vec3 force = (wf * w.fx + wr * w.fy) * (1.0f / std::max(m_car.spec.mass * 4.0f, 1.0f));
        gfx.line(w.contactPoint + Vec3(0, 0.02f, 0), w.contactPoint + Vec3(0, 0.02f, 0) + force,
                 Vec3(1.0f, 0.85f, 0.25f), 0.9f);
    }
    const Vec3 o = m_car.position();
    gfx.line(o, o + m_car.velocity() * 0.25f, Vec3(0.2f, 0.9f, 1.0f));
    gfx.line(o, o + m_car.forward() * 2.0f, Vec3(1, 1, 1), 0.6f);

    // Body contacts: rest cyan, scrape amber, impact red. The normal is the
    // face; a scrape also gets a tick along the slide so the two cannot be
    // read as the same mark.
    for (size_t i = 0; i < m_car.contacts().size(); ++i) {
        const BodyContact& c = m_car.contacts()[i];
        Vec3 col(0.25f, 0.90f, 1.00f);
        if (c.kind == BodyContactKind::Scrape) col = Vec3(1.00f, 0.78f, 0.18f);
        if (c.kind == BodyContactKind::Impact) col = Vec3(1.00f, 0.22f, 0.10f);
        const float rad = (c.kind == BodyContactKind::Impact) ? 0.12f : 0.075f;
        gfx.lineCircle(c.point, rad, col);
        gfx.lineCross(c.point, rad * 0.85f, col);
        gfx.line(c.point, c.point + c.normal * (0.28f + 0.045f * std::fabs(c.vn)), col);
        if (c.kind == BodyContactKind::Scrape && c.vt > 0.15f) {
            const Vec3 along = normalizeSafe(Vec3(c.normal.z, 0.0f, -c.normal.x),
                                             Vec3(1, 0, 0));
            gfx.line(c.point - along * 0.18f, c.point + along * 0.18f, col, 0.75f);
        }
    }

    // Named support points. Magenta, so they cannot be read as the spring
    // bars or the contact-patch circles above.
    const Vec3 locCol = vehicleLocatorColor();
    for (int i = 0; i < m_loc.count(); ++i) {
        const VehicleLocator& L = m_loc.at(i);
        gfx.lineCross(L.worldPos, L.wheel >= 0 ? 0.08f : 0.055f, locCol);
        const Vec3 ax = rotate(L.worldRot, Vec3(0.11f, 0, 0));
        const Vec3 ay = rotate(L.worldRot, Vec3(0, 0.11f, 0));
        const Vec3 az = rotate(L.worldRot, Vec3(0, 0, 0.11f));
        gfx.line(L.worldPos, L.worldPos + ax, Vec3(1.00f, 0.45f, 0.70f), 0.80f);
        gfx.line(L.worldPos, L.worldPos + ay, Vec3(0.70f, 0.40f, 1.00f), 0.80f);
        gfx.line(L.worldPos, L.worldPos + az, Vec3(1.00f, 0.20f, 0.55f), 0.80f);
    }
}

} // namespace pm
