// Two who stand together, one alone, one on the telephone, one whom an officer has asked, and one
// who sees the player come. See SoulTalk.h.
#include "SoulTalk.h"
#include "FolkBody.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::mix;
using folk::unit;
using O = SoulOn;

void SoulTalk::init(SoulCity& city, uint32_t seed) {
    m_city = &city; m_rng = seed | 1u;
    say.init(city.souls, &city.you, mix(seed, 5));
}

// ---- parts of a talk ---------------------------------------------------------------------------------------------
// How one is, when one is asked: the first thing that is the matter.
std::string SoulTalk::isHow(int me, int you, bool last) {
    const Soul& s = m_city->souls.at(me);
    const SoulTie* t = m_city->souls.tie(me, you);
    const float close = t ? t->close : 0.0f;
    O on = O::FineSo;
    // To those one hardly knows one is always well.
    if (close < 0.12f && roll() < 0.6f) on = roll() < 0.6f ? O::FineGood : O::FineSo;
    else if (s.ill > 3.0f) on = O::FineIll;
    else if (s.fear > 0.45f) on = O::FineAfraid;
    else if (s.sorrow > 0.45f) on = O::FineSad;
    else if (s.anger > 0.5f) on = O::FineAngry;
    else if (s.money < 15.0f && soulWorks(s.trade) && close > 0.3f) on = O::FineBroke;
    else if (s.of(SoulNeed::Sleep) > 0.72f) on = O::FineTired;
    else if (s.of(SoulNeed::Food) > 0.72f) on = O::FineHungry;
    else {
        for (const SoulMemory& m : s.memories)
            if ((m.what == SoulWhat::Kissed || m.what == SoulWhat::NewFriend) && m_city->souls.now() - m.at < 40.0 && m.what == SoulWhat::Kissed) on = O::FineLove;
        if (on == O::FineSo) on = s.mood() > 0.55f ? O::FineGood : s.mood() < 0.05f ? O::FineBad : O::FineSo;
    }
    std::string o = say.line(on, ctx(me, you));
    if (last && !o.empty() && o.back() == '?') { const size_t p = o.find_last_of(".!", o.size() - 2); if (p != std::string::npos) o.resize(p + 1); }
    return o;
}

// Something is told, and it is really told: what the other makes of it is what one hears.
void SoulTalk::news(Two& t, int from, int to, int k) {
    SoulKnow& know = m_city->know;
    Souls& souls = m_city->souls;
    const SoulBelief had = know.of(from)[(size_t)k];
    const SoulFact meant = know.fact(had.fact);
    // What the other knows better, before it is lost in the telling.
    int better = -1;
    SoulBelief best;
    for (const SoulBelief& b : know.of(to)) if (know.fact(b.fact).root == meant.root && b.fact != had.fact) { better = b.fact; best = b; }
    const SoulFact right = better >= 0 ? know.fact(better) : SoulFact();
    const bool knew = know.holds(to, meant.root) != nullptr;
    const SoulKnow::Told told = know.tell(from, to, k);
    ++counts.told;
    const SoulFact f = told.fact >= 0 && know.is(told.fact) ? know.fact(told.fact) : meant;
    SoulCtx c = SoulSay::of(f, had, from, to);
    const float good = soulTaleInfo(f.tale).good;
    if (f.who != from && roll() < 0.55f) line(t, from, O::Lead, c);
    std::string s = say.tale(f, had, from, to);
    // Whom one has it from, if one has it from anybody.
    if (f.who != from && f.whom != from && roll() < 0.6f) {
        SoulCtx k2 = c; k2.named = true;
        const bool taste = f.tale >= SoulTale::Shut && f.tale <= SoulTale::BadFood;          // of one's own soup nobody says "I saw it"
        const std::string src = had.from >= 0 ? (had.from != to ? say.line(O::Src, k2) : "") : taste ? "" : had.hands == 0 ? say.line(O::SrcSaw, k2) : say.line(O::SrcAir, k2);
        if (!src.empty()) s += " " + src;
    }
    put(t, from, s, f.size > 0.7f ? ChatTone::Loud : ChatTone::Plain);
    SoulCtx r = c; r.me = to; r.you = from; r.named = true; r.from = had.from;
    if (f.who == to && told.corrected) { line(t, to, O::NoNotMe, r, ChatTone::Loud); line(t, from, O::Sorry, c); return; }
    if (told.corrected && better >= 0) {
        line(t, to, O::NoLike, r);
        SoulBelief b2 = best;
        put(t, to, say.tale(right, b2, to, from));
        line(t, from, O::Sorry, c);
        return;
    }
    if (told.doubted) { line(t, to, O::Doubt, r); if (roll() < 0.6f) line(t, from, O::Swear, c); return; }
    if (knew && !told.news) { r.from = kSoulNobody; for (const SoulBelief& b : know.of(to)) if (know.fact(b.fact).root == meant.root && b.from >= 0) r.from = b.from; line(t, to, O::Knew, r); return; }
    const SoulTie* fond = souls.is(f.who) ? souls.tie(to, f.who) : nullptr;
    const float side = f.who == from ? 0.5f : fond ? fond->like : 0.0f;
    if (f.tale == SoulTale::Shut || f.tale == SoulTale::Sold || f.tale == SoulTale::BadFood || f.tale == SoulTale::Danger) { line(t, to, O::Shun, r); return; }
    const bool glad = good > 0.15f || f.tale == SoulTale::Pair || f.tale == SoulTale::Wed || f.tale == SoulTale::MadeUp || f.tale == SoulTale::Birthday || f.tale == SoulTale::Party;
    const bool own = f.who == from && (f.tale == SoulTale::StoodUp || f.tale == SoulTale::Crook || f.tale == SoulTale::Drinks);
    if (glad) line(t, to, O::WowGood, r);
    else if (own) line(t, to, O::Wow, r);
    else if (side > 0.25f && !soulTaleInfo(f.tale).street) line(t, to, O::Pity, r);
    else line(t, to, O::Wow, r);
    if (f.who == from) { if (good < 0.0f) line(t, from, O::JudgeMine, c); }
    else if (roll() < 0.6f && souls.is(f.who)) { c.named = true; line(t, roll() < 0.5f ? from : to, glad ? O::JudgeGood : O::Judge, roll() < 0.5f ? c : r); }
}

