// skull_move.inl - the jaw opens, the throat swallows, the muscles of the face pull. Included by skull.h inside anat::skull. Owner: anat-skull.
// One set of rules for everything: fibres of the muscles, skin vertices of the game and whole parts are moved by the same three functions,
//   jaw(p, share)    turned about the joint of the jaw and slid with it; share: 0 skull .. 1 jaw; for skin Mover::skin(p)
//   pulled(p, low)   how far the muscles of the face draw a place, metres; low: the same number as share, so that a muscle of the lower lip leaves the upper one
//   swallow(p)       how far the throat goes up and forward there, metres
// so bones, muscles and skin cannot part. pose(b, m) moves a finished Body; Mover alone is what a mesh or a shader needs.
// Numbers and where they are from: docs/anatomy/skull.md, "Movement".
enum Pull { kBrowIn, kBrowOut, kFrown, kRoot, kSquint, kNose, kLipUp, kCheekUp, kSmile, kWide, kCornerDown, kLipDown, kChinUp, kPress, kPulls };
inline const char* pullName(int i) { static const char* n[kPulls] = { "brow_in", "brow_out", "frown", "root", "squint", "nose", "lip_up", "cheek_up", "smile", "wide", "corner_down", "lip_down", "chin_up", "press" }; return n[i]; }
struct Motion {
    float jaw = 0;                       // 0 shut .. 1 as wide as it goes
    float swallow = 0;                   // 0 at rest .. 1 throat at its highest; over time see swallowAt()
    float neck = 0;                      // neck muscles pulled tight, on top of Who::tense
    float pull[kPulls] = {};             // 0 slack .. 1 full, both sides alike
    bool still() const { for (float x : pull) if (x) return false; return !(jaw || swallow || neck); }
};
enum class Mood { Smile, Anger, Fear, Pain, Effort, Count };
// Which muscles make a face, after the action units of FACS; strength by eye.
inline Motion moodOf(Mood m, float k = 1) {
    Motion o; float* p = o.pull; k = saturate(k);
    switch (m) {
        case Mood::Smile:  p[kSmile] = .85f; p[kCheekUp] = .35f; p[kSquint] = .55f; p[kWide] = .15f; o.jaw = .06f; break;                                                          // 6 12, a little 25
        case Mood::Anger:  p[kFrown] = 1; p[kRoot] = .8f; p[kSquint] = .35f; p[kPress] = .8f; p[kChinUp] = .5f; p[kNose] = .25f; p[kCornerDown] = .25f; o.neck = .3f; break;           // 4 5 7 23 24
        case Mood::Fear:   p[kBrowIn] = 1; p[kBrowOut] = .6f; p[kFrown] = .55f; p[kWide] = .9f; p[kLipDown] = .35f; o.jaw = .28f; o.neck = .5f; break;                                 // 1 2 4 5 20 26
        case Mood::Pain:   p[kFrown] = .9f; p[kRoot] = .5f; p[kSquint] = 1; p[kNose] = .7f; p[kLipUp] = .7f; p[kCheekUp] = .5f; p[kWide] = .5f; o.jaw = .12f; o.neck = .5f; break;      // 4 6 7 9 10 43
        case Mood::Effort: p[kFrown] = .7f; p[kSquint] = .75f; p[kLipUp] = .35f; p[kCheekUp] = .4f; p[kWide] = .8f; p[kLipDown] = .5f; p[kNose] = .3f; o.neck = 1; break;               // teeth together, corners drawn out, neck cords
        default: break; }
    for (float& x : o.pull) x *= k; o.jaw *= k; o.neck *= k; return o;
}
// The throat over the time since a swallow began: up in .35 s, held, down again; whole thing about a second.
inline float swallowAt(float t) { return t <= 0 || t >= 1.05f ? 0.f : sst(0,.35f,t)*(1 - sst(.55f,1.05f,t)); }

