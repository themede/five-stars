// =============================================================================
//  VehicleSkin.cpp - see VehicleSkin.h.
// =============================================================================
#include "VehicleSkin.h"
#include "PanelKit.h"
#include "../render/Gltf.h"
#include "../render/Json.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>

namespace pm {

namespace fs = std::filesystem;

namespace {

const char* const kLooks[(int)ShellLook::Count] = { "paint", "trim", "metal", "glass", "rubber", "lens", "cloth" };

std::string lowered(std::string s) {
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}
// A modelling tool numbers what has the same name: "door_fl.001".
std::string unnumbered(const std::string& s) {
    const size_t dot = s.find_last_of('.');
    if (dot == std::string::npos || dot + 1 == s.size()) return s;
    for (size_t i = dot + 1; i < s.size(); ++i) if (!std::isdigit((unsigned char)s[i])) return s;
    return s.substr(0, dot);
}
bool isModel(const fs::path& p) {
    const std::string e = lowered(p.extension().string());
    return (e == ".glb" || e == ".gltf") && lowered(p.stem().string()) != "template";
}

} // namespace

const char* shellLookName(ShellLook look) { return look == ShellLook::Count ? "" : kLooks[(int)look]; }

ShellLook shellLookOf(const std::string& material) {
    const std::string s = lowered(material.substr(0, material.find_first_of("._- ")));
    for (int i = 0; i < (int)ShellLook::Count; ++i) if (s == kLooks[i]) return (ShellLook)i;
    return ShellLook::Count;
}

// ----------------------------------------------------------------- meshes ---
namespace {

// Metres on every face, the way the panels have them: along the axis it faces
// most. Where that changes the vertices part, and the picture with them.
void boxUv(SimpleMeshData& m) {
    std::map<std::pair<uint32_t, int>, uint32_t> made;
    std::vector<SimpleVertex> out;
    for (size_t t = 0; t + 2 < m.idx.size(); t += 3) {
        const Vec3 n = m.verts[m.idx[t]].nrm + m.verts[m.idx[t + 1]].nrm + m.verts[m.idx[t + 2]].nrm;
        const float x = std::fabs(n.x), y = std::fabs(n.y), z = std::fabs(n.z);
        const int side = x >= y && x >= z ? (n.x < 0 ? 0 : 1) : y >= z ? (n.y < 0 ? 2 : 3) : (n.z < 0 ? 4 : 5);
        for (int k = 0; k < 3; ++k) {
            uint32_t& i = m.idx[t + (size_t)k];
            const auto at = made.emplace(std::make_pair(i, side), (uint32_t)out.size());
            if (at.second) {
                SimpleVertex v = m.verts[i];
                const Vec3& p = v.pos;
                // u to the right and v down, seen from outside.
                v.uv[0] = side == 0 ? -p.z : side == 1 ? p.z : side == 5 ? -p.x : p.x;
                v.uv[1] = side == 2 ? p.z : side == 3 ? -p.z : -p.y;
                out.push_back(v);
            }
            i = at.first->second;
        }
    }
    m.verts.swap(out);
}

// A mesh bends at its vertices and nowhere else. Every edge longer than this is
// halved until none is, on both sides of it alike, so no gaps open.
void refine(SimpleMeshData& m, float longest) {
    for (int pass = 0; pass < 10 && m.idx.size() < 600000; ++pass) {
        std::map<std::pair<uint32_t, uint32_t>, uint32_t> half;
        std::vector<uint32_t> out;
        out.reserve(m.idx.size() * 2);
        for (size_t t = 0; t + 2 < m.idx.size(); t += 3) {
            const uint32_t v[3] = { m.idx[t], m.idx[t + 1], m.idx[t + 2] };
            uint32_t mid[3];
            int cut = 0;
            for (int e = 0; e < 3; ++e) {
                const uint32_t a = v[e], b = v[(e + 1) % 3];
                mid[e] = UINT32_MAX;
                if (length(m.verts[b].pos - m.verts[a].pos) <= longest) continue;
                const auto at = half.emplace(std::minmax(a, b), (uint32_t)m.verts.size());
                if (at.second) {
                    SimpleVertex x = m.verts[a];
                    const SimpleVertex& y = m.verts[b];
                    x.pos = (x.pos + y.pos) * 0.5f;
                    x.nrm = normalizeSafe(x.nrm + y.nrm, x.nrm);
                    x.col = (x.col + y.col) * 0.5f;
                    x.uv[0] = 0.5f * (x.uv[0] + y.uv[0]); x.uv[1] = 0.5f * (x.uv[1] + y.uv[1]);
                    m.verts.push_back(x);
                }
                mid[e] = at.first->second;
                ++cut;
            }
            auto tri = [&](uint32_t a, uint32_t b, uint32_t c) { out.push_back(a); out.push_back(b); out.push_back(c); };
            if (cut == 0) { tri(v[0], v[1], v[2]); continue; }
            if (cut == 3) { tri(v[0], mid[0], mid[2]); tri(mid[0], v[1], mid[1]); tri(mid[2], mid[1], v[2]); tri(mid[0], mid[1], mid[2]); continue; }
            // Turned so that the first edge is cut, and with two the last is not.
            int r = 0;
            while (mid[r] == UINT32_MAX || (cut == 2 && mid[(r + 1) % 3] == UINT32_MAX)) ++r;
            const uint32_t a = v[r], b = v[(r + 1) % 3], c = v[(r + 2) % 3], ab = mid[r], bc = mid[(r + 1) % 3];
            if (cut == 1) { tri(a, ab, c); tri(ab, b, c); }
            else { tri(ab, b, bc); tri(a, ab, bc); tri(a, bc, c); }
        }
        const bool done = out.size() == m.idx.size();
        m.idx.swap(out);
        if (done) return;
    }
}

bool folds(const VehicleDef& d, const VehicleSlot& s) {
    if (s.part < 0) return false;
    const PartKind k = d.parts[(size_t)s.part].kind;
    return k != PartKind::Engine && k != PartKind::Gearbox && k != PartKind::Seat;
}

// The plain panel of a slot, in the slot's axes.
std::vector<PanelMesh> plainOf(const VehicleDef& d, const VehicleSlot& s, const Vec3& paint) {
    if (s.wheel >= 0) return plainWheel(d, s.wheel);
    std::vector<PanelMesh> out = plainPart(d, s.part, paint);
    const Quat q = conjugate(s.rot);
    for (PanelMesh& m : out) for (SimpleVertex& v : m.mesh.verts) { v.pos = rotate(q, v.pos - s.origin); v.nrm = rotate(q, v.nrm); }
    return out;
}

} // namespace

// --------------------------------------------------------------- the check ---
namespace {

struct Bounds {
    Vec3 lo = Vec3(1.0e9f, 1.0e9f, 1.0e9f), hi = Vec3(-1.0e9f, -1.0e9f, -1.0e9f);
    void add(const Vec3& p) {
        lo = Vec3(std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z));
        hi = Vec3(std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z));
    }
};

