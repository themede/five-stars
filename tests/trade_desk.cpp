// Every page of the desk at five sizes of window and three of letters: nothing on top of anything,
// nothing off the edge; then thousands of presses at random, and the purse still counts right.
//   bash tools/city/quick.sh 'src/game/Trade*.cpp src/game/Shops.cpp src/world/NyTradeThings.cpp' trade_desk
// `trade_desk <folder>` paints the pages.
#include "ui_raster.h"
#include "../src/game/TradeDesk.h"
#include "../src/game/ShopMenu.h"
#include <memory>
#include <set>
using namespace pm;
static int g_failed = 0;
static void check(bool ok, const char* what, int n = 0) { std::printf("  %s  %s (%d)\n", ok ? "ok  " : "FAIL", what, n); g_failed += !ok; }
static const int kId[kFirmKinds] = { 1, 11, 21, 31, 41, 51 };
struct Town {
    Trade t; TradeFeed f; int cash = 0;
    explicit Town(uint32_t seed, int money) { t.init(nullptr, nullptr, seed); cash = money; f.day = 0; f.hour = 9; step(); }
    void step() { f.cash = cash; t.update(f); cash += t.takeCash(); }
    void days(int n) { for (int i = 0; i < n * 24; ++i) { f.hour += 1; if (f.hour >= 24) { f.hour -= 24; ++f.day; } step(); } }
};
// JobPen puts a shadow under every letter: the same letter, black, a pixel off. Not trouble.
static uitest::Look clearLook(DevUI& ui, float w, float h) {
    const auto all = ui.m_verts;
    auto& v = ui.m_verts;
    v.clear();
    for (size_t i = 0; i + 6 <= all.size(); i += 6)
        if (all[i].u == all[i + 1].u || all[i].r + all[i].g + all[i].b > 0.0f) v.insert(v.end(), all.begin() + (std::ptrdiff_t)i, all.begin() + (std::ptrdiff_t)i + 6);
    const uitest::Look l = uitest::look(ui, w, h);
    v = all;
    return l;
}
static bool everyLetter(const std::vector<JobMark>& m) { for (const JobMark& k : m) for (wchar_t c : k.s) if (c < 32 || c > 126) return false; return true; }

