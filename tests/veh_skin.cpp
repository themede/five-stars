// =============================================================================
//  veh_skin.cpp - models and pictures from a vehicle's folder (src/game/VehicleSkin.h).
//
//    * the template of every vehicle, read back as if it were its model: the
//      same triangles in the same places, the same colours and looks, nothing
//      to remark on;
//    * a node moved, turned, stretched and mirrored in the file stands where
//      glTF says it does, not where this engine's left hand would put it;
//    * folders: the slot's maps before the vehicle's before everybody's; what
//      material.txt says; a picture shades the part's colour or replaces it;
//    * what is wrong with a model is said: too big, past its room, open where
//      it should be shut, inside out, a picture that cannot be read;
//    * a model of two triangles folds as finely as a panel does;
//    * what is in assets/vehicles now has nothing wrong with it.
//
//  For whoever makes the models:
//    veh_skin.exe --template <vehicle> [slot]   assets/vehicles/<vehicle>/[<slot>/]template.glb
//    veh_skin.exe --check [vehicle]             what will not look right, and why
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /DUNICODE /D_UNICODE tests\veh_skin.cpp
//       src\game\VehicleSkin.cpp src\game\VehicleShell.cpp src\game\VehiclePanels.cpp src\game\PanelKit.cpp
//       src\vehicle\VehicleDef.cpp src\vehicle\VehicleFile.cpp src\phys\VehicleLattice.cpp src\phys\SkinBind.cpp
//       src\render\Gltf.cpp src\render\Json.cpp src\render\Surface.cpp
//       src\render\Renderer.cpp src\render\RtEffects.cpp src\gpu\RayScene.cpp src\render\ShaderUtil.cpp src\render\PostFX.cpp src\render\IBL.cpp
//       src\render\Textures.cpp src\render\SSAO.cpp src\render\Shadows.cpp src\render\Png.cpp
//       src\render\Jpeg.cpp src\gpu\Gfx.cpp src\gpu\Vk.cpp /I "%VULKAN_SDK%\Include"
//       /Fe:build\veh_skin.exe
// =============================================================================
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <string>
#include <vector>
#include "../src/game/VehicleSkin.h"
#include "../src/phys/VehicleLattice.h"
#include "../src/vehicle/VehicleFile.h"

using namespace pm;
namespace fs = std::filesystem;

static int g_fail = 0;
static void check(bool ok, const std::string& what, double got, const char* want) {
    std::printf("  %s  %-72s %-9.5g (%s)\n", ok ? "ok  " : "FAIL", what.c_str(), got, want);
    if (!ok) ++g_fail;
}

static const char* kAssets = "assets/vehicles";
static fs::path g_tmp;

static std::string fresh(const char* name) {
    const fs::path p = g_tmp / name;
    std::error_code ec;
    fs::remove_all(p, ec);
    fs::create_directories(p);
    return p.string();
}
static void put(const std::string& path, const std::string& text) {
    fs::create_directories(fs::path(path).parent_path());
    std::ofstream(path, std::ios::binary) << text;
}
static void copy(const std::string& from, const std::string& to) {
    fs::create_directories(fs::path(to).parent_path());
    fs::copy_file(from, to, fs::copy_options::overwrite_existing);
}
static bool said(const VehicleSkins& s, const std::string& vehicle, const std::string& what) {
    for (const std::string& n : s.notes(vehicle)) if (n.find(what) != std::string::npos) return true;
    return false;
}

// ---------------------------------------------------------------- templates --
struct Tri { Vec3 at, col; float area; ShellLook look; };
static std::vector<Tri> trianglesOf(const VehicleShell& s, int slot) {
    std::vector<Tri> out;
    for (int i = 0; i < s.pieceCount(); ++i) {
        const ShellPiece& p = s.piece(i);
        if (p.slot != slot) continue;
        const Mat4 m = s.matrix(i);
        for (size_t t = 0; t + 2 < p.mesh.idx.size(); t += 3) {
            const SimpleVertex &a = p.mesh.verts[p.mesh.idx[t]], &b = p.mesh.verts[p.mesh.idx[t + 1]], &c = p.mesh.verts[p.mesh.idx[t + 2]];
            const Vec3 x = transformPoint(m, a.pos), y = transformPoint(m, b.pos), z = transformPoint(m, c.pos);
            out.push_back({ (x + y + z) / 3.0f, a.col, 0.5f * length(cross(y - x, z - x)), p.look });
        }
    }
    return out;
}

