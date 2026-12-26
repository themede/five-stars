// face_skin.inl - the soft layer between the features: what lies over bone and muscle round the mouth, on the chin,
// between the brows and on the cheekbone, and the fold from nose to mouth. Included by face.h.
// Only a thickness added to the head's own skin, so it goes wherever the skull of that person goes.
struct Soft {
    Vec3 n, sn, st, ch, al, cn, eye; float fold, malar, brow, chinPad, mouthPad, full; bool female;
    Soft(const Body& b, const Look& l, const Vec3& root, const Vec3& base, const Vec3& wing, const Vec3& corner) : n(root), sn(base), st(b.at("stomion")), ch(corner), al(wing), cn(b.at("chin")), eye(b.at("eye")), fold(l.fold), malar(l.malar), brow(b.who.female ? -1.0f : 1.3f), chinPad(b.who.female ? 1.9f : 3.2f), mouthPad(b.who.female ? 4.1f : 4.9f), full(clampf(b.who.shape.fat - .3f, -.6f, 1.5f)), female(b.who.female) {}
    // How far forward the head's own skin may lie at the root of the nose, in the socket and under the eye. A layer of fat that bridges
    // hollows fills them up to the brow, and the eye ends in a pit. Measured from the ball and the root of the nose, so it follows the person.
    float room(const Eye& e, const Vec3& p, float d) const {
        if (p.z < .030f || p.x > e.ex.x + 36*mm || p.y > e.c.y + 34*mm || p.y < e.c.y - 38*mm) return d;
        auto soften = [](float v) { return .5f*(v + std::sqrt(v*v + sq(7*mm))) - .5f*mm; };
        const float x = p.x, dy = p.y - e.side0(x), over = std::max(0.f, full), arc = step01(0, 12*mm, x), up = std::max(0.f, dy) + lerpf(1.5f, female ? 1.f : 5.f, step01(e.c.x - 8*mm, e.c.x + 14*mm, x))*mm*sq((x - e.c.x - 2*mm)/(18*mm))*arc*step01(4*mm, 14*mm, dy), dn = std::max(0.f, -dy) + 9*mm*sq((x - e.c.x + 3*mm)/(19*mm))*step01(4*mm, 14*mm, -dy);      // the edge of the hollow is an arch over and under the eye
        const float side = e.c.z + 11.2f*mm - .62f*soften(x - e.c.x - 3*mm), mid = n.z - 3.5f*mm, across = step01(2*mm, e.en.x + 3*mm, x);
        auto past = [](float v) { return .5f*(v + std::sqrt(v*v + sq(5*mm))) - .4f*mm; };                                     // a slope that sets in without an edge
        float z = lerpf(mid, side, across) + (female ? .44f : .56f)*past(up - (female ? 7.5f : 6.f)*mm) + sq(std::max(0.f, up - 17*mm))/(9*mm) + (.36f + .10f*over)*past(dn - 7*mm) + sq(std::max(0.f, dn - 22*mm))/(12*mm) + (female ? .8f : 0.f)*mm*step01(8*mm, 16*mm, dn);
        z += (1.2f + 2.2f*step01(8*mm, 20*mm, std::fabs(dy)))*over*mm + .62f*past(x - e.ex.x - 1*mm); const float w = (1 - step01(e.ex.x - 4*mm, e.ex.x + 36*mm, x))*(1 - step01(e.c.y + 18*mm, e.c.y + 34*mm, p.y))*step01(e.c.y - 38*mm, e.c.y - 24*mm, p.y)*step01(.030f, .055f, p.z);
        return w > 0 ? lerpf(d, smax(d, (p.z - z)*.88f, lerpf(16, 11, step01(-6*mm, 2*mm, dy))*mm), w) : d;
    }
    // The same behind the lips: where the cheeks are full, the skin under the red may not come further forward than the lips stand.
    float roomMouth(const Mouth& m, const Vec3& p, float d) const {
        if (p.z < .035f || p.x > ch.x + 34*mm || p.y > sn.y + 20*mm || p.y < st.y - 34*mm) return d; const float x = std::min(p.x, ch.x), dy = p.y - m.slitY(x), out = std::max(0.f, p.x - ch.x);
        const float far_ = std::sqrt(sq(dy*(dy > 0 ? .85f : 1.f)) + sq(out)), z = m.sagZ(x) - 2.6f*mm + .30f*std::max(0.f, far_ - 8*mm) + sq(std::max(0.f, far_ - 9*mm))/(22*mm) - .30f*out;      // opens evenly all round, so it has no edge
        const float w = (1 - step01(24*mm, 34*mm, far_)); return lerpf(d, smax(d, (p.z - z)*.9f, 14*mm), w);
    }
    // Corrections made by eye on the finished head (docs/anatomy/face.md, "In the game"): millimetres over a place of the front.
    float sculpt(float x, float y) const {
        const float ey = (y - eye.y)/mm, my = (y - st.y)/mm, X = x/mm; auto g = [](float a, float b) { return std::exp(-a*a - b*b); }; float t = 0;
        t += (female ? .9f : 2.3f)*g((X - 27)/16, (ey - 29)/11);                        // the bone over the brow has no pit behind it
        t += (female ? .8f : .5f)*g(X/16, (ey - 31)/13);
        t += (female ? .9f : 2.4f)*g((X - 31)/17, (ey - 18)/8);                           // the ridge the eyebrow lies on
        t += (female ? .9f : 2.0f)*g((X - 45)/14, (my - 20)/17);                        // cheeks are not hollow
        t -= (female ? 1.2f : 1.0f)*g((X - 58)/9, (ey + 9)/5);      // no ledge from the lower lid to the temple
        return t;
    }
    // metres of thickness over a place of the front
    float pad(const Vec3& p) const {
        if (p.y > n.y + 40*mm || p.y < cn.y - 22*mm) return 0; const float x = p.x, y = p.y;
        // a woman's face draws in from the angle of the jaw to the chin
        const float draw = female ? (3.9f - .8f*clampf(full, 0, 1))*mm*step01(ch.x - 6*mm, ch.x + 20*mm, x)*std::exp(-sq((y - st.y + 11*mm)/(27*mm)))*step01(-.045f, .015f, p.z) : 0; if (p.z < .035f || y < cn.y - 12*mm) return -draw; const float front = step01(.035f, .060f, p.z);
        // round the mouth: from under the nose to the fold over the chin, then the pad of the chin itself
        const float aside = step01(al.x*.6f, al.x + 12*mm, x), up = 1 - step01(sn.y - lerpf(1, 7, aside)*mm, sn.y + lerpf(8, 20, aside)*mm, y), foldY = st.y - 19*mm, low = lerpf(1.f, female ? .46f : .54f, step01(st.y - 6*mm, foldY - 3*mm, y)), wide = 1 - step01(ch.x*.45f, ch.x + 19*mm, x);
        float t = mouthPad*up*low*wide*step01(cn.y - 2*mm, foldY, y);
        const float cy = lerpf(cn.y, foldY, .36f); t += chinPad*std::exp(-sq(x/(female ? 11.5f*mm : 17*mm)) - sq((y - cy)/(9.5f*mm))); if (female) t -= 1.7f*std::exp(-sq((x - 21*mm)/(8*mm)) - sq((y - cn.y - 5*mm)/(11*mm)));
        t += brow*std::exp(-sq(x/(15*mm)) - sq((y - n.y - 13*mm)/(9*mm)));                                                   // between the brows
        t += (female ? 2.7f : 1.5f)*std::exp(-sq((x - eye.x - 7*mm)/(19*mm)) - sq((y - eye.y + 42*mm)/(12*mm)));                        // and under it, so the cheek is one round form and not a shelf over a hollow
        t += malar*std::exp(-sq((x - eye.x - 9*mm)/(17*mm)) - sq((y - eye.y + 27*mm)/(13*mm)));                                 // over the cheekbone
        t += .9f*(1 + .3f*full)*2.4f*std::exp(-sq((x - al.x - 12*mm)/(15*mm)) - sq((y - al.y - 7*mm)/(12*mm)));                       // the hollow of the jaw bone beside the nose is filled with fat
        t -= .9f*std::exp(-sq(x/(2.6f*mm)))*step01(st.y + 3*mm, st.y + 8*mm, y)*(1 - step01(sn.y - 4*mm, sn.y - 1*mm, y));        // philtrum
        // the fold from the wing to the corner of the mouth: the cheek is fuller behind it. The crease of the years is cut by skin_fat.inl
        const Vec3 a = al + Vec3(.8f,4.5f,0)*mm, c = ch + Vec3(9,-3,0)*mm; const float dx = c.x-a.x, dy = c.y-a.y, L = std::sqrt(dx*dx + dy*dy), s = ((x-a.x)*dx + (y-a.y)*dy)/(L*L), g = ((x-a.x)*dy - (y-a.y)*dx)/L*-1.f - 2.5f*mm*std::sin(kPi*saturate(s));       // g: outwards from the line
        const float along = step01(-.12f, .15f, s)*(1 - step01(.75f, 1.15f, s)); t += fold*along*(.75f*std::exp(-sq((g - 7*mm)/(6*mm))) - .3f*std::exp(-sq((g + .5f*mm)/(3.5f*mm))));
        return (t + sculpt(x, y))*front*mm - draw;
    }
};
