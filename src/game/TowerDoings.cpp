// See TowerDoings.h.
#include "TowerDoings.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pm {
namespace {
constexpr int kWho = 100;                    // pages of the doings: a hundred and the act
float part(uint32_t a) { a ^= a >> 15; a *= 0x85EBCA77u; a ^= a >> 13; return (float)(a >> 8) / 16777216.0f; }
std::string money(int n) { char s[24]; std::snprintf(s, sizeof s, "$%d", n); return s; }
int ware(int id) { return id == 20 ? 6 : id == 21 ? 7 : std::min(5, std::max(0, id)); }
bool lodging(int tower) { const TowerKind k = towers()[(size_t)tower].kind; return k == TowerKind::GrandHotel || k == TowerKind::CheapHotel; }
}

void TowerDoings::moment(const char* text, float seconds, const char* after, float health, int cash) {
    m_kind = Kind::Moment; m_text = text; m_after = after; m_time = 0; m_whole = seconds; m_health = health; m_cash = cash;
}
void TowerDoings::hand(const char* text, int rounds, float speed, float wide, int each) {
    m_kind = Kind::Hand; m_text = text; m_rounds = rounds; m_round = m_hits = 0; m_speed = speed; m_wide = wide; m_each = each;
    m_mark = 0; m_at = .62f; m_time = 0; m_flash = 0;
}
void TowerDoings::leave() {
    if (m_kind == Kind::Page && m_act == TowerAct::Trade) {     // the desk is cleared at the day's price
        int got = 0;
        for (int i = 0; i < (int)m_market.all.size(); ++i) got += m_market.sell(i);
        if (got) { m_did.cash += got; m_did.notes.push_back("Your shares are sold for " + money(got) + "."); }
    }
    m_kind = Kind::None;
    m_view = false;
}

bool TowerDoings::safeOn(const TowerFloor& s, int day, int code[3]) const {
    for (const TowerDo& d : s.s->dos) if (d.act == TowerAct::Safe) {
        TowerSafe q;
        q.make((uint32_t)(s.tower * 7919 + s.number * 131 + ((int)d.act * 64 + d.room) * 17 + day * 977 + 3));      // as place() has it
        for (int i = 0; i < 3; ++i) code[i] = q.code[i];
        return true;
    }
    return false;
}

bool TowerDoings::offer(char* line, size_t n) const {
    if (m_aboard) { std::snprintf(line, n, "F  up, down or out"); return true; }
    if (m_kind == Kind::Hand) { std::snprintf(line, n, "F  now!"); return true; }
    if (m_kind != Kind::None) return false;
    if (m_foam > 0 && m_near < 0) { std::snprintf(line, n, "hold F to spray   %.0f s left", m_foam); return true; }
    if (m_near < 0) return false;
    std::snprintf(line, n, "F  %s", m_copy.name);
    return true;
}

// ---------------------------------------------------------------- the pages ---
void TowerDoings::desk(TowerPage& page, TowerAccess& access) {
    const TowerAt& t = towers()[(size_t)m_in.tower];
    const std::vector<TowerStoreyPlan>& all = towerPlans(m_in.tower);
    std::vector<TowerLine> l;
    std::string body;
    const bool night = m_in.hour < 7.5f || m_in.hour >= 19;
    if (access.banned(m_in.tower, m_in.day)) {
        body = "\"You were shown out this morning. Come back another day.\"";
        l.push_back({ 900, "Leave it", "" });
    } else if (lodging(m_in.tower)) {
        int storey; std::string number;
        const bool grand = t.kind == TowerKind::GrandHotel;
        if (access.myRoom(m_in.tower, m_in.day, storey, number)) {
            body = "\"Good " + std::string(night ? "evening" : "day") + ". Your room is " + (number.empty() ? "being made up" : number) + ", on the " + all[(size_t)storey].name + ".\"";
            l.push_back({ 900, "Thank you", "" });
        } else {
            body = grand ? "\"Welcome to the Aldergate. We have a few rooms left.\"" : "\"Cash. No cooking. No birds, there is one already.\"";
            l.push_back({ 700, grand ? "A room to the back" : "A room", money(grand ? 120 : 25), m_in.cash >= (grand ? 120 : 25) });
            l.push_back({ 701, grand ? "A room high up, with the view" : "A room with a window that opens", money(grand ? 260 : 35), m_in.cash >= (grand ? 260 : 35) });
            l.push_back({ 900, "Not tonight", "" });
        }
    } else if (t.kind == TowerKind::GrandFlats || t.kind == TowerKind::PlainFlats) {
        body = "\"And who are we visiting?\"";
        for (int i = 1; i + 1 < (int)all.size(); i += std::max(1, (int)all.size() / 9)) l.push_back({ i, std::string("Somebody on the ") + all[(size_t)i].name, all[(size_t)i].tenant });
        l.push_back({ 900, "Nobody", "" });
    } else {
        body = night ? "\"They have all gone home. Unless it is worth my while.\"" : "\"Name? And whom do you want to see?\"";
        if (night) l.push_back({ 800, "Make it worth his while", money(40), m_in.cash >= 40 });
        else for (int i = 1; i + 1 < (int)all.size(); ++i) if (all[(size_t)i].zone == TowerZone::Visitors || (all[(size_t)i].zone == TowerZone::Staff && i % 4 == 0)) l.push_back({ i, all[(size_t)i].tenant[0] ? all[(size_t)i].tenant : all[(size_t)i].name, all[(size_t)i].name });
        if (!night) l.push_back({ 801, "Ask for a day's work", "" });
        l.push_back({ 900, "Nobody", "" });
    }
    page.open(kWho + (int)TowerAct::Desk, t.name, "The front desk", std::move(l));
    page.text(body);
}

