// skull_bones.inl - braincase, face bones, jaw. Included by skull.h inside anat::skull. Owner: anat-skull.
// Millimetres on the head ruler (HeadFrame), x >= 0. Breadths, chords and heights are general craniometry from
// memory (docs/anatomy/skull.md); the points between them were set by eye against the look of a skull.

struct Head {
    HeadFrame h; Star vault, face; Bent jaw; std::vector<P2> nose;
    std::vector<Rod> rods; Rod brow, rim, temporalLine, zygRoot, mast, styloid, nuchal, pteryg, frontalProc, canineRoot;
    Rod cheekUp, cheekIn, arch, cheekLow, condyleNeck, oblique, wing;

    static std::vector<Vec3> vaultPoints(bool f) {
        std::vector<Vec3> p = {
            // midline, from the root of the nose over the top to the hole at the base
            {0,27,94}, {0,45,f?97.5f:97.5f}, {0,58,f?98.5f:95.f}, {0,72,f?95.5f:90.f}, {0,92,f?83.f:76.f}, {0,f?111.f:108.f,f?56.f:55.f}, {0,f?120.f:119.f,27}, {0,122.2f,-6}, {0,117.5f,-38}, {0,100,-63}, {0,70,-81},
            {0,46,-86}, {0,24,-83}, {0,4,-76}, {0,-13,-58}, {0,-22,-34}, {0,-22,-10}, {0,-20,10}, {0,-10,28}, {0,0,48},
            // side of the forehead and its bump
            {20,44,96}, {27,68,f?91.5f:85.f}, {36,42,88}, {46,60,71}, {30,f?98.5f:95.f,63}, {47,40,76}, {54,70,50}, {49,30,66},
            // the wall and its widest place
            {40,f?110.f:108.f,20}, {58,86,8}, {59,60,38}, {70.5f,52,-22}, {68,66,-20}, {62,88,-26}, {42,110,-22}, {67,40,6}, {65,22,2}, {66,24,-26}, {56,38,42}, {61,2,-4}, {50,14,52}, {56,8,24}, {44,2,48},
            // back of the head
            {46,96,-52}, {60,62,-52}, {40,70,-71}, {32,40,-81}, {54,36,-60}, {30,16,-75}, {56,8,-42}, {46,2,-58}, {28,-13,-56}, {38,-16,-34},
            // base
            {52,-8,8}, {42,-16,-8}, {36,-12,28}, {26,-4,46}, {20,-20,-20} };
        return p;
    }
    static std::vector<Vec3> facePoints() { return {
            {0,-46,94}, {0,-34,91.5f}, {0,-22,93}, {0,0,95}, {0,14,95}, {12,-46,91.5f}, {12,-32,88.5f}, {14,-15,88}, {13,0,90}, {11,13,92},
            {20,-46,87}, {21,-32,84}, {25,-18,80}, {27,-7,83}, {28,0,88}, {29,-46,69}, {30,-34,69}, {33,-22,71}, {34,-11,81}, {38,-12,73}, {38,-3,79},
            {31,-46,50}, {31,-34,44}, {30.5f,-15,49}, {32,-3,54}, {20,-30,38}, {0,-26,40}, {0,-46,60}, {18,-46,55}, {0,12,60}, {20,7,64}, {12,-5,36} }; }

