// dump.cpp - one car as the game builds it, written to a file for tools/cabins/look.mjs.
//
//   dump.exe <CarKind id> <out.bin> [far]      built and run by tools/cabins/cabin.mjs
//
// A line of JSON (the meshes, the views of -carfilm), then for every mesh its vertices
// (position, normal, colour, uv: 11 floats) and its indices. Body space, metres.
// The live parts stand where they would at 72 km/h and 45% of the scale of the revs.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "../../src/game/CarBody.h"
#include "../../src/game/CabinFilm.h"
#include "../../src/vehicle/Locators.h"

using namespace pm;

struct Piece { std::string name; SimpleMeshData mesh; };
static std::vector<Piece> g_out;

static void put(const char* name, const SimpleMeshData& m, const Quat& q = Quat::identity(), const Vec3& at = Vec3(),
                const Vec3& scale = Vec3(1, 1, 1), const Vec3* tint = nullptr) {
    if (m.idx.empty()) return;
    Piece p{ name, m };
    for (auto& v : p.mesh.verts) {
        v.pos = at + rotate(q, Vec3(v.pos.x * scale.x, v.pos.y * scale.y, v.pos.z * scale.z));
        v.nrm = rotate(q, v.nrm);
        if (tint) v.col = *tint;
    }
    g_out.push_back(std::move(p));
}

