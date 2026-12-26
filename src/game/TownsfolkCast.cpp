// The cast. Each line is somebody one might have seen on the way here: what they do,
// how they are made, what they own. Their colours go together because somebody chose
// them; the last list of a line is what else the tinted piece is sold in.
#include "Townsfolk.h"

namespace pm {
using namespace tfolk;

namespace {
using P = TownsfolkPlace;
constexpr uint32_t bit(P p) { return 1u << (int)p; }
constexpr uint32_t kDown = bit(P::Downtown) | bit(P::Desk), kLoft = bit(P::Lofts), kHome = bit(P::Homes), kPark = bit(P::Park), kShop = bit(P::Shops), kWork = bit(P::Works), kRail = bit(P::Station),
                   kMarket = bit(P::Market), kGym = bit(P::Gym), kPray = bit(P::Worship), kNight = bit(P::Night), kArt = bit(P::Culture), kDesk = bit(P::Desk), kStreet = kHome | kShop | kRail | kMarket;

// Skins and hair as they are in linear light.
const Vec3 kPale(.62f, .43f, .34f), kFair(.55f, .36f, .27f), kOlive(.45f, .29f, .19f), kTan(.37f, .22f, .135f), kBrown(.26f, .145f, .085f), kDeep(.155f, .082f, .050f), kDark(.088f, .048f, .032f), kEast(.52f, .35f, .235f);
const Vec3 kBlack(.0065f, .0055f, .0052f), kEspresso(.016f, .010f, .007f), kChestnut(.046f, .022f, .012f), kLightBrown(.105f, .058f, .030f), kBlond(.33f, .215f, .095f), kAsh(.21f, .165f, .11f), kRed(.19f, .050f, .016f), kGrey(.20f, .195f, .19f), kSilver(.47f, .46f, .45f), kPink(.45f, .06f, .16f), kTeal(.03f, .20f, .22f);
// Cloth.
const Vec3 cBlack(.014f, .014f, .016f), cCoal(.036f, .037f, .041f), cGrey(.13f, .13f, .135f), cStone(.33f, .315f, .29f), cWhite(.66f, .65f, .62f), cCream(.60f, .54f, .42f), cNavy(.014f, .022f, .055f), cInk(.030f, .045f, .095f), cSky(.27f, .39f, .56f), cBlue(.045f, .125f, .36f),
           cDenim(.045f, .078f, .155f), cWash(.13f, .195f, .295f), cRaw(.018f, .026f, .052f), cKhaki(.32f, .245f, .145f), cCamel(.38f, .22f, .095f), cBrown(.090f, .046f, .024f), cRust(.33f, .095f, .030f), cRed(.42f, .028f, .030f), cWine(.125f, .014f, .028f), cPink(.55f, .23f, .27f), cRose(.42f, .12f, .16f),
           cMustard(.45f, .27f, .040f), cYellow(.62f, .43f, .045f), cOlive(.085f, .090f, .040f), cForest(.022f, .070f, .038f), cGreen(.055f, .235f, .095f), cMint(.29f, .49f, .39f), cTeal(.020f, .140f, .150f), cPlum(.095f, .022f, .090f), cLilac(.36f, .27f, .49f), cOrange(.62f, .165f, .020f), cLime(.50f, .66f, .055f);

using Dyes = std::vector<Vec3>;
const Dyes kSober{ cCoal, cNavy, cBlack, cGrey, Vec3(.060f, .056f, .052f), cInk }, kCoats{ cBlack, cCamel, cNavy, cGrey, cWine, cOlive, cCream }, kPuffs{ cBlack, cRed, cInk, cOlive, cMustard, cTeal, cStone, cPlum }, kKnits{ cCream, cGrey, cForest, cWine, cMustard, cInk, cRust },
           kTees{ cWhite, cBlack, cGrey, cSky, cRust, cForest, cMustard, cRose }, kShirts{ cWhite, cSky, Vec3(.50f, .40f, .44f), cStone, cInk, cMint }, kHoods{ cGrey, cBlack, cNavy, cWine, cForest, cStone, cLilac }, kGowns{ cWine, cForest, cInk, cRust, cRose, cBlack, cTeal },
           kSummery{ cYellow, cSky, cPink, cWhite, cMint, cOrange, cRed }, kDenims{ cDenim, cWash, cRaw, cBlack }, kLeathers{ cBlack, cBrown, cWine, cCoal }, kRains{ cYellow, cNavy, cForest, cRed, cBlack, cKhaki }, kSilks{ Vec3(.42f, .030f, .11f), cTeal, cOrange, cForest, cPlum, cBlue, cMustard },
           kPrints{ cOrange, cBlue, cGreen, cYellow, cPlum }, kPale3{ cWhite, cCream, cSky, cStone };

// An outfit, said in one breath.
struct TfWear : TfOutfit {
    TfWear(TfTop t, const Vec3& ct, TfLow l, const Vec3& cl, TfShoe s, const Vec3& cs) { top = t; cTop = ct; low = l; cLow = cl; shoe = s; cShoe = cs; }
    TfWear(TfWhole w, const Vec3& c, const Vec3& edge, TfShoe s, const Vec3& cs) { whole = w; cTop = c; cTrim = edge; shoe = s; cShoe = cs; top = TfTop::None; cLow = cWhite; low = w == TfWhole::Kurta ? TfLow::Slim : w == TfWhole::Kameez ? TfLow::Trousers : TfLow::None; }
    TfWear on(TfOver o, const Vec3& c) const { TfWear w = *this; w.over = o; w.cOver = c; return w; }
    TfWear hatted(TfHat h, const Vec3& c) const { TfWear w = *this; w.hat = h; w.cHat = c; return w; }
    TfWear with(TfBag b, const Vec3& c) const { TfWear w = *this; w.bag = b; w.cBag = c; return w; }
    TfWear round(TfNeck n, const Vec3& c) const { TfWear w = *this; w.neck = n; w.cNeck = c; return w; }
    TfWear trim(const Vec3& c) const { TfWear w = *this; w.cTrim = c; return w; }
    TfWear below(TfLow l, const Vec3& c) const { TfWear w = *this; w.low = l; w.cLow = c; return w; }
    TfWear shod(TfShoe s, const Vec3& c) const { TfWear w = *this; w.shoe = s; w.cShoe = c; return w; }
    TfWear tuck() const { TfWear w = *this; w.tucked = true; return w; }
    TfWear ajar() const { TfWear w = *this; w.open = true; return w; }
    TfWear gloved() const { TfWear w = *this; w.gloves = true; return w; }
    TfWear sound() const { TfWear w = *this; w.phones = true; return w; }
    TfWear socked() const { TfWear w = *this; w.socks = true; return w; }
    TfWear aproned(const Vec3& c) const { TfWear w = *this; w.apron = true; w.cTrim = c; return w; }
};

class TfCastList {
public:
    std::vector<Townsfolk::Member> all;

