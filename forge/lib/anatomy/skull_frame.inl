// skull_frame.inl - the ruler of the head. Included by landmarks.inl inside namespace anat. Owner: anat-skull.
//
// The skull is drawn in millimetres on a typical man: x from the midline, y above
// the Frankfurt plane (lower rim of the socket = upper rim of the ear canal,
// world y 1.673), z forward as in the world. A person comes out in two steps:
//   bend    this person's own proportions (Who::v, age), smooth shifts in millimetres,
//           each with its own place: forehead, sockets, cheekbones, jaw, chin, teeth;
//   toWorld the woman's frame: narrower, a shorter face, a slightly shorter vault.
// Bones, muscles, marks and the face of anat-face all go through the same ruler, so
// they cannot part. What differs in FORM (strength of the brow, turned out angle,
// thickness of bone) is written out where it is built: skull_bones.inl.
// Spreads (one standard deviation) and where they come from: docs/anatomy/skull.md.
struct HeadFrame {
    bool f; float sx, sz, up, down; Variation v; float old; bool typical;
    static constexpr float kY = 1.673f;
    explicit HeadFrame(bool female) : HeadFrame(typicalOf(female)) {}
    explicit HeadFrame(const Who& w) : f(w.female), sx(w.female ? .945f : 1.f), sz(w.female ? .99f : 1.f), up(w.female ? .965f : 1.f), down(w.female ? .93f : 1.f), v(w.v), old(clampf((w.age - 35)/40, 0, 1.4f)) {
        for (float* q : { &v.headLength, &v.headWidth, &v.headHeight, &v.forehead, &v.brow, &v.faceLength, &v.cheekWidth, &v.jawWidth, &v.jawAngle, &v.chin, &v.eyeSpacing, &v.socketHeight, &v.bite, &v.boneThick, &v.noseWidth, &v.noseBridge, &v.noseLength, &v.eyeTilt }) *q = clampf(*q, -2.5f, 2.5f);
        v.socketHeight = v.socketHeight + .5f*old; v.jawAngle -= .8f*old; v.bite -= .4f*old; v.noseWidth += .4f*old; for (float* q : { &v.socketHeight, &v.jawAngle, &v.bite, &v.noseWidth }) *q = clampf(*q, -2.5f, 2.5f);      // sockets open, the angle of the jaw opens, the tooth line sinks back with the years
        typical = !(old > 0 || v.headLength || v.headWidth || v.headHeight || v.forehead || v.faceLength || v.cheekWidth || v.jawWidth || v.jawAngle || v.chin || v.eyeSpacing || v.socketHeight || v.bite || v.noseWidth || v.noseBridge || v.noseLength || v.boneThick);
    }
    static Who typicalOf(bool female) { Who w; w.female = female; return w; }
    static float bump(float t) { t = std::max(0.f, 1 - t*t); return t*t; }                        // 1 in the middle, 0 from t = 1 on
    // Two numbers that do not follow each other made into a third that follows neither much; one spread again, never past 2.5
    static float third(float a, float b) { return clampf((a - b)*.7071f, -2.5f, 2.5f); }
    // How far this person's point lies from the typical one, millimetres.
    Vec3 shift(const Vec3& q) const {
        const float side = q.x < 0 ? -1.f : 1.f, x = std::fabs(q.x), y = q.y, z = q.z; Vec3 d(0,0,0);
        // breadth: vault and base, cheekbones, jaw; each rules its own storey
        const float base = 1 - sst(-25,15,z), vault = std::max(sst(-8,46,y), base*sst(-75,-30,y)), jaw = (1-vault)*(1 - sst(-56,-20,y)), cheek = 1 - vault - jaw;
        d.x += x*(vault*v.headWidth*.0355f + cheek*v.cheekWidth*.031f + jaw*v.jawWidth*.055f);
        // length: the face goes with the forehead, the joint of the jaw stays
        d.z += z*v.headLength*.034f;
        d.y += v.headHeight*5.0f*sst(18,125,y);
        d.z -= (v.headLength - v.headHeight)*1.5f*bump(std::hypot((y-38)/48, x/60))*(1 - sst(-70,-30,z));      // long low heads carry a bun behind
        const float front = sst(5,75,z);
        d.z += v.forehead*4.2f*front*sst(36,80,y)*(1 - .75f*sst(80,118,y)); d.y += v.forehead*1.4f*sst(-70,60,z)*sst(45,100,y);
        // outline from the front: corners of the vault high or rounded off, a broad or narrow brow, a square or pointed chin, cheekbones high or low.
        // No numbers of their own in Who::v: each is ruled by the difference of two that are there, so it does not follow either
        d.x += x*third(v.headWidth, v.headHeight)*.038f*bump((y-88)/50); d.x += x*third(v.forehead, v.jawWidth)*.040f*bump((y-42)/34)*sst(20,55,z);
        d.x += x*third(v.jawAngle, v.chin)*.105f*(1 - sst(-90,-66,y))*sst(36,70,z);
        d.y += third(v.cheekWidth, v.faceLength)*2.4f*bump(std::hypot((x-48)/26, std::hypot((y+10)/26, (z-70)/38)));
        // the face below the sockets: long or short; the ramus takes half of it, the base of the skull hardly any
        const float t = std::max(0.f, 8 - y), soft = t*t/(t + 12);
        d.y -= soft*v.faceLength*.062f*lerpf(.22f, 1.f, sst(-22,34,z));
        d.z += v.cheekWidth*1.6f*bump(std::hypot((x-48)/34, std::hypot((y+8)/30, (z-74)/40)));
        // the lower jaw: a square angle stands lower and further back; the chin
        const float g = bump(std::hypot((x-49)/45, std::hypot((y+63)/40, (z-8)/42))); d.y -= g*v.jawAngle*4.4f; d.z -= g*v.jawAngle*3.1f;
        // breadth of the ramus, height of the chin, length of the mastoid, breadth of the sockets: also made of two others
        d.z += third(v.boneThick, v.bite)*1.5f*clampf((z-14)/15,-1.3f,1.3f)*bump(std::hypot((y+38)/40, (z-14)/38))*sst(34,42,x);
        d.y -= third(v.bite, v.noseWidth)*2.6f*(1 - sst(-90,-66,y))*sst(20,62,z);
        d.y -= third(v.boneThick, v.eyeSpacing)*2.6f*(1 - sst(-27,-8,y))*bump(std::hypot((x-54)/20, (z+15)/22));
        const float c = (1 - sst(-92,-62,y))*sst(38,82,z); d.z += c*v.chin*2.9f; d.y -= c*v.chin*.8f;
        // teeth and the bone that bears them
        d.z += v.bite*2.3f*sst(-96,-62,y)*(1 - sst(-46,-12,y))*sst(30,84,z);
        d.y -= third(v.faceLength, v.noseLength)*2.1f*bump((y+53)/26)*sst(24,60,z);      // teeth nearer to the nose or to the chin
        // sockets: further apart, higher
        const float deep = sst(48,72,z); d.x += v.eyeSpacing*1.15f*sst(1,11,x)*(1 - sst(38,64,x))*deep*bump((y-17)/52);
        const float r = (y-17.5f)/30; d.y += v.socketHeight*2.4f*r*bump(r)*2.0f*bump((x-31)/36)*deep; const float s = (x-31)/34; d.x += third(v.noseBridge, v.socketHeight)*1.9f*s*bump(s)*2.0f*bump((y-17.5f)/40)*deep;
        // the nose opening and the nasal bones over it
        const float mid = sst(60,84,z); d.x += x*v.noseWidth*.070f*bump((y+12)/30)*(1 - sst(13,27,x))*mid; d.z += v.noseBridge*2.1f*bump(std::hypot(x/14, (y-12)/21))*mid;
        d.y -= v.noseLength*2.4f*bump((y+20)/26)*(1 - sst(14,32,x))*mid;
        if (old > 0) {
            // bone lost with the years: the edges that bear the teeth draw back from them, the socket opens at its upper inner and lower outer corner,
            // the face under it sinks back, the lower jaw thins in front of its angle
            const float fore = sst(24,50,z), body = bump(std::hypot((x-36)/22, std::hypot((y+82)/18, (z-52)/34)));
            d.y += old*(1.2f*bump((y+44)/10) - 1.6f*bump((y+63)/10))*fore;
            const float a = bump(std::hypot(x-16, y-35)/16)*deep, b = bump(std::hypot(x-45, y-2)/16)*deep; d.x += old*(-1.0f*a + 1.3f*b); d.y += old*(2.2f*a - 2.6f*b);
            d.z -= old*(1.8f*b + 2.9f*bump(std::hypot((x-20)/24, (y+20)/24))*mid);
            d.x -= old*1.6f*body; d.z -= old*.8f*body;
        }
        d.x *= side; return d;
    }
    float xScale(float mm) const { return f ? lerpf(.895f, sx, sst(-78, -12, mm)) : 1.f; }      // her face narrows more towards the chin
    float yScale(float mm) const { return lerpf(down, up, sst(-40, 40, mm)); }
    Vec3 toWorld(const Vec3& q0) const { const Vec3 q = typical ? q0 : q0 + shift(q0); return Vec3(q.x*xScale(q.y), q.y*yScale(q.y), q.z*sz)*.001f + Vec3(0,kY,0); }
    // back again: both steps change slowly, so a few rounds land within a hundredth of a millimetre
    Vec3 toHead(const Vec3& p) const {
        const float y = (p.y - kY)*1000; float a = y; if (f) for (int i = 0; i < 4; ++i) a = y/yScale(a);
        const Vec3 w(p.x*1000/xScale(a), a, p.z*1000/sz); if (typical) return w;
        Vec3 q = w; for (int i = 0; i < 14; ++i) { const Vec3 n = w - shift(q), e = n - q; q = n; if (dot(e,e) < 4e-4f) break; } return q;
    }
    // a distance in head millimetres as metres, rather too short than too long
    float dist(float mm) const { return mm*.001f*(f ? .90f : 1.f)*(typical ? 1.f : .93f); }
};
