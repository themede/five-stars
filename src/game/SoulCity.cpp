#include "SoulCity.h"
#include "FolkBody.h"
#include "MindsRegulars.h"
#include "Psyche.h"
#include "SoulKnownFrom.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <sstream>

namespace pm {
using folk::mix;
using folk::unit;
namespace { double clockNow() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); } }

SoulCity::~SoulCity() { if (m_thread.joinable()) m_thread.join(); }

void SoulCity::init(Minds& minds, int day, float hour, uint32_t seed) {
    wait();
    m_minds = &minds; m_ready = false; m_made = false;
    m_day = day; m_hour = hour; m_off = 7 * (int)std::floor((double)day / 7.0);
    // The places are looked at here; the thread has a copy, and nobody else touches the souls until it is done.
    m_thread = std::thread(&SoulCity::make, this, SoulGround::of(minds.places(), minds.net()), soulsKnownFrom(minds.regulars(), minds.places()), seed, soulTime());
}

void SoulCity::make(SoulGround ground, std::vector<SoulKnown> known, uint32_t seed, double until) {
    souls.init(std::move(ground), seed, {}, std::move(known));
    know.init(souls, mix(seed, 71));
    you.init(souls, know);
    witness.init(souls, know, you, mix(seed, 72));
    // In small bites, or what they tell each other is lost.
    while (souls.now() < until - 1e-6) { souls.live(std::min(until, souls.now() + 0.1)); know.update(); }
    m_made = true;
}

void SoulCity::attach() {
    if (m_thread.joinable()) m_thread.join();
    legs.init(souls, m_minds->net(), m_minds->places());
    m_minds->setLegs(&legs);
    m_ready = true;
    if (!m_pending.empty()) { const std::string t = m_pending; m_pending.clear(); load(t); }
}

void SoulCity::wait() { if (m_thread.joinable()) { m_thread.join(); attach(); } }

void SoulCity::update(const SoulCityFeed& f, float dt) {
    (void)dt;
    if (!m_minds || !f.mind) return;
    m_f = f; m_mind = *f.mind;
    m_day = m_mind.day; m_hour = m_mind.hour;
    if (!m_ready) wait();                                     // whatever of it the loading has not taken
    if (!m_ready) return;
    const double t0 = clockNow();
    // A save, a night in a cell, a story: another day of the same week is found for them.
    const double gap = soulTime() - souls.now();
    if (gap < -1.0 || gap > 60.0) {
        const int today = (int)std::floor(souls.now() / 24.0), week = (((m_day - today) % 7) + 7) % 7;
        m_off = m_day - (today + week);
        if (soulTime() < souls.now() - 1.0) m_off -= 7;
    }
    SoulFeed s;
    s.day = m_day - m_off; s.hour = m_hour; s.year = (((f.year + m_off) % 365) + 365) % 365; s.rain = m_mind.rain; s.snow = f.snow; s.degrees = m_mind.degrees;
    souls.update(s, 0.00015);
    know.update();
    you.update();
    witness.update();
    legs.update(m_mind, f.clock);
    // Who is here.
    m_near.clear();
    for (const MindBody& b : m_minds->bodies()) {
        if (b.soul < 0 || !souls.is(b.soul)) continue;
        SoulNear n;
        n.soul = b.soul; n.key = b.key; n.life = b.life; n.pos = b.pos; n.yaw = b.yaw; n.high = 1.79f * b.scale; n.speed = b.speed; n.walks = b.walks; n.away = lengthXZ(b.pos - m_mind.player);
        n.nook = b.nook;
        n.phone = b.act == FolkAct::Call; n.pair = b.pair; n.mate = b.mate; n.sits = b.act == FolkAct::Sit || b.act == FolkAct::SitTalk;
        n.busy = b.carry == FolkCarry::Phone || b.act == FolkAct::Call || b.act == FolkAct::Phone || b.pair != 0;
        m_near.push_back(n);
    }
    listen();
    cost.last = clockNow() - t0;
    cost.mean = cost.mean * 0.995 + 0.005 * cost.last;
    cost.worst = std::max(cost.worst, cost.last);
}

