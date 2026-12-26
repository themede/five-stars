// The voice, the moulds and the parts that go into them. See SoulSay.h.
#include "SoulSay.h"
#include "FolkBody.h"
#include "CityPolice.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>

namespace pm {
using folk::mix;
using folk::unit;

void SoulSay::init(const Souls& souls, const SoulYou* you, uint32_t seed) {
    m_souls = &souls; m_you = you; m_rng = seed | 1u;
    m_on.assign((size_t)kSoulOns, {});
    m_phrases = 0;
    for (const auto* all : { &soulSheetsTales(), &soulSheetsTalk(), &soulSheetsRow(), &soulSheetsYou(), &soulSheetsLife() })
        for (const SoulSheet& s : *all) for (const SoulPhrase& p : s.lines) { m_on[(size_t)s.on].push_back(p); ++m_phrases; }
    m_used.clear(); m_said.clear(); m_saidSet.clear();
}

// ---- who speaks -------------------------------------------------------------------------------------------------
uint32_t SoulSay::voice(int soul) const {
    using namespace soulvoice;
    if (!m_souls->is(soul)) return any;
    const Soul& s = m_souls->at(soul);
    uint32_t v = 0;
    if (s.age < 14) v |= kid; else if (s.age < 28) v |= young; else if (s.old()) v |= old;
    if (s.trait(PsyTrait::Hurried) > 0.66f || s.kind == PsyKind::Shy) v |= curt;
    if (s.trait(PsyTrait::Sociable) > 0.66f && !(v & curt)) v |= chatty;
    if (s.mood() < -0.05f || s.kind == PsyKind::Grump || s.kind == PsyKind::Miser) v |= sour;
    else if (s.trait(PsyTrait::Kind) > 0.62f) v |= warm;
    if (s.trait(PsyTrait::Playful) > 0.68f || s.kind == PsyKind::Joker) v |= funny;
    if (s.trait(PsyTrait::Nervy) > 0.68f) v |= nervy;
    switch (s.trade) {
    case SoulTrade::Clerk: case SoulTrade::Manager: case SoulTrade::Broker: v |= office; break;
    case SoulTrade::Builder: case SoulTrade::Docker: case SoulTrade::Mechanic: v |= hands; break;
    case SoulTrade::Shopkeeper: case SoulTrade::ShopHand: v |= shop; break;
    case SoulTrade::Cook: case SoulTrade::Waiter: case SoulTrade::Barkeep: v |= food; break;
    case SoulTrade::Nurse: v |= care; break;
    case SoulTrade::Teacher: case SoulTrade::Librarian: v |= teach; break;
    case SoulTrade::Courier: case SoulTrade::Porter: case SoulTrade::Watchman: case SoulTrade::Cleaner: v |= street; break;
    case SoulTrade::Artist: v |= art; break;
    default: break;
    }
    switch (s.trade) {
    case SoulTrade::Builder: case SoulTrade::Docker: case SoulTrade::Mechanic: case SoulTrade::Courier: case SoulTrade::Barkeep: v |= slang; break;
    case SoulTrade::Teacher: case SoulTrade::Manager: case SoulTrade::Librarian: case SoulTrade::Preacher: case SoulTrade::Broker: v |= formal; break;
    default: if ((v & young) && unit(s.seed, 300) < 0.5f) v |= slang; else if ((v & old) && unit(s.seed, 301) < 0.35f) v |= formal;
    }
    return v;
}

// ---- whom ----------------------------------------------------------------------------------------------------------
const char* soulCoatName(int coat) {
    // As the police have it, without the article.
    const char* t = policeCoat(coat);
    if (!std::strncmp(t, "a ", 2)) return t + 2;
    if (!std::strncmp(t, "an ", 3)) return t + 3;
    return t;
}
const char* soulPaintName(int paint) { return policePaint(paint & 7); }

std::string soulMoney(float dollars) {
    const int d = (int)(dollars + 0.5f);
    static const char* const tens[] = { "", "ten", "twenty", "thirty", "forty", "fifty", "sixty", "seventy", "eighty", "ninety" };
    if (d < 8) return "a few dollars";
    if (d < 95) return std::string(tens[std::min((d + 5) / 10, 9)]) + " dollars";
    if (d < 950) { const int h = (d + 50) / 100; static const char* const k[] = { "", "a hundred", "two hundred", "three hundred", "four hundred", "five hundred", "six hundred", "seven hundred", "eight hundred", "nine hundred" }; return std::string(k[std::min(h, 9)]) + " dollars"; }
    if (d < 1500) return "a thousand dollars";
    return std::to_string((d + 500) / 1000) + " thousand dollars";
}

static const char* kinWord(SoulKin k, bool woman, bool kid, uint32_t n) {
    switch (k) {
    case SoulKin::Spouse: return woman ? "wife" : "husband";
    case SoulKin::Sweetheart: return woman ? "girlfriend" : "boyfriend";
    case SoulKin::Parent: return woman ? (kid ? "mom" : "mother") : (kid ? "dad" : "father");
    case SoulKin::Child: return woman ? ((n & 1u) ? "daughter" : "girl") : ((n & 1u) ? "son" : "boy");
    case SoulKin::Sibling: return woman ? "sister" : "brother";
    case SoulKin::Grandparent: return woman ? (kid ? "grandma" : "grandmother") : (kid ? "grandpa" : "grandfather");
    case SoulKin::Grandchild: return woman ? "granddaughter" : "grandson";
    case SoulKin::Flatmate: return "flatmate";
    case SoulKin::Boss: return "boss";
    case SoulKin::Former: return "ex";
    case SoulKin::Neighbour: return "neighbour";
    default: return nullptr;
    }
}

std::string SoulSay::person(int who, int me, int you, const SoulLooks& l, bool object, uint32_t n) const {
    if (who == me) return object ? "me" : "I";
    if (who == you && who != kSoulNobody) return "you";
    if (who == kSoulPlayer || who == kSoulStranger) {
        // Those who know him by name say "him we know"; to the others he is what he wore.
        const SoulFace* f = who == kSoulPlayer && m_you ? m_you->face(me) : nullptr;
        std::string o = f && f->face > 0.45f ? ((n & 1u) ? "that fellow I know by sight" : "that one who is always about here") : (n % 3u == 0 ? "some guy" : n % 3u == 1 ? "a man" : "some fellow");
        if (f && f->name) o = (n & 1u) ? "the new one, you know who" : "our friend from down the block";
        if (l.coat >= 0) o += std::string(" in a ") + soulCoatName(l.coat);
        else if (l.paint >= 0) o += std::string(" in a ") + soulPaintName(l.paint) + " car";
        if (l.armed && (n & 4u)) o += " with a gun";
        return o;
    }
    if (!m_souls->is(who)) return (n & 1u) ? "somebody" : "someone";
    const Soul& s = m_souls->at(who);
    const std::string first = s.first;
    if (const SoulTie* t = m_souls->is(me) ? m_souls->tie(me, who) : nullptr)
        if (const char* k = kinWord(t->kin, s.woman, m_souls->at(me).child(), n)) {
            if (t->kin == SoulKin::Neighbour) return first + ((n & 1u) ? " next door" : " from my building");
            // Among those who live together the name is enough.
            if (m_souls->is(you) && m_souls->tie(you, who) && (n & 1u)) return first;
            return std::string("my ") + k + (t->kin == SoulKin::Spouse || t->kin == SoulKin::Parent || t->kin == SoulKin::Boss || (n & 2u) ? "" : " " + first);
        }
    if (const SoulTie* t = m_souls->is(you) ? m_souls->tie(you, who) : nullptr) {
        if (soulFamily(t->kin) || t->kin == SoulKin::Sweetheart) return std::string("your ") + kinWord(t->kin, s.woman, false, n | 1u) + ((n & 2u) ? "" : " " + first);
        return first;
    }
    // The other does not know them: a word of explanation.
    if (m_souls->is(me) && m_souls->tie(me, who)) {
        const SoulTie& t = *m_souls->tie(me, who);
        if (t.kin == SoulKin::Colleague || t.kin == SoulKin::Staff) return first + " from work";
        if (t.kin == SoulKin::Friend) return (n & 1u) ? first + ", a friend of mine," : "my friend " + first;
    }
    const char* does = nullptr;
    switch (s.trade) {
    case SoulTrade::Shopkeeper: case SoulTrade::ShopHand: does = "from the shop"; break;
    case SoulTrade::Cook: case SoulTrade::Waiter: does = "from the diner"; break;
    case SoulTrade::Barkeep: does = "from the bar"; break;
    case SoulTrade::Nurse: does = "the nurse"; break;
    case SoulTrade::Teacher: does = "the teacher"; break;
    case SoulTrade::Preacher: does = "from the church"; break;
    case SoulTrade::Mechanic: does = "from the garage"; break;
    case SoulTrade::Porter: does = "the porter"; break;
    case SoulTrade::Librarian: does = "from the library"; break;
    default: break;
    }
    if (does && (n & 1u)) return first + " " + does;
    return (n & 2u) ? s.name() : std::string("a certain ") + s.name();
}

// ---- where and when --------------------------------------------------------------------------------------------------
std::string SoulSay::placeName(int place, int me, int you) const {
    if (place < 0 || place >= m_souls->ground().size()) return "";
    const SoulSpot& p = m_souls->ground().at(place);
    if (m_souls->is(me)) {
        const Soul& s = m_souls->at(me);
        if (m_souls->homes()[(size_t)s.home].place == place) return "our place";
        if (s.firm >= 0 && m_souls->firms()[(size_t)s.firm].place == place) return "work";
        if (s.school == place) return "school";
    }
    if (m_souls->is(you) && m_souls->homes()[(size_t)m_souls->at(you).home].place == place) return "your place";
    if (!p.name.empty()) return p.name;
    switch (p.kind) {
    case MindPlace::House: {
        // Whose door it is, if it is anybody's one of them knows.
        for (int o : m_souls->here(place)) if (m_souls->homes()[(size_t)m_souls->at(o).home].place == place && ((m_souls->is(me) && m_souls->tie(me, o)) || (m_souls->is(you) && m_souls->tie(you, o)))) return std::string(m_souls->at(o).first) + "'s";
        return "one of those houses";
    }
    case MindPlace::Office: return "the offices";
    case MindPlace::Works: return "the works";
    case MindPlace::School: return "the school";
    case MindPlace::Hall: return "the library";
    case MindPlace::Church: return "the church";
    case MindPlace::Shop: return "the shop";
    case MindPlace::Eatery: return "the diner";
    case MindPlace::Bar: return "the bar";
    case MindPlace::Stall: return "the cart on the corner";
    case MindPlace::Bench: return "the benches";
    case MindPlace::Stairs: return "the subway stairs";
    case MindPlace::Stop: return "the bus stop";
    default: return "the corner";
    }
}

std::string SoulSay::when(double at) const {
    const double now = m_souls->now(), h = now - at;
    if (h > 900.0) return "a while ago";
    if (h < 0.06) return "just now";
    if (h < 0.6) return "not half an hour ago";
    if (h < 1.6) return "an hour ago";
    const int days = (int)(soulDayOf(now) - soulDayOf(at));
    const float t = soulHourOf(at);
    if (days == 0) return t < 5.0f ? "in the night" : t < 12.0f ? "this morning" : t < 17.5f ? "this afternoon" : "this evening";
    if (days == 1) return t < 5.0f ? "the night before last" : t < 12.0f ? "yesterday morning" : t < 18.0f ? "yesterday" : "last night";
    static const char* const k[] = { "on Monday", "on Tuesday", "on Wednesday", "on Thursday", "on Friday", "on Saturday", "on Sunday" };
    if (days < 6) return k[(((int)soulDayOf(at) % 7) + 7) % 7];
    if (days < 12) return "last week";
    return "the other week";
}

// ---- the mould ----------------------------------------------------------------------------------------------------------
const char* SoulSay::verb(const std::string& v, int p, std::string& keep) {
    if (v == "be") return p == 0 ? "am" : p == 1 ? "are" : "is";
    if (v == "was") return p == 1 ? "were" : "was";
    if (v == "have") return p == 2 ? "has" : "have";
    if (v == "do") return p == 2 ? "does" : "do";
    if (v == "go") return p == 2 ? "goes" : "go";
    keep = v;
    if (p != 2) return keep.c_str();
    const char e = v.empty() ? 'x' : v.back(), d = v.size() > 1 ? v[v.size() - 2] : 'x';
    if (e == 'y' && !std::strchr("aeiou", d)) { keep.pop_back(); keep += "ies"; }
    else if (e == 's' || e == 'x' || e == 'z' || (e == 'h' && (d == 's' || d == 'c'))) keep += "es";
    else keep += "s";
    return keep.c_str();
}

namespace {
uint32_t next(uint32_t& r) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return r; }

// The end of the brace that begins at `t`, and the bars of its own level.
const char* braces(const char* t, std::vector<const char*>& bars) {
    int deep = 0;
    for (; *t; ++t) {
        if (*t == '{') ++deep;
        else if (*t == '}') { if (--deep == 0) return t; }
        else if (*t == '|' && deep == 1) bars.push_back(t);
    }
    return t;
}
} // namespace

