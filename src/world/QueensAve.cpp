// QueensAve.cpp - the avenue under the railway: a trade behind every front, its name
// over the door, down the wall and in the window, and somebody else's name above that.
#include "QueensAve.h"
#include "QueensEl.h"

namespace pm { namespace queenspart {
namespace ave { namespace {

struct Trade {
    Goods goods;
    const char* names[4];                              // over the door
    const char* tall;                                  // down the wall
    const char* line;                                  // what else they do, smaller
    int board, hood;                                   // the colour they like; 0 awning, 1 striped, 2 half a barrel, 3 a lit canopy, 4 none
};
const Trade kTrades[(int)Goods::Count] = {
    { Goods::Saris,    { "PADMALI SARI PALACE", "ZARIN TEXTILES", "HOUSE OF BROCADE", "NILOFAR FABRICS" },       "SARIS",
        "SILK - COTTON - TAILOR IN SHOP", 4, 0 },
    { Goods::Phones,   { "UNLOCK KING", "SIGNAL CELLULAR", "FONEDOC", "TRES HERMANOS PHONES" },                  "PHONES",   "SCREENS WHILE YOU WAIT", 3, 3 },
    { Goods::Gold,     { "LAKSHANA JEWELLERS", "GOLDEN CROWN 22K", "ORO MONTALVO", "KIM SUNG GOLD" },            "GOLD",
        "WE BUY GOLD - 22 KARAT", 9, 4 },
    { Goods::Travel,   { "HIMAL TRAVEL", "QUICK SEND MONEY", "ALAS DEL SUR TRAVEL", "MERIDIAN REMIT" },          "TRAVEL",
        "TICKETS - MONEY SENT - VISAS", 3, 3 },
    { Goods::Butcher,  { "BARAKAH HALAL MEAT", "AL NOUR BUTCHERS", "CARNICERIA LA LUZ", "TATRA PORK STORE" },    "HALAL",    "GOAT - LAMB - CHICKEN",
        2, 1 },
    { Goods::Fruit,    { "GREEN PLANET FRUIT", "LA PLAZITA PRODUCE", "SUN GATE FARM", "BENGAL BAZAAR" },          "FRUIT",    "OPEN 24 HOURS", 10, 1 },
    { Goods::Sweets,   { "MITHAI MAHAL", "KULFI CORNER", "DULCES ROSITA", "BAKLAVA BROTHERS" },                  "SWEETS",   "FRESH EVERY MORNING", 11, 2 },
    { Goods::Noodles,  { "LUCKY RIVER NOODLES", "HAND PULLED HO", "PHO LANTERN", "MOMO HIMAL" },                 "NOODLES",
        "SOUP - DUMPLINGS - TEA", 0, 0 },
    { Goods::Brows,    { "ROOP THREADING", "ARCH BROW SALON", "BELLA PESTANA", "HENNA BY SOFIYA" },
        "THREADING","EYEBROWS 5 - HENNA - FACIAL", 7, 2 },
    { Goods::Bargains, { "99C AND UP", "JUMBO DISCOUNT", "TODO BARATO", "DOLLAR MOUNTAIN" },                     "99 CENTS",
        "HOUSEWARES - TOYS - PARTY", 1, 0 },
    { Goods::Pharmacy, { "FARMACIA SAN BLAS", "MERIDIAN DRUGS", "CARE POINT CHEMIST", "TEN THOUSAND HERBS" },    "PHARMACY",
        "SE HABLA - MY BOLIM - WE SPEAK", 8, 3 },
    { Goods::Botanica, { "BOTANICA SIETE RAYOS", "SANTA MARINA", "CANDLES AND ROOTS", "EL MONTE" },              "BOTANICA",
        "CANDLES - HERBS - ADVICE", 7, 1 },
    { Goods::Tea,      { "CLOUD PEAK TEA", "SAMOVAR", "TEN LEAF GARDEN", "CHAI ADDA" },                           "TEA",      "BY THE CUP - BY THE POUND", 5, 2 },
    { Goods::Fish,     { "NEW HARBOR FISH", "PESCADOS EL MURO", "PADMA FISH BAZAR", "GOLDEN CARP" },             "FISH",     "LIVE CRAB - WE CLEAN AND FRY", 5, 1 },
    { Goods::Barber,   { "KINGS CUT", "SAMARKAND BARBER", "BARBERIA EL PRIMO", "SHARP AS SAL" },                 "BARBER",   "FADES - HOT TOWEL - SHAVE", 0, 4 },
    { Goods::Cakes,    { "ROSALBA CAKES", "HALF MOON BAKERY", "PASTELERIA MIEL", "SNOW LOTUS CAKES" },         "CAKES",
        "WEDDINGS - SWEET FIFTEEN", 11, 2 },
    { Goods::Luggage,  { "GLOBE LUGGAGE", "BON VOYAGE BAGS", "MALETAS MUNDO", "TRUNKS BY RAFIQ" },               "LUGGAGE",
        "SALE - LAST DAYS - SALE", 6, 0 },
    { Goods::Hair,     { "CROWN HAIR AND WIGS", "QUEEN OF BRAIDS", "SILKY WORLD", "AFUA BEAUTY SUPPLY" },        "WIGS",     "BRAIDING UPSTAIRS", 4,
        3 },
    { Goods::Cantina,  { "EL FAROL", "CANTINA LA RUEDA", "THE CROOKED PINT", "BAR SEOUL SEOUL" },                "BAR",      "COLD BEER - LIVE SATURDAYS", 9, 4 },
    { Goods::Music,    { "RITMO RECORDS", "SITAR HOUSE", "DISCOTECA ANDINA", "BHANGRA BEAT VIDEO" },             "MUSIC",
        "TAPES - DISCS - INSTRUMENTS", 6, 1 },
    { Goods::Shut,     { "FOR RENT", "MOVED TO 41 HALFMOON", "CLOSED FRIDAYS", "BACK IN TEN MINUTES" },          "TO LET",   "CALL MR. OUZO", 8,
        4 } };

// Who has the floor above: a line for the wall, a word to hang out.
struct Upstairs { const char* flat; const char* tall; };
const Upstairs kAbove[14] = { { "DRIVING SCHOOL - 6 HOURS - 2 FL", "DRIVING" }, { "DR. OKONKWO DENTIST", "DENTIST" }, { "IMMIGRATION FORMS - NOTARY",
    "NOTARY" }, { "TIGER LILY KARATE", "KARATE" },
    { "TAX TAX TAX - ALL YEAR", "TAXES" }, { "LAW OFFICE - ACCIDENTS", "LAWYER" }, { "ENGLISH CLASSES - START MONDAY", "ENGLISH" }, { "BILLIARDS - 12 TABLES", "POOL" },
    { "ACUPUNCTURE AND CUPPING", "NEEDLES" }, { "WEDDING HALL - 200 SEATS", "WEDDINGS" }, { "PIANO AND TABLA LESSONS", "MUSIC" },
        { "PSYCHIC MRS. ZORA", "PSYCHIC" },
    { "KARAOKE - PRIVATE ROOMS", "KARAOKE" }, { "FOOT RUB - ONE HOUR 35", "FOOT RUB" } };

// The windows of the floors above, where CityRender bakes them: so that a cooler sits in a window and a board does not.
struct Panes { int cols, floors; float dx, w; };
Panes panesOf(const Shop& s) {
    Panes p;
    p.cols = std::max(2, (int)std::round((s.f.half - .48f) * 2 / 2.08f));
    p.dx = (s.f.half - .48f) * 2 / (float)p.cols;
    p.w = std::min(p.dx * .335f, .60f);
    p.floors = std::max(1, (int)std::round((s.house.high - 4.0f) / 2.73f));
    return p;
}
const float kStorey = 2.85f, kPaneLow = 4.54f;

// ------------------------------------------------------------ the ground floor ---
void entrance(Shop& s) {
    // Its leaf stands shut and glazed: hours, cards, stickers; a mat; a light over it.
    Pen& p = s.fine;
    const float d = s.door;
    p.slab(S::Metal, d - .50f, d + .50f, .04f, 2.18f, .05f, .10f, s.frame, OnWall);
    p.face(p.glow(), d - .38f, d + .38f, .52f, 2.04f, .106f, ink::warm * .13f);
    p.slab(S::Metal, d - .50f, d + .50f, 2.18f, 2.26f, .05f, .16f, s.frame, Whole);
    p.face(p.glow(), d - .46f, d + .46f, 2.30f, 2.84f, .07f, ink::warm * .16f);
    p.pipe(S::Chrome, Vec3(d + .32f, .92f, .15f), Vec3(d + .32f, 1.30f, .15f), .016f, ink::chrome, 5);
    p.floor(S::Plaster, d - .45f, d + .45f, .12f, .72f, .012f, ink::black * 2);
    SimpleMeshData& m = p.of(S::Plaster);
    p.face(m, d - .30f, d - .02f, 1.42f, 1.62f, .112f, kLoud[s.g.n(6)]);
    p.text(m, "OPEN", d - .16f, 1.52f, .117f, .085f, ink::white);
    for (int i = 0; i < 4; ++i) {
        const float x = d + s.g.in(-.33f, .30f), y = s.g.in(.60f, 1.30f), k = s.g.in(.03f, .07f);
        p.face(m, x - k, x + k, y - .7f * k, y + .7f * k, .111f + .001f * (float)i, kLoud[s.g.n(12)]);
    }
}
void glazing(Shop& s, float x0, float x1) {
    if (x1 - x0 < .5f) return;
    Pen &b = s.big, &p = s.fine;
    b.face(b.glow(), x0, x1, s.sill, 2.86f, .035f, (s.goods == Goods::Phones || s.goods == Goods::Pharmacy ? ink::cool : ink::warm) * .17f);
    b.slab(s.house.look & 4 ? S::Stone : S::Wood, x0, x1, 0, s.sill, 0, .36f, s.paint * .8f, Standing);
    p.slab(S::Metal, x0, x1, 2.80f, 2.90f, .28f, .36f, s.frame, OnWall | nyshop::Under);
    p.slab(S::Metal, x0, x1, s.sill, s.sill + .05f, .29f, .38f, s.frame, OnWall);
    const int n = std::max(1, (int)std::lround((x1 - x0) / 1.9f));
    for (int i = 0; i <= n; ++i) {
        const float x = clampf(lerpf(x0, x1, (float)i / (float)n), x0 + .03f, x1 - .03f);
        p.slab(S::Metal, x - .03f, x + .03f, s.sill + .05f, 2.80f, .30f, .36f, s.frame, Standing);
    }
    if (s.g.chance(.6f)) p.slab(S::Metal, x0, x1, 2.36f, 2.40f, .31f, .35f, s.frame, Standing);
    // Goods fill it, a strip of light over them; then what is stuck on the glass.
    p.slab(p.glow(), x0 + .1f, x1 - .1f, 2.72f, 2.76f, .10f, .14f, s.goods == Goods::Phones ? ink::cool : ink::warm, Whole);
    display(s, x0 + .06f, x1 - .06f);
    SimpleMeshData& m = p.of(S::Plaster);
    if (x1 - x0 > 1.4f && s.g.chance(.55f)) {
        static const char* const said[8] = { "SALE", "WE SPEAK 6 LANGUAGES", "CASH ONLY", "2 FOR 5", "NEW ARRIVALS", "PHONE CARDS", "LOTTO",
            "HELP WANTED" };
        const float w = s.g.in(.45f, .62f), x = s.g.in(x0 + w + .06f, x1 - w - .06f), y = s.g.in(2.14f, 2.28f);
        const Vec3 c = s.g.of(kLoud);
        p.face(m, x - w, x + w, y - .13f, y + .13f, .365f, c);
        line(p, m, said[s.g.n(8)], x, y, .370f, .15f, 1.8f * w, inkOn(c));
    }
}
// Ribbed steel, down to the pavement, and what has been sprayed on it since.
void shutter(Shop& s, float x0, float x1) {
    const Vec3 steel = Vec3(.34f, .35f, .35f) * s.g.in(.7f, 1.1f);
    s.big.face(s.big.of(S::RollGate), x0, x1, .02f, 2.86f, .10f, steel);
    for (float y = .10f; y < 2.8f; y += .18f) s.fine.slab(S::Metal, x0, x1, y, y + .035f, .10f, .118f, steel * 1.25f, nyshop::Front | nyshop::Top);
    s.fine.slab(S::Metal, x0, x1, 2.62f, 2.92f, .02f, .34f, steel * .8f, OnWall | nyshop::Under);
    static const char* const tags[6] = { "ZEKO", "MOTH", "RAE 7", "KVLT", "OSO", "NINE" };
    const float x = .5f * (x0 + x1), w = x1 - x0;
    for (int i = 0; i < 2; ++i) {
        const Vec3 c = s.g.of(kLoud);
        const float dx = s.g.in(-.12f, .12f) * w, y = 1.0f + .75f * (float)i, k = fitted(tags[(s.house.look + i) % 6], .62f, .7f * w, { .3f });
        s.mid.text(s.mid.of(S::Plaster), tags[(s.house.look + i) % 6], x + dx - .03f, y - .03f, .126f, k, ink::black, { .30f, .2f });
        s.mid.text(s.mid.of(S::Plaster), tags[(s.house.look + i) % 6], x + dx, y, .134f, k, c, { .20f, .2f });
    }
    s.fine.solid(x0, x1, 0, 2.8f, 0, .12f, Surface::ThinMetal);
}

void nameboard(Shop& s, const Trade& t) {
    // The board, its letters and one more line. Lit from inside, lit by tubes, painted, or standing off the wall.
    Pen& b = s.big;
    const float W = s.W, y = 3.36f;
    const int look = s.house.look % 4;
    b.slab(look == 1 ? S::Metal : S::Wood, -W, W, 2.92f, 3.82f, 0, .42f, s.paint, OnWall | nyshop::Under);
    SimpleMeshData& face = look == 1 || look == 3 ? b.glow() : b.of(S::Plaster);
    line(b, face, s.name, 0, y + .09f, .432f, .46f, 1.72f * W, s.letters, { .19f, look == 2 ? .16f : 0.0f });
    if (t.hood != 3 && (s.house.look & 1)) line(s.fine, s.fine.of(S::Plaster), t.line, 0, 3.06f, .430f, .15f, 1.7f * W, s.letters * .85f);
    if (look == 3) for (float e : { 2.95f, 3.76f }) s.mid.slab(s.mid.glow(), -W + .05f, W - .05f, e, e + .03f, .42f, .445f, s.letters, OnWall);
    if (look == 0) for (float x = -W + .6f; x < W; x += 1.5f) {           // swan necks over a painted board
        s.fine.pipe(S::Ironwork, Vec3(x, 3.84f, .30f), Vec3(x, 4.02f, .72f), .012f, ink::iron, 4);
        s.fine.turnedOn(S::Ironwork, x, 3.90f, .74f, { { .13f, 0 }, { .04f, .11f }, { 0, .13f } }, ink::iron, 7);
        nymesh::ball(s.fine.glow(), s.fine.f.at(x, 3.91f, .74f), Vec3(.05f, .04f, .05f), ink::warm, 2, 5);
    }
    // A picture of the trade at one end, where there is room.
    const float free_ = W - .5f * textWidth(s.name, fitted(s.name, .46f, 1.72f * W, { .19f }), { .19f });
    if (free_ > .75f) {
        const float x = (s.house.look & 8 ? 1.0f : -1.0f) * (W - .42f);
        s.mid.disc(s.mid.of(S::Plaster), Vec3(x, y, .428f), Vec3(0, 0, 1), .31f, s.letters, 12);
        s.mid.disc(s.mid.of(S::Plaster), Vec3(x, y, .434f), Vec3(0, 0, 1), .26f, s.paint * 1.2f, 12);
        const char one[2] = { s.name[0], 0 };
        s.mid.text(s.mid.of(S::Plaster), one, x, y, .440f, .28f, s.letters);
    }
}
void hood(Shop& s, int kind) {
    const float W = s.W - .04f;
    const Vec3 a = kLoud[(s.house.look / 7) % 12], b = ink3(a) > .9f ? kLoud[2] : ink::cream;
    if (kind == 0) awning(s.big, -W, W, 2.96f, 1.15f, .42f, a, a, 1, .36f);
    else if (kind == 1) awning(s.big, -W, W, 2.96f, 1.25f, .46f, a, b, std::max(5, (int)(2 * W / .62f)) | 1, .36f);
    else if (kind == 2) hoop(s.big, s.door - 1.15f, s.door + 1.15f, 3.02f, .74f, a, kTrades[(int)s.goods].tall, inkOn(a));
    else if (kind == 3) {                                                 // a flat canopy with its light underneath
        s.big.slab(S::Metal, -W, W, 2.70f, 2.94f, .36f, 1.15f, s.paint * 1.15f, Whole & ~nyshop::Back);
        for (float x = -W + .5f; x < W - .3f; x += 1.1f) s.fine.sheet(s.fine.glow(), Vec3(0, -1, 0), Vec3(x, 2.692f, .52f),
            Vec3(x + .6f, 2.692f, .52f), Vec3(x + .6f, 2.692f, .98f), Vec3(x, 2.692f, .98f), ink::cool * .9f);
        line(s.fine, s.fine.of(S::Plaster), kTrades[(int)s.goods].line, 0, 2.82f, 1.158f, .15f, 1.8f * W, inkOn(s.paint));
    }
}

// --------------------------------------------------------------- over the door ---
void upstairs(Shop& s, const Trade& t) {
    const Panes q = panesOf(s);
    Pen &b = s.big, &m = s.mid;
    const Upstairs& up = kAbove[(s.house.look / 11) % 14];
    // Their own board under their own windows; on a taller house another between the floors.
    if (s.g.chance(.55f)) {
        const Vec3 c = s.g.of(kLoud);
        const float w = s.W * s.g.in(.62f, .96f), x = s.g.in(-1, 1) * (s.W - w);
        b.slab(S::Metal, x - w, x + w, 4.02f, 4.40f, 0, .14f, c, OnWall | nyshop::Under);
        line(m, m.of(S::Plaster), up.flat, x, 4.21f, .147f, .23f, 1.86f * w, inkOn(c));
    }
    if (q.floors > 1 && s.g.chance(.55f)) {
        const Vec3 c = s.g.of(kLoud);
        const float w = s.W * s.g.in(.5f, .9f), x = s.g.in(-1, 1) * (s.W - w), y = kPaneLow + 1.92f + kStorey * (float)s.g.n(q.floors - 1);
        b.slab(S::Metal, x - w, x + w, y, y + .74f, 0, .12f, c, OnWall | nyshop::Under);
        const bool lit = s.g.chance(.4f);
        line(b, lit ? b.glow() : b.of(S::Plaster), kAbove[(s.house.look / 5) % 14].flat, x, y + .37f, .128f, .40f, 1.84f * w,
            lit ? s.g.of(kNeon) : inkOn(c));
    }
    // Names hung out into the street, as many as the wall will hold.
    const float top = s.house.high - .75f;
    const int blades = s.goods == Goods::Shut ? 1 : 1 + s.g.n(2);
    for (int i = 0; i < blades; ++i) {
        const char* w = i ? up.tall : t.tall;
        const float side = ((s.house.look >> 3) & 1) == (i & 1) ? 1.0f : -1.0f, wide = i ? .62f : .74f, y0 = 4.45f + .2f * (float)i;
        const float y1 = std::min(top, y0 + .26f + (i ? .42f : .50f) * (float)std::strlen(w));
        const Vec3 c = i ? s.g.of(kLoud) : s.paint;
        const int look = s.g.n(3);
        blade(b, m, side * (s.W - .10f - .02f * (float)i), y0, y1, wide, w, c, look == 1 ? s.g.of(kNeon) : inkOn(c), look);
    }
    // Coolers in windows, a dish, a pipe, and wires nobody dares to cut.
    for (int row = 0; row < q.floors; ++row)
        for (int i = 0; i < q.cols; ++i) {
            if (!s.g.chance(.24f)) continue;
            const float x = q.dx * ((float)i - .5f * (float)(q.cols - 1)), y = kPaneLow + kStorey * (float)row + .03f;
            const Vec3 c = ink::cream * s.g.in(.6f, 1.0f);
            m.slab(S::Metal, x - .30f, x + .30f, y, y + .38f, .05f, .48f, c, OnWall | nyshop::Under);
            for (int k = 0; k < 4; ++k) s.fine.face(s.fine.of(S::Metal), x - .26f, x + .26f, y + .05f + .08f * (float)k, y + .09f + .08f * (float)k,
                .485f, c * .5f);
        }
    Pen& p = s.fine;
    const float e = (s.house.look & 2 ? 1.0f : -1.0f) * (s.W - .28f);
    p.pipe(S::Ironwork, Vec3(e, 3.84f, .07f), Vec3(e, s.house.high - .5f, .07f), .035f, ink::iron * 1.6f, 5);
    p.slab(S::Metal, e - .16f, e + .16f, 4.45f, 4.85f, .02f, .16f, Vec3(.30f, .31f, .30f), OnWall | nyshop::Under);
    for (int i = 0; i < 3; ++i) cable(p.of(S::Metal), p.f.at(e, 4.80f - .1f * (float)i, .14f), p.f.at(-s.f.half + 2 * s.f.half * s.g.f(),
        4.48f + 1.9f * (float)(i & 1), .10f), s.g.in(.05f, .22f), 5, ink::black);
    if (s.g.chance(.35f)) {
        const float x = -e * .8f, y = s.house.high - 1.1f;
        p.pipe(S::Brushed, Vec3(x, y - .2f, .02f), Vec3(x, y, .30f), .02f, ink::steel, 4);
        p.disc(p.of(S::Brushed), Vec3(x, y, .34f), Vec3(.3f, .7f, 1), .34f, ink::steel * 1.3f, 12);
        p.disc(p.of(S::Brushed), Vec3(x, y, .33f), Vec3(-.3f, -.7f, -1), .34f, ink::steel * .8f, 12);
        p.pipe(S::Ironwork, Vec3(x, y - .1f, .4f), Vec3(x + .12f, y + .22f, .74f), .01f, ink::iron, 3);
    }
}
// A board on the roof, as high as the trains: it is for them.
void roofBoard(Shop& s) {
    static const char* const said[8] = { "SUDSO WASHES WHITER", "CALL HOME 2C A MINUTE", "MANGO SODA AAH", "INJURED - CALL FINCH", "SLEEP CITY BEDS", "NOOR CINEMA - NOW SHOWING", "LEARN ENGLISH FAST", "EAT AT THE COMET" };
    Pen b = s.big.in(0, s.house.high, -1.6f), m = s.mid.in(0, s.house.high, -1.6f);
    const float w = s.W - .5f;
    const Vec3 c = kLoud[(s.house.look / 3) % 12];
    b.slab(S::Wood, -w, w, 1.3f, 3.7f, -.06f, .06f, c, Whole);
    for (float x = -w + .3f; x <= w; x += (2 * w - .6f) / 3) { m.pipe(S::Ironwork, Vec3(x, 0, -.12f), Vec3(x, 3.6f, -.12f), .05f, ink::iron, 4);
        m.pipe(S::Ironwork, Vec3(x, 0, -1.4f), Vec3(x, 3.0f, -.12f), .04f, ink::iron, 4); }
    const char* t = said[(s.house.look / 13) % 8];
    line(b, b.of(S::Plaster), t, 0, 2.72f, .072f, .8f, 1.86f * w, inkOn(c), { .2f });
    m.disc(m.of(S::Moulded), Vec3(-.7f * w, 1.88f, .070f), Vec3(0, 0, 1), .42f, kLoud[(s.house.look / 17) % 12], 14);
    m.face(m.of(S::Plaster), -.45f * w, .8f * w, 1.70f, 1.78f, .070f, inkOn(c));
    m.face(m.of(S::Plaster), -.45f * w, .5f * w, 1.92f, 2.0f, .070f, inkOn(c));
    for (float x : { -.6f * w, 0.0f, .6f * w }) {
        m.pipe(S::Ironwork, Vec3(x, 1.3f, .06f), Vec3(x, 1.1f, .8f), .02f, ink::iron, 4);
        m.slab(m.glow(), x - .22f, x + .22f, 1.10f, 1.16f, .74f, .84f, ink::warm, Whole);
    }
}
// The long side of a corner house along the cross street: a wall somebody painted, a side door, small windows behind bars.
void flank(NyPart& far_, NyPart& near_, NyDetail& out, const Side& w, float half, int look) {
    Pen b = penOn(far_, out, w), p = penOn(near_, out, w);
    Dice g((uint32_t)look * 7919u + 13u);
    const Vec3 ground = kLoud[look % 12], sky = kLoud[(look / 12 + 4) % 12], third = kLoud[(look / 5 + 2) % 12];
    SimpleMeshData& m = b.of(S::Plaster);
    const float x0 = -.35f * half, x1 = half - .7f, y0 = .25f, y1 = 3.75f;
    b.face(m, x0, x1, y0, y1, .012f, ground);
    // What it shows: a sunrise over hills, a row of faces, or letters as tall as the wall.
    if (look % 3 == 0) {
        const float c = .5f * (x0 + x1);
        for (int i = 0; i < 12; ++i) {
            const float a = PI * ((float)i + .1f) / 12.0f, e = PI * ((float)i + .6f) / 12.0f, r = 2.4f;
            nymesh::tri(m, w.out, b.f.at(c, 1.1f, .024f), b.f.at(c + r * std::cos(a), 1.1f + r * std::sin(a), .024f), b.f.at(c + r * std::cos(e),
                1.1f + r * std::sin(e), .024f), sky);
        }
        b.disc(m, Vec3(c, 1.35f, .036f), Vec3(0, 0, 1), 1.0f, kLoud[1], 18);
        for (int i = 0; i < 4; ++i) { const float x = lerpf(x0 + 1.6f, x1 - 1.6f, (float)i / 3.0f);
            nymesh::tri(m, w.out, b.f.at(x - 1.6f, y0, .048f + .01f * (float)i), b.f.at(x + 1.6f, y0, .048f + .01f * (float)i),
            b.f.at(x + g.in(-.4f, .4f), g.in(1.5f, 2.3f), .048f + .01f * (float)i), third * g.in(.6f, 1.2f)); }
    } else if (look % 3 == 1) {
        static const Vec3 skin[4] = { { .42f, .25f, .15f }, { .60f, .42f, .30f }, { .22f, .12f, .07f }, { .52f, .34f, .20f } };
        const int n = std::max(3, (int)((x1 - x0) / 1.9f));
        for (int i = 0; i < n; ++i) {
            const float x = lerpf(x0, x1, ((float)i + .5f) / (float)n), y = 2.2f + .2f * (float)(i & 1);
            b.disc(m, Vec3(x, y + .18f, .024f), Vec3(0, 0, 1), .80f, i & 1 ? sky : third, 14);
            b.disc(m, Vec3(x, y, .036f), Vec3(0, 0, 1), .60f, skin[(i + look) % 4], 14);
            for (float e : { -.22f, .22f }) { b.face(m, x + e - .10f, x + e + .10f, y + .06f, y + .13f, .048f, ink::black);
                b.face(m, x + e - .14f, x + e + .14f, y + .22f, y + .27f, .048f, ink::black); }
            b.face(m, x - .16f, x + .16f, y - .32f, y - .25f, .048f, kLoud[0]);
            b.face(m, x - .55f, x + .55f, y0, y - .72f, .024f, kLoud[(i * 5 + look) % 12]);
        }
    } else {
        static const char* const big[5] = { "ONE BLOCK MANY TONGUES", "MERIDIAN", "HOME IS HERE", "7 STOPS TO ANYWHERE", "BIENVENIDOS" };
        const char* t = big[(look / 3) % 5];
        const float k = fitted(t, 2.2f, .92f * (x1 - x0), { .22f });
        b.text(m, t, .5f * (x0 + x1) - .06f, 2.0f - .06f, .024f, k, ink::black, { .22f });
        b.text(m, t, .5f * (x0 + x1), 2.0f, .036f, k, inkOn(ground), { .20f });
        b.face(m, x0, x1, .55f, .75f, .024f, sky);
    }
    // The back stairs' door, its lamp, two windows, a gas meter, bins put out for Thursday.
    const float d = -half + 1.5f;
    p.slab(S::Metal, d - .5f, d + .5f, 0, 2.15f, 0, .07f, ground * .5f + Vec3(.03f, .03f, .03f), OnWall);
    p.slab(S::Ironwork, d - .7f, d + .7f, 2.45f, 2.52f, 0, .7f, ink::iron, Whole);
    nymesh::ball(p.glow(), p.f.at(d, 2.34f, .3f), Vec3(.09f, .08f, .09f), ink::warm, 3, 6);
    for (int i = 0; i < 2; ++i) {
        const float x = d + 1.5f + 1.25f * (float)i;
        if (x > x0 - .5f) break;
        p.face(p.glow(), x - .4f, x + .4f, 1.4f, 2.4f, .02f, ink::warm * .15f);
        for (float e = -.36f; e < .4f; e += .18f) p.slab(S::Ironwork, x + e - .012f, x + e + .012f, 1.35f, 2.45f, .08f, .10f, ink::iron, OnWall);
    }
    p.slab(S::Brushed, d + .8f, d + 1.05f, .5f, .95f, 0, .2f, ink::steel, OnWall);
    for (int i = 0; i < 3; ++i) p.ball(S::Moulded, x0 + .5f + .62f * (float)i, .30f, .42f, .34f, .32f, .30f, ink::black * (1.0f + (float)(i & 1)), 4,
        7);
}

void shopfront(const Here& h, const House& house, int n, Sheets& big, Sheets& mid, Sheets& fine, NyDetail& out) {
    // Neighbours are never in the same line of business: every stride through the list meets all of it.
    const Trade& t = kTrades[n * 8 % (int)Goods::Count];
    const Front f(house);
    const Vec3 c = f.at;
    Shop s{ house, f, f.half - .06f, t.goods, t.names[house.look % 4], Dice(seedAt(c.x, c.z, 77)), penOn(big.at(c), out, f),
        penOn(mid.at(c), out, f), penOn(fine.at(c), out, f), out };
    s.g.grain = 2.6f;
    s.paint = house.look % 5 == 4 ? kLoud[(house.look / 5) % 12] : kLoud[t.board];
    s.letters = ink3(s.paint) > .95f ? kLoud[house.look & 1 ? 0 : 3] : house.look % 3 == 0 ? Vec3(.76f, .56f, .10f) : ink::white;
    s.frame = house.look % 3 == 1 ? ink::steel : house.look % 3 == 2 ? ink::iron * 1.4f : s.paint * .6f;
    s.sill = t.goods == Goods::Noodles || t.goods == Goods::Cantina ? .95f : t.goods == Goods::Bargains || t.goods == Goods::Saris || t.goods == Goods::Luggage ? .18f : .58f;
    s.door = house.look % 5 < 2 ? 0.0f : (house.look % 5 == 2 ? 1.0f : -1.0f) * (s.W - .82f);
    if (s.goods == Goods::Shut) shutter(s, -s.W + .1f, s.W - .1f);
    else {
        entrance(s);
        glazing(s, -s.W + .16f, s.door - .56f);
        glazing(s, s.door + .56f, s.W - .16f);
        s.fine.solid(-s.W, s.W, 0, 3.8f, 0, .36f, Surface::Glass);
        // not where the stairs to the trains come down
        if (house.out.z == 0 || !queensel::covers(h.town, f.at.x, f.at.z + house.out.z * 2.4f, s.W)) pavement(s);
        if (n % 2 == 0) out.lamps.push_back({ f.p(0, 2.62f, 1.3f), t.goods == Goods::Phones || t.goods == Goods::Pharmacy ? ink::cool : ink::warm,
            120, 9.5f, 70, 24 });
    }
    for (float e : { -1.0f, 1.0f }) s.big.slab(S::Stone, e * s.W - (e > 0 ? .16f : 0), e * s.W + (e > 0 ? 0 : .16f), 0, 2.92f, 0, .40f,
        Vec3(.30f, .29f, .27f), Standing & ~nyshop::Top);
    nameboard(s, t);
    if (s.goods != Goods::Shut) hood(s, t.hood);
    upstairs(s, t);
    if (house.look % 13 == 0 && house.high < 11.0f) roofBoard(s);
    // The end of a row, where a street crosses: its side wall is seen from half the avenue.
    for (float e : { -1.0f, 1.0f }) {
        const Vec3 o = f.right * e, at = f.at + o * f.half - f.out * (.5f * f.deep), over = at + o * 6.0f;
        bool open = house.corner;
        for (const House& q : h.town.houses) open = open && !(over.x > q.at.x0 - 5 && over.x < q.at.x1 + 5 && over.z > q.at.z0 + 1 && over.z < q.at.z1 - 1);
        if (open) flank(big.at(at), fine.at(at), out, Side(at, o), .5f * f.deep, house.look);
    }
}
} // namespace
} // namespace ave

void avenue(const Here& h, NyDetail& out) {
    using namespace ave;
    const size_t from = out.parts.size();
    {
        Sheets big(110.0f, 0.0f), mid(32.0f, 84.0f), fine(20.0f, 38.0f);
        int n = 0;
        for (const House& q : h.town.houses) if (q.kind == Home::Shops) shopfront(h, q, n++, big, mid, fine, out);
        big.into(out); mid.into(out); fine.into(out);
    }
    kerbside(h, out);
    tame(out, from);
}
} } // namespace pm::queenspart
