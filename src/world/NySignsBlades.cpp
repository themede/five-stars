// NySignsBlades.cpp - signs that stick out over the pavement: blades, arrows, discs,
// theatre marquees, clocks.
#include "NySignsHang.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nysign {
using S = NySkin;
namespace {
std::string capitals(const std::string& s) {                        // plain letters only: accents keep their case
    std::string o = s;
    for (char& c : o) if (c >= 'a' && c <= 'z') c = (char)(c - 32);
    return o;
}
// The word that goes down a blade: the trade's own, or a short name.
std::string upright(const std::string& name, const Trade& t) {
    const std::string what = t.what;
    const int n = signtype::letters(name.c_str());
    bool plain = true;
    for (char c : name) plain = plain && (unsigned char)c < 128 && c != '&' && c != '\'';
    if (plain && n <= 9 && name.find(' ') == std::string::npos) return capitals(name);
    return what.substr(0, what.find(' '));
}
float bladeArm(float wide) { return .16f + .5f * wide; }            // from the wall to the middle of the sign

void arms(const Inks& k, const Wall& w, float y0, float y1, float reach) {
    SimpleMeshData& m = skin(k.mid, S::Metal);
    for (float y : { y0, y1 }) nymesh::beam(m, w.at(0, y, -.02f), w.at(0, y, reach), .028f, hue::iron);
    nymesh::beam(m, w.at(0, y1 + .55f, -.01f), w.at(0, y1, reach * .9f), .010f, hue::iron);
}
} // namespace

BladeSize bladeSize(Blade b, const std::string& name, float most) {
    const int n = std::max(3, std::min(10, signtype::letters(name.c_str())));
    switch (b) {
    case Blade::Column: { const float h = std::min(most, .62f * (float)n + .5f); return { h, std::min(.82f, .95f * h / (float)n), .22f }; }
    case Blade::Neon: { const float h = std::min(most, .52f * (float)n + 1.5f); return { h, std::min(.95f, 1.0f * h / ((float)n + 2)), .16f }; }
    case Blade::Bulbs: { const float h = std::min(most, .74f * (float)n + .9f); return { h, std::min(1.15f, 1.15f * h / (float)n), .30f }; }
    case Blade::Arrow: return { std::min(most, 2.3f), 1.15f, .16f };
    case Blade::Disc: return { std::min(most, 1.15f), 1.15f, .12f };
    default: return { std::min(most, 1.35f), 1.0f, .08f };
    }
}

