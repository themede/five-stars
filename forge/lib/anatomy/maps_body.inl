// maps_body.inl - what the skin below the neck has that a face has not: palms and soles, knuckles, knees, elbows,
// nipples, nails, arms that see the sun. The base (two pigments, mottling, pores, net of lines) is maps_skin.inl's,
// so the tone runs on from the neck without a step. Part of maps.h. Amounts 0 .. 1, filled by the recipe.
struct Limb {
    float palm = 0, joint = 0, areola = 0, nail = 0, tip = 0, sun = 0, fold = 0;      // fold: armpit, groin, between the buttocks
    float along = 0, wrinkle = 0;                                                     // metres along the finger and how much its joint is wrinkled there
    void pigments(const Vec3& p, float melanin, float blood, float& M, float& H, float& V) const {
        const float wide = fbm(p*9.f, 3), veins = saturate(.45f + fbm(p*26.f + Vec3(4,1,2), 3));
        M *= 1 + .07f*wide + .16f*sun + .30f*joint + .20f*fold; H *= 1 + .10f*wide; V += .045f*veins*(1 - palm);
        H += blood*(.42f*joint + .50f*tip + .10f*fold); M += areola*(.30f + .35f*melanin); H += areola*.45f;
        // Palms and soles hardly tan, however dark the rest is, and the blood shows through.
        M = lerpf(M, .10f + .22f*melanin, palm*.85f); H += palm*blood*(.30f + .22f*fbm(p*70.f, 2));
    }
    // metres, on top of the relief all skin has
    float relief(const Vec3& p, float fine) const {
        const float seen = saturate(1.6f - 1.2f*fine/.0006f); float h = 0;
        if (wrinkle > 0) { const float s = std::sin(along*2*kPi/.0021f + 2.2f*noise(p*300.f)); h -= .00012f*wrinkle*saturate(s)*seen; }
        if (palm > 0) h -= .00007f*palm*(1 - step01(0, .10f, std::fabs(noise(p*62.f + Vec3(1,1,1)*noise(p*20.f)))))*seen;       // the net of lines of a palm
        if (areola > 0) h += .00035f*areola*saturate(noise(p*620.f))*seen;
        return h*(1 - nail);
    }
};
