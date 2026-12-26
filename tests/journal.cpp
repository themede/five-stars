// The journal and the hints: a walk through the city is measured as it was walked, a
// place is found by coming near and once, nothing that was not travelled counts, and
// a hint comes alone, in peace, and never twice.
//   build_ny\t.bat journal.cpp src\game\Hints.cpp src\game\Settings.cpp src\render\DevUI.cpp src\render\ShaderUtil.cpp src\gpu\Gfx.cpp src\gpu\Vk.cpp
#include "ui_raster.h"
#include "../src/core/Lang.h"
#include "../src/game/Hints.h"
#include "../src/game/Settings.h"
#include <set>
using namespace pm;

static int g_failed = 0;
static void check(bool ok, const char* what, double got = 1.0) {
    std::printf("  %s  %-66s %.3f\n", ok ? "ok  " : "FAIL", what, got);
    g_failed += !ok;
}
static const float kDt = 1.0f / 60.0f;

static void go(Journal& j, PlayFeed& f, const Vec3& to, float speed) {
    f.dt = kDt;
    f.speedKmh = speed * 3.6f;
    while (lengthXZ(to - f.pos) > speed * kDt) {
        f.pos += normalizeSafe(to - f.pos, Vec3(1, 0, 0)) * (speed * kDt);
        j.update(f);
    }
}

static void distances() {
    std::printf("[how far]\n");
    Journal j;
    PlayFeed f;
    go(j, f, Vec3(1500, 0, 0), 5);
    check(std::fabs(j.stat(Stat::Walked) - 1500) < 2, "a kilometre and a half on foot", j.stat(Stat::Walked));
    check(j.done(0) && j.goalsDone() == 1, "is the first achievement");
    check(std::fabs(j.stat(Stat::Played) - 300) < 1, "and five minutes", j.stat(Stat::Played));
    const struct { Travel by; float speed; Stat sum, times; } rides[] = {
        { Travel::Car, 30, Stat::Driven, Stat::CarsTaken }, { Travel::Train, 18, Stat::ByTrain, Stat::TrainsBoarded },
        { Travel::Bus, 11, Stat::ByBus, Stat::BusesBoarded }, { Travel::Cab, 14, Stat::ByCab, Stat::CabsTaken }, { Travel::Swim, 1.2f, Stat::Swum, Stat::Swims } };
    bool each = true;
    for (const auto& r : rides) {
        f.travel = r.by;
        go(j, f, f.pos + Vec3(0, 0, 400), r.speed);
        each = each && std::fabs(j.stat(r.sum) - 400) < 2 && j.stat(r.times) == 1;
    }
    check(each, "each other way of getting about has its own sum");
    check(std::fabs(j.stat(Stat::TopSpeed) - 108) < 0.5, "the top speed is of the wheel", j.stat(Stat::TopSpeed));
    f.travel = Travel::Foot;
    f.dt = kDt;
    j.update(f);
    const double before = j.stat(Stat::Walked);
    f.pos = Vec3(-900, 0, 300); j.update(f);           // a load, a hospital
    f.pos = Vec3(-900, 300, 300); j.update(f);
    f.away = true; f.pos.x += 0.1f; j.update(f);
    f.away = false; f.pos.x += 0.1f; j.update(f);
    f.pos.x = std::nanf(""); j.update(f);
    check(j.stat(Stat::Walked) == before && j.stat(Stat::Highest) == 0, "being put somewhere else is not walking, nor climbing", j.stat(Stat::Walked) - before);
    f.pos = Vec3(0, 0, 0);
    for (int i = 0; i < 1200; ++i) { f.pos.y += 3.2f * kDt; j.update(f); }
    check(std::fabs(j.stat(Stat::Highest) - 64) < 0.5, "stairs are", j.stat(Stat::Highest));
    f.stars = 3; j.update(f); f.stars = 0; j.update(f);
    f.stars = 4; j.update(f); f.busted = true; j.update(f); j.update(f); f.stars = 0; j.update(f); f.busted = false; j.update(f);
    check(j.stat(Stat::StarsLost) == 1 && j.stat(Stat::Busted) == 1 && j.stat(Stat::MostStars) == 4, "losing the police is not being caught by them");
}

static std::vector<JournalPlace> city() {
    return { { "MIDTOWN", Vec3(70, 0, -200), 0 }, { "Hamilton Green", Vec3(-195, 0, 560), 1 }, { "East River", Vec3(1000, 0, -420), 1, 300 },
             { "Riverfront Walk", Vec3(752, 0, -120), 2 }, { "Riverfront Walk", Vec3(752, 0, 300), 2 } };
}

