// skin_mix.inl - every body as a mix of a few. All meshes of `wear` have the same
// vertices, faces, unwrap and weights, so a person is the base body plus stored
// differences. Part of skin.h; the set was chosen by measuring (docs/anatomy/skin.md).
//
//   ShapeSet s = shapesOf(female, make)   builds the stored bodies, once, in the forge
//   GameMesh g = mixed(s, who)            any muscle, fat, place, age, tension, frame
//   s.head(mesh)                          the difference of one person's own head
//
// Muscle is stored for the whole body twice, wasted and huge, and shared out between
// the ten groups by masks; so is tension. Mixing runs once, when the body changes.

enum ShapeId { sWasted, sHuge, sDry, sStout, sObese, sBelly, sHips, sOld, sTense, sFrame };      // against the base: ordinary, muscle .5, fat .3, 30 years
struct FrameAxis { const char* name; float Variation::*v; };
constexpr FrameAxis kFrame[] = { {"ribDepth",&Variation::ribDepth}, {"ribWidth",&Variation::ribWidth}, {"waist",&Variation::waist}, {"pelvis",&Variation::pelvis}, {"boneThick",&Variation::boneThick}, {"hands",&Variation::hands},
                                 {"feet",&Variation::feet}, {"calf",&Variation::calf}, {"buttocks",&Variation::buttocks}, {"breast",&Variation::breast}, {"belly",&Variation::belly} };
constexpr int kFrameAxes = (int)(sizeof kFrame/sizeof kFrame[0]), kShapes = sFrame + kFrameAxes; constexpr float kFrameStep = 2;
inline const char* shapeName(int s) { static const char* n[] = { "wasted", "huge", "dry", "stout", "obese", "belly", "hips", "old", "tense" }; return s < sFrame ? n[s] : kFrame[s-sFrame].name; }
inline Who whoOf(int s, bool female) {
    Who w; w.female = female;
    switch (s) { case sWasted: w.shape.setMuscle(0); break; case sHuge: w.shape.setMuscle(2); break; case sDry: w.shape.fat = 0; break; case sStout: w.shape.fat = 1; break; case sObese: w.shape.fat = 2; break;
        case sBelly: case sHips: w.shape.fat = 1; w.shape.fatPlace = s == sBelly ? -1.f : 1.f; break; case sOld: w.age = 75; break; case sTense: for (float& t : w.tense) t = 1; break; default: if (s >= sFrame) w.v.*kFrame[s-sFrame].v = kFrameStep; }
    return w;
}
// Differences of the points in hundredths of a millimetre; points that hardly move are left out.
struct Shape {
    std::vector<uint8_t> has; std::vector<int16_t> d; static constexpr float kUnit = 1e-5f;
    Shape() {} Shape(const std::vector<Vec3>& a, const std::vector<Vec3>& from, float least = 5e-5f) : has((a.size()+7)/8, 0) {
        for (size_t i = 0; i < a.size(); ++i) { const Vec3 q = a[i]-from[i]; if (lengthSq(q) < least*least) continue; has[i>>3] |= (uint8_t)(1<<(i&7)); for (float x : {q.x,q.y,q.z}) d.push_back((int16_t)std::lround(clampf(x/kUnit, -32767.f, 32767.f))); } }
    size_t bytes() const { return has.size() + d.size()*2; }
    template<class K> void add(std::vector<Vec3>& p, const K& k) const { size_t j = 0; for (size_t i = 0; i < p.size(); ++i) { if (!(i&7) && !has[i>>3]) { i += 7; continue; } if (has[i>>3]>>(i&7)&1) { const float s = k(i)*kUnit; p[i] = p[i] + Vec3(d[j]*s, d[j+1]*s, d[j+2]*s); j += 3; } } }
};
struct ShapeSet {
    GameMesh like; std::vector<Around> at;               // faces, weights and unwrap of everyone; the base body
    std::vector<Vec3> base; Shape s[kShapes]; std::vector<uint8_t> mask[kMuscleGroups];      // points of the three levels one after another
    static std::vector<Vec3> row(const GameMesh& g) { std::vector<Vec3> o = g.p; for (int l = 1; l < 3; ++l) o.insert(o.end(), g.bind(l).begin(), g.bind(l).end()); return o; }
    size_t bytes() const { size_t n = 0; for (auto& q : s) n += q.bytes(); for (auto& m : mask) n += m.size(); return n; }
    // A person's own head against the mixed one, fading out down the neck. Add it with mixed(set, who, &head).
    Shape head(const GameMesh& own, const GameMesh& mix) const {
        std::vector<Vec3> a = row(own); const std::vector<Vec3> from = row(mix); size_t i = 0; for (int l = 0; l < 3; ++l) for (size_t k = 0; k < like.count[l]; ++k, ++i) a[i] = lerp(from[i], a[i], smoothstep01((like.even[k].y-1.485f)/.07f)); return Shape(a, from); }
};
// Shares of the four fats and the three muscles a value lies between.
inline void between(const float* k, int n, float x, float* w) { for (int i = 0; i < n; ++i) w[i] = 0; int i = 0; while (i < n-2 && x > k[i+1]) ++i; const float t = saturate((x-k[i])/(k[i+1]-k[i])); w[i] = 1-t; w[i+1] = t; }

