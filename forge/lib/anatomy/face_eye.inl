// face_eye.inl - eyeball, iris, tear line, lids, caruncle, eye fat. Included by face.h.
// Authored on +X in metres. The opening is a closed curve in the frontal plane laid on a "bed":
// the ball, widened towards both corners, which stand a little outside the ball.
struct Eye {
    Vec3 c, en, ex; float R = 11.8f*mm, limbus = 5.7f*mm, vc[3]; Line upper, lower, shut, crease; Sampled2 ap, zone; float open, full, bag, hood, trough, epi; Tube tear, lash;
    float bedX0, bedX1; bool female;
    static float up(float u) { return std::pow(std::max(0.f, std::sin(kPi*std::pow(saturate(u), .93f))), .78f)*lerpf(.45f, 1.f, step01(0, .24f, u)); }
    static float dn(float u) { return std::pow(std::max(0.f, std::sin(kPi*std::pow(saturate(u), 1.14f))), .85f)*lerpf(.35f, 1.f, step01(0, .26f, u)); }
    Eye(const Body& b, const Look& l) : c(b.at("eye")), open(l.eyeOpen), full(l.foldFull), bag(l.bag), hood(l.hood), trough(l.trough), epi(l.fold2), female(b.who.female) {
        const float t = std::tan(l.eyeTilt*kPi/180), w = 28.4f*mm*l.eyeWidth; const float mid = c.y - .3f*mm;
        en = Vec3(c.x - 15.6f*mm*l.eyeWidth, mid - t*w*.5f, c.z + 9.2f*mm); en = en + Vec3(1.7f, -.6f, .3f)*(epi*mm); ex = Vec3(en.x + w - 1.7f*epi*mm, mid + t*w*.5f, c.z + 2.8f*mm);
        Line awake, awakeLow; const float hu = (female ? 4.4f : 3.6f)*l.eyeHeight*mm, hl = 5.0f*lerpf(1, l.eyeHeight, .6f)*mm; const int n = 40; vc[0] = 1.9f*mm*l.crease; vc[1] = 3.3f*mm*l.crease; vc[2] = 2.6f*mm*l.crease*(1 - .8f*hood);
        for (int i = 0; i <= n; ++i) { const float u = (float)i/n, x = lerpf(en.x, ex.x, u), y = lerpf(en.y, ex.y, u); const float lo = y - hl*dn(u), hi = y + hu*up(u), sh = lo + .06f*(hi-lo);
            auto on = [&](float yy) { return onBed(x, yy); }; const float a = lerpf(sh, hi, l.eyeOpen), d = lerpf(sh, lo, l.eyeOpen);
            awake.push_back(on(hi)); awakeLow.push_back(on(lo)); upper.push_back(on(a)); lower.push_back(on(d)); shut.push_back(on(sh)); crease.push_back(on(hi + creaseAt(u))); }
        // ap: distance to the opening as it is now; zone: to the opening of an eye awake, which bounds the lids.
        Line ring, wide; for (int i = 0; i <= n; ++i) { ring.push_back(upper[i]); wide.push_back(awake[i]); } for (int i = n-1; i > 0; --i) { ring.push_back(lower[i] - Vec3(0, .02f*mm, 0)); wide.push_back(awakeLow[i]); }
        auto fill = [&](const Line& r, Sampled2& s) { s.build([r](float x, float y) { return lineDist(r, x, y, true); }, en.x - 16*mm, c.y - 26*mm, ex.x + 24*mm, c.y + 26*mm, .25f*mm); }; fill(ring, ap); fill(wide, zone);
        std::vector<Knot> k; for (int i = 4; i <= n-3; i += 3) k.push_back({ lower[i] + Vec3(0, -.02f*mm, 0), .55f*mm, .55f*mm }); tear = Tube(k, Vec3(1,0,0), 2);
    }
    float creaseAt(float u) const { return u < .45f ? lerpf(vc[0], vc[1], step01(-.05f, .45f, u)) : lerpf(vc[1], vc[2], step01(.45f, 1.f, u)); }
    float ball(const Vec3& p) const { const Vec3 q = p - c; return std::min(length(q) - R, length(q - Vec3(0,0,5*mm)) - 7.8f*mm); }
    float bed(const Vec3& p) const { return smin(length(p - c) - R, sdCapsule(p, en + Vec3(2.5f,0,-4)*mm, ex + Vec3(-1.5f,0,-4)*mm, 4*mm), 6*mm); }
    Vec3 onBed(float x, float y) const { float z = c.z + 24*mm; for (int i = 0; i < 40; ++i) { const float d = bed(Vec3(x,y,z)); if (d < .01f*mm) break; z -= d*.9f; } return Vec3(x, y, std::max(z, c.z)); }
    float side0(float x) const { return lerpf(en.y, ex.y, clampf((x-en.x)/(ex.x-en.x), 0, 1.3f)); }      // the line between the corners
    // Which lid a place belongs to: above 0 the upper one.
    float side(const Vec3& p) const { const float u = (p.x-en.x)/(ex.x-en.x); return p.y - lerpf(en.y, ex.y, u); }
    // Lid with everything behind it, no opening yet.
    float solid(const Vec3& p, float a) const {
        const float u = (p.x-en.x)/(ex.x-en.x), z = zone(p.x, p.y), cr = creaseAt(saturate(u)) + (1 - open)*5.5f*mm*std::sin(kPi*saturate(u)), s = side(p), top = step01(-1.5f*mm, 1.5f*mm, s);
        const float fade = step01(-.04f, .20f, u)*(1 - step01(1.02f, 1.35f, u));
        const float tu = 1.9f + fade*(lerpf(.9f, 2.1f, open)*full*lerpf(.6f, 1.f, step01(.05f, .55f, u))*(1 + .55f*hood*step01(.35f, .85f, u))*step01(cr - .2f*mm, cr + std::max(2.6f, 1.9f*full*(1 + .55f*hood))*mm, a) - lerpf(.2f, .45f, step01(0, .4f, u))*bump(a - cr, lerpf(1.6f, .95f, open)*mm));
        const float held = step01(-.40f, .05f, u)*(1 - step01(.98f, 1.40f, u));      // past the corners both lids are one skin: equally thick, or a level step runs out to the temple
        const float tl = 1.8f + held*(.35f*bump(a - 2.8f*mm, 2.4f*mm) + bag*bump(z - 6.0f*mm, 3.4f*mm)*step01(-.05f, .25f, u)*(1 - .75f*step01(.5f, 1.f, u)) + 2.0f*step01(4*mm, 13*mm, z));
        return bed(p) - lerpf(tl, tu, top)*mm;
    }
    float flare() const { return lerpf(.05f, .28f, open); }
    bool nearby(const Vec3& p) const { return p.x > en.x - 15*mm && p.x < ex.x + 24*mm && std::fabs(p.y - c.y) < 26*mm && p.z > c.z - 34*mm; }
    float join(const Vec3& p, float d) const {
        if (!nearby(p)) return d; const float a = ap(p.x, p.y), z = zone(p.x, p.y);
        const float hole = std::max(z - lerpf(1.2f, 3.5f, step01(0, .25f, (p.x-en.x)/(ex.x-en.x)))*mm, c.z - 2*mm - p.z); d = smax(d, -hole, 7*mm);            // the head's own flesh makes room
        d = smin(d, sdCapsule(p, ex + Vec3(-2,0,-8)*mm, ex + Vec3(3.5f,1,-20)*mm, 5*mm), 13*mm);     // and carries the outer corner back to the rim of the socket
        // With the years a groove runs under the bag, deepest towards the nose. A dent of limited depth.
        if (trough > 0) { const float u = (p.x-en.x)/(ex.x-en.x); d += trough*mm*bump(z - 11*mm, 2.6f*mm)*step01(1*mm, -4*mm, side(p))*step01(-.25f, .1f, u)*(1 - .7f*step01(.3f, 1.05f, u))*step01(c.z - 6*mm, c.z + 1*mm, p.z); }
        if (epi > 0) d = smin(d, sdCapsule(p, en + Vec3(4.5f,6.0f,1.4f)*mm, en + Vec3(-1.6f,-2.2f,-.6f)*mm, 2.0f*mm) + (1 - epi)*2.5f*mm, 4*mm);      // the fold runs down past the inner corner
        return smin(d, smax(smax(solid(p, a), z - 8.5f*mm, 5*mm), c.z - 1.5f*mm - p.z, 8*mm), lerpf(12, 8, step01(-6*mm, 0, side(p)))*mm);
    }
    float cut(const Vec3& p, float d) const {
        if (!nearby(p)) return d; const float a = ap(p.x, p.y), h = bed(p);
        // The cut goes a little under the bed, so the corners end on wet flesh; the ball lies in a pocket that reaches 2.5 mm under the lids.
        const float slit = std::max(a - flare()*clampf(h, 0, 2.2f*mm), std::max(-h - .9f*mm, c.z + .5f*mm - p.z)), pocket = std::max(std::max(ball(p) - .15f*mm, a - 2.5f*mm), c.z + 1.5f*mm - p.z);
        return std::max(smax(d, -slit, lerpf(.4f, 1.1f, open)*mm), -pocket);
    }
    void add(Body& b) const {
        const Eye e = *this; const int s[2] = { b.rig.head, b.rig.head }; const Vec3 r(16*mm,16*mm,16*mm), o = c;
        b.pair("eyeball", Layer::Eye, s, [e](const Vec3& p) { return e.ball(p); }, c - r, c + r);
        // Iris: a shallow cone 3 mm behind the front of the cornea, a hole for the pupil in it.
        b.pair("iris", Layer::Eye, s, [o](const Vec3& p) { const Vec3 q = p - o; const float x = std::sqrt(q.x*q.x + q.y*q.y); return std::max(std::max(x - 6.0f*mm, 1.9f*mm - x), std::fabs(q.z - 9.6f*mm + .08f*x) - .5f*mm); }, c + Vec3(-7,-7,7)*mm, c + Vec3(7,7,11)*mm);
        Vec3 lo, hi; tear.s->box(lo, hi, 1*mm); b.pair("tear_line", Layer::Eye, s, tear, lo, hi);
        const Vec3 k = caruncle(); b.pair("caruncle", Layer::Eye, s, [k](const Vec3& p) { return ellipsoid(p - k, Vec3(3.9f,1.8f,2.1f)*mm); }, k - Vec3(5,3,3.4f)*mm, k + Vec3(5,3,3.4f)*mm);
        auto lid = [e](bool upper) { return [e,upper](const Vec3& p) { const float a = e.ap(p.x, p.y), sd = upper ? -e.side(p) : e.side(p); const float h = std::max(0.f, e.bed(p));
            float d = smax(e.solid(p, a), e.zone(p.x, p.y) - (upper ? 9.f : 7.f)*mm, 2*mm); d = smax(d, e.flare()*std::min(h, 2.2f*mm) - a, 1.0f*mm); d = smax(std::max(d, -(std::min(e.bed(p), e.ball(p)) - .12f*mm)), e.c.z - 2.5f*mm - p.z, 1*mm); return std::max(d, sd); }; };
        const Vec3 l0(en.x - 11*mm, c.y - 17*mm, c.z - 4*mm), l1(ex.x + 11*mm, c.y + 19*mm, c.z + 20*mm);
        b.pair("upper_lid", Layer::Skin, s, lid(true), l0, l1); b.pair("lower_lid", Layer::Skin, s, lid(false), l0, l1);
        // Fat of the socket: a cushion that narrows behind the ball, and the small pads that carry the lower lid.
        const float fat = b.who.shape.fat; b.pair("eye_fat", Layer::Fat, s, [o,e,fat](const Vec3& p) { const Vec3 q = p - o; const Vec3 ax(-.32f, 0, -.947f); const float t = clampf(dot(q, ax), 0, 24*mm); const float cone = (length(q - ax*t) - lerpf(14.2f, 6.f, t/(24*mm))*mm)*.92f;
            const float pad = sdCapsule(q, Vec3(-7,-10,6)*mm, Vec3(8,-9.6f,4)*mm, lerpf(1.9f, 3.6f, std::min(fat, 1.6f))*mm); return std::max(smin(std::max(cone, q.z - 4*mm), pad, 4*mm), -(length(q) - e.R - .3f*mm)); }, c + Vec3(-24,-20,-34)*mm, c + Vec3(17,17,16)*mm);
        b.mark("endocanthion", en); b.mark("exocanthion", ex);
    }
    Vec3 caruncle() const { return en + Vec3(3.9f, .0f, -2.1f)*mm; }
};
