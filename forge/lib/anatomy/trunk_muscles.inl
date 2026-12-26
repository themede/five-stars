// trunk_muscles.inl - the muscles of the trunk, from the inside out. Included by trunk.h inside namespace anat::trunk.
// Each is a plate given by lines across its fibres (origin first), laid on what is under it.

// How one group of muscles looks in this person now. k: thickness against an ordinary fit
// person; past 1 on the scale (big > 0) the belly also fills out towards its edges
// (pw) and its bundles part (cut). Pulling (z) draws the belly together along the fibres (at)
// and thickens it by the same share, so the volume stays; what it leaves behind is flat tendon.
struct Flesh {
    float k, big, z;
    Flesh(const Who& w, MuscleGroup g, float top, float sex) {
        const float m = clampf(w.shape.muscle[g], 0, kMaxMuscle); big = std::max(0.f, m-1); z = saturate(w.tense[g]);
        k = (m < .5f ? lerpf(.60f,1.f,m*2) : 1 + (top-1)*(m-.5f)/1.5f)*sex*(1 - .12f*sst(45,80,w.age))/(1 - kPull*z);      // an eighth less at 80; the arm loses 9%
    }
    static constexpr float kPull = .15f;
    float at(float u) const { return saturate(.5f + (u-.5f)/(1 - kPull*z)); }
    // along the fibres: growth fades towards the tendons, which do not swell; a pulling belly has drawn away from its ends
    float on(float u) const { const float w = .5f + (u-.5f)/(1 - kPull*z), e = lerpf(std::min(1.f,1/k), 1.f, sst(.03f,.34f,std::min(u,(1-u)*.52f))); return e*lerpf(1.f, sst(-.01f,.08f,std::min(w,1-w)), z); }
    float along(float e) const { return e*(1 - .10f*big); }
    float pw(float e) const { return e*(1 - .38f*big); }
    float cut() const { return 1 + 1.0f*z + .9f*big; }
};
struct Meat {
    Body& b; Cage c; const Hull& h; const bool f; const Flesh chest, back, core, glute; const float g;
    explicit Meat(Body& B) : b(B), c(TrunkForm(B.who)), h(c.hull), f(B.who.female),
        chest(B.who, kChestMuscles, 1.95f, f ? .76f : 1.f), back(B.who, kBackMuscles, 2.0f, f ? .76f : 1.f), core(B.who, kCoreMuscles, 1.7f, f ? .76f : 1.f), glute(B.who, kGluteMuscles, 1.5f, f ? 1.f : .93f), g((f ? .93f : 1.f)*(1 + c.form.wide)) {}
    Vec3 wing(const Vec3& p) const { return c.form.wing(p); }
    // Everything a plate has to lie on: the hull with `off` metres over it (-1: no hull) and the named parts of this side. Only what is built already: the muscles of the arm come later.
    Field over(float off, const char* names) const {
        auto l = std::make_shared<std::vector<Part>>(); std::string s = std::string(" ") + names + " "; for (const Part& p : b.parts) if (p.side != 0 && s.find(" "+p.name+" ") != std::string::npos) l->push_back(p);
        const Hull H = h; return [l,H,off](const Vec3& p) { float d = off <= -1 ? 1.f : H.dist(p) - off; for (const Part& q : *l) { if (length(maxV(maxV(q.lo-p, p-q.hi), Vec3(0,0,0))) > d) continue; d = std::min(d, q.f(p)); } return d; };
    }
    // How far a point can go against `out` until it lies `t` above what is under it. The plain distance would not do: beside a hollow the nearest thing is its rim.
    static float gap(const Field& under, const Vec3& p, const Vec3& out, float t, float most = .06f) { float g = 0; for (int s = 0; s < 14 && g < most; ++s) { const float d = under(p - out*g) - t; if (d < .0004f) break; g += d; } return std::min(g, most); }
    // The flank between ribs and crest is hollow: taut fibres would bridge it, so they are drawn in towards what lies under them.
    void waist(Plate& p, const Field& under) const {
        const float k = f ? .62f : .42f; for (int j = 0; j <= p.nv; ++j) for (int i = 1; i < p.nu; ++i) { Vec3& q = p.P[p.at(i,j)]; const float w = k*std::exp(-sq((q.y-1.118f)/(!f ? .042f : q.y < 1.118f ? .038f : .062f)))*saturate(std::min(i,p.nu-i)/6.f); if (w < .02f) continue; const Vec3 o = Hull::out(q); q = q - o*(gap(under, q, o, p.T[p.at(i,j)])*w); }
    }
    static Vec3 behind(const Vec3& p) { return normalizeSafe(Vec3(p.x*.55f, 0, p.z < -.02f ? -1.f : p.z*8), Vec3(0,0,-1)); }
    // fibres: grooves along the muscle, n of them; a: their depth
    static float grain(float v, int n, float a) { return a*std::cos(2*kPi*n*v); }
    void put(const std::string& n, int bone, Plate p, Layer l = Layer::Muscle) { const int s[2] = { bone, bone }; put(n, s, std::move(p), l); }
    void put(const std::string& n, const int bone[2], Plate p, Layer l = Layer::Muscle) { for (float& t : p.T) if (t > .0008f) t = std::max(t, .0023f); addPlate(b, n, l, bone, p); }      // thinner than this a 2.5 mm grid tears it
};

