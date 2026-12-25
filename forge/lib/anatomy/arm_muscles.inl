// arm_muscles.inl - muscles and tendons from the shoulder blade to the fingertips. Included by arm.h.
// B(x,y,z) is a point on a bone, M(x,y,z) a point in the flesh: both grow outwards
// from the axis of the limb, each at its own rate. Neighbours overlap under the
// surface on purpose, so there is no hole between them; giveMuscle cuts them clear of the bones.
struct Flesh {                                                                                                     // one head or slip, in the man's sizes
    const Size& z; std::vector<Sec> k; std::vector<char> soft; Vec3 w = Vec3(1,0,0);
    explicit Flesh(const Size& s, Vec3 wide = Vec3(1,0,0)) : z(s), w(wide) {}
    Flesh& turn(float deg) { w = Vec3(std::cos(deg*DEG2RAD), 0, std::sin(deg*DEG2RAD)); return *this; }            // for what runs down the limb: 0 wide across, 90 wide front to back
    Flesh& wide(Vec3 d) { w = d; return *this; }
    Flesh& on(Vec3 p, float a, float b) { return put(p, a*z.bone, b*z.bone, false); }               // at a bone, a point of this person
    // Flesh swells more in depth than in breadth: a big belly is a round one.
    float across(float y) const { const float g = z.amp(z.group, y); return g > 1 ? std::pow(g, .90f) : g; }
    float deep(float y) const { const float g = z.amp(z.group, y); return g > 1 ? std::pow(g, 1.20f) : g; }
    Flesh& put(Vec3 p, float a, float b, bool belly) { k.push_back({ p, a, b, w }); soft.push_back(belly); return *this; }
    Flesh& grown(Vec3 p, float a, float b) { return put(p, a*z.bone*across(p.y), b*z.bone*deep(p.y), true); }     // a belly at a point of a bone
    Flesh& bone(float x, float y, float d, float a, float b) { return on(z.B(x,y,d), a, b); }
    Flesh& meat(float x, float y, float d, float a, float b) { return put(z.M(x,y,d), a*z.meat*across(y), b*z.meat*deep(y), true); }
    Flesh& over(Vec3 skinOfBone, Vec3 out, float a, float b, float lift = .8f) { const float t = b*z.meat*deep(skinOfBone.y); return put(skinOfBone + normalize(out)*(t*lift), a*z.meat*across(skinOfBone.y), t, true); }   // lying on a bone, thickness b
    operator Tube() const { return Tube(z.tense() > 0 ? pulled(z.tense()) : k, 12); }
    // A working belly draws together along its own line, a fifth of its length at full pull, and thickens
    // until it holds the volume it had. Its ends stay on the bones, so more of the tendon shows.
    std::vector<Sec> pulled(float t) const {
        const int n = (int)k.size(); std::vector<Sec> o = k; float c = 0, m = 0, top = 0; int bellies = 0; std::vector<float> at(1, 0.f);
        auto g = [](const std::vector<Sec>& s, int i) -> const Sec& { return s[std::clamp(i, 0, (int)s.size()-1)]; };
        auto cr = [&](const std::vector<Sec>& s, int i, float u) { const Sec &A = g(s,i-1), &B = g(s,i), &C = g(s,i+1), &D = g(s,i+2); auto q = [u](float x, float y, float d, float e) { return Loft::cr(x,y,d,e,u); };
            return Sec{ Vec3(q(A.p.x,B.p.x,C.p.x,D.p.x), q(A.p.y,B.p.y,C.p.y,D.p.y), q(A.p.z,B.p.z,C.p.z,D.p.z)), std::max(3e-4f, q(A.a,B.a,C.a,D.a)), std::max(3e-4f, q(A.b,B.b,C.b,D.b)), lerp(B.wide, C.wide, u) }; };
        auto volume = [&](const std::vector<Sec>& s) { float v = 0; Sec last = s[0]; for (int i = 0; i + 1 < n; ++i) for (int j = 1; j <= 8; ++j) { const Sec q = cr(s, i, j/8.f); v += length(q.p - last.p)*.5f*(q.a*q.b + last.a*last.b); last = q; } return v; };
        for (int i = 1; i < n; ++i) at.push_back(at.back() + length(k[i].p - k[i-1].p));
        for (int i = 0; i < n; ++i) if (soft[i]) { const float s = k[i].a*k[i].b; c += at[i]*s; m += s; top = std::max(top, s); ++bellies; }
        if (bellies < 2) return o; c /= m; const float was = volume(k);
        for (int i = 0; i < n; ++i) if (soft[i]) { const float x = c + (at[i] - c)*(1 - .20f*t); int j = 0; while (j + 2 < n && at[j+1] < x) ++j; const Sec q = cr(k, j, saturate((x - at[j])/std::max(1e-5f, at[j+1] - at[j]))); const float s = std::pow(k[i].a*k[i].b/top, .25f*t); o[i].p = q.p; o[i].wide = q.wide; o[i].a = k[i].a*s; o[i].b = k[i].b*s; }
        for (int r = 0; r < 5; ++r) { const float f = std::sqrt(was/volume(o)); for (int i = 0; i < n; ++i) if (soft[i]) { o[i].a *= f; o[i].b *= f; } }
        return o; }
};
// A long thin tendon goes in as several short parts: a grid over one box round a bent finger is coarser than the tendon.
inline void giveChain(Body& b, const std::string& n, const int bone[2], const std::vector<Sec>& k, const std::vector<int>& ends) {
    int from = 0, part = 0; for (int to : ends) { Shape s; s.add(Tube(std::vector<Sec>(k.begin() + from, k.begin() + to + 1))); s.give(b, n + "_tendon" + (part ? "_" + std::to_string(part) : ""), Layer::Tendon, bone); from = to; ++part; }
}
inline void giveTendon(Body& b, const std::string& n, const int bone[2], const Shape& s) { s.give(b, n + "_tendon", Layer::Tendon, bone); }

