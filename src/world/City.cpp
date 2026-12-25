// =============================================================================
//  City.cpp - Greenwich Village around Washington Square, authored on the
//             same metres the traffic and the crowd already walk.
//
//  The first view is the park: a stone walk, the fountain, the arch on
//  Waverly. The old boxes remain the source of collision and navigation.
//  CityRender replaces groups of them with a single mesh per material.
// =============================================================================
#include "City.h"
#include "Roads.h"
#include "Ground.h"
#include <cmath>
#include <algorithm>

namespace pm {
namespace {

constexpr float kSixth      = -112.0f;
constexpr float kMacDougal  =  -36.0f;
constexpr float kUniversity =   36.0f;
constexpr float kBroadway   =  112.0f;
constexpr float kLaGuardia  =    0.0f;

constexpr float kWaverly  =  -28.0f;
constexpr float kWest4th  = -100.0f;
constexpr float kBleecker = -164.0f;

constexpr float kFountainZ = -66.0f;
constexpr float kArchZ     = -40.0f;

const Vec3 kBrick[] = {
    Vec3(0.68f, 0.34f, 0.19f),
    Vec3(0.39f, 0.17f, 0.13f),
    Vec3(0.89f, 0.65f, 0.40f),
    Vec3(0.33f, 0.34f, 0.41f),
    Vec3(0.43f, 0.61f, 0.53f),
    Vec3(0.85f, 0.80f, 0.69f),
};
constexpr int kBrickN = (int)(sizeof(kBrick) / sizeof(kBrick[0]));

const Vec3 kStone(0.80f, 0.76f, 0.68f);
const Vec3 kStoneDark(0.62f, 0.58f, 0.50f);
const Vec3 kLimestone(0.72f, 0.70f, 0.62f);
const Vec3 kFountain(0.78f, 0.76f, 0.70f);
const Vec3 kBench(0.34f, 0.22f, 0.16f);
const Vec3 kIron(0.10f, 0.10f, 0.12f);
const Vec3 kDoor(0.16f, 0.10f, 0.08f);
const Vec3 kWindow(0.18f, 0.24f, 0.28f);
const Vec3 kCornice(0.70f, 0.62f, 0.52f);
const Vec3 kAwning(0.62f, 0.18f, 0.16f);
const Vec3 kHydrant(0.72f, 0.16f, 0.14f);
const Vec3 kTrash(0.18f, 0.28f, 0.16f);
const Vec3 kNews(0.16f, 0.28f, 0.62f);

} // namespace

void City::addBox(const Vec3& center, const Vec3& half, const Vec3& tint, Surface s,
                  float yaw) {
    CityBox b;
    b.center = center;
    b.half = half;
    b.tint = tint;
    b.surface = s;
    b.yaw = yaw;
    m_boxes.push_back(b);
}

void City::addPathRect(float x0, float z0, float x1, float z1) {
    Rect r;
    r.x0 = std::min(x0, x1); r.x1 = std::max(x0, x1);
    r.z0 = std::min(z0, z1); r.z1 = std::max(z0, z1);
    m_paths.push_back(r);
}

void City::addPathStrip(float x0, float z0, float x1, float z1, float half) {
    const float dx = x1 - x0;
    const float dz = z1 - z0;
    const float len = std::sqrt(dx * dx + dz * dz);
    if (len < 0.2f) return;
    const int n = std::max(2, (int)std::ceil(len / std::max(half, 0.8f)));
    for (int i = 0; i <= n; ++i) {
        const float t = (float)i / (float)n;
        const float x = x0 + dx * t;
        const float z = z0 + dz * t;
        addPathRect(x - half, z - half, x + half, z + half);
    }
}

void City::addPathRing(float cx, float cz, float r, float half, int n) {
    const int count = std::max(8, n);
    for (int i = 0; i < count; ++i) {
        const float a = TWO_PI * (float)i / (float)count;
        const float x = cx + std::cos(a) * r;
        const float z = cz + std::sin(a) * r;
        addPathRect(x - half, z - half, x + half, z + half);
    }
}

void City::batchFrom(std::size_t first) {
    for (; first < m_boxes.size(); ++first) m_boxes[first].batched = true;
}

void City::addLampPost(const Vec3& at, const Vec3& color) {
    const auto first = m_boxes.size();
    addBox(Vec3(at.x, 1.55f, at.z), Vec3(0.07f, 1.55f, 0.07f), kIron, Surface::Metal);
    addBox(Vec3(at.x, 3.20f, at.z), Vec3(0.22f, 0.10f, 0.22f), kIron, Surface::Metal);
    addBox(Vec3(at.x, 3.42f, at.z), Vec3(0.16f, 0.14f, 0.16f), color, Surface::Metal);
    batchFrom(first);
}

void City::addBrownstone(float x, float z, float hx, float hy, float hz,
                         int variant, Face face, bool detail) {
    const Vec3 brick = kBrick[(variant % kBrickN + kBrickN) % kBrickN];
    addBox(Vec3(x, hy, z), Vec3(hx, hy, hz), brick, Surface::Stone);

    addBox(Vec3(x, hy * 2.0f + 0.22f, z),
           Vec3(hx + 0.22f, 0.22f, hz + 0.22f), kCornice, Surface::Stone);

    const auto first = m_boxes.size();
    // Belt courses. From the fountain the brick is a pixel; a limestone
    // band at each floor is a storey. Without it the house is a crate
    // with a hat.
    for (float y = 2.15f; y < hy * 2.0f - 1.15f; y += 2.20f) {
        addBox(Vec3(x, y, z),
               Vec3(hx + 0.10f, 0.08f, hz + 0.10f),
               kLimestone, Surface::Stone);
    }

    Vec3 out(0, 0, 0);
    if (face == North) out = Vec3(0, 0, 1);
    if (face == South) out = Vec3(0, 0, -1);
    if (face == East)  out = Vec3(1, 0, 0);
    if (face == West)  out = Vec3(-1, 0, 0);
    m_facades.push_back({Vec3(x, hy, z), Vec3(hx, hy, hz), out, variant, detail});

    const bool ew = (face == East || face == West);
    const float faceDist = ew ? hx : hz;
    const float across = ew ? hz : hx;

    const Vec3 stoopC = Vec3(x, 0.0f, z) + out * (faceDist + 1.05f);
    const Vec3 stoopH = ew ? Vec3(1.00f, 0.38f, 1.15f) : Vec3(1.15f, 0.38f, 1.00f);
    addBox(Vec3(stoopC.x, 0.38f, stoopC.z), stoopH, kStoneDark, Surface::Stone);

    const Vec3 doorC = Vec3(x, 0.0f, z) + out * (faceDist - 0.08f);
    addBox(Vec3(doorC.x, 1.15f, doorC.z),
           ew ? Vec3(0.10f, 1.15f, 0.42f) : Vec3(0.42f, 1.15f, 0.10f),
           kDoor, Surface::Wood);

    const int rows = detail ? 3 : 2;
    for (int row = 0; row < rows; ++row) {
        const float y = 3.05f + (float)row * 2.20f;
        if (y > hy * 2.0f - 0.9f) break;
        const Vec3 w = Vec3(x, 0, z) + out * (faceDist - 0.06f);
        const Vec3 left = w + (ew ? Vec3(0, 0, -across * 0.38f) : Vec3(-across * 0.38f, 0, 0));
        const Vec3 right = w + (ew ? Vec3(0, 0,  across * 0.38f) : Vec3( across * 0.38f, 0, 0));
        const Vec3 wh = ew ? Vec3(0.10f, 0.62f, 0.42f) : Vec3(0.42f, 0.62f, 0.10f);
        addBox(Vec3(left.x, y, left.z), wh, kWindow, Surface::Glass);
        addBox(Vec3(right.x, y, right.z), wh, kWindow, Surface::Glass);
        if (across > 4.6f)
            addBox(Vec3(w.x, y, w.z), wh, kWindow, Surface::Glass);
        if (detail) {
            const Vec3 sill = ew ? Vec3(0.12f, 0.07f, 0.46f) : Vec3(0.46f, 0.07f, 0.12f);
            addBox(Vec3(left.x, y - 0.68f, left.z) + out * 0.04f, sill, kStoneDark, Surface::Stone);
            addBox(Vec3(right.x, y - 0.68f, right.z) + out * 0.04f, sill, kStoneDark, Surface::Stone);
            if (across > 4.6f)
                addBox(Vec3(w.x, y - 0.68f, w.z) + out * 0.04f, sill, kStoneDark, Surface::Stone);
        }
    }

    batchFrom(first);
    if ((variant % 3) == 0) {
        const Vec3 chim = Vec3(x, hy * 2.0f + 0.85f, z) - out * (faceDist * 0.35f);
        addBox(chim, Vec3(0.35f, 0.70f, 0.35f), brick * Vec3(0.85f, 0.85f, 0.85f),
               Surface::Stone);
    }

    if (!detail) return;
    const auto trim = m_boxes.size();

    // Iron stoop rails, a basement areaway, and on some lots a fire escape.
    // These are the bits a cube house is missing when you stand in the park.
    const Vec3 railL = stoopC + (ew ? Vec3(0, 0, -0.95f) : Vec3(-0.95f, 0, 0));
    const Vec3 railR = stoopC + (ew ? Vec3(0, 0,  0.95f) : Vec3( 0.95f, 0, 0));
    const Vec3 railH = ew ? Vec3(0.95f, 0.06f, 0.05f) : Vec3(0.05f, 0.06f, 0.95f);
    addBox(Vec3(railL.x, 0.86f, railL.z), railH, kIron, Surface::Metal);
    addBox(Vec3(railR.x, 0.86f, railR.z), railH, kIron, Surface::Metal);
    addBox(Vec3(railL.x, 0.55f, railL.z) - out * 0.85f,
           ew ? Vec3(0.05f, 0.55f, 0.05f) : Vec3(0.05f, 0.55f, 0.05f),
           kIron, Surface::Metal);
    addBox(Vec3(railR.x, 0.55f, railR.z) - out * 0.85f,
           Vec3(0.05f, 0.55f, 0.05f), kIron, Surface::Metal);

    const Vec3 area = Vec3(x, 0, z) + out * (faceDist + 0.55f)
                    + (ew ? Vec3(0, 0, -across * 0.55f) : Vec3(-across * 0.55f, 0, 0));
    addBox(Vec3(area.x, 0.28f, area.z),
           ew ? Vec3(0.50f, 0.28f, 0.70f) : Vec3(0.70f, 0.28f, 0.50f),
           kStoneDark, Surface::Stone);
    addBox(Vec3(area.x, 0.55f, area.z) - out * 0.42f,
           ew ? Vec3(0.08f, 0.32f, 0.38f) : Vec3(0.38f, 0.32f, 0.08f),
           kWindow, Surface::Glass);

    if ((variant % 2) == 1) {
        const Vec3 esc = Vec3(x, 0, z) + out * (faceDist + 0.55f)
                       + (ew ? Vec3(0, 0, across * 0.42f) : Vec3(across * 0.42f, 0, 0));
        for (int i = 0; i < 3; ++i) {
            const float y = 3.4f + (float)i * 2.15f;
            if (y > hy * 2.0f - 0.8f) break;
            addBox(Vec3(esc.x, y, esc.z),
                   ew ? Vec3(0.55f, 0.06f, 1.15f) : Vec3(1.15f, 0.06f, 0.55f),
                   kIron, Surface::Metal);
            addBox(Vec3(esc.x, y + 0.55f, esc.z) + (ew ? Vec3(0, 0, 1.05f) : Vec3(1.05f, 0, 0)),
                   Vec3(0.04f, 0.55f, 0.04f), kIron, Surface::Metal);
        }
    }

    if ((variant % 4) == 2) {
        // A shop on the ground floor - Bleecker / W 4th more than the square.
        const Vec3 shop = Vec3(x, 0, z) + out * (faceDist - 0.05f);
        addBox(Vec3(shop.x, 1.55f, shop.z) + (ew ? Vec3(0, 0, -across * 0.42f)
                                                 : Vec3(-across * 0.42f, 0, 0)),
               ew ? Vec3(0.08f, 0.85f, 0.95f) : Vec3(0.95f, 0.85f, 0.08f),
               kWindow, Surface::Glass);
        addBox(Vec3(shop.x, 2.55f, shop.z) + out * 0.35f
               + (ew ? Vec3(0, 0, -across * 0.42f) : Vec3(-across * 0.42f, 0, 0)),
               ew ? Vec3(0.55f, 0.08f, 1.05f) : Vec3(1.05f, 0.08f, 0.55f),
               kAwning, Surface::Wood);
    }
    batchFrom(trim);
}

void City::addNyuBlock(float x, float z) {
    // East side of the square: a limestone academic mass with a portico
    // facing the lawn, a window grid, and a roof tank - the silhouette
    // that is not another brownstone.
    addBox(Vec3(x, 10.4f, z), Vec3(8.6f, 10.4f, 8.2f), kLimestone, Surface::Stone);
    addBox(Vec3(x, 21.15f, z), Vec3(8.95f, 0.40f, 8.55f), kStone, Surface::Stone);
    addBox(Vec3(x, 21.85f, z), Vec3(8.40f, 0.32f, 8.00f), kStoneDark, Surface::Stone);
    m_facades.push_back({Vec3(x,10.4f,z), Vec3(8.6f,10.4f,8.2f),
                         Vec3(-1,0,0), 5, true, CityFacade::Campus});
    const auto first = m_boxes.size();
    for (float y = 3.5f; y < 19.0f; y += 3.6f)
        addBox(Vec3(x, y, z), Vec3(8.72f, 0.10f, 8.32f), kStone, Surface::Stone);

    for (int row = 0; row < 4; ++row) {
        const float y = 3.4f + (float)row * 3.6f;
        for (int col = 0; col < 3; ++col) {
            const float zz = z - 4.4f + (float)col * 4.4f;
            addBox(Vec3(x - 8.52f, y, zz), Vec3(0.09f, 0.95f, 0.70f),
                   kWindow, Surface::Glass);
            addBox(Vec3(x - 8.42f, y - 1.02f, zz), Vec3(0.12f, 0.08f, 0.78f),
                   kStoneDark, Surface::Stone);
        }
    }

    batchFrom(first);
    // Portico: four columns, a lintel, steps down toward the park.
    for (int i = 0; i < 4; ++i) {
        const float zz = z - 3.6f + (float)i * 2.4f;
        addBox(Vec3(x - 9.55f, 3.10f, zz), Vec3(0.28f, 3.10f, 0.28f),
               kStone, Surface::Stone);
    }
    addBox(Vec3(x - 9.55f, 6.45f, z), Vec3(1.15f, 0.28f, 5.10f), kStone, Surface::Stone);
    addBox(Vec3(x - 10.35f, 0.22f, z), Vec3(1.05f, 0.22f, 3.40f), kStoneDark, Surface::Stone);
    addBox(Vec3(x - 8.55f, 1.55f, z), Vec3(0.12f, 1.55f, 1.15f), kDoor, Surface::Wood);

    // Roof tank - the one NYC box people actually expect on a roof.
    addBox(Vec3(x + 3.2f, 23.4f, z + 2.4f), Vec3(1.35f, 1.55f, 1.35f),
           kStoneDark, Surface::Wood);
    addBox(Vec3(x + 3.2f, 25.15f, z + 2.4f), Vec3(1.45f, 0.18f, 1.45f),
           kIron, Surface::Metal);
}

void City::addChurch(float x, float z) {
    // South rim, facing the park: a brick nave and a tower. Compressed
    // Judson - the thing you see when you turn around from the arch.
    const Vec3 brick(0.42f, 0.24f, 0.20f);
    addBox(Vec3(x + 3.2f, 7.4f, z), Vec3(7.2f, 7.4f, 6.4f), brick, Surface::Stone);
    addBox(Vec3(x + 3.2f, 15.2f, z), Vec3(7.5f, 0.38f, 6.7f), kStoneDark, Surface::Stone);
    for (float y = 3.6f; y < 13.5f; y += 3.4f)
        addBox(Vec3(x + 3.2f, y, z), Vec3(7.32f, 0.09f, 6.52f), kLimestone, Surface::Stone);
    addBox(Vec3(x - 6.4f, 11.6f, z), Vec3(2.6f, 11.6f, 2.6f), brick, Surface::Stone);
    addBox(Vec3(x - 6.4f, 24.2f, z), Vec3(2.0f, 1.10f, 2.0f), brick, Surface::Stone);
    addBox(Vec3(x - 6.4f, 25.6f, z), Vec3(0.35f, 0.55f, 0.35f), kStone, Surface::Stone);

    addBox(Vec3(x + 3.2f, 2.2f, z - 6.25f), Vec3(1.8f, 2.2f, 0.18f), kDoor, Surface::Wood);
    addBox(Vec3(x + 3.2f, 5.6f, z - 6.28f), Vec3(1.15f, 1.15f, 0.12f), kWindow, Surface::Glass);
    addBox(Vec3(x + 3.2f, 8.8f, z - 6.28f), Vec3(0.85f, 0.85f, 0.12f), kWindow, Surface::Glass);
    addBox(Vec3(x - 6.4f, 8.4f, z - 2.55f), Vec3(0.70f, 1.40f, 0.10f), kWindow, Surface::Glass);
    addBox(Vec3(x + 3.2f, 0.28f, z - 7.4f), Vec3(2.4f, 0.28f, 0.90f), kStoneDark, Surface::Stone);
}

void City::addParkFurniture() {
    m_hasParkArch = true;
    // Washington Square Arch, scaled so it reads from the fountain walk:
    // plinths, piers with niches, a stepped opening, entablature, attic.
    addBox(Vec3(-5.15f, 0.48f, kArchZ), Vec3(1.25f, 0.48f, 1.15f), kStoneDark, Surface::Stone);
    addBox(Vec3( 5.15f, 0.48f, kArchZ), Vec3(1.25f, 0.48f, 1.15f), kStoneDark, Surface::Stone);
    addBox(Vec3(-5.05f, 6.20f, kArchZ), Vec3(0.88f, 5.75f, 0.82f), kStone, Surface::Stone);
    addBox(Vec3( 5.05f, 6.20f, kArchZ), Vec3(0.88f, 5.75f, 0.82f), kStone, Surface::Stone);
    // Niches on the park face of each pier.
    addBox(Vec3(-5.05f, 4.40f, kArchZ - 0.78f), Vec3(0.42f, 1.55f, 0.10f),
           kStoneDark, Surface::Stone);
    addBox(Vec3( 5.05f, 4.40f, kArchZ - 0.78f), Vec3(0.42f, 1.55f, 0.10f),
           kStoneDark, Surface::Stone);
    addBox(Vec3(-5.05f, 12.15f, kArchZ), Vec3(1.18f, 0.32f, 0.98f), kStoneDark, Surface::Stone);
    addBox(Vec3( 5.05f, 12.15f, kArchZ), Vec3(1.18f, 0.32f, 0.98f), kStoneDark, Surface::Stone);
    const auto arch = m_boxes.size();
    addBox(Vec3(-2.85f, 11.15f, kArchZ), Vec3(1.30f, 0.62f, 0.78f), kStone, Surface::Stone);
    addBox(Vec3( 2.85f, 11.15f, kArchZ), Vec3(1.30f, 0.62f, 0.78f), kStone, Surface::Stone);
    batchFrom(arch);
    addBox(Vec3( 0.00f, 12.20f, kArchZ), Vec3(6.20f, 0.48f, 0.90f), kStone, Surface::Stone);
    addBox(Vec3( 0.00f, 13.25f, kArchZ), Vec3(6.45f, 0.55f, 0.98f), kStoneDark, Surface::Stone);
    addBox(Vec3( 0.00f, 14.55f, kArchZ), Vec3(6.00f, 0.78f, 0.80f), kStone, Surface::Stone);
    addBox(Vec3( 0.00f, 11.55f, kArchZ), Vec3(0.48f, 0.55f, 1.02f), kStoneDark, Surface::Stone);
    // Attic inscription band and a keystone.
    addBox(Vec3( 0.00f, 13.25f, kArchZ - 0.92f), Vec3(3.40f, 0.28f, 0.08f),
           kStone, Surface::Stone);
    addBox(Vec3( 0.00f, 10.55f, kArchZ), Vec3(0.38f, 0.70f, 0.95f), kStoneDark, Surface::Stone);
    m_boxes.back().batched = true;

    // Wing walls that pin the arch to the north fence.
    addBox(Vec3(-14.5f, 0.55f, -37.8f), Vec3(8.2f, 0.55f, 0.28f), kStoneDark, Surface::Stone);
    addBox(Vec3( 14.5f, 0.55f, -37.8f), Vec3(8.2f, 0.55f, 0.28f), kStoneDark, Surface::Stone);

    // The stone lip and plinth are solid. WaterRender supplies the surface
    // and jets so that the spray is never a solid obstacle.
    const auto basin = m_boxes.size();
    for (int i = 0; i < 16; ++i) {
        const float a = TWO_PI * (float)i / 16.0f;
        addBox(Vec3(std::cos(a) * 3.35f, 0.36f, kFountainZ + std::sin(a) * 3.35f),
               Vec3(0.85f, 0.36f, 0.32f), kFountain, Surface::Stone, a);
    }
    for (int i = 0; i < 8; ++i) {
        const float a = TWO_PI * (float)i / 8.0f + 0.2f;
        addBox(Vec3(std::cos(a) * 2.15f, 0.22f, kFountainZ + std::sin(a) * 2.15f),
               Vec3(0.55f, 0.16f, 0.22f), kStoneDark, Surface::Stone, a);
    }
    batchFrom(basin);
    addBox(Vec3(0.0f, 0.24f, kFountainZ), Vec3(0.44f, 0.24f, 0.44f), kFountain, Surface::Stone);
    addBox(Vec3(0.0f, 0.54f, kFountainZ), Vec3(0.24f, 0.06f, 0.24f), kStoneDark, Surface::Stone);
    addBox(Vec3(0.0f, 0.63f, kFountainZ), Vec3(0.10f, 0.03f, 0.10f), kFountain, Surface::Stone);
    auto bench = [&](float x, float z, float yaw) {
        addBox(Vec3(x, 0.26f, z), Vec3(1.20f, 0.26f, 0.30f), kBench, Surface::Wood, yaw);
        addBox(Vec3(x, 0.52f, z) + Vec3(-std::sin(yaw) * 0.22f, 0, -std::cos(yaw) * 0.22f),
               Vec3(1.20f, 0.16f, 0.08f), kBench, Surface::Wood, yaw);
    };
    const float benchZ[6] = { -52.0f, -78.0f, -52.0f, -78.0f, -60.0f, -72.0f };
    const float benchX[6] = { -8.8f, -8.8f, 8.8f, 8.8f, -10.4f, 10.4f };
    for (int i = 0; i < 6; ++i)
        bench(benchX[i], benchZ[i], (i >= 4) ? HALF_PI : 0.0f);

    // Chess tables, southwest lawn - the park's sitting rooms.
    for (int i = 0; i < 3; ++i) {
        const float x = -17.5f + (float)i * 3.4f;
        addBox(Vec3(x, 0.38f, -80.5f), Vec3(0.70f, 0.38f, 0.70f), kStoneDark, Surface::Stone);
        addBox(Vec3(x, 0.22f, -79.1f), Vec3(0.22f, 0.22f, 0.22f), kBench, Surface::Wood);
        addBox(Vec3(x, 0.22f, -81.9f), Vec3(0.22f, 0.22f, 0.22f), kBench, Surface::Wood);
    }

    // Garibaldi-ish plinth west of the fountain, with a figure on it.
    addBox(Vec3(-14.5f, 0.95f, kFountainZ), Vec3(0.90f, 0.95f, 0.90f), kStone, Surface::Stone);
    addBox(Vec3(-14.5f, 2.05f, kFountainZ), Vec3(0.48f, 0.16f, 0.48f), kStoneDark, Surface::Stone);
    addBox(Vec3(-14.5f, 3.15f, kFountainZ), Vec3(0.28f, 1.05f, 0.22f), kStoneDark, Surface::Stone);
    addBox(Vec3(-14.5f, 4.35f, kFountainZ), Vec3(0.22f, 0.18f, 0.16f), kStoneDark, Surface::Stone);
}

void City::addParkFence() {
    auto gated = [&](float x, float z) {
        if (std::fabs(x) < 3.4f && (z > -42.0f || z < -88.0f)) return true;
        if (std::fabs(z - kFountainZ) < 3.4f && std::fabs(x) > 22.0f) return true;
        return false;
    };
    auto post = [&](float x, float z) {
        if (gated(x, z)) return;
        addBox(Vec3(x, 0.95f, z), Vec3(0.06f, 0.95f, 0.06f), kIron, Surface::Metal);
    };

    for (int i = 0; i <= 16; ++i) {
        const float z = -91.0f + (float)i * 3.4f;
        post(-25.2f, z);
        post( 25.2f, z);
    }
    for (int i = 1; i < 15; ++i) {
        const float x = -25.2f + (float)i * 3.36f;
        post(x, -91.0f);
        if (std::fabs(x) > 6.5f) post(x, -37.2f);
    }

    for (int i = 0; i < 16; ++i) {
        const float z = -91.0f + ((float)i + 0.5f) * 3.4f;
        if (gated(-25.2f, z)) continue;
        addBox(Vec3(-25.2f, 0.55f, z), Vec3(0.04f, 0.04f, 1.55f), kIron, Surface::Metal);
        addBox(Vec3(-25.2f, 0.92f, z), Vec3(0.04f, 0.04f, 1.55f), kIron, Surface::Metal);
        addBox(Vec3( 25.2f, 0.55f, z), Vec3(0.04f, 0.04f, 1.55f), kIron, Surface::Metal);
        addBox(Vec3( 25.2f, 0.92f, z), Vec3(0.04f, 0.04f, 1.55f), kIron, Surface::Metal);
        addBox(Vec3(-25.2f, 0.16f, z), Vec3(0.18f, 0.16f, 1.55f), kStoneDark, Surface::Stone);
        addBox(Vec3( 25.2f, 0.16f, z), Vec3(0.18f, 0.16f, 1.55f), kStoneDark, Surface::Stone);
    }
    for (int i = 1; i < 15; ++i) {
        const float x = -25.2f + ((float)i + 0.0f) * 3.36f;
        if (gated(x, -91.0f)) continue;
        addBox(Vec3(x, 0.16f, -91.0f), Vec3(1.50f, 0.16f, 0.18f), kStoneDark, Surface::Stone);
        if (std::fabs(x) > 6.5f)
            addBox(Vec3(x, 0.16f, -37.2f), Vec3(1.50f, 0.16f, 0.18f), kStoneDark, Surface::Stone);
    }
}

void City::addStreetWalls() {
    const float zPark[] = { -44.0f, -58.0f, -72.0f, -86.0f };
    for (int i = 0; i < 4; ++i)
        addBrownstone(-50.5f, zPark[i], 6.0f, 5.5f + 0.55f * (float)(i % 3),
                      5.1f, i, East, true);

    addNyuBlock(51.5f, -58.0f);
    addBrownstone(50.5f, -44.0f, 6.0f, 6.2f, 5.2f, 3, West, true);
    addBrownstone(50.5f, -74.0f, 6.0f, 5.8f, 5.2f, 1, West, true);
    addBrownstone(50.5f, -86.0f, 6.0f, 6.6f, 5.2f, 4, West, true);

    // North of Waverly: close the view through the arch with townhouses
    // that frame Fifth, and leave a gap on the axis so the yard stays
    // behind them instead of sitting in the first shot.
    addBrownstone(-20.0f, -12.5f, 6.0f, 6.6f, 5.2f, 2, South, true);
    addBrownstone( 20.0f, -12.5f, 6.0f, 6.2f, 5.2f, 5, South, true);
    addBrownstone(-48.0f, -15.5f, 6.2f, 6.4f, 5.4f, 2, South, false);
    addBrownstone( 48.0f, -15.5f, 6.2f, 5.9f, 5.4f, 5, South, false);

    const float zMid[] = { -42.0f, -62.0f, -82.0f };
    for (int i = 0; i < 3; ++i) {
        addBrownstone(-94.0f, zMid[i], 7.0f, 7.0f, 5.8f, i + 1, West, false);
        addBrownstone(-130.0f, zMid[i], 7.0f, 7.8f, 5.8f, i + 3, East, false);
        addBrownstone(94.0f, zMid[i], 7.0f, 8.0f, 6.0f, i, East, false);
        addBrownstone(130.0f, zMid[i], 7.0f, 8.6f, 6.0f, i + 4, West, false);
    }

    addChurch(0.0f, -118.0f);

    const float xSouth[] = { -130.0f, -94.0f, -50.0f, 50.0f, 94.0f, 130.0f };
    for (int i = 0; i < 6; ++i)
        addBrownstone(xSouth[i], -116.5f, 6.2f, 5.8f + 0.6f * (float)(i % 3),
                      5.8f, i + 1, North, i == 2 || i == 3);

    addBrownstone(-50.0f, -132.0f, 6.0f, 5.6f, 6.2f, 2, East, false);
    addBrownstone(-50.0f, -148.0f, 6.0f, 6.2f, 6.2f, 4, East, false);
    addBrownstone( 50.0f, -132.0f, 6.0f, 6.6f, 6.2f, 0, West, false);
    addBrownstone( 50.0f, -148.0f, 6.0f, 5.4f, 6.2f, 3, West, false);
    addBrownstone(-94.0f, -132.0f, 7.0f, 7.4f, 6.0f, 1, West, false);
    addBrownstone( 94.0f, -132.0f, 7.0f, 8.0f, 6.0f, 5, East, false);
    addBrownstone(-14.0f, -148.0f, 5.5f, 6.2f, 5.8f, 2, East, false);
    addBrownstone( 14.0f, -148.0f, 5.5f, 6.8f, 5.8f, 4, West, false);

    const float xBleecker[] = { -130.0f, -94.0f, -50.0f, -14.0f, 14.0f, 50.0f, 94.0f, 130.0f };
    for (int i = 0; i < 8; ++i)
        addBrownstone(xBleecker[i], -178.0f, 6.0f, 5.6f + 0.45f * (float)(i % 4),
                      5.6f, i, North, true);
}

void City::addStreetFurniture() {
    auto hydrant = [&](float x, float z) {
        addBox(Vec3(x, 0.42f, z), Vec3(0.14f, 0.42f, 0.14f), kHydrant, Surface::Metal);
        addBox(Vec3(x, 0.88f, z), Vec3(0.10f, 0.08f, 0.10f), kHydrant, Surface::Metal);
    };
    auto trash = [&](float x, float z) {
        addBox(Vec3(x, 0.48f, z), Vec3(0.28f, 0.48f, 0.28f), kTrash, Surface::Metal);
    };
    auto news = [&](float x, float z) {
        addBox(Vec3(x, 0.55f, z), Vec3(0.22f, 0.55f, 0.32f), kNews, Surface::Metal);
    };
    auto meter = [&](float x, float z) {
        addBox(Vec3(x, 0.55f, z), Vec3(0.04f, 0.55f, 0.04f), kIron, Surface::Metal);
        addBox(Vec3(x, 1.18f, z), Vec3(0.10f, 0.12f, 0.08f), kIron, Surface::Metal);
    };
    auto planter = [&](float x, float z) {
        addBox(Vec3(x, 0.32f, z), Vec3(0.55f, 0.32f, 0.55f), kStoneDark, Surface::Stone);
    };

    hydrant(-22.0f, -34.4f);
    hydrant( 22.0f, -34.4f);
    hydrant(-22.0f, -90.2f);
    hydrant( 22.0f, -90.2f);
    trash(-9.6f, -42.8f);
    trash( 9.6f, -42.8f);
    trash(-9.6f, -88.0f);
    trash( 9.6f, -88.0f);
    news(16.5f, -34.2f);
    news(-16.5f, -34.2f);
    meter(20.5f, -33.4f);
    meter(26.8f, -33.4f);
    meter(30.2f, -40.5f);
    meter(30.2f, -48.0f);
    planter(-11.5f, -34.0f);
    planter( 11.5f, -34.0f);
    planter(-22.5f, -42.5f);
    planter( 22.5f, -42.5f);
}

void City::addParkLamps() {
    const Vec3 warm(1.00f, 0.78f, 0.52f);
    const Vec3 cool(0.62f, 0.76f, 1.00f);
    const float xz[][2] = {
        { -18.0f, -42.0f }, { 0.0f, -42.5f }, { 18.0f, -42.0f },
        { 18.0f, -66.0f }, { 18.0f, -88.0f },
        { 0.0f, -88.5f }, { -18.0f, -88.0f }, { -18.0f, -66.0f },
        { -10.0f, -33.6f }, { 10.0f, -33.6f },
        { 30.4f, -52.0f }, { 30.4f, -78.0f },
        { -30.4f, -52.0f }, { -30.4f, -78.0f },
        { 0.0f, -54.0f }, { 0.0f, -78.0f },
    };
    for (int i = 0; i < 16; ++i) {
        const Vec3 col = (i & 1) ? cool : warm;
        CityLamp L;
        L.pos = Vec3(xz[i][0], 4.6f, xz[i][1]);
        L.color = col;
        L.intensity = 160.0f;
        L.range = 16.0f;
        L.outerDeg = 54.0f;
        L.fixture = 18.0f;
        m_lamps.push_back(L);
        addLampPost(Vec3(xz[i][0], 0.0f, xz[i][1]), col);
    }
}

void City::addStreetTree(float x, float z, TreeSpecies species, int seed) {
    // The trunk collides, the flush cast-iron grate is walkable. Check the
    // whole seat against stairs, lamp posts and existing street furniture.
    for (const CityBox& b : m_boxes) {
        if (b.center.y-b.half.y>2.5f) continue;
        if (std::fabs(x-b.center.x)<b.half.x+.98f &&
            std::fabs(z-b.center.z)<b.half.z+.98f) return;
    }
    const float age = float((seed*37)%11)*.1f;
    const float height = 5.6f + age*1.46f + (species==TreeSpecies::Elm ? 1.1f : 0.f);
    const float radius = 1.75f + age*.48f;
    m_plants.push_back({CityPlantKind::Sapling,{x,.04f,z},seed*2.39996f,height,radius,
                        true,species,true});
    addBox({x,1.f,z},{.17f,1.f,.17f},kIron,Surface::Wood);
    m_boxes.back().batched=true;
}

void City::addParkPlants() {
    m_plants.clear();
    auto add = [&](CityPlantKind k, float x, float z, float yaw,
                   float height, float radius, TreeSpecies species = TreeSpecies::Auto) {
        if (onPath(Vec3(x, 0, z))) return;
        CityPlant p;
        p.kind = k;
        p.pos = Vec3(x, 0.0f, z);
        p.yaw = yaw;
        p.height = height;
        p.radius = radius;
        p.species = species;
        m_plants.push_back(p);
    };

    for (int ring = 0; ring < 2; ++ring) {
        const float r0 = 15.5f + (float)ring * 6.5f;
        const int n = 14 + ring * 4;
        for (int i = 0; i < n; ++i) {
            const float a = TWO_PI * (float)i / (float)n + (float)ring * 0.2f;
            const float x = r0 * std::cos(a);
            const float z = kFountainZ + r0 * std::sin(a);
            if (std::fabs(x) < 4.2f) continue;
            // Cascading boughs face the fountain. Leave the outer walk high and open.
            const TreeSpecies inner[] = {TreeSpecies::Willow, TreeSpecies::Linden,
                                         TreeSpecies::Maple, TreeSpecies::Linden};
            const TreeSpecies outer[] = {TreeSpecies::Birch, TreeSpecies::Plane,
                                         TreeSpecies::Elm, TreeSpecies::Ginkgo};
            add(CityPlantKind::Sapling, x, z, a, 4.8f + (i % 3) * .55f + ring*.65f,
                1.68f + .16f * (i % 2), (ring ? outer : inner)[i % 4]);
        }
    }

    add(CityPlantKind::Sapling, -20.0f, -48.0f, 0.4f, 4.8f, 1.25f);
    add(CityPlantKind::Sapling,  20.0f, -48.0f, 1.1f, 4.6f, 1.20f);
    add(CityPlantKind::Sapling, -20.0f, -84.0f, 2.2f, 5.0f, 1.30f);
    add(CityPlantKind::Sapling,  20.0f, -84.0f, 3.0f, 4.4f, 1.15f);

    // A line of park trees just inside the fence, N-S walk left open.
    for (int i = 0; i < 5; ++i) {
        const float z = -46.0f - (float)i * 9.0f;
        const TreeSpecies row = i%2 ? TreeSpecies::Linden : TreeSpecies::Birch;
        add(CityPlantKind::Sapling, -23.2f, z, 0.3f * i, 5.9f, 1.56f, row);
        add(CityPlantKind::Sapling,  23.2f, z, 1.1f * i, 5.6f, 1.52f, row);
    }

    for (int i = -2; i <= 2; ++i) {
        if (std::abs(i) <= 0) continue;
        add(CityPlantKind::Hedge, (float)i * 6.2f, -89.2f, 0.0f, 1.05f, 0.45f);
    }
    for (int i = 0; i < 4; ++i) {
        const float z = -48.0f - (float)i * 10.0f;
        add(CityPlantKind::Hedge, -24.0f, z, HALF_PI, 1.00f, 0.42f);
        add(CityPlantKind::Hedge,  24.0f, z, HALF_PI, 1.00f, 0.42f);
    }

    for (int i = 0; i < 22; ++i) {
        const float a = TWO_PI * (float)i / 22.0f + 0.35f;
        const float r = 9.5f + 2.4f * (float)(i % 3);
        add(CityPlantKind::Grass, r * std::cos(a), kFountainZ + r * std::sin(a),
            a, 0.40f, 0.16f);
    }
    for (int i = 0; i < 16; ++i) {
        const float x = -21.0f + (float)(i % 8) * 6.0f;
        const float z = (i < 8) ? -80.0f : -52.0f;
        add(CityPlantKind::Grass, x, z, 0.2f * (float)i, 0.38f, 0.14f);
    }
}

void City::buildGreenwichVillage() {
    *this = City{};

    m_lawnX0 = -26.0f;
    m_lawnX1 =  26.0f;
    m_lawnZ0 = -92.0f;
    m_lawnZ1 = -36.0f;

    // The real park's walks: the cross, a plaza, a ring, and the four
    // diagonals from the corners in toward the basin. Ground only has
    // axis-aligned rects, so a diagonal is a stamped strip of them.
    addPathRect(-2.9f, -90.5f,  2.9f, -38.0f);
    addPathRect(-24.0f, -69.0f, 24.0f, -63.0f);
    addPathRect(-6.6f, -72.6f,  6.6f, -59.4f);
    addPathRing(0.0f, kFountainZ, 6.4f, 1.35f, 16);
    addPathStrip(-23.0f, -89.0f, -7.0f, -73.0f, 1.45f);
    addPathStrip( 23.0f, -89.0f,  7.0f, -73.0f, 1.45f);
    addPathStrip(-23.0f, -39.5f, -7.0f, -59.0f, 1.45f);
    addPathStrip( 23.0f, -39.5f,  7.0f, -59.0f, 1.45f);

    m_fountain = Vec3(0.0f, 0.0f, kFountainZ);
    m_arch     = Vec3(0.0f, 0.0f, kArchZ);
    m_spawn    = Vec3(0.0f, 0.0f, -74.0f);
    m_spawnYaw = 0.0f;
    m_hospital = Vec3(20.0f, 0.0f, -48.0f);
    // Waverly, park side, toward University Place - a kerb, not a courtyard.
    m_car.pos = Vec3(24.5f, 0.0f, -33.5f);
    m_car.yaw = -HALF_PI;

    addParkFurniture();
    addParkFence();
    addStreetWalls();
    addStreetFurniture();
    addParkLamps();
    addParkPlants();
    // MacDougal and University Place, then the brownstones on Bleecker.
    const TreeSpecies row[] = {TreeSpecies::Plane,TreeSpecies::HoneyLocust,TreeSpecies::Elm,
                               TreeSpecies::Linden,TreeSpecies::Ginkgo,TreeSpecies::Maple};
    for (int side : {-1,1}) for (int i=0;i<5;++i) {
        const int k=i+(side+1);
        addStreetTree(side*40.32f,-42.f-10.6f*i,row[k%6],k+4);
        // The diagonal from Sixth meets MacDougal just south of West 4th.
        addStreetTree(side*40.32f,-118.4f-8.55f*i,row[(k+3)%6],k+17);
        addStreetTree(side*(48.f+10.4f*i),-168.32f,row[(k+1)%6],k+29);
    }
}

void City::installRoads(RoadNet& net) const {
    net.clear();
    if (m_plan.roads) return m_plan.roads(net);

    const float xs[4] = { kSixth, kMacDougal, kUniversity, kBroadway };
    const float zs[3] = { kBleecker, kWest4th, kWaverly };
    int id[4][3];
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 3; ++j)
            id[i][j] = net.addNode(Vec3(xs[i], 0.0f, zs[j]));