// The slow things: faces are learnt, officers ask, the radio has got hold of it.
void SoulCity::listen() {
    if (m_mind.seconds < m_askAt) return;
    m_askAt = m_mind.seconds + 0.5;
    const double now = souls.now();
    for (const SoulNear& n : m_near) {
        if (n.away > 9.0f || !m_mind.afoot) continue;
        const Vec3 to = m_mind.player - n.pos;
        if (std::fabs(wrapPi(std::atan2(to.x, to.z) - n.yaw)) < 1.2f && std::fabs(to.y) < 2.5f) you.sees(n.soul, m_f.him, n.away, 0.5f);
    }
    for (const Vec3& o : m_f.officers)
        for (const SoulNear& n : m_near) {
            if (lengthXZ(n.pos - o) > 3.2f || n.speed > 1.8f) continue;
            SoulSight w;
            if (!witness.officerAsks(n.soul, w)) continue;
            Statement s;
            s.act = w.deed >= 0 && w.deed < kPoliceActs ? (PoliceAct)w.deed : PoliceAct::Nuisance; s.where = w.where; s.soul = n.soul;
            s.look.coat = w.looks.coat; s.look.car = w.looks.paint >= 0; s.look.paint = std::max(0, (int)w.looks.paint); s.look.plate = w.plate ? m_f.plate : 0; s.look.face = w.face; s.look.sure = w.sure;
            m_said.push_back(s);
        }
    for (SoulSight w; witness.take(w);) {
        Statement s;
        s.act = w.deed >= 0 && w.deed < kPoliceActs ? (PoliceAct)w.deed : PoliceAct::Nuisance; s.where = w.where; s.soul = w.soul;
        s.look.coat = w.looks.coat; s.look.car = w.looks.paint >= 0; s.look.paint = std::max(0, (int)w.looks.paint); s.look.face = w.face; s.look.sure = w.sure;
        m_said.push_back(s);
    }
    for (size_t i = 0; i < m_later.size();) {
        if (m_later[i].at > now) { ++i; continue; }
        know.broadcast(m_later[i].fact, m_later[i].share);
        m_later[i] = m_later.back(); m_later.pop_back();
    }
    for (size_t i = 0; i < m_lately.size();) if (m_mind.seconds - m_lately[i].seconds > 90.0) { m_lately[i] = m_lately.back(); m_lately.pop_back(); } else ++i;
}

int SoulCity::placeAt(const Vec3& p) const {
    int best = -1;
    float least = 90.0f;
    for (MindPlace k : { MindPlace::Shop, MindPlace::Eatery, MindPlace::Bar, MindPlace::House, MindPlace::Office, MindPlace::Stairs, MindPlace::Sight, MindPlace::Bench, MindPlace::Church, MindPlace::School, MindPlace::Hall }) {
        const int i = souls.ground().nearest(k, p, least);
        if (i >= 0) { const float d = lengthXZ(souls.ground().at(i).at - p) + (k == MindPlace::House || k == MindPlace::Bench ? 6.0f : 0.0f); if (d < least) { least = d; best = i; } }
    }
    return best;
}

// ---- something happens ----------------------------------------------------------------------------------
namespace {
struct As { SoulTale tale; float size; };
As asTale(PoliceAct a) {
    switch (a) {
    case PoliceAct::RedLight: case PoliceAct::Speeding: case PoliceAct::WrongWay: return { SoulTale::Reckless, 0.15f };
    case PoliceAct::PavementDrive: return { SoulTale::Reckless, 0.45f };
    case PoliceAct::Bump: return { SoulTale::Crash, 0.25f };
    case PoliceAct::HitAndRun: return { SoulTale::Hurt, 0.6f };
    case PoliceAct::Brandish: return { SoulTale::Threat, 0.4f };
    case PoliceAct::Shot: return { SoulTale::Shot, 0.55f };
    case PoliceAct::Assault: return { SoulTale::Fight, 0.45f };
    case PoliceAct::Robbery: return { SoulTale::Theft, 0.6f };
    case PoliceAct::CarTheft: return { SoulTale::Theft, 0.4f };
    case PoliceAct::Damage: return { SoulTale::Damage, 0.3f };
    case PoliceAct::Blast: return { SoulTale::Danger, 0.9f };
    case PoliceAct::Murder: return { SoulTale::Killed, 0.85f };
    case PoliceAct::HitOfficer: return { SoulTale::Fight, 0.75f };
    case PoliceAct::KillOfficer: return { SoulTale::Killed, 1.0f };
    default: return { SoulTale::Count, 0.0f };
    }
}
} // namespace