    explicit Head(const Who& w) : Head(w, w.female) {}
    Head(const Who& w, bool f) : h(w), vault(Vec3(0,50,5), Vec3(69,71,92), vaultPoints(f), 2e-3f), face(Vec3(0,-18,64), Vec3(34,30,30), facePoints(), 1e-3f, .7f),
        // the arch of the lower jaw from above (its middle surface) and its side view
        jaw({{0,86},{f?5.6f:7.5f,f?84.4f:84.3f},{f?11.4f:15.f,f?78.f:78.f},{f?18.4f:22.5f,f?66.5f:67.5f},{f?27.6f:30.f,f?51.f:53.f},{f?37.f:38.f,35.5f},{45,18},{f?46.f:47.5f,8},{f?47.f:48.f,0}},
            f ? std::vector<P2>{{110,-93},{88,-93},{82,-91.8f},{70,-87.4f},{56,-82.2f},{42,-76.5f},{30,-69.5f},{20,-63.5f},{12,-57},{5.5f,-48},{1.5f,-36},{0,-20},{2,-9},{7,-6},{12,-9},{17,-16},{23,-16},{28,-8},{31,-3},{33.5f,-10},{33.5f,-25},{35,-40},{39,-51},{46,-56.5f},{60,-60},{75,-62},{88,-63},{110,-63}}
              : std::vector<P2>{{110,-96},{88,-96},{80,-95.5f},{68,-92.5f},{55,-87.5f},{42,-81},{31,-74.5f},{22,-71},{14,-68.5f},{7,-63},{2.5f,-53},{.5f,-38},{0,-20},{2,-9},{7,-6},{12,-9},{17,-17},{23,-17},{28,-8},{31,-1},{34,-9},{34,-25},{36,-40},{40,-51},{47,-56.5f},{60,-60},{75,-62},{88,-63},{110,-63}}),
        nose(curve({{0,9},{4.2f,6.5f},{6.8f,0},{10.2f,-9},{12.4f,-16.5f},{11,-22},{6.5f,-24.6f},{2.5f,-23},{0,-22.5f},{-4,-22},{-4,9}}, true, 5)),
        brow(f ? std::vector<Knot>{{{2,34,93.5f},3.5f,2.5f},{{16,38,93.5f},3.5f,2.4f},{{28,41,89},3.4f,2.2f}} : std::vector<Knot>{{{0,33,96.5f},7,5},{{9,35,97},6.5f,4.8f},{{21,39.5f,95.5f},6,4.6f},{{33,41.5f,90},4,3}}, Vec3(0,1,0)),
        rim({{{10,26,93},3.5f,3.5f},{{15,33,93},3.6f,3.6f},{{24,37.2f,92.5f},3.3f,3.4f},{{34,37,90.5f},3.2f,3.4f},{{43,33,85.5f},3.4f,3.6f},{{49,25.5f,79.5f},3.8f,3.6f},{{50.5f,19,77},3.6f,3.2f}}, Vec3(0,1,0)),
        temporalLine({{{50,24,78},2.4f,3.4f},{{48.2f,34,75},1.5f,3},{{49.6f,46,68},.9f,3},{{52.6f,62,50},.6f,2.8f},{{53.5f,79,24},.5f,3.f},{{57.5f,88,-4},.5f,3.f},{{60.f,82,-34},.5f,3.f},{{60.f,66,-56},.5f,3.f}}, Vec3(0,0,1)),
        zygRoot({{{61,4,-14},3,3},{{63.5f,2.5f,-3},3.2f,3},{{64.f,.5f,8},3.4f,2.8f},{{64.3f,-1,20},3.8f,2.2f}}, Vec3(0,1,0)),
        mast(f ? std::vector<Knot>{{{55,-1,-21},11,11},{{52.5f,-20,-15.5f},5,5}} : std::vector<Knot>{{{56,-1,-22},13,13},{{53.5f,-24,-16},6.2f,6.2f}}),
        styloid({{{46,-8,-5},4.f,4.f},{{44,-22,0},2.6f,2.6f},{{41.5f,-34,5},2.f,2.f}}),
        nuchal(f ? std::vector<Knot>{{{0,3,-75},4,2},{{28,7,-69},4,1.8f},{{50,3,-46},4,2}} : std::vector<Knot>{{{0,3.5f,-75},5,3.2f},{{12,6,-73},4,2},{{30,7.5f,-67.5f},4,2},{{50,3,-46},4,3}}, Vec3(0,1,0)),
        pteryg({{{14,-4,38},7,3.6f},{{15,-20,38},6.5f,2.6f},{{16,-35,37},5,1.8f}}, Vec3(0,0,1)),
        frontalProc({{{17,-3,87.5f},3.8f,2.6f},{{13.5f,8,90.5f},3.6f,2.8f},{{10,18,91.5f},3.2f,2.6f},{{7.5f,26,92.5f},3,2.6f}}),
        canineRoot({{{18.8f,-48,85.6f},3.4f,3.4f},{{18.4f,-36,84.4f},3,3},{{17.5f,-26,84.5f},2,2}}),
        cheekUp({{{47,-9,76},9,5},{{48.5f,0,77.5f},6.6f,3.8f},{{49.8f,9,78},4.8f,3.2f},{{50.3f,20,77.5f},3.6f,3.2f}}, Vec3(.6f,0,-.8f)),
        cheekIn({{{29,-5,84.5f},3.2f,1.4f},{{38,-8,80},8,3.6f},{{47,-10,75.5f},9.5f,4.6f}}, Vec3(0,1,0)),
        arch({{{47,-10,75},9.5f,4.6f},{{54,-9.5f,67},8.f,3.6f},{{60.2f,-6.5f,54},5.6f,2.7f},{{63.2f,-3.5f,40},3.9f,2},{{64.1f,-1.5f,28},3.8f,2.1f},{{64.3f,-1,18},3.8f,2.3f}}, Vec3(0,1,0)),
        cheekLow({{{38,-16.5f,71},3.6f,3.6f},{{45,-16.5f,70.5f},5,4.4f},{{53,-13,66},3.4f,2.8f}}, Vec3(0,1,0)),
        condyleNeck({{{49,-20,5},5.5f,2.8f},{{49.5f,-12,5},5,3.6f},{{50,-6,6},4.2f,5.5f}}, Vec3(0,0,1)),
        oblique({{{42,-30,30},2.f,1.2f},{{39,-50,38},3,2.8f},{{35,-62,48},3,2.4f},{{31,-72,58},2.4f,1.8f}}, Vec3(0,1,0)),
        wing({{{47.5f,14,76},14,3.4f},{{45,14,66},15,3.4f},{{43,14,54},16,4},{{42,14,44},14,4}}, Vec3(0,1,0)) {
        // what a warp cannot say: the strength of ridges, the thickness of bone
        const float b = h.v.brow, t = h.v.boneThick; stout = 1 + .06f*t; turned = (f ? .6f : 2.6f) + .9f*h.v.jawAngle;
        brow.grow(std::max(.55f, 1 + .13f*b), Vec3(0,0,b*(f ? .7f : 1.2f))); rim.grow(1 + .04f*b + .02f*t);
        for (Rod* r : { &temporalLine, &zygRoot, &arch, &cheekLow, &cheekUp, &oblique, &condyleNeck }) r->grow((1 + .05f*t)*(f ? .93f : 1.f)); if (f) { rim.grow(.88f, Vec3(-.5f,0,-1.5f)); oblique.grow(1, Vec3(-1.9f,0,-.4f)); }
        nuchal.grow(1 + .08f*t + .05f*b); mast.grow(1 + .06f*t);
    }
    float stout = 1, turned = 0;                         // thickness of the jaw, how far its angle turns out

