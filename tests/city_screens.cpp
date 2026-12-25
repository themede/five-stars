// city_screens.cpp - every programme painted, timed and laid out on contact sheets.
// Shows: each one paints the same picture for the same moment, stays in its frame,
// moves, has light in it and costs little; the timetable is even and changes calmly.
#include "../src/render/CityScreensAir.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>

using namespace pm;
using namespace pm::cityscreen;

static int checks = 0, failed = 0;
static void check(bool ok, const char* what, double got = 0) { ++checks; if (!ok) ++failed;
    std::printf("  %s %-66s %.3f\n", ok ? "ok  " : "FAIL", what, got); }

struct Sheet {
    int w, h; std::vector<uint8_t> px;
    Sheet(int a, int b) : w(a), h(b), px((size_t)a * b * 3, 40) {}
    void put(Canvas& c, int x, int y) {
        for (int j = 0; j < c.high() && y + j < h; ++j) for (int i = 0; i < c.wide() && x
        + i < w; ++i) for (int k = 0; k < 3; ++k) px[(size_t)((h - 1 - y - j) * w + x + i) * 3 + k] = c.row(j)[i * 4 + 2 - k]; }
    void save(const char* f) const {
        FILE* o = nullptr; if (fopen_s(&o, f, "wb") || !o) return;
        const int line = (w * 3 + 3) & ~3; uint8_t head[54] = { 'B', 'M' };
        const uint32_t n[] = { (uint32_t)(54 + line * h), 0, 54, 40, (uint32_t)w, (uint32_t)h, 1 | 24 << 16 };
        std::memcpy(head + 2, n, sizeof n); std::fwrite(head, 1, 54, o); const uint8_t zero[4] = {};
        for (int y = 0; y < h; ++y) { std::fwrite(&px[(size_t)y * w * 3], 1, (size_t)w * 3, o); std::fwrite(zero, 1, (size_t)(line - w * 3), o); }
        std::fclose(o);
    }
};