void TowerDoings::vend(TowerPage& page, int id) {
    struct Ware { const char* name; int price; float health; };
    static const Ware food[] = { { "Peanuts", 1, 2 }, { "A sandwich of yesterday", 3, 6 }, { "Chocolate", 2, 4 } };
    static const Ware drink[] = { { "Cherry fizz", 2, 3 }, { "Plain water", 1, 2 }, { "Something green", 2, 4 } };
    static const Ware kiosk[] = { { "The Ledgerman, morning edition", 1, 0 }, { "Mints", 1, 1 }, { "A cigar for somebody else", 4, 0 } };
    static const Ware tray[] = { { "Soup and bread", 5, 14 }, { "Hash with an egg", 7, 20 }, { "Pie", 4, 10 }, { "Coffee", 1, 3 } };
    static const Ware tobacco[] = { { "Matches", 1, 0 }, { "Liquorice", 1, 2 } };
    static const Ware counter[] = { { "Coffee and a roll", 3, 7 }, { "Two eggs any way", 6, 16 }, { "The special. Do not ask", 5, 12 } };
    static const Ware flowers[] = { { "Carnations", 6, 0 }, { "Something yellow", 4, 0 }, { "Grapes", 5, 5 } };
    static const Ware drugs[] = { { "Plasters", 4, 12 }, { "Cough drops", 2, 3 }, { "A bottle of tonic", 12, 30 } };
    static const struct { const Ware* w; int n; const char* title; } all[] = { { food, 3, "The machine hums" }, { drink, 3, "The machine hums, coldly" }, { kiosk, 3, "The newsstand" }, { tray, 4, "Today" }, { tobacco, 2, "Tobacco and matches" }, { counter, 3, "At the counter" }, { flowers, 3, "Flowers" }, { drugs, 3, "The pharmacy" } };
    const auto& a = all[(size_t)ware(id)];
    std::vector<TowerLine> l;
    for (int i = 0; i < a.n; ++i) l.push_back({ i, a.w[i].name, money(a.w[i].price), m_in.cash + m_did.cash >= a.w[i].price });
    page.open(kWho + (int)TowerAct::Vend, a.title, "", std::move(l));
}

void TowerDoings::computer(TowerPage& page, int id) {
    if (id == 900) {                                            // the guards' screens: where people are
        page.open(kWho + (int)TowerAct::Computer, "The watch room", towers()[(size_t)m_in.tower].name, { { 0, "Next screen", "" }, { 1, "Switch the bell off", "" }, { 9, "Leave", "" } });
        page.text("Six grey pictures of corridors. Nobody in any of them looks up.");
        return;
    }
    std::vector<TowerLine> l{ { 2, "Read the letters", "3 new" }, { 3, "Look for something worth money", "" }, { 4, "Who is on which floor", "" }, { 9, "Leave", "" } };
    page.open(kWho + (int)TowerAct::Computer, "WELCOME BACK", "The password is on a note under the keyboard", std::move(l));
}

void TowerDoings::market(TowerPage& page) {
    if (m_marketDay != m_in.day) { m_market.make(place(41)); m_marketDay = m_in.day; }
    std::vector<TowerLine> l;
    for (int i = 0; i < (int)m_market.all.size(); ++i) {
        const TowerMarket::Share& s = m_market.all[(size_t)i];
        char note[64];
        if (s.own) std::snprintf(note, sizeof note, "%6.2f   %d for %d", s.price, s.own, (int)(s.price * (float)s.own * .99f)); else std::snprintf(note, sizeof note, "%6.2f", s.price);
        l.push_back({ i, std::string("Buy ten  ") + s.name, note, m_in.cash >= (int)(s.price * 10.2f), s.own > 0 });
        if (s.own) l.push_back({ 20 + i, std::string("Sell all  ") + s.name, money((int)(s.price * (float)s.own * .99f) - s.paid) });
    }
    if (page.who() != kWho + (int)TowerAct::Trade) page.open(kWho + (int)TowerAct::Trade, "A dealer's desk", "Lots of ten. A hundredth to the house", l); else page.lines(l);
    page.text("TAPE   " + m_market.tape);
}

void TowerDoings::mail(TowerPage& page) {
    if (m_mail.done()) {
        const int pay = m_mail.good * 4;
        page.close(); m_kind = Kind::None;
        m_did.cash += pay;
        char s[96];
        std::snprintf(s, sizeof s, "%d of %d letters in the right holes. %s.", m_mail.good, (int)m_mail.sack.size(), money(pay).c_str());
        m_did.notes.push_back(s);
        return;
    }
    const TowerMail::Letter& k = m_mail.sack[m_mail.at];
    const std::vector<TowerStoreyPlan>& all = towerPlans(m_in.tower);
    std::vector<TowerLine> l;
    for (int i = 0; i < 4; ++i) l.push_back({ i, all[(size_t)k.offer[i]].name, "" });
    char head[48];
    std::snprintf(head, sizeof head, "Letter %d of %d", (int)m_mail.at + 1, (int)m_mail.sack.size());
    page.open(kWho + (int)TowerAct::Sort, "The mail room", head, std::move(l));
    page.text("The envelope says:\n\n" + k.to + "\n\nWho sits where is on the board in the lobby.");
}

void TowerDoings::safe(TowerPage& page) {
    std::vector<TowerLine> l;
    for (int i = 0; i < 6; ++i) { char s[8]; std::snprintf(s, sizeof s, "%d", i); l.push_back({ i, s, "" }); }
    char dial[64];
    std::snprintf(dial, sizeof dial, "%s %s %s", m_dialAt > 0 ? std::to_string(m_dial[0]).c_str() : "-", m_dialAt > 1 ? std::to_string(m_dial[1]).c_str() : "-", "-");
    char head[64];
    std::snprintf(head, sizeof head, "Three figures, 0 to 5.  %d tries left", TowerSafe::kTries - m_safe.tried);
    page.open(kWho + (int)TowerAct::Safe, "The safe", head, std::move(l));
    page.columns(6);
    page.text(m_safe.log + "\nThe dial:   " + dial);
}

