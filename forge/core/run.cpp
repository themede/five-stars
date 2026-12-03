// run.cpp - see run.h.
#include "run.h"
#include <windows.h>

static bool hasArg(const std::string& a, const char* k) {
    size_t p = 0, n = strlen(k);
    while ((p = a.find(k, p)) != std::string::npos) { bool startOk = p == 0 || a[p-1] == ' ', endOk = p+n == a.size() || a[p+n] == ' '; if (startOk && endOk) return true; p += n; }
    return false;
}
static std::string argValue(const std::string& a, const char* k) {
    std::string key = std::string(k) + " "; size_t p = 0;
    while ((p = a.find(key, p)) != std::string::npos) { if (p == 0 || a[p-1] == ' ') { p += key.size();
        if (p < a.size() && a[p] == '"') { size_t e = a.find('"', p+1); return a.substr(p+1, e == std::string::npos ? std::string::npos : e-p-1); }
        size_t e = a.find(' ', p); return a.substr(p, e == std::string::npos ? std::string::npos : e-p); } p += key.size(); }
    return std::string();
}
static std::string absPath(const std::string& p) { char b[MAX_PATH]; DWORD n = GetFullPathNameA(p.c_str(), MAX_PATH, b, nullptr); return n && n < MAX_PATH ? std::string(b) : p; }

static void packTan(DVtx& v, const Vec3& t, float w) { auto b = [](float x) { return (int8_t)clampf(x*127+(x<0?-.5f:.5f),-127,127); }; v.tan[0]=b(t.x); v.tan[1]=b(t.y); v.tan[2]=b(t.z); v.tan[3]=w<0?-127:127; }
// The pieces of one atlas placed for a pose, with the unwrap rectangles of
// level 0 (`rects`, one per piece) and pieces under minArea left out.
static DMesh posed(int atlas, const ViewPose& vp, const std::vector<PieceRect>& rects, float minArea) {
    DMesh md; float N = (float)AT[atlas].N;
    for (size_t k = 0; k < PCS.size(); ++k) { const Piece& P = PCS[k]; if (P.atlas != atlas || (minArea > 0 && P.W*P.H < minArea)) continue; const PieceRect& r = rects[k]; uint32_t base = (uint32_t)md.v.size();
        for (const Vtx& q : P.v) { DVtx s; Vec3 p = q.p, n = q.n, t = q.t;
            if (!vp.rigid[atlas]) { p = n = t = Vec3(0,0,0); for (int i = 0; i < 4; ++i) { if (q.w.w[i] <= 0) continue; const Mat4& m = vp.bones[q.w.b[i]]; p = p+transformPoint(m,q.p)*q.w.w[i]; Vec3 o = transformPoint(m,Vec3(0,0,0)); n = n+(transformPoint(m,q.n)-o)*q.w.w[i]; t = t+(transformPoint(m,q.t)-o)*q.w.w[i]; } }
            else { const Vec3 &O = vp.o[atlas], &X = vp.x[atlas], &Y = vp.y[atlas], &Z = vp.z[atlas]; p = O+X*q.p.x+Y*q.p.y+Z*q.p.z; n = X*q.n.x+Y*q.n.y+Z*q.n.z; t = X*q.t.x+Y*q.t.y+Z*q.t.z; }
            s.p = p; s.n = normalizeSafe(n,Vec3(0,1,0)); s.uv[0] = (r.px+P.ax(q)/P.AW()*r.pw)/N; s.uv[1] = (r.py+P.ay(q)/P.AH()*r.ph)/N; packTan(s,normalizeSafe(t,Vec3(1,0,0)),q.tw); md.v.push_back(s); }
        for (uint32_t i : P.ix) md.ix.push_back(base+i); }
    return md;
}
static ViewPose poseOf(const Recipe& r, int k) {
    ViewPose vp; if (r.view.pose) r.view.pose(k, vp); else for (int a = 0; a < kMaxAtlases; ++a) { vp.rigid[a] = true; vp.o[a] = Vec3(0,0,0); vp.x[a] = Vec3(1,0,0); vp.y[a] = Vec3(0,1,0); vp.z[a] = Vec3(0,0,1); }
    return vp;
}

