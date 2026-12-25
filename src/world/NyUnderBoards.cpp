// NyUnderBoards.cpp - the boards over the platforms that say what comes next, and
// tell the truth: they ask the same timetable the trains are run by, with whatever
// has gone wrong in it.
//
// A board is a black box and two rows. A row is one of a dozen lines of lamps made
// beforehand - this service, bound for that end - and after it a number put together
// out of single figures, so nothing has to be built while the game runs.
#include "NyUnder.h"
#include "NySubwayKit.h"
#include <algorithm>
#include <cmath>

namespace pm { namespace nysub {
using namespace nymesh;

namespace {
constexpr float kHalf = 1.22f, kHigh = 0.23f, kLetter = 0.105f, kRow = 0.205f, kFace = 0.065f;
constexpr float kSeen = 46.0f, kRead = 26.0f;
const Vec3 kLamp(1.0f, .52f, .10f);

struct Hung { int station; Vec3 at; float yaw; int edges; float a; };     // edges as in Platform
const std::vector<Hung>& hung() {
    static const std::vector<Hung> all = [] {
        std::vector<Hung> v;
        for (int i = 0; i < stationCount(); ++i) {
            const Station& t = stationAt(i);
            if (!t.stops()) continue;
            const Way w = wayOf(t.line);
            for (const Platform& p : platformsOf(i)) {
                // By the edge, over the heads of those who wait, clear of the columns in the middle.
                const float m = 0.5f * (p.r.a0 + p.r.a1), half = 0.5f * (p.r.a1 - p.r.a0);
                const bool both = p.edges == 3;
                const float a = both ? m : m + (p.edges & 2 ? 1.0f : -1.0f) * std::min(0.35f * half, 0.8f);
                for (float u : { -0.42f, 0.44f }) v.push_back({ i, w.p(a, t.platformY() + 2.62f, t.mid + u * t.half + 0.9f), w.ns ? 0.0f : HALF_PI, p.edges, a });
            }
        }
        return v;
    }();
    return all;
}

struct Boards final : NyMover {
    enum { Box = 0, Min, Now, Late, None, Digit0, Rows = Digit0 + 10 };
    struct Row { int service, end; };
    std::vector<Row> rows;
    struct Known { double at = -1e9; std::vector<Arrival> next; };
    std::vector<Known> known;

    void word(SimpleMeshData& m, const char* text, float x, float high, bool centre) {
        const Panel p = Panel::facing(Vec3(0, 0, kFace), Vec3(0, 0, 1));
        paintWord(m, p, text, centre ? x : x + 0.5f * wordWide(text, high), 0, high, 0.004f, kLamp, 0.9f);
    }
    Boards() {
        for (int k = 0; k < (int)services().size(); ++k) for (int e : { 0, 1 }) rows.push_back({ k, e ? services()[(size_t)k].stops.back() : services()[(size_t)k].stops.front() });
        models.resize((size_t)Rows + rows.size());
        known.resize((size_t)stationCount());
        SimpleMeshData& m = models[Box].part.of(S::Metal);
        for (int e = 0; e < 2; ++e) {
            const Vec3 n(0, 0, e ? -1.0f : 1.0f);
            const Panel p = Panel::facing(n * kFace, n);
            plate(m, p, -kHalf, -kHigh, kHalf, kHigh, 0, Vec3(.018f, .018f, .02f));
            frame(m, p, -kHalf, -kHigh, kHalf, kHigh, 0.022f, 0.002f, ink::steel);
        }
        const Vec3 X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);
        for (float s : { -1.0f, 1.0f }) {
            facing(m, X * s, X * (s * kHalf) - Y * kHigh - Z * kFace, X * (s * kHalf) - Y * kHigh + Z * kFace, X * (s * kHalf) + Y * kHigh + Z * kFace, X * (s * kHalf) + Y * kHigh - Z * kFace, ink::steel);
            facing(m, Y * s, X * -kHalf + Y * (s * kHigh) - Z * kFace, X * kHalf + Y * (s * kHigh) - Z * kFace, X * kHalf + Y * (s * kHigh) + Z * kFace, X * -kHalf + Y * (s * kHigh) + Z * kFace, ink::steel);
            bar(m, X * (s * 0.8f) + Y * kHigh, X * (s * 0.8f) + Y * (kHigh + 0.75f), 0.012f, ink::dark);
        }
        word(models[Min].part.glow, "MIN", 0, kLetter, false);
        word(models[Now].part.glow, "NOW", 0, kLetter, false);
        word(models[Late].part.glow, "LATE", 0, kLetter, false);
        word(models[None].part.glow, "NO TRAINS", 0, kLetter, true);
        for (int i = 0; i < 10; ++i) { const char d[2] = { (char)('0' + i), 0 }; word(models[(size_t)(Digit0 + i)].part.glow, d, 0, kLetter, true); }
        for (size_t i = 0; i < rows.size(); ++i) {
            NyPart& part = models[(size_t)Rows + i].part;
            const Panel p = Panel::facing(Vec3(0, 0, kFace), Vec3(0, 0, 1));
            bullet(part.of(S::Metal), p, rows[i].service, -kHalf + 0.15f, 0, 0.082f, 0.004f);
            const char* name = stationAt(rows[i].end).name;
            const float high = std::min(kLetter, kLetter * 1.42f / wordWide(name, kLetter));
            word(part.glow, name, -kHalf + 0.29f, high, false);
        }
    }

