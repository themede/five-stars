// ChatterTalk.cpp - who may speak now, and what comes of it: remarks, talks of two,
// telephone calls, cries, news, and answers to the player. See Chatter.h.
#include "Chatter.h"
#include "ChatterWay.h"
#include "../world/NewYork.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {

// "ten to four", as people say it: to the nearest five minutes.
std::string spoken(float hour) {
    static const char* const kHour[] = { "twelve", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven" };
    static const char* const kPart[] = { "", "five", "ten", "a quarter", "twenty", "twenty-five", "half", "twenty-five", "twenty", "a quarter",
        "ten", "five" };
    const int five = (int)std::floor(hour * 12.0f + 0.5f), part = five % 12;
    int h = five / 12;
    if (part > 6) ++h;
    const std::string name = kHour[h % 12];
    if (part == 0) return h % 24 == 0 ? "midnight" : h % 24 == 12 ? "noon" : name + " o'clock";
    return std::string(kPart[part]) + (part <= 6 ? " past " : " to ") + name;
}
// As long as it takes to read it, and a moment to look up.
float reading(const std::string& t) { return std::min(std::max(1.3f + 0.058f * (float)t.size(), 1.9f), 7.5f); }
} // namespace

ChatMoment Chatter::moment(const Mind& m) const {
    ChatMoment o;
    o.who = chatwho::bit(m.type);
    o.hour = m_f.hour; o.seconds = m_f.seconds;
    o.at = chatQuarter(m.pos.x, m.pos.z);
    using namespace chatsky;
    const bool wet = m_f.rain > 0.12f, white = m_f.snow > 0.12f, day = m_f.hour > 6.5f && m_f.hour < 19.5f;
    if (wet) o.sky |= rain;
    if (white) o.sky |= snow;
    if (m_f.degrees < 4.0f) o.sky |= cold;
    if (m_f.degrees > 27.0f && !wet) o.sky |= hot;
    if (m_f.wind > 9.0f) o.sky |= wind;
    if (!wet && !white && day) o.sky |= m_f.degrees > 12.0f ? (uint8_t)(fair | dry) : dry;
    return o;
}

std::string Chatter::fill(const char* text, const Mind& m) const {
    std::string s = text;
    for (size_t at; (at = s.find("{here}")) != std::string::npos;) s.replace(at, 6, NewYork::placeName(m.pos));
    for (size_t at; (at = s.find("{time}")) != std::string::npos;) s.replace(at, 6, spoken(m_f.hour));
    if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = (char)(s[0] - 'a' + 'A');
    return s;
}

int Chatter::voices() const {
    int n = 0;
    for (const ChatSpeech& s : m_speech) n += s.tone != ChatTone::Answer;
    return n;
}

void Chatter::speak(Mind& m, const std::string& text, ChatTone tone, float carry, int line) {
    // Nobody says two things at once.
    m_speech.erase(std::remove_if(m_speech.begin(), m_speech.end(), [&](const ChatSpeech& s) { return s.key == m.key; }), m_speech.end());
    if (tone != ChatTone::Answer && voices() >= kMostSpeech) {
        // A cry is heard over small talk, small talk is not heard over anything.
        auto i = tone != ChatTone::Loud ? m_speech.end() : std::find_if(m_speech.begin(), m_speech.end(), [](const ChatSpeech& s) {
            return s.tone != ChatTone::Loud && s.tone != ChatTone::Answer; });
        if (i == m_speech.end()) return;
        m_speech.erase(i);
    }
    ChatSpeech s;
    s.key = m.key; s.life = m.life; s.text = text; s.tone = tone; s.carry = carry; s.line = line;
    s.lasts = reading(text); s.away = m.away;
    s.head = m.pos + Vec3(0, m.high + 0.16f, 0);
    m_speech.push_back(s);
    m.spoke = m_f.seconds;
    ++counts.lines;
}