bool makeDraft(Recipe& r, const std::string& a, const std::string& dir, Draft& d, FILE* lg) {
    using forge::now; double t0 = now(), tp = t0; char b[512];
    auto lap = [&]() { double t = now(), s = t - tp; tp = t; return s; };
    // -quick (forge watch's first pass): occlusion with 16 rays, maps at half the
    // draft size, no levels of detail; the full pass follows when nothing changes.
    bool hi = hasArg(a, "-hi"), quick = !hi && hasArg(a, "-quick"), lods = !quick && !hasArg(a, "-nolod"); CreateDirectoryA(dir.c_str(), nullptr);
    resetParams(); std::vector<std::string> badSet = setParams(a);
    d = Draft(); d.name = r.name; d.atlases = (int)r.atlases.size();
    if (r.setup) r.setup();
    LOD = 0; ROT0.clear(); resetBuild(); r.build(); double tBuild = lap();
    if (PCS.empty()) { fprintf(lg, "%s: the build made no pieces\n", r.name.c_str()); return false; }
    THING = ThingData(); THING.name = r.name; if (r.data) r.data();
    Vec3 blo, bhi; piecesBounds(blo, bhi); d.lo = blo; d.hi = bhi; d.stage = stageFor(blo, bhi);
    size_t vc = 0; int nan = 0; for (Piece& P : PCS) { vc += P.v.size(); for (Vtx& v : P.v) if (!(v.p.x == v.p.x) || !(v.n.x == v.n.x)) { ++nan; v.p = Vec3(0,0,0); v.n = Vec3(0,1,0); v.t = Vec3(1,0,0); } }
    { AoOptions ao = r.ao; if (quick) ao.rays = 16; bakeAO(ao); } double tAo = lap();
    for (size_t k = 0; k < r.atlases.size(); ++k) bakeAtlas((int)k, hi ? r.atlases[k].sizeHi : quick ? std::max(256, r.atlases[k].sizeLo / 2) : r.atlases[k].sizeLo); double tBake = lap();
    for (size_t k = 0; k < r.atlases.size(); ++k) { snprintf(b, sizeof b, "%s\\tex_%zu", dir.c_str(), k); writeAtlas((int)k, b, r.atlases[k].prefix); d.mapDirs.push_back(b); } double tMaps = lap();
    // level 0 for the viewer, every pose
    std::vector<PieceRect> rects = pieceRects(); int poses = std::max(1, r.view.poses);
    for (int p = 0; p < poses; ++p) { ViewPose vp = poseOf(r, p); std::vector<DMesh> row; for (int k = 0; k < d.atlases; ++k) row.push_back(posed(k, vp, rects, 0)); d.pose.push_back(std::move(row)); }
    // checks on level 0
    std::vector<std::vector<uint8_t>> cover; for (int k = 0; k < d.atlases; ++k) cover.push_back(coverage(k));
    checkMesh(d.report); { std::vector<int> ship; for (const AtlasSpec& a : r.atlases) ship.push_back(a.sizeHi); checkUnwrap(d.report, d.atlases, cover, ship); } checkColour(d.report, d.atlases, cover);
    { ViewPose vp = poseOf(r, 0); checkSkin(d.report, r.view.pose ? (int)vp.bones.size() : 0, vp.rigid, d.atlases); }
    checkSeams(d.report, d.atlases);
    std::vector<std::string> issues = r.data ? checkThing(THING, blo, bhi) : std::vector<std::string>();
    if (!r.data) d.report.add("thing", kNA, "no gameplay data (Recipe::data)");
    else if (issues.empty()) d.report.add("thing", kOk, "mass %.1f kg, sound %s, %zu collision shapes, %zu edges, %zu sockets, %zu actions", THING.mass, THING.sound.c_str(), THING.collision.size(), THING.edges.size(), THING.sockets.size(), THING.actions.size());
    else { std::string s; for (const std::string& m : issues) s += (s.empty() ? "" : "; ") + m; d.report.add("thing", kFail, "%s", s.c_str()); }
    if (nan) d.report.add("numbers", kFail, "%d vertices were not numbers (set to the origin)", nan);
    d.report.add("tile", kNA, "no tiled surfaces yet (stage 6)");
    for (int k = 0; k < d.atlases; ++k) { d.tiles.push_back({k ? "unwrap " + std::to_string(k) : "unwrap", unwrapImage(k, 512, cover[k])}); d.tiles.push_back({k ? "maps " + std::to_string(k) : "maps", mapsImage(k, 360, 450, cover[k])}); }
    double tChecks = lap();
    // levels of detail: the same build with LOD set, on level 0's unwrap
    std::vector<Soup> soups; soups.push_back(soupOf(-1, 0)); size_t tris[3] = { soups[0].tris(), 0, 0 }; int levels = 1;
    if (lods) {
        d.lod.push_back({}); size_t pieces = PCS.size();
        for (int l = 1; l < 3; ++l) { LOD = l; resetBuild(); r.build();
            if (PCS.size() != pieces) { d.report.add("lod", kFail, "level %d built %zu pieces, level 0 %zu: a recipe must build the same pieces at every level", l, PCS.size(), pieces); d.lod.resize(1); break; }
            for (size_t k = 0; k < PCS.size(); ++k) { PCS[k].px = rects[k].px; PCS[k].py = rects[k].py; PCS[k].pw = rects[k].pw; PCS[k].ph = rects[k].ph; }
            ViewPose vp = poseOf(r, 0); std::vector<DMesh> row; for (int k = 0; k < d.atlases; ++k) row.push_back(posed(k, vp, rects, r.lods.minArea[l])); d.lod.push_back(std::move(row));
            soups.push_back(soupOf(-1, r.lods.minArea[l])); tris[l] = soups.back().tris(); levels = l + 1; }
        LOD = 0; if (d.lod.size() > 1) checkLods(d.report, soups, r.lods.dist); else d.lod.clear();
    } else d.report.add("lod", kNA, quick ? "left out of the quick draft" : "left out (-nolod)");
    double texBytes = 0; for (const AtlasSpec& s : r.atlases) texBytes += (double)s.sizeHi * s.sizeHi * 12 * 4 / 3;
    checkBudget(d.report, r.budget, tris, levels, texBytes);
    for (int l = 0; l < 3; ++l) d.lodDist[l] = r.lods.dist[l];
    double tLods = lap();
    if (!badSet.empty() || !unusedParams().empty()) { std::string s; for (auto& k : badSet) s += " " + k + " (not a number)"; for (auto& k : unusedParams()) s += " " + k + " (no such knob)"; d.report.add("knobs", kWarn, "-set ignored:%s", s.c_str()); }
    d.params = params(); d.shots = r.view.shots; d.hasFocus = r.view.hasFocus; d.focus = r.view.focus; d.hasThing = r.data != nullptr; d.thing = THING;
    // the numbers
    Vec3 sz = bhi - blo; snprintf(b, sizeof b, "%s: %zu pieces, %zu verts, tris %zu / %zu / %zu, bounds %.2f x %.2f x %.2f m", r.name.c_str(), PCS.size(), vc, tris[0], tris[1], tris[2], sz.x, sz.y, sz.z); d.notes.push_back(b);
    std::string at; for (int k = 0; k < d.atlases; ++k) { snprintf(b, sizeof b, "%satlas %d %d px (ships %d) %.0f texels/m fill %.0f%%", k ? ", " : "", k, AT[k].N, r.atlases[k].sizeHi, AT[k].ppm, AT[k].fill*100); at += b; }
    snprintf(b, sizeof b, "%s, textures %.1f MB as RGBA with mips", at.c_str(), texBytes/1048576); d.notes.push_back(b);
    if (quick) d.notes.push_back("quick draft: occlusion 16 rays, maps at half size, no levels of detail");
    d.seconds = now() - t0;
    snprintf(b, sizeof b, "times: build %.2f s, occlusion %.2f, bake %.2f, maps %.2f, checks %.2f, levels %.2f, run %.2f s", tBuild, tAo, tBake, tMaps, tChecks, tLods, d.seconds); d.notes.push_back(b);
    for (const std::string& s : d.notes) fprintf(lg, "%s\n", s.c_str());
    for (const CheckLine& l : d.report.lines) fprintf(lg, "%-5s %s: %s\n", Report::levelName(l.level), l.name.c_str(), l.text.c_str());
    fflush(lg);
    return true;
}