inline void deepMuscles(Meat& M) {
    Body& b = M.b; const HumanRig& r = b.rig; const Cage& c = M.c; const Hull& h = M.h; const Vec3 hip = b.at("j_hip"), cr = b.at("iliac_crest"), as = b.at("asis"), ps = b.at("psis"); const bool f = M.f;
    {   // between the ribs: a thin sheet from the angle to the cartilages
        Plate p({ {Vec3(),Vec3()}, {Vec3(),Vec3()} }, 44, 60);
        p.move([&](const Vec3&, float u, float v) { const float i = 1 + 10.6f*v, a = lerpf(26.f, 150.f, u); const float lim = i <= 10 ? lerpf(c.t1[(int)i], c.t1[std::min(10,(int)i+1)], i-(int)i) : lerpf(112.f,80.f,saturate((i-10)/1.6f)); return c.on(i, std::min(a, lim+2), -.0040f); });
        p.thick([](float, float) { return .0023f; }); M.put("intercostals", r.spine2, p);
    }
    {   // psoas from the sides of T12-L4, iliacus out of the bowl of the hip bone; both to the small trochanter
        const Vec3 end = snap(b, "femur", Vec3(.110f, .872f, -.021f), .001f), brim(hip.x-.020f, hip.y+.036f, .034f);
        const Spine& s = c.spine; const float k = M.core.k*(f ? 1.3f : .93f); auto side = [&](int i, float out, float fwd) { const Spine::V& q = s.v[i]; return Spine::out(q, Vec3(q.a+out, 0, fwd)); };
        const Ribbon ps_({ {side(11,.002f,-.006f),.0050f,.0050f,Vec3(0,0,1)}, {side(12,.0090f,-.004f),.0120f*k,.0095f*k,Vec3(0,0,1)}, {side(14,.0170f,-.002f),.0185f*k,.0165f*k,Vec3(0,0,1)}, {side(16,.0245f,.010f),.0180f*k,.0165f*k,Vec3(0,0,1)},
                           {Vec3(.0600f,.985f,.0170f),.0165f*k,.0140f*k,Vec3(1,0,0)}, {brim+Vec3(0,-.004f,.010f),.0150f*k,.0110f*k,Vec3(1,0,0)}, {Vec3(hip.x-.004f,hip.y-.020f,.036f),.0130f*k,.0110f*k,Vec3(1,0,0)}, {lerp(Vec3(hip.x+.004f,hip.y-.045f,.016f),end,.35f),.0100f,.0080f,Vec3(1,0,0)}, {end,.0060f,.0050f,Vec3(1,0,0)} }, 6);
        Plate::Rows ir = { { Vec3(.076f,1.035f,-.048f), Vec3(.098f,1.044f,-.034f), Vec3(.118f,1.042f,-.006f), Vec3(.122f,1.026f,.022f), Vec3(.113f,1.006f,.045f) }, { Vec3(.072f,1.010f,-.030f), Vec3(.086f,1.014f,-.018f), Vec3(.100f,1.012f,.002f), Vec3(.105f,1.004f,.022f), Vec3(.104f,.992f,.042f) },
                   { Vec3(.072f,.980f,.014f), Vec3(.077f,.980f,.018f), Vec3(.083f,.979f,.026f), Vec3(.088f,.976f,.034f), Vec3(.093f,.972f,.042f) }, { Vec3(.082f,.945f,.040f), Vec3(.086f,.945f,.041f), Vec3(.090f,.945f,.042f), Vec3(.094f,.945f,.042f), Vec3(.098f,.945f,.041f) } }; for (int i = 0; i < 2; ++i) for (Vec3& q : ir[i]) q = M.wing(q); Plate il(ir, 18, 18);
        il.thick([k](float u, float v) { return .0020f + .0085f*k*std::sin(kPi*saturate(.10f+.80f*u))*rim(v,.35f); });
        Vec3 lo, hi, l2, h2; const Field fi = il.field(lo, hi); ps_.box(l2, h2); b.pair("iliopsoas", Layer::Muscle, r.thigh, [fi,ps_](const Vec3& p) { return smin(fi(p), ps_(p), .008f); }, minV(lo,l2), maxV(hi,h2));
    }
    {   // the square one: crest -> last rib and side processes
        const Spine& s = c.spine; const Vec3 r12a = c.on(12, c.t0[12]+6, -.0036f), r12b = c.on(12, lerpf(c.t0[12],c.t1[12],.72f), -.0036f); auto tp = [&](int i) { return Spine::out(s.v[i], processes(i, s.v[i], f).tp); }; const Hull::Row w = h.sec(1.112f); const float zc = (w.F+w.B)*.5f, qx = std::min(.083f, w.W*std::pow(std::max(.05f, 1-std::pow(saturate((zc+.040f)/((w.F-w.B)*.5f)),2/Hull::kE)), Hull::kE*.5f)-.006f);
        Plate p({ { tp(16)+Vec3(.004f,-.012f,-.006f), M.wing(Vec3(.074f,cr.y-.014f,-.055f)), M.wing(Vec3(.098f,cr.y-.003f,-.045f)) }, { tp(14)+Vec3(-.004f,0,.002f), Vec3(.7f*qx+.004f,1.112f,-.038f), Vec3(qx,1.112f,-.040f) }, { r12a+Vec3(0,-.004f,0), lerp(r12a,r12b,.5f)+Vec3(0,-.004f,0), r12b+Vec3(0,-.003f,0) } }, 22, 14);
        p.thick([&](float u, float v) { return .0022f + (.0072f*M.core.k)*rim(v,.4f)*sst(0.f,.3f,std::min(u,1-u)+.05f); }); M.put("quadratus_lumborum", r.spine1, p);
    }
    // the belly wall: three sheets from the flank to the edge of the straight muscle
    const float edge = f ? .92f : 1.f; auto semi = [&](float y, float off) { const float x = edge*crv(std::vector<float>{.036f,.054f,.066f,.070f,.072f,.070f}, (y-.935f)/(1.26f-.935f)); return h.atFront(x, y, off); };
    auto crestAt = [&](float t, float in) { const std::vector<Vec3> l = { ps+Vec3(.030f,.028f,.012f), Vec3(cr.x-.030f,cr.y-.001f,-.046f), cr, Vec3(cr.x-.004f,cr.y-.018f,.028f), as }; Vec3 p = crv(l, t); return p - Hull::out(p)*in + Vec3(0,.001f,0); };
    {   // the innermost, fibres level: from the loin, the inside of the ribs 7-12 and the crest
        const float rise = .13f*std::max(0.f, 1 - c.form.slope); std::vector<Vec3> back, half, front; for (int i = 0; i <= 8; ++i) { const float v = i/8.f; const float y = lerpf(cr.y+.004f, 1.186f+rise, v); back.push_back(h(lerpf(52.f,58.f,v), y, .001f)); half.push_back(h(96, lerpf(1.030f,1.176f+rise,v), v > .6f ? -.0075f : .002f)); front.push_back(semi(lerpf(.965f,1.205f+rise,v), v > .75f ? -.006f : .002f)); }
        Plate p({ back, half, front }, 40, 26); p.move([&](const Vec3& q, float, float v) { const float y = q.y, rib = c.hull.dist(q); (void)rib; const float off = lerpf(.0020f,-.0090f,sst(.55f,.80f,v)); return q + Hull::out(q)*(off - h.dist(q)); });
        p.thick([&](float u, float v) { return .0018f + .0009f*M.core.k*rim(u,.3f)*rim(v,.2f); }); M.put("transversus", r.spine1, p);
    }
    {   // the inner oblique: a fan from the crest up and forwards
        const std::vector<Vec3> from = { crestAt(.12f,.004f), crestAt(.30f,.004f), crestAt(.50f,.004f), crestAt(.72f,.004f), crestAt(.97f,.004f) }, to = { c.on(12,68,.003f), c.on(11,86,.002f), c.on(10,104,.002f)+Vec3(0,-.006f,0), semi(1.150f,.0025f), semi(.975f,.0030f) };
        Plate p({ from, to }, 30, 34); p.thick([&](float u, float v) { return .0019f + (.0024f*M.core.k*M.core.on(u))*std::pow(std::sin(kPi*saturate(M.core.at(u)*.96f+.02f)),M.core.pw(.6f))*rim(v,.18f) + M.grain(v,9,.0002f*M.core.cut()); }); for (int j = 3*p.nv/4; j <= p.nv; ++j) { Vec3& q = p.P[p.at(p.nu,j)]; q = q - Hull::out(q)*(h.dist(q) - .0020f); }       // the front edge follows the belly, not the chord
        { const Field u = M.over(.0030f,""); p.drape(u, Hull::out, 30); M.waist(p, u); } M.put("internal_oblique", r.spine1, p);
    }
}

