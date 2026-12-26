// Which places are awake, the clock they think by, and what the player can do.
#include "CityAnimals.h"
#include "CityEventsStage.h"
#include "../world/NyHarbourKit.h"
#include "../world/NyRelief.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>

namespace pm {
using nykit::heading;
using nykit::kUp;
using folk::mix;
using folk::unit;

// ---- relief ----
namespace {
constexpr float kLedge = .6f;                                // from here up it is a wall's, a roof's: that goes with its house
float landAt(const Vec3& plan) { return plan.y < -.6f ? 0.0f : plan.y > kLedge ? NyRelief::datum(plan) : Land::streetAt(plan.x, plan.z); }
// Whoever comes to them, down on the plan. Under the ground nothing was lifted.
Vec3 planned(Vec3 p) { if (p.y >= -.6f) p.y -= Land::floorAt(p.x, p.z); return p; }
Vec3 real(Vec3 plan) { plan.y += landAt(plan); return plan; }
}
void CityAnimals::ground(const AnimalSite& s, Animal& a, float dt) const {
    if (!Land::street) return;
    a.slope = false;
    if (s.at.y < -1.0f) { a.land = 0; return; }
    const Vec3& p = a.now.pos;
    if (a.tree >= 0 && a.mood != AnimalMood::Flee) {         // on a trunk, or on the way to or from it
        const NyTree& t = m_trees[(size_t)a.tree];
        const Vec3 foot = a.mood != AnimalMood::Leap ? t.pos : a.to.y > a.from.y ? a.from : a.to;
        const float tree = Land::streetAt(t.pos.x, t.pos.z), k = a.mood == AnimalMood::Leap ? smoothstep01(a.t / a.until) : 0.0f;
        a.land = a.mood != AnimalMood::Leap ? tree : a.to.y > a.from.y ? lerpf(landAt(foot), tree, k) : lerpf(tree, landAt(foot), k);
    } else if (a.mood == AnimalMood::Leap) a.land = lerpf(landAt(a.from), landAt(a.to), saturate((a.t - .22f) / std::max(a.until - .22f, .01f)));
    else if (isBird(a.kind) && !a.now.legs && !s.wet) {      // in the air: over there by the time it lands
        const float want = a.mood == AnimalMood::Down && s.place == AnimalPlace::Flock ? landAt(a.goal) : s.place == AnimalPlace::Tower ? Land::streetAt(p.x, p.z) : Land::streetAt(s.at.x, s.at.z);
        a.land = dt > 0 ? moveTowards(a.land, want, 1.5f * dt) : want;
    } else {
        a.slope = p.y <= kLedge;
        a.land = landAt(p);
    }
}

void CityAnimals::init(const NewYork& city, const RoadNet& net, const StandTops& tops, const NyDetail* detail, uint32_t seed) {
    m_ground.init(city, net, tops, detail);
    m_awake.clear(); m_alarms.clear(); m_voices.clear(); m_noise.clear(); m_people.clear(); m_near.clear();
    m_left = m_wake = 0; m_blend = 1; m_voice = 1;
    survey(detail, seed);
}

void CityAnimals::sound(CityVoiceKind k, int variant, const Vec3& p, float gain, float lasts) {
    Voice v;
    v.n.kind = k; v.n.variant = variant; v.n.pos = real(p); v.n.gain = gain; v.n.id = 0xA0000000u + (++m_voice & 0xffffu);
    v.left = lasts;
    if (m_voices.size() < 12) m_voices.push_back(v);
}

void CityAnimals::alarm(const Vec3& pos, float radius) { if (m_alarms.size() < 16) m_alarms.push_back({ planned(pos), radius }); }

std::unique_ptr<AnimalGroup> CityAnimals::begin(int site) const {
    const AnimalSite& s = m_sites[(size_t)site];
    auto g = std::make_unique<AnimalGroup>();
    g->site = site;
    uint32_t rng = s.seed | 1u;
    for (int i = 0; i < 4; ++i) nykitRnd(rng);
    g->turn = nykitRnd(rng) < .5f ? 1.0f : -1.0f;
    const bool night = m_hour < 5.5f || m_hour > 20.8f || m_rain > .6f;
    const bool up = s.place == AnimalPlace::Flock && night && !s.wet && s.roosts.size() >= (size_t)s.count;
    g->mood = up ? AnimalMood::Roost : AnimalMood::Feed;
    g->until = 20;
    for (int i = 0; i < s.count; ++i) {
        Animal a;
        a.kind = s.kind; a.rng = mix(s.seed, (uint32_t)i + 50u) | 1u; a.slot = i;
        for (int k = 0; k < 3; ++k) rnd(a);
        a.look = (int)(rnd(a) * (float)animalLooks(s.kind)) % animalLooks(s.kind);
        if (s.kind == AnimalKind::Pigeon && rnd(a) < .5f) a.look = 0;          // most are plain grey
        a.scale = .92f + .16f * rnd(a);
        const AnimalShape& h = animalShape(a.kind, a.look);
        Vec3 p = s.spots.empty() ? s.at : s.spots[(size_t)i % s.spots.size()];
        float yaw = TWO_PI * rnd(a);
        if (up) { p = s.roosts[(size_t)i]; yaw = std::atan2(s.air.x - p.x, s.air.z - p.z); }
        if (s.place == AnimalPlace::Ledge) { a.slot = 0; yaw = std::atan2(s.dirs[0].x, s.dirs[0].z) + (rnd(a) < .5f ? PI : 0); }
        if (s.place == AnimalPlace::Walk || s.place == AnimalPlace::Stray) { p = s.at; yaw = s.yaw; }
        if (s.place == AnimalPlace::Walk) {
            const cityevent::Lap lap{ s.half, .70f };
            g->s = lap.length() * nykitRnd(rng);
            Vec3 l;
            lap.at(g->s, l, yaw);
            yaw += s.yaw;
            g->owner = s.at + cross(kUp, heading(s.yaw)) * l.x + heading(s.yaw) * l.z; g->ownerYaw = yaw;
            p = g->owner + heading(yaw) * .6f + cross(kUp, heading(yaw)) * .5f;
        }
        if (s.place == AnimalPlace::Tower) { p = s.air + Vec3(s.turn, 0, 0); a.vel = Vec3(0, 0, -h.fly); }
        if (s.place == AnimalPlace::Trees) p = s.spots[(size_t)(i * 3 + 1) % s.spots.size()];
        a.now.pitch = isBird(a.kind) ? h.pitch : 0;
        a.now.legs = !s.wet;
        place(a, p, yaw);
        if (s.wet) a.now.fore = a.now.hind = h.high * .20f / h.stand;
        if (s.place == AnimalPlace::Tower) { a.vel = Vec3(0, 0, -h.fly); a.now.spread = 1; to(a, AnimalMood::Wheel, 20); }
        else if (s.place == AnimalPlace::Rats) { a.slot = i % (int)s.spots.size(); a.shown = false; to(a, AnimalMood::Hide, .5f + 3 * rnd(a)); }
        else if (up) to(a, AnimalMood::Roost, 20);
        else to(a, AnimalMood::Still, .3f + 1.5f * rnd(a));
        a.goal = p;
        a.was = a.now;
        ground(s, a, 0);
        a.landWas = a.land;
        g->all.push_back(a);
    }
    if (s.place == AnimalPlace::Walk) { g->ownerWas[0] = g->owner.x; g->ownerWas[1] = g->owner.z; g->ownerWas[2] = g->s; }
    return g;
}

// The nearest places come to life before they can be seen; those left behind are given up.
void CityAnimals::wake(const AnimalFeed& f) {
    const bool below = f.eye.y < -2.0f;
    auto away = [&](const AnimalSite& s) { return lengthXZ(s.at - f.eye) - s.radius; };
    auto sight = [&](const AnimalSite& s) { return s.place == AnimalPlace::Flock ? animalShape(s.kind, 0).sight + 12 : s.place == AnimalPlace::Tower ? 700.0f : animalShape(s.kind, 1).sight + 10; };
    for (size_t i = m_awake.size(); i-- > 0;) {
        const AnimalSite& s = m_sites[(size_t)m_awake[i]->site];
        const bool friend_ = !m_awake[i]->all.empty() && m_awake[i]->all[0].trust > 0;
        if ((away(s) > sight(s) + 25 && !friend_) || below != (s.at.y < -1.0f)) m_awake.erase(m_awake.begin() + (std::ptrdiff_t)i);
    }
    std::vector<std::pair<float, int>> want;
    for (size_t i = 0; i < m_sites.size(); ++i) {
        const AnimalSite& s = m_sites[i];
        if (below != (s.at.y < -1.0f)) continue;
        const float d = away(s);
        if (d > sight(s)) continue;
        bool there = false;
        for (const auto& g : m_awake) there = there || g->site == (int)i;
        if (!there) want.push_back({ s.place == AnimalPlace::Tower ? -1.0f : d, (int)i });
    }
    std::sort(want.begin(), want.end());
    for (const auto& w : want) {
        if ((int)m_awake.size() >= most) {
            // A nearer place takes the turn of the farthest, when that is well out of sight.
            size_t far_ = 0;
            float worst = 0;
            for (size_t k = 0; k < m_awake.size(); ++k) { const AnimalSite& s = m_sites[(size_t)m_awake[k]->site]; const float d = s.place == AnimalPlace::Tower || m_awake[k]->all[0].trust > 0 ? 0 : away(s); if (d > worst) { worst = d; far_ = k; } }
            if (worst < w.first + 20) break;
            m_awake.erase(m_awake.begin() + (std::ptrdiff_t)far_);
        }
        m_awake.push_back(begin(w.second));
    }
}

void CityAnimals::think(const AnimalFeed& f) {
    const float dt = kThink;
    const size_t heard = m_alarms.size();
    for (auto& g : m_awake) {
        const AnimalSite& s = m_sites[(size_t)g->site];
        for (Animal& a : g->all) { a.was = a.now; a.landWas = a.land; }
        if (s.place != AnimalPlace::Flock) g->t += s.place == AnimalPlace::Tower ? 0 : dt;
        if (s.place != AnimalPlace::Flock) g->food = std::max(0.0f, g->food - dt);
        g->ownerWas[0] = g->owner.x; g->ownerWas[1] = g->owner.z; g->ownerWas[2] = g->s;
        switch (s.place) {
        case AnimalPlace::Flock: flock(*g, s, f, dt); break;
        case AnimalPlace::Ledge: for (Animal& a : g->all) cat(*g, s, a, dt); break;
        case AnimalPlace::Walk: owner(*g, s, dt); for (Animal& a : g->all) dog(*g, s, a, dt); break;
        case AnimalPlace::Stray: for (Animal& a : g->all) dog(*g, s, a, dt); break;
        case AnimalPlace::Rats: for (Animal& a : g->all) rat(*g, s, a, dt); break;
        case AnimalPlace::Trees: for (Animal& a : g->all) squirrel(*g, s, a, dt); break;
        case AnimalPlace::Tower: hawk(*g, s, dt); break;
        default: break;
        }
        for (Animal& a : g->all) ground(s, a, dt);
    }
    // Everybody has heard those; what was raised during this thought waits for the next.
    m_alarms.erase(m_alarms.begin(), m_alarms.begin() + (std::ptrdiff_t)heard);
}

void CityAnimals::update(const AnimalFeed& world, float dt) {
    AnimalFeed f = world;
    f.eye = planned(f.eye); f.player = planned(f.player);
    dt = clampf(dt, 0, .25f);
    m_seconds = f.seconds; m_hour = f.hour; m_rain = f.rain; m_player = f.player; m_playerVel = f.playerVel; m_eye = f.eye; m_afoot = f.afoot;
    m_wake -= dt;
    if (m_wake <= 0 || m_awake.empty()) { wake(f); m_wake = .4f; }
    m_near.clear();
    if (f.afoot) m_near.push_back({ f.player, f.playerVel, .35f, false, true });
    for (int i = 0; i < f.count; ++i) { const AnimalThreat& t = f.about[i]; if (lengthSq(t.pos - world.eye) < sq(150.0f)) m_near.push_back({ planned(t.pos), t.vel, t.radius, t.car, false }); }
    m_left += dt;
    int n = 0;
    const double each = 1.0 / 30.0;
    // A hair early, so that a frame which ends on a thought has it, whatever was added up.
    while (m_left >= each - 1e-5 && n < 8) { think(f); m_left -= each; ++n; }
    if (n == 8) m_left = std::min(m_left, each * .99);
    m_blend = saturate((float)(m_left / each));
    interact(f);
    // Those with dogs, as the events' people: a walk that is a function of the metres walked.
    m_people.clear();
    for (const auto& g : m_awake) {
        const AnimalSite& s = m_sites[(size_t)g->site];
        if (s.place != AnimalPlace::Walk || lengthXZ(g->owner - f.eye) > 110) continue;
        EventPerson p;
        const cityevent::Lap lap{ s.half, .70f };
        Vec3 l;
        float yaw;
        p.travel = lerpf(g->ownerWas[2], g->s, m_blend);
        lap.at(p.travel, l, yaw);
        p.pos = real(s.at + cross(kUp, heading(s.yaw)) * l.x + heading(s.yaw) * l.z); p.yaw = s.yaw + yaw;
        p.pose = EventPose::Walk; p.speed = 1.05f; p.settle = g->settle; p.seed = s.seed; p.scale = .95f + .10f * unit(s.seed, 9);
        m_people.push_back(p);
    }
    m_noise.clear();
    for (Voice& v : m_voices) { v.left -= dt; if (v.left > 0) m_noise.push_back(v.n); }
    m_voices.erase(std::remove_if(m_voices.begin(), m_voices.end(), [](const Voice& v) { return v.left <= 0; }), m_voices.end());
}

void CityAnimals::bodies(std::vector<EventSpot>& out) const {
    for (const auto& g : m_awake)
        for (const Animal& a : g->all) if (a.kind == AnimalKind::Dog && a.shown) out.push_back({ shown(a).pos, .35f * animalShape(a.kind, a.look).length, true });
}

namespace {
bool friendly(const Animal& a) { return (a.kind == AnimalKind::Dog || a.kind == AnimalKind::Cat) && a.mood != AnimalMood::Leap && a.mood != AnimalMood::Flee && a.mood != AnimalMood::Beg; }
}

bool CityAnimals::offer(char* out, int n) const {
    if (!m_afoot) return false;
    for (const auto& g : m_awake)
        for (const Animal& a : g->all)
            if (friendly(a) && lengthXZ(a.now.pos - m_player) < 1.55f && a.now.pos.y - m_player.y > -.5f && a.now.pos.y - m_player.y < 1.6f) {
                std::snprintf(out, (size_t)n, a.kind == AnimalKind::Dog ? "F  pet the dog" : "F  stroke the cat");
                return true;
            }
    for (const auto& g : m_awake) {
        const AnimalSite& s = m_sites[(size_t)g->site];
        if ((s.place != AnimalPlace::Flock && s.place != AnimalPlace::Trees) || g->food > 3 || g->mood == AnimalMood::Roost || std::fabs(s.at.y - m_player.y) > 1) continue;
        const float d = lengthXZ(s.at - m_player);
        if (d > s.radius + 3.0f || lengthXZ(m_playerVel) > 2.2f) continue;
        std::snprintf(out, (size_t)n, "F  scatter some crumbs");
        return true;
    }
    return false;
}

void CityAnimals::interact(const AnimalFeed& f) {
    char text[64];
    if (!f.press || !offer(text, 64)) return;
    if (text[3] != 's' || text[4] != 'c') {
        for (auto& g : m_awake)
            for (Animal& a : g->all) {
                if (!friendly(a) || lengthXZ(a.now.pos - m_player) >= 1.55f || std::fabs(a.now.pos.y - m_player.y - .55f) > 1.05f) continue;
                const AnimalSite& s = m_sites[(size_t)g->site];
                a.wag = a.kind == AnimalKind::Dog ? 1.2f : 0.0f; a.trust = s.place == AnimalPlace::Stray ? 80.0f : 12.0f;
                to(a, a.kind == AnimalKind::Dog ? AnimalMood::Beg : AnimalMood::Still, 3.6f);
                g->pause = 4.2f;
                if (a.kind == AnimalKind::Dog) sound(CityVoiceKind::Dog, a.look, a.now.pos + kUp * .5f, .5f, 1.2f);
                if (std::find(m_friends.begin(), m_friends.end(), s.seed) == m_friends.end()) {
                    m_friends.push_back(s.seed);
                    ++m_petted;
                    if (s.place == AnimalPlace::Stray) say("It has decided that you are its friend.");
                    if (m_petted % 10 == 0) { m_reward += 50; say("Ten animals know you by now. The shelter on the corner sends you fifty dollars."); }
                }
                return;
            }
        return;
    }
    for (auto& g : m_awake) {
        const AnimalSite& s = m_sites[(size_t)g->site];
        if ((s.place != AnimalPlace::Flock && s.place != AnimalPlace::Trees) || g->food > 3 || g->mood == AnimalMood::Roost || std::fabs(s.at.y - m_player.y) > 1 || lengthXZ(s.at - m_player) > s.radius + 3.0f) continue;
        // Thrown towards them, and not on anybody's feet.
        const Vec3 d = s.at - m_player;
        g->crumbs = m_player + normalizeSafe(Vec3(d.x, 0, d.z), Vec3(0, 0, 1)) * std::min(2.4f, lengthXZ(d) + .8f);
        g->crumbs.y = s.at.y;
        if (!s.wet && !m_ground.free(g->crumbs, .3f)) g->crumbs = s.at;
        g->food = 26;
        for (Animal& a : g->all) if (a.now.legs && a.mood != AnimalMood::Flee && a.tree < 0) to(a, AnimalMood::Still, .2f + .8f * rnd(a));
        if (++m_fed % 12 == 0) { m_reward += 20; say("An old man on a bench has watched you feed the birds all week. He gives you twenty dollars for more bread."); }
        return;
    }
}

bool CityAnimals::notice(char* out, int n) {
    if (m_say.empty()) return false;
    std::snprintf(out, (size_t)n, "%s", m_say.front().c_str());
    m_say.erase(m_say.begin());
    return true;
}

std::string CityAnimals::save() const {
    std::ostringstream o;
    o << "animals 1 " << m_petted << ' ' << m_fed << ' ' << m_friends.size();
    for (uint32_t f : m_friends) o << ' ' << f;
    return o.str();
}
bool CityAnimals::load(const std::string& text) {
    std::istringstream in(text);
    std::string word;
    int version = 0, petted = 0, fed = 0;
    size_t n = 0;
    if (!(in >> word >> version >> petted >> fed >> n) || word != "animals" || version != 1 || n > 4096 || petted < 0 || fed < 0) return false;
    std::vector<uint32_t> all(n);
    for (uint32_t& f : all) if (!(in >> f)) return false;
    m_petted = petted; m_fed = fed; m_friends = std::move(all);
    return true;
}

} // namespace pm