// What can be seen of a mesh along an axis, as cells of a grid: only what faces
// that way, for the back of a surface is not drawn.
struct Mask {
    static constexpr int kN = 96;
    int axis; float sign, a0, b0, cell;
    std::vector<uint8_t> on, back;        // seen; the outermost thing there has its back to us
    std::vector<float> top;
    Mask(int ax, float s, const Bounds& b) : axis(ax), sign(s), on(kN * kN, 0), back(kN * kN, 0), top(kN * kN, -1.0e9f) {
        a0 = u(b.lo); b0 = v(b.lo);
        cell = std::max(std::max(u(b.hi) - a0, v(b.hi) - b0) / kN, 1.0e-4f);
    }
    float u(const Vec3& p) const { return axis == 0 ? p.z : p.x; }
    float v(const Vec3& p) const { return axis == 1 ? p.z : p.y; }
    float along(const Vec3& p) const { return sign * (axis == 0 ? p.x : axis == 1 ? p.y : p.z); }
    void draw(const SimpleMeshData& m) {
        for (size_t t = 0; t + 2 < m.idx.size(); t += 3) {
            const SimpleVertex *x[3] = { &m.verts[m.idx[t]], &m.verts[m.idx[t + 1]], &m.verts[m.idx[t + 2]] };
            const Vec3 n = x[0]->nrm + x[1]->nrm + x[2]->nrm;
            const float facing = along(n);
            if (std::fabs(facing) < 0.15f * length(n)) continue;
            float U[3], V[3];
            for (int k = 0; k < 3; ++k) { U[k] = (u(x[k]->pos) - a0) / cell; V[k] = (v(x[k]->pos) - b0) / cell; }
            const float area = (U[1] - U[0]) * (V[2] - V[0]) - (V[1] - V[0]) * (U[2] - U[0]);
            if (std::fabs(area) < 1.0e-6f) continue;
            const int i0 = std::max(0, (int)std::floor(std::min({ U[0], U[1], U[2] }))), i1 = std::min(kN - 1, (int)std::ceil(std::max({ U[0], U[1], U[2] })));
            const int j0 = std::max(0, (int)std::floor(std::min({ V[0], V[1], V[2] }))), j1 = std::min(kN - 1, (int)std::ceil(std::max({ V[0], V[1], V[2] })));
            for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) {
                const float px = (float)i + 0.5f, py = (float)j + 0.5f;
                bool in = true;
                for (int k = 0; k < 3 && in; ++k) {
                    const int l = (k + 1) % 3;
                    in = ((U[l] - U[k]) * (py - V[k]) - (V[l] - V[k]) * (px - U[k])) * area >= 0.0f;
                }
                if (!in) continue;
                const float k1 = ((px - U[0]) * (V[2] - V[0]) - (py - V[0]) * (U[2] - U[0])) / area, k2 = ((U[1] - U[0]) * (py - V[0]) - (V[1] - V[0]) * (px - U[0])) / area;
                const float h = along(x[0]->pos) * (1.0f - k1 - k2) + along(x[1]->pos) * k1 + along(x[2]->pos) * k2;
                const size_t at = (size_t)(j * kN + i);
                if (facing > 0.0f) on[at] = 1;
                if (h > top[at] + 1.0e-4f) { top[at] = h; back[at] = facing < 0.0f; }
            }
        }
    }
};

const char* const kSides[6] = { "left", "right", "under", "top", "back", "front" };

} // namespace

