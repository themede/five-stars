// See TowerTalk.h.
#include "TowerTalk.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pm {
namespace {
struct Pair { const char *a, *b; };
// By the kind of house. The first group is for any of them.
constexpr Pair kAny[] = {
    { "Is it still raining?", "It was not raining when I came in." }, { "You look tired.", "This is my rested face." },
    { "The left lift is slower.", "They are all slower in the morning." }, { "Did you see the pigeon on nineteen?", "It has its own chair now." },
    { "Lunch?", "It is ten o'clock.  ... Yes." }, { "Somebody has taken my mug again.", "The one with the boat? No idea." },
    { "I had the strangest dream about this corridor.", "Was it longer?" }, { "How is your mother?", "Loud. Thank you for asking." },
};
constexpr Pair kOffice[] = {
    { "Has the Whitlow file come back?", "It never left. It is under your elbow." }, { "He wants it by five.", "He wanted it by five yesterday." },
    { "Who writes these memos?", "Nobody. They come up through the pipes." }, { "I have been here eleven years.", "I thought you were new." },
    { "They are moving us to six.", "They said that when we were on six." }, { "Can you read this?", "It says 'illegible'. Quite clearly." },
};
constexpr Pair kMoney[] = {
    { "Buy!", "Buy what?" }, { "I am down four thousand.", "Today, or as a person?" }, { "What does the tape say?", "It says what it said, only later." },
    { "Tell me it will go up again.", "It will go up again. That is five dollars." }, { "Who sold wool?", "Everybody who has met a sheep." },
};
constexpr Pair kPaper[] = {
    { "Have you a verb for this?", "How many letters?" }, { "Who was the source?", "A man who heard it from a source." },
    { "We go in ten minutes.", "Then I have nine to think." }, { "Is it true?", "It is printed." }, { "The mayor has telephoned.", "Did he deny it, or not yet?" },
};
constexpr Pair kLaw[] = {
    { "Is that legal?", "It is billable." }, { "They have offered to settle.", "How insulting. How much?" }, { "Where is box forty?", "Behind box four hundred." },
    { "He will never say that in court.", "He has said it to a barber." }, { "It is only a comma.", "It is a nine-thousand-dollar comma." },
};
constexpr Pair kStudio[] = {
    { "Quiet on the floor!", "It is only the floor." }, { "Is my nose shining?", "Like a lighthouse." }, { "What is my line?", "\"No.\"  ... No, that is the line." },
    { "Are we live?", "Ask me after." }, { "Who moved the kitchen?", "It was never a kitchen." },
};
constexpr Pair kWard[] = {
    { "How is number four?", "Asking for cake. So, better." }, { "Have you slept?", "I sat down on Tuesday." }, { "Whose teeth are these?", "Put them with the others." },
    { "The doctor said two.", "The doctor writes sevens like that." }, { "Is he allowed visitors?", "He is allowed one at a time and no goats." },
};
constexpr Pair kHotel[] = {
    { "Nine wants the bath hotter.", "Nine wants a different bath." }, { "They have left the cat.", "They came without a cat." }, { "Who is in the good suite?", "Nobody. He is very particular about it." },
    { "I counted twelve towels.", "Then somebody has thirteen." }, { "Smile, he is looking.", "I am smiling. It does this." },
};
constexpr Pair kHome[] = {
    { "The heating again.", "Hit it. Not there." }, { "They play the trumpet above us.", "I thought that was the pipes." }, { "Have you met the new ones?", "I have met their boxes." },
    { "It was your turn for the stairs.", "It was my turn last century." },
};
constexpr Pair kSite[] = {
    { "Is this plumb?", "It was before you leaned on it." }, { "Up a bit!", "Which bit?" }, { "Do not look down.", "I dropped my lunch. I have to." }, { "Who drew this?", "Somebody indoors." },
    { "Wind is getting up.", "So are my wages." },
};
constexpr Pair kLoft[] = {
    { "Is this blue or black?", "Hold it by the window.  ... Brown." }, { "Forty sleeves, all left.", "Then find forty men." }, { "He pays by the piece.", "Then sew larger pieces." }, { "My needle is broken.", "Your needle is in your collar." },
};
constexpr Pair kFire[] = {
    { "Is it a drill?", "Smell that. No." }, { "Take the stairs! Not the lift!", "I am taking them, I am taking them!" }, { "Did you bring my coat?", "I brought the plant." },
};
constexpr Pair kDark[] = {
    { "Who did that?", "I only plugged in the kettle." }, { "Stay where you are.", "Where am I?" }, { "Has it gone outside too?", "No. Only us. It would be only us." },
};
template <size_t N> const Pair& of(const Pair (&a)[N], int i) { return a[(size_t)i % N]; }

const Pair& pairFor(TowerKind k, int dice) {
    if (dice % 5 == 0) return of(kAny, dice / 5);
    dice /= 5;
    switch (k) {
    case TowerKind::Trading: return of(kMoney, dice);
    case TowerKind::Newspaper: return of(kPaper, dice);
    case TowerKind::LawFirm: return of(kLaw, dice);
    case TowerKind::Studio: return of(kStudio, dice);
    case TowerKind::Hospital: return of(kWard, dice);
    case TowerKind::GrandHotel: case TowerKind::CheapHotel: return of(kHotel, dice);
    case TowerKind::GrandFlats: case TowerKind::PlainFlats: return of(kHome, dice);
    case TowerKind::Site: return of(kSite, dice);
    case TowerKind::Lofts: return of(kLoft, dice);
    default: return of(kOffice, dice);
    }
}
bool asleep(const TowerOne& o) { return o.kind == TowerUse::Bed; }
}

