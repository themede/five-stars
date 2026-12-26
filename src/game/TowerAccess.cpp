// See TowerAccess.h.
#include "TowerAccess.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pm {
namespace {
bool lodging(TowerKind k) { return k == TowerKind::GrandHotel || k == TowerKind::CheapHotel; }
bool home(TowerKind k) { return k == TowerKind::GrandFlats || k == TowerKind::PlainFlats; }
}

void TowerAccess::calm() {
    m_mood = TowerMood::Calm; m_heat = 0; m_since = 0; m_reach = 0; m_who = 0; m_question.clear();
}
void TowerAccess::pass(int tower, int storey, int day) {
    for (Key& k : m_passes) if (k.tower == tower && k.storey == storey) { k.until = day; return; }
    m_passes.push_back({ tower, storey, -1, day });
    if (m_passes.size() > 12) m_passes.erase(m_passes.begin());
}
bool TowerAccess::hasPass(int tower, int day) const {
    for (const Key& k : m_passes) if (k.tower == tower && k.until == day) return true;
    return false;
}
void TowerAccess::key(int tower, int storey, int door, int day, int nights) { m_keys.push_back({ tower, storey, door, day + nights }); }
void TowerAccess::unlock(int tower, int storey, int door) { m_forced.push_back({ tower, storey, door, 1 << 30 }); }
bool TowerAccess::hasKey(int tower, int storey, int door, int day) const {
    for (const Key& k : m_keys) if (k.tower == tower && k.storey == storey && k.door == door && day <= k.until) return true;
    return false;
}
bool TowerAccess::myRoom(int tower, int day, int& storey, std::string& number) const {
    for (const Key& k : m_keys) if (k.tower == tower && day <= k.until) { storey = k.storey; number = k.number; return true; }
    return false;
}

bool TowerAccess::mayBe(int tower, int storey, int, TowerZone zone, int day) const {
    if (zone == TowerZone::Public) return true;
    if (m_badge == tower && m_badgeDay == day && zone != TowerZone::Private) return true;
    const TowerKind kind = towers()[(size_t)tower].kind;
    bool guest = false;
    for (const Key& k : m_keys) guest = guest || (k.tower == tower && day <= k.until);
    if (zone == TowerZone::Visitors) {
        if (guest) return true;
        // Nobody asks who walks down the corridor of a house of offices: it is what corridors are for.
        if (kind == TowerKind::Offices || kind == TowerKind::Lofts) return true;
        for (const Key& k : m_passes) if (k.tower == tower && k.until == day && (k.storey == storey || k.storey < 0)) return true;
    }
    return false;
}

// The doors he may open stand unlocked as far as the storey knows.
void TowerAccess::open(TowerStore& store, int day) {
    if (m_wanted.tower >= 0) {
        store.want(m_wanted.tower, m_wanted.storey);
        if (TowerFloor* f = store.get(m_wanted.tower, m_wanted.storey)) {
            int best = -1;
            for (size_t i = 0; i < f->s->doors.size(); ++i) {
                const TowerDoor& d = f->s->doors[i];
                if (d.look != TowerDoorLook::Hotel || d.zone == TowerZone::Staff || d.zone == TowerZone::Shut) continue;
                bool lived = false, bed = false;
                for (const TowerSpot& s : f->s->spots) lived = lived || (s.room == d.room && (s.use == TowerUse::Bed || s.use == TowerUse::Home));
                for (const TowerDo& a : f->s->dos) bed = bed || (a.room == d.room && a.act == TowerAct::Bed);
                if (!lived && (best < 0 || bed)) { best = (int)i; if (bed) break; }
            }
            if (best >= 0) {
                Key k = m_wanted;
                k.door = best;
                std::snprintf(k.number, sizeof k.number, "%s", f->s->doors[(size_t)best].label);
                m_keys.push_back(k);
            }
            m_wanted = Key();
        }
    }
    for (const auto& f : store.all()) for (const std::vector<Key>* all : { &m_keys, &m_forced })
        for (const Key& k : *all) if (k.tower == f->tower && k.storey == f->number && k.door >= 0 && k.door < (int)f->s->doors.size() && day <= k.until) f->s->doors[(size_t)k.door].locked = false;
}