    static float cone(const Vec3& p, const Knot& a, const Knot& b, float thin) {        // round cone, flattened in x
        const Vec3 q((p.x-a.p.x)/thin, p.y-a.p.y, p.z-a.p.z), d((b.p.x-a.p.x)/thin, b.p.y-a.p.y, b.p.z-a.p.z); const float t = saturate(dot(q,d)/dot(d,d)); return (length(q-d*t) - lerpf(a.rx,b.rx,t))*thin;
    }

    // The hollow of the eye: a rounded square mouth that narrows inwards and back. dOut > 0 makes it wider.
    float orbit(const Vec3& p) const {
        const Vec3 o(30.8f,18,86), a(12.5f,20,42); const float t = (o.z - p.z)/(o.z - a.z), u = saturate(t); if (t > 1.05f) return length(p - a);
        const Vec3 c = lerp(o, a, t < 0 ? 0.f : t); const float s = std::max(.10f, std::sqrt(std::max(0.f, 1 - u*u))*(1 - .28f*u) + .06f*std::sin(kPi*saturate(u*4))) * (t < 0 ? 1 - .10f*t : 1.f);
        const float x = p.x - c.x, y = p.y - c.y + x*(.14f - .13f*h.v.eyeTilt)*(1-u), rx = 19.6f*s, ry = 17.f*s;        // droops to the outside
        const float e = clampf((h.f ? 2.4f : 2.7f) + (h.v.brow > 0 ? .28f : .4f)*h.v.brow, 2.05f, 4.f), k = std::pow(std::pow(std::fabs(x)/rx, e) + std::pow(std::fabs(y)/ry, e), 1/e);      // a heavy brow goes with square sockets
        return (k - 1)*std::min(rx,ry)*.85f;
    }
    float noseHole(const Vec3& p) const { const float away = std::max(p.x-13, std::max(p.y-10, -26-p.y)); if (away > 4) return away; const float d = polygon(nose, p.x, p.y); return smax(d, 57 - p.z, 5); }

