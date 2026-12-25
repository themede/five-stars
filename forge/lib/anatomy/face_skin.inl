// face_skin.inl - the soft layer between the features: what lies over bone and muscle round the mouth, on the chin,
// between the brows and on the cheekbone, and the fold from nose to mouth. Included by face.h.
// Only a thickness added to the head's own skin, so it goes wherever the skull of that person goes.
struct Soft {
    Vec3 n, sn, st, ch, al, cn, eye; float fold, malar, brow, chinPad, mouthPad, full; bool female;
    Soft(const Body& b, const Look& l, const Vec3& root, const Vec3& base, const Vec3& wing, const Vec3& corner) : n(root), sn(base), st(b.at("stomion")), ch(corner), al(wing), cn(b.at("chin")), eye(b.at("eye")), fold(l.fold), malar(l.malar), brow(b.who.female ? .3f : 1.7f), chinPad(b.who.female ? 1.9f : 3.2f), mouthPad(b.who.female ? 4.1f : 4.9f), full(clampf(b.who.shape.fat - .3f, -.6f, 1.5f)), female(b.who.female) {}
    // metres of thickness over a place of the front
    float pad(const Vec3& p) const {
        if (p.z < .035f || p.y > n.y + 40*mm || p.y < cn.y - 12*mm) return 0; const float x = p.x, y = p.y; const float front = step01(.035f, .060f, p.z);
        // round the mouth: from under the nose to the fold over the chin, then the pad of the chin itself
        const float aside = step01(al.x*.6f, al.x + 12*mm, x), up = 1 - step01(sn.y - lerpf(1, 7, aside)*mm, sn.y + lerpf(8, 20, aside)*mm, y), foldY = st.y - 19*mm, low = lerpf(1.f, .58f, step01(st.y - 6*mm, foldY - 3*mm, y)), wide = 1 - step01(ch.x*.45f, ch.x + 19*mm, x);
        float t = mouthPad*up*low*wide*step01(cn.y - 2*mm, foldY, y);
        const float cy = lerpf(cn.y, foldY, .36f); t += chinPad*std::exp(-sq(x/(female ? 13.5f*mm : 17*mm)) - sq((y - cy)/(9.5f*mm)));
        t += brow*std::exp(-sq(x/(15*mm)) - sq((y - n.y - 13*mm)/(9*mm)));                                                   // between the brows
        t += malar*std::exp(-sq((x - eye.x - 9*mm)/(17*mm)) - sq((y - eye.y + 27*mm)/(13*mm)));                                 // over the cheekbone
        t += .9f*(1 + .3f*full)*2.4f*std::exp(-sq((x - al.x - 12*mm)/(15*mm)) - sq((y - al.y - 7*mm)/(12*mm)));                       // the hollow of the jaw bone beside the nose is filled with fat
        t -= .9f*std::exp(-sq(x/(2.6f*mm)))*step01(st.y + 3*mm, st.y + 8*mm, y)*(1 - step01(sn.y - 4*mm, sn.y - 1*mm, y));        // philtrum
        // the fold from the wing to the corner of the mouth: the cheek is fuller behind it. The crease of the years is cut by skin_fat.inl
        const Vec3 a = al + Vec3(.8f,4.5f,0)*mm, c = ch + Vec3(9,-3,0)*mm; const float dx = c.x-a.x, dy = c.y-a.y, L = std::sqrt(dx*dx + dy*dy), s = ((x-a.x)*dx + (y-a.y)*dy)/(L*L), g = ((x-a.x)*dy - (y-a.y)*dx)/L*-1.f - 2.5f*mm*std::sin(kPi*saturate(s));       // g: outwards from the line
        const float along = step01(-.12f, .15f, s)*(1 - step01(.75f, 1.15f, s)); t += fold*along*(.75f*std::exp(-sq((g - 7*mm)/(6*mm))) - .3f*std::exp(-sq((g + .5f*mm)/(3.5f*mm))));
        return t*front*mm;
    }
};
