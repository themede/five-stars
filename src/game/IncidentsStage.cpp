// How the people of an incident walk, talk and wait, and how the player's one key finds
// what it is meant for. See IncidentsStage.h.
#include "IncidentsStage.h"
#include "CityEventsStage.h"
#include "PlanLand.h"
#include "../world/Sidewalks.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::mix;
using folk::unit;
using nykit::heading;

namespace {
// A tag from 100 up names the thing by itself, for prompts whose words change.
uint32_t hash(const char* s, int tag) { if (tag >= 100) s = ""; uint32_t h = 2166136261u + (uint32_t)tag * 7919u; for (; *s; ++s) h = (h ^ (uint8_t)*s) * 16777619u; return h ? h : 1u; }
constexpr float kRun = 2.7f;                               // from here on it is a run
}

void IncidentPlay::begin(IncidentGround& g, const IncidentInfo& info, const IncidentPlace& at, const IncidentPlace& to, const IncidentFeed& f, uint32_t seed, const IncidentDebt* owed) {
    m_ground = &g; m_info = &info; m_at = at; m_to = to; m_feed = f; m_seed = m_rng = seed | 1u;
    if (owed) m_owed = *owed;
    m_toName = info.to1 > 0 ? (to.name.empty() ? g.where(to.at) : to.name) : std::string();
    m_playerWas = f.player;
    m_trail.assign(1, f.player);
    set();
    go(0);
}

float IncidentPlay::rnd() { return nykit::rnd(m_rng); }

std::string IncidentPlay::filled(const std::string& text) const {
    std::string out;
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] != '{') { out += text[i]; continue; }
        const size_t e = text.find('}', i);
        if (e == std::string::npos) { out += text.substr(i); break; }
        const std::string k = text.substr(i + 1, e - i - 1);
        out += k == "street" ? m_ground->where(m_at.at) : k == "to" ? m_toName : k == "shop" ? (m_at.name.empty() ? std::string("the shop") : m_at.name) : k;
        i = e;
    }
    return out;
}

// ---- cast and things -----------------------------------------------------------------------
int IncidentPlay::cast(const char* name, Sort sort, const Vec3& at, float yaw, FolkAct act) {
    IncidentActor a;
    a.name = name;
    a.pos = a.was = Vec3(at.x, 0, at.z); a.yaw = a.yawWas = yaw; a.act = act;
    // The third bit is what the renderer takes the body by: even a man's, odd a woman's.
    a.seed = mix(m_seed, 40u + (uint32_t)m_cast.size()) & ~8u;
    if (sort == Woman || sort == Girl) a.seed |= 8u;
    const IncidentPart part = incidentPart(name, (IncidentSex)sort, a.seed);
    a.member = part.member; a.scale = part.scale;
    m_cast.push_back(a);
    return (int)m_cast.size() - 1;
}
int IncidentPlay::beast(const char* name, AnimalKind k, int coat, const Vec3& at, float yaw) {
    const int i = cast(name, Man, at, yaw);
    m_cast.back().beast = k; m_cast.back().coat = coat; m_cast.back().scale = 1.0f; m_cast.back().member = nullptr;
    return i;
}
int IncidentPlay::put(IncidentThing w, const Vec3& at, float yaw) {
    IncidentProp p;
    p.what = w; p.pos = p.was = at; p.yaw = p.yawWas = yaw;
    m_props.push_back(p);
    return (int)m_props.size() - 1;
}
int IncidentPlay::give(IncidentThing w, int i, IncidentHold h) {
    const int p = put(w, i >= 0 ? m_cast[(size_t)i].pos : m_feed.player);
    pass(p, i, h);
    return p;
}
Vec3 IncidentPlay::spot(float along, float in, float r) const {
    Vec3 p = m_at.p(along, clampf(in, -m_at.toKerb, m_at.toWall));
    p.y = 0;
    m_ground->settle(p, r, 3.0f);
    return p;
}

