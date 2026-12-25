// =============================================================================
//  PsycheFolk.h - between Psyche and those who show its people.
//
//      psychePeople(folk, salt, &chat, list)     Folk's people as Psyche wants them; appends
//      psycheOrders(psyche, &chat, orders)       one list of orders for ChatterBody or Minds
//      psycheSpeech(psyche, speech)              appends to ChatterScreen::also
//
//  Who has the last word. Chatter keeps somebody who is speaking with the player, who has
//  the hands up before his gun, or who is on the line to the police. Otherwise Psyche's
//  opinion goes before Chatter's, because it knows who they are; and where Psyche has none,
//  Chatter's order stands. Nobody ever gets two.
// =============================================================================
#pragma once
#include <algorithm>
#include <cstring>
#include "Chatter.h"
#include "ChatterBody.h"
#include "Psyche.h"
#include "Townsfolk.h"

namespace pm {

inline int psycheRank(ChatDo d) {
    switch (d) { case ChatDo::HandsUp: return 7; case ChatDo::Duck: return 6; case ChatDo::Flee: return 5; case ChatDo::HelpUp: case ChatDo::Call: return 4; case ChatDo::Gather: case ChatDo::Film: return 3; case ChatDo::None: return 0; case ChatDo::Look: case ChatDo::Hurry: return 1; default: return 2; }
}
inline bool chatterKeeps(const Chatter& chat, uint32_t key) {
    if (chat.speaking() && chat.speakingTo() == key) return true;
    const Chatter::Mind* m = chat.mind(key);
    return m && (m->reporting || m->order.what == ChatDo::HandsUp || (m->order.what == ChatDo::Call && !m->calls));
}

// Ages as the cast has them: "the banker, 46". Children who have no number are told by their words.
inline int psycheAge(const char* name, uint32_t seed, bool child) {
    if (name) {
        struct Said { const char* in; int age; };
        static const Said kSaid[] = { { "small one", 4 }, { "dungarees", 5 }, { "of six", 6 }, { "of seven", 7 }, { "too long", 8 }, { "stout boy", 9 }, { "schoolgirl", 10 }, { "schoolboy", 11 }, { "of twelve", 12 }, { "of thirteen", 13 }, { "sixteen", 16 }, { "violin lesson", 17 },
            { "grandfather", 78 }, { "grandmother", 73 }, { "cane", 83 }, { "church", 68 }, { "professor", 58 }, { "deacon", 64 }, { "bird watcher", 66 }, { "partner", 63 }, { "groceries", 65 }, { "broom", 61 }, { "boubou", 60 }, { "counter", 59 }, { "librarian", 57 }, { "regular", 57 },
            { "doorman", 56 }, { "mop", 55 }, { "director", 54 }, { "student", 20 }, { "dancer", 22 }, { "twins", 22 }, { "headphones", 21 }, { "in a cap", 23 }, { "junior", 25 }, { "courier", 26 }, { "tourist", 50 }, { "night shift", 52 }, { "banker", 46 }, { "mother", 36 }, { "father", 39 } };
        for (const Said& s : kSaid) if (std::strstr(name, s.in)) return s.age;
    }
    return child ? 6 + (int)(6.0f * psyUnit(seed, 71)) : 22 + (int)(36.0f * psyUnit(seed, 71));
}

inline void psychePeople(const Folk& folk, uint32_t salt, const Chatter* chat, std::vector<PsyPerson>& out) {
    for (const auto& one : folk.people()) {
        const Folk::Person& p = *one;
        if (p.rides || transformPoint(p.place, Vec3()).y < -500.0f) continue;                  // in at a door
        PsyPerson o;
        o.key = p.key | salt; o.life = p.life;
        o.face = p.who.seed ^ ((uint32_t)p.look * 97u);
        if (folk.town && p.town >= 0) { const Townsfolk::Member& m = folk.town->memberOf(p.town); o.cast = m.name; o.child = m.who.fig.child; }
        o.age = psycheAge(o.cast, p.who.seed, o.child);
        o.woman = p.look & 1; o.pos = p.pos; o.yaw = p.yaw; o.high = 1.79f * p.who.scale;
        o.walks = p.walks; o.sits = folkSits(p.act); o.speed = p.walks ? p.speed : 0.0f;
        o.calls = p.walks ? p.carry == FolkCarry::Phone : p.act == FolkAct::Call;
        o.umbrella = p.carry == FolkCarry::Umbrella;
        o.works = p.act == FolkAct::Sweep || p.act == FolkAct::Counter || p.act == FolkAct::Till || p.act == FolkAct::Tray || p.act == FolkAct::Wipe;
        if (p.act == FolkAct::Talk || p.act == FolkAct::SitTalk) o.pair = p.who.pair;
        if (chat) {
            // The rest of what Chatter wants of them does not stop anybody: Psyche goes before it anyway.
            if (chatterKeeps(*chat, o.key)) if (const Chatter::Mind* m = chat->mind(o.key)) o.busy = (uint8_t)psycheRank(m->order.what);
            for (const ChatSpeech& s : chat->speech()) o.speaks = o.speaks || (s.key == o.key && s.age < s.lasts);
        }
        out.push_back(o);
    }
}

inline void psycheOrders(const Psyche& psyche, const Chatter* chat, std::vector<ChatOrder>& out) {
    out.clear();
    if (chat) for (const ChatOrder& o : chat->orders()) {
        const PsyBid* b = psyche.bid(o.key);
        if (!b || b->life != o.life || b->what == PsyDo::None || chatterKeeps(*chat, o.key)) out.push_back(o);
    }
    for (const PsyBid& b : psyche.bids()) {
        if (b.what == PsyDo::None || (chat && chatterKeeps(*chat, b.key))) continue;
        ChatOrder o;
        o.key = b.key; o.life = b.life; o.what = (ChatDo)(int)b.what; o.target = b.target; o.seconds = b.seconds; o.pace = b.pace; o.room = b.room; o.since = b.since; o.number = b.number;
        out.push_back(o);
    }
}

inline void psycheSpeech(const Psyche& psyche, std::vector<ChatSpeech>& out) {
    for (const PsySpeech& s : psyche.speech()) {
        ChatSpeech o;
        o.key = s.key; o.life = s.life; o.text = s.text; o.tone = (ChatTone)(int)s.tone; o.head = s.head; o.age = s.age; o.lasts = s.lasts; o.carry = s.carry; o.away = s.away; o.line = -1;
        out.push_back(o);
    }
}

} // namespace pm
