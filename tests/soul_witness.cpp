// soul_witness.cpp - what they see, whether they ring, whom they know again and what they hold
// against him: thousands of witnesses in made-up places.   bash tools/city/test.sh soul_witness src/game/Soul*.cpp
#include "../src/game/CityPoliceLaw.h"
#include "../src/game/SoulWitness.h"
#include "soul_grid.h"
#include <cstdio>
using namespace pm;
static int g_failed = 0, g_checks = 0;
static void check(bool ok, const char* what, const std::string& got) { ++g_checks; g_failed += !ok; std::printf("  %s  %-58s %s\n", ok ? "ok  " : "FAIL", what, got.c_str()); }
template <class... A> static std::string fmt(const char* f, A... a) { char t[300]; std::snprintf(t, sizeof(t), f, a...); return t; }

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    static Souls w; static SoulKnow k; static SoulYou y; static SoulWitness wit;
    SoulSettings set; set.souls = 4000;
    w.init(soulGrid(8), 21, set);
    k.init(w); y.init(w, k); wit.init(w, k, y);
    w.live(11.0);
    k.update();
    const int all = (int)w.all().size();
    SoulSeen red; red.coat = 3;
    struct R { int n = 0, saw = 0, right = 0, wrong = 0, face = 0; };
    auto trial = [&](float away, float light, bool behind, bool busy, uint32_t from) {
        R r;
        SoulLooks l; l.coat = 3;
        for (int i = 0; i < 300; ++i) {
            const int s = (int)((from * 611u + (uint32_t)i * 13u) % (uint32_t)all);
            const int f = k.fact(SoulTale::Shot, kSoulPlayer, kSoulNobody, -1, 0.5f, 0.0f, &l);
            SoulStand st; st.pos = Vec3(away, 0, 0); st.yaw = behind ? 1.57f : -1.57f; st.busy = busy;
            const int j = wit.sight(s, f, (int)PoliceAct::Shot, 4, 60.0f, st, Vec3(), Vec3(), red, { light, 0, 0 });
            ++r.n;
            if (j < 0) continue;
            const SoulSight& g = wit.all()[(size_t)j];
            r.saw += g.saw; r.right += g.looks.coat == 3; r.wrong += g.wrong; r.face += g.face;
            k.drop(s, f);
        }
        return r;
    };
    const R near_ = trial(6, 1, false, false, 1), far_ = trial(35, 1, false, false, 2), dark = trial(20, 0.45f, false, false, 3), day = trial(20, 1, false, false, 4), back = trial(20, 1, true, false, 5), phone = trial(20, 1, false, true, 6);
    for (const R* r : { &near_, &far_, &day, &dark, &back, &phone }) std::printf("    %s: of %d saw %d, the coat right %d, wrong %d, the face %d\n", r == &near_ ? "6 m" : r == &far_ ? "35 m" : r == &day ? "20 m" : r == &dark ? "20 m at night" : r == &back ? "20 m, looking away" : "20 m, telephoning", r->n, r->saw, r->right, r->wrong, r->face);
    check(near_.right > near_.n * 8 / 10 && near_.wrong < near_.n / 10 && near_.face > near_.n / 2, "from near they see it right", fmt("%d of %d", near_.right, near_.n));
    check(far_.right < near_.right * 3 / 4 && far_.wrong > near_.wrong, "from afar less, and more of it wrong", fmt("%d right, %d wrong", far_.right, far_.wrong));
    check(dark.right < day.right && back.right < day.right && phone.right <= day.right && far_.face == 0, "the dark, the back, the telephone", fmt("%d, %d, %d of %d by day", dark.right, back.right, phone.right, day.right));

    // Who rings.
    auto ring = [&](int grade, PoliceAct a, int others, SoulDeed before, float size) {
        int rang = 0, n = 0;
        for (int i = 5; i < all; i += 9) {
            if (w.at(i).age < 14) continue;
            SoulYou keep = y;
            if (size > 0.0f) y.deed(i, before, size, &red);
            SoulLooks l; l.coat = 3;
            const int f = k.fact(SoulTale::Shot, kSoulPlayer, kSoulNobody, -1, 0.5f, 0.0f, &l);
            SoulStand st; st.pos = Vec3(12, 0, 0); st.yaw = -1.57f;
            wit.sight(i, f, (int)a, grade, 60.0f, st, Vec3(), Vec3(), red, {});
            ++n; rang += wit.rings(i, (int)a, grade, others);
            k.drop(i, f);
            y = keep;
        }
        return 100.0f * (float)rang / (float)n;
    };
    const float plain = ring(4, PoliceAct::Shot, 3, SoulDeed::Bump, 0), small = ring(1, PoliceAct::Litter, 3, SoulDeed::Bump, 0), crowd = ring(4, PoliceAct::Assault, 12, SoulDeed::Bump, 0), saved = ring(4, PoliceAct::Robbery, 3, SoulDeed::Saved, 1), scared = ring(4, PoliceAct::Murder, 3, SoulDeed::Threatened, 1.3f), robbed = ring(4, PoliceAct::Damage, 3, SoulDeed::Cheated, 1);
    std::printf("    ring: a shot %.0f%%, litter %.0f%%, among twelve others %.0f%%, he saved them once %.0f%%, he has held a gun on them %.0f%%, he has cheated them %.0f%%; quiet because", plain, small, crowd, saved, scared, robbed);
    for (int i = 1; i < 8; ++i) std::printf(" %s %lld,", soulSilentWhy((SoulSight::Why)i), wit.counts.why[i]);
    std::printf("\n");
    check(plain > 25 && plain < 80 && small < plain / 2, "a shot more than a paper cup", fmt("%.0f%%, %.0f%%", plain, small));
    check(crowd < plain, "somebody else will have rung", fmt("%.0f%%", crowd));
    check(saved < plain / 3 && scared < plain && robbed > plain, "what he was to them before counts", fmt("%.0f, %.0f, %.0f%%", saved, scared, robbed));

    // To know him again.
    {
        int face = 0, coat = 0, blue = 0, hood = 0, stranger = 0, n = 0;
        SoulSeen other = red; other.coat = 7;
        SoulSeen hid = red; hid.hidden = true;
        for (int i = 3; i < all; i += 40) {
            if (w.at(i).age < 12) continue;
            ++n;
            stranger += y.knows(i, red, 4.0f).by != SoulKnowsBy::Not;
            y.deed(i, SoulDeed::Helped, 1.0f, &red);
            face += y.knows(i, other, 4.0f).by >= SoulKnowsBy::Face;
            hood += y.knows(i, hid, 4.0f).by >= SoulKnowsBy::Face;
        }
        int m = 0;
        SoulLooks l; l.coat = 3;
        const int f = k.fact(SoulTale::Killed, kSoulPlayer, kSoulNobody, -1, 0.9f, 0.0f, &l);
        k.see(20, f, 1.0f);
        for (int i = 21; i < all; i += 40) { if (w.at(i).age < 12 || y.face(i)) continue; ++m; k.see(i, f, 0.8f); coat += y.knows(i, red, 6.0f).by == SoulKnowsBy::Looks; blue += y.knows(i, other, 6.0f).by != SoulKnowsBy::Not; }
        check(face > n * 9 / 10 && hood == 0, "whom he has helped knows his face, not under a hood", fmt("%d of %d, %d", face, n, hood));
        check(coat > m / 2 && blue == 0, "who has the description knows the coat, till he changes it", fmt("%d of %d, %d", coat, m, blue));
        check(stranger < n / 10, "a stranger is a stranger", fmt("%d of %d", stranger, n));
    }
    // What they hold of him, and how it goes away.
    {
        const int i = 100;
        y.deed(i, SoulDeed::Robbed, 1, &red);
        const SoulYou::Regard a = y.regard(i);
        y.deed(i, SoulDeed::Returned, 1, &red);
        const SoulYou::Regard b = y.regard(i);
        check(a.good < -0.5f && b.good > a.good + 0.3f && b.fear > 0.2f && b.thanks > 0.2f, "robbed and given it back: thankful and afraid", fmt("%.2f, then %.2f, fear %.2f, thanks %.2f", a.good, b.good, b.fear, b.thanks));
        const std::string text = y.save();
        static SoulYou z; z.init(w, k);
        check(z.load(text) && z.known() == y.known() && std::fabs(z.regard(i).good - b.good) < 0.05f && !z.load("no"), "the save keeps it", fmt("%zu, %zu kB", z.known(), text.size() / 1024));
        const size_t was = y.known();
        for (int d = 0; d < 60; ++d) y.day();
        check(y.regard(i).fear < 0.05f && y.known() <= was, "in two months the fright is gone", fmt("%.3f, %zu of %zu", y.regard(i).fear, y.known(), was));
        // A victim's family.
        int kin = -1, of = -1;
        for (const Soul& s : w.all()) for (const SoulTie& t : s.ties) if (kin < 0 && t.kin == SoulKin::Spouse && t.like > 0.5f && s.id > 500) { kin = s.id; of = t.who; }
        SoulLooks l; l.coat = 3;
        const int f = k.fact(SoulTale::Fight, kSoulPlayer, of, -1, 0.8f, 0.0f, &l);
        k.see(kin, f, 0.9f);
        check(y.regard(kin).grudge > 0.2f, "to one of theirs is to them", fmt("%.2f", y.regard(kin).grudge));
    }
    std::printf("soul_witness: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
