// NyShopsLook.cpp - which trade a lot gets, what it is called and what colours it
// wears. Four coats to each kind, handed out in turn, so two delis are never twins.
#include "NyShopsKit.h"
#include <algorithm>

namespace pm {
namespace nyshop {
namespace {
struct Coat { Vec3 board, letters, frame, wall, accent; Awning awning; SignKind sign; };
struct Trade {
    const char* names[4];
    const char* pane;                                        // painted on the glass
    float least, room;                                       // narrowest house it takes; how deep the sales room goes
    FloorKind floor; Lights lights; Glazing glazing;
    Vec3 floorA, floorB, light;
    float sill, recess;
    Coat coats[4];
};
using A = Awning; using K = SignKind; using F = FloorKind; using L = Lights; using G = Glazing;
const Vec3 kGrey(.30f, .30f, .29f), kPale(.56f, .54f, .48f), kTerra(.36f, .15f, .09f), kOlive(.12f, .14f, .07f), kTeal(.05f, .24f, .26f), kNavy(.02f, .045f, .12f);

const Trade& trade(ShopKind k) {
    static const Trade all[(int)ShopKind::Count] = {
        { { "Olmo Deli & Grocery", "Three Brothers Deli", "Corner Star Grocery", "Night Owl Deli" }, "HOT COFFEE - COLD BEER - HEROS", 7, 11, F::Checks, L::Tubes, G::Plate, ink::cream, kTerra, ink::cool, .75f, .85f,
          { { ink::yellow, ink::red, ink::iron, ink::cream, ink::red, A::Striped, K::Boxed }, { ink::green, ink::cream, ink::iron, kPale, ink::green, A::Slope, K::Boxed },
            { ink::red, ink::yellow, ink::steel, ink::white, ink::blue, A::Striped, K::Boxed }, { ink::blue, ink::white, ink::steel, ink::mint, ink::orange, A::Slope, K::Boxed } } },
        { { "Silver Spoon Diner", "Moonrise Diner", "Lucky Penny Diner", "The Griddle" }, "BREAKFAST ALL DAY", 9, 13, F::Checks, L::Pendants, G::Wide, ink::white, ink::black, ink::warm, .75f, .10f,
          { { ink::steel, ink::red, ink::chrome, ink::cream, ink::red, A::None, K::Neon }, { ink::steel, ink::neonBlue * .6f, ink::chrome, ink::mint, kTeal, A::None, K::Neon },
            { ink::wine, ink::cream, ink::chrome, ink::cream, ink::wine, A::Flat, K::Neon }, { ink::steel, ink::orange, ink::chrome, ink::white, ink::orange, A::None, K::Neon } } },
        { { "Sal & Nina Pizza", "Uncle Peppe Pizza", "Old Stone Pizza", "Red Oven Pizza" }, "SLICE $3", 7, 8.5f, F::Tiles, L::Tubes, G::Wide, kTerra, ink::cream, ink::warm, .95f, .12f,
          { { ink::red, ink::white, ink::steel, ink::white, ink::green, A::Striped, K::Boxed }, { ink::green, ink::white, ink::iron, ink::cream, ink::red, A::Striped, K::Boxed },
            { ink::white, ink::red, ink::red, ink::white, ink::red, A::Slope, K::Neon }, { ink::black, ink::orange, ink::iron, kPale, ink::orange, A::None, K::Raised } } },
        { { "Tall Order Coffee", "Kettle & Crane", "Slow Drip", "Paper Lantern Coffee" }, "ESPRESSO BAR", 7, 10, F::Boards, L::Pendants, G::Plate, ink::oak, ink::walnut, ink::warm, .45f, .25f,
          { { kTeal, ink::cream, ink::black, ink::white, kTeal, A::None, K::Raised }, { ink::black, ink::cream, ink::black, kPale, ink::brass, A::Slope, K::Script },
            { ink::cream, ink::walnut, ink::walnut, ink::white, ink::orange, A::None, K::Raised }, { ink::wine, ink::cream, ink::wine, ink::cream, ink::wine, A::Round, K::Script } } },
        { { "Gold Crust Bakery", "Mrs. Adler Bakery", "Flour & Salt", "Ricci & Daughters Pastry" }, "BREAD - CAKES - ROLLS", 7, 9, F::Checks, L::Globes, G::Paned, ink::cream, Vec3(.24f, .40f, .38f), ink::warm, .55f, .15f,
          { { ink::cream, ink::walnut, ink::walnut, ink::cream, ink::pink, A::Round, K::Script }, { ink::sky, ink::white, ink::white, ink::white, ink::sky, A::Striped, K::Board },
            { ink::pine, ink::black, ink::pine, ink::white, ink::brass, A::None, K::Raised }, { ink::pink, ink::white, ink::white, ink::cream, ink::pink, A::Round, K::Script } } },
        { { "The Brass Lantern", "Kilbride Tavern", "Low Tide Bar", "The Eleventh Hour" }, "ALES & SPIRITS", 7, 14, F::Boards, L::Pendants, G::Half, ink::walnut, ink::black, Vec3(1.0f, .56f, .24f), .8f, .30f,
          { { ink::black, ink::brass, ink::black, ink::wine, ink::brass, A::None, K::Raised }, { ink::green, ink::brass, ink::green, Vec3(.10f, .16f, .10f), ink::green, A::None, K::Board },
            { kNavy, ink::cream, kNavy, Vec3(.07f, .10f, .16f), ink::blue, A::None, K::Neon }, { ink::wine, ink::cream, ink::walnut, ink::walnut, ink::wine, A::Slope, K::Neon } } },
        { { "Aldo's Barber Shop", "Clip Joint", "Sharp Corner Barbers", "Uptown Cuts" }, "HAIRCUT & SHAVE", 7, 9, F::Checks, L::Globes, G::Plate, ink::white, ink::black, ink::cool, .5f, .15f,
          { { ink::white, ink::red, ink::red, ink::white, ink::red, A::None, K::Board }, { ink::black, ink::white, ink::black, kPale, ink::blue, A::Striped, K::Raised },
            { ink::blue, ink::white, ink::white, ink::mint, ink::blue, A::Slope, K::Board }, { ink::red, ink::cream, ink::walnut, ink::cream, ink::wine, A::None, K::Script } } },
        { { "Round & Round Laundry", "Bubble & Fold", "Sunshine Coin Wash", "Clean Slate Laundry" }, "WASH - DRY - FOLD", 8, 14, F::Lino, L::Tubes, G::Wide, Vec3(.50f, .54f, .54f), kGrey, ink::cool, .35f, .10f,
          { { ink::sky, ink::white, ink::steel, ink::white, ink::sky, A::None, K::Boxed }, { ink::yellow, ink::blue, ink::steel, ink::mint, ink::yellow, A::None, K::Boxed },
            { ink::orange, ink::white, ink::steel, ink::cream, ink::orange, A::None, K::Boxed }, { ink::white, ink::green, ink::steel, ink::white, ink::green, A::Flat, K::Boxed } } },
        { { "Iron Bell Boxing Club", "Southpaw Gym", "Last Round Boxing", "Canal Yard Boxing" }, "TRAIN HERE", 10.5f, 17, F::Concrete, L::Tubes, G::Half, kGrey, ink::black, ink::cool, .9f, .10f,
          { { ink::black, ink::red, ink::black, kPale, ink::red, A::None, K::Raised }, { ink::red, ink::white, ink::iron, ink::stone, ink::blue, A::None, K::Board },
            { kNavy, ink::yellow, ink::iron, kPale, ink::yellow, A::None, K::Raised }, { ink::white, ink::black, ink::black, ink::stone, ink::red, A::None, K::Board } } },
        { { "Post Time Betting", "Photo Finish", "The Long Shot", "Winners Circle" }, "TRACK LIVE - ALL RACES", 7, 11, F::Lino, L::Tubes, G::Half, kOlive, kGrey, ink::cool, .7f, .10f,
          { { ink::green, ink::white, ink::steel, kPale, ink::green, A::None, K::Boxed }, { ink::orange, ink::black, ink::steel, ink::cream, ink::orange, A::None, K::Boxed },
            { ink::blue, ink::yellow, ink::steel, kPale, ink::yellow, A::Flat, K::Boxed }, { ink::wine, ink::white, ink::steel, ink::cream, ink::wine, A::None, K::Neon } } },
        { { "Foxed Page Books", "Harrow Street Books", "The Second Chapter", "Lamplight Books" }, "OLD & NEW - BOUGHT & SOLD", 7, 14, F::Boards, L::Pendants, G::Paned, ink::oak, ink::walnut, ink::warm, .55f, .60f,
          { { ink::green, ink::cream, ink::green, ink::cream, ink::green, A::Slope, K::Board }, { ink::wine, ink::brass, ink::wine, kPale, ink::wine, A::None, K::Board },
            { kNavy, ink::cream, kNavy, ink::cream, ink::blue, A::Striped, K::Script }, { ink::walnut, ink::cream, ink::walnut, ink::cream, ink::brass, A::None, K::Raised } } },
        { { "B-Side Records", "Needle & Groove", "Flip It Records", "Wax Museum Records" }, "LPS - 45S - TAPES", 7, 11, F::Boards, L::Spots, G::Plate, ink::walnut, ink::oak, ink::warm, .5f, .10f,
          { { ink::black, ink::neonPink * .7f, ink::black, Vec3(.13f, .11f, .15f), ink::pink, A::None, K::Neon }, { ink::orange, ink::black, ink::walnut, ink::cream, ink::orange, A::None, K::Raised },
            { ink::violet, ink::yellow, ink::black, kPale, ink::violet, A::None, K::Script }, { ink::red, ink::white, ink::black, ink::white, ink::red, A::Slope, K::Boxed } } },
        { { "Marlow & Finch", "Second Avenue Threads", "Harlan Row", "Plain Coat Co." }, "MENS - WOMENS", 7, 12, F::Boards, L::Spots, G::Wide, ink::pine, ink::oak, ink::warm, .25f, .15f,
          { { ink::black, ink::white, ink::black, ink::white, ink::black, A::None, K::Raised }, { ink::pink, ink::black, ink::white, ink::cream, ink::pink, A::Slope, K::Script },
            { ink::white, ink::black, ink::steel, ink::white, ink::sky, A::Flat, K::Raised }, { ink::walnut, ink::cream, ink::walnut, kPale, ink::brass, A::None, K::Raised } } },
        { { "Sole Survivor Shoes", "Tread Lightly", "Kovac Shoes & Repair", "Best Foot Shoes" }, "SHOES - BOOTS - HEELS", 7, 11, F::Lino, L::Spots, G::Plate, Vec3(.34f, .30f, .26f), ink::walnut, ink::warm, .45f, .12f,
          { { ink::red, ink::white, ink::steel, ink::white, ink::red, A::None, K::Boxed }, { ink::white, ink::black, ink::black, ink::white, ink::orange, A::None, K::Raised },
            { ink::walnut, ink::yellow, ink::walnut, ink::cream, ink::walnut, A::Slope, K::Board }, { ink::blue, ink::white, ink::steel, kPale, ink::blue, A::Striped, K::Boxed } } },
        { { "Petal & Stem", "Rosen Flowers", "The Green Hour", "Tulip Street Florist" }, "FRESH CUT DAILY", 7, 9, F::Tiles, L::Globes, G::Paned, ink::stone, Vec3(.28f, .34f, .27f), ink::warm, .45f, .88f,
          { { ink::green, ink::white, ink::green, ink::white, ink::pink, A::Slope, K::Script }, { ink::pink, ink::white, ink::white, ink::cream, ink::pink, A::Striped, K::Script },
            { ink::black, ink::mint, ink::black, kPale, ink::leaf, A::None, K::Raised }, { ink::white, ink::violet, ink::white, ink::white, ink::violet, A::Round, K::Script } } },
        { { "Mertz & Son Hardware", "Nuts & Bolts", "Handy Corner Hardware", "Kaplan Tool & Paint" }, "PAINT - KEYS - TOOLS", 7, 13, F::Boards, L::Tubes, G::Plate, ink::oak, ink::walnut, ink::warm, .55f, .70f,
          { { ink::orange, ink::black, ink::iron, ink::cream, ink::orange, A::None, K::Board }, { ink::blue, ink::yellow, ink::iron, kPale, ink::blue, A::Slope, K::Boxed },
            { ink::red, ink::white, ink::iron, ink::cream, ink::red, A::Striped, K::Board }, { ink::green, ink::yellow, ink::iron, ink::cream, ink::green, A::None, K::Board } } },
        { { "Three Globe Pawn", "Uncle Max Loans", "Fair Shake Pawn", "Eastside Loan Office" }, "WE BUY GOLD - LOANS", 7, 10, F::Lino, L::Tubes, G::Plate, kGrey, kTerra, ink::cool, .9f, .10f,
          { { ink::yellow, ink::black, ink::iron, kPale, ink::brass, A::None, K::Boxed }, { ink::red, ink::yellow, ink::iron, ink::cream, ink::red, A::None, K::Neon },
            { ink::black, ink::yellow, ink::iron, ink::stone, ink::brass, A::Slope, K::Board }, { ink::blue, ink::yellow, ink::steel, kPale, ink::blue, A::None, K::Neon } } },
        { { "Goodwell Pharmacy", "Grand Drugs", "Apothecary Lane", "Good Neighbor Drugs" }, "PRESCRIPTIONS", 7, 12, F::Lino, L::Tubes, G::Wide, Vec3(.60f, .62f, .60f), Vec3(.40f, .46f, .44f), ink::cool, .5f, .10f,
          { { ink::white, ink::green, ink::steel, ink::white, ink::green, A::None, K::Boxed }, { ink::red, ink::white, ink::steel, ink::white, ink::red, A::None, K::Boxed },
            { ink::walnut, ink::cream, ink::walnut, ink::cream, ink::green, A::None, K::Raised }, { ink::blue, ink::white, ink::steel, ink::white, ink::sky, A::Flat, K::Boxed } } },
        { { "Loose Wire Electronics", "Bright Spark Audio", "Channel Six TV & Radio", "Crazy Voltage" }, "TV - AUDIO - CAMERAS", 7, 11, F::Lino, L::Tubes, G::Plate, ink::slate, kGrey, ink::cool, .5f, .10f,
          { { ink::black, ink::yellow, ink::black, kPale, ink::yellow, A::None, K::Neon }, { ink::red, ink::white, ink::steel, ink::slate, ink::red, A::None, K::Boxed },
            { ink::blue, ink::white, ink::steel, kPale, ink::sky, A::None, K::Boxed }, { ink::yellow, ink::red, ink::black, ink::white, ink::red, A::Striped, K::Boxed } } },
        { { "Depot Army & Navy", "Quartermaster Surplus", "Foxhole Outfitters", "Dogtag Surplus" }, "BOOTS - COATS - AMMO", 7, 13, F::Concrete, L::Tubes, G::Plate, kGrey, kOlive, ink::warm, .55f, .60f,
          { { kOlive, ink::yellow, ink::iron, kPale, kOlive, A::Slope, K::Board }, { ink::black, ink::cream, ink::iron, ink::stone, kOlive, A::None, K::Board },
            { ink::blue, ink::white, ink::iron, ink::cream, ink::blue, A::None, K::Raised }, { ink::pine, ink::black, ink::iron, kPale, kOlive, A::Slope, K::Board } } } };
    return all[(int)k];
}
}

void lookOf(Shop& s) {
    const Trade& t = trade(s.kind);
    const Coat& c = t.coats[(s.nth + (int)s.kind) % 4];
    Look& l = s.look;
    s.name = t.names[s.nth % 4];
    l.pane = t.pane;
    l.floor = t.floor; l.lights = t.lights; l.glazing = t.glazing;
    l.floorA = t.floorA * s.g.in(.85f, 1.1f); l.floorB = s.nth % 3 == 1 ? c.accent * .7f : t.floorB;
    l.light = t.light; l.sill = t.sill; l.recess = t.recess;
    l.board = c.board; l.letters = c.letters; l.frame = c.frame; l.wall = c.wall; l.dado = c.accent;
    l.awning = c.awning; l.sign = c.sign;
    l.awnA = c.accent; l.awnB = ink::cream;
    if (l.awning == Awning::Slope && c.accent.x + c.accent.y + c.accent.z < .12f) l.awnA = ink::iron;
    switch (s.kind) {
    case ShopKind::Bar:     l.dadoHigh = 1.25f; l.ambient = .16f; l.power = 80; l.tin = true; l.ceiling = Vec3(.24f, .17f, .12f); l.dado = ink::walnut; break;
    case ShopKind::Barber: case ShopKind::Bakery: l.dadoHigh = 1.1f; l.tin = true; break;
    case ShopKind::Diner:   l.dadoHigh = .95f; l.ambient = .30f; break;
    case ShopKind::Coffee: case ShopKind::Books: l.tin = s.nth % 2 == 0; l.dadoHigh = .9f; l.dado = ink::walnut; break;
    case ShopKind::Pizza:   l.dadoHigh = 1.4f; break;
    case ShopKind::Records: l.ceiling = ink::slate; l.ambient = .20f; break;
    case ShopKind::Gym:     l.ambient = .26f; l.power = 150; l.dadoHigh = 1.3f; break;
    case ShopKind::Laundry: case ShopKind::Pharmacy: l.ambient = .33f; l.power = 140; break;
    default: break;
    }
    s.z1 = std::min(t.room + t.recess + s.g.in(-.6f, 1.0f), s.D - 3.4f);
}

float leastWidth(ShopKind k) { return trade(k).least; }

} // namespace nyshop
} // namespace pm
