#include "HeadHair.h"
#include "../anim/Skeleton.h"
#include <array>
#include <cstdio>
#include <map>
#include <sstream>
#include <windows.h>

namespace pm {

namespace {
constexpr uint8_t kCards = 106;                    // material tag of hair cards, forge/recipes/person
constexpr int kHatRows_ = 24, kHatCols_ = 48;      // kHatRows, kHatCols of WardrobeFile.h
}

HeadLook HeadLook::standard(bool woman) {
    HeadLook l; l.style = woman ? "bob" : "crop"; l.beard = woman ? "" : "stubble"; l.colour = woman ? "auburn" : "darkbrown"; return l;
}

void HeadLook::read(const std::string& l) { std::stringstream s(l); std::string a, b, c; if (!(s >> a >> b >> c)) return; style = a == "-" ? "" : a; beard = b == "-" ? "" : b; colour = c; }

bool HeadLook::next(int what, const std::vector<std::string>& files) {
    std::vector<std::string> all; std::string& now = what == 1 ? style : what == 2 ? beard : colour;
    if (what == 3) { int n = 0; const HairColour* c = hairColours(n); for (int i = 0; i < n; ++i) all.push_back(c[i].id); }
    else { all.push_back(""); for (const std::string& f : files) { const bool face = f == "stubble" || f == "beard" || f == "moustache"; if (f != "brows" && f != "lashes" && face == (what == 2)) all.push_back(f); } }
    if (all.size() < 2) return false; size_t at = 0; while (at < all.size() && all[at] != now) ++at; now = all[(at + 1) % all.size()]; return true;
}

std::wstring HeadLook::words() const {
    static const std::pair<const char*, const wchar_t*> w[] = {
        {"crop",L"короткая с выбритыми висками"},{"quiff",L"пробор, чёлка вверх"},{"buzz",L"под машинку"},{"swept",L"средняя, назад"},{"curls",L"короткие кудри"},{"bob",L"каре"},{"waves",L"длинные волны"},{"ponytail",L"хвост"},{"pixie",L"пикси"},{"ringlets",L"кудри до плеч"},
        {"stubble",L"щетина"},{"beard",L"борода"},{"moustache",L"усы"},{"chestnut",L"каштановый"},{"black",L"чёрный"},{"darkbrown",L"тёмно-русый"},{"brown",L"коричневый"},{"lightbrown",L"русый"},{"darkblond",L"светло-русый"},{"blond",L"блонд"},{"auburn",L"медно-каштановый"},{"red",L"рыжий"},{"salt",L"с проседью"},{"grey",L"седой"} };
    auto say = [&](const std::string& id, const wchar_t* none) -> std::wstring { if (id.empty()) return none; for (auto& p : w) if (id == p.first) return p.second; return std::wstring(id.begin(), id.end()); };
    return L"H  причёска: " + say(style, L"нет") + L"\nJ  борода: " + say(beard, L"нет") + L"\nK  цвет: " + say(colour, L"");
}

StrandHairKit& HeadHair::kit() { static StrandHairKit k; return k; }
void HeadHair::shutdownKit() { kit().shutdown(); }

bool HeadHair::load(Renderer& gfx, const std::string& dir, std::string& error) {
    release(); m_dir = dir;
    WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA((dir + "/hair/*.hair").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) { do { std::string n = fd.cFileName; m_styles.push_back(n.substr(0, n.size() - 5)); } while (FindNextFileA(h, &fd)); FindClose(h); }
    if (m_styles.empty()) { error = "hair: nothing in " + dir + "/hair (tools\\hair\\hair.bat grow)"; return false; }
    if (!kit().valid() && !kit().init(gfx, error)) return false;

    FILE* f = nullptr; if (fopen_s(&f, (dir + "/resident.mesh").c_str(), "rb") || !f) { error = "hair: no resident.mesh in " + dir; return false; }
    uint32_t top[4] = {}; bool ok = fread(top, 4, 4, f) == 4 && top[2] == sizeof(SkinVertex);
    for (int l = 0; l < 3 && ok; ++l) for (int part = 0; part < 2 && ok; ++part) {
        uint32_t n[2]; ok = fread(n, 4, 2, f) == 2 && n[0] < 2000000 && n[1] < 12000000; if (!ok) break;
        if (part == 0) { ok = _fseeki64(f, (int64_t)n[0]*sizeof(SkinVertex) + (int64_t)n[1]*4, SEEK_CUR) == 0; continue; }
        std::vector<SkinVertex> v(n[0]); std::vector<uint32_t> ix(n[1]); ok = fread(v.data(), sizeof(SkinVertex), n[0], f) == n[0] && fread(ix.data(), 4, n[1], f) == n[1]; if (!ok) break;
        // Which connected part every vertex is of: lashes are blades of a few vertices each, the skin is the largest.
        std::vector<int> up(v.size()), id(v.size()), size(v.size(), 0); std::map<std::array<int,3>, int> weld; Vec3 eye; int balls = 0;
        for (size_t i = 0; i < v.size(); ++i) { up[i] = (int)i; id[i] = weld.insert({ { (int)std::lround(v[i].pos.x*1e5f), (int)std::lround(v[i].pos.y*1e5f), (int)std::lround(v[i].pos.z*1e5f) }, (int)i }).first->second; if ((v[i].mat[3] == 109 || v[i].mat[3] == 110) || v[i].mat[3] == 113 || v[i].mat[3] == 114) { eye = eye + v[i].pos; ++balls; } }
        auto root = [&](int a) { while (up[a] != a) a = up[a] = up[up[a]]; return a; };
        for (size_t t = 0; t + 2 < ix.size(); t += 3) for (int e = 1; e < 3; ++e) up[root(id[ix[t]])] = root(id[ix[t + e]]);
        int big = 0; for (size_t i = 0; i < v.size(); ++i) if (v[i].mat[3] != kCards) { const int r = root(id[i]); if (++size[r] > size[big]) big = r; }
        const float eyeY = balls ? eye.y/balls : 0; std::vector<uint32_t> bald, skin;
        for (size_t t = 0; t + 2 < ix.size(); t += 3) { const uint32_t a = ix[t]; if (v[a].mat[3] == kCards) continue; const int r = root(id[a]); if (size[r] < 40 && balls && !(v[a].mat[3] >= 111 && v[a].mat[3] <= 114) && std::fabs(v[a].pos.y - eyeY) < .025f && std::fabs(v[a].pos.x) > .008f) continue;
            for (int e = 0; e < 3; ++e) { bald.push_back(ix[t + e]); if (l == 0 && r == big) skin.push_back(ix[t + e]); } }
        // Hair painted on the skin that the strands do not cover (skinned.hlsl): loose locks on the forehead go (mat y), and in
        // a parting on top there is skin (mat x). At the temples and the sides the paint stays: it is the roots.
        bool bare = false; for (const SkinVertex& q : v) bare |= q.mat[3] == 113 || q.mat[3] == 114;       // the anatomical heads have no hair painted on
        if (balls && !bare) { const float eyeZ = eye.z/balls; float brow = .1f, near_ = 1; bool woman = false; for (const SkinVertex& q : v) woman |= q.mat[3] == 110;
            for (const SkinVertex& q : v) if (q.mat[3] != kCards && q.pos.z > eyeZ - .01f) { const float d = std::fabs(q.pos.x) + std::fabs(q.pos.y - eyeY - .046f); if (d < near_) { near_ = d; brow = q.uv[1]; } }
            for (SkinVertex& q : v) { if (q.mat[3] == kCards || q.mat[3] == 109 || q.mat[3] == 110) continue;
                const float y = q.pos.y - eyeY, line = aboveHairLine(q.pos, eyeY, woman), fore = saturate((y - .026f)/.006f)*saturate((-line - .001f)/.006f)*saturate((q.pos.z - eyeZ + .055f)/.015f), top = saturate((y - .050f)/.020f)*saturate((line - .004f)/.008f);
                q.mat[1] = (uint8_t)(255*fore); q.mat[0] = (uint8_t)(255*top); q.mat[2] = (uint8_t)(250*saturate(brow)); } }
        m_mesh[l] = gfx.createSkinMesh(v, bald); m_mesh[l].twoSided = true; m_bald[l] = &m_mesh[l]; ok = m_mesh[l].indexCount > 0;
        if (l == 0) { m_face.tri = skin; m_face.p.clear(); for (const SkinVertex& q : v) m_face.p.push_back(q.pos); }
    }
    fclose(f); if (!ok) { error = "hair: " + dir + "/resident.mesh is damaged or of another build"; release(); return false; }
    HumanRig rig; rig.build(); m_headBind = rig.skel.bindWorldPos[(size_t)rig.head]; m_chestBind = rig.skel.bindWorldPos[(size_t)rig.chest];
    m_face.mesh = &m_mesh[0]; m_face.head = m_headBind; return true;
}

void HeadHair::release() {
    m_hair.release(); for (GpuMesh& m : m_mesh) { m.release(); m = GpuMesh(); } for (const GpuMesh*& b : m_bald) b = nullptr;
    m_face = HairFaceMesh(); m_styles.clear(); m_worn = HeadLook(); m_shown = false;
}

bool HeadHair::wear(Renderer& gfx, const HeadLook& look, std::string& error) {
    m_worn = look; m_shown = false; if (m_styles.empty() || !m_bald[0]) return false;
    HairAsset a[4]; std::vector<const HairAsset*> p; int n = 0;
    for (const std::string& id : { look.style, look.beard, std::string("brows"), std::string("lashes") }) {
        if (id.empty()) continue; std::string e; if (!a[n].load(m_dir + "/hair/" + id + ".hair", e)) { error = e; continue; } p.push_back(&a[n++]); }
    if (p.empty() || !m_hair.load(gfx, p, &m_face, error)) { m_hair.release(); return false; }
    const HairColour& c = hairColour(look.colour); m_hair.look = StrandHairLook(); m_hair.look.colour = c.colour; m_hair.look.grey = c.grey; return true;
}

void HeadHair::update(Renderer& gfx, const HeadSeen& s) {
    m_shown = false; if (!valid()) return;
    StrandHairFrame f; f.head = transformPoint(s.head, m_headBind); f.chest = transformPoint(s.chest, m_chestBind);
    const float d = length(s.eye - f.head); if (s.hidden || !StrandHair::shown(d, s.pixel) || !gfx.visible(f.head, 3.f)) { m_far = true; return; }
    // The matrices carry the size of the person; what is left is a turn.
    auto turn = [](Mat4 m, float& size) { float l[3]; for (int r = 0; r < 3; ++r) { l[r] = std::sqrt(sq(m.m[r][0]) + sq(m.m[r][1]) + sq(m.m[r][2])); for (int c = 0; c < 3; ++c) m.m[r][c] /= std::max(l[r], 1e-6f); } size = (l[0] + l[1] + l[2])/3; return normalize(quatFromBasis(Vec3(m.m[0][0], m.m[0][1], m.m[0][2]), Vec3(m.m[1][0], m.m[1][1], m.m[1][2]), Vec3(m.m[2][0], m.m[2][1], m.m[2][2]))); };
    float chest; f.headRot = turn(s.head, f.size); f.chestRot = turn(s.chest, chest);
    f.wind = s.wind; f.gust = s.gust; f.wet = s.wet; f.sun = s.sun; f.eye = s.eye; f.pixel = s.pixel; f.dt = s.dt; f.clock = s.clock; f.share = share; f.face = s.face; f.cloth = s.cloth;
    if (s.hat) { f.hat = s.hat; f.hatRows = kHatRows_; f.hatCols = kHatCols_; f.hatMid = Vec3(0, 1.70f, -.004f) - m_headBind; }
    f.reset = m_far; m_far = false; m_hair.update(kit(), gfx, f); m_shown = true;
}

void HeadHair::draw(Renderer& gfx) { if (m_shown) m_hair.draw(kit(), gfx); }

} // namespace pm
