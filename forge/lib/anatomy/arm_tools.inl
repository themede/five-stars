// arm_tools.inl - what the arm is modelled with. Included by arm.h inside anat::arm.
// Fields are negative inside. Points are written for the man, metres, +X side.

// A tube whose section turns on its way: every knot has its own wide direction.
struct Sec { Vec3 p; float a, b; Vec3 wide = Vec3(1,0,0); };         // half width along `wide`, half thickness across it
struct Tube {
    struct Seg { Vec3 p, d, w; float l2, a0, a1, b0, b1, small, big2; };                     // the thinnest and the thickest half width, the second squared
    std::vector<Seg> s; Vec3 lo, hi;
    Tube(const std::vector<Sec>& k, int per = 8) {
        const int n = (int)k.size(); if (n < 2 || (n-1)*per > kMost) throw std::runtime_error("anatomy: a tube needs two sections, and not too many");
        auto g = [&](int i) -> const Sec& { return k[std::clamp(i, 0, n-1)]; }; std::vector<Sec> f;
        auto on = [&](int i, float t) {
            const Sec &A = g(i-1), &B = g(i), &C = g(i+1), &D = g(i+2); auto q = [t](float x, float y, float z, float w) { return Loft::cr(x,y,z,w,t); };
            auto v = [&](Vec3 Sec::*m) { return Vec3(q((A.*m).x,(B.*m).x,(C.*m).x,(D.*m).x), q((A.*m).y,(B.*m).y,(C.*m).y,(D.*m).y), q((A.*m).z,(B.*m).z,(C.*m).z,(D.*m).z)); };
            return Sec{ v(&Sec::p), std::max(3e-4f, q(A.a,B.a,C.a,D.a)), std::max(3e-4f, q(A.b,B.b,C.b,D.b)), lerp(B.wide, C.wide, t) };
        };
        for (int i = 0; i + 1 < n; ++i) for (int j = 0; j < per; ++j) f.push_back(on(i, (float)j/per));
        f.push_back(k.back()); lo = Vec3(1e9f,1e9f,1e9f); hi = lo*-1.f;
        for (const Sec& q : f) { const float r = std::max(q.a,q.b); lo = minV(lo, q.p-Vec3(r,r,r)); hi = maxV(hi, q.p+Vec3(r,r,r)); }
        for (size_t i = 0; i + 1 < f.size(); ++i) { const Vec3 d = f[i+1].p - f[i].p, u = normalizeSafe(d, Vec3(0,1,0)), m = f[i].wide + f[i+1].wide; s.push_back({ f[i].p, d, normalizeSafe(m - u*dot(m,u), Vec3(0,0,1)), std::max(1e-12f, dot(d,d)), f[i].a, f[i+1].a, f[i].b, f[i+1].b, std::min(std::min(f[i].a,f[i+1].a),std::min(f[i].b,f[i+1].b)), sq(std::max(std::max(f[i].a,f[i+1].a),std::max(f[i].b,f[i+1].b))) }); }
    }
    float operator()(const Vec3& p) const {
        // The nearest piece of the middle line first. After it a piece counts only if it can still be nearer: its value
        // is never below small*(|q|/big - 1). The result is the same as asking every piece, several times sooner.
        const int n = (int)s.size(); float far2[kMost], least = 1e9f; int first = 0;
        for (int i = 0; i < n; ++i) { const Seg& g = s[i]; const Vec3 r = p - g.p, q = r - g.d*saturate(dot(r, g.d)/g.l2); far2[i] = dot(q,q); if (far2[i] < least) { least = far2[i]; first = i; } }
        float best = value(s[first], p);
        for (int i = 0; i < n; ++i) if (i != first && far2[i] <= s[i].big2*sq(1 + std::max(0.f, best)/s[i].small)) best = std::min(best, value(s[i], p));
        return best;
    }
private:
    static constexpr int kMost = 160;
    static float value(const Seg& g, const Vec3& p) {
        const float t = saturate(dot(p-g.p, g.d)/g.l2); const Vec3 q = p - g.p - g.d*t; const float x = dot(q, g.w), r2 = std::max(0.f, dot(q,q) - x*x), a = lerpf(g.a0,g.a1,t), b = lerpf(g.b0,g.b1,t);
        const float k0 = std::sqrt(sq(x/a) + r2/sq(b)), k1 = std::sqrt(sq(x/(a*a)) + r2/sq(b*b));
        return k1 > 1e-6f ? k0*(k0-1)/k1 : -std::min(a,b);
    }
};
// An ellipsoid standing on its own axes; `e` above 2 makes it boxier (a wrist bone).
struct Lump {
    Vec3 c, r, x, y, z; float e;
    Lump(Vec3 at, Vec3 radii, float power = 2, Vec3 ax = Vec3(1,0,0), Vec3 ay = Vec3(0,1,0)) : c(at), r(radii), e(power) { x = normalize(ax); y = normalize(ay - x*dot(ay,x)); z = cross(x, y); }
    float operator()(const Vec3& p) const {
        const Vec3 q = p - c; const Vec3 u(dot(q,x)/r.x, dot(q,y)/r.y, dot(q,z)/r.z);
        if (e == 2) { const float k0 = length(u), k1 = length(Vec3(u.x/r.x, u.y/r.y, u.z/r.z)); return k1 > 1e-6f ? k0*(k0-1)/k1 : -std::min(r.x, std::min(r.y, r.z)); }
        const float k = std::pow(std::pow(std::fabs(u.x),e) + std::pow(std::fabs(u.y),e) + std::pow(std::fabs(u.z),e), 1/e), l = length(u);
        return l > 1e-6f ? (k-1)*length(q)/std::max(k, .2f) : -std::min(r.x, std::min(r.y, r.z));
    }
    float reach() const { return length(r)*1.05f; }
};
// Pieces joined and cut one after another. Boxes keep far pieces cheap.
struct Shape {
    struct Op { bool cut; float k; Field f; Vec3 lo, hi; float deep; };              // deep: no point of it lies farther inside than half its box
    std::shared_ptr<std::vector<Op>> ops = std::make_shared<std::vector<Op>>(); Vec3 lo = Vec3(1e9f,1e9f,1e9f), hi = Vec3(-1e9f,-1e9f,-1e9f);
    Shape& put(bool cut, Field f, Vec3 l, Vec3 h, float k) { ops->push_back({cut, k, std::move(f), l, h, .75f*std::min(h.x-l.x, std::min(h.y-l.y, h.z-l.z)) + .004f}); if (!cut) { lo = minV(lo, l); hi = maxV(hi, h); } return *this; }
    Shape& add(const Tube& t, float k = .002f) { return put(false, t, t.lo, t.hi, k); }
    Shape& cut(const Tube& t, float k = .001f) { return put(true, t, t.lo, t.hi, k); }
    Shape& add(const Lump& t, float k = .002f) { const float r = t.reach(); return put(false, t, t.c-Vec3(r,r,r), t.c+Vec3(r,r,r), k); }
    Shape& cut(const Lump& t, float k = .001f) { const float r = t.reach(); return put(true, t, t.c-Vec3(r,r,r), t.c+Vec3(r,r,r), k); }
    // leaves `gap` to another shape: a joint surface that fits what it turns on
    Shape& fit(const Shape& o, float gap = .0006f, float k = .0008f) { const Field f = o.field(); const Vec3 g(gap,gap,gap); return put(true, [f,gap](const Vec3& p) { return f(p) - gap; }, o.lo-g, o.hi+g, k); }
    Field field() const {
        auto o = ops; return [o](const Vec3& p) { float d = 1e3f;
            for (const Op& q : *o) { if (q.cut && d - q.k > q.deep) continue; const float away = length(maxV(maxV(q.lo-p, p-q.hi), Vec3(0,0,0))); if (q.cut) { if (away > 0 && -away < d - q.k) continue; d = smax(d, -q.f(p), q.k); } else { if (away > d + q.k) continue; d = smin(d, q.f(p), q.k); } }
            return d; };
    }
    float operator()(const Vec3& p) const { return field()(p); }
    void give(Body& b, const std::string& n, Layer l, const int bone[2]) const { const Vec3 pad(.003f,.003f,.003f); b.pair(n, l, bone, field(), lo - pad, hi + pad); }
};
// A muscle gives way to every bone that is there. It is cut 2.7 mm under the surface of the bone and
// roundly: cut on the surface itself it ends in edges thinner than any grid, which mesh inside out.
inline void giveMuscle(Body& b, const std::string& n, const int bone[2], Shape s) {
    for (const Part& q : b.parts) if ((q.layer == Layer::Bone || q.layer == Layer::Cartilage) && q.lo.x < s.hi.x && q.hi.x > s.lo.x && q.lo.y < s.hi.y && q.hi.y > s.lo.y && q.lo.z < s.hi.z && q.hi.z > s.lo.z) {
        const Field f = q.f; s.put(true, [f](const Vec3& p) { return f(p) + .0027f; }, q.lo, q.hi, .0040f); }
    s.give(b, n, Layer::Muscle, bone);
}
// Sizes of this person. `bone`: how thick the arm bones are against the man's, `meat`: the bellies of an ordinary
// person of this sex. `amp` is what training makes of them: at one height of the arm all neighbours move out
// together, most over the middle of the limb and little at elbow and wrist, where only tendons pass.
struct Size {
    float bone, meat, hand, handMeat, old; const Body& b; int group = kUpperArmMuscles; float eY, sY, wY;
    explicit Size(const Body& body) : b(body) {
        const bool f = b.who.female; bone = (f ? .87f : 1.f)*(1 + kArmSpread*armHeavy(b.who)); meat = f ? .815f : 1.f; hand = handFrame(f).girth*(1 + kArmSpread*armHands(b.who));
        old = smoothstepf(45, 80, b.who.age); eY = b.at("j_elbow").y; sY = b.at("j_shoulder").y; wY = b.at("j_wrist").y;
        handMeat = (.92f + .16f*std::min(1.f, muscle(kForearmMuscles)) + .08f*std::max(0.f, muscle(kForearmMuscles) - 1))*(1 + .06f*saturate(b.who.tense[kForearmMuscles]))*(1 - .26f*old);
    }
    static float smoothstepf(float a, float c, float x) { const float t = saturate((x-a)/(c-a)); return t*t*(3 - 2*t); }
    Size of(int g) const { Size s = *this; s.group = g; return s; }
    float muscle(int g) const { return clampf(b.who.shape.muscle[g], 0, kMaxMuscle); }
    float tense() const { return saturate(b.who.tense[group]); }
    float grow(int g) const { const float m = muscle(g), top = b.who.female ? (g == kShoulderMuscles ? 1.52f : g == kUpperArmMuscles ? 1.42f : 1.32f) : g == kShoulderMuscles ? 1.80f : g == kUpperArmMuscles ? 1.62f : 1.42f; return (1 - .09f*old)*(m < .5f ? lerpf(.84f, 1, m*2) : m < 1 ? lerpf(1, 1.17f, m*2 - 1) : lerpf(1.17f, top, m - 1)); }      // muscle goes with the years
    float amp(int g, float y) const {
        const float k = grow(g); if (k <= 1) return k; float p = 1;
        if (g == kUpperArmMuscles) p = lerpf(.52f, 1, smoothstepf(eY, eY + .100f, y))*lerpf(1, .75f, smoothstepf(sY - .080f, sY - .030f, y));
        if (g == kForearmMuscles) p = lerpf(.25f, 1, smoothstepf(wY + .050f, wY + .150f, y))*lerpf(1, .62f, smoothstepf(eY - .025f, eY + .030f, y));
        return 1 + (k - 1)*p; }
    float around(float y) const { return lerpf(amp(kForearmMuscles, y), amp(kUpperArmMuscles, y), smoothstepf(eY - .020f, eY + .040f, y)); }   // how far the flesh at this height is pushed out
    float push(float y) const { return std::max(1.f, around(y)); }
    Vec3 B(float x, float y, float z) const { return Vec3(.175f + (x-.175f)*bone, y, z*bone); }
    // A thin muscle still lies ON its bone: its middle moves in only half as far as it shrinks.
    Vec3 M(float x, float y, float z) const { const float m = meat*around(y), o = std::max(m, .5f*(m+bone)); return Vec3(.176f + (x-.176f)*o, y, z*o); }
};
