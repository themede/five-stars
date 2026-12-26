// The one object the game holds: its frame, its steps, its lists. See CityPolice.h.
#include "CityPoliceStage.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace pm {

// ---- a frame and its steps --------------------------------------------------------------------------
void PoliceWorks::init(const NewYork& city, const RoadNet& net, const NyDetail* detail, WalkNet& w, uint32_t seed) {
    walk = &w; roads = &net; rng = seed | 1u;
    ground.init(city, net, w, detail);
    survey(detail);
}
void PoliceWorks::forget() {
    men.clear(); scenes.clear(); speech.clear(); radio.clear(); air.clear(); notices.clear(); callers.clear(); reports.clear(); lately.clear(); rides.clear(); helped.clear(); tended.clear(); guess.clear();
    options.clear(); orders.clear(); carsOut.clear(); blocks.clear(); shut.clear(); figures.clear(); mounts.clear(); loose.clear(); inRoad.clear(); scene_.clear(); trail.clear(); hello.clear();
    file = PoliceFile(); look = PoliceLook(); stance = PoliceStance::Calm; level = 0;
    hunt = grip = fade = custody = armedFor = searchFor = left = 0.0f; blind = 99.0f; seenNow = copterUp = copterLeaves = copterSees = friendCalled = false;
    wordMan = gripMan = stunMan = holder = sergeant = guard = helloMan = -1; choice = -1; press = false; steps = 0;
}
void PoliceWorks::frame(const PoliceFeed& f, float dt) {
    if (f.away || dt <= 0.0f) { press = false; return; }
    if (steps == 0 || lengthXZ(f.player - youLast) > 12.0f) { youLast = you = youWas = landDown(f.player); trail.clear(); }        // he was put somewhere else
    feed = f;
    eyeAt = f.eye;
    feed.player = landDown(f.player); feed.eye = landDown(f.eye); feed.playerVel = landWay(feed.player, f.playerVel);
    // What was lent for the call is kept: act() comes between two frames, when the lists may be gone.
    people_.assign(f.people, f.people + f.peopleCount); feed.people = people_.data();
    for (PolicePasser& p : people_) p.pos = landDown(p.pos);
    cars_.assign(f.cars, f.cars + f.carCount); feed.cars = cars_.data();
    for (PolicePatrol& c : cars_) c.pos = landDown(c.pos);
    traffic_.assign(f.traffic, f.traffic + f.trafficCount); feed.traffic = traffic_.data();
    for (PoliceTraffic& c : traffic_) { c.pos = landDown(c.pos); c.vel = landWay(c.pos, c.vel); }
    press = press || f.press; held = f.held;
    if (f.choice >= 0) choice = f.choice;
    dt = std::min(dt, .25f);
    voices(dt);
    left += dt;
    // The player's way within the frame, so that a slow machine and a quick one see him in the same places.
    const Vec3 from = youLast;
    int n = 0;
    while (left >= kDt && n < 8) {
        left -= kDt; ++n;
        const float share = saturate(1.0f - left / std::max(dt, 1e-4f));
        youWas = you;
        you = lerp(from, feed.player, share);
        t += kDt; ++steps;
        where();
        step();
        press = false; choice = -1;
    }
    if (n >= 8) left = 0.0f;
    youLast = feed.player;
    show(saturate(left / kDt));
}
void PoliceWorks::where() {
    youVel = feed.playerVel; youYaw = feed.yaw;
    youStill = lengthXZ(youVel) < .3f ? youStill + kDt : 0.0f;
    if (steps % 6 == 0 || steps < 2) {
        youRoom = ground.roomAt(you);
        youNear = 0;
        for (int i = 0; i < feed.peopleCount; ++i) youNear += lengthSq(feed.people[i].pos - you) < 16.0f && !feed.people[i].hurt;
    }
    if (trail.empty() || lengthXZ(trail.back() - you) > 1.2f) { trail.push_back(you); if (trail.size() > 60) trail.erase(trail.begin()); }
}
void PoliceWorks::step() {
    deskWork();
    eyes();
    wordStep();
    huntStep();
    guessStep();
    custodyStep();
    helloStep();
    roadStep();
    airStep();
    townStep();
    walkAll();
}

