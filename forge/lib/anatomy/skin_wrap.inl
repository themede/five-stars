// skin_wrap.inl - the cage laid on a body: rays find the skin, every quad is cut
// in four twice, the points settle on the field, and the arms and legs are folded
// back into the bind pose by the inverse of the weights. Part of skin.h.
//
// The three levels are the same points: the first `count[2]` of the full mesh are
// the cage, the first `count[1]` the middle level. So one unwrap, one set of
// weights and one numbering serve every level of every person.
struct Sheet4 {                                          // one level while it is being made
    std::vector<Vec3> p, rest; std::vector<Face4> f; std::vector<uint8_t> chart, fixed, digit; std::vector<Shares> w; std::vector<float> loose, lip; std::vector<std::pair<int,int>> seam, crease;
};
inline uint64_t edgeKey(int a, int b) { if (a > b) std::swap(a,b); return ((uint64_t)(uint32_t)a << 32) | (uint32_t)b; }

inline float ownSide(float was, float x) { return std::fabs(was) < 1e-5f ? 0.f : was > 0 ? std::max(x, .0006f) : std::min(x, -.0006f); }      // thighs that touch stay two thighs
inline Vec3 settle(const Flesh& s, Vec3 p, float most, int k = 0) {
    const Vec3 from = p; for (int i = 0; i < 5; ++i) { const float d = s(p, k); if (std::fabs(d) < 2e-5f) break; const Vec3 g = s.grad(p, 6e-4f, k); const float l = lengthSq(g); if (l < .04f) break; p = p - g*clampf(d/l, -.004f, .004f); }
    const Vec3 m = p - from; const float l = length(m); return l > most ? from + m*(most/l) : p;
}
// Where a cage corner meets the skin. `missed` counts rays that found nothing.
inline Vec3 meet(const Flesh& s, const CageVert& q, bool& missed) {
    if (q.fit == kFixed) return q.p; if (q.fit == kNear) return settle(s, q.p, .004f);
    const Vec3 d = q.p - q.o; const float L = length(d), step = std::min(.002f, L*.06f); const Vec3 u = d*(1/std::max(1e-6f, L)); auto f = [&](float t) { const Vec3 p = q.o + u*t; return q.fit == kRayMeat ? s.meat(p) : s(p, q.digit); };
    const bool middle = q.o.x*q.p.x > 0 || std::fabs(q.o.x) > .02f; const float most = q.web ? L : q.beyond > 0 ? L+q.beyond : q.last ? L*1.45f+.012f : L*3.4f+.03f;
    if (q.last) { float was = f(most); for (float t = most-step; t > L*.4f; t -= step) { const float v = f(t); if (v < 0) return q.o + u*(t + step*(-v)/std::max(1e-7f, was-v)); was = v; } }
    else { bool in = false; float was = 1; for (float t = 0; t < most; t += step) { const Vec3 p = q.o + u*t; if (middle && std::fabs(q.o.x) > .02f && p.x*q.o.x < 0) return Vec3(q.o.x > 0 ? .0012f : -.0012f, p.y, p.z); const float v = f(t); if (v < 0) in = true; else if (in) return q.o + u*(t - step*v/std::max(1e-7f, v-was)); was = v; } }
    if (q.web) return q.p; if (q.beyond > 0) { Vec3 p = q.p; for (int k = 0; k < 3+(int)(6*s.w.over); ++k) p = settle(s, p, .012f); return p; } missed = true; return settle(s, q.p, .03f, q.digit);
}
inline Sheet4 divide(const Sheet4& a) {
    Sheet4 o; const size_t nv = a.p.size(); std::unordered_map<uint64_t,int> id; std::vector<std::array<int,2>> ends, faces; std::vector<std::array<int,4>> fe(a.f.size());
    for (size_t i = 0; i < a.f.size(); ++i) for (int k = 0; k < 4; ++k) { const int x = a.f[i][k], y = a.f[i][(k+1)%4]; auto r = id.insert({edgeKey(x,y),(int)ends.size()}); if (r.second) { ends.push_back({x,y}); faces.push_back({(int)i,-1}); } else faces[r.first->second][1] = (int)i; fe[i][k] = r.first->second; }
    const size_t ne = ends.size(), nf = a.f.size(); o.p.resize(nv+ne+nf); o.rest = a.rest; for (auto& e : ends) o.rest.push_back((a.rest[e[0]]+a.rest[e[1]])*.5f); for (auto& q : a.f) o.rest.push_back((a.rest[q[0]]+a.rest[q[1]]+a.rest[q[2]]+a.rest[q[3]])*.25f); o.fixed.resize(o.p.size()); o.digit.resize(o.p.size()); o.w.resize(o.p.size()); o.loose.resize(o.p.size()); o.lip = a.lip; for (auto& e : ends) o.lip.push_back(.5f*(a.lip[e[0]]+a.lip[e[1]])); for (auto& q : a.f) o.lip.push_back(.25f*(a.lip[q[0]]+a.lip[q[1]]+a.lip[q[2]]+a.lip[q[3]]));
    std::vector<Vec3> fc(nf); for (size_t i = 0; i < nf; ++i) { const Face4& q = a.f[i]; fc[i] = (a.p[q[0]]+a.p[q[1]]+a.p[q[2]]+a.p[q[3]])*.25f; uint8_t x = 1; float l = 0; Shares w{}; for (int k : q) { x &= a.fixed[k]; l += .25f*a.loose[k]; for (int b = 0; b < kBonesHere; ++b) w[b] += .25f*a.w[k][b]; } const size_t n = nv+ne+i; o.p[n] = fc[i]; o.fixed[n] = x; o.loose[n] = l; o.w[n] = w; o.digit[n] = a.digit[q[0]] == a.digit[q[2]] && a.digit[q[1]] == a.digit[q[3]] && a.digit[q[0]] == a.digit[q[1]] ? a.digit[q[0]] : 0; }
    std::set<uint64_t> sharp; for (auto& e : a.crease) sharp.insert(edgeKey(e.first,e.second)); std::vector<std::array<int,2>> along(nv, {-1,-1}); for (auto& e : a.crease) for (int k = 0; k < 2; ++k) { const int x = k ? e.second : e.first, y = k ? e.first : e.second; along[x][along[x][0] < 0 ? 0 : 1] = y; }
    std::vector<Vec3> sumF(nv, Vec3(0,0,0)), sumE(nv, Vec3(0,0,0)); std::vector<int> deg(nv, 0);
    for (size_t e = 0; e < ne; ++e) { const int x = ends[e][0], y = ends[e][1]; const Vec3 m = (a.p[x]+a.p[y])*.5f; const size_t n = nv+e; o.p[n] = sharp.count(edgeKey(x,y)) || faces[e][1] < 0 ? m : (m*2 + fc[faces[e][0]] + fc[faces[e][1]])*.25f; o.fixed[n] = a.fixed[x] & a.fixed[y]; o.digit[n] = a.digit[x] == a.digit[y] ? a.digit[x] : 0; o.loose[n] = .5f*(a.loose[x]+a.loose[y]); for (int b = 0; b < kBonesHere; ++b) o.w[n][b] = .5f*(a.w[x][b]+a.w[y][b]); sumE[x] = sumE[x]+m; sumE[y] = sumE[y]+m; }
    for (size_t i = 0; i < nf; ++i) for (int k : a.f[i]) { sumF[k] = sumF[k]+fc[i]; ++deg[k]; }
    for (size_t i = 0; i < nv; ++i) { const float n = (float)std::max(1,deg[i]); o.p[i] = along[i][1] >= 0 ? a.p[i]*.75f + (a.p[along[i][0]]+a.p[along[i][1]])*.125f : (sumF[i]*(1/n) + sumE[i]*(2/n) + a.p[i]*(n-3))*(1/n); o.fixed[i] = a.fixed[i]; o.digit[i] = a.digit[i]; o.loose[i] = a.loose[i]; o.w[i] = a.w[i]; }
    for (size_t i = 0; i < nf; ++i) for (int k = 0; k < 4; ++k) { o.f.push_back({a.f[i][k], (int)nv+fe[i][k], (int)(nv+ne+i), (int)nv+fe[i][(k+3)%4]}); o.chart.push_back(a.chart[i]); }
    auto halves = [&](const std::vector<std::pair<int,int>>& in, std::vector<std::pair<int,int>>& out) { for (auto& e : in) { const int m = (int)nv+id.at(edgeKey(e.first,e.second)); out.push_back({e.first,m}); out.push_back({m,e.second}); } }; halves(a.seam,o.seam); halves(a.crease,o.crease);
    return o;
}
// Slides points along the skin towards the middle of their neighbours, then back onto it.
inline void relax(const Flesh& s, Sheet4& m, float all, float loose, int times, float most, float least = 0) {      // least: how much even the stiff places give way
    std::vector<std::vector<int>> nb(m.p.size()); for (auto& q : m.f) for (int k = 0; k < 4; ++k) nb[q[k]].push_back(q[(k+1)%4]);      // closed and oriented: each edge once from either end
    for (int t = 0; t < times; ++t) { std::vector<Vec3> n = m.p; forge::parallelFor(64, [&](int j) { for (size_t i = j; i < m.p.size(); i += 64) { if (m.fixed[i] || nb[i].empty()) continue; const float k = std::max(m.loose[i] < 0 ? least : 0.f, all + loose*m.loose[i]); if (k <= 0 && t+1 < times) continue; Vec3 c(0,0,0); for (int x : nb[i]) c = c+m.p[x]; Vec3 d = c*(1.f/nb[i].size()) - m.p[i]; const Vec3 u = normalizeSafe(s.grad(m.p[i], 1e-3f, m.digit[i]), Vec3(0,1,0)); d = d - u*dot(d,u); n[i] = settle(s, m.p[i] + d*k, most, m.digit[i]); n[i].x = ownSide(m.p[i].x, n[i].x); } }); m.p.swap(n); }
}
// Ear, wing of the nose, lips: forms as thin as an edge of the mesh. Where the field turns
// sharper than the mesh can follow, neighbours land on different sides and the skin looks torn; evened out in space, held near the field.
inline void calm(const Flesh& s, Sheet4& m, int times) {
    std::vector<std::vector<int>> nb(m.p.size()); for (auto& q : m.f) for (int k = 0; k < 4; ++k) nb[q[k]].push_back(q[(k+1)%4]); std::vector<int> it; for (size_t i = 0; i < m.p.size(); ++i) if (m.loose[i] < -.05f && !m.fixed[i] && !m.digit[i]) it.push_back((int)i);
    std::vector<Vec3> n(it.size()); for (int t = 0; t < times; ++t) { forge::parallelFor((int)it.size(), [&](int j) { const int i = it[j]; Vec3 c(0,0,0); for (int x : nb[i]) c = c+m.p[x]; Vec3 q = lerp(m.p[i], c*(1.f/nb[i].size()), .45f*saturate(-m.loose[i]*1.5f)); if (t+2 < times) q = settle(s, q, .00035f); q.x = ownSide(m.p[i].x, q.x); n[j] = q; }); for (size_t j = 0; j < it.size(); ++j) m.p[it[j]] = n[j]; }
}
inline std::vector<Vec3> normalsOf(const std::vector<Vec3>& p, const std::vector<Face4>& f) {
    std::vector<Vec3> n(p.size(), Vec3(0,0,0)); for (auto& q : f) for (int k = 0; k < 4; ++k) { const Vec3 a = p[q[(k+3)%4]]-p[q[k]], b = p[q[(k+1)%4]]-p[q[k]]; const Vec3 c = cross(b,a); const float l = length(c), s = std::sqrt(lengthSq(a)*lengthSq(b)); if (l > 1e-14f) n[q[k]] = n[q[k]] + c*(std::asin(std::min(1.f,l/std::max(1e-14f,s)))/l); } for (Vec3& q : n) q = normalizeSafe(q, Vec3(0,1,0)); return n;
}