void bladeSign(const Inks& k, const Wall& w, Blade b, const Trade& t, const std::string& name, const BladeSize& s, Dice& g) {
    const float hx = .5f * s.wide, hy = .5f * s.high, hz = .5f * s.thick;
    const Wall mid = w.to(0, hy, bladeArm(s.wide));
    const std::string word = upright(name, t);
    const int letters = std::max(1, signtype::letters(word.c_str())), gas = g.n(8);
    Vec3 board = t.board, ink = t.ink;
    if (std::max(bright(board), bright(ink)) < 2.6f * std::min(bright(board), bright(ink))) ink = inkOn(board);
    const Vec3 dark = lerp(hue::black, board, .3f);
    SimpleMeshData& metal = skin(k.mid, S::Metal);
    SimpleMeshData& glow = k.mid->glow;
    arms(k, w, b == Blade::Disc ? hy : .22f * s.high, b == Blade::Disc ? s.high : .80f * s.high, b == Blade::Disc ? bladeArm(s.wide) : .16f);
    const Wall flat = mid.side(1);                                  // the sheet itself; reads along the wall
    for (float e : { 1.0f, -1.0f }) {
        const Wall f = mid.side(e);
        switch (b) {
        case Blade::Column: case Blade::Bulbs: {
            if (e > 0) box(metal, flat, 0, 0, 0, hx, hy, hz, board, Free);
            const bool rich = b == Blade::Bulbs;
            const float top = hy - (rich ? .30f : .16f), room = 2 * top;
            Letters l;
            l.look = rich ? Look::Deco : Look::Grotesk; l.room = 1.5f * hx;
            l.high = std::min(rich ? .56f : .52f, room / (1.30f * (float)letters - .30f));
            column(glow, f, word, 0, top, hz + .014f, l, (bright(ink) > .2f ? ink : hue::white) * 1.1f,
                letters > 1 ? (room - l.high) / (l.high * (float)(letters - 1)) : 1.3f);
            frame(metal, f, 0, 0, hz + .006f, hx, hy, .03f, ink);
            if (rich) for (int p = 0; p < 1; ++p) chain(glow, f, 0, 0, hz + .02f, hx - .045f, hy - .045f, .16f, .022f, tube::yellow);
            else frame(glow, f, 0, 0, hz + .012f, hx - .05f, hy - .05f, .012f, tube::of(gas) * .8f);
            break; }
        case Blade::Neon: {
            if (e > 0) box(metal, flat, 0, 0, 0, hx, hy, hz, dark, Free);
            const float pic = t.tube == Tube::None ? 0 : 1.7f * hx, top = hy - .16f - pic - (pic > 0 ? .10f : 0), room = top + hy - .16f;
            if (pic > 0) tubePicture(glow, f, t.tube, 0, hy - .14f - .5f * pic, hz + .05f, .92f * pic, .013f);
            Letters l;
            l.look = Look::Grotesk; l.room = 1.35f * hx; l.high = std::min(.46f, room / (1.30f * (float)letters - .30f));
            // A tube needs its letters set one by one: the column in tube.
            const float lead = letters > 1 ? (room - l.high) / (float)(letters - 1) : 0;
            size_t at = 0;
            for (int i = 0; i < letters && at < word.size(); ++i) {
                size_t n = 1;
                while (at + n < word.size() && ((unsigned char)word[at + n] & 0xC0) == 0x80) ++n;
                neonText(glow, f, word.substr(at, n), 0, top - l.high - lead * (float)i, hz + .05f, l, .015f, tube::of(gas));
                at += n;
            }
            neon(glow, f, { { -hx + .05f, -hy + .05f }, { hx - .05f, -hy + .05f }, { hx - .05f, hy - .05f }, { -hx + .05f, hy - .05f } }, 0, 0,
                hz + .04f, 1, .013f, tube::of(gas + 3), true);
            break; }
        case Blade::Arrow: {                                        // bends over and points down at the door
            const std::vector<Pt> shape{ { -.42f, .50f }, { .42f, .50f }, { .42f, -.10f }, { .50f, -.10f }, { 0, -.50f }, { -.50f, -.10f },
                { -.42f, -.10f } };
            std::vector<Pt> p = shape;
            for (Pt& q : p) { q.x *= s.wide; q.y *= s.high; }
            cut(metal, f, p, 0, 0, hz, 1, board);
            if (e > 0) for (size_t i = 0; i < p.size(); ++i) {     // the edge between the two sheets
                const Pt a = p[i], c = p[(i + 1) % p.size()];
                const Vec3 out = normalize(flat.u * (a.y - c.y) + kUpward * (c.x - a.x));
                nymesh::facing(metal, out * (i == 0 && a.y > 0 && c.y > 0 ? 1.0f : 1.0f), flat.at(a.x, a.y, -hz), flat.at(c.x, c.y, -hz),
                    flat.at(c.x, c.y, hz), flat.at(a.x, a.y, hz), ink);
                nymesh::facing(metal, -out, flat.at(a.x, a.y, -hz), flat.at(c.x, c.y, -hz), flat.at(c.x, c.y, hz), flat.at(a.x, a.y, hz), ink);
            }
            const float step = .15f;
            for (size_t i = 0; i < p.size(); ++i) {
                const Pt a{ p[i].x * .90f, p[i].y * .93f }, c{ p[(i + 1) % p.size()].x * .90f, p[(i + 1) % p.size()].y * .93f };
                const float len = std::hypot(c.x - a.x, c.y - a.y); const int n = std::max(1, (int)(len / step));
                for (int j = 0; j < n; ++j) bulb(glow, f, a.x + (c.x - a.x) * (float)j / (float)n, a.y + (c.y - a.y) * (float)j / (float)n,
                    hz + .012f, .022f, tube::yellow);
            }
            Letters l;
            l.look = Look::Heavy; l.room = .66f * s.wide; l.high = .26f;
            const std::vector<std::string> say = signtype::wrap(name.c_str(), signtype::face(l.look), l.high, l.room);
            for (size_t i = 0; i < say.size() && i < 3; ++i) text(glow, f, say[i], 0, .22f * s.high - .33f * (float)i, hz + .012f, l,
                hue::white * 1.2f);
            break; }
        case Blade::Disc: {
            if (e > 0) { const std::vector<Pt> r = arc(0, 0, hx, hx, 0, TWO_PI, 20);
                for (size_t i = 0; i + 1 < r.size(); ++i) {
                const Vec3 out = flat.u * (.5f * (r[i].x + r[i + 1].x) / hx) + kUpward * (.5f * (r[i].y + r[i + 1].y) / hx);
                nymesh::facing(metal, normalize(out), flat.at(r[i].x, r[i].y, -hz), flat.at(r[i + 1].x, r[i + 1].y, -hz),
                flat.at(r[i + 1].x, r[i + 1].y, hz), flat.at(r[i].x, r[i].y, hz), ink); } }
            round(glow, f, 0, 0, hz, hx, hx, board * (bright(board) > .25f ? .14f : .45f), 20);
            stroke(skin(k.mid, S::Plaster), f, arc(0, 0, .93f * hx, .93f * hx, 0, TWO_PI, 20), 0, 0, hz + .012f, 1, .03f, ink);
            Letters l;
            l.look = Look::Heavy; l.high = .13f; l.room = 1.35f * hx;
            if (t.tube != Tube::None) paintedPicture(skin(k.mid, S::Plaster), f, t.tube, 0, .16f * hx, hz + .012f, 1.02f * hx, .024f, ink);
            else { l.high = .5f; text(skin(k.mid, S::Plaster), f, word.substr(0, 1), 0, -.04f, hz + .012f, l, ink); l.high = .13f; }
            text(skin(k.mid, S::Plaster), f, word, 0, -.62f * hx, hz + .012f, l, ink);
            break; }
        default: {                                                  // a shield on an iron arm, painted both sides
            const std::vector<Pt> p = smooth({ { -hx, hy }, { 0, hy * .90f }, { hx, hy }, { hx * .96f, -hy * .25f }, { 0, -hy },
                { -hx * .96f, -hy * .25f } }, true, 3);
            std::vector<Pt> in = p; for (Pt& q : in) { q.x *= .90f; q.y *= .92f; }
            cut(skin(k.mid, S::Wood), f, p, 0, 0, .020f, 1, ink); cut(skin(k.mid, S::Plaster), f, in, 0, 0, .032f, 1, board);
            Letters l;
            l.look = t.look; l.room = 1.6f * hx; l.high = .17f;
            const std::string small = std::string(t.what).substr(0, std::string(t.what).find(' '));
            if (t.tube != Tube::None) paintedPicture(skin(k.mid, S::Plaster), f, t.tube, 0, -.10f * hy, .044f, .85f * hx, .022f, ink);
            else { l.high = .42f; text(skin(k.mid, S::Plaster), f, name.substr(0, 1), 0, -.30f * hy, .044f, l, ink); l.high = .17f; }
            text(skin(k.mid, S::Plaster), f, small, 0, .52f * hy, .044f, l, ink);
            l.look = Look::Roman; l.high = .075f; l.room = .8f * hx;
            text(skin(k.mid, S::Plaster), f, "EST. " + std::to_string(1881 + g.n(1) + (int)(name.size() * 7 % 110)), 0, -.66f * hy, .044f, l, ink);
            break; }
        }
    }
}

