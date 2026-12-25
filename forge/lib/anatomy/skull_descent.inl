// skull_descent.inl - skulls of people whose families come from different parts of the world. Included by skull.h inside anat::skull. Owner: anat-skull.
// A descent moves the MEAN of a few numbers of Who::v by part of a standard deviation; the person's own numbers stay on top, and they spread
// more widely than the means lie apart, so nobody is a type. Shares may be mixed. Values and sources: docs/anatomy/skull.md, "Descent".
enum class Descent { Europe, EastAsia, Africa, SouthAsia, America, Count };
inline void descend(Variation& v, Descent d, float share = 1) {
    struct Row { float length, width, height, forehead, brow, face, cheek, jaw, socket, bite, noseLength, noseWidth, bridge, tilt; };
    static const Row row[(int)Descent::Count] = {
        {   0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0 },
        { -1.1f, .5f,  .3f,  .1f, -.6f,  .2f,  .9f,  .2f,  .2f,  .4f,  0,   .6f,-1.2f,  .5f },      // Thai series against the European one, both sexes; the length is halved: long heads are common further north
        { -.3f, -.5f, -.4f,  .3f, -.4f, -.1f, -.1f,  0,    0,   1.4f, -.5f,  .9f,-1.1f,  0 },
        { -.3f, -.3f, -.2f,  0,   -.3f, -.2f, -.3f, -.4f,  .2f,  .2f,  0,   .2f, -.1f,  0 },
        { -.4f,  .4f, -.3f, -.4f,  0,    .3f, 1.0f,  .4f,  0,    .3f,  .2f,  .3f, -.3f,  .3f } };
    const int i = (int)d; if (i <= 0 || i >= (int)Descent::Count) return; const Row& r = row[i]; share = saturate(share);
    auto add = [share](float& q, float by) { q = clampf(q + by*share, -2.5f, 2.5f); };
    add(v.headLength, r.length); add(v.headWidth, r.width); add(v.headHeight, r.height); add(v.forehead, r.forehead); add(v.brow, r.brow); add(v.faceLength, r.face); add(v.cheekWidth, r.cheek); add(v.jawWidth, r.jaw);
    add(v.socketHeight, r.socket); add(v.bite, r.bite); add(v.noseLength, r.noseLength); add(v.noseWidth, r.noseWidth); add(v.noseBridge, r.bridge); add(v.eyeTilt, r.tilt);
}