static void places() {
    std::printf("[places]\n");
    Journal j;
    j.setDistrict("New York", city());
    PlayFeed f;
    f.pos = Vec3(400, 0, -200);
    go(j, f, Vec3(70, 0, -200), 6);
    check(j.found(0) && j.foundHere() == 1 && j.fresh() > 0, "walked into, it is found", j.foundHere());
    float shown = 0;
    j.updateToasts(kDt, 5, true);
    check(!j.toast(shown), "in a fight the notice waits");
    int seen = 0, frames = 0;
    std::set<std::wstring> said;
    for (int i = 0; i < 60 * 30; ++i) {
        j.updateToasts(kDt, 5, false);
        if (const Toast* t = j.toast(shown)) { ++frames; said.insert(t->title); seen += shown > 0.99f; }
    }
    check(said.count(L"MIDTOWN") == 1 && std::fabs(seen * kDt - 5.0f) < 0.1f, "then stays as long as asked, and goes", seen * kDt);
    go(j, f, Vec3(-195, 0, 200), 6);
    go(j, f, Vec3(70, 0, -200), 6);
    check(j.foundHere() == 1 && j.stat(Stat::Places) == 1, "coming back finds nothing new");
    const std::string kept = j.toText();
    f.travel = Travel::Car;
    go(j, f, Vec3(-195, 0, 520), 20);
    go(j, f, Vec3(752, 0, 300), 20);
    go(j, f, Vec3(752, 0, -300), 20);
    check(j.found(3) && j.found(4), "a name that is there twice is one place");
    check(j.found(2) && j.foundHere() == 5 && j.stat(Stat::Districts) == 1, "the last one makes the district known", j.foundHere());
    j.setDistrict("Times Square", { { "Duffy steps", Vec3(9000, 0, 0), 1 } });
    check(j.foundHere() == 0 && j.foundEver().size() == 4 && j.stat(Stat::Places) == 4, "another district has its own", (double)j.foundEver().size());
    Journal b;
    b.setDistrict("New York", city());
    int lost = 0;
    check(b.fromText(j.toText(), &lost) && lost == 0 && b.foundHere() == 5 && b.toText() == j.toText(), "and all of it comes back from the text", lost);
    check(b.fromText(kept) && b.foundHere() == 1, "an older day has only what was found by then", b.foundHere());
    check(std::wstring(compassName(Vec3(), Vec3(0, 0, 5))) == L"north" && std::wstring(compassName(Vec3(), Vec3(-5, 0, 0))) == L"west" &&
              std::wstring(compassName(Vec3(), Vec3(5, 0, -5))) == L"south-east", "the compass agrees with the map");
}

static void tables() {
    std::printf("[the tables]\n");
    std::set<std::string> names;
    bool order = true, print = true, own = true;
    const Settings set;
    auto fine = [&](const wchar_t* t) { return *t && printable(std::wstring(t)) == t && set.withKeys(t).find(L'?') == std::wstring(t).find(L'?'); };
    for (int i = 0; i < kStats; ++i) { order = order && (int)statDef((Stat)i).id == i; own = own && names.insert(statDef((Stat)i).key).second; print = print && fine(statDef((Stat)i).title); }
    names.clear();
    for (int i = 0; i < goalCount(); ++i) { own = own && names.insert(goalDef(i).key).second && goalDef(i).enough > 0; print = print && fine(goalDef(i).title) && fine(goalDef(i).text); }
    names.clear();
    for (int i = 0; i < noteCount(); ++i) { own = own && names.insert(noteDef(i).key).second; print = print && fine(noteDef(i).title) && fine(noteDef(i).text); }
    names.clear();
    for (int i = 0; i < hintCount(); ++i) { own = own && names.insert(hintDef(i).key).second && hintDef(i).when; print = print && fine(hintDef(i).title) && fine(hintDef(i).text); }
    check(order, "the sums stand in their order", kStats);
    check(own, "no name is used twice");
    check(print, "every text can be printed, and every key in it exists");

    Journal j;
    for (int i = 0; i < goalCount(); ++i) j.add(goalDef(i).stat, goalDef(i).enough);
    PlayFeed f;
    j.update(f);
    check(j.goalsDone() == goalCount(), "every achievement can be had", j.goalsDone());
    for (int i = 0; i < noteCount(); ++i) j.learn(noteDef(i).key);
    check(j.notesKnown() == noteCount(), "and every note", j.notesKnown());
}