inline void shoulderMuscles(Body& b, const Size& z) {
    const Blade q(b); const Vec3 j = b.at("j_shoulder"), ac = b.at("acromion"), cl = b.at("sc_joint"), ce = b.at("ac_joint"), tub = b.at("deltoid_tuberosity"); const int* up = b.rig.upperarm; const float k = z.bone;
    {   // deltoid: eleven slips in three heads; from the outer third of the collarbone, round the acromion, along the spine of the blade
        struct Slip { Vec3 from, line; float turn, wide, thick; int head; }; const Vec3 bend = ac + Vec3(-.002f,-.001f,-.032f), c0 = normalize(ce - cl), s0 = normalize(q.at(66,137,32) - q.at(30,126,17));
        const Slip s[11] = { { lerp(cl,ce,.71f) + Vec3(0,-.002f,.007f), c0, -46, .0098f, .0080f, 0 }, { lerp(cl,ce,.82f) + Vec3(0,-.002f,.008f), c0, -24, .0105f, .0090f, 0 }, { lerp(cl,ce,.97f) + Vec3(.003f,-.002f,.009f), c0, 0, .0110f, .0086f, 0 },
                             { ac + Vec3(-.002f,0,.012f), Vec3(.5f,0,-.85f), 28, .0115f, .0106f, 1 }, { ac + Vec3(.003f,0,-.002f), Vec3(.1f,0,-1), 60, .0120f, .0114f, 1 }, { ac + Vec3(.003f,0,-.018f), Vec3(-.1f,0,-1), 92, .0120f, .0108f, 1 },
                             { bend, Vec3(-.6f,0,-.8f), 120, .0115f, .0088f, 2 }, { lerp(bend, q.at(70,132,30), .5f) + Vec3(0,-.002f,0), s0, 132, .0115f, .0086f, 2 }, { q.at(70,132,30), s0, 146, .0110f, .0082f, 2 }, { q.at(53,125.5f,23), s0, 163, .0105f, .0070f, 2 }, { q.at(35,120.5f,15), s0, 180, .0095f, .0055f, 2 } };
        const float big = std::max(0.f, z.grow(kShoulderMuscles) - 1), root = .0040f*(1 + .55f*big), end = 1 - .20f*std::min(1.f, big/.8f);      // a trained one rises from its bones and ends between its neighbours, it is no cap
        Shape m; for (int i = 0; i < 11; ++i) {
            const Slip& f = s[i]; const float t = f.turn*DEG2RAD; const Vec3 out(std::sin(t), 0, std::cos(t)), tan(std::cos(t), 0, -std::sin(t)); const bool joined = i && s[i-1].head == f.head;
            const float r = f.head == 1 ? .0292f : .0268f; const Vec3 c = j + Vec3(.002f,0,0);
            Flesh g(z, f.line); g.on(f.from + Vec3(0,-.0030f,0), f.wide, root).wide(tan);
            g.over(c + out*(r*k) + Vec3(0,.004f,0), out, f.wide, f.thick*.92f, 1.0f).over(c + out*(r*.96f*k) + Vec3(0,-.028f,0), out, f.wide, f.thick*1.10f, .95f);
            g.over(Vec3(.182f,j.y-.075f,0) + out*(.017f*k*z.push(j.y-.075f)), out, f.wide*.80f*end, f.thick*1.02f*end, .80f).over(Vec3(.183f,j.y-.105f,.001f) + out*(.0120f*k*z.push(j.y-.105f)), out, f.wide*.50f, f.thick*.70f, .55f).on(tub + Vec3(.003f,-.010f,0) + out*.003f, .0045f, .0032f);
            m.add(g, joined ? .0060f : .0030f); }
        giveMuscle(b, "deltoid", up, m);
    }
    const Vec3 great = z.B(.1960f, j.y+.012f, -.004f), N = q.n;
    {   // it fills its hollow and can only grow up and back out of it: outwards on all sides it would come through the thin blade
      Shape m; const Flesh s(z); const float more = .60f*std::max(0.f, s.deep(j.y) - 1), broad = .60f*std::max(0.f, s.across(j.y) - 1); m.add(Flesh(z, q.v).on(q.at(4,137 + 4*k*broad,6 + 4*k*more), .0100f*(1 + .4f*broad), .0040f*(1 + more)).on(q.at(32,136 + 12*k*broad,11 + 8.5f*k*more), .0120f*(1 + broad), .0085f*(1 + more)).on(q.at(62,139 + 6*k*broad,13 + 5*k*more), .0085f*(1 + .7f*broad), .0080f*(1 + .6f*more))
                     .wide(Vec3(0,0,1)).on(j + Vec3(-.008f,.0275f*k,-.006f), .0085f, .0046f).on(great, .0070f, .0046f)); giveMuscle(b, "supraspinatus", up, m); }
    { Shape m; for (int i = 0; i < 7; ++i) { const float t = i/6.f;                                                 // a fan that gathers behind the head
          m.add(Flesh(z, q.v).on(q.at(lerpf(0,10,t), lerpf(110,28,t), 5), .0095f, .0046f).over(q.at(lerpf(38,40,t), lerpf(114,62,t), 7), N, .0095f, .0072f, .7f).over(q.at(lerpf(72,76,t), lerpf(120,104,t), 6), N, .0095f, .0065f, .8f)
                .on(j + Vec3(.002f, lerpf(.010f,-.006f,t), -.0275f*k), .0070f, .0046f).on(z.B(.1980f, j.y+lerpf(.010f,-.002f,t), -.0165f), .0055f, .0046f), .0046f); } giveMuscle(b, "infraspinatus", up, m); }
    { Shape m; m.add(Flesh(z, q.v).on(q.at(46,50,7), .0070f, .0060f).over(q.at(76,92,5), N, .0100f, .0068f).on(j + Vec3(-.002f,-.020f,-.0265f*k), .0070f, .0045f).on(z.B(.1955f,j.y-.018f,-.0160f), .0055f, .0046f)); giveMuscle(b, "teres_minor", up, m); }
    { Shape m; m.add(Flesh(z, q.v).on(q.at(12,12,7), .0115f, .0062f).over(q.at(40,42,5), N, .0135f, .0100f, .7f).grown(q.at(80,72,2), .0125f, .0095f).wide(Vec3(0,1,0)).on(z.B(.1600f,j.y-.062f,-.004f), .0130f, .0050f).on(z.B(.1745f,j.y-.062f,.0085f), .0140f, .0022f)); giveMuscle(b, "teres_major", up, m); }
    { Shape m; for (int i = 0; i < 7; ++i) { const float t = i/6.f;                                                 // on the hollow side, between blade and ribs
          m.add(Flesh(z, q.v).on(q.at(lerpf(1,8,t), lerpf(134,18,t), -4), .0105f, .0046f).on(q.at(lerpf(44,42,t), lerpf(128,66,t), -3), .0110f, .0058f).on(q.at(lerpf(80,78,t), lerpf(128,108,t), -6), .0095f, .0070f)
                .on(j + Vec3(-.012f*k, lerpf(.004f,-.018f,t), .0255f*k), .0070f, .0046f).on(z.B(.1845f, j.y-lerpf(.002f,.018f,t), .0235f), .0055f, .0046f), .0046f); } giveMuscle(b, "subscapularis", up, m); }
}
inline void upperArmMuscles(Body& b, const Size& z) {
    const Blade q(b); const Vec3 j = b.at("j_shoulder"), co = b.at("coracoid"); const float e = b.at("j_elbow").y; const int *up = b.rig.upperarm, *low = b.rig.lowerarm; const float pull = z.tense();
    { Shape m; m.add(Flesh(z).turn(40).on(co + Vec3(0,-.004f,0), .0050f, .0045f).meat(.1520f,j.y-.050f,.0170f, .0080f,.0075f).meat(.1580f,j.y-.095f,.0050f, .0090f,.0080f).bone(.1720f,j.y-.150f,-.001f, .0050f,.0035f)); giveMuscle(b, "coracobrachialis", up, m); }
    {   // biceps: the short head from the coracoid, the long one through the groove from above the socket; one tendon to the radius
        Shape m; const Vec3 in = z.B(.1835f,e-.045f,.0125f);
        m.add(Flesh(z).turn(8).on(co + Vec3(.002f,-.003f,.002f), .0045f, .0040f).meat(.1580f,j.y-.050f,.0270f, .0075f,.0065f).meat(.1600f,j.y-.105f,.0290f, .0125f,.0125f).meat(.1615f,j.y-.165f,.0310f, .0155f,.0170f).meat(.1650f,j.y-.210f,.0300f, .0150f,.0158f).meat(.1745f,e+.034f,.0245f, .0095f,.0095f).meat(.1780f,e+.012f,.0215f, .0045f,.0040f));
        m.add(Flesh(z).turn(-8).on(z.B(.1955f,j.y-.016f,.0190f), .0030f, .0028f).meat(.1920f,j.y-.062f,.0220f, .0060f,.0055f).meat(.1880f,j.y-.105f,.0275f, .0130f,.0120f).meat(.1855f,j.y-.165f,.0295f, .0160f,.0170f).meat(.1840f,j.y-.210f,.0285f, .0145f,.0155f).meat(.1800f,e+.034f,.0240f, .0090f,.0092f).meat(.1785f,e+.012f,.0215f, .0045f,.0040f), .0022f);
        giveMuscle(b, "biceps", low, m);
        Shape t; t.add(Tube({ {q.at(92,151,-1),.0024f,.0022f}, {j + Vec3(.004f,.0262f*z.bone,.004f),.0026f,.0018f}, {j + Vec3(.0165f*z.bone,.0195f*z.bone,.0150f*z.bone),.0024f,.0020f}, {z.B(.1955f,j.y-.004f,.0180f),.0024f,.0022f}, {z.B(.1950f,j.y-.034f,.0180f),.0026f,.0024f} })); giveTendon(b, "biceps_long", up, t);
        const float lift = .026f*(z.push(e) - 1); Shape s; s.add(Tube({ {z.M(.1770f,e+.026f,.0225f) + Vec3(0,0,.0020f*pull + .5f*lift),.0052f,.0040f}, {z.B(.1790f,e-.002f,.0205f) + Vec3(0,0,.0050f*pull + lift),.0036f,.0030f}, {z.B(.1800f,e-.025f,.0175f) + Vec3(0,0,.0025f*pull + .6f*lift),.0034f,.0026f}, {in + Vec3(0,-.002f,-.001f),.0034f,.0026f} })); giveTendon(b, "biceps", low, s);
    }
    { Shape m; m.add(Flesh(z).turn(80).bone(.1930f,j.y-.112f,.0040f, .0080f,.0036f).meat(.1960f,j.y-.150f,.0060f, .0120f,.0085f).meat(.1950f,j.y-.195f,.0075f, .0125f,.0095f).meat(.1870f,e+.030f,.0125f, .0095f,.0090f).meat(.1750f,e-.008f,.0160f, .0070f,.0060f).bone(.1690f,e-.034f,.0080f, .0050f,.0040f));
      m.add(Flesh(z).turn(0).bone(.1800f,j.y-.125f,.0070f, .0100f,.0045f).meat(.1800f,j.y-.165f,.0100f, .0200f,.0100f).meat(.1750f,j.y-.215f,.0100f, .0265f,.0120f).meat(.1750f,e+.022f,.0145f, .0205f,.0095f).meat(.1730f,e-.008f,.0165f, .0120f,.0065f).bone(.1690f,e-.034f,.0080f, .0065f,.0040f), .004f); giveMuscle(b, "brachialis", low, m); }
    {   // triceps: long head from under the socket, lateral and medial from the back of the humerus; one flat tendon to the olecranon
        Shape m; const Vec3 ol = b.at("olecranon") + Vec3(0,.006f,.002f);
        m.add(Flesh(z).turn(-20).on(q.at(93,112,0), .0060f, .0050f).meat(.1560f,j.y-.070f,-.0230f, .0110f,.0120f).meat(.1570f,j.y-.110f,-.0270f, .0150f,.0165f).meat(.1585f,j.y-.155f,-.0285f, .0165f,.0170f).meat(.1610f,j.y-.200f,-.0270f, .0145f,.0145f).meat(.1650f,e+.040f,-.0235f, .0110f,.0090f).on(ol, .0080f, .0030f));
        m.add(Flesh(z).turn(24).bone(.1890f,j.y-.052f,-.0110f, .0060f,.0040f).meat(.1940f,j.y-.085f,-.0195f, .0110f,.0110f).meat(.1950f,j.y-.125f,-.0230f, .0150f,.0150f).meat(.1935f,j.y-.170f,-.0230f, .0150f,.0145f).meat(.1880f,j.y-.212f,-.0230f, .0135f,.0115f).meat(.1770f,e+.038f,-.0220f, .0110f,.0078f).on(ol, .0080f, .0030f), .0022f);
        m.add(Flesh(z).turn(0).bone(.1800f,j.y-.105f,-.0090f, .0110f,.0045f).meat(.1710f,j.y-.160f,-.0110f, .0240f,.0120f).meat(.1715f,j.y-.215f,-.0120f, .0285f,.0125f).meat(.1725f,e+.030f,-.0150f, .0250f,.0085f).on(ol + Vec3(0,.002f,.002f), .0100f, .0032f), .0030f);
        giveMuscle(b, "triceps", low, m);
        auto back = [&](float y, float k) { return Vec3(0,0,-k*(z.push(y) - 1)*(1 - .75f*pull) - .0008f*pull); };                    // the flat tendon rides on the grown heads
        Shape t; t.add(Tube({ {z.M(.1760f,j.y-.150f,-.0350f),.0045f,.0022f}, {z.M(.1750f,j.y-.195f,-.0360f) + back(j.y-.195f,.0060f),.0090f,.0026f}, {z.M(.1725f,e+.045f,-.0315f) + back(e+.045f,.0190f),.0110f,.0026f}, {ol + Vec3(0,.008f,-.0045f) + back(e+.02f,.0100f),.0095f,.0026f}, {ol + Vec3(0,-.004f,-.0030f),.0080f,.0022f} })); giveTendon(b, "triceps", low, t);
    }
    { Shape m; m.add(Flesh(z).turn(20).on(b.at("humerus_lat") + Vec3(-.006f,0,-.007f), .0040f, .0035f).meat(.1860f,e-.018f,-.0180f, .0100f,.0070f).meat(.1790f,e-.045f,-.0195f, .0085f,.0055f).bone(.1720f,e-.078f,-.0205f, .0045f,.0030f)); giveMuscle(b, "anconeus", low, m); }
}
inline void forearmMuscles(Body& b, const Size& z, const Hand& h) {
    const float e = b.at("j_elbow").y, w = b.at("j_wrist").y; const int *low = b.rig.lowerarm, *on = b.rig.hand; const Vec3 med = b.at("humerus_med"), lat = b.at("humerus_lat");
    auto T = [](std::vector<Sec> k) { return Tube(k); }; const Vec3 Z(0,0,1); const float pull = z.tense(); const Vec3 off(-.0030f*pull,0,0);   // `off`: a working tendon of the wrist lifts to the skin
    // back and thumb side, from the lateral epicondyle
    { Shape m; m.add(Flesh(z).turn(60).bone(.1960f,e+.075f,.0010f, .0060f,.0030f).meat(.2035f,e+.035f,.0080f, .0105f,.0070f).meat(.2020f,e-.010f,.0190f, .0130f,.0102f).meat(.1985f,e-.055f,.0270f, .0128f,.0100f).meat(.1950f,e-.100f,.0310f, .0100f,.0075f).meat(.1890f,e-.140f,.0285f, .0055f,.0040f).bone(.1845f,e-.165f,.0255f, .0035f,.0026f)); giveMuscle(b, "brachioradialis", low, m);
      Shape t; t.add(T({ {z.M(.1905f,e-.130f,.0295f),.0036f,.0022f}, {z.B(.1840f,e-.170f,.0255f),.0036f,.0020f,Z}, {z.B(.1800f,w+.030f,.0250f),.0036f,.0018f}, {b.at("radial_styloid") + Vec3(0,.012f,.0005f),.0036f,.0022f} })); giveTendon(b, "brachioradialis", low, t); }
    { Shape m; m.add(Flesh(z).turn(75).bone(.2010f,e+.040f,-.0010f, .0060f,.0030f).meat(.2080f,e+.004f,.0040f, .0095f,.0075f).meat(.2080f,e-.045f,.0125f, .0125f,.0100f).meat(.2060f,e-.090f,.0170f, .0115f,.0085f).meat(.2000f,e-.130f,.0190f, .0080f,.0055f).bone(.1960f,e-.160f,.0190f, .0045f,.0030f));
      m.add(Flesh(z).turn(80).on(lat, .0045f, .0035f).meat(.2080f,e-.045f,.0060f, .0100f,.0095f).meat(.2065f,e-.095f,.0100f, .0100f,.0090f).meat(.2010f,e-.140f,.0140f, .0075f,.0055f).bone(.1955f,e-.170f,.0160f, .0045f,.0030f), .0024f); giveMuscle(b, "extensor_carpi_radialis", on, m);
      Shape t; for (int i = 0; i < 2; ++i) t.add(T({ {z.M(.2010f,e-.140f,i ? .0140f : .0190f),.0038f,.0020f,Z}, {z.B(.1935f,w+.050f,i ? .0150f : .0190f),.0034f,.0018f,Z}, {z.B(.1890f,w+.012f,i ? .0120f : .0175f),.0030f,.0018f,Z}, {h.at(10.5f,16,i ? 6.5f : 14.5f),.0030f,.0018f,Z}, {h.at(9.5f,33,i ? 5 : 15),.0032f,.0018f,Z} }), .001f); giveTendon(b, "extensor_carpi_radialis", on, t); }
    { Shape m; m.add(Flesh(z).turn(100).on(lat + Vec3(-.001f,-.003f,-.004f), .0045f, .0035f).meat(.2060f,e-.040f,-.0055f, .0105f,.0090f).meat(.2055f,e-.085f,-.0055f, .0132f,.0095f).meat(.2010f,e-.135f,-.0020f, .0105f,.0070f).meat(.1940f,w+.070f,-.0010f, .0085f,.0045f).bone(.1885f,w+.038f,-.0010f, .0070f,.0026f)); giveMuscle(b, "extensor_digitorum", on, m); }
    { Shape m; m.add(Flesh(z).turn(130).on(lat + Vec3(-.003f,-.005f,-.005f), .0045f, .0035f).meat(.1980f,e-.040f,-.0175f, .0110f,.0085f).meat(.1920f,e-.090f,-.0210f, .0138f,.0088f).meat(.1860f,e-.140f,-.0215f, .0105f,.0066f).bone(.1810f,w+.045f,-.0220f, .0045f,.0032f)); giveMuscle(b, "extensor_carpi_ulnaris", on, m);
      Shape t; t.add(T({ {z.M(.1880f,w+.105f,-.0220f),.0038f,.0022f,Z}, {z.B(.1835f,w+.040f,-.0225f),.0034f,.0020f,Z}, {z.B(.1840f,w+.006f,-.0225f),.0030f,.0020f,Z}, {h.at(7,18,-20),.0030f,.0020f,Z}, {h.at(4.5f,33,-19),.0030f,.0020f,Z} })); giveTendon(b, "extensor_carpi_ulnaris", on, t); }
    {   // the deep ones that come out between the others and wind round the radius to the thumb
        Shape m; m.add(Flesh(z).turn(70).bone(.1800f,e-.085f,-.0060f, .0065f,.0040f).meat(.1960f,e-.125f,.0030f, .0090f,.0050f).meat(.1960f,w+.085f,.0130f, .0090f,.0050f).meat(.1890f,w+.052f,.0215f, .0065f,.0040f).bone(.1840f,w+.034f,.0250f, .0042f,.0026f));
        m.add(Flesh(z).turn(80).bone(.1780f,e-.120f,-.0110f, .0060f,.0035f).meat(.1900f,w+.090f,-.0010f, .0080f,.0045f).meat(.1905f,w+.055f,.0060f, .0060f,.0036f).bone(.1890f,w+.030f,.0080f, .0040f,.0024f), .002f); giveMuscle(b, "thumb_extensors", on, m);
        const Vec3 d0 = h.back(0,0), d1 = h.back(0,1), d2 = h.back(0,2); const float r = h.r; auto side = [&](float x) { return normalize(cross(h.along(0,0), d0))*x; };
        Shape t; t.add(T({ {z.B(.1850f,w+.040f,.0240f),.0036f,.0020f}, {z.B(.1800f,w+.010f,.0265f),.0032f,.0018f}, {h.at(-5,8,25.5f),.0030f,.0018f}, {h.joint(0,0) + d0*(.0085f*r) + h.along(0,0)*.004f,.0030f,.0018f} }), .001f); giveTendon(b, "abductor_pollicis_longus", on, t);
        std::vector<Sec> l = { {z.B(.1895f,w+.036f,.0070f),.0030f,.0018f,Z}, {z.B(.1895f,w+.010f,.0100f),.0026f,.0018f,Z}, {h.at(9.5f,8,16),.0024f,.0018f}, {h.joint(0,0) + d0*(.0102f*r) + side(.001f) + h.along(0,0)*.010f,.0024f,.0017f,side(1)}, {h.joint(0,1) + d1*(.0098f*r*h.knob),.0027f,.0019f,side(1)}, {lerp(h.joint(0,1),h.joint(0,2),.5f) + d1*(.0070f*r),.0025f,.0019f,side(1)}, {h.joint(0,2) + d2*(.0078f*r*h.knob),.0025f,.0018f,side(1)}, {h.joint(0,2) + h.along(0,2)*.0085f + d2*(.0056f*r),.0021f,.0017f,side(1)} }; giveChain(b, "extensor_pollicis_longus", on, l, { 3, 4, 6, 7 }); }
    // palm side, from the medial epicondyle
    { Shape m; m.add(Flesh(z).turn(35).on(med + Vec3(.004f,.006f,.005f), .0060f, .0055f).meat(.1590f,e-.020f,.0190f, .0085f,.0070f).meat(.1700f,e-.055f,.0250f, .0085f,.0065f).meat(.1840f,e-.090f,.0245f, .0090f,.0065f).bone(.1965f,e-.112f,.0195f, .0060f,.0026f)); giveMuscle(b, "pronator_teres", low, m); }
    { Shape m; m.add(Flesh(z).turn(60).on(med + Vec3(.002f,.001f,.004f), .0045f, .0040f).meat(.1500f,e-.030f,.0145f, .0085f,.0080f).meat(.1520f,e-.075f,.0195f, .0105f,.0085f).meat(.1590f,e-.120f,.0205f, .0080f,.0060f).bone(.1630f,w+.090f,.0180f, .0040f,.0030f)); giveMuscle(b, "flexor_carpi_radialis", on, m);
      Shape t; t.add(T({ {z.M(.1595f,e-.125f,.0205f),.0036f,.0024f}, {z.B(.1630f,w+.075f,.0170f) + off*.6f,.0030f,.0024f}, {z.B(.1625f,w+.020f,.0150f) + off,.0030f,.0022f}, {h.at(-12.5f,6,12.5f),.0028f,.0022f}, {h.at(-8,24,13.5f),.0026f,.0022f}, {h.at(-5.5f,33,13.5f),.0026f,.0022f} })); giveTendon(b, "flexor_carpi_radialis", on, t); }
    { Shape m; m.add(Flesh(z).turn(80).on(med + Vec3(.001f,-.002f,.002f), .0040f, .0035f).meat(.1445f,e-.035f,.0075f, .0070f,.0065f).meat(.1455f,e-.080f,.0095f, .0075f,.0060f).meat(.1535f,e-.120f,.0090f, .0045f,.0035f).bone(.1590f,w+.090f,.0065f, .0030f,.0024f)); giveMuscle(b, "palmaris_longus", on, m);
      Shape t; t.add(T({ {z.M(.1540f,e-.122f,.0088f),.0032f,.0022f,Z}, {z.B(.1590f,w+.070f,.0055f) + off*.7f,.0026f,.0018f + .0005f*pull,Z}, {z.B(.1590f,w+.015f,.0030f) + off*1.2f,.0027f,.0019f + .0006f*pull,Z}, {h.at(-16.5f,10,1),.0042f,.0019f,Z}, {h.at(-15.5f,30,2),.0066f,.0018f,Z} }));
      for (int f = 1; f < 5; ++f) { const Vec3 k = h.joint(f,0) - h.back(f,0)*(.0115f*h.r) + Vec3(0,.010f,0); t.add(T({ {h.at(-13.5f,26,2 + 3*(2.5f-(float)f)),.0029f,.0017f,Z}, {lerp(h.at(-13.0f,30,2), k, .55f),.0030f,.0016f,Z}, {k,.0028f,.0016f,Z} }), .003f); }   // the sheet of the palm
      giveTendon(b, "palmaris_longus", on, t); }
    { Shape m; m.add(Flesh(z).turn(115).on(med + Vec3(.003f,-.002f,-.003f), .0045f, .0040f).meat(.1500f,e-.035f,-.0135f, .0105f,.0080f).meat(.1520f,e-.085f,-.0170f, .0110f,.0080f).meat(.1580f,e-.130f,-.0180f, .0085f,.0065f).meat(.1625f,w+.060f,-.0165f, .0055f,.0045f).bone(.1645f,w+.025f,-.0155f, .0038f,.0032f));
      m.add(Flesh(z).turn(60).on(b.at("olecranon") + Vec3(-.004f,-.006f,.004f), .0050f, .0040f).meat(.1610f,e-.045f,-.0215f, .0105f,.0080f).meat(.1600f,e-.090f,-.0230f, .0100f,.0075f).meat(.1625f,e-.135f,-.0225f, .0070f,.0055f).bone(.1645f,e-.185f,-.0185f, .0036f,.0030f), .003f); giveMuscle(b, "flexor_carpi_ulnaris", on, m);
      Shape t; t.add(T({ {z.B(.1640f,w+.050f,-.0165f) + off*.5f,.0034f,.0026f}, {z.B(.1645f,w+.020f,-.0158f) + off*.7f,.0032f,.0026f}, {h.at(-10.5f,4,-14.5f),.0030f,.0026f} })); giveTendon(b, "flexor_carpi_ulnaris", on, t); }
    {   // both finger flexors as one mass under the others; it fills the space in front of the ulna down to the wrist
        Shape m; m.add(Flesh(z).turn(85).on(med + Vec3(.004f,-.004f,0), .0060f, .0050f).meat(.1560f,e-.040f,.0000f, .0165f,.0110f).meat(.1560f,e-.090f,.0010f, .0195f,.0120f).meat(.1610f,e-.140f,.0010f, .0170f,.0105f).meat(.1650f,w+.060f,.0010f, .0125f,.0080f).bone(.1660f,w+.022f,.0010f, .0095f,.0060f));
        m.add(Flesh(z).turn(80).bone(.1660f,e-.045f,-.0110f, .0080f,.0060f).meat(.1640f,e-.090f,-.0110f, .0135f,.0095f).meat(.1650f,e-.140f,-.0100f, .0110f,.0080f).bone(.1660f,w+.055f,-.0060f, .0080f,.0050f), .004f); giveMuscle(b, "flexor_digitorum", on, m); }
    { Shape m; m.add(Flesh(z).turn(80).bone(.1830f,e-.080f,.0130f, .0060f,.0040f).meat(.1770f,e-.120f,.0170f, .0080f,.0065f).meat(.1720f,w+.070f,.0150f, .0070f,.0055f).bone(.1660f,w+.026f,.0110f, .0040f,.0034f)); giveMuscle(b, "flexor_pollicis_longus", on, m); }
    { Shape m; m.add(Flesh(z).turn(100).on(lat + Vec3(-.006f,-.008f,-.004f), .0050f, .0035f).meat(.2000f,e-.030f,-.0040f, .0100f,.0050f).meat(.1985f,e-.055f,.0060f, .0100f,.0048f).bone(.1960f,e-.088f,.0140f, .0060f,.0026f)); giveMuscle(b, "supinator", low, m); }
    { Shape m; m.add(Flesh(z, Vec3(0,1,0)).bone(.1680f,w+.038f,-.0210f, .0180f,.0028f).bone(.1665f,w+.036f,-.0050f, .0185f,.0042f).bone(.1705f,w+.034f,.0170f, .0180f,.0030f)); giveMuscle(b, "pronator_quadratus", low, m); }
}
inline void handMuscles(Body& b, const Size& z, const Hand& h) {
    const int* on = b.rig.hand; const float r = h.r, w = b.at("j_wrist").y, pull = z.tense(), knob = h.knob; const Vec3 Z(0,0,1), deep(b.who.female ? .0009f : 0,0,0);
    for (int f = 0; f < 5; ++f) {                                                                                 // the long tendons, one part for each finger
        const float t = h.thick(f); auto S = [&](int j) { return normalize(cross(h.along(f,j), h.back(f,j))); }; auto past = [&](int j, float q, float up) { return lerp(h.joint(f,j), h.joint(f,j+1), q) + h.back(f,j)*(up*.001f*t); };
        if (f) { const float s = 2.5f - f; const Vec3 a = z.B(.1905f, w+.060f, -.001f + .0030f*s), c = z.B(.1885f, w+.012f, -.0005f + .0024f*s);
            std::vector<Sec> e = { {a,.0026f,.0018f,Z}, {c,.0022f,.0017f,Z}, {h.at(9.8f,14,-1 + 3.6f*s) - deep + Vec3(.0012f*pull,0,0),.0021f,.0018f + .0003f*pull,Z}, {lerp(h.at(8.2f,30,-1 + 5*s), h.joint(f,0) + Vec3(.0080f*t,0,0), .45f) - deep + Vec3(.0008f*t + .0032f*pull,0,0),.0020f,.0018f + .0005f*pull,Z}, {h.joint(f,0) + normalize(h.back(f,0) + Vec3(1,0,0))*(.0074f*t*knob + .0006f*pull),.0046f,.0013f,S(0)}, {past(0,.45f,5.6f),.0030f,.0016f,S(0)}, {past(0,.80f,5.4f),.0024f,.0016f,S(0)},
                          {h.joint(f,1) + normalize(h.back(f,0) + h.back(f,1))*(.0058f*t*knob),.0024f,.0015f,S(1)}, {past(1,.5f,4.7f),.0021f,.0015f,S(1)}, {h.joint(f,2) + normalize(h.back(f,1) + h.back(f,2))*(.0044f*t*knob),.0021f,.0014f,S(2)}, {past(2,.32f,3.6f),.0017f,.0014f,S(2)} };
            if (b.who.female) for (size_t i = 1; i < e.size(); ++i) { e[i].a *= .84f; e[i].b *= .90f; }      // hers are thinner cords and lie deeper
            giveChain(b, "extensor_digitorum_" + std::to_string(f+1), on, e, { 4, 6, 8, 10 }); }
        const float s = 2.5f - f; const Vec3 a = f ? z.B(.1650f, w+.050f, .0005f + .0032f*s) : z.B(.1665f, w+.045f, .0115f), c = f ? h.at(-11.5f,8,-1 + 2.4f*s) : h.at(-11.5f,8,6.5f);
        if (f) giveChain(b, "flexor_digitorum_" + std::to_string(f+1), on, { {a,.0028f,.0028f}, {c,.0024f,.0026f}, {h.at(f == 4 ? -9.0f : -11.5f,26,.5f + 3.2f*s),.0024f,.0026f}, {h.joint(f,0) - h.back(f,0)*(.0102f*t*knob) + Vec3(0,.006f,0),.0030f,.0024f,S(0)}, {past(0,.5f,-6.2f),.0032f,.0024f,S(0)}, {h.joint(f,1) - normalize(h.back(f,0) + h.back(f,1))*(.0060f*t*knob),.0030f,.0020f,S(1)}, {past(1,.5f,-4.8f),.0028f,.0019f,S(1)}, {h.joint(f,2) - normalize(h.back(f,1) + h.back(f,2))*(.0045f*t*knob),.0026f,.0015f,S(2)}, {past(2,.36f,-3.4f),.0020f,.0016f,S(2)} }, { 3, 5, 7, 8 });
        else giveChain(b, "flexor_pollicis_longus", on, { {a,.0028f,.0026f}, {c,.0024f,.0024f}, {lerp(h.joint(0,0),h.joint(0,1),.30f) - h.back(0,0)*(.0110f*r) + Vec3(0,-.002f,-.004f),.0024f,.0024f}, {h.joint(0,1) - h.back(0,1)*(.0106f*t*knob),.0028f,.0022f,S(1)}, {past(1,.5f,-6.4f),.0030f,.0020f,S(1)}, {h.joint(0,2) - h.back(0,2)*(.0058f*t*knob),.0028f,.0017f,S(2)}, {past(2,.38f,-4.2f),.0024f,.0017f,S(2)} }, { 2, 3, 5, 6 });
    }
    const float m = z.hand*z.handMeat; auto K = [&](Vec3 p, float a, float c, Vec3 wide) { return Sec{ p, a*.001f*m, c*.001f*m, wide }; };
    const Vec3 t0 = h.joint(0,0), t1 = h.joint(0,1), soft = h.back(0,0)*-1.f, side = normalize(cross(h.along(0,0), h.back(0,0)));   // `side` points to the fingers or away; both slips use it
    const Vec3 in = side*(dot(side, Vec3(0,0,-1)) > 0 ? 1.f : -1.f);
    { Shape s; const Vec3 base = t1 + soft*(.0065f*r) + h.along(0,1)*(.006f*r);                                      // ball of the thumb: abductor, opponens, short flexor
      s.add(Tube({ K(h.at(-12,11,14),5.0f,4.0f,Vec3(0,1,0)), K(lerp(t0,t1,.30f) + soft*(.0110f*r) + in*(.0010f*r),10.5f,8.8f,in), K(lerp(t0,t1,.62f) + soft*(.0105f*r) + in*(.0010f*r),9.6f,7.8f,in), K(base,4.0f,3.2f,in) }));
      s.add(Tube({ K(h.at(-13.5f,14,5),5.0f,3.5f,Vec3(0,1,0)), K(lerp(t0,t1,.36f) + soft*(.0125f*r) + in*(.0110f*r),9.0f,6.2f,in), K(lerp(t0,t1,.70f) + soft*(.0110f*r) + in*(.0080f*r),7.5f,5.2f,in), K(base + in*(.0045f*r),3.6f,2.8f,in) }), .003f); giveMuscle(b, "thenar", on, s); }
    { const Vec3 l = h.joint(4,0), end = l + Vec3(-.0045f*r,-.006f*r,-.0060f*r); Shape s;                            // edge of the little finger
      s.add(Tube({ K(h.at(-11,11,-17),4.8f,4.2f,Vec3(1,0,0)), K(h.at(-9.5f,30,-23.5f),8.0f,6.2f,Vec3(1,0,.3f)), K(h.at(-8.5f,50,-29),7.5f,5.4f,Vec3(1,0,.3f)), K(end,3.6f,2.6f,Vec3(1,0,0)) }));
      s.add(Tube({ K(h.at(-13,22,-9.5f),4.5f,3.6f,Z), K(h.at(-14,36,-17.5f),7.2f,5.2f,Z), K(h.at(-12.8f,54,-23.5f),6.8f,6.5f,Z), K(end + Vec3(-.003f,0,.004f),3.2f,2.4f,Z) }), .003f); giveMuscle(b, "hypothenar", on, s); }
    {   // between the bones of the palm; the first and biggest stands in the web of the thumb. Age sinks them between the bones
        Shape s; auto bone = [&](int f, float q) { static const float bs[5][3] = { {0,0,0}, {2.5f,31.5f,14.5f}, {3.5f,32.5f,3.5f}, {1.5f,32,-7}, {-1.5f,31,-16} }; return f ? lerp(h.at(bs[f][0],bs[f][1],bs[f][2]), h.joint(f,0), q) : lerp(t0, t1, q); };
        for (int f = 1; f < 4; ++f) { auto mid = [&](float q, float d) { return lerp(bone(f,q), bone(f+1,q), .5f) + Vec3((d - 1.6f*z.old)*.001f,0,0); }; const float hollow = 1 - .16f*z.old; s.add(Tube({ K(mid(.08f,-1),6.0f*hollow,2.6f,Vec3(1,0,0)), K(mid(.40f,-2),7.0f*hollow,3.6f,Vec3(1,0,0)), K(mid(.72f,-2.5f),6.5f*hollow,4.2f,Vec3(1,0,0)), K(mid(1.02f,-3.5f),4.0f,2.0f,Vec3(1,0,0)) }), .001f); }
        s.add(Tube({ K(lerp(bone(0,.12f), bone(1,.10f), .6f),4.0f,4.0f,Vec3(1,0,0)), K(lerp(bone(0,.40f), bone(1,.36f), .72f) + Vec3(-.001f,0,0),8.0f,5.8f,Vec3(.25f,0,1)), K(bone(1,.66f) + Vec3(-.0025f,0,.0068f)*r,6.5f,4.6f,Vec3(1,0,0)), K(bone(1,1) + Vec3(-.004f,-.004f,.0065f)*r,3.4f,2.2f,Vec3(1,0,0)) }), .001f);
        giveMuscle(b, "interossei", on, s); }
    { Shape s; const Vec3 end = t1 + soft*(.0040f*r) + in*(.0065f*r); auto mc3 = [&](float q) { return lerp(h.at(3.5f,32.5f,3.5f), h.joint(2,0), q) + Vec3(-.0065f*r,0,.001f); };       // adductor of the thumb: a fan across the palm
      for (int i = 0; i < 4; ++i) { const float q = i/3.f; const Vec3 a = mc3(lerpf(-.05f,.68f,q)); s.add(Tube({ K(a,4.8f,2.4f,Vec3(0,1,0)), K(lerp(a,end,.5f) + Vec3(-.0010f,0,0),lerpf(4.8f,5.4f,q),3.4f,Vec3(0,1,.3f)), K(end,3.2f,2.4f,Vec3(0,1,0)) }), .003f); } giveMuscle(b, "adductor_pollicis", on, s); }
}
inline void armMuscles(Body& b) { const Size z(b), s = z.of(kShoulderMuscles), u = z.of(kUpperArmMuscles), f = z.of(kForearmMuscles); const Hand h(z); shoulderMuscles(b, s); upperArmMuscles(b, u); forearmMuscles(b, f, h); handMuscles(b, f, h); }