inline void backMuscles(Meat& M) {
    Body& b = M.b; const HumanRig& r = b.rig; const Cage& c = M.c; const Hull& h = M.h; const float g = M.g;
    {   // the long back muscles: a thick rope beside the spine, two bundles above the loin; thin on the last ribs and thick below them, or a shelf shows there
        static const float Y[] = { .974f, .990f,1.030f,1.075f,1.125f,1.180f,1.240f,1.300f,1.360f,1.420f,1.475f,1.512f };
        static const float X1[] = { .013f, .025f,.034f,.053f,.066f,.070f,.069f,.066f,.060f,.050f,.036f,.026f }, Z0[] = { -.0745f,-.0750f,-.0710f,-.0680f,-.0690f,-.0760f,-.0800f,-.0900f,-.0925f,-.0850f,-.0700f,-.0520f }, Z1[] = { -.0720f,-.0745f,-.0730f,-.0690f,-.0725f,-.0855f,-.0895f,-.0960f,-.0955f,-.0860f,-.0680f,-.0480f }, TT[] = { .0022f,.0065f,.0115f,.0162f,.0182f,.0160f,.0084f,.0080f,.0068f,.0058f,.0048f,.0035f };
        Plate::Rows rows; std::vector<float> th; for (int i = 0; i < 12; ++i) { rows.push_back({ Vec3(.0075f,Y[i],Z0[i]), Vec3(lerpf(.0075f,X1[i],.5f)*(i > 3 ? g : 1),Y[i],lerpf(Z0[i],Z1[i],.5f)-.001f), Vec3(X1[i]*(i > 3 ? g : 1),Y[i],Z1[i]) }); const float t = TT[i]*lerpf(1.f,M.back.k,.7f*lerpf(.25f,1.f,sst(1.02f,1.13f,Y[i])*(1 - .6f*sst(1.36f,1.44f,Y[i])))); th.push_back(t); for (Vec3& q : rows.back()) { q.x *= 1 + .12f*M.back.big; q.z -= .5f*std::max(0.f, t-TT[i]); } }
        if (M.f) for (int i = 3; i < 7; ++i) for (Vec3& q : rows[i]) q.z += i == 3 ? .0020f : .0045f; Plate p(rows, 60, 26); p.thick([&](float u, float v) { const float split = std::exp(-sq((v-.60f)/.05f))*sst(.32f,.5f,u); return .0016f + crv(th,u)*(1-.30f*split*std::min(1.8f,M.back.cut()))*std::pow(rim(v,.45f),M.back.pw(.8f)) + M.grain(v,5,.0002f*M.back.cut()); });
        // lies on the ribs and beside the back spine of the pelvis, not over it; the processes of the spine stand in it
        const Field u = M.over(-1.f, "rib_1 rib_2 rib_3 rib_4 rib_5 rib_6 rib_7 rib_8 rib_9 rib_10 rib_11 rib_12");
        for (int k = 0; k < 14; ++k) {
            for (int j = 0; j <= p.nv; ++j) for (int i = 1; i < p.nu; ++i) { Vec3& q = p.P[p.at(i,j)]; const float d = u(q), t = std::min(p.T[p.at(i,j)], Plate::kBand-.0005f); if (d < t) q.z -= std::min(t-d,.004f); }
            if (k == 13) break; std::vector<Vec3> Q = p.P; for (int j = 0; j <= p.nv; ++j) for (int i = 1; i < p.nu; ++i) { float z = (p.P[p.at(i-1,j)].z + p.P[p.at(i+1,j)].z)*.5f; if (j && j < p.nv) z = lerpf(z, (p.P[p.at(i,j-1)].z + p.P[p.at(i,j+1)].z)*.5f, .5f); Q[p.at(i,j)].z = lerpf(p.P[p.at(i,j)].z, z, .6f); } p.P.swap(Q);
        }
        M.put("erector_spinae", r.spine2, p);
    }
    const Vec3 st = b.at("scapula_top"), sl = b.at("scapula_low"), ss = b.at("scapula_spine"), ac = b.at("acromion"); const Vec3 in(-.004f,0,0);
    {   // the saw muscle: nine teeth on the ribs, under the blade to its inner edge
        std::vector<Vec3> from, mid, to; for (int i = 0; i <= 16; ++i) { const float v = i/16.f, k = 1.2f + 7.6f*v; from.push_back(c.on(k, crv(std::vector<float>{122.f,133.f,136.f,133.f,128.f,121.f,114.f,108.f,101.f}, v), .0035f)); const Vec3 e = crv(std::vector<Vec3>{st, lerp(st,sl,.45f), sl}, std::pow(v,.8f)); to.push_back(snap(b, "scapula", e + Vec3(-.001f,0,.004f), .001f)); mid.push_back(c.on(lerpf(1.6f,7.4f,v), 84, .006f)); }
        Plate p({ from, mid, to }, 40, 66); p.thick([&](float u, float v) { const float tooth = std::fabs(fr(v*8.f+.5f)-.5f)*2, gap = saturate((.30f-u)/.30f); return .0021f + (.0030f*M.back.k*M.back.on(u))*rim(M.back.at(u),.4f)*(1-gap*.5f) - .0052f*sst(.40f,1.f,tooth)*std::pow(gap,.7f) - .0005f*sst(.5f,1.f,tooth); });
        p.drape(M.over(0.f, ""), Hull::out, 40, .35f, .05f); M.put("serratus_anterior", r.clav, p);
    }
    {   // rhomboids: C7-T5 down and out to the inner edge of the blade
        std::vector<Vec3> from, to; for (int i = 0; i <= 5; ++i) { const float v = i/5.f; Vec3 a = i ? Spine::out(c.spine.v[i-1], processes(i-1,c.spine.v[i-1],M.f).spine) : b.at("c7"); from.push_back(a + Vec3(.0035f,.002f,.001f)); to.push_back(snap(b, "scapula", crv(std::vector<Vec3>{st, ss, sl}, .10f+.86f*v) + Vec3(-.002f,0,0), .001f)); }
        Plate p({ from, to }, 24, 28); p.thick([&](float u, float v) { return .0017f + (.0026f*M.back.k*M.back.on(u))*rim(M.back.at(u),.4f)*rim(v,.15f) + M.grain(v,8,.0003f); }); p.drape(M.over(-.004f, "erector_spinae serratus_anterior"), Meat::behind, 30); M.put("rhomboids", r.clav, p);
    }
}

