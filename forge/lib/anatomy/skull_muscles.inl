// skull_muscles.inl - muscles of the face, the jaw and the neck. Included by skull.h inside anat::skull. Owner: anat-skull.
// A muscle is a bundle of flat fibres. It is given as rows of points: the line
// of origin first, the line of insertion last, lines the fibres pass between.
// Fibre i runs through the same share of every row, and is laid on whatever
// lies under it. Every muscle leaves two marks for the face that moves:
// pull_<name>_from (what stands still) and pull_<name>_to (what is pulled).
struct Fibre {
    struct K { Vec3 p, w; float rx, rz; }; std::vector<K> k; Vec3 lo, hi;
    void box() { lo = Vec3(1e9f,1e9f,1e9f); hi = lo*-1.f; for (const K& q : k) { const float r = std::max(q.rx,q.rz); lo = minV(lo, q.p-Vec3(r,r,r)); hi = maxV(hi, q.p+Vec3(r,r,r)); } }
    float operator()(const Vec3& p) const {
        float best = 1e9f;
        for (size_t i = 0; i+1 < k.size(); ++i) {
            const Vec3 a = k[i].p, d = k[i+1].p-a; const float l2 = std::max(1e-12f, dot(d,d)), t = saturate(dot(p-a,d)/l2); const Vec3 q = p-a-d*t; const float rx = lerpf(k[i].rx,k[i+1].rx,t), rz = lerpf(k[i].rz,k[i+1].rz,t);
            const float far_ = length(q) - std::max(rx,rz); if (far_ > best) continue;
            const Vec3 u = d*(1/std::sqrt(l2)), m = lerp(k[i].w,k[i+1].w,t), w = normalizeSafe(m-u*dot(m,u), Vec3(0,0,1)); const float x = dot(q,w), y = length(q-w*x), k0 = std::sqrt(sq(x/rx)+sq(y/rz)), k1 = std::sqrt(sq(x/(rx*rx))+sq(y/(rz*rz)));
            best = std::min(best, k1 > 1e-3f ? k0*(k0-1)/k1 : -std::min(rx,rz));
        }
        return best;
    }
};
typedef std::vector<Vec3> Row;
struct Lay { const Field* on = nullptr; float gap = 0; bool stick = false; };      // surface to lie on, metres above it; stick: also pulled down onto it
struct Look { float thick = .003f, peak = .45f, tendon = .35f; float blend = .0012f; float full = 1.18f, widest = 1; float round = 0, first = 1, soft = 0, tense = 0, pull = 0, held = 1; float in = 0, out = 0, from = 0, to = 0; };      // in, out, from, to: over this share of the breadth (first, last fibre) and of the length the muscle sinks into what it lies on until nothing stands out      // tense, pull 0..1: see bundle(); held: share of the thickening kept, set where the strands overlap less when thick (measured: volume within 6 %); round: the middle fibres thicker than the edges, a belly; first: share of the thickness the first fibre has
inline Vec3 along(const Row& r, float t) { if (r.size() == 1) return r[0]; const float x = saturate(t)*(r.size()-1); const int i = std::min((int)x, (int)r.size()-2); return lerp(r[i], r[i+1], x-i); }
inline Vec3 rest(const Field& f, Vec3 p, float want, bool stick, float eps = 8e-4f) { for (int i = 0; i < 5; ++i) { const float d = f(p); if (std::fabs(d-want) < 5e-5f || (d > want && !stick)) break; p += normalOf(f, p, eps)*clampf(want-d, -.006f, .006f); } return p; }
inline std::vector<Fibre> bundle(const std::vector<Row>& rows, int n, const Look& L, const Lay& lay) {
    const int R = (int)rows.size(), per = 5, m = (R-1)*per + 1; std::vector<std::vector<Vec3>> c(n+2); std::vector<Fibre> o;
    for (int i = -1; i <= n; ++i) {                                                                                   // one more on either side, only to know the spread
        const float t = n > 1 ? (i + .5f)/n : .5f + .5f*(i); std::vector<Vec3>& l = c[i+1];
        for (int s = 0; s < m; ++s) { const int r = std::min(s/per, R-2); const float u = (float)(s - r*per)/per; auto g = [&](int k) { k = std::clamp(k, 0, R-1); return rows[k].size() == 1 ? rows[k][0] : along(rows[k], t); };
            const Vec3 a = g(r-1), b = g(r), d = g(r+1), e = g(r+2); l.push_back(Vec3(Loft::cr(a.x,b.x,d.x,e.x,u), Loft::cr(a.y,b.y,d.y,e.y,u), Loft::cr(a.z,b.z,d.z,e.z,u))); }
    }
    auto over = [&](int i) { const float t = saturate((i-.5f)/n), e = 2*t-1; return lerpf(L.first, 1, sst(0,.6f,t))*(1 + L.round*(1 - 1.7f*e*e)); };
    // Tense: the ends stay on the bone, the belly draws together towards its middle and the tendons get longer and narrower;
    // `same` thickens the belly by as much as that would have cost in volume. The bundle also pulls straight, so it stands out where nothing holds it up.
    const float T = saturate(L.tense);
    auto belly = [&](int s, float t) { const float v = (float)s/(m-1), x = v < L.peak ? v/std::max(.05f,L.peak) : (1-v)/std::max(.05f,1-L.peak); return std::pow(std::sin(.5f*kPi*saturate(x)), 1.2f + 1.9f*t); };
    auto slim = [&](int s) { return 1 - .22f*T*(1 - belly(s, T)); };
    float same = 1;
    if (T > 0) {
        float was = 0, now = 0; for (int i = 1; i <= n; ++i) for (int s = 0; s < m; ++s) { const float len = length(c[i][std::min(s+1,m-1)] - c[i][std::max(s-1,0)]), w = len*std::min(L.widest, length(c[i+1][s]-c[i-1][s])*.25f*L.full); was += w*lerpf(L.tendon, 1, belly(s,0)); now += w*slim(s)*lerpf(L.tendon*(1-.15f*T), 1, belly(s,T)); }
        same = 1 + L.held*(was/std::max(1e-12f, now) - 1);
        for (auto& l : c) for (int s = 1; s+1 < m; ++s) l[s] = lerp(l[s], lerp(l.front(), l.back(), (float)s/(m-1)), .5f*L.pull*T);
    }
    auto fatAt = [&](int s) { return same*lerpf(L.tendon*(1-.15f*T), 1, belly(s, T)); };
    const bool fades = L.in + L.out + L.from + L.to > 0;
    auto stands = [&](int i, int s) { const float t = saturate((i-.5f)/n), v = (float)s/(m-1); auto g = [](float x, float w) { return w > 0 ? sst(0, w, x) : 1.f; }; return g(t, L.in)*g(1-t, L.out)*g(v, L.from)*g(1-v, L.to); };
    // laid down, smoothed along and across the fibres, lifted once more where that sank it
    if (lay.on) for (int pass = 0; pass < 3; ++pass) {
        for (int i = 0; i <= n+1; ++i) for (int s = 0; s < m; ++s) { const bool end = s == 0 || s == m-1; const float th = L.thick*fatAt(s)*over(i); const float e = fades ? stands(i, s) : 1; if (e < 1) { c[i][s] = rest(*lay.on, c[i][s], 2*th*e - lerpf(std::min(th, .00055f), th, e) + (lay.gap + .0002f)*e - .0002f, true, 8e-4f + .004f*L.soft); continue; }
            c[i][s] = rest(*lay.on, c[i][s], end ? th*.25f : th*(pass == 2 ? std::max(.42f, .95f - .55f*L.soft) : .95f) + lay.gap, lay.stick && !end && pass == 0, 8e-4f + .004f*L.soft); }
        if (pass == 2) break;
        for (int k = 0; k < 3 + (int)(12*L.soft); ++k) { const auto o2 = c; for (int i = 0; i <= n+1; ++i) for (int s = 1; s+1 < m; ++s) { Vec3 q = lerp(o2[i][s], (o2[i][s-1]+o2[i][s+1])*.5f, .5f); if (i > 0 && i <= n) q = lerp(q, (o2[i-1][s]+o2[i+1][s])*.5f, .35f); c[i][s] = q; } }
    }
    // which way each strand is broad; a thick strand shows every twist of it, so there it is evened out along and across
    std::vector<std::vector<Vec3>> broad(n+2, std::vector<Vec3>(m)); for (int i = 1; i <= n; ++i) for (int s = 0; s < m; ++s) broad[i][s] = c[i+1][s] - c[i-1][s];
    for (int k = 0; k < (int)(10*L.soft); ++k) { const auto o2 = broad; for (int i = 1; i <= n; ++i) for (int s = 0; s < m; ++s) { const Vec3 a = (o2[i][std::max(s-1,0)] + o2[i][std::min(s+1,m-1)])*.5f, e = (o2[std::max(i-1,1)][s] + o2[std::min(i+1,n)][s])*.5f; broad[i][s] = lerp(lerp(o2[i][s], a, .5f), e, .25f); } }
    for (int i = 1; i <= n; ++i) {
        Fibre f; for (int s = 0; s < m; ++s) {
            float th = L.thick*fatAt(s)*over(i); if (fades) th = lerpf(std::min(th, .00055f), th, stands(i, s));      // sinking, a thick one gets thin too: it must not lie deep in the bone
            const Vec3 side = broad[i][s]; const float half = i == 1 || i == n ? .5f : .25f; float w = std::max(length(side)*half*L.full, L.thick*.32f); w = std::max(std::min(w, L.widest)*slim(s), std::min(1.f, L.soft)*.55f*th);
            f.k.push_back({c[i][s], normalizeSafe(side, Vec3(1,0,0)), w, th}); }
        f.box(); o.push_back(std::move(f));
    }
    return o;
}
inline Field meat(std::vector<Fibre> v, float blend, Vec3& lo, Vec3& hi) {
    lo = Vec3(1e9f,1e9f,1e9f); hi = lo*-1.f; for (const Fibre& f : v) { lo = minV(lo,f.lo); hi = maxV(hi,f.hi); } const Vec3 pad(.0025f,.0025f,.0025f); lo = lo - pad; hi = hi + pad;
    auto s = std::make_shared<const std::vector<Fibre>>(std::move(v));
    return [s,blend](const Vec3& p) { float d = 1e3f; for (const Fibre& f : *s) { const float far_ = length(maxV(maxV(f.lo-p, p-f.hi), Vec3(0,0,0))); if (far_ > std::min(d, .02f) + blend*2) { d = std::min(d, std::max(far_, .001f)); continue; } d = smin(d, f(p), blend); } return d; };
}
struct Maker {
    Body& b; HeadFrame h; float strong, mimic; const Mover* move = nullptr;
    // strong: thickness of a neck muscle by its group (0 wasted .72, .5 ordinary 1.02, 1 athlete 1.32, 2 bodybuilder 2.27); chew: the jaw follows half of it; mimic: the face hardly
    float chew, tense, old;      // tense: the whole group, jaw included; old: 0 up to 35 years, 1 at 75
    explicit Maker(Body& body) : b(body), h(body.who), strong(1), mimic(1), tense(saturate(body.who.tense[kNeckMuscles])), old(h.old) {
        const float m = clampf(body.who.shape.muscle[kNeckMuscles], 0, kMaxMuscle), sex = body.who.female ? .74f : 1.f; strong = (m < .5f ? .46f + 1.12f*m : m < 1 ? .72f + .6f*m : 1.32f + .95f*(m-1))*sex*(1 + .07f*HeadFrame::third(h.v.boneThick, h.v.headHeight));      // thin people have thin necks; some have a strong or a slender one without any training
        chew = (.86f + .3f*m)*(body.who.female ? .74f : 1.f)*(1 + .03f*h.v.boneThick); mimic = (.95f + .05f*m)*(body.who.female ? .9f : 1.f);
        strong *= 1 - .12f*old; chew *= 1 - .18f*old; mimic *= 1 - .10f*old;      // muscle wastes with the years
    }
    Row head(const std::vector<Vec3>& mm) const { Row r; for (const Vec3& q : mm) r.push_back(h.toWorld(q)); return r; }
    // how much of the jaw a place of this muscle takes; v: 0 origin .. 1 insertion
    float share(const std::string& n, const Vec3& p, float v) const {
        if (n == "temporalis" || n == "masseter") return v; if (n == "mylohyoid") return 1 - v; if (n == "platysma") return sst(.35f, .85f, v);
        if (n == "orbicularis_oris") return sst(.12f, .88f, v); if (n == "buccinator") return 1 - sst(move->slit - .012f, move->slit + .018f, p.y);
        for (const char* k : { "sternohyoid", "sternocleidomastoid", "scalenes", "levator_scapulae", "semispinalis", "splenius", "longissimus_capitis", "longus_colli" }) if (n == k) return 0;
        return move->lips(p); }
    // the whole bundle goes along; a strand stays as broad as the gap to its neighbours, and thin enough that its volume stays
    void follow(const std::string& n, std::vector<Fibre>& v) const {
        const std::vector<Fibre> was = v; for (Fibre& f : v) { const std::vector<Fibre::K> o = f.k; const int m = (int)o.size(); for (int s = 0; s < m; ++s) f.k[s].p = (*move)(o[s].p, share(n, o[s].p, (float)s/(m-1))); }
        for (size_t q = 0; q < v.size(); ++q) { Fibre& f = v[q]; const std::vector<Fibre::K>& o = was[q].k; const int m = (int)o.size();
            for (int s = 0; s < m; ++s) { const int i = std::max(s-1,0), j = std::min(s+1,m-1); const float k = std::max(.3f, length(f.k[j].p-f.k[i].p)/std::max(1e-6f, length(o[j].p-o[i].p))); float wide = 0;
                for (int g = -1; g <= 1; g += 2) if (q + g < v.size() && (int)v[q+g].k.size() == m) wide = std::max(wide, length(v[q+g].k[s].p - f.k[s].p)/std::max(5e-4f, length(was[q+g].k[s].p - o[s].p)));
                wide = clampf(wide, .8f, 3.f); f.k[s].rx *= wide; f.k[s].rz *= clampf(1/(wide*k), .5f, 1.6f); } f.box(); }
    }
    // both = false: the fibres cross the midline and there is one part, not two
    void add(const std::string& n, int bone, std::vector<Fibre> v, float blend, bool both = true, const Vec3* from = nullptr, const Vec3* to = nullptr) {
        if (move) follow(n, v);
        Vec3 a(0,0,0), z(0,0,0); for (const Fibre& f : v) { a += f.k.front().p; z += f.k.back().p; } b.mark("pull_" + n + "_from", from ? *from : a/(float)v.size()); b.mark("pull_" + n + "_to", to ? *to : z/(float)v.size());
        float mean = 0; int many = 0; for (const Fibre& f : v) for (const Fibre::K& q : f.k) { mean += 2*q.rz; ++many; } mean /= std::max(1, many);      // a sheet tells the mesh how fine it is
        Vec3 lo, hi; const Field f = meat(std::move(v), blend, lo, hi); const size_t before = b.parts.size();
        if (both) { const int s[2] = { bone, bone }; b.pair(n, Layer::Muscle, s, f, lo, hi); }
        else { lo.x = -hi.x; b.add(n, Layer::Muscle, bone, [f](const Vec3& p) { return f(Vec3(std::fabs(p.x),p.y,p.z)); }, lo, hi); }
        if (mean < .0045f) for (size_t i = before; i < b.parts.size(); ++i) b.parts[i].thin = mean;
    }
};
inline std::vector<Fibre> join(std::vector<Fibre> a, const std::vector<Fibre>& c) { a.insert(a.end(), c.begin(), c.end()); return a; }