void TowerDoings::story(TowerPage& page) {
    std::vector<TowerLine> l;
    for (int i = 0; i < (int)m_story.notes.size(); ++i) l.push_back({ i, m_story.notes[(size_t)i].text, "", !m_story.notes[(size_t)i].used, m_story.notes[(size_t)i].used });
    char head[48];
    std::snprintf(head, sizeof head, "%d of three chosen", m_story.used);
    page.open(kWho + (int)TowerAct::Write, "Copy for the next edition", head, std::move(l));
    page.text("Notes from the street, as they were telephoned in. Some of it has happened. Choose three.");
}
void TowerDoings::lawCase(TowerPage& page) {
    std::string body = m_case.about + "\n\n";
    std::vector<TowerLine> l;
    for (int i = 0; i < (int)m_case.said.size(); ++i) {
        body += m_case.said[(size_t)i] + "\n\n";
        l.push_back({ i, m_case.said[(size_t)i].substr(0, m_case.said[(size_t)i].find(':')) + " is lying", "" });
    }
    page.open(kWho + (int)TowerAct::Brief, m_case.title, "Four statements", std::move(l));
    page.text(body);
}
void TowerDoings::order(TowerPage& page) {
    std::vector<TowerLine> l;
    char head[64];
    std::snprintf(head, sizeof head, "Order %d of 4.  %d on the pass", m_orders + 1, (int)m_order.at);
    if (m_show > 0) l.push_back({ 50, "Yes, chef", "" });
    else for (int i = 0; i < TowerOrder::kDishes; ++i) l.push_back({ i, TowerOrder::dish(i), "" });
    page.open(kWho + (int)TowerAct::Cook, "The hot plates", head, std::move(l));
    if (m_show <= 0) page.columns(3);
    page.text(m_show > 0 ? "\"" + m_order.called() + "\"" : "In the order they were called.");
}
void TowerDoings::service(TowerPage& page) {
    page.open(kWho + (int)TowerAct::Service, "Room service", "\"Kitchen.\"", {
        { 0, "A club sandwich", money(14), m_in.cash >= 14 }, { 1, "Oysters, a dozen", money(38), m_in.cash >= 38 }, { 2, "Coffee for one", money(5), m_in.cash >= 5 }, { 9, "Nothing. Wrong number", "" } });
}
void TowerDoings::sights(TowerPage& page) {
    std::vector<TowerLine> l;
    const TowerAt& me = towers()[(size_t)m_in.tower];
    // The other towers, by how far they are; then the four quarters of the sky.
    std::vector<std::pair<float, int>> by;
    for (int i = 0; i < kTowers; ++i) if (i != m_in.tower && towers()[(size_t)i].found) by.push_back({ lengthXZ(towers()[(size_t)i].plan.o - me.plan.o), i });
    std::sort(by.begin(), by.end());
    for (size_t i = 0; i < by.size() && i < 6; ++i) { char d[24]; std::snprintf(d, sizeof d, "%.0f m", by[i].first); l.push_back({ by[i].second, towers()[(size_t)by[i].second].name, d }); }
    static const char* const quarter[] = { "North, uptown", "East, over the river", "South, the harbour", "West" };
    for (int i = 0; i < 4; ++i) l.push_back({ 40 + i, quarter[i], "" });
    page.open(kWho + (int)TowerAct::Telescope, "The telescope", "A coin's worth of the city", std::move(l));
    page.columns(2);
}
void TowerDoings::read(TowerPage& page, const TowerDo& d) {
    const int id = d.id;
    if (const char* leaf = towerLeaf(d.name, place(id))) {
        page.open(kWho + (int)TowerAct::Read, "", towers()[(size_t)m_in.tower].name, { { 9, "Put it back", "" } });
        page.text(leaf);
        return;
    }
    page.open(kWho + (int)TowerAct::Read, id == 1 ? "TENANTS" : id >= 200 && id < 300 ? "On the board" : id >= 300 ? "" : "Lying on top", towers()[(size_t)m_in.tower].name, { { 9, "Put it back", "" } });
    page.text(towerWords(m_in.tower, m_in.storey, id, place(id)));
}

// ------------------------------------------------------------ doors and bells ---
void TowerDoings::knock(const TowerDo& d, TowerStore& store, TowerFolk& folk, TowerAccess& access) {
    const TowerFloor* s = store.get(m_in.tower, m_in.storey);
    if (!s) return;
    // Whoever is behind it answers in their own way; behind some doors there is nobody.
    int door = m_door;
    if (door < 0) for (size_t i = 0; i < s->s->doors.size(); ++i) if (s->s->doors[i].room == d.room && lengthXZ(s->s->doors[i].middle() - m_in.player) < 2.6f) door = (int)i;
    const TowerOne* who = nullptr;
    const Vec3 beyond = door >= 0 ? s->s->doors[(size_t)door].middle() + s->s->doors[(size_t)door].into * 2.0f : m_in.player;
    for (const TowerOne& o : folk.all())
        if (o.tower == m_in.tower && o.storey == m_in.storey && o.car < 0 && ((door >= 0 && s->s->roomAt(o.pos + Vec3(0, .5f, 0)) == s->s->doors[(size_t)door].room) || lengthXZ(o.pos - beyond) < 5.0f))
            if (s->s->roomAt(o.pos + Vec3(0, .5f, 0)) != m_in.room && (!who || lengthXZ(o.pos - beyond) < lengthXZ(who->pos - beyond))) who = &o;
    if (!who) { m_did.notes.push_back("Nobody. A clock, and nobody."); return; }
    TowerOne* o = folk.find(who->id);
    const bool night = m_in.hour >= 22 || m_in.hour < 7;
    const uint32_t dice = o->seed * 31u + (uint32_t)m_in.day * 977u;
    static const char* const no[] = { "Who is it? ... No, thank you.", "We gave last week.", "He is not here. He was never here.", "Leave it outside.", "Wrong door." };
    static const char* const late[] = { "Do you know what time it is?", "Go away or I call down.", "Harold? ... You are not Harold." };
    static const char* const yes[] = { "It is open. Come in.", "Oh good, you are the man about the tap.", "Come in, come in, mind the cat.", "Yes, yes. Sit anywhere." };
    if (night) { folk.say(*o, late[dice % 3], 3.5f); access.crime(.10f); return; }
    if (part(dice) < .45f && door >= 0) { folk.say(*o, yes[dice % 4], 3.5f); access.unlock(m_in.tower, m_in.storey, door); m_did.notes.push_back("The lock turns from inside."); }
    else folk.say(*o, no[dice % 5], 3.5f);
}