int SoulCity::did(PoliceAct a, const Vec3& where, float severity, uint32_t victim) {
    if (!m_ready) return -1;
    const As as = asTale(a);
    if (as.tale == SoulTale::Count) return -1;
    const PoliceActInfo& info = policeAct(a);
    const int whom = legs.soulOf(victim);
    int f = -1;
    for (Lately& l : m_lately) if (l.tale == as.tale && lengthXZ(l.where - where) < 40.0f && know.is(l.fact)) { f = l.fact; l.seconds = m_mind.seconds; }
    const bool fresh = f < 0;
    if (fresh) {
        SoulLooks looks;
        looks.coat = (int8_t)(m_f.him.driving ? -2 : m_f.him.coat); looks.paint = (int8_t)(m_f.him.driving ? m_f.him.paint : -1); looks.armed = m_f.him.armed;
        f = know.fact(as.tale, kSoulPlayer, whom >= 0 ? whom : kSoulNobody, placeAt(where), clampf(as.size * (0.7f + 0.3f * severity), 0.1f, 1.0f), 0.0f, &looks);
        m_lately.push_back({ as.tale, where, f, m_mind.seconds });
        if (as.size > 0.5f) m_later.push_back({ souls.now() + 0.7 + 0.6 * unit((uint32_t)f, (uint32_t)m_day), f, 0.10f + 0.30f * (as.size - 0.5f) });
    }
    const float h = m_mind.hour, sun = clampf(std::min(h - 5.5f, 19.5f - h), 0.45f, 1.0f);
    const SoulLight light{ sun, m_mind.rain, m_f.fog };
    int saw = 0;
    for (const SoulNear& n : m_near) {
        if (n.away > 60.0f && lengthXZ(n.pos - where) > info.heard) continue;
        if (!fresh && witness.of(n.soul, (int)a, 0.05)) continue;
        const Vec3 eye = n.pos + Vec3(0, 0.9f * n.high, 0), him = m_mind.player + Vec3(0, 1.2f, 0);
        SoulStand st;
        st.pos = n.pos; st.yaw = n.yaw; st.busy = n.busy; st.clear = !clear || clear(eye, him);
        saw += witness.sight(n.soul, f, (int)a, info.grade, info.heard, st, where, m_mind.player, m_f.him, light) >= 0;
    }
    if (whom >= 0) know.see(whom, f, 1.0f);
    return saw;
}

int SoulCity::seen(SoulTale t, const Vec3& where, float size, float amount) {
    if (!m_ready) return -1;
    int f = -1;
    for (Lately& l : m_lately) if (l.tale == t && lengthXZ(l.where - where) < 40.0f && know.is(l.fact)) { f = l.fact; l.seconds = m_mind.seconds; }
    if (f < 0) {
        f = know.fact(t, kSoulNobody, kSoulNobody, placeAt(where), size, amount);
        m_lately.push_back({ t, where, f, m_mind.seconds });
        if (size > 0.55f) m_later.push_back({ souls.now() + 0.5 + 0.8 * unit((uint32_t)f, 3u), f, 0.12f + 0.2f * (size - 0.5f) });
    }
    int saw = 0;
    const float far_ = 25.0f + 60.0f * size;
    for (const SoulNear& n : m_near) {
        const float d = lengthXZ(n.pos - where);
        if (d > far_ || (clear && d > 12.0f && !clear(n.pos + Vec3(0, 1.6f, 0), where + Vec3(0, 1.4f, 0)))) continue;
        know.see(n.soul, f, saturate(1.15f - d / far_));
        ++saw;
    }
    return saw;
}

void SoulCity::deed(uint32_t key, SoulDeed d, float size) {
    const int s = m_ready ? legs.soulOf(key) : -1;
    if (s >= 0) you.deed(s, d, size, &m_f.him);
}

// ---- Psyche ------------------------------------------------------------------------------------------------
void SoulCity::fromPsyche(Psyche& p) {
    for (Psyche::Lasting l; p.take(l);) {
        const int s = m_ready ? legs.soulOf(l.key) : -1;
        if (s < 0) continue;
        SoulDeed d;
        switch (l.what) {
        case PsyWhat::Bump: d = SoulDeed::Bump; break;
        case PsyWhat::Stare: case PsyWhat::Block: d = SoulDeed::Stared; break;
        case PsyWhat::Rush: d = SoulDeed::Frightened; break;
        case PsyWhat::Fist: d = l.weight < -0.45f ? SoulDeed::Struck : SoulDeed::Frightened; break;
        case PsyWhat::Threat: d = SoulDeed::Threatened; break;
        case PsyWhat::Helped: d = SoulDeed::Helped; break;
        case PsyWhat::Heroics: d = SoulDeed::Helped; break;
        case PsyWhat::Paid: d = SoulDeed::Gift; break;
        case PsyWhat::Greeted: d = SoulDeed::Greeted; break;
        case PsyWhat::Insulted: d = SoulDeed::Insulted; break;
        case PsyWhat::Theft: d = SoulDeed::Robbed; break;
        case PsyWhat::Crash: case PsyWhat::PavementCar: d = SoulDeed::DroveAt; break;
        default: continue;                                    // seen, not suffered: that is what did() is for
        }
        you.deed(s, d, clampf(0.4f + std::fabs(l.weight), 0.4f, 1.3f), &m_f.him);
    }
}

