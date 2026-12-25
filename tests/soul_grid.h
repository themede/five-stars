// soul_grid.h - a town for the souls that takes no time to build: twelve by twelve blocks with
// about as many doors of each kind as the district has.
#pragma once
#include "../src/game/FolkBody.h"
#include "../src/game/SoulGround.h"
namespace pm {
inline SoulGround soulGrid(int blocks = 12) {
    using folk::mix;
    using folk::unit;
    SoulGround g;
    auto put = [&](MindPlace k, float x, float z, int shop = -1, float from = 0.0f, float to = 0.0f) { SoulSpot s; s.kind = k; s.at = Vec3(x, 0, z); s.shop = shop; s.from = from; s.to = to; g.add(s); };
    for (int i = 0; i < blocks; ++i) for (int k = 0; k < blocks; ++k) {
        const uint32_t n = mix((uint32_t)i, (uint32_t)k + 91u);
        const float x = 180.0f * (float)i, z = 90.0f * (float)k;
        for (int h = 0; h < 34; ++h) {
            const float u = (float)(h % 17) * 9.0f, side = h < 17 ? 0.0f : 60.0f;
            const uint32_t m = mix(n, 100u + (uint32_t)h);
            const float r = unit(m, 1);
            if (r < 0.62f) put(MindPlace::House, x + u, z + side);
            else if (r < 0.76f) put(MindPlace::Office, x + u, z + side);
            else if (r < 0.80f) put(MindPlace::Works, x + u, z + side);
            else if (r < 0.91f) { const int s = (int)(unit(m, 2) * 19.99f); const float a = 7.0f + 3.0f * unit(m, 3); if (s != (int)ShopKind::Bar) put(MindPlace::Shop, x + u, z + side, s, a, a + 10.0f + 3.0f * unit(m, 4)); }
            else if (r < 0.97f) { const float a = 6.5f + 4.0f * unit(m, 3); put(MindPlace::Eatery, x + u, z + side, 1, a, std::min(23.5f, a + 13.0f)); }
            else put(MindPlace::Bar, x + u, z + side, (int)ShopKind::Bar, 16.0f, 2.0f);
        }
        if (n % 9u == 0) put(MindPlace::School, x + 80, z + 30, -1, 7.5f, 21.0f);
        if (n % 7u == 1) put(MindPlace::Hall, x + 90, z + 30, -1, 8.5f, 21.0f);
        if (n % 11u == 2) put(MindPlace::Church, x + 70, z + 30, -1, 7.0f, 20.0f);
        for (int b = 0; b < 3; ++b) put(MindPlace::Bench, x + 20.0f + 30.0f * (float)b, z - 6.0f);
        put(MindPlace::Stall, x - 5.0f, z - 5.0f, (int)(n % 2u), 6.0f, 20.0f);
        put(MindPlace::Nook, x + 44.0f, z - 3.0f); put(MindPlace::Window, x + 66.0f, z - 3.0f);
        if (n % 3u == 0) put(MindPlace::Sight, x + 100.0f, z - 6.0f);
        if (n % 12u == 5) put(MindPlace::Stairs, x - 6.0f, z + 40.0f);
    }
    g.index();
    return g;
}
}