Playing playing(Dice& g) {
    static const char* const house[12] = { "THE MERIDIAN", "THE ALCAZAR", "ORIEL THEATRE", "THE HALCYON", "GAIETY ROOF", "THE PALLADINE", "NEW EMERALD", "THE VANDERLYN", "STARLING PLAYHOUSE", "THE CORINTH", "THE LARKSPUR", "ODDFELLOWS STAGE" };
    static const char* const title[20] = { "GOODNIGHT, MRS. FINCH", "THE LAST FERRY", "TAP SHOES", "RAIN ON FOURTH STREET", "A HOUSE WITH NO KEYS",
        "ELEVATOR WALTZ", "THE BAKER'S DAUGHTERS", "SEVEN MINUTES LATE", "KING OF THE ROOFTOPS", "PAPER MOONLIGHT",
                                           "MY UNCLE THE GENIUS", "THE UNDERSTUDY", "CARDINAL SINS", "NOBODY TOLD ARTHUR", "BIG IN TOLEDO", "THE LONG INTERVAL", "SALT & VELVET", "HUSH, CHICAGO", "THE LAMPLIGHTERS", "TWELVE ANGRY AUNTS" };
    static const char* const with[14] = { "A NEW MUSICAL", "WITH DELPHINE ACHEBE", "LAST 3 WEEKS", "8 SHOWS A WEEK", "NOW IN ITS 6TH YEAR", "WITH ORSON VELDT", "\"I CRIED\" - THE EXAMINER", "TONIGHT AT 8", "MATINEE WED & SAT", "A PLAY IN TWO ACTS", "WITH IGNATIUS POOLE", "SOLD OUT. ASK ANYWAY", "FROM THE BOOK BY R. AMBLER", "OPENS FRIDAY" };
    const int a = g.n(12), b = g.n(20), c = g.n(14);
    return { house[a], title[b], with[c] };
}