bool Chatter::say(Mind& m, ChatOn on, ChatTone tone, float gap, float carry) {
    if (!talkative || !audible(m, carry) || m.key == m_partner) return false;
    if (m_f.quiet && tone != ChatTone::Loud && tone != ChatTone::Phone) return false;
    if (m_f.seconds - m_spokenAt[(int)on] < gap) return false;
    const bool loud = tone == ChatTone::Loud || tone == ChatTone::Phone;
    // Whoever is pushed breaks off what they were muttering.
    const bool touched = on == ChatOn::Bump || on == ChatOn::BumpAgain || on == ChatOn::Block;
    if (m_f.seconds - m.spoke < (touched ? 0.8 : loud ? 2.2 : 6.0)) return false;
    if (voices() >= kMostSpeech && !(tone == ChatTone::Loud && std::any_of(m_speech.begin(), m_speech.end(), [](const ChatSpeech& s) {
        return s.tone != ChatTone::Loud && s.tone != ChatTone::Answer; }))) return false;
    const int i = m_words.pick(on, moment(m), roll());
    if (i < 0) { ++counts.silent; return false; }
    hush(m.key);
    m_spokenAt[(int)on] = m_f.seconds;
    if (loud) m_lastLoud = m_f.seconds;
    speak(m, fill(m_words.lines()[(size_t)i].text, m), tone, carry, i);
    return true;
}

// Whoever is startled stops talking, and the other one has nobody to talk to.
void Chatter::hush(uint32_t key) {
    m_talks.erase(std::remove_if(m_talks.begin(), m_talks.end(), [&](const Talk& t) { return t.who[0] == key || t.who[1] == key; }), m_talks.end());
}

// ==================================== news ====================================
void Chatter::tellNews() {
    if (!m_f.facts || m_f.seconds < m_newsAt) return;
    m_newsAt = m_f.seconds + 2.0;
    const bool first = m_heard.empty();
    for (const std::string& name : m_words.facts()) {
        const auto i = m_f.facts->find(name);
        const int now = i == m_f.facts->end() ? 0 : i->second;
        const auto w = m_heard.find(name);
        const int was = w == m_heard.end() ? 0 : w->second;
        // What was so when the game was loaded is known, and no longer news.
        if (first || now != was) m_words.news(name, now > 0, !first && now > was, m_f.seconds);
        m_heard[name] = now;
    }
}

// ==================================== small talk ====================================
bool Chatter::begin(const Mind& a, const Mind* b) {
    // Which of them begins is a matter of who can say it.
    const uint32_t x = chatwho::bit(a.type), y = b ? chatwho::bit(b->type) : 0u;
    bool turned = false;
    int s = m_words.pickScript(b == nullptr, x, y, moment(a), roll());
    if (s < 0 && b) { s = m_words.pickScript(false, y, x, moment(*b), roll()); turned = true; }
    if (s < 0) { ++counts.silent; return false; }
    Talk t;
    t.script = s; t.phone = b == nullptr;
    const Mind& first = turned ? *b : a;
    const Mind* second = turned ? &a : b;
    t.who[0] = first.key; t.life[0] = first.life;
    if (second) { t.who[1] = second->key; t.life[1] = second->life; }
    t.next = m_f.seconds;
    m_talks.push_back(t);
    ++counts.talks;
    return true;
}