static void damaged() {
    std::printf("[damaged text]\n");
    Journal j;
    j.setDistrict("New York", city());
    PlayFeed f;
    f.pos = Vec3(400, 0, -200);
    go(j, f, Vec3(70, 0, -200), 6);
    j.learn("car");
    Hints h;
    for (int i = 0; i < 60 * 60; ++i) h.update(f, true, 6);
    const std::string a = j.toText(), b = h.toText();
    Hints h2;
    check(h.spentCount() > 1 && h2.fromText(b) && h2.toText() == b, "the hints said are remembered", h.spentCount());
    check(!Journal().fromText("nonsense") && !Hints().fromText("") && !Hints().fromText(a), "what is neither is refused");
    uint32_t seed = 21;
    bool sound = true;
    int took = 0;
    for (int k = 0; k < 12000; ++k) {
        Journal d;
        d.setDistrict("New York", city());
        took += d.fromText(uitest::damage(a, seed));
        for (int i = 0; i < kStats; ++i) sound = sound && std::isfinite(d.stat((Stat)i)) && d.stat((Stat)i) >= 0;
        for (int i = 0; i < goalCount(); ++i) sound = sound && d.progress(i) >= 0 && d.progress(i) <= 1;
        sound = sound && d.stat(Stat::Places) == (double)d.foundEver().size();
        d.update(f);
        Hints e;
        e.fromText(uitest::damage(b, seed));
        e.update(f, true, 6);
    }
    check(sound, "twelve thousand damaged journals do no harm", took);
}

static void hints() {
    std::printf("[hints]\n");
    // An hour of a restless life: everything comes and goes, fights too.
    uint32_t seed = 9;
    auto rnd = [&](int n) { seed = seed * 1664525u + 1013904223u; return (int)((seed >> 8) % (uint32_t)n); };
    Hints h;
    PlayFeed f;
    f.dt = kDt;
    std::vector<int> times((size_t)hintCount(), 0);
    int last = -1, inFight = 0, jumps = 0, quickest = 1 << 30, since = 1 << 20, fightFor = 0;
    float before = 0;
    for (int i = 0; i < 60 * 60 * 60; ++i) {
        if (i % 240 == 0) {
            f.travel = (Travel)(rnd(3) ? 0 : rnd((int)Travel::Count));
            f.nearCar = !rnd(3); f.nearBusStop = !rnd(4); f.nearStation = !rnd(4); f.nearShop = !rnd(4); f.nearWater = !rnd(6); f.nearLedge = !rnd(5);
            f.nearTalk = !rnd(6); f.nearGarage = !rnd(9); f.nearHospital = !rnd(9); f.nearTrouble = !rnd(9); f.stars = rnd(5) ? 0 : 2; f.fighting = !rnd(6);
            f.armed = !rnd(4); f.emptyGun = !rnd(4); f.marker = !rnd(3); f.carHurt = !rnd(5); f.phoneRings = !rnd(9); f.health = rnd(5) ? 100.0f : 30.0f; f.speedKmh = (float)rnd(60);
        }
        h.update(f, true, 6);
        float shown = 0;
        const int now = h.current(shown);
        fightFor = f.fighting ? fightFor + 1 : 0;
        if (now >= 0 && fightFor > 20) ++inFight;
        if (std::fabs(shown - before) > 0.08f) ++jumps;
        if (now >= 0 && last < 0) { ++times[(size_t)now]; quickest = std::min(quickest, since); }
        if (now >= 0 && last >= 0 && now != last) ++jumps;
        since = now >= 0 ? 0 : since + 1;
        before = shown;
        last = now;
    }
    int never = 0, often = 0;
    for (int t : times) { never += t == 0; often = std::max(often, t); }
    check(h.spentCount() == hintCount(), "all of them were said or found out", h.spentCount());
    check(inFight == 0, "never in a fight", inFight);
    check(jumps == 0, "one at a time, coming and going softly", jumps);
    check(quickest * kDt >= Hints::kPause - 0.1f, "with a pause between any two", quickest * kDt);
    check(often <= 4, "again only when it was cut short", often);

    Hints q;
    PlayFeed c;
    c.dt = kDt;
    c.nearCar = true;
    float shown = 0;
    int now = -1;
    for (int i = 0; i < 60 * 6 && now < 0; ++i) { q.update(c, true, 6); now = q.current(shown); }
    check(now >= 0 && std::string(hintDef(now).key) == "car", "by a car it speaks of the car, not of the menu", now);
    c.travel = Travel::Car;
    for (int i = 0; i < 40; ++i) q.update(c, true, 6);
    check(q.current(shown) < 0 && q.spent(now), "and is done once you are in it");
    Hints off;
    bool quiet = true;
    c.travel = Travel::Foot;
    for (int i = 0; i < 60 * 60; ++i) { off.update(c, false, 6); quiet = quiet && off.current(shown) < 0; }
    check(quiet, "switched off, not a word");
    for (int i = 0; i < 60 * 6; ++i) off.update(c, true, 6);
    const bool was = off.current(shown) >= 0;
    for (int i = 0; i < 20; ++i) off.update(c, false, 6);
    check(was && off.current(shown) < 0, "and switched off in the middle it goes at once");
}

int main() {
    pm::language() = pm::Lang::English;
    distances(); places(); tables(); damaged(); hints();
    std::printf("\n%s (%d failed)\n", g_failed ? "FAILED" : "all good", g_failed);
    return g_failed ? 1 : 0;
}

// Journal.obj and journal.obj are one file on this disk, so it is compiled in here.
#include "../src/game/Journal.cpp"
