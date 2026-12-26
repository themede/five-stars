// face_pose.inl - the face in motion: where a point of skin, tooth or eyeball goes for a FacePose of the game. Included by face.h.
//
// Mover  built once for a finished body (after skull::muscles and soft). posed() works on points of the bind pose, before uneven();
//        the difference to the point is what a vertex moves by, so one numbering of points serves every expression.
// mood   named expressions as weights; the driver (FaceMotion.h) may ease between them or mix them.
// What each weight does and which muscle pulls: docs/anatomy/face.md, section "The face that moves".
struct Pose : pm::FacePose {                                             // part below 0: lips pressed together
    float stretch = 0;                                                   // corners drawn sideways, lips flat on the teeth: fear, pain
    float flare = 0;                                                     // nostrils wide
    float chin = 0;                                                      // chin pushed up under the lower lip
};
inline const char* const* moods() { static const char* n[] = { "rest", "blink", "down", "up", "aside", "open", "wide", "oh", "smile", "laugh", "anger", "fear", "pain", "effort", "surprise", "sad", nullptr }; return n; }
inline Pose mood(const std::string& n) {
    Pose p; auto lids = [&](float s) { p.shut[0] = p.shut[1] = s; };
    if (n == "blink") lids(1); else if (n == "down") p.pitch = -.42f; else if (n == "up") p.pitch = .34f; else if (n == "aside") p.yaw = .50f;
    else if (n == "open") p.jaw = .45f; else if (n == "wide") p.jaw = 1; else if (n == "oh") { p.jaw = .40f; p.round = .9f; }
    else if (n == "smile") { p.smile = .8f; p.part = .15f; p.squint = .35f; } else if (n == "laugh") { p.smile = 1; p.jaw = .42f; p.part = .55f; p.squint = .75f; p.browOut = .15f; }
    else if (n == "anger") { p.frown = 1; p.squint = .35f; p.part = -.8f; p.flare = .8f; p.sneer = .25f; p.smile = -.25f; p.chin = .3f; }
    else if (n == "fear") { p.browIn = 1; p.browOut = .45f; p.frown = .45f; p.squint = -.9f; p.stretch = .85f; p.jaw = .22f; p.part = .35f; p.smile = -.15f; p.flare = .3f; }
    else if (n == "pain") { p.browIn = .35f; p.frown = .85f; p.squint = 1; lids(.45f); p.sneer = .75f; p.part = .8f; p.stretch = .5f; p.jaw = .20f; p.smile = -.1f; }
    else if (n == "effort") { p.frown = .75f; p.squint = .65f; p.sneer = .35f; p.part = .7f; p.stretch = .6f; p.jaw = .03f; p.flare = .7f; p.chin = .4f; }
    else if (n == "surprise") { p.browIn = p.browOut = 1; p.squint = -.8f; p.jaw = .42f; p.round = .15f; }
    else if (n == "sad") { p.browIn = .9f; p.frown = .3f; p.smile = -.75f; p.squint = .12f; p.chin = .7f; p.pitch = -.12f; p.part = -.15f; }
    return p;
}
struct Mover {
    enum Kind { Skin, Skull, Jaw, Tongue, Ball, Wet };                           // upper teeth and gum: Skull; lower ones: Jaw; eyeball and iris: Ball; tear line and caruncle: Wet
    const Form* f; Vec3 hinge, chin, brow, inner, root, wing, lipUp, lipLow, corner, cheek, dSmile, dDown, dSide, dWing, dLow, dBrow, dFrown; float gumUp, gumLow; std::shared_ptr<Field> hard[2]; Vec3 lo[2], hi[2];
    explicit Mover(const Body& b) : f(formOf(b)) {
        auto from = [&](const char* m) { return b.at((std::string("pull_") + m + "_from").c_str()); }; auto to = [&](const char* m) { return b.at((std::string("pull_") + m + "_to").c_str()); };
        auto dir = [&](const char* m) { return normalize(from(m) - to(m)); };
        hinge = b.at("jaw_condyle"); chin = b.at("chin"); brow = to("frontalis"); inner = to("corrugator"); root = to("procerus"); wing = f->nose.al; corner = f->mouth.ch; lipUp = to("levator_labii"); lipLow = to("depressor_labii");
        cheek = lerp(from("zygomaticus_major"), corner, .42f) + Vec3(0, .002f, .012f);
        dSmile = dir("zygomaticus_major"); dDown = dir("depressor_anguli"); dSide = normalize(dir("buccinator") + Vec3(.55f,0,0)); dWing = dir("levator_labii"); dLow = dir("depressor_labii"); dBrow = dir("frontalis"); dFrown = dir("corrugator");
        for (int k = 0; k < 2; ++k) { std::vector<Field> v; lo[k] = Vec3(1e9f,1e9f,1e9f); hi[k] = lo[k]*-1.f; for (const Part& p : b.parts) if (p.name == (k ? "gum_lower" : "gum_upper") || p.name == (k ? "teeth_lower" : "teeth_upper")) { v.push_back(p.f); lo[k] = minV(lo[k], p.lo); hi[k] = maxV(hi[k], p.hi); } hard[k] = std::make_shared<Field>([v](const Vec3& p) { float d = 1; for (auto& q : v) d = std::min(d, q(p)); return d; }); }
        gumUp = 17*mm; gumLow = 17*mm;
    }
    static float bell(const Vec3& d, float r) { return std::exp(-lengthSq(d)/(r*r)); }
    // The jaw: a turn about the hinges, which glide forward and down on the way.
    Vec3 jaw(const Vec3& p, float k, const Pose& e) const { const float a = .30f*e.jaw*k, c = std::cos(a), s = std::sin(a); const Vec3 d = p - hinge; return hinge + Vec3(d.x, d.y*c - d.z*s, d.y*s + d.z*c) + Vec3(0, -.0025f, .0050f)*(e.jaw*k); }
    Vec3 jawBack(const Vec3& p, float k, const Pose& e) const { const float a = -.30f*e.jaw*k, c = std::cos(a), s = std::sin(a); const Vec3 d = p - hinge - Vec3(0, -.0025f, .0050f)*(e.jaw*k); return hinge + Vec3(d.x, d.y*c - d.z*s, d.y*s + d.z*c); }
    Vec3 gaze(const Vec3& d, const Pose& e, float side, float way = 1) const { const float y = (e.yaw - side*e.converge), x = -e.pitch; const float cy = std::cos(y), sy = std::sin(y)*way, cx = std::cos(x), sx = std::sin(x)*way;
        auto X = [&](const Vec3& q) { return Vec3(q.x, q.y*cx - q.z*sx, q.y*sx + q.z*cx); }; auto Y = [&](const Vec3& q) { return Vec3(q.x*cy + q.z*sy, q.y, -q.x*sy + q.z*cy); }; return way > 0 ? Y(X(d)) : X(Y(d)); }
    // Lids: the edge slides on the ball, the skin above and below less and less. Works in the mirrored half.
    Vec3 lids(const Vec3& p, const Pose& e, float side) const {
        const Eye& E = f->eye; const float shut = saturate(e.shut[side > 0 ? 0 : 1]), u = (p.x-E.en.x)/(E.ex.x-E.en.x); auto still = [&](const Vec3& r) { return std::min(E.bed(r), E.ball(r)); };
        const float h = still(p); if (u < -.05f || u > 1.05f || p.z < E.c.z - 3*mm || h > 7*mm || h < -3*mm || std::fabs(p.y - E.c.y) > 22*mm) return p;
        auto on = [&](const Line& l) { const float t = saturate(u)*(l.size()-1); const int i = std::min((int)t, (int)l.size()-2); return lerpf(l[i].y, l[i+1].y, t-i); };
        const float hi = on(E.upper), lo_ = on(E.lower), sh = on(E.shut), open = hi - lo_, fade = step01(-.05f, .03f, u)*(1 - step01(.97f, 1.05f, u)), mid = std::sin(kPi*saturate(u)); const bool top = p.y > (hi+lo_)*.5f;
        // the lids follow the eye up and down; squinting raises the lower lid more than it lowers the upper
        const float rise = 12*mm*std::sin(e.pitch), sq_ = std::max(0.f, e.squint), wide = std::max(0.f, -e.squint);
        const float yu = std::max(lerpf(hi + (.80f*rise - 1.6f*mm*sq_ + 1.5f*mm*wide)*mid, sh, shut), sh), yl = lerpf(lo_ + ((rise > 0 ? .25f : .40f)*rise + 2.1f*mm*sq_ - .4f*mm*wide)*mid, sh, shut), over = .9f*mm*shut*step01(.7f, 1.f, shut)*step01(.0f, .12f, u)*(1 - step01(.90f, 1.f, u)), y1 = top ? std::max(yu, yl + .02f*mm) - over : yl + over*.55f;
        const float away = top ? p.y - hi : lo_ - p.y, share = 1 - step01(0, (top ? 13.f : 9.f)*mm, away - .4f*mm), dy = (y1 - (top ? hi : lo_) + (top ? .03f : -.03f)*mm*shut)*share*fade; if (std::fabs(dy) < 1e-6f && std::fabs(e.yaw) + std::fabs(e.pitch) < 1e-4f) return p;
        const Vec3 c = E.c; auto turned = [&](const Vec3& r) { return std::min(E.bed(r), E.ball(c + gaze(mirX(r - c, side), e, side, -1))); };       // the cornea pushes the lid out where it looks
        auto n = [&](const Vec3& q) { return normalOf(turned, q, 3e-4f); }; auto lay = [&](Vec3 q) { for (int i = 0; i < 6; ++i) q = q - n(q)*turned(q); return q; };
        const float closing = saturate(-dy*(top ? 1 : 0)/std::max(1e-4f, open)), flat = top ? lerpf(1.f, .75f, closing*share*step01(2.5f*mm, 5*mm, h)) : 1.f; Vec3 to = p + Vec3(0, dy, 0), q = p; for (int i = 0; i < 5; ++i) { const Vec3 b = lay(to); q = b + n(b)*(h*flat); to.y += p.y + dy - q.y; }
        const float w = fade*(1 - step01(5*mm, 7*mm, h))*(1 - step01((top ? 13.f : 9.f)*mm, (top ? 17.f : 12.f)*mm, away)); return lerp(p, q, w);
    }
    static Vec3 mirX(const Vec3& d, float side) { return Vec3(d.x*side, d.y, d.z); }
    // The lining of the mouth. The mesh holds a small flat pocket behind the slit; here it becomes the space between lips, cheeks and
    // teeth, and further in it holds teeth, gums and tongue. Shut, nothing of it shows.
    Vec3 lining(const Vec3& p, float sgn) const {
        const Mouth& M = f->mouth; const float x = std::min(p.x, M.ch.x), back = M.sagZ(x) - p.z, y = p.y - M.slitY(x); if (back < .6f*mm || p.x > M.ch.x + .8f*mm || std::fabs(y) > 12*mm || std::fabs(y) > .3f*mm + 1.6f*back) return p;
        const float v = clampf(sgn*std::fabs(y)/(9*mm), -1, 1), deep = back/mm; const float d1 = deep < 6 ? deep*.72f : deep < 12 ? lerpf(4.3f, 6.0f, (deep-6)/6) : lerpf(6.0f, 54.f, saturate((deep-12)/21)) + std::max(0.f, deep-33)*.6f;
        const float grow = step01(2, 11, deep), tall = lerpf(1.f, sgn > 0 ? gumUp/(9*mm) : gumLow/(9*mm), grow), across = lerpf(1.f, 33*mm/M.ch.x, step01(14, 27, deep));      // widens only behind the corner, where the cheek is thick
        return Vec3(p.x*across, M.slitY(x) + y*tall, M.sagZ(x)*0 + (M.sagZ(x) - d1*mm) - .6f*mm*grow*std::fabs(v)*5*step01(12,6,deep)); }
    // Out of the teeth and gums, wherever the jaw has taken them.
    Vec3 keepOff(Vec3 q, const Pose& e, float gap) const {
        for (int it = 0; it < 6; ++it) { bool hit = false; for (int k = 0; k < 2; ++k) { const Vec3 r = k ? jawBack(q, 1, e) : q; if (r.x > hi[k].x || r.y < lo[k].y || r.y > hi[k].y || r.z < lo[k].z || r.z > hi[k].z) continue; const float d = (*hard[k])(r); if (d > gap) continue; hit = true;
                Vec3 n = normalOf(*hard[k], r, 4e-4f); n = normalizeSafe(Vec3(n.x, n.y*.15f, std::max(n.z, .05f)), Vec3(0,0,1)); q = q + n*std::min(gap - d, 2.5f*mm); } if (!hit) break; } return q; }
    // n: normal of the skin at rest. Near the slit it tells the upper lip (faces down) from the lower one better than the place does,
    // because the mesh cuts the corners of the wavy line between the lips.
    Vec3 posed(const Vec3& w, const Pose& e, Kind kind = Skin, const Vec3* n = nullptr) const {
        const float side = w.x < 0 ? -1.f : 1.f; if (kind == Skull) return w; if (kind == Jaw) return jaw(w, 1, e);
        if (kind == Tongue) { const float low = f->mouth.edgeY - 14*mm, k = saturate(e.jaw*1.6f); return jaw(Vec3(w.x*(1 + .06f*k), low + (w.y - low)*(w.y > low ? 1 - .42f*k : 1.f), w.z - 2*mm*k), 1, e); }      // it lies down as the mouth opens
        Vec3 p = mir(w); const Eye& E = f->eye; const Mouth& M = f->mouth;
        if (kind == Ball) { const Vec3 d = gaze(mirX(p - E.c, side), e, side); return mirX(E.c, side) + d; }
        if (kind == Wet) return w; if (p.y < chin.y - 75*mm || p.y > brow.y + 85*mm || p.z < hinge.z - 10*mm) return w;
        Vec3 q = lids(p, e, side); const float held = 1 - step01(3*mm, 15*mm, E.nearby(p) ? E.zone(p.x, p.y) : 20*mm);             // skin on the eyeball does not follow brow or cheek
        const float x = std::min(p.x, M.ch.x), t = p.x/M.ch.x, slit = M.slitY(x), y0 = p.y - slit, y = n && std::fabs(y0) < 1.8f*mm && p.x < M.ch.x + 1*mm && std::fabs(n->y) > .15f && p.z > M.sagZ(x) - 45*mm ? (n->y < 0 ? 1.f : -1.f)*std::max(.02f*mm, std::fabs(y0)) : y0, back = M.sagZ(x) - p.z; const bool in = p.x < M.ch.x + 1*mm && back > .5f*mm && std::fabs(y) < std::min(12*mm, .3f*mm + 1.6f*back);
        if (in) q = lining(p, y > 0 ? 1.f : -1.f); const float deep = in ? step01(2*mm, 10*mm, back) : 0, front = step01(.030f, .060f, p.z)*(1 - deep);

        // ---- pulled by the muscles: each draws its end towards its origin, less and less around it
        Vec3 m(0,0,0); const Vec3 dc = p - corner; const float at = bell(Vec3(dc.x, dc.y, dc.z*.5f), 14*mm), up = std::max(0.f, e.smile), down = std::max(0.f, -e.smile), band = std::exp(-sq(y/(15*mm)))*(1 - step01(1.0f, 1.9f, t));
        m += dSmile*(at*up*10.5f*mm) + dDown*(at*down*6.5f*mm) + dSide*(at*e.stretch*5.5f*mm); m.x += q.x*band*(.10f*up + .10f*e.stretch - .34f*e.round)*(1 - at*.6f); m.z += band*(e.round*6.0f*(1 - .45f*saturate(t*t)) - 1.0f*up - 1.6f*e.stretch)*mm;
        const float ch_ = bell(Vec3((p.x-cheek.x)*.9f, p.y-cheek.y, (p.z-cheek.z)*.6f), 17*mm), sq_ = std::max(0.f, e.squint); m += (Vec3(.10f, .80f, .58f)*(up*6.2f*mm) + Vec3(0, .85f, .35f)*(sq_*2.0f*mm))*(ch_*(1 - held));
        // the fold from the wing of the nose to outside the corner deepens where the cheek is pushed against the lip
        { const Vec3 a = wing + Vec3(3,1,0)*mm, c = corner + Vec3(8,-3,0)*mm, d = c - a; const float s = clampf(((p.x-a.x)*d.x + (p.y-a.y)*d.y)/(d.x*d.x+d.y*d.y), 0, 1); const float r = std::sqrt(sq(p.x-a.x-d.x*s) + sq(p.y-a.y-d.y*s)); m.z -= (1.5f*up + .9f*e.sneer + .6f*e.stretch)*mm*std::exp(-sq(r/(3.4f*mm))); }
        const float wg = bell(Vec3(p.x-wing.x, p.y-wing.y-2*mm, (p.z-wing.z)*.6f), 9*mm), lu = bell(p - lipUp, 13*mm); m += dWing*((wg*3.0f + lu*3.6f)*e.sneer*mm); m.x += wg*e.flare*1.9f*mm; m.z -= .7f*mm*e.sneer*bell(Vec3(p.x-6*mm, p.y-root.y+4*mm, 0), 7*mm)*std::sin(p.y*1500);
        // lips off the teeth, or pressed together and rolled in
        const float hu = M.upH(x), hl = M.loH(x), lip = (1 - step01(0, (y > 0 ? hu : hl) + 9*mm, std::fabs(y)))*(1 - step01(.75f, 1.08f, t)), off = std::max(0.f, e.part) + .18f*up, press = std::max(0.f, -e.part);
        m += (y > 0 ? Vec3(0, 3.6f, .2f) : dLow*3.8f)*(lip*off*mm); m.y -= y*.38f*press*lip; m.z -= 1.7f*mm*press*lip; { const float cb = bell(Vec3(p.x*.6f, p.y - chin.y - 16*mm, 0), 13*mm); m += Vec3(0, 3.0f, .8f)*(cb*e.chin*mm); if (y < 0) m += Vec3(0, .9f, .9f)*(lip*e.chin*mm); }
        // brows
        const float dy = p.y - brow.y, tall = dy > 0 ? dy/(30*mm) : dy/(13*mm), row = std::exp(-tall*tall)*step01(.030f, .060f, p.z), in_ = std::exp(-sq((p.x-15*mm)/(14*mm)))*row, out = std::exp(-sq((p.x-43*mm)/(17*mm)))*row, free_ = 1 - .85f*held;
        m += dBrow*((in_*e.browIn*8.5f + out*e.browOut*8.0f)*mm*free_); m += Vec3(dFrown.x*step01(0, 11*mm, p.x), -.75f, .10f)*(in_*e.frown*5.6f*mm*free_); m.y -= out*e.frown*1.5f*mm*free_; m.y -= bell(Vec3(p.x, p.y-root.y-6*mm, 0), 11*mm)*e.frown*2.0f*mm;
        if (e.frown > 0) m.z += e.frown*mm*std::exp(-sq((p.y-brow.y)/(9*mm)))*front*(1.7f*std::exp(-sq((p.x-7.5f*mm)/(3.4f*mm))) - 1.6f*std::exp(-sq((p.x-3.6f*mm)/(1.9f*mm))));       // the two upright folds
        q += m*(step01(.020f, .050f, p.z)*(1 - deep));

        // ---- the jaw: the slit opens as an oval, the corner goes half way, the cheek follows, the throat gives way
        const float outer = std::max(0.f, p.x - M.ch.x*.92f), b = lerpf(.15f*mm, 27*mm, step01(0, 34*mm, outer)); const float wide_ = 1 - step01(-b, b, y), oval = .46f*std::pow(saturate(t), 2.6f), lips = y > 0 ? oval*(1 - step01(3*mm, 22*mm, y)) : lerpf(1 - .54f/.46f*oval, 1.f, step01(3*mm, 20*mm, -y)); float k = lerpf(lips, wide_, step01(1.0f, 1.6f, t));
        k *= lerpf(step01(hinge.z - 4*mm, hinge.z + 52*mm, p.z), 1, deep)*step01(chin.y - 62*mm, chin.y - 6*mm, p.y);
        const Vec3 j = jaw(q, k, e); q = j; if (e.jaw > 0) { const float cb = bell(Vec3(dc.x - 6*mm, dc.y, dc.z*.4f), 20*mm)*(1 - deep); q.x -= 3.6f*mm*e.jaw*cb; q.z -= 1.0f*mm*e.jaw*cb; }
        if (in || (std::fabs(y) < 16*mm && p.x < M.ch.x + 6*mm && p.z > corner.z - 12*mm)) q = keepOff(q, e, in ? (back < 12.5f*mm ? .5f*mm : -1) : 1.4f*mm*step01(0, .3f, e.jaw + e.stretch + up + std::fabs(e.part)));
        if (p.x < 1e-6f) q.x = 0; return Vec3(q.x*side, q.y, q.z);
    }
    // What a vertex moves by, for a list of points: the stored shape of one expression.
    std::vector<Vec3> shape(const std::vector<Vec3>& pts, const Pose& e) const { std::vector<Vec3> o(pts.size()); for (size_t i = 0; i < pts.size(); ++i) o[i] = posed(pts[i], e) - pts[i]; return o; }
};