// --------------------------------------------------------------- what F begins ---
void TowerDoings::begin(const TowerDo& d, const TowerDoingFeed& f, TowerStore& store, TowerFolk& folk, TowerAccess& access, TowerAlarm& alarm, TowerPage& page) {
    m_act = d.act; m_id = d.id;
    const bool night = f.hour >= 20 || f.hour < 7;
    const uint32_t once = place((int)d.act * 64 + d.room);
    const bool before = std::find(m_done.begin(), m_done.end(), once) != m_done.end();
    const TowerKind kind = towers()[(size_t)f.tower].kind;
    // What has an outcome of its own comes first; the rest goes by what sort of thing it is.
    m_deed = towerDeed(d.name);
    if (m_deed) {
        const TowerDeed& q = *m_deed;
        if (q.hand) { hand(q.doing ? q.doing : q.prompt, (int)q.length, 1.0f, .18f, q.cash); return; }
        if (q.cash < 0 && f.cash < -q.cash) { m_did.notes.push_back("That is " + money(-q.cash) + ", and you have not got it."); return; }
        if (q.cash > 0 && before) { m_did.notes.push_back("Once a day is enough for that."); return; }
        if (q.cash > 0) m_done.push_back(once);
        moment(q.doing ? q.doing : q.prompt, q.length, q.good, q.health, q.cash);
        return;
    }
    bool paged = true;
    switch (d.act) {
    case TowerAct::Read: read(page, d); break;
    case TowerAct::Desk: desk(page, access); break;
    case TowerAct::Vend: vend(page, d.id); break;
    case TowerAct::Computer: computer(page, d.id); break;
    case TowerAct::Trade:
        if (f.hour < 9 || f.hour > 17.5f) { m_did.notes.push_back("The market is shut. The screens show fish."); return; }
        market(page); break;
    case TowerAct::Sort:
        if (d.id == 1) { moment("Carrying parcels up", 7, "Nine parcels, one of them ticking. It was a clock. $12.", 0, 12); paged = false; break; }
        m_mail.make(f.tower, once + (uint32_t)f.seconds, 8); mail(page); break;
    case TowerAct::Safe:
        if (before) { m_did.notes.push_back("It has been opened today, and it was you."); return; }
        m_safe.make(once); m_dialAt = 0; safe(page); break;
    case TowerAct::Write:
        if (before) { m_did.notes.push_back("\"One front page a day,\" says the desk."); return; }
        m_story.make(once, f.news); story(page); break;
    case TowerAct::Brief: m_case.make(once + (uint32_t)f.seconds); lawCase(page); break;
    case TowerAct::Cook: m_orders = m_served = 0; m_show = 5; m_order.make(once + (uint32_t)f.seconds, 3); order(page); break;
    case TowerAct::Service: service(page); break;
    case TowerAct::Telescope: sights(page); break;
    default: paged = false; break;
    }
    if (paged) { m_kind = Kind::Page; return; }
    switch (d.act) {
    case TowerAct::Sort: break;
    case TowerAct::Coffee: moment("Pouring", 2.6f, "Hot, black, and older than the morning.", 3); break;
    case TowerAct::Copier: moment("The copier thinks", 4, part(once + (uint32_t)f.seconds) < .3f ? "It has eaten the page. A light says: SEE TRAY TWO. There is no tray two." : "Forty copies of your own hand. They are quite good."); break;
    case TowerAct::Wash: moment(d.id == 1 ? "Drinking" : "Washing", 2.4f, d.id == 1 ? "Cold, with a taste of pipe." : "Clean, for this town.", d.id == 1 ? 1.5f : 1); break;
    case TowerAct::Water: moment("Watering", 3, "It stands up a little straighter."); break;
    case TowerAct::Bath: moment("In the water", 8, "You could stay in there for a week.", 12); break;
    case TowerAct::Shoes:
        if (f.cash < 3) { m_did.notes.push_back("Three dollars, says the man with the brushes."); return; }
        moment("Brush, spit, brush", 6, "You can see the ceiling in them.", 2, -3); break;
    case TowerAct::Bed: {
        // The door is asked, not the bed: whose room is this?
        bool mine = access.mayBe(f.tower, f.storey, d.room, TowerZone::Private, f.day);
        const TowerFloor* s = store.get(f.tower, f.storey);
        if (s) for (size_t i = 0; i < s->s->doors.size(); ++i) if (s->s->doors[i].room == d.room) mine = mine || access.hasKey(f.tower, f.storey, (int)i, f.day);
        if (!mine) { moment("Lying down, shoes and all", 4, "It is somebody's. The pillow says so.", 2); access.crime(.25f); break; }
        m_did.hours = night ? std::fmod(31.0f - f.hour, 24.0f) : 3.0f;
        moment("Sleeping", 3, night ? "Seven o'clock, says the telephone by the bed." : "Three hours gone, and the light has moved.", 60);
        break;
    }
    case TowerAct::Bell: case TowerAct::Knock: m_kind = Kind::None; knock(d, store, folk, access); break;
    case TowerAct::Breaker:
        if (d.id != 0) { moment(d.name, 3, "A click, a hum, and a lamp that says ON."); break; }
        if (alarm.dark(f.tower)) { alarm.restore(); m_did.notes.push_back("It goes home with a bang. The building hums again."); }
        else { alarm.cut(f.tower, 120); access.crime(.6f); m_did.notes.push_back("Thirty floors go dark at once. Somewhere a lift stops."); }
        break;
    case TowerAct::AlarmPull:
        if (alarm.ringing(f.tower)) { m_did.notes.push_back("It is ringing already."); break; }
        alarm.bell(f.tower, "pulled"); if (!alarm.burning()) access.crime(.5f);
        break;
    case TowerAct::Extinguisher: m_foam = 14; m_did.notes.push_back("The extinguisher. Fourteen seconds of it: hold F."); break;
    case TowerAct::Treat: {
        // What only looks into him costs nothing and mends nothing; the rest is below.
        static const struct { int id; const char *doing, *said; } look[] = {
            { 1, "Reading the card, smallest line first", "\"E,\" you say. It was a door handle. Your eyes are fine; it is the letters." },
            { 3, "Open wide", "\"You grind them,\" says the dentist. \"Who is it that you dislike?\"" },
            { 4, "Look the other way", "One small glass of you, labelled and taken off on a trolley. You get a biscuit." },
            { 7, "Raise a hand when you hear it", "You hear all of them, and one that was not played." },
            { 8, "The table slides", "\"Nothing in there that should not be. A coin, perhaps.\"" },
            { 9, "It knocks like a neighbour", "Twenty minutes of knocking in twelve seconds. They keep your keys for a while." },
            { 12, "Breathe in. Hold it", "Your own ribs, all of them, grey on black. You look thinner in there." },
            { 13, "Cold jelly", "\"That is your heart. It is where we left it.\"" },
        };
        bool only = false;
        for (const auto& q : look) if (q.id == d.id && (d.id != 3 || f.health >= 99)) { moment(q.doing, 6, q.said, 1); only = true; }
        if (only) break;
        if (d.id == 14) { hand("Pass him what he asks for", 7, .9f, .17f, 9); break; }
        if (d.id == 15) { moment("Tweezers", 4, "A splinter as long as the story you will make of it.", 3); break; }
        if (f.health >= 99) { m_did.notes.push_back("\"There is nothing wrong with you that I can bill for.\""); break; }
        if (f.cash < 30) { m_did.notes.push_back("\"Thirty dollars, and I ask no questions. Twenty, and I ask some.\""); break; }
        moment(d.id == 2 ? "Wet plaster, turn by turn" : d.id == 6 ? "Under the warm lamp" : "Hold still", 6, d.id == 2 ? "It was not broken. It is very white, and it comes off again." : "Four stitches and a mint.", 100, -30); break;
    }
    case TowerAct::Visit: moment("Sitting by the bed", 7, part(once) < .5f ? "\"You are not my son,\" says the bed. \"But you will do. Come again.\"" : "He tells you about a boat. It was blue. It is important that it was blue.", 3); break;
    case TowerAct::Piano:
        hand(d.name, 8, .75f, .24f, 0); break;
    case TowerAct::Exercise: hand(d.name, 8, .85f, .20f, 0); break;
    case TowerAct::Sew: hand(d.name, 10, 1.05f, .17f, 3); break;
    case TowerAct::Rivet: hand(d.name, 9, 1.15f, .16f, 5); break;
    case TowerAct::Press: hand(d.name, 5, .95f, .14f, 8); break;
    case TowerAct::Record: hand(d.name, 9, 1.0f, .19f, 4); break;
    case TowerAct::OnAir: hand(d.name, 7, .8f, .16f, 6); break;
    case TowerAct::Crane: hand("Let the beam down on its bolts", 6, .70f, .11f, 9); break;
    case TowerAct::Hoist: case TowerAct::Cradle: {
        // It hangs on this side of the tower, from the roof to over the canopy; or stands inside the frame.
        const TowerAt& t = towers()[(size_t)f.tower];
        if (d.act == TowerAct::Hoist && f.storey == 0 && kind != TowerKind::Site) { moment("The chain runs", 4, "Up it goes, whatever it is."); break; }
        const TowerBody& b = t.bodies.back();
        const Vec3 q = t.inPlan(f.player);
        const float d0 = q.z - b.v0, d1 = b.u1 - q.x, d2 = b.v1 - q.z, d3 = q.x - b.u0, least = std::min(std::min(d0, d1), std::min(d2, d3));
        const float half = 1.3f;
        Vec3 at, face;
        if (least == d0) { at = Vec3(clampf(q.x, b.u0 + half, b.u1 - half), 0, b.v0 - .62f); face = t.plan.dir(0, 0, -1); }
        else if (least == d2) { at = Vec3(clampf(q.x, b.u0 + half, b.u1 - half), 0, b.v1 + .62f); face = t.plan.dir(0, 0, 1); }
        else if (least == d1) { at = Vec3(b.u1 + .62f, 0, clampf(q.z, b.v0 + half, b.v1 - half)); face = t.plan.dir(1, 0, 0); }
        else { at = Vec3(b.u0 - .62f, 0, clampf(q.z, b.v0 + half, b.v1 - half)); face = t.plan.dir(-1, 0, 0); }
        m_cradle.tower = f.tower; m_cradle.out = true; m_cradle.face = face; m_cradle.way = 0;
        m_cradle.y0 = b.y0 + 1.0f; m_cradle.y1 = f.player.y;
        m_cradle.at = t.plan.at(at.x, f.player.y, at.z);
        m_aboard = true;
        break;
    }
    default: break;
    }
    if (m_kind == Kind::None && m_did.hours > 0) m_did.hours = 0;
}

