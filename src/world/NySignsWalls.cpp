// NySignsWalls.cpp - paint and paper on bricks: adverts a hundred years old, bills
// pasted over bills, notices to let, the menu by the door.
#include "NySignsHang.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nysign {
using S = NySkin;
namespace {
struct Ghost { const char *top, *name, *line, *foot; Look look; Vec3 ground, ink; Tube mark; int plan; };
const Ghost kGhosts[] = {
    { "DRINK", "Zeffro", "THE KIND THAT WAKES YOU", "5 CENTS EVERYWHERE", Look::Script, hue::green, hue::cream, Tube::None, 0 },
    { "ASK FOR", "HOBSCOTT", "PURE MIXED PAINT", "COVERS THE CITY", Look::Roman, hue::navy, hue::cream, Tube::None, 1 },
    { "FENWORTH & SONS", "HATS", "FELT - STRAW - SILK", "422 FOURTH ST. UPSTAIRS", Look::Heavy, hue::cream, hue::black, Tube::Hat, 2 },
    { "MOTHER BELL", "FLOUR", "NEVER FAILS TO RISE", "SOLD BY ALL GOOD GROCERS", Look::Narrow, hue::wine, hue::cream, Tube::Rooster, 1 },
    { "THE ORIGINAL", "KESTREL", "PIANOS. UPRIGHT & HONEST", "TERMS TO SUIT", Look::Roman, hue::black, hue::gold, Tube::Note, 0 },
    { "LODGING", "ROOMS 25c", "CLEAN BEDS - HOT WATER", "GENTLEMEN ONLY", Look::Narrow, hue::cream, hue::red, Tube::None, 3 },
    { "SMOKE NO OTHER", "Pasha Blue", "", "WE NO LONGER RECOMMEND IT", Look::Script, hue::blue, hue::cream, Tube::Moon, 0 },
    { "WAGONS, HARNESS", "GROSVENOR LIVERY", "HORSES BY THE DAY", "REAR ENTRANCE", Look::Slab, hue::cream, hue::brick, Tube::Horse, 2 },
    { "FOR A HEADACHE", "NERVOLINE", "OR FOR NO REASON AT ALL", "AT YOUR DRUGGIST", Look::Heavy, hue::yellow, hue::black, Tube::None, 1 },
    { "J. GOTTLIEB", "BUTTONS", "ONE MILLION IN STOCK", "WHOLESALE & RETAIL", Look::Slab, hue::white, hue::navy, Tube::None, 3 },
    { "WASH WITH", "Dolloway", "THE SOAP THAT FLOATS AWAY", "3 CAKES 10c", Look::Script, hue::red, hue::white, Tube::None, 0 },
    { "NORTH STAR", "ICE & COAL", "BOTH DELIVERED DAILY", "TEL. 4-1100", Look::Narrow, hue::navy, hue::white, Tube::Star, 2 },
};

// Weather: bricks come through. Patches of the wall's own colour, more towards the edges.
void wear(SimpleMeshData& m, const Wall& w, float half, float high, float z, const Vec3& brick, Dice& g, int n) {
    for (int i = 0; i < n; ++i) {
        const bool edge = g.chance(.65f); const float a = g.in(-1, 1), b = edge ? (g.chance(.5f) ? 1.0f : -1.0f) * g.in(.80f, .98f) : g.in(-.8f, .8f);
        const float x = (i & 1 ? a : b) * half, y = (i & 1 ? b : a) * high, r = g.in(.10f, .55f);
        std::vector<Pt> p;
        const float rx = std::min(r * 1.6f, half - std::fabs(x)), ry = std::min(r, high - std::fabs(y));
        if (rx < .06f || ry < .06f) continue;
        for (int j = 0; j < 9; ++j) { const float t = TWO_PI * (float)j / 9, k = g.in(.55f, 1.0f);
            p.push_back({ std::cos(t) * rx * k, std::sin(t) * ry * k }); }
        cut(m, w, p, x, y, z, 1, brick);
    }
}
} // namespace

