// leg_soft.inl - the fat that gives hip, groin, buttock, knee and foot their outline
// where neither bone nor muscle does. Included by leg.h inside anat::leg. The even
// layer under the skin belongs to skin_fat.inl; here are only the pads with a shape
// of their own. Sizes from general anatomical knowledge, from memory.
inline void softParts(Body& b) {
    const Build B(b); const bool f = B.f; const float fat = clampf(b.who.shape.fat, 0, 2), full = std::min(fat, 1.f);
    const int pelvis[2] = { b.rig.pelvis, b.rig.pelvis }; const Vec3 T = b.at("trochanter")*1000.f;
    auto put = [&](const char* n, const int bone[2], Form& q) { Vec3 lo, hi; q.box(lo, hi); b.pair(n, Layer::Fat, bone, q.field(), lo, hi); };
    {   // ---- over the trochanter: the widest place of a woman; fills the notch between the tensor, the outer vastus and the great gluteus
        const float X = T.x + (f ? 16 + 24*full : 11 + 12*full), big = 3*B.thighBig; Form q;
        q.egg(mm(X - 44, 892, -10), 44, 92, 50, 14); if (f) q.egg(mm(X - 45, 945, -14), 43, 66, 46, 24); q.egg(mm(X - 50 + big, f ? 800 : 822, -2), 44, f ? 84 + 30*full : 84, 46, 26); put("hip_fat", b.rig.thigh, q); }
    {   // ---- the lower half of the buttock: it hangs over the hamstrings, which makes the fold
        const float s = (f ? .97f : .90f) + .10f*full + .05f*clampf(b.who.v.buttocks,-2.f,2.f) + .08f*(std::min(b.who.shape.muscle[kGluteMuscles],2.f)-.5f) - .05f*B.old;
        Form q; q.egg(mm(74,896,-66), 44*s, 43*s, 42*s, 10); q.egg(mm(92,915,-52), 40*s, 46*s, 38*s, 18); put("seat_fat", pelvis, q); }
    {   // ---- between the legs: the pelvic floor from the pubic bone to the seat bones, what lies on it, and the mound before it.
        // A lean body needs the floor too: the skin looks for its outside from the axis, and an open hollow there reads as the outside.
        Form q; auto k = [](float x, float y, float z, float rx, float rz) { return Bead{mm(x,y,z), rx*.001f, rz*.001f, kX}; };
        q.rope({ k(17,910,44,18,15), k(13,888,32,15,17), k(13,878,8,15,16), k(14,883,-16,14,15), k(19,897,-36,14,13), k(25,908,-54,13,12) }, 10); q.egg(mm(13,908,55), 28, 26, f ? 15.f : 12.f, 12);
        q.egg(mm(24,930,-14), 34, 34, 38, 12); put("groin_fat", pelvis, q); }
    {   // ---- along the fold of the groin, from the front spine of the hip bone to the pubic bone
        const Vec3 A = b.at("asis"), P = b.at("pubis"), d = P - A; Form q; auto k = [&](float t, float r, float down, float in) { return Bead{A + d*t + Vec3(0,-down,-in)*.001f, r*.001f, r*.001f, kX}; };
        q.rope({ k(.12f,9,14,12), k(.40f,14,16,10), k(.70f,16,13,9), k(.92f,14,6,8) }, 8); put("inguinal_fat", pelvis, q); }
    {   // ---- the hollow under the groin where the vessels run
        Form q; const float g = 5*B.thighBig; q.egg(mm(58,898,36 + .6f*g), 29, 44, 21, 8); q.egg(mm(78,862,42 + g), 30, 52, 22, 16); put("femoral_fat", b.rig.thigh, q); }
    {   // ---- inner side of the knee, under the drop of the inner vastus, and beside the kneecap
        const float s = (f ? 2.f : 0.f) + 6*full + 7*std::max(0.f, fat-1); Form q; q.egg(mm(63 - .5f*s, 540, 2), 10 + s, 40, 26 + s, 10); const float d = 13 + .5f*s; q.egg(mm(72,522,27), d, 27, d, 12); if (fat > .6f) { const float g = 15*std::min(fat-.6f, 1.f); q.egg(mm(66,502,20), 8+g, 24+g, 10+g, 12); } put("knee_fat", b.rig.calf, q); }

    {   // ---- over the two ankle bones: smoothing the skin of the foot would level them, so they stand out a little further here
        const Vec3 L = b.at("malleolus_lat"), M = b.at("malleolus_med"); const float o = 3.5f - 1.5f*full; Form q;
        q.egg(L + Vec3(o-10,2,0)*.001f, 10, 15, 11, 4); q.egg(M + Vec3(10-o,1,0)*.001f, 10, 14, 12, 4); put("ankle_fat", b.rig.calf, q); }

    // ---- foot. `e`: a little more or less with fat and age; the outline stands under 2 mm of skin.
    const Foot F{ B.foot, &B }; const float e = clampf(2.6f*(fat - .3f), -.7f, 4.f) - .8f*B.old; const Vec3 fall = normalize(Vec3(1,-.20f,0));
    auto k = [&](float x, float y, float z, float rx, float rz, Vec3 w = kX) { return Bead{F.p(x,y,z), (rx*B.foot+e)*.001f, (rz*B.deep+e)*.001f, w}; };
    {
        Form q; q.egg(F.p(95.5f,27,-33), 30*B.foot + e, 24, 25, 8);                                                    // heel
        q.rope({ k(95,150,-3,20,22), k(95,118,-3,21.5f,27), k(94.5f,92,-2,22,32), k(95,66,-8,26,34), k(95.5f,42,-18,26,30) }, 12);                    // round the ankle, up to the leg; the knobs of the ankle stay outside
        q.rope({ k(94,56,8,26,26,fall), k(92,48,30,29,29,fall), k(91,43,48,31,25.5f,fall), k(91,37.5f,70,34,21,fall), k(93,30.5f,98,39,16,fall), k(95,24,126,43,12,fall), k(95,20,146,41,10,fall) }, 12);        // instep down to the toes
        q.egg(F.p(118,40,-8), 8*B.foot + e, 18, 27, 10);                                                               // under the outer ankle, round the tendons
        q.egg(F.p(58,3,44), 34*B.foot, 21 - .5f*e, 62, 12, true);                                                       // the arch: open on the inner side
        q.rope({ k(111,16,-30,14,12), k(121,14.5f,0,13,11), k(127,14.5f,40,12,11), k(130,14.5f,85,12,11), k(131,14.5f,122,12.5f,11) }, 9);                         // the outer edge stands on the floor
        q.rope({ k(64,16.5f,142,16,13,kZ), k(82,15,146,15,12,kZ), k(104,14.5f,140,15,11.5f,kZ), k(124,14.5f,127,14,11.5f,kZ), k(131,15,120,12,11,kZ) }, 8);        // ball
        put("foot_fat", b.rig.foot, q);
    }
    for (int i = 0; i < 5; ++i) {   // ---- toes: broad flat pulp under the last bone; they stand close, so they take none of `e` and leave room for the thicker skin of the stout
        const Vec3 *t = kToe[i]; const int n = i ? 3 : 2; Form q; static const float w[5] = { 13.2f, 7.7f, 7.2f, 6.8f, 6.7f }; const float r = w[i] - 1.3f*std::max(e, 0.f); const Vec3 E = t[n], M = t[n-1];
        if (!i) { const float o = .7f*e; q.rope({ k(t[0].x+.5f,18.5f,146,14-o,12-o), k(t[1].x-1,17.5f,166,12.2f-o,11.4f-o), k(M.x,14.8f,181,13.4f-o,11-o), k(E.x,12.6f,193,12.4f-o,9.2f-o), k(E.x,11.4f,199,8.5f-o,6.8f-o) }, 5); }
        else q.rope({ k(t[0].x,18.5f,t[0].z-3,r+.2f,r+1.6f), k(t[1].x-.3f,19,t[1].z-6,r*.96f,r), k(M.x,15.2f,M.z,r,r*1.02f), k(E.x,11,E.z-3,r*1.02f,r*.96f), k(E.x,10,E.z+1.5f,r*.70f,r*.68f) }, 4);
        put(("toe_fat_" + std::to_string(i+1)).c_str(), b.rig.toe, q);
    }
}