void marquee(const Inks& k, const Wall& w, const Playing& p, float half, float deep, float y0, float y1) {
    const float mid = .5f * (y0 + y1), hy = .5f * (y1 - y0), z = .5f * deep + .12f, hz = .5f * deep;
    SimpleMeshData& metal = skin(k.mid, S::Metal);
    SimpleMeshData& glow = k.mid->glow;
    SimpleMeshData& ink = skin(k.mid, S::Plaster);
    box(metal, w, 0, mid, z, half, hy, hz, hue::wine, FaceTop | FaceBottom | FaceFront | FaceLeft | FaceRight);
    // Each lit face: opal, letters on rails, a double row of bulbs round it.
    const Wall front = w.to(0, mid, z + hz), left = w.to(-half, mid, z).side(-1), right = w.to(half, mid, z).side(1);
    int side = 0;
    for (const Wall* f : { &front, &left, &right }) {
        const float hx = side ? hz : half;
        sheet(glow, *f, 0, 0, .012f, hx - .16f, hy - .16f, hue::cream * .14f);
        frame(metal, *f, 0, 0, .008f, hx, hy, .15f, hue::gold);
        for (int i = 0; i < 2; ++i) { const float in = .035f + .075f * (float)i;
            if (i == 1 || side == 0) chain(glow, *f, 0, 0, .03f, hx - in, hy - in, .17f, .021f, i ? tube::red : tube::yellow); }
        for (float y : { -.30f, .08f }) box(ink, *f, 0, y * hy / .5f - .012f, .020f, hx - .18f, .006f, .004f, hue::steel, OnWall);
        Letters l;
        l.look = Look::Narrow; l.high = .50f * hy; l.room = 2 * hx - .5f;
        text(ink, *f, p.title, 0, .10f * hy, .030f, l, hue::black);
        l.high = .30f * hy; l.look = Look::Grotesk;
        text(ink, *f, p.with, 0, -.56f * hy, .030f, l, hue::red);
        ++side;
    }
    // Bulbs under the box light the pavement; the house's name stands on top of it.
    for (float x = -half + .3f; x < half - .2f; x += .42f) for (float q = z - hz + .3f; q < z + hz - .2f; q += .5f) {
        const Vec3 c = w.at(x, y0 - .012f, q);
        nymesh::facing(glow, Vec3(0, -1, 0), c - w.u * .05f - w.n * .05f, c + w.u * .05f - w.n * .05f, c + w.u * .05f + w.n * .05f,
        c - w.u * .05f + w.n * .05f, tube::yellow); }
    Letters l;
    l.look = Look::Deco; l.high = .52f; l.room = 1.7f * half;
    const float zn = z + hz - .16f, run = std::min(l.room, widthOf(p.house, l.look, l.high));
    neonText(glow, w, p.house, 0, y1 + .10f, zn + .05f, l, .020f, tube::red);
    for (float y : { .06f, .66f }) box(metal, w, 0, y1 + y, zn, .5f * run + .1f, .015f, .015f, hue::iron, Free);
    for (int i = 0; i < 5; ++i) box(metal, w, run * (.25f * (float)i - .5f), y1 + .33f, zn, .012f, .33f, .012f, hue::iron, Standing);
    for (float e : { -.85f, .85f }) nymesh::beam(metal, w.at(e * half, y1 + 1.5f, .02f), w.at(e * half, y1, z + .4f * hz), .018f, hue::iron);
    if (k.lamps) { CityLamp lamp; lamp.pos = w.at(0, y0 - .25f, z); lamp.color = Vec3(1.0f, .72f, .38f); lamp.intensity = 85; lamp.range = 10;
        k.lamps->push_back(lamp); }
}