static void testTemplates() {
    std::printf("[every vehicle's template, read back as its model]\n");
    const std::string root = fresh("templates");
    int notes = 0, missing = 0, repainted = 0, relooked = 0, lost = 0, extra = 0, slots = 0;
    double all = 0.0, away = 0.0;
    for (const std::string& name : vehicleNames()) {
        const VehicleDef d = vehicleDef(name);
        std::string err;
        // The whole of it in one file, and every other slot in a file of its own.
        const std::string one = root + "/one/" + name + "/" + name + ".glb";
        if (!writeSlotTemplate(d, "", one, err)) { check(false, err, 0, "written"); continue; }
        int k = 0;
        for (const VehicleSlot& s : vehicleSlots(d))
            if (++k % 2 && !writeSlotTemplate(d, s.name, root + "/each/" + name + "/" + s.name + "/model.glb", err)) check(false, err, 0, "written");
        // One nobody has touched yet is nobody's model.
        writeSlotTemplate(d, vehicleSlots(d)[1].name, root + "/each/" + name + "/" + vehicleSlots(d)[1].name + "/template.glb", err);
        for (const char* how : { "/one", "/each" }) {
            VehicleSkins skins;
            skins.load(d, root + how);
            for (const std::string& n : skins.notes(name)) { if (notes++ < 5) std::printf("        %s\n", n.c_str()); }
            VehicleShell plain, made;
            // In a colour the template was not made in: "paint" is the vehicle's.
            const Vec3 paint(0.05f, 0.42f, 0.11f);
            plain.build(d, paint);
            made.build(d, paint);
            skins.dress(made);
            const int want = !std::strcmp(how, "/one") ? (int)plain.slots().size() : ((int)plain.slots().size() + 1) / 2;
            if (skins.modelsOf(name) != want) ++missing;
            for (size_t s = 0; s < plain.slots().size(); ++s) {
                bool model = false;
                for (int i = 0; i < made.pieceCount(); ++i) model = model || (made.piece(i).slot == (int)s && made.piece(i).model);
                if (!model) continue;
                ++slots;
                const std::vector<Tri> a = trianglesOf(plain, (int)s);
                std::vector<Tri> b = trianglesOf(made, (int)s);
                if (b.size() != a.size()) extra += (int)b.size() - (int)a.size();
                for (const Tri& t : a) {
                    all += t.area;
                    size_t best = 0;
                    float d2 = 1e9f;
                    for (size_t i = 0; i < b.size(); ++i) {
                        const float e = lengthSq(b[i].at - t.at) + sq(b[i].area - t.area);
                        if (e < d2) { d2 = e; best = i; }
                    }
                    if (d2 > 1.0e-8f) { ++lost; continue; }
                    away = std::max(away, (double)length(b[best].at - t.at));
                    if (length(b[best].col - t.col) > 0.002f) ++repainted;
                    if (b[best].look != t.look) ++relooked;
                    b[best] = b.back();
                    b.pop_back();
                }
            }
        }
    }
    std::printf("        %d slots, %.0f m2 of panels\n", slots, all);
    check(notes == 0, "remarks on a template taken for a model", notes, "0");
    check(missing == 0, "vehicles with slots left out", missing, "0");
    check(slots > 700 && lost == 0, "triangles of the panels not in the model", lost, "0");
    check(extra == 0, "triangles in the model that no panel has", extra, "0");
    check(away < 5.0e-5, "furthest one has moved, m", away, "< 0.00005");
    check(repainted == 0, "of another colour", repainted, "0");
    check(relooked == 0, "of another look", relooked, "0");
}