// ---- orders ----------------------------------------------------------------------------------
bool IncidentPlay::walk(int i, const Vec3& to, float pace, bool leads) {
    IncidentActor& a = m_cast[(size_t)i];
    a.trails = false; a.leads = leads; a.leg = 0; a.pace = a.top = pace;
    if (!m_ground->path(a.pos, to, a.way)) { a.way.clear(); return false; }
    return true;
}
void IncidentPlay::straight(int i, const Vec3& to, float pace) {
    IncidentActor& a = m_cast[(size_t)i];
    a.trails = a.leads = false; a.leg = 0; a.pace = a.top = pace;
    a.way.assign(1, Vec3(to.x, 0, to.z));
    if (m_ground->line(a.pos, to, .2f)) return;
    // A lamp post in between: round it, when a step to the side is enough.
    const Vec3 d(to.x - a.pos.x, 0, to.z - a.pos.z), side = normalizeSafe(Vec3(d.z, 0, -d.x), Vec3(1, 0, 0));
    for (float out : { .7f, -.7f, 1.2f, -1.2f, 1.8f, -1.8f }) for (float u : { .5f, .25f, .75f }) {
        const Vec3 by = a.pos + d * u + side * out;
        if (m_ground->line(a.pos, by, .2f) && m_ground->line(by, to, .2f)) { a.way.assign({ Vec3(by.x, 0, by.z), Vec3(to.x, 0, to.z) }); return; }
    }
}
bool IncidentPlay::flee(int i, float pace, float metres) {
    IncidentActor& a = m_cast[(size_t)i];
    a.trails = a.leads = false; a.leg = 0; a.pace = a.top = pace;
    return m_ground->flight(a.pos, m_feed.player, metres, m_rng, a.way);
}
void IncidentPlay::follow(int i, float gap, float pace) {
    IncidentActor& a = m_cast[(size_t)i];
    if (a.trails) { a.gap = gap; return; }
    a.trails = true; a.leads = false; a.gap = gap; a.pace = a.top = pace; a.way.clear(); a.leg = 0;
    // On to the trail where it passes nearest to him, the later the better.
    float best = 1e9f;
    for (size_t k = 0; k < m_trail.size(); ++k) { const float d = lengthXZ(m_trail[k] - a.pos); if (d < best + .3f) { best = std::min(best, d); a.crumb = k; } }
    std::vector<Vec3> on;
    if (best > .5f && m_ground->path(a.pos, m_trail[a.crumb], on)) a.way = on;
}
void IncidentPlay::halt(int i) { IncidentActor& a = m_cast[(size_t)i]; a.way.clear(); a.leg = 0; a.trails = a.leads = false; }
void IncidentPlay::leave(int i, float pace) {
    IncidentActor& a = m_cast[(size_t)i];
    if (a.leaving || !a.here || a.aboard) return;
    halt(i);
    a.leaving = true; a.stays = false; a.pace = a.top = pace; a.up = 0; a.sits = false;
    if (a.pose != EventPose::Folk && a.pose != EventPose::Walk) a.pose = EventPose::Folk;
    if (!m_ground->flight(a.pos, m_feed.player, 130.0f, m_rng, a.way)) a.way.clear();
}
bool IncidentPlay::board(int i) {
    IncidentActor& a = m_cast[(size_t)i];
    if (a.aboard) return true;
    const Vec3 r(std::cos(m_feed.carYaw), 0, -std::sin(m_feed.carYaw));
    if (!m_feed.driving || lengthXZ(m_feed.velocity) > 1.0f || lengthXZ(a.pos - m_feed.player) > 11.0f) { if (!a.trails && m_feed.driving && a.walking()) halt(i); return false; }
    // To whichever side he is on.
    const Vec3 door = m_feed.player + r * (dot(a.pos - m_feed.player, r) > 0 ? 1.35f : -1.35f);
    if (lengthXZ(a.pos - door) < .5f) { a.aboard = true; halt(i); return true; }
    straight(i, door, std::max(a.top, 1.7f));
    return false;
}
void IncidentPlay::alight(int i, const Vec3& to) {
    IncidentActor& a = m_cast[(size_t)i];
    if (!a.aboard) return;
    const Vec3 r(std::cos(m_feed.carYaw), 0, -std::sin(m_feed.carYaw));
    a.aboard = false;
    a.pos = m_feed.driving ? m_feed.player + r * (dot(to - m_feed.player, r) > 0 ? 1.35f : -1.35f) : to;
    a.pos.y = 0;
    a.was = a.pos; a.yaw = a.yawWas = yawTo(a.pos, to);
    straight(i, to, 1.5f);
}