bool renderSheet(Viewer& v, const Draft& d, const std::vector<std::string>& head, Image& sheet, std::vector<ViewShot>& shots, std::vector<Image>& renders, std::string& err) {
    float aspect = (float)v.width() / std::max(1, v.height());
    shots = sheetShots(d.shots, d.lo, d.hi, aspect, d.hasThing, d.lodDist, (int)d.lod.size(), d.hasFocus ? &d.focus : nullptr);
    v.setShots(shots); renders.clear(); std::vector<std::string> names;
    for (const ViewShot& s : shots) { Image im; if (!v.shot(s, im)) { err = "the window was closed"; return false; } renders.push_back(std::move(im)); names.push_back(s.name); }
    Soup soup; draftSoup(d, 0, soup); int tw = 360, th = (int)(360.f*v.height()/std::max(1, v.width()));
    std::vector<Image> all = renders; // the closest framing shot shows the triangles; a whole view is a dark blot
    size_t wi = 0; for (size_t i = 0; i < shots.size(); ++i) if (shots[i].light == kDay && !shots[i].overlay && shots[i].pose == 0 && shots[i].dist < shots[wi].dist) wi = i;
    all.push_back(wireImage(soup, shots[wi], tw, th)); names.push_back("wire " + shots[wi].name);
    sheet = sheetImage(d, names, all, head);
    return true;
}

