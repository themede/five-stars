// The player speaks to one of them: what there is to ask, which depends on who it is and on what
// has been said so far, and what they answer, which depends on what they know and on what they
// think of him. See SoulTalk.h.
#include "SoulTalk.h"
#include "FolkBody.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::mix;
using folk::unit;
using O = SoulOn;

bool SoulTalk::has(uint32_t key) const { return m_city && m_city->ready() && m_city->legs.soulOf(key) >= 0 && m_city->nearOf(m_city->legs.soulOf(key)); }

// How much of what they know they would tell this man.
float SoulTalk::open_() const {
    const Soul& s = m_city->souls.at(m_you.soul);
    const SoulYou::Regard r = m_city->you.regard(m_you.soul);
    const SoulFace* f = m_city->you.face(m_you.soul);
    return saturate(0.30f + 0.35f * s.trait(PsyTrait::Sociable) + 0.25f * (s.kind == PsyKind::Gossip ? 1.0f : 0.0f) + 0.5f * (r.trust - 0.2f) + 0.4f * r.good + 0.2f * r.thanks + 0.15f * (f ? f->face : 0.0f)
                    - 0.25f * s.trait(PsyTrait::Nervy) - 0.5f * r.grudge - 0.4f * r.fear - 0.2f * s.anger);
}

void SoulTalk::open(uint32_t key) {
    m_you = You();
    const int i = m_city->legs.soulOf(key);
    if (i < 0) return;
    m_you.soul = i;
    m_you.next = m_f.seconds + 0.2;
    ++counts.yours;
    for (Two& t : m_two) if (t.a == i || t.b == i) t.over = true;
    const SoulNear* n = m_city->nearOf(i);
    const SoulYou::Who w = m_city->you.knows(i, seenNow(), n ? n->away : 2.0f);
    const SoulYou::Regard r = m_city->you.regard(i);
    const Soul& s = m_city->souls.at(i);
    SoulCtx c = ctx(i, kSoulPlayer);
    const bool known = w.by != SoulKnowsBy::Not && w.sure > 0.3f;
    answer(seenNow().armed || (known && r.fear > 0.45f) ? O::YouHelloAfraid : known && r.grudge > 0.35f ? O::YouHelloGrudge : known && r.thanks > 0.3f ? O::YouHelloFond
           : known && w.by >= SoulKnowsBy::Face ? O::YouHelloKnown : s.mood() < 0.0f || s.trait(PsyTrait::Hurried) > 0.8f ? O::YouHelloSour : O::YouHello, c);
    m_city->you.deed(i, SoulDeed::Greeted, 0.6f, &m_city->him());
    items();
}

void SoulTalk::close(bool bye) {
    if (m_you.soul < 0) return;
    if (bye) {
        const std::string t = say.line(O::YouBye, ctx(m_you.soul, kSoulPlayer));
        // Whoever has been listened to for a while thinks the better of one.
        if (m_you.asked >= 3) m_city->you.deed(m_you.soul, SoulDeed::Listened, 0.7f, &m_city->him());
        speak(m_you.soul, t, ChatTone::Answer, 16.0f);
    }
    m_you = You();
}

std::string SoulTalk::title() const {
    if (m_you.soul < 0) return "";
    const Soul& s = m_city->souls.at(m_you.soul);
    if (m_you.page == 1) return "Ask about";
    if (m_you.page == 2) return "Give";
    // A name is known when it has been told.
    const SoulFace* f = m_city->you.face(m_you.soul);
    const std::string trade = s.child() ? (s.woman ? "a girl" : "a boy") : s.trade == SoulTrade::Retired ? (s.woman ? "an old lady" : "an old man") : soulTradeName(s.trade);
    std::string t = m_you.named || (f && f->name) ? s.name() + ", " + trade : trade;
    if (!t.empty()) t[0] = (char)std::toupper((unsigned char)t[0]);
    return t;
}

std::vector<std::string> SoulTalk::rows() const {
    std::vector<std::string> o;
    for (const Item& i : m_you.items) o.push_back(i.text);
    return o;
}