std::string SoulSay::expand(const char* text, const SoulCtx& c, uint32_t& rng) const {
    std::string o;
    const uint32_t n = mix((uint32_t)(c.who + 9) * 31u + (uint32_t)(c.me + 7), (uint32_t)(c.at * 10.0));
    const int whoIs = c.who == c.me ? 0 : c.who == c.you && c.who != kSoulNobody ? 1 : 2;
    const bool she = m_souls->is(c.who) && m_souls->at(c.who).woman, she2 = m_souls->is(c.whom) && m_souls->at(c.whom).woman;
    auto pro = [](int p, bool w, int form) { static const char* const k[4][5] = { { "I", "me", "my", "mine", "myself" }, { "you", "you", "your", "yours", "yourself" }, { "he", "him", "his", "his", "himself" }, { "she", "her", "her", "hers", "herself" } }; return k[p == 2 ? (w ? 3 : 2) : p][form]; };
    std::string self;
    std::function<void(const char*, const char*)> run = [&](const char* a, const char* e) {
        for (const char* t = a; t < e;) {
            if (*t == '{') {
                std::vector<const char*> bars;
                const char* z = braces(t, bars);
                const size_t k = next(rng) % (bars.size() + 1);
                run(k == 0 ? t + 1 : bars[k - 1] + 1, k < bars.size() ? bars[k] : z);
                t = *z ? z + 1 : z;
            } else if (*t == '[') {
                const char* z = std::strchr(t, ']');
                if (!z) break;
                o += verb(std::string(t + 1, z), whoIs, self);
                t = z + 1;
            } else if (*t == '<') {
                const char* z = std::strchr(t, '>');
                if (!z) break;
                std::string s(t + 1, z), v;
                t = z + 1;
                if (s.empty()) continue;
                const bool cap = std::isupper((unsigned char)s[0]) != 0;
                s[0] = (char)std::tolower((unsigned char)s[0]);
                if (s == "who") v = c.named ? pro(whoIs, she, 0) : person(c.who, c.me, c.you, c.looks, false, n);
                else if (s == "whoo") v = c.named ? pro(whoIs, she, 1) : person(c.who, c.me, c.you, c.looks, true, n);
                else if (s == "whos") { if (whoIs < 2 || c.named) v = pro(whoIs, she, 2); else { v = person(c.who, c.me, c.you, c.looks, false, n); if (v.find(" from ") != std::string::npos || v.find(" next door") != std::string::npos || v.find(',') != std::string::npos) v = m_souls->at(c.who).first; v += v.back() == 's' ? "'" : "'s"; } }
                else if (s == "he") v = pro(whoIs, she, 0);
                else if (s == "him") v = pro(whoIs, she, 1);
                else if (s == "his") v = pro(whoIs, she, 2);
                else if (s == "himself") v = pro(whoIs, she, 4);
                else if ((s == "whom" || s == "whomn") && c.bare && c.whom >= 0 && c.whom != c.me && c.whom != c.you) v = m_souls->is(c.you) && m_souls->tie(c.you, c.whom) ? m_souls->at(c.whom).first : m_souls->at(c.whom).name();
                else if (s == "whom") { v = c.whom == kSoulNobody ? "somebody" : person(c.whom, c.me, c.you, SoulLooks(), true, n >> 3); if (!v.empty() && v.back() == ',') v.pop_back(); }
                else if (s == "whomhe") v = c.whom == c.me ? "I" : c.whom == c.you ? "you" : she2 ? "she" : "he";
                else if (s == "whomn") v = c.whom == kSoulNobody ? "somebody" : person(c.whom, c.me, c.you, SoulLooks(), false, n >> 3);
                else if (s == "with") { if (c.whom != kSoulNobody) { v = person(c.whom, c.me, c.you, SoulLooks(), true, n >> 3); if (!v.empty() && v.back() == ',') v.pop_back(); v = " with " + v; } }
                else if (s == "place") { v = c.plain ? placeName(c.place, kSoulNobody, kSoulNobody) : placeName(c.place, c.me, c.you); if (v.empty()) v = "there"; }
                else if (s == "at") { v = c.plain ? placeName(c.place, kSoulNobody, kSoulNobody) : placeName(c.place, c.me, c.you); if (!v.empty()) v = (v == "the corner" || v == "the subway stairs" ? " by " : " at ") + v; }
                else if (s == "when") v = when(c.at);
                else if (s == "sum") v = soulMoney(c.sum);
                else if (s == "from") { v = c.from >= 0 ? person(c.from, c.me, c.you, SoulLooks(), false, n >> 5) : "people"; if (!v.empty() && v.back() == ',') v.pop_back(); }
                else if (s == "aim") v = soulAimInfo(c.aim).says;
                else if (s == "x") v = c.extra;
                else if (s == "me") v = m_souls->is(c.me) ? m_souls->at(c.me).first : "";
                else if (s == "you") {
                    // Some always use the name, some never do; to one's mother one says something else.
                    if (m_souls->is(c.you)) {
                        const SoulTie* k = m_souls->is(c.me) ? m_souls->tie(c.me, c.you) : nullptr;
                        v = m_souls->at(c.you).first;
                        if (k && k->kin == SoulKin::Parent) v = m_souls->at(c.you).woman ? "Ma" : "Pa";
                        else if (k && k->kin == SoulKin::Grandparent) v = m_souls->at(c.you).woman ? "Grandma" : "Grandpa";
                        else if (k && (k->kin == SoulKin::Spouse || k->kin == SoulKin::Sweetheart) && (n & 1u)) v = (n & 2u) ? "honey" : "love";
                        else if (k && k->kin == SoulKin::Boss && (n & 1u)) v = "boss";
                    } else v = "friend";
                }
                if (cap && !v.empty()) for (char& ch : v) if (ch != ' ') { ch = (char)std::toupper((unsigned char)ch); break; }
                o += v;
            } else o += *t++;
        }
    };
    run(text, text + std::strlen(text));
    // Two blanks where an empty side was; a capital after a full stop; no comma before a stop.
    std::string r;
    bool start = true;
    for (size_t i = 0; i < o.size(); ++i) {
        const char ch = o[i];
        if (ch == ' ' && (r.empty() || r.back() == ' ')) continue;
        if (std::strchr(".,?!", ch) && ch) { while (!r.empty() && (r.back() == ' ' || (r.back() == ',' && ch != ','))) r.pop_back(); if (ch == ',' && !r.empty() && r.back() == ',') continue; }
        if (start && std::isalpha((unsigned char)ch)) { r += (char)std::toupper((unsigned char)ch); start = false; continue; }
        r += ch;
        if (ch == '.' || ch == '?' || ch == '!') start = true; else if (ch != ' ' && ch != '"') start = start && !std::isalnum((unsigned char)ch);
    }
    while (!r.empty() && r.back() == ' ') r.pop_back();
    return r;
}