void SoulTalk::row(Two& t) {
    const Souls& souls = m_city->souls;
    t.row = true;
    int a = t.a, b = t.b;
    // Who has more against whom begins; and what it is about is what there is.
    const SoulTie *ab = souls.tie(a, b), *ba = souls.tie(b, a);
    if (ba && (!ab || ba->owes > ab->owes + 3.0f || ba->sore > ab->sore + 0.1f)) { std::swap(a, b); std::swap(ab, ba); }
    SoulCtx c = ctx(a, b), d = ctx(b, a);
    O why = O::Row;
    if (ab && ab->owes > 5.0f) { why = O::RowDebt; c.sum = ab->owes; }
    if (why == O::Row) for (const SoulMemory& m : souls.at(a).memories) {
        if (m.who != b) continue;
        if (m.what == SoulWhat::StoodUp || m.what == SoulWhat::Missed) { why = O::RowStood; c.at = m.at; c.place = m.place; }
        else if (m.what == SoulWhat::Insulted && why == O::Row) { why = O::RowTold; c.from = kSoulNobody; }
        else if (m.what == SoulWhat::NotRepaid) { why = O::RowDebt; c.sum = std::max(m.amount, 10.0f); }
    }
    if (ab && (ab->kin == SoulKin::Spouse || ab->kin == SoulKin::Sweetheart))
        for (const SoulBelief& k : m_city->know.of(a)) { const SoulFact& f = m_city->know.fact(k.fact); if (f.tale == SoulTale::Affair && (f.who == b || f.whom == b)) { why = O::RowJealous; c.whom = f.who == b ? f.whom : f.who; } }
    if (why == O::Row && ab && (soulFamily(ab->kin) || ab->kin == SoulKin::Flatmate) && souls.at(a).home == souls.at(b).home && roll() < 0.6f) why = O::RowHome;
    line(t, a, why, c, ChatTone::Loud);
    line(t, b, why == O::RowDebt ? O::OweSorry : O::RowBack, d, ChatTone::Loud);
    const int more = 1 + (int)(2.5f * roll());
    for (int i = 0; i < more; ++i) {
        line(t, a, roll() < 0.45f && why != O::Row ? why : O::Row, c, ChatTone::Loud);
        line(t, b, roll() < 0.7f ? O::RowBack : O::Row, d, ChatTone::Loud);
    }
    line(t, roll() < 0.5f ? a : b, O::RowEnd, roll() < 0.5f ? c : d, ChatTone::Loud);
    t.closed = true;
}

