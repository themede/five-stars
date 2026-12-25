#include "StateGuard.h"
#include <cstdio>
#include <ctime>

namespace pm {

// Metres, degrees, millimetres: nothing in this world is ever near ten million
// of anything, so a value on its way to infinity is caught before it gets there.
// A NaN fails both comparisons.
static bool sane(float v)       { return v > -1.0e7f && v < 1.0e7f; }
static bool sane(const Vec3& v) { return sane(v.x) && sane(v.y) && sane(v.z); }

// Each of these names the first thing that is wrong, or returns null.
static const char* wrongWith(const Character& c) {
    const CharacterState& s = c.state();
    if (!sane(s.pos))      return "position";
    if (!sane(s.velocity)) return "velocity";
    if (!sane(s.accel))    return "acceleration";
    if (!sane(s.yaw))      return "yaw";
    if (!sane(s.angVel))   return "turn rate";
    if (!sane(c.wet()))    return "wet clothes";
    if (!sane(c.effort())) return "effort";
    return nullptr;
}
static const char* wrongWith(const Pose& p) {
    for (const Vec3& b : p.worldPos)
        if (!sane(b)) return "pose";
    return nullptr;
}
static const char* wrongWith(const ThirdPersonCamera& c) {
    if (!sane(c.position())) return "position";
    if (!sane(c.forward()))  return "direction";
    if (!sane(c.yaw()) || !sane(c.pitch())) return "angles";
    if (!sane(c.fov()))      return "lens";
    return nullptr;
}
static const char* wrongWith(const WeatherOutput& w) {
    if (!sane(w.wind) || !sane(w.gust)) return "wind";
    if (!sane(w.wetness) || !sane(w.waterFilm) || !sane(w.puddleDepth)) return "water";
    if (!sane(w.snowDepth) || !sane(w.snowCover)) return "snow";
    if (!sane(w.temperature)) return "temperature";
    return nullptr;
}

StateGuard::StateGuard(const Player& p, Crowd& crowd, Weather& weather,
                       ThirdPersonCamera& cam, const char* logPath)
    : m_p(p), m_crowd(crowd), m_weather(weather), m_cam(cam), m_path(logPath) {}

void StateGuard::begin(float dt) {
    after("the end of the frame before");
    ++m_frame;
    m_time += dt;
    m_dt = dt;

    m_ctrl   = m_p.ctrl;
    m_pose   = m_p.pose;
    m_health = m_p.health;
    m_wounds = m_p.wounds;
    m_heat   = m_p.heat;
    m_camKept = m_cam;

    m_people.resize((size_t)m_crowd.count());
    for (int i = 0; i < m_crowd.count(); ++i) {
        const Actor& a = m_crowd.actor(i);
        Kept& k = m_people[(size_t)i];
        k.ctrl = a.ctrl;
        k.pose = a.pose;
        k.steer = a.steer;
        k.health = a.health;
    }

    // The weather carries thousands of raindrops and changes slowly, so once a
    // second is often enough to remember it.
    m_weatherAge += dt;
    if (m_weatherAge > 1.0f) {
        m_weatherKept = m_weather;
        m_weatherAge = 0.0f;
    }
}

bool StateGuard::after(const char* stage) {
    if (m_frame == 0) return false;              // nothing remembered yet

    // A body is put back where it was a frame ago, standing: whatever was
    // carrying it (a stagger, a punch, a step) is what went wrong, so none of
    // that is kept.
    bool player = false;
    const char* what = wrongWith(m_p.ctrl);
    if (!what) what = wrongWith(m_p.pose);
    if (!what && !sane(m_p.health)) what = "health";
    if (!what && (!sane(m_p.wounds.bloodL()) || !sane(m_p.wounds.shock()))) what = "wounds";
    if (!what && (!sane(m_p.heat.coreC()) || !sane(m_p.heat.skinC()))) what = "body heat";
    if (what) {
        report(stage, "player", -1, what);
        m_p.ctrl = m_ctrl;
        m_p.ctrl.setDown(false);
        m_p.pose = m_pose;
        m_p.health = m_health;
        m_p.wounds = m_wounds;
        m_p.heat = m_heat;
        m_p.fall.reset();
        m_p.fists.reset();
        m_p.loco.reset(m_p.ctrl.state());
        player = true;
    }

    const int n = (int)m_people.size() < m_crowd.count() ? (int)m_people.size()
                                                         : m_crowd.count();
    for (int i = 0; i < n; ++i) {
        Actor& a = m_crowd.actor(i);
        what = wrongWith(a.ctrl);
        if (!what) what = wrongWith(a.pose);
        if (!what && !sane(a.health)) what = "health";
        if (!what && !sane(a.steer)) what = "steering";
        if (!what) continue;
        report(stage, "person", i, what);
        const Kept& k = m_people[(size_t)i];
        a.ctrl = k.ctrl;
        a.ctrl.setDown(false);
        a.pose = k.pose;
        a.steer = k.steer;
        a.health = k.health;
        a.fall.reset();
        a.fists.reset();
        a.loco.reset(a.ctrl.state());
    }

    if ((what = wrongWith(m_cam)) != nullptr) {
        report(stage, "camera", -1, what);
        m_cam = m_camKept;
    }
    if ((what = wrongWith(m_weather.out())) != nullptr) {
        report(stage, "weather", -1, what);
        m_weather = m_weatherKept;
    }
    return player;
}

void StateGuard::report(const char* stage, const char* who, int index, const char* what) {
    ++m_repairs;
    // Something that breaks again every frame must not fill the disk.
    const int kLines = 300;
    if (m_repairs > kLines) return;

    FILE* f = nullptr;
    if (fopen_s(&f, m_path.c_str(), "a") != 0 || !f) return;
    char when[32] = "";
    const std::time_t now = std::time(nullptr);
    std::tm tm = {};
    if (localtime_s(&tm, &now) == 0) std::strftime(when, sizeof when, "%Y-%m-%d %H:%M:%S", &tm);
    char name[32];
    if (index < 0) std::snprintf(name, sizeof name, "%s", who);
    else           std::snprintf(name, sizeof name, "%s %d", who, index);
    const Vec3 at = m_p.ctrl.state().pos;
    std::fprintf(f, "%s  frame %lld, %.1f s in, step %.4f s: after <%s> the %s of the %s "
                    "was not a number, put back (player at %.1f %.1f, %s)\n",
                 when, m_frame, m_time, m_dt, stage, what, name, at.x, at.z,
                 weatherName(m_weather.kind()));
    if (m_repairs == kLines) std::fprintf(f, "  ... and no more lines from this run\n");
    std::fclose(f);
}

} // namespace pm
