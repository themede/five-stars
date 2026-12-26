// The bank and the tax office: every sum adds up, nothing can be milked, and those who
// do not pay are found out at the rate they should be.
//   bash tools/city/quick.sh 'src/game/Trade*.cpp' trade_bank
#include "../src/game/TradeBank.h"
#include "../src/game/TradeTax.h"
#include <cmath>
#include <cstdio>
using namespace pm;
static int g_failed = 0;
static void check(bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); g_failed += !ok; }
static Cents total(const TradeBank& b) { Cents c = b.balance() + b.savings(); for (const Bond& k : b.bonds()) c += k.sum; return c - b.owed(); }

int main() {
    std::vector<BankWord> words;
    {
        TradeBank b;
        check(!b.pay(100, "x") && b.balance() == 0, "an empty account pays nothing");
        b.receive(dollars(1000), "in");
        check(b.toSavings(dollars(400)) && !b.toSavings(dollars(700)) && b.toSavings(-dollars(400)) && b.balance() == dollars(1000), "savings and back, never more than there is");
        b.toSavings(dollars(1000));
        for (int d = 0; d < 365; ++d) b.day(d, 0, words);
        std::printf("    $1000 saved for a year: %s\n", tradeMoney(b.savings(), true).c_str());
        check(b.savings() > dollars(1015) && b.savings() < dollars(1070), "a year of savings is a few per cent");
    }
    {
        // Paid in time, a loan ends in the week it should, and costs what was said.
        TradeBank b;
        b.receive(dollars(5000), "in");
        const LoanTerms t = b.terms(LoanKind::Personal, dollars(800), 20, dollars(400), 0);
        check(t.ok, "a small loan is given to somebody with an income");
        b.borrow(LoanKind::Personal, dollars(800), 20, dollars(400), 0, -1);
        const Cents before = b.balance();
        int fridays = 0;
        for (int d = 0; d < 400 && !b.loans().empty(); ++d) { b.day(d, 0, words); fridays += TradeDate{ d }.weekday() == 4; }
        const Cents paid = before - b.balance();
        std::printf("    $800 at %.1f%%: %d weeks, %s in all (said: %s)\n", 100 * t.rate, fridays, tradeMoney(paid, true).c_str(), tradeMoney(t.all, true).c_str());
        check(fridays == 20 && std::llabs(paid - t.all) < 200, "a loan is over when it was said to be, for what was said");
        check(b.trust() > 600, "and the bank thinks better of one");
    }
    {
        TradeBank b;
        const int id = b.borrow(LoanKind::Business, dollars(5000), 60, dollars(1000), dollars(9000), 3);
        check(id > 0 && b.owedOn(3) == dollars(5000), "a loan on a business");
        b.take(b.balance(), "gone");
        bool seized = false;
        const int trust = b.trust();
        int letters = 0;
        words.clear();
        for (int d = 0; d < 60; ++d) { b.day(d, 0, words); }
        for (const BankWord& w : words) { letters += w.bad; seized = seized || (w.seized && w.firm == 3); }
        check(seized && letters == 4 && b.loans().empty(), "three letters, then the bank takes the business");
        check(b.trust() < trust - 150, "and remembers");
        check(!b.terms(LoanKind::Personal, dollars(300), 10, dollars(500), 0).ok, "nothing more is lent for a while");
    }
    {
        TradeBank b;
        b.borrow(LoanKind::Personal, dollars(300), 10, dollars(500), 0, -1);
        b.take(b.balance(), "gone");
        Cents purse = dollars(1000);
        for (int d = 0; d < 80; ++d) purse -= b.day(d, purse, words);
        check(b.loans().empty() && purse > dollars(600) && purse < dollars(700), "with money in the pocket no payment is missed");
    }
    {
        // Whatever a careful cheat does with the bank alone, he never gets richer than savings make one.
        double most = 0;
        for (uint32_t s = 1; s <= 200; ++s) {
            TradeBank b;
            TradeRand r(s);
            b.receive(dollars(2000), "in");
            double lost = 0;                           // what the bank took: worth what was still owed on it
            for (int d = 0; d < 365; ++d) {
                switch (r.dice(9)) {
                case 0: b.toSavings((Cents)r.dice(200000)); break;
                case 1: b.toSavings(-(Cents)r.dice(200000)); break;
                case 2: b.buyBond((Cents)r.dice(100000), d, r.dice(2) ? 30 : 180); break;
                case 3: b.borrow((LoanKind)r.dice(4), (Cents)r.dice(500000), 4 + r.dice(60), dollars(2000), dollars(8000), r.dice(4)); break;
                case 4: if (!b.loans().empty()) b.payOff(b.loans()[0].id, (Cents)r.dice(300000)); break;
                case 5: b.pay(-500, "minus"); break;
                default: break;
                }
                const Cents owed = b.owed();
                words.clear();
                b.day(d, 0, words);
                for (const BankWord& w : words) if (w.seized) lost += (double)(owed - b.owed());
            }
            most = std::max(most, ((double)total(b) - lost) / 200000.0);
        }
        std::printf("    best of 200 cheats: %.3f of what they began with\n", most);
        check(most < 1.12, "no way of moving money about makes money");
    }
    {
        check(TradeTax::due(0) == 0 && TradeTax::due(dollars(900)) == 0, "the first of it is free");
        bool rises = true;
        for (Cents c = 0; c < dollars(60000); c += dollars(37)) {
            const Cents a = TradeTax::due(c), b = TradeTax::due(c + dollars(37));
            rises = rises && b >= a && b - a < dollars(37) * .34;
        }
        check(rises, "whoever earns more pays more and keeps more");
    }
    for (float share : { 1.0f, .8f, .5f, .1f }) {
        int asked = 0;
        double paid = 0, honest = 0;
        const int n = 400;
        for (uint32_t s = 1; s <= n; ++s) {
            TradeTax t;
            TradeRand r(s);
            std::vector<TaxWord> w;
            for (int d = 0; d <= 91 + 40; ++d) {
                if (d < 91) t.earned(dollars(55) + (Cents)(1000 * r.bell()));
                paid += (double)t.day(d, w, r);
                if (t.waiting()) { honest += (double)TradeTax::due(t.form().income()); paid += (double)t.hand(share, d); }
                if (t.audit().on && d == t.audit().day) { ++asked; std::string said; paid += (double)t.answer(s % 2 == 0, r, said); }
            }
        }
        std::printf("    %3.0f%% of the truth: asked %4.1f%%, pays %.2f of the honest sum\n", 100 * share, 100.0 * asked / n, paid / honest);
        if (share == 1.0f) check(asked < n / 20 && std::fabs(paid / honest - 1) < .02, "an honest form is rarely asked about and costs what it should");
        if (share == .8f) check(asked > n / 20 && asked < n / 2, "a little less is a risk");
        if (share == .1f) check(asked > n / 2 && paid > honest * .75, "leaving out nearly everything does not pay off");
    }
    {
        // An unanswered letter does not block the office, and a loss is carried on.
        TradeTax t;
        TradeRand r(4);
        std::vector<TaxWord> w;
        t.earned(-dollars(500));
        Cents all = 0;
        for (int d = 0; d < 700; ++d) { if (d > 95) t.earned(dollars(30)); all += t.day(d, w, r); }
        check(all > dollars(500) && !t.waiting(), "forms nobody touches are paid all the same");
        TradeWriter out;
        t.save(out);
        TradeTax u;
        TradeReader in(out.text());
        while (in.next()) u.take(in);
        check(u.running().income() == t.running().income() && u.held() == t.held(), "the tax office remembers after loading");
    }
    {
        TradeBank b;
        b.receive(dollars(3000), "a line with  words");
        b.toSavings(dollars(500)); b.buyBond(dollars(300), 0, 90);
        b.borrow(LoanKind::Personal, dollars(200), 10, dollars(500), 0, -1);
        for (int d = 0; d < 9; ++d) b.day(d, 0, words);
        TradeWriter w;
        b.save(w);
        const std::string text = w.text();
        TradeBank k;
        TradeReader r(text);
        while (r.next()) k.take(r);
        for (int d = 9; d < 200; ++d) { b.day(d, 0, words); k.day(d, 0, words); }
        check(total(b) == total(k) && b.trust() == k.trust() && b.entries().size() == k.entries().size(), "a loaded bank goes on to the cent");
        TradeRand dice(8);
        bool fine = true;
        for (int t = 0; t < 500; ++t) {
            std::string bad = text;
            for (int i = 0; i < 6; ++i) bad[(size_t)dice.dice((int)bad.size())] = (char)(32 + dice.dice(90));
            TradeBank q;
            TradeReader x(bad);
            while (x.next()) q.take(x);
            for (int d = 0; d < 40; ++d) q.day(d, 0, words);
            fine = fine && q.trust() >= 300 && q.trust() <= 850 && std::llabs(q.balance()) <= kMostCents;
        }
        check(fine, "spoiled saves leave a bank that opens");
    }
    std::printf("%d failed\n", g_failed);
    return g_failed ? 1 : 0;
}
