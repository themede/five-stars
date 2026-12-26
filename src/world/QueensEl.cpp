// QueensEl.cpp - the elevated railway's steel: where its bents stand, latticed columns
// and arched portals, the lattice girders along the sides, an open deck of ties that
// lets the sun through in stripes, rails, points, signals, and the two ends of the line.
#include "QueensElKit.h"

namespace pm {
namespace queenspart {
namespace rail {
namespace {
constexpr float kCross[2][2] = { { 2138.0f, 2184.0f }, { 3330.0f, 3376.0f } };     // the points outside the two ends
Vec3 P(float x, float y, float off) { return Vec3(x, y, kElZ + off); }
bool inPlatform(float x, float margin) {
    for (float s : queensel::kStationX) if (std::fabs(x - s) < queensel::kPlatformHalf + margin) return true;
    return false;
}

// A column of four angle irons laced together, on a granite foot, with a bell of brackets at its head.
void column(Layers& k, float x, float s) {
    const Vec3 at = P(x, 0, s * kColumn);
    SimpleMeshData &b = k.base.at(at).of(NySkin::RivetPlate), &f = k.fine.at(at).of(NySkin::RivetPlate);
    const float h = .20f, y0 = .55f, y1 = kBentTop;
    for (float i : { -h, h }) for (float j : { -h, h }) bar(b, at + Vec3(i, y0, j), at + Vec3(i, y1, j), X * .042f, Z * .042f, kPaint);
    box(b, at + Y * (.5f * (y0 + y1)), Vec3(.035f, .5f * (y1 - y0), .16f), kPaintDark);          // what one sees through the lacing from afar
    for (float j : { -1.0f, 1.0f }) {
        lacing(f, at + Vec3(0, y0 + .1f, j * (h + .045f)), at + Vec3(0, y1 - 1.25f, j * (h + .045f)), X * (h - .01f), 11, .026f, kPaint);
        lacing(f, at + Vec3(j * (h + .045f), y0 + .1f, 0), at + Vec3(j * (h + .045f), y1 - 1.25f, 0), Z * (h - .01f), 11, .026f, kPaint);
    }
    box(k.base.at(at).of(NySkin::Stone), at + Y * .22f, Vec3(.34f, .22f, .34f), Vec3(.47f, .46f, .43f));
    box(f, at + Y * .49f, Vec3(.29f, .05f, .29f), kPaintDark);
    for (float i : { -.22f, .22f }) for (float j : { -.22f, .22f }) rod(f, at + Vec3(i, .54f, j), at + Vec3(i, .60f, j), .03f, .025f, kRust, 5);
    // Black and yellow for the drivers, and the column's number, which is how repairmen find it.
    SimpleMeshData& c = k.close.at(at).of(NySkin::Metal);
    for (int i = 0; i < 6; ++i) box(c, at + Vec3(0, .66f + .15f * (float)i, -s * (h + .055f)), Vec3(h + .03f, .073f, .012f),
        i & 1 ? Vec3(.035f, .035f, .035f) : Vec3(.66f, .46f, .05f));
    char num[8];
    std::snprintf(num, sizeof(num), "%d", (int)std::lround((x - kElX0) / 5.0f) + (s > 0 ? 500 : 0));
    box(c, at + Vec3(0, 2.35f, s * (h + .058f)), Vec3(.19f, .11f, .010f), kCream);
    text(c, at + Vec3(0, 2.27f, s * (h + .072f)), Z * s, .16f, num, kEnamel);
    k.out.solid(at + Y * (.5f * y1), Vec3(.27f, .5f * y1, .27f), Surface::Metal);
}

// Column, column and the latticed beam between, with an arch of bent iron under it.
void portal(Layers& k, float x) {
    for (float s : { -1.0f, 1.0f }) column(k, x, s);
    const Vec3 mid = P(x, 0, 0);
    SimpleMeshData &b = k.base.at(mid).of(NySkin::RivetPlate), &f = k.fine.at(mid).of(NySkin::RivetPlate);
    const float e = kColumn + .30f;
    bar(b, P(x, kBentTop - .07f, -e), P(x, kBentTop - .07f, e), X * .17f, Y * .07f, kPaint);
    bar(b, P(x, kBentLow + .07f, -e), P(x, kBentLow + .07f, e), X * .17f, Y * .07f, kPaint);
    lacing(b, P(x, .5f * (kBentLow + kBentTop), -kColumn + .3f), P(x, .5f * (kBentLow + kBentTop), kColumn - .3f),
        Y * (.5f * (kBentTop - kBentLow) - .13f), 10, .055f, kPaintDark, true);
    for (float s : { -1.0f, 1.0f }) {
        // From the column at 4.9 m up and in to the beam: a quarter of an ellipse in eight straps.
        auto at = [&](int i) { const float a = HALF_PI * (float)i / 8.0f; return P(x, 4.75f + 2.2f * std::sin(a),
            s * (kColumn - .24f - 2.5f * (1 - std::cos(a)))); };
        for (int i = 0; i < 8; ++i) bar(b, at(i), at(i + 1), X * .11f, normalizeSafe(cross(at(i + 1) - at(i), X), Y) * .035f, kPaint);
        for (int i = 2; i < 7; i += 2) {                                  // the web in the corner behind it: rings, getting smaller
            const Vec3 c = at(i) + Vec3(0, .17f + .05f * (float)(6 - i), s * (.12f + .06f * (float)i));
            hoop(f, c, Y, Z, .10f + .012f * (float)(6 - i), 0, TWO_PI, 6, X * .02f, .016f, kPaint);
        }
        box(f, P(x, kBentLow - .12f, s * kColumn), Vec3(.26f, .05f, .26f), kPaintDark);
        for (float g : { -.72f, .72f }) for (float t : { -1.0f, 1.0f }) box(f, P(x, kBentTop + .02f, t * queensel::kTrack + g),
            Vec3(.15f, .02f, .16f), kPaintDark);
    }
}

// From bent to bent: a girder under each rail, a lattice along each side. Over a street the
// lattice hangs down in an arch, because there it carries the length alone.
void span(Layers& k, float x0, float x1, bool street, bool house) {
    const Vec3 mid = P(.5f * (x0 + x1), 0, 0);
    SimpleMeshData& b = k.base.at(mid).of(NySkin::RivetPlate);
    for (float t : { -queensel::kTrack, queensel::kTrack })
        for (float g : { -kGauge, kGauge }) {
            bar(b, P(x0, 8.41f, t + g), P(x1, 8.41f, t + g), Z * .018f, Y * .25f, kPaintDark);
            for (float y : { 8.18f, 8.645f }) bar(b, P(x0, y, t + g), P(x1, y, t + g), Z * .12f, Y * .017f, kPaint);
        }
    const int n = std::max(4, (int)std::lround((x1 - x0) / 1.45f));
    auto low = [&](float u) { return (house ? 8.17f : 7.86f) - (street ? 1.0f * sq(2 * u - 1) : 0.0f); };
    for (float s : { -kFascia, kFascia }) {
        bar(b, P(x0, 8.78f, s), P(x1, 8.78f, s), Z * .13f, Y * .06f, kPaint);
        if (!street) bar(b, P(x0, low(0), s), P(x1, low(0), s), Z * .12f, Y * .05f, kPaint);
        for (int i = 0; i < n; ++i) {
            const float u = (float)i / (float)n, v = (float)(i + 1) / (float)n, xa = lerpf(x0, x1, u), xb = lerpf(x0, x1, v);
            SimpleMeshData& f = k.fine.at(P(xa, 0, s)).of(NySkin::Metal);
            if (street) bar(b, P(xa, low(u), s), P(xb, low(v), s), Z * .12f, Y * .06f, kPaint);
            strap(street ? b : f, P(xa, low(u), s), P(xb, 8.74f, s), Vec3(.04f, 0, 0), kPaint);
            strap(street ? b : f, P(xa, 8.74f, s), P(xb, low(v), s), Vec3(.04f, 0, 0), kPaintDark);
            bar(f, P(xa, low(u), s), P(xa, 8.74f, s), X * .035f, Z * .05f, kPaint);
        }
        if (street) for (int i = 1; i < n; ++i) ball(k.close.at(mid).of(NySkin::Metal), P(lerpf(x0, x1, (float)i / (float)n),
            low((float)i / (float)n) - .06f, s), Vec3(.045f, .04f, .045f), kCream, 4, 6);
    }
    for (int i = 0; i <= 3; ++i) {                                     // cross frames between the girders of a track
        const float x = lerpf(x0, x1, ((float)i + .5f) / 4.0f);
        for (float t : { -queensel::kTrack, queensel::kTrack })
            strap(k.fine.at(P(x, 0, t)).of(NySkin::Metal), P(x, 8.22f, t - kGauge), P(x, 8.6f, t + kGauge), Y * .04f, kPaintDark);
    }
    // The tops of the ties are somewhere to stand, if a man should get down there.
    slabSolid(k.out, P(x0, 8.42f, -kFascia - .15f), P(x1, kTieTop, kFascia + .15f), Surface::Wood);
}

// ---- track --------------------------------------------------------------------
Line trackLine(float x0, float x1, int way) {
    Line l;
    for (float x = x0; x < x1 - .1f; x += 40.0f) l.push_back(P(x, kTieTop, -(float)way * queensel::kTrack));
    l.push_back(P(x1, kTieTop, -(float)way * queensel::kTrack));
    return l;
}
void track(Layers& k) {
    auto wood = [&](const Vec3& p) -> SimpleMeshData& { return k.fine.at(p).of(NySkin::Wood); };
    for (int way : { 1, -1 }) {
        const float z = -(float)way * queensel::kTrack;
        const Line l = trackLine(kElX0, kElX1, way);
        ties(wood, l, .70f, 1.30f, .20f, true, seedAt(z, 7, 1));
        for (size_t i = 0; i + 1 < l.size(); ++i) {
            rails(k.base.at(l[i]).of(NySkin::Metal), { l[i], l[i + 1] }, .14f);
            NyPart& f = k.fine.at(l[i]);
            for (float g : { -1.18f, 1.18f }) bar(f.of(NySkin::Wood), P(l[i].x, kTieTop + .055f, z + g), P(l[i + 1].x, kTieTop + .055f, z + g),
                Z * .07f, Y * .055f, kTie * .8f);
        }
        // The third rail under its board, on the side away from the platforms; none where the points are.
        const float in = z * (1 - 1.42f / queensel::kTrack);
        for (float x = kElX0; x < kElX1 - 1; x += 16.0f) {
            const float e = std::min(x + 16.0f, kElX1);
            if ((e > kCross[0][0] && x < kCross[0][1]) || (e > kCross[1][0] && x < kCross[1][1])) continue;
            NyPart& f = k.fine.at(P(x, 0, in));
            bar(f.of(NySkin::Metal), P(x, 8.99f, in), P(e, 8.99f, in), Z * .035f, Y * .045f, kRust);
            bar(f.of(NySkin::Wood), P(x, 9.115f, in), P(e, 9.115f, in), Z * .10f, Y * .018f, Vec3(.55f, .50f, .36f));
        }
    }
    // The footway on either side, and its railing, where there is no platform.
    for (float s : { -1.0f, 1.0f })
        for (float x = kElX0; x < kElX1 - 1; x += 4.0f) {
            const float e = std::min(x + 4.0f, kElX1);
            if (inPlatform(.5f * (x + e), 2.0f)) continue;
            NyPart& f = k.fine.at(P(x, 0, s));
            for (float o : { 3.62f, 3.88f, 4.14f, 4.40f }) bar(f.of(NySkin::Wood), P(x, 8.90f, s * o), P(e, 8.90f, s * o), Z * .115f, Y * .035f,
                kPlank * (o > 4 ? .85f : .95f));
            for (float y : { .55f, 1.05f }) bar(f.of(NySkin::Metal), P(x, 8.86f + y, s * 4.56f), P(e, 8.86f + y, s * 4.56f), Z * .022f, Y * .022f,
                kPaint);
            for (float u : { 0.0f, 2.0f }) bar(f.of(NySkin::Metal), P(x + u, 8.84f, s * 4.56f), P(x + u, 9.91f, s * 4.56f), X * .025f, Z * .035f,
                kPaint);
        }
    // The parapets as one box between each two platforms.
    float from = kElX0;
    for (int i = 0; i <= queensel::kStations; ++i) {
        const float to = i < queensel::kStations ? queensel::kStationX[i] - queensel::kPlatformHalf : kElX1;
        for (float a = from; to - a > 1; a += 60.0f)
            for (float s : { -1.0f, 1.0f }) slabSolid(k.out, P(a, kTieTop, s * 4.51f), P(std::min(a + 60.0f, to), 9.95f, s * 4.61f), Surface::Metal);
        if (i < queensel::kStations) from = queensel::kStationX[i] + queensel::kPlatformHalf;
    }
    // Points: the way over for a train that leaves the end of the line, its long ties and its motor.
    for (int e = 0; e < 2; ++e) {
        const int way = e ? -1 : 1;
        Line l;
        for (int i = 0; i <= 24; ++i) { const float x = lerpf(kCross[e][0], kCross[e][1], (float)i / 24.0f);
            l.push_back(Vec3(x, kTieTop + .004f, queensel::trackZ(x, way))); }
        for (size_t i = 0; i + 1 < l.size(); ++i) rails(k.base.at(l[i]).of(NySkin::Metal), { l[i], l[i + 1] }, .14f);
        for (float x = kCross[e][0] + 9; x < kCross[e][1] - 9; x += .70f) bar(wood(P(x + .31f, 0, 0)), P(x + .31f, 8.755f, -.86f),
            P(x + .31f, 8.755f, .86f), X * .11f, Y * .10f, kTie);
        for (float x : { kCross[e][0] + 1.5f, kCross[e][1] - 1.5f }) {
            const float s = queensel::trackZ(x, way) > kElZ ? 1.0f : -1.0f;
            NyPart& c = k.fine.at(P(x, 0, s));
            slab(c.of(NySkin::Metal), P(x - .5f, 8.94f, s * 3.62f), P(x + .5f, 9.22f, s * 4.1f), Vec3(.30f, .31f, .30f));
            bar(c.of(NySkin::Brushed), P(x, 9.0f, s * 1.4f), P(x, 9.0f, s * 3.64f), X * .03f, Y * .02f, kSteel);
        }
    }
}

// Signals stand outside the track they are for, just past each platform's leaving end.
void signalPost(Layers& k, float x, int way) {
    const float s = way > 0 ? -1.0f : 1.0f;
    const Vec3 at = P(x, kTieTop + .05f, s * 4.28f);
    SimpleMeshData& m = k.fine.at(at).of(NySkin::Metal);
    rod(m, at, at + Y * 3.0f, .055f, .045f, kPaintDark, 7);
    const Vec3 c = at + Y * 2.62f;
    box(m, c, Vec3(.10f, .36f, .15f), Vec3(.03f, .03f, .03f));
    for (float y : { -.16f, .16f }) hoop(m, c + Vec3(-(float)way * .19f, y, 0), Y, Z, .10f, -HALF_PI, HALF_PI, 6, X * .09f, .008f,
        Vec3(.04f, .04f, .04f));
    box(m, c - Y * .62f, Vec3(.02f, .13f, .17f), kCream);
}

// Where the rails stop: buffers, a lamp, a wall of planks with the line's name on it for the street to read.
void lineEnd(Layers& k, float x, float way) {
    for (float t : { -queensel::kTrack, queensel::kTrack }) bumper(k, P(x - way * 1.6f, kElRailY, t), X * way);
    const float e = x + way * .25f;
    NyPart& b = k.base.at(P(x, 0, 0));
    for (int i = 0; i < 9; ++i) slab(b.of(NySkin::Wood), P(e - .04f, 8.5f + .27f * (float)i, -4.7f), P(e + .04f, 8.75f + .27f * (float)i, 4.7f),
        i & 1 ? kCream : kCream * .9f);
    for (float o : { -4.55f, -1.5f, 1.5f, 4.55f }) bar(b.of(NySkin::Enamel), P(e, 8.1f, o), P(e, 11.4f, o), X * .09f, Z * .06f, kPaint);
    for (int i = 0; i < 6; ++i) {                                      // a scalloped crown, as on the platforms
        const float o = -3.75f + 1.5f * (float)i;
        for (float d : { -1.0f, 1.0f }) for (int j = 0; j < 6; ++j) {
            const float a = PI * (float)j / 6.0f, c = PI * (float)(j + 1) / 6.0f;
            tri(b.of(NySkin::Wood), X * d, P(e + d * .03f, 10.93f, o), P(e + d * .03f, 10.93f + .5f * std::sin(a), o - .74f * std::cos(a)),
                P(e + d * .03f, 10.93f + .5f * std::sin(c), o - .74f * std::cos(c)), kPaint);
        }
    }
    text(k.fine.at(P(x, 0, 0)).of(NySkin::Metal), P(e + way * .05f, 9.55f, 0), X * way,
        .62f * std::min(1.0f, 8.4f / textWidth("MERIDIAN AVENUE LINE", .62f)), "MERIDIAN AVENUE LINE", kOxblood);
    slabSolid(k.out, P(e - .1f, 8.4f, -4.7f), P(e + .1f, 10.9f, 4.7f), Surface::Wood);
}
} // namespace

ElPlan elPlan(const Town& town) {
    ElPlan p;
    // Iron that is on the kerb already: lamps, hydrants, bins, letter boxes.
    std::vector<float> taken[2];
    auto note = [&](const Vec3& v) { if (std::fabs(std::fabs(v.z - kElZ) - 8.0f) < 1.3f) taken[v.z > kElZ].push_back(v.x); };
    for (const NyBlock& b : town.blocks) {
        for (const CityLamp& l : b.lamps) note(l.pos);
        for (const CityFixture& f : b.fixtures) note(f.base);
        for (const NyTree& t : b.trees) note(t.pos);
    }
    auto clear = [&](float x) {
        for (const auto& side : taken) for (float t : side) if (std::fabs(t - x) < .95f) return false;
        return true;
    };
    for (int i = 0; i + 1 < kCols; ++i) {
        // Behind the corner of each cross street, so that its roadway is one long span.
        const float a = i ? kX[i] + kerbX(i) + 1.7f : kElX0 + .6f, b = std::min(kX[i + 1] - kerbX(i + 1) - 1.7f, kElX1 - .6f);
        const int n = std::max(1, (int)std::lround((b - a) / 15.4f));
        for (int j = 0; j <= n; ++j) {
            const float x = lerpf(a, b, (float)j / (float)n);
            float best = x;
            for (int q = 0; q < 17; ++q) { best = x + .3f * (float)((q + 1) / 2) * (q & 1 ? 1.0f : -1.0f); if (clear(best)) break; }
            p.bents.push_back(best);
        }
    }
    for (int i = 0; i < queensel::kStations; ++i) {
        size_t best = 0;
        for (size_t j = 0; j + 1 < p.bents.size(); ++j)
            if (std::fabs(.5f * (p.bents[j] + p.bents[j + 1]) - queensel::kStationX[i]) < std::fabs(.5f * (p.bents[best] + p.bents[best + 1]) - queensel::kStationX[i])) best = j;
        const float a = p.bents[best] + .48f, b = p.bents[best + 1] - .48f;
        p.stops.push_back({ i, .5f * (a + b), .5f * (b - a), i & 1 ? -1.0f : 1.0f });
    }
    return p;
}
} // namespace rail

void railway(const Here& h, NyDetail& out) {
    using namespace rail;
    Layers k(out, 46.0f, 21.0f);
    const ElPlan p = elPlan(h.town);
    for (float x : p.bents) portal(k, x);
    for (size_t i = 0; i + 1 < p.bents.size(); ++i) {
        bool street = false;
        for (int c = 1; c + 1 < kCols; ++c) street = street || (p.bents[i] < kX[c] && p.bents[i + 1] > kX[c]);
        bool house = false;                        // the ticket house takes the room under the lattice
        for (const ElStop& s : p.stops) house = house || (p.bents[i] < s.x && p.bents[i + 1] > s.x);
        span(k, p.bents[i], p.bents[i + 1], street, house);
    }
    track(k);
    for (int i = 0; i < queensel::kStations; ++i)
        for (int way : { 1, -1 }) {
            const float x = queensel::kStationX[i] + (float)way * (queensel::kPlatformHalf + 4.0f);
            if (x > kElX0 + 20 && x < kElX1 - 20) signalPost(k, x, way);
        }
    lineEnd(k, kElX0, -1.0f);
    lineEnd(k, kElX1, 1.0f);
    for (const ElStop& s : p.stops) elStation(s, k);
    k.finish();
}
} // namespace queenspart

namespace queensel {
const char* stationName(int i) {
    static const char* const n[kStations] = { "GANTRY ST", "DAMSON ST", "LARCH ST", "EXPOSITION ST", "PAVILION ST" };
    return n[i];
}
float trackZ(float x, int way) {
    using queenspart::rail::kCross;
    const float *a = kCross[0], *b = kCross[1];
    // Eastbound it starts on the platform it came in at, the north one, and crosses; westbound the same at the other end.
    const float t = way > 0 ? smoothstep01((x - a[0]) / (a[1] - a[0])) : smoothstep01((b[1] - x) / (b[1] - b[0]));
    return queens::kElZ + kTrack * (float)way * (1 - 2 * t);
}
bool covers(const queens::Town& town, float x, float z, float r) {
    using namespace queenspart::rail;
    static const ElPlan p = elPlan(town);
    const float off = std::fabs(z - queens::kElZ);
    if (off > kStair1 + .2f + r || off < kColumn - .35f - r) return false;
    if (off < kColumn + .35f + r) for (float b : p.bents) if (std::fabs(b - x) < .35f + r) return true;
    if (off < kStair0 - .15f - r) return false;
    for (const ElStop& s : p.stops) {
        const float t = (x - s.x) * s.w;
        if (t > s.footA() - .4f - r && t < -s.half + kLanding + r) return true;
        if (t > s.half - kLanding - r && t < s.topB() + 1.9f + r) return true;
    }
    return false;
}
} // namespace queensel
} // namespace pm
