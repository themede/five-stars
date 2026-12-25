// scalp.cpp - the person hair is grown on: skin, scalp and marks. Apart from grow.cpp
// because everything of the anatomy is in here and takes two minutes to compile.
// Made as forge/recipes/person/anatomy_skin.cpp makes it, so roots sit on that very mesh.
#include "../../forge/lib/anatomy/person.h"
#include "../../forge/lib/anatomy/maps.h"
#include "scalp.h"

void makeScalp(bool f, int seed, pm::HairSkin& s, std::vector<uint32_t>& scalp, std::vector<float>& line, hair::Marks& m) {
    using namespace anat;
    Who w = personWho((uint32_t)seed, f); Body B = person(w); maps::Skin k(B, maps::Tone::of(f, false), maps::Way::Ours);
    skin::Flesh F(B); skin::GameMesh W = skin::wear(F); if (seed) skin::bend(W, [&](const Vec3& p) { return uneven(B, p); });
    s.p = W.p; s.n = W.n; s.tri = W.tris(0); s.head = B.rig.skel.bindWorldPos[B.rig.head]; s.chest = B.rig.skel.bindWorldPos[B.rig.chest]; scalp.clear(); line.clear();
    for (const Vec3& p : s.p) line.push_back(p.y > 1.4f ? k.hairline(p) : -1);
    for (uint32_t t = 0; t*3 < s.tri.size(); ++t) { const int c = W.chart[0][t/2]; if (c != skin::cHead && c != skin::cCrown) continue; const uint32_t* i = &s.tri[t*3]; if (std::max(line[i[0]], std::max(line[i[1]], line[i[2]])) > 0 && s.p[i[0]].y > B.at("ear_canal").y - .10f) scalp.push_back(t); }
    m.ear = B.at("ear_canal"); m.brow = B.at("glabella"); m.chin = B.at("chin"); m.vertex = B.at("vertex"); m.side = B.at("exocanthion").x + .020f;
}