// ---- what is shown ------------------------------------------------------------------------------------
void PoliceWorks::show(float a) {
    figures.clear(); mounts.clear(); loose.clear(); inRoad.clear(); scene_.clear();
    for (const PoliceMan& m : men) {
        if (!m.here || m.aboard) continue;
        const Vec3 p = lerp(m.was, m.pos, a), at = landUp(p);      // relief: at is where he is seen
        const float yaw = m.yawWas + wrapPi(m.yaw - m.yawWas) * a, travel = lerpf(m.travelWas, m.travel, a);
        // Steps that brought him off the kerb: the drivers are told.
        if (ground.onRoad(p) && p.y > -.5f) inRoad.push_back({ at, m.fwd() * m.speed, m.mounted ? 1.2f : .35f, m.mounted ? .4f : .3f, m.fwd() });
        if (lengthXZ(p - feed.eye) > 210.0f) continue;
        PoliceFigure f;
        f.man = m.id; f.wear = m.wear; f.does = m.does; f.held = m.held; f.vest = m.vest; f.woman = m.woman; f.outfit = m.outfit; f.skin = m.skin; f.flinch = m.flinch; f.mounted = m.mounted;
        f.lit = m.does == PoliceDo::Torch;
        EventPerson& b = f.body;
        b.pos = at; b.yaw = yaw; b.seed = m.seed; b.scale = m.scale; b.travel = travel; b.speed = m.speed; b.settle = m.settle; b.fit = m.fit; b.level = m.level; b.carry = m.carry;
        if (m.health <= 0.0f || m.down > 0.0f) f.does = PoliceDo::Lie;
        else if (m.mounted) {
            f.does = m.does == PoliceDo::Nothing ? PoliceDo::Mounted : m.does;
            mounts.push_back({ at, yaw, travel, m.speed, .12f * std::sin((float)std::fmod(t, 600.0) * .5f + 5.0f * folk::unit(m.seed, 8)), 0.0f, m.horse, m.seed });
        } else if (m.speed > .15f) b.pose = m.speed > 2.6f ? EventPose::Run : EventPose::Walk;
        else { b.pose = m.pose == EventPose::Walk || m.pose == EventPose::Run ? EventPose::Folk : m.pose; b.act = m.act; }
        if (m.aims) {
            const Vec3 d = landUp(m.aim) - at;
            const float c = std::cos(yaw), s = std::sin(yaw);
            b.hold = Vec3(d.x * c - d.z * s, d.y, d.x * s + d.z * c);
            if (f.lit && night()) scene_.lights.push_back({ p + Vec3(0, 1.5f, 0) + m.fwd() * .3f, Vec3(1, .95f, .82f), 160.0f, 16.0f, normalizeSafe(d - Vec3(0, 1.5f, 0), m.fwd()), 17.0f });
        } else b.hold = Vec3(0, 1.4f, 4.0f);
        if (m.settle < 1.0f && m.speed <= .15f) b.settle = m.settle;
        figures.push_back(f);
    }
    for (const auto& s : scenes) if (!s->gone()) s->dress(scene_, a);
    blockScene(scene_);
    landUp(scene_);
    for (PolicePieceAt& p : loose) landUp(p.at);
    if (copterUp) {
        copterShown = copter;
        copterShown.pos = lerp(copterWas.pos, copter.pos, a); copterShown.beam = lerp(copterWas.beam, copter.beam, a);
        copterShown.yaw = copterWas.yaw + wrapPi(copter.yaw - copterWas.yaw) * a;
        copterShown.spin = copterWas.spin + (copter.spin >= copterWas.spin ? copter.spin - copterWas.spin : copter.spin + 2.0f * PI - copterWas.spin) * a;
        // Its engine is an engine; the town's voices have no rotor of their own.
        scene_.noise.push_back({ CityVoiceKind::Compressor, 1, copterShown.pos, 2.2f, 0xC0917u });
        if (copter.light && !copterLeaves) scene_.lights.push_back({ copterShown.pos - Vec3(0, 1.6f, 0), Vec3(.92f, .96f, 1), 26000.0f, 190.0f, normalizeSafe(copterShown.beam - copterShown.pos, Vec3(0, -1, 0)), 7.0f });
    }
}