void SoulTalk::items() {
    You& y = m_you;
    y.items.clear();
    if (y.soul < 0) return;
    const Souls& souls = m_city->souls;
    const Soul& s = souls.at(y.soul);
    auto add = [&](Row r, const std::string& t, int arg = -1) { if (y.items.size() < 9) y.items.push_back({ r, t, arg }); };
    if (y.page == 1) {
        if (s.firm >= 0 || s.school >= 0) add(Row::Work, s.school >= 0 ? "School" : "Your work");
        add(Row::Home, "This neighbourhood");
        for (const SoulTie& t : s.ties) if (t.kin == SoulKin::Spouse || t.kin == SoulKin::Child) { add(Row::Kin, "The family"); break; }
        add(Row::Me, "What people say about me");
        for (size_t i = y.people.size(); i-- > 0 && y.items.size() < 7;) if (souls.is(y.people[i])) add(Row::Topic, souls.at(y.people[i]).name(), y.people[i]);
        for (size_t i = y.places.size(); i-- > 0 && y.items.size() < 8;) { std::string t = say.placeName(y.places[i], kSoulNobody, kSoulNobody); if (!t.empty()) { t[0] = (char)std::toupper((unsigned char)t[0]); add(Row::Place, t, y.places[i]); } }
        add(Row::Back, "Something else");
        return;
    }
    if (y.page == 2) {
        for (int d : { 5, 20, 100 }) if (m_f.cash >= d) add(Row::GiveMore, std::to_string(d) + " dollars", d);
        add(Row::Back, "Nothing");
        return;
    }
    add(Row::How, "How are you?");
    add(Row::Off, "Where are you going?");
    add(Row::News, y.news ? "What else is new?" : "What is new round here?");
    add(Row::About, "Ask about...");
    const SoulFace* f = m_city->you.face(y.soul);
    // One asks a witness; one says sorry to whom one has wronged; a name is given once.
    bool street = false;
    for (const SoulBelief& b : m_city->know.of(y.soul)) street |= soulTaleInfo(m_city->know.fact(b.fact).tale).street && souls.now() - m_city->know.fact(b.fact).at < 30.0;
    if (f && (f->grudge > 0.12f || f->fear > 0.3f) && !y.sorry) add(Row::Sorry, "I am sorry");
    else if (street) add(Row::Saw, "Did you see what happened?");
    if (!y.named && !(f && f->name)) add(Row::Name, "Introduce yourself");
    if (m_f.cash >= 5) add(Row::Give, "Give something");
    add(Row::Praise, "Say something kind");
    add(Row::Insult, "Insult");
    if (y.items.size() > 8) y.items.pop_back();
    add(Row::Way, "Ask the way");
}

void SoulTalk::spokenOf(const SoulFact& f) {
    auto note = [](std::vector<int>& l, int i) { if (i < 0) return; l.erase(std::remove(l.begin(), l.end(), i), l.end()); l.push_back(i); if (l.size() > 5) l.erase(l.begin()); };
    note(m_you.people, f.whom); note(m_you.people, f.who);
    note(m_you.places, f.place);
}