void SoulTalk::begin(Two& t) {
    const Souls& souls = m_city->souls;
    const Soul &a = souls.at(t.a), &b = souls.at(t.b);
    const SoulTie *ab = souls.tie(t.a, t.b), *ba = souls.tie(t.b, t.a);
    if (t.phone) {
        line(t, t.a, O::PhoneHello, ctx(t.a, t.b), ChatTone::Phone);
        if (roll() < 0.6f) { SoulCtx c = ctx(t.a, t.b); c.aim = m_city->legs.errand(t.a) ? m_city->legs.errand(t.a)->aim : a.plan.aim; if (c.aim != SoulAim::None) line(t, t.a, O::PhoneWhere, c, ChatTone::Phone); }
        return;
    }
    if (t.nook) { line(t, t.a, O::Rain, ctx(t.a, t.b)); if (roll() < 0.5f) line(t, t.b, O::Rain, ctx(t.b, t.a)); return; }           // that is what one says there
    if (t.together) { if (roll() < 0.3f) { line(t, t.a, O::HowAre, ctx(t.a, t.b)); put(t, t.b, isHow(t.b, t.a, true)); } return; }
    const float h = m_f.hour;
    auto hello = [&](const Soul& s, const SoulTie* k, int me, int you) {
        const bool cool = k && (k->like < -0.15f || k->sore > 0.3f);
        (void)s;
        line(t, me, cool ? O::HelloCool : k && (soulFamily(k->kin) || k->kin == SoulKin::Flatmate) ? O::HelloKin : h > 22.0f || h < 5.0f ? O::HelloLate : O::Hello, ctx(me, you));
        return cool;
    };
    const bool cool = hello(a, ab, t.a, t.b);
    if (t.how.madeUp) { line(t, t.a, O::MakeUp, ctx(t.a, t.b)); line(t, t.b, O::MakeUpYes, ctx(t.b, t.a)); t.had |= 1; }
    else if (t.how.quarrel) { if (roll() < 0.5f) hello(b, ba, t.b, t.a); row(t); return; }
    else hello(b, ba, t.b, t.a);
    if (!cool && roll() < 0.75f) {
        line(t, t.a, O::HowAre, ctx(t.a, t.b));
        put(t, t.b, isHow(t.b, t.a, false));
        const std::string said = t.turns.empty() ? "" : t.turns.back().text;
        if ((!said.empty() && said.back() == '?') || roll() < 0.2f) put(t, t.a, isHow(t.a, t.b, true));
    }
}