void clockCase(const Inks& k, const Wall& w, const std::string& maker) {
    SimpleMeshData& m = skin(k.mid, S::Metal);
    const Wall c = w.to(0, 0, kClockOut).side(1);
    for (float y : { .15f, .62f }) nymesh::beam(m, w.at(0, y, -.02f), w.at(0, y > .3f ? .47f : .2f, kClockOut - .42f), .028f, hue::bottle * 1.6f);
    const std::vector<Pt> r = arc(0, 0, kClockRadius + .05f, kClockRadius + .05f, 0, TWO_PI, 24);
    for (size_t i = 0; i + 1 < r.size(); ++i) nymesh::facing(m, normalize(c.u * (r[i].x + r[i + 1].x) + kUpward * (r[i].y + r[i + 1].y)),
        c.at(r[i].x, r[i].y, -kClockThick), c.at(r[i + 1].x, r[i + 1].y, -kClockThick), c.at(r[i + 1].x, r[i + 1].y, kClockThick),
        c.at(r[i].x, r[i].y, kClockThick), hue::bottle * 1.6f);
    nymesh::lathe(m, w.at(0, kClockRadius + .04f, kClockOut), { { .14f, 0 }, { .10f, .08f }, { .03f, .14f }, { .045f, .20f }, { 0, .27f } },
        hue::gold, 8);
    for (float e : { 1.0f, -1.0f }) {
        const Wall f = w.to(0, 0, kClockOut).side(e);
        round(k.mid->glow, f, 0, 0, kClockThick - .02f, kClockRadius, kClockRadius, hue::cream * .14f, 24);
        stroke(m, f, r, 0, 0, kClockThick, 1, .07f, hue::gold);
        SimpleMeshData& ink = skin(k.fine, S::Plaster);
        for (int i = 0; i < 12; ++i) { const float a = TWO_PI * (float)i / 12, in = i % 3 ? .355f : .32f;
            stroke(ink, f, { { std::sin(a) * in, std::cos(a) * in }, { std::sin(a) * .40f, std::cos(a) * .40f } }, 0, 0, kClockThick - .008f, 1,
            i % 3 ? .016f : .034f, hue::black); }
        Letters l; l.look = Look::Roman; l.high = .045f; l.room = .44f; l.fine = 4;
        text(ink, f, maker, 0, .13f, kClockThick - .008f, l, hue::black);
    }
}

void blinkerCase(const Inks& k, const Wall& w) {
    const Wall f = w.to(0, .75f, .74f).side(1);
    box(skin(k.mid, S::Metal), f, 0, 0, 0, .52f, .62f, .05f, hue::black, Free);
    for (float e : { 1.0f, -1.0f }) frame(skin(k.mid, S::Metal), w.to(0, .75f, .74f).side(e), 0, 0, .056f, .52f, .62f, .025f, hue::red);
    arms(k, w, .35f, 1.15f, .22f);
}

void blinkerTubes(const Inks& k, const Wall& w, int picture) {
    // 0-1 a glass tipping, 2-4 an arrow running, 5 BAR with a bad tube, 6-7 LATE and OPEN, 8-9 a horse, 10 a dead BAR.
    for (float e : { 1.0f, -1.0f }) {
        const Wall f = w.to(0, .75f, .74f).side(e);
        SimpleMeshData& glow = k.mid->glow;
        Letters l; l.look = Look::Grotesk; l.high = .34f; l.room = .84f;
        if (picture < 2) {
            const float a = picture ? .35f : 0, c = std::cos(a), n = std::sin(a);
            for (const TubeLine& t : tubeOf(Tube::Cocktail)) { std::vector<Pt> p = t.p; for (Pt& q : p) q = { q.x * c - q.y * n, q.x * n + q.y * c };
                neon(glow, f, p, 0, 0, .085f, .092f, .011f, tube::of(t.col), t.closed); }
        } else if (picture < 5) {
            for (int i = 0; i < 3; ++i) if (i <= picture - 2) neon(glow, f,
                { { -.34f, .38f - .30f * (float)i }, { 0, .16f - .30f * (float)i }, { .34f, .38f - .30f * (float)i } }, 0, 0, .085f, 1, .016f,
                i == picture - 2 ? tube::yellow : tube::red);
        } else if (picture == 5 || picture == 10) {
            neonText(glow, f, "BAR", 0, -.10f, .085f, l, .014f, picture == 5 ? tube::red : tube::red * .12f);
            neon(glow, f, { { -.38f, -.28f }, { .38f, -.28f } }, 0, 0, .085f, 1, .012f, tube::blue);
        } else if (picture < 8) {
            neonText(glow, f, "OPEN", 0, .10f, .085f, l, .013f, picture == 7 ? tube::green : tube::green * .15f);
            neonText(glow, f, "LATE", 0, -.38f, .085f, l, .013f, picture == 6 ? tube::pink : tube::pink * .15f);
        } else tubePicture(glow, f, Tube::Horse, 0, picture == 9 ? .07f : -.03f, .085f, .80f, .012f, picture - 8);
    }
}

} // namespace nysign
} // namespace pm
