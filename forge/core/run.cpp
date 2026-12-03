// run.cpp - see run.h.
#include "run.h"
#include <windows.h>

static bool hasArg(const std::string& a, const char* k) {
    size_t p = 0, n = strlen(k);
    while ((p = a.find(k, p)) != std::string::npos) { bool startOk = p == 0 || a[p-1] == ' ', endOk = p+n == a.size() || a[p+n] == ' '; if (startOk && endOk) return true; p += n; }
    return false;
}

int forgeRun(Recipe r, const std::string& a) {
    using forge::now;
    bool hi = hasArg(a, "-hi"), wrTex = !hasArg(a, "-nowrite"), doExport = hasArg(a, "-export"), noView = hasArg(a, "-noview");
    int only = -1; { size_t p = a.find("-only "); if (p != std::string::npos) only = atoi(a.c_str()+p+6); }
    FILE* lg = nullptr; fopen_s(&lg, "forge.log", "w"); if (!lg) return 1;
    double t0 = now();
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
    fprintf(lg," verts %zu nan %d  %.2fs\n", vc, bad, now()-t0);
    fprintf(lg,"bounds %.3f %.3f %.3f  %.3f %.3f %.3f\n", blo.x, blo.y, blo.z, bhi.x, bhi.y, bhi.z); fflush(lg);
    bakeAO(r.ao); fprintf(lg,"ao %.2fs\n",now()-t0); fflush(lg);
    for (size_t k = 0; k < r.atlases.size(); ++k) bakeAtlas((int)k, hi ? r.atlases[k].sizeHi : r.atlases[k].sizeLo);
    fprintf(lg,"bake %.2fs  ppm", now()-t0); for (size_t k = 0; k < r.atlases.size(); ++k) fprintf(lg," %.0f", AT[k].ppm);
    fprintf(lg,"  fill"); for (size_t k = 0; k < r.atlases.size(); ++k) fprintf(lg," %.2f", AT[k].fill); fprintf(lg,"\n"); fflush(lg);
    if (wrTex) for (size_t k = 0; k < r.atlases.size(); ++k) writeAtlas((int)k, r.atlases[k].dir, r.atlases[k].prefix);
    fprintf(lg,"written %.2fs\n",now()-t0); fflush(lg);
    if (doExport) {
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
        fprintf(lg,"exported %.2fs\n",now()-t0); fclose(lg); return ok ? 0 : 2;
    }
    if (noView) { fclose(lg); return 0; }
    ViewSetup v = r.view; v.atlases = (int)r.atlases.size(); v.only = only; v.mapDirs.clear(); if (r.data) v.thing = &THING;
    for (const AtlasSpec& s : r.atlases) v.mapDirs.push_back(s.dir);
    char line[160]; snprintf(line, sizeof line, "%s  %zu pieces  %zu verts  atlas %d  %.1f s", r.name.c_str(), PCS.size(), vc, AT[0].N, now()-t0); v.notes.insert(v.notes.begin(), line);
    int rc = runViewer(v, lg);
    fprintf(lg,"done %.2fs\n",now()-t0); fclose(lg); return rc;
}

int forgeMain(Recipe (*mk)(), int argc, char** argv) {
    std::string a; for (int i = 1; i < argc; ++i) { if (i > 1) a += ' '; a += argv[i]; }
    return forgeRun(mk(), a);
}