void SoulTalk::about(const SoulBelief& b, bool lead) {
    const SoulFact& f = m_city->know.fact(b.fact);
    SoulCtx c = SoulSay::of(f, b, m_you.soul, kSoulPlayer);
    if (lead) answer(O::YouNews, c);
    // He is told it as it is told of anybody, unless they know that it was he.
    if (f.who == kSoulPlayer) {
        const SoulNear* n = m_city->nearOf(m_you.soul);
        const SoulYou::Who w = m_city->you.knows(m_you.soul, seenNow(), n ? n->away : 2.0f);
        if (w.by == SoulKnowsBy::Not || w.sure < 0.3f) c.you = kSoulNobody;
    }
    std::string t = say.line((SoulOn)((int)O::Tale + (int)f.tale), c);
    c.named = true;
    if (f.who != m_you.soul) {
        const bool taste = f.tale >= SoulTale::Shut && f.tale <= SoulTale::BadFood;
        const std::string src = b.from >= 0 ? say.line(O::Src, c) : taste ? "" : b.hands == 0 ? say.line(O::SrcSaw, c) : say.line(O::SrcAir, c);
        if (roll() < 0.7f) t += " " + src;
        if (b.sure < 0.35f) t += roll() < 0.5f ? " If it is true." : " But I would not swear to it.";
    }
    if (!t.empty()) m_you.say.push_back(t);
    if (roll() < 0.35f && m_city->souls.is(f.who)) answer(soulTaleInfo(f.tale).good > 0.15f ? O::JudgeGood : f.who == m_you.soul ? O::JudgeMine : O::Judge, c);
    spokenOf(f);
}

