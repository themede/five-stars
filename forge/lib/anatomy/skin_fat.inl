// skin_fat.inl - from bones and muscles to a body: hollows filled, fat by place,
// sex and build, breast, folds, navel, nails. Part of skin.h.
//
// THE OPEN POSE. In the bind pose the arms hang straight down inside the hips and
// the thighs touch, so one field over everything would weld them together. The
// body is therefore made with the arms 34 degrees out and the legs 12 degrees
// apart; the finished mesh is folded back by the inverse of its own weights, so
// the game, bending it out again, gets exactly the shape made here.
// The body is symmetric: only x >= 0 is computed.
constexpr float kArmOut = 34*kPi/180, kLegOut = 12*kPi/180;
struct Open {
    Vec3 S, H; float ca = std::cos(kArmOut), sa = std::sin(kArmOut), cl = std::cos(kLegOut), sl = std::sin(kLegOut);
    static Vec3 turn(const Vec3& p, const Vec3& o, float c, float s) { const float x = p.x-o.x, y = p.y-o.y; return Vec3(o.x + c*x - s*y, o.y + s*x + c*y, p.z); }
    Vec3 armOut(const Vec3& p) const { return turn(p, S, ca, sa); }
    Vec3 armIn(const Vec3& p) const { return turn(p, S, ca, -sa); }
    Vec3 legOut(const Vec3& p) const { return turn(p, H, cl, sl); }
    Vec3 legIn(const Vec3& p) const { return turn(p, H, cl, -sl); }
    // How far a point of the open pose has gone with the arm, by its direction
    // from the joint: 0 on the trunk's side, 1 on the arm's.
    float armShare(const Vec3& p) const {
        const float a = std::atan2(p.x-S.x, S.y-p.y)*180/kPi;              // 0 down, 90 out, 180 up, minus: towards the midline
        return a < -14 ? 0 : a < 90 ? smoothstep01((a+14)/36) : 1 - smoothstep01((a-90)/65);
    }
    float legShare(const Vec3& p) const { return p.x > .36f && p.y > .60f ? 0.f : smoothstep01((H.y + .05f - p.y)/.14f); }
    Vec3 shoulderIn(const Vec3& p) const { const float t = -kArmOut*armShare(p); return turn(p, S, std::cos(t), std::sin(t)); }
    Vec3 hipIn(const Vec3& p) const { const float t = -kLegOut*legShare(p); return turn(p, H, std::cos(t), std::sin(t)); }
};

// Which way a part goes when the body opens.
enum class Goes { Trunk, Shoulder, Arm, Leg };
inline Goes goesWith(const Body& b, const Part& p) {
    if (p.side < 0) return Goes::Trunk;
    const int B = p.bone, r = 1; const auto& g = b.rig;
    if (B == g.thigh[r] || B == g.calf[r] || B == g.foot[r] || B == g.toe[r]) return Goes::Leg;
    if (B == g.lowerarm[r] || B == g.hand[r] || B == g.handEnd[r]) return Goes::Arm;
    if (B == g.upperarm[r]) return p.lo.x < .11f || p.name.compare(0,7,"deltoid") == 0 || p.name == "coracobrachialis" ? Goes::Shoulder : Goes::Arm;
    if (p.name.compare(0,7,"deltoid") == 0) return Goes::Shoulder;
    return Goes::Trunk;
}

// Tape measures of section 6 of PLAN.md at muscle .5, fat .3 for the typical person,
// and how they go with muscle, fat, its place, age and the person. The heights are
// those the numbers were taken at (fit_body.js). The slopes are chosen, not
// measured: fat 1 is a BMI of about 33, muscle 1 a trained athlete, 2 the stage.
enum Limb { kTrunkTape, kArmTape, kLegTape };
struct Tape { const char* name; Limb limb; float y, man, woman, byFat, byMuscle; };
constexpr Tape kTapes[] = {
    {"hips",      kTrunkTape,  .90f, .960f, 1.000f, .27f, .07f}, {"waist",   kTrunkTape, 1.11f, .795f, .700f, .46f, .06f}, {"chest", kTrunkTape, 1.32f, 1.005f, .915f, .25f, .11f},
    {"upper arm", kArmTape,   1.30f, .318f, .275f, .32f, .17f},  {"forearm", kArmTape,   1.10f, .285f, .245f, .15f, .15f},
    {"thigh",     kLegTape,    .78f, .575f, .595f, .28f, .13f},  {"calf",    kLegTape,    .37f, .372f, .372f, .17f, .11f}, {"ankle", kLegTape,    .12f, .223f, .222f, .08f, .02f} };
constexpr int kTapeCount = 8;
// What a person is made of, in the numbers the skin needs.
struct Build {
    bool f; float F, over, dry, P, M, old; const Variation& v; const FigureShape& s;      // over: fat beyond 1; dry: 1 at no fat, 0 from .12; P: place; M: mean muscle; old: 0 at 30 years, 1 at 75
    explicit Build(const Who& w) : f(w.female), F(w.shape.fat), over(std::max(0.f, w.shape.fat-1)), dry(saturate(1-w.shape.fat/.12f)), P(w.shape.fatPlace), M(0), old(clampf((w.age-30)/45, 0, 1.3f)), v(w.v), s(w.shape) { for (float m : s.muscle) M += m/kMuscleGroups; }
    float grown(float m) const { return (f ? 1.55f : 1.8f)*(m-.5f); }      // girth goes faster once the bellies push each other apart
};
inline float wantedGirth(const Tape& t, const Who& w) {
    const Build b(w); const Variation& v = w.v; const auto& m = w.shape.muscle; const int i = (int)(&t-kTapes); float mus = 0, own = 0, place = 0, old = 0; auto z = [](float x) { return clampf(x, -2.5f, 2.5f); };
    switch (i) {
        case 0: mus = m[kGluteMuscles]; own = .020f*z(v.pelvis)+.015f*z(v.buttocks); place = .07f; break;
        case 1: mus = m[kCoreMuscles]; own = .030f*z(v.waist)+.022f*z(v.belly); place = -.10f; old = .05f; break;
        case 2: mus = .5f*(m[kChestMuscles]+m[kBackMuscles]); own = .018f*z(v.ribWidth)+.018f*z(v.ribDepth)+(w.female ? .010f*z(v.breast) : 0); place = -.03f; break;
        case 3: mus = m[kUpperArmMuscles]; old = -.08f; break;
        case 4: mus = m[kForearmMuscles]; own = .015f*z(v.boneThick); old = -.03f; break;
        case 5: mus = m[kThighMuscles]; place = .08f; old = -.05f; break;
        case 6: mus = m[kCalfMuscles]; own = .040f*z(v.calf); place = .02f; old = -.03f; break;
        default: mus = m[kCalfMuscles]; own = .025f*z(v.boneThick); break; }
    return (w.female ? t.woman : t.man)*(1 + t.byFat*((b.F < .3f ? .6f : w.female ? 1.22f : 1.f)*(b.F-.3f) + (w.female || i == 3 ? .0f : .10f)*b.over) + t.byMuscle*(w.female && (i == 5 || i == 6) ? .62f : 1.f)*b.grown(mus) + own + place*b.P*std::min(b.F, 1.5f) + old*b.old);
}
// A tape pulled tight: the hull of the points.
inline float tapeLength(std::vector<std::pair<float,float>> q) {
    std::sort(q.begin(), q.end()); std::vector<std::pair<float,float>> h; auto run = [&] { const size_t base = h.size(); for (auto& p : q) { while (h.size() >= base+2 && (h.back().first-h[h.size()-2].first)*(p.second-h[h.size()-2].second) - (h.back().second-h[h.size()-2].second)*(p.first-h[h.size()-2].first) <= 0) h.pop_back(); h.push_back(p); } h.pop_back(); };
    run(); std::reverse(q.begin(), q.end()); run(); float s = 0; for (size_t i = 0; i < h.size(); ++i) { const auto& a = h[i], & b = h[(i+1)%h.size()]; s += std::sqrt(sq(a.first-b.first) + sq(a.second-b.second)); } return s;
}
// Close to the armpit the inner side of a stout arm runs into the trunk: there the tape is held no farther out than a fifth over the free side.
inline void offTheArmpit(std::vector<std::pair<float,float>>& q, float x) { float r = 0; int n = 0; for (auto& p : q) if (p.first > x) { r += std::sqrt(sq(p.first-x)+sq(p.second)); ++n; } r *= 1.2f/std::max(1,n); for (auto& p : q) if (p.first < x) { const float l = std::sqrt(sq(p.first-x)+sq(p.second)); if (l > r) { p.first = x+(p.first-x)*r/l; p.second *= r/l; } } }
inline float bell(float x) { return std::exp(-x*x); }
inline float knots(const std::vector<std::pair<float,float>>& k, float y) {      // (y rising, value), smooth between
    if (y <= k.front().first) return k.front().second; for (size_t i = 1; i < k.size(); ++i) if (y <= k[i].first) return lerpf(k[i-1].second, k[i].second, smoothstep01((y-k[i-1].first)/(k[i].first-k[i-1].first))); return k.back().second;
}
struct Curve {                                           // the same, looked up
    float lo = 0, k = 0; std::array<float,257> v{};
    void set(const std::vector<std::pair<float,float>>& q) { lo = q.front().first; k = 256/std::max(1e-4f, q.back().first-lo); for (int i = 0; i <= 256; ++i) v[i] = knots(q, lo + i/k); }
    float operator()(float y) const { const float x = clampf((y-lo)*k, 0, 255.99f); const int i = (int)x; return lerpf(v[i], v[i+1], x-i); }
};
inline float toSegment(const Vec3& p, const Vec3& a, const Vec3& b) { return sdCapsule(p, a, b, 0); }

