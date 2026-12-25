// face_move.inl - what a vertex of the finished skin needs so that the face can blink, speak and smile. Included by face.h.
// The game's shader (shaders/common.hlsli, moveFace) already turns such numbers into movement; it reads three per vertex.
struct Move {
    Vec3 toShut = Vec3(0,0,0);                                           // metres from here to where the place is when the eye is shut; zero off the lids
    float upper = 0;                                                     // 1 upper lid, -1 lower lid
    float jaw = 0;                                                       // 0 stays with the skull .. 1 goes with the lower jaw
    float lip = 0;                                                       // 1 edge of the upper lip, -1 of the lower, fading to 0 at the border of the skin: lips drawn off the teeth
    float inside = 0;                                                    // 1 behind the lips
};
inline Move moveOf(const Form& f, const Vec3& w) {
    const Vec3 p = mir(w); Move m; const Eye& e = f.eye;
    // what the lid slides on: the ball with its cornea, and the wet corners
    auto ground = [&](const Vec3& r) { return std::min(e.bed(r), e.ball(r)); }; const float u = (p.x-e.en.x)/(e.ex.x-e.en.x), h = ground(p);
    if (u > -.05f && u < 1.05f && p.z > e.c.z - 3*mm && h < 7*mm && h > -3*mm) {
        auto on = [&](const Line& l) { const float t = saturate(u)*(l.size()-1); const int i = std::min((int)t, (int)l.size()-2); return lerpf(l[i].y, l[i+1].y, t-i); };
        const float hi = on(e.upper), lo = on(e.lower), sh = on(e.shut), fade = step01(-.05f, .03f, u)*(1 - step01(.97f, 1.05f, u)); const bool top = p.y > (hi+lo)*.5f;
        // the edge goes all the way, the skin above it less and less: it unrolls from under the fold
        const float away = top ? p.y - hi : lo - p.y, share = 1 - step01(0, (top ? 13.f : 6.f)*mm, away - .4f*mm), dy = ((sh - (top ? hi : lo)) + (top ? .03f : -.03f)*mm)*share*fade;
        // foot of the place on the ground, moved up or down and laid on the ground again
        auto n = [&](const Vec3& q) { return normalOf(ground, q, 3e-4f); }; auto lay = [&](Vec3 q) { for (int i = 0; i < 6; ++i) q = q - n(q)*ground(q); return q; }; 
        // keeps its height over the ball; a fold that hangs forward flattens as it is drawn out
        const float flat = top ? lerpf(1.f, .75f, share*step01(2.5f*mm, 5*mm, h)) : 1.f; Vec3 to = lay(p) + Vec3(0, dy, 0), q = p; for (int i = 0; i < 5; ++i) { const Vec3 b = lay(to); q = b + n(b)*(h*flat); to.y += p.y + dy - q.y; }      // laying slides it along the ball: aim until the height is right
        m.toShut = q - p; m.upper = top ? 1.f : -1.f;
    }
    const Mouth& o = f.mouth; if (p.y < o.sn.y + 4*mm && p.z > .010f) {
        const float x = std::min(p.x, o.ch.x), slit = o.slitY(x), y = p.y - slit, out = std::max(0.f, p.x - o.ch.x*.92f), b = lerpf(.15f*mm, 26*mm, step01(0, 34*mm, out));      // sharp between the lips, wide in the cheek
        m.jaw = 1 - step01(-b, b, y); m.inside = p.x < o.ch.x + 1*mm ? 1 - step01(o.sagZ(x) - 8*mm, o.sagZ(x) - 2*mm, p.z) : 0; if (std::fabs(y) > 14*mm) m.inside = 0;
        const float t = y > 0 ? o.upH(x) : o.loH(x); if (p.x < o.ch.x) m.lip = (y > 0 ? 1.f : -1.f)*(1 - step01(0, t + 5*mm, std::fabs(y)))*(1 - step01(.6f, 1.f, p.x/o.ch.x));
    }
    if (w.x < 0) m.toShut.x = -m.toShut.x; return m;
}
// The same for a body: nothing when it has no face.
inline Move moveOf(const Body& b, const Vec3& p) { const Form* f = formOf(b); return f ? moveOf(*f, p) : Move(); }