// Whoever sees him best: a guard counts for three, and looks further.
TowerOne* TowerAccess::witness(const TowerAccessFeed& f, const TowerFloor& s, TowerFolk& folk, float& weight) const {
    TowerOne* best = nullptr;
    weight = 0;
    for (const TowerOne& o : folk.all()) {
        if (o.tower != f.tower || o.storey != f.storey || o.car >= 0 || o.gone || o.leaving || o.kind == TowerUse::Bed || o.kind == TowerUse::Wait || o.kind == TowerUse::Lunch) continue;
        const bool guard = std::strstr(o.what, "guard") || o.kind == TowerUse::Post;
        const Vec3 d = f.player - o.pos;
        const float away = lengthXZ(d), reach = (guard ? 15.0f : 8.5f) * (f.dark ? .35f : 1.0f);
        if (away > reach) continue;
        const float ahead = away > .1f ? (d.x * std::sin(o.yaw) + d.z * std::cos(o.yaw)) / away : 1;
        if (away > 2.5f && ahead < .2f) continue;                // behind his back
        if (!s.nav.sees(o.pos, f.player) && away > 1.6f) {
            const int a = s.s->roomAt(o.pos + Vec3(0, .5f, 0));
            if (a < 0 || a != f.room) continue;                  // over a desk, but not through a wall
        }
        const float w = (guard ? 3.0f : 1.0f) * (1.2f - away / reach);
        if (w > weight) { weight = w; best = folk.find(o.id); }
    }
    return best;
}