// ---- the face to the game ---------------------------------------------------------------------------------
CityPolice::CityPolice() : m(std::make_unique<PoliceWorks>()) { m->tuning = &tuning; m->testify = &testify; }
CityPolice::~CityPolice() = default;
void CityPolice::init(const NewYork& city, const RoadNet& roads, const StandTops&, const NyDetail* detail, WalkNet& walk, uint32_t seed) { m->tuning = &tuning; m->init(city, roads, detail, walk, seed); }
void CityPolice::act(PoliceAct a, const Vec3& where, float severity) { if (a < PoliceAct::Count) m->act(a, landDown(where), severity); }
void CityPolice::told(PoliceAct a, const PoliceLook& look, const Vec3& where, float severity) {
    if (a >= PoliceAct::Count || m->stance >= PoliceStance::Cuffs) return;
    PoliceReport r;
    r.act = a; r.severity = severity; r.where = landDown(where); r.look = look; r.in = 2.0f;
    m->reports.push_back(r);
    if (m->stance == PoliceStance::Calm) m->stance = PoliceStance::Reported;
}
void CityPolice::update(const PoliceFeed& f, float dt) { if (m->walk) m->frame(f, dt); }
void CityPolice::forget() { m->forget(); }

int CityPolice::ray(const Vec3& from, const Vec3& dir, float most, float& at) const {
    int who = -1;
    at = most;
    for (const PoliceMan& p : m->men) {
        if (!p.here || p.aboard) continue;
        // An upright round-ended post, or one lying along his back.
        const bool lies = p.down > 0.0f || p.health <= 0.0f;
        const Vec3 feet = landUp(p.pos);
        const float lift = p.mounted ? kMountSeat - .85f : 0.0f, r = .27f;
        const Vec3 a = lies ? feet + Vec3(0, .2f, 0) - p.fwd() * .8f : feet + Vec3(0, lift + r, 0), b = lies ? feet + Vec3(0, .2f, 0) + p.fwd() * .8f : feet + Vec3(0, lift + 1.72f * p.scale - r, 0);
        const Vec3 v = b - a, w = from - a;
        const float vv = dot(v, v), dv = dot(dir, v), dw = dot(dir, w), vw = dot(v, w), den = vv - dv * dv;
        float s = saturate(den > 1e-5f ? (vw - dv * dw) / den : 0.0f);
        const Vec3 c = a + v * s - from;
        const float along = dot(c, dir), off = lengthSq(c - dir * along);
        if (along < 0.0f || off > r * r) continue;
        const float hit = std::max(0.0f, along - std::sqrt(r * r - off));
        if (hit < at) { at = hit; who = p.id; }
    }
    return who;
}
void CityPolice::hurt(int id, float damage, const Vec3& push, bool byPlayer) {
    if (!m->valid(id)) return;
    PoliceMan& p = m->man(id);
    if (p.health <= 0.0f) return;
    p.health -= damage; p.flinch = 1.0f;
    const bool civil = p.role == PoliceRole::Civilian;
    if (p.health <= 0.0f || damage > 34.0f || length(push) > 160.0f) {
        p.down = p.health <= 0.0f ? 1e6f : 7.0f;
        m->halt(id);
    }
    if (p.scene >= 0) m->leaveScene(id);
    if (p.health <= 0.0f) { p.part = PolicePart::None; p.leaving = false; }
    for (const PoliceMan& o : m->men) if (o.up() && o.id != id && policeOfficer(o.role) && lengthXZ(o.pos - p.pos) < 25.0f) { m->say(o.id, PoliceSay::ManDown); break; }
    m->say(id, PoliceSay::Hurt);
    m->callCar(WagonKind::Ambulance, p.pos);
    m->onAir(PoliceSay::AirMedic, -1, p.pos, Vec3(), 2.0f);
    if (byPlayer) m->act(civil ? (p.health <= 0.0f ? PoliceAct::Murder : PoliceAct::Assault) : p.health <= 0.0f ? PoliceAct::KillOfficer : PoliceAct::HitOfficer, p.pos, 1.0f);
    // Whoever is struck and still stands has no need of a telephone.
    if (byPlayer && p.up() && policeOfficer(p.role)) { p.knows = true; p.notice = 1.0f; if (p.part == PolicePart::None && m->stance < PoliceStance::Cuffs) p.part = PolicePart::Chase; }
}
bool CityPolice::push(Vec3& feet, float radius) const {
    bool moved = false;
    for (const PoliceMan& p : m->men) {
        if (!p.here || p.aboard || p.part == PolicePart::Escort || p.down > 0.0f || std::fabs(landUp(p.pos).y - feet.y) > 1.5f) continue;
        const float r = radius + (p.mounted ? .62f : .24f);
        Vec3 d(feet.x - p.pos.x, 0, feet.z - p.pos.z);
        const float away = lengthXZ(d);
        // He who takes hold of him does not push him off.
        if (away > r || (p.part == PolicePart::Chase && !p.mounted && away > .32f)) continue;
        d = away > 1e-3f ? d * (1.0f / away) : p.fwd();
        feet += d * (r - away);
        moved = true;
    }
    return moved;
}