int main(int argc, char** argv) {
    const char* dir = argc > 1 ? argv[1] : nullptr;
    {   // ---- how it looks
        Town c(7, 90000);
        for (int id : kId) c.t.town.buy(id, id == 41 ? dollars(3000) : 0);
        for (int id : { 1003, 1005 }) c.t.town.buy(id, 0);
        c.t.town.deposit(dollars(20000)); c.t.town.gear(1, 0);
        for (int k = 0; k < 3; ++k) if (c.t.town.flats.letTo(1003, k, 0, c.t.town.rand)) break;
        c.days(26);
        for (int id : kId) while (c.t.town.firm(id) && c.t.town.firm(id)->staff.size() < 4) { Worker w = makeWorker(c.t.town.rand.next(), firmInfo(c.t.town.firm(id)->kind).role, c.f.day, .6f); w.id = c.t.town.hands.nextId(); w.since = 1; c.t.town.firm(id)->staff.push_back(w); }
        for (int id : kId) if (!c.t.matters.at(id)) c.t.matters.begin(c.t.town, "supplier", id);
        if (Flat* f = c.t.town.flats.find(1003)) { f->fault = FlatFault::Boiler; c.t.matters.begin(c.t.town, "mend_it", 1003); }
        for (int i = 0; i < 3; ++i) { Curio q; q.seed = 11u + (uint32_t)i; q.kind = i * 4; q.paid = 30000; q.known = i == 1; c.t.curios.push_back(q); }
        while (c.t.contracts.all().size() < 2) c.days(1);
        while (!TradeAuction::dayOf(c.f.day) || c.f.hour < 14.5f) { c.f.hour += 1; if (c.f.hour >= 24) { c.f.hour -= 24; ++c.f.day; } c.step(); }
        struct At { TradePlace p; int id; const char* n; };
        std::vector<At> at = { { TradePlace::Site, 2, "sale" }, { TradePlace::Site, 1004, "saleflat" }, { TradePlace::Bank, 0, "bank" }, { TradePlace::Auction, 0, "auction" }, { TradePlace::Site, 1003, "flat" }, { TradePlace::Site, 1005, "flatempty" } };
        static const char* const kn[] = { "cart", "news", "bodega", "bar", "garage", "cabs" };
        for (int k = 0; k < kFirmKinds; ++k) at.push_back({ TradePlace::Site, kId[k], kn[k] });
        const struct { int w, h; } size[] = { { 1280, 720 }, { 1920, 1080 }, { 2560, 1080 }, { 3440, 1440 } };
        int looks = 0, bad = 0, letters = 0; std::string first; std::set<std::string> ill;
        for (const auto& z : size) for (float k : { .75f, 1.0f, 1.2f }) {
            const float scale = std::min({ k * std::max(1.0f, (float)z.h / 1080.0f), (float)z.w / (126 * 7.7f), (float)z.h / (43 * 16.4f) });
            DevUI ui; uitest::prepare(ui, scale);
            for (const At& a : at) {
                TradeDesk d; std::vector<JobMark> marks; d.trace = &marks;
                d.open(a.p, a.id, c.t); if (a.p == TradePlace::Auction) for (int i = 0; i < 40; ++i) c.t.auction.update(.1f, c.t.town);
                for (int tab = 0; tab < d.tabs(c.t); ++tab) {
                    d.tab(tab); marks.clear();
                    ui.begin(z.w, z.h, {});
                    d.frame(ui, c.t, {}, (float)z.w, (float)z.h, .016f);
                    const uitest::Look q = clearLook(ui, (float)z.w, (float)z.h);
                    ++looks; letters += !everyLetter(marks);
                    if (!q.fine()) { ++bad; const std::string n = std::string(a.n) + std::to_string(tab); if (ill.insert(n).second) { std::printf("    %s at %dx%d, %.2f: ", n.c_str(), z.w, z.h, (double)scale); for (wchar_t ch : q.where) std::printf("%c", (char)ch); std::printf("\n"); } }
                    if (dir && z.w == 1920 && k == 1.0f) uitest::writeBmp(ui, z.w, z.h, (std::string(dir) + "/desk_" + a.n + std::to_string(tab) + ".bmp").c_str());
                }
                d.close(c.t);
            }
        }
        std::printf("  %d looks at %zu pages\n", looks, at.size());
        check(bad == 0, "nothing lies on anything or hangs over the edge", bad);
        check(letters == 0, "only letters the font has", letters);
    }
    {   // ---- thousands of presses
        int presses = 0, did = 0, wrong = 0, keys = 0; std::set<std::string> pressed;
        for (uint32_t seed = 1; seed <= 6; ++seed) {
            Town c(seed * 3, 30000); TradeRand r(seed); DevUI ui; uitest::prepare(ui, 1);
            for (int round = 0; round < 90; ++round) {
                TradeDesk d;
                const int w = r.dice(9);
                const TradePlace p = w == 0 ? TradePlace::Auction : w < 3 ? TradePlace::Bank : TradePlace::Site;
                const std::vector<TradeSpot>& all = c.t.town.sites.all();
                int id = all[(size_t)r.dice((int)all.size())].id();
                if (r.chance(.6f) && !c.t.town.firms.empty()) id = c.t.town.firms[(size_t)r.dice((int)c.t.town.firms.size())].id;
                d.open(p, id, c.t);
                for (int i = 0; i < 25 && d.isOpen(); ++i) {
                    ui.begin(1600, 900, {}); d.frame(ui, c.t, {}, 1600, 900, .016f);
                    if (d.buttons().empty()) { ++wrong; break; }
                    DevUIInput in;
                    std::string text;
                    if (r.chance(.8f)) { const TradeDesk::Box& b = d.buttons()[(size_t)r.dice((int)d.buttons().size())]; in.mouseX = b.x + .5f * b.w; in.mouseY = b.y + .5f * b.h; in.mouseClicked = true; text = b.text; if (text == "Leave" && r.chance(.8f)) continue; }
                    else { const int k = r.dice(5); (k == 0 ? in.navUp : k == 1 ? in.navDown : k == 2 ? in.navLeft : k == 3 ? in.navRight : in.navActivate) = true; ++keys; }
                    const Cents before = c.t.town.wealth();
                    ui.begin(1600, 900, in); d.frame(ui, c.t, in, 1600, 900, .016f); ++presses;
                    did += c.t.town.wealth() != before; if (!text.empty()) pressed.insert(text.substr(0, 7));
                    c.step();
                    if (c.cash < 0 || c.t.town.pocket() < -100) { if (!wrong++) std::printf("    after \"%s\": purse %d, pocket %s\n", text.c_str(), c.cash, tradeMoney(c.t.town.pocket(), true).c_str()); }
                    if (d.leaves()) d.close(c.t);
                }
                d.close(c.t); c.t.work.stop(); c.days(1);
            }
            const std::string a = c.t.save(); Town e(2, 0); e.t.load(a); const std::string b = e.t.save();
            if (a != b) { ++wrong; size_t i = 0, l = 0; while (i < a.size() && i < b.size() && a[i] == b[i]) { if (a[i] == '\n') l = i + 1; ++i; } std::printf("    was: %.150s\n    is:  %.150s\n", a.c_str() + l, b.c_str() + l); }
        }
        std::printf("  %d presses, %d by keys, %zu sorts of button, money moved %d times\n", presses, keys, pressed.size(), did);
        check(wrong == 0, "whatever is pressed, no purse goes below nothing and it can all be saved", wrong);
        check(did > 200 && pressed.size() > 80, "and most of it does something", did);
    }
    {   // ---- the two new buttons at a shop's counter, and a seller who has gone
        Town c(9, 5000); c.t.town.shelves.add(ShopKind::Deli, "House"); Shops shops; shops.quotes = &c.t.town.shelves;
        const ShopAt a = shopAt(ShopKind::Deli, "House"); int bad = 0, said = 0;
        for (int w : { 1280, 1920, 3440 }) for (const char* own : { "", "Your books: A long name for a shop" }) {
            DevUI ui; uitest::prepare(ui, (float)w / 1600.0f); const float W = (float)w, H = W * .5625f;
            ShopMenu m; m.open(a); m.owner = own; ui.begin(w, (int)H, {});
            m.update({}, .1f, shops, 12, 500, W, H, ui);
            m.draw(ui, shops, 12, 500, W, H); const uitest::Look q = clearLook(ui, W, H);
            if (!q.fine()) { ++bad; std::printf("    %d: ", w); for (wchar_t ch : q.where) std::printf("%c", (char)ch); std::printf("\n"); }
            DevUIInput in; auto b = m.askBox(W, H, ui); in.mouseX = b.x + 3; in.mouseY = b.y + 3; in.mouseClicked = true; m.update(in, .1f, shops, 12, 500, W, H, ui); said += !m.said().empty();
            b = m.ownerBox(W, H, ui); in.mouseX = b.x + 3; in.mouseY = b.y + 3; m.update(in, .1f, shops, 12, 500, W, H, ui); bad += m.takeOwner() != (own[0] != 0);
            DevUIInput k; k.navLeft = true; m.update(k, .1f, shops, 12, 500, W, H, ui); bad += m.takeOwner() != (own[0] != 0);
        }
        check(bad == 0 && said == 6, "the counter: ask for less, and the owner", bad);
        c.t.walkedOut(1); TradeDesk d; d.open(TradePlace::Site, 1, c.t); DevUI ui; uitest::prepare(ui, 1); ui.begin(1600, 900, {}); d.frame(ui, c.t, {}, 1600, 900, .1f);
        bool offers = false; for (const auto& b : d.buttons()) offers = offers || b.text.compare(0, 5, "Offer") == 0 || b.text.compare(0, 4, "Take") == 0;
        c.days(1); check(!offers && !c.t.isOut(1), "a seller who has walked out stays out until tomorrow", offers);
        c.cash = 60000; c.step(); c.t.town.buy(1, 0); c.t.town.buy(1003, 0); c.days(3); const PhoneMoney p = c.t.phone();
        check(p.firms.size() == 2 && !p.tax.empty() && p.worth > 0, "the phone knows what one has", (int)p.firms.size());
    }
    {   // ---- the arrows reach every button of a page
        Town c(4, 50000); c.t.town.buy(1, 0); DevUI ui; uitest::prepare(ui, 1); int missed = 0, seen = 0;
        for (int tab = 0; tab < 7; ++tab) {
            TradeDesk d; d.open(TradePlace::Site, 1, c.t); d.tab(tab);
            std::vector<JobMark> marks; d.trace = &marks;
            std::set<int> got; TradeRand r(3);
            for (int i = 0; i < 1500; ++i) { DevUIInput in; const int k = r.dice(4); (k == 0 ? in.navUp : k == 1 ? in.navDown : k == 2 ? in.navLeft : in.navRight) = true; marks.clear(); ui.begin(1600, 900, in); d.frame(ui, c.t, in, 1600, 900, .016f);
                for (const JobMark& m : marks) if (m.what == JobMark::Edge) for (int b = 0; b < (int)d.buttons().size(); ++b) if (std::fabs(d.buttons()[(size_t)b].x - m.x0) < .5f && std::fabs(d.buttons()[(size_t)b].y - m.y0) < .5f) got.insert(b); }
            seen += (int)d.buttons().size(); missed += (int)d.buttons().size() - (int)got.size();
        }
        check(missed == 0, "the arrows get to every button", missed); std::printf("  %d buttons\n", seen);
    }
    std::printf("%d failed\n", g_failed);
    return g_failed != 0;
}