void IncidentPlay::move(IncidentActor& a, int i) {
    a.was = a.pos; a.yawWas = a.yaw; a.travelWas = a.travel;
    if (!a.here || a.aboard) { a.speed = 0; return; }
    const Vec3& you = m_feed.player;
    float want = 0;
    if (a.trails && !a.walking() && a.speed < .05f && a.shut <= 0) {
        // He has stopped where the player had only just got through: a step aside.
        a.shut = .5f;
        Vec3 by = a.pos;
        if (!m_ground->free(a.pos, .2f) && m_ground->settle(by, .3f, 2.0f)) { a.way.assign(1, Vec3(by.x, 0, by.z)); a.leg = 0; }
    }
    if (a.trails && !a.walking()) {
        // Behind the player along his own steps: where he got through there is a way.
        float left = 0;
        Vec3 from = a.pos;
        for (size_t k = a.crumb; k < m_trail.size(); ++k) { left += lengthXZ(m_trail[k] - from); from = m_trail[k]; }
        left += lengthXZ(you - from);
        if (left > a.gap + (a.speed > .1f ? 0.0f : .8f)) want = clampf((left - a.gap) * 1.6f, .5f, a.top);
        if (left > 45.0f) { std::vector<Vec3> on; if (a.shut <= 0 && m_ground->path(a.pos, m_trail.back(), on)) { a.way = on; a.leg = 0; a.crumb = m_trail.size() - 1; } a.shut = 2.0f; }
    } else if (a.walking()) {
        want = a.pace;
        if (a.leads) {
            // Whoever shows the way waits for him, and does not run him over when he comes back.
            const float d = lengthXZ(you - a.pos);
            const bool ahead = lengthXZ(you - a.way.back()) < lengthXZ(a.pos - a.way.back());       // he is there already
            want = ahead ? a.pace : d > 9.0f ? 0.0f : d > 6.0f ? a.pace * .55f : a.pace;
            if (want < .1f) { a.yaw = dampAngle(a.yaw, yawTo(a.pos, you), 6.0f, m_dt); }
        }
    }
    a.shut -= m_dt;
    a.speed = moveTowards(a.speed, want, (want > a.speed ? 5.0f : 9.0f) * m_dt);
    float go_ = a.speed * m_dt;
    bool went = false;
    while (go_ > 1e-5f) {
        Vec3 to;
        const bool crumbs = !a.walking();
        if (!crumbs) to = a.way[a.leg];
        else if (a.trails && a.crumb < m_trail.size()) to = m_trail[a.crumb];
        else if (a.trails && lengthXZ(you - a.pos) > a.gap * .7f) to = you;
        else break;
        const Vec3 d(to.x - a.pos.x, 0, to.z - a.pos.z);
        const float l = lengthXZ(d);
        if (l > .02f) { a.yaw = dampAngle(a.yaw, std::atan2(d.x, d.z), 9.0f, m_dt); went = true; }
        if (l > go_) { a.pos += d * (go_ / l); a.travel += go_; break; }
        a.pos = Vec3(to.x, 0, to.z); a.travel += l; go_ -= l;
        if (!crumbs) { if (++a.leg >= a.way.size()) { a.way.clear(); a.leg = 0; if (!a.trails) { a.speed = std::min(a.speed, 1.0f); break; } } }
        else if (a.crumb < m_trail.size()) ++a.crumb;
        else break;
    }
    if (!went && a.speed > 0 && !a.walking() && !a.trails) a.speed = 0;
    a.settle = moveTowards(a.settle, a.speed > .05f ? 0.0f : 1.0f, m_dt * (a.speed > .05f ? 6.0f : 3.0f));
    if (a.speed <= .05f && a.face != IncidentActor::kAhead) {
        const Vec3 at = a.face == YOU ? you : m_cast[(size_t)a.face].pos;
        if (lengthXZ(at - a.pos) > .3f) a.yaw = dampAngle(a.yaw, yawTo(a.pos, at), 5.0f, m_dt);
    }
    if (a.leaving || (m_clearing && !a.stays) || (m_clearing && m_after > 20.0f)) {
        const Vec3 d = a.pos - m_feed.eye;
        const float away = lengthXZ(d);
        const bool unseen = dot(normalizeSafe(Vec3(d.x, 0, d.z), Vec3(0, 0, 1)), normalizeSafe(Vec3(m_feed.aim.x, 0, m_feed.aim.z), Vec3(0, 0, 1))) < .1f;
        if (away > 95.0f || (unseen && away > 16.0f)) a.here = false;
        else if (a.leaving && !a.walking() && a.shut <= 0) { a.shut = 4.0f; if (!m_ground->flight(a.pos, m_feed.player, 130.0f, m_rng, a.way)) a.way.clear(); a.leg = 0; a.pace = a.top = 1.3f; }
    }
    (void)i;
}