void TowerTalk::update(const TowerTalkFeed& f, TowerStore& store, TowerFolk& folk) {
    for (Reply& r : m_replies) if ((r.in -= f.dt) <= 0) if (TowerOne* o = folk.find(r.who)) folk.say(*o, r.text, 3.2f);
    m_replies.erase(std::remove_if(m_replies.begin(), m_replies.end(), [](const Reply& r) { return r.in <= 0; }), m_replies.end());
    m_near = 0;
    if (f.tower < 0) { m_spoken.clear(); return; }
    // ---- who stands before the player ----
    float best = 1e9f;
    for (const TowerOne& o : folk.all()) {
        if (o.tower != f.tower || (o.car >= 0 ? o.car != f.car : o.storey != f.storey) || asleep(o) || o.gone) continue;
        const Vec3 d = o.pos - f.player;
        const float away = lengthXZ(d);
        if (away > 1.9f || std::fabs(d.y) > 1.5f) continue;
        if (away > .5f && (d.x * std::sin(f.yaw) + d.z * std::cos(f.yaw)) < .6f * away) continue;
        if (away < best) { best = away; m_near = o.id; std::snprintf(m_what, sizeof m_what, "%s", o.what); }
    }
    // ---- two who are near one another, somewhere he can hear it ----
    if ((m_next -= f.dt) > 0 || !m_replies.empty()) return;
    m_next = 5.0f + (float)n(700) * .01f;
    std::vector<const TowerOne*> about;
    for (const TowerOne& o : folk.all()) if (o.tower == f.tower && o.storey == f.storey && o.car < 0 && !asleep(o) && !o.kept && o.sayLeft <= 0 && lengthXZ(o.pos - f.player) < 11 && (o.doing == TowerDoing::There || f.alarm)) about.push_back(&o);
    if (about.size() < 2) return;
    const TowerFloor* s = store.get(f.tower, f.storey);
    if (!s) return;
    const size_t from = (size_t)n((int)about.size());
    for (size_t k = 0; k < about.size(); ++k) {
        const TowerOne& a = *about[(from + k) % about.size()];
        const int room = s->s->roomAt(a.pos + Vec3(0, .5f, 0));
        for (const TowerOne* b : about) {
            if (b == &a || lengthXZ(b->pos - a.pos) > 3.2f || s->s->roomAt(b->pos + Vec3(0, .5f, 0)) != room) continue;
            int dice = n(1000);
            if (dice == m_last) dice += 7;
            m_last = dice;
            const Pair& p = f.alarm ? of(kFire, dice) : f.dark ? of(kDark, dice) : pairFor(towers()[(size_t)f.tower].kind, dice);
            if (TowerOne* o = folk.find(a.id)) folk.say(*o, p.a, 2.8f);
            m_replies.push_back({ b->id, 2.4f, p.b });
            return;
        }
    }
}