TowerAccessGive TowerAccess::update(const TowerAccessFeed& f, TowerStore& store, TowerFolk& folk) {
    TowerAccessGive give;
    open(store, f.day);
    TowerOne* guard = m_guard ? folk.find(m_guard) : nullptr;
    if (f.tower != m_at) {
        // Out in the street it is over, unless a guard was close behind.
        if (m_at >= 0 && m_mood == TowerMood::Escort && f.tower < 0) { give.note = "The guard watches you go."; }
        if (guard) folk.hold(*guard, false);
        m_guard = 0;
        calm();
        m_at = f.tower;
        m_lies = 0;
        return give;
    }
    if (f.tower < 0 || !f.afoot) return give;
    const TowerFloor* s = store.get(f.tower, f.storey);
    if (!s || f.car >= 0) return give;                          // in a lift everybody looks at the numbers
    const TowerZone zone = f.room >= 0 ? s->s->places[(size_t)f.room].zone : TowerZone::Public;
    bool may = f.alarm || (mayBe(f.tower, f.storey, f.room, zone, f.day) && !banned(f.tower, f.day));
    if (!may && f.room >= 0) for (size_t i = 0; i < s->s->doors.size(); ++i) if (s->s->doors[i].room == f.room && hasKey(f.tower, f.storey, (int)i, f.day)) may = true;
    m_grace = std::max(0.0f, m_grace - f.dt);
    float weight = 0;
    TowerOne* eye = witness(f, *s, folk, weight);
    m_since += f.dt;

    if (m_mood == TowerMood::Escort || (m_mood == TowerMood::Called && guard)) {
        if (!guard) { calm(); return give; }
        if (guard->storey != f.storey) {
            // He takes the stairs: there after him in a while.
            if (m_since > 9) { guard->gone = true; m_guard = 0; if (TowerOne* g = folk.summon(store, f.tower, f.storey, "guard", nullptr, TowerUse::Post)) { m_guard = g->id; g->member = towerDress("guard", g->id); g->hurry = true; m_since = 0; } }
            if ((m_reach += f.dt) > 45) { give.police = true; give.note = "The guard has telephoned the police."; m_banned = f.tower; m_banDay = f.day; guard->gone = true; m_guard = 0; calm(); }
            return give;
        }
        const float away = lengthXZ(guard->pos - f.player);
        if ((m_repath -= f.dt) <= 0 && away > 1.3f) { m_repath = .7f; Vec3 to; if (s->nav.nearest(f.player, 2.5f, to)) folk.send(*guard, to, away > 5 ? 2.6f : 1.6f); }
        if (away < 1.7f) {
            guard->yaw = std::atan2(f.player.x - guard->pos.x, f.player.z - guard->pos.z);
            guard->doing = TowerDoing::Sent; guard->speed = 0;
            if (m_mood == TowerMood::Called) {
                m_mood = TowerMood::Escort; m_since = 0;
                m_question = "You are coming with me.";
                folk.say(*guard, banned(f.tower, f.day) ? "You again. Out." : m_question, 3);
            } else if (m_since > 2.6f) {
                give.out = true;
                give.note = std::string("Shown out of ") + towers()[(size_t)f.tower].name + ".";
                m_banned = f.tower; m_banDay = f.day;
                folk.hold(*guard, false);
                m_guard = 0;
                calm();
            }
            return give;
        }
        if (m_mood == TowerMood::Escort && away > 3.5f) { m_mood = TowerMood::Called; folk.say(*guard, "Stop there!", 2); }
        if ((m_reach += f.dt) > 45) { give.police = true; give.note = "The guard has telephoned the police."; m_banned = f.tower; m_banDay = f.day; folk.hold(*guard, false); m_guard = 0; calm(); }
        return give;
    }

    // Slower where only a pass is missing; at once where a stranger has no business at all.
    static const float mind[] = { 0, .07f, .13f, .20f, .22f };
    if (!may && eye && m_grace <= 0) m_heat += f.dt * weight * mind[(int)zone == 0 ? (banned(f.tower, f.day) ? 3 : 0) : (int)zone] * (f.speed > 3 ? 1.6f : 1.0f);
    else m_heat = std::max(0.0f, m_heat - f.dt * (may ? .20f : .05f));
    TowerOne* who = m_who ? folk.find(m_who) : nullptr;
    switch (m_mood) {
    case TowerMood::Calm:
        if (m_heat > .22f && eye) { m_mood = TowerMood::Watched; m_who = eye->id; m_since = 0; }
        break;
    case TowerMood::Watched:
        if (m_heat < .05f || !who) { calm(); break; }
        if (eye == who && who->car < 0 && who->doing == TowerDoing::There && !folkSits(s->s->spots[(size_t)std::max(0, who->spot)].act)) who->yaw = std::atan2(f.player.x - who->pos.x, f.player.z - who->pos.z);
        if (m_heat > .5f && eye) {
            m_who = eye->id;
            m_mood = TowerMood::Asked; m_since = 0;
            static const char* const ask[] = { "Can I help you?", "Are you looking for somebody?", "Do you have an appointment?", "This floor is private.", "Who let you up?" };
            static const char* const homes[] = { "Do you live here?", "Who are you visiting?", "That is somebody's home, you know.", "I have not seen you before." };
            const TowerKind kind = towers()[(size_t)f.tower].kind;
            const uint32_t pick = eye->seed >> 3;
            m_question = zone == TowerZone::Shut ? "Nobody is allowed in here." : home(kind) ? homes[pick % 4] : lodging(kind) ? (pick & 1 ? "Are you staying with us?" : "May I see your key?") : ask[pick % 5];
            folk.say(*eye, m_question, 4);
        }
        break;
    case TowerMood::Asked:
        if (may && m_since > 1.5f) { calm(); break; }
        if (m_heat < .15f) { calm(); break; }
        if (m_heat > .95f || m_since > 11) {
            m_mood = TowerMood::Called; m_since = 0; m_reach = 0;
            if (who) folk.say(*who, "I am calling the guard.", 3);
            // One who is on the storey already, else one comes up.
            TowerOne* g = nullptr;
            for (const TowerOne& o : folk.all()) if (o.tower == f.tower && o.storey == f.storey && o.car < 0 && !o.kept && std::strstr(o.what, "guard")) g = folk.find(o.id);
            if (g) folk.hold(*g, true);
            else if ((g = folk.summon(store, f.tower, f.storey, "guard", nullptr, TowerUse::Post)) != nullptr) g->member = towerDress("guard", g->id);
            if (g) { m_guard = g->id; g->hurry = true; }
        }
        break;
    default: calm(); break;
    }
    return give;
}