int main() {
    const std::vector<Listing>& all = listings();
    CityScreensFeed feed; feed.seconds = 5000; feed.hour = 20.4f; feed.day = 3; feed.news = { "Two hundred pigeons found playing in the rail yard" };
    int adverts = 0; std::set<std::string> names;
    for (const Listing& l : all) { names.insert(l.name); if (l.sort == Sort::Advert || l.sort == Sort::Show) ++adverts; }
    check(all.size() >= 40, "forty programmes or more", (double)all.size());
    check(names.size() == all.size(), "each with a name of its own", (double)names.size());
    std::printf("  adverts and shows: %d\n", adverts);

    struct Kind { int shape, w, h, cols; const char* file; }
        kinds[] = { { Wide, 512, 288, 4, "wide" }, { Tall, 288, 512, 7, "tall" }, { Band, 1024, 64, 1, "band" }, { Strip, 256, 96, 4, "strip" } };
    for (const Kind& k : kinds) {
        std::vector<const Listing*> mine; for (const Listing& l : all) if (l.shapes & k.shape) mine.push_back(&l);
        const int each = k.shape == Band ? 3 : 1, cols = k.cols, per = k.shape == Wide ? 24 : k.shape == Tall ? 21 : 60;
        double worst = 0, total = 0; const char* slow = ""; int dull = 0, still = 0, unsure = 0;
        for (size_t from = 0; from < mine.size(); from += (size_t)per) {
            const int n = std::min(per, (int)(mine.size() - from)), rows = (n * each + cols - 1) / cols;
            Sheet sheet(cols * (k.w + 6) + 6, rows * (k.h + 6) + 6);
            for (int i = 0; i < n; ++i) for (int e = 0; e < each; ++e) {
                const Listing& l = *mine[from + (size_t)i]; Canvas a(k.w, k.h), b(k.w, k.h), c2(k.w, k.h);
                const float at = each > 1 ? l.len * (.1f + .35f * (float)e) + .3f : l.len * .76f;
                const auto t0 = std::chrono::steady_clock::now(); l.paint(Scene{ a, at, l.len, feed, 4 });
                const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); total += ms / each;
                if (ms > worst) { worst = ms; slow = l.name; }
                l.paint(Scene{ b, at, l.len, feed, 4 }); l.paint(Scene{ c2, at * .35f, l.len, feed, 4 });
                for (float other : { .15f, .8f }) if (a.pixels() == c2.pixels()) l.paint(Scene{ c2, other, l.len, feed, 4 });
                if (a.pixels() != b.pixels()) { ++unsure; std::printf("  not the same twice: %s\n", l.name); }
                if (a.pixels() == c2.pixels()) { ++still; std::printf("  stands still: %s\n", l.name); }
                int lo = 255, hi = 0; for (size_t q = 0; q < a.pixels().size(); q += 4) {
                    const int v = (a.pixels()[q] + a.pixels()[q + 1] * 2 + a.pixels()[q + 2]) / 4; lo = std::min(lo, v); hi = std::max(hi, v); }
                if (hi - lo < 90) { ++dull; std::printf("  dull: %s (%d..%d)\n", l.name, lo, hi); }
                sheet.put(a, 6 + ((i * each + e) % cols) * (k.w + 6), 6 + ((i * each + e) / cols) * (k.h + 6));
            }
            char f[96]; std::snprintf(f, sizeof f, "build_ny/neon/%s%d.bmp", k.file, (int)(from / (size_t)per)); sheet.save(f);
        }
        std::printf("  %s: %d programmes, mean %.2f ms, worst %.2f ms (%s)\n", k.file, (int)mine.size(), total / (double)mine.size(), worst, slow);
        check(dull == 0, "contrast enough to be read", dull); check(still == 0, "every one moves", still);
        check(unsure == 0, "a picture is a function of the clock", unsure);
        check(total / (double)mine.size() < 12, "a frame is painted fast enough for a thread beside", total / (double)mine.size());
    }

    // The timetable: twelve hours of forty screens in steps of two seconds.
    std::map<int, double> aired; int jumps = 0, repeat = 0, empty = 0, late = 0; std::set<int> atOnce;
    for (int scr = 0; scr < 40; ++scr) { int last = -1; float lt = 0;
        for (int i = 0; i < 3000; ++i) { feed.seconds = 1000 + 2.0 * i; const Slot s = whatIsOn(Spot::Square, Wide, scr, feed);
        if (s.listing < 0) { ++empty; continue; } const Listing& l = all[(size_t)s.listing]; aired[s.listing] += 2; if (s.t > l.len + .01f) ++late;
        if (last == s.listing && s.t < lt && i) ++repeat; if (last >= 0 && last != s.listing && s.t > 2.05f) ++jumps; last = s.listing; lt = s.t;
        if (i == 700) atOnce.insert(s.listing); } }
    double most = 0, least = 1e9, sum = 0;
    for (const auto& a : aired) { most = std::max(most, a.second); least = std::min(least, a.second); sum += a.second; }
    check(empty == 0, "no screen is ever without a programme", empty); check(late == 0, "none runs past its end", late);
    check(repeat == 0, "none follows itself", repeat); check(jumps == 0, "each begins at its beginning", jumps);
    check((int)aired.size() >= 40, "programmes seen over an hour and a half on forty screens", (double)aired.size());
    check(most / sum < .08, "the commonest one's share", most / sum);
    check(atOnce.size() >= 16, "different pictures at one moment on forty screens", (double)atOnce.size());
    feed.hour = 9; int wrong = 0; for (int scr = 0; scr < 40; ++scr) for (int i = 0; i < 300; ++i) { feed.seconds = 7.0 * i;
        const Slot s = whatIsOn(Spot::Shelter, Tall, scr, feed);
        if (all[(size_t)s.listing].name == std::string("Pier Nineteen") || all[(size_t)s.listing].name == std::string("Brass Anchor beer")) ++wrong; }
    check(wrong == 0, "no beer and no monster at nine in the morning", wrong);
    { feed.seconds = 123; int t = 0; const auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < 100000; ++i) t += whatIsOn(Spot::Square, Wide, i % 97, feed).listing;
        std::printf("  whatIsOn: %.2f us (%d)\n", std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count() / 100000,
        t & 1); }
    feed.notice = "Storm tonight: bridges close at nine, stay indoors";
    { Canvas a(512, 288); for (const Listing& l : all) if (l.name == std::string("City notice")) l.paint(Scene{ a, 4, l.len, feed, 0 });
        Sheet s(512, 288); s.put(a, 0, 0); s.save("build_ny/neon/notice.bmp"); }
    {   // The thread: a street's worth of channels asked for at sixty frames a second.
        feed.notice.clear(); feed.hour = 20.4f; feed.seconds = 700;
        CityScreensAir air; air.start();
        float seen[CityScreensAir::kChannels]; int got[CityScreensAir::kChannels] = {}, pixels = 0, wrongSize = 0; double main_ = 0;
        for (int i = 0; i < CityScreensAir::kChannels; ++i) seen[i] = i % 3 == 2 ? -1.0f : 15.0f * (float)i;
        for (int f = 0; f < 240; ++f) {
            feed.seconds += 1.0 / 60;
            const auto t0 = std::chrono::steady_clock::now();
            air.ask(feed, seen); int c = 0;
            if (const std::vector<uint8_t>* p = air.take(c)) { ++got[c]; pixels += (int)p->size() / 4;
                if ((int)p->size() != 4 * CityScreensAir::channel(c).w * CityScreensAir::channel(c).h) ++wrongSize; }
            main_ += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            std::this_thread::sleep_for(std::chrono::milliseconds(14));
        }
        air.stop();
        int rarest = 1000, unseen = 0; for (int i = 0; i < CityScreensAir::kChannels; ++i) if (seen[i] < 0) unseen += got[i];
        else rarest = std::min(rarest, got[i]);
        std::printf("  thread: %d pictures in 4 s, %.2f ms each, %.1f Mpx a second handed over; the game spent %.4f ms a frame\n", air.painted(),
            air.paintMs(), pixels / 4e6, main_ / 240);
        check(unseen == 0, "nothing is painted that nobody sees", unseen);
        check(rarest >= 16, "the slowest visible channel, pictures in four seconds", rarest);
        check(wrongSize == 0, "each of its own size", wrongSize); check(main_ / 240 < .05, "the game does not wait for it", main_ / 240);
    }
    std::printf("%d checks, %d failed\n", checks, failed);
    return failed ? 1 : 0;
}
