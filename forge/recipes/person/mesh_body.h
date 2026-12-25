// The man's and the woman's own body as real topology: the CC0 body of
// MakeHuman, stood on this rig, brought to measured girths and joined to the
// fitted head by tools/people_look/fit_body.js, which writes
// forge/lib/people/makehuman/<who>.body. Here the cage is subdivided like the
// head's, runs into the hand's own field at the wrist, takes its bones and wears
// the kit of resident_body.h. "fieldbody=1" is the older body made of ovals.
namespace meshBody {
struct Cage { std::vector<portrait::CageVert> v; std::vector<portrait::CageFace> f; std::vector<int> headDrops; };   // lip: share of the arm, ear: of the leg, rim: which leg
inline Cage read(const std::string& who) {
    const auto path = std::filesystem::path(__FILE__).parent_path().parent_path().parent_path()/"lib"/"people"/"makehuman"/(who+".body");
    std::ifstream in(path); std::string line; std::getline(in,line); size_t nv = 0, nf = 0, nd = 0; Cage c; in >> nv >> nf;
    if (!in || nv<100 || nv>100000 || nf<100 || nf>100000) throw std::runtime_error("Invalid body cage "+path.string());
    c.v.resize(nv); c.f.resize(nf);
    for (auto& q : c.v) in >> q.p.x >> q.p.y >> q.p.z >> q.lip >> q.ear >> q.rim;
    for (auto& q : c.f) { q.kind = 0; q.uv = {}; for (int& i : q.v) { in >> i; if (i<0 || i>=(int)nv) throw std::runtime_error("Body cage "+who+": index out of range"); } }
    in >> nd; if (nd>20000) throw std::runtime_error("Body cage "+who+": bad list"); c.headDrops.resize(nd); for (int& i : c.headDrops) in >> i;
    if (!in) throw std::runtime_error("Body cage "+who+" is truncated");
    return c;
}
static std::string whose() { return std::string(portrait::lead ? "" : "ped_")+(FEMALE ? "woman" : "man"); }
static Cage cage;
// Before the head is built: which of its faces the body draws instead.
static void prepare() { cage = read(whose()); portrait::cageDrops = cage.headDrops; portrait::bareNeck = true; }

static constexpr float kHandTop = .990f;                       // the hand's own mesh ends at .992, open
static float handField(const Vec3& p) { return hands::field((p-RIG.skel.bindWorldPos[RIG.hand[1]])*1000.f)*.001f; }

struct Point { Vec3 p, n; float arm, leg, right; };
static std::vector<Vec3> ring;                                  // the open edge at the neck
static std::vector<Point> pts; static TriMesh part[3];          // trunk and legs, arm at -x, arm at +x
static void shape() {
    auto d = portrait::divide(cage.v,cage.f); auto faces = portrait::split(cage.f,d); auto& v = d.v;
    { auto again = portrait::divide(v,faces); for (size_t i=0; i<v.size(); ++i) v[i].p = again.v[i].p; }      // as the head's nearest level: corners settle twice
    // the forearm runs into the hand and ends under its edge
    for (auto& q : v) {
        if (q.lip<.5f || q.p.y>1.045f) continue;
        const float s = q.p.x<0 ? -1.f : 1.f, w = sst(1.045f,1.000f,q.p.y); Vec3 p(q.p.x*s,q.p.y,q.p.z);
        for (int it=0; it<6; ++it) {
            const float e = .0004f; Vec3 g(handField(p+Vec3(e,0,0))-handField(p-Vec3(e,0,0)),0,handField(p+Vec3(0,0,e))-handField(p-Vec3(0,0,e)));
            const float l = length(g)/(2*e); if (l<.05f) break; g = normalize(g);
            const float f = handField(p)+.0002f*sst(1.000f,.992f,p.y)+.0016f*sst(.992f,.984f,p.y); p = p-g*clampf(f/std::max(l,.5f),-.008f,.008f);
        }
        p = lerp(Vec3(q.p.x*s,q.p.y,q.p.z),p,w); q.p = Vec3(p.x*s,p.y,p.z);
    }
    std::vector<std::array<int,3>> tris;
    for (auto& q : faces) { const Vec3 a = v[q.v[0]].p, b = v[q.v[1]].p, c = v[q.v[2]].p, e = v[q.v[3]].p;
        float low = 9, arm = 0; for (int i : q.v) { low = std::min(low,v[i].p.y); arm += .25f*v[i].lip; } float high = std::max(std::max(a.y,b.y),std::max(c.y,e.y));
        if (arm>.5f && high<kHandTop-.004f) continue;
        if (lengthSq(a-c)<=lengthSq(b-e)) { tris.push_back({q.v[0],q.v[1],q.v[2]}); tris.push_back({q.v[0],q.v[2],q.v[3]}); } else { tris.push_back({q.v[0],q.v[1],q.v[3]}); tris.push_back({q.v[1],q.v[2],q.v[3]}); } }
    std::vector<Vec3> n(v.size(),Vec3(0,0,0));
    for (auto& t : tris) { const Vec3 g = cross(v[t[1]].p-v[t[0]].p,v[t[2]].p-v[t[0]].p); for (int i : t) n[i] = n[i]+g; }
    pts.clear(); for (size_t i=0; i<v.size(); ++i) pts.push_back({v[i].p,normalizeSafe(n[i],Vec3(0,1,0)),saturate(v[i].lip),saturate(v[i].ear),saturate(v[i].rim)});
    { std::map<std::pair<int,int>,int> e; for (auto& t : tris) for (int c=0; c<3; ++c) ++e[std::minmax(t[c],t[(c+1)%3])]; ring.clear(); for (auto& q : e) if (q.second==1 && v[q.first.first].p.y>1.5f) ring.push_back(v[q.first.first].p), ring.push_back(v[q.first.second].p); }
    std::vector<int> id[3]; for (auto& q : id) q.assign(v.size(),-1); for (auto& m : part) m = TriMesh();
    for (auto& t : tris) {
        float a = 0, x = 0; for (int i : t) { a += pts[i].arm/3; x += pts[i].p.x; } const int k = a>.5f ? (x>0 ? 2 : 1) : 0;
        for (int i : t) { if (id[k][i]<0) { id[k][i] = (int)part[k].v.size(); FV q; q.p = pts[i].p; q.n = pts[i].n; part[k].v.push_back(q); } part[k].i.push_back((uint32_t)id[k][i]); }
    }
}
// Shares of a limb at a point of the skin: from the nearest vertices of that part.
struct Finder {
    std::map<std::array<int,3>,std::vector<int>> cell; static std::array<int,3> key(const Vec3& p) { return {(int)std::floor(p.x/.02f),(int)std::floor(p.y/.02f),(int)std::floor(p.z/.02f)}; }
    void build(int k) { cell.clear(); for (size_t i=0; i<pts.size(); ++i) { const Point& q = pts[i]; if (k ? (q.arm>.2f && (q.p.x>0)==(k==2)) : q.arm<.8f) cell[key(q.p)].push_back((int)i); } }
    std::array<float,3> at(const Vec3& p) const {
        const auto c = key(p); float w = 0, a = 0, l = 0, r1 = 0;
        for (int r=1; r<4 && w<=0; ++r) for (int x=-r; x<=r; ++x) for (int y=-r; y<=r; ++y) for (int z=-r; z<=r; ++z) { auto it = cell.find({c[0]+x,c[1]+y,c[2]+z}); if (it==cell.end()) continue;
            for (int i : it->second) { const float d = lengthSq(pts[i].p-p), k = 1/sq(d+1e-7f); w += k; a += k*pts[i].arm; l += k*pts[i].leg; r1 += k*pts[i].right; } }
        return w>0 ? std::array<float,3>{a/w,l/w,r1/w} : std::array<float,3>{0,0,p.x>0 ? 1.f : 0.f};
    }
};
// Skin of the head down to the collar bones, where it turns into the body's.
static void paint(const S& s, M& m) {
    if (!residentBody::paint(s,m)) return;
    const float up = sst(1.445f,1.525f,s.P.y+.25f*std::max(0.f,-s.P.z))*sst(.150f,.085f,std::fabs(s.P.x))*(1-saturate(s.d)); if (up<=0) return;
    S t = s; t.edge = 0; const Vec3 l = portrait::mm(s.P); t.u = .5f+std::atan2(l.x/73,(l.z+5)/92)/(2*kPi);
    M o = m; portrait::paint(t,o,FEMALE,portrait::lead ? &portrait::clean : nullptr);
    m.c = lerp(m.c,o.c,up); m.r = lerpf(m.r,o.r,up); m.h = lerpf(m.h,o.h,up);
}
static void build() {
    With k; if (!LOD) shape();
    const size_t head = 0, first = PCS.size();
    Wfn torso = wTorso(), leg[] = {wLeg(0),wLeg(1)}, foot[] = {wBoot(0),wBoot(1)}, arm[] = {wArm(0),wArm(1)}, neck = portrait::neckWeights(FEMALE,RIG);
    static Finder find[3]; if (!LOD) for (int i=0; i<3; ++i) find[i].build(i);
    G.atlas = 0; G.shade = kShadeSkin; G.paint = paint; residentBody::SOCKS = false;
    for (int j=0; j<3; ++j) {
        G.group = j==0 ? gT : j==1 ? gAL : gAR;
        const Finder* f = &find[j];
        G.w = [=](const Vec3& p) {
            const auto q = f->at(p); const int i = p.x>0; const float y = p.y;
            BW w = y>1.46f ? neck(p) : torso(p);
            const float up = sst(.125f,.21f,y); const BW low = q[2]<=0 ? mixBW(foot[0](p),leg[0](p),up) : q[2]>=1 ? mixBW(foot[1](p),leg[1](p),up) : mixBW(leg[0](p),leg[1](p),q[2]);
            w = mixBW(w,low,q[1]);
            return mixBW(w,arm[i](p),q[0]);
        };
        ChartOptions o; o.lodErr[1] = .0008f; o.lodErr[2] = .0030f; const size_t at = PCS.size(); addTriMesh(part[j],o);
        for (size_t i=at; i<PCS.size(); ++i) for (Vtx& v : PCS[i].v) v.d = j ? 1.f : f->at(v.p)[0];
    }
    // The head and the body end on the same ring of vertices: one place and one normal for both, at every level.
    std::vector<Vec3> collar; for (size_t i=head; i<first; ++i) if (PCS[i].group==gH) for (const Vtx& v : PCS[i].v) if (v.p.y>1.48f && v.p.y<1.66f) collar.push_back(v.p);
    std::vector<std::pair<Vec3,Vec3>> step; const auto onRing = [](const Vec3& p) { for (const Vec3& r : ring) if (lengthSq(r-p)<1e-9f) return true; return false; };
    float worst = 0; for (size_t i=first; i<PCS.size(); ++i) for (Vtx& v : PCS[i].v) { if (v.p.y<1.5f) continue; if (!onRing(v.p)) continue;
        float best = 1e9f; Vec3 to = v.p; for (const Vec3& q : collar) { const float d = lengthSq(q-v.p); if (d<best) { best = d; to = q; } } if (best<sq(.012f)) { worst = std::max(worst,best); step.push_back({v.p,to-v.p}); } }
    // The step the ring takes far away dies out over the skin beside it, or small faces there turn over.
    if (!step.empty()) for (size_t i=first; i<PCS.size(); ++i) for (Vtx& v : PCS[i].v) { if (v.p.y<1.46f) continue; float w = 0, near = 1e9f; Vec3 d(0,0,0);
        for (auto& q : step) { const float l = lengthSq(q.first-v.p), k = 1/sq(l+1e-10f); near = std::min(near,l); w += k; d = d+q.second*k; }
        v.p = v.p+d*(sst(.060f,.0f,std::sqrt(near))/w); }
    for (size_t i=first; i<PCS.size(); ++i) for (Vtx& v : PCS[i].v) if (v.p.y>1.5f) for (const Vec3& q : collar) if (lengthSq(q-v.p)<sq(.00005f)) { v.p = q; break; }
    std::map<std::array<int,3>,Vec3> sum; auto key = [](const Vec3& p) { return std::array<int,3>{(int)std::lround(p.x*20000),(int)std::lround(p.y*20000),(int)std::lround(p.z*20000)}; };
    for (size_t i=first; i<PCS.size(); ++i) for (Vtx& v : PCS[i].v) if (v.p.y>1.50f) sum[key(v.p)] = v.n;
    int joined = 0; std::map<std::array<int,3>,Vec3> both;
    for (size_t i=head; i<first; ++i) if (PCS[i].group==gH) for (Vtx& v : PCS[i].v) if (v.p.y<1.64f) { auto it = sum.find(key(v.p)); if (it==sum.end()) continue; if (!both.count(it->first)) { both[it->first] = normalizeSafe(it->second+v.n,v.n); ++joined; } v.n = both[it->first]; }
    for (size_t i=first; i<PCS.size(); ++i) for (Vtx& v : PCS[i].v) { auto it = both.find(key(v.p)); if (it!=both.end()) v.n = it->second; }
    // What still lies wrong side up beside the ring far away would be a hole: turn it to face out.
    if (LOD) for (size_t i=first; i<PCS.size(); ++i) { auto& c = PCS[i]; for (size_t t=0; t+2<c.ix.size(); t+=3) { const Vtx &a = c.v[c.ix[t]], &b = c.v[c.ix[t+1]], &e = c.v[c.ix[t+2]];
        if (std::min(a.p.y,std::min(b.p.y,e.p.y))>1.49f && dot(cross(b.p-a.p,e.p-a.p),a.n+b.n+e.n)<0) std::swap(c.ix[t+1],c.ix[t+2]); } }
    size_t tris = 0; for (size_t i=first; i<PCS.size(); ++i) tris += PCS[i].ix.size()/3;
    printf("[body] %s level %d: %zu triangles, %d vertices shared with the head, moved to it by up to %.2f mm\n",whose().c_str(),LOD,tris,joined,std::sqrt(worst)*1000);
}
}