inline void muscles(Body& b, const Mover* move = nullptr) {
    Maker M(b); M.move = move; if (move) M.tense = saturate(std::max(M.tense, move->m.neck)); auto went = [move](Vec3 p, float share) { return move ? (*move)(p, share) : p; }; const HeadFrame& h = M.h; const bool f = b.who.female; const int H = b.rig.head, N = b.rig.neck; const float s = M.strong, g = M.mimic, j = M.chew;
    const auto sk = skull::head(b.who);
    // what face muscles lie on: the bones, the wall of teeth between the jaws, the eyeball under the lids
    const Vec3 eye = b.at("eye"); const float slim = f ? .85f : 1.f; auto W = [slim,f](float x, float y, float z) { return Vec3(x*slim, y, f && y > 1 ? z*.93f - .001f : z); };      // a woman's neck is slimmer than her jaw is, from side to side and from front to back (y > 1: a place; else a step from one)
    const Field bone = [sk,h](const Vec3& w) { const Vec3 p = h.toHead(w); return h.dist(std::min(smin(smin(sk->cranium(p), sk->maxilla(p), 5), sk->zygomatic(Vec3(std::fabs(p.x),p.y,p.z)), 5), sk->mandible(p))); };
    const Field front = [bone,h,eye](const Vec3& w) { const Vec3 p = h.toHead(w); const float teeth = h.dist(blob(p, Vec3(0,-54,50), Vec3(33,19,47))); const float x = std::fabs(p.x), fat = h.dist(blob(Vec3(x, p.y, p.z + (x-31)*.27f), Vec3(31,17.5f,70), Vec3(24,22,15.5f)));      // the socket is full of fat up to its rim
        return smin(smin(smin(bone(w), teeth, .006f), fat, .005f), length(Vec3(std::fabs(w.x),w.y,w.z)-eye) - .0118f, .008f); };
    // a neck trained past the ordinary: round bellies with thin ends, the bundles run together
    const float past = clampf(s-1, 0, 1.2f); const float tight = M.tense; auto grown = [past,s,tight](Look& l) { l.tendon /= std::max(1.f,s); l.round = .42f*past; l.soft = std::min(1.6f, 1.4f*past); l.blend *= 1 + 1.6f*past; l.full *= 1 + .35f*past; l.widest *= 1 + 1.6f*past; l.tense = tight; l.pull = .5f; l.soft = std::min(1.6f, std::max(l.soft + .5f*past*tight, .45f*tight)); l.held = 1 - .45f*std::min(1.f, past); };
    // a point of the face given by x and y alone: comes in from the front
    auto on = [&](float x, float y) { Vec3 p = h.toWorld(Vec3(x,y,122)); for (int i = 0; i < 60; ++i) { const float d = front(p); if (d < .0004f) break; p.z -= std::max(d*.8f, .0003f); if (p.z < .03f) break; } return p; };
    auto face = [&](const std::vector<P2>& v) { Row r; for (const P2& q : v) r.push_back(on(q.x,q.y)); return r; };
    auto lie = [&](float mm) { return Lay{&front, mm*.001f, true}; };
    auto thin = [&](float mm, float peak = .5f) { Look l; l.thick = mm*.001f*g; l.peak = peak; l.tendon = .45f; l.blend = .0009f; return l; };

    const float up = f ? 2.8f : 0, in = f ? 1.2f : 0;      // her jaw is lower built and narrower: what hangs on its edge goes with it
    // ---- chewing -------------------------------------------------------------
    { Look l; l.thick = .0056f*j*(1 - .15f*M.old); l.tense = .5f*tight; l.held = .5f; l.peak = .84f - .16f*tight; l.in = .06f; l.out = .55f; l.from = .33f; l.tendon = .10f; l.blend = .0016f;
      M.add("temporalis", H, bundle({ M.head({{50,30,72},{54,50,58},{57,68,38},{61,84,10},{65,82,-18},{69,62,-40},{67,36,-44},{66,18,-30}}), M.head({{49,18,64},{53,30,52},{58,40,34},{62,46,12},{65,44,-8},{67,36,-24},{66,24,-26},{65,15,-18}}),
          M.head({{49,4,56},{51,5,49},{53,6,42},{55,7,34},{56,8,28},{57,8,24},{58,8,20},{58,8,17}}), M.head({{45,-11,34},{46,-6,33},{46,-2,31.5f},{46,-3,29},{46,-6,27}}) }, 26, l, Lay{&bone, 0, false}), l.blend); }
    { Look l; l.full = 1.35f; l.thick = .0052f*j; l.in = .16f; l.to = .16f; l.tense = tight; l.peak = .5f; l.tendon = .45f; l.blend = .0016f; Look d = l; d.thick = .0036f*j;
      const float out = 1.8f*j;
      M.add("masseter", H, join(bundle({ M.head({{49,-18,69},{56,-13,61},{63,-8,46}}), M.head({{53+out,-40,57},{57+out,-38,44},{59+out,-34,29}}), M.head({{47-in,-76+up,41},{51-in,-73+up,25},{51.5f-in,-62+up,8}}) }, 8, l, Lay{&bone, 0, false}),
          bundle({ M.head({{62,-8,48},{64.5f,-5.5f,34},{65.5f,-4,17}}), M.head({{56,-28,38},{58,-25,26},{58.5f,-20,11}}), M.head({{49,-50,30},{51,-46,17},{51,-32,4}}) }, 6, d, Lay{&bone, 0, false})), l.blend); }

    // ---- face, the deep ones first ---------------------------------------------
    { Look l = thin(1.7f); M.add("buccinator", H, bundle({ M.head({{32,-37,67},{32.5f,-40,50},{33.5f,-50,44},{34.5f,-60,48},{33.5f,-65,62}}), M.head({{32,-44,74},{34,-47,66},{35,-53,63},{34.5f,-59,65},{33,-63,71}}), M.head({{28,-51,80},{28.5f,-53,79},{28.5f,-54.5f,79},{28.5f,-56,79},{28,-58,79}}) }, 8, l, Lay{&front, .0003f, false}), l.blend); }
    { Look l = thin(.9f); l.in = l.out = .4f; l.from = .25f; l.to = .4f; M.add("corrugator", H, bundle({ face({{4,30},{6,36}}), face({{13,34},{14,41.5f}}), face({{25,41},{27,48}}) }, 5, l, lie(0)), l.blend); }
    { Look l = thin(1.1f); l.in = l.out = .25f; l.from = l.to = .3f; l.blend = .0015f; M.add("procerus", H, bundle({ face({{-4,36},{8,37}}), face({{-4,26},{6,26}}), face({{-3,8},{6,7}}) }, 4, l, lie(0)), l.blend); }
    { Look l = thin(1.7f, .55f); l.in = .22f; l.out = .32f; l.from = .24f; l.to = .24f; l.blend = .002f; M.add("mentalis", H, bundle({ face({{-4,-68},{12,-68}}), face({{-5,-80},{14,-79}}), face({{-4,-93},{13,-92}}) }, 6, l, lie(0)), l.blend); }
    { Look l = thin(.85f); l.tendon = .9f; l.in = .22f; l.out = .24f; l.from = .30f; l.to = .14f; l.blend = .002f; M.add("frontalis", H, bundle({ face({{4,99},{22,98},{46,80}}), face({{-7,66},{23,68},{50,59}}), face({{-9,34},{20,41},{46,37}}) }, 12, l, lie(.5f)), l.blend); }
    { // rings round the eye: lids inside, over the rim outside; they start and end at the ligament of the inner corner
      Look l = thin(1.25f); std::vector<Fibre> v; const int rings = 11; std::vector<Row> rows; const int turn = 24;
      for (int k = 0; k <= turn; ++k) { const float a = kPi - 2*kPi*k/turn, c = std::cos(a), q = std::sin(a); Row r; for (int i = 0; i < 4; ++i) { const float u = i/3.f, ax = c < 0 ? lerpf(14.5f, 22.5f, u) : lerpf(14.5f, 25.5f, u), ay = q > 0 ? lerpf(6.5f, 25.f, u) : lerpf(5.5f, 27.f, u); const float x = 30.8f + ax*c, y = 17.5f + ay*q - .10f*ax*c, over = std::max(0.f, x-47); r.push_back(on(x-over, y) + W(over*.0007f, 0, -over*.0008f)); } rows.push_back(r); }
      l.tendon = .8f; l.full = 1.7f; l.widest = .0024f; l.first = .8f; l.soft = .4f; l.out = .14f;
      // a heavy brow hangs over the socket: for this muscle the hollow under it is filled, or the fibres fall in
      const Field filled = [front,h,k = 1 + .12f*std::max(0.f, h.v.brow) + .08f*std::max(0.f, h.v.boneThick)](const Vec3& w) { const Vec3 p = h.toHead(w); const float x = std::fabs(p.x); return smin(front(w), h.dist(blob(Vec3(x, p.y, p.z + (x-31)*.30f), Vec3(38,30,72), Vec3(14,11*k,14*k))), .008f); };
      v = bundle(rows, rings, l, Lay{&filled, .00025f, true}); const Vec3 in = b.at("orbit_in"), out = on(47,14); M.add("orbicularis_oculi", H, v, l.blend, true, &in, &out); }
    { Look l = thin(1.4f); auto P = [&](float x, float y, float z) { return h.toWorld(Vec3(x,y,z)); };
      M.add("nasalis", H, join(bundle({ face({{16,-28},{19,-24}}), Row{P(15,-14,95),P(15,-9,95)}, Row{P(8.5f,-5,104),P(8,0,102.5f)}, Row{P(.6f,-3,112),P(.6f,3,109.5f)} }, 3, l, Lay{&front, .0004f, false}),
          bundle({ face({{10,-33},{14,-33}}), Row{P(13,-27,93),P(16,-26,92)}, Row{P(14,-20,95),P(16.5f,-19,94)} }, 2, l, Lay{&front, 0, false})), l.blend); }
    { Look l = thin(1.1f); M.add("levator_labii", H, join(bundle({ face({{23,-3},{36,-4}}), face({{20,-20},{29,-20}}), face({{12,-37},{21,-39}}) }, 5, l, lie(.8f)), bundle({ face({{9,15},{12,13}}), face({{14.5f,-5},{18,-6}}), face({{16.5f,-22},{19.5f,-23}}), face({{12,-36},{15,-37}}) }, 2, l, lie(1.f))), l.blend); }
    { Look l = thin(1.1f); M.add("zygomaticus_minor", H, bundle({ M.head({{41,-11,79},{46,-12,76.5f}}), M.head({{31,-25,84},{36,-29,81}}), M.head({{19,-39,91},{23,-43,89}}) }, 3, l, Lay{&front, .0002f, false}), l.blend); }
    { Look l = thin(1.4f); M.add("zygomaticus_major", H, bundle({ M.head({{49,-13,70},{55,-13,64.5f}}), M.head({{38,-31,75},{43.5f,-35,70}}), M.head({{27,-49,82.5f},{30,-57,79.5f}}) }, 4, l, Lay{&front, .0002f, false}), l.blend); }      // lies deep, between the fat pads of the cheek
    { // rings round the mouth, half of each: the other half is the mirror image
      Look l = thin(2.5f); l.tendon = .85f; std::vector<Row> rows; const int turn = 14;
      for (int k = 0; k <= turn; ++k) { const float a = .5f*kPi*1.06f - kPi*1.12f*k/turn + .03f*kPi, c = std::cos(a), q = std::sin(a); Row r; for (int i = 0; i < 3; ++i) { const float u = i/2.f, ax = lerpf(24.f, 29.5f, u), ay = q > 0 ? lerpf(3.6f, 18.f, u) : lerpf(3.6f, 17.f, u); r.push_back(on(ax*c, -54 + ay*q)); } rows.push_back(r); }
      const Vec3 mid = on(0,-54), corner = on(28,-54); l.full = 1.35f; M.add("orbicularis_oris", H, bundle(rows, 6, l, lie(.4f)), l.blend, false, &corner, &mid); }
    { Look l = thin(1.2f); l.full = 1.4f; l.out = .3f; l.from = .3f; M.add("depressor_labii", H, bundle({ face({{13,-90+up},{25,-86+up}}), face({{11,-79},{23,-76}}), face({{6,-68},{17,-65}}) }, 8, l, lie(1.f)), l.blend); }
    { Look l = thin(1.3f); l.full = 1.4f; l.in = .25f; l.out = .3f; l.from = .4f; M.add("depressor_anguli", H, bundle({ M.head({{22-in,-92+up,80},{30-in,-88+up,70},{38-in,-83+up,58}}), M.head({{25,-75,82},{30,-74,76},{35,-72,70}}), M.head({{27.5f,-57,81},{29,-57,80},{30.5f,-57,78}}) }, 8, l, lie(1.8f)), l.blend); }

    // ---- floor of the mouth and front of the neck ----------------------------------
    const Vec3 hy = b.at("hyoid"), la = b.at("larynx"), notch = b.at("sternal_notch"), sc = b.at("sc_joint");
    const Field hard = unite(b, [](const Part& p) { return p.side != 0 && (p.layer == Layer::Bone || p.layer == Layer::Cartilage) && (p.name.compare(0,8,"vertebra") == 0 || p.name == "windpipe" || p.name == "cricoid" || p.name == "thyroid_cartilage" || p.name == "hyoid_bone" || p.name == "mandible"); }, 0);
    { Look l; l.thick = .0016f*lerpf(1,s,.5f); l.tendon = .8f; l.blend = .001f;
      Row edge = M.head({{2,-88+up,81},{12,-86+up,76},{22-in,-79+up,64},{31-in,-70+up,50},{38-in,-62+up,36}}), mid; const Row end = { hy+W(.001f,-.002f,.001f), hy+W(.003f,-.002f,.001f), hy+W(.006f,-.002f,0), hy+W(.010f,-.001f,-.003f), hy+W(.013f,0,-.007f) };
      for (int i = 0; i < 5; ++i) mid.push_back(lerp(edge[i], end[i], .5f) + W(0,-.003f,0)); M.add("mylohyoid", H, bundle({edge, mid, end}, 9, l, Lay{}), l.blend); }
    { const float k = lerpf(1,s,.6f); const Vec3 a = h.toWorld(Vec3(47,-9,-24)), c = hy + W(.015f,.005f,-.007f), e = h.toWorld(Vec3(6,-93+up,80)); auto K = [&](Vec3 p, float rx, float rz) { return Knot{p, rx*k, rz*k}; };
      const Strand t({ K(a,.0035f,.003f), K(went(lerp(a,c,.35f)+W(.001f,-.003f,0),0),.005f,.0042f), K(went(lerp(a,c,.72f)+W(.001f,-.004f,0),0),.0038f,.0034f), K(went(c,0),.0015f,.0015f), K(went(lerp(c,e,.3f)+W(0,-.004f,0),.3f),.0045f,.003f), K(went(lerp(c,e,.65f)+W(0,-.0045f,0),.65f),.0062f,.0036f), K(went(e,1),.004f,.002f) }, Vec3(1,0,0), 6);
      const int two[2] = { H, H }; addStrand(b, "digastric", Layer::Muscle, two, t); b.mark("pull_digastric_from", c); b.mark("pull_digastric_to", e); }
    { Look l; l.thick = .0023f*s; l.tendon = .7f; l.blend = .0011f; l.peak = .4f; grown(l); l.held = 1.1f;
      M.add("sternohyoid", N, bundle({ Row{notch+W(.006f,-.004f,-.006f), sc+W(-.004f,-.002f,-.007f), sc+W(.004f,-.001f,-.007f)}, Row{W(.007f,lerpf(notch.y,la.y,.45f),lerpf(notch.z,la.z,.45f)-.004f), W(.014f,lerpf(notch.y,la.y,.45f),.036f), W(.021f,lerpf(notch.y,la.y,.45f),.030f)}, Row{la+W(.009f,-.010f,-.004f), la+W(.0165f,-.010f,-.011f), la+W(.023f,-.010f,-.019f)}, Row{hy+W(.002f,-.004f,-.001f), hy+W(.008f,-.004f,-.003f), hy+W(.014f,-.003f,-.007f)} }, 6, l, Lay{&hard, .0004f, false}), l.blend); }

    // ---- depth of the neck -----------------------------------------------------------
    { Look l; l.thick = .0045f*s; l.tendon = .4f; l.blend = .002f; grown(l); Row from; for (int n = 2; n <= 7; ++n) from.push_back(onBone(b, n, Vec3(n == 7 ? 33.f : 26.f, -3, n <= 5 ? 1.f : -3.f)));
      M.add("scalenes", N, bundle({ from, Row{W(.036f,1.545f,.010f), W(.040f,1.542f,.003f), W(.044f,1.538f,-.006f), W(.046f,1.533f,-.016f), W(.044f,1.527f,-.028f)}, Row{W(.046f,1.478f,.020f), W(.054f,1.482f,.010f), W(.060f,1.486f,-.004f), W(.064f,1.484f,-.022f), W(.062f,1.480f,-.042f)} }, 8, l, Lay{&hard, 0, false}), l.blend); }
    { Look l; l.thick = .0050f*s; l.tendon = .4f; l.blend = .002f; Row from; for (int n = 1; n <= 4; ++n) from.push_back(onBone(b, n, Vec3(n == 1 ? 38.f : 27.f, -4, n == 1 ? -2.f : -3.f))); const Vec3 t = b.at("scapula_top"); l.full = 1.4f; grown(l); l.held *= .8f;
      M.add("levator_scapulae", N, bundle({ from, Row{W(.045f,1.556f,-.010f), W(.047f,1.550f,-.019f), W(.046f,1.546f,-.028f), W(.043f,1.542f,-.037f)}, Row{t+W(.006f,.006f,.010f), t+W(.002f,.002f,.006f), t+W(-.004f,-.008f,0), t+W(-.006f,-.018f,-.002f)} }, 5, l, Lay{&hard, 0, false}), l.blend); }
    { // the thick column on both sides of the spines, up to the back of the head
      Look l; l.thick = .0085f*lerpf(1,s,.8f); l.tendon = .45f; l.blend = .003f; l.peak = .6f; l.full = 1.3f; grown(l); l.held *= .6f; l.pull = .1f; l.thick = std::min(l.thick, .0125f/(1 + l.round));
      M.add("semispinalis", N, bundle({ Row{W(.008f,1.440f,-.050f), W(.020f,1.450f,-.046f), W(.030f,1.470f,-.036f)}, Row{W(.007f,1.530f,-.044f), W(.018f,1.535f,-.040f), W(.026f,1.540f,-.032f)}, Row{W(.006f,1.590f,-.039f), W(.018f,1.592f,-.035f), W(.027f,1.595f,-.028f)}, M.head({{4,2,-74},{18,3,-70.5f},{32,3,-62}}) }, 4, l, Lay{&hard, 0, false}), l.blend); }
    const Field deep = unite(b, [](const Part& p) { return p.side != 0 && (p.name == "semispinalis" || p.name == "levator_scapulae" || p.name == "scalenes" || p.name.compare(0,8,"vertebra") == 0); }, .004f);
    { Look l; l.thick = .0038f*lerpf(1,s,.55f); l.tendon = .5f; l.full = 1.4f; l.widest = .0060f; l.blend = .0018f; grown(l); l.tense *= .5f; l.round *= .3f; l.blend *= 1 + past; l.held *= .8f;      // a flat strap under the trapezius: it broadens more than it bulges
      const Vec3 c7 = b.at("c7"); const Row from = { W(.0025f,1.585f,-.046f), W(.0025f,1.565f,-.050f), W(.0025f,1.542f,-.057f), c7+W(.0025f,0,-.001f), c7+W(.0025f,-.040f,-.006f) };
      M.add("splenius", H, bundle({ from, Row{W(.018f,1.605f,-.055f), W(.024f,1.590f,-.051f), W(.029f,1.575f,-.048f), W(.033f,1.560f,-.047f), W(.036f,1.545f,-.044f)}, M.head({{40,4,-60},{46,2,-52},{52,-2,-42},{56,-10,-32},{56,-18,-24}}) }, 12, l, Lay{&deep, 0, false}), l.blend); }
    // what closes the neck between the big ones: seen in the gaps and carrying the skin there
    { Look l; l.thick = .0042f*lerpf(1,s,.6f); l.tendon = .45f; l.full = 1.5f; l.blend = .002f; Row from; for (int n = 7; n >= 4; --n) from.push_back(onBone(b, n, Vec3(26,-2,-9)));
      M.add("longissimus_capitis", H, bundle({ from, Row{W(.037f,1.560f,-.036f), W(.038f,1.572f,-.032f), W(.039f,1.584f,-.027f), W(.039f,1.596f,-.021f)}, M.head({{50,-9,-33},{52,-15,-28},{53,-20,-22},{53,-24,-16}}) }, 6, l, Lay{&hard, .001f, false}), l.blend); }
    { Look l; l.thick = .0036f*lerpf(1,s,.5f); l.tendon = .6f; l.full = 1.4f; l.blend = .0016f; auto R = [&](int n, float x0, float x1, float z) { return Row{ onBone(b, n, Vec3(x0,0,z)), onBone(b, n, Vec3(.5f*(x0+x1),0,z-.8f)), onBone(b, n, Vec3(x1,0,z-4)) }; };
      M.add("longus_colli", N, bundle({ M.head({{4,-19,9},{9,-19,8},{14,-19,5}}), R(2, 4, 18, 9), R(4, 4, 21, 9), R(6, 3, 18, 9.5f), R(7, 2, 11, 10) }, 5, l, Lay{&hard, .0002f, false}), l.blend); }
    { // the gullet's upper part, a flat tube between larynx and spine from the base of the skull down
      const float k = f ? .88f : 1.f; const Vec3 v3 = onBone(b, 3, Vec3(0,0,14)), v5 = onBone(b, 5, Vec3(0,0,14)), v7 = onBone(b, 7, Vec3(0,0,14));
      const Strand t({ {h.toWorld(Vec3(0,-22,22)),.013f*k,.005f}, {h.toWorld(Vec3(0,-50,24)),.017f*k,.007f}, {v3+Vec3(0,0,.003f),.019f*k,.007f}, {v5+Vec3(0,0,.001f),.016f*k,.005f}, {v7,.009f*k,.004f}, {v7+Vec3(0,-.028f,-.002f),.008f*k,.004f} }, Vec3(1,0,0), 6); Vec3 lo, hi; t.box(lo, hi, .002f); b.add("pharynx", Layer::Muscle, N, t, lo, hi); }
    { // two glands: they fill the pit behind the jaw and the corner under it
      const int two[2] = { H, H }; const float k = .92f + .10f*std::min(1.5f, b.who.shape.fat) - .08f*M.old, w = f ? .90f : 1.f, out = 1.8f*j - 3.2f;
      const Field ear = [h,k,w,up,in,out](const Vec3& p) { const Vec3 q = h.toHead(p); const float back = blob(q, Vec3(53-in,-32+.5f*up,-1), Vec3(10*w,29,12)*k), over = blob(q, Vec3(60-in+out,-30+.5f*up,12), Vec3(5.2f*w,22,19)*k); return h.dist(smin(back, over, 7)); };
      const Field low = [h,k,w,up,in](const Vec3& p) { const Vec3 q = h.toHead(p); return h.dist(blob(q, Vec3(35-in,-79+up,31), Vec3(8*w,11,16)*k)); };
      b.pair("parotid_gland", Layer::Fat, two, ear, h.toWorld(Vec3(36,-68,-18)), h.toWorld(Vec3(74,4,36)));
      b.pair("submandibular_gland", Layer::Fat, two, low, h.toWorld(Vec3(20,-98,10)), h.toWorld(Vec3(50,-60,52))); }
    const Field deeper = unite(b, [](const Part& p) { return p.side != 0 && (p.name == "splenius" || p.name == "longissimus_capitis" || p.name == "semispinalis" || p.name == "levator_scapulae" || p.name == "scalenes" || p.name == "sternohyoid" || p.name == "thyroid_cartilage" || p.name == "mandible"); }, .004f);
    { // two heads: a round cord from the breastbone, a flat sheet from the collarbone behind it; one belly from the middle of the neck up
      Look l; l.thick = .0062f*s; l.tendon = .42f; l.blend = .0022f; l.peak = .55f; grown(l); l.thick = std::min(l.thick, .0125f/(1 + l.round)); l.to = .10f; Look e = l; e.thick *= .72f; l.first = 1.1f;
      M.add("sternocleidomastoid", H, join(bundle({ Row{notch+W(.009f,.001f,.005f), notch+W(.018f,.004f,.003f)}, Row{W(.019f,1.500f,.051f), W(.030f,1.503f,.045f)}, Row{W(.040f,1.568f,.031f), W(.048f,1.570f,.017f)}, M.head({{56,-27,-7},{59,-17,-13},{60,-8,-24}}) }, 5, l, Lay{&deeper, 0, false}),
        bundle({ Row{sc+W(.014f,.006f,.001f), W(.047f,sc.y+.011f,.037f), W(.060f,sc.y+.013f,.031f)}, Row{W(.036f,1.507f,.037f), W(.045f,1.509f,.029f), W(.052f,1.511f,.020f)}, Row{W(.047f,1.570f,.019f), W(.050f,1.570f,.008f), W(.050f,1.570f,-.005f)}, M.head({{58,-19,-14},{60,-6,-27},{53,4,-46}}) }, 6, e, Lay{&deeper, 0, false})), l.blend); }
    { // the skin muscle: from the jaw and the corner of the mouth over the neck to the collarbone
      const Field all = unite(b, [](const Part& p) { return p.side != 0 && p.layer != Layer::Eye && p.name != "orbicularis_oculi"; }, .010f);
      const Field neck = unite(b, [](const Part& p) { return p.side != 0 && (p.name == "sternocleidomastoid" || p.name == "scalenes" || p.name == "sternohyoid" || p.name == "splenius" || p.name == "levator_scapulae" || p.name == "submandibular_gland"); }, .024f), bed = [all,neck](const Vec3& p) { return std::min(all(p), neck(p)); };
      Look l; l.thick = .0010f*g; l.tendon = .55f; l.full = 1.6f; l.blend = .0012f; l.soft = 1;      // clings to the neck, rounds the steps under it
      M.add("platysma", N, bundle({ Row{W(.022f,1.462f,.056f), W(.060f,1.476f,.048f), W(.100f,1.488f,.034f), W(.140f,1.494f,.016f)}, Row{W(.020f,1.505f,.062f), W(.044f,1.512f,.052f), W(.064f,1.522f,.034f), W(.076f,1.532f,.012f)}, Row{hy+W(.010f,-.012f,.010f), W(.028f,1.564f,.045f), W(.046f,1.571f,.027f), W(.061f,1.580f,.004f)}, Row{hy+W(.012f,.006f,.016f), hy+W(.027f,.012f,.008f), W(.043f,1.592f,.034f), W(.058f,1.602f,.009f)}, M.head({{12,-98+up,82},{28,-91+up,72},{42-in,-82+up,55},{51-in,-75+up,36}}), M.head({{20,-84+up,86},{31,-73+up,76},{40-in,-66+up,65},{48-in,-62+up,53}}) }, 24, l, Lay{&bed, .0006f, true}), l.blend); }
}