int ghostCount() { return (int)(sizeof kGhosts / sizeof kGhosts[0]); }

void ghostAdvert(const Inks& k, const Wall& w, int which, float half, float high, const Vec3& brick, Dice& g) {
    const Ghost& a = kGhosts[which];
    SimpleMeshData& m = skin(k.big, S::Plaster);
    const float faded = g.in(.38f, .62f), z = .012f;
    auto old = [&](const Vec3& c) { return lerp(brick, c, faded); };
    const Vec3 ground = old(a.ground), ink = lerp(brick, a.ink, std::min(.85f, faded + .22f));
    Letters l;
    l.room = 1.8f * half;
    auto say = [&](const char* s, float y, float size, Look look, const Vec3& c, float out = .018f, float x = 0, float room = 0) { l.high = size;
        l.look = look; l.room = room > 0 ? room : 1.8f * half; if (*s) text(m, w, s, x, y, z + out, l, c); };
    sheet(m, w, 0, 0, z, half, high, ground);
    if (a.plan == 0) {                                              // a flourish under a great name
        say(a.top, .56f * high, .17f * high, Look::Roman, ink);
        say(a.name, -.18f * high, .52f * high, a.look, old(hue::black), .012f, .02f * half);
        say(a.name, -.15f * high, .52f * high, a.look, ink, .024f);
        stroke(m, w, smooth({ { -.72f * half, -.30f * high }, { -.2f * half, -.42f * high }, { .4f * half, -.32f * high },
            { .78f * half, -.22f * high } }, false, 4), 0, 0, z + .018f, 1, .045f * high, ink);
        say(a.line, -.60f * high, .13f * high, Look::Grotesk, ink); say(a.foot, -.84f * high, .10f * high, Look::Grotesk, ink);
    } else if (a.plan == 1) {                                       // a band across, the name on it
        sheet(m, w, 0, .04f * high, z + .012f, half, .32f * high, ink);
        say(a.top, .54f * high, .20f * high, Look::Slab, ink); say(a.name, -.17f * high, .42f * high, a.look, ground, .026f);
        say(a.line, -.52f * high, .14f * high, Look::Narrow, ink); say(a.foot, -.80f * high, .12f * high, Look::Grotesk, ink);
    } else if (a.plan == 2) {                                       // a picture to the left
        const float x = -.62f * half; round(m, w, x, .02f * high, z + .012f, .30f * half, std::min(.62f * high, .30f * half), ink, 20);
        paintedPicture(m, w, a.mark, x, .02f * high, z + .024f, std::min(.80f * high, .40f * half), .05f * high, ground);
        say(a.top, .50f * high, .17f * high, Look::Roman, ink, .018f, .28f * half, 1.15f * half);
        say(a.name, -.10f * high, .42f * high, a.look, ink, .018f, .32f * half, 1.15f * half);
        say(a.line, -.44f * high, .13f * high, Look::Grotesk, ink, .018f, .32f * half, 1.15f * half);
        say(a.foot, -.80f * high, .12f * high, Look::Grotesk, ink);
    } else {                                                        // a hand in a border
        frame(m, w, 0, 0, z + .012f, .96f * half, .94f * high, .03f * high, ink);
        say(a.top, .46f * high, .26f * high, Look::Slab, ink); say(a.name, -.12f * high, .42f * high, a.look, ink);
        say(a.line, -.46f * high, .15f * high, Look::Grotesk, ink); say(a.foot, -.78f * high, .13f * high, Look::Grotesk, ink);
    }
    if (a.mark != Tube::None && a.plan < 2) for (float e : { -.84f, .84f }) paintedPicture(m, w, a.mark, e * half, .66f * high, z + .018f,
        .34f * high, .035f * high, ink);
    wear(m, w, half, high, z + .040f, brick, g, 8 + (int)(half * high * .35f));
}