    float cranium(const Vec3& w) const {
        const Vec3 p(std::fabs(w.x), w.y, w.z); float d = vault(p);
        if (p.z > 20 && p.y > -30 && p.y < 90) {
            if (p.z > 55) { d = smin(d, brow(p), h.f ? 10.f : 9.f); d = smin(d, rim(p), 7); d = smin(d, blob(p, Vec3(0,15,68), Vec3(13,17,22)), 8); }
            d = smin(d, wing(p), 5);
        }
        if (p.y > 15 && p.z > -50) d = smin(d, temporalLine(p) + (h.f ? 2.4f : 1.6f) + 3.6f*(1 - sst(-55,55,p.z)), 9);      // strong at the brow, lost on the side of the vault
        if (p.y < 25) {
            d = smin(d, zygRoot(p), 5); if (p.z < 12) { d = smin(d, cone(p, mast.k.front(), mast.k.back(), .72f), 7); d = smin(d, nuchal(p), 12); }
            d = smin(d, blob(p, Vec3(17,-25,1), Vec3(6,6,11)), 5); d = smin(d, pteryg(p), 6); d = smin(d, blob(p, Vec3(0,-8,30), Vec3(15,11,22)), 8);
            d = smax(d, -blob(p, Vec3(0,-28,-13), Vec3(15,15,17.5f)), 3);        // the great hole
            d = smax(d, -blob(p, Vec3(50,-10,7.5f), Vec3(12,9,8.5f)), 6);        // the socket of the jaw
            d = smax(d, -(sdCapsule(p, Vec3(66,-1.5f,-7), Vec3(46,1,-5), 3.6f)), 2);      // the ear canal
            d = smin(d, styloid(p), 3);
        }
        if (p.z > 36) { const float o = orbit(p), was = d; d = smax(d, -o, 3.f); if (p.x > 36 && p.y > 14) d = smin(d, smax(smax(std::fabs(o-1.4f) - 1.3f, was - 1.f, 1), blob(p, Vec3(48,29,75), Vec3(10,16,16)), 2), 2);      // the outer wall is a shell round the socket: a wide or square one cannot break through
            if (p.y < 14) d = smax(d, -noseHole(p), 1); }
        return d;
    }
    float maxilla(const Vec3& w) const {
        const Vec3 p(std::fabs(w.x), w.y, w.z); float d = face(p);
        d = smin(d, frontalProc(p), 5); d = smin(d, canineRoot(p), 7);
        for (float a : {0.f, 1.f}) d = smin(d, sdCapsule(p, Vec3(4.5f+a*8,-46,91.6f-a*2.6f), Vec3(4.2f+a*7.4f,-36,88.6f-a*2.4f), 1.9f), 7);      // roots of the front teeth
        d = std::max(d, -45.5f - p.y); d = smax(d, -blob(p, Vec3(0,-49,60), Vec3(20,14,28)), 3);      // cut for the teeth, vault of the palate
        d = smax(d, -orbit(p), 3.f); d = smax(d, -noseHole(p), 2.4f);
        d = smin(d, cone(p, {Vec3(0,-24.5f,88),3,3}, {Vec3(0,-24.f,92.6f),1.7f,1.7f}, 1.f), 3);      // the spine under the nose
        d = smin(d, blob(p, Vec3(0,-10,66), Vec3(2.2f,17,17)), 3); d = smin(d, blob(p, Vec3(8.4f,-13,70), Vec3(3.2f,4,13)), 3);      // the wall between the nostrils, the lower shells
        return d > 3 ? d : smax(d, -cranium(w) - .3f, 2.4f);
    }
    float zygomatic(const Vec3& p) const {
        float d = smin(smin(cheekUp(p), cheekIn(p), 9), smin(arch(p), cheekLow(p), 10), 9); d = smin(d, blob(p, Vec3(46,-10,73), Vec3(10,9.5f,4.6f)), 8);
        d = smax(d, -orbit(p), 3.f); return d > 3 ? d : smax(smax(d, -cranium(p) - .3f, 2.4f), -maxilla(p) - .3f, 2.4f);
    }
    float nasal(const Vec3& p) const {
        // a narrow roof: ridge on the midline, going down and forward, wider at the lower end
        const float t = saturate((27 - p.y)/23), ridge = lerpf(97.f, 107.5f, t) - 2.2f*std::sin(kPi*t), side = .55f + .35f*(1-t);
        const float x = std::max(0.f, p.x), top = p.z - (ridge - x*x*.10f - x*side*.75f), wide = 7.4f + 2.4f*t*t - .8f*std::sin(kPi*t);
        float d = smax(smax(top, -top - 6.f, 1.5f)*.72f, smax(p.y - 27, 3.5f - p.y - x*.25f, 1), 2.4f); d = smax(d, p.x - wide, 2);
        if (d > 3) return d;
        return smax(smax(d, -.3f - p.x, .8f), smax(-cranium(p), -maxilla(p), 1.5f) - .8f, 1.8f);
    }
    float mandible(const Vec3& w) const {
        const Vec3 p(std::sqrt(w.x*w.x + 1.f) - 1.f, w.y, w.z); const bool f = h.f; const float end = jaw.along(36);
        auto half = [&](float s, float y) { const float r = sst(end-14, end+8, s), body = lerpf(6.4f, 4.4f, sst(-90,-62,y)); return stout*lerpf(body, lerpf(3.4f, 2.6f, sst(-60,-25,y)), r); };
        auto lean = [&](float s, float y) {                                       // teeth stand further in than the lower edge, the angle turns out
            const float r = sst(end-20, end+6, s), up = saturate((y+96)/36), chin = 1 - sst(8, 24, s);
            return lerpf(lerpf(1.6f, -3.6f, up), 0.f, r) + chin*(1.2f + 2.8f*up - (f ? 1.8f : 2.4f)*HeadFrame::bump((y+72)/13)) + r*turned*(1 - sst(-68,-46,y)); };
        float d = jaw.eval(p, half, lean, 3.2f);
        d = smin(d, blob(p, f ? Vec3(0,-85,87) : Vec3(0,-88,88), f ? Vec3(6,6,4.6f) : Vec3(9,7,6)), 7);
        d = smin(d, f ? blob(p, Vec3(3.5f,-90,85), Vec3(5,3,4)) : blob(p, Vec3(11,-92,84.5f), Vec3(5.5f,4,5)), 6);
        d = smin(d, condyleNeck(p), 4); d = smin(d, blob(p, Vec3(50.5f,-4.5f,7), Vec3(10,3.6f,4.4f)), 4); d = smin(d, oblique(p), 6);
        return smax(d, -sdCapsule(p, Vec3(30,-76,74), Vec3(26,-76.6f,71.6f), 1.8f), 2.5f);
    }
};