// ---- talk --------------------------------------------------------------------------------------
void IncidentPlay::say(int i, const char* text) {
    if (m_talk.empty()) m_line = 0;
    m_talk.push_back({ i, filled(text) });
}
void IncidentPlay::bark(int i, const char* text, float secs) {
    for (Bark& b : m_barks) if (b.who == i) { b.text = filled(text); b.left = secs; return; }
    m_barks.push_back({ i, filled(text), secs });
}
void IncidentPlay::ask(std::initializer_list<IncidentOption> o) { m_options.assign(o); m_picked.clear(); m_asking = true; }

void IncidentPlay::speech() {
    for (Bark& b : m_barks) b.left -= m_dt;
    m_barks.erase(std::remove_if(m_barks.begin(), m_barks.end(), [](const Bark& b) { return b.left <= 0; }), m_barks.end());
    if (m_talk.empty()) return;
    m_line += m_dt;
    if (m_talk[0].who >= 0) hum(CityVoiceKind::Murmur, mouth(m_talk[0].who), .35f);
    if (m_line >= lasts(m_talk[0].text)) { m_talk.erase(m_talk.begin()); m_line = 0; }
}
Vec3 IncidentPlay::mouth(int i) const {
    if (i < 0) return m_feed.player + Vec3(0, 1.7f, 0);
    const IncidentActor& a = m_cast[(size_t)i];
    return a.aboard ? m_feed.player + Vec3(0, 1.5f, 0) : a.pos + Vec3(0, a.up + (a.beast == AnimalKind::Count ? 1.72f * a.scale : .6f), 0);
}
void IncidentPlay::lines(std::vector<IncidentLine>& out) const {
    auto name = [&](int i) { return i == YOU ? std::string("You") : i < 0 ? std::string() : m_cast[(size_t)i].name; };
    if (!m_talk.empty()) out.push_back({ name(m_talk[0].who), m_talk[0].text, mouth(m_talk[0].who), lasts(m_talk[0].text) - m_line, m_talk[0].who == YOU, false });
    for (const Bark& b : m_barks) out.push_back({ name(b.who), b.text, mouth(b.who), b.left, b.who == YOU, true });
}
std::vector<std::string> IncidentPlay::choices() const {
    std::vector<std::string> out;
    if (m_asking && m_talk.empty() && !m_over) for (const IncidentOption& o : m_options) out.push_back(filled(o.label));
    return out;
}

// ---- the one key --------------------------------------------------------------------------------
bool IncidentPlay::press(const Vec3& at, float r, const char* prompt, int tag) {
    const uint32_t id = hash(prompt, tag);
    m_spots.push_back({ at, r, filled(prompt), 0.0f, id, false });
    return m_fired == id;
}
bool IncidentPlay::hold(const Vec3& at, float r, float secs, const char* prompt, int tag) {
    const uint32_t id = hash(prompt, tag);
    m_spots.push_back({ at, r, filled(prompt), secs, id, false });
    for (const Held& h : m_holds) if (h.id == id && h.t >= secs) return true;
    return false;
}
bool IncidentPlay::there(const Vec3& at, float r, const char* goal, bool wheels) {
    if (lengthXZ(at - m_mark) > 6.0f) { m_best = 1e9f; m_bestFor = 0; }          // somewhere else now: the way there is counted anew
    m_goalNow = filled(goal); m_mark = at; m_marked = true; m_markWheels = wheels;
    return m_feed.driving == wheels && lengthXZ(at - m_feed.player) < r && (!wheels || lengthXZ(m_feed.velocity) < 1.5f);
}