// ------------------------------------------------------------------- a file --
// A box between lo and hi in the file's own axes (glTF: +X, +Y up, -Z ahead),
// under whatever nodes; `prims` boxes in a row, each with its material.
struct Box { Vec3 lo, hi; int material; float in = 1.0f; };
static void writeFile(const std::string& path, const std::string& nodes, const std::vector<Box>& boxes, const std::string& materials, const std::string& more = "") {
    std::vector<float> f;
    std::string views, acc, prims;
    size_t at = 0;
    int k = 0;
    for (const Box& b : boxes) {
        const size_t p0 = f.size();
        std::vector<float> n, uv;
        for (int ax = 0; ax < 3; ++ax) for (int s = 0; s < 2; ++s) {
            const int u = (ax + 1) % 3, v = (ax + 2) % 3;
            float q[4][3];
            for (int c = 0; c < 4; ++c) {
                const int cu = (c == 1 || c == 2) ? 1 : 0, cv = c >= 2 ? 1 : 0;
                const float lo[3] = { b.lo.x, b.lo.y, b.lo.z }, hi[3] = { b.hi.x, b.hi.y, b.hi.z };
                q[c][ax] = s ? hi[ax] : lo[ax]; q[c][u] = cu ? hi[u] : lo[u]; q[c][v] = cv ? hi[v] : lo[v];
            }
            const int order[2][6] = { { 0, 2, 1, 0, 3, 2 }, { 0, 1, 2, 0, 2, 3 } };
            for (int i : order[s]) {
                for (int c = 0; c < 3; ++c) { f.push_back(q[i][c]); n.push_back(c == ax ? (s ? b.in : -b.in) : 0.0f); }
                uv.push_back(i == 1 || i == 2 ? 1.0f : 0.0f); uv.push_back(i >= 2 ? 1.0f : 0.0f);
            }
        }
        const size_t bytes = (f.size() - p0) * 4;
        f.insert(f.end(), n.begin(), n.end());
        f.insert(f.end(), uv.begin(), uv.end());
        char t[700];
        std::snprintf(t, sizeof t, "%s{\"buffer\":0,\"byteOffset\":%zu,\"byteLength\":%zu},{\"buffer\":0,\"byteOffset\":%zu,\"byteLength\":%zu},{\"buffer\":0,\"byteOffset\":%zu,\"byteLength\":%zu}",
                      k ? "," : "", at, bytes, at + bytes, bytes, at + 2 * bytes, uv.size() * 4);
        views += t;
        std::snprintf(t, sizeof t, "%s{\"bufferView\":%d,\"componentType\":5126,\"count\":36,\"type\":\"VEC3\"},{\"bufferView\":%d,\"componentType\":5126,\"count\":36,\"type\":\"VEC3\"},{\"bufferView\":%d,\"componentType\":5126,\"count\":36,\"type\":\"VEC2\"}", k ? "," : "", 3 * k, 3 * k + 1, 3 * k + 2);
        acc += t;
        std::snprintf(t, sizeof t, "%s{\"attributes\":{\"POSITION\":%d,\"NORMAL\":%d,\"TEXCOORD_0\":%d},\"material\":%d}", k ? "," : "", 3 * k, 3 * k + 1, 3 * k + 2, b.material);
        prims += t;
        at = f.size() * 4;
        ++k;
    }
    const fs::path p(path);
    fs::create_directories(p.parent_path());
    const std::string bin = p.stem().string() + ".bin";
    std::ofstream(p.parent_path() / bin, std::ios::binary).write((const char*)f.data(), (std::streamsize)(f.size() * 4));
    put(path, "{\"asset\":{\"version\":\"2.0\"},\"scene\":0,\"scenes\":[{\"nodes\":[0]}],\"nodes\":[" + nodes + "],\"meshes\":[{\"name\":\"m\",\"primitives\":[" + prims + "]}],\"materials\":[" + materials +
              "],\"buffers\":[{\"uri\":\"" + bin + "\",\"byteLength\":" + std::to_string(at) + "}],\"bufferViews\":[" + views + "],\"accessors\":[" + acc + "]" + more + "}");
}

// Where a slot's things stand in the def's axes, and which way they face.
static void seen(const VehicleShell& s, int slot, std::vector<Vec3>& pos, std::vector<Vec3>* nrm = nullptr) {
    for (int i = 0; i < s.pieceCount(); ++i) {
        if (s.piece(i).slot != slot) continue;
        const Mat4 m = s.matrix(i);
        for (const SimpleVertex& v : s.verts(i)) {
            pos.push_back(transformPoint(m, v.pos) + s.def().totalCg());
            if (nrm) nrm->push_back(normalizeSafe(transformPoint(m, v.nrm) - transformPoint(m, Vec3()), Vec3()));
        }
    }
}

