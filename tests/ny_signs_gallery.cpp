// ny_signs_gallery.cpp - the pieces of the signs by themselves: tube pictures, trades, goods, murals.
#include "ny_signs_view.cpp"
#include "../src/world/NySignsHang.h"
using namespace pm::nysign;
int main() {
    { NyPart p; const Wall w(Vec3(0, 0, 0), Vec3(0, 0, -1)); box(p.of(NySkin::Metal), w, 0, 0, -.2f, 12, 7, .1f, Vec3(.05f, .05f, .06f));
      for (int i = 0; i < (int)Tube::Count; ++i) tubePicture(p.glow, w, (Tube)i, -7.8f + 1.95f * (float)(i % 9), 3.7f - 1.9f * (float)(i / 9), 0,
          1.5f, .035f);
      Letters l; l.high = .5f; l.look = Look::Script; neonText(p.glow, w, "OPEN 24 HOURS", -4, -4.1f, 0, l, .03f, tube::red); l.look = Look::Deco;
      neonText(p.glow, w, "GRAND HOTEL", 4, -4.1f, 0, l, .03f, tube::teal);
      Shot s(Vec3(0, 0, -11), Vec3(0, 0, 0), 48, true); s.part(p); s.save("build_ny/neon/tubes.bmp"); }
    std::printf("%zu trades, %d names\n", trades().size(), nameCount());
    int bad = 0; for (const Trade& t : trades()) for (const ShopName& n : namesOf(t)) if (!signtype::knows(n.name.c_str())) { ++bad;
        std::printf("cannot letter: %s (%s)\n", n.name.c_str(), t.key); }
    std::printf("%d names with a letter nobody drew\n", bad);
    for (int page = 0; page < 12; ++page) {                         // every trade once, six to a picture
        NyPart p; Inks k{ &p, &p, &p }; size_t before = 0;
        for (int i = 0; i < 6; ++i) {
            const int id = page * 6 + i; if (id >= (int)trades().size()) break; const Trade& t = trades()[(size_t)id];
            const std::vector<ShopName> names = namesOf(t); Dice g(77u + (uint32_t)id);
            const Wall w(Vec3(7.2f - 4.8f * (float)(i % 3), i < 3 ? 4.6f : 0, 0), Vec3(0, 0, -1)); const float half = 2.1f;
            box(p.of(NySkin::Brick), w, 0, 2.1f, -.1f, 2.4f, 2.1f, .1f, Vec3(.30f, .16f, .11f));
            sheet(p.glass, w, 0, 1.45f, .052f, half, 1.02f, Vec3(.1f, .1f, .1f));
            box(p.of(NySkin::Pavement), w, 0, -.05f, .5f, 2.4f, .05f, .9f, Vec3(.3f, .3f, .3f));
            for (int j = 0; j <= 3; ++j) box(p.of(NySkin::Metal), w, -half + half * 2 * (float)j / 3, 1.45f, .065f, .036f, 1.04f, .044f, hue::iron);
            for (float e : { -1.0f, 1.0f }) nymesh::facing(p.of(NySkin::Plaster), normalize(Vec3(0, .9f * e, -.35f * e)), w.at(-half, 2.70f, .02f),
                w.at(half, 2.70f, .02f), w.at(half, 2.32f, 1.04f), w.at(-half, 2.32f, 1.04f), t.board * .8f + Vec3(.03f, .03f, .03f));
            const Span s{ w, half, std::max(2, (int)(half * 1.8f)), false, 2.74f, 3.58f, .17f };
            Shop shop{ id, names[(size_t)(page + i) % names.size()].name, 1000u + 77u * (uint32_t)id }; before = p.tris();
            for (unsigned part : { 1u, 2u }) { const size_t was = p.tris(); shopFront(k, s, shop, part);
                if (i == 1) std::printf("%zu ", p.tris() - was); }
            if (i == 0) std::printf("%s front: %zu triangles, ", t.key, p.tris() - before); windowGlass(k, w, t, 3, false, g); before = p.tris();
            sidewalkGoods(k, w, t.goods, t, 1.7f, g); if (t.goods == Goods::Board) sandwichBoard(k, w.to(1.3f, 0, 1.0f), t, shop.name, g);
            if (t.goods == Goods::Pole) barberPole(k, w, 1.9f, 2.0f);
            if (i == 0) std::printf("goods %zu\n", p.tris() - before);
        }
        char f[64]; Shot s(Vec3(2.4f, 3.6f, -10.6f), Vec3(2.4f, 4.15f, 0), 50, page & 1); s.part(p);
        std::snprintf(f, sizeof f, "build_ny/neon/trade%d.bmp", page); s.save(f);
    }
    auto shoot = [&](NyPart& p, const char* name, const Vec3& eye, const Vec3& at, float fov, bool night) { char f[64]; Shot s(eye, at, fov, night);
        s.part(p); std::snprintf(f, sizeof f, "build_ny/neon/%s.bmp", name); s.save(f); };
    for (int page = 0; page < 2; ++page) {                          // murals, eight to a picture, some of them tall
        NyPart p; Inks k{ &p, &p, &p };
        for (int i = 0; i < 8 && page * 8 + i < kMurals + 2; ++i) { Dice g(5u + (uint32_t)(page * 8 + i));
            const Wall w(Vec3(18.0f - 12.0f * (float)(i % 4), i < 4 ? 13.0f : 4.0f, 0), Vec3(0, 0, -1)); const size_t was = p.tris();
            mural(k, w, page * 8 + i, i % 3 == 2 ? 3.4f : 5.4f, 4.0f, g); std::printf("mural %d: %zu  ", page * 8 + i, p.tris() - was); }
        shoot(p, page ? "mural1" : "mural0", Vec3(0, 8.5f, -26), Vec3(0, 8.5f, 0), 40, false);
    }
    {   NyPart p; Inks k{ &p, &p, &p };
        for (int i = 0; i < ghostCount(); ++i) { Dice g(9u + (uint32_t)i); const Vec3 brick(.30f, .15f, .11f);
            const Wall w(Vec3(15.0f - 10.0f * (float)(i % 4), 14.0f - 6.0f * (float)(i / 4), 0), Vec3(0, 0, -1));
            sheet(p.of(NySkin::Brick), w, 0, 0, 0, 4.9f, 2.9f, brick); ghostAdvert(k, w, i, 4.4f, 2.4f, brick, g); }
        shoot(p, "ghosts", Vec3(0, 8, -26), Vec3(0, 8, 0), 40, false); }
    for (int n = 0; n < 2; ++n) {                                   // blades, clock, marquee, banner, bills, notices, roof letters
        NyPart p; std::vector<CityLamp> lamps; Inks k{ &p, &p, &p, nullptr, &lamps }; Dice g(31u + (uint32_t)n);
        sheet(p.of(NySkin::Brick), Wall(Vec3(0, 6, 0), Vec3(0, 0, -1)), 0, 0, -.02f, 13, 6, Vec3(.28f, .16f, .12f));
        for (int i = 0; i < (int)Blade::Count * 2; ++i) { const Trade& t = trades()[(size_t)(i * 7 % (int)trades().size())];
            const std::string nm = namesOf(t)[(size_t)i % namesOf(t).size()].name; const BladeSize z = bladeSize((Blade)(i % 6), nm, 5.2f);
            bladeSign(k, Wall(Vec3(11.5f - 1.75f * (float)i, i & 1 ? 5.5f : 5.2f, 0), Vec3(0, 0, -1)), (Blade)(i % 6), t, nm, z, g); }
        marquee(k, Wall(Vec3(-3.5f, 0, 0), Vec3(0, 0, -1)), playing(g), 2.7f, 2.4f, 3.25f, 4.45f);
        clockCase(k, Wall(Vec3(1.0f, 3.2f, 0), Vec3(0, 0, -1)), "OSTRADA");
        postBanner(k, Wall(Vec3(3.2f, 2.6f, -.5f), Vec3(0, 0, -1)), hoodAt(-60, 40));
        postBanner(k, Wall(Vec3(4.4f, 2.6f, -.5f), Vec3(0, 0, -1)), hoodAt(400, -500));
        posterRow(k, Wall(Vec3(8.5f, 0, 0), Vec3(0, 0, -1)), 3.2f, .8f, 1.9f, g); toLet(k, Wall(Vec3(6.5f, 3.0f, .0f), Vec3(0, 0, -1)), g);
        toLet(k, Wall(Vec3(8.5f, 3.0f, .0f), Vec3(0, 0, -1)), g);
        roofLetters(k, Wall(Vec3(0, 12, 0), Vec3(0, 0, -1)), roofName(g, n > 0), 9, 2.2f, 1.2f, n ? Look::Slab : Look::Deco,
            n ? tube::orange : tube::red);
        shoot(p, n ? "hang1" : "hang0", Vec3(-9, 5, -17), Vec3(.5f, 7, 0), 52, n > 0); }
}