    Townsfolk::Member& man(const char* name, float age, float height, const Vec3& skin, TfHairdo h, const Vec3& hair, TfBeard b = TfBeard::None, float fat = 0.0f, float muscle = 0.2f) {
        Townsfolk::Member& m = one(name, age, height, skin, h, hair);
        m.who.beard = b; m.who.fig.fat = fat; m.who.fig.muscle = muscle;
        return m;
    }
    Townsfolk::Member& woman(const char* name, float age, float height, const Vec3& skin, TfHairdo h, const Vec3& hair, float fat = 0.0f, bool makeup = false) {
        Townsfolk::Member& m = one(name, age, height, skin, h, hair);
        m.who.fig.female = 1.0f; m.who.fig.fat = fat; m.who.makeup = makeup; m.who.earrings = makeup || age > 40.0f;
        return m;
    }
    Townsfolk::Member& child(const char* name, float age, bool girl, const Vec3& skin, TfHairdo h, const Vec3& hair, float fat = 0.0f) {
        // From the tables of typical statures, over the reference body's 1.79 m.
        Townsfolk::Member& m = one(name, age, (0.80f + 0.058f * age) / 1.79f, skin, h, hair);
        m.who.fig.child = true; m.who.fig.female = girl ? 0.6f : 0.0f; m.who.fig.fat = fat;
        m.from = 7.3f; m.to = 20.0f;
        return m;
    }

private:
    Townsfolk::Member& one(const char* name, float age, float height, const Vec3& skin, TfHairdo h, const Vec3& hair) {
        all.emplace_back();
        Townsfolk::Member& m = all.back();
        m.name = name;
        m.who.fig.age = age; m.who.fig.height = height; m.who.skin = skin; m.who.hair = h; m.who.hairCol = hair;
        // A face of their own out of their place in the list.
        uint32_t s = (uint32_t)all.size() * 2654435761u;
        auto next = [&s] { s ^= s >> 15; s *= 2246822519u; s ^= s >> 13; return (float)(s >> 8) / 8388608.0f - 1.0f; };
        TfFace& f = m.who.face;
        for (float* v : { &f.jaw, &f.chin, &f.cheeks, &f.nose, &f.noseWide, &f.lips, &f.brow, &f.eyes, &f.longFace }) *v = 0.8f * next();
        const float dark = 1.0f - saturate((skin.x - 0.08f) / 0.40f);
        f.noseWide += 0.7f * dark; f.lips += 0.8f * dark;
        const float e = next();
        m.who.eye = skin.x < 0.40f || hair.x < 0.012f ? Vec3(.030f, .016f, .009f) : e > 0.35f ? Vec3(.10f, .17f, .26f) : e > 0.0f ? Vec3(.10f, .14f, .07f) : Vec3(.075f, .040f, .018f);
        return m;
    }
};

void dress(Townsfolk::Member& m, Townsfolk::Dress d, const TfWear& w, const Dyes& dyes = {}) {
    m.wear[d] = w; m.has[d] = true;
    m.dyes[d] = { townDyeOf(w) };
    // Its own colour first, then the others of the list.
    for (const Vec3& c : dyes) if (lengthSq(c - m.dyes[d][0]) > 1e-5f && (int)m.dyes[d].size() < Townsfolk::kTints) m.dyes[d].push_back(c);
}
void about(Townsfolk::Member& m, uint32_t places, float share, float from = 0.0f, float to = 24.0f) { m.places = places; m.share = share; if (to < 24.0f || from > 0.0f) { m.from = from; m.to = to; } }

constexpr auto Warm = Townsfolk::Warm, Mild = Townsfolk::Mild, Cold = Townsfolk::Cold, Wet = Townsfolk::Wet;
using T = TfTop; using O = TfOver; using L = TfLow; using S = TfShoe; using H = TfHat; using B = TfBag; using N = TfNeck; using D = TfHairdo; using W = TfWhole; using Br = TfBeard;

// ---- offices, courts and banks ---------------------------------------------------------------
void suits(TfCastList& c) {
    const Vec3 oxford(.030f, .016f, .010f);
    {
        auto& m = c.man("the banker", 46, 0.995f, kFair, D::SidePart, kGrey, Br::None, 0.35f, 0.2f);
        const TfWear w = TfWear(T::Shirt, cWhite, L::Trousers, cCoal, S::Oxfords, oxford).on(O::Suit, cCoal).round(N::Tie, cWine).tuck();
        dress(m, Warm, w.with(B::Messenger, cBrown), kSober); dress(m, Mild, w, kSober); dress(m, Cold, w.on(O::Overcoat, cNavy).below(L::Trousers, cCoal).round(N::Scarf, cGrey).gloved().trim(cBlack), kCoats); dress(m, Wet, w.on(O::Trench, cKhaki).below(L::Trousers, cCoal), { cKhaki, cNavy, cBlack });
        about(m, kDown | kRail, 1.5f, 6.5f, 21.0f);
    }
    {
        auto& m = c.woman("the lawyer", 38, 0.935f, kBrown, D::Bun, kBlack, 0.0f, true);
        const TfWear w = TfWear(T::Blouse, cCream, L::Pencil, cCoal, S::Pumps, cBlack).on(O::Blazer, cCoal).with(B::Shoulder, cBlack);
        dress(m, Warm, TfWear(T::Blouse, cCream, L::Pencil, cCoal, S::Pumps, cBlack).tuck().with(B::Shoulder, cBlack), kShirts); dress(m, Mild, w, { cCoal, cWine, cNavy, cCream, cBlack }); dress(m, Cold, w.on(O::Overcoat, cCamel).round(N::Scarf, cCream).shod(S::TallBoots, cBlack).gloved(), kCoats);
        about(m, kDown | kRail, 1.4f, 6.5f, 21.5f);
    }
    {
        auto& m = c.man("the junior", 25, 1.01f, kEast, D::Short, kBlack, Br::None, -0.4f, 0.1f);
        const TfWear w = TfWear(T::Shirt, cSky, L::Trousers, cNavy, S::Oxfords, cBrown).on(O::Suit, cNavy).round(N::Tie, cBlue).tuck();
        dress(m, Warm, TfWear(T::Shirt, cSky, L::Trousers, cNavy, S::Oxfords, cBrown).round(N::Lanyard, cBlue).tuck().with(B::Rucksack, cBlack), kShirts); dress(m, Mild, w.with(B::Rucksack, cBlack), kSober); dress(m, Cold, w.on(O::Peacoat, cNavy).with(B::Rucksack, cBlack).round(N::Scarf, cRust), kCoats);
        m.who.specs = TfSpecs::Heavy;
        about(m, kDown | kRail, 1.4f, 6.5f, 22.5f);
    }
    {
        auto& m = c.woman("the analyst", 29, 0.93f, kPale, D::Long, kLightBrown, -0.3f, true);
        const TfWear w = TfWear(T::Shirt, cWhite, L::Trousers, cGrey, S::Pumps, cBlack).on(O::Suit, cGrey).tuck().with(B::Tote, cBrown);
        dress(m, Warm, TfWear(W::ShirtDress, cSky, cBrown, S::Flats, cBrown).with(B::Tote, cBrown), kShirts); dress(m, Mild, w.ajar(), { cGrey, cInk, cBlack, cCream, cRose }); dress(m, Cold, w.on(O::Overcoat, cGrey).below(L::Trousers, cBlack).round(N::LongScarf, cRose).shod(S::Boots, cBlack).gloved(), kCoats); dress(m, Wet, w.on(O::Trench, cKhaki).below(L::Trousers, cBlack), { cKhaki, cBlack, cWine });
        about(m, kDown | kRail, 1.4f, 6.5f, 21.5f);
    }
    {
        auto& m = c.man("the partner", 63, 0.985f, kPale, D::Fringe, kSilver, Br::None, 0.75f, 0.0f);
        const TfWear w = TfWear(T::Shirt, cWhite, L::Trousers, cGrey, S::Oxfords, cBlack).on(O::Suit, cGrey).round(N::BowTie, cWine).tuck();
        dress(m, Mild, w, kSober); dress(m, Cold, w.on(O::Overcoat, cCoal).below(L::Trousers, cCoal).hatted(H::Fedora, cCoal).round(N::Scarf, cWine).gloved(), kSober);
        m.who.specs = TfSpecs::Round;
        about(m, kDown | kArt, 0.8f, 8.0f, 20.0f);
    }
    {
        auto& m = c.man("the broker", 35, 1.03f, kDeep, D::Buzz, kBlack, Br::Short, 0.0f, 0.7f);
        const TfWear w = TfWear(T::Shirt, cPink, L::Trousers, cInk, S::Oxfords, cBrown).on(O::Suit, cInk).ajar().tuck();
        dress(m, Warm, TfWear(T::Shirt, cPink, L::Trousers, cInk, S::Oxfords, cBrown).tuck().with(B::Messenger, cBrown), kShirts); dress(m, Mild, w, { cInk, cBlue, cCoal, cBrown }); dress(m, Cold, w.on(O::Overcoat, cCamel).round(N::LongScarf, cNavy), kCoats);
        about(m, kDown | kNight | kRail, 1.2f, 6.0f, 24.0f);
    }
    {
        auto& m = c.woman("the director", 54, 0.92f, kFair, D::Bob, kAsh, 0.2f, true);
        const TfWear w = TfWear(T::Turtleneck, cBlack, L::Trousers, cBlack, S::Pumps, cBlack).on(O::Blazer, cCream).round(N::Beads, Vec3(.6f, .45f, .16f)).with(B::Shoulder, cBrown);
        dress(m, Warm, TfWear(W::Midi, cForest, cBlack, S::Pumps, cBlack).round(N::Beads, Vec3(.6f, .45f, .16f)).with(B::Shoulder, cBrown), kGowns); dress(m, Mild, w.ajar(), { cCream, cRed, cBlack, cForest }); dress(m, Cold, w.on(O::Overcoat, cCream).round(N::Shawl, cCamel).shod(S::TallBoots, cBrown).gloved(), kCoats);
        about(m, kDown | kArt | kHome, 1.0f, 7.0f, 22.0f);
    }
}

// ---- lofts, galleries, clubs --------------------------------------------------------------------
void artists(TfCastList& c) {
    {
        auto& m = c.man("the painter", 33, 1.00f, kOlive, D::TopKnot, kEspresso, Br::Full, -0.2f, 0.2f);
        const TfWear w = TfWear(T::Tee, cWhite, L::Wide, cRaw, S::Boots, cBrown);
        dress(m, Warm, w, kTees); dress(m, Mild, w.on(O::Denim, cWash).ajar().with(B::Tote, cCream), kDenims); dress(m, Cold, w.on(O::Parka, cOlive).hatted(H::Beanie, cRust).trim(cStone), { cOlive, cBlack, cKhaki });
        about(m, kLoft | kArt | bit(P::Music), 1.4f, 9.0f, 24.0f);
    }
    {
        auto& m = c.woman("the sculptor", 41, 0.94f, kDeep, D::Locs, kBlack, 0.1f);
        const TfWear w = TfWear(T::Tank, cRust, L::Cargo, cOlive, S::WorkBoots, cBrown);
        dress(m, Warm, w, { cRust, cBlack, cWhite, cMustard }); dress(m, Mild, TfWear(T::Sweater, cMustard, L::Cargo, cOlive, S::WorkBoots, cBrown).round(N::Beads, cTeal), kKnits); dress(m, Cold, w.on(O::Puffer, cPlum).round(N::Scarf, cMustard), kPuffs);
        about(m, kLoft | kArt | kMarket, 1.2f, 9.0f, 24.0f);
    }
    {
        auto& m = c.woman("the designer", 27, 0.92f, kEast, D::Bob, kBlack, -0.5f, true);
        dress(m, Warm, TfWear(T::Tee, cBlack, L::Wide, cCream, S::Sneakers, cWhite).tuck().with(B::Crossbody, cRed), kTees); dress(m, Mild, TfWear(T::Turtleneck, cBlack, L::Wide, cBlack, S::Boots, cBlack).on(O::Overcoat, cStone).ajar().with(B::Tote, cBlack), { cStone, cBlack, cCamel, cRed }); dress(m, Cold, TfWear(T::Turtleneck, cBlack, L::Slim, cBlack, S::Boots, cBlack).on(O::LongPuffer, cBlack).hatted(H::Beanie, cBlack), { cBlack, cCream, cOlive, cLilac });
        m.who.specs = TfSpecs::Heavy;
        about(m, kLoft | kArt | kShop, 1.4f, 9.0f, 24.0f);
    }
    {
        auto& m = c.man("the drummer", 24, 0.97f, kPale, D::Tousled, kRed, Br::Stubble, -0.6f, 0.0f);
        const TfWear w = TfWear(T::Tee, cBlack, L::Slim, cBlack, S::HighTops, cBlack).trim(cWhite);
        dress(m, Warm, w, { cBlack, cWhite, cGrey, cWine }); dress(m, Mild, w.on(O::Biker, cBlack), kLeathers); dress(m, Cold, TfWear(T::Hoodie, cGrey, L::Slim, cBlack, S::Boots, cBlack).on(O::Biker, cBlack).hatted(H::Beanie, cWine), kLeathers);
        about(m, kLoft | kNight | kRail | bit(P::Music), 1.1f, 11.0f, 24.0f);
    }
    {
        auto& m = c.woman("the singer", 26, 0.93f, kTan, D::Curly, kEspresso, 0.0f, true);
        dress(m, Warm, TfWear(W::Summer, cRed, cWhite, S::Boots, cBlack), kSummery); dress(m, Mild, TfWear(T::Tank, cBlack, L::Flared, cWash, S::Boots, cBrown).on(O::Biker, cBrown).ajar(), kLeathers); dress(m, Cold, TfWear(T::Sweater, cCream, L::Flared, cRaw, S::Boots, cBrown).on(O::Peacoat, cWine).round(N::LongScarf, cCream), kCoats);
        about(m, kLoft | kNight | kShop | bit(P::Music), 1.1f, 11.0f, 24.0f);
    }
    {
        auto& m = c.man("the gallerist", 51, 0.99f, kFair, D::Bald, kGrey, Br::Short, 0.0f, 0.2f);
        const TfWear w = TfWear(T::Turtleneck, cBlack, L::Trousers, cBlack, S::Oxfords, cBlack);
        dress(m, Warm, TfWear(T::LongTee, cBlack, L::Trousers, cBlack, S::Sneakers, cWhite), { cBlack, cCoal, cWhite }); dress(m, Mild, w.on(O::Blazer, cInk).ajar(), { cInk, cBlack, cForest, cWine }); dress(m, Cold, w.on(O::Overcoat, cBlack).round(N::LongScarf, cMustard), { cBlack, cGrey, cCamel });
        m.who.specs = TfSpecs::Round;
        about(m, kLoft | kArt | kDown, 0.9f, 9.0f, 24.0f);
    }
    {
        auto& m = c.woman("the dancer", 22, 0.94f, kDark, D::TopKnot, kBlack, -0.5f);
        dress(m, Warm, TfWear(T::Tank, cLilac, L::Leggings, cBlack, S::Sneakers, cWhite).with(B::Tote, cPink), { cLilac, cBlack, cPink, cMint }); dress(m, Mild, TfWear(T::Hoodie, cPink, L::Leggings, cBlack, S::Sneakers, cWhite).sound().trim(cWhite).with(B::Tote, cBlack), kHoods); dress(m, Cold, TfWear(T::Hoodie, cGrey, L::Leggings, cBlack, S::Boots, cCamel).on(O::Puffer, cLilac).hatted(H::Muffs, cPink), kPuffs);
        about(m, kLoft | kGym | kArt | kRail, 1.1f, 8.0f, 23.0f);
    }
    {
        auto& m = c.man("the punk", 30, 0.96f, kFair, D::Mohawk, kTeal, Br::None, -0.4f, 0.1f);
        dress(m, Warm, TfWear(T::Tank, cBlack, L::Slim, cBlack, S::Boots, cBlack), { cBlack, cWhite }); dress(m, Mild, TfWear(T::Stripes, cBlack, L::Slim, cWine, S::Boots, cBlack).trim(cWhite).on(O::Biker, cBlack), kLeathers);
        about(m, kLoft | kNight, 0.45f, 12.0f, 24.0f);
    }
    {
        auto& m = c.woman("the student of art", 20, 0.90f, kPale, D::Pixie, kPink, 0.2f);
        dress(m, Warm, TfWear(T::Stripes, cWhite, L::Mini, cDenim, S::HighTops, cRed).trim(cNavy).with(B::Tote, cCream)); dress(m, Mild, TfWear(T::Stripes, cWhite, L::Pleated, cForest, S::Boots, cBlack).trim(cRed).on(O::Cardigan, cMustard).ajar().with(B::Messenger, cOlive), kKnits); dress(m, Cold, TfWear(T::Sweater, cMustard, L::Pleated, cForest, S::Boots, cBlack).on(O::Peacoat, cForest).hatted(H::Beret, cRed).round(N::Scarf, cRed), kCoats);
        m.who.specs = TfSpecs::Round;
        about(m, kLoft | kArt | kRail | kPark, 1.0f, 8.0f, 24.0f);
    }
}

// ---- brownstones, families, the old -----------------------------------------------------------------
void neighbours(TfCastList& c) {
    {
        auto& m = c.woman("a mother", 36, 0.925f, kFair, D::Ponytail, kBlond, 0.2f);
        dress(m, Warm, TfWear(T::Tee, cSky, L::Shorts, cKhaki, S::Sandals, cBrown).with(B::Tote, cCream), kTees); dress(m, Mild, TfWear(T::Stripes, cWhite, L::Jeans, cWash, S::Sneakers, cWhite).trim(cInk).on(O::Trench, cKhaki).ajar().with(B::Rucksack, cGrey), { cKhaki, cNavy, cForest }); dress(m, Cold, TfWear(T::Sweater, cCream, L::Slim, cRaw, S::TallBoots, cBrown).on(O::Puffer, cRed).hatted(H::Bobble, cCream).trim(cWhite), kPuffs); dress(m, Wet, TfWear(T::Sweater, cCream, L::Slim, cRaw, S::RainBoots, cForest).on(O::Raincoat, cYellow).hatted(H::Hood, cYellow), { cYellow });
        about(m, kHome | kPark | kShop, 1.6f, 7.0f, 21.0f);
    }
    {
        auto& m = c.man("a father", 39, 0.99f, kOlive, D::Short, kEspresso, Br::Short, 0.45f, 0.3f);
        dress(m, Warm, TfWear(T::Polo, cForest, L::Shorts, cKhaki, S::Sneakers, cGrey).trim(cWhite).socked().hatted(H::Cap, cNavy), kTees); dress(m, Mild, TfWear(T::Hoodie, cGrey, L::Jeans, cDenim, S::Sneakers, cGrey).with(B::Rucksack, cOlive), kHoods); dress(m, Cold, TfWear(T::Hoodie, cGrey, L::Jeans, cDenim, S::Boots, cBrown).on(O::Parka, cNavy).hatted(H::Beanie, cGrey).trim(cStone), { cNavy, cOlive, cBlack }); dress(m, Wet, TfWear(T::Sweater, cInk, L::Jeans, cDenim, S::Boots, cBrown).on(O::Shell, cTeal).hatted(H::Hood, cTeal).trim(cBlack), { cTeal });
        about(m, kHome | kPark | kShop, 1.6f, 7.0f, 21.0f);
    }
    {
        auto& m = c.woman("a grandmother", 74, 0.875f, kPale, D::Bun, kSilver, 0.5f);
        dress(m, Warm, TfWear(W::Midi, cLilac, cPlum, S::Flats, cBrown).hatted(H::Sun, cCream).with(B::Shoulder, cBrown), kGowns); dress(m, Mild, TfWear(T::Blouse, cCream, L::Pleated, cGrey, S::Flats, cBrown).on(O::Cardigan, cLilac).with(B::Shoulder, cBrown), kKnits); dress(m, Cold, TfWear(T::Sweater, cCream, L::Trousers, cGrey, S::Boots, cBrown).on(O::Overcoat, cPlum).hatted(H::Beanie, cLilac).round(N::Scarf, cCream).gloved(), kCoats);
        m.who.specs = TfSpecs::Square;
        about(m, kHome | kPark | kMarket | kPray, 1.2f, 8.0f, 19.5f);
    }
    {
        auto& m = c.man("a grandfather", 78, 0.94f, kTan, D::Fringe, kSilver, Br::Moustache, 0.1f, 0.0f);
        const TfWear w = TfWear(T::Shirt, cStone, L::Trousers, cBrown, S::Oxfords, cBrown).tuck();
        dress(m, Warm, w.hatted(H::Fedora, cCream).trim(cBrown), kPale3); dress(m, Mild, w.on(O::Cardigan, cOlive).hatted(H::Flat, cGrey), kKnits); dress(m, Cold, w.on(O::Overcoat, cBrown).hatted(H::Flat, cGrey).round(N::Scarf, cWine).gloved(), kSober);
        about(m, kHome | kPark | kMarket | kPray, 1.3f, 7.0f, 19.5f);
    }
    {
        auto& m = c.woman("the runner", 31, 0.93f, kEast, D::Ponytail, kBlack, -0.5f);
        dress(m, Warm, TfWear(T::Tank, cOrange, L::Leggings, cBlack, S::Sneakers, cLime), kSummery); dress(m, Mild, TfWear(T::LongTee, cTeal, L::Leggings, cBlack, S::Sneakers, cOrange).sound(), { cTeal, cPink, cGrey, cBlue }); dress(m, Cold, TfWear(T::LongTee, cTeal, L::Leggings, cBlack, S::Sneakers, cOrange).on(O::Shell, cBlue).hatted(H::Beanie, cBlack).trim(cLime).gloved(), { cBlue, cBlack, cPink });
        about(m, kPark | kGym | kHome, 1.1f, 5.5f, 21.0f);
    }
    {
        auto& m = c.man("the other runner", 45, 1.00f, kPale, D::Buzz, kGrey, Br::Stubble, -0.6f, 0.3f);
        dress(m, Warm, TfWear(T::Tee, cLime, L::Shorts, cBlack, S::Sneakers, cBlue).socked().trim(cBlack), { cLime, cWhite, cBlue, cOrange }); dress(m, Mild, TfWear(T::LongTee, cBlue, L::Joggers, cBlack, S::Sneakers, cWhite).trim(cWhite).sound(), { cBlue, cGrey, cBlack });
        about(m, kPark | kGym, 0.9f, 5.5f, 21.0f);
    }
    {
        auto& m = c.man("the dog walker", 28, 0.98f, kBrown, D::Cornrows, kBlack, Br::Goatee, 0.0f, 0.3f);
        dress(m, Warm, TfWear(T::Jersey, cBlue, L::Shorts, cBlack, S::Sneakers, cWhite).trim(cOrange).socked(), { cBlue, cRed, cWhite, cForest, cBlack }); dress(m, Mild, TfWear(T::Hoodie, cForest, L::Joggers, cGrey, S::HighTops, cWhite).trim(cWhite).with(B::Bum, cBlack), kHoods); dress(m, Cold, TfWear(T::Hoodie, cForest, L::Joggers, cGrey, S::Boots, cCamel).on(O::Puffer, cBlack).hatted(H::Beanie, cOrange), kPuffs);
        about(m, kPark | kHome | kStreet, 1.3f, 7.0f, 22.0f);
    }
    {
        auto& m = c.woman("the professor", 58, 0.92f, kBrown, D::Afro, kGrey, 0.35f);
        dress(m, Warm, TfWear(W::ShirtDress, cTeal, cBrown, S::Flats, cBrown).round(N::Beads, cMustard), kGowns); dress(m, Mild, TfWear(T::Turtleneck, cRust, L::Trousers, cBrown, S::Flats, cBrown).on(O::Blazer, cOlive).ajar().with(B::Messenger, cBrown), { cOlive, cPlum, cCoal, cCamel }); dress(m, Cold, TfWear(T::Turtleneck, cRust, L::Trousers, cBrown, S::Boots, cBrown).on(O::Overcoat, cForest).round(N::Shawl, cRust), kCoats);
        m.who.specs = TfSpecs::Round;
        about(m, kArt | kHome | kRail | kDesk, 1.0f, 8.0f, 22.0f);
    }
    {
        auto& m = c.man("the bird watcher", 66, 0.97f, kFair, D::Fringe, kGrey, Br::Full, 0.2f, 0.0f);
        dress(m, Warm, TfWear(T::Shirt, cKhaki, L::Cargo, cStone, S::Boots, cBrown).hatted(H::Bucket, cOlive).with(B::Rucksack, cOlive), { cKhaki, cStone, cSky }); dress(m, Mild, TfWear(T::Shirt, cKhaki, L::Cargo, cStone, S::Boots, cBrown).on(O::Gilet, cOlive).hatted(H::Bucket, cOlive), { cOlive, cBrown, cInk }); dress(m, Cold, TfWear(T::Sweater, cForest, L::Cargo, cOlive, S::Boots, cBrown).on(O::Parka, cKhaki).hatted(H::Flaps, cBrown).trim(cCamel), { cKhaki, cOlive });
        about(m, kPark, 0.7f, 6.0f, 18.0f);
    }
    {
        auto& m = c.woman("expecting nobody", 33, 0.93f, kTan, D::Wavy, kChestnut, 0.9f, true);
        dress(m, Warm, TfWear(W::Midi, cRose, cWine, S::Sandals, cBrown).with(B::Shoulder, cBrown), kGowns); dress(m, Mild, TfWear(W::Knit, cCamel, cBrown, S::Boots, cBrown).with(B::Shoulder, cWine), kKnits); dress(m, Cold, TfWear(W::Knit, cWine, cBrown, S::TallBoots, cBlack).on(O::Overcoat, cBlack).round(N::LongScarf, cPink), kCoats);
        about(m, kStreet | kPark, 1.2f, 8.0f, 22.0f);
    }
}

// ---- the pavement at large ---------------------------------------------------------------------------
void passers(TfCastList& c) {
    {
        auto& m = c.man("the big man", 42, 1.03f, kDeep, D::Buzz, kBlack, Br::Full, 1.35f, 0.6f);
        dress(m, Warm, TfWear(T::Jersey, cWhite, L::Shorts, cBlack, S::Sneakers, cWhite).trim(cBlue).socked(), { cWhite, cRed, cBlack, cGreen }); dress(m, Mild, TfWear(T::Hoodie, cBlack, L::Joggers, cBlack, S::Sneakers, cWhite), kHoods); dress(m, Cold, TfWear(T::Hoodie, cBlack, L::Jeans, cRaw, S::WorkBoots, cCamel).on(O::Puffer, cBlack).hatted(H::Beanie, cBlack), kPuffs);
        about(m, kStreet | kNight, 1.2f, 7.0f, 24.0f);
    }
    {
        auto& m = c.woman("the big woman", 47, 0.92f, kDark, D::Braids, kBlack, 1.25f, true);
        dress(m, Warm, TfWear(W::Midi, cMustard, cBrown, S::Sandals, cBrown).with(B::Tote, cRust), kSummery); dress(m, Mild, TfWear(T::Blouse, cPlum, L::Trousers, cBlack, S::Flats, cBlack).on(O::Cardigan, cRust).ajar().with(B::Shoulder, cBlack), kKnits); dress(m, Cold, TfWear(T::Sweater, cPlum, L::Trousers, cBlack, S::Boots, cBlack).on(O::LongPuffer, cWine).hatted(H::Beanie, cPink), kPuffs);
        about(m, kStreet | kPray, 1.3f, 7.0f, 21.0f);
    }
    {
        auto& m = c.man("in a cap", 23, 0.99f, kTan, D::Short, kEspresso, Br::Goatee, -0.2f, 0.4f);
        dress(m, Warm, TfWear(T::Tee, cBlack, L::Cargo, cKhaki, S::HighTops, cRed).hatted(H::Cap, cRed).trim(cWhite), kTees); dress(m, Mild, TfWear(T::Hoodie, cStone, L::Cargo, cOlive, S::HighTops, cWhite).hatted(H::CapBack, cBlack).sound(), kHoods); dress(m, Cold, TfWear(T::Hoodie, cStone, L::Cargo, cOlive, S::WorkBoots, cCamel).on(O::Bomber, cOlive).hatted(H::Cap, cBlack), { cOlive, cBlack, cNavy, cWine }); dress(m, Wet, TfWear(T::Hoodie, cBlack, L::Cargo, cOlive, S::HighTops, cBlack).hatted(H::Hood, cBlack), { cBlack });
        about(m, kStreet | kNight | kPark, 1.6f, 9.0f, 24.0f);
    }
    {
        auto& m = c.woman("with headphones", 21, 0.91f, kTan, D::Long, kBlack, -0.1f);
        dress(m, Warm, TfWear(T::Tee, cWhite, L::Mini, cBlack, S::Sneakers, cWhite).sound().trim(cPink).with(B::Crossbody, cBlack), kTees); dress(m, Mild, TfWear(T::Hoodie, cLilac, L::Wide, cWash, S::Sneakers, cWhite).sound().trim(cWhite).with(B::Rucksack, cPink), kHoods); dress(m, Cold, TfWear(T::Hoodie, cCream, L::Wide, cWash, S::Boots, cBlack).on(O::Puffer, cStone).sound().trim(cBlack), kPuffs);
        about(m, kStreet | kLoft, 1.5f, 8.0f, 24.0f);
    }
    {
        auto& m = c.man("the regular", 57, 0.96f, kPale, D::Short, kGrey, Br::Stubble, 0.9f, 0.2f);
        dress(m, Warm, TfWear(T::Polo, cStone, L::Trousers, cKhaki, S::Sneakers, cWhite).trim(cNavy).tuck(), kShirts); dress(m, Mild, TfWear(T::Shirt, cRed, L::Jeans, cDenim, S::Boots, cBrown).on(O::Bomber, cNavy).ajar().trim(cNavy), { cNavy, cBlack, cBrown }); dress(m, Cold, TfWear(T::Sweater, cGrey, L::Jeans, cDenim, S::Boots, cBrown).on(O::Peacoat, cBlack).hatted(H::Beanie, cNavy).gloved(), kSober);
        about(m, kStreet | kNight, 1.4f, 7.0f, 24.0f);
    }
    {
        auto& m = c.woman("off to a party", 28, 0.95f, kFair, D::Wavy, kBlond, -0.2f, true);
        dress(m, Warm, TfWear(W::Evening, cWine, cBlack, S::Pumps, cBlack), { cWine, cBlack, cForest, cBlue, Vec3(.50f, .40f, .22f) }); dress(m, Cold, TfWear(W::Evening, cBlack, cBlack, S::Pumps, cBlack).on(O::Overcoat, cBlack).round(N::Shawl, cStone), { cBlack, cCream, cWine });
        about(m, kNight | kArt, 1.0f, 18.0f, 24.0f);
    }
    {
        auto& m = c.man("in a dinner jacket", 48, 1.00f, kTan, D::SidePart, kBlack, Br::None, 0.0f, 0.3f);
        dress(m, Mild, TfWear(T::Shirt, cWhite, L::Trousers, cBlack, S::Oxfords, cBlack).on(O::Suit, cBlack).round(N::BowTie, cBlack).tuck(), { cBlack, cNavy, cWine });
        about(m, kNight | kArt, 0.7f, 18.0f, 24.0f);
    }
    {
        auto& m = c.man("the tourist", 50, 0.98f, kPale, D::Fringe, kLightBrown, Br::None, 0.8f, 0.0f);
        dress(m, Warm, TfWear(T::Polo, cOrange, L::Shorts, cKhaki, S::Sandals, cBrown).trim(cWhite).socked().hatted(H::Bucket, cStone).with(B::Bum, cBlack), kSummery); dress(m, Mild, TfWear(T::Polo, cSky, L::Trousers, cKhaki, S::Sneakers, cWhite).on(O::Shell, cBlue).trim(cBlack).with(B::Rucksack, cBlack).hatted(H::Cap, cKhaki), { cBlue, cRed, cGreen, cBlack });
        about(m, kShop | kArt | kPark | kRail, 1.1f, 9.0f, 22.0f);
    }
    {
        auto& m = c.woman("the tourist's wife", 48, 0.91f, kPale, D::Pixie, kRed, 0.6f);
        dress(m, Warm, TfWear(T::Tank, cPink, L::Shorts, cWhite, S::Sandals, cBrown).hatted(H::Sun, cCream).trim(cPink).with(B::Crossbody, cBrown), kSummery); dress(m, Mild, TfWear(T::Stripes, cWhite, L::Jeans, cWash, S::Sneakers, cPink).trim(cRed).on(O::Shell, cPink).with(B::Crossbody, cBrown), { cPink, cMint, cYellow, cWhite });
        m.who.specs = TfSpecs::Sun;
        about(m, kShop | kArt | kPark | kRail, 1.1f, 9.0f, 22.0f);
    }
    {
        auto& m = c.man("in denim", 36, 1.02f, kFair, D::Quiff, kChestnut, Br::Moustache, 0.0f, 0.6f);
        dress(m, Warm, TfWear(T::Tee, cWhite, L::Jeans, cRaw, S::Boots, cBrown).tuck(), kTees); dress(m, Mild, TfWear(T::Tee, cWhite, L::Jeans, cRaw, S::Boots, cBrown).on(O::Denim, cDenim).ajar().tuck(), kDenims); dress(m, Cold, TfWear(T::Sweater, cRust, L::Jeans, cRaw, S::Boots, cBrown).on(O::Peacoat, cCamel).hatted(H::Beanie, cForest), kCoats);
        about(m, kStreet | kLoft | kNight, 1.3f, 8.0f, 24.0f);
    }
    {
        auto& m = c.woman("in a yellow mac", 34, 0.90f, kDeep, D::Afro, kBlack, 0.1f, true);
        dress(m, Warm, TfWear(W::Summer, cYellow, cWhite, S::Flats, cWhite).with(B::Crossbody, cRust), kSummery); dress(m, Mild, TfWear(T::Sweater, cMustard, L::Slim, cRaw, S::Boots, cBrown).with(B::Shoulder, cBrown), kKnits); dress(m, Cold, TfWear(T::Sweater, cMustard, L::Slim, cRaw, S::TallBoots, cBrown).on(O::Trench, cCamel).round(N::Scarf, cTeal), kCoats); dress(m, Wet, TfWear(T::Sweater, cInk, L::Slim, cRaw, S::RainBoots, cYellow).on(O::Raincoat, cYellow), kRains);
        about(m, kStreet | kArt, 1.3f, 8.0f, 23.0f);
    }
    {
        auto& m = c.man("the student", 19, 1.00f, kBrown, D::Curly, kBlack, Br::None, -0.7f, 0.0f);
        dress(m, Warm, TfWear(T::Tee, cMint, L::Jeans, cWash, S::Sneakers, cWhite).with(B::Rucksack, cNavy), kTees); dress(m, Mild, TfWear(T::Sweater, cForest, L::Jeans, cWash, S::Sneakers, cWhite).with(B::Rucksack, cNavy).sound(), kKnits); dress(m, Cold, TfWear(T::Hoodie, cMustard, L::Jeans, cDenim, S::Boots, cBrown).on(O::Denim, cDenim).ajar().round(N::Scarf, cForest).with(B::Rucksack, cNavy), kDenims);
        m.who.specs = TfSpecs::Round;
        about(m, kRail | kArt | kPark | kShop, 1.4f, 7.0f, 24.0f);
    }
    {
        auto& m = c.woman("on the night shift", 52, 0.89f, kEast, D::Pixie, kEspresso, 0.1f);
        dress(m, Warm, TfWear(T::Blouse, cMint, L::Trousers, cBlack, S::Flats, cBlack).with(B::Tote, cBlue), kShirts); dress(m, Mild, TfWear(T::Sweater, cGrey, L::Trousers, cBlack, S::Sneakers, cGrey).on(O::Gilet, cPlum).with(B::Tote, cBlue), kPuffs); dress(m, Cold, TfWear(T::Sweater, cGrey, L::Trousers, cBlack, S::Boots, cBlack).on(O::LongPuffer, cInk).hatted(H::Beanie, cGrey).with(B::Tote, cBlue), kPuffs);
        about(m, kStreet, 1.3f, 5.0f, 24.0f);
    }
    {
        auto& m = c.man("tall and thin", 34, 1.075f, kDark, D::Locs, kBlack, Br::Short, -0.8f, 0.1f);
        dress(m, Warm, TfWear(T::LongTee, cRust, L::Slim, cBlack, S::HighTops, cWhite), kTees); dress(m, Mild, TfWear(T::Turtleneck, cCream, L::Slim, cBlack, S::Boots, cBrown).on(O::Overcoat, cCamel).ajar(), kCoats); dress(m, Cold, TfWear(T::Turtleneck, cCream, L::Slim, cBlack, S::Boots, cBrown).on(O::Overcoat, cCoal).round(N::LongScarf, cRust), kCoats);
        about(m, kLoft | kNight | kShop | kArt, 1.0f, 9.0f, 24.0f);
    }
    {
        auto& m = c.woman("just back from a jog", 24, 0.96f, kFair, D::Braids, kLightBrown, -0.3f);
        dress(m, Warm, TfWear(T::Tank, cWhite, L::Shorts, cPink, S::Sneakers, cBlue).hatted(H::Cap, cWhite).trim(cPink), kSummery); dress(m, Mild, TfWear(T::Hoodie, cMint, L::Joggers, cStone, S::Sneakers, cWhite).with(B::Bum, cPink), kHoods); dress(m, Cold, TfWear(T::Hoodie, cMint, L::Joggers, cGrey, S::Boots, cCamel).on(O::Gilet, cCream).hatted(H::Bobble, cPink).trim(cWhite), kPuffs);
        about(m, kPark | kGym | kHome, 1.0f, 7.0f, 21.0f);
    }
    {
        auto& m = c.man("the night owl", 40, 0.97f, kOlive, D::Tousled, kBlack, Br::Stubble, 0.1f, 0.2f);
        dress(m, Warm, TfWear(T::Shirt, cBlack, L::Jeans, cBlack, S::Boots, cBlack), { cBlack, cWine, cInk, cWhite }); dress(m, Mild, TfWear(T::Tee, cGrey, L::Jeans, cBlack, S::Boots, cBlack).on(O::Biker, cBrown).ajar(), kLeathers); dress(m, Cold, TfWear(T::Turtleneck, cBlack, L::Jeans, cBlack, S::Boots, cBlack).on(O::Trench, cCoal), kSober);
        about(m, kNight | kLoft, 1.2f, 16.0f, 24.0f);
    }
}

// ---- from everywhere ------------------------------------------------------------------------------------
void world(TfCastList& c) {
    {
        auto& m = c.woman("in a sari", 45, 0.89f, kBrown, D::Bun, kBlack, 0.35f, true);
        dress(m, Warm, TfWear(W::Sari, Vec3(.42f, .030f, .11f), Vec3(.58f, .40f, .10f), S::Sandals, cBrown).round(N::None, cForest), kSilks); dress(m, Cold, TfWear(W::Kameez, cPlum, Vec3(.58f, .40f, .10f), S::Boots, cBrown).on(O::Overcoat, cCamel).round(N::Shawl, cRose), kCoats);
        about(m, kStreet | kPray | kPark, 1.0f, 8.0f, 21.0f);
    }
    {
        auto& m = c.woman("in a kameez", 27, 0.90f, kTan, D::Braids, kBlack, 0.0f, true);
        dress(m, Warm, TfWear(W::Kameez, cTeal, Vec3(.58f, .40f, .10f), S::Sandals, cBrown).round(N::Shawl, cPink).with(B::Shoulder, cBrown), kSilks); dress(m, Mild, TfWear(W::Kameez, cRust, cCream, S::Flats, cBrown).round(N::Shawl, cCream), kSilks);
        about(m, kStreet | kRail, 0.9f, 8.0f, 22.0f);
    }
    {
        auto& m = c.man("in a kurta", 55, 0.96f, kBrown, D::Short, kGrey, Br::Full, 0.4f, 0.1f);
        dress(m, Warm, TfWear(W::Kurta, cWhite, cStone, S::Sandals, cBrown).hatted(H::Kufi, cWhite), kPale3); dress(m, Cold, TfWear(W::Kurta, cStone, cStone, S::Oxfords, cBrown).on(O::Overcoat, cGrey).hatted(H::Kufi, cStone).round(N::Scarf, cForest), kSober);
        about(m, kStreet | kPray, 0.9f, 7.0f, 21.0f);
    }
    {
        auto& m = c.man("in a turban", 44, 1.01f, kTan, D::Bald, kBlack, Br::Long, 0.3f, 0.4f);
        dress(m, Warm, TfWear(T::Shirt, cSky, L::Trousers, cCoal, S::Oxfords, cBlack).hatted(H::Turban, cOrange).tuck(), kShirts); dress(m, Mild, TfWear(T::Shirt, cWhite, L::Trousers, cNavy, S::Oxfords, cBlack).on(O::Suit, cNavy).round(N::Tie, cMustard).hatted(H::Turban, cNavy).tuck(), kSober); dress(m, Cold, TfWear(T::Sweater, cWine, L::Trousers, cCoal, S::Boots, cBlack).on(O::Puffer, cBlack).hatted(H::Turban, cWine), kPuffs);
        about(m, kDown | kStreet, 1.0f, 6.0f, 22.0f);
    }
    {
        auto& m = c.woman("in a headscarf", 30, 0.92f, kOlive, D::Bald, kBlack, 0.0f, true);
        dress(m, Warm, TfWear(T::Blouse, cCream, L::LongSkirt, cInk, S::Flats, cBlack).hatted(H::Hijab, cRose).trim(cRose).with(B::Shoulder, cBrown), kShirts); dress(m, Mild, TfWear(T::Sweater, cStone, L::Wide, cBlack, S::Sneakers, cWhite).on(O::Trench, cKhaki).ajar().hatted(H::Hijab, cStone), { cKhaki, cBlack, cForest }); dress(m, Cold, TfWear(T::Sweater, cStone, L::Wide, cBlack, S::Boots, cBlack).on(O::LongPuffer, cBlack).hatted(H::Hijab, cTeal), kPuffs);
        about(m, kStreet | kDown | kArt, 1.2f, 7.0f, 22.0f);
    }
    {
        auto& m = c.woman("in an abaya", 40, 0.90f, kTan, D::Bald, kBlack, 0.3f, true);
        dress(m, Warm, TfWear(W::Abaya, cBlack, cCoal, S::Flats, cBlack).hatted(H::Hijab, cBlack).with(B::Shoulder, cCamel), { cBlack, cInk, cPlum, cBrown }); dress(m, Cold, TfWear(W::Abaya, cCoal, cCoal, S::Boots, cBlack).on(O::Overcoat, cBlack).hatted(H::Hijab, cGrey), { cBlack, cGrey });
        about(m, kStreet | kPray, 0.7f, 8.0f, 21.0f);
    }
    {
        auto& m = c.man("in a boubou", 60, 1.00f, kDark, D::Buzz, kGrey, Br::None, 0.4f, 0.2f);
        dress(m, Warm, TfWear(W::Boubou, cSky, Vec3(.55f, .40f, .12f), S::Sandals, cBrown).hatted(H::Kufi, cSky), { cSky, cWhite, cGreen, cPlum, cMustard }); dress(m, Cold, TfWear(T::Sweater, cBrown, L::Trousers, cCoal, S::Boots, cBrown).on(O::Overcoat, cBrown).hatted(H::Kufi, cBlack).round(N::Scarf, cMustard), kSober);
        about(m, kStreet | kPray, 0.8f, 8.0f, 21.0f);
    }
    {
        auto& m = c.woman("in printed cloth", 50, 0.91f, kDark, D::Bald, kBlack, 0.8f, true);
        dress(m, Warm, TfWear(W::Wrapper, cOrange, cBlue, S::Sandals, cBrown).round(N::None, cYellow).hatted(H::Wrap, cOrange).with(B::Tote, cBrown)); dress(m, Cold, TfWear(W::Wrapper, cGreen, cYellow, S::Boots, cBrown).round(N::None, cRed).on(O::LongPuffer, cBlack).hatted(H::Wrap, cGreen), kPuffs);
        about(m, kStreet | kPray, 1.0f, 8.0f, 21.0f);
    }
    {
        auto& m = c.man("in a broad hat", 37, 0.98f, kPale, D::Short, kEspresso, Br::Long, 0.2f, 0.0f);
        const TfWear w = TfWear(T::Shirt, cWhite, L::Trousers, cBlack, S::Oxfords, cBlack).on(O::Overcoat, cBlack).hatted(H::Broad, cBlack).trim(cCoal);
        dress(m, Warm, TfWear(T::Shirt, cWhite, L::Trousers, cBlack, S::Oxfords, cBlack).tuck().hatted(H::Broad, cBlack).trim(cCoal)); dress(m, Mild, w.ajar().tuck()); dress(m, Cold, w.round(N::Scarf, cCoal));
        m.who.specs = TfSpecs::Round;
        about(m, kStreet | kDown | kPray, 0.8f, 7.0f, 21.0f);
    }
    {
        auto& m = c.man("in a thobe", 32, 0.98f, kOlive, D::Short, kBlack, Br::Short, 0.1f, 0.2f);
        dress(m, Warm, TfWear(W::Thobe, cWhite, cStone, S::Sandals, cBrown).hatted(H::Kufi, cWhite), { cWhite, cStone, cGrey });
        about(m, kPray | kStreet, 0.5f, 7.0f, 21.0f);
    }
    {
        auto& m = c.woman("with groceries", 65, 0.87f, kEast, D::Curly, kGrey, 0.2f);
        dress(m, Warm, TfWear(T::Blouse, cPink, L::Trousers, cInk, S::Flats, cBlack).hatted(H::Sun, cStone).trim(cPink).with(B::Crossbody, cBlack), kShirts); dress(m, Mild, TfWear(T::Sweater, cRose, L::Trousers, cInk, S::Sneakers, cGrey).on(O::Gilet, cWine).with(B::Tote, cRed), kPuffs); dress(m, Cold, TfWear(T::Sweater, cRose, L::Trousers, cInk, S::Boots, cBlack).on(O::Puffer, cPlum).hatted(H::Beanie, cRose).with(B::Tote, cRed), kPuffs);
        about(m, kMarket | kStreet | kPark, 1.3f, 6.5f, 20.0f);
    }
    {
        auto& m = c.man("from the islands", 49, 0.99f, kDeep, D::Locs, kBlack, Br::Full, 0.1f, 0.3f);
        dress(m, Warm, TfWear(T::Shirt, cGreen, L::Shorts, cStone, S::Sandals, cBrown).hatted(H::Beanie, cRed), kSummery); dress(m, Mild, TfWear(T::Sweater, cRed, L::Jeans, cDenim, S::Boots, cBrown).on(O::Denim, cWash).ajar(), kDenims);
        about(m, kStreet | kPark | bit(P::Music), 0.9f, 9.0f, 24.0f);
    }
}

// ---- children ---------------------------------------------------------------------------------------------
void children(TfCastList& c) {
    {
        auto& m = c.child("a girl of six", 6, true, kFair, D::Pigtails, kBlond);
        dress(m, Warm, TfWear(W::Summer, cPink, cWhite, S::Sandals, cPink), kSummery); dress(m, Mild, TfWear(T::Stripes, cPink, L::Leggings, cPlum, S::Sneakers, cPink).trim(cWhite).on(O::Denim, cWash), kDenims); dress(m, Cold, TfWear(T::Sweater, cPink, L::Leggings, cPlum, S::Boots, cPink).on(O::Puffer, cPink).hatted(H::Bobble, cLilac).trim(cWhite), kPuffs); dress(m, Wet, TfWear(T::Sweater, cPink, L::Leggings, cPlum, S::RainBoots, cRed).on(O::Raincoat, cYellow).hatted(H::Hood, cYellow), { cYellow });
        about(m, kHome | kPark | kShop, 0.9f, 7.5f, 19.5f);
    }
    {
        auto& m = c.child("a boy of seven", 7, false, kDeep, D::Short, kBlack);
        dress(m, Warm, TfWear(T::Tee, cGreen, L::Shorts, cDenim, S::Sneakers, cRed).socked().hatted(H::CapBack, cBlue), kSummery); dress(m, Mild, TfWear(T::Hoodie, cOrange, L::Jeans, cDenim, S::Sneakers, cRed).with(B::School, cBlue), { cOrange, cBlue, cGreen, cGrey }); dress(m, Cold, TfWear(T::Hoodie, cOrange, L::Jeans, cDenim, S::Boots, cBrown).on(O::Puffer, cBlue).hatted(H::Bobble, cRed).trim(cYellow), kPuffs);
        about(m, kHome | kPark | kShop, 0.9f, 7.5f, 19.5f);
    }
    {
        auto& m = c.child("a schoolgirl", 10, true, kEast, D::Ponytail, kBlack);
        const TfWear w = TfWear(T::Shirt, cWhite, L::Pleated, cInk, S::Flats, cBlack).socked().tuck().with(B::School, cRed);
        dress(m, Warm, w, { cWhite, cSky }); dress(m, Mild, w.on(O::Cardigan, cNavy), { cNavy, cWine, cForest }); dress(m, Cold, w.on(O::Peacoat, cNavy).round(N::Scarf, cRed).shod(S::Boots, cBlack), { cNavy, cRed, cCamel });
        about(m, kHome | kRail | kShop | kPark, 1.1f, 7.3f, 18.0f);
    }
    {
        auto& m = c.child("a schoolboy", 11, false, kPale, D::Tousled, kLightBrown);
        const TfWear w = TfWear(T::Shirt, cWhite, L::Trousers, cCoal, S::Oxfords, cBlack).round(N::Tie, cWine).tuck().with(B::School, cNavy);
        dress(m, Warm, w, { cWhite, cSky }); dress(m, Mild, w.on(O::Blazer, cNavy), { cNavy, cWine, cForest }); dress(m, Cold, w.on(O::Puffer, cNavy).hatted(H::Beanie, cGrey), { cNavy, cBlack, cRed });
        about(m, kHome | kRail | kShop | kPark, 1.1f, 7.3f, 18.0f);
    }
    {
        auto& m = c.child("a girl of twelve", 12, true, kBrown, D::Afro, kBlack);
        dress(m, Warm, TfWear(T::Jersey, cOrange, L::Shorts, cBlack, S::HighTops, cWhite).trim(cWhite).socked(), kSummery); dress(m, Mild, TfWear(T::Hoodie, cLilac, L::Jeans, cWash, S::HighTops, cWhite).with(B::School, cTeal), kHoods); dress(m, Cold, TfWear(T::Hoodie, cLilac, L::Jeans, cWash, S::Boots, cBrown).on(O::Bomber, cPink).trim(cPlum), kPuffs);
        m.who.specs = TfSpecs::Heavy;
        about(m, kHome | kPark | kStreet, 0.9f, 7.5f, 20.0f);
    }
    {
        auto& m = c.child("a stout boy", 9, false, kTan, D::Buzz, kBlack, 0.8f);
        dress(m, Warm, TfWear(T::Stripes, cWhite, L::Shorts, cNavy, S::Sneakers, cBlue).trim(cRed).socked()); dress(m, Mild, TfWear(T::Sweater, cForest, L::Cargo, cKhaki, S::Sneakers, cBlue).hatted(H::Cap, cRed), kKnits); dress(m, Cold, TfWear(T::Sweater, cForest, L::Cargo, cKhaki, S::Boots, cBrown).on(O::Parka, cBlue).hatted(H::Flaps, cInk).trim(cCream), { cBlue, cOlive, cRed });
        about(m, kHome | kPark | kShop, 0.8f, 7.5f, 19.5f);
    }
    {
        auto& m = c.child("a very small one", 4, false, kOlive, D::Curly, kChestnut);
        dress(m, Warm, TfWear(T::Tee, cYellow, L::Shorts, cBlue, S::Sandals, cRed).hatted(H::Bucket, cYellow), kSummery); dress(m, Mild, TfWear(T::Sweater, cRed, L::Joggers, cInk, S::Sneakers, cYellow), { cRed, cGreen, cMustard, cBlue }); dress(m, Cold, TfWear(T::Sweater, cRed, L::Joggers, cInk, S::Boots, cBlue).on(O::LongPuffer, cGreen).hatted(H::Bobble, cYellow).trim(cRed), kPuffs);
        about(m, kHome | kPark, 0.6f, 8.0f, 18.5f);
    }
    {
        auto& m = c.child("a skater of thirteen", 13, false, kFair, D::Long, kBlond);
        dress(m, Warm, TfWear(T::Tee, cBlack, L::Shorts, cStone, S::HighTops, cBlack).socked().trim(cWhite), kTees); dress(m, Mild, TfWear(T::Hoodie, cBlack, L::Wide, cStone, S::HighTops, cBlack).hatted(H::Beanie, cGreen).trim(cWhite), kHoods);
        about(m, kPark | kLoft | kStreet, 0.8f, 9.0f, 20.5f);
    }
}

// ---- and more of the pavement ------------------------------------------------------------------------------
void strangers(TfCastList& c) {
    {
        auto& m = c.man("the gardener", 38, 0.97f, kFair, D::Tousled, kLightBrown, Br::Full, 0.1f, 0.4f);
        dress(m, Warm, TfWear(T::Tee, cStone, L::Dungarees, cDenim, S::WorkBoots, cBrown).hatted(H::Sun, cCream).trim(cForest), kTees); dress(m, Mild, TfWear(T::Shirt, cRust, L::Dungarees, cDenim, S::RainBoots, cForest), { cRust, cForest, cInk }); dress(m, Cold, TfWear(T::Sweater, cForest, L::Dungarees, cRaw, S::RainBoots, cForest).on(O::Gilet, cOlive).hatted(H::Beanie, cMustard), kPuffs);
        about(m, kPark | kHome | kMarket, 0.9f, 7.0f, 19.0f);
    }
    {
        auto& m = c.woman("the potter", 35, 0.93f, kPale, D::Bun, kAsh, 0.1f);
        dress(m, Warm, TfWear(T::Tank, cWhite, L::Dungarees, cRust, S::Sandals, cBrown), { cWhite, cMint, cMustard }); dress(m, Mild, TfWear(T::Stripes, cWhite, L::Dungarees, cWash, S::Sneakers, cRed).trim(cNavy)); dress(m, Cold, TfWear(T::Turtleneck, cMustard, L::Dungarees, cRaw, S::Boots, cBrown).on(O::Overcoat, cStone).ajar().round(N::LongScarf, cForest), kCoats);
        about(m, kLoft | kArt | kMarket, 1.0f, 9.0f, 23.0f);
    }
    {
        auto& m = c.man("the mechanic", 31, 1.00f, kTan, D::Buzz, kBlack, Br::Moustache, 0.2f, 0.7f);
        dress(m, Warm, TfWear(T::Tee, cGrey, L::Dungarees, cInk, S::WorkBoots, cBlack).gloved(), { cGrey, cWhite, cBlack }); dress(m, Mild, TfWear(T::LongTee, cGrey, L::Dungarees, cInk, S::WorkBoots, cBlack).hatted(H::CapBack, cInk).trim(cBlack), { cGrey, cRust, cNavy });
        about(m, kWork | kLoft, 0.8f, 7.0f, 20.0f);
    }
    {
        auto& m = c.man("in linen", 53, 1.00f, kOlive, D::SidePart, kSilver, Br::Stubble, 0.1f, 0.2f);
        dress(m, Warm, TfWear(T::Shirt, cWhite, L::Trousers, cStone, S::Sandals, cBrown).hatted(H::Fedora, cStone).trim(cNavy), kPale3); dress(m, Mild, TfWear(T::Shirt, cSky, L::Trousers, cCream, S::Oxfords, cBrown).on(O::Blazer, cCamel).ajar().tuck(), { cCamel, cSky, cStone, cOlive });
        m.who.specs = TfSpecs::Sun;
        about(m, kShop | kPark | kArt, 0.8f, 9.0f, 23.0f);
    }
    {
        auto& m = c.woman("all in black", 32, 0.95f, kEast, D::Long, kBlack, -0.6f, true);
        dress(m, Warm, TfWear(W::Midi, cBlack, cCoal, S::Boots, cBlack).with(B::Shoulder, cBlack), { cBlack, cCoal, cWhite }); dress(m, Mild, TfWear(T::Turtleneck, cBlack, L::Wide, cBlack, S::Boots, cBlack).on(O::Trench, cBlack), { cBlack, cCoal, cWine }); dress(m, Cold, TfWear(T::Turtleneck, cBlack, L::Slim, cBlack, S::TallBoots, cBlack).on(O::Overcoat, cBlack).hatted(H::Beret, cBlack).gloved(), { cBlack, cGrey });
        m.who.specs = TfSpecs::Sun;
        about(m, kDown | kLoft | kShop | kArt, 1.1f, 9.0f, 24.0f);
    }
    {
        auto& m = c.woman("going to church", 68, 0.90f, kDark, D::Curly, kGrey, 0.6f, true);
        dress(m, Warm, TfWear(W::Midi, cLilac, cPlum, S::Pumps, cWhite).hatted(H::Broad, cLilac).round(N::Beads, cWhite).trim(cPlum), kGowns); dress(m, Mild, TfWear(T::Blouse, cWhite, L::Pencil, cWine, S::Pumps, cWine).on(O::Blazer, cWine).hatted(H::Broad, cWine).trim(cBlack).round(N::Beads, cWhite), { cWine, cLilac, cForest, cNavy }); dress(m, Cold, TfWear(T::Blouse, cWhite, L::Pencil, cBlack, S::Boots, cBlack).on(O::Overcoat, cRed).hatted(H::Broad, cBlack).trim(cRed).gloved(), kCoats);
        about(m, kPray | kHome, 0.9f, 8.0f, 19.0f);
    }
    {
        auto& m = c.man("the deacon", 64, 0.99f, kDeep, D::Fringe, kGrey, Br::Moustache, 0.5f, 0.2f);
        dress(m, Mild, TfWear(T::Shirt, cWhite, L::Trousers, cWine, S::Oxfords, cBlack).on(O::Suit, cWine).round(N::Tie, cMustard).hatted(H::Fedora, cWine).trim(cBlack).tuck(), { cWine, cBrown, cCoal, cStone });
        about(m, kPray | kHome, 0.7f, 8.0f, 20.0f);
    }
    {
        auto& m = c.man("the cyclist", 34, 1.01f, kPale, D::Short, kBlond, Br::Stubble, -0.6f, 0.4f);
        dress(m, Warm, TfWear(T::Jersey, cRed, L::Leggings, cBlack, S::Sneakers, cWhite).hatted(H::Helmet, cWhite).trim(cWhite), { cRed, cBlue, cLime, cYellow }); dress(m, Mild, TfWear(T::LongTee, cBlack, L::Leggings, cBlack, S::Sneakers, cWhite).on(O::Shell, cOrange).hatted(H::Helmet, cCoal).trim(cBlack).with(B::Messenger, cBlack), { cOrange, cLime, cBlue });
        about(m, kPark | kLoft | kHome, 0.8f, 6.5f, 21.0f);
    }
    {
        auto& m = c.woman("with a violin lesson", 17, 0.92f, kEast, D::Braids, kBlack, -0.3f);
        m.from = 7.5f; m.to = 21.0f;
        dress(m, Warm, TfWear(T::Blouse, cWhite, L::Mini, cInk, S::Flats, cBlack).socked().with(B::Rucksack, cBrown), kPale3); dress(m, Mild, TfWear(T::Shirt, cWhite, L::Pleated, cWine, S::Sneakers, cWhite).on(O::Cardigan, cInk).socked().with(B::Rucksack, cBrown), { cInk, cForest, cCream }); dress(m, Cold, TfWear(T::Sweater, cWhite, L::Pleated, cWine, S::Boots, cBrown).on(O::Peacoat, cCamel).round(N::Scarf, cWine).with(B::Rucksack, cBrown), kCoats);
        m.places = kArt | kRail | kHome; m.share = 0.9f;
    }
    {
        auto& m = c.man("sixteen and tall", 16, 1.04f, kDark, D::TopKnot, kBlack, Br::None, -0.6f, 0.2f);
        dress(m, Warm, TfWear(T::Jersey, cGreen, L::Shorts, cGreen, S::HighTops, cWhite).trim(cWhite).socked(), { cGreen, cRed, cBlack, cWhite, cPlum }); dress(m, Mild, TfWear(T::Hoodie, cRed, L::Joggers, cBlack, S::HighTops, cRed).trim(cWhite).sound(), kHoods); dress(m, Cold, TfWear(T::Hoodie, cRed, L::Joggers, cBlack, S::HighTops, cRed).on(O::LongPuffer, cBlack).trim(cWhite), kPuffs);
        about(m, kStreet | kPark | kGym, 1.1f, 7.5f, 22.5f);
    }
    {
        auto& m = c.woman("his grandmother", 71, 0.88f, kDark, D::Buzz, kSilver, 0.2f, true);
        dress(m, Warm, TfWear(W::Wrapper, cPlum, cMustard, S::Sandals, cBrown).round(N::None, cTeal).hatted(H::Wrap, cPlum)); dress(m, Mild, TfWear(T::Sweater, cPlum, L::LongSkirt, cRust, S::Flats, cBlack).round(N::Beads, cMustard).with(B::Shoulder, cBlack), kKnits); dress(m, Cold, TfWear(T::Sweater, cPlum, L::LongSkirt, cRust, S::Boots, cBlack).on(O::Puffer, cTeal).hatted(H::Wrap, cMustard).trim(cPlum).gloved(), kPuffs);
        about(m, kHome | kMarket | kPray, 0.9f, 8.0f, 19.5f);
    }
    {
        auto& m = c.man("selling fish", 50, 0.95f, kEast, D::Short, kGrey, Br::None, 0.3f, 0.5f);
        dress(m, Mild, TfWear(T::Tee, cWhite, L::Trousers, cInk, S::RainBoots, cWhite).aproned(cYellow).gloved(), { cWhite, cGrey, cSky }); dress(m, Cold, TfWear(T::Sweater, cInk, L::Trousers, cInk, S::RainBoots, cWhite).hatted(H::Beanie, cRed).aproned(cYellow).gloved(), { cInk, cGrey, cForest });
        about(m, kMarket | bit(P::Counter), 1.0f, 5.0f, 19.0f);
    }
    {
        auto& m = c.woman("the florist", 43, 0.92f, kOlive, D::Wavy, kGrey, 0.3f);
        dress(m, Mild, TfWear(T::Sweater, cRose, L::Slim, cRaw, S::Boots, cBrown).aproned(cForest), kKnits);
        about(m, kMarket | kShop | bit(P::Counter), 0.8f, 6.0f, 20.0f);
    }
    {
        auto& m = c.woman("the librarian", 57, 0.93f, kFair, D::Bun, kAsh, 0.0f);
        dress(m, Mild, TfWear(T::Turtleneck, cForest, L::Pleated, cCamel, S::Flats, cBrown).round(N::Beads, cRust).on(O::Cardigan, cCamel).ajar(), kKnits); dress(m, Cold, TfWear(T::Turtleneck, cForest, L::Pleated, cCamel, S::Boots, cBrown).on(O::Overcoat, cForest).round(N::LongScarf, cCamel).hatted(H::Beret, cForest), kCoats);
        m.who.specs = TfSpecs::Round;
        about(m, kArt | kDesk | kHome, 0.9f, 8.0f, 20.0f);
    }
    {
        auto& m = c.man("the programmer", 28, 0.98f, kBrown, D::Tousled, kBlack, Br::Short, 0.3f, 0.0f);
        dress(m, Warm, TfWear(T::Tee, cPlum, L::Shorts, cGrey, S::Sandals, cBlack).socked().sound().trim(cBlack).with(B::Rucksack, cGrey), kTees); dress(m, Mild, TfWear(T::Hoodie, cGrey, L::Jeans, cDenim, S::Sneakers, cGrey).round(N::Lanyard, cOrange).with(B::Rucksack, cGrey), kHoods); dress(m, Cold, TfWear(T::Hoodie, cGrey, L::Jeans, cDenim, S::Boots, cBrown).on(O::Gilet, cInk).with(B::Rucksack, cGrey), kPuffs);
        about(m, kDown | kLoft | kRail, 1.3f, 8.5f, 23.0f);
    }
    {
        auto& m = c.woman("in pink from head to foot", 23, 0.94f, kDeep, D::Afro, kPink, 0.2f, true);
        dress(m, Warm, TfWear(T::Tank, cPink, L::Mini, cRose, S::HighTops, cPink).with(B::Bum, cRose), { cPink, cWhite, cLilac }); dress(m, Mild, TfWear(T::Hoodie, cPink, L::Flared, cRose, S::HighTops, cWhite).trim(cWhite), { cPink, cLilac, cMint, cYellow }); dress(m, Cold, TfWear(T::Hoodie, cPink, L::Flared, cRose, S::Boots, cWhite).on(O::Puffer, cPink).hatted(H::Muffs, cWhite).trim(cRose), { cPink, cLilac, cMint });
        about(m, kLoft | kNight | kShop, 0.8f, 11.0f, 24.0f);
    }
    {
        auto& m = c.man("with a cane once", 83, 0.93f, kEast, D::Fringe, kSilver, Br::None, -0.4f, 0.0f);
        dress(m, Warm, TfWear(T::Shirt, cWhite, L::Trousers, cGrey, S::Sneakers, cBlack).hatted(H::Bucket, cStone), kPale3); dress(m, Mild, TfWear(T::Shirt, cStone, L::Trousers, cGrey, S::Sneakers, cBlack).on(O::Gilet, cNavy).hatted(H::Flat, cCoal), kSober); dress(m, Cold, TfWear(T::Sweater, cGrey, L::Trousers, cCoal, S::Boots, cBlack).on(O::LongPuffer, cNavy).hatted(H::Beanie, cCoal).gloved(), { cNavy, cBlack, cOlive });
        about(m, kPark | kMarket | kHome, 1.0f, 6.0f, 18.5f);
    }
    {
        auto& m = c.man("twins, one", 22, 0.99f, kFair, D::Curly, kRed, Br::None, -0.2f, 0.2f);
        dress(m, Warm, TfWear(T::Stripes, cWhite, L::Shorts, cInk, S::Sneakers, cWhite).trim(cGreen)); dress(m, Mild, TfWear(T::Sweater, cCream, L::Jeans, cRaw, S::Boots, cBrown).round(N::Scarf, cGreen), kKnits); dress(m, Cold, TfWear(T::Sweater, cCream, L::Jeans, cRaw, S::Boots, cBrown).on(O::Peacoat, cForest).hatted(H::Bobble, cGreen).trim(cWhite), kCoats);
        about(m, kShop | kRail | kPark | kNight, 0.8f, 8.0f, 24.0f);
    }
    {
        auto& m = c.woman("just landed", 39, 0.93f, kTan, D::Curly, kChestnut, 0.4f, true);
        dress(m, Warm, TfWear(T::LongTee, cRust, L::Wide, cStone, S::Sandals, cBrown).hatted(H::Sun, cStone).trim(cRust).with(B::Crossbody, cBrown), kTees); dress(m, Mild, TfWear(T::Sweater, cCamel, L::Leggings, cBlack, S::Sneakers, cWhite).round(N::Shawl, cTeal).with(B::Rucksack, cInk), kKnits); dress(m, Cold, TfWear(T::Sweater, cCamel, L::Leggings, cBlack, S::Boots, cCamel).on(O::Parka, cCream).trim(cCamel).with(B::Rucksack, cInk), { cCream, cOlive, cWine });
        about(m, kRail | kShop | kArt, 1.1f, 6.0f, 24.0f);
    }
    {
        auto& m = c.man("the bass player", 58, 1.02f, kDark, D::Bald, kGrey, Br::Goatee, 0.3f, 0.3f);
        dress(m, Warm, TfWear(T::Shirt, cPlum, L::Trousers, cBlack, S::Oxfords, cBlack).hatted(H::Fedora, cStone).trim(cPlum), { cPlum, cRed, cTeal, cBlack }); dress(m, Mild, TfWear(T::Turtleneck, cWine, L::Trousers, cBlack, S::Oxfords, cBlack).on(O::Blazer, cBlack).ajar().hatted(H::Beret, cBlack), { cBlack, cBrown, cPlum }); dress(m, Cold, TfWear(T::Turtleneck, cWine, L::Trousers, cBlack, S::Boots, cBlack).on(O::Overcoat, cBrown).hatted(H::Beret, cBlack).round(N::LongScarf, cMustard), kSober);
        m.who.specs = TfSpecs::Sun;
        about(m, kNight | kLoft | bit(P::Music), 0.9f, 15.0f, 24.0f);
    }
    {
        auto& m = c.child("in dungarees", 5, true, kTan, D::Curly, kBlack);
        dress(m, Warm, TfWear(T::Tee, cYellow, L::Dungarees, cDenim, S::Sandals, cRed), kSummery); dress(m, Mild, TfWear(T::Stripes, cWhite, L::Dungarees, cRed, S::Sneakers, cYellow).trim(cBlue)); dress(m, Cold, TfWear(T::Sweater, cMint, L::Jeans, cDenim, S::Boots, cRed).on(O::Puffer, cYellow).hatted(H::Bobble, cRed).trim(cWhite), kPuffs);
        about(m, kHome | kPark | kArt, 0.8f, 8.0f, 19.0f);
    }
    {
        auto& m = c.child("with a scarf too long", 8, false, kEast, D::Bob, kBlack);
        dress(m, Warm, TfWear(T::Stripes, cSky, L::Shorts, cOlive, S::Sneakers, cGreen).trim(cWhite).socked()); dress(m, Mild, TfWear(T::Sweater, cTeal, L::Cargo, cStone, S::Sneakers, cOrange).with(B::School, cGreen), kKnits); dress(m, Cold, TfWear(T::Sweater, cTeal, L::Jeans, cRaw, S::Boots, cBrown).on(O::Peacoat, cInk).round(N::LongScarf, cOrange).hatted(H::Beanie, cOrange), { cInk, cRed, cForest });
        m.who.specs = TfSpecs::Round;
        about(m, kHome | kPark | kRail, 0.8f, 7.5f, 19.0f);
    }
}

// ---- at work ------------------------------------------------------------------------------------------------
void workers(TfCastList& c) {
    const uint32_t kitchen = bit(P::Kitchen), tables = bit(P::Tables), counter = bit(P::Counter), cleaning = bit(P::Cleaning), barber = bit(P::Barber);
    {
        auto& m = c.man("the builder", 41, 0.99f, kOlive, D::Short, kEspresso, Br::Stubble, 0.35f, 0.8f);
        const TfWear w = TfWear(T::Hoodie, cGrey, L::Cargo, cBrown, S::WorkBoots, cCamel).on(O::HiVis, cLime).hatted(H::Helmet, cYellow);
        dress(m, Warm, TfWear(T::LongTee, cNavy, L::Jeans, cDenim, S::WorkBoots, cCamel).on(O::HiVis, cLime).hatted(H::Helmet, cYellow), { cLime, cOrange }); dress(m, Mild, w, { cLime, cOrange }); dress(m, Cold, w.hatted(H::Helmet, cWhite).round(N::Scarf, cCoal).gloved(), { cOrange });
        about(m, kWork, 2.2f, 6.0f, 18.5f);
    }
    {
        auto& m = c.woman("the site engineer", 34, 0.94f, kBrown, D::Ponytail, kBlack);
        dress(m, Mild, TfWear(T::Shirt, cSky, L::Jeans, cDenim, S::WorkBoots, cBrown).on(O::HiVis, cOrange).ajar().hatted(H::Helmet, cWhite), { cOrange, cLime });
        about(m, kWork, 1.2f, 6.0f, 18.5f);
    }
    {
        auto& m = c.man("the docker", 53, 1.00f, kDeep, D::Buzz, kGrey, Br::Full, 0.5f, 0.8f);
        dress(m, Warm, TfWear(T::Tank, cGrey, L::Cargo, cNavy, S::WorkBoots, cBrown).gloved(), { cGrey, cWhite, cNavy }); dress(m, Mild, TfWear(T::Sweater, cNavy, L::Cargo, cCoal, S::WorkBoots, cBrown).hatted(H::Beanie, cOrange), { cNavy, cForest, cBrown }); dress(m, Cold, TfWear(T::Sweater, cNavy, L::Cargo, cCoal, S::WorkBoots, cBrown).on(O::Peacoat, cNavy).hatted(H::Beanie, cOrange).gloved(), { cNavy, cBlack });
        about(m, kWork | kMarket, 1.8f, 5.0f, 19.0f);
    }
    {
        auto& m = c.man("the courier", 26, 0.98f, kTan, D::Short, kBlack, Br::Goatee, -0.4f, 0.4f);
        const TfWear w = TfWear(T::LongTee, cBlack, L::Slim, cBlack, S::Sneakers, cLime).on(O::Shell, cTeal).trim(cLime).hatted(H::Cap, cBlack).with(B::CourierBox, cTeal);
        dress(m, Warm, TfWear(T::Tee, cTeal, L::Shorts, cBlack, S::Sneakers, cLime).hatted(H::Cap, cBlack).trim(cLime).with(B::CourierBox, cTeal)); dress(m, Mild, w); dress(m, Cold, w.hatted(H::Beanie, cLime).gloved());
        about(m, kStreet | kDown | kLoft, 1.1f, 9.0f, 23.5f);
    }
    {
        auto& m = c.woman("the nurse", 32, 0.92f, kDeep, D::Cornrows, kBlack, 0.2f);
        const TfWear w = TfWear(T::Scrubs, cTeal, L::Joggers, cTeal, S::Sneakers, cWhite).round(N::Stethoscope, cBlack);
        dress(m, Warm, w, { cTeal, Vec3(.05f, .16f, .36f), cPlum, cRose }); dress(m, Cold, w.on(O::Cardigan, cInk).round(N::Lanyard, cBlue).ajar(), { cInk, cWhite, cGrey });
        about(m, kRail | kHome | kShop, 0.9f, 5.5f, 23.0f);
    }
    {
        auto& m = c.man("the doctor", 49, 0.99f, kTan, D::SidePart, kGrey, Br::None, 0.1f, 0.1f);
        dress(m, Mild, TfWear(T::Shirt, cSky, L::Trousers, cCoal, S::Oxfords, cBrown).on(O::LabCoat, cWhite).round(N::Stethoscope, cBlack).ajar().tuck());
        m.who.specs = TfSpecs::Square;
        about(m, kShop | kDown, 0.35f, 7.0f, 20.0f);
    }
    {
        auto& m = c.man("the cook", 44, 0.97f, kEast, D::Buzz, kBlack, Br::Moustache, 0.8f, 0.3f);
        dress(m, Mild, TfWear(T::Tee, cWhite, L::Trousers, cCoal, S::Oxfords, cBlack).on(O::ChefWhites, cWhite).hatted(H::Toque, cWhite).trim(cCoal), { cWhite, cBlack });
        about(m, kitchen, 1.6f);
    }
    {
        auto& m = c.woman("the pastry cook", 29, 0.91f, kPale, D::Bun, kRed, 0.4f);
        dress(m, Mild, TfWear(T::Tee, cBlack, L::Trousers, cGrey, S::Sneakers, cBlack).on(O::ChefWhites, cWhite).hatted(H::Scrub, cRed).round(N::Kerchief, cRed).aproned(cStone), { cWhite, cSky, cPink });
        about(m, kitchen | counter, 1.0f);
    }
    {
        auto& m = c.woman("the waitress", 25, 0.93f, kFair, D::Ponytail, kChestnut, 0.0f, true);
        dress(m, Mild, TfWear(T::Shirt, cWhite, L::Trousers, cBlack, S::Flats, cBlack).tuck().aproned(cBlack), { cWhite, cBlack, cWine });
        about(m, tables | counter, 1.4f);
    }
    {
        auto& m = c.man("the waiter", 38, 0.99f, kOlive, D::SidePart, kBlack, Br::None, -0.1f, 0.2f);
        dress(m, Mild, TfWear(T::Shirt, cWhite, L::Trousers, cBlack, S::Oxfords, cBlack).tuck().round(N::BowTie, cBlack).aproned(cWhite), { cWhite, cSky });
        about(m, tables, 1.2f);
    }
    {
        auto& m = c.man("the barista", 27, 0.98f, kBrown, D::Curly, kEspresso, Br::Full, -0.2f, 0.3f);
        dress(m, Mild, TfWear(T::Shirt, cInk, L::Slim, cBlack, S::HighTops, cBlack).aproned(cBrown), { cInk, cForest, cRust, cGrey });
        about(m, counter | tables, 1.6f);
    }
    {
        auto& m = c.woman("at the till", 46, 0.90f, kTan, D::Wavy, kEspresso, 0.6f, true);
        dress(m, Mild, TfWear(T::Polo, cRed, L::Trousers, cBlack, S::Sneakers, cBlack).trim(cWhite).round(N::Lanyard, cBlue), { cRed, cGreen, cBlue, cOrange });
        about(m, counter, 1.6f);
    }
    {
        auto& m = c.man("behind the counter", 59, 0.96f, kFair, D::Bald, kGrey, Br::Moustache, 1.0f, 0.3f);
        dress(m, Mild, TfWear(T::Shirt, cStone, L::Trousers, cBrown, S::Oxfords, cBrown).tuck().aproned(cWhite), kShirts);
        about(m, counter | kMarket, 1.2f, 5.0f, 23.0f);
    }
    {
        auto& m = c.man("the doorman", 56, 1.01f, kDeep, D::Short, kGrey, Br::None, 0.4f, 0.4f);
        dress(m, Mild, TfWear(T::Shirt, cWhite, L::Trousers, cBlack, S::Oxfords, cBlack).on(O::Doorman, cWine).hatted(H::Peaked, cWine).trim(cBlack).gloved(), { cWine, cForest, cNavy, cGrey });
        about(m, kHome | kDown, 0.45f, 6.0f, 24.0f);
    }
    {
        auto& m = c.man("the guard", 43, 1.02f, kFair, D::Buzz, kLightBrown, Br::None, 0.5f, 0.7f);
        dress(m, Mild, TfWear(T::Tee, cBlack, L::Cargo, cBlack, S::Boots, cBlack).on(O::Guard, cInk).hatted(H::Peaked, cInk).trim(cBlack).tuck(), { cInk, cGrey, cBlack });
        about(m, kDown | kArt | kRail, 0.55f);
    }
    {
        auto& m = c.woman("the other guard", 37, 0.95f, kDeep, D::Bun, kBlack, 0.3f);
        dress(m, Mild, TfWear(T::Tee, cBlack, L::Cargo, cBlack, S::Boots, cBlack).on(O::Guard, cGrey).trim(cYellow).tuck(), { cGrey, cInk });
        about(m, kShop | kArt | kRail, 0.5f);
    }
    {
        auto& m = c.man("with a broom", 61, 0.94f, kTan, D::Short, kSilver, Br::Moustache, 0.1f, 0.2f);
        dress(m, Mild, TfWear(T::Polo, cForest, L::Cargo, cForest, S::WorkBoots, cBlack).hatted(H::Cap, cForest).trim(cOrange), { cForest, cNavy, cGrey }); dress(m, Cold, TfWear(T::Hoodie, cGrey, L::Cargo, cForest, S::WorkBoots, cBlack).on(O::HiVis, cOrange).hatted(H::Beanie, cForest).gloved(), { cOrange, cLime });
        about(m, cleaning, 1.6f);
    }
    {
        auto& m = c.woman("with a mop", 55, 0.88f, kBrown, D::Bun, kGrey, 0.6f);
        dress(m, Mild, TfWear(T::Scrubs, cInk, L::Trousers, cInk, S::Sneakers, cWhite).hatted(H::Wrap, cPink).trim(cPink), { cInk, cPlum, cForest });
        about(m, cleaning, 1.2f);
    }
    {
        auto& m = c.man("the barber", 47, 0.98f, kFair, D::Quiff, kBlack, Br::Goatee, 0.3f, 0.3f);
        dress(m, Mild, TfWear(T::Shirt, cBlack, L::Trousers, cGrey, S::Oxfords, cBlack).tuck().round(N::BowTie, cRed).aproned(cStone), { cBlack, cWhite, cWine });
        about(m, barber, 1.0f);
    }
    {
        auto& m = c.man("the lifter", 30, 1.00f, kBrown, D::Buzz, kBlack, Br::Short, 0.1f, 1.0f);
        dress(m, Warm, TfWear(T::Tank, cBlack, L::Shorts, cGrey, S::Sneakers, cWhite).socked().trim(cRed), { cBlack, cRed, cWhite, cLime }); dress(m, Mild, TfWear(T::Hoodie, cBlack, L::Joggers, cBlack, S::Sneakers, cWhite).trim(cWhite).with(B::Tote, cBlack), kHoods);
        about(m, kGym, 1.6f, 5.5f, 23.0f);
    }
}
// Who is sent for: by name only, never met by chance (no place, no share). Police, medics, firemen: what
// hangs on them - badge, belt, vest, helmet - is CityPoliceDraw's. Whoever rides has the helmet of the
// machine: WagonRiders. They stay the last of the list, so that nobody else's lot changes.
constexpr float kNeverMet = 0.0f;                          // lookFor() passes over them, also where nobody else is due
void services(TfCastList& c) {
    const Vec3 blue(.018f, .025f, .055f), night(.014f, .018f, .036f), turnout(.34f, .24f, .12f), maroon(.20f, .030f, .045f), green(.030f, .130f, .105f);
    auto put = [](Townsfolk::Member& m, const TfWear& w) { dress(m, Mild, w); about(m, 0, kNeverMet); };
    const TfWear shirt = TfWear(T::Shirt, blue, L::Trousers, night, S::WorkBoots, cBlack).hatted(H::Peaked, blue).trim(cBlack);
    put(c.man("an officer", 34, 1.02f, kFair, D::Short, kChestnut, Br::None, 0.15f, 0.6f), shirt);
    put(c.man("a heavy officer", 49, 1.00f, kPale, D::Buzz, kGrey, Br::Moustache, 0.55f, 0.5f), shirt);
    put(c.man("an officer from the Heights", 29, 1.00f, kBrown, D::Buzz, kBlack, Br::None, 0.0f, 0.6f), shirt);
    put(c.man("an officer of few words", 41, 1.03f, kDark, D::Buzz, kBlack, Br::Goatee, 0.25f, 0.7f), shirt);
    put(c.woman("an officer with a bun", 31, 0.96f, kOlive, D::Bun, kEspresso, 0.05f), shirt);
    put(c.woman("a tall officer", 38, 0.99f, kDeep, D::Bun, kBlack, 0.2f), shirt);
    put(c.woman("an officer on her first day", 25, 0.95f, kEast, D::Bun, kBlack, -0.05f), shirt);
    put(c.man("a sergeant", 52, 1.01f, kFair, D::Short, kSilver, Br::Moustache, 0.4f, 0.5f), shirt.hatted(H::Peaked, cWhite));
    put(c.woman("a sergeant of long standing", 47, 0.97f, kTan, D::Bun, kGrey, 0.25f), shirt.hatted(H::Peaked, cWhite));
    const TfWear saddle = TfWear(T::Shirt, blue, L::Slim, night, S::TallBoots, cBlack).trim(cBlack);
    put(c.man("a mounted officer", 36, 1.00f, kTan, D::Buzz, kEspresso, Br::None, 0.0f, 0.5f), saddle);
    put(c.woman("a mounted officer too", 33, 0.97f, kFair, D::Bun, kLightBrown), saddle);
    const TfWear warden = TfWear(T::Shirt, cStone, L::Trousers, cCoal, S::WorkBoots, cBlack).hatted(H::Peaked, maroon).trim(cWhite);
    put(c.man("a warden", 55, 0.98f, kDeep, D::Short, kGrey, Br::None, 0.3f, 0.3f), warden);
    put(c.woman("a warden with a book of tickets", 44, 0.94f, kPale, D::Bun, kRed, 0.2f), warden);
    put(c.man("of the tow crew", 38, 1.01f, kOlive, D::Short, kBlack, Br::Full, 0.45f, 0.6f), TfWear(T::Hoodie, cCoal, L::Cargo, cOlive, S::WorkBoots, cBrown).hatted(H::Beanie, cCoal));
    const TfWear medic = TfWear(T::Polo, green, L::Trousers, green * .7f, S::WorkBoots, cBlack).trim(cWhite);
    put(c.man("a medic", 32, 1.00f, kEast, D::Short, kBlack, Br::None, 0.0f, 0.4f), medic);
    put(c.woman("a medic on nights", 36, 0.95f, kBrown, D::Bun, kBlack, 0.1f), medic);
    const TfWear fire = TfWear(T::Shirt, turnout, L::Trousers, turnout, S::RainBoots, cBlack);
    put(c.man("a firefighter", 33, 1.03f, kFair, D::Short, kLightBrown, Br::Moustache, 0.1f, 0.8f), fire);
    put(c.man("a firefighter of the second truck", 44, 1.02f, kDeep, D::Buzz, kBlack, Br::None, 0.3f, 0.8f), fire);
    put(c.woman("a firefighter with a braid", 30, 0.99f, kTan, D::Bun, kEspresso, 0.0f), fire);
    // ---- on wheels, and behind them; under a jacket something of its colour, for they sit bent and it shows at the seams ----
    put(c.man("on a motorcycle", 37, 1.00f, kFair, D::Buzz, kChestnut, Br::Short, 0.1f, 0.4f), TfWear(T::Tee, cBlack, L::Jeans, cRaw, S::Boots, cBlack).on(O::Biker, cBlack).gloved());
    put(c.woman("on her motorcycle", 34, 0.97f, kOlive, D::Bun, kBlack), TfWear(T::Tee, cWine, L::Slim, cBlack, S::Boots, cBlack).on(O::Biker, cWine));
    put(c.man("with dinner on a scooter", 27, 0.98f, kTan, D::Short, kBlack, Br::None, -0.1f, 0.2f), TfWear(T::Tee, cRed, L::Jeans, cDenim, S::Sneakers, cWhite).on(O::Bomber, cRed));
    put(c.woman("with dinner on her scooter", 24, 0.95f, kEast, D::Bun, kBlack), TfWear(T::Tee, cTeal, L::Slim, cBlack, S::Sneakers, cWhite).on(O::Shell, cTeal));
    put(c.man("a courier in the saddle", 26, 0.99f, kBrown, D::Buzz, kBlack, Br::Short, -0.3f, 0.3f), TfWear(T::LongTee, cYellow, L::Joggers, cBlack, S::Sneakers, cBlack));
    put(c.woman("in the saddle all day", 29, 0.97f, kFair, D::Bun, kRed, -0.3f), TfWear(T::LongTee, cSky, L::Leggings, cBlack, S::Sneakers, cGrey));
    put(c.man("pulling a pedicab", 31, 1.00f, kDeep, D::Buzz, kBlack, Br::Goatee, -0.2f, 0.5f), TfWear(T::Tee, cCream, L::Shorts, cKhaki, S::Sneakers, cGrey));
    put(c.man("the coachman", 58, 0.99f, kPale, D::Short, kSilver, Br::Full, 0.3f, 0.3f), TfWear(T::Turtleneck, cNavy, L::Trousers, cBlack, S::Boots, cBlack).on(O::Overcoat, cNavy).trim(cNavy).gloved());
    put(c.man("a dustman", 45, 1.00f, kDeep, D::Buzz, kBlack, Br::Moustache, 0.4f, 0.6f), TfWear(T::Hoodie, cGrey, L::Cargo, cNavy, S::WorkBoots, cBrown).on(O::HiVis, cOrange).gloved());
    put(c.man("another dustman", 33, 1.01f, kFair, D::Short, kLightBrown, Br::Short, 0.0f, 0.6f), TfWear(T::Hoodie, cForest, L::Cargo, cNavy, S::WorkBoots, cBrown).on(O::HiVis, cOrange).hatted(H::Beanie, cForest).gloved());
    put(c.man("at the hatch", 42, 0.98f, kTan, D::Short, kEspresso, Br::Moustache, 0.5f, 0.3f), TfWear(T::Tee, cWhite, L::Trousers, cBlack, S::Sneakers, cBlack).hatted(H::Cap, cRed).aproned(cRed));
    // ---- of the buses: the blue of the line, day and night ----
    const TfWear line = TfWear(T::Shirt, cSky, L::Trousers, cNavy, S::Oxfords, cBlack).tuck().round(N::Tie, cNavy).trim(cNavy);
    put(c.man("at the wheel of a bus", 51, 0.99f, kDeep, D::Short, kGrey, Br::Moustache, 0.4f, 0.3f), line);
    put(c.woman("at the wheel of her bus", 43, 0.96f, kTan, D::Bun, kEspresso, 0.3f), line);
}
} // namespace

std::vector<Townsfolk::Member> Townsfolk::cast() {
    TfCastList c;
    c.all.reserve(128);
    suits(c); artists(c); neighbours(c); passers(c); world(c); children(c); strangers(c); workers(c);
    services(c);
    // Past sixty every other one needs glasses.
    for (size_t i = 0; i < c.all.size(); ++i) {
        Member& m = c.all[i];
        if (m.who.fig.age > 60.0f && m.who.specs == TfSpecs::None && i % 2) m.who.specs = TfSpecs::Square;
    }
    return std::move(c.all);
}

} // namespace pm