PoliceStance CityPolice::stance() const { return m->stance; }
int   CityPolice::stars() const { return m->stance == PoliceStance::Hunt || m->stance == PoliceStance::Search ? m->level : m->stance == PoliceStance::Word ? 1 : 0; }
bool  CityPolice::seen() const { return m->stance == PoliceStance::Hunt && m->blind < .5f; }
float CityPolice::lose() const { return m->stance == PoliceStance::Search ? saturate(m->searchFor / std::max(m->searchLast, 1.0f)) : 0.0f; }
Vec3  CityPolice::lastKnown() const { return landUp(m->last); }
float CityPolice::radius() const { return m->radius(); }
bool  CityPolice::holding() const { return m->stance >= PoliceStance::Cuffs; }
float CityPolice::fade() const { return m->fade; }
float CityPolice::grab() const { return m->stance == PoliceStance::Hunt ? saturate(m->grip) : 0.0f; }
int   CityPolice::owed() const { return m->file.owed; }
const std::vector<PoliceCharge>& CityPolice::charges() const { return m->file.charges; }
std::string CityPolice::wantedFor() const { return m->file.charges.empty() ? std::string() : m->file.words(3) + (m->look.any() ? "; " + policeDescribe(m->look) : std::string()); }
void CityPolice::marks(std::vector<PoliceMark>& out) const {
    for (const PoliceMan& p : m->men) {
        if (!p.up() || p.role == PoliceRole::Civilian) continue;
        if (p.role == PoliceRole::Medic) out.push_back({ PoliceMark::Medic, landUp(p.pos), p.yaw });
        else if (policeOfficer(p.role)) out.push_back({ p.part != PolicePart::None ? PoliceMark::Chaser : PoliceMark::Officer, landUp(p.pos), p.yaw });
    }
    for (int i = 0; i < m->feed.carCount; ++i) if (m->feed.cars[i].kind == WagonKind::PoliceCar) out.push_back({ PoliceMark::Car, landUp(m->feed.cars[i].pos), m->feed.cars[i].yaw });
    for (const PoliceBlock& b : m->blocks) if (b.on) out.push_back({ PoliceMark::Block, landUp(b.at), std::atan2(b.fwd.x, b.fwd.z) });
    for (const PoliceCaller& c : m->callers) if (c.said < 9 && lengthXZ(c.pos - m->you) < 60.0f) out.push_back({ PoliceMark::Caller, landUp(c.pos), 0.0f });
    if (m->copterUp) out.push_back({ PoliceMark::Copter, m->copter.pos, m->copter.yaw });
}
bool CityPolice::offer(char* out, int n) const {
    if (m->hello.empty()) return false;
    std::snprintf(out, (size_t)n, "F  %s", m->hello.c_str());
    return true;
}
const std::vector<std::string>& CityPolice::choices() const { return m->options; }
const std::vector<PoliceSpeech>& CityPolice::lines() const {
    if (!Land::floor) return m->speech;
    m->spoken = m->speech;
    for (PoliceSpeech& s : m->spoken) s.pos = landUp(s.pos);
    return m->spoken;
}
const std::vector<PoliceRadioLine>& CityPolice::radio() const { return m->radio; }
bool CityPolice::notice(char* out, int n) {
    if (m->notices.empty()) return false;
    std::snprintf(out, (size_t)n, "%s", m->notices.front().c_str());
    m->notices.erase(m->notices.begin());
    return true;
}
bool CityPolice::take(PoliceOrder& out) { if (m->orders.empty()) return false; out = m->orders.front(); m->orders.erase(m->orders.begin()); return true; }
bool CityPolice::takeRide(PoliceRide& out) { if (m->rides.empty()) return false; out = m->rides.front(); m->rides.erase(m->rides.begin()); return true; }
bool CityPolice::takeHelped(Vec3& at) { if (m->helped.empty()) return false; at = landUp(m->helped.front()); m->helped.erase(m->helped.begin()); return true; }
const std::vector<PoliceFigure>& CityPolice::figures() const { return m->figures; }
const EventScene& CityPolice::scene() const { return m->scene_; }
void CityPolice::addTo(EventScene& all) const {
    const EventScene& s = m->scene_;
    all.things.insert(all.things.end(), s.things.begin(), s.things.end());
    all.wagons.insert(all.wagons.end(), s.wagons.begin(), s.wagons.end());
    all.puffs.insert(all.puffs.end(), s.puffs.begin(), s.puffs.end());
    all.lights.insert(all.lights.end(), s.lights.begin(), s.lights.end());
    all.noise.insert(all.noise.end(), s.noise.begin(), s.noise.end());
    all.solids.insert(all.solids.end(), s.solids.begin(), s.solids.end());
}
const std::vector<PoliceMount>& CityPolice::mounts() const { return m->mounts; }
const std::vector<PolicePieceAt>& CityPolice::pieces() const { return m->loose; }
const PoliceCopter* CityPolice::copter() const { return m->copterUp ? &m->copterShown : nullptr; }
const std::vector<PoliceRoadUser>& CityPolice::inRoad() const { return m->inRoad; }
const std::vector<int>& CityPolice::blocked() const { return m->shut; }
const PoliceGround& CityPolice::ground() const { return m->ground; }