int forgeRun(Recipe r, const std::string& a) {
    FILE* lg = nullptr; fopen_s(&lg, "forge.log", "w"); if (!lg) return 1;
    double t0 = forge::now();
    if (hasArg(a, "-export")) {
        bool hi = hasArg(a, "-hi"); resetParams(); setParams(a);
        if (r.setup) r.setup();
        LOD = 0; ROT0.clear(); resetBuild(); r.build();
        THING = ThingData(); THING.name = r.name; if (r.data) r.data();
        Vec3 blo, bhi; piecesBounds(blo, bhi);
        std::vector<std::string> issues = r.data ? checkThing(THING, blo, bhi) : std::vector<std::string>();
        for (const std::string& m : issues) { fprintf(lg, "thing: %s\n", m.c_str()); fprintf(stderr, "[forge] %s: %s\n", r.name.c_str(), m.c_str()); }
        size_t tri[kMaxAtlases] = {}, vc = 0; int bad = 0;
        for (Piece& P : PCS) { tri[P.atlas] += P.ix.size()/3; vc += P.v.size(); for (Vtx& v : P.v) if (!(v.p.x == v.p.x) || !(v.n.x == v.n.x)) { ++bad; v.p = Vec3(0,0,0); v.n = Vec3(0,1,0); v.t = Vec3(1,0,0); } }
        fprintf(lg,"%s: pieces %zu tris", r.name.c_str(), PCS.size());
        for (size_t k = 0; k < r.atlases.size(); ++k) fprintf(lg," %s %zu", k < r.partNames.size() ? r.partNames[k].c_str() : "part", tri[k]);
        fprintf(lg," verts %zu nan %d  %.2fs\n", vc, bad, forge::now()-t0);
        fprintf(lg,"bounds %.3f %.3f %.3f  %.3f %.3f %.3f\n", blo.x, blo.y, blo.z, bhi.x, bhi.y, bhi.z); fflush(lg);
        bakeAO(r.ao); fprintf(lg,"ao %.2fs\n",forge::now()-t0); fflush(lg);
        for (size_t k = 0; k < r.atlases.size(); ++k) bakeAtlas((int)k, hi ? r.atlases[k].sizeHi : r.atlases[k].sizeLo);
        fprintf(lg,"bake %.2fs  ppm", forge::now()-t0); for (size_t k = 0; k < r.atlases.size(); ++k) fprintf(lg," %.0f", AT[k].ppm);
        fprintf(lg,"  fill"); for (size_t k = 0; k < r.atlases.size(); ++k) fprintf(lg," %.2f", AT[k].fill); fprintf(lg,"\n"); fflush(lg);
        if (!hasArg(a, "-nowrite")) for (size_t k = 0; k < r.atlases.size(); ++k) writeAtlas((int)k, r.atlases[k].dir, r.atlases[k].prefix);
        fprintf(lg,"written %.2fs\n",forge::now()-t0); fflush(lg);
        bool ok = writeMeshLevels(r.meshFile, (int)r.atlases.size(), [&] { r.build(); }, r.lods, lg, r.partNames);
        if (ok && r.data) {
            std::string tp = r.meshFile; size_t dot = tp.rfind('.'); if (dot != std::string::npos && tp.find_first_of("/\\", dot) == std::string::npos) tp.resize(dot); tp += ".thing";
            std::string mf = r.meshFile; size_t sl = mf.find_last_of("/\\"); if (sl != std::string::npos) mf = mf.substr(sl+1);
            std::vector<std::string> extra; char b[256];
            snprintf(b, sizeof b, "mesh %s parts %zu", mf.c_str(), r.atlases.size()); extra.push_back(b);
            for (size_t k = 0; k < r.atlases.size(); ++k) { snprintf(b, sizeof b, "atlas %zu %s %s", k, r.atlases[k].dir.c_str(), r.atlases[k].prefix.c_str()); extra.push_back(b); }
            snprintf(b, sizeof b, "bounds %.5f %.5f %.5f %.5f %.5f %.5f", blo.x, blo.y, blo.z, bhi.x, bhi.y, bhi.z); extra.push_back(b);
            ok = writeThing(tp, THING, extra); fprintf(lg, "thing %s %s\n", tp.c_str(), ok ? "written" : "NOT WRITTEN");
            if (!issues.empty()) { fprintf(lg, "thing data has %zu problem(s)\n", issues.size()); ok = false; }
        }
        fprintf(lg,"exported %.2fs\n",forge::now()-t0); fclose(lg); return ok ? 0 : 2;
    }
    std::string dir = argValue(a, "-draft"); bool host = !dir.empty(); if (!host) dir = "forge_draft"; dir = absPath(dir);
    Draft d; if (!makeDraft(r, a, dir, d, lg)) { fclose(lg); return 3; }
    if (!writeDraft(dir, d)) { fprintf(lg, "cannot write the draft to %s\n", dir.c_str()); fclose(lg); return 4; }
    fprintf(lg, "draft %s %.2fs\n", dir.c_str(), forge::now()-t0); fflush(lg);
    if (host || hasArg(a, "-noview")) { fclose(lg); return 0; }
    Viewer v; std::string err; Image sheet; std::vector<ViewShot> shots; std::vector<Image> renders;
    if (!v.open(r.view.title, r.view.width, r.view.height, err) || !v.load(d, err) || !renderSheet(v, d, {}, sheet, shots, renders, err)) { fprintf(lg, "view: %s\n", err.c_str()); fclose(lg); return 1; }
    writePng("sheet.png", sheet);
    fprintf(lg,"done %.2fs\n",forge::now()-t0); fclose(lg); return 0;
}

int forgeMain(Recipe (*mk)(), int argc, char** argv) {
    std::string a; for (int i = 1; i < argc; ++i) { if (i > 1) a += ' '; std::string s = argv[i]; if (s.find(' ') != std::string::npos) s = "\"" + s + "\""; a += s; }
    return forgeRun(mk(), a);
}