inline void chestAndBelly(Meat& M) {
    Body& b = M.b; const HumanRig& r = b.rig; const Cage& c = M.c; const Hull& h = M.h; const float g = M.g; const Vec3 sh = b.at("j_shoulder"), sc = b.at("sc_joint"), ac = b.at("acromion"), cr = b.at("iliac_crest"), as = b.at("asis"), pu = b.at("pubis");
    {   // the small chest muscle: ribs 3-5 to the beak of the blade
        std::vector<Vec3> from; for (int i = 0; i <= 8; ++i) { const float v = i/8.f, k = 3+2*v; from.push_back(c.on(k, lerpf(c.t1[3]-7,c.t1[5]-10,v), .0020f)); } const Vec3 e = snap(b, "scapula", b.at("coracoid") + Vec3(-.003f,-.002f,.001f), .001f);
        Plate p({ from, { e+Vec3(-.002f,.002f,.001f), e+Vec3(.002f,-.003f,-.001f) } }, 26, 18); p.thick([&](float u, float v) { const float tooth = std::fabs(fr(v*2.f+.5f)-.5f)*2; return .0019f + (.0045f*M.chest.k*M.chest.on(u))*std::pow(std::sin(kPi*saturate(M.chest.at(u)*.93f+.05f)),.8f)*rim(v,.3f) - .0040f*tooth*saturate((.22f-u)/.22f); }); p.drape(M.over(0,"serratus_anterior"), Hull::out, 25); M.put("pectoralis_minor", r.clav, p);
    }
    {   // the straight belly muscle: pubis to the cartilages 5-7, cut by three tendons; the sheath keeps it flat
        const float body0 = .0052f*(M.f ? 1.05f : 1.05f)*M.core.k, lift = body0 - .0055f*(M.f ? .76f : 1.f); Plate::Rows rows; std::vector<float> ys; const float top = M.f ? 1.312f : 1.305f; for (int i = 0; i <= 10; ++i) { const float u = i/10.f, y = lerpf(.922f, top, u); ys.push_back(y); const float x0 = lerpf(.0035f,.0065f,sst(.95f,1.10f,y)) + .010f*sst(1.24f,1.31f,y) + .25f*c.form.gut*c.form.belly(y), x1 = .25f*c.form.gut*c.form.belly(y) + (M.f ? .92f : 1.f)*crv(std::vector<float>{.024f,.038f,.053f,.063f,.068f,.070f,.071f,.072f,.072f,.071f,.066f}, u);
            std::vector<Vec3> l; for (int j = 0; j <= 4; ++j) { const float x = lerpf(x0,x1,j/4.f), yy = i == 10 ? y - .032f*sq(j/4.f)*0.6f : y; l.push_back(h.atFront(x, yy, lerpf(.0040f, .0060f + .85f*lift, sst(.92f,1.02f,y)))); } rows.push_back(l); }
        for (auto& p : rows[0]) p = Vec3(p.x, pu.y+.006f, pu.z-.002f-.05f*std::max(0.f,p.x-.022f)); Plate p(rows, 64, 22);
        p.thick([&](float u, float v) { const float y = lerpf(.922f,top,u); float cut = 0; for (float t : { 1.080f, 1.142f, 1.206f }) cut = std::max(cut, std::exp(-sq((y - t - .006f*std::sin(6*v))/.0060f))); const float body = body0*sst(0.f,.25f,u+.05f)*sst(1.f,.86f,u)*std::pow(rim(v,.35f),M.core.pw(.8f)); return .0018f + body*(1-std::min(.94f,.68f+.07f*M.core.cut())*cut); });
        M.put("rectus_abdominis", r.spine1, p);
    }
    {   // the outer oblique: teeth on ribs 5-12, down and forwards to the crest and to the edge of the straight muscle
        auto edge = [&](float y) { const float x = (M.f ? .92f : 1.f)*crv(std::vector<float>{.034f,.050f,.060f,.064f,.068f,.069f}, (y-.935f)/(1.26f-.935f)); return h.atFront(x, y, .0072f + .55f*std::max(0.f,(M.core.k-1)*.0055f)); };
        std::vector<Vec3> from, to; const std::vector<float> an = {54,68,82,97,106,113,121,129}; for (int i = 0; i <= 28; ++i) { const float v = i/28.f; from.push_back(c.on(11.7f-6.7f*v, crv(an,v), .0030f)); }
        to = { Vec3(cr.x-.030f,cr.y+.001f,-.046f)+Vec3(.002f,0,-.002f), Vec3(cr.x-.012f,cr.y+.002f,-.028f)+Vec3(.004f,0,-.002f), cr+Vec3(.003f,.001f,0), Vec3(cr.x-.001f,cr.y-.018f,.028f), as+Vec3(.001f,.003f,.002f), edge(.965f)+Vec3(.010f,0,0), edge(1.015f), edge(1.075f), edge(1.135f), edge(1.195f), edge(1.250f) };
        Plate p({ from, to }, 44, 58); p.thick([&](float u, float v) { const float tooth = std::fabs(fr(v*6.7f+.5f+.3f)-.5f)*2, gap = saturate((.15f-u)/.15f), apo = sst(.45f,.62f,v)*sst(.60f,.90f,u); return .0020f + (.0034f*M.core.k*M.core.on(u))*std::pow(rim(M.core.at(u),.35f),M.core.pw(.8f))*rim(v,.12f)*(1-.85f*apo) - .0050f*sst(.45f,1.f,tooth)*gap + M.grain(v,14,.00022f*M.core.cut())*(1-apo); });
        { const Field u = M.over(0,"internal_oblique transversus serratus_anterior hip_bone"); p.drape(u, Hull::out, 40, .30f, .10f); M.waist(p, u); } M.put("external_oblique", r.spine1, p);
    }
    {   // the tendon from the upper front spine to the pubis: lower edge of the belly wall, border to the thigh
        const Ribbon p({ {as+Vec3(-.002f,-.004f,.001f),.0036f,.0024f,Vec3(0,1,0)}, {lerp(as,pu,.5f)+Vec3(.003f,-.010f,.008f),.0036f,.0022f,Vec3(0,1,.3f)}, {pu+Vec3(.001f,.001f,.002f),.0036f,.0024f,Vec3(0,1,0)} }, 8); Vec3 lo, hi; p.box(lo, hi); const int s[2] = { r.pelvis, r.pelvis }; b.pair("inguinal_ligament", Layer::Tendon, s, p, lo, hi);
    }
    {   // the white line between the two straight muscles
        Plate::Rows rows; for (int i = 0; i <= 8; ++i) { const float y = lerpf(.922f,M.f ? 1.286f : 1.268f,i/8.f), w = lerpf(.0035f,.0085f,sst(.95f,1.12f,y)) + .25f*c.form.gut*c.form.belly(y); auto q = [&](float x) { return h.atFront(x, y, .0040f); }; rows.push_back({ q(0.f), q(w) }); }
        Plate p(rows, 40, 4); p.thick([](float, float) { return .0023f; }); Vec3 lo, hi; const Field q = p.field(lo, hi); b.add("linea_alba", Layer::Tendon, r.spine1, [q](const Vec3& s) { return q(Vec3(std::fabs(s.x),s.y,s.z)); }, Vec3(-hi.x,lo.y,lo.z), hi);
    }
    {   // the great chest muscle: collarbone, breastbone and cartilages to the front of the arm bone, in the body its lower fibres end highest, behind the others; here the fold is only hinted at, since a crossing shows as a lump
        const Vec3 cl = lerp(sc, ac, .50f); auto bone = [&](Vec3 p) { return snap(b, "clavicle", p, .001f); };
        auto low_ = [&](float y) { return sternumDown(y, M.f); }; const std::vector<Vec3> from = { bone(cl+Vec3(0,.002f,.022f)), bone(lerp(sc,ac,.25f)+Vec3(0,.001f,.016f)), bone(sc+Vec3(.008f,-.003f,.008f)), h.atFront(.0120f*g,1.430f,.0030f), h.atFront(.0085f*g,1.395f,.0030f), h.atFront(.0085f*g,low_(1.355f),.0030f), h.atFront(.0100f*g,low_(1.328f),.0030f), h.atFront(.0210f*g,low_(1.302f),.0035f), h.atFront(.0440f*g,low_(1.284f),.0035f), h.atFront(.0700f*g,low_(1.282f),.0040f) };
        const Vec3 at(sh.x+.007f, sh.y-.058f, .0150f); auto arm = [&](Vec3 p) { return snap(b, "humerus", p, .001f); }; std::vector<Vec3> to; for (int i = 0; i < 10; ++i) { const float v = i/9.f; to.push_back(arm(at + Vec3(0, lerpf(.012f,-.014f,v), .003f-.007f*v))); }
        std::vector<Vec3> a, d; for (int i = 0; i < 10; ++i) { const float v = i/9.f; a.push_back(lerp(from[i],to[i],.42f) + Vec3(.002f, -.002f*v, .016f)); d.push_back(lerp(from[i],to[i],.74f) + Vec3(-.004f, .002f-.006f*v, .014f-.007f*v)); }
        Plate p({ from, a, d, to }, 40, 54); const Flesh& G = M.chest; const float t = G.k;
        p.thick([&](float u, float v) { const float e = std::pow(std::sin(kPi*std::pow(saturate(G.at(u)*.95f+.02f),lerpf(1.10f,.86f,std::min(1.f,G.big)))),G.along(.65f))*G.on(u), low = lerpf(.72f+.40f*sst(.15f,.80f,v), .96f-.16f*sst(.35f,.95f,v), std::min(1.f,1.4f*G.big)), cleft = std::exp(-sq((v-.255f)/.022f))*sst(1.f,.5f,u); const float fold = 1-(.22f+.20f*std::min(1.f,G.big))*sst(.50f,.90f,v)*sst(.50f,.78f,u); return .0020f + (.0100f*t)*e*low*fold*std::pow(rim(v,.14f),G.pw(.7f)) - .0016f*G.cut()*cleft*e + M.grain(v,11,.0004f*G.cut())*e; });
        const Field hard = M.over(.0005f,"pectoralis_minor serratus_anterior external_oblique clavicle"), soft = [hard](const Vec3& q) { return hard(q) + .003f; };      // sinks a little into the teeth under it: they must not print through
        p.drape(soft, [](const Vec3& q) { return normalizeSafe(Vec3(q.x*.7f,0,std::max(q.z,.01f)), Vec3(0,0,1)); }, 22, .30f, .34f); M.put("pectoralis_major", r.upperarm, p);
    }
}