void Chatter::goOn() {
    for (size_t i = 0; i < m_talks.size();) {
        Talk& t = m_talks[i];
        const std::vector<const char*>& l = m_words.scripts()[(size_t)t.script].s->lines;
        bool over = false;
        for (int k = 0; k < (t.phone ? 1 : 2); ++k) {
            const Mind* m = find(t.who[k]);
            over |= !m || !m->there || m->life != t.life[k] || m->away > 19.0f || m->fear > 0.3f || m->key == m_partner;
        }
        if (over || t.step >= (int)l.size()) { if (over || m_f.seconds >= t.next) { m_talks.erase(m_talks.begin() + (long long)i); continue; } ++i;
            continue; }
        if (m_f.seconds >= t.next) {
            Mind& m = *find(t.who[t.phone ? 0 : t.step & 1]);
            const bool room = voices() < kMostSpeech || std::any_of(m_speech.begin(), m_speech.end(), [&](const ChatSpeech& s) {
                return s.key == m.key; });
            if (!room || !talkative) { t.next = m_f.seconds + 0.5; ++i; continue; }
            const std::string text = fill(l[(size_t)t.step], m);
            speak(m, text, t.phone ? ChatTone::Phone : ChatTone::Plain, 15.0f, -1);
            // The one at the other end of the telephone needs time, too.
            t.next = m_f.seconds + reading(text) + (t.phone ? 1.1 + 1.4 * roll() : 0.15 + 0.3 * roll());
            ++t.step;
        }
        ++i;
    }
}

void Chatter::small(float) {
    if (m_first) m_nextSmall = m_f.seconds + 3.0;
    if (m_f.seconds < m_nextSmall) return;
    const float pause = 1.0f / std::min(std::max(bustle, 0.1f), 4.0f);
    m_nextSmall = m_f.seconds + pause * (2.4 + 3.6 * roll());
    if (!talkative || m_f.quiet || (!m_f.afoot && lengthXZ(m_f.velocity) > 5.0f)) return;
    if (m_f.seconds - m_shock < 30.0 && lengthXZ(m_shockAt - m_f.player) < 70.0f) return;     // not the moment for the weather
    if (m_f.seconds - m_lastLoud < 3.0 || voices() >= 2) return;
    const Vec3 flat = normalizeSafe(Vec3(m_f.look.x, 0, m_f.look.z), Vec3(0, 0, 1));
    auto free_ = [&](const Mind& m) {
        return m.there && m.order.what == ChatDo::None && m.key != m_partner && m.fear < 0.15f && m_f.seconds - m.spoke > 14.0 &&
               std::none_of(m_talks.begin(), m_talks.end(), [&](const Talk& t) { return t.who[0] == m.key || t.who[1] == m.key; });
    };
    // Those in the picture before those behind the back, the near before the far.
    std::vector<std::pair<float, uint32_t>> pairs, calls, others, criers;
    for (uint32_t k : m_near) {
        const Mind* m = find(k);
        if (!m) continue;
        if (m->away > 26.0f) break;
        if (!free_(*m) || (elsewhere && elsewhere(k))) continue;
        const float ahead = dot(m->pos - m_f.player, flat);
        const float score = (m->away + (ahead < 0.0f ? 7.0f : 0.0f)) * (0.7f + 0.6f * roll());
        if (m->away < 26.0f && !m->calls) criers.push_back({ score, k });
        if (m->away > 12.5f) continue;
        if (m->pair && m->role == 0) pairs.push_back({ score, k });
        else if (m->calls) calls.push_back({ score, k });
        else if (!m->pair && m_f.seconds - m->spoke > 90.0) others.push_back({ score, k });
    }
    for (auto* v : { &pairs, &calls, &others, &criers }) std::sort(v->begin(), v->end());
    int talks = 0, phones = 0;
    for (const Talk& t : m_talks) (t.phone ? phones : talks)++;
    const float u = roll();
    if (!pairs.empty() && !talks && u < 0.62f) {
        const Mind& a = *find(pairs[0].second);
        for (uint32_t k : m_near) {
            const Mind* b = find(k);
            if (b && b->pair == a.pair && b->key != a.key && free_(*b) && lengthXZ(b->pos - a.pos) < 2.5f) { begin(a, b); return; }
        }
    }
    if (!calls.empty() && !phones && u < 0.78f) { begin(*find(calls[0].second), nullptr); return; }
    if (u > 0.93f)
        for (const auto& c : criers) {
            Mind& m = *find(c.second);
            if (m.type != ChatType::Hustler && m.type != ChatType::Waiter && roll() < 0.8f) continue;
            if (say(m, ChatOn::Cry, ChatTone::Cry, 18.0f, 26.0f)) return;
            break;
        }
    if (others.empty()) return;
    Mind& m = *find(others[0].second);
    // About oneself most of the time; else about what is all around.
    const float v = roll();
    static const ChatOn kTown[] = { ChatOn::Sky, ChatOn::Hour, ChatOn::Quarter, ChatOn::News };
    const ChatOn on = v < 0.42f ? ChatOn::Self : kTown[std::min((int)((v - 0.42f) / 0.58f * 4.0f), 3)];
    if (!say(m, on, ChatTone::Quiet, 5.0f, 13.0f)) say(m, ChatOn::Self, ChatTone::Quiet, 5.0f, 13.0f);
}

