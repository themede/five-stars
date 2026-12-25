// grow.cpp - grows a hairstyle on one of our people and writes <out>.hair.
//   tools\hair\hair.bat grow out.hair [-f] [-seed N] [-guides N] [-hairs N] [-from other.hair] [-fresh]
// The person is made by scalp.cpp as the recipe anatomy_skin makes it. With -from the style is not grown but
// laid on this head: roots by triangle and place, the proof that a style fits another head.
#include "scalp.h"
#include <cstdio>
#include <cstring>

int main(int argc, char** argv) {
    std::string out = argc > 1 ? argv[1] : "bob.hair", from; bool f = false, fresh = false; int seed = 0; hair::Style st;
    for (int i = 2; i < argc; ++i) { auto next = [&] { return i + 1 < argc ? argv[++i] : (char*)"0"; };
        if (!strcmp(argv[i], "-f")) f = true; else if (!strcmp(argv[i], "-seed")) seed = atoi(next()); else if (!strcmp(argv[i], "-guides")) st.guides = atoi(next()); else if (!strcmp(argv[i], "-hairs")) st.hairs = atoi(next());
        else if (!strcmp(argv[i], "-fresh")) fresh = true; else if (!strcmp(argv[i], "-from")) from = next(); else { printf("unknown: %s\n", argv[i]); return 2; } }
    // Making a person takes a minute, so its skin is kept: -fresh after any change of shape.
    const double t0 = forge::now(); pm::HairSkin s; hair::Scalp sc; hair::Marks m; std::vector<float> line;
    const std::string kept = "build/forge/hair/skin_" + std::string(f ? "f" : "m") + std::to_string(seed) + ".bin";
    auto pass = [&](FILE* h, bool in) { bool ok = true; auto raw = [&](void* p, size_t n) { ok = ok && (in ? fread(p, 1, n, h) : fwrite(p, 1, n, h)) == n; };
        auto vec = [&](auto& v) { uint32_t n = (uint32_t)v.size(); raw(&n, 4); if (in && ok && n < 20000000) v.resize(n); if (ok) raw(v.data(), v.size()*sizeof(v[0])); }; vec(s.p); vec(s.n); vec(s.tri); vec(sc.tri); vec(line); raw(&s.head, 12); raw(&s.chest, 12); raw(&m, sizeof m); return ok; };
    FILE* h = nullptr; bool have = !fresh && !fopen_s(&h, kept.c_str(), "rb") && h && pass(h, true); if (h) fclose(h);
    if (!have) {
        makeScalp(f, seed, s, sc.tri, line, m);
        if (!fopen_s(&h, kept.c_str(), "wb") && h) { pass(h, false); fclose(h); }
    }
    const double t1 = forge::now(); st.cutY = m.chin.y + .030f;
    sc.at = [&](const pm::HairRoot& r) { const uint32_t* i = &s.tri[r.tri*3]; return line[i[0]]*(1 - r.u - r.v) + line[i[1]]*r.u + line[i[2]]*r.v; };
    printf("chest from head %.3f %.3f %.3f, ", s.chest.x - s.head.x, s.chest.y - s.head.y, s.chest.z - s.head.z); printf("head bone y %.3f, ear %.3f %.3f %.3f, chin y %.3f, top y %.3f, %zu scalp triangles\n", s.head.y, m.ear.x, m.ear.y, m.ear.z, m.chin.y, m.vertex.y, sc.tri.size());
    pm::HairAsset a; std::string err;
    if (!from.empty()) { if (!a.load(from, err)) { printf("%s\n", err.c_str()); return 1; } a.layOn(s); }
    else { a = hair::grow(s, sc, m, st, 7); a.name = "bob"; }
    const double t2 = forge::now(); const auto sag0 = hair::hold(a, s, 0), sag = hair::hold(a, s, from.empty() ? 60 : 30); const double t3 = forge::now();
    float lo = 9, hi = 0, off = 0; for (float q : a.seg) { lo = std::min(lo, q*15); hi = std::max(hi, q*15); } int in = 0; for (size_t i = 0; i < a.rest.size(); ++i) if (i % 16 > 1 && a.head.at(hair::v3(a.rest[i])) < 0) ++in;
    for (size_t i = 0; i < a.strand.size(); ++i) off = std::max(off, std::fabs(a.head.at(Vec3(a.strand[i].root[0], a.strand[i].root[1], a.strand[i].root[2]))));
    printf("%d guides %.0f to %.0f mm long, %zu hairs; %d guide points inside the head; roots at most %.1f mm off the skin\n", a.guides(), lo*1000, hi*1000, a.strand.size(), in, off*1000);
    printf("sag before %.1f mm (worst %.0f), after %.1f mm (worst %.0f)\nperson %.1f s, growth %.1f s, rest %.1f s\n", sag0.first*1000, sag0.second*1000, sag.first*1000, sag.second*1000, t1 - t0, t2 - t1, t3 - t2);
    if (getenv("PM_HAIR_SAG")) hair::sagTable(a, s);
    if (!a.save(out)) { printf("cannot write %s\n", out.c_str()); return 1; } printf("%s\n", out.c_str()); return 0;
}