static void testNodes() {
    std::printf("[nodes moved, turned, stretched and mirrored in the file]\n");
    const std::string root = fresh("nodes");
    const VehicleDef d = vehicleDef("hatch");
    const char* mat = "{\"name\":\"steel\"}";
    // A nose block 2 m ahead of the vehicle's middle, a little to the right:
    // ahead is -Z in the file. Then a quarter turn to the left about Y.
    struct Case { const char* name; const char* nodes; std::function<Vec3(const Vec3&)> at; };
    const float c = std::cos(0.5f), s = std::sin(0.5f);
    char turned[400];
    std::snprintf(turned, sizeof turned, "{\"name\":\"up\",\"children\":[1],\"translation\":[0.1,0.6,-1.7],\"rotation\":[0,%.8f,0,%.8f]},{\"name\":\"hood\",\"mesh\":0,\"translation\":[0,0.05,-0.2]}", std::sin(0.25f), std::cos(0.25f));
    const std::vector<Case> cases = {
        { "moved", "{\"name\":\"hood\",\"mesh\":0,\"translation\":[0.1,0.7,-1.5]}", [](const Vec3& p) { return p + Vec3(0.1f, 0.7f, -1.5f); } },
        { "turned", turned, [=](const Vec3& p) { const Vec3 q = p + Vec3(0, 0.05f, -0.2f); return Vec3(c * q.x + s * q.z, q.y, -s * q.x + c * q.z) + Vec3(0.1f, 0.6f, -1.7f); } },
        { "stretched and mirrored", "{\"name\":\"hood.001\",\"mesh\":0,\"translation\":[0.1,0.7,-1.5],\"scale\":[-1.5,0.5,2]}", [](const Vec3& p) { return p * Vec3(-1.5f, 0.5f, 2.0f) + Vec3(0.1f, 0.7f, -1.5f); } },
    };
    const Box b = { Vec3(-0.30f, -0.04f, -0.20f), Vec3(0.40f, 0.06f, 0.10f), 0 };
    for (size_t i = 0; i < cases.size(); ++i) {
        const std::string home = root + "/" + std::to_string(i);
        writeFile(home + "/hatch/hatch.gltf", cases[i].nodes, { b }, mat);
        VehicleSkins skins;
        skins.load(d, home);
        VehicleShell sh;
        sh.build(d, Vec3(1, 1, 1));
        skins.dress(sh);
        std::vector<Vec3> got, nrm;
        seen(sh, sh.slot("hood"), got, &nrm);
        Vec3 mid;
        for (const Vec3& p : got) mid += p * (1.0f / (float)std::max<size_t>(got.size(), 1));
        float off = 1.0e9f;
        if (!got.empty()) off = 0.0f;
        // Every corner of the box is where glTF puts it, and nothing is anywhere else.
        for (int k = 0; k < 8; ++k) {
            const Vec3 g = cases[i].at(Vec3(k & 1 ? b.hi.x : b.lo.x, k & 2 ? b.hi.y : b.lo.y, k & 4 ? b.hi.z : b.lo.z)), want(g.x, g.y, -g.z);
            float near_ = 1.0e9f;
            for (const Vec3& p : got) near_ = std::min(near_, length(p - want));
            off = std::max(off, near_);
        }
        int in = 0;
        for (size_t k = 0; k < got.size(); ++k) if (dot(got[k] - mid, nrm[k]) <= 0.0f) ++in;
        int wound = 0;
        for (int k = 0; k < sh.pieceCount(); ++k) if (sh.piece(k).slot == sh.slot("hood")) {
            const SimpleMeshData& m = sh.piece(k).mesh;
            for (size_t t = 0; t + 2 < m.idx.size(); t += 3)
                if (dot(cross(m.verts[m.idx[t + 1]].pos - m.verts[m.idx[t]].pos, m.verts[m.idx[t + 2]].pos - m.verts[m.idx[t]].pos), m.verts[m.idx[t]].nrm) <= 0.0f) ++wound;
        }
        check(off < 1.0e-4f, std::string(cases[i].name) + ": a corner off its place, m", off, "< 0.0001");
        check(!got.empty() && in == 0 && wound == 0, std::string(cases[i].name) + ": faces turned in", in + wound, "0");
    }
}

