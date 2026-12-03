// From tools/city_cars of the city sessions (wip/city-sessions, 1 December), our own code;
// moved into the forge unchanged except for namespace cc.
// skin.h - cutting the body into panels, glass and trim.
#pragma once
#include "body.h"
namespace cc {

struct Reg {
    std::string n; Field s; int part = P_SHELL; uint8_t mat = M_PAINT; float g = .0018f; Edge e; float inset = 0; bool discard = false;
    float inner = 0; uint8_t innerMat = M_SOFT; uint8_t deep = M_PLASTIC; uint8_t lamp = 0; float minArea = 4e-4f; int maxLod = 2; bool glass = false; float errMul = 1; int innerPart = -1; bool noEdge = false; bool byMatOf = false;
};

struct Skin {
    Builder& b; Design& d; Mesh base; std::vector<Reg> regs;
    Skin(Builder& q) : b(q), d(q.d) {}

    static Field band(const Field& f, float lo, float hi) { return [=](const Vec3& p) { float v = f(p); return std::max(lo-v, v-hi); }; }
    Field sided(const Field& f, int side) { if (side == 0) return f; float s = (float)side; return [=](const Vec3& p) { return std::max(f(p), .02f-p.x*s); }; }

    // --- fields of the standard parts ---
    Field arch(bool front) { Builder* B = &b; float in = (front ? d.tF : d.tR)*.5f-.34f; return [=](const Vec3& p) { return smax(B->archDist(p.y,p.z,front), in-std::fabs(p.x), .01f); }; }
    Field dlo() { Builder* B = &b; return [=](const Vec3& p) {
        const Design& d = B->d; float s = B->gTop(p)+d.iRoof; float k = d.kDLO; s = smax(s, B->gFront(p)+d.iA, k); s = smax(s, B->gRear(p)+d.iC, d.kDLOr); s = smax(s, d.beltY(p.z)+d.belt-p.y, k*.7f); if (d.dloExtra) s = smax(s,d.dloExtra(p),.03f); return std::max(s, -.06f-B->gSide(p)); }; }
    Field windscreen() { Builder* B = &b; return [=](const Vec3& p) {
        const Design& d = B->d; float s = smax(B->gSide(p)+d.wsSide, B->gTop(p)+d.wsTopI, .07f); s = smax(s, d.wsBase.y+d.wsLow+.03f-.05f*sq(p.x/.6f)-p.y, .05f); return std::max(s, -.05f-B->gFront(p)); }; }
    Field rearWindow() { Builder* B = &b; return [=](const Vec3& p) {
        const Design& d = B->d; float s = smax(B->gSide(p)+d.rwSide, B->gTop(p)+d.rwTopI, .08f); s = smax(s, d.rwBase.y+d.rwLow-.04f*sq(p.x/.6f)-p.y, .06f); return std::max(s, -.05f-B->gRear(p)); }; }
    float beltAt(const Vec3& p) const { return d.beltY(p.z)+d.belt; }
    Field doorField(bool rear, int side) {
        Builder* B = &b; Field D = dlo(); float sd = (float)side; return [=](const Vec3& p) {
            const Design& d = B->d; float s;
            float lean = d.doorLean*(p.y-.6f);
            float zb = d.zB+lean*.6f;
            if (!rear) { float back = d.rearDoors ? zb : (d.zDoorBack > -8 ? d.zDoorBack : zb); float zfr = d.zD0-.10f*sq(saturate((p.y-.55f)/.5f))*0.f; s = smax(p.z-zfr, back-p.z, .03f); }
            else { float arc = -B->archDist(p.y,p.z,false)+.045f; s = smax(p.z-zb, d.zDr-.05f*(p.y-.6f)-p.z, .03f); s = smax(s, arc, .04f); }
            s = smax(s, d.botY(p.z)+d.sillTop-p.y, .05f);
            float up = D(p)-.042f; float low = p.y-(d.beltY(p.z)+d.belt+.0f); if (d.frameless) up = low-.004f;
            // the frame only where the greenhouse is; below the belt the whole flank
            float over = smin(low, up, .02f); s = smax(s, over, .03f);
            if (!rear) { float apl = B->gFront(p)+.018f; if (p.y > d.beltY(p.z)-.02f) s = smax(s, apl, .03f); }
            return std::max(s, .25f-p.x*sd); }; }
    Field hood() { Builder* B = &b; return [=](const Vec3& p) {
        const Design& d = B->d; float ax = std::fabs(p.x); float s = smax(ax-d.hoodHalf(p.z), p.z-(d.hoodFront-d.hoodBow*ax*ax), .06f); s = smax(s, (d.hoodBack-.10f*ax*ax)-p.z, .06f); return std::max(s, d.hoodMinY-p.y); }; }
    Field boot() { Builder* B = &b; return [=](const Vec3& p) {
        const Design& d = B->d; float ax = std::fabs(p.x); float s = smax(ax-d.bootHalf(p.y), d.bootLow-p.y, .05f); float s2 = p.z-(d.bootFront+.06f*ax*ax); s = smax(s,s2,.04f); if (d.bootKind == 1) s = smax(s, p.y-d.gateTop, .03f); return s; }; }

