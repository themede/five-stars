// trunk_form.inl - how one trunk differs from another: rib cage, waist, flare of
// the pelvis, weight of the bones, age, and the belly wall pushed out by fat
// inside it. Marks, bones and muscles all go through here, so they move together.
// Joints of the rig do not. Owner: anat-trunk. Included by landmarks.inl inside namespace anat.
// The spreads and where they come from: docs/anatomy/trunk.md, "People differ".
struct TrunkForm {
    bool fem = false;
    float wide = 0, deep = 0, slope = 1, waist = 0, flare = 0, bone = 1, old = 0, gut = 0, rough = 0;
    explicit TrunkForm(const Who& w) : fem(w.female) {
        const Variation& v = w.v; old = sst(35, 82, w.age);
        wide  = vary(0, .046f, v.ribWidth);                          // share of the half width of the cage
        deep  = vary(0, v.ribDepth < 0 ? .0085f : .0120f, v.ribDepth) + .0060f*old;            // metres at the front; the back stays with spine and shoulder blade
        slope = vary(1, .070f, -v.ribWidth) - .03f*old;              // a broad cage has flatter ribs and a wider arch
        waist = vary(0, .045f, v.waist);
        flare = vary(0, fem ? .0100f : .0085f, v.pelvis);                           // metres each side at the crest
        bone  = vary(1, .060f, v.boneThick);
        gut   = (fem ? .030f : .055f)*sst(.5f, 2.f, w.shape.fat);
        rough = std::max(0.f, std::max(w.shape.muscle[kGluteMuscles], w.shape.muscle[kCoreMuscles]) - 1); rough = std::min(rough, kMaxMuscle - 1);
    }
    float cage(float y) const { return sst(1.115f,1.20f,y)*(1 - .80f*sst(1.35f,1.47f,y))*(1 - sst(1.47f,1.51f,y)); }
    float loin(float y) const { return std::exp(-sq((y - 1.095f)/.045f)); }
    float belly(float y) const { return std::exp(-sq((y - 1.075f)/(y < 1.075f ? .075f : .095f))); }
    float hipW(float y) const { return std::exp(-sq((y - 1.015f)/.040f)); }
    float across(float y) const { return 1 + wide*cage(y) + waist*(loin(y) + .25f*std::exp(-sq((y - 1.185f)/.055f))); }                       // times the half width
    float aside(float y) const { return .55f*flare*hipW(y) + .50f*gut*belly(y); }                  // plus this
    float ahead(float y) const { return deep*(sst(1.04f,1.20f,y)*(1 - .70f*sst(1.35f,1.47f,y))*(1 - sst(1.47f,1.51f,y))) + gut*belly(y); }
    Vec3 cageMark(const Vec3& p) const { return Vec3(p.x*across(p.y) + (p.x > .03f ? aside(p.y) : 0), p.y, p.z + ahead(p.y)*sst(-.02f,.045f,p.z)); }
    // a point of the wing of the hip bone or of what hangs on it; nothing moves at the socket and beside the sacrum
    Vec3 wing(const Vec3& p) const { const float k = sst(.965f,1.045f,p.y)*sst(.045f,.100f,p.x); return p + Vec3(flare*k, -.6f*flare*k, 0); }    // a broad pelvis is also a low one
};
