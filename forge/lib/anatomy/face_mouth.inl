// face_mouth.inl - lips, philtrum, teeth in their gums, tongue. Included by face.h.
struct Mouth {
    Vec3 st, ch, sn; float hu, hl; Line slit, bow, under;                                           // +X halves, from the midline to the corner
    Tube up, lo, tub, roll, column, skinU, skinL; bool female; float arcZ, edgeY;
    float sagZ(float x) const { const float t = saturate(x/ch.x); return lerpf(st.z, ch.z, .30f*t*t + .70f*t*t*t); }     // depth of the slit along the lip
    float slitY(float x) const { const float t = saturate(x/ch.x); return lerpf(st.y, ch.y, t) + (-.55f*bump(t, .17f) + .75f*bump(t - .42f, .24f) - .3f*bump(t-.85f, .2f))*mm; }
    float upH(float x) const { const float t = saturate(x/ch.x); return hu*(1.f + .13f*bump(t - .22f, .13f) - .10f*bump(t, .10f))*std::pow(1 - std::pow(t, 2.0f), .88f); }
    float loH(float x) const { const float t = saturate(x/ch.x); return hl*std::pow(1 - std::pow(t, 2.5f), .85f); }
    Mouth(const Body& b, const Look& l, const Vec3& base) : st(b.at("stomion")), ch(b.at("cheilion")), sn(base), female(b.who.female) {
        ch.z -= ch.x*(l.mouthWidth - 1)*.45f; ch.x *= l.mouthWidth; ch.y -= l.cornerDrop*mm; hu = (female ? 6.9f : 5.3f)*mm*lerpf(.45f, 1.f, l.lipFull); hl = (female ? 8.8f : 7.7f)*mm*lerpf(.5f, 1.f, l.lipFull); arcZ = b.marks.count("bite_front") ? b.at("bite_front").z + 3*mm : st.z - 5.5f*mm; edgeY = b.marks.count("bite_front") ? b.at("bite_front").y + (female ? -.3f : 2.f)*mm : st.y;          // the skull says where the teeth meet
        const float full = lerpf(.6f, 1.f, l.lipFull); std::vector<Knot> ku, kl, kr, ks, km; const int n = 9;
        auto pt = [&](float x, float y, float z) { return Vec3(x, y, z); };
        for (int i = -1; i <= n; ++i) { const float t = (float)i/n, x = ch.x*t, ax = std::fabs(x), at = std::fabs(t), z = sagZ(ax), y = slitY(ax), a = upH(ax), c = loH(ax);
            if (i >= 0) { slit.push_back(pt(x, y, z)); bow.push_back(pt(x, y + a, z + (3.6f - 3.0f*at - .8f*(1 - l.crisp))*mm*full)); under.push_back(pt(x, y - c, z + (1.6f - 1.6f*at)*mm)); }
            // The red: a roll of elliptic section, its thickest place near the slit above, lower down below.
            const float pu = lerpf(5.1f, 2.0f, std::pow(at, 1.7f))*full, pl = (lerpf(5.6f, 1.9f, std::pow(at, 2.0f)) + .5f*bump(at - .26f, .17f))*full;
            ku.push_back({ pt(x, y + std::max(.7f*mm, a*.52f), z - (.3f + .9f*at)*mm), std::max(1.5f*mm, a*.60f), pu*mm });
            kl.push_back({ pt(x, y - std::max(.7f*mm, c*.50f), z - (2.2f + .2f*at)*mm), std::max(1.0f*mm, c*.56f), pl*mm });
            kr.push_back({ pt(x, y + a + .2f*mm, z + (3.4f - 2.9f*at - 1.0f*(1 - l.crisp)*(1 - at))*mm*full), lerpf(.70f, .20f, at)*mm, lerpf(.55f, .15f, at)*mm*lerpf(.45f, 1.f, l.crisp) });
        }
        up = Tube(ku, Vec3(0,1,.12f), 6); lo = Tube(kl, Vec3(0,1,-.18f), 6); roll = Tube(kr, Vec3(0,1,0), 5);
        tub = Tube({ {Vec3(-2*mm, st.y + 2.0f*mm, st.z + 1.6f*mm), 2.2f*mm, 3.0f*mm}, {Vec3(2*mm, st.y + 2.0f*mm, st.z + 1.6f*mm), 2.2f*mm, 3.0f*mm} }, Vec3(0,1,0), 2);
        // Skin of the upper lip and the two columns of the philtrum: from the peaks of the bow to the columella.
        const float px = ch.x*.215f; const Vec3 pk(px, slitY(px) + upH(px), sagZ(px) + 3.0f*mm*full);
        column = Tube({ {pk + Vec3(.2f,0,-1.6f - 1.3f*(1 - l.crisp))*mm, 2.1f*mm, 1.7f*mm}, {lerp(pk, Vec3(px*.72f, sn.y, sn.z), .5f) + Vec3(0,0,-2.5f - .9f*(1 - l.crisp))*mm, 2.1f*mm, 1.7f*mm}, {Vec3(px*.66f, sn.y - .5f*mm, sn.z - 2.4f*mm), 1.8f*mm, 1.6f*mm} }, Vec3(1,0,0), 6);
        for (int i = -1; i <= 6; ++i) { const float t = i/6.f, x = ch.x*1.02f*t, ax = std::fabs(x), z = sagZ(ax), y0 = slitY(ax) + upH(ax); ks.push_back({ pt(x, lerpf(y0, sn.y, .45f) + 0*mm, z - (3.8f + 1.6f*t*t)*mm), lerpf(9.5f, 6, std::fabs(t))*mm, lerpf(5.6f, 4.0f, t*t)*mm }); km.push_back({ pt(x, slitY(ax) - loH(ax) - 3.4f*mm, z - (7.6f + 1.2f*t*t)*mm), lerpf(6.5f, 4.5f, t*t)*mm, lerpf(5.0f, 3.6f, t*t)*mm }); }
        skinU = Tube(ks, Vec3(0,1,-.05f), 6); skinL = Tube(km, Vec3(0,1,0), 3);
    }
    float upper(const Vec3& p) const { float d = smin(up(p), skinU(p), 3.4f*mm); d = smin(d, tub(p), 2.0f*mm); d = smin(d, column(p), 3.6f*mm); return smin(d, roll(p), 1.4f*mm); }
    float lower(const Vec3& p) const { return smin(lo(p), skinL(p), 5.0f*mm); }
    bool nearby(const Vec3& p) const { return p.x < ch.x + 22*mm && p.y < sn.y + 16*mm && p.y > st.y - 34*mm && p.z > ch.z - 24*mm; }
    float join(const Vec3& p, float d) const {
        if (!nearby(p)) return d; const float cut0 = p.y - slitY(p.x);
        // Upper and lower meet hard along the slit; each is blended with the face on its own side.
        const float du = upper(p), dl = lower(p), k = lerpf(4, 9, step01(.35f*ch.x, 1.05f*ch.x, p.x))*mm; const float r = std::max(std::fabs(cut0) - std::min(1.2f*mm, .20f*(cut0 > 0 ? hu : hl)), std::max(p.x - ch.x + 3*mm, st.z - 20*mm - p.z)); d = smax(d, -r, 5*mm);
        { const float r2 = 7*mm*step01(ch.x - .5f*mm, ch.x + 7*mm, p.x); d = smin(d, r2 > 1e-5f ? smin(du, dl, r2) : std::min(du, dl), k); } const Vec3 q = p - ch; return d + 1.6f*mm*std::exp(-(sq(q.x*.7f) + sq(q.y) + sq(q.z*.35f))/sq(4.6f*mm)) - .35f*mm*std::exp(-(sq(q.x - 9*mm) + sq(q.y + .5f*mm) + sq(q.z*.3f))/sq(5.5f*mm));      // the corner sinks in, never deeper than this
    }
    float cut(const Vec3& p, float d) const { return nearby(p) ? smax(d, -std::max(std::max(std::fabs(p.y - slitY(p.x)) - .05f*mm, p.x - ch.x + .4f*mm), sagZ(p.x) - 20*mm - p.z), .35f*mm) : d; }
    // 1 on the red of the lips, 0 on the skin: for painting.
    float red(const Vec3& w) const { const Vec3 p = mir(w); if (!nearby(p) || p.z < ch.z - 6*mm) return 0; const float y = p.y - slitY(p.x), h = y > 0 ? upH(p.x) : loH(p.x); return (1 - step01(h - 1.5f*mm, h + .4f*mm, std::fabs(y)))*(1 - step01(ch.x - 1*mm, ch.x + .4f*mm, p.x)); }

