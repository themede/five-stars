// skull_frame.inl - the ruler of the head. Included by landmarks.inl inside namespace anat. Owner: anat-skull.
//
// The skull is drawn in millimetres on a man: x from the midline, y above the
// Frankfurt plane (lower rim of the socket = upper rim of the ear canal,
// world y 1.673), z forward as in the world. A woman is drawn on the same
// ruler and then taken through toWorld: narrower, a shorter face, a slightly
// shorter vault. What differs in FORM (brow, forehead, jaw angle, chin) is
// written out where it is built, not here.
struct HeadFrame {
    bool f; float sx, sz, up, down;
    static constexpr float kY = 1.673f;
    explicit HeadFrame(bool female) : f(female), sx(female ? .945f : 1.f), sz(female ? .978f : 1.f), up(female ? .965f : 1.f), down(female ? .93f : 1.f) {}
    float yScale(float mm) const { return lerpf(down, up, sst(-40, 40, mm)); }
    Vec3 toWorld(const Vec3& q) const { return Vec3(q.x*sx, q.y*yScale(q.y), q.z*sz)*.001f + Vec3(0,kY,0); }
    // back again: the scale changes slowly, three rounds land within a micron
    Vec3 toHead(const Vec3& p) const {
        const float y = (p.y - kY)*1000; float q = y; if (f) for (int i = 0; i < 4; ++i) q = y/yScale(q);
        return Vec3(p.x*1000/sx, q, p.z*1000/sz);
    }
    // a distance in head millimetres as metres, never too long
    float dist(float mm) const { return mm*.001f*(f ? .94f : 1.f); }
    float mf(float man, float woman) const { return f ? woman : man; }
};