// What the regions give besides their parts. `dresses`: carve lays nose, lips, lids
// and ears itself (face::dress), so those parts stay out of the flesh. `filling`: what the trunk is full of.
typedef float (*Carve)(const Body&, const Vec3&, float);
struct Sources { Carve carve = face::carve; bool dresses = false; Field filling; };
// Those of a whole person (person.h).
inline Sources sourcesOf(const Body& b) { Sources s; if (face::formOf(b)) { s.dresses = true; s.carve = [](const Body& q, const Vec3& p, float d) { return face::formOf(q)->dress(p, d); }; } s.filling = trunk::inside(b); return s; }

struct Flesh {
    const Body& b; Open open; Grid body, head, hand, foot; float layer[kTapeCount], bare[kTapeCount]; std::vector<Item> forms; double seconds = 0, closing = 0, laying = 0;
    Vec3 bust, navel; float bustSize = 0; std::vector<Vec3> nail[pm::kFingers];                 // nail: middle, along, out of the nail, half sizes
    Sources src; Build w; int reach = 3;
    explicit Flesh(const Body& body_) : Flesh(body_, sourcesOf(body_)) {}
    Flesh(const Body& body_, const Sources& src_) : b(body_), src(src_), w(body_.who) { const double t0 = forge::now(); open.S = b.at("j_shoulder"); open.H = b.at("j_hip"); for (float& l : layer) l = .004f + .02f*w.F; gather(); shape(); seconds = forge::now()-t0; }
    Flesh(const Flesh&) = delete;

    // The finished skin at a point of the open pose.
    float operator()(const Vec3& q) const { const Vec3 p(std::fabs(q.x), q.y, q.z); return forked(p, unforked(p)); }
    // The same with thighs that touch run together, as a tape pulled round one of them must see it.
    float unforked(const Vec3& p) const {
        float d = sampled(p) + folds(p);
        for (const Item& i : forms) { const float o = length(maxV(maxV(i.lo-p, p-i.hi), Vec3(0,0,0))); if (o < .01f && o < d+.004f) d = smin(d, i.f(p), .003f); }
        if (p.y < .14f) { const Vec3 q = open.legIn(p), o = b.at("malleolus_lat"), m = b.at("malleolus_med"); d = smin(d, std::min(length(q-o+Vec3(.014f,0,0)), length(q-m-Vec3(.014f,0,0)))-.0165f, .012f); }      // skin on the two ankle bones, 2.5 mm outside their marks
        if (p.y > .77f && p.y < .90f && p.x < .06f) {                        // the gap between the legs ends in a narrow arch, not in a level ceiling
            const float gap = .034f*std::sqrt(saturate((kFork+.010f-p.y)/.075f)), g = .020f*bell((p.y-.840f)/.032f)*bell((p.z+.010f)/.055f); d -= g*smoothstep01((d-gap+p.x+.004f)/.024f); }
        if (p.y > 1.48f && p.x < .13f) d = src.carve(b, p, d);
        return d;
    }
    static float forked(const Vec3& p, float d) { return p.y > .87f || p.x > .05f ? d : smax(d, .0014f - (p.y < kFork ? p.x : std::sqrt(p.x*p.x + sq(p.y-kFork))), lerpf(.004f, .030f, smoothstep01((kFork-p.y)/.03f))); }      // thighs that touch are two thighs: the skin turns back at the fork, however stout, and where they press together the rim is round
    static constexpr float kFork = .848f;                                // height of the fork of the legs
    float meat(const Vec3& q) const { return sampled(Vec3(std::fabs(q.x), q.y, q.z)); }      // without lips, lids and ears
    // Fingers 1..5 and toes 6..10 (0: the rest) are kept apart half way between
    // their middle lines: digits that touch in the field stay digits in the mesh.
    mutable std::vector<Vec3> digit[11];
    float operator()(const Vec3& q, int only) const {
        const float d = (*this)(q); if (!only) return d; const Vec3 p(std::fabs(q.x), q.y, q.z), r = only < 6 ? open.armIn(p) : open.legIn(p); const int a = only < 6 ? 1 : 6;
        auto line = [&](int k) { float m = 1; for (size_t i = 0; i+1 < digit[k].size(); ++i) m = std::min(m, toSegment(r, digit[k][i], digit[k][i+1])); return m; };
        const float own = line(only); float other = 1; for (int k = std::max(a,only-1); k <= std::min(a+4,only+1); ++k) if (k != only) other = std::min(other, line(k)); return smax(d, .5f*(own-other) + .0004f, .0010f);
    }
    Vec3 grad(const Vec3& p, float e = 1e-3f, int k = 0) const { const Flesh& f = *this; return Vec3(f(p+Vec3(e,0,0),k)-f(p-Vec3(e,0,0),k), f(p+Vec3(0,e,0),k)-f(p-Vec3(0,e,0),k), f(p+Vec3(0,0,e),k)-f(p-Vec3(0,0,e),k))*(.5f/e); }
    float girth(int i) const { const Tape& t = kTapes[i]; return measure(t, [&](const Vec3& p) { return unforked(Vec3(std::fabs(p.x), p.y, p.z)); }); }
    // How much of the wanted girth is left for fat once muscles and bones are in, metres of thickness.
    float roomFor(int i) const { return (wantedGirth(kTapes[i], b.who) - bare[i])/(2*kPi); }