// ----------------------------------------------------------------- pictures --
static const char* kPalette = "assets/cars/Textures/colormap.png";
static const ShellPiece* pieceOf(const VehicleShell& s, const char* slot, ShellLook look) {
    for (int i = 0; i < s.pieceCount(); ++i) if (s.piece(i).slot == s.slot(slot) && s.piece(i).look == look) return &s.piece(i);
    return nullptr;
}

static void testFolders() {
    std::printf("[maps from folders: whose, how big, in whose colour]\n");
    const std::string root = fresh("folders"), v = root + "/hatch";
    const VehicleDef d = vehicleDef("hatch");
    copy(kPalette, root + "/rubber/Tyre_Color.png");
    copy(kPalette, root + "/paint/All_Color.png");
    copy(kPalette, v + "/paint/Hatch_Color.png");
    put(v + "/paint/material.txt", "metres 0.5   # a coin is this big\nroughness 0.2\n");
    copy(kPalette, v + "/door_fl/paint/Door_Color.png");
    put(v + "/door_fl/paint/material.txt", "own\nmetres 2\nmetallic 0.25\n");
    put(v + "/metal/material.txt", "roughness 0.77\n");
    VehicleSkins skins;
    check(skins.load(d, root), "a folder with something in it", 1, "1");
    VehicleShell plain, s;
    const Vec3 paint(0.3f, 0.1f, 0.2f);
    plain.build(d, paint);
    s.build(d, paint);
    skins.dress(s);
    const ShellPiece *hood = pieceOf(s, "hood", ShellLook::Paint), *door = pieceOf(s, "door_fl", ShellLook::Paint), *tyre = pieceOf(s, "wheel_0", ShellLook::Rubber), *rim = pieceOf(s, "wheel_0", ShellLook::Metal);
    const ShellPiece *hood0 = pieceOf(plain, "hood", ShellLook::Paint), *door0 = pieceOf(plain, "door_fl", ShellLook::Paint);
    if (!hood || !door || !tyre || !rim) { check(false, "pieces to look at", 0, "all"); return; }
    check(hood->surface && door->surface && tyre->surface && hood->surface != door->surface && hood->surface != tyre->surface, "the slot's own, the vehicle's, everybody's: three sets", skins.pictureCount(), "distinct");
    check(!rim->surface && rim->material.roughness == 0.77f && rim->material.metallic > 0.5f, "a material.txt with no maps changes what it names", rim->material.roughness, "0.77");
    check(hood->material.roughness == 0.2f && door->material.metallic == 0.25f, "roughness and metallic as written", hood->material.roughness, "0.2, 0.25");
    // How many times the picture repeats over a metre of the panel.
    auto rate = [](const ShellPiece* p, const ShellPiece* q, float tiles) {
        double a = 0, b = 0;
        for (size_t i = 0; i < p->mesh.verts.size(); ++i) { a += std::fabs(p->mesh.verts[i].uv[0]); b += std::fabs(q->mesh.verts[i].uv[0]); }
        return (float)(a / b) * tiles;
    };
    // By its own UVs where it shows its colours, 4 to a UV where it shades (VehicleSkin.cpp).
    check(std::fabs(rate(hood, hood0, 4.0f) - 2.0f) < 0.01f, "0.5 m wide: pictures to a metre", rate(hood, hood0, 4.0f), "2");
    check(std::fabs(rate(door, door0, 1.0f) - 0.5f) < 0.01f, "2 m wide: pictures to a metre", rate(door, door0, 1.0f), "0.5");
    // A panel put back wears the same.
    s.put("door_fl", { ShellModel() });
    s.put("door_fl", {});
    door = pieceOf(s, "door_fl", ShellLook::Paint);
    check(door && door->surface && std::fabs(rate(door, door0, 1.0f) - 0.5f) < 0.01f, "a panel put back wears what it wore", door ? rate(door, door0, 1.0f) : 0, "0.5");
    check(skins.notes("hatch").empty(), "remarks", (double)skins.notes("hatch").size(), "0");
    VehicleSkins none;
    check(!none.load(vehicleDef("bus"), root + "/nowhere"), "a vehicle nobody made anything for", 0, "0");
}