void TowerTalk::speak(const TowerTalkFeed& f, TowerStore& store, TowerFolk& folk, const TowerAccess& access, const int* safe) {
    TowerOne* o = folk.find(m_near);
    const TowerFloor* s = store.get(f.tower, f.storey);
    if (!o || !s) return;
    if (o->doing == TowerDoing::There && (o->spot < 0 || !folkSits(s->s->spots[(size_t)o->spot].act))) o->yaw = std::atan2(f.player.x - o->pos.x, f.player.z - o->pos.z);
    auto met = std::find_if(m_spoken.begin(), m_spoken.end(), [&](const auto& p) { return p.first == o->id; });
    if (met == m_spoken.end()) { m_spoken.push_back({ o->id, 0 }); met = m_spoken.end() - 1; }
    const int times = met->second++;
    const std::vector<TowerStoreyPlan>& plans = towerPlans(f.tower);
    const TowerKind kind = towers()[(size_t)f.tower].kind;
    char line[160];
    const auto say = [&](const char* t) { folk.say(*o, t, 4.0f); };
    if (f.alarm) { say("The stairs! Behind the lifts, both sides!"); return; }
    if (f.dark) { say("The switchboard is in the plant room, if you are the man for it."); return; }
    if (times > 4) { say("I really must get on."); return; }
    const bool guard = std::strstr(o->what, "guard") != nullptr;
    const uint32_t dice = o->seed / 7u + (uint32_t)times * 5u;
    // Those who sit upstairs know a figure of the safe: he hums it while he turns the dial.
    if (safe && !guard && times == 2) {
        static const char* const place[] = { "first", "middle", "last" };
        const int which = (int)(o->seed % 3u);
        std::snprintf(line, sizeof line, "He says it aloud when he opens the safe. The %s one is %d. I did not tell you.", place[which], safe[which]);
        say(line);
        return;
    }
    switch (dice % 5u) {
    case 0: {                                                    // a room on this storey, and which way it is
        std::vector<int> rooms;
        for (size_t i = 0; i < s->s->places.size(); ++i) {
            const TowerRoom& r = s->s->places[i];
            if (r.name[0] && r.zone != TowerZone::Private && lengthXZ((r.lo + r.hi) * .5f - o->pos) > 6 && !std::strstr(r.name, "orridor") && !std::strstr(r.name, "tair")) rooms.push_back((int)i);
        }
        if (rooms.empty()) break;
        const TowerRoom& r = s->s->places[(size_t)rooms[(size_t)(o->seed % (uint32_t)rooms.size())]];
        const Vec3 d = (r.lo + r.hi) * .5f - o->pos;
        const float ahead = d.x * std::sin(o->yaw) + d.z * std::cos(o->yaw), right = d.x * std::cos(o->yaw) - d.z * std::sin(o->yaw);
        const char* way = std::fabs(ahead) > std::fabs(right) ? (ahead > 0 ? "straight behind you" : "back there, behind me") : right > 0 ? "over there, on my right" : "over there, on my left";
        std::snprintf(line, sizeof line, "%s? %d steps, %s.", r.name, (int)(lengthXZ(d) / .75f), way);
        say(line);
        return;
    }
    case 1: {                                                    // somebody on another storey
        const int up = 1 + (int)(o->seed % (uint32_t)std::max(1, (int)plans.size() - 2));
        if (up == f.storey || up >= (int)plans.size()) break;
        const TowerStoreyPlan& p = plans[(size_t)up];
        std::snprintf(line, sizeof line, p.tenant[0] ? "%s? That is the %s." : "%sYou want the %s, perhaps.", p.tenant[0] ? p.tenant : "", p.name);
        say(line);
        return;
    }
    case 2:                                                      // when nobody watches
        say(guard ? (f.hour > 20 || f.hour < 6 ? "I walk round on the hour. In between I have a chair." : "Quiet day. I like a quiet day.") : f.hour < 18 ? "After seven there is only the cleaner and the man with the torch." : "You are late. So am I.");
        return;
    case 3:
        if (access.hasPass(f.tower, f.day)) { say("Ah, a visitor. They will be with you when they are with you."); return; }
        say(kind == TowerKind::Site ? "Where is your hat?" : "The desk downstairs writes passes, if they like your face.");
        return;
    default: break;
    }
    const Pair& p = pairFor(kind, (int)(dice % 997u));
    say(dice & 1 ? p.a : p.b);
}

} // namespace pm