    // ------------------------------------------------------------ thickness ---
    float base(float dry, float fat) const { return dry + fat*w.F + (w.f ? .001f : 0); }
    Curve ofTrunk, ofArm, ofLeg, inTrunk, inArm, inLeg;
    void curves() {
        ofTrunk.set({{kTapes[0].y,layer[0]},{kTapes[1].y,layer[1]},{kTapes[2].y,layer[2]},{1.44f,base(.0025f,.009f)},{1.53f,base(.0020f,.007f)},{1.58f,base(.0010f,.005f)},{1.64f,base(.0006f,.0030f)}});
        ofArm.set({{.80f,base(.0000f,.0016f)},{.90f,base(.0004f,.003f)},{.955f,base(.0010f,.004f)},{kTapes[4].y,layer[4]},{1.17f,.35f*layer[4]+.35f*layer[3]},{kTapes[3].y,layer[3]},{1.43f,base(.0025f,.010f)}});
        ofLeg.set({{.03f,base(.0002f,.002f)},{.06f,base(.0008f,.003f)},{kTapes[7].y,layer[7]},{kTapes[6].y,layer[6]},{.51f,.25f*layer[6]+.25f*layer[5]+.0040f*(1-.6f*w.dry)},{kTapes[5].y,layer[5]},{.90f,layer[0]}});
        inTrunk.set({{1.30f,.020f},{1.45f,.022f},{1.54f,.022f}});
        inArm.set({{.86f,.0012f},{.895f,.0040f},{.93f,.010f},{.98f,.012f},{1.08f,.009f},{1.30f,.010f},{1.40f,.012f}});
        inLeg.set({{.02f,.0030f},{.045f,.008f},{.07f,.016f},{.10f,.020f},{.18f,.018f},{.40f,.010f},{.55f,.012f},{.80f,.016f}});
    }
    // Metres of fat and skin over a point of the open pose.
    float thickness(const Vec3& p) const {
        const bool f = w.f; const float skin_ = .0018f*(1-.3f*w.old), F = w.F;
        const float sa = open.armShare(p), sl = open.legShare(p);
        float t = 0;
        if (sa < 1 && sl < 1) {
            const float s = std::fabs(p.x)/std::max(1e-4f, std::sqrt(sq(p.x)+sq(p.z))), c = p.z/std::max(1e-4f, std::sqrt(sq(p.x)+sq(p.z))), fr = sq(std::max(0.f,c)), bk = sq(std::max(0.f,-c)), sd = s*s;
            const float hip = fr*(f ? .70f : .80f) + bk*((f ? 1.36f : 1.34f)+.12f*clampf(w.v.buttocks,-2.f,2.f)) + sd*(f ? 1.17f : .86f), stout = std::max(std::min(1.f, w.over), .7f*saturate((F-.45f)*2)), big = clampf(.12f*w.v.belly - .22f*w.P + .18f*w.old, -.35f, .45f), waist = fr*((f ? 1.20f : 1.35f)+big) + bk*((f ? .75f : .60f)+.15f*stout) + sd*(f ? .95f : 1.10f), chest = fr*((f ? .75f : .85f)+.15f*stout) + bk*(.85f-.42f*stout) + sd*1.15f;
            const float h = smoothstep01((p.y-kTapes[0].y)/(1.06f-kTapes[0].y)), up = smoothstep01((p.y-1.15f)/.15f), pat = lerpf(lerpf(hip, waist, h), chest, up);
            t = pat*ofTrunk(p.y);
            t += sd*(1-w.dry)*std::min(F,.6f)*saturate(2-2*F)*(f ? .022f : .012f)*bell((p.y-1.090f)/.032f);                                         // the pad over the crest of the hip
            if (p.z > 0) t += (f ? .0085f : .0035f)*(1-w.dry)*std::min(1.f,F/.3f)*bell(length(Vec3(p.x-.150f, p.y-1.352f, 0))/.044f);                      // the tail of the breast, beside the arm
            t *= 1 - .85f*bell(std::min(toSegment(p, b.at("sc_joint"), lerp(b.at("sc_joint"), b.at("acromion"), .80f)), 1.f)/.014f);                          // collarbone
            t *= 1 - .35f*bell(length(p-b.at("asis"))/.022f)*(1-saturate(w.over)); if (p.y > 1.50f && p.x < .12f) t += onFace(p);
        }
        if (sa > 0) {
            const Vec3 q = open.armIn(p); const float s = (q.z)/std::max(1e-4f, std::sqrt(sq(q.x-open.S.x)+sq(q.z)));
            float a = ofArm(q.y) - (f ? .001f*smoothstep01((.955f-q.y)/.05f) : 0);
            if (q.y > 1.0f) a *= 1 - .25f*s*smoothstep01((q.y-1.17f)/.08f);                                                  // thicker behind, over the triceps
            a *= 1 - .6f*bell(length(q-b.at("olecranon"))/.016f); t = lerpf(t, a, sa);
        }
        if (sl > 0) {
            const Vec3 q = open.legIn(p); const float r = std::max(1e-4f, std::sqrt(sq(q.x-open.H.x)+sq(q.z))), in_ = (open.H.x-q.x)/r, fr = q.z/r;
            float l = ofLeg(q.y);
            const float thigh = 1 + .15f*std::max(0.f,in_) + (f ? .42f : .05f)*std::max(0.f,-in_)*smoothstep01((q.y-.68f)/.15f) - .15f*std::max(0.f,fr), shin = 1 - .55f*std::max(0.f, .8f*fr+.6f*in_) + .25f*std::max(0.f,-fr);
            l *= lerpf(shin, thigh, smoothstep01((q.y-.46f)/.10f)); l *= 1 - .5f*bell(length(q-b.at("patella"))/.024f);
            { const float m = bell(std::min(length(q-b.at("malleolus_lat")), length(q-b.at("malleolus_med")))/.012f); l *= 1 - .7f*m; } t = lerpf(t, l, sl);
        }
        const float thin = sa > 0 ? sa*smoothstep01((.93f-open.armIn(p).y)/.05f) : sl > 0 ? sl*smoothstep01((.05f-open.legIn(p).y)/.03f)*smoothstep01((p.z-.09f)/.05f) : 0; (void)F; return skin_*(1-.35f*thin) + std::max(0.f, t)*(1-.4f*w.old*thin);
    }
    // Fat of cheek, chin and neck: a second chin when stout, jowls with the years.
    float onFace(const Vec3& p) const {
        const float F = w.F, chin = b.at("chin").y; const Vec3 jaw = b.at("jaw_angle"); float t = 0;
        if (src.dresses && p.y > 1.52f) {                                // over real bone: the soft layer of the cheeks, a thin one on brow and crown
            const float c = bell(length(Vec3((p.x-.044f)/.026f,(p.y-(chin+.054f))/.034f,(p.z-.052f)/.045f))), g = std::min(F,1.f)*(1-.7f*w.dry);
            t += .0012f*smoothstep01((p.y-1.70f)/.02f) + (.0055f+.0100f*g+(w.f ? .0045f*(1-w.dry) : 0))*c + (.0030f+.0042f*g)*bell(length(Vec3((p.x-.031f)/.018f,(p.y-(b.at("alare").y+.013f))/.013f,(p.z-.088f)/.025f))) + (.0016f+.002f*g)*smoothstep01((1.60f-p.y)/.03f) + (w.f ? .0012f : 0)*bell(length(Vec3(p.x/.022f,(p.y-chin-.008f)/.014f,(p.z-.09f)/.03f))); }
        t += (.0060f*std::max(0.f,F-.3f))*bell(length(Vec3((p.x-.040f)/.024f,(p.y-(chin+.052f))/.030f,(p.z-.050f)/.035f)));                       // cheek
        t += (.020f*std::max(0.f,std::min(F,1.6f)-.50f)+.0025f*w.old)*bell(length(Vec3(p.x/.045f,(p.y-(chin-.012f))/.020f,(p.z-.045f)/.032f)));               // under the chin
        t += (.0062f*std::max(0.f,F-.5f)+.0032f*w.old)*bell(length(Vec3((p.x-.72f*jaw.x)/.015f,(p.y-(.5f*(chin+jaw.y)+.002f))/.013f,(p.z-.048f)/.022f)));      // jowl
        t += (.0045f*w.over+.0050f*saturate((F-.5f)*2))*smoothstep01((1.60f-p.y)/.05f);                                                                                       // the whole neck
        t += .008f*w.over*smoothstep01(-p.z/.03f)*bell((p.y-1.555f)/.030f);                                                                  // nape
        return t;
    }
    // How freely the skin rounds over what is under it: 0 where it lies on bone and tendon.
    float loose(const Vec3& p) const {
        float s = 1 - .45f*smoothstep01((p.y-1.44f)/.06f); const float sa = open.armShare(p), sl = open.legShare(p);
        if (sa > 0) s = lerpf(s, .10f + .75f*smoothstep01((open.armIn(p).y-.96f)/.22f), sa); if (sl > 0) s = lerpf(s, .10f + .35f*smoothstep01((open.legIn(p).y-.17f)/.13f) + .55f*smoothstep01((open.legIn(p).y-.55f)/.10f), sl); return s;
    }
    // The same over the head, where a step would be seen at once: wide everywhere, so that
    // temple, forehead and cheek are one skin; narrow only round the eye, under the chin and at the root of the nose.
    float headHollow(const Vec3& p) const {
        const Vec3 e = b.at("eye"); const float chin = b.at("chin").y, mouth = b.at("stomion").y; auto at = [&](float x, float y, float z, float rx, float ry, float rz) { return bell(length(Vec3((p.x-x)/rx, (p.y-y)/ry, (p.z-z)/rz))); };
        float c = lerpf(.022f, .031f, smoothstep01((p.y-1.57f)/.08f));
        c = lerpf(c, .013f, at(0, chin-.012f, .050f, .050f, .022f, .045f)); c = lerpf(c, .015f, at(0, .5f*(chin+mouth), .098f, .022f, .014f, .030f)); c = lerpf(c, .009f, at(0, e.y+.006f, .105f, .014f, .020f, .034f));
        c = lerpf(c, .042f, at(.046f, chin+.046f, .055f, .022f, .026f, .040f));      // cheek
        c = lerpf(c, .006f, at(e.x, e.y+.002f, e.z+.006f, .021f, .014f, .034f)); return c*(1 - .55f*w.dry);
    }
    // Hollows narrower than twice this are filled.
    float hollow(const Vec3& p) const {
        const float sa = open.armShare(p), sl = open.legShare(p); float c = inTrunk(p.y);
        if (sa > 0) c = lerpf(c, inArm(open.armIn(p).y), sa);
        if (sl > 0) { c = lerpf(c, inLeg(open.legIn(p).y), sl); if (p.y < .08f) c = lerpf(c, .0014f, smoothstep01((p.z-.120f)/.025f)); }
        if (p.y > 1.47f) c = lerpf(c, headHollow(p), smoothstep01((p.y-1.47f)/.07f));
        if (p.y > 1.28f && p.y < 1.50f && p.x > .06f && p.x < .26f) c = std::max(c, (.026f+.012f*std::min(1.f,w.F/.3f))*bell(length(Vec3(p.x-open.S.x+.045f, (p.y-open.S.y+.050f)*.8f, (std::fabs(p.z)-.030f)*.7f))/.050f));      // between breast, shoulder blade and arm
        // the front of the neck is one round form over windpipe and straps, with a shallow pit above the breastbone; the flank goes over the crest of the hip without a ledge
        if (p.z > 0 && p.y > 1.42f && p.y < 1.58f && p.x < .07f) c = lerpf(c, w.f ? .046f : .034f, (1-.6f*w.dry)*bell((p.y-1.500f)/.034f)*(1-smoothstep01((p.x-.035f)/.030f))*smoothstep01(p.z/.02f));
        const float soft = std::min(1.f, w.F/.3f)*(1-w.dry);
        if (p.y > 1.40f && p.x > .12f) c = std::max(c, .034f*bell(length(p-b.at("acromion")-Vec3(.006f,.004f,0))/.045f));
        if (p.z < 0 && p.y > 1.02f && p.y < 1.46f && sa < 1) c = lerpf(c, .040f, soft*(1-sa)*smoothstep01((p.y-1.02f)/.08f)*smoothstep01((1.475f-p.y)/.10f)*smoothstep01((-p.z-.01f)/.04f));       // the back: one soft plane over blade and spine
        if (sl > 0 && p.z > 0) { const Vec3 q = open.legIn(p)-b.at("patella"); c = std::max(c, .017f*soft*bell(length(Vec3(q.x,q.y+.005f,0))/.055f)); }
        if (p.y > .94f && p.y < 1.20f && p.x > .07f && sa < .5f) c = std::max(c, lerpf(c, .055f, (1-.7f*w.dry)*saturate(2-2*w.F)*bell((p.y-1.075f)/.050f)*smoothstep01((p.x-.07f)/.04f)));
        if (w.F > .6f && p.y > .95f) c = std::min(c, lerpf(c, .034f, saturate((w.F-.6f)*2)));
        return c*(1 + (.5f*std::min(w.F,1.5f) - .30f*w.dry*smoothstep01((p.y-.98f)/.06f))*(1-sa)*(1-sl)*smoothstep01((1.5f-p.y)/.1f));
    }