std::string SoulSay::line(SoulOn on, const SoulCtx& c) {
    const std::vector<SoulPhrase>& l = m_on[(size_t)on];
    if (l.empty()) { ++counts.none; return ""; }
    const uint32_t v = voice(c.me);
    std::string best;
    // What one can only say of one's own trade is not for those who merely are funny as well.
    auto suits = [v](const SoulPhrase& k) {
        const uint32_t t = k.who & soulvoice::trades;
        return !k.who || ((!t || (t & v)) && (t == k.who || !t ? (k.who & v) != 0 : true));
    };
    // What one can do without is left unsaid rather than said again.
    const bool idle = (on >= SoulOn::Rain && on <= SoulOn::Dinner) || on == SoulOn::Lead || (on >= SoulOn::Judge && on <= SoulOn::JudgeMine) || on == SoulOn::Swear || (on >= SoulOn::MutterLate && on <= SoulOn::MutterPlan);
    for (int t = 0; t < 9; ++t) {
        // What suits the voice, and what has rested longest.
        const SoulPhrase* p = nullptr;
        float most = -1.0f;
        for (const SoulPhrase& k : l) {
            if (!suits(k)) continue;
            if (c.heard && std::strstr(k.text, "I ")) continue;
            // <x> is only there when somebody has put it there.
            if (c.extra.empty() && (std::strstr(k.text, "<x>") || std::strstr(k.text, "<X>"))) continue;
            const auto was = m_used.find(k.text);
            const float rest = was == m_used.end() ? 1.0f : saturate((float)(m_now - was->second) / 5400.0f);
            const float w = (k.who ? 1.5f : 1.0f) * (0.05f + rest) * (0.3f + (float)(next(m_rng) >> 8) / 16777216.0f);
            if (w > most) { most = w; p = &k; }
        }
        if (!p) { ++counts.none; return ""; }
        m_used[p->text] = m_now;
        best = expand(p->text, c, m_rng);
        const uint64_t h = std::hash<std::string>()(best);
        // "Hello, Ann." may be said twice in an evening; a sentence may not.
        if (best.size() > (idle ? 12u : 22u) && m_saidSet.count(h)) { ++counts.again; if (t == 8 && idle) return ""; continue; }
        m_said.push_back(h); ++m_saidSet[h];
        if (m_said.size() > 3000) { const uint64_t o = m_said.front(); m_said.pop_front(); if (--m_saidSet[o] <= 0) m_saidSet.erase(o); }
        break;
    }
    ++counts.lines;
    return best;
}

SoulCtx SoulSay::of(const SoulFact& f, const SoulBelief& b, int me, int you) {
    SoulCtx c;
    c.heard = b.hands > 0 && f.tale >= SoulTale::Shut && f.tale <= SoulTale::Danger;
    c.bare = f.tale == SoulTale::Pair || f.tale == SoulTale::Wed || f.tale == SoulTale::Parted;
    c.me = me; c.you = you; c.who = f.who; c.whom = f.whom; c.place = f.place; c.at = f.at; c.sum = f.amount; c.from = b.from; c.looks = f.looks;
    return c;
}

std::string SoulSay::tale(const SoulFact& f, const SoulBelief& b, int me, int you) { return line((SoulOn)((int)SoulOn::Tale + (int)f.tale), of(f, b, me, you)); }

} // namespace pm