    // ---------------------------------------------------------- teeth ---
    struct Tooth { Vec3 c, r, d; float w, h, t, taper; int kind; };                                 // place, right, out; half sizes
    static float tooth(const Tooth& k, float sgn, const Vec3& p) {
        const Vec3 q = p - k.c; const float y = q.y*sgn, x = dot(q, k.r), z = dot(q, k.d), v = saturate((y + k.h)/(2*k.h));                  // v 0 at the biting edge, 1 at the gum
        const float w = k.w*lerpf(1.f, k.taper, v*v), front = k.t*(.25f + .75f*std::sqrt(saturate(1 - sq(v - .75f)*.55f)));                      // crown bulges at its neck
        float th = k.kind < 3 ? lerpf(.45f, 1.f, step01(0, .8f, v))*k.t : k.t; const float lean = k.kind < 3 ? (front - th) : 0;
        const Vec3 e(std::fabs(x) - w, std::fabs(y) - k.h, std::fabs(z - lean) - th); const float r = k.kind < 3 ? .9f*mm : 1.6f*mm; float d = smax(smax(e.x, e.z, 2.4f*mm), e.y, r);
        if (k.kind == 2) d = smax(d, (std::fabs(x)*.38f - y - k.h + .3f*mm)*.93f, 1.2f*mm);                                                       // canine: a point
        if (k.kind >= 3) d = smax(d, -(length(Vec3(q.x*0, y + k.h + 1.7f*mm, z)) - 2.4f*mm), .8f*mm);                                          // furrow of the chewing face
        return d;
    }
    std::vector<Tooth> row(bool top, Line& gum) const {
        const float wU[7] = {8.6f,6.7f,7.8f,7.0f,6.8f,10.2f,9.6f}, wL[7] = {5.4f,5.9f,6.8f,7.1f,7.1f,11.0f,10.5f}, hU[7] = {10.0f,8.6f,9.8f,8.2f,7.6f,7.2f,6.8f}, hL[7] = {8.6f,8.9f,9.6f,8.4f,7.8f,7.2f,6.8f};
        const float s = female ? .965f : 1.f, a = (top ? 32.5f : 30.2f)*s*mm, bb = (top ? 50.f : 48.5f)*s*mm, z0 = arcZ - (top ? 0 : 2.6f)*mm; auto at = [&](float f) { return Vec3(a*std::sin(f), 0, z0 - bb*(1 - std::cos(f))); };
        std::vector<Tooth> o; float f = 0, run = 0; const float edge = edgeY - (top ? 1.6f : -.6f)*mm;
        for (int i = 0; i < 7; ++i) { const float w = (top ? wU : wL)[i]*s*mm, h = (top ? hU : hL)[i]*s*mm, goal = run + w*.5f; float g = f, acc = run; Vec3 last = at(g); Vec3 mid = last; float gm = g;
            while (acc < run + w) { g += .002f; const Vec3 q = at(g); acc += length(q - last); last = q; if (acc < goal) { mid = q; gm = g; } }
            const Vec3 r = normalize(Vec3(a*std::cos(gm), 0, -bb*std::sin(gm))), d(-r.z, 0, r.x); const float t = (i < 2 ? 3.2f : i == 2 ? 3.8f : i < 5 ? 4.4f : 5.2f)*mm*(top ? 1 : (i < 2 ? .85f : .95f)); const float lift = (i == 1 && top ? .7f : i >= 3 ? .4f : 0)*mm;
            o.push_back({ mid - d*t + Vec3(0, edge + (top ? 1 : -1)*(h*.5f + lift), 0), r, d, w*.5f - .10f*mm, h*.5f, t, i < 3 ? .80f : .90f, i < 2 ? i : i == 2 ? 2 : i < 5 ? 3 : 4 });
            gum.push_back(mid - d*t + Vec3(0, edge + (top ? 1 : -1)*(h + lift + 1.9f*mm), 0)); f = g; run += w; run = acc; }
        return o;
    }
    static Field teeth(std::vector<Tooth> t, Tube gum, float sgn, bool gums) {
        return [t,gum,sgn,gums](const Vec3& w) { const Vec3 p = mir(w); float d = 1e3f, g = gums ? gum(p) : 1.f;
            for (const Tooth& k : t) { const float far_ = length(p - k.c) - length(Vec3(k.w,k.h,k.t)); if (far_ > std::min(d, .004f)) { d = std::min(d, far_); continue; } d = std::min(d, tooth(k, sgn, p)); }
            if (!gums) return d; if (g < 9*mm) for (size_t i = 0; i + 1 < t.size(); ++i) { const Vec3 a = (t[i].c + t[i+1].c)*.5f + (t[i].d + t[i+1].d)*(.5f*.55f*t[i].t); const float y = std::max(t[i].h, t[i+1].h)*sgn; g = smin(g, sdCapsule(p, a + Vec3(0, y*1.1f, 0), a + Vec3(0, y*.42f, 0), 1.1f*mm), 1.8f*mm); }     // the points between the teeth
            return smax(g, -(d - .15f*mm), .5f*mm); };
    }
    void add(Body& b) const {
        const Mouth m = *this; const int s[2] = { b.rig.head, b.rig.head }; const int h = b.rig.head; (void)s;
        const Vec3 u0(-ch.x - 12*mm, st.y - 9*mm, ch.z - 22*mm), u1(ch.x + 12*mm, sn.y + 9*mm, st.z + 14*mm), l0(-ch.x - 9*mm, st.y - 25*mm, ch.z - 20*mm), l1(ch.x + 9*mm, st.y + 6*mm, st.z + 9*mm);
        b.add("upper_lip", Layer::Skin, h, [m](const Vec3& w) { const Vec3 p = mir(w); return smax(m.upper(p), -(p.y - m.slitY(p.x) - .15f*mm), .8f*mm); }, u0, u1);
        b.add("lower_lip", Layer::Skin, h, [m](const Vec3& w) { const Vec3 p = mir(w); return smax(m.lower(p), p.y - m.slitY(p.x) + .15f*mm, .8f*mm); }, l0, l1);
        for (int top = 1; top >= 0; --top) { Line g; const std::vector<Tooth> t = row(top != 0, g); std::vector<Knot> k; k.push_back({ Vec3(-g[0].x, g[0].y, g[0].z), 4.3f*mm, 4.4f*mm }); for (size_t i = 0; i < g.size(); ++i) k.push_back({ g[i], 4.3f*mm, (i < 3 ? 4.4f : 6.3f)*mm }); const Tube gum(k, Vec3(0,1,0), 4);
            Vec3 lo_ = t[0].c, hi_ = lo_; for (const Tooth& q : t) { lo_ = minV(lo_, q.c); hi_ = maxV(hi_, q.c); } const Vec3 pad(11*mm, 15*mm, 11*mm); hi_ = maxV(hi_, Vec3(-lo_.x,-1,-1)); lo_ = Vec3(-hi_.x, lo_.y, lo_.z);
            b.add(top ? "teeth_upper" : "teeth_lower", Layer::Tooth, h, teeth(t, gum, top ? 1.f : -1.f, false), lo_ - pad, hi_ + pad); b.add(top ? "gum_upper" : "gum_lower", Layer::Tooth, h, teeth(t, gum, top ? 1.f : -1.f, true), lo_ - pad, hi_ + pad); }
        // Tongue: root on the hyoid's side, back high under the palate, tip behind the lower teeth.
        const Vec3 tp(0, edgeY - 3.5f*mm, arcZ - 11*mm); const Strand t({ {tp + Vec3(0,-24,-50)*mm, 15*mm, 10*mm}, {tp + Vec3(0,-6,-42)*mm, 19*mm, 13*mm}, {tp + Vec3(0,1,-26)*mm, 20.5f*mm, 10*mm}, {tp + Vec3(0,.5f,-12)*mm, 17.5f*mm, 6.5f*mm}, {tp, 9.5f*mm, 3.6f*mm} }, Vec3(1,0,0));
        Vec3 a, c; t.box(a, c); b.add("tongue", Layer::Tooth, h, [t,tp](const Vec3& p) { const float g = 1.3f*mm*bump(p.x, 2.6f*mm)*step01(tp.z - 48*mm, tp.z - 30*mm, p.z)*(p.y > tp.y - 1*mm ? 1.f : 0.f)*step01(tp.y - 1*mm, tp.y + 3*mm, p.y); return t(p) + g; }, a, c);
        b.mark("cheilion", ch);
    }
};