bool SoulTalk::topic(Two& t) {
    const Souls& souls = m_city->souls;
    enum { Made = 1, Date = 2, Owe = 4, Thank = 8, Weather = 16, Money = 32, Work = 64, Kids = 128, Past = 256, Plan = 512, Love = 1024, Food = 2048, Player = 4096, Asked = 8192 };
    struct Can { int bit, who; float w; O on; SoulCtx c; O back; } best{ 0, -1, 0.0f, O::Count, {}, O::Count };
    int from = -1, belief = -1;
    float newsWorth = 0.0f;
    for (int i = 0; i < (t.phone ? 1 : 2); ++i) {
        const int me = i ? t.b : t.a, you = i ? t.a : t.b;
        // Not of one kind of thing twice in one talk, unless it was the talk of the town.
        const int k = m_city->know.choice(me, you, t.tales);
        if (k >= 0) { const float w = (0.5f + m_city->know.heat(m_city->know.of(me)[(size_t)k])) * (0.6f + 0.6f * roll()) * (t.topics < 1 ? 1.3f : 1.0f); if (w > newsWorth) { newsWorth = w; from = me; belief = k; } }
        const Soul &s = souls.at(me), &o = souls.at(you);
        const SoulTie* tie = souls.tie(me, you);
        auto can = [&](int bit, float w, O on, const SoulCtx& c, O back = O::Count) {
            if (t.had & bit) return;
            w *= 0.35f + 0.9f * roll();
            if (w > best.w) best = { bit, me, w, on, c, back };
        };
        SoulCtx c = ctx(me, you);
        const double nowH = souls.now();
        if (t.how.invited && i == 0) {
            static const char* const what[] = { "coffee", "something to eat", "a drink", "a walk", "come round to mine", "dinner, the two of us", "a party", "a game", "we have to talk", "church" };
            SoulCtx d = c;
            const SoulDate* on = t.how.date >= 0 && t.how.date < (int)souls.dates().size() ? &souls.dates()[(size_t)t.how.date] : nullptr;
            if (on && on->live) {
                d.extra = what[(int)on->kind];
                const std::string p = say.placeName(on->place, me, you);
                if (!p.empty() && on->kind != SoulDateKind::Visit) d.extra += (roll() < 0.5f ? " at " : ", ") + p;
                const int days = (int)(soulDayOf(on->at) - soulDayOf(souls.now())), hr = (int)(soulHourOf(on->at) + 0.25f);
                d.extra += days == 0 ? ", today at " : days == 1 ? ", tomorrow at " : ", at ";
                d.extra += std::to_string(hr > 12 ? hr - 12 : hr == 0 ? 12 : hr);
            }
            if (!d.extra.empty()) can(Date, 3.0f, O::DateAsk, d, O::DateYes);
        } else for (int n : s.dates) {
            const SoulDate& d0 = souls.dates()[(size_t)n];
            if (!d0.live || d0.find(you) < 0 || d0.at < souls.now()) continue;
            SoulCtx d = c;
            const int days = (int)(soulDayOf(d0.at) - soulDayOf(souls.now())), hr = (int)(soulHourOf(d0.at) + 0.25f);
            d.extra = std::string(days == 0 ? "today" : days == 1 ? "tomorrow" : "this week") + " at " + std::to_string(hr > 12 ? hr - 12 : hr == 0 ? 12 : hr);
            can(Date, 0.9f, O::DateRemind, d, O::DateYes);
        }
        if (tie && tie->owes > 8.0f) { SoulCtx d = c; d.sum = tie->owes; can(Owe, 0.7f + 0.5f * (1.0f - tie->like), O::OweAsk, d, O::OweSorry); }
        for (const SoulMemory& m : s.memories) {
            const double old = nowH - m.at;
            if (m.what == SoulWhat::WasHelped && m.who == you && old < 72.0) can(Thank, 1.1f, O::Thanks, c);
            if (old > 14.0 && old < 200.0 && m.weight > 0.35f && !t.phone) {
                SoulCtx d = c; d.at = m.at;
                const char* x = nullptr;
                switch (m.what) {
                case SoulWhat::Won: x = "won, for once"; break;
                case SoulWhat::GoodMeal: x = "ate like a king"; break;
                case SoulWhat::Wet: x = "got soaked to the skin"; break;
                case SoulWhat::GotGift: x = "got a present"; break;
                case SoulWhat::Praised: x = "was praised by my boss"; break;
                case SoulWhat::Lost: x = "lost, of course"; break;
                case SoulWhat::Party: x = "danced until my feet gave up"; break;
                default: break;
                }
                // "<When> I <x>": the other moulds want a sentence.
                if (x) { d.extra = x; can(Past, 0.45f * m.weight, O::Memory, d, m.feel > 0.0f ? O::WowGood : O::Pity); }
            }
        }
        const float bad = std::max(m_f.rain, std::max(m_f.degrees > 29.0f ? 0.7f : 0.0f, m_f.degrees < 2.0f ? 0.7f : 0.0f));
        if (!t.phone) can(Weather, 0.22f + 0.5f * bad, m_f.rain > 0.2f ? O::Rain : m_f.snow > 0.3f ? O::Snow : m_f.degrees > 28.0f ? O::Hot : m_f.degrees < 3.0f ? O::Cold : O::Fair, c);
        if (s.age > 17) { SoulCtx d = c; d.extra = s.money < 150.0f ? soulMoney(s.money) : soulMoney(12.0f + 70.0f * roll()); can(Money, s.money < 60.0f ? 0.6f : 0.2f, O::Money, d); }
        if (s.firm >= 0) can(Work, tie && tie->kin == SoulKin::Colleague ? 0.7f : 0.3f, s.lateDays > 1 || s.anger > 0.4f ? O::WorkBad : O::Work, c, s.lateDays > 1 ? O::Pity : O::Count);
        for (const SoulTie& kid : s.ties) if (kid.kin == SoulKin::Child && souls.at(kid.who).child() && !o.child()) { can(Kids, 0.45f, O::Kids, c); break; }
        const SoulLegs::Errand* e = m_city->legs.errand(me);
        SoulCtx p = c; p.aim = e ? e->aim : s.plan.aim;
        if (p.aim != SoulAim::None && p.aim != SoulAim::Meet && p.aim != SoulAim::Hide && p.aim != SoulAim::Rest && p.aim != SoulAim::Sleep && p.aim != SoulAim::Work && p.aim != SoulAim::School) can(Plan, 0.3f, O::Plan, p);
        if (tie && (tie->kin == SoulKin::Sweetheart || (tie->kin == SoulKin::Spouse && roll() < 0.4f)) && tie->sore < 0.2f && tie->like > 0.4f) can(Love, 0.9f, O::Love, c, O::LoveBack);
        if (m_f.hour > 15.0f && m_f.hour < 20.5f && s.age > 15) can(Food, 0.25f, O::Dinner, c);
        // There he goes, and he is within earshot of it.
        const SoulNear* n = m_city->nearOf(me);
        if (n && n->away < 11.0f && n->away > 2.5f && m_f.afoot && !t.phone && m_you.soul < 0) {
            const SoulYou::Who w = m_city->you.knows(me, seenNow(), n->away);
            const SoulYou::Regard r = m_city->you.regard(me);
            if (w.by != SoulKnowsBy::Not && w.sure > 0.35f && std::fabs(r.good) + r.thanks + r.grudge > 0.25f) {
                SoulCtx d = c;
                const SoulFace* fc = m_city->you.face(me);
                if (fc && fc->why >= 0 && fc->thanks + fc->grudge + fc->fear > 0.15f) d.extra = didToYou(soulDeedInfo((SoulDeed)fc->why).did, true);
                else if (r.fact >= 0 && m_city->know.is(r.fact)) { static const char* const k2[] = { "was in that fight", "was shooting", "killed somebody", "", "", "is a thief", "smashes things up", "goes about with a gun", "drives like a madman", "runs people over", "pulled somebody out" }; const int q = (int)m_city->know.fact(r.fact).tale - (int)SoulTale::Fight; if (q >= 0 && q < 11) d.extra = k2[q]; }
                if (!d.extra.empty()) can(Player, 2.2f, r.good > 0.0f ? O::ThereGood : O::ThereBad, d, r.good > 0.0f ? O::JudgeGood : O::Wow);
            }
        }
    }
    if (newsWorth > best.w && newsWorth > 0.12f) {
        const SoulTale of = m_city->know.fact(m_city->know.of(from)[(size_t)belief].fact).tale;
        t.tales |= 1ull << (int)of;
        if (of == SoulTale::GoodFood || of == SoulTale::BadFood || of == SoulTale::Shut || of == SoulTale::Sold) t.tales |= 15ull << (int)SoulTale::Shut;
        if (t.phone) {
            // Only this end of it is heard; the other end hears it all the same.
            const SoulBelief had = m_city->know.of(from)[(size_t)belief];
            const SoulKnow::Told told = m_city->know.tell(from, t.b, belief);
            const SoulFact f = told.fact >= 0 && m_city->know.is(told.fact) ? m_city->know.fact(told.fact) : m_city->know.fact(had.fact);
            put(t, from, say.tale(f, had, from, t.b), ChatTone::Phone);
            if (roll() < 0.5f) line(t, from, O::Swear, ctx(from, t.b), ChatTone::Phone);
        } else {
            if (t.topics > 0 && !(t.had & Asked) && roll() < 0.35f) { line(t, from == t.a ? t.b : t.a, O::Ask, ctx(from == t.a ? t.b : t.a, from)); t.had |= Asked; }
            news(t, from, from == t.a ? t.b : t.a, belief);
        }
        ++t.topics;
        return true;
    }
    if (best.who < 0) return false;
    t.had |= best.bit;
    ++t.topics;
    const ChatTone tone = t.phone ? ChatTone::Phone : best.bit == Player ? ChatTone::Quiet : ChatTone::Plain;
    if (best.bit == Player && roll() < 0.6f) { SoulCtx c = best.c; c.extra = seenNow().coat >= 0 ? soulCoatName(seenNow().coat) : "street, over there"; c.place = -1; line(t, best.who, O::ThereHeIs, c, tone); }
    line(t, best.who, best.on, best.c, tone);
    if (best.back != O::Count && !t.phone) { SoulCtx r = best.c; r.me = best.c.you; r.you = best.c.me; r.named = true; line(t, r.me, best.back, r, tone); }
    else if (best.bit == Weather && roll() < 0.4f && !t.phone) line(t, best.c.you, best.on, ctx(best.c.you, best.c.me));
    return true;
}