int main(int argc, char** argv) {
    if (argc < 3) return 2;
    const CarKind kind = CarKind(std::atoi(argv[1]));
    const bool close = argc < 4 || std::strcmp(argv[3], "far");
    const ChassisSpec s = carChassis(kind);
    CarBody::CityModel m;
    CarBody::buildCityModel(kind, s, Vec3(.30f, .34f, .40f), close, m, "assets");
    const auto cab = vehicleCabinLocal(s.cgHeight, s.cabinClearance(), s.bodyWidth, true, s.cabForward);
    Vehicle car;
    car.init(kind);

    put("shell", m.shell); put("metal", m.metal); put("cabin", m.cabin); put("glow", m.glow);
    put("fixedGlass", m.fixedGlass);
    for (auto& p : m.panel) put("panel", p);
    for (auto& p : m.glass) put("frame", p);
    for (auto& p : m.lamp) put("lamp", p);
    for (auto& p : m.clear) put("clear", p);
    if (close) {
        SimpleMeshData rim = m.steering;
        if (rim.idx.empty()) CarBody::buildSteeringWheel(cab.wheelRadius, rim, kind);
        put("steering", rim, cab.wheelRot, cab.wheelHub);
        if (m.live.on) put("lever", m.lever, Quat::identity(), m.live.leverAt + m.live.leverSlot[2]);
    }
    for (int i = 0; i < WheelCount; ++i) {
        SimpleMeshData wheel;
        CarBody::buildCityWheel(s.tyre.radius, s.tyre.width, close, wheel, kind);
        put("wheel", wheel, wheelIsLeft(i) ? Quat::rotY(PI) : Quat::identity(), car.wheelRestLocal(i));
    }

    using L = CabinLive;
    auto sample = [&](L::Reads r, float lo, float hi) {
        switch (r) {
        case L::Reads::Kmh: return 72.f;
        case L::Reads::Mph: return 72.f / 1.609344f;
        case L::Reads::Coolant: return 88.f;
        case L::Reads::Fuel: return .7f;
        default: return lerpf(lo, hi, .45f);
        }
    };
    for (const auto& h : m.live.hands) {
        float a = h.reads == L::Reads::Hour12 ? CarBody::clockHandAngle(10.15f, 12.f) : h.reads == L::Reads::Minute ? CarBody::clockHandAngle(10.15f, 1.f) :
                  lerpf(h.sweepFrom, h.sweepTo, saturate((sample(h.reads, h.lo, h.hi) - h.lo) / (h.hi - h.lo)));
        put("live", m.needle, h.rot * Quat::rotZ(a), h.at, Vec3(h.width, h.length, 1), &h.tint);
    }
    auto glyph = [&](int code, const Vec3& at, const Quat& q, const Vec3& size, const Vec3& tint) {
        SimpleMeshData d;
        CarBody::buildDashGlyph(code, d);
        put("live", d, q, at, size, &tint);
    };
    for (const auto& t : m.live.texts) {
        const char* say = t.writes == L::Writes::Gear ? "3" : t.writes == L::Writes::Clock ? "1009" : t.writes == L::Writes::Kmh ? "72" :
                          t.writes == L::Writes::Mph ? "45" : t.writes == L::Writes::Rpm ? "3150" : t.writes == L::Writes::Coolant ? "88" :
                          t.writes == L::Writes::Percent ? "70" : "294";
        const int n = (int)std::strlen(say);
        for (int i = 0; i < n; ++i) {
            float x = ((float)i - .5f * (float)(n - 1)) * t.pitch;
            if (t.writes == L::Writes::Clock) x += (i < 2 ? -.18f : .18f) * t.pitch;
            glyph(say[i] - '0', t.at + rotate(t.rot, Vec3(x, 0, 0)), t.rot, Vec3(t.size, t.size, t.size), t.tint);
        }
    }
    for (const auto& l : m.live.lamps) glyph(12 + int(l.tells), l.at, l.rot, Vec3(l.size, l.size, l.size), Vec3(1, .44f, .06f));
    for (const auto& b : m.live.bars) for (int i = 0; i < b.count; ++i) {
        const float t = b.count > 1 ? (float)i / (float)(b.count - 1) : 0.f, at = lerpf(b.lo, b.hi, ((float)i + .5f) / (float)b.count);
        const Vec3 tint = sample(b.reads, b.lo, b.hi) < at ? b.off : at >= b.warnAt ? b.warn : b.tint;
        Vec3 p = lerp(b.from, b.to, t) - rotate(b.rot, Vec3(b.size.x, 0, 0));
        Quat q = b.rot;
        if (b.onWheel) { p = cab.wheelHub + rotate(cab.wheelRot, p); q = cab.wheelRot * q; }
        glyph(CarBody::kRpmBar, p, q, Vec3(2 * b.size.x, 2 * b.size.y, 1), tint);
    }

    FILE* f = nullptr;
    if (fopen_s(&f, argv[2], "wb") || !f) return 3;
    std::fprintf(f, "{\"ground\":%.5f,\"hip\":[%.5f,%.5f,%.5f],\"own\":%d,\"meshes\":[", -s.cgHeight, cab.hip.x, cab.hip.y, cab.hip.z, int(m.live.on));
    size_t tris = 0;
    for (size_t i = 0; i < g_out.size(); ++i) {
        tris += g_out[i].mesh.idx.size() / 3;
        std::fprintf(f, "%s[\"%s\",%zu,%zu]", i ? "," : "", g_out[i].name.c_str(), g_out[i].mesh.verts.size(), g_out[i].mesh.idx.size());
    }
    std::fprintf(f, "],\"views\":{");
    CabinFilm film(true, "");
    for (int v = 0; v < CabinFilm::Count; ++v, film.next()) {
        Vec3 e, a; float fov;
        film.look(car, cab.hip, e, a, fov);
        const Quat back = conjugate(car.rotation());
        e = rotate(back, e - car.position()); a = rotate(back, a - car.position());
        std::fprintf(f, "%s\"%s\":[%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f]", v ? "," : "", CabinFilm::name(v), e.x, e.y, e.z, a.x, a.y, a.z, fov);
    }
    std::fprintf(f, "}}\n");
    for (const auto& p : g_out) {
        for (const auto& v : p.mesh.verts) {
            const float row[11] = { v.pos.x, v.pos.y, v.pos.z, v.nrm.x, v.nrm.y, v.nrm.z, v.col.x, v.col.y, v.col.z, v.uv[0], v.uv[1] };
            std::fwrite(row, 4, 11, f);
        }
        std::fwrite(p.mesh.idx.data(), 4, p.mesh.idx.size(), f);
    }
    std::fclose(f);
    std::printf("%s: %zu triangles, own cabin %s\n", carName(kind), tris, m.live.on ? "yes" : "NO");
    return 0;
}