// ---- kept ------------------------------------------------------------------------------------------------
std::string CityPolice::save() const {
    // Whoever saves in the middle of a chase is wanted when he comes back, and has a head start.
    std::ostringstream s;
    const PoliceWorks& w = *m;
    s << "police 1 " << w.file.arrests << ' ' << w.file.warnings << ' ' << w.file.fines << ' ' << w.file.owed << ' ' << w.file.lastDay << ' '
      << w.look.coat << ' ' << (int)w.look.car << ' ' << w.look.paint << ' ' << w.look.plate << ' ' << (int)w.look.face << ' ' << w.look.sure << ' ' << w.file.charges.size();
    for (const PoliceCharge& c : w.file.charges) s << ' ' << policeAct(c.act).key << ' ' << c.times << ' ' << c.worst;
    return s.str();
}
bool CityPolice::load(const std::string& text) {
    std::istringstream s(text);
    std::string word;
    int version = 0, car = 0, face = 0;
    size_t n = 0;
    PoliceFile f;
    PoliceLook l;
    if (!(s >> word >> version) || word != "police" || version != 1) return false;
    if (!(s >> f.arrests >> f.warnings >> f.fines >> f.owed >> f.lastDay >> l.coat >> car >> l.paint >> l.plate >> face >> l.sure >> n) || n > (size_t)kPoliceActs) return false;
    if (f.arrests < 0 || f.warnings < 0 || f.owed < 0 || l.coat < -2 || l.coat > 11 || !std::isfinite(l.sure)) return false;
    for (size_t i = 0; i < n; ++i) {
        PoliceCharge c;
        if (!(s >> word >> c.times >> c.worst) || c.times < 1 || !std::isfinite(c.worst)) return false;
        c.act = policeActByKey(word);
        if (c.act == PoliceAct::Count) return false;
        f.charges.push_back(c);
    }
    l.car = car != 0; l.face = face != 0; l.paint &= 7;
    m->forget();
    m->file = f; m->look = l;
    return true;
}

// ---- for a test, a menu, a picture ---------------------------------------------------------------------------
int CityPolice::sceneKinds() const { return (int)policeScenes().size(); }
const char* CityPolice::sceneName(int k) const { return k >= 0 && k < sceneKinds() ? policeScenes()[(size_t)k].key : ""; }
bool CityPolice::begin(int kind, const Vec3& around, float least, float most) {
    for (int tries = 0; tries < 12; ++tries) { PolicePlace p; if (m->place(around, least, most, p, false) && m->start(kind, p, true)) return true; }
    return false;
}
int CityPolice::running(int kind) const { int n = 0; for (const auto& s : m->scenes) n += (kind < 0 || s->kind == kind) && !s->over(); return n; }
int CityPolice::finished(int kind) const { return kind >= 0 && kind < sceneKinds() ? m->ended[(size_t)kind] : 0; }

} // namespace pm
