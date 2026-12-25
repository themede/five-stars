// leg_who.inl - how this leg differs from the typical one: person, muscle, tension,
// age. Included by leg.h inside anat::leg. Everything else reads its numbers here.
// The spreads are explained in docs/anatomy/leg.md.
struct Build {
    bool f; float bone, foot, deep, lift, thighS, calfS, thighBig, calfBig, thighT, calfT, high, old, crest;
    explicit Build(const Body& b) {
        const Who& w = b.who; f = w.female; old = saturate((w.age - 45)/40.f);
        bone = vary(1, .05f, w.v.boneThick);                       // thickness of every leg bone
        foot = (f ? .93f : 1.f)*vary(1, .05f, w.v.feet);            // breadth of the foot
        deep = vary(1, .04f, w.v.feet);                            // its bones top to bottom
        lift = vary(0, 2.f, w.v.feet) - 5*old;                      // the inner arch, mm; it sinks with age
        // muscle 0 .. 1 is a tenth either way, 1 .. 2 grows by as much again and more; bones and tendons take no part
        auto size = [&](MuscleGroup g, float most) { const float m = clampf(w.shape.muscle[g], 0, kMaxMuscle); return (m < .5f ? .82f + .36f*m : m < 1 ? .90f + .20f*m : 1.10f + (most - 1.10f)*(m - 1))*(f ? .955f : 1.f)*(1 - .11f*old); };
        thighS = size(kThighMuscles, f ? 1.20f : 1.30f); calfS = size(kCalfMuscles, f ? 1.21f : 1.33f)*vary(1, .065f, w.v.calf);
        thighBig = saturate(w.shape.muscle[kThighMuscles] - 1); calfBig = saturate(w.shape.muscle[kCalfMuscles] - 1); if (f) { thighBig *= .65f; calfBig *= .65f; }      // the strongest woman does not reach the strongest man; the arm has the same ratio
        thighT = saturate(w.tense[kThighMuscles]); calfT = saturate(w.tense[kCalfMuscles]);
        high = vary(0, -9, w.v.calf);                                // a full calf reaches further down, a lean one sits high; mm
        crest = std::max(0.f, w.shape.muscle[kThighMuscles] - .5f);  // heavy muscle roughens the line it hangs on; mm
    }
    static float knee(float y) { return smooth(480, 525, y); }       // 0 calf .. 1 thigh, y in mm
    static float smooth(float a, float c, float x) { const float t = saturate((x-a)/(c-a)); return t*t*(3-2*t); }
    float size(float y) const { return lerpf(1.f, lerpf(calfS, thighS, knee(y)), smooth(60, 170, y)); }
    float big(float y) const { return lerpf(calfBig, thighBig, knee(y)); }
    float tense(float y) const { return lerpf(calfT, thighT, knee(y)); }
    // How far a bead belongs to the belly: tendons keep their size.
    static float belly(float thickMm) { return saturate((thickMm - 3.6f)/5.f); }
    // The calf slides up or down between the knee and the ankle, its ends stay.
    float slide(float y) const { return y + high*smooth(180, 330, y)*(1 - smooth(400, 500, y)); }
    // Height of a point of the foot with this arch: the ankle joint, the heel and the balls of the toes stay.
    float arch(float x, float y, float z) const {
        return y + lift*smooth(0, 52, z)*(1 - smooth(70, 146, z))*lerpf(1.f, .35f, saturate((x-70)/60))*(1 - smooth(68, 100, y))*saturate(y/28); }
};
