// tools/people - makes assets/character/people: people.mesh (a library of parts
// on the reference rig) and people.tex (the shared atlases, block compressed).
//   people_gen [-lo] [-only heads] [-o dir]
#include "atlas.h"
#if __has_include("parts.h")
#include "parts.h"
#else
inline void registerParts() {}
#endif

static FaceP mapRef(int map) {          // the skull each face map is painted on
    int sex = map >> 1; FaceP p = archetype(sex, 0), m; m = p; Rng r(1);
    // an average of the sex, so no single face is baked into everyone
    FaceP a; a.sex = sex; a.tone = 0;
    if (sex) { a.brow = .15f; a.jawW = .905f; a.chinW = .84f; a.jawY = .35f; a.chinZ = -.25f; a.chinY = .28f; a.lipU = 1.12f; a.lipL = 1.10f; a.noseW = .90f; a.noseZ = -.18f; a.tipR = .92f; a.tipUp = .16f; a.eyeO = 1.06f; a.eyeW = 1.02f; a.browY = .10f; a.muzzle = -.05f; a.mouthW = .97f; a.fat = .15f; a.tilt = .06f; }
    else { a.brow = .95f; a.lipU = .92f; a.lipL = .95f; a.noseZ = .10f; a.eyeO = .98f; a.browY = -.05f; a.mouthW = 1.03f; }
    if (map & 1) { a.age = .7f; a.droop = .3f; a.fat += .15f; }
    return a;
}
int main(int argc, char** argv) {
    bool lo = false, onlyHeads = false; std::string dir = "."; for (int i = 1; i < argc; ++i) { std::string a = argv[i]; if (a == "-lo") lo = true; else if (a == "-heads") onlyHeads = true; else if (a == "-o" && i+1 < argc) dir = argv[++i]; }
    const int N = lo ? 1024 : 2048; double t0 = nowS(); RIG.build(); FILE* lg = fopen((dir+"/people_gen.log").c_str(),"w"); if (!lg) lg = stdout;
    // ---- heads
    for (int sex = 0; sex < 2; ++sex) {
        Part P; memset(&P.h,0,sizeof(P.h)); strcpy(P.h.name,sex ? "head_f" : "head_m"); P.h.slot = psHead; P.h.sex = (uint8_t)(sex ? 2 : 1); P.h.shapes = kShapes; P.h.flags = 0; P.head.rig.resize(kShapes); for (int l = 0; l < 3; ++l) P.head.shape[l].resize(kShapes);
        par(kShapes*3,[&](int j) { int i = j%kShapes, l = j/kShapes; Skull sk; sk.init(archetype(sex,i)); sk.R = sk.rows(); buildHead(sk,l,P.head.shape[l][i]);
            if (l == 0) { PersonFaceRig& r = P.head.rig[i]; Vec3 a = sk.world(Vec3(-sk.eC.x,sk.eC.y,sk.eC.z)), b = sk.world(sk.eC), jw = sk.world(Vec3(0,-1.6f,.6f)); r.eyeL[0]=a.x; r.eyeL[1]=a.y; r.eyeL[2]=a.z; r.eyeR[0]=b.x; r.eyeR[1]=b.y; r.eyeR[2]=b.z; r.eyeRadius = .012f*sk.k; r.jaw[0]=jw.x; r.jaw[1]=jw.y; r.jaw[2]=jw.z; float mo = 0; for (int q = 0; q < 16; ++q) { float t = -1+2*q/15.f; mo = std::max(mo,sk.lidUp(t)-sk.lidLo(t)); } r.lidOpen = mo/1.36f; r.age = sk.f.age; r.tone = (float)sk.f.tone; r.pad = 0; } });
        PARTS.push_back(std::move(P));
    }
    fprintf(lg,"heads %.1fs\n",nowS()-t0); fflush(lg);
    for (int s = 0; s < kSlices; ++s) initAtlas(AT[s],N);
    if (!onlyHeads) registerParts();
    for (Part& P : PARTS) if (P.build) for (int l = 0; l < 3; ++l) buildPart(P,l);
    fprintf(lg,"parts built %.1fs\n",nowS()-t0); fflush(lg);
    for (Part& P : PARTS) if (P.build) bakePartAO(P);
    fprintf(lg,"ao %.1fs\n",nowS()-t0); fflush(lg);
    for (int s = 1; s < kSlices; ++s) packSlice(s,N); shareRects();
    for (int m = 0; m < 4; ++m) bakeFace(m,N,mapRef(m),(m&1) != 0,m == 2 ? .55f : m == 0 ? .12f : .1f,m == 2 ? .42f : m == 3 ? .25f : 0.f);
    fprintf(lg,"faces %.1fs\n",nowS()-t0); fflush(lg);
    for (int s = 1; s < kSlices; ++s) bakeSlice(s,N); for (int s = 0; s < kSlices; ++s) dilate(AT[s],s == 0 ? 2 : 10);
    for (int s = 0; s < kSlices; ++s) { fprintf(lg,"slice %d: %.0f texels/m, %.0f%% full\n",s,AT[s].ppm,AT[s].fill*100); char nm[64]; sprintf(nm,"/atlas%d.bmp",s); previewSlice((dir+nm).c_str(),s); }
    fprintf(lg,"bake %.1fs\n",nowS()-t0); fflush(lg);
    // ---- files
    FILE* f = fopen((dir+"/people.mesh").c_str(),"wb"); if (!f) { printf("cannot write people.mesh\n"); return 1; }
    uint32_t head[4+8] = { kPeopleMagic, kPeopleVersion, (uint32_t)sizeof(PersonVertex), (uint32_t)PARTS.size() }; float* pp = (float*)&head[4]; for (int s = 0; s < 8; ++s) pp[s] = AT[s].ppm > 0 ? (float)N/AT[s].ppm : 1.f; fwrite(head,4,12,f);
    for (Part& P : PARTS) exportPart(f,P,lg); fclose(f);
    writeTex((dir+"/people.tex").c_str(),N); fprintf(lg,"done %.1fs\n",nowS()-t0); if (lg != stdout) fclose(lg); return 0;
}