std::vector<std::string> checkSlotModel(const VehicleDef& d, const VehicleSlot& s, const std::vector<ShellModel>& model) {
    std::vector<std::string> out;
    char b[200];
    Bounds is, room;
    size_t tris = 0;
    for (const ShellModel& m : model) { tris += m.mesh.idx.size() / 3; for (const SimpleVertex& v : m.mesh.verts) is.add(v.pos); }
    if (!tris) return { s.name + ": nothing in it" };
    const std::vector<PanelMesh> plain = plainOf(d, s, usualPaint(d));
    room.add(s.lo);
    room.add(s.hi);
    for (const PanelMesh& m : plain) for (const SimpleVertex& v : m.mesh.verts) room.add(v.pos);
    const float size = length(is.hi - is.lo) / length(room.hi - room.lo);
    if (size > 10.0f || size < 0.1f) {
        std::snprintf(b, sizeof b, "%s: %.3g times the size of its place; the file's unit is a metre", s.name.c_str(), size);
        return { b };
    }
    const float past[6] = { room.lo.x - is.lo.x, is.hi.x - room.hi.x, room.lo.y - is.lo.y, is.hi.y - room.hi.y, room.lo.z - is.lo.z, is.hi.z - room.hi.z };
    // Outwards there is air: a spoiler, a bar across the nose. Not much of it,
    // for what is hit is still the part's box.
    for (int k = 0; k < 6; ++k) if (past[k] > (s.shut & (1 << k) ? 0.25f : 0.03f)) {
        std::snprintf(b, sizeof b, "%s: %.0f cm past its room, %s", s.name.c_str(), 100.0f * past[k], kSides[k]);
        out.push_back(b);
    }
    for (int k = 0; k < 6; ++k) {
        if (!(s.shut & (1 << k))) continue;
        Mask want(k / 2, k & 1 ? 1.0f : -1.0f, room), got = want;
        for (const PanelMesh& m : plain) want.draw(m.mesh);
        for (const ShellModel& m : model) got.draw(m.mesh);
        int all = 0, hid = 0, back = 0;
        for (size_t i = 0; i < want.on.size(); ++i) { all += want.on[i]; hid += want.on[i] && got.on[i]; back += want.on[i] && got.back[i]; }
        if (all && back > 0.2f * (float)all) {
            std::snprintf(b, sizeof b, "%s: inside out: from the %s one looks through it at the back of its far side", s.name.c_str(), kSides[k]);
            out.push_back(b);
            continue;
        }
        if (all && hid < 0.9f * (float)all) {
            std::snprintf(b, sizeof b, "%s: from the %s it hides %.0f %% of what the plain panel does: the inside will show", s.name.c_str(), kSides[k], 100.0f * (float)hid / (float)all);
            out.push_back(b);
        }
    }
    return out;
}

