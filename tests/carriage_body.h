// =============================================================================
//  carriage_body.h - a body of forge/lib/anatomy in a file: written by
//  carriage_bake.cpp, worn by carriage_test.cpp and carriage_view.cpp.
// =============================================================================
#pragma once
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
#include "../src/core/Math.h"

namespace pm {

struct BakedVert { Vec3 pos, nrm; uint8_t bone[4] = { 0, 0, 0, 0 }, weight[4] = { 0, 0, 0, 0 }; };

struct BakedBody {
    std::vector<BakedVert> verts;            // bind pose of the 1.79 m rig
    std::vector<uint32_t>  tris;
    uint32_t skin = 0;                       // the first so many are skin, the rest eyes

    bool save(const std::string& path) const {
        FILE* f = nullptr;
        if (fopen_s(&f, path.c_str(), "wb") || !f) return false;
        const uint32_t head[4] = { 0x59444f42u, (uint32_t)verts.size(), (uint32_t)tris.size(), skin };
        bool ok = std::fwrite(head, sizeof head, 1, f) == 1;
        ok = ok && std::fwrite(verts.data(), sizeof(BakedVert), verts.size(), f) == verts.size();
        ok = ok && std::fwrite(tris.data(), 4, tris.size(), f) == tris.size();
        std::fclose(f);
        return ok;
    }
    bool load(const std::string& path) {
        FILE* f = nullptr;
        if (fopen_s(&f, path.c_str(), "rb") || !f) return false;
        uint32_t head[4] = {};
        bool ok = std::fread(head, sizeof head, 1, f) == 1 && head[0] == 0x59444f42u && head[1] < 1000000 && head[2] < 6000000;
        if (ok) {
            verts.resize(head[1]); tris.resize(head[2]); skin = head[3];
            ok = std::fread(verts.data(), sizeof(BakedVert), verts.size(), f) == verts.size() &&
                 std::fread(tris.data(), 4, tris.size(), f) == tris.size();
        }
        std::fclose(f);
        return ok;
    }
};

inline std::string bodyFile(int figure, bool female, float age) {
    return std::to_string(figure) + (female ? "_w_" : "_m_") + std::to_string((int)age) + ".body";
}

} // namespace pm
