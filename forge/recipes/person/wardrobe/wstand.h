// wstand.h - the anatomical body as the tailor's stand (`-stand <stand.bin>`, written by the recipe anatomy_skin).
//
// Without it wbody.h cuts on the old body of ovals. With it the distance to the skin, the way a point is lowered into
// the bind pose and the bone weights all come from the mesh the player wears, so cloth lies as far off the skin after
// a step as it did on the stand. Everything here is for x >= 0. "Open": the pose that body was made in, arms 34 and
// legs 12 degrees out; the stand has the same arms and its legs at LEGUP. Included by wbody.h inside `wear`.
struct Stand {
    struct Lattice { Vec3 lo; float h = 1; int n[3] = {0,0,0}; std::vector<int16_t> d;
        bool read(FILE* f) { if (fread(&lo.x,4,3,f) != 3 || fread(&h,4,1,f) != 1 || fread(n,4,3,f) != 3 || n[0] < 2 || n[1] < 2 || n[2] < 2 || (size_t)n[0]*n[1]*n[2] > 60000000u) return false; d.resize((size_t)n[0]*n[1]*n[2]); return fread(d.data(),2,d.size(),f) == d.size(); }
        bool holds(const Vec3& p) const { return p.x >= lo.x && p.y >= lo.y && p.z >= lo.z && p.x <= lo.x+(n[0]-1)*h && p.y <= lo.y+(n[1]-1)*h && p.z <= lo.z+(n[2]-1)*h; }
        float at(const Vec3& p) const {
            const float x = clampf((p.x-lo.x)/h,0,n[0]-1.001f), y = clampf((p.y-lo.y)/h,0,n[1]-1.001f), z = clampf((p.z-lo.z)/h,0,n[2]-1.001f); const int i = (int)x, j = (int)y, k = (int)z; const float u = x-i, v = y-j, w = z-k; const int16_t* q = &d[((size_t)k*n[1]+j)*n[0]+i]; const size_t Y = n[0], Z = (size_t)n[0]*n[1];
            auto L = [&](const int16_t* a) { return (a[0]*(1-u)+a[1]*u)*(1-v) + (a[Y]*(1-u)+a[Y+1]*u)*v; };
            const Vec3 out(p.x-(lo.x+x*h), p.y-(lo.y+y*h), p.z-(lo.z+z*h)); return (L(q)*(1-w)+L(q+Z)*w)*1e-5f + length(out); } };
    struct Pt { Vec3 p; int b[4]; float w[4]; };
    bool on = false; Lattice whole, hand; std::vector<Pt> pt; std::unordered_map<uint64_t, std::vector<int>> cell; float armTurn = 0, legTurn = 0, sx = 0, sy = 0, hx = 0, hy = 0; static constexpr float kCell = .02f;
    static uint64_t key(int x, int y, int z) { return ((uint64_t)(uint32_t)(x+4096) << 42) ^ ((uint64_t)(uint32_t)(y+4096) << 21) ^ (uint64_t)(uint32_t)(z+4096); }
    bool read(const char* path) {
        FILE* f = nullptr; if (fopen_s(&f, path, "rb") || !f) return false; uint32_t m = 0, n = 0; float q[6]; bool ok = fread(&m,4,1,f) == 1 && m == 0x44545342u && fread(q,4,6,f) == 6 && whole.read(f) && hand.read(f) && fread(&n,4,1,f) == 1 && n < 400000u; static_assert(sizeof(Pt) == 44, "as the file has it");
        if (ok) { pt.resize(n); ok = fread(pt.data(), sizeof(Pt), n, f) == n; } fclose(f); if (!ok) return false;
        sx = q[0]; sy = q[1]; hx = q[2]; hy = q[3]; armTurn = q[4]; legTurn = q[5]; for (int i = 0; i < (int)pt.size(); ++i) cell[key((int)std::floor(pt[i].p.x/kCell),(int)std::floor(pt[i].p.y/kCell),(int)std::floor(pt[i].p.z/kCell))].push_back(i); armPt.resize(pt.size()); for (size_t i = 0; i < pt.size(); ++i) { float a = 0; for (int k = 0; k < 4; ++k) if (ofArm(pt[i].b[k])) a += pt[i].w[k]; armPt[i] = a > .5f; }
        return on = true;
    }
    // ---- poses ---
    float legShare(const Vec3& p) const { return p.x > .36f && p.y > .60f ? 0.f : smoothstep01((hy+.05f-p.y)/.14f); }      // skin::Open::legShare
    Vec3 toOpen(const Vec3& s, float leg) const { const float a = legTurn-leg; if (std::fabs(a) < 1e-5f || s.y > hy+.06f) return s; Vec3 o = s; for (int i = 0; i < 4; ++i) o = turnOut(s, hx, hy, a*legShare(o)); return o; }
    // ---- fields ---
    // The arm is parted from the trunk by a plane from the armpit to the top of the shoulder; both reach a little over it.
    // Below the armpit it leans the other way, between the hanging arm and the ribs: carried straight on it cut the waist off at 6 cm.
    static float over(const Vec3& p) { return (p.x-.150f)*.945f - std::fabs(p.y-1.335f)*.327f; }
    float body(const Vec3& s, float leg) const { return whole.at(toOpen(s, leg)); }
    float trunk(const Vec3& s, float leg) const { const Vec3 o = toOpen(s, leg); const float d = whole.at(o); return o.y < 1.0f && o.x < .30f ? d : smax(d, over(o)-.012f, .020f); }
    float leg(const Vec3& b) const { const Vec3 o = turnOut(b, hx, hy, legTurn); return smax(smax(whole.at(o), .001f-o.x, .010f), o.y-1.02f, .03f); }
    float arm(const Vec3& b) const { if (hand.holds(b)) return hand.at(b); const Vec3 o = turnOut(b, sx, sy, armTurn); const float d = smax(whole.at(o), -over(o)-.012f, .020f); return b.y < sy-.18f ? smax(d, sx-.10f-b.x, .010f) : d; }      // the hip lies on the arm's side of that plane too
    // ---- the skin next to a point of the open pose ---
    // side: 0 any skin, 1 only the arm's, 2 only what is not the arm.
    void nearest(const Vec3& o, int side, float share, std::vector<std::pair<int, float>>& out) const {
        const int x = (int)std::floor(o.x/kCell), y = (int)std::floor(o.y/kCell), z = (int)std::floor(o.z/kCell); float best = 1e9f; auto may = [&](int k) { return !side || armPt[k] == (side == 1); };
        for (int r = 0; r <= 14; ++r) { for (int a = -r; a <= r; ++a) for (int b = -r; b <= r; ++b) for (int c = -r; c <= r; ++c) { if (std::max(std::abs(a),std::max(std::abs(b),std::abs(c))) != r) continue; auto i = cell.find(key(x+a,y+b,z+c)); if (i != cell.end()) for (int k : i->second) if (may(k)) best = std::min(best, lengthSq(pt[k].p-o)); } if (best < sq(r*kCell)) break; }
        const float d = std::sqrt(best), wide = d + .008f + .30f*d; const int reach = std::min(16, (int)std::ceil(wide/kCell)); const float soft = 1/sq(.45f*(wide-d) + 1e-4f); const size_t first = out.size(); float sum = 0;
        for (int a = -reach; a <= reach; ++a) for (int b = -reach; b <= reach; ++b) for (int c = -reach; c <= reach; ++c) { auto i = cell.find(key(x+a,y+b,z+c)); if (i != cell.end()) for (int k : i->second) if (may(k)) { const float e = length(pt[k].p-o); if (e < wide) { const float w = std::exp(-sq(e-d)*soft); out.push_back({ k, w }); sum += w; } } }
        for (size_t i = first; i < out.size(); ++i) out[i].second *= share/sum;
    }
    // Under the armpit the side of a thick coat is nearer to the arm than to the ribs: there the cutter says which of the two a
    // point belongs to (`split` > 0 the sleeve), not the distance.
    std::function<float(const Vec3&)> split; std::vector<uint8_t> armPt;
    template <class T> void near_(const Vec3& o, const T& take) const {
        const float parted = split ? sst(1.345f, 1.310f, o.y)*sst(1.02f, 1.06f, o.y)*sst(.110f, .135f, o.x) : 0.f; std::vector<std::pair<int, float>> q;
        if (parted < 1) nearest(o, 0, 1 - parted, q);
        if (parted > 0) nearest(o, split(o) > 0 ? 1 : 2, parted, q);
        for (auto& i : q) take(pt[i.first], i.second);
    }
    static bool ofArm(int b) { return (b >= 9 && b <= 12) || (b >= 14 && b <= 17) || b >= 26; }
    static bool ofLeg(int b) { return b >= 18 && b < 26; }
    void shares(const Vec3& o, float& arm, float& leg) const { double a = 0, l = 0, s = 0; near_(o, [&](const Pt& q, float k) { s += k; for (int i = 0; i < 4; ++i) { if (ofArm(q.b[i])) a += k*q.w[i]; else if (ofLeg(q.b[i])) l += k*q.w[i]; } }); arm = s > 0 ? (float)(a/s) : 0; leg = s > 0 ? (float)(l/s) : 0; if (arm < .004f) arm = 0; if (leg < .004f) leg = 0; }
    BW weights(const Vec3& o, bool right) const {
        float w[256] = {}; near_(o, [&](const Pt& q, float k) { for (int i = 0; i < 4; ++i) w[pm::rigBone(q.b[i])] += k*q.w[i]; }); BW r; float s = 0;
        for (int i = 0; i < 4; ++i) { int b = 0; for (int j = 1; j < 256; ++j) if (w[j] > w[b]) b = j; r.b[i] = w[b] > 0 ? b : 0; r.w[i] = w[b]; s += w[b]; w[b] = 0; }
        for (int i = 0; i < 4; ++i) { r.w[i] = s > 0 ? r.w[i]/s : i == 0; if (!right) r.b[i] = other(r.b[i]); } return r;
    }
    static int other(int b) { return b >= 8 && b <= 12 ? b+5 : b >= 13 && b <= 17 ? b-5 : b >= 18 && b <= 21 ? b+4 : b >= 22 && b <= 25 ? b-4 : b; }
    // From the open pose to the bind pose with the blend the game's mesh was lowered by (skin_wrap.inl, wear).
    Vec3 lower(const Vec3& o, float arm, float leg, bool dir, float legUp) const {
        const float t = 1-arm-leg, lt = dir ? legUp : legTurn, ca = std::cos(armTurn), sa = std::sin(armTurn), cl = std::cos(lt), sl = std::sin(lt); const float A = t + arm*ca + leg*cl, B = arm*sa + leg*sl; float X = 0, Y = 0;
        if (!dir) { X = arm*(sx-ca*sx+sa*sy) + leg*(hx-cl*hx+sl*hy); Y = arm*(sy-sa*sx-ca*sy) + leg*(hy-sl*hx-cl*hy); } const float D = A*A+B*B, x = o.x-X, y = o.y-Y; return Vec3((A*x+B*y)/D, (A*y-B*x)/D, o.z);
    }
};
static Stand STAND;
// `-stand <file>` on the command line; the joints of the stand become those of that body.
inline void readStand(int argc, char** argv) {
    for (int i = 1; i + 1 < argc; ++i) if (std::string(argv[i]) == "-stand") { if (!STAND.read(argv[i+1])) { std::printf("cannot read the stand %s\n", argv[i+1]); std::exit(1); } kArmUp = STAND.armTurn; kShX = STAND.sx; kShY = STAND.sy; kHipX = STAND.hx; kHipY = STAND.hy; }
}