    // Where ordinary fat veils what lies under it altogether: 0..1 of an extra smoothing of the finished skin.
    float veiled(const Vec3& p) const {
        const float soft = std::min(1.f, w.F/.3f)*(1-w.dry)*(1-.5f*clampf(w.grown(w.M),0,1.f)); if (soft <= 0) return 0; const float sa = open.armShare(p); float v = 0;
        if (p.z > 0) { v = std::max(v, .95f*saturate(1.5f*bell(length(Vec3(p.x-.105f, (p.y-.955f)*.8f, 0))/.050f)));                         // the front of the hip: belly runs into thigh
            v = std::max(v, .90f*bell((p.y-.930f)/.036f)*(1-smoothstep01((p.x-.085f)/.05f)));                                                  // the belly has no lower rim
            v = std::max(v, .80f*bell(length(Vec3(p.x-.150f, p.y-1.375f, 0))/.050f));                                                         // from the shoulder to the chest
            v = std::max(v, (w.f ? .85f : .60f)*bell((p.y-(w.f ? 1.500f : 1.494f))/(w.f ? .036f : .028f))*(1-smoothstep01((p.x-.040f)/.035f)));                                            // throat
            const Vec3 q = open.legIn(p)-b.at("patella"); v = std::max(v, .45f*bell(length(Vec3(q.x,q.y+.010f,0))/.060f)); }
        else { v = .8f*(1-sa)*smoothstep01((p.y-1.42f)/.08f)*(1-smoothstep01((p.x-.060f)/.05f));                                                // nape
            v = std::max(v, .72f*(1-sa)*smoothstep01((p.y-1.04f)/.08f)*smoothstep01((1.475f-p.y)/.11f)*smoothstep01((-p.z-.02f)/.04f)); }         // blade and loins: the two overlap, or a level line is left between them
        return std::max(v*soft, .80f*bell(length(p-b.at("acromion")-Vec3(.004f,.002f,0))/.036f)); }      // the end of the shoulder is one round form on everybody
    // ---------------------------------------------------------------- folds ---
    float folds(const Vec3& p) const {
        float d = 0; const float F = std::min(w.F, 1.4f);
        if (p.y > .80f && p.y < 1.12f) {
            if (p.z < .02f) {
                d += std::min(.020f, .004f + .45f*layer[0])*bell(p.x/.0075f)*smoothstep01((p.y-.850f)/.03f)*(1-smoothstep01((p.y-.955f)/.055f))*smoothstep01(-p.z/.03f);          // between the buttocks
                const Vec3 q = open.legIn(p); const float x = (q.x-.030f)/.080f, y = .846f + .016f*x*x; if (x > -.6f && x < 1.3f) d += std::min(.010f, .0005f + .17f*layer[0])*(1-.35f*std::min(1.f,w.over))*bell((q.y-y)/(.009f+.008f*std::min(1.f,w.over)))*(1-smoothstep01((x-.35f)/.7f))*smoothstep01(-p.z/.03f);     // under them
            } else {
                const Vec3 a = b.at("asis") + Vec3(-.012f,-.035f,0), c = b.at("pubis") + Vec3(.012f,-.020f,0); const float x = saturate((a.x-p.x)/(a.x-c.x)), y = lerpf(a.y, c.y, x); d += (.0012f+.0014f*F)*saturate(1-1.5f*w.over)*bell((p.y-y)/(.013f+.005f*std::min(1.f,F)))*bell((x-.6f)/.45f)*smoothstep01(p.z/.03f);     // groin
                d += (.006f + .010f*F)*bell(length(Vec3(p.x*1.1f, p.y-navel.y, 0))/.0065f);
            }
        }
        if (p.y > 1.0f && p.y < 1.45f && p.x < .05f && p.z < 0) d += .0022f*std::max(0.f,1-.6f*F)*bell(p.x/.012f)*smoothstep01((p.y-1.0f)/.06f)*(1-smoothstep01((p.y-1.40f)/.05f));   // furrow of the spine
        if (w.over > 0 && p.y > .96f && p.y < 1.25f) {                       // rolls at the flank and across the back
            const float side = smoothstep01((.10f-p.z)/.10f)*smoothstep01((p.x-.03f)/.05f)*(1-open.armShare(p)); d += .0085f*std::min(1.f,w.over)*side*(bell((p.y-1.158f-.016f*bell((p.z+.02f)/.08f)-.10f*std::max(0.f,.13f-p.x))/.0230f)*(.45f+.55f*smoothstep01((p.x-.05f)/.08f)) + .6f*bell((p.y-1.020f+.06f*std::max(0.f,.13f-p.x))/.0240f)*smoothstep01((p.x-.05f)/.08f)); }
        if (w.over > 0 && p.y > 1.50f && p.y < 1.60f && p.z < .02f) d += .0030f*std::min(1.f,w.over)*bell((p.y-1.540f-.25f*p.x)/.010f)*smoothstep01((-.01f-p.z)/.03f);
        if (!w.f && p.y > 1.52f && p.y < 1.60f && p.z > 0) { const Vec3 l = b.at("larynx"); d -= .0042f*(1-.7f*std::min(1.f,w.F))*bell(length(Vec3(p.x/.0110f, (p.y-l.y)/.0120f, 0))); }      // the Adam's apple under the skin
        if (w.old > 0) years(p, d);
        if (bustSize > 0) { const float r = length(p-bust); d -= .0010f*bell(r/.013f) + .0018f*bell(r/.0055f); }
        else if (p.y > 1.2f && p.y < 1.4f) d -= .0011f*bell(length(p-bust)/.008f);
        if (p.x > .3f && p.y < 1.1f) { const Vec3 q = open.armIn(p); for (const auto& n : nail) if (!n.empty()) d -= .0007f*onNail(n, q); }
        return d;
    }
    // What slack skin does: from the wing of the nose past the mouth, from the mouth to
    // the jaw, cords down the front of the neck, folds over elbow and knee.
    void years(const Vec3& p, float& d) const {
        const float a = w.old;
        if (p.y > 1.56f && p.y < 1.68f && p.z > .04f && p.x < .06f) {
            auto mark = [&](const char* n, const Vec3& q) { auto i = b.marks.find(n); return i == b.marks.end() ? q : i->second; };
            const Vec3 wing = mark("alare", Vec3(.0175f,1.6480f,.0900f)), lip = mark("cheilion", Vec3(.0245f,1.6130f,.0820f)); auto line = [&](const Vec3& s, const Vec3& e) { const float t = saturate(((p.x-s.x)*(e.x-s.x)+(p.y-s.y)*(e.y-s.y))/std::max(1e-6f, sq(e.x-s.x)+sq(e.y-s.y))); const float x = p.x-lerpf(s.x,e.x,t), y = p.y-lerpf(s.y,e.y,t); return bell(std::sqrt(x*x+y*y)/.0030f)*(.35f+.65f*std::sin(kPi*clampf(t,.08f,.92f))); };
            d += .0017f*a*line(wing+Vec3(.003f,.001f,0), Vec3(lip.x+.0085f, lip.y+.001f, 0)) + .0014f*a*line(lip+Vec3(.0025f,-.004f,0), Vec3(lip.x+.0045f, lip.y-.021f, 0));
        }
        if (p.y > 1.46f && p.y < 1.575f && p.z > 0) d -= .0022f*a*bell((p.x-lerpf(.020f,.010f,saturate((p.y-1.47f)/.09f)))/.0045f)*smoothstep01((p.y-1.465f)/.02f)*smoothstep01((1.575f-p.y)/.02f);
        if (p.x > .2f && p.y > 1.0f && p.y < 1.35f) { const Vec3 q = open.armIn(p); const float y = q.y-b.at("olecranon").y; if (q.z < 0 && std::fabs(y) < .05f) d += .0011f*a*(bell((y-.012f)/.0035f)+bell((y-.026f)/.0035f))*smoothstep01(-q.z/.015f); }
        if (p.y > .45f && p.y < .60f) { const Vec3 q = open.legIn(p), k = b.at("patella"); d += .0014f*a*(bell((q.y-k.y-.030f)/.0050f)+.8f*bell((q.y-k.y-.050f)/.0055f))*bell((q.x-k.x)/.030f)*smoothstep01(q.z/.02f); }
    }
    static float onNail(const std::vector<Vec3>& n, const Vec3& q) {     // 1 on the plate, 0 off it
        const Vec3 r = q-n[0], side = cross(n[1], n[2]); if (dot(r,n[2]) < 0 || lengthSq(r) > 4e-4f) return 0; const float u = std::fabs(dot(r,side))/n[3].x, v = std::fabs(dot(r,n[1]))/n[3].y; return 1 - smoothstep01((std::sqrt(std::sqrt(sq(sq(u)) + sq(sq(v)))) - .86f)/.22f);
    }

private:
    std::vector<Item> whole, handOnly, footOnly, headOnly;
    static Item turned(const Field& f, Vec3 lo, Vec3 hi, const std::function<Vec3(const Vec3&)>& in, const std::vector<std::function<Vec3(const Vec3&)>>& outs, float pad) {
        Item o; o.f = [f,in](const Vec3& p) { return f(in(p)); }; o.lo = Vec3(1e9f,1e9f,1e9f); o.hi = o.lo*-1.f; for (auto& out : outs) for (int k = 0; k < 8; ++k) { const Vec3 c = out(Vec3(k&1 ? hi.x : lo.x, k&2 ? hi.y : lo.y, k&4 ? hi.z : lo.z)); o.lo = minV(o.lo, c); o.hi = maxV(o.hi, c); } o.lo = o.lo - Vec3(pad,pad,pad); o.hi = o.hi + Vec3(pad,pad,pad); return o;
    }
    void put(const Item& i) { whole.push_back(i); if (i.hi.y > 1.47f && i.lo.x < .13f) headOnly.push_back(i); const Field f = i.f; if (i.lo.x < .06f) { whole.push_back({[f](const Vec3& p) { return f(Vec3(-p.x,p.y,p.z)); }, Vec3(-i.hi.x,i.lo.y,i.lo.z), Vec3(-i.lo.x,i.hi.y,i.hi.z)}); if (i.hi.y > 1.47f) headOnly.push_back(whole.back()); } }
    void gather() {
        const Open o = open; auto same = [](const Vec3& p) { return p; };
        for (const Part& q : b.parts) {
            if (q.side == 0 || q.layer == Layer::Tooth || q.layer == Layer::Eye || (src.dresses && (q.layer == Layer::Skin || q.name.compare(0,5,"nose_") == 0))) continue;                 // the left side is the mirror image
            if (q.layer == Layer::Skin) { forms.push_back({q.f, q.lo, q.hi}); continue; }
            const Goes g = goesWith(b, q);
            if (g == Goes::Trunk) { if (q.side < 0 && q.lo.x >= -1e-4f) put({q.f,q.lo,q.hi}); else if (q.side < 0) { whole.push_back({q.f,q.lo,q.hi}); if (q.hi.y > 1.47f) headOnly.push_back(whole.back()); } else put({q.f,q.lo,q.hi}); }
            if (g == Goes::Arm) { put(turned(q.f, q.lo, q.hi, [o](const Vec3& p) { return o.armIn(p); }, {[o](const Vec3& p) { return o.armOut(p); }}, 0)); if (q.lo.y < 1.0f) handOnly.push_back({q.f,q.lo,q.hi}); }
            if (g == Goes::Shoulder) { const Field f = q.f; const Vec3 s = o.S; const bool delt = q.name.compare(0,7,"deltoid") == 0;      // a tendon that has gone with the arm ends a hand's breadth down it
                Item i = turned(f, q.lo, q.hi, [o](const Vec3& p) { return o.shoulderIn(p); }, {same, [o](const Vec3& p) { return Open::turn(p, o.S, std::cos(kArmOut*.5f), std::sin(kArmOut*.5f)); }, [o](const Vec3& p) { return o.armOut(p); }}, .01f);
                const Field g2 = i.f; if (!delt) i.f = [g2,o,s](const Vec3& p) { return g2(p) + 3*o.armShare(p)*std::max(0.f, length(p-s)-.095f); }; put(i); }
            if (g == Goes::Leg) { put(turned(q.f, q.lo, q.hi, [o](const Vec3& p) { return o.hipIn(p); }, {same, [o](const Vec3& p) { return o.legOut(p); }}, .006f)); if (q.lo.y < .2f) footOnly.push_back({q.f,q.lo,q.hi}); }
        }
        // what fills the trunk: lungs, heart, bowel. Never reaches the skin.
        const Strand bowel({{Vec3(0,.893f,-.012f),.030f,.040f},{Vec3(0,.925f,-.010f),.045f,.046f},{Vec3(0,.965f,-.005f),.055f,.040f},{Vec3(0,1.06f,.010f),.085f,.048f},{Vec3(0,1.20f,.008f),.095f,.062f},{Vec3(0,1.33f,.000f),.090f,.062f},{Vec3(0,1.43f,-.010f),.040f,.035f},{Vec3(0,1.50f,-.012f),.020f,.020f}}); if (src.filling) { whole.push_back({src.filling, Vec3(-.17f,.93f,-.12f), Vec3(.17f,1.47f,.13f)});
            // the deep neck and what lies under the slope of the trapezius
            auto fill_ = [&](const Strand& s, bool head) { Item q; q.f = s; s.box(q.lo, q.hi, .01f); if (head) { whole.push_back(q); headOnly.push_back(q); } else put(q); };
            const float n = (w.f ? .90f : 1.f)*(.94f+.12f*std::min(w.s.muscle[kNeckMuscles],1.5f)); const float back = b.at("mastoid").z+.018f;
            fill_(Strand({{Vec3(0,1.44f,-.018f),.050f*n,.040f*n},{Vec3(0,1.50f,-.016f),.049f*n,.044f*n},{Vec3(0,1.56f,-.014f),.047f*n,.046f*n},{Vec3(0,1.615f,-.018f+.5f*back),.045f*n,.046f*n}}), true);
            fill_(Strand({{Vec3(.030f,1.515f,-.026f),.026f*n,.030f*n},{Vec3(.070f,1.488f,-.024f),.024f*n,.026f*n},{Vec3(.120f,1.466f,-.014f),.020f,.022f},{Vec3(.155f,1.462f,-.008f),.016f,.018f}}, Vec3(0,1,0)), false); } Item i; i.f = bowel; bowel.box(i.lo, i.hi, .05f); i.lo.x = -.11f; i.hi.x = .11f; whole.push_back(i);
        const pm::HandFrame& hf = pm::handFrame(w.f); const Vec3 w = b.at("j_wrist");
        for (int f = 0; f < pm::kFingers; ++f) for (int j = 0; j < 4; ++j) digit[1+f].push_back(w+hf.joint[f][j]);
        for (int f = 0; f < pm::kFingers; ++f) { const Vec3 a = w+hf.joint[f][2], t = w+hf.joint[f][3], along = normalize(t-a); Vec3 out = hf.pulp[f]*-1.f; const float bent = hf.bent[f][0]+hf.bent[f][1]+hf.bent[f][2]; (void)bent; out = normalize(out - along*dot(out,along)); const float wide = (f == pm::kThumb ? .0062f : f == pm::kLittle ? .0042f : .0052f)*hf.girth;
            nail[f] = { lerp(a, t, .70f) + out*.006f, along, out, Vec3(wide, wide*1.15f, 0) }; }
    }
    // Living soft tissue is drawn together where the regions leave it too wide: the neck is set in under the jaw and hollow at the nape,
    // the hip leaves the waist in one line instead of a shelf on its crest. Where the finished skin is at p, the flesh was at drawn(p).
    Vec3 drawn(const Vec3& p) const {
        Vec3 q = p; if (p.y > 1.46f && p.y < 1.66f && std::fabs(p.x) < .16f) {
            const Vec3 j = b.at("jaw_angle"); const float chin = b.at("chin").y, z = clampf((p.z-j.z)/.080f, -1.f, 1.f), edge = z > 0 ? lerpf(j.y, chin, z) : j.y - .018f*z;
            const float k = smoothstep01((edge+lerpf(.004f,.016f,saturate(-z*2))-p.y)/lerpf(.034f,.078f,saturate(.5f-z)))*smoothstep01((p.y-1.470f)/.060f)*(1-smoothstep01((std::fabs(p.x)-.10f)/.06f))*(1-.55f*std::min(1.f,w.over+.6f*saturate((w.F-.5f)*2)))*(1-.40f*clampf(w.grown(w.s.muscle[kNeckMuscles]),0,1.f))*(1-.5f*w.dry);
            const float big = clampf(w.grown(w.s.muscle[kNeckMuscles]),0,1.5f), nape = smoothstep01(-(p.z+.01f)/.04f)*big*smoothstep01((1.655f-p.y)/.04f)*smoothstep01((p.y-1.475f)/.05f)*(1-smoothstep01((std::fabs(p.x)-.05f)/.06f));
            q.x /= 1-(w.f ? .215f : .245f)*k; const float c = -.010f; q.z = c + (p.z-c)/((1-(w.f ? .160f : .165f)*k)*(1-.11f*nape)); }
        else if (p.y > .96f && p.y < 1.14f) q.x /= 1-(w.f ? .040f : .018f)*(1-.6f*std::min(1.f,w.over))*bell((p.y-1.048f)/.028f)*smoothstep01((std::fabs(p.x)-.06f)/.05f)*(1-smoothstep01((std::fabs(p.x)-.20f)/.05f));
        if (w.f) {
            const float x = std::fabs(p.x), mus = 1-.5f*clampf(w.grown(w.s.muscle[kShoulderMuscles]),0,1.f);                                       // narrower and sloping shoulders, less so when trained
            if (p.y > 1.30f && p.y < 1.54f && x > .10f && x < .32f) { q.x += (p.x < 0 ? -1 : 1)*.0085f*mus*smoothstep01((x-.135f)/.060f)*smoothstep01((p.y-1.325f)/.055f); q.y += .0070f*mus*smoothstep01((x-.105f)/.065f)*smoothstep01((p.y-1.40f)/.05f); }
            if (p.z < 0 && p.y > .98f && p.y < 1.24f) q.z -= .0075f*(1-.6f*std::min(1.f,w.over))*bell((p.y-1.105f)/.050f)*smoothstep01(-p.z/.05f)*(1-smoothstep01((x-.085f)/.06f)); }      // the loins hollow
        return q; }
    float sampled(const Vec3& at) const {
        // the mirrored halves of the head meet level at the midline: no edge down the forehead and the chin
        const float level = at.y > 1.47f ? 3e-3f*smoothstep01((at.y-1.47f)/.05f) : 0; const Vec3 p = drawn(level > 0 ? Vec3(std::sqrt(at.x*at.x + level*level), at.y, at.z) : at); float d = body.at(p); auto over = [&](const Grid& g, const Vec3& q) { const float r = g.room(q); if (r > 0) d = lerpf(d, g.at(q), smoothstep01(r/.010f)); };
        if (p.y > 1.45f) { Vec3 q = p; q.x = std::max(q.x, head.lo.x + .0101f); const float r = head.room(q); if (r > 0) { d = lerpf(d, head.at(p), smoothstep01(r/.010f)*smoothstep01((p.y-1.495f)/.05f)); } }
        else if (p.x > .25f && p.y < 1.15f && p.y > .40f) over(hand, open.armIn(p));
        else if (p.y < .20f) over(foot, open.legIn(p));
        return d;
    }
public:
    float sideLimit(const Tape& t) const { return t.y > 1.2f ? open.S.x+.012f+.020f*w.over : t.y > 1.f ? .27f+.025f*w.over : .27f+.07f*w.over; }      // the arm begins there
private:
    template<class F> float measure(const Tape& t, const F& f) const {
        std::vector<std::pair<float,float>> q; const int n = 60; const bool trunk = t.limb == kTrunkTape;
        for (int i = 0; i < (trunk ? n+1 : 2*n); ++i) {
            const float a = kPi*i/n, x = std::sin(a), z = std::cos(a); const Vec3 c = trunk ? Vec3(0,t.y,0) : t.limb == kArmTape ? Vec3(open.S.x,t.y,0) : Vec3(open.H.x,t.y,0);
            auto put_ = [&](const Vec3& p) { return trunk ? p : t.limb == kArmTape ? open.armOut(p) : open.legOut(p); };
            const float wide = .26f+.12f*w.over; float far_ = trunk ? std::min(wide, x > .1f ? sideLimit(t)/x : 9.f) : std::max(t.limb == kLegTape ? .125f+.055f*w.over : .125f, 1.4f*wantedGirth(t, b.who)/(2*kPi));      // never shorter than what it is asked to read
            if (t.limb == kLegTape) while (far_ > .02f && put_(c + Vec3(x,0,z)*far_).x < .0015f) far_ -= .002f;
            if (t.limb == kArmTape && t.y > 1.2f) { float r = .010f, was = -1; for (; r < far_; r += .003f) { const float d = f(put_(c + Vec3(x,0,z)*r)); if (d >= 0) { r -= .003f*d/std::max(1e-6f, d-was); break; } was = d; } q.push_back({x*r,z*r}); continue; }
            float r = far_, was = f(put_(c + Vec3(x,0,z)*r)); if (was < 0) { q.push_back({x*r,z*r}); if (trunk) q.push_back({-x*r,z*r}); continue; }
            for (r -= .004f; r > .008f; r -= .004f) { const float d = f(put_(c + Vec3(x,0,z)*r)); if (d < 0) { r += .004f*(-d)/(was-d); break; } was = d; }
            q.push_back({x*r, z*r}); if (trunk) q.push_back({-x*r, z*r});
        }
        if (t.limb == kArmTape && t.y > 1.2f) offTheArmpit(q, 0); return tapeLength(q);
    }
    void shape() {
        const float F = w.F, M = w.M, keep = clampf((.46f - .9f*F)*(.55f+.75f*M) + .22f*w.dry, .0f, .85f)*(w.f ? .7f : 1.f); reach = F > .85f ? 7 : 3; auto kept = [this,keep](const Vec3& p) { return keep*smoothstep01((loose(p)-.10f)/.35f)*lerpf(1.f, .5f*w.dry, smoothstep01((p.y-1.42f)/.06f)); };
        const double t0 = forge::now(); if (F > .85f) body.size(Vec3(-.008f,-.03f,-.31f), Vec3(.70f,1.85f,.43f), .004f); else body.size(Vec3(-.008f,-.03f,-.21f), Vec3(.68f,1.85f,.30f), .004f); body.middle = 2; fill(body, whole, .008f);
        head.size(Vec3(-.0025f,1.49f,-.135f), Vec3(.115f,1.85f,.155f), .00125f); head.middle = 2; fill(head, headOnly, .003f);
        const Vec3 wr = b.at("j_wrist"), a = b.at("j_ankle"); hand.size(wr+Vec3(-.075f,-.225f,-.065f), wr+Vec3(.050f,.050f,.095f), .001f); fill(hand, handOnly, .0015f);
        foot.size(a+Vec3(-.085f,-.11f,-.11f), a+Vec3(.085f,.075f,.235f), .0013f); fill(foot, footOnly, .0025f);
        const Open o = open; auto c = [this](const Vec3& p) { return hollow(p); };
        curves(); { std::thread side[] = { std::thread([&] { closeUp(head, c, [this,keep](const Vec3&) { return .4f*keep*w.dry; }, 1|4, 4); }),
                                 std::thread([&] { closeUp(hand, [this,o](const Vec3& q) { return hollow(o.armOut(q))*(1-.35f*w.old); }, [this](const Vec3&) { return .12f+.25f*w.old; }, 8); }),
                                 std::thread([&] { closeUp(foot, [this,o](const Vec3& q) { return hollow(o.legOut(q)); }, [kept,o](const Vec3& q) { return kept(o.legOut(q)); }, 8); }) }; closeUp(body, c, kept, 1, reach); for (auto& s : side) s.join(); }
        const double t1 = forge::now(); const Grid bodyIn = body, footIn = foot;
        for (int i = 0; i < kTapeCount; ++i) bare[i] = measure(kTapes[i], [&](const Vec3& p) { return bodyIn.at(p); });
        for (int i = 0; i < kTapeCount; ++i) layer[i] = clampf(roomFor(i)*1.15f - .001f, 0, .145f);       // a good first guess saves turns
        auto front = [&](float x, float y) { for (float z = .42f; z > 0; z -= .002f) if (body.at(Vec3(x,y,z)) < 0) return Vec3(x,y,z); return Vec3(x,y,.1f); };
        navel = Vec3(0, b.at("l4").y+.012f, .1f);
        const int turns = 6; const float most = reach*8*body.h*.98f;
        for (int turn = 0; turn < turns; ++turn) {
            curves(); body.each([&](size_t i, const Vec3& p) { body.d[i] = bodyIn.d[i] > most || bodyIn.d[i] < -.03f ? bodyIn.d[i] : bodyIn.d[i] - thickness(p); });
            foot.each([&](size_t i, const Vec3& q) { foot.d[i] = std::fabs(footIn.d[i]) > .03f ? footIn.d[i] : footIn.d[i] - thickness(o.legOut(q)); });
            bustSize = 0;
            const float full = w.f ? saturate((F-.3f)/.7f) : 0, sag = (w.f ? .030f : .020f)*w.old + .010f*std::min(w.over,1.f) + .013f*full, manly = w.f ? 1 : saturate((F-.7f)/.5f);
            if (manly > 0) {                                            // two balls run together: the full lower one and the slope above it; on a stout man a shallow one
                const float R = w.f ? (F < .3f ? .052f + .044f*F : .058f + .024f*std::min(F,1.f)) + .012f*w.over - .003f*std::min(M,1.f) + .0050f*clampf(w.v.breast,-2.f,2.5f) : .034f + .018f*(F-.7f), in_ = w.f ? .40f-.17f*full : .47f+.45f*(1-manly)+.12f; const Vec3 wall = front(.080f, 1.285f), up = front(.082f, 1.345f), low = wall + Vec3(.004f*w.over,-.004f-sag,-R*in_), high = up + Vec3(-.004f,-.5f*sag,-R*(in_+.15f));
                body.each([&](size_t i, const Vec3& p) { if (p.y < 1.12f || p.y > 1.46f || p.z < -.01f || p.x > .22f) return; const Vec3 q = p-low; const float e = (length(Vec3(q.x/1.10f, q.y, q.z*(w.f ? 1.10f : .98f))) - R); body.d[i] = smin(body.d[i], smin(e, length(p-high)-R*.74f, .045f), .026f); });
                if (w.f) bustSize = R;
            }
            const float hang = std::max(0.f, F-.75f) + .30f*std::max(0.f,-w.P)*std::min(F,1.f) + .10f*std::max(0.f,w.v.belly)*std::min(1.f,F*1.5f) + .12f*w.old*std::min(1.f,F*1.5f);
            if (hang > .03f) {                                          // the belly rests on itself
                const float A = std::min(1.35f, hang); const Vec3 r(.120f+.045f*A, .075f+.030f*A, .040f+.060f*A), m(0, 1.010f-.030f*A, front(0, 1.010f).z - r.z*(1.0f-.42f*A)), g(1/r.x,1/r.y,1/r.z);
                body.each([&](size_t i, const Vec3& p) { if (p.y < .82f || p.y > 1.20f || p.z < 0 || p.x > .26f) return; const Vec3 q = p-m, a_(q.x*g.x,q.y*g.y,q.z*g.z), n_(a_.x*g.x,a_.y*g.y,a_.z*g.z); const float k = length(a_), e = k*(k-1)/std::max(1e-4f,length(n_)); body.d[i] = smin(body.d[i], e, .040f+.040f*std::min(1.f,A)); });
            }
            soften(body, 2); const Grid firm = body; soften(body, std::max(1, (int)std::lround(2 + 32*std::min(F,1.1f) - 6*(M-.5f) + (w.f ? 4 : 0))));
            body.each([&](size_t i, const Vec3& p) { if (std::fabs(firm.d[i]) < .03f) body.d[i] = lerpf(firm.d[i], body.d[i], loose(p)); }); { const Grid veil = veilOf(body, 80); body.each([&](size_t i, const Vec3& p) { if (std::fabs(body.d[i]) < .03f && p.y > .40f) { const float v = veiled(p); if (v > .01f) body.d[i] = lerpf(body.d[i], veil.d[i], v); } }); } soften(foot, 3);
            bust = w.f ? front(.086f, 1.281f-.6f*sag) : front(.102f, 1.300f); navel.z = front(0, navel.y).z;
            float worst = 0; for (int i = 0; i < kTapeCount; ++i) { const float e = (wantedGirth(kTapes[i], b.who) - girth(i))/(2*kPi); worst = std::max(worst, std::fabs(e)); if (turn+1 < turns) layer[i] = clampf(layer[i] + e*1.05f, 0, .145f); }
            if (worst < .0005f) break;
        }
        closing = t1-t0; laying = forge::now()-t1;
        head.each([&](size_t i, const Vec3& p) { head.d[i] -= thickness(p); }); soften(head, (int)std::lround((w.f ? 52 : 38)*(1-.6f*w.dry)));
        { const Grid veil = veilOf(head, 300); const Vec3 e = b.at("eye"); head.each([&](size_t i, const Vec3& p) { if (std::fabs(head.d[i]) > .02f) return; const float v = (1-w.dry)*std::max({(w.f ? 1.f : .55f)*smoothstep01((p.y-e.y-.012f)/.034f)*smoothstep01((p.z+.01f)/.06f), .9f*smoothstep01((1.565f-p.y)/.05f)*smoothstep01((p.z+.01f)/.04f), .85f*smoothstep01((1.640f-p.y)/.05f)*smoothstep01((-.020f-p.z)/.03f)}); if (v > .01f) head.d[i] = lerpf(head.d[i], veil.d[i], v); }); }      // brow and throat
        hand.each([&](size_t i, const Vec3& q) { hand.d[i] -= thickness(o.armOut(q)); }); soften(hand, 1);
        whole.clear(); headOnly.clear(); handOnly.clear(); footOnly.clear();
    }
};
