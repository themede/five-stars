// NyShoreLights.cpp - some thousands of bulbs, running. A bulb belongs to one of four
// phases; three phases burn and one is dark, and the dark one steps on: by night quickly
// along the rides and the boards, by day not at all. Neighbours share a mesh.
#include "NyShoreMove.h"
#include <map>

namespace pm {
namespace nyshore {
void lightMoves(Moves& m) {
    struct Field {
        Vec3 at;
        int count = 0;
        int model[4] = { -1, -1, -1, -1 };
        NyPart part[4];
    };
    static constexpr float kField = 92.0f;
    std::map<std::pair<int, int>, Field> fields;
    for (const Bulb& b : bulbs()) {
        Field& f = fields[{ (int)std::floor(b.at.x / kField), (int)std::floor((b.at.z + 640) / kField) }];
        f.at += b.at;
        ++f.count;
        // Eight faces: at the size of a bulb nobody sees that it is not round.
        SimpleMeshData& g = f.part[b.phase].glow;
        const float r = .062f;
        const Vec3 x(r, 0, 0), y(0, r, 0), z(0, 0, r), c = bulbOf(b.tint);
        for (float i : { -1.0f, 1.0f })
            for (float j : { -1.0f, 1.0f })
                for (float k : { -1.0f, 1.0f }) tri(g, x * i + y * j + z * k, b.at + x * i, b.at + y * j, b.at + z * k, c);
    }
    int turn = 0;
    for (auto& [key, f] : fields) {
        const Vec3 at = f.at * (1.0f / (float)f.count);
        std::vector<int> id;
        for (NyPart& p : f.part) {
            const bool any = !p.glow.idx.empty();
            id.push_back(any ? m.add(std::move(p), 380) : -1);
            if (any) m.models.back().part.lit = false;
        }
        const int own = turn++;
        m.piece(at, 470, [id, own](const Now& n) {
            // Chase, then a wink all together, then chase the other way.
            const float s = n.beat(24.0 + own);
            const int step = (int)((int64_t)(n.t * 7.0) & 3), dark = !n.night()        ? -1
                                                                     : s < 10          ? step
                                                                     : s < 12.0f + own ? (((int64_t)(n.t * 2.5) & 1) ? 4 : -1)
                                                                                       : 3 - step;
            for (int i = 0; i < 4; ++i)
                if (i != dark && !(dark == 4 && i % 2)) n.put(id[(size_t)i], Mat4::identity());
        });
    }
}
}    // namespace nyshore
}    // namespace pm