    Reg& add(const std::string& n, const Field& s, int part, uint8_t mat) { Reg r; r.n = n; r.s = s; r.part = part; r.mat = mat; regs.push_back(r); return regs.back(); }

    void buildBase(float h) {
        Vec3 lo(-d.W*.5f-.16f, d.clr-.12f, d.zT()-.12f), hi(d.W*.5f+.16f, d.H+.14f, d.zF()+.12f);
        surfaceNets(b.F, lo, hi, h, base); refine(b.F, base, .26f, .005f, 2);
        for (MV& q : base.v) q.mat = M_PAINT;
    }

    void standard() {
        for (int f = 0; f < 2; ++f) { Reg& r = add(f ? "archF" : "archR", arch(f != 0), P_SHELL, M_PAINT); r.discard = true; r.g = 0; r.e.r = .007f; }
        // glass first: everything else is cut round it
        if (d.glassHouse) {
            { Reg& r = add("ws", windscreen(), P_PANE, M_GLASS); r.glass = true; r.g = .001f; r.e.r = .001f; r.noEdge = true; r.inset = .003f; r.errMul = 1.5f; }
            Field rw = rearWindow();
            { Reg& r = add("rw", rw, P_PANE+1, M_GLASS); r.glass = true; r.g = .001f; r.e.r = .001f; r.noEdge = true; r.inset = .003f; r.errMul = 1.5f; }
            Field D = dlo();
            for (int sd = -1; sd <= 1; sd += 2) {
                Builder* B = &b; float sf = (float)sd;
                Field fr = [=](const Vec3& p) { const Design& d = B->d; float z = d.zB+d.doorLean*.6f*(p.y-.6f); return std::max(smax(D(p), z+d.bPillar-p.z, .02f), .2f-p.x*sf); };
                Reg& r = add("sf", fr, sd < 0 ? P_PANE+2 : P_PANE+3, M_GLASS); r.glass = true; r.g = .001f; r.e.r = .001f; r.noEdge = true; r.inset = .004f; r.errMul = 1.5f;
                if (d.sideRear) {
                    Field re = [=](const Vec3& p) { const Design& d = B->d; float z = d.zB+d.doorLean*.6f*(p.y-.6f); float s = smax(D(p), p.z-(z-d.bPillar), .02f); if (d.zQ > -8) s = std::max(s, .012f-std::fabs(p.z-d.zQ-.10f*(p.y-.9f))); return std::max(s, .2f-p.x*sf); };
                    Reg& q = add("sr", re, sd < 0 ? P_PANE+4 : P_PANE+5, M_GLASS); q.glass = true; q.g = .001f; q.e.r = .001f; q.noEdge = true; q.inset = .004f; q.errMul = 1.5f;
                }
            }
        }
        for (int fr = 1; fr >= 0; --fr) {
            auto& k = fr ? d.head : d.tail; if (k.empty()) continue; Shape s = b.lampShape(k, fr != 0); Builder* B = &b; bool front = fr != 0; float zlim = front ? d.zF()-.75f : d.zT()+.75f;
            for (int sd = -1; sd <= 1; sd += 2) { float sf = (float)sd; Field f = [=](const Vec3& p) { if (front ? p.z < zlim : p.z > zlim) return .5f; return std::max(s(front ? B->uFront(p) : B->uRear(p), p.y), .03f-p.x*sf); };
                Reg& r = add(front ? "head" : "tail", f, P_LENS+(front ? 0 : 2)+(sd > 0 ? 1 : 0), front ? M_LENS : M_LENSRED); r.glass = true; r.g = .0012f; r.e.r = .0012f; r.e.depth = .004f; r.inset = .0012f; r.lamp = (uint8_t)(sd < 0 ? L_LEFT : L_RIGHT); r.errMul = .8f; }
        }
        int kk = 0; for (auto& k : d.dark) { Shape s = b.lampShape(k, true); Builder* B = &b; float zl = d.zF()-.7f; Field f = [=](const Vec3& p) { return p.z < zl ? .5f : s(B->uFront(p),p.y); }; Reg& r = add("dark"+std::to_string(kk++), f, P_PANEL+PA_FBUMP, M_GLOSS); r.g = .0008f; r.e.r = .001f; r.e.depth = .004f; }
        for (auto& k : d.darkR) { Shape s = b.lampShape(k, false); Builder* B = &b; float zl = d.zT()+.7f; Field f = [=](const Vec3& p) { return p.z > zl ? .5f : s(B->uRear(p),p.y); }; Reg& r = add("darkr"+std::to_string(kk++), f, P_PANEL+PA_RBUMP, M_GLOSS); r.g = .0008f; r.e.r = .001f; r.e.depth = .004f; }
    }
    void panels() {
        // seals round the side glass, black pillars between the panes
        if (d.glassHouse) {
            Field D = dlo(); Builder* B = &b;
            for (int sd = -1; sd <= 1; sd += 2) {
                float sf = (float)sd; Field fd = doorField(false,sd), rd = doorField(true,sd);
                Field seal = [=](const Vec3& p) { return std::max(D(p)-.013f, .2f-p.x*sf); };
                Reg& a = add("sealF", [=](const Vec3& p) { return std::max(seal(p),fd(p)+.003f); }, P_PANEL+(sd < 0 ? PA_DOORL : PA_DOORR), M_GLOSS); a.g = .0004f; a.e.r = .0012f; a.e.depth = .010f; a.minArea = 1e-4f;
                if (d.rearDoors) { Reg& c = add("sealR", [=](const Vec3& p) { return std::max(seal(p),rd(p)+.003f); }, P_PANEL+(sd < 0 ? PA_RDOORL : PA_RDOORR), M_GLOSS); c.g = .0004f; c.e.r = .0012f; c.e.depth = .010f; c.minArea = 1e-4f; }
                Reg& e = add("sealS", seal, P_SHELL, M_GLOSS); e.g = .0004f; e.e.r = .0012f; e.e.depth = .010f; e.minArea = 1e-4f;
            }
            Field w = windscreen(), rw = rearWindow();
            { Reg& r = add("sealW", [=](const Vec3& p) { return w(p)-.010f; }, P_SHELL, M_RUBBER); r.g = .0003f; r.e.r = .001f; r.e.depth = .008f; r.maxLod = 1; }
            { Reg& r = add("sealB", [=](const Vec3& p) { return rw(p)-.010f; }, d.bootKind == 1 ? P_PANEL+PA_TRUNK : P_SHELL, M_RUBBER); r.g = .0003f; r.e.r = .001f; r.e.depth = .008f; r.maxLod = 1; }
            if (d.roofTrim) { Field f = [=](const Vec3& p) { const Design& d = B->d; float s = std::fabs(B->gTop(p)+d.iRoof-.078f+.0f)-.005f; s = std::max(s, B->gFront(p)+.05f); s = std::max(s, B->gRear(p)+.04f); s = std::max(s,-.05f-B->gTop(p)); return std::max(s, std::max(.3f-std::fabs(p.x), -.14f-B->gSide(p))); };
                Reg& r = add("ditch", f, P_SHELL, M_RUBBER); r.g = .0006f; r.e.r = .001f; r.e.depth = .006f; r.maxLod = 1; r.minArea = 1e-5f; }
        }
        Builder* B = &b; Field fb = d.fBump, rb = d.rBump;
        // what the cutters opened up
        int ci = 0; for (const Cutter& c : d.cuts) { Cutter k = c; if (k.view > 1 && k.view != 2) continue; Field f = [=](const Vec3& p) { float a = k.view == 2 ? p.z : (k.sym ? std::fabs(p.x) : p.x); float dz = k.view == 0 ? k.at-p.z : k.view == 1 ? p.z-k.at : k.at-std::fabs(p.x); if (dz > .012f) return .5f; return k.s(a,p.y)+.0005f; };
            int part = k.view == 0 ? P_PANEL+PA_FBUMP : k.view == 1 ? P_PANEL+PA_RBUMP : P_SHELL; Reg& r = add("cut"+std::to_string(ci++), f, part, M_PLASTIC); r.g = .0003f; r.e.r = .0006f; r.e.depth = .003f; }
        if (fb) { Reg& r = add("fbump", fb, P_PANEL+PA_FBUMP, M_PAINT); r.g = .0016f; r.e.depth = .016f; r.inner = .03f; r.innerMat = M_BLACKHOLE; r.byMatOf = true; }
        if (rb) { Reg& r = add("rbump", rb, P_PANEL+PA_RBUMP, M_PAINT); r.g = .0016f; r.e.depth = .016f; r.inner = .03f; r.innerMat = M_BLACKHOLE; r.byMatOf = true; }
        { Reg& r = add("hood", hood(), P_PANEL+PA_HOOD, M_PAINT); r.g = .0020f; r.e.r = .003f; r.e.depth = .020f; r.inner = .024f; r.innerMat = M_PLASTIC; r.byMatOf = true; }
        if (d.bootKind != 2) { Reg& r = add("boot", boot(), P_PANEL+PA_TRUNK, M_PAINT); r.g = .0020f; r.e.r = .003f; r.e.depth = .020f; r.inner = .030f; r.innerMat = M_SOFT; r.byMatOf = true; }
        for (int sd = -1; sd <= 1; sd += 2) {
            { Reg& r = add("doorF", doorField(false,sd), P_PANEL+(sd < 0 ? PA_DOORL : PA_DOORR), M_PAINT); r.g = .0021f; r.e.r = .003f; r.e.depth = .028f; r.inner = .055f; r.innerMat = M_SOFT; r.byMatOf = true; }
            if (d.rearDoors) { Reg& r = add("doorR", doorField(true,sd), P_PANEL+(sd < 0 ? PA_RDOORL : PA_RDOORR), M_PAINT); r.g = .0021f; r.e.r = .003f; r.e.depth = .028f; r.inner = .055f; r.innerMat = M_SOFT; r.byMatOf = true; }
        }
        if (d.fuel.x != 0) { Vec3 c = d.fuel; Field f = [=](const Vec3& p) { return std::max(Shape::rect(c.z-.085f,c.y-.075f,c.z+.085f,c.y+.075f,.035f)(p.z,p.y), .3f-p.x*c.x); }; Shape fs = Shape::rect(c.z-.082f,c.y-.072f,c.z+.082f,c.y+.072f,.032f); Field f2 = [=](const Vec3& p) { if (p.x*c.x < .3f) return .5f; return fs(p.z,p.y); }; Reg& r = add("fuel", f2, P_SHELL, M_PAINT); r.g = .0012f; r.e.r = .0015f; r.e.depth = .008f; r.maxLod = 1; }
        if (d.cladding) { for (int f = 0; f < 2; ++f) { bool front = f != 0; Field q = [=](const Vec3& p) { float a = B->archDist(p.y,p.z,front)-.062f; return std::max(a, .4f-std::fabs(p.x)); }; Reg& r = add("clad", q, P_SHELL, M_PLASTIC); r.g = .0008f; r.e.r = .004f; r.e.depth = .006f; }
            Field q = [=](const Vec3& p) { return std::max(std::max(p.y-(B->d.botY(p.z)+B->d.claddingH), std::fabs(p.z)-B->d.wb*.5f), .4f-std::fabs(p.x)); }; Reg& r = add("cladS", q, P_SHELL, M_PLASTIC); r.g = .0008f; r.e.r = .004f; r.e.depth = .006f; }
    }