    const int lagB = net.addNode(Vec3(kLaGuardia, 0.0f, kBleecker));
    const int lag4 = net.addNode(Vec3(kLaGuardia, 0.0f, kWest4th));

    auto ave = [&](int a, int b) { net.addLink(a, b, 2, 2, 3.5f, 15.0f); };
    auto st  = [&](int a, int b) { net.addLink(a, b, 1, 1, 3.5f, 11.0f); };
    auto bwy = [&](int a, int b) { net.addLink(a, b, 2, 2, 3.5f, 14.0f); };

    ave(id[0][0], id[0][1]);
    ave(id[0][1], id[0][2]);
    st(id[1][0], id[1][1]);
    st(id[1][1], id[1][2]);
    st(id[2][0], id[2][1]);
    st(id[2][1], id[2][2]);
    bwy(id[3][0], id[3][1]);
    bwy(id[3][1], id[3][2]);
    st(lagB, lag4);

    st(id[0][0], id[1][0]);
    st(id[1][0], lagB);
    st(lagB,     id[2][0]);
    st(id[2][0], id[3][0]);
    st(id[0][1], id[1][1]);
    st(id[1][1], lag4);
    st(lag4,     id[2][1]);
    st(id[2][1], id[3][1]);
    st(id[0][2], id[1][2]);
    st(id[1][2], id[2][2]);
    st(id[2][2], id[3][2]);
    ave(id[0][0], id[1][1]);