// Which of the things that can be done he is nearest to, and whether he is doing it.
void IncidentPlay::choose() {
    m_tasks.clear();
    int best = -1;
    float most = 1e9f;
    for (size_t i = 0; i < m_spots.size(); ++i) {
        const Spot& s = m_spots[i];
        m_tasks.push_back({ s.secs > 0 ? IncidentTask::Hold : IncidentTask::Press, s.at, s.r, s.prompt });
        const float d = lengthXZ(s.at - m_feed.player);
        if (!m_feed.driving && d < s.r && d < most) { most = d; best = (int)i; }
    }
    if (m_marked) m_tasks.push_back({ m_markWheels ? IncidentTask::Drive : IncidentTask::Go, m_mark, 1.0f, m_goalNow });
    m_goal = m_goalNow;
    m_fired = 0; m_share = 0; m_prompt.clear();
    const bool answers = m_asking && !m_options.empty();
    if (best < 0 || answers) {
        // Nothing to be done here, or a question coming: the key hurries the talk along.
        if (m_feed.press && talking() && m_line > .25f) m_line = 1e6f;
        return;
    }
    const Spot& s = m_spots[(size_t)best];
    if (s.secs <= 0) {
        m_prompt = "F  " + s.prompt;
        if (m_feed.press) { m_fired = s.id; engage(); }
        return;
    }
    m_prompt = "Hold F  " + s.prompt;
    Held* h = nullptr;
    for (Held& q : m_holds) if (q.id == s.id) h = &q;
    if (!h) { m_holds.push_back({ s.id, 0.0f }); h = &m_holds.back(); }
    if (m_feed.held) { h->t += m_dt; engage(); } else h->t = std::max(0.0f, h->t - .5f * m_dt);
    m_share = saturate(h->t / s.secs);
}

// He may walk off. When he has, everybody goes on without him.
void IncidentPlay::patience() {
    float away = 1e9f;
    for (const IncidentActor& a : m_cast) if (a.here) away = std::min(away, a.aboard ? 0.0f : lengthXZ(a.pos - m_feed.player));
    if (away > 1e8f) {                                    // they sit in a car, or have gone: their things, and the place
        away = lengthXZ(m_at.at - m_feed.player);
        for (const IncidentProp& p : m_props) if (p.here) away = std::min(away, p.on == YOU ? 0.0f : lengthXZ(p.pos - m_feed.player));
    }
    if (!m_engaged) away = std::min(away, lengthXZ(m_at.at - m_feed.player));              // where it is, whoever is there
    m_seen = m_seen || away < 30.0f;
    if (!m_engaged) {
        m_alone = away > 85.0f ? m_alone + m_dt : 0.0f;
        if (m_alone > 2.0f || m_age > 260.0f) { m_picked.clear(); undone(); }
        return;
    }
    if (m_patient) return;
    bool lost = away > m_leash;
    if (m_marked) {
        // With somewhere to go he may be anywhere, as long as he gets nearer now and then.
        const float d = lengthXZ(m_mark - m_feed.player);
        if (d < m_best - 3.0f) { m_best = d; m_bestFor = 0; } else m_bestFor += m_dt;
        lost = m_bestFor > 100.0f || (away > m_leash && d > m_best + 90.0f);
    } else { m_best = 1e9f; m_bestFor = 0; }
    m_alone = lost ? m_alone + m_dt : 0.0f;
    if (m_alone > 6.0f) { m_picked.clear(); dropped(); }
}

void IncidentPlay::end(const char* key) {
    if (m_over) return;
    m_over = true; m_ending = key; m_limit = -1.0f; m_asking = false; m_options.clear(); m_marked = false; m_goalNow.clear();
}
bool IncidentPlay::empty() const {
    for (const IncidentActor& a : m_cast) if (a.here && !a.aboard) return false;
    for (const IncidentProp& p : m_props) {
        const Vec3 d = p.pos - m_feed.eye;
        if (p.here && p.on == -9 && lengthXZ(d) < 60.0f && (lengthXZ(d) < 14.0f || dot(normalizeSafe(Vec3(d.x, 0, d.z), Vec3(0, 0, 1)), normalizeSafe(Vec3(m_feed.aim.x, 0, m_feed.aim.z), Vec3(0, 0, 1))) > .1f)) return false;
    }
    return m_talk.empty();
}

