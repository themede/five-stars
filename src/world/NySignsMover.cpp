// NySignsMover.cpp - what the walls have that turns, runs, blinks, or is only worth
// drawing from across a pavement. The picture is a function of the time and the eye.
#include "NySignsSpace.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nysign {
namespace {
const Wall kHome(Vec3(0, 0, 0), Vec3(0, 0, 1));
constexpr float kReach[] = { 36, 42, 38, 60, 60, 60, 150, 130 };    // by Props::Kind
uint32_t mixed(uint32_t v) { v ^= v >> 16; v *= 0x7feb352du; v ^= v >> 15; v *= 0x846ca68bu; return v ^ (v >> 16); }
} // namespace

// ---- the meshes, made when somebody first asks for them ----------------------
namespace {
template <class F> int made(Props& p, Props::Kind kind, int a, int b, F&& make) {
    const uint32_t key = (uint32_t)kind << 24 | (uint32_t)a << 8 | (uint32_t)b;
    const auto at = p.index.find(key);
    if (at != p.index.end()) return at->second;
    const int id = (int)p.models.size();
    p.models.emplace_back(); p.kinds.push_back(kind); p.index[key] = id;
    NyPart& part = p.models.back().part;
    part.range = kReach[kind];
    Inks k{ &part, &part, &part, &p.solids[id], nullptr };
    make(k);
    return id;
}
} // namespace

int Props::window(int trade, int panes, bool screen) {
    return made(*this, Window, trade, panes * 2 + screen,
        [&](const Inks& k) { Dice g(911u + (uint32_t)(trade * 13 + panes * 7)); windowGlass(k, kHome, trades()[(size_t)trade], panes, screen, g); });
}
int Props::stand(int trade, int variant) {
    const Trade& t = trades()[(size_t)trade];
    const int own = t.goods == Goods::Barrels ? trade + 64 : (int)t.goods;      // barrels hold what their shop sells
    return made(*this, Stand, own, variant,
        [&](const Inks& k) { Dice g(77u + (uint32_t)(own * 17 + variant * 5)); sidewalkGoods(k, kHome, t.goods, t, 1.25f, g); });
}
int Props::sandwich(int trade, int variant) {
    const Trade& t = trades()[(size_t)trade];
    return made(*this, Sandwich, trade, variant, [&](const Inks& k) { Dice g(5u + (uint32_t)(trade * 29)); sandwichBoard(k, kHome, t, t.what, g); });
}
int Props::only(Kind kind, int phase) {
    return made(*this, kind, 0, phase, [&](const Inks& k) {
        SimpleMeshData& paint = skin(k.fine, NySkin::Plaster);
        switch (kind) {
        case Stripes: {                                             // red, white and blue, winding up round a drum
            constexpr int kSides = 12, kRows = 9;
            static const Vec3 col[4] = { hue::white, hue::red, hue::white, hue::blue };
            for (int y = 0; y < kRows; ++y) for (int i = 0; i < kSides; ++i) {
                const float a = TWO_PI * (float)i / kSides, b = TWO_PI * (float)(i + 1) / kSides, y0 = .72f * (float)y / kRows,
                    y1 = .72f * (float)(y + 1) / kRows;
                const Vec3 p(std::sin(a) * .068f, 0, std::cos(a) * .068f), q(std::sin(b) * .068f, 0, std::cos(b) * .068f);
                nymesh::facing(paint, normalize(p + q), p + kUpward * y0, q + kUpward * y0, q + kUpward * y1, p + kUpward * y1,
                    col[((i + y) / 3) % 4]);
            }
            break; }
        case HourHand: cut(paint, kHome, { { -.022f, -.06f }, { .022f, -.06f }, { .030f, .16f }, { 0, .25f }, { -.030f, .16f } }, 0, 0, 0, 1,
            hue::black); break;
        case MinuteHand: cut(paint, kHome, { { -.014f, -.08f }, { .014f, -.08f }, { .010f, .37f }, { -.010f, .37f } }, 0, 0, 0, 1, hue::black);
            round(paint, kHome, 0, 0, .004f, .028f, .028f, hue::brass, 8); break;
        case Bulbs: chain(k.fine->glow, kHome, 0, 0, .062f, 2.55f, .52f, .125f, .030f, tube::white, phase, 3); break;
        default: blinkerTubes(k, kHome, phase); break;
        }
    });
}

void Props::put(int model, const Wall& w, float x, float y, float z, float wide, float tall, int seed) {
    placed.push_back({ model, w.at(x, y, z), std::atan2(w.n.x, w.n.z), wide, tall, seed });
}

// ---- moving them ------------------------------------------------------------
namespace {
struct SignMover : NyMover {
    std::vector<Props::Kind> kinds;
    std::vector<Props::Placed> placed;
    std::vector<int> blink;                                         // the model of each tube picture
    static constexpr float kCell = 60;
    std::vector<std::vector<int>> cells;
    int wide = 0, deep = 0;
    float x0 = 0, z0 = 0;