// ==================================== the player speaks ====================================
void Chatter::speakTo(uint32_t key) {
    Mind* m = find(key);
    if (!m || !m->there || m->away > 4.0f || m->order.what == ChatDo::Flee || m->order.what == ChatDo::Duck) return;
    hush(key);
    m_partner = key; m_partnerAt = m_f.seconds; m_answerAt = m_f.seconds;
    m_answer.clear();
    give(*m, ChatDo::Stop, m_f.player, 14.0f);
}

void Chatter::leave() {
    if (Mind* m = find(m_partner)) { m->order.what = ChatDo::None; m->turned = m_f.seconds - 12.0; }
    m_partner = 0; m_answer.clear(); m_led.have = false;
}

void Chatter::ask(ChatAsk what, int place) {
    Mind* p = find(m_partner);
    if (!p || !p->there) { m_partner = 0; return; }
    Mind& m = *p;
    m_partnerAt = m_f.seconds;
    m_answer.clear(); m_answerAt = m_f.seconds + 0.25;
    auto add = [&](ChatOn on) {
        const int i = m_words.pick(on, moment(m), roll());
        if (i >= 0) m_answer.push_back(fill(m_words.lines()[(size_t)i].text, m));
        return i >= 0;
    };
    auto leave = [&](ChatOn on) {
        add(on);
        // Said over the shoulder: they are on their way already.
        if (!m_answer.empty()) speak(m, m_answer[0], ChatTone::Answer, 16.0f, -1);
        m_answer.clear(); m_partner = 0; m.order.what = ChatDo::None; m.until = 0.0; m.turned = m_f.seconds;
        give(m, ChatDo::Hurry, m_f.player, 6.0f, 1.2f);
    };
    ++m.talks;
    if (what == ChatAsk::Bye) { leave(ChatOn::Bye); return; }
    if (m.fear > 0.45f || (m.talks > 3 + (int)(6.0f * m.kind) && what != ChatAsk::Insult)) { leave(ChatOn::Enough); return; }
    const float sunny = m.temper + 0.7f * m.kind - 0.45f * m.hurry - 1.2f * m.anger;
    switch (what) {
    case ChatAsk::Greet:
        if (!add(sunny > -0.05f ? ChatOn::Hello : ChatOn::HelloSour)) add(ChatOn::Bye);
        m.temper = std::min(m.temper + 0.06f, 1.0f);
        break;
    case ChatAsk::Compliment:
        if (!add(sunny + 0.25f > 0.0f ? ChatOn::Praise : ChatOn::PraiseSour)) add(ChatOn::Hello);
        m.temper = std::min(m.temper + 0.35f, 1.0f); m.anger = std::max(m.anger - 0.3f, 0.0f);
        break;
    case ChatAsk::Insult:
        ++m.insults;
        m.temper = std::max(m.temper - 0.5f, -1.0f); m.anger = std::min(m.anger + 0.45f, 1.0f);
        if (m.insults > 1 || m.hurry > 0.8f) { leave(m.insults > 1 ? ChatOn::InsultHard : ChatOn::Insult); return; }
        add(ChatOn::Insult);
        break;
    case ChatAsk::Way: {
        const bool there = m_way && place >= 0 && place < (int)m_way->places().size();
        const bool ignorant = m.type == ChatType::Tourist ? roll() < 0.8f : roll() < 0.05f;
        if (!there || ignorant) { add(ChatOn::WayLost); break; }
        const ChatPlace& to = m_way->places()[(size_t)place];
        const ChatRoute r = m_way->find(m_f.player, to.pos);
        if (r.river) { add(ChatOn::WayRiver); break; }
        if (r.here) { add(ChatOn::WayHere); break; }
        if (!r.found) { add(ChatOn::WayLost); break; }
        const bool wrong = roll() < 0.55f * m.joker, sorry = wrong && roll() < 0.6f;
        if (sunny > -0.4f) add(ChatOn::WayStart);
        for (const std::string& s : m_way->words(r, to.say, m_f.look, wrong, m.seed ^ m_number)) m_answer.push_back(s);
        if (sorry) add(ChatOn::WayJoke); else if (sunny > 0.0f) add(ChatOn::WayEnd);
        m_led.have = !wrong || sorry; m_led.to = to.pos; m_led.name = to.name;
        break;
    }
    default: break;
    }
}