void SoulTalk::close(Two& t) {
    t.closed = true;
    if (t.phone) { line(t, t.a, O::PhoneBye, ctx(t.a, t.b), ChatTone::Phone); return; }
    if (t.together) return;
    const SoulTie* k = m_city->souls.tie(t.a, t.b);
    const bool cool = k && k->like < -0.1f;
    const SoulLegs::Errand* e = m_city->legs.errand(t.a);
    SoulCtx c = ctx(t.a, t.b);
    c.aim = e ? e->aim : SoulAim::None;
    if (e && e->late) line(t, t.a, O::OffLate, c);
    else if (c.aim != SoulAim::None && c.aim != SoulAim::Meet && roll() < 0.5f) line(t, t.a, O::Off, c);
    line(t, t.a, cool ? O::ByeCool : O::Bye, c);
    line(t, t.b, cool ? O::ByeCool : O::Bye, ctx(t.b, t.a));
}

std::vector<std::string> SoulTalk::script(int a, int b, float seconds) {
    Two t;
    t.a = a; t.b = b;
    t.how = m_city->souls.speak(a, b, clampf(seconds / 240.0f, 0.03f, 0.3f), true);
    std::vector<std::string> o;
    float left = seconds;
    begin(t);
    for (int guard = 0; guard < 60; ++guard) {
        while (!t.turns.empty()) {
            const Turn u = t.turns.front();
            t.turns.pop_front();
            o.push_back(m_city->souls.at(u.who).first + (": " + u.text));
            left -= (float)say.lasts(u.text);
        }
        if (t.closed) break;
        if (left < 7.0f || !topic(t)) close(t);
    }
    return o;
}

// ---- in the street --------------------------------------------------------------------------------------------------
SoulSeen SoulTalk::seenNow() const { return m_city->him(); }

int SoulTalk::voices() const { int n = 0; for (const ChatSpeech& s : m_speech) n += s.tone != ChatTone::Answer && s.age < s.lasts - 0.3f; return n; }

bool SoulTalk::quietAbout(int soul) const {
    for (const Two& t : m_two) if (t.a == soul || (t.b == soul && !t.phone)) return false;
    for (const ChatSpeech& s : m_speech) if (s.key == SoulLegs::keyOf(soul)) return false;
    return soul != m_you.soul;
}