inline void outerBack(Meat& M) {
    Body& b = M.b; const HumanRig& r = b.rig; const Cage& c = M.c; const Hull& h = M.h; const float g = M.g; const Vec3 sh = b.at("j_shoulder"), ac = b.at("acromion"), ss = b.at("scapula_spine"), cr = b.at("iliac_crest"), ps = b.at("psis"), sl = b.at("scapula_low");
    auto tip = [&](int i) { return Spine::out(c.spine.v[i], processes(i,c.spine.v[i],M.f).spine); };
    {   // the tendon sheet of the loin, from the spine to the edge of the broad back muscle
        const std::vector<Vec3> mid = { tip(8)+Vec3(.001f,0,-.002f), tip(10)+Vec3(.001f,0,-.002f), tip(12)+Vec3(.001f,0,-.002f), tip(14)+Vec3(.001f,0,-.002f), tip(16)+Vec3(.001f,0,-.002f), Vec3(.001f,1.018f,-.0750f), Vec3(.001f,.966f,-.0775f) }, out = { tip(8)+Vec3(.010f,0,0), Vec3(.030f*g,1.225f,-.098f), Vec3(.050f*g,1.170f,-.082f), Vec3(.066f,1.120f,-.074f), M.wing(Vec3(.084f,1.072f,-.066f)), ps+Vec3(.004f,.004f,-.002f), Vec3(.018f,.966f,-.0790f) };
        Plate p({ mid, out }, 18, 40); p.thick([](float, float) { return .0023f; }); p.drape(M.over(-.002f,"erector_spinae hip_bone sacrum_bone"), Meat::behind, 25, .30f, .15f); for (int j = 0; j <= p.nv; ++j) { p.P[p.at(0,j)].x = .0005f; }
        const Field low = M.over(-.002f,"erector_spinae hip_bone"); for (int j = 0; j <= p.nv; ++j) { const int e = p.at(p.nu,j); const float d = low(p.P[e]); if (d < .0023f) p.P[e] = p.P[e] + Meat::behind(p.P[e])*(.0023f-d); }
        M.put("thoracolumbar_fascia", r.spine1, p, Layer::Tendon);
    }
    {   // the broad back muscle: spine T7 down, loin, crest and last ribs, round the side into the groove of the arm bone
        const std::vector<Vec3> from = { tip(6)+Vec3(.0030f,0,-.001f), tip(8)+Vec3(.0045f,0,-.003f), Vec3(.024f*g,1.225f,-.1030f), Vec3(.044f*g,1.170f,-.0880f), Vec3(.060f,1.120f,-.0800f), M.wing(Vec3(.080f,1.074f,-.0710f)), Vec3(cr.x-.028f,cr.y,-.0480f), Vec3(cr.x-.016f,cr.y+.012f,-.0350f) };
        const Vec3 at(sh.x-.0100f, sh.y-.060f, .0060f); std::vector<Vec3> to, a, d; for (int i = 0; i < 8; ++i) { const float v = i/7.f; to.push_back(snap(b,"humerus",at + Vec3(0,lerpf(-.014f,.014f,v),0),.001f)); a.push_back(h(lerpf(50.f,92.f,v), lerpf(1.310f,1.215f,v), .010f + .027f*M.back.big*sst(.1f,.6f,v))); d.push_back(Vec3(sh.x-.034f+.012f*M.back.big, lerpf(1.350f,1.352f,v), lerpf(-.052f,-.020f,v)-.010f*M.back.big)); }
        Plate p({ from, a, d, to }, 50, 44); const Flesh& G = M.back; const float t = G.k; p.thick([&](float u, float v) { const float w = G.at(u), e = std::pow(sst(.05f,.70f,w)*sst(1.f,.80f,w), G.along(1.f))*G.on(u); return .0021f + (.0012f + .0088f*e*(.45f+.55f*v))*t*rim(v,.13f)*sst(0.f,.10f,u) + M.grain(v,10,.0004f*G.cut())*sst(0.f,.2f,u); });
        { const Field u = M.over(0,"erector_spinae thoracolumbar_fascia serratus_anterior external_oblique scapula hip_bone rhomboids"); p.drape(u, [](const Vec3& q) { return normalizeSafe(Vec3(q.x,0,q.z-.01f),Vec3(0,0,-1)); }, 26, .20f, .10f); M.waist(p, u); } M.put("latissimus", r.upperarm, p);
    }
    {   // the cowl: skull, neck and spine to T12, to the collarbone, shoulder top and spine of the blade
        const Vec3 in = b.at("inion"), c7 = b.at("c7"); const std::vector<Vec3> from = { in+Vec3(.020f,-.006f,.006f), in+Vec3(.005f,-.010f,.002f), Vec3(.003f,1.620f,-.0590f), Vec3(.003f,1.575f,-.0560f), c7+Vec3(.003f,.004f,-.002f), tip(1)+Vec3(.003f,0,-.002f), tip(3)+Vec3(.003f,0,-.002f), tip(5)+Vec3(.003f,0,-.002f), tip(7)+Vec3(.003f,0,-.002f), tip(9)+Vec3(.003f,0,-.002f), tip(11)+Vec3(.003f,0,-.002f) };
        auto cl = [&](Vec3 p) { return snap(b,"clavicle",p,.001f); }; auto bl = [&](Vec3 p) { return snap(b,"scapula",p,.001f); }; const Vec3 sc = b.at("sc_joint");
        const std::vector<Vec3> to = { cl(lerp(sc,ac,.68f)+Vec3(0,.007f,-.002f)), cl(lerp(sc,ac,.80f)+Vec3(0,.007f,-.006f)), cl(lerp(sc,ac,.92f)+Vec3(0,.005f,-.008f)), bl(ac+Vec3(-.004f,.004f,-.010f)), bl(lerp(ac,ss,.18f)+Vec3(0,.005f,-.010f)), bl(lerp(ac,ss,.36f)+Vec3(0,.004f,-.010f)), bl(lerp(ac,ss,.54f)+Vec3(0,.003f,-.008f)), bl(lerp(ac,ss,.72f)+Vec3(0,.001f,-.006f)), bl(lerp(ac,ss,.86f)+Vec3(0,-.001f,-.005f)), bl(ss+Vec3(.004f,-.004f,-.004f)), bl(ss+Vec3(0,-.007f,-.003f)) };
        // The fibres from the head run down the neck, close round the muscles under them, and turn outwards only at C6-C7; the others go straight.
        const Field all = M.over(0,"erector_spinae rhomboids latissimus scapula splenius semispinalis levator_scapulae scalenes"), blade = M.over(-1.f,"scapula"), u = [all,blade](const Vec3& q) { const float d = all(q), k = sst(1.425f,1.445f,q.y); return k > 0 ? std::min(d, blade(q) - .0045f*k) : d; };      // room for the muscle over the spine of the blade, which the arm builds later
        const Vec3 axis(0,0,-.012f); auto round = [&](float deg, float y, float off) { const float w = deg*kPi/180; const Vec3 o(std::sin(w),0,-std::cos(w)), far = axis + Vec3(0,y,0) + o*.105f; return far - o*Meat::gap(u, far, o, .0023f + off, .09f); };
        const Flesh& G0 = M.back; static const float A1[4] = { 56,40,20,9 }, A2[4] = { 68,54,38,24 }, A3[4] = { 84,74,62,48 }; const float turn = c7.y - .004f + .024f*std::min(1.f,1.4f*G0.big); std::vector<Vec3> n1, n2, n3;
        for (int i = 0; i < 11; ++i) { if (i < 4) { const float y = from[i].y; n1.push_back(round(A1[i], lerpf(y,turn,.36f), .0005f)); n2.push_back(round(A2[i], lerpf(y,turn,.72f), .005f)); n3.push_back(lerp(round(A3[i], turn, .012f), to[i], .30f)); }
            else { const Vec3 back(0,0,-.012f); n1.push_back(lerp(from[i],to[i],.25f)+back*.8f); n2.push_back(lerp(from[i],to[i],.50f)+back); n3.push_back(lerp(from[i],to[i],.75f)+back*.8f); } }
        Plate p({ from, n1, n2, n3, to }, 44, 64); const Flesh& G = M.back; const float t = G.k; p.thick([&](float u, float v) { const float thick = (.0022f + .0046f*std::exp(-sq((v-.42f)/.16f)) + .0012f*sst(.3f,0.f,v) + .0034f*G.big*std::exp(-sq((v-.40f)/.10f)))*(1 - .62f*std::min(1.f,G.big*1.3f)*sst(.36f,.14f,v)); /* thin at the skull, thickest where the neck becomes the shoulder */ const float nape = 1 - (.55f+.28f*std::min(1.f,G.big))*sst(.47f,.36f,v)*sst(.72f,.42f,u); /* on the nape a thin sheet, in strong men too */ return .0016f + .0003f*nape + thick*nape*t*G.on(u)*std::pow(std::sin(kPi*saturate(.06f+.88f*G.at(u))),G.along(.8f))*rim(v,.10f) + M.grain(v,14,.0004f*G.cut())*rim(u,.3f); });
        auto out = [&](const Vec3& q) { const float n = sst(1.49f,1.525f,q.y); return normalizeSafe(lerp(normalizeSafe(Vec3(q.x*.5f, q.y > 1.44f ? .5f : 0.f, -.08f), Vec3(0,0,-1)), normalizeSafe(Vec3(q.x,0,q.z-axis.z), Vec3(0,0,-1)), n), Vec3(0,0,-1)); };
        for (int it = 0; it < 12; ++it) { p.drape(u, out, 1, .16f, .12f + .13f*std::min(1.f,G.big*1.5f)); if (it == 11) break;
            for (int j = 0; j <= p.nv; ++j) for (int i = 1; i < p.nu; ++i) { Vec3& q = p.P[p.at(i,j)]; const float w = .8f*sst(turn+.006f,turn+.066f,q.y); if (w > 0) { const Vec3 o = normalizeSafe(Vec3(q.x,0,q.z-axis.z), Vec3(0,0,-1)); q = q - o*(Meat::gap(u, q, o, p.T[p.at(i,j)], .03f)*w); } } }
        M.put("trapezius", r.clav, p);
    }
}