    void update(double seconds, float, const Vec3& eye) override {
        for (NyModel& m : models) m.at.clear();
        if (eye.y > -1.0f) return;
        for (const Hung& h : hung()) {
            const float away = length(h.at - eye);
            if (away > kSeen) continue;
            const Quat turn = Quat::rotY(h.yaw), back = Quat::rotY(h.yaw + PI);
            models[Box].at.push_back(matFromQuatPos(turn, h.at));
            if (away > kRead) continue;
            Known& k = known[(size_t)h.station];
            if (std::fabs(seconds - k.at) > 0.5) { k.at = seconds; k.next = arrivals(seconds, h.station, 1500.0); }
            const Way w = wayOf(stationAt(h.station).line);
            const float here = dot(h.at - w.o, w.across());
            int row = 0;
            for (const Arrival& a : k.next) {
                // Of this platform: its train stands an arm's length from the edge.
                if (std::fabs(a.a - here) > 6.2f || (float)a.side * (here - a.a) < 0.0f || seconds > a.leaves - 1.0) continue;
                const int service = serviceOf(a.train);
                for (size_t i = 0; i < rows.size(); ++i) if (rows[i].service == service && rows[i].end == a.bound) line(h, turn, back, row, (int)((size_t)Rows + i), a.at - seconds, held(seconds, service));
                if (++row == 2) break;
            }
            if (!row) for (const Quat& q : { turn, back }) models[None].at.push_back(matFromQuatPos(q, h.at));
        }
    }
    void line(const Hung& h, const Quat& turn, const Quat& back, int row, int model, double in, bool late) {
        const float y = row ? -0.5f * kRow : 0.5f * kRow;
        for (const Quat& q : { turn, back }) {
            auto put = [&](int m, float x) { models[(size_t)m].at.push_back(matFromQuatPos(q, h.at + rotate(q, Vec3(x, y, 0)))); };
            put(model, 0);
            if (late && in > 5.0) { put(Late, 0.72f); continue; }        // nobody knows how long
            if (in < 25.0) { put(Now, 0.76f); continue; }
            const int n = std::min(99, (int)(in / 60.0 + 0.5));
            put(Min, 0.86f);
            if (n >= 10) put(Digit0 + n / 10, 0.66f);
            put(Digit0 + (n < 1 ? 1 : n % 10), 0.76f);
        }
    }
};
}
std::unique_ptr<NyMover> makeNyUnderBoards() { return std::make_unique<Boards>(); }

}} // namespace pm::nysub