void posterRow(const Inks& k, const Wall& w, float half, float y0, float y1, Dice& g) {
    static const char* const bill[14][4] = { { "LATE TRAIN", "SOUL REVUE", "SAT 9 PM", "THE CROW'S NEST" }, { "MOTH", "THE NEW RECORD", "OUT FRIDAY", "TIN EAR" }, { "STRIKE!", "GARMENT WORKERS", "NOON MONDAY", "BRING A HAT" }, { "FIGHT NIGHT", "ACHEBE v. DUFFY", "10 ROUNDS", "ST. ANNE'S HALL" }, { "WHO IS", "LENA GRAUER?", "", "" },
        { "THE LAST FERRY", "A NEW PLAY", "ORIEL THEATRE", "8 PM" }, { "MISSING", "GREY PARROT", "KNOWS TOO MUCH", "CALL ANY TIME" }, { "FREE", "ENGLISH CLASSES", "TUES & THURS", "PUBLIC LIBRARY" }, { "NIGHT BIRDS", "TWO SETS", "NO COVER", "BASEMENT DOOR" }, { "MAYOR AGAIN?", "THINK ABOUT IT", "VOTE", "" }, { "CIRCUS", "ONE WEEK ONLY", "NO TIGERS", "PLENTY OF CLOWNS" },
        { "ROLLER DISCO", "SUNDAYS", "PIER ELEVEN", "SKATES $4" }, { "ZEFFRO", "WAKES YOU", "", "" },
            { "POEMS", "READ ALOUD", "BY STRANGERS", "FREE WINE" } };
    static const Look look[5] = { Look::Heavy, Look::Narrow, Look::Slab, Look::Grotesk, Look::Deco };
    static const Vec3 paper[9] = { hue::yellow, hue::white, hue::orange, hue::pink, hue::sky, hue::red, hue::paper, hue::lime, hue::black };
    SimpleMeshData& m = skin(k.fine, S::Plaster);
    const float h = std::min(.45f, .5f * (y1 - y0)), hw = .68f * h, mid = .5f * (y0 + y1);
    // Last month's under this month's: torn scraps that show between the new ones.
    for (float x = -half + .2f; x < half - .2f; x += .55f) { const Vec3 c = paper[g.n(9)] * .7f; std::vector<Pt> p;
        for (int j = 0; j < 7; ++j) { const float t = TWO_PI * (float)j / 7, r = g.in(.6f, 1);
        p.push_back({ std::cos(t) * r * .19f, std::sin(t) * r * h * .9f }); } cut(m, w, p, x, mid + g.in(-.05f, .05f), .010f, 1, c); }
    int last = -1;
    for (float x = -half + hw; x < half - hw + .01f; ) {
        int b = g.n(14); if (b == last) b = (b + 5) % 14;
        last = b;
        const int run = g.chance(.45f) ? 2 : 1;                     // the same bill twice in a row, as billposters do
        const Vec3 c = paper[g.n(9)], ink = inkOn(c), second = bright(c) > .25f ? hue::red : hue::yellow; const Look f = look[g.n(5)];
        const int plan = g.n(3); const Tube pic = (Tube)g.n((int)Tube::Count);
        for (int r = 0; r < run && x < half - hw + .01f; ++r, x += 2 * hw + .025f) {
            const float y = mid + g.in(-.03f, .03f);
            sheet(m, w, x, y, .022f, hw, h, c);
            Letters l;
            l.look = f; l.room = 1.75f * hw; l.high = .24f * h; l.fine = 4;
            if (plan == 0) { round(m, w, x, y + .12f * h, .030f, .74f * hw, .74f * hw, second, 14);
                paintedPicture(m, w, pic, x, y + .12f * h, .038f, 1.05f * hw, .012f, c); l.high = .20f * h;
                text(m, w, bill[b][0], x, y + .70f * h, .030f, l, ink); }
            else if (plan == 1) { sheet(m, w, x, y + .42f * h, .030f, hw, .30f * h, second); l.high = .34f * h;
                text(m, w, bill[b][0], x, y + .25f * h, .038f, l, c); paintedPicture(m, w, pic, x, y - .12f * h, .030f, .42f * h, .010f, ink); }
            else { l.high = .30f * h; text(m, w, bill[b][0], x, y + .48f * h, .030f, l, second);
                for (int q = 0; q < 4; ++q) sheet(m, w, x, y + (.24f - .10f * (float)q) * h, .030f, .86f * hw * (1 - .18f * (float)q), .025f * h,
                ink); }
            l.look = Look::Grotesk;
            for (int q = 1; q < 3; ++q) { l.high = (q == 1 ? .13f : .095f) * h;
                if (*bill[b][q]) text(m, w, bill[b][q], x, y - (.34f + .20f * (float)q) * h + .02f, .030f, l, ink); }
        }
    }
    for (int i = 0; i < (int)half; ++i) { const float x = g.in(-half, half) * .95f, y = g.chance(.5f) ? y0 - .08f : y1 + .08f, r = .045f;
        round(m, w, x, y, .046f, r, r, paper[g.n(8)], 8);
        paintedPicture(m, w, (Tube)g.n((int)Tube::Count), x, y, .054f, 1.5f * r, .005f, hue::black); }
}