void SoulTalk::speak(int soul, const std::string& text, ChatTone tone, float carry) {
    const SoulNear* n = m_city->nearOf(soul);
    if (text.empty() || !n) return;
    for (size_t i = 0; i < m_speech.size();) if (m_speech[i].key == n->key) m_speech.erase(m_speech.begin() + (std::ptrdiff_t)i); else ++i;
    ChatSpeech s;
    s.key = n->key; s.life = n->life; s.text = text; s.tone = tone; s.carry = carry; s.lasts = (float)say.lasts(text) + 0.4f;
    s.head = n->pos + Vec3(0, (n->sits ? 1.32f : n->high) + 0.18f, 0); s.away = n->away;
    m_speech.push_back(s);
    ++counts.lines;
}

void SoulTalk::aloud(int soul, const std::string& text, ChatTone tone, float carry, float later) {
    if (text.empty()) return;
    for (Two& t : m_two) if (t.a == soul || (t.b == soul && !t.phone)) t.over = true;
    if (later <= 0.0f) speak(soul, text, tone, carry); else if (m_later.size() < 24) m_later.push_back({ m_f.seconds + later, soul, text, tone, carry });
}

void SoulTalk::pairs() {
    const SoulLegs& legs = m_city->legs;
    // Those who have just stopped for each other.
    if (legs.mets() > m_met + SoulLegs::kMets) m_met = legs.mets() - SoulLegs::kMets;
    for (; m_met < legs.mets(); ++m_met) {
        const SoulLegs::Met& m = legs.metAt(m_met);
        const SoulNear* a = m_city->nearOf(m.how.a);
        if (!a || a->away > 40.0f) continue;
        Two t;
        t.a = m.how.a; t.b = m.how.b; t.how = m.how; t.next = m_f.seconds + 0.8; t.end = m_f.seconds + std::max(6.0f, m.seconds - 1.0f);
        m_two.push_back(t);
        ++counts.talks;
        counts.rows += m.how.quarrel;
    }
    // Whoever sits or queues with somebody of his own has not met him; they talk all the same.
    int near_ = 0;
    for (const Two& t : m_two) { const SoulNear* a = m_city->nearOf(t.a); near_ += a && a->away < kHear; }
    if (near_ < 2 && m_f.talkative)
        for (const SoulNear& n : m_city->near_()) {
            if ((!n.pair && !n.mate && n.nook < 0) || n.away > kHear || !quietAbout(n.soul)) continue;
            if (std::any_of(m_solo.begin(), m_solo.end(), [&](const Lately& l) { return l.soul == n.soul; })) continue;
            for (const SoulNear& o : m_city->near_()) {
                if (o.soul == n.soul || !(n.mate == o.key || o.mate == n.key || (n.pair && o.pair == n.pair) || (n.nook >= 0 && o.nook == n.nook)) || lengthXZ(o.pos - n.pos) > 2.6f || !quietAbout(o.soul)) continue;
                Two t;
                t.a = n.soul; t.b = o.soul; t.next = m_f.seconds + 1.0; t.end = m_f.seconds + 25.0 + 30.0 * roll();
                t.how.a = t.a; t.how.b = t.b; t.together = true; t.nook = n.nook >= 0;
                m_two.push_back(t);
                m_solo.push_back({ n.soul, m_f.seconds + 60.0 }); m_solo.push_back({ o.soul, m_f.seconds + 60.0 });
                ++counts.talks;
                ++near_;
                break;
            }
            if (near_ >= 2) break;
        }
    for (Two& t : m_two) {
        const SoulNear *a = m_city->nearOf(t.a), *b = t.phone ? a : m_city->nearOf(t.b);
        if (!a || !b || t.a == m_you.soul || t.b == m_you.soul || lengthXZ(a->pos - b->pos) > 4.0f || (t.phone && !a->phone) || (m_f.seconds > t.end + 14.0)) { t.over = true; continue; }
        if (m_f.seconds < t.next) continue;
        const float away = std::min(a->away, b->away);
        // Out of earshot they talk without words; only one listens for once in a while.
        if (away > kHear + 4.0f || m_f.quiet || !m_f.talkative) { t.next = m_f.seconds + 1.5; continue; }
        if (t.turns.empty() && !t.closed) {
            if (t.topics == 0 && t.had == 0) { begin(t); t.had |= 1 << 20; }
            else if (m_f.seconds > t.end - 6.0 || !topic(t)) close(t);
        }
        if (t.turns.empty()) { if (t.closed) t.over = true; continue; }
        if (voices() >= 3) { t.next = m_f.seconds + 0.5; continue; }
        const Turn u = t.turns.front();
        t.turns.pop_front();
        speak(u.who, u.text, u.tone, u.tone == ChatTone::Loud ? 20.0f : u.tone == ChatTone::Quiet ? 11.0f : 14.0f);
        t.next = m_f.seconds + say.lasts(u.text) + 0.25;
    }
    m_two.erase(std::remove_if(m_two.begin(), m_two.end(), [](const Two& t) { return t.over; }), m_two.end());
}