// ------------------------------------------------------------ reading glTF ---
//  render/Gltf.h reads the geometry. What it does not hand on - which node and
//  which material a mesh came from, and the names of its pictures - is read
//  here from the same document, walking it in the same order.
namespace {

struct FileMesh {
    std::string slot;                     // the nearest node up the tree with a slot's name
    int  material = -1;
    Mat4 world;                           // as Gltf.cpp makes it
};

bool readDocument(const std::string& path, Json& root) {
    std::ifstream f(path, std::ios::binary);
    std::string s((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    if (s.size() >= 20 && !s.compare(0, 4, "glTF")) {
        uint32_t len = 0;
        std::memcpy(&len, s.data() + 12, 4);
        if (20 + (size_t)len > s.size()) return false;
        s = s.substr(20, len);
    }
    root = Json::parse(s);
    return root.isObject();
}

Mat4 localOf(const Json& n) {
    if (n.has("matrix")) {
        Mat4 m;
        for (int c = 0; c < 4; ++c) for (int r = 0; r < 4; ++r) m.m[c][r] = n["matrix"][(size_t)(c * 4 + r)].asFloat(r == c ? 1.0f : 0.0f);
        return m;
    }
    const Json &t = n["translation"], &q = n["rotation"], &s = n["scale"];
    auto of = [](const Json& a, size_t i, float def) { return a[i].asFloat(def); };
    return matScale(Vec3(of(s, 0, 1), of(s, 1, 1), of(s, 2, 1))) *
           matFromQuatPos(normalize(Quat(of(q, 0, 0), of(q, 1, 0), of(q, 2, 0), of(q, 3, 1))), Vec3(of(t, 0, 0), of(t, 1, 0), of(t, 2, 0)));
}

struct Walk {
    const Json& root;
    const std::vector<VehicleSlot>& slots;
    std::vector<FileMesh> out;
    void mesh(int i, const Mat4& world, const std::string& slot) {
        const Json& prims = root["meshes"][(size_t)i]["primitives"];
        for (size_t k = 0; k < prims.size(); ++k) {
            const Json& p = prims[k];
            if ((p.has("mode") && p["mode"].asInt(4) != 4) || !p["attributes"].has("POSITION")) continue;
            out.push_back({ slot, p.has("material") ? p["material"].asInt(-1) : -1, world });
        }
    }
    void node(int i, const Mat4& parent, std::string slot, int depth) {
        const Json& n = root["nodes"][(size_t)i];
        if (n.isNull() || depth > 64) return;
        const Mat4 world = localOf(n) * parent;
        const std::string name = unnumbered(n["name"].asString());
        for (const VehicleSlot& s : slots) if (s.name == name) slot = name;
        if (n.has("mesh")) mesh(n["mesh"].asInt(-1), world, slot);
        for (size_t k = 0; k < n["children"].size(); ++k) node(n["children"][k].asInt(-1), world, slot, depth + 1);
    }
    void all() {
        const Json& scene = root["scenes"][(size_t)root["scene"].asInt(0)];
        if (scene.isObject() && scene["nodes"].size() > 0) for (size_t i = 0; i < scene["nodes"].size(); ++i) node(scene["nodes"][i].asInt(-1), Mat4::identity(), "", 0);
        else for (size_t i = 0; i < root["meshes"].size(); ++i) mesh((int)i, Mat4::identity(), "");
    }
};

// Gltf.cpp turns a vertex over to this engine's hand and then moves it by the
// node's matrix as the file has it, which is still the other hand's: a node
// moved ahead in the file lands behind. Undone here and done with the matrix
// turned over too (tests/veh_skin.cpp says so if that is ever fixed there).
void overToThisHand(std::vector<SimpleVertex>& verts, const Mat4& w) {
    auto row = [](const Mat4& m, int i) { return Vec3(m.m[i][0], m.m[i][1], m.m[i][2]); };
    Mat4 f = w;
    for (int i = 0; i < 4; ++i) for (int j = 0; j < 4; ++j) if ((i == 2) != (j == 2)) f.m[i][j] = -w.m[i][j];
    const Vec3 r[3] = { row(w, 0), row(w, 1), row(w, 2) }, g[3] = { row(f, 0), row(f, 1), row(f, 2) };
    const Vec3 c[3] = { cross(r[1], r[2]), cross(r[2], r[0]), cross(r[0], r[1]) }, k[3] = { cross(g[1], g[2]), cross(g[2], g[0]), cross(g[0], g[1]) };
    const float det = dot(r[0], c[0]);
    if (std::fabs(det) < 1.0e-12f) return;
    auto back = [&](const Vec3& p) { return Vec3(dot(p, c[0]), dot(p, c[1]), dot(p, c[2])) / det; };
    for (SimpleVertex& v : verts) {
        const Vec3 p = back(v.pos - row(w, 3)), n = back(v.nrm);
        v.pos = g[0] * p.x + g[1] * p.y + g[2] * p.z + row(f, 3);
        v.nrm = normalizeSafe((k[0] * n.x + k[1] * n.y + k[2] * n.z) / det, Vec3(0, 1, 0));
    }
}

// The PNG a material's texture names, if it is a file of its own.
std::string pictureOf(const Json& root, const Json& tex, const std::string& dir, bool& unread) {
    if (tex.isNull()) return "";
    const Json& img = root["images"][(size_t)root["textures"][(size_t)tex["index"].asInt(0)]["source"].asInt(0)];
    std::string uri = img["uri"].asString(), name;
    for (size_t i = 0; i < uri.size(); ++i) {
        if (uri[i] == '%' && i + 2 < uri.size()) { name.push_back((char)std::strtol(uri.substr(i + 1, 2).c_str(), nullptr, 16)); i += 2; }
        else name.push_back(uri[i]);
    }
    std::error_code ec;
    const std::string path = fs::path(dir + "/" + name).lexically_normal().string();
    if (!uri.empty() && uri.compare(0, 5, "data:") && lowered(fs::path(name).extension().string()) == ".png" && fs::exists(path, ec)) return path;
    unread = true;
    return "";
}

bool pngSize(const std::string& path, int& w, int& h) {
    std::ifstream f(path, std::ios::binary);
    unsigned char b[24] = {};
    if (!f.read((char*)b, 24) || std::memcmp(b, "\x89PNG", 4)) return false;
    w = b[16] << 24 | b[17] << 16 | b[18] << 8 | b[19];
    h = b[20] << 24 | b[21] << 16 | b[22] << 8 | b[23];
    return true;
}

// One set is read with one pair of coordinates: SurfaceTexture::load refuses
// anything else, but only once there is a GPU to refuse it.
std::string mapsFault(const SurfaceMaps& m) {
    int w0 = 0, h0 = 0;
    for (const std::string* p : { &m.albedo, &m.normal, &m.roughness, &m.occlusion, &m.metallic }) {
        int w = 0, h = 0;
        if (p->empty()) continue;
        if (!pngSize(*p, w, h)) return *p + " is no PNG";
        if (w0 && (w != w0 || h != h0)) return *p + " is " + std::to_string(w) + "x" + std::to_string(h) + ", the maps beside it " + std::to_string(w0) + "x" + std::to_string(h0);
        w0 = w; h0 = h;
    }
    return "";
}

} // namespace

// ----------------------------------------------------------------- folders ---
const VehicleSkins::Skin* VehicleSkins::find(const std::string& vehicle) const {
    for (const Skin& s : m_skins) if (s.vehicle == vehicle) return &s;
    return nullptr;
}

// A folder of maps, or of a material.txt alone; null if it is neither.
const VehicleSkins::Scan* VehicleSkins::scan(const std::string& folder, ShellLook look, std::vector<std::string>& notes) {
    for (const auto& s : m_scans) if (s->folder == folder) return s.get();
    std::error_code ec;
    if (!fs::is_directory(folder, ec)) return nullptr;
    auto s = std::make_unique<Scan>();
    std::string err;
    s->folder = folder;
    s->has = findSurfaceMaps(folder, s->maps, err);
    std::ifstream txt(folder + "/material.txt");
    if (!s->has && !txt) { notes.push_back(folder + ": neither maps nor a material.txt in it"); return nullptr; }
    Material& m = s->coat.material;
    m = look == ShellLook::Count ? Material() : shellMaterial(look);
    float metres = 1.0f;
    bool own = look == ShellLook::Count;
    for (std::string line; std::getline(txt, line);) {
        std::istringstream in(line.substr(0, line.find('#')));
        std::string word;
        float v = 0.0f;
        if (!(in >> word)) continue;
        if (word == "own") { own = true; continue; }
        if (!(in >> v) || !std::isfinite(v)) v = -1.0f;
        if (word == "metres" && v > 0.001f) metres = v;
        else if (word == "roughness" && v >= 0.0f && v <= 1.0f) m.roughness = v;
        else if (word == "metallic" && v >= 0.0f && v <= 1.0f) m.metallic = v;
        else if (word == "relief" && v >= 0.0f) s->maps.normalStrength = v;
        else notes.push_back(folder + "/material.txt: \"" + line + "\" says nothing here");
    }
    const std::string fault = mapsFault(s->maps);
    if (!fault.empty()) { notes.push_back(fault); s->maps = SurfaceMaps(); s->has = false; }
    // Its own colours go on by the UVs as they are (a rate below zero). What
    // only shades is tiled, and at fewer than 2.2 tiles a metre the shader
    // takes it for a house wall, with bands of storeys (pbr.hlsli,
    // applySurface): so the UVs are made small and the rate stays over that.
    s->maps.modulate = !own;
    s->maps.tilesPerMetre = own ? -1.0f : 4.0f;
    s->coat.uv = own ? 1.0f / metres : 0.25f / metres;
    s->coat.surface = s->has ? &s->tex : nullptr;
    m_scans.push_back(std::move(s));
    return m_scans.back().get();
}

const VehicleSkins::Scan* VehicleSkins::pictures(const SurfaceMaps& maps, const Material& m) {
    const std::string key = maps.albedo + "|" + maps.normal;
    for (const auto& s : m_scans) if (s->folder == key) return s.get();
    auto s = std::make_unique<Scan>();
    s->folder = key;
    s->maps = maps;
    s->maps.tilesPerMetre = -1.0f;
    s->has = true;
    s->coat.material = m;
    s->coat.surface = &s->tex;
    m_scans.push_back(std::move(s));
    return m_scans.back().get();
}

void VehicleSkins::readModel(const VehicleDef& d, const std::string& path, const std::string& slot, Skin& out) {
    GltfModel g;
    Json root;
    std::string err;
    if (!loadGltf(path, g, err) || !readDocument(path, root)) { out.notes.push_back(path + ": " + (err.empty() ? "not glTF" : err)); return; }
    const std::vector<VehicleSlot> slots = vehicleSlots(d);
    Walk walk{ root, slots, {} };
    walk.all();
    if (walk.out.size() != g.parts.size()) { out.notes.push_back(path + ": some of its meshes cannot be read"); return; }
    const std::string dir = fs::path(path).parent_path().string();
    std::vector<std::string> strange, unread;
    std::vector<Model> models;
    for (size_t i = 0; i < g.parts.size(); ++i) {
        const FileMesh& f = walk.out[i];
        const std::string to = slot.empty() ? f.slot : slot;
        if (to.empty()) { if (std::find(strange.begin(), strange.end(), g.parts[i].name) == strange.end()) strange.push_back(g.parts[i].name); continue; }
        ShellModel m;
        m.mesh.verts = std::move(g.parts[i].verts);
        m.mesh.idx = std::move(g.parts[i].idx);
        m.material = g.parts[i].material;
        overToThisHand(m.mesh.verts, f.world);
        // Every wheel's model does for a "wheel" slot; the first is asked for its place.
        const VehicleSlot* at = nullptr;
        for (const VehicleSlot& s : slots) if (!at && (s.name == to || (to == "wheel" && s.wheel == 0))) at = &s;
        if (!at) return;
        // In a file of the whole vehicle everything stands in its place.
        if (slot.empty()) for (SimpleVertex& v : m.mesh.verts) { v.pos = rotate(conjugate(at->rot), v.pos - at->origin); v.nrm = rotate(conjugate(at->rot), v.nrm); }
        if (folds(d, *at)) refine(m.mesh, 1.5f * panelCell(d));

        static const Json none;
        const Json& mat = f.material < 0 ? none : root["materials"][(size_t)f.material];
        const std::string name = mat["name"].asString();
        m.look = shellLookOf(name);
        if (m.look != ShellLook::Count) {
            m.material = shellMaterial(m.look);
            m.painted = m.look == ShellLook::Paint && lowered(unnumbered(name)) == "paint";
            if (m.painted) for (SimpleVertex& v : m.mesh.verts) v.col = Vec3(1, 1, 1);
            boxUv(m.mesh);
        } else {
            const Scan* s = name.empty() ? nullptr : scan(dir + "/" + unnumbered(name), ShellLook::Count, out.notes);
            if (!s) {
                bool lost = false;
                SurfaceMaps maps;
                maps.albedo = pictureOf(root, mat["pbrMetallicRoughness"]["baseColorTexture"], dir, lost);
                maps.normal = pictureOf(root, mat["normalTexture"], dir, lost);
                maps.flipGreen = lowered(maps.normal).find("normaldx") == std::string::npos;     // glTF's green is up
                if (lost && std::find(unread.begin(), unread.end(), name) == unread.end()) unread.push_back(name);
                const std::string fault = mapsFault(maps);
                if (!fault.empty()) out.notes.push_back(fault);
                else if (!maps.albedo.empty() || !maps.normal.empty()) s = pictures(maps, m.material);
            }
            if (s) {
                m.material = s->coat.material;
                m.surface = s->coat.surface;
                for (SimpleVertex& v : m.mesh.verts) { v.uv[0] *= s->coat.uv; v.uv[1] *= s->coat.uv; }
            }
        }
        Model* in = nullptr;
        for (Model& o : models) if (o.slot == to) in = &o;
        if (!in) { models.push_back({ to, {} }); in = &models.back(); }
        in->meshes.push_back(std::move(m));
    }
    for (const std::string& n : strange) out.notes.push_back(path + ": \"" + n + "\" is under no node with a slot's name");
    for (const std::string& n : unread) out.notes.push_back(path + ": a picture of \"" + n + "\" is inside the file or no PNG; only a colour a vertex is taken from it. Save it as a PNG beside the model");
    for (Model& m : models) {
        for (const VehicleSlot& s : slots) if (s.name == m.slot || (m.slot == "wheel" && s.wheel == 0)) for (const std::string& n : checkSlotModel(d, s, m.meshes)) out.notes.push_back(path + ": " + n);
        out.models.push_back(std::move(m));
    }
}

bool VehicleSkins::load(const VehicleDef& d, const std::string& root) {
    if (const Skin* s = find(d.name)) return !s->models.empty() || !s->coats.empty();
    Skin out;
    out.vehicle = d.name;
    std::error_code ec;
    const std::string home = root + "/" + d.name;
    auto coats = [&](const std::string& folder, const std::string& slot) {
        for (int k = 0; k < (int)ShellLook::Count; ++k)
            if (const Scan* s = scan(folder + "/" + kLooks[k], (ShellLook)k, out.notes)) out.coats.push_back({ (ShellLook)k, slot, s });
    };
    coats(root, "");
    if (fs::is_directory(home, ec)) {
        coats(home, "");           // after the shared ones: the later of two for the whole vehicle is worn
        for (const char* e : { ".glb", ".gltf" }) if (fs::exists(home + "/" + d.name + e, ec)) { readModel(d, home + "/" + d.name + e, "", out); break; }
        // Folders in the order of their names, so two machines make the same car.
        std::vector<fs::path> folders;
        for (const fs::directory_entry& f : fs::directory_iterator(home, ec)) if (f.is_directory()) folders.push_back(f.path());
        std::sort(folders.begin(), folders.end());
        const std::vector<VehicleSlot> slots = vehicleSlots(d);
        for (const fs::path& f : folders) {
            const std::string name = f.filename().string();
            const bool known = name == "wheel" || std::any_of(slots.begin(), slots.end(), [&](const VehicleSlot& s) { return s.name == name; });
            if (!known) { if (shellLookOf(name) == ShellLook::Count) out.notes.push_back(f.string() + ": " + d.name + " has no such slot"); continue; }
            coats(f.string(), name);
            std::vector<fs::path> files;
            for (const fs::directory_entry& m : fs::directory_iterator(f, ec)) if (m.is_regular_file() && isModel(m.path())) files.push_back(m.path());
            std::sort(files.begin(), files.end());
            if (files.size() > 1) out.notes.push_back(f.string() + ": more than one model; " + files[0].filename().string() + " is taken");
            if (!files.empty()) readModel(d, files[0].string(), name, out);
        }
    }
    m_skins.push_back(std::move(out));
    return !m_skins.back().models.empty() || !m_skins.back().coats.empty();
}

void VehicleSkins::dress(VehicleShell& s) const {
    const Skin* k = find(s.def().name);
    if (!k) return;
    for (const Coat& c : k->coats) {
        if (c.slot.empty()) { s.coat(c.look, c.scan->coat); continue; }
        for (size_t i = 0; i < s.slots().size(); ++i)
            if (s.slots()[i].name == c.slot || (c.slot == "wheel" && s.slots()[i].wheel >= 0)) s.coat(c.look, c.scan->coat, (int)i);
    }
    // "wheel" for all of them first, then the one that is different.
    for (const Model& m : k->models) if (m.slot == "wheel") for (const VehicleSlot& v : s.slots()) if (v.wheel >= 0) s.put(v.name, m.meshes);
    for (const Model& m : k->models) if (m.slot != "wheel") s.put(m.slot, m.meshes);
}

bool VehicleSkins::upload(Renderer& gfx) {
    bool ok = true;
    for (auto& s : m_scans) {
        if (!s->has || s->tex.valid()) continue;
        std::string err;
        if (s->tex.load(gfx.device(), gfx.context(), s->maps, err)) continue;
        ok = false;
        for (Skin& k : m_skins) {
            bool wears = std::any_of(k.coats.begin(), k.coats.end(), [&](const Coat& c) { return c.scan == s.get(); });
            for (const Model& m : k.models) for (const ShellModel& x : m.meshes) wears = wears || x.surface == &s->tex;
            if (wears) k.notes.push_back(s->folder + ": " + err);
        }
    }
    return ok;
}

void VehicleSkins::release() { for (auto& s : m_scans) s->tex.release(); }

const std::vector<std::string>& VehicleSkins::notes(const std::string& vehicle) const {
    static const std::vector<std::string> none;
    const Skin* s = find(vehicle);
    return s ? s->notes : none;
}
int VehicleSkins::modelsOf(const std::string& vehicle) const { const Skin* s = find(vehicle); return s ? (int)s->models.size() : 0; }
int VehicleSkins::coatsOf(const std::string& vehicle) const { const Skin* s = find(vehicle); return s ? (int)s->coats.size() : 0; }

// --------------------------------------------------------------- templates ---
namespace {

struct Glb {
    std::string nodes, meshes, materials, views, accessors;
    int nodeCount = 0, meshCount = 0, viewCount = 0;
    std::vector<std::string> names;       // of the materials
    std::vector<unsigned char> bin;

    static std::string num(float v) { char b[32]; std::snprintf(b, sizeof b, "%.7g", (double)v); return b; }
    static std::string list(std::initializer_list<float> v) { std::string s = "["; for (float x : v) { if (s.size() > 1) s += ","; s += num(x); } return s + "]"; }
    static void add(std::string& to, const std::string& what) { if (!to.empty()) to += ","; to += what; }

    int material(const std::string& name, const Vec3& c, const Material& m) {
        for (size_t i = 0; i < names.size(); ++i) if (names[i] == name) return (int)i;
        names.push_back(name);
        add(materials, "{\"name\":\"" + name + "\",\"pbrMetallicRoughness\":{\"baseColorFactor\":" + list({ c.x, c.y, c.z, 1.0f }) + ",\"metallicFactor\":" + num(m.metallic) + ",\"roughnessFactor\":" + num(m.roughness) + "}}");
        return (int)names.size() - 1;
    }
    int accessor(const void* data, size_t bytes, size_t count, const char* type, int component, const std::string& more = "") {
        while (bin.size() & 3) bin.push_back(0);
        add(views, "{\"buffer\":0,\"byteOffset\":" + std::to_string(bin.size()) + ",\"byteLength\":" + std::to_string(bytes) + "}");
        bin.insert(bin.end(), (const unsigned char*)data, (const unsigned char*)data + bytes);
        add(accessors, "{\"bufferView\":" + std::to_string(viewCount) + ",\"componentType\":" + std::to_string(component) + ",\"count\":" + std::to_string(count) + ",\"type\":\"" + type + "\"" + more + "}");
        return viewCount++;
    }
    int positions(const std::vector<Vec3>& p) {
        std::vector<float> f;
        Bounds b;
        for (const Vec3& v : p) { const Vec3 o(v.x, v.y, -v.z); f.insert(f.end(), { o.x, o.y, o.z }); b.add(o); }
        return accessor(f.data(), f.size() * 4, p.size(), "VEC3", 5126, ",\"min\":" + list({ b.lo.x, b.lo.y, b.lo.z }) + ",\"max\":" + list({ b.hi.x, b.hi.y, b.hi.z }));
    }
    std::string triangles(const SimpleMeshData& m, int mat) {
        std::vector<Vec3> p;
        std::vector<float> n, uv;
        std::vector<uint32_t> idx;
        for (const SimpleVertex& v : m.verts) { p.push_back(v.pos); n.insert(n.end(), { v.nrm.x, v.nrm.y, -v.nrm.z }); uv.insert(uv.end(), { v.uv[0], v.uv[1] }); }
        for (size_t t = 0; t + 2 < m.idx.size(); t += 3) idx.insert(idx.end(), { m.idx[t], m.idx[t + 2], m.idx[t + 1] });
        const int a = positions(p), b = accessor(n.data(), n.size() * 4, p.size(), "VEC3", 5126), c = accessor(uv.data(), uv.size() * 4, p.size(), "VEC2", 5126), i = accessor(idx.data(), idx.size() * 4, idx.size(), "SCALAR", 5125);
        return "{\"attributes\":{\"POSITION\":" + std::to_string(a) + ",\"NORMAL\":" + std::to_string(b) + ",\"TEXCOORD_0\":" + std::to_string(c) + "},\"indices\":" + std::to_string(i) + ",\"material\":" + std::to_string(mat) + "}";
    }
    // Pairs of points. Lines are for the eye: no loader here takes them.
    std::string lines(const std::vector<Vec3>& p, int mat) {
        return "{\"attributes\":{\"POSITION\":" + std::to_string(positions(p)) + "},\"material\":" + std::to_string(mat) + ",\"mode\":1}";
    }
    int mesh(const std::string& name, const std::string& prims) { add(meshes, "{\"name\":\"" + name + "\",\"primitives\":[" + prims + "]}"); return meshCount++; }
    int node(const std::string& rest) { add(nodes, "{" + rest + "}"); return nodeCount++; }

    bool save(const std::string& path, const std::string& roots, std::string& error) {
        while (bin.size() & 3) bin.push_back(0);
        std::string js = "{\"asset\":{\"version\":\"2.0\",\"generator\":\"person\"},\"scene\":0,\"scenes\":[{\"nodes\":[" + roots + "]}],\"nodes\":[" + nodes + "],\"meshes\":[" + meshes +
                         "],\"materials\":[" + materials + "],\"buffers\":[{\"byteLength\":" + std::to_string(bin.size()) + "}],\"bufferViews\":[" + views + "],\"accessors\":[" + accessors + "]}";
        while (js.size() & 3) js.push_back(' ');
        std::ofstream f(path, std::ios::binary);
        auto word = [&](uint32_t v) { f.write((const char*)&v, 4); };
        word(0x46546C67u); word(2); word((uint32_t)(12 + 8 + js.size() + 8 + bin.size()));
        word((uint32_t)js.size()); word(0x4E4F534Au); f.write(js.data(), (std::streamsize)js.size());
        word((uint32_t)bin.size()); word(0x004E4942u); f.write((const char*)bin.data(), (std::streamsize)bin.size());
        if (!f) error = "cannot write " + path;
        return (bool)f;
    }
};

} // namespace

bool writeSlotTemplate(const VehicleDef& d, const std::string& slot, const std::string& path, std::string& error) {
    error.clear();
    const Vec3 paint = usualPaint(d);
    Glb g;
    // One material a look and colour. The vehicle's own paint is plain "paint".
    std::vector<std::pair<ShellLook, Vec3>> known;
    auto named = [&](ShellLook look, const Vec3& c) {
        const bool own = look == ShellLook::Paint && lengthSq(c - paint) < 1.0e-8f;
        int nth = look == ShellLook::Paint ? 2 : 1;
        size_t i = 0;
        for (; i < known.size() && !(known[i].first == look && lengthSq(known[i].second - c) < 1.0e-8f); ++i)
            if (known[i].first == look && !(look == ShellLook::Paint && lengthSq(known[i].second - paint) < 1.0e-8f)) ++nth;
        if (i == known.size()) known.push_back({ look, c });
        return g.material(std::string(shellLookName(look)) + (own || nth == 1 ? "" : "_" + std::to_string(nth)), c, shellMaterial(look));
    };
    std::string roots;
    for (const VehicleSlot& s : vehicleSlots(d)) {
        if (!slot.empty() && s.name != slot && !(slot == "wheel" && s.wheel == 0)) continue;
        std::string prims;
        for (const PanelMesh& m : plainOf(d, s, paint)) {
            // A panel has a colour a triangle, a material one for all of them.
            std::vector<std::pair<Vec3, SimpleMeshData>> split;
            for (size_t t = 0; t + 2 < m.mesh.idx.size(); t += 3) {
                const Vec3 c = m.mesh.verts[m.mesh.idx[t]].col;
                size_t k = 0;
                while (k < split.size() && lengthSq(split[k].first - c) > 1.0e-10f) ++k;
                if (k == split.size()) split.push_back({ c, SimpleMeshData() });
                split[k].second.idx.insert(split[k].second.idx.end(), { m.mesh.idx[t], m.mesh.idx[t + 1], m.mesh.idx[t + 2] });
            }
            for (auto& o : split) {
                std::map<uint32_t, uint32_t> to;
                for (uint32_t& i : o.second.idx) {
                    const auto at = to.emplace(i, (uint32_t)o.second.verts.size());
                    if (at.second) o.second.verts.push_back(m.mesh.verts[i]);
                    i = at.first->second;
                }
                Glb::add(prims, g.triangles(o.second, named(m.look, o.first)));
            }
        }
        const Material plain;
        std::string kids = std::to_string(g.node("\"name\":\"" + s.name + "_panel\",\"mesh\":" + std::to_string(g.mesh(s.name + "_panel", prims))));
        // What to keep to: the room, the axes at the origin, the pin it turns on.
        std::vector<Vec3> room, x, y, z, pin;
        for (int a = 0; a < 8; ++a) for (int b : { 1, 2, 4 }) if (!(a & b)) for (int c : { a, a | b }) room.push_back(Vec3(c & 1 ? s.hi.x : s.lo.x, c & 2 ? s.hi.y : s.lo.y, c & 4 ? s.hi.z : s.lo.z));
        const float l = clampf(0.25f * length(s.hi - s.lo), 0.10f, 0.40f);
        x = { Vec3(), Vec3(l, 0, 0) }; y = { Vec3(), Vec3(0, l, 0) }; z = { Vec3(), Vec3(0, 0, l) };
        std::string guide = g.lines(room, g.material("guide_room", Vec3(0.5f, 0.5f, 0.5f), plain));
        Glb::add(guide, g.lines(x, g.material("guide_x_right", Vec3(1, 0, 0), plain)));
        Glb::add(guide, g.lines(y, g.material("guide_y_up", Vec3(0, 1, 0), plain)));
        Glb::add(guide, g.lines(z, g.material("guide_z_ahead", Vec3(0, 0, 1), plain)));
        if (s.part >= 0) {
            const PartJoint& j = d.parts[(size_t)s.part].joint;
            const Quat q = conjugate(s.rot);
            for (const Vec3& a : j.at) {
                const Vec3 c = rotate(q, a - s.origin), e = rotate(q, normalizeSafe(j.axis, Vec3(0, 1, 0))) * 0.05f;
                pin.push_back(c - e); pin.push_back(c + e);
            }
            if (!pin.empty()) Glb::add(guide, g.lines(pin, g.material(j.kind == HoldKind::Hinged ? "guide_hinges" : "guide_fasteners", Vec3(1, 0.8f, 0), plain)));
        }
        kids += "," + std::to_string(g.node("\"name\":\"" + s.name + "_guide\",\"mesh\":" + std::to_string(g.mesh(s.name + "_guide", guide))));
        std::string at;
        if (slot.empty()) at = ",\"translation\":" + Glb::list({ s.origin.x, s.origin.y, -s.origin.z }) + ",\"rotation\":" + Glb::list({ -s.rot.x, -s.rot.y, s.rot.z, s.rot.w });
        Glb::add(roots, std::to_string(g.node("\"name\":\"" + (slot == "wheel" ? slot : s.name) + "\",\"children\":[" + kids + "]" + at)));
    }
    if (roots.empty()) { error = d.name + " has no slot \"" + slot + "\""; return false; }
    std::error_code ec;
    fs::create_directories(fs::path(path).parent_path(), ec);
    return g.save(path, roots, error);
}

} // namespace pm