void toLet(const Inks& k, const Wall& w, Dice& g) {
    static const char* const what[7][3] = { { "FOR RENT", "STORE & BASEMENT", "OWNER ON PREMISES" },
        { "RETAIL SPACE", "AVAILABLE", "HARTIGAN REALTY" }, { "FOR LEASE", "1,200 SQ FT", "HEAT INCLUDED" },
        { "LOST OUR LEASE", "THANK YOU, NEIGHBORS", "38 YEARS" }, { "MOVED", "ACROSS THE STREET", "SAME PRICES" },
        { "COMING SOON", "SOMETHING WITH AVOCADO", "" }, { "TO LET", "SUITS ANY BUSINESS", "INQUIRE UPSTAIRS" } };
    const int i = g.n(7); static const Vec3 card[4] = { hue::red, hue::white, hue::yellow, hue::blue }; const Vec3 c = card[g.n(4)], ink = inkOn(c);
    SimpleMeshData& m = skin(k.fine, S::Plaster);
    sheet(m, w, 0, 0, 0, .62f, .40f, c); frame(m, w, 0, 0, .008f, .59f, .37f, .012f, ink);
    Letters l; l.look = Look::Narrow; l.room = 1.08f; l.high = .22f; text(m, w, what[i][0], 0, .07f, .008f, l, ink);
    l.look = Look::Grotesk; l.high = .085f; text(m, w, what[i][1], 0, -.09f, .008f, l, ink); l.high = .065f;
    text(m, w, what[i][2], 0, -.21f, .008f, l, ink);
    l.high = .08f; char tel[24]; std::snprintf(tel, sizeof tel, "555-01%02d", g.n(100)); text(m, w, tel, 0, -.33f, .008f, l, ink);
}

void menuCase(const Inks& k, const Wall& w, const Trade& t, const std::string& name, Dice& g) {
    SimpleMeshData& m = skin(k.fine, S::Plaster);
    box(skin(k.fine, S::Wood), w, 0, 0, .02f, .16f, .23f, .02f, hue::timber); sheet(m, w, 0, 0, .046f, .135f, .205f, hue::white);
    Letters l; l.look = t.look; l.room = .24f; l.high = .026f; l.fine = 3; text(m, w, name, 0, .155f, .050f, l, hue::black);
    const std::vector<std::string> d = wordsOf(t.says);
    for (int i = 0; i < 4; ++i) {
        const float y = .10f - .070f * (float)i; l.look = Look::Grotesk; l.high = .014f; l.lie = Lie::Left; l.room = .17f;
        text(m, w, d[(size_t)i % d.size()], -.12f, y, .050f, l, hue::black);
        l.lie = Lie::Right; l.room = .06f; text(m, w, std::to_string(6 + g.n(23)), .12f, y, .050f, l, hue::red);
    }
}

} // namespace nysign
} // namespace pm