// Triangles that look against their own corners are smoothed out in space until
// none is left: a last resort in folds no ray can see into. Returns how many remain.
inline std::array<int,6> split(const Face4& q) { return {q[0],q[1],q[2],q[0],q[2],q[3]}; }      // always from corner 0, so the triangles too are the same for everyone
struct Around { std::vector<std::vector<int>> next, face; explicit Around(const std::vector<Face4>& f, size_t n) : next(n), face(n) { for (size_t i = 0; i < f.size(); ++i) for (int k = 0; k < 4; ++k) { next[f[i][k]].push_back(f[i][(k+1)%4]); face[f[i][k]].push_back((int)i); } } };
inline int untangle(std::vector<Vec3>& p, const std::vector<Face4>& f, const Around& at, const std::vector<uint8_t>* fixed, int times, float margin = .12f, int wide = 0) {      // wide: rings round a fault that move with it from the start
    auto n = normalsOf(p, f); std::vector<int> look(f.size()); for (size_t i = 0; i < look.size(); ++i) look[i] = (int)i;       // after the first pass only what lies near a fault is looked at
    std::vector<int> hit, more; std::vector<uint8_t> on(p.size(), 0), onF(f.size(), 0); int bad = 0;
    for (int t = 0; t <= times; ++t) { hit.clear(); bad = 0; auto take = [&](int j) { if (!on[j]) { on[j] = 1; hit.push_back(j); } };
        for (int i : look) { const auto& q = f[i]; const auto x = split(q); for (int k = 0; k < 6; k += 3) { const Vec3 c = cross(p[x[k+1]]-p[x[k]], p[x[k+2]]-p[x[k]]), m = n[x[k]]+n[x[k+1]]+n[x[k+2]]; if (dot(c,m) < margin*length(c)*length(m)) { ++bad; for (int j : q) take(j); } } }
        if (!bad && t < times && look.size() < f.size()) { n = normalsOf(p, f); look.resize(f.size()); for (size_t i = 0; i < look.size(); ++i) look[i] = (int)i; continue; }      // a last look at everything: moved points turn normals farther off
        if (!bad || t == times) break; for (int grow = std::min(12, wide + t/12); grow > 0; --grow) for (size_t e = hit.size(), i = 0; i < e; ++i) for (int x : at.next[hit[i]]) take(x);
        for (int k = 0; k < 2; ++k) { std::vector<Vec3> o(hit.size()); for (size_t i = 0; i < hit.size(); ++i) { const int v = hit[i]; o[i] = p[v]; if (fixed && (*fixed)[v]) continue; Vec3 c(0,0,0); for (int x : at.next[v]) c = c+p[x]; o[i] = lerp(p[v], c*(1.f/at.next[v].size()), .5f); o[i].x = ownSide(p[v].x, o[i].x); } for (size_t i = 0; i < hit.size(); ++i) p[hit[i]] = o[i]; }
        look.clear(); more = hit; for (int v : hit) for (int x : at.next[v]) if (!on[x]) { on[x] = 1; more.push_back(x); } for (int v : more) { on[v] = 0; for (int i : at.face[v]) if (!onF[i]) { onF[i] = 1; look.push_back(i); } }
        for (int i : look) { onF[i] = 0; for (int v : f[i]) if (!on[v]) { on[v] = 1; Vec3 s(0,0,0); for (int e : at.face[v]) for (int k = 0; k < 4; ++k) if (f[e][k] == v) { const Vec3 a = p[f[e][(k+3)%4]]-p[v], b = p[f[e][(k+1)%4]]-p[v], c = cross(b,a); const float l = length(c), m = std::sqrt(lengthSq(a)*lengthSq(b)); if (l > 1e-14f) s = s + c*(std::asin(std::min(1.f,l/std::max(1e-14f,m)))/l); } n[v] = normalizeSafe(s, Vec3(0,1,0)); } }
        for (int i : look) for (int v : f[i]) on[v] = 0; }
    return bad;
}
inline int untangle(std::vector<Vec3>& p, const std::vector<Face4>& f, const std::vector<uint8_t>& fixed, int times, float margin = .12f) { return untangle(p, f, Around(f, p.size()), &fixed, times, margin); }
struct Unwrap;
struct Placed { std::vector<Vec3> p, n, open, openN; };
// How a point goes from the bind pose to the open one: x' = Ax-By+X, y' = Bx+Ay+Y.
struct Swing { float A = 1, B = 0, X = 0, Y = 0; Vec3 out(const Vec3& p) const { return Vec3(A*p.x-B*p.y+X, B*p.x+A*p.y+Y, p.z); } Vec3 in(const Vec3& p) const { const float D = A*A+B*B, x = p.x-X, y = p.y-Y; return Vec3((A*x+B*y)/D, (A*y-B*x)/D, p.z); } };
struct GameMesh {
    std::vector<Vec3> p, n, open, openN;                 // bind pose; the open pose it was made in
    Placed coarse[2];                                    // levels 1 and 2: the same numbers, a few of the points moved so that no large triangle folds
    const std::vector<Vec3>& bind(int l) const { return l ? coarse[l-1].p : p; } const std::vector<Vec3>& bindN(int l) const { return l ? coarse[l-1].n : n; } const std::vector<Vec3>& opened(int l) const { return l ? coarse[l-1].open : open; }
    std::vector<float> lip;                              // 1 on the upper lip and what is behind it, -1 on the lower, 0 at the corners and off the mouth
    std::vector<Vec3> even; std::vector<Swing> swing;    // where each point lies on the drawn cage, the same for every person
    std::vector<BW> w;                                   // bones as in `Shares`: gameBone() gives the game's number
    std::vector<Face4> f[3]; std::vector<uint8_t> chart[3]; std::vector<std::pair<int,int>> seam[3]; size_t count[3] = {0,0,0};      // [0] the full level
    std::vector<int> armRing, legRing; bool female = false; int missed = 0, tangled = 0, folded = 0; std::vector<Vec3> lost; double seconds = 0;
    std::vector<uint32_t> tris(int level) const { std::vector<uint32_t> o; o.reserve(f[level].size()*6); for (auto& q : f[level]) for (int k : split(q)) o.push_back((uint32_t)k); return o; }
};
inline int gameBone(int b, bool female) { return b < 26 ? b : pm::fingerBone(female, (b-26)/15, (b-26)%15/3, (b-26)%3); }
// The turn a bone of the rig makes from the bind pose to the open one, about z: angle and centre.
struct Turn { float a = 0; Vec3 o; };
inline Turn openTurn(const Flesh& s, int bone) {
    if (bone >= 26) bone = (bone-26)/15 ? s.b.rig.hand[1] : s.b.rig.hand[0]; const HumanRig& g = s.b.rig;
    for (int k = 0; k < 2; ++k) { const float m = k ? 1.f : -1.f; for (int q : {g.upperarm[k],g.lowerarm[k],g.hand[k],g.handEnd[k]}) if (q == bone) return {m*kArmOut, Vec3(m*s.open.S.x,s.open.S.y,0)}; for (int q : {g.thigh[k],g.calf[k],g.foot[k],g.toe[k]}) if (q == bone) return {m*kLegOut, Vec3(m*s.open.H.x,s.open.H.y,0)}; } return {};
}
// The shares run into each other where the trunk meets the limbs (`times` rounds), and
// round the armpit (by the drawn cage, not by the person: the weights are everyone's) no edge may join two very different ones, or a raised arm tears it.
inline void blendShares(Sheet4& m, int times, float step, int most) {
    std::vector<std::vector<int>> nb(m.p.size()); for (auto& q : m.f) for (int k = 0; k < 4; ++k) nb[q[k]].push_back(q[(k+1)%4]);
    auto mix = [&](std::vector<Shares>& n, size_t i, float k) { for (int b = 0; b < kBonesHere; ++b) { float a = 0; for (int x : nb[i]) a += m.w[x][b]; n[i][b] = lerpf(m.w[i][b], a/nb[i].size(), k); } };
    for (int t = 0; t < times; ++t) { auto n = m.w; for (size_t i = 0; i < nb.size(); ++i) { const float k = .6f*saturate(m.loose[i]*3); if (k > 0) mix(n, i, k); } m.w.swap(n); }
    std::vector<int> pit; for (size_t i = 0; i < nb.size(); ++i) { const float x = std::fabs(m.rest[i].x), y = m.rest[i].y; if (y > 1.08f && y < 1.46f && x > .06f && x < .275f) pit.push_back((int)i); }
    std::vector<uint8_t> hot(nb.size()); std::vector<Shares> n = m.w;
    for (int t = 0; t < most; ++t) { std::fill(hot.begin(), hot.end(), (uint8_t)0); bool any = false; for (int i : pit) for (int x : nb[i]) { float d = 0; for (int b = 0; b < 26; ++b) d += std::fabs(m.w[x][b]-m.w[i][b]); if (.5f*d > step) { hot[i] = 1; any = true; } } if (!any) break;
        for (int i : pit) { bool near_ = hot[i]; for (int x : nb[i]) near_ |= hot[x] != 0; if (near_) mix(n, i, .6f); else n[i] = m.w[i]; } for (int i : pit) m.w[i] = n[i]; }
}
// Where a stout arm meets the trunk the points crowd in the bottom of the crease: there
// they are spread out in space, which leaves a rounded web of skin instead of a slit.
inline void openPit(Sheet4& m) {
    const Around at(m.f, m.p.size()); std::vector<uint8_t> on(m.p.size(), 0); std::vector<int> hit; auto take = [&](int i) { if (!on[i]) { on[i] = 1; hit.push_back(i); } };
    for (size_t i = 0; i < m.p.size(); ++i) { const float x = std::fabs(m.p[i].x); if (m.p[i].y < 1.24f || m.p[i].y > 1.40f || x < .13f || x > .25f) continue; float s = 1; for (int k : at.next[i]) s = std::min(s, length(m.p[k]-m.p[i])); if (s < .0015f) take((int)i); }
    std::vector<float> much(hit.size(), .5f); const int rings = 7; for (int r = 0; r < rings; ++r) { for (size_t e = hit.size(), i = 0; i < e; ++i) for (int k : at.next[hit[i]]) take(k); much.resize(hit.size(), .5f*sq(1-(float)std::max(0,r-1)/(rings-1))); }      // less and less farther out, or the edge of the repair shows
    std::vector<Vec3> o(hit.size()); for (int t = 0; t < 90; ++t) { for (size_t i = 0; i < hit.size(); ++i) { Vec3 c(0,0,0); for (int k : at.next[hit[i]]) c = c+m.p[k]; o[i] = lerp(m.p[hit[i]], c*(1.f/at.next[hit[i]].size()), much[i]); } for (size_t i = 0; i < hit.size(); ++i) m.p[hit[i]] = o[i]; }
}
// The armpit is shut in the bind pose and wide in the open one: put right in both, turn about; every level for itself.
inline std::pair<int,int> bothPoses(size_t n, const std::vector<Face4>& f, const Around& at, const std::vector<Swing>& w, std::vector<Vec3>& P, std::vector<Vec3>& N, std::vector<Vec3>& O, std::vector<Vec3>& ON, int turns = 40, float margin = .03f) {
    int a = 0, b = 0;
    auto toOpen = [&] { for (size_t i = 0; i < n; ++i) O[i] = w[i].out(P[i]); };
    auto toBind = [&] { for (size_t i = 0; i < n; ++i) P[i] = w[i].in(O[i]); };
    // where the two poses keep undoing each other, the bind pose is levelled round what is folded in either
    auto level = [&](int wide, bool press) { std::vector<uint8_t> on(n, 0); std::vector<int> hit; auto take = [&](int i) { if (!on[i]) { on[i] = 1; hit.push_back(i); } };
        for (const auto* q : { &P, &O }) { const auto m = normalsOf(*q, f); for (auto& c : f) { const auto x = split(c); for (int k = 0; k < 6; k += 3) { const Vec3 u = cross((*q)[x[k+1]]-(*q)[x[k]], (*q)[x[k+2]]-(*q)[x[k]]), s = m[x[k]]+m[x[k+1]]+m[x[k+2]]; if (dot(u,s) < margin*length(u)*length(s)) for (int j : c) take(j); } } }
        for (int r = 0; r < wide; ++r) for (size_t e = hit.size(), i = 0; i < e; ++i) for (int x : at.next[hit[i]]) take(x);
        if (press) {                                         // averaging alone can rest in a fold; in a flat patch it cannot: patch by patch towards its plane
            const auto m = normalsOf(P, f); std::vector<uint8_t> done(n, 0); for (int s : hit) if (!done[s]) { std::vector<int> q{s}; done[s] = 1; for (size_t i = 0; i < q.size(); ++i) for (int x : at.next[q[i]]) if (on[x] && !done[x]) { done[x] = 1; q.push_back(x); }
                Vec3 c(0,0,0), u(0,0,0); for (int v : q) { c = c+P[v]; u = u+m[v]; } c = c*(1.f/q.size()); u = normalizeSafe(u, m[s]); if (std::fabs(c.x) < 1e-4f) { u.x = 0; u = normalizeSafe(u, Vec3(0,-1,0)); } for (int v : q) P[v] = P[v] - u*(.6f*dot(P[v]-c,u)); } }
        std::vector<Vec3> o(hit.size()); for (int t = 0; t < 30; ++t) { for (size_t i = 0; i < hit.size(); ++i) { const int v = hit[i]; Vec3 c(0,0,0); for (int x : at.next[v]) c = c+P[x]; o[i] = lerp(P[v], c*(1.f/at.next[v].size()), .5f); o[i].x = ownSide(P[v].x, o[i].x); } for (size_t i = 0; i < hit.size(); ++i) P[hit[i]] = o[i]; } };
    for (int k = 0; k < turns; ++k) { if (k >= 8) { toOpen(); level(1+(k-8)/3, k >= 14); } b = untangle(P, f, at, nullptr, 40+20*k, margin, k/3); toOpen(); const auto o0 = O; a = untangle(O, f, at, nullptr, 40+20*k, margin, k/3); bool moved = false; for (size_t i = 0; i < n && !moved; ++i) moved = o0[i].x != O[i].x || o0[i].y != O[i].y || o0[i].z != O[i].z; if (!moved && !b) break; toBind(); }
    toOpen(); a = untangle(O, f, at, nullptr, 0, 1e-3f); b = untangle(P, f, at, nullptr, 0, 1e-3f);      // counted anew: the last repair of one pose may have hurt the other
    ON = normalsOf(O, f); N.resize(n); for (size_t i = 0; i < n; ++i) { const float A = w[i].A, B = w[i].B, D = A*A+B*B; const Vec3 q = ON[i]; N[i] = normalizeSafe(Vec3((A*q.x+B*q.y)/D, (A*q.y-B*q.x)/D, q.z), q); }
    // deep in the armpit the normal of the open pose can look into a triangle of the bind pose: there the bind pose keeps its own
    const auto own = normalsOf(P, f); for (int turn = 0; turn < 8; ++turn) { std::vector<uint8_t> bad(n, 0); bool any = false; for (auto& q : f) { const auto x = split(q); for (int k = 0; k < 6; k += 3) { const Vec3 c = cross(P[x[k+1]]-P[x[k]], P[x[k+2]]-P[x[k]]), s = N[x[k]]+N[x[k+1]]+N[x[k+2]]; if (dot(c,s) <= .02f*length(c)*length(s)) { any = true; for (int j = 0; j < 3; ++j) bad[x[k+j]] = 1; } } } if (!any) break; for (size_t i = 0; i < n; ++i) if (bad[i]) N[i] = own[i]; }
    return {a,b};
}
// The points on the midline between the legs belong at the top of the fork: in the gap below it nothing holds them, and evening out lets them sink.
inline void toFork(const Flesh& s, Sheet4& m) { for (size_t i = 0; i < m.p.size(); ++i) { Vec3& p = m.p[i]; if (m.fixed[i] || std::fabs(m.rest[i].x) > 1e-6f || p.y > .872f || p.y < .70f) continue; p.x = 0; Vec3 q(0, .872f, p.z); if (s(q) > 0) continue; while (q.y > p.y && s(q) < 0) q.y -= .001f; if (q.y > p.y) { q.y += .001f*saturate(s(q)/std::max(1e-6f, s(q)-s(q+Vec3(0,.001f,0)))); p = q; } } }
inline GameMesh wear(const Flesh& s) {
    const double t0 = forge::now(); Cage c = Drawer(s).draw(); GameMesh g; g.female = s.b.who.female; 
    Sheet4 m; m.p.resize(c.v.size()); m.f = c.f; m.chart = c.chart; m.seam = c.seam; m.crease = c.crease; g.armRing = c.armRing; g.legRing = c.legRing;
    for (auto& q : c.v) { m.rest.push_back(q.even); m.fixed.push_back(q.fit == kFixed); m.digit.push_back((uint8_t)q.digit); m.w.push_back(q.w); m.loose.push_back(q.loose); m.lip.push_back(q.lip); }
    std::vector<uint8_t> lost(c.v.size(), 0); forge::parallelFor((int)c.v.size(), [&](int i) { bool miss = false; m.p[i] = meet(s, c.v[i], miss); lost[i] = miss; if (std::fabs(c.v[i].p.x) < 1e-6f) m.p[i].x = 0; }); for (size_t i = 0; i < lost.size(); ++i) if (lost[i]) { ++g.missed; g.lost.push_back(c.v[i].p); }
    relax(s, m, 0, .5f, 6, .010f); toFork(s, m); untangle(m.p, m.f, m.fixed, 12); g.f[2] = m.f; g.chart[2] = m.chart; g.seam[2] = m.seam; g.count[2] = m.p.size();
    m = divide(m); toFork(s, m); relax(s, m, .30f, .3f, 4, .006f, .16f); toFork(s, m); untangle(m.p, m.f, m.fixed, 30); g.f[1] = m.f; g.chart[1] = m.chart; g.seam[1] = m.seam; g.count[1] = m.p.size();
    blendShares(m, 20, .070f, 300);
    m = divide(m); toFork(s, m); relax(s, m, .25f, .2f, 4, .003f, .22f); toFork(s, m); calm(s, m, 8); untangle(m.p, m.f, m.fixed, 60); openPit(m); blendShares(m, 0, .0215f, 400);
    g.f[0] = m.f; g.chart[0] = m.chart; g.seam[0] = m.seam; g.count[0] = m.p.size();
    g.open = m.p; g.openN = normalsOf(m.p, m.f); g.p.resize(m.p.size()); g.n.resize(m.p.size()); g.w.resize(m.p.size()); g.swing.resize(m.p.size()); g.even = m.rest; g.lip = m.lip;
    auto blend = [&](const BW& w, float& A, float& B, float& X, float& Y) { A = B = X = Y = 0; for (int k = 0; k < 4; ++k) { if (w.w[k] <= 0) continue; const Turn r = openTurn(s, w.b[k]); const float cs = std::cos(r.a), sn = std::sin(r.a); A += w.w[k]*cs; B += w.w[k]*sn; X += w.w[k]*(r.o.x - cs*r.o.x + sn*r.o.y); Y += w.w[k]*(r.o.y - sn*r.o.x - cs*r.o.y); } };
    for (size_t i = 0; i < m.p.size(); ++i) {
        std::array<std::pair<float,int>,kBonesHere> o; for (int b = 0; b < kBonesHere; ++b) o[b] = {-m.w[i][b], b}; std::partial_sort(o.begin(), o.begin()+5, o.end()); const float fifth = std::max(0.f, -o[4].first); for (int k = 0; k < 4; ++k) o[k].first = std::min(0.f, o[k].first+fifth);      // less the fifth: a bone that drops out of the four does so from nothing, not with a jump
        float t = 0; for (int k = 0; k < 4; ++k) t += -o[k].first;
        BW w; for (int k = 0; k < 4; ++k) { w.w[k] = -o[k].first/t; w.b[k] = w.w[k] > 0 ? o[k].second : 0; } g.w[i] = w;
        Swing& q = g.swing[i]; blend(w,q.A,q.B,q.X,q.Y); g.p[i] = q.in(m.p[i]);
    }
    for (int l = 1; l < 3; ++l) { Placed& q = g.coarse[l-1]; q.p.assign(g.p.begin(), g.p.begin()+g.count[l]); q.open.assign(g.open.begin(), g.open.begin()+g.count[l]); const auto r = bothPoses(g.count[l], g.f[l], Around(g.f[l], g.count[l]), g.swing, q.p, q.n, q.open, q.openN); g.tangled += r.first; g.folded += r.second; }
    { const auto r = bothPoses(g.count[0], g.f[0], Around(g.f[0], g.count[0]), g.swing, g.p, g.n, g.open, g.openN); g.tangled += r.first; g.folded += r.second; }
    g.seconds = forge::now()-t0; return g;
}
// A tape of section 6 pulled round the finished mesh: the hull of the cut.
inline float meshGirth(const Flesh& s, const GameMesh& g, const Tape& t, int level = 0) {
    std::vector<std::pair<float,float>> q; auto in = [&](const Vec3& p) { return t.limb == kTrunkTape ? p : t.limb == kArmTape ? s.open.armIn(p) : s.open.legIn(p); };
    for (size_t i = 0; i < g.f[level].size(); ++i) { const int c = g.chart[level][i]; if (t.limb == kArmTape ? c != cArm : t.limb == kLegTape ? c != cLeg : c != cFront && c != cBack && c != cLeg && c != cLegL) continue; const Face4& f = g.f[level][i];
        for (int k = 0; k < 4; ++k) { const Vec3 a = in(g.opened(level)[f[k]]), b = in(g.opened(level)[f[(k+1)%4]]); if ((a.y < t.y) != (b.y < t.y)) { Vec3 p = lerp(a,b,(t.y-a.y)/(b.y-a.y)); if (t.limb == kTrunkTape) p.x = clampf(p.x, -s.sideLimit(t), s.sideLimit(t)); q.push_back({p.x,p.z}); } } }
    if (t.limb == kArmTape && t.y > 1.2f) offTheArmpit(q, s.open.S.x); return q.size() < 3 ? 0 : tapeLength(q);
}