// ------------------------------------------------------------------ a choice ---
void TowerDoings::answer(int line, TowerPage& page, TowerFolk& folk, TowerAccess& access, TowerAlarm& alarm, TowerStore& store) {
    if (line < 0 || page.who() < kWho) return;
    const auto shut = [&] { page.close(); if (m_kind == Kind::Page) m_kind = Kind::None; };
    const uint32_t once = place((int)m_act * 64 + m_copy.room);
    switch (m_act) {
    case TowerAct::Desk: {
        const bool grand = towers()[(size_t)m_in.tower].kind == TowerKind::GrandHotel;
        const std::vector<TowerStoreyPlan>& all = towerPlans(m_in.tower);
        if (line == 700 || line == 701) {
            const int price = line == 700 ? (grand ? 120 : 25) : (grand ? 260 : 35);
            // Some storey of rooms: low for the cheap one, high for the view.
            std::vector<int> rooms;
            for (int i = 1; i + 1 < (int)all.size(); ++i) if (all[(size_t)i].zone == TowerZone::Visitors) rooms.push_back(i);
            if (rooms.empty()) { shut(); break; }
            const size_t third = std::max<size_t>(1, rooms.size() / 3), pick = (size_t)(part(place(line)) * (float)third) % third;
            const int storey = rooms[line == 700 ? std::min(rooms.size() - 1, third + pick) : rooms.size() - 1 - pick];
            m_did.cash -= price;
            access.askKey(m_in.tower, storey, m_in.day, 1);
            m_did.notes.push_back(std::string("A key, for a room on the ") + all[(size_t)storey].name + ". The number is on it; ask here if you forget.");
        } else if (line == 800) { m_did.cash -= 40; for (int i = 1; i + 1 < (int)all.size(); ++i) if (all[(size_t)i].zone == TowerZone::Visitors) access.pass(m_in.tower, i, m_in.day); m_did.notes.push_back("He looks at the ceiling. The turnstile clicks."); }
        else if (line == 801) { access.badge(m_in.tower, m_in.day); m_did.notes.push_back("A badge, until tonight. The mail room and the kitchen pay by the piece."); }
        else if (line < 200) { access.pass(m_in.tower, line, m_in.day); m_did.notes.push_back(std::string("A pass for the ") + all[(size_t)line].name + ", good until tonight."); }
        shut();
        break;
    }
    case TowerAct::Vend: {
        static const float health[8][4] = { { 2, 6, 4 }, { 3, 2, 4 }, { 0, 1, 0 }, { 14, 20, 10, 3 }, { 0, 2 }, { 7, 16, 12 }, { 0, 0, 5 }, { 12, 3, 30 } };
        static const int price[8][4] = { { 1, 3, 2 }, { 2, 1, 2 }, { 1, 1, 4 }, { 5, 7, 4, 1 }, { 1, 1 }, { 3, 6, 5 }, { 6, 4, 5 }, { 4, 2, 12 } };
        const int k = ware(m_id), i = std::min(3, line);
        m_did.cash -= price[k][i]; m_did.health += health[k][i];
        if (k == 2 && i == 0) { std::string s = "The Ledgerman: "; s += m_in.news.empty() ? "NOTHING HAPPENED YESTERDAY" : m_in.news[(size_t)(place(3) % (uint32_t)m_in.news.size())]; m_did.notes.push_back(s); }
        page.say(k < 2 ? "It falls with a thump." : "\"There you are.\"");
        break;
    }
    case TowerAct::Computer:
        if (line == 9) { shut(); break; }
        if (line == 0) { const int n = folk.count(m_in.tower, 0); char s[128]; std::snprintf(s, sizeof s, "Camera %d. The lobby has %d people in it, and one of the plants has moved.", 1 + (int)(m_in.seconds) % 6, n); page.text(s); break; }
        if (line == 1) { if (alarm.ringing(m_in.tower) && !alarm.burning()) { alarm.quiet(); page.say("Silence, at once."); } else page.say("It is not ringing. Or it has good reason to."); break; }
        if (line == 2) { page.text(towerMemo(towers()[(size_t)m_in.tower].kind, place(m_id) + (uint32_t)(m_in.seconds * .2), m_in.day)); break; }
        if (line == 4) { page.text(towerWords(m_in.tower, m_in.storey, 1, 1)); break; }
        if (std::find(m_done.begin(), m_done.end(), once + (uint32_t)m_id) != m_done.end()) { page.say("You have been through this one."); break; }
        m_done.push_back(once + (uint32_t)m_id);
        access.crime(.22f);
        if (part(once + (uint32_t)m_id) < .4f) { const int got = 15 + (int)(60 * part(once + 9)); m_did.cash += got; m_did.theft = true; page.say("Petty cash, and where it is kept: " + money(got) + "."); }
        else page.say("Photographs of a dog. Four hundred of them.");
        break;
    case TowerAct::Trade: {
        const int i = line >= 20 ? line - 20 : line;
        const int moved = line >= 20 ? m_market.sell(i) : m_market.buy(i, m_in.cash + m_did.cash);
        m_did.cash += moved;
        page.say(moved > 0 ? "Sold for " + money(moved) + "." : moved < 0 ? "Bought for " + money(-moved) + "." : "Not enough money.");
        break;
    }
    case TowerAct::Sort: { const bool ok = m_mail.put(line); mail(page); if (page.isOpen()) page.say(ok ? "In it goes." : "That was somebody else's."); break; }
    case TowerAct::Safe:
        m_dial[m_dialAt++] = line;
        if (m_dialAt < 3) { safe(page); break; }
        m_dialAt = 0;
        access.crime(.08f);
        if (!m_safe.enter(m_dial)) { shut(); m_done.push_back(once); access.crime(.5f); m_did.notes.push_back("A bolt drops behind the door. It will not be opened today."); break; }
        if (m_safe.open) {
            shut(); m_done.push_back(once);
            const int got = 180 + (int)(420 * part(once + 5));
            m_did.cash += got; m_did.theft = true; access.crime(.4f);
            m_did.notes.push_back("It swings open: " + money(got) + ", a passport and half a sandwich. You leave the passport.");
        } else safe(page);
        break;
    case TowerAct::Write:
        m_story.use(line);
        if (!m_story.done()) { story(page); break; }
        shut(); m_done.push_back(once);
        if (m_story.wrong) { m_did.notes.push_back(m_story.wrong > 1 ? "The editor laughs until he has to sit down. Nothing." : "One of the three did not happen. It runs on page thirty, unpaid."); }
        else { const int pay = 25 + 10 * m_story.value; m_did.cash += pay; m_did.notes.push_back((m_story.value >= 6 ? "Front page. " : "Page nine, below the fold. ") + money(pay) + "."); }
        break;
    case TowerAct::Brief:
        shut();
        if (line == m_case.liar) { m_did.cash += 45; m_did.notes.push_back("Quite so. " + m_case.why + " $45."); }
        else m_did.notes.push_back("No. " + m_case.why);
        break;
    case TowerAct::Cook:
        if (line == 50) { m_show = 0; order(page); break; }
        if (!m_order.send(line)) { m_show = 4; order(page); page.say("\"No! Again, from the top.\""); m_served -= 1; break; }
        if (m_order.done()) {
            ++m_orders; m_served += 3;
            if (m_orders >= 4) { shut(); const int pay = std::max(4, m_served * 3); m_did.cash += pay; m_did.notes.push_back("\"Not bad. Wash your hands.\" " + money(pay) + "."); break; }
            m_order.make(once + (uint32_t)(m_in.seconds * 7) + (uint32_t)m_orders, 3 + m_orders); m_show = 5;
        }
        order(page);
        break;
    case TowerAct::Service: {
        shut();
        if (line == 9) break;
        static const struct { const char* what; int price; float health; } dish[] = { { "the sandwich", 14, 18 }, { "the oysters", 38, 30 }, { "the coffee", 5, 5 } };
        m_did.cash -= dish[line].price;
        m_tray = dish[line].what; m_trayHealth = dish[line].health;
        m_waiterIn = 12; m_waiterStep = 1;
        m_did.notes.push_back("\"Twelve minutes.\" It is never twelve minutes.");
        break;
    }
    case TowerAct::Telescope: {
        page.close();
        m_kind = Kind::Moment; m_text = "Esc or F  leave it"; m_after.clear(); m_time = 0; m_whole = 30; m_health = 0; m_cash = 0;
        m_view = true;
        m_viewAt = m_in.player + Vec3(0, 1.62f, 0);
        if (line < 40) { const TowerAt& t = towers()[(size_t)line]; m_viewTo = Vec3(.5f * (t.at.x0 + t.at.x1), .72f * t.top(), .5f * (t.at.z0 + t.at.z1)); m_viewFov = clampf(70.0f / std::max(90.0f, lengthXZ(m_viewTo - m_viewAt)), .09f, .42f); }
        else { static const Vec3 q[] = { Vec3(0, -.06f, 1), Vec3(1, -.06f, 0), Vec3(0, -.06f, -1), Vec3(-1, -.06f, 0) }; m_viewTo = m_viewAt + q[line - 40] * 400.0f; m_viewFov = .30f; }
        break;
    }
    default: shut(); break;
    }
    (void)store;
}