// In the armpit and between the buttocks the points of a level lie crowded and every body settles them its own
// way; there the stored differences are evened out once, so that sums of them stay smooth.
inline void calmPit(std::vector<Vec3>& a, const std::vector<Vec3>& from, const GameMesh& g, const std::vector<Around>& at) {
    size_t o = 0; for (int l = 0; l < 3; ++l) { const size_t n = g.count[l]; std::vector<std::pair<int,float>> zone; for (size_t i = 0; i < n; ++i) { const Vec3& e = g.even[i]; const float r = length(Vec3((std::fabs(e.x)-.185f)/.075f, (e.y-1.325f)/.105f, e.z/.115f)), r2 = length(Vec3(e.x/.075f, (e.y-.875f)/.120f, (e.z+.070f)/.150f)), k = std::max(1-smoothstep01((r-.55f)/.45f), 1-smoothstep01((r2-.30f)/.70f)); if (k > 0) zone.push_back({(int)i, k}); }
        std::vector<Vec3> q(zone.size()); const int times = l == 0 ? 120 : l == 1 ? 32 : 8; for (int t = 0; t < times; ++t) { for (size_t j = 0; j < zone.size(); ++j) { const int v = zone[j].first; Vec3 c(0,0,0); for (int k : at[l].next[v]) c = c + a[o+k]-from[o+k]; q[j] = from[o+v] + lerp(a[o+v]-from[o+v], c*(1.f/at[l].next[v].size()), .6f*zone[j].second); } for (size_t j = 0; j < zone.size(); ++j) a[o+zone[j].first] = q[j]; } o += n; }
}
template<class Make> ShapeSet shapesOf(bool female, const Make& make, const ShapeSet* masksOf = nullptr) {
    ShapeSet S; { Who w; w.female = female; S.like = make(w); } S.base = ShapeSet::row(S.like); for (int l = 0; l < 3; ++l) S.at.emplace_back(S.like.f[l], S.like.count[l]);
    std::vector<std::vector<Vec3>> part(kMuscleGroups); std::vector<Vec3> stout; std::atomic<int> next{0}; const int jobs = kShapes + (masksOf ? 0 : (int)kMuscleGroups); std::vector<std::vector<Vec3>> got(kShapes);
    auto run = [&] { for (int i; (i = next++) < jobs;) { if (i < kShapes) got[i] = ShapeSet::row(make(whoOf(i, female))); else { Who w; w.female = female; w.shape.muscle[i-kShapes] = kMaxMuscle; part[i-kShapes] = ShapeSet::row(make(w)); } } };
    std::thread a(run), b(run); a.join(); b.join();
    for (auto& q : got) calmPit(q, S.base, S.like, S.at); for (auto& q : part) if (!q.empty()) calmPit(q, S.base, S.like, S.at);
    for (int i = 0; i < kShapes; ++i) S.s[i] = Shape(got[i], i == sBelly || i == sHips ? got[sStout] : S.base);
    if (masksOf) for (int g = 0; g < kMuscleGroups; ++g) S.mask[g] = masksOf->mask[g];
    else { for (auto& m : S.mask) m.resize(S.base.size());
        for (size_t i = 0; i < S.base.size(); ++i) { float m[kMuscleGroups], t = 0; const Vec3 all = got[sHuge][i]-S.base[i]; for (int g = 0; g < kMuscleGroups; ++g) t += m[g] = saturate(dot(part[g][i]-S.base[i], all)/std::max(1e-10f, lengthSq(all))); for (int g = 0; g < kMuscleGroups; ++g) S.mask[g][i] = (uint8_t)std::lround(255*(t > .02f ? m[g]/std::max(1.f,t) : 0.f)); } }
    return S;
}
// Where a mix folds a triangle in either pose, the difference from the base body is
// evened out round it: the base is sound in both, and a shift folds nothing.
inline void evenOut(std::vector<Vec3>& p, const std::vector<Vec3>& base, const std::vector<Face4>& f, const Around& at, const std::vector<Swing>& w) {
    std::vector<Vec3> q(p.size()), o; std::vector<uint8_t> on(p.size()); std::vector<int> hit;
    for (int round = 0; round < 14; ++round) { std::fill(on.begin(), on.end(), (uint8_t)0); hit.clear(); auto take = [&](int i) { if (!on[i]) { on[i] = 1; hit.push_back(i); } };
        for (size_t i = 0; i < p.size(); ++i) q[i] = w[i].out(p[i]);
        for (const auto* P : { &p, &q }) { const auto n = normalsOf(*P, f); for (auto& c : f) { const auto x = split(c); for (int k = 0; k < 6; k += 3) { const Vec3 a = cross((*P)[x[k+1]]-(*P)[x[k]], (*P)[x[k+2]]-(*P)[x[k]]), m = n[x[k]]+n[x[k+1]]+n[x[k+2]]; if (dot(a,m) < .004f*length(a)*length(m)) for (int j : c) take(j); } } }
        if (hit.empty()) return; for (int r = 0; r < 2+round; ++r) for (size_t e = hit.size(), i = 0; i < e; ++i) for (int k : at.next[hit[i]]) take(k);
        o.resize(hit.size()); for (int t = 0; t < 20+10*round; ++t) { for (size_t i = 0; i < hit.size(); ++i) { const int v = hit[i]; Vec3 c(0,0,0); for (int k : at.next[v]) c = c + p[k]-base[k]; o[i] = base[v] + lerp(p[v]-base[v], c*(1.f/at.next[v].size()), .5f); } for (size_t i = 0; i < hit.size(); ++i) p[hit[i]] = o[i]; } }
}
inline GameMesh mixed(const ShapeSet& S, const Who& w, const Shape* head = nullptr) {
    const double t0 = forge::now(); GameMesh g = S.like; std::vector<Vec3> p = S.base; auto all = [&](int s, float k) { if (k) S.s[s].add(p, [k](size_t) { return k; }); };
    static const float fats[] = { 0, .3f, 1, 2 }; float f[4]; between(fats, 4, clampf(w.shape.fat, 0, kMaxFat), f); all(sDry, f[0]); all(sStout, f[2]); all(sObese, f[3]);
    float less[kMuscleGroups], more[kMuscleGroups], pull[kMuscleGroups]; bool any[3] = {};
    for (int i = 0; i < kMuscleGroups; ++i) { const float m = clampf(w.shape.muscle[i], 0, kMaxMuscle); less[i] = std::max(0.f, (.5f-m)/.5f)/255; more[i] = std::max(0.f, (m-.5f)/(kMaxMuscle-.5f))/255; pull[i] = w.tense[i]/255; any[0] |= less[i] > 0; any[1] |= more[i] > 0; any[2] |= pull[i] > 0; }
    const float* by[3] = { less, more, pull }; const int id[3] = { sWasted, sHuge, sTense };
    for (int q = 0; q < 3; ++q) if (any[q]) { const float* k = by[q]; S.s[id[q]].add(p, [&S,k](size_t i) { float s = 0; for (int g = 0; g < kMuscleGroups; ++g) s += S.mask[g][i]*k[g]; return s; }); }
    if (w.shape.fatPlace) all(w.shape.fatPlace < 0 ? sBelly : sHips, std::fabs(clampf(w.shape.fatPlace, -1, 1))*std::min(w.shape.fat, 1.5f));
    all(sOld, clampf((w.age-30)/45, 0, 1.3f)); for (int i = 0; i < kFrameAxes; ++i) all(sFrame+i, clampf(w.v.*kFrame[i].v, -2.5f, 2.5f)/kFrameStep);
    if (head) head->add(p, [](size_t) { return 1.f; });
    size_t o = 0; for (int l = 0; l < 3; ++l) { std::vector<Vec3>& P = l ? g.coarse[l-1].p : g.p; for (Vec3& q : P) q = p[o++]; }
    g.tangled = g.folded = 0; for (int l = 0; l < 3; ++l) { Placed* c = l ? &g.coarse[l-1] : nullptr; const auto settle = [&](int turns) { return bothPoses(g.count[l], g.f[l], S.at[l], g.swing, l ? c->p : g.p, l ? c->n : g.n, l ? c->open : g.open, l ? c->openN : g.openN, turns, .012f); }; auto r = settle(5);      // light repairs first: the heavy one moves points visibly
        if (r.first+r.second) { evenOut(l ? c->p : g.p, S.like.bind(l), g.f[l], S.at[l], g.swing); r = settle(5); if (r.first+r.second) r = settle(40); } g.tangled += r.first; g.folded += r.second; }
    g.seconds = forge::now()-t0; return g;
}
// Moves every point of the finished mesh by `f` (uneven() of person.h) and draws the normals again.
template<class F> void bend(GameMesh& g, const F& f) {
    for (int l = 0; l < 3; ++l) { auto& p = l ? g.coarse[l-1].p : g.p; auto& n = l ? g.coarse[l-1].n : g.n; auto& o = l ? g.coarse[l-1].open : g.open; const auto was = normalsOf(p, g.f[l]); std::vector<uint8_t> moved(p.size(), 0); for (size_t i = 0; i < p.size(); ++i) { const Vec3 q = f(p[i]); moved[i] = lengthSq(q-p[i]) > 0; p[i] = q; }
        { const auto shifted = p; untangle(p, g.f[l], Around(g.f[l], p.size()), nullptr, 40, .01f); for (size_t i = 0; i < p.size(); ++i) { if (lengthSq(p[i]-shifted[i]) > 0) moved[i] = 1; o[i] = g.swing[i].out(p[i]); } }      // a shift can turn a thin triangle of the ear over
        const auto now = normalsOf(p, g.f[l]); for (size_t i = 0; i < p.size(); ++i) if (moved[i]) n[i] = normalizeSafe(n[i] + now[i]-was[i], n[i]); }
}
// What the body takes up, m3, and weighs, kg: fat .9 and the rest 1.1 of water.
inline float volumeOf(const GameMesh& g) { double v = 0; for (auto& q : g.f[0]) { const auto x = split(q); for (int k = 0; k < 6; k += 3) v += dot(g.open[x[k]], cross(g.open[x[k+1]], g.open[x[k+2]]))/6; } return (float)v; }
inline float weightOf(float volume, const Who& w) { const float f = fatShareOf(w.shape.fat, w.female); return volume*1000/(f/.9f + (1-f)/1.1f); }