    explicit SignMover(Props&& p) : kinds(std::move(p.kinds)), placed(std::move(p.placed)) {
        blink.assign((size_t)kBlinks, -1);
        for (const auto& e : p.index) if (e.first >> 24 == (uint32_t)Props::Blink) blink[e.first & 0xFF] = e.second;
        models = std::move(p.models);
        float x1 = -1e9f, z1 = -1e9f;
        x0 = z0 = 1e9f;
        for (const Props::Placed& a : placed) { x0 = std::min(x0, a.pos.x); z0 = std::min(z0, a.pos.z); x1 = std::max(x1, a.pos.x);
            z1 = std::max(z1, a.pos.z); }
        if (placed.empty()) return;
        wide = (int)((x1 - x0) / kCell) + 1; deep = (int)((z1 - z0) / kCell) + 1;
        cells.resize((size_t)(wide * deep));
        for (size_t i = 0; i < placed.size(); ++i) cells[(size_t)((int)((placed[i].pos.z - z0) / kCell) * wide
            + (int)((placed[i].pos.x - x0) / kCell))].push_back((int)i);
    }

    // Which picture a blinking board shows; -1 for a moment of darkness.
    int picture(int seed, double t) const {
        const double own = t + (double)(seed % 97) * .173;
        switch (seed % 4) {
        case 0: return (int)std::floor(own / .9) & 1;
        case 1: { const int i = (int)std::floor(own / .28) % 4; return i < 3 ? 2 + i : -1; }
        case 2: {                                                   // a tube on its way out: steady, then a fit of it
            const int spell = (int)std::floor(own / 2.5);
            if (mixed((uint32_t)(spell * 7 + seed)) % 3) return 5;
            return mixed((uint32_t)((int)std::floor(own * 14) * 31 + seed)) % 5 < 2 ? 10 : 5; }
        default: return seed % 8 == 3 ? 6 + ((int)std::floor(own / 1.4) & 1) : 8 + ((int)std::floor(own / .5) & 1);
        }
    }

    void update(double t, float hour, const Vec3& eye) override {
        for (NyModel& m : models) m.at.clear();
        if (cells.empty()) return;
        constexpr float kFar = 150;
        const int cx0 = std::max(0, (int)std::floor((eye.x - kFar - x0) / kCell)),
            cx1 = std::min(wide - 1, (int)std::floor((eye.x + kFar - x0) / kCell)), cz0 = std::max(0, (int)std::floor((eye.z - kFar - z0) / kCell)),
            cz1 = std::min(deep - 1, (int)std::floor((eye.z + kFar - z0) / kCell));
        for (int z = cz0; z <= cz1; ++z) for (int x = cx0; x <= cx1; ++x) for (int i : cells[(size_t)(z * wide + x)]) {
            const Props::Placed& p = placed[(size_t)i];
            const Props::Kind kind = kinds[(size_t)p.model];
            const float dx = p.pos.x - eye.x, dz = p.pos.z - eye.z, reach = kReach[kind];
            if (dx * dx + dz * dz > reach * reach) continue;
            int model = p.model;
            float yaw = p.yaw, roll = 0;
            // seen from behind its own wall
            if ((kind == Props::Window || kind == Props::Stand) && std::sin(yaw) * dx + std::cos(yaw) * dz > 1.0f) continue;
            switch (kind) {
            case Props::Stripes: yaw += (float)std::fmod(t * 1.7 + p.seed % 7, TWO_PI); break;
            case Props::HourHand: roll = TWO_PI * hour / 12; break;
            case Props::MinuteHand: roll = TWO_PI * (hour - std::floor(hour)); break;
            // three chains, one lit: the light runs
            case Props::Bulbs: if ((int)std::floor(std::fmod(t, 3.0) * 6) % 3 != p.seed) continue; break;
            case Props::Blink: { const int q = picture(p.seed, t); if (q < 0 || blink[(size_t)q] < 0) continue; model = blink[(size_t)q]; break; }
            default: break;
            }
            const float c = std::cos(yaw), s = std::sin(yaw), cr = std::cos(roll), sr = std::sin(roll);
            Mat4 m;                                                 // roll clockwise for whoever reads it, then turn to the wall
            m.m[0][0] = c * cr * p.wide; m.m[0][1] = sr * p.wide; m.m[0][2] = -s * cr * p.wide;
            m.m[1][0] = -c * sr * p.tall; m.m[1][1] = cr * p.tall; m.m[1][2] = s * sr * p.tall;
            m.m[2][0] = s; m.m[2][2] = c;
            m.m[3][0] = p.pos.x; m.m[3][1] = p.pos.y; m.m[3][2] = p.pos.z;
            models[(size_t)model].at.push_back(m);
        }
    }
};
} // namespace

std::unique_ptr<NyMover> signMover(Props&& p) { return std::make_unique<SignMover>(std::move(p)); }

} // namespace nysign
} // namespace pm
