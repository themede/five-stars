// face_people.inl - faces of different descent. Included by face.h.
// Each line shifts the middle of a group in the same standard deviations that Variation uses; the person's own numbers stay on top,
// so two people of one group differ as much as any two people and the groups overlap widely. Sources and doubts: docs/anatomy/face.md.
enum class Descent { Any, European, African, EastAsian, SouthAsian, NativeAmerican, MiddleEastern, Count };
inline const char* name(Descent d) { static const char* n[] = { "any", "European", "African", "East Asian", "South Asian", "Native American", "Middle Eastern" }; return n[(int)d]; }
inline void descend(Variation& v, Descent d, float share = 1) {
    struct Shift { float Variation::*f; float by; }; typedef Variation V; std::vector<Shift> s;
    switch (d) {
        case Descent::European:       s = { {&V::noseBridge,.6f}, {&V::noseWidth,-.4f}, {&V::lips,-.3f}, {&V::lidFold,-.2f} }; break;
        case Descent::African:        s = { {&V::noseWidth,2.0f}, {&V::noseBridge,-1.5f}, {&V::noseLength,-.5f}, {&V::noseTip,.2f}, {&V::lips,1.7f}, {&V::mouthWidth,.6f}, {&V::bite,1.5f}, {&V::eyeSpacing,.7f}, {&V::chin,-.4f}, {&V::brow,-.2f}, {&V::headLength,.5f}, {&V::headWidth,-.5f} }; break;
        case Descent::EastAsian:      s = { {&V::noseBridge,-1.4f}, {&V::noseWidth,.8f}, {&V::lidFold,1.6f}, {&V::eyeTilt,.8f}, {&V::cheekWidth,1.1f}, {&V::headLength,-.8f}, {&V::headWidth,.8f}, {&V::brow,-.9f}, {&V::lips,.2f}, {&V::eyeSpacing,.7f}, {&V::eyeSize,-.5f} }; break;
        case Descent::SouthAsian:     s = { {&V::eyeSize,.6f}, {&V::noseWidth,.5f}, {&V::lips,.4f}, {&V::noseTip,-.3f}, {&V::lidFold,-.3f} }; break;
        case Descent::NativeAmerican: s = { {&V::noseBridge,.4f}, {&V::noseWidth,.9f}, {&V::cheekWidth,1.3f}, {&V::lidFold,.9f}, {&V::lips,.2f}, {&V::noseTip,-.4f}, {&V::headWidth,.6f} }; break;
        case Descent::MiddleEastern:  s = { {&V::noseBridge,1.2f}, {&V::noseLength,.8f}, {&V::noseTip,-.6f}, {&V::brow,.3f}, {&V::eyeSize,.3f}, {&V::lidFold,.2f} }; break;
        default: return;
    }
    for (const Shift& q : s) v.*q.f = clampf(v.*q.f*(1 - .15f*share) + q.by*share, -2.5f, 2.5f);
}