std::vector<std::pair<int, std::string>> TowerAccess::answers(const TowerAccessFeed& f, int cash) const {
    std::vector<std::pair<int, std::string>> a;
    if (m_guard == 0) {
        if (hasPass(f.tower, f.day) || (m_badge == f.tower && m_badgeDay == f.day)) a.push_back({ 0, "Show the pass" });
        const std::vector<TowerStoreyPlan>& all = towerPlans(f.tower);
        const std::string firm = f.storey >= 0 && f.storey < (int)all.size() && all[(size_t)f.storey].tenant[0] ? all[(size_t)f.storey].tenant : "somebody";
        a.push_back({ 1, "\"I have an appointment. " + firm + ".\"" });
        a.push_back({ 2, "\"I am lost. Which way is out?\"" });
        a.push_back({ 3, "\"None of your business.\"" });
    } else {
        if (cash >= 50) a.push_back({ 4, "Fifty dollars, folded small" });
        a.push_back({ 2, "\"All right, I am going.\"" });
    }
    return a;
}

int TowerAccess::answer(int which, int cash, const TowerAccessFeed& f, TowerFolk& folk) {
    TowerOne* who = folk.find(m_guard ? m_guard : m_who);
    const uint32_t dice = (who ? who->seed : 1u) * 2654435761u + (uint32_t)(m_lies * 7919 + f.storey * 31);
    const auto end = [&](const char* text, float grace) { if (who) folk.say(*who, text, 3); calm(); m_grace = grace; };
    switch (which) {
    case 0: {
        bool here = m_badge == f.tower && m_badgeDay == f.day;
        for (const Key& k : m_passes) here = here || (k.tower == f.tower && k.storey == f.storey && k.until == f.day);
        if (here) { end("Thank you. Go ahead.", 90); break; }
        if (who) folk.say(*who, "That is for another floor. Back to the lift, please.", 3.5f);
        m_mood = TowerMood::Watched; m_heat = .30f; m_grace = 14;
        break;
    }
    case 1:
        // The same story is believed once a storey, and by a guard hardly at all.
        if (m_lieStorey != f.storey) { m_lieStorey = f.storey; m_lies = 0; }
        if (m_lies++ == 0 && (dice >> 27) < (who && std::strstr(who->what, "guard") ? 9u : 22u)) end("Oh. They are running late. Take a seat.", 60);
        else { if (who) folk.say(*who, "I have nobody down for that.", 3); m_heat = std::min(.94f, m_heat + .22f); }
        break;
    case 2:
        if (m_guard && who) { end("Straight down, and out of the front.", 30); folk.hold(*who, false); m_guard = 0; }
        else end("The lifts are behind you.", 22);               // time enough to go, not to look round
        break;
    case 3:
        if (who) folk.say(*who, "Is that so.", 2.5f);
        m_heat = 1.0f;
        break;
    case 4:
        if (cash < 50 || !who) break;
        if (dice >> 30) { end("I have not seen anybody.", 240); folk.hold(*who, false); m_guard = 0; return 50; }
        folk.say(*who, "Put that away.", 3);
        break;
    default: break;
    }
    return 0;
}

} // namespace pm
