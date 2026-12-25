// arm_flesh.inl - the soft filling of elbow, wrist, palm and fingers: fat pads, webs, loose tissue. Included by arm.h.
// Without it the skin lies on bones and tendons and a hand looks like a skeleton in a glove. Sizes are written as
// they are measured on the skin, millimetres; the fat ends under that by what skin.h lays over a hand.
// Half widths at: knuckle, bone, middle joint, bone, end joint, tip (the thumb has one bone less).
// A man's forefinger is 19 mm wide at the middle joint and 16.5 at the end joint.
static const float kFingerWide[5][6] = { {12.6f,11.8f,11.7f,10.9f,10.8f,8.4f}, {11.0f,9.7f,9.5f,8.8f,8.3f,6.9f}, {11.2f,9.9f,9.7f,9.0f,8.5f,7.1f}, {10.6f,9.3f,9.1f,8.5f,8.0f,6.7f}, {9.6f,8.1f,7.9f,7.3f,7.0f,5.9f} };
static const float kHerTaper[6] = { 1, .99f, .96f, .96f, .93f, .87f };                 // a woman's finger narrows steadily to an oval tip
inline void armFat(Body& b, const Size& z, const Hand& h) {
    const float mm = .001f, g = z.hand, F = clampf(b.who.shape.fat, 0, kMaxFat), old = z.old; const int* on = b.rig.hand;
    const float skin = 1.17f*(1 - .3f*old) + (b.who.female ? .8f*(1 - .4f*old) : 0.f) + 1.6f*F*(1 - .4f*old);                   // Flesh::thickness() below the wrist
    const float more = (F > .3f ? 1.7f : 1.3f)*(F - .3f) - .5f*old - skin, swell = 1 + .09f*std::max(0.f, F - 1), worn = 1 + .6f*(h.knob - 1);              // fat fingers are thicker between the joints, thin and old ones hollow
    // How far the back of the hand lies under its tendons: they stand out on a dry or an old hand, not on a plump one.
    const float dry = clampf((b.who.female ? .1f : .4f) + 1.4f*(.3f - F) + 2.5f*old, .0f, 3.1f);
    const float lift = (2.7f*std::max(0.f, F - .5f) + (b.who.female ? .9f : 0.f))*(1 - .5f*old), edge = 3.5f*(g/h.h.girth - 1)/.15f;           // a plump back buries the tendons; the borders of the palm go with `hands`, which leaves the joints alone
    auto K = [&](Vec3 p, float a, float c, Vec3 wide) { return Sec{ p, std::max(1.f, a*g + more)*mm, std::max(1.f, c*g + more)*mm, wide }; };
    for (int f = 0; f < 5; ++f) {
        float w[6]; for (int i = 0; i < 6; ++i) w[i] = kFingerWide[f][i]*(b.who.female ? kHerTaper[i] : 1)*(1 + (i % 2 ? -.025f : .035f)*h.gnarl); const int first = f ? 0 : 1; const float deep = f ? .94f : .88f; Shape s; std::vector<Sec> k; auto R = [&](float q) { return std::max(2.5f, q*g + more)*mm*swell; };
        auto side = [&](int j) { return normalize(cross(h.along(f,j), h.back(f,j))); };
        for (int j = first; j < 3; ++j) { const int n = (j - first)*2; const Vec3 A = h.joint(f,j), C = h.joint(f,j+1), up = h.back(f,j); const bool end = j == 2;
            const Vec3 bend = j == first ? up : normalize(up + h.back(f,j-1));
            k.push_back(K(A + bend*(j == first ? -.2f*mm : 0.f), w[n]*worn, w[n]*worn*(j == first ? 1.0f : end ? .85f : .94f), side(j)));
            if (!end) { const float r = w[n+1]*swell; k.push_back(K(lerp(A,C,.5f) - up*(.5f*mm), r, r*deep, side(j)));
                const float l = length(C - A)*.5f; s.add(Lump(lerp(A,C,j ? .50f : .58f) - up*((w[n+1]*.36f)*g*mm), Vec3(R(w[n+1]*.84f), l*(j ? .74f : .62f), R(w[n+1]*.70f)), 2, side(j), h.along(f,j)), .003f); }      // the pad between two creases
            else { const float r = w[n], t = w[5]; const Vec3 d = h.along(f,j);                                   // the last bone: round pulp below, flat under the nail
                k.push_back(K(lerp(A,C,.45f) - up*(.9f*mm), r*.99f*swell, r*.80f, side(j))); k.push_back(K(C - d*((t*g*1.02f)*mm) - up*(1.3f*mm), t*1.04f, t*.84f, side(j)));
                s.add(Lump(lerp(A,C,.58f) - up*((r*.33f)*g*mm), Vec3(R(r*.88f), length(C - A)*.40f, R(r*.68f)), 2, side(j), d), .003f); } }
        s.add(Tube(k, 5), .003f); s.give(b, "finger_fat_" + std::to_string(f+1), Layer::Fat, on);
    }
    // ---- palm and wrist in one: four rays to the knuckles, the two balls, the row of pads under the fingers, the webs
    static const float root[5] = { 0, 11.5f, 4.5f, -4, -12 }; Shape p; const Vec3 Z(0,0,1), Y(0,1,0);
    const float k = .5f*(z.bone + g), w0 = b.at("j_wrist").y; auto W = [&](float up, float x, float wide, float thick) { return Sec{ z.B(x, w0 + up, .0002f), std::max(4.f, wide*k + more)*mm, std::max(4.f, thick*k + more - .35f*dry)*mm, Z }; };
    p.add(Tube({ W(-.022f,.1735f,27.0f,17.5f), W(-.004f,.1735f,28.0f,18.8f), W(.018f,.1730f,28.6f,19.0f), W(.044f,.1735f,27.6f,19.8f), W(.068f,.1738f,24.5f,18.0f), W(.090f,.1740f,19.0f,14.0f) }, 6));      // broad and flat, dies out among the muscles of the forearm
    for (float q : { -1.f, 1.f }) p.add(Tube({ {z.B(.1735f,w0 - .012f,q*.0160f),(10*k + more)*mm,(13.5f*k + more)*mm,Z}, {z.B(.1730f,w0 + .010f,q*.0170f),(10.5f*k + more)*mm,(14.0f*k + more)*mm,Z}, {z.B(.1735f,w0 + .045f,q*.0155f),(10*k + more)*mm,(13.5f*k + more)*mm,Z} }, 5), .008f);      // a wrist is a box with round corners
    for (int f = 1; f < 5; ++f) { const float w = kFingerWide[f][0]; const Vec3 base = h.at(-1.5f,30,root[f]*1.15f); auto low = [&](Vec3 c, float a, float d, float up = 1) { return K(c + Vec3(.5f*(up*lift - dry)*mm,0,0), a, d + .5f*(up*lift - dry), Z); };
        p.add(Tube({ low(h.at(-1.6f,8,root[f]), 13, 15.4f), low(lerp(base, h.joint(f,0), .25f) - Vec3(1.2f*mm,0,0), 13.2f, 15.8f), low(lerp(base, h.joint(f,0), .65f) - Vec3(3.2f*mm,0,0), 13.0f, 15.0f), low(h.joint(f,0) - Vec3(1.6f*mm,0,0), w*.94f, w*.94f, .5f) }, 5), .009f); }
    const float even = Size::smoothstepf(.55f, 1.4f, F)*(1 - .6f*old);                                          // a plump back is one cushion: the gutters between the rays fill up
    if (even > .02f) for (int f = 1; f < 4; ++f) { const Vec3 k = lerp(h.joint(f,0), h.joint(f+1,0), .5f), base = h.at(-1.5f,30,(root[f] + root[f+1])*.575f), down(-(2.8f*(1 - even) + .5f*dry - .5f*lift)*mm,0,0); auto mid = [&](Vec3 c, float a, float d) { return K(c + down, a, d + .5f*(lift - dry), Z); };
        p.add(Tube({ mid(base - Vec3(1.4f*mm,0,0), 12.0f, 15.4f), mid(lerp(base, k, .40f) - Vec3(2.4f*mm,0,0), 12.0f, 15.2f), mid(lerp(base, k, .78f) - Vec3(3.6f*mm,0,0), 11.0f, 13.6f) }, 5), .010f); }
    const float plump = (.5f*z.handMeat + .5f)*(1 + .05f*clampf(b.who.v.calf, -2.5f, 2.5f));                                                                   // the balls follow their muscles
    p.add(Tube({ K(h.at(-5,12,15),12.5f*plump,12.0f*plump,Z), K(h.at(-10.5f,30,23),14.5f*plump,14.0f*plump,Z), K(lerp(h.joint(0,0),h.joint(0,1),.80f) + h.back(0,0)*(-2.5f*mm),13.4f*plump,12.4f*plump,normalize(cross(h.along(0,0),h.back(0,0)))), K(lerp(h.joint(0,0),h.joint(0,1),.96f) + h.back(0,1)*(-.8f*mm),11.3f,10.2f,normalize(cross(h.along(0,1),h.back(0,1)))) }, 6), .011f);
    p.add(Tube({ K(h.at(-5,12,-15),11.5f*plump,12.0f*plump,Z), K(h.at(-7.5f,34,-23.5f),12.5f*plump,13.5f*plump,Z), K(h.at(-6.5f,60,-32.0f - edge),11.0f*plump,12.0f*plump,Z), K(h.at(-4.5f,76,-33.0f - edge),9.6f,9.8f,Z) }, 5), .010f);
    p.add(Tube({ K(h.at(-3.4f,87,32.0f + edge),13.0f,9.2f,Y), K(h.at(-4.0f,91,9),14.0f,9.8f,Y), K(h.at(-4.6f,86,-12),13.6f,9.5f,Y), K(h.at(-4.8f,76,-33.0f - edge),12.6f,8.9f,Y) }, 5), .012f);
    for (int f = 1; f < 4; ++f) { const Vec3 o = Vec3(-6.0f,-11.5f*h.h.size,0)*mm; p.add(Tube({ K(h.joint(f,0) + o,9.6f,8.0f,Y), K(lerp(h.joint(f,0), h.joint(f+1,0), .5f) + o,8.9f,6.9f,Y), K(h.joint(f+1,0) + o,9.4f,7.7f,Y) }, 4), .007f); }      // a saddle of skin from finger to finger
    p.add(Tube({ K(h.at(-2.5f,4,18),10.5f,11.0f,Z), K(h.joint(0,0) + h.back(0,0)*(1.0f*mm),11.8f,11.4f,Z), K(lerp(h.joint(0,0),h.joint(0,1),.5f) + h.back(0,0)*(.6f*mm),11.2f,10.6f,normalize(cross(h.along(0,0),h.back(0,0)))), K(lerp(h.joint(0,0),h.joint(0,1),.93f),11.0f,10.2f,normalize(cross(h.along(0,1),h.back(0,1)))) }, 5), .010f);      // round the root of the thumb
    p.add(Tube({ K(h.at(-9,38,33),9.2f,8.7f,Z), K(h.at(-6,56,34),8.2f,7.9f,Z), K(h.at(-3,72,31),7.6f,7.5f,Z) }, 5), .012f);          // from the thumb to the forefinger
    p.add(Tube({ K(h.at(-4.5f,20,1.5f),19,12.5f,Z), K(h.at(-4.8f,42,1),24,13.2f,Z), K(h.at(-4.8f,66,-.5f),26,12.6f,Z), K(h.at(-4.6f,78,-.5f),25,11.0f,Z) }, 5), .008f);      // the fascia with its fat: the rays do not show in the palm
    p.cut(Lump(h.at(-27.0f,54,1), Vec3(6.6f - 1.4f*std::min(F, 2.f),27,20)*(g*mm)), .018f);                                                              // the hollow of the hand
    p.give(b, "palm_fat", Layer::Fat, on);
    // ---- elbow and forearm: the soft filling in front of the joint, round its knobs and between the long muscles; the point of the elbow stays bare
    const float e = b.at("j_elbow").y; Shape s; auto E = [&](float up, float d, float wide, float deep) { const float m = .5f*(z.bone + z.meat)*z.push(e + up)*(1 - .05f*old)*(1 + .06f*F); return Sec{ z.M(.1755f, e + up, d + .0016f*F), wide*m*mm, deep*m*mm, Vec3(1,0,0) }; };
    s.add(Tube({ E(-.140f,.0020f,22,18.5f), E(-.100f,.0040f,28,23.5f), E(-.055f,.0060f,28,26), E(-.025f,.0065f,33.5f,30), E(.004f,.0060f,34.5f,30.5f), E(.030f,.0050f,32.5f,30.5f), E(.062f,.0040f,26,28) }, 6)); s.give(b, "elbow_fat", Layer::Fat, b.rig.lowerarm);
    // ---- the soft back of the upper arm: a woman's twice a man's, fullest in the upper half; it hangs when there is much
    const float sY = b.at("j_shoulder").y, soft = 2.6f*old + (b.who.female ? 2.6f + 4.5f*std::max(0.f, F - .5f) : 3.0f*std::max(0.f, F - .8f))*(1 + .35f*old)*(1 - .35f*std::min(1.f, std::max(0.f, z.grow(kUpperArmMuscles) - 1)*2.5f));
    if (soft > .5f) { Shape back; auto A = [&](float down, float part, float wide) { const float m = z.meat*z.around(sY - down); return Sec{ z.M(.1790f, sY - down, -.0165f), (wide*m + .5f*soft)*mm, (17.0f*m + soft*part)*mm, Vec3(1,0,0) }; };
        back.add(Tube({ A(.070f,.35f,17), A(.105f,1.0f - .3f*old,21), A(.145f,1.0f,21), A(.190f,.55f + .4f*old,18), A(.225f,.05f + .15f*old,14) }, 6));      // with the years it hangs lower
        back.give(b, "arm_back_fat", Layer::Fat, b.rig.upperarm); }
    // ---- the two folds of the armpit, chest to arm and shoulder blade to arm. They lie as the skin is made, with the
    // arms 34 degrees out, and stay with the trunk: that is why they hang on the collarbone. In the strong, muscle fills the place.
    const float strong = std::min(1.f, (z.push(sY - .080f) - 1)/.35f), P = 1 - .12f*strong, full = (b.who.female ? 1.0f : 0.f) + 1.5f*F - 4.5f*strong; const float in = b.who.female ? -.007f : 0; Shape pit; auto V = [&](float x, float y, float d, float r) { return Sec{ Vec3(x + in, sY - y, d*P), (r + 1.5f + full)*mm, (r + full)*mm, Y }; };
    auto T = [&](float x, float y, float d) { return Sec{ Vec3(x + in, sY - y, d*P), 10*mm, 8*mm, Y }; };      // the end on the trunk: thin and sunk, so that no cap shows under the skin
    pit.add(Tube({ T(.108f,.072f,.0500f), V(.140f,.074f,.0510f,16), V(.168f,.080f,.0390f,15), V(.196f,.092f,.0290f,13) }, 6), .012f);
    pit.add(Tube({ T(.114f,.082f,-.0560f), V(.146f,.084f,-.0580f,16), V(.172f,.090f,-.0450f,15), V(.198f,.102f,-.0340f,13) }, 6), .012f);
    pit.add(Tube({ Sec{ Vec3(.150f + in, sY - .104f, .046f*P), .024f, .020f, Y }, Sec{ Vec3(.158f + in, sY - .098f, .0f), .024f, .022f, Y }, Sec{ Vec3(.152f + in, sY - .107f, -.052f*P), .026f, .023f, Y } }, 6), .018f);      // the vault between them: a cave would become a pit in the skin
    pit.give(b, "armpit_fat", Layer::Fat, b.rig.clav);
}