ChatOtherDoes SoulTalk::choose(int n) {
    You& y = m_you;
    if (y.soul < 0 || n < 0 || n >= (int)y.items.size()) return ChatOtherDoes::Stay;
    const Item it = y.items[(size_t)n];
    const Souls& souls = m_city->souls;
    const Soul& s = souls.at(y.soul);
    SoulCtx c = ctx(y.soul, kSoulPlayer);
    const SoulYou::Regard r = m_city->you.regard(y.soul);
    const SoulLegs::Errand* e = m_city->legs.errand(y.soul);
    c.aim = e ? e->aim : s.plan.aim;
    y.say.clear(); y.next = m_f.seconds + 0.25;
    if (it.row == Row::Back) { y.page = 0; items(); return ChatOtherDoes::Stay; }
    if (it.row == Row::About) { y.page = 1; items(); return ChatOtherDoes::Stay; }
    if (it.row == Row::Give) { y.page = 2; items(); return ChatOtherDoes::Stay; }
    if (it.row == Row::Way) return ChatOtherDoes::Way;
    ++y.asked;
    // There is a limit to everybody's time; those who are fond of him have more of it.
    const float patience = 3.0f + 5.0f * s.trait(PsyTrait::Sociable) + 4.0f * std::max(0.0f, r.good) + 3.0f * r.thanks - (e && e->late ? 3.0f : 0.0f) - 3.0f * s.trait(PsyTrait::Hurried);
    const bool gives = it.row == Row::GiveMore || it.row == Row::Sorry;
    auto leave = [&](O on) { speak(y.soul, say.line(on, c), ChatTone::Answer, 16.0f); return ChatOtherDoes::Leave; };
    if (r.fear > 0.6f && !gives) return leave(O::YouAfraid);
    if (y.asked > (int)patience && it.row != Row::Insult && !gives) return leave(c.aim == SoulAim::None ? O::YouBye : O::YouEnough);
    switch (it.row) {
    case Row::How: {
        if (r.grudge > 0.5f) { answer(O::YouHelloSour, c); break; }
        answer(O::YouFine, c);
        const std::string t = isHow(y.soul, kSoulPlayer, true);
        if (!t.empty()) y.say.push_back(t);
        // Why: the heaviest thing of the last days, to somebody they would tell it.
        const SoulBelief* own = nullptr;
        for (const SoulBelief& b : m_city->know.of(y.soul)) if (m_city->know.fact(b.fact).who == y.soul && souls.now() - m_city->know.fact(b.fact).at < 90.0) own = &b;
        if (own && open_() > 0.45f && !(y.hadNews & 1)) { y.hadNews |= 1; const SoulBelief b = *own; about(b, false); }
        break;
    }
    case Row::Off:
        if (r.grudge > 0.4f || (open_() < 0.2f && roll() < 0.6f)) answer(O::YouNotTell, c);
        else if (c.aim == SoulAim::None) answer(O::YouLocal, c);
        else {
            answer(O::YouOff, c);
            if (e && souls.is(e->who) && e->who != y.soul) { y.people.push_back(e->who); }
            if (e && e->late) answer(O::OffLate, c);
        }
        break;
    case Row::News: {
        if (open_() < 0.28f) { answer(O::YouNotTell, c); break; }
        // The thing they are fullest of that he has not heard from them yet.
        int best = -1; float most = 0.03f;
        const std::vector<SoulBelief>& l = m_city->know.of(y.soul);
        for (size_t i = 0; i < l.size(); ++i) {
            const SoulFact& f = m_city->know.fact(l[i].fact);
            if (l[i].fact < 0 || std::find(y.told.begin(), y.told.end(), f.root) != y.told.end()) continue;
            // Of one's own people one does not speak to strangers.
            const SoulTie* t = souls.is(f.who) ? souls.tie(y.soul, f.who) : nullptr;
            const float shy = f.who == y.soul ? 0.2f : t && t->like > 0.4f && soulTaleInfo(f.tale).good < 0.0f ? open_() : 1.0f;
            const float w = (0.15f + m_city->know.heat(l[i])) * (0.4f + 0.6f * l[i].sure) * shy * (soulTaleInfo(f.tale).street ? 1.4f : 1.0f);
            if (w > most) { most = w; best = (int)i; }
        }
        if (best < 0) { answer(O::YouNoNews, c); break; }
        const SoulBelief b = l[(size_t)best];
        y.told.push_back(m_city->know.fact(b.fact).root);
        about(b, y.news == 0);
        ++y.news;
        break;
    }
    case Row::Name:
        m_city->you.learnsName(y.soul);
        y.named = true;
        answer(r.grudge > 0.4f ? O::YouHelloSour : O::YouName, c);
        break;
    case Row::Saw: {
        const SoulBelief* b = nullptr;
        for (const SoulBelief& k : m_city->know.of(y.soul)) { const SoulFact& f = m_city->know.fact(k.fact); if (soulTaleInfo(f.tale).street && (!b || f.at > m_city->know.fact(b->fact).at)) b = &k; }
        if (!b) { answer(O::YouSawNot, c); break; }
        const SoulBelief k = *b;
        const bool his = m_city->know.fact(k.fact).who == kSoulPlayer;
        const SoulSight* w = m_city->witness.of(y.soul, -1, 30.0);
        if (k.hands > 0) { answer(O::YouSawNot, c); about(k, false); }
        else if (his && (r.fear > 0.3f || r.grudge > 0.3f)) { answer(O::YouSawFraid, c); m_city->you.deed(y.soul, SoulDeed::Frightened, 0.5f, &m_city->him()); }
        else { answer(O::YouSaw, c); about(k, false); }
        if (w && w->state == SoulSight::Told && r.good > -0.1f) { c.extra = w->looks.coat >= 0 ? soulCoatName(w->looks.coat) : "coat"; answer(O::YouAsked, c); }
        break;
    }
    case Row::Sorry: {
        y.sorry = true;
        const SoulFace* f = m_city->you.face(y.soul);
        const float hurt = f ? std::max(f->grudge, 0.6f * f->fear) : 0.0f;
        if (hurt < 0.1f) { answer(O::YouSorryWhat, c); break; }
        if (f->why >= 0) c.extra = didToYou(soulDeedInfo((SoulDeed)f->why).did, false);
        if (roll() < 0.35f + 0.5f * s.trait(PsyTrait::Kind) - 0.8f * std::max(0.0f, hurt - 0.35f) - 0.2f * s.trait(PsyTrait::Stubborn)) { m_city->you.forgives(y.soul, 0.6f); answer(O::YouSorryYes, c); }
        else { m_city->you.forgives(y.soul, 0.15f); answer(c.extra.empty() ? O::YouHelloSour : O::YouSorryNo, c); }
        break;
    }
    case Row::Praise:
        m_city->you.deed(y.soul, SoulDeed::Praised, y.asked > 1 ? 0.8f : 1.0f, &m_city->him());
        c.at = souls.now() - 200.0 - 300.0 * unit(s.seed, 77);
        answer(r.grudge > 0.3f || s.mood() < -0.1f || s.trait(PsyTrait::Nervy) > 0.8f ? O::YouPraiseSour : O::YouPraise, c);
        break;
    case Row::Insult:
        m_city->you.deed(y.soul, SoulDeed::Insulted, 1.0f, &m_city->him());
        return leave(O::YouInsult);
    case Row::GiveMore: {
        m_cash += it.arg;
        m_f.cash -= it.arg;
        const float need = clampf(60.0f / (s.money + 20.0f), 0.3f, 2.0f);
        m_city->souls.earns(y.soul, (float)it.arg);
        m_city->you.deed(y.soul, SoulDeed::Gift, clampf(0.25f + (float)it.arg / 60.0f * need, 0.3f, 1.6f), &m_city->him());
        if (r.grudge > 0.1f) m_city->you.forgives(y.soul, clampf((float)it.arg / 80.0f, 0.1f, 0.8f));
        c.extra = "gave me " + soulMoney((float)it.arg);
        // It gets about, as everything does.
        const int f = m_city->know.fact(SoulTale::Kind, kSoulPlayer, y.soul, e ? e->from : -1, clampf(0.15f + (float)it.arg / 150.0f, 0.15f, 0.8f), (float)it.arg);
        m_city->know.see(y.soul, f, 1.0f);
        answer(O::YouThanks, c);
        y.page = 0;
        break;
    }
    case Row::Work: {
        c.place = s.school >= 0 ? s.school : s.firm >= 0 ? souls.firms()[(size_t)s.firm].place : -1;
        c.extra = soulTradeName(s.trade); c.plain = true;
        if (!c.extra.empty() && s.firm >= 0) c.extra = (std::string("aeiou").find(c.extra[0]) != std::string::npos ? "an " : "a ") + c.extra;
        if (s.school < 0) answer(O::YouJob, c);
        answer(s.lateDays > 1 || s.anger > 0.4f ? O::WorkBad : O::Work, c);
        y.places.push_back(c.place);
        if (s.firm >= 0 && souls.is(souls.firms()[(size_t)s.firm].boss) && souls.firms()[(size_t)s.firm].boss != y.soul) y.people.push_back(souls.firms()[(size_t)s.firm].boss);
        break;
    }
    case Row::Home: {
        answer(O::YouLocal, c);
        // Where to go and where not to, as they believe it.
        const SoulBelief* b = nullptr;
        for (const SoulBelief& k : m_city->know.of(y.soul)) { const SoulTale t = m_city->know.fact(k.fact).tale; if (t == SoulTale::GoodFood || t == SoulTale::BadFood || t == SoulTale::Danger || t == SoulTale::Shut) b = &k; }
        if (b) { const SoulBelief k = *b; about(k, false); }
        else if (m_city->nearOf(y.soul)) {
            const int p = souls.ground().nearest(MindPlace::Eatery, m_city->nearOf(y.soul)->pos, 260.0f);
            if (p >= 0) { c.place = p; answer(O::YouAdvice, c); y.places.push_back(p); }
        }
        const float q = m_city->you.quarter(m_f.player);
        if (q < -0.15f && roll() < 0.6f) answer(O::YouRumour, c);
        break;
    }
    case Row::Kin: {
        for (const SoulTie& t : s.ties) if (t.kin == SoulKin::Spouse || (t.kin == SoulKin::Child && !t.sore)) { y.people.push_back(t.who); if (y.people.size() > 5) y.people.erase(y.people.begin()); }
        bool kid = false;
        for (const SoulTie& t : s.ties) kid |= t.kin == SoulKin::Child && souls.at(t.who).child();
        if (open_() < 0.25f) { answer(O::YouNotTell, c); break; }
        if (kid) answer(O::Kids, c);
        else { const SoulTie* m = nullptr; for (const SoulTie& t : s.ties) if (t.kin == SoulKin::Spouse) m = &t; if (m) { const std::string n2 = souls.at(m->who).first; y.say.push_back(m->sore > 0.3f ? "We are not talking just now, " + n2 + " and I. It will pass." : m->like > 0.5f ? n2 + " is well. I got lucky there." : n2 + "? Well. One gets used to a person."); } else answer(O::FineSo, c); }
        break;
    }
    case Row::Me: {
        const SoulNear* n2 = m_city->nearOf(y.soul);
        const SoulYou::Who w = m_city->you.knows(y.soul, seenNow(), n2 ? n2->away : 2.0f);
        const SoulBelief* b = m_city->know.about(y.soul, kSoulPlayer);
        if (w.by == SoulKnowsBy::Not) { answer(O::YouKnowNot, c); if (b && open_() > 0.3f) { const SoulBelief k = *b; about(k, false); } break; }
        if (!b) { answer(r.good > 0.15f ? O::YouHelloFond : O::YouNoNews, c); break; }
        const SoulBelief k = *b;
        c.from = k.from; c.place = m_city->know.fact(k.fact).place;
        answer(O::YouRumour, c);
        about(k, false);
        break;
    }
    case Row::Topic: {
        c.who = it.arg;
        const SoulTie* t = souls.tie(y.soul, it.arg);
        const SoulBelief* b = m_city->know.about(y.soul, it.arg);
        if (!t && !b) { answer(O::YouKnowNot, c); break; }
        if (!b || !(y.hadNews & 2)) answer(O::YouKnow, c);
        if (t && soulFamily(t->kin) && open_() < 0.35f) { answer(O::YouNotTell, c); break; }
        if (t) {
            const Soul& o = souls.at(it.arg);
            const std::string he = o.woman ? "She" : "He", kin = soulKinName(t->kin);
            std::string l;
            if (soulFamily(t->kin)) l = he + " is my " + kin + ".";
            else if (t->owes > 8.0f) l = he + " owes me " + soulMoney(t->owes) + ". That is what I know.";
            else if (t->sore > 0.3f) l = "We do not speak at the moment.";
            else if (t->like > 0.45f) l = roll() < 0.5f ? he + " is a friend. You can rely on " + (o.woman ? "her." : "him.") : "I like " + std::string(o.woman ? "her" : "him") + ". Not everybody does.";
            else if (t->like < -0.1f) l = roll() < 0.5f ? "I would rather not. We do not get on." : he + " and I say good day, and that is one word too many.";
            else l = o.firm >= 0 && roll() < 0.6f ? he + " works at " + say.placeName(souls.firms()[(size_t)o.firm].place, y.soul, -1) + "." : "I see " + std::string(o.woman ? "her" : "him") + " about.";
            y.say.push_back(l);
        }
        if (b) { const SoulBelief k = *b; about(k, false); y.hadNews |= 2; }
        break;
    }
    case Row::Place: {
        c.place = it.arg;
        if (it.arg < 0) break;
        const float bad = m_city->know.shuns(y.soul, it.arg);
        const SoulBelief* b = nullptr;
        for (const SoulBelief& k : m_city->know.of(y.soul)) if (m_city->know.fact(k.fact).place == it.arg) b = &k;
        if (b) { const SoulBelief k = *b; about(k, false); }
        else y.say.push_back(!souls.open(it.arg, souls.now()) && souls.firmAt(it.arg) >= 0 ? "It is shut now, I think." : bad > 0.2f ? "I do not go there." : "It is there. People go in, people come out.");
        break;
    }
    default: break;
    }
    // Some have had news in it that one can ask after.
    y.people.erase(std::remove_if(y.people.begin(), y.people.end(), [&](int i) { return !souls.is(i) || i == y.soul; }), y.people.end());
    std::vector<int> once;
    for (int i : y.people) if (std::find(once.begin(), once.end(), i) == once.end()) once.push_back(i);
    y.people = once;
    items();
    return ChatOtherDoes::Stay;
}

bool SoulTalk::back() {
    if (m_you.page == 0) return false;
    m_you.page = 0;
    items();
    return true;
}

} // namespace pm