// Under the breath, and into the telephone.
void SoulTalk::alone() {
    if (m_f.seconds < m_nextAlone) return;
    m_nextAlone = m_f.seconds + 2.5 + 3.5 * roll();
    if (!m_f.talkative || m_f.quiet || voices() >= 2) return;
    for (size_t i = 0; i < m_solo.size();) if (m_f.seconds > m_solo[i].at + 60.0) { m_solo[i] = m_solo.back(); m_solo.pop_back(); } else ++i;
    const Vec3 flat = normalizeSafe(Vec3(m_f.look.x, 0, m_f.look.z), Vec3(0, 0, 1));
    const SoulNear* best = nullptr;
    float least = 1e9f;
    for (const SoulNear& n : m_city->near_()) {
        if (n.away > 10.0f || (n.pair && !n.phone) || !quietAbout(n.soul)) continue;
        if (std::any_of(m_solo.begin(), m_solo.end(), [&](const Lately& l) { return l.soul == n.soul; })) continue;
        const float d = (n.away + (dot(n.pos - m_f.player, flat) < 0.0f ? 8.0f : 0.0f)) * (0.6f + 0.8f * roll()) * (n.phone ? 0.5f : 1.0f);
        if (d < least) { least = d; best = &n; }
    }
    if (!best) return;
    const Souls& souls = m_city->souls;
    const int i = best->soul;
    const Soul& s = souls.at(i);
    m_solo.push_back({ i, m_f.seconds });
    if (best->phone) {
        // To whoever one would ring: somebody one is fond of who is not here.
        int who = -1; float most = 0.15f;
        for (const SoulTie& t : s.ties) if (!m_city->nearOf(t.who) && souls.at(t.who).age > 9) { const float w = (t.like + t.close) * (0.4f + roll()); if (w > most) { most = w; who = t.who; } }
        if (who < 0) return;
        Two t;
        t.a = i; t.b = who; t.phone = true; t.next = m_f.seconds; t.end = m_f.seconds + 18.0 + 25.0 * roll();
        m_two.push_back(t);
        ++counts.phones;
        return;
    }
    if (roll() > 0.45f) return;                                 // most people keep it to themselves
    SoulCtx c = ctx(i, kSoulNobody);
    const SoulLegs::Errand* e = m_city->legs.errand(i);
    c.aim = e ? e->aim : s.plan.aim;
    O on = O::Count;
    if (e && e->late) on = O::MutterLate;
    else if (s.why == SoulWhy::Shut && s.lost != SoulAim::None && roll() < 0.6f) on = O::MutterShut;
    else if (s.anger > 0.45f) { on = O::MutterAngry; for (const SoulTie& t : s.ties) if (t.sore > 0.3f) c.who = t.who; }
    else if (s.sorrow > 0.45f) on = O::MutterSad;
    else if (m_f.degrees < 3.0f && s.coat < 0.5f) on = O::MutterCold;
    else if (s.of(SoulNeed::Food) > 0.7f) on = O::MutterHungry;
    else if (s.money < 25.0f && s.age > 17) on = O::MutterMoney;
    else if (s.mood() > 0.7f) on = O::MutterHappy;
    else if (c.aim != SoulAim::None && roll() < 0.5f) on = O::MutterPlan;
    if (on == O::MutterPlan && (c.aim == SoulAim::Rest || c.aim == SoulAim::Sleep)) on = O::Count;
    if (on == O::Count) return;
    speak(i, say.line(on, c), ChatTone::Quiet, 9.0f);
    ++counts.solo;
}

std::string SoulTalk::didToYou(const char* did, bool third) const {
    std::string s = did;
    auto swap = [&](const char* a, const char* b) { for (size_t p = s.find(a); p != std::string::npos; p = s.find(a, p + 1)) s.replace(p, std::string(a).size(), b); };
    if (!third) { s += " "; swap(" he ", " you "); swap(" his ", " your "); s.pop_back(); }
    return s;
}