// ------------------------------------------------------------------ the frame ---
TowerDid TowerDoings::update(const TowerDoingFeed& f, TowerStore& store, TowerFolk& folk, TowerAccess& access, TowerAlarm& alarm, TowerPage& page) {
    m_in = f;
    if (m_kind == Kind::Page && !page.isOpen()) leave();         // Escape
    // ---- what is within reach ----
    m_near = -1; m_door = -1;
    const TowerFloor* s = store.get(f.tower, f.storey);
    if (s && !m_aboard) {
        float best = 1e9f;
        for (size_t i = 0; i < s->s->dos.size(); ++i) {
            const TowerDo& d = s->s->dos[i];
            const float away = lengthXZ(d.pos - f.player);
            if (away > d.radius || std::fabs(d.pos.y - f.player.y) > 1.2f) continue;
            const float turn = std::cos(f.yaw - d.yaw);          // the one he looks at before the one at his elbow
            const float score = away - .45f * turn;
            if (score < best) { best = score; m_near = (int)i; m_copy = d; }
        }
        for (size_t i = 0; i < s->s->doors.size(); ++i) {
            const TowerDoor& d = s->s->doors[i];
            if (!d.locked) continue;
            const Vec3 to = d.middle() - f.player;
            if (lengthXZ(to) > 1.15f || lengthXZ(to) - .6f > best) continue;
            if (dot(to, d.into) < 0) continue;                   // from inside one turns the knob
            best = lengthXZ(to) - .6f;
            m_near = 100000; m_door = (int)i;
            m_copy = TowerDo();
            m_copy.act = TowerAct::Knock; m_copy.room = d.room; m_copy.pos = f.player;
            std::snprintf(m_copy.name, sizeof m_copy.name, d.look == TowerDoorLook::Steel ? "Hammer on the door" : d.look == TowerDoorLook::Flat ? "Ring at %.20s" : "Knock at %.20s", d.label[0] ? d.label : "the door");
        }
    }
    if (m_kind == Kind::None && f.press && !page.isOpen()) {
        if (m_aboard) { page.open(kWho + 99, "The cradle", "Two ropes and a motor", { { 0, "Up", "" }, { 1, "Down", "" }, { 2, "Stop", "" }, { 3, "Climb out", "only at the roof", m_cradle.at.y > m_cradle.y1 - .3f } }); }
        else if (m_near >= 0) begin(m_copy, f, store, folk, access, alarm, page);
    } else if (m_kind == Kind::Moment && f.press && m_view) { m_kind = Kind::None; m_view = false; }

    // ---- a moment ----
    if (m_kind == Kind::Moment) {
        m_time += f.dt;
        if (!m_view && f.speed > 1.2f && m_time > .4f && m_act != TowerAct::Bed) { m_kind = Kind::None; m_did.hours = 0; }        // he has walked off
        else if (m_time >= m_whole) {
            m_kind = Kind::None; m_view = false;
            m_did.health += m_health; m_did.cash += m_cash;
            if (!m_after.empty()) m_did.notes.push_back(m_after);
        }
    }
    // ---- a hand ----
    if (m_kind == Kind::Hand) {
        m_time += f.dt; m_flash = std::max(0.0f, m_flash - 2.5f * f.dt);
        m_mark += m_speed * f.dt;
        const bool struck = f.press && m_time > .25f;
        if (struck || m_mark > 1) {
            m_hit = struck && std::fabs(m_mark - m_at) < .5f * m_wide;
            m_hits += m_hit; ++m_round; m_flash = 1; m_mark = 0; m_time = .1f;
            m_speed *= 1.035f;                                   // it gets no slower
            m_at = .42f + .45f * part((uint32_t)(m_round * 977 + m_hits * 31 + (int)f.seconds));
            if (m_round >= m_rounds) {
                m_kind = Kind::None;
                const int pay = m_hits * m_each;
                m_did.cash += pay;
                if (m_act == TowerAct::Exercise) m_did.health += .8f * (float)m_hits;
                char t[176];
                const bool well = m_hits * 4 >= m_rounds * 3;
                static const struct { TowerAct a; const char *good, *poor; } said[] = {
                    { TowerAct::Piano, "Somebody in the next room has stopped talking to listen.", "Somebody in the next room has shut the door." },
                    { TowerAct::Exercise, "You feel taller.", "You feel every stair of the way here." },
                    { TowerAct::Treat, "\"You have good hands,\" says the surgeon. \"Wash them.\"", "\"The other one. The other one! Give it here.\"" },
                    { TowerAct::Sew, "A seam like a ruled line.", "It holds. It wanders, but it holds." },
                    { TowerAct::Rivet, "The foreman looks at it for a long time and says nothing. That is praise.", "The foreman has half of it done again." },
                    { TowerAct::Press, "The first copy comes down the belt, still warm.", "Forty yards of black paper." },
                    { TowerAct::Record, "\"That is the one,\" says the glass.", "\"Once more,\" says the glass, tired." },
                    { TowerAct::OnAir, "Two people have telephoned, and one of them was kind.", "You waved at your own picture." },
                    { TowerAct::Crane, "The bolts go in without a hammer.", "Down there somebody jumps." },
                };
                const char* w = "";
                for (const auto& q : said) if (q.a == m_act) w = well ? q.good : q.poor;
                if (m_deed) w = well ? m_deed->good : m_deed->poor;
                if (pay) std::snprintf(t, sizeof t, "%s  %d of %d, $%d.", w, m_hits, m_rounds, pay); else std::snprintf(t, sizeof t, "%s", w);
                m_did.notes.push_back(t);
            }
        }
        if (f.speed > 1.5f) m_kind = Kind::None;
    }
    if (m_kind == Kind::Page && m_act == TowerAct::Trade) { m_market.tick(f.dt); market(page); }
    if (m_kind == Kind::Page && m_act == TowerAct::Cook && m_show > 0 && (m_show -= f.dt) <= 0) order(page);
    // ---- the extinguisher ----
    m_spray = m_foam > 0 && f.held && m_kind == Kind::None && m_near < 0;
    if (m_spray && (m_foam -= f.dt) <= 0) { m_foam = 0; m_did.notes.push_back("It coughs and is empty."); }
    if (f.tower < 0 && !m_aboard) m_foam = 0;                    // the porter takes it from him at the door

    // ---- the waiter ----
    if (m_waiterStep == 1 && (m_waiterIn -= f.dt) <= 0) {
        if (TowerOne* w = folk.summon(store, f.tower, f.storey, "waiter", nullptr, TowerUse::Work)) {
            w->member = towerDress("waiter", w->id);
            folk.send(*w, f.player, 1.35f);
            m_waiter = w->id; m_waiterStep = 2; m_waiterIn = 60;
        } else m_waiterStep = 0;
    } else if (m_waiterStep == 2) {
        TowerOne* w = folk.find(m_waiter);
        m_waiterIn -= f.dt;
        if (!w || m_waiterIn < 0) { m_waiterStep = 0; if (w) folk.hold(*w, false); m_did.notes.push_back("Something is left before the door, under a silver lid."); m_did.health += m_trayHealth; }
        else if (lengthXZ(w->pos - f.player) < 1.8f || folk.arrived(*w)) {
            if (lengthXZ(w->pos - f.player) < 3.5f) {
                folk.say(*w, "Room service. Your " + m_tray.substr(4) + ".", 3.5f);
                m_did.health += m_trayHealth;
                m_waiterStep = 0;
                folk.hold(*w, false);
            } else folk.send(*w, f.player, 1.35f);
        }
    }
    // ---- the cradle ----
    // Whoever has been fetched out of it - by the police, by a bed in a hospital - is not in it any more.
    m_aboardFor = m_aboard ? m_aboardFor + f.dt : 0;
    if (m_aboardFor > 1.0f && lengthXZ(f.player - m_cradle.at) > 4.0f) cradleOut();
    if (m_aboard) {
        m_cradle.at.y = clampf(m_cradle.at.y + (float)m_cradle.way * .85f * f.dt, m_cradle.y0, m_cradle.y1);
        if (m_cradle.at.y <= m_cradle.y0 || m_cradle.at.y >= m_cradle.y1) m_cradle.way = 0;
    }
    TowerDid d = std::move(m_did);
    m_did = TowerDid();
    // Sleep comes at the end of lying down, not at its beginning.
    if (d.hours > 0 && m_kind == Kind::Moment) { m_did.hours = d.hours; d.hours = 0; }
    return d;
}