    net.finish(0x5A9E0u);
}

void City::installLawns(Ground& ground) const {
    ground.clearLawns();
    if (m_lawnX0 < m_lawnX1) ground.addLawn(m_lawnX0, m_lawnZ0, m_lawnX1, m_lawnZ1);
}

void City::installPaths(Ground& ground) const {
    ground.clearPaths();
    for (const Rect& r : m_paths)
        ground.addPath(r.x0, r.z0, r.x1, r.z1);
    for (const CityBox& box : m_boxes)
        if (box.tread) ground.addTread(box.center, box.half);
}

bool City::inPark(const Vec3& p) const {
    return m_lawnX0 < m_lawnX1 && p.x >= m_lawnX0 && p.x <= m_lawnX1 &&
           p.z >= m_lawnZ0 && p.z <= m_lawnZ1;
}

bool City::onPath(const Vec3& p) const {
    for (const Rect& r : m_paths)
        if (p.x >= r.x0 && p.x <= r.x1 && p.z >= r.z0 && p.z <= r.z1)
            return true;
    return false;
}

const char* City::placeName(const Vec3& p) const {
    if (m_plan.place) return m_plan.place(p);
    if (inPark(p)) return parkName();

    struct Named { const char* name; float x, z, nx, nz; };
    const Named streets[] = {
        { "Waverly Place",     0.0f, kWaverly,  0.0f, 1.0f },
        { "West 4th Street",   0.0f, kWest4th,  0.0f, 1.0f },
        { "Bleecker Street",   0.0f, kBleecker, 0.0f, 1.0f },
        { "MacDougal Street",  kMacDougal, -80.0f, 1.0f, 0.0f },
        { "University Place",  kUniversity, -80.0f, 1.0f, 0.0f },
        { "6th Avenue",        kSixth, -80.0f, 1.0f, 0.0f },
        { "Broadway",          kBroadway, -80.0f, 1.0f, 0.0f },
        { "LaGuardia Place",   kLaGuardia, -132.0f, 1.0f, 0.0f },
    };
    float best = 9.0f;
    const char* name = districtName();
    for (const Named& s : streets) {
        const float d = std::fabs((p.x - s.x) * s.nx + (p.z - s.z) * s.nz);
        if (d < best) { best = d; name = s.name; }
    }
    return name;
}

} // namespace pm