// Somebody he has met comes towards him.
void SoulTalk::hail(const SoulNear& n) {
    const SoulYou::Who w = m_city->you.knows(n.soul, seenNow(), n.away);
    if (w.by == SoulKnowsBy::Not || w.sure < 0.4f) return;
    const SoulYou::Regard r = m_city->you.regard(n.soul);
    const SoulFace* f = m_city->you.face(n.soul);
    SoulCtx c = ctx(n.soul, kSoulPlayer);
    O on = O::Count;
    ChatTone tone = ChatTone::Plain;
    if (r.fear > 0.5f) { on = O::YouHelloAfraid; tone = ChatTone::Quiet; }
    else if (r.grudge > 0.35f) {
        on = O::YouHelloGrudge; tone = ChatTone::Loud;
        if (f && f->why >= 0 && f->grudge > 0.35f && roll() < 0.5f) { on = O::YouGrudge; c.extra = didToYou(soulDeedInfo((SoulDeed)f->why).did, false); }
    } else if (r.thanks > 0.35f) {
        on = O::YouHelloFond;
        if (f && f->why >= 0 && f->thanks > 0.35f && roll() < 0.5f) { on = O::YouThanks; c.extra = didToYou(soulDeedInfo((SoulDeed)f->why).did, false); }
    } else if (f && f->face > 0.35f && f->like > -0.1f && m_city->souls.at(n.soul).trait(PsyTrait::Sociable) > 0.35f) on = O::YouHelloKnown;
    else if (w.by == SoulKnowsBy::Looks && w.fact >= 0 && r.good < -0.2f && seenNow().coat >= 0) { on = O::YouLooks; c.extra = soulCoatName(seenNow().coat); if (m_city->know.is(w.fact)) c.at = m_city->know.fact(w.fact).at; tone = ChatTone::Quiet; }
    if (on == O::Count) return;
    speak(n.soul, say.line(on, c), tone, 12.0f);
    ++counts.hails;
}

void SoulTalk::officer(const SoulCity::Statement& s) {
    if (!m_city->nearOf(s.soul)) return;
    std::string t;
    const uint32_t n = mix((uint32_t)s.soul, (uint32_t)m_f.seconds);
    static const char* const open[] = { "Officer! ", "Yes, I saw it. ", "I was standing here. ", "It was just now. ", "" };
    t = open[n % 5];
    if (s.look.car) t += std::string(n & 8u ? "It was a " : "He was in a ") + soulPaintName(s.look.paint) + " car. ";
    else if (s.look.coat >= 0) t += std::string(n & 8u ? "He had a " : "A man in a ") + soulCoatName(s.look.coat) + (n & 8u ? " on. " : ". ");
    else t += "I could not see who it was. ";
    if (s.look.face) t += (n & 16u) ? "I would know him again." : "I saw his face.";
    else if (s.look.sure < 0.4f) t += (n & 16u) ? "I think. I am not sure." : "It went so fast.";
    while (!t.empty() && t.back() == ' ') t.pop_back();
    speak(s.soul, t, ChatTone::Plain, 18.0f);
}

void SoulTalk::update(const SoulTalkFeed& f, float dt) {
    m_f = f;
    if (!m_city || !m_city->ready()) return;
    say.clock(f.seconds);
    for (size_t i = 0; i < m_speech.size();) {
        ChatSpeech& s = m_speech[i];
        s.age += dt;
        const SoulNear* n = m_city->nearOf(m_city->legs.soulOf(s.key));
        if (s.age > s.lasts || !n) { m_speech.erase(m_speech.begin() + (std::ptrdiff_t)i); continue; }
        s.head = n->pos + Vec3(0, (n->sits ? 1.32f : n->high) + 0.18f, 0); s.away = n->away;
        ++i;
    }
    for (size_t i = 0; i < m_later.size();) {
        if (m_later[i].at > f.seconds) { ++i; continue; }
        const Later l = m_later[i];
        m_later.erase(m_later.begin() + (std::ptrdiff_t)i);
        speak(l.soul, l.text, l.tone, l.carry);
    }
    pairs();
    alone();
    if (f.seconds > m_nextHail && f.afoot && !f.quiet && m_you.soul < 0) {
        m_nextHail = f.seconds + 0.4;
        for (size_t i = 0; i < m_hailed.size();) if (f.seconds - m_hailed[i].at > 420.0) { m_hailed[i] = m_hailed.back(); m_hailed.pop_back(); } else ++i;
        for (const SoulNear& n : m_city->near_()) {
            if (n.away > 5.5f || n.away < 0.8f || n.phone || !quietAbout(n.soul)) continue;
            const Vec3 to = f.player - n.pos;
            if (std::fabs(wrapPi(std::atan2(to.x, to.z) - n.yaw)) > 1.0f || std::fabs(to.y) > 2.0f) continue;
            if (std::any_of(m_hailed.begin(), m_hailed.end(), [&](const Lately& l) { return l.soul == n.soul; })) continue;
            m_hailed.push_back({ n.soul, f.seconds });
            if (f.talkative) hail(n);
        }
    }
    // The answer to the player, one sentence after another.
    if (m_you.soul >= 0) {
        if (!m_city->nearOf(m_you.soul)) { m_you = You(); return; }
        if (!m_you.say.empty() && f.seconds >= m_you.next) {
            const std::string t = m_you.say.front();
            m_you.say.pop_front();
            speak(m_you.soul, t, ChatTone::Answer, 16.0f);
            m_you.next = f.seconds + say.lasts(t) + 0.1;
        }
    }
}

} // namespace pm