    void run(int lod) {
        LOD = lod; Mesh rest = base; struct Job { Reg r; Mesh m; }; std::vector<Job> jobs;
        for (Reg& r : regs) {
            if (lod > r.maxLod) continue; Field s = r.s; float off = lod == 2 ? -.0015f : r.g+r.e.r; if (r.noEdge) off = lod == 2 ? 0 : .0008f; if (r.discard) off = 0;
            Job j; j.r = r; j.m = clip(b.F, rest, [=](const Vec3& p) { return s(p)+off; });
            rest = clip(b.F, rest, [=](const Vec3& p) { return off-s(p); });
            dropIslands(j.m, r.minArea); if (r.discard || j.m.empty()) continue;
            jobs.push_back(std::move(j));
        }
        dropIslands(rest, 2e-3f);
        { Job j; j.r.n = "shell"; j.r.part = P_SHELL; j.r.mat = M_PAINT; j.r.g = .0018f; j.r.e.r = .003f; j.r.e.depth = .026f; j.r.e.under = .030f; { Builder* B = &b; j.r.e.ledge = [B](const Vec3& p) { if (std::fabs(B->archDist(p.y,p.z,true)) < .02f || std::fabs(B->archDist(p.y,p.z,false)) < .02f) return 0.f; if (p.z > B->d.zF()-.6f || p.z < B->d.zT()+.5f) return .25f; return 1.f; }; } j.r.byMatOf = true; j.m = rest; jobs.push_back(std::move(j)); }
        std::vector<Parts> res(jobs.size());
        par((int)jobs.size(), [&](int k) {
            Job& j = jobs[k]; Reg& r = j.r; Mesh& m = j.m; DecOpt o; o.err = (lod == 0 ? 4e-4f : lod == 1 ? 1.6e-3f : 8e-3f)*r.errMul; o.maxEdge = lod == 0 ? .11f : lod == 1 ? .26f : .9f; o.spread = lod == 0 ? .40f : lod == 1 ? .62f : 1.1f; o.border = lod == 0 ? 400.f : lod == 1 ? 60.f : 12.f;
            Mesh dense = m; decimate(&b.F, m, o);
            for (MV& q : m.v) { q.mat = r.mat; q.lamp = r.lamp; }
            if (r.byMatOf) {
                for (size_t t = 0; t+2 < m.i.size(); t += 3) { }
                for (MV& q : m.v) { int k2 = d.matOf ? d.matOf(q.p) : -1; if (k2 >= 0) q.mat = (uint8_t)k2; else if (d.paint2 && d.paint2(q.p) < 0) q.mat = M_PAINT2; if (q.n.y < -.80f && q.p.y < d.botY(q.p.z)+.05f) q.mat = M_UNDER; }
                // one material per triangle: split the vertices on the border
                std::vector<uint32_t> ni = m.i; for (size_t t = 0; t+2 < ni.size(); t += 3) { uint8_t a = m.v[ni[t]].mat, b2 = m.v[ni[t+1]].mat, c = m.v[ni[t+2]].mat; if (a == b2 && b2 == c) continue; uint8_t w = (a == b2 || a == c) ? a : b2; for (int e = 0; e < 3; ++e) if (m.v[ni[t+e]].mat != w) { MV q = m.v[ni[t+e]]; q.mat = w; ni[t+e] = (uint32_t)m.v.size(); m.v.push_back(q); } }
                m.i = ni;
            }
            if (r.glass) { Field s = r.s; for (MV& q : m.v) { q.u = -s(q.p); q.v = 0; q.t = normalizeSafe(cross(Vec3(0,1,0),q.n),Vec3(1,0,0)); } }
            if (r.inset > 0) for (MV& q : m.v) q.p = q.p-q.n*r.inset;
            Edge e = r.e; if (lod == 1) { e.steps = 1; } bool soft = !r.noEdge && lod < 2;
            if (soft) { std::vector<uint8_t> mats; Mesh fm = m; flange(m, e, r.deep); }
            if (r.inner > 0 && lod < 2 && !r.glass) {
                Mesh in = dense; DecOpt q; q.err = 4e-3f; q.maxEdge = .3f; q.spread = .8f; q.border = 40; decimate(&b.F, in, q); for (MV& w : in.v) { w.p = w.p-w.n*r.inner; w.mat = r.innerMat; } in.flip(); for (MV& w : in.v) w.ao = .6f; res[k].add(r.part, in);
            }
            res[k].add(r.part, m);
        });
        for (Parts& p : res) for (int q = 0; q < P_COUNT; ++q) if (!p.m[q].empty()) b.out.m[q].add(p.m[q]);
        if (lod < 2 && d.glassHouse) {     // the headlining: the skin again, from inside
            Builder* B = &b; Mesh l = clip(b.F, rest, [=](const Vec3& p) { return std::max(B->d.beltY(p.z)+.03f-p.y, std::max(p.z-B->d.wsBase.x+.1f, B->d.rwBase.x-.05f-p.z)); }); DecOpt q; q.err = 4e-3f; q.maxEdge = .3f; q.spread = .8f; q.border = 40; decimate(&b.F, l, q);
            for (MV& w : l.v) { w.p = w.p-w.n*.032f; w.mat = M_LINING; w.ao = .7f; } l.flip(); b.out.add(P_CABIN, l);
        }
    }
};
} // namespace cc