bool TowerDoings::view(Vec3& eye, Vec3& target, float& fov) const {
    if (!m_view) return false;
    // A hand is never quite still.
    const float t = m_time;
    eye = m_viewAt;
    target = m_viewTo + Vec3(std::sin(.7f * t), .6f * std::sin(1.1f * t + 1), std::cos(.6f * t)) * (lengthXZ(m_viewTo - m_viewAt) * .006f);
    fov = m_viewFov;
    return true;
}

void TowerDoings::draw(DevUI& ui, float w, float h) const {
    if (m_kind != Kind::Moment && m_kind != Kind::Hand) return;
    const float s = std::max(ui.scale(), .75f), wide = 360 * s, x = .5f * (w - wide), y = h * .74f, line = ui.lineHeight();
    const UiColor ink(.92f, .93f, .95f), gold(.95f, .74f, .32f), back(.02f, .03f, .045f, .72f);
    ui.fillRect(x - 14 * s, y - 10 * s, wide + 28 * s, line + 34 * s, back);
    ui.textAt(x, y - 2 * s, std::wstring(m_text.begin(), m_text.end()).c_str(), ink);
    const float by = y + line + 8 * s, bh = 9 * s;
    ui.fillRect(x, by, wide, bh, UiColor(.10f, .13f, .18f));
    if (m_kind == Kind::Moment) { if (!m_view) ui.fillRect(x, by, wide * std::min(1.0f, m_time / m_whole), bh, gold); return; }
    ui.fillRect(x + wide * (m_at - .5f * m_wide), by, wide * m_wide, bh, m_flash > 0 ? (m_hit ? UiColor(.35f, .85f, .45f) : UiColor(.85f, .30f, .25f)) : gold);
    ui.fillRect(x + wide * std::min(1.0f, m_mark) - 2 * s, by - 5 * s, 4 * s, bh + 10 * s, ink);
    wchar_t n[32];
    swprintf(n, 32, L"%d / %d", m_hits, m_rounds);
    ui.textRight(x + wide, y - 2 * s, n, gold);
}

} // namespace pm
