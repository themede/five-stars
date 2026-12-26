// face_nose.inl - cartilages of the nose, wings, nostrils. Included by face.h.
// The upper third is bone and belongs to the skull; `bridge` covers it so that the skin has one line.
struct Nose {
    Vec3 n, tip, sn, al; float skin = 1.5f*mm, scoop = 1; float bh; Tube crura, lateral, wing, hole; Vec3 dome;
    Nose(const Body& b, const Look& l) : n(b.at("nose_root")), tip(b.at("pronasale")), sn(b.at("subnasale")), al(b.at("alare")), bh(l.noseHump*mm) {
        const float dy = (sn.y - n.y)*(l.noseLength - 1); tip.y += dy; sn.y += dy*.25f; al.y += dy*.9f; al.x *= l.noseWidth; tip.z += l.tipOut*mm; tip.y += l.tipUp*mm; al.y += .35f*l.tipUp*mm; n.z += l.bridge*mm; sn.y = std::max(sn.y, b.at("stomion").y + 7*mm*l.lipFull + 9.5f*mm); tip.y = std::max(tip.y, sn.y + 3.5f*mm); al.y = std::max(al.y, sn.y + 3*mm); scoop = b.who.female ? 1.5f : .6f;
        const float f = b.who.female ? .88f : 1.f;
        al.y += (b.who.female ? .7f : 1.5f)*mm;      // the wings end above the skin between the nostrils
        dome = tip + Vec3(2.7f*f, .3f, -5.0f)*mm;
        // Lower lateral cartilage: foot at the spine, up the columella, over the dome, back along the wing.
        crura = Tube({ {Vec3(2.9f*mm, sn.y + 1.6f*mm, sn.z + .2f*mm), 1.1f*mm, 1.5f*mm}, {Vec3(1.7f*mm, sn.y + .9f*mm, lerpf(sn.z, tip.z, .35f)), 1.1f*mm, 1.6f*mm}, {Vec3(1.7f*mm, lerpf(sn.y, tip.y, .42f), lerpf(sn.z, tip.z, .64f)), 1.4f*mm, 1.9f*mm}, {dome, 3.0f*mm, 3.0f*mm} }, Vec3(1,0,0));
        lateral = Tube({ {dome, 3.2f*mm, 2.8f*mm}, {Vec3(al.x*.36f, tip.y + 1.6f*mm, tip.z - 9.9f*mm), 3.4f*mm, 1.2f*mm}, {Vec3(al.x*.55f, tip.y + 2.2f*mm, tip.z - 17.5f*mm), 3.0f*mm, .8f*mm} }, Vec3(0,1,.25f));
        // Wing: fat and fibre, no cartilage. A comma from the tip round the nostril to its sill.
        const float t = 2.5f*f*mm; const float y = al.y;
        wing = Tube({ {Vec3(al.x*.46f, y + 1.0f*mm, tip.z - 11.0f*mm), 2.0f*mm, 1.7f*mm}, {Vec3(al.x*.74f, y + (b.who.female ? .9f : 2.1f)*mm, lerpf(al.z, tip.z, .30f)), 3.8f*mm, 2.0f*mm}, {Vec3(al.x - t*1.05f, y + (b.who.female ? .9f : 1.7f)*mm, al.z + 2.6f*mm), 4.9f*mm, t}, {Vec3(al.x - t*1.2f, y - .4f*mm, al.z - 2.4f*mm), 5.0f*mm, t*1.1f}, {Vec3(al.x*.72f, y - 2.6f*mm, al.z - 4.2f*mm), 3.4f*mm, 2.3f*mm}, {Vec3(al.x*.52f, y - 4.4f*mm, al.z - 2.8f*mm), 1.9f*mm, 1.7f*mm} }, Vec3(-.25f,1,.12f));
        // Nostril: a drop, its point towards the tip, opening down and a little out.
        const float g = clampf(al.x/(17*mm), .8f, 1.25f); const Vec3 o(al.x*.455f, sn.y - .5f*mm, lerpf(sn.z, tip.z, .27f)); const Vec3 lng = normalize(Vec3(-.42f, .25f, .87f));
        hole = Tube({ {o + Vec3(.8f,-3.4f,2.0f)*mm, 4.0f*mm, 2.6f*mm*g}, {o + Vec3(.2f,0,.3f)*mm, 4.6f*mm, 2.4f*mm*g}, {o + Vec3(-.4f,5,-1.5f)*mm, 4.3f*mm, 2.3f*mm*g}, {o + Vec3(-1.4f,11,-7)*mm, 3.8f*mm, 2.2f*mm} }, lng, 6);
    }
    float ridge(float t) const { const float r = t < .84f ? t : t - sq(t - .84f)/.52f; return lerpf(n.z, tip.z + .1f*mm, r) - 3.4f*mm*sq(std::max(0.f, t - 1)/.10f) + bh*std::sin(kPi*saturate(t*1.25f)) - scoop*mm*std::sin(kPi*saturate(t))*(1-t)*1.8f; }
    // Section of the pyramid at height y: a cone of two circles, wide at the face, narrow at the ridge.
    float pyramid(const Vec3& p, float t0, float t1, float in, float round = 0) const {        // round: radius of the edges, as when a smaller body is wrapped in skin that thick
        const float t = clampf((n.y - p.y)/(n.y - tip.y), t0, t1), y = lerpf(n.y, tip.y, t); const float zr = ridge(t) - in - round, rr = (lerpf(4.8f, 4.0f, step01(0, .5f, t)) + 3.6f*step01(.35f, .9f, t))*mm - in*.5f - round, wb = lerpf(8.5f*mm, al.x*.94f, std::pow(saturate(t), .65f)) - al.x*.24f*step01(.82f, 1.09f, t) - in - round, zb = lerpf(n.z - 17*mm, al.z - 11*mm, t) + 8.0f*mm*step01(.35f, .90f, t);        // over the wings the sides of the nose are fuller
        const float h = std::max(1*mm, zr - rr - zb), k = (wb - rr)/h, a = std::sqrt(std::max(.01f, 1 - k*k)); const float x = std::fabs(p.x), z = p.z - zb; const float q = -k*x + a*z;   // iq: uneven capsule
        float d; if (q < 0) d = std::sqrt(x*x + z*z) - wb; else if (q > a*h) d = std::sqrt(x*x + sq(z-h)) - rr; else d = x*a + z*k - wb;
        const float e = std::fabs(p.y - y); return (e > 0 ? (d > 0 ? std::sqrt(d*d + e*e) : std::max(d, e)) : d) - round;
    }
    float cartilage(const Vec3& p) const { return smin(crura(p), lateral(p), 1.6f*mm); }
    float form(const Vec3& p) const {
        float d = smin(pyramid(p, -.32f, 1.03f, .4f*mm, 2.6f*mm), cartilage(Vec3(std::sqrt(p.x*p.x + 1.7f*mm*mm), p.y, p.z)) - .8f*mm, lerpf(7, 11, step01(tip.y + 1*mm, tip.y - 5*mm, p.y))*mm); d = smin(d, sdCapsule(p, Vec3(0, dome.y, dome.z), Vec3(0, sn.y + 2.2f*mm, sn.z + 1*mm), 2.6f*mm), 2.2f*mm);
        d = smin(d, sdCapsule(p, al + Vec3(-6.5f,3.5f,-5)*mm, al + Vec3(-7,-.5f,-7)*mm, 3.4f*mm), 6*mm); d = smin(d, sdCapsule(p, Vec3(0, sn.y + .3f*mm, sn.z - 3.6f*mm), Vec3(al.x*.62f, sn.y + .3f*mm, al.z - 3.6f*mm), 2.6f*mm), 4*mm);      // the sill: floor of the nostril, foot of the wing
        return smin(d, wing(p), lerpf(2.6f, 6.f, step01(al.z - 1*mm, al.z + 7*mm, p.z))*mm);
    }
    bool nearby(const Vec3& p) const { return p.x < al.x + 24*mm && p.y < n.y + 26*mm && p.y > sn.y - 22*mm && p.z > al.z - 22*mm; }
    float join(const Vec3& p, float d) const {
        if (!nearby(p)) return d; d = smin(d, form(p), lerpf(4.5f, 13.f, step01(al.y - 2*mm, al.y + 11*mm, p.y))*mm);
        // the furrow round the wing: deepest behind it, gone at the foot and towards the bridge
        const float g = std::min(sdCapsule(p, al + Vec3(-1.6f,7.2f,1.0f)*mm, al + Vec3(1.5f,3.0f,-4.2f)*mm, 0), sdCapsule(p, al + Vec3(1.5f,3.0f,-4.2f)*mm, al + Vec3(.8f,-2.6f,-5.2f)*mm, 0)); return d + 1.1f*mm*std::exp(-sq(g/(2.3f*mm))); }
    float cut(const Vec3& p, float d) const { return nearby(p) ? smax(d, -hole(p), 1.3f*mm) : d; }
    void add(Body& b) const {
        const Nose e = *this; const int s[2] = { b.rig.head, b.rig.head }; const int h = b.rig.head;
        // Septum: a plate in the midline between the nasal bones, the spine of the upper jaw and the tip.
        const Line pl = { Vec3(ridge(.42f) - 2.6f*mm, lerpf(n.y, tip.y, .42f), 0), Vec3(ridge(.85f) - 3.4f*mm, lerpf(n.y, tip.y, .85f), 0), Vec3(tip.z - 7*mm, tip.y - .5f*mm, 0), Vec3(sn.z + .5f*mm, sn.y + 3*mm, 0), Vec3(sn.z - 9*mm, sn.y + 3*mm, 0), Vec3(sn.z - 26*mm, sn.y + 17*mm, 0), Vec3(ridge(.42f) - 15*mm, n.y - 12*mm, 0) };
        b.add("nose_septum", Layer::Cartilage, h, [pl](const Vec3& p) { const float a = lineDist(pl, p.z, p.y, true) - .4f*mm, x = std::fabs(p.x) - 1.2f*mm; return std::min(std::max(a,x), 0.f) + std::sqrt(sq(std::max(a,0.f)) + sq(std::max(x,0.f))); }, Vec3(-2.5f*mm, std::min(sn.y, tip.y - 9*mm) - 5*mm, sn.z - 32*mm), Vec3(2.5f*mm, n.y - 5*mm, tip.z + 3*mm));
        b.add("nose_tip", Layer::Cartilage, h, [e](const Vec3& p) { return e.cartilage(mir(p)); }, Vec3(-al.x, sn.y - 4*mm, al.z - 6*mm), Vec3(al.x, tip.y + 11*mm, tip.z + 2*mm));
        b.pair("nose_side", Layer::Cartilage, s, [e](const Vec3& p) { return std::max(std::max(std::max(e.pyramid(p, .40f, .86f, e.skin), -e.pyramid(p, .36f, .90f, e.skin + 1.7f*mm)), 1.3f*mm - p.x), e.al.z - 1*mm - p.z); }, Vec3(0, tip.y - 1*mm, al.z - 3*mm), Vec3(al.x, n.y - 10*mm, tip.z));
        Vec3 lo, hi; wing.s->box(lo, hi, 2.5f*mm); b.pair("nose_wing", Layer::Skin, s, [e](const Vec3& p) { return smax(e.wing(p), -e.hole(p), 1*mm); }, lo, hi);
        b.mark("nose_root", n); b.mark("pronasale", tip); b.mark("subnasale", sn); b.mark("alare", al);
    }
};