static void testMaterials() {
    std::printf("[a model's own materials]\n");
    const std::string root = fresh("materials"), at = root + "/hatch/hood/";
    const VehicleDef d = vehicleDef("hatch");
    copy(kPalette, at + "look here.png");
    copy(kPalette, at + "bump_normal.png");
    copy(kPalette, at + "carbon/Carbon_Color.png");
    copy(kPalette, at + "carbon/Carbon_NormalGL.png");
    const VehicleSlot sl = vehicleSlots(d)[(size_t)d.part("hood")];
    // One lid of six strips, a material each.
    std::vector<Box> strips;
    for (int k = 0; k < 6; ++k) strips.push_back({ Vec3(lerpf(sl.lo.x, sl.hi.x, k / 6.0f), sl.lo.y, -sl.hi.z), Vec3(lerpf(sl.lo.x, sl.hi.x, (k + 1) / 6.0f), sl.hi.y, -sl.lo.z), k });
    writeFile(at + "hood.gltf", "{\"name\":\"anything\",\"mesh\":0}", strips,
              "{\"name\":\"Paint.003\",\"pbrMetallicRoughness\":{\"baseColorFactor\":[0.1,0.9,0.1,1]}},"
              "{\"name\":\"paint_stripe\",\"pbrMetallicRoughness\":{\"baseColorFactor\":[0.9,0.8,0.7,1]}},"
              "{\"name\":\"decal\",\"pbrMetallicRoughness\":{\"baseColorTexture\":{\"index\":0},\"roughnessFactor\":0.35,\"metallicFactor\":0},\"normalTexture\":{\"index\":1}},"
              "{\"name\":\"carbon\"},"
              "{\"name\":\"plain\",\"pbrMetallicRoughness\":{\"baseColorFactor\":[0.2,0.3,0.4,1],\"metallicFactor\":0,\"roughnessFactor\":0.9}},"
              "{\"name\":\"photo\",\"pbrMetallicRoughness\":{\"baseColorTexture\":{\"index\":2}}}",
              ",\"textures\":[{\"source\":0},{\"source\":1},{\"source\":2}],\"images\":[{\"uri\":\"look%20here.png\"},{\"uri\":\"bump_normal.png\"},{\"uri\":\"gone.jpg\"}]");
    VehicleSkins skins;
    skins.load(d, root);
    VehicleShell s;
    const Vec3 paint(0.3f, 0.1f, 0.2f);
    s.build(d, paint);
    skins.dress(s);
    std::vector<const ShellPiece*> p;
    for (int i = 0; i < s.pieceCount(); ++i) if (s.piece(i).slot == s.slot("hood")) p.push_back(&s.piece(i));
    if (p.size() != 6) { check(false, "six materials, so many pieces", (double)p.size(), "6"); for (const std::string& n : skins.notes("hatch")) std::printf("        %s\n", n.c_str()); return; }
    auto col = [&](int i) { return p[(size_t)i]->mesh.verts[0].col; };
    check(p[0]->look == ShellLook::Paint && length(col(0) - paint) < 1e-5f, "\"Paint.003\" is in the vehicle's colour", length(col(0) - paint), "0");
    check(p[1]->look == ShellLook::Paint && length(col(1) - Vec3(0.9f, 0.8f, 0.7f)) < 1e-4f, "\"paint_stripe\" is paint in the file's", col(1).x, "0.9");
    check(p[2]->look == ShellLook::Count && p[2]->surface && p[2]->material.roughness == 0.35f, "its own picture, its own roughness", p[2]->material.roughness, "0.35");
    check(p[3]->surface && p[3]->surface != p[2]->surface, "maps in a folder by the material's name", p[3]->surface ? 1 : 0, "1");
    check(!p[4]->surface && length(col(4) - Vec3(0.2f, 0.3f, 0.4f)) < 1e-4f && p[4]->material.roughness == 0.9f, "a colour alone", p[4]->material.roughness, "0.9");
    check(!p[5]->surface && said(skins, "hatch", "picture of \"photo\""), "a picture that cannot be read is said so", 1, "1");
    float lo = 1e9f, hi = -1e9f;
    for (const SimpleVertex& v : p[2]->mesh.verts) { lo = std::min(lo, v.uv[0]); hi = std::max(hi, v.uv[0]); }
    check(lo == 0.0f && hi == 1.0f, "its own unwrap is left alone, u to", hi, "1");
    check(skins.notes("hatch").size() == 1, "remarks", (double)skins.notes("hatch").size(), "1");
}

