// What of the wardrobe somebody has on. A garment brings its cut and its cloth;
// the colour is the one Townsfolk chose for that person.
#include "StreetPeople.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace pm {
namespace street {
using namespace tfolk;

namespace {

uint32_t stir(uint32_t a, uint32_t b) { uint32_t h = a * 2654435761u ^ (b + 0x9E3779B9u) * 2246822519u; h ^= h >> 15; h *= 3266489917u; return h ^ (h >> 13); }
float open(int c) { const float v = c / 255.f; return v <= .04045f ? v / 12.92f : std::pow((v + .055f) / 1.055f, 2.4f); }
int   shut(float v) { v = clampf(v, 0.f, 1.f); return (int)std::lround(255 * (v <= .0031308f ? v * 12.92f : 1.055f * std::pow(v, 1 / 2.4f) - .055f)); }
Vec3     fromHex(uint32_t h) { return Vec3(open(h >> 16 & 255), open(h >> 8 & 255), open(h & 255)); }
uint32_t toHex(const Vec3& c) { return (uint32_t)shut(c.x) << 16 | (uint32_t)shut(c.y) << 8 | (uint32_t)shut(c.z); }
float grey(const Vec3& c) { return c.x * .2126f + c.y * .7152f + c.z * .0722f; }
// How far apart two colours look: by the cube root, as the eye does.
float apart(const Vec3& a, const Vec3& b) { const Vec3 d(std::cbrt(a.x) - std::cbrt(b.x), std::cbrt(a.y) - std::cbrt(b.y), std::cbrt(a.z) - std::cbrt(b.z)); return dot(d, d); }

class Suitcase {
public:
    std::vector<Piece> on;
    explicit Suitcase(uint32_t salt) : m_salt(salt) {}
    // One of a few, by lot: the same person always takes the same.
    void take(std::initializer_list<const char*> ids, const Vec3& colour, bool recolour = true) {
        const char* id = ids.begin()[stir(m_salt, (uint32_t)on.size() * 7 + (uint32_t)ids.size()) % ids.size()];
        const int item = findWearItem(id); if (item < 0) return;
        for (const Piece& p : on) if (wearItem(p.item).slot == wearItem(item).slot) return;
        const DyeSet& d = wearItem(item).dyes; int best = 0; float least = 1e9f;
        for (int k = 0; k < d.count; ++k) { const float a = apart(fromHex(d.dyes[k].c[0]), colour); if (a < least) { least = a; best = k; } }
        on.push_back({ item, best, colour, recolour });
    }
private:
    uint32_t m_salt;
};

} // namespace

std::vector<Piece> dressFor(const Who& w) {
    const TfOutfit& o = w.wear; const bool woman = w.woman(), kid = w.person.fig.child;
    Suitcase s(stir((uint32_t)w.look, w.salt));
    // A standing collar on a woman breaks under the collar of a coat: under one she wears what lies flat.
    const bool flat = woman && o.over != TfOver::None && o.over != TfOver::Guard && o.over != TfOver::ChefWhites && o.over != TfOver::HiVis && o.over != TfOver::Gilet;
    const bool suit = o.over == TfOver::Suit, neat = suit || o.neck == TfNeck::Tie || o.neck == TfNeck::BowTie;

    // Next to the skin.
    if (o.whole == TfWhole::None) switch (o.top) {
    case TfTop::LongTee:    s.take({ "tee_long", "henley" }, o.cTop); break;
    case TfTop::Stripes:    s.take({ "tee_breton" }, o.cTop); break;
    case TfTop::Shirt:      if (flat && o.neck != TfNeck::Tie && o.neck != TfNeck::BowTie) s.take({ "polo", "tee_vneck" }, o.cTop); else if (neat || o.tucked) s.take({ "shirt_dress" }, o.cTop); else s.take({ "shirt_oxford", "shirt_oxford", "shirt_linen" }, o.cTop); break;
    case TfTop::Blouse:     if (flat) s.take({ "tee_vneck" }, o.cTop); else s.take({ "blouse" }, o.cTop); break;
    case TfTop::Polo:       s.take({ "polo" }, o.cTop); break;
    case TfTop::Sweater:    s.take({ "jumper_merino", "jumper_cable", "sweatshirt" }, o.cTop); break;
    case TfTop::Turtleneck: s.take({ "turtleneck" }, o.cTop); break;
    case TfTop::Hoodie:     s.take({ "hoodie" }, o.cTop); break;
    case TfTop::Tank:       s.take({ "tank" }, o.cTop); break;
    case TfTop::Scrubs:     s.take({ "tee_vneck" }, o.cTop); break;
    case TfTop::Jersey:     s.take({ "jersey_basket" }, o.cTop); break;
    default:                s.take({ "tee_crew", "tee_crew", "tee_vneck" }, o.cTop); break;
    } else switch (o.whole) {
    // A dress is a top and a skirt of one cloth.
    case TfWhole::Summer:     s.take({ "tank" }, o.cTop); s.take({ "skirt_mini" }, o.cTop); break;
    case TfWhole::Midi:       s.take({ "tee_vneck" }, o.cTop); s.take({ "skirt_mini" }, o.cTop); break;
    case TfWhole::ShirtDress: s.take({ "shirt_dress" }, o.cTop); s.take({ "skirt_mini" }, o.cTop); break;
    case TfWhole::Knit:       s.take({ "turtleneck", "tee_long" }, o.cTop); s.take({ "skirt_mini" }, o.cTop); break;
    case TfWhole::Evening:    s.take({ "tank" }, o.cTop); s.take({ "skirt_mini" }, o.cTop); break;
    case TfWhole::Sari:       s.take({ "tee_vneck" }, o.cNeck); s.take({ "skirt_mini" }, o.cTop); break;
    case TfWhole::Abaya:      s.take({ "tee_long" }, o.cTop); s.take({ "leggings" }, o.cTop); break;
    case TfWhole::Boubou:     s.take({ "tee_crew" }, o.cTop); s.take({ "linen_trousers" }, o.cTop); break;
    case TfWhole::Wrapper:    s.take({ "tee_vneck" }, o.cTop); s.take({ "skirt_mini" }, o.cTop); break;
    case TfWhole::Kurta:      s.take({ "shirt_linen" }, o.cTop); s.take({ "linen_trousers" }, o.cLow); break;
    case TfWhole::Kameez:     s.take({ "blouse" }, o.cTop); s.take({ "linen_trousers" }, o.cLow); break;
    case TfWhole::Thobe:      s.take({ "shirt_linen" }, o.cTop); s.take({ "linen_trousers" }, o.cTop); break;
    default:                  s.take({ "blouse" }, o.cTop); s.take({ "skirt_midi" }, o.cTop); break;
    }

    switch (o.low) {
    case TfLow::None:      break;
    case TfLow::Trousers:  if (suit) s.take({ "suit_trousers" }, o.cOver * .92f); else if (o.shoe == TfShoe::WorkBoots || o.shoe == TfShoe::RainBoots) s.take({ "chinos" }, o.cLow);      // a uniform: no check in it
                           else s.take({ "chinos", "trousers_pleated", "suit_trousers" }, o.cLow); break;
    case TfLow::Jeans:     s.take({ "jeans_straight", "jeans_straight", "jeans_cuffed" }, o.cLow); break;
    case TfLow::Slim:      s.take({ "jeans_skinny" }, o.cLow); break;
    case TfLow::Wide:      s.take({ "jeans_wide", "trousers_pleated" }, o.cLow); break;
    case TfLow::Cargo:     s.take({ "cargo" }, o.cLow); break;
    case TfLow::Joggers:   s.take({ "joggers", "track_pants" }, o.cLow); break;
    case TfLow::Shorts:    s.take({ "shorts_chino", "shorts_cargo" }, o.cLow); break;
    case TfLow::Leggings:  s.take({ "leggings" }, o.cLow); break;
    case TfLow::Mini:      s.take({ "skirt_mini" }, o.cLow); break;
    case TfLow::Pencil:    s.take({ "skirt_pencil" }, o.cLow); break;
    case TfLow::Pleated:   s.take({ "skirt_pleated" }, o.cLow); break;
    case TfLow::LongSkirt: s.take({ "skirt_midi" }, o.cLow); break;
    case TfLow::Dungarees: s.take({ "dungarees" }, o.cLow); break;
    default:               s.take({ "jeans_wide" }, o.cLow); break;
    }

    if (o.over == TfOver::Guard || o.over == TfOver::ChefWhites) { s.on.erase(std::remove_if(s.on.begin(), s.on.end(), [](const Piece& p) { return wearItem(p.item).slot == WS_TOP; }), s.on.end()); s.take({ o.over == TfOver::Guard ? "shirt_dress" : "shirt_oxford" }, o.cOver); }
    switch (o.over) {
    case TfOver::None: break;
    case TfOver::Suit:       s.take({ "suit_jacket" }, o.cOver); break;
    case TfOver::Blazer:     if (woman) s.take({ "suit_jacket" }, o.cOver); else s.take({ "blazer_tweed", "suit_jacket" }, o.cOver); break;
    case TfOver::Overcoat:   s.take({ "overcoat" }, o.cOver); break;
    case TfOver::Trench:     s.take({ "trench" }, o.cOver); break;
    case TfOver::Puffer:     s.take({ "puffer" }, o.cOver); break;
    case TfOver::LongPuffer: s.take({ "parka" }, o.cOver); break;
    case TfOver::Biker:      s.take({ "biker" }, o.cOver); break;
    case TfOver::Denim:      s.take({ "denim_jacket" }, o.cOver); break;
    case TfOver::Raincoat:   s.take({ "raincoat" }, o.cOver); break;
    case TfOver::Cardigan:   s.take({ "cardigan" }, o.cOver); break;
    case TfOver::Gilet:      s.take({ "puffer_vest" }, o.cOver); break;
    case TfOver::HiVis:      s.take({ "hivis" }, o.cOver, false); break;
    case TfOver::Bomber:     s.take({ "bomber", "varsity" }, o.cOver); break;
    case TfOver::Parka:      s.take({ "parka", "duffle" }, o.cOver); break;
    case TfOver::Doorman:    s.take({ "overcoat" }, o.cOver); break;
    case TfOver::Guard: case TfOver::ChefWhites: break;          // a shirt, and what StreetExtras.cpp puts on it
    case TfOver::LabCoat:    s.take({ "overcoat" }, o.cOver); break;

    case TfOver::Shell:      s.take({ "windbreaker" }, o.cOver); break;
    default:                 s.take({ "peacoat" }, o.cOver); break;
    }

    switch (o.shoe) {
    case TfShoe::Oxfords:   s.take({ "oxfords", "oxfords", "loafers" }, o.cShoe); break;
    case TfShoe::Boots:     s.take({ "chelsea", "desert_boots" }, o.cShoe); break;
    case TfShoe::WorkBoots: s.take({ "work_boots", "hiking_boots" }, o.cShoe); break;
    case TfShoe::Pumps:     s.take({ "loafers" }, o.cShoe); break;
    case TfShoe::Flats:     s.take({ "loafers", "slip_on" }, o.cShoe); break;
    case TfShoe::Sandals:   s.take({ "sandals" }, o.cShoe); break;
    case TfShoe::TallBoots: s.take({ "cowboy_boots" }, o.cShoe); break;
    case TfShoe::RainBoots: s.take({ "rain_boots" }, o.cShoe); break;
    case TfShoe::HighTops:  s.take({ "high_tops", "canvas_high" }, o.cShoe); break;
    default:                s.take({ "runners", "court", "canvas_low", "chunky" }, o.cShoe); break;
    }

    switch (o.hat) {
    case TfHat::Beanie:  s.take({ "beanie", "beanie_slouch" }, o.cHat); break;
    case TfHat::Bobble:  s.take({ "beanie_pom" }, o.cHat); break;
    case TfHat::Cap:     s.take({ "cap", "trucker" }, o.cHat); break;
    case TfHat::CapBack: s.take({ "snapback" }, o.cHat); break;
    case TfHat::Fedora:  s.take({ "fedora" }, o.cHat); break;

    case TfHat::Flat:    s.take({ "flat_cap" }, o.cHat); break;
    case TfHat::Sun:     s.take({ "straw_hat" }, o.cHat); break;
    case TfHat::Bucket:  s.take({ "bucket" }, o.cHat); break;
    case TfHat::Helmet:  s.take({ "hard_hat" }, o.cHat); break;
    case TfHat::Beret:   s.take({ "beret" }, o.cHat); break;
    case TfHat::Wrap: s.take({ "bandana" }, o.cHat); break;
    default: break;
    }

    switch (o.bag) {
    case TfBag::Rucksack: case TfBag::School: s.take({ "backpack" }, o.cBag); break;
    case TfBag::CourierBox: s.take({ "backpack" }, o.cBag); break;
    case TfBag::Messenger:  s.take({ "messenger" }, o.cBag); break;
    case TfBag::Crossbody: s.take({ "crossbody" }, o.cBag); break;
    case TfBag::Bum:        s.take({ "fanny_pack" }, o.cBag); break;
    default: break;
    }

    switch (o.neck) {
    case TfNeck::Tie:       s.take({ "tie" }, o.cNeck); break;
    case TfNeck::BowTie:    s.take({ "bow_tie" }, o.cNeck); break;
    case TfNeck::Scarf: case TfNeck::LongScarf: s.take({ "scarf" }, o.cNeck); break;

    case TfNeck::Kerchief:  s.take({ "neckerchief" }, o.cNeck); break;
    case TfNeck::Beads:     s.take({ "chain" }, o.cNeck, false); break;
    default: break;
    }

    switch (w.person.specs) {
    case TfSpecs::Round: case TfSpecs::Square: case TfSpecs::Heavy: s.take({ "round_glasses" }, Vec3(.02f, .02f, .02f), false); break;
    case TfSpecs::Sun:   s.take({ "wayfarers", "aviators" }, Vec3(.02f, .02f, .02f), false); break;
    default: break;
    }
    if (o.gloves) s.take({ "gloves_knit", "gloves_leather" }, woman ? o.cNeck : Vec3(.02f, .018f, .016f));
    if (!kid && o.over == TfOver::None && stir(w.salt, 5) % 3 == 0) s.take({ "watch_leather", "watch_steel", "watch_sport" }, Vec3(.05f, .03f, .02f), false);
    if (o.tucked && o.over == TfOver::None && o.low != TfLow::None && o.whole == TfWhole::None && o.low <= TfLow::Cargo && !woman) s.take({ "belt_leather" }, o.cShoe * .6f);
    return s.on;
}

void paintPieces(const std::vector<Piece>& on, const std::vector<WornPiece>& order, ClothMats& out, std::vector<Vec3>& mean) {
    memset(&out, 0, sizeof(out)); mean.assign(order.size(), Vec3(.2f, .2f, .2f));
    for (size_t k = 0; k < order.size() && (k + 1) * 6 <= (size_t)kMats; ++k) {
        const Piece* p = nullptr; for (const Piece& q : on) if (q.item == order[k].item) p = &q;
        if (!p) continue;
        const WearItem& it = wearItem(p->item); uint32_t c[6]; for (int i = 0; i < 6; ++i) c[i] = it.dyes.dyes[p->dye].c[i];
        const Vec3 base = fromHex(c[0]);
        if (p->recolour) {
            // What is cut from the main cloth, or from a shade of it, follows; a button or a stripe stays.
            const Vec3 to = p->main;
            for (int i = 5; i >= 0; --i) {
                const Vec3 was = fromHex(c[i]); if (apart(was, base) > .030f) continue;
                const float k_ = clampf(grey(was) / std::max(grey(base), .002f), .55f, 1.6f); c[i] = toHex(Vec3(to.x * k_, to.y * k_, to.z * k_));
            }
            // Denim is white behind its blue.
        }
        wearMaterials(it, c, out.m + k * 6);
        const float thread = it.thread ? (float)(it.thread & 0xFFFFFF) + 1 : 0.f;
        for (int i = 0; i < 6; ++i) out.m[k * 6 + i].pat[3] = thread;
        const WearMat& m0 = it.m[0]; Vec3 sum = fromHex(c[m0.a]);
        if (m0.pattern == PAT_STRIPE_H || m0.pattern == PAT_STRIPE_V) sum = lerp(sum, fromHex(c[m0.b]), .4f); else if (m0.pattern != PAT_NONE && m0.pattern < PAT_PRINT_SUN) sum = lerp(sum, fromHex(c[m0.b]), .3f);
        mean[k] = sum;
    }
}

} // namespace street
} // namespace pm