bool Chatter::takeWay(Vec3& to, std::string& name) {
    if (!m_led.have || !m_answer.empty()) return false;         // not before it has been said
    m_led.have = false;
    to = m_led.to; name = m_led.name;
    return true;
}

void Chatter::partner(float) {
    // Whom could one speak to? The one looked at, not the one nearest.
    m_offered = 0;
    const Vec3 flat = normalizeSafe(Vec3(m_f.look.x, 0, m_f.look.z), Vec3(0, 0, 1));
    if (m_f.afoot && !m_f.quiet && !m_partner) {
        float best = 1e9f;
        for (uint32_t k : m_near) {
            const Mind* m = find(k);
            if (!m || !m->there) continue;
            if (m->away > 3.2f) break;
            const Vec3 to = m->pos - m_f.player;
            const float d = std::max(lengthXZ(to), 0.05f), at = (to.x * flat.x + to.z * flat.z) / d;
            if (at < 0.72f || std::fabs(to.y) > 1.2f || m->fear > 0.6f || m_f.seconds - m->turned < 25.0) continue;
            if (m->order.what == ChatDo::Flee || m->order.what == ChatDo::Duck || m->order.what == ChatDo::HandsUp) continue;
            const float score = d + 4.0f * (1.0f - at);
            if (score < best) { best = score; m_offered = k; }
        }
    }
    if (!m_partner) return;
    Mind* m = find(m_partner);
    const bool alive = m && m->there && m->order.what != ChatDo::Flee && m->order.what != ChatDo::Duck && m->order.what != ChatDo::HandsUp;
    if (!alive || !m_f.afoot) { m_partner = 0; m_answer.clear(); m_led.have = false; return; }
    if (m->away > 5.0f) {
        const bool rude = !m_answer.empty();
        m_partner = 0;
        m->order.what = ChatDo::None; m->turned = m_f.seconds;
        if (rude) { m_answer.clear(); m_led.have = false; m->spoke = -1e9; say(*m, ChatOn::WayAlone, ChatTone::Loud, 0.0f); }
        return;
    }
    if (!m_answer.empty() && m_f.seconds >= m_answerAt) {
        speak(*m, m_answer[0], ChatTone::Answer, 16.0f, -1);
        m_answerAt = m_f.seconds + reading(m_answer[0]) + 0.1;
        m_partnerAt = m_answerAt;
        m_answer.erase(m_answer.begin());
    }
    give(*m, ChatDo::Stop, m_f.player, 1.5f);                    // they stay for as long as it goes on
    if (m_answer.empty() && m_f.seconds - m_partnerAt > 9.0) { m_partner = 0; m->turned = m_f.seconds - 15.0; }
}

} // namespace pm