void IncidentPlay::step(const IncidentFeed& f, float dt) {
    m_feed = f; m_dt = dt;
    // The trail: a crumb every half metre, and none that nobody will follow any more.
    if (!f.driving && lengthXZ(f.player - m_trail.back()) > .5f) {
        // Taken somewhere at once, by a train or a lift: what is behind him is no way.
        if (lengthXZ(f.player - m_trail.back()) > 8.0f) { m_trail.clear(); for (IncidentActor& a : m_cast) a.crumb = 0; }
        m_trail.push_back(Vec3(f.player.x, 0, f.player.z));
        if (m_trail.size() > 400) { m_trail.erase(m_trail.begin(), m_trail.begin() + 100); for (IncidentActor& a : m_cast) a.crumb = a.crumb > 100 ? a.crumb - 100 : 0; }
    }
    for (IncidentProp& p : m_props) { p.was = p.pos; p.yawWas = p.yaw; p.rollWas = p.roll; p.pitchWas = p.pitch; }
    for (size_t i = 0; i < m_cast.size(); ++i) move(m_cast[i], (int)i);
    m_age += dt;
    if (!m_over) {
        if (m_asking && m_picked.empty() && m_talk.empty() && f.choice >= 0 && f.choice < (int)m_options.size()) {
            const IncidentOption o = m_options[(size_t)f.choice];
            engage();
            m_asking = false; m_options.clear();
            say(YOU, o.label);
            m_picked = o.key;
        }
        if (m_limit > 0) m_limit = std::max(0.0f, m_limit - dt);
        m_spots.clear(); m_marked = false; m_goalNow.clear();
        m_first = m_fresh; m_fresh = false;
        run();
        if (!m_over) patience();
        if (!m_over) { choose(); m_clock += dt; }
        if (m_over) { m_spots.clear(); m_tasks.clear(); m_prompt.clear(); m_goal.clear(); m_share = 0; }
    } else {
        m_after += dt;
        if (f.press && talking() && m_line > .25f) m_line = 1e6f;
        if (m_talk.empty() || m_after > 14.0f) for (size_t i = 0; i < m_cast.size(); ++i) {
            IncidentActor& a = m_cast[i];
            if (a.here && !a.leaving && !a.stays && !a.aboard && a.beast == AnimalKind::Count && !a.walking()) leave((int)i);
            else if (a.beast != AnimalKind::Count && !a.walking() && !a.trails && a.up <= 0) leave((int)i, 1.6f);
        }
        if (m_after > 3.0f) m_clearing = true;
    }
    speech();
    for (Voice& v : m_voices) v.left -= dt;
    m_voices.erase(std::remove_if(m_voices.begin(), m_voices.end(), [](const Voice& v) { return v.left <= 0; }), m_voices.end());
}

void IncidentPlay::noise(CityVoiceKind k, const Vec3& at, float gain, float secs, int variant) {
    EventNoise n;
    n.kind = k; n.variant = variant; n.pos = at; n.gain = gain; n.id = mix(m_seed, 9000u + ++m_done);
    m_voices.push_back({ n, secs });
}
void IncidentPlay::hum(CityVoiceKind k, const Vec3& at, float gain, int variant) {
    const uint32_t id = mix(m_seed, 70u + (uint32_t)k * 8u + (uint32_t)variant);
    for (Voice& v : m_voices) if (v.n.id == id) { v.left = .12f; v.n.pos = at; v.n.gain = gain; return; }
    EventNoise n;
    n.kind = k; n.variant = variant; n.pos = at; n.gain = gain; n.id = id;
    m_voices.push_back({ n, .12f });
}

// ---- to be seen ---------------------------------------------------------------------------------
Mat4 IncidentPlay::held(const IncidentProp& p, float alpha) const {
    Vec3 at = m_feed.player;
    float yaw = std::atan2(m_feed.aim.x, m_feed.aim.z), scale = 1, step_ = 0;
    if (p.on >= 0) {
        const IncidentActor& a = m_cast[(size_t)p.on];
        at = lerp(a.was, a.pos, alpha) + Vec3(0, a.up, 0); yaw = a.yawWas + wrapPi(a.yaw - a.yawWas) * alpha; scale = a.scale; step_ = std::sin(lerpf(a.travelWas, a.travel, alpha) * 4.4f);
    } else if (lengthXZ(m_feed.velocity) > .4f) yaw = std::atan2(m_feed.velocity.x, m_feed.velocity.z);
    Vec3 o;
    float pitch = 0, roll = 0;
    switch (p.hold) {
    case IncidentHold::Chest: o = Vec3(0, 1.10f + .012f * step_, .36f); break;
    case IncidentHold::Hip:   o = Vec3(.30f, .72f, .04f + .05f * step_); break;
    case IncidentHold::Back:  o = Vec3(0, 1.06f + .010f * step_, -.24f); roll = .35f; break;
    case IncidentHold::Hand:  o = Vec3(.27f, p.what == IncidentThing::Bouquet ? .98f : .78f, .06f + .09f * step_); break;
    case IncidentHold::Head:  o = Vec3(0, 1.80f, 0); break;
    case IncidentHold::Under: o = Vec3(-.26f, 1.05f, .05f); pitch = .1f; break;
    }
    const Vec3 r(std::cos(yaw), 0, -std::sin(yaw));
    return nykit::pose(at + (r * o.x + Vec3(0, o.y, 0) + heading(yaw) * o.z) * scale, yaw + p.yaw, pitch + p.pitch, roll + p.roll, p.scale);
}

