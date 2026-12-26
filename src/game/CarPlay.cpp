#include "CarPlay.h"
#include "../world/LandHeight.h"
#include "CrashCar.h"
#include "RouteDriver.h"
#include "../world/Highway.h"
#include "CarBody.h"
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
        m_car.init(kind);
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
        CarBody::buildCityModel(m_kind,m_car.spec,paint,true,model);
        if (m_crash) {
            // Its seats are the shell's. Of the old cabin only the dash is wanted.
            const Vec3 hub = cockpitFor(m_car.spec.cgHeight, m_car.spec.groundClearance, m_car.spec.bodyWidth).wheelHub;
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
        m_displayMesh = gfx.createSimpleMesh(model.glow.verts,model.glow.idx);
        m_needleMesh = gfx.createSimpleMesh(model.needle.verts,model.needle.idx);
        for (int i=0;i<2;++i) m_dial[i] = model.dial[i];
        // The new car has its own body, and only wants the dash and the rim.
        if (!m_crash) {
        m_shell.create(gfx,model.shell,Vec3());
        m_chrome.create(gfx,model.metal,Vec3());

        for (int i = 0; i < PanelCount; ++i) {
            pivot = m_dmg.panelGeom(i).pivot;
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
        CarBody::buildCityWheel(m_car.spec.tyre.radius, m_car.spec.tyre.width, true, d);
        m_wheelMesh = gfx.createSimpleMesh(d.verts, d.idx);
    }
    if (m_crash) {
        SimpleMeshData step;
        MeshBuilder::buildBox(Vec3(0.15f, 0.02f, 0.19f), Vec3(0.10f, 0.10f, 0.11f), step);
        m_tread = gfx.createSimpleMesh(step.verts, step.idx);
    }
    CarBody::buildSteeringWheel(m_pit.wheelRadius, d);
    m_steerMesh = gfx.createSimpleMesh(d.verts, d.idx);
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
    m_steerMesh.release();
    m_interiorMesh.release();
    m_tread.release();
    m_displayMesh.release();
    m_needleMesh.release();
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

void CarPlay::rebuildCockpit() {
    const ChassisSpec& s = m_car.spec;
    m_pit = cockpitFor(s.cgHeight, s.groundClearance, s.bodyWidth);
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
    const Quat rot = m_car.rotation() * m_pit.wheelRot * Quat::rotZ(-rimAngle(m_car));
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
        m_car.init(k);
        m_car.place(Vec3(p.x, Land::streetAt(p.x, p.z), p.z), yaw);
    }
    if (m_gfx) buildMeshes(*m_gfx);
    else m_loc.bind(m_car.spec);
    m_loc.evaluate(m_car);
}

void CarPlay::setOwn(CarKind k, const CarSetup& s, const Vec3& ground, float yaw, const Vec3& paint,
                     std::function<void(Renderer&, const CarPlay&, bool)> look) {
    m_walk.stop();
    if (m_crash) {                             // the crash engine has bodies of its own: the nearest of them, in this paint
        setKind(k);
        m_crash->place(ground, yaw);
        setPaint(paint);
        return;
    }
    m_kind = k;
    m_customPaint = true;
    m_paint = paint;
    m_car.init(s.pt, s.ch, true);
    m_car.place(ground, yaw);
    if (m_gfx) buildMeshes(*m_gfx);
    else m_loc.bind(m_car.spec);
    repair();
    m_loc.evaluate(m_car);
    m_look = std::move(look);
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
        m_crash->rim(m_pit.wheelRot * Quat::rotZ(-rimAngle(m_car)));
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
    return n;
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

void CarPlay::autoGear(CarInput& in) const {
    shiftForDriver(m_car, in);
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
        if (w.skid < 0.55f || m_smoke.size() > 220 || wet > 0.45f) continue;
        m_smokeTimer[i] += dt * (w.skid - 0.4f) * 34.0f;
        while (m_smokeTimer[i] >= 1.0f) {
            m_smokeTimer[i] -= 1.0f;
            Puff puff;
            puff.pos = p + Vec3((rnd01() - 0.5f) * 0.18f, 0.04f, (rnd01() - 0.5f) * 0.18f);
            // Thrown backwards out of the contact patch, then it rises.
            puff.vel = m_car.velocity() * -0.12f +
                       Vec3((rnd01() - 0.5f) * 0.9f, 0.55f + rnd01() * 0.5f,
                            (rnd01() - 0.5f) * 0.9f);
            puff.life = 1.3f + rnd01() * 0.8f;
            puff.age = 0.0f;
            puff.rnd = rnd01();
            m_smoke.push_back(puff);
        }
    }

    // Steam out of a burst radiator, then oil smoke, then whatever is burning.
    // The same puff the tyres make: it is already "something hot rising into
    // the wind", and all that differs is where it starts and how fast it comes.
    const float boil = m_dmg.smokeRate();
    if (boil > 0.01f && m_smoke.size() < 260) {
        m_engineSmoke += dt * boil * (m_dmg.onFire() ? 30.0f : 10.0f);
        const Quat q = m_car.rotation();
        const Vec3 vent = m_dmg.panelGeom(PanelHood).center + Vec3(0.0f, 0.05f, 0.0f);
        while (m_engineSmoke >= 1.0f) {
            m_engineSmoke -= 1.0f;
            Puff puff;
            puff.pos = m_car.position() + rotate(q, vent) +
                       Vec3((rnd01() - 0.5f) * 0.5f, 0.0f, (rnd01() - 0.5f) * 0.4f);
            // It leaves with the car and then goes straight up, which is what
            // makes a smoking car look like it is still moving under its own
            // steam rather than trailing a smoke machine.
            puff.vel = m_car.velocity() * 0.28f +
                       Vec3((rnd01() - 0.5f) * 0.5f, 1.1f + rnd01() * 1.5f,
                            (rnd01() - 0.5f) * 0.5f);
            puff.life = 1.8f + rnd01() * 1.7f;
            puff.age = 0.0f;
            puff.rnd = rnd01();
            m_smoke.push_back(puff);
        }
    } else {
        m_engineSmoke = 0.0f;
    }

    for (size_t i = 0; i < m_marks.size(); ++i)
        m_marks[i].life = std::max(m_marks[i].life - dt / 16.0f, 0.0f);

    for (size_t i = 0; i < m_smoke.size();) {
        Puff& s = m_smoke[i];
        s.age += dt;
        if (s.age >= s.life) {
            s = m_smoke.back();
            m_smoke.pop_back();
            continue;
        }
        s.vel = dampV(s.vel, Vec3(0.0f, 0.35f, 0.0f) + m_wind * 0.30f, 1.6f, dt);
        s.pos += s.vel * dt;
        ++i;
    }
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

    if (m_smoke.empty()) return;
    m_particles.clear();
    m_particles.reserve(m_smoke.size());
    for (size_t i = 0; i < m_smoke.size(); ++i) {
        const Puff& s = m_smoke[i];
        const float t = saturate(s.age / std::max(s.life, 0.01f));
        ParticleVertex p;
        p.pos = s.pos;
        p.vel = s.vel * 0.04f;
        p.size = lerpf(0.16f, 0.85f, t);        // it expands as it cools
        p.alpha = (1.0f - t) * (1.0f - t) * 0.55f;
        p.kind = 3.0f;                          // dust: the weather shader's puff
        p.rnd = s.rnd;
        m_particles.push_back(p);
    }
    gfx.drawParticles(m_particles);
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
void CarPlay::draw(Renderer& gfx, bool shadowPass) const {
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
        drawCabin(gfx, shadowPass, matTranslate(m_cabinShift) * body);
        return;
    }

    if (!shadowPass) {
        Material paint;
        paint.roughness = 0.34f;
        paint.clearCoat = true;
        paint.metallic = m_useAsset ? 0.f : .19f;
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
            paint.roughness = 0.34f;
            paint.clearCoat = true;
            paint.metallic = .19f;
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

    if (!m_useAsset && !shadowPass) {
        Material glass;
        glass.roughness = 0.11f;
        glass.reflectance = 0.65f;   // a pane of glass, not a chrome dome
        gfx.setMaterial(glass);
        gfx.setSurface(nullptr);     // paint must not ride the glass
    }
    for (int i = 0; i < GlassCount && !m_useAsset; ++i) {
        if (m_dmg.glass(i).shattered || !m_paneMesh[i].valid()) continue;
        bool side = i==GlassSideL || i==GlassSideR;
        int door = i==GlassSideL ? PanelDoorL : PanelDoorR;
        if (side && m_dmg.panel(door).state==PanelState::Detached) continue;
        gfx.drawStatic(m_paneMesh[i].gpu(), side ? panelMatrix(door) : body, Vec3(1, 1, 1), shadowPass);
        if (!shadowPass) gfx.queueGlass(m_clearMesh[i], side ? panelMatrix(door) : body);
    }

    // The lamps. A lit one is emissive and is what the bloom bleeds from; a
    // broken one is the same mesh with nothing behind it, which reads as a
    // socket rather than as a painted-over patch.
    for (int i = 0; i < LampCount; ++i) {
        if (!m_lampMesh[i].valid()) continue;
        const LampGeom& lg = m_dmg.lampGeom(i);
        const float lit = lampOutput(m_dmg, i, m_lightsOn, m_brakeLight);
        if (!shadowPass) {
            Material m;
            m.roughness = m_dmg.lamp(i).broken ? 0.75f : 0.14f;
            m.reflectance = 0.6f;
            m.emissive = lit * (lg.head ? 45.0f : 14.0f);
            gfx.setMaterial(m);
        }
        const Vec3 tint = m_dmg.lamp(i).broken ? Vec3(0.16f, 0.16f, 0.17f)
                                               : lerp(Vec3(1, 1, 1), lg.color, 0.6f);
        gfx.drawStatic(m_lampMesh[i].gpu(), body, tint, shadowPass);
    }

    if (!shadowPass) {
        Material rubber;
        rubber.roughness = 0.88f;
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
    }

    drawCabin(gfx, shadowPass, body);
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

void CarPlay::drawCabin(Renderer& gfx, bool shadowPass, const Mat4& body) const {
    if (m_interiorMesh.indexCount) {
        const Vec3 white(1,1,1);
        if (!shadowPass) {
            Material cabin = Materials::polymer();
            cabin.roughness = .66f;
            gfx.setSurface(nullptr);
            gfx.setMaterial(cabin);
        }
        gfx.drawStatic(m_interiorMesh,body,white,shadowPass);
        if (!shadowPass) {
            Material instrument;
            instrument.roughness = .29f;
            instrument.emissive = 1.6f;
            gfx.setMaterial(instrument);
            gfx.drawStatic(m_displayMesh,body,white,false);
            float readings[] = { std::fabs(m_car.speed())*3.6f/240.f, m_car.out().engineRpm/8000.f };
            for (int i=0;i<2;++i) {
                float angle = (.766f-1.532f*saturate(readings[i]))*PI;
                Mat4 pivot = matFromQuatPos(Quat::rotZ(angle),m_dial[i]);
                gfx.drawStatic(m_needleMesh,pivot*body,white,false);
            }
        }
    }
    // The rim turns with the steering, and the driver's hands are placed on the
    // same angles - so watching the hands is watching the input.
    if (!shadowPass) {
        Material trim;
        trim.roughness = 0.62f;
        trim.reflectance = 0.40f;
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