// ------------------------------------------------------------------ remarks --
static void testRemarks() {
    std::printf("[what is wrong is said]\n");
    const VehicleDef d = vehicleDef("hatch");
    const VehicleSlot sl = vehicleSlots(d)[(size_t)d.part("hood")];
    const Vec3 lo(sl.lo.x, sl.lo.y, -sl.hi.z), hi(sl.hi.x, sl.hi.y, -sl.lo.z), mid = (lo + hi) * 0.5f;
    const std::string node = "{\"name\":\"hood\",\"mesh\":0}", mat = "{\"name\":\"paint\"}";
    struct Case { const char* what; const char* says; Box b; };
    const Case cases[] = {
        { "as it should be", "", { lo, hi, 0 } },
        { "in centimetres", "times the size", { lo * 100.0f, hi * 100.0f, 0 } },
        { "15 cm too long", "cm past its room, front", { lo + Vec3(0, 0, -0.15f), hi, 0 } },
        { "half as wide", "from the top it hides", { Vec3(mid.x, lo.y, lo.z), hi, 0 } },
        { "inside out", "inside out", { lo, hi, 0, -1.0f } },
    };
    for (const Case& c : cases) {
        const std::string root = fresh("remarks");
        writeFile(root + "/hatch/hood/hood.gltf", node, { c.b }, mat);
        VehicleSkins skins;
        skins.load(d, root);
        const bool ok = *c.says ? said(skins, "hatch", c.says) : skins.notes("hatch").empty();
        check(ok, std::string("a bonnet ") + c.what, (double)skins.notes("hatch").size(), *c.says ? c.says : "nothing");
        if (!ok) for (const std::string& n : skins.notes("hatch")) std::printf("        %s\n", n.c_str());
    }
    const std::string root = fresh("remarks");
    writeFile(root + "/hatch/hatch.gltf", "{\"name\":\"bonnet\",\"mesh\":0}", { { lo, hi, 0 } }, mat);
    writeFile(root + "/hatch/hod/hod.gltf", node, { { lo, hi, 0 } }, mat);
    put(root + "/hatch/hood/hood.gltf", "not at all glTF");
    copy(kPalette, root + "/hatch/paint/A_Color.png");
    copy("assets/character/eye/iris.png", root + "/hatch/paint/A_NormalDX.png");
    put(root + "/hatch/trim/material.txt", "shine 5\n");
    put(root + "/hatch/glass/readme.txt", "later");
    VehicleSkins skins;
    skins.load(d, root);
    for (const char* says : { "under no node with a slot's name", "no such slot", "hood.gltf: ", "the maps beside it", "\"shine 5\" says nothing", "neither maps nor" })
        check(said(skins, "hatch", says), "said", 1, says);
    VehicleShell s;
    s.build(d, Vec3(1, 1, 1));
    const int before = s.pieceCount();
    skins.dress(s);
    check(s.pieceCount() == before, "and the panels stay, pieces", s.pieceCount(), "as many");
}