void IncidentPlay::show(EventScene& s, std::vector<IncidentPiece>& things, std::vector<AnimalPose>& animals, float alpha, const IncidentFeed& f) const {
    // Both hands before the belly: whoever carries a pot or a box there.
    auto laden = [&](size_t i) {
        for (const IncidentProp& p : m_props) if (p.here && p.on == (int)i && p.hold == IncidentHold::Chest && p.what != IncidentThing::PaperSheet) return true;
        return false;
    };
    for (const IncidentActor& a : m_cast) {
        if (!a.here || a.aboard) continue;
        const Vec3 at = lerp(a.was, a.pos, alpha) + Vec3(0, a.up, 0);
        const float yaw = a.yawWas + wrapPi(a.yaw - a.yawWas) * alpha, travel = lerpf(a.travelWas, a.travel, alpha);
        if (a.beast != AnimalKind::Count) {
            animals.push_back(incidentBeast(a.beast, a.coat, at, yaw, travel, a.speed, a.scale, (float)std::fmod(f.seconds, 3600.0), a.sits && a.speed < .05f));
            AnimalPose& b = animals.back();
            b.body.m[3][1] += landAt(at);                  // relief: every foot on its own ground
            for (Vec3& foot : b.foot) foot = landUp(foot);
            continue;
        }
        EventPerson e;
        e.pos = at; e.yaw = yaw; e.travel = travel; e.seed = a.seed; e.scale = a.scale; e.member = a.member;
        e.act = a.act; e.carry = a.carry; e.prop = a.prop; e.fit = a.fit; e.level = a.level;
        e.raised = a.up > 0;
        const bool overLegs = a.pose >= EventPose::Rope && a.pose <= EventPose::Wave;       // arms that go with a walk
        if (a.speed > kRun && !overLegs) { e.pose = EventPose::Run; e.speed = a.speed; e.settle = 0; }
        else if (overLegs) { e.pose = a.pose; e.speed = a.speed > .05f ? std::min(a.speed, kRun) : 0; e.settle = 1; }
        else if (a.settle < .999f && (a.speed > .05f || a.pose == EventPose::Folk)) {
            // On the way into what he does when he stands: the walk fades out under it.
            e.pose = a.pose == EventPose::Folk && a.settle > 0 ? EventPose::Folk : EventPose::Walk;
            e.speed = std::max(a.speed, .3f); e.settle = a.settle;
            if (e.pose == EventPose::Walk) e.settle = 0;
        } else { e.pose = a.pose == EventPose::Walk ? EventPose::Folk : a.pose; e.settle = 1; }
        if ((e.pose == EventPose::Walk || (e.pose == EventPose::Folk && !folkSits(e.act) && e.act != FolkAct::Kneel)) && laden((size_t)(&a - m_cast.data()))) {
            // The bearer of a sign holds his hands so; the cup he gets instead is inside the box.
            if (e.pose == EventPose::Folk) e.speed = 0;
            e.pose = EventPose::Sign; e.prop = EventThing::Cup; e.settle = 1;
        }
        const Vec3 to = (a.face == YOU ? f.player : a.face >= 0 ? m_cast[(size_t)a.face].pos : a.pos + heading(yaw) * 3.0f) - at;
        e.hold = Vec3(to.x * std::cos(yaw) - to.z * std::sin(yaw), 1.4f, to.x * std::sin(yaw) + to.z * std::cos(yaw));
        s.people.push_back(e);
    }
    for (const IncidentProp& p : m_props) {
        if (!p.here || (p.on >= 0 && (!m_cast[(size_t)p.on].here || m_cast[(size_t)p.on].aboard)) || (p.on == YOU && f.driving)) continue;
        things.push_back({ p.what, p.on == -9 ? nykit::pose(lerp(p.was, p.pos, alpha), p.yawWas + wrapPi(p.yaw - p.yawWas) * alpha, lerpf(p.pitchWas, p.pitch, alpha), lerpf(p.rollWas, p.roll, alpha), p.scale) : held(p, alpha) });
        if (Land::floor) {
            // relief: a thing in somebody's hands stands as high as he does, one on a wall as the pavement before it; a car lies along the slope.
            using T = IncidentThing;
            Mat4& m = things.back().at;
            const bool wall = p.what >= T::MuralA && p.what <= T::MuralC;
            if (p.on == -9 && !wall) landUp(m, p.what >= T::Saloon && p.what <= T::SportCar);
            else m.m[3][1] += landAt(wall ? p.pos + heading(p.yaw) * .4f : p.on >= 0 ? m_cast[(size_t)p.on].pos : f.player);
        }
        const Vec3 half = incidentSolid(p.what);
        if (p.on == -9 && half.y > 0) {
            // A box along the axes round it, however it stands.
            const float c = std::fabs(std::cos(p.yaw)), n = std::fabs(std::sin(p.yaw));
            s.solids.push_back({ p.pos + Vec3(0, half.y, 0), Vec3(half.x * c + half.z * n, half.y, half.x * n + half.z * c) });
        }
    }
    for (const Voice& v : m_voices) s.noise.push_back(v.n);
    dress(s, alpha);
}