struct Mover {
    Motion m; Vec3 pivot, slide; float angle = 0; Vec3 hyoid, larynx, notch, chin, ramus; float up = 0, fore = 0; float slit = 0; Vec3 corner; std::function<float(float)> slitAt;      // slitAt: height of the line between the lips at |x|, if the face has a curved one
    struct Line { Vec3 to, way; float mm, r; int lip; };                                  // lip: 1 only what stays with the skull, -1 only what goes with the jaw, 0 both
    std::vector<Line> lines; std::vector<Vec3> cord, band;
    static Vec3 turn(const Vec3& d, float a) { const float c = std::cos(a), s = std::sin(a); return Vec3(d.x, d.y*c - d.z*s, d.y*s + d.z*c); }
    static Vec3 slideAt(float open, bool f) { return Vec3(0,f ? -.0031f : -.0042f,.0135f)*sst(.12f,1,open); }      // first the joint only turns, then its head slides forward and down
    Mover(const Body& b, const Motion& mo) : m(mo) {
        const HeadFrame h(b.who); const bool f = b.who.female; pivot = b.at("jaw_condyle"); pivot.x = 0; hyoid = b.at("hyoid"); larynx = b.at("larynx"); notch = b.at("sternal_notch"); chin = b.at("chin"); ramus = b.at("jaw_angle");
        const bool face = b.marks.count("stomion") && b.marks.count("cheilion"); corner = face ? b.at("cheilion") : h.toWorld(Vec3(27,-54,82)); slit = face ? b.at("stomion").y : corner.y;
        m.jaw = saturate(m.jaw); m.swallow = saturate(m.swallow);
        if (m.jaw > 0) {                                                                  // the angle at which the front teeth stand as far apart as asked
            slide = slideAt(m.jaw, f); const Vec3 a = b.at("prosthion"), c = b.at("infradentale"); const float want = widest(b.who)*m.jaw; float lo = 0, hi = .9f;
            for (int i = 0; i < 24; ++i) { angle = .5f*(lo+hi); const Vec3 q = pivot + turn(c - pivot, angle) + slide; (length(q - a) - length(c - a) < want ? lo : hi) = angle; } }
        up = (f ? .0125f : .0145f)*m.swallow; fore = (f ? .0105f : .0125f)*m.swallow;
        { const float w = f ? .85f : 1.f; const Vec3 ear = b.at("mastoid"), sc = b.at("sc_joint"); cord = { notch + Vec3(.013f*w,.004f,.006f), Vec3(.027f*w, lerpf(notch.y,ear.y,.23f), .046f), Vec3(.045f*w, lerpf(notch.y,ear.y,.60f), .022f), Vec3(ear.x+.003f, ear.y+.004f, ear.z+.004f) };
          band = { chin + Vec3(.014f*w,-.002f,-.014f), Vec3(.017f*w, hyoid.y-.004f, hyoid.z+.010f), Vec3(.026f*w, lerpf(notch.y,hyoid.y,.45f), .054f), sc + Vec3(.028f*w,.010f,.004f) }; }
        auto line = [&](Pull k, Vec3 to, Vec3 from, float mm, float r, int lip = 0) { if (m.pull[k] > 0) lines.push_back({to, normalizeSafe(from - to, Vec3(0,1,0)), mm*.001f*saturate(m.pull[k])*(f ? .93f : 1.f), r*.001f, lip}); };
        auto H = [&](float x, float y, float z) { return h.toWorld(Vec3(x,y,z)); }; auto P = [&](const char* n, bool to) { return b.at(std::string("pull_") + n + (to ? "_to" : "_from")); };
        const float out = corner.x;
        line(kBrowIn, H(13,36,100), H(15,80,86), 8, 30); line(kBrowOut, H(43,37,88), H(40,80,72), 7, 30);
        line(kFrown, H(19,40,99), H(7,27,103), 6, 24); line(kRoot, P("procerus",false), P("procerus",true), 4, 20);
        line(kSquint, H(31,-6,86), H(27,20,90), 4, 24); line(kSquint, H(52,14,76), H(30,18,90), 3, 18); line(kSquint, H(36,34,95), H(30,18,96), 2, 16);
        line(kNose, H(13,-14,98), H(8,20,97), 3, 18); line(kLipUp, H(15,-38,96), P("levator_labii",false), 6, 23, 1);
        line(kCheekUp, H(23,-42,92), P("zygomaticus_minor",false), 6, 26, 1); line(kSmile, corner, corner + Vec3(.53f,.60f,-.44f), 11.5f, 30);      // the way measured on people, not the way of the muscle alone: the wide muscle of the neck and the cheek help
        line(kWide, corner, H(62,-66,38), 9, 34); line(kCornerDown, corner, H(30,-88,72), 7, 27); line(kLipDown, Vec3(out*.5f, slit-.010f, corner.z+.010f), H(24,-88,80), 6, 22, -1);
        line(kChinUp, H(5,-84,99), H(5,-66,97), 4.5f, 24, -1); line(kPress, Vec3(out*.45f, slit+.008f, corner.z+.012f), Vec3(out*.45f, slit, corner.z+.004f), 2.6f, 14, 1); line(kPress, Vec3(out*.45f, slit-.009f, corner.z+.012f), Vec3(out*.45f, slit, corner.z+.004f), 2.6f, 14, -1);
    }
    static float widest(const Who& w) { return (w.female ? .0445f : .051f)*(1 - .05f*HeadFrame(w).old); }      // metres between the front teeth, more than when shut
    Vec3 jaw(const Vec3& p, float share = 1) const { return m.jaw > 0 && share > 0 ? pivot + turn(p - pivot, angle*share) + slide*share : p; }
    Vec3 pulled(const Vec3& p, float low = .5f) const {
        Vec3 d(0,0,0); const float side = p.x < 0 ? -1.f : 1.f; const Vec3 q(std::fabs(p.x), p.y, p.z);
        for (const Line& l : lines) {
            // the mirror muscle works on the same place near the midline: both are asked, so it stays smooth and even there
            for (int k = 0; k < 2; ++k) { const Vec3 e = Vec3(k ? -q.x : q.x, q.y, q.z) - l.to; const float a = dot(e, l.way), r = length(e - l.way*a), t = std::hypot(a/(a > 0 ? 1.35f : 1.f), r)/l.r; if (t >= 1) continue;
                float w = HeadFrame::bump(t)*l.mm; if (l.lip) w *= l.lip > 0 ? 1 - low : low; d += Vec3(k ? -l.way.x : l.way.x, l.way.y, l.way.z)*(w*(k ? 1 : 1)); } }
        d.x *= side; return d;
    }
    Vec3 swallow(const Vec3& p) const {
        if (m.swallow <= 0) return Vec3(0,0,0); const float deep = sst(.000f,.026f,p.z)*(1 - sst(.022f,.046f,std::fabs(p.x)));
        const float below = sst(notch.y + .004f, larynx.y - .028f, p.y), above = 1 - sst(hyoid.y + .004f, hyoid.y + .034f, p.y), h = sst(larynx.y - .004f, hyoid.y, p.y);
        return Vec3(0, up*lerpf(1.6f, 1, h), fore*lerpf(.45f, 1, h))*(deep*below*above);      // the larynx is drawn up against the tongue bone
    }
    // The cords of a neck that strains: the edge of the sternomastoid from the breastbone to behind the ear, and the band of the skin muscle from
    // the chin to the collarbone. They stand out, the skin between them sinks a little. Metres; the muscles themselves do it by Who::tense.
    Vec3 cords(const Vec3& p) const {
        if (m.neck <= 0 || p.y > chin.y + .075f || p.y < notch.y - .01f || p.z < -.045f) return Vec3(0,0,0); const Vec3 q(std::fabs(p.x), p.y, p.z);
        auto away = [&](const std::vector<Vec3>& l, float wide, float& along) { float best = 1; for (size_t i = 0; i+1 < l.size(); ++i) { const Vec3 d = l[i+1]-l[i]; const float t = saturate(dot(q-l[i],d)/dot(d,d)), r = length(q - l[i] - d*t); if (r < best) { best = r; along = (i+t)/(l.size()-1); } } const float u = std::max(0.f, best - .010f)/wide; return std::exp(-u*u); };
        float a = 0, b = 0; const float A = away(cord, .0075f, a), B = away(band, .006f, b), up = sst(0,.12f,a)*(1 - sst(.70f,1,a)), up2 = sst(.02f,.2f,b)*(1 - sst(.75f,1,b));
        const Vec3 out = normalizeSafe(Vec3(q.x, 0, q.z + .012f), Vec3(0,0,1)); const float mid = sst(.005f,.02f,q.z)*(1 - sst(chin.y - .02f, chin.y + .01f, q.y))*sst(notch.y, notch.y + .02f, q.y);
        const Vec3 d = out*(m.neck*(.0032f*A*up + .0022f*B*up2 - .0012f*(1 - std::max(A*up, B*up2))*mid)); return Vec3(p.x < 0 ? -d.x : d.x, d.y, d.z); }
    // Share of the jaw for skin and lips. Between the lips it jumps from 0 to 1; towards the corner both come to a half, so the open mouth is an oval, not a box.
    float lips(const Vec3& p) const {
        const float x = std::fabs(p.x)/corner.x, out = std::max(0.f, std::fabs(p.x) - corner.x*.92f), b = lerpf(.00015f, .026f, sst(0,.024f,out)), y = p.y - (slitAt ? slitAt(std::min(std::fabs(p.x), corner.x)) : lerpf(slit, corner.y, saturate(x))); const float s = 1 - sst(-b, b, y);
        const float near_ = 1 - std::sqrt(std::max(0.f, 1 - sq(std::min(1.f, x))));                // 0 in the middle, 1 at the corner, as an ellipse goes
        return lerpf(s, .5f, near_*(1 - sst(.004f, .024f, std::fabs(y)))*(x < 1 ? 1.f : 1 - sst(1.25f, 2.3f, x))); }
    // The same with the throat under it and the cheek behind: the way from chin to collar is long, or the skin would fold.
    float skin(const Vec3& p) const {
        // a step that is flatter in the middle than sst: steepest where skin is pressed together most. Lengths found by trying: least fold, no bone through the skin (forge/tests/skull_move.cpp).
        auto soft = [](float a, float b, float x) { const float t = saturate((x-a)/(b-a)); return .5f*(t + t*t*(3-2*t)); };
        const float edge = lerpf(ramus.y, chin.y, clampf((p.z - ramus.z)/(chin.z - ramus.z), -.3f, 1.2f)) - .004f;
        return lips(p)*soft(edge - .12f, edge, p.y)*soft(pivot.z - .060f, pivot.z + .045f, p.z); }
    Vec3 operator()(const Vec3& p, float share) const { return jaw(p + pulled(p, share) + swallow(p), share); }      // muscles and bones
    Vec3 onSkin(const Vec3& p) const { const float s = skin(p); return jaw(p + pulled(p, s) + swallow(p) + cords(p), s); }      // skin: everything at once
};