inline void hipMuscles(Meat& M) {
    Body& b = M.b; const HumanRig& r = b.rig; const Flesh& G = M.glute; const float t = G.k; const Vec3 cr = b.at("iliac_crest"), as = b.at("asis"), ps = b.at("psis"), tr = b.at("trochanter"), co = b.at("coccyx"), it(M.f ? .166f : .163f, .860f, .008f); const Vec3 dx(M.f ? .004f : 0,0,0);
    {   // middle (with the small one under it): a fan from the outside of the wing to the great trochanter
        const std::vector<Vec3> from = { ps+Vec3(.024f,.006f,.006f), Vec3(cr.x-.036f,cr.y-.008f,-.054f), Vec3(cr.x-.012f,cr.y-.007f,-.030f), Vec3(cr.x+.003f,cr.y-.010f,-.002f), Vec3(cr.x+.001f,cr.y-.026f,.028f), as+Vec3(.004f,-.006f,-.012f) };
        std::vector<Vec3> to, a; for (int i = 0; i < 6; ++i) { const float v = i/5.f; to.push_back(snap(b,"femur",tr+Vec3(.001f-.004f*v,.010f-.010f*v,lerpf(-.022f,.016f,v)),.001f)); a.push_back(lerp(from[i],to[i],.45f)+Vec3(M.f ? -.003f : -.005f,0,lerpf(-.014f,.006f,v))); }
        Plate p({ from, a, to }, 28, 30); p.thick([&](float u, float v) { return .0022f + ((M.f ? .0112f : .0110f)*t*G.on(u))*std::pow(std::sin(kPi*saturate(G.at(u)*.94f+.03f)),G.along(.8f))*std::pow(rim(v,.28f),.9f) + M.grain(v,8,.0004f*G.cut()); });
        const Field hipB = M.over(-1.f,"hip_bone"); p.drape(hipB, [](const Vec3& q) { return normalizeSafe(Vec3(1,0,q.z*3),Vec3(1,0,0)); }, 8, .10f, .10f); M.put("gluteus_medius", r.thigh, p);
    }
    {   // the top of the tract, where two muscles run into it; the tract itself, from here to the shin, is the leg's
        Plate p({ { it+Vec3(-.003f,.030f,-.030f), it+Vec3(.002f,.030f,-.008f), it+Vec3(-.002f,.026f,.014f) }, { it+Vec3(-.002f,.005f,-.026f), it+Vec3(.002f,.005f,-.006f), it+Vec3(-.001f,.005f,.014f) }, { it+Vec3(-.003f,-.028f,-.020f), it+Vec3(0,-.028f,-.004f), it+Vec3(-.002f,-.028f,.012f) } }, 14, 10);
        p.thick([](float, float v) { return .0021f + .0004f*rim(v,.4f); }); M.put("iliotibial_top", r.thigh, p, Layer::Tendon);
    }
    {   // the one that tightens the tract
        const Vec3 o = as + Vec3(.006f,-.006f,-.012f); const Vec3 e(it.x+.001f, it.y+.006f, .008f);
        Plate p({ { o+Vec3(.004f,.010f,-.018f), o+Vec3(.002f,.002f,-.004f), o+Vec3(-.002f,-.006f,.006f) }, { Vec3(.158f,.952f,.018f), Vec3(.157f,.947f,.036f), Vec3(.130f,.936f,.056f) }, { e+Vec3(.001f,0,-.010f), e, e+Vec3(-.016f,-.002f,.016f) } }, 24, 14); p.thick([&](float u, float v) { return .0020f + (.0095f*t*G.on(u))*std::pow(std::sin(kPi*saturate(G.at(u)*.94f+.03f)),G.along(.8f))*rim(v,.5f); }); M.put("tensor_fasciae_latae", r.thigh, p);
    }
    {   // the deep ones that turn the thigh (piriformis, gemelli, inner obturator, square one) as one sheet: sacrum and sit bone to the back of the great trochanter; without them there is a cave under the great one
        const Vec3 is = b.at("ischium"); const std::vector<Vec3> from = { Vec3(.045f,.988f,-.0600f)+dx, Vec3(.046f,.966f,-.0640f)+dx, Vec3(.054f,.938f,-.0610f)+dx, is+Vec3(.004f,.034f,-.010f), is+Vec3(.010f,.010f,-.006f) };
        std::vector<Vec3> to, a; for (int i = 0; i < 5; ++i) { const float v = i/4.f; to.push_back(snap(b,"femur",tr+Vec3(-.012f,.010f-.070f*v,-.024f),.001f)); a.push_back(lerp(from[i],to[i],.52f)+Vec3(0,.002f,-.020f+.006f*v)); }
        Plate p({ from, a, to }, 24, 22); p.thick([&](float u, float v) { return .0024f + .0125f*lerpf(1.f,t,.5f)*G.on(u)*std::pow(std::sin(kPi*saturate(u*.92f+.04f)),.7f)*std::pow(rim(v,.25f),.8f)*(1-.25f*std::exp(-sq((v-.36f)/.05f))-.25f*std::exp(-sq((v-.68f)/.05f))); });
        p.drape(M.over(-1.f,"hip_bone femur sacrum_bone"), [](const Vec3& q) { return normalizeSafe(Vec3(q.x*.3f,0,-.09f),Vec3(0,0,-1)); }, 6, .08f, .08f); M.put("deep_rotators", r.thigh, p);
    }
    {   // the floor of the pelvis, with the fat under it: a hammock from the pubis to the tail bone, hung between the sit bones
        const Vec3 pu = b.at("pubis"), is = b.at("ischium"); Plate p({ { Vec3(.003f,.896f,.034f), Vec3(.016f,.896f,.028f), Vec3(.030f,.900f,.018f) }, { Vec3(.003f,.899f,-.002f), Vec3(.024f,.900f,-.004f), Vec3(is.x-.016f,.906f,-.006f) }, { Vec3(.003f,.906f,-.036f), Vec3(.024f,.904f,-.038f), Vec3(is.x-.012f,.908f,-.038f) }, { co+Vec3(.004f,.002f,.006f), Vec3(.026f,.918f,-.066f), Vec3(is.x-.012f,.922f,-.070f) } }, 20, 10); (void)pu;
        p.thick([](float u, float v) { return .0040f + .0105f*rim(u,.25f)*rim(v+.25f,.3f); }); M.put("pelvic_floor", r.pelvis, p);
    }
    {   // the great one: hip bone behind, sacrum, tail bone; coarse bundles down and out to the tract and the back of the thigh bone
        const std::vector<Vec3> from = { Vec3(cr.x-.056f,cr.y-.014f,-.0700f)+dx, ps+Vec3(.008f,.006f,-.003f), Vec3(.036f,1.000f,-.0830f)+dx, Vec3(.027f,.970f,-.0790f), Vec3(.018f,.944f,-.0720f), co+Vec3(.009f,.002f,-.002f) };
        const Vec3 tu = snap(b,"femur",Vec3(M.f ? .141f : .137f,.812f,-.0160f),.001f); const std::vector<Vec3> to = { it+Vec3(.001f,.034f,-.026f), it+Vec3(.001f,.018f,-.026f), it+Vec3(0,.000f,-.028f), it+Vec3(-.006f,-.018f,-.030f), Vec3(.150f,.826f,-.024f), tu };
        std::vector<Vec3> a, d; const float back[6] = { -.095f,-.108f,-.1165f,-.1175f,-.112f,-.100f }, xa[6] = { .110f,.090f,.079f,.071f,.066f,.060f }, ya[6] = { 1.020f,.994f,.965f,.933f,.900f,.868f }, xd[6] = { .150f,.144f,.133f,.123f,.114f,.104f }, yd[6] = { .944f,.922f,.898f,.872f,.846f,.820f }, zd[6] = { -.056f,-.071f,-.088f,-.093f,-.088f,-.076f };
        const float seat = vary(1, .09f, b.who.v.buttocks), slack = 1 - Flesh::kPull*G.z, tz = std::min(t*slack*seat, 1.70f)/slack, z = -.037f*(tz-1); for (int i = 0; i < 6; ++i) { a.push_back(Vec3(xa[i],ya[i],back[i]+z*.5f+.012f)+dx); d.push_back(Vec3(xd[i],yd[i],zd[i]+z*.5f+.010f)+dx); }
        Plate p({ from, a, d, to }, 40, 44); p.thick([&](float u, float v) { const float e = std::pow(std::sin(kPi*saturate(G.at(u)*.95f+.025f)),G.along(.75f))*G.on(u); return .0024f + (.0185f*tz)*e*(.55f+.45f*std::sin(kPi*saturate(v*.80f+.10f)))*std::pow(rim(v,.30f),.85f) + M.grain(v,10,.0006f*G.cut())*e; });
        p.drape(M.over(-1.f,"hip_bone sacrum_bone gluteus_medius deep_rotators"), [](const Vec3& q) { return normalizeSafe(Vec3(q.x*.5f,0,-.09f),Vec3(0,0,-1)); }, 5, .06f, .06f); M.put("gluteus_maximus", r.thigh, p);
    }
}