void IncidentPlay::roadUsers(std::vector<IncidentRoadUser>& out) const {
    auto road = [&](const Vec3& p) { return !m_ground->paved(p); };
    for (const IncidentActor& a : m_cast) if (a.here && !a.aboard && a.up <= 0 && road(a.pos)) out.push_back({ a.pos, heading(a.yaw) * a.speed, .4f, .4f, heading(a.yaw) });
    for (const IncidentProp& p : m_props) {
        const Vec3 half = incidentSolid(p.what);
        if (p.here && p.on == -9 && half.y > 0 && road(p.pos)) out.push_back({ p.pos, (p.pos - p.was) / m_dt, half.z, half.x, heading(p.yaw) });
    }
}

AnimalPose incidentBeast(AnimalKind k, int coat, const Vec3& pos, float yaw, float travel, float speed, float scale, float t, bool sits) {
    const AnimalShape& s = animalShape(k, coat);
    AnimalPose p;
    p.kind = k; p.look = coat; p.scale = scale;
    const Vec3 f = heading(yaw), r(f.z, 0, -f.x);
    const bool bird = isBird(k);
    const float L = s.thigh[0] + s.shank[0], stride = clampf(.55f * L + speed * .30f, .55f * L, 2.6f * L) * scale, moves = saturate(speed / .25f);
    float hip = 0;
    for (int i = 0; i < (bird ? 2 : 4); ++i) {
        // A trot: the legs across from each other together. The foot is on the ground for a little over half of it.
        const int end = bird ? 0 : i >> 1;
        const float side = i & 1 ? -1.0f : 1.0f, u = wrap01(travel / stride + ((i & 1) != end ? .5f : 0.0f)), duty = .56f;
        float z, y = 0;
        if (u < duty) z = stride * duty * (.5f - u / duty);
        else { const float v = (u - duty) / (1 - duty); z = stride * duty * (smoothstep01(v) - .5f); y = std::sin(PI * v) * .28f * L * scale; }
        const Vec3 o = s.foot[end];
        p.foot[i] = pos + r * (side * o.x * scale) + f * (o.z * scale + z * moves) + Vec3(0, y * moves, 0);
        hip += y;
    }
    const float bob = moves * .02f * L * std::sin(TWO_PI * 2.0f * travel / stride);
    const float sit = sits && !bird ? .42f : 0.0f;                    // the hind end down
    p.body = nykit::pose(pos + Vec3(0, (s.stand + bob - sit * .30f * L) * scale, 0) - f * (sit * .1f * L), yaw, s.pitch + sit, moves * .03f * std::sin(TWO_PI * travel / stride), scale);
    p.headYaw = moves > .5f ? 0.0f : .5f * folk::drift(t, 7u + (uint32_t)coat, 3.0f, .8f);
    p.headPitch = -sit * .8f + .06f * std::sin(t * 1.3f);
    if (bird) p.headOut = moves * .02f * std::sin(TWO_PI * 2.0f * travel / stride);
    p.tailYaw = k == AnimalKind::Dog ? .5f * std::sin(t * (sits ? 9.0f : 6.0f)) : .3f * std::sin(t * 1.1f);
    p.tailPitch = k == AnimalKind::Cat ? .5f : .2f;
    p.footYaw = yaw;
    return p;
}

} // namespace pm