void SoulCity::toPsyche(std::vector<PsyPerson>& people) const {
    if (!m_ready) return;
    for (PsyPerson& p : people) {
        const int i = legs.soulOf(p.key);
        if (i < 0) continue;
        const Soul& s = souls.at(i);
        p.soul = i; p.kind = s.kind; p.is = s.is; p.age = s.age; p.woman = s.woman; p.child = s.child();
        p.joy = s.joy; p.anger = s.anger; p.fear = s.fear; p.sorrow = s.sorrow;
        const float away = lengthXZ(p.pos - m_mind.player);
        // Whom they do not know they have nothing against.
        if (away < 25.0f) { const SoulYou::Who w = you.knows(i, m_f.him, away); if (w.by != SoulKnowsBy::Not) p.regard = you.regard(i).good * saturate(0.4f + w.sure); }
    }
}

// ---- the police ------------------------------------------------------------------------------------------------
bool SoulCity::testify(int soul, PoliceAct a, PoliceLook& look, Vec3& where) {
    if (!m_ready || !souls.is(soul)) return true;
    int others = 0;
    const SoulNear* me = nearOf(soul);
    if (me) for (const SoulNear& n : m_near) others += n.soul != soul && lengthSq(n.pos - me->pos) < 400.0f;
    if (!witness.rings(soul, (int)a, policeAct(a).grade, others)) return false;
    const SoulSight* w = witness.of(soul, (int)a, 0.05);
    if (!w) return false;
    look = PoliceLook();
    where = w->where;
    look.sure = w->sure;
    if (w->saw) { look.coat = w->looks.coat; look.car = w->looks.paint >= 0; look.paint = std::max(0, (int)w->looks.paint); look.plate = w->plate ? m_f.plate : 0; look.face = w->face; }
    return true;
}

bool SoulCity::take(Statement& s) { if (m_said.empty()) return false; s = m_said.back(); m_said.pop_back(); return true; }

// ---- to look at, and to keep --------------------------------------------------------------------------------------
std::string SoulCity::page(int soul) const {
    if (!m_ready || !souls.is(soul)) return "";
    std::string o = souls.about(soul);
    if (legs.errand(soul)) o += "one sees them go " + legs.says(soul) + "\n";
    for (const SoulBelief& b : know.of(soul)) o += "  knows " + know.line(soul, b) + "\n";
    if (const SoulFace* f = you.face(soul)) {
        const SoulYou::Regard r = you.regard(soul);
        char t[240];
        std::snprintf(t, sizeof t, "you: face %.2f, seen on %d days, good %+.2f, trust %.2f, thanks %.2f, grudge %.2f, fear %.2f%s%s\n", f->face, (int)f->met, r.good, r.trust, r.thanks, r.grudge, r.fear, f->why >= 0 ? "; last: he " : "", f->why >= 0 ? soulDeedInfo((SoulDeed)f->why).did : "");
        o += t;
    }
    if (const SoulSight* w = witness.of(soul, -1, 24.0)) o += std::string("saw something, ") + (w->state == SoulSight::Told ? "and has told the police" : w->state == SoulSight::Thinking ? "and cannot make up their mind" : w->state == SoulSight::Silent ? std::string("and says nothing: ") + soulSilentWhy(w->why) : std::string("just now")) + "\n";
    return o;
}

// The parts one after another, each with its length before it.
std::string SoulCity::save() const {
    if (!m_ready) return m_pending;
    std::string o = "soulcity 1 " + std::to_string(souls.now()) + "\n";
    for (const std::string& part : { souls.save(), know.save(), you.save() }) { o += std::to_string(part.size()) + "\n"; o += part; }
    return o;
}

bool SoulCity::load(const std::string& text) {
    if (text.compare(0, 11, "soulcity 1 ") != 0) return false;
    if (!m_ready) { m_pending = text; return true; }
    size_t at = text.find('\n');
    if (at == std::string::npos) return false;
    const double was = std::atof(text.c_str() + 11), shift = 24.0 * std::floor((souls.now() - was) / 24.0 + 0.5);
    ++at;
    bool good = true;
    for (int i = 0; i < 3; ++i) {
        const size_t e = text.find('\n', at);
        if (e == std::string::npos) return false;
        const size_t n = (size_t)std::strtoull(text.c_str() + at, nullptr, 10);
        if (n > text.size() - e - 1) return false;
        const std::string part = text.substr(e + 1, n);
        good = (i == 0 ? souls.load(part, shift) : i == 1 ? know.load(part, shift) : you.load(part, shift)) && good;
        at = e + 1 + n;
    }
    return good;
}

} // namespace pm