// -------------------------------------------------------------------- folds --
// Two triangles a side, over a bonnet whose nodes have been pushed in: it has
// to come out where the plain panel's metal is, not span the dent.
static void testFolds() {
    std::printf("[a model of twelve triangles on a bent lattice]\n");
    const std::string root = fresh("folds");
    const VehicleDef d = vehicleDef("hatch");
    const VehicleSlot sl = vehicleSlots(d)[(size_t)d.part("hood")];
    writeFile(root + "/hatch/hood/hood.gltf", "{\"name\":\"hood\",\"mesh\":0}", { { Vec3(sl.lo.x, sl.lo.y, -sl.hi.z), Vec3(sl.hi.x, sl.hi.y, -sl.lo.z), 0 } }, "{\"name\":\"paint\"}");
    VehicleSkins skins;
    skins.load(d, root);
    SoftBody b;
    CarLattice lat;
    if (!buildVehicleLattice(d, b, lat)) { check(false, "a lattice", 0, "1"); return; }
    VehicleShell s;
    s.build(d, Vec3(1, 1, 1));
    s.bind(b, lat, b.x);
    skins.dress(s);
    std::vector<Vec3> x = b.x;
    for (Vec3& p : x) if (p.z > 0.8f && std::fabs(p.x) < 0.35f) p += Vec3(0, -0.10f, -0.25f);
    for (int f = 0; f < 12; ++f) s.pose(x);
    float longest = 0.0f, gap = 0.0f;
    int tris = 0;
    for (int i = 0; i < s.pieceCount(); ++i) {
        if (s.piece(i).slot != s.slot("hood")) continue;
        const std::vector<uint32_t>& idx = s.piece(i).mesh.idx;
        const std::vector<SimpleVertex>&v = s.verts(i), &v0 = s.piece(i).mesh.verts;
        tris += (int)idx.size() / 3;
        for (size_t t = 0; t + 2 < idx.size(); t += 3) for (int e = 0; e < 3; ++e) longest = std::max(longest, length(v0[idx[t + (size_t)e]].pos - v0[idx[t + (size_t)(e + 1) % 3]].pos));
        // Vertices of one place, parted for their pictures, stay one place.
        for (size_t a = 0; a < v.size(); ++a) for (size_t c = a + 1; c < v.size(); ++c)
            if (lengthSq(v0[a].pos - v0[c].pos) < 1.0e-10f) gap = std::max(gap, length(v[a].pos - v[c].pos));
    }
    check(tris > 40 && longest <= 1.5f * panelCell(d) + 1e-5f, "cut up until no edge is longer than, m", longest, "0.45");
    check(gap < 1.0e-5f, "opened along a seam by, m", gap, "0");
}

// ------------------------------------------------------------------- assets --
static int remarks(const std::string& only) {
    int n = 0;
    VehicleSkins skins;
    bool any = only.empty();
    for (const std::string& name : allVehicleNames(kAssets)) {
        if (!only.empty() && name != only) continue;
        any = true;
        std::string err;
        const VehicleDef d = vehicleNamed(name, err, kAssets);
        if (d.axles.empty()) { std::printf("        %s\n", err.c_str()); ++n; continue; }
        skins.load(d, kAssets);
        std::printf("        %-13s %2d models, %d looks with maps or a material\n", name.c_str(), skins.modelsOf(name), skins.coatsOf(name));
        for (const std::string& s : skins.notes(name)) { std::printf("          %s\n", s.c_str()); ++n; }
    }
    if (!any) { std::printf("        no vehicle \"%s\"\n", only.c_str()); ++n; }
    return n;
}

int main(int argc, char** argv) {
    if (argc > 2 && !std::strcmp(argv[1], "--template")) {
        const std::string slot = argc > 3 ? argv[3] : "", path = std::string(kAssets) + "/" + argv[2] + "/" + (slot.empty() ? "" : slot + "/") + "template.glb";
        std::string err;
        const VehicleDef d = vehicleNamed(argv[2], err, kAssets);
        if (!d.axles.empty() && writeSlotTemplate(d, slot, path, err)) { std::printf("%s\n", path.c_str()); return 0; }
        std::printf("%s\n", err.c_str());
        return 1;
    }
    if (argc > 1 && !std::strcmp(argv[1], "--check")) return remarks(argc > 2 ? argv[2] : "") ? 1 : 0;
    g_tmp = fs::temp_directory_path() / ("pm_veh_skin_" + std::to_string((unsigned long long)std::hash<std::string>()(fs::current_path().string())));
    testTemplates();
    testNodes();
    testFolders();
    testMaterials();
    testRemarks();
    testFolds();
    std::printf("[what is in %s]\n", kAssets);
    const int n = remarks("");
    check(n == 0, "remarks on it", n, "0");
    std::error_code ec;
    fs::remove_all(g_tmp, ec);
    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (0 failures)\n", g_fail);
    return g_fail ? 1 : 0;
}
