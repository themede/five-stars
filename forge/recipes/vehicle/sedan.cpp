// sedan.cpp - a four door city sedan, the shape from the city car generator
// (forge/lib/car, design sheet "sedan"), painted by the forge. With taxi=1 it
// is a yellow cab of our own: checker band, roof sign, fleet number, no real
// company's marks.
//
// The car generator makes the body as one implicit surface, cuts it along the
// shut lines into shell, doors, bonnet and boot with rolled edges, and adds
// lamps, mirrors, handles, wheel wells, the cabin and the wheels. Every vertex
// carries a material number; here each (part, material) becomes forge pieces
// with a paint of its own, unwrapped by projection charts. Paints work in the
// car's own frame, so dirt sprays back from the wheels, dust settles on the
// roof and the lettering sits where a sign writer would put it.
//
// Frame: x right, y up from the ground, z forward, z = 0 half way between the
// axles. Mesh parts (one per atlas): body (with the brakes), and the four
// wheels in place; the game spins each wheel round its own centre. One wheel
// is painted (front right); the others are instances of it, turned half round
// on the left as a real wheel is, so the tyre lettering reads on both sides.
#include "../../core/forge.h"
#include "../../core/field.h"
#include "../../core/charts.h"
#include "../../lib/car/cars.h"
#include "../../lib/car/parts.h"

static cc::Parts parts;
static cc::Design design;
static int taxi = 1;
static float grimeAmt = .6f, dustAmt = .5f;
static Vec3 bodyCol(.94f,.71f,.08f);               // cab yellow, sRGB
static const char* kFleet = "7K42";                 // our own fleet number
static Vec3 plateF(0,.42f,2.3f), plateR(0,.8f,-2.4f);
struct Box { Vec3 lo = Vec3(1e9f,1e9f,1e9f), hi = Vec3(-1e9f,-1e9f,-1e9f); void add(const Vec3& p) { lo = minV(lo,p); hi = maxV(hi,p); } };
static Box lensBox[4];                              // head L, head R, tail L, tail R (by |x|, so one box per pair is enough)
static float roofY = 1.45f;
static int debugParts = 0;

// Corner c: 0 front right, 1 front left, 2 rear right, 3 rear left.
static Vec3 corner(int c) { const cc::Design& d = design; float x = (c & 1 ? -.5f : .5f)*(c < 2 ? d.tF : d.tR); return Vec3(x, d.R, c < 2 ? d.wb*.5f : -d.wb*.5f); }

// ------------------------------------------------------------ weathering ----
// Road grime: thick near the ground, sprayed back in an arc behind every wheel,
// combed into streaks along the way the car drives.
static float grimeAt(const Vec3& P, const Vec3& N) {
    float g = sst(.46f, .14f, P.y + .07f*fbm(P*7.f, 3));
    for (int c = 0; c < 4; ++c) {
        Vec3 w = corner(c), d = P - w; float r = std::sqrt(d.y*d.y + d.z*d.z);
        float arc = sst(.62f, .34f, r)*sst(design.R - .01f, design.R + .06f, r);       // round the arch, not on the tyre
        float behind = sst(.15f, -.30f, d.z)*.8f + .2f;
        float side = sst(.25f, .05f, std::fabs(std::fabs(P.x) - std::fabs(w.x)));
        g = std::max(g, arc*behind*(.4f + .6f*side));
    }
    float streak = .55f + .45f*noise(Vec3(P.x*55, P.y*70, P.z*6));
    float n = .65f + .35f*fbm(P*16.f + Vec3(4,1,7), 3);
    (void)N; return saturate(g*streak*n)*grimeAmt;
}
// Dust on whatever faces the sky, in drifts.
static float dustTop(const Vec3& P, const Vec3& N) { return sst(.45f, .92f, N.y)*(.35f + .65f*sst(-.25f, .35f, fbm(P*4.5f + Vec3(9,2,5), 4)))*dustAmt; }
// Rain runs down from sills and seams in thin lines.
static float rainStreaks(const Vec3& P) { return sst(.58f, .80f, noise(Vec3(P.x*110, P.y*3.5f, P.z*110)))*sst(.35f, .65f, fbm(Vec3(P.x*9, P.y*2, P.z*9), 2) + .5f); }
static const Vec3 kGrime(.32f,.285f,.235f), kRoadDust(.60f,.56f,.49f);

static void weather(const S& s, M& m, float grime = 1, float dust = 1) {
    float g = grimeAt(s.P, s.N)*grime; m.c = lerp(m.c, kGrime*(1 + .25f*noise(s.P*300.f)), g*.8f); m.r = lerp(m.r, .78f, g);
    float d = dustTop(s.P, s.N)*dust; m.c = lerp(m.c, kRoadDust, d*.30f); m.r = lerp(m.r, .70f, d*.6f);
}

// ------------------------------------------------------------ the paint -----
// Factory paint under clear coat: smooth and glossy, a little orange peel in
// the roughness, chips of primer where stones hit the nose, scuffs on the
// bumper corners, rain lines under the windows. The cab's livery is in it.
static void livery(const S& s, M& m) {
    if (!taxi) return;
    const Vec3& P = s.P; float ax = std::fabs(P.x), sx = P.x >= 0 ? 1.f : -1.f;
    bool flank = std::fabs(s.N.x) > .55f && s.N.x*sx > 0;
    if (flank) {
        float zt = P.x >= 0 ? P.z : -P.z;            // text runs toward the front on the right, toward the back on the left
        // checker band on the doors, two rows of 22 mm squares under the shoulder crease
        float y0 = .700f, sq_ = .022f;
        if (P.y > y0 && P.y < y0 + 2*sq_ && P.z > -1.08f && P.z < .90f) {
            int row = (int)std::floor((P.y - y0)/sq_), col = (int)std::floor((P.z + 2)/sq_);
            float fx = fr((P.z + 2)/sq_), fy = fr((P.y - y0)/sq_), e = std::min(std::min(fx, 1-fx), std::min(fy, 1-fy))*sq_;
            if (((row + col) & 1) == 0) { float k = sst(0, .0008f, e); m.c = lerp(m.c, Vec3(.035f,.035f,.04f), k); }
            m.h += .00003f;                          // the band is a vinyl strip
        }
        // TAXI on the front doors, the fleet number on the rear quarter
        float cTaxi = textC("TAXI", zt - (P.x >= 0 ? .40f : -.40f), P.y - .585f, .070f, .13f, .0015f);
        float cNum = textC(kFleet, zt - (P.x >= 0 ? -1.52f : 1.52f), P.y - .79f, .052f, .12f, .0012f);
        float t = std::max(cTaxi, cNum); m.c = lerp(m.c, Vec3(.035f,.035f,.04f), t); m.r = lerp(m.r, .24f, t); m.h += .00002f*t;
        (void)ax;
    }
}
static Paint carPaint(Vec3 col) {
    return [=](const S& s, M& m) {
        const Vec3& P = s.P;
        m.c = col*(1 + .02f*fbm(P*3.f, 3)); m.r = .13f + .035f*fbm(P*40.f, 3); m.m = 0;
        m.h = .000004f*noise(P*900.f);                                          // orange peel
        livery(s, m);
        // stone chips: the nose and the front edge of the bonnet take them
        float front = sst(1.55f, 2.20f, P.z)*sst(.15f, .55f, s.N.z + .5f*std::max(0.f, s.N.y));
        float chip = sst(.70f, .74f, noise(P*780.f))*front;
        m.c = lerp(m.c, Vec3(.62f,.61f,.58f), chip*.8f); m.r = lerp(m.r, .55f, chip); m.h -= .00004f*chip;
        // rubbed bumper corners and door edge dings
        float cornerZ = std::max(sst(2.05f, 2.25f, P.z), sst(-2.15f, -2.38f, P.z));
        float scuff = cornerZ*sst(.62f, .82f, std::fabs(P.x))*sst(.62f, .30f, P.y)*sst(.05f, .45f, fbm(P*38.f, 3));
        m.c = lerp(m.c, Vec3(.13f,.12f,.11f), scuff*.65f); m.r = lerp(m.r, .45f, scuff);
        float rain = rainStreaks(P)*sst(.98f, .70f, P.y)*sst(.25f, .55f, P.y); m.c = m.c*(1 - .10f*rain); m.r += .06f*rain;
        weather(s, m);
    };
}
// Unpainted black plastic: a fine moulded grain, faded grey where the sun falls.
static Paint trimPlastic(Vec3 col, float rough = .62f) {
    return [=](const S& s, M& m) {
        float g = worley(s.P*700.f), n = fbm(s.P*60.f, 3);
        m.c = col*(1 + .12f*(g - .5f) + .10f*n); m.r = rough + .08f*(g - .5f); m.h = .00006f*g;
        float fade = sst(.3f, .9f, s.N.y)*(.6f + .4f*fbm(s.P*3.f, 2)); m.c = lerp(m.c, Vec3(.30f,.30f,.30f), fade*.25f); m.r += .08f*fade;
        float sc = s.edge*sst(-.1f, .4f, fbm(s.P*70.f, 3)); m.c = lerp(m.c, col*1.7f + Vec3(.03f,.03f,.03f), sc*.35f);
        weather(s, m);
    };
}
static Paint glossBlack() {
    return [](const S& s, M& m) {
        m.c = Vec3(.19f,.19f,.20f)*(1 + .05f*fbm(s.P*20.f, 2)); m.r = .10f + .06f*sst(.55f, .75f, noise(Vec3(s.P.x*40, s.P.y*900, s.P.z*40)));   // fine wash scratches
        weather(s, m, .6f, .8f);
    };
}
static Paint chrome() {
    return [](const S& s, M& m) {
        float spot = sst(.12f, .05f, worley(s.P*160.f))*sst(.0f, .4f, fbm(s.P*9.f, 2));         // dried water spots
        m.c = Vec3(.93f,.93f,.94f)*(1 - .05f*spot); m.m = 1; m.r = .05f + .14f*spot + .02f*fbm(s.P*80.f, 2);
        float g = grimeAt(s.P, s.N); m.c = lerp(m.c, kGrime, g*.6f); m.m = lerp(m.m, 0, g*.8f); m.r = lerp(m.r, .7f, g);
    };
}
static Paint rubberSeal() {
    return [](const S& s, M& m) { float n = fbm(s.P*90.f, 3); m.c = Vec3(.17f,.17f,.17f)*(1 + .12f*n); m.r = .78f + .06f*n; m.h = .00003f*noise(s.P*1200.f); weather(s, m, .7f, .5f); };
}
static Paint underbody() {
    return [](const S& s, M& m) { float n = fbm(s.P*12.f, 4); m.c = Vec3(.17f,.165f,.16f)*(1 + .25f*n); m.r = .88f; m.c = lerp(m.c, kGrime*.8f, .45f + .3f*n); m.h = .0002f*fbm(s.P*80.f, 3); };
}
// Glass: dark, all reflection. A film of road dust where the wipers do not
// reach, heater wires in the rear window, dirt at the lower edge.
static Paint glass(int part) {
    return [=](const S& s, M& m) {
        const Vec3& P = s.P; m.c = Vec3(.13f,.15f,.16f); m.r = .035f; m.m = 0;
        float film = .25f + .75f*sst(-.2f, .5f, fbm(P*6.f, 3));
        float dirt = sst(.30f, .0f, P.y - (part == cc::P_PANE ? 1.0f : .97f))*.5f*film;
        if (part == cc::P_PANE) {                    // windscreen: two wiper arcs from pivots at the scuttle
            float clean = 0; for (float px : {-.42f, .14f}) { Vec3 pv(px, .955f, .93f); float r = length(P - pv); clean = std::max(clean, sst(.62f, .58f, r)*sst(.10f, .14f, r)*sst(-.02f, .03f, P.y - .97f)); }
            dirt = std::max(dirt, (1 - clean)*.55f*film);
        }
        if (part == cc::P_PANE + 1) {                // rear window: heater wires
            float w = 1 - sst(.0006f, .0012f, std::fabs(fr(P.y/.028f) - .5f)*.028f); float inside = sst(.62f, .55f, std::fabs(P.x));
            m.c = lerp(m.c, Vec3(.30f,.17f,.10f), w*inside*.8f); m.r += .1f*w*inside;
        }
        m.c = lerp(m.c, Vec3(.50f,.48f,.44f), dirt*.45f); m.r = lerp(m.r, .45f, dirt);
    };
}
// Head lamp under its clear lens: the lens is drawn opaque, so the paint is
// what shows through it - a projector, a reflector bowl, the light strip.
static Paint headLamp() {
    return [](const S& s, M& m) {
        const Box& b = lensBox[0]; float u = (std::fabs(s.P.x) - b.lo.x)/std::max(.01f, b.hi.x - b.lo.x), v = (s.P.y - b.lo.y)/std::max(.01f, b.hi.y - b.lo.y);
        float hgt = b.hi.y - b.lo.y, wid = b.hi.x - b.lo.x;
        m.c = Vec3(.30f,.30f,.31f); m.m = 1; m.r = .22f;                                // dark housing
        auto disc = [&](float cu, float cv, float rad) { float du = (u - cu)*wid, dv = (v - cv)*hgt; return std::sqrt(du*du + dv*dv)/rad; };
        float d1 = disc(.30f, .45f, hgt*.30f);                                          // projector
        if (d1 < 1.25f) { float ring = sst(1.25f, 1.1f, d1); m.c = lerp(m.c, Vec3(.88f,.88f,.90f), ring); m.r = lerp(m.r, .06f, ring);
            if (d1 < .78f) { m.c = Vec3(.06f,.06f,.07f); m.m = 0; m.r = .03f; float hl = sst(.30f, .18f, std::fabs(d1 - .45f)); m.c = lerp(m.c, Vec3(.6f,.62f,.66f), hl*.25f); } }
        float d2 = disc(.68f, .45f, hgt*.34f);                                          // reflector bowl round a bulb
        if (d2 < 1) { m.c = lerp(Vec3(.92f,.92f,.92f), Vec3(.55f,.55f,.56f), d2); m.r = .08f + .1f*d2; if (d2 < .15f) { m.c = Vec3(.85f,.84f,.80f); m.m = 0; m.r = .3f; } }
        float strip = sst(.76f, .79f, v)*sst(.93f, .90f, v)*sst(.06f, .10f, u)*sst(.97f, .93f, u);    // daytime light strip
        m.c = lerp(m.c, Vec3(.86f,.86f,.84f), strip); m.m = lerp(m.m, 0, strip); m.r = lerp(m.r, .35f, strip);
        float amber = sst(.88f, .92f, u)*sst(.15f, .2f, v)*sst(.7f, .65f, v); m.c = lerp(m.c, Vec3(.80f,.42f,.06f), amber*.85f); m.m = lerp(m.m, 0, amber);
        float bez = std::min(std::min(u, 1 - u)*wid, std::min(v, 1 - v)*hgt); float k = sst(.008f, .004f, bez); m.c = lerp(m.c, Vec3(.05f,.05f,.05f), k); m.m = lerp(m.m, 0, k);
        m.r = std::min(m.r, .08f + .3f*k);                                               // the glass on top keeps it glossy
        float haze = sst(.4f, .9f, s.N.y + .2f)*.3f; m.c = lerp(m.c, Vec3(.75f,.72f,.62f), haze*.25f);   // the lens yellows on top
        weather(s, m, .5f, .6f);
    };
}
// Tail lamp: red pillow optics, a clear reversing section near the middle.
static Paint tailLamp() {
    return [](const S& s, M& m) {
        const Box& b = lensBox[2]; float u = (std::fabs(s.P.x) - b.lo.x)/std::max(.01f, b.hi.x - b.lo.x), v = (s.P.y - b.lo.y)/std::max(.01f, b.hi.y - b.lo.y);
        float cx = fr(std::fabs(s.P.x)/.009f) - .5f, cy = fr(s.P.y/.009f) - .5f, cz = fr(s.P.z/.009f) - .5f;
        float cell = 1 - 2*std::sqrt(cx*cx + cy*cy*.5f + cz*cz*.5f);
        m.c = lerp(Vec3(.30f,.02f,.02f), Vec3(.62f,.06f,.04f), saturate(cell)); m.r = .05f; m.m = 0; m.h = .0002f*saturate(cell);
        if (u < .26f && v > .25f && v < .75f) { m.c = lerp(Vec3(.70f,.70f,.72f), Vec3(.95f,.95f,.95f), saturate(cell)); m.m = 1; m.r = .08f; }
        float bez = std::min(std::min(u, 1 - u)*(b.hi.x - b.lo.x), std::min(v, 1 - v)*(b.hi.y - b.lo.y)); float k = sst(.006f, .003f, bez); m.c = lerp(m.c, Vec3(.05f,.03f,.03f), k); m.m = lerp(m.m, 0, k);
        weather(s, m, .5f, .6f);
    };
}
// Honeycomb grille, in the front view.
static Paint grille() {
    return [](const S& s, M& m) {
        float x = s.P.x/.016f, y = s.P.y/.016f/0.866f; float row = std::floor(y); float xs = x + (((int)row & 1) ? .5f : 0);
        float fx = fr(xs) - .5f, fy = fr(y) - .5f; float d = std::max(std::fabs(fx)*1.0f + std::fabs(fy)*.5f, std::fabs(fy));
        float wall = sst(.36f, .44f, d);
        m.c = lerp(Vec3(.02f,.02f,.02f), Vec3(.20f,.20f,.21f), wall); m.r = lerp(.9f, .25f, wall); m.h = .003f*wall; m.ao = lerp(.45f, 1.f, wall);
        weather(s, m, .5f, .5f);
    };
}
// Number plate of our own design: white, a blue band of small letters on top,
// the fleet number stamped proud, two bolts with rust bleeding down.
static Paint plate() {
    return [](const S& s, M& m) {
        bool front = s.P.z > 0; Vec3 c = front ? plateF : plateR; float x = front ? -(s.P.x - c.x) : s.P.x - c.x, y = s.P.y - c.y;
        m.c = Vec3(.86f,.86f,.83f); m.r = .38f; m.m = 0;
        if (std::fabs(s.N.z) < .6f) { m.c = Vec3(.6f,.6f,.6f); m.m = 1; m.r = .4f; weather(s, m); return; }   // edges: bare aluminium
        float e = std::min(.152f - std::fabs(x), .076f - std::fabs(y)); float border = sst(.0035f, .002f, std::fabs(e - .005f)); m.c = lerp(m.c, Vec3(.10f,.16f,.36f), border);
        float top = textC("METRO", x, y - .047f, .016f, .14f, .0008f); m.c = lerp(m.c, Vec3(.12f,.20f,.45f), top);
        float big = textC(kFleet, x, y + .006f, .060f, .14f, .0012f); m.c = lerp(m.c, Vec3(.06f,.08f,.16f), big); m.h += .0009f*big; m.r = lerp(m.r, .3f, big);
        float low = textC("TAXI", x, y + .053f, .013f, .15f, .0008f); m.c = lerp(m.c, Vec3(.12f,.20f,.45f), low);
        for (float bx : {-.11f, .11f}) { float r = length(Vec3(x - bx, y - .052f, 0)); float bolt = sst(.0055f, .0045f, r); m.c = lerp(m.c, Vec3(.55f,.55f,.56f), bolt); m.m = lerp(m.m, 1, bolt); m.h += .001f*bolt;
            float run = sst(.009f, .0f, std::fabs(x - bx))*sst(.0f, -.03f, y - .052f)*sst(-.06f, -.02f, y - .052f)*sst(.4f, .7f, noise(Vec3(x*300, y*30, 1))); m.c = lerp(m.c, Vec3(.40f,.22f,.10f), run*.5f); }
        weather(s, m, .8f, .8f);
    };
}
static Paint interiorPlastic(Vec3 col) {
    return [=](const S& s, M& m) { float g = worley(s.P*500.f); m.c = col*(1 + .10f*(g - .5f) + .08f*fbm(s.P*30.f, 2)); m.r = .66f + .06f*g; m.h = .00005f*g; };
}
static Paint seatCloth(Vec3 col) {
    return [=](const S& s, M& m) {
        float wa = std::sin(s.P.x*2*kPi/.0024f), wb = std::sin((s.P.y + s.P.z)*2*kPi/.0024f);
        m.c = col*(1 + .08f*wa*wb + .10f*fbm(s.P*18.f, 3)); m.r = .92f; m.h = .00012f*wa*wb;
        float worn = sst(.4f, .9f, s.N.y)*sst(-.1f, .5f, fbm(s.P*6.f, 2)); m.c = lerp(m.c, col*1.25f, worn*.3f);
    };
}
// Stainless tail pipe: heat straw and blue round the end, soot inside.
static Paint exhaustSteel() {
    return [](const S& s, M& m) {
        float n = fbm(s.P*90.f, 3); m.c = Vec3(.66f,.65f,.63f)*(1 + .08f*n); m.m = 1; m.r = .32f + .06f*n;
        float t = fbm(s.P*25.f, 2); Vec3 tint = lerp(Vec3(.62f,.52f,.34f), Vec3(.30f,.32f,.48f), sst(-.2f, .3f, t)); m.c = lerp(m.c, tint, .35f);
        float soot = sst(.0f, -.5f, s.N.z); m.c = lerp(m.c, Vec3(.05f,.05f,.05f), soot*.9f); m.m = lerp(m.m, 0, soot); m.r = lerp(m.r, .9f, soot);
    };
}

// ------------------------------------------------------------- the wheel ----
// One wheel, front right: centre W, axle along x, the outer face to +x.
static void wheelFrame(const Vec3& P, float& x, float& r, float& th) { Vec3 q = P - corner(0); x = q.x; r = std::sqrt(q.y*q.y + q.z*q.z); th = std::atan2(q.z, q.y); }
// Tyre of our own pattern: four grooves, slanted shoulder blocks, sipes in the
// ribs. Sidewall: our maker's name and the size, raised; a rim guard rib; the
// brown bloom old rubber gets.
static Paint tyre() {
    return [](const S& s, M& m) {
        const cc::Design& d = design; float x, r, th; wheelFrame(s.P, x, r, th);
        float R = d.R, rr = d.R - .115f, hw = d.tw*.5f;
        m.c = Vec3(.165f,.165f,.17f); m.r = .86f; m.m = 0; m.h = 0;
        float sAlong = th*R;
        if (r > R - .022f && std::fabs(x) < hw*.93f) {                                  // tread
            float h = 0, ax = std::fabs(x);
            for (float gx : {.022f, .066f}) h = std::min(h, -.007f*(1 - sst(.0035f, .0055f, std::fabs(ax - gx))));
            if (ax > .072f) { float k = fr((sAlong + .35f*ax)/.031f); h = std::min(h, -.006f*(1 - sst(.06f, .11f, std::min(k, 1 - k)))); }
            else if (ax > .028f) { float k = fr((sAlong - .6f*x)/.012f); h = std::min(h, -.002f*(1 - sst(.04f, .09f, std::min(k, 1 - k)))); }
            else { float k = fr((sAlong + .6f*x)/.016f); h = std::min(h, -.0025f*(1 - sst(.03f, .07f, std::min(k, 1 - k)))); }
            float wear = .5f + .5f*fbm(Vec3(x*40, sAlong*8, 3), 3);
            m.h = h; m.c = lerp(Vec3(.11f,.11f,.115f), Vec3(.19f,.19f,.19f)*(1 + .08f*wear), sst(-.004f, -.0005f, h)); m.r = lerp(.95f, .80f, sst(-.004f, -.0005f, h));
            float grit = sst(-.003f, -.006f, h)*sst(.0f, .5f, fbm(s.P*60.f, 2)); m.c = lerp(m.c, kRoadDust*.7f, grit*.45f);
        } else if (x > 0) {                                                             // outer sidewall
            float a = fr(th/kPi + .25f)*kPi*.5f*R;                                       // arc length, the lettering twice round
            float rt = rr + .062f, c1 = textC("VANTOR", a - .5f*kPi*.5f*R*.5f, r - rt, .021f, .12f, .001f);
            float c2 = textC("CITYLINE  215/55 R16 91V", a - .5f*kPi*.5f*R*.5f + .002f, r - (rr + .036f), .0085f, .14f, .0007f);
            float rib = std::exp(-sq((r - (rr + .016f))/.003f));
            float lines = .5f + .5f*std::sin(r*2*kPi/.0011f); float band = sst(rr + .075f, rr + .080f, r)*sst(rr + .098f, rr + .093f, r);
            m.h = .0007f*std::max(c1, c2) + .0012f*rib + .00008f*lines*band;
            m.c = m.c*(1 + .10f*std::max(c1, c2) - .04f*lines*band); m.r = lerp(m.r, .70f, std::max(c1, c2));
            float bloom = sst(-.1f, .45f, fbm(s.P*14.f, 3)); m.c = lerp(m.c, Vec3(.31f,.26f,.21f), bloom*.18f);
        } else { float bloom = sst(-.1f, .45f, fbm(s.P*14.f, 3)); m.c = lerp(m.c, Vec3(.31f,.26f,.21f), bloom*.14f); }
        float low = sst(.12f, -.20f, s.P.y - corner(0).y); m.c = lerp(m.c, kRoadDust*.65f, low*.25f*sst(-.2f, .4f, fbm(s.P*20.f, 3)));
    };
}
// Painted alloy: silver over grey, a machined lip, brake dust thick on the
// inside and round the hub.
static Paint alloy() {
    return [](const S& s, M& m) {
        float x, r, th; wheelFrame(s.P, x, r, th); const cc::Design& d = design; float rr = d.R - .115f;
        float flake = noise(s.P*2500.f);
        m.c = Vec3(.74f,.75f,.76f)*(1 + .03f*flake); m.m = 1; m.r = .30f + .04f*flake;
        float lip = sst(rr - .018f, rr - .010f, r)*sst(.0f, .02f, x);                 // machined outer lip: rings
        if (lip > 0) { float ring = .5f + .5f*std::sin(r*2*kPi/.0007f); m.c = lerp(m.c, Vec3(.86f,.86f,.87f)*(1 + .05f*ring), lip); m.r = lerp(m.r, .16f + .05f*ring, lip); }
        float dust = saturate(.25f + .55f*sst(.04f, -.05f, x) + .35f*sst(.09f, .05f, r))*(.55f + .45f*sst(-.3f, .4f, fbm(s.P*30.f, 3)));
        dust *= (1 - .5f*sst(.3f, .9f, s.N.x));                                        // the outer faces get washed
        m.c = lerp(m.c, Vec3(.20f,.175f,.15f), dust*.75f); m.m = lerp(m.m, 0, dust*.8f); m.r = lerp(m.r, .75f, dust);
        float low = sst(.05f, -.25f, s.P.y - corner(0).y)*.3f; m.c = lerp(m.c, kGrime, low*.4f);
    };
}
static Paint brakeDisc() {
    return [](const S& s, M& m) {
        float x, r, th; wheelFrame(s.P, x, r, th);
        float groove = .5f + .5f*std::sin(r*2*kPi/.0011f + .8f*noise(Vec3(r*400, th*3, 2)));
        m.c = Vec3(.50f,.49f,.47f)*(1 + .07f*groove); m.m = 1; m.r = .30f + .1f*groove;
        float rd = std::min(design.R - .115f - .048f, design.discR);
        float rust = std::max(sst(rd - .010f, rd - .002f, r), sst(rd*.62f, rd*.56f, r))*(.6f + .4f*fbm(s.P*80.f, 2));
        m.c = lerp(m.c, Vec3(.36f,.19f,.09f), rust*.85f); m.m = lerp(m.m, 0, rust); m.r = lerp(m.r, .85f, rust);
    };
}
static Paint caliper() {
    return [](const S& s, M& m) { float n = fbm(s.P*70.f, 3); m.c = Vec3(.26f,.26f,.27f)*(1 + .15f*n); m.r = .55f; m.m = 0; m.c = lerp(m.c, Vec3(.20f,.175f,.15f), .4f + .3f*n); };
}

// Roof sign: frosted white plastic with the word on both long faces.
static Paint roofSign() {
    return [](const S& s, M& m) {
        float x = s.P.z > -.30f ? -s.P.x : s.P.x, y = s.P.y - (roofY + .068f);   // facing the front, screen right is -x
        m.c = Vec3(.93f,.90f,.74f); m.r = .32f; m.m = 0; m.h = .00003f*noise(s.P*900.f);
        if (std::fabs(s.N.z) > .6f) { float t = textC("TAXI", x, y, .060f, .15f, .001f); m.c = lerp(m.c, Vec3(.05f,.05f,.05f), t); }
        if (std::fabs(s.N.x) > .6f) { float zt = s.P.x > 0 ? s.P.z + .30f : -(s.P.z + .30f); float t = textC(kFleet, zt, y, .040f, .14f, .001f); m.c = lerp(m.c, Vec3(.05f,.05f,.05f), t); }
        weather(s, m, 0, 1.2f);
    };
}

static Paint mirrorGlass() { return [](const S& s, M& m) { m.c = Vec3(.92f,.92f,.92f); m.m = 1; m.r = .02f + .05f*sst(.3f, .8f, fbm(s.P*30.f, 2)); }; }
static Paint amberLens() { return [](const S& s, M& m) { m.c = Vec3(.80f,.42f,.06f)*(1 + .1f*noise(s.P*500.f)); m.r = .06f; }; }

static Paint paintFor(int mat, int part) {
    using namespace cc;
    switch (mat) {
    case M_PAINT: case M_PAINT2: return carPaint(bodyCol);
    case M_PLASTIC: return trimPlastic(Vec3(.17f,.17f,.175f));
    case M_GLOSS: case M_CARBON: return glossBlack();
    case M_CHROME: case M_REFLECT: return chrome();
    case M_ALLOY: return alloy();
    case M_RUBBER: return rubberSeal();
    case M_TYRE: return tyre();
    case M_DISC: return brakeDisc();
    case M_CALIPER: return caliper();
    case M_MIRROR: return mirrorGlass();
    case M_HEADBULB: case M_INDBULB: case M_REVBULB: return flat(Vec3(.88f,.88f,.86f), .2f);
    case M_TAILBULB: return flat(Vec3(.72f,.18f,.14f), .3f);
    case M_UNDER: case M_BLACKHOLE: return underbody();
    case M_SOFT: case M_ATLAS: return interiorPlastic(Vec3(.20f,.20f,.21f));
    case M_SEAT: case M_SEAT2: return seatCloth(Vec3(.26f,.26f,.27f));
    case M_STEEL: return exhaustSteel();
    case M_PLATE: return plate();
    case M_LINING: return seatCloth(Vec3(.52f,.50f,.47f));
    case M_MESHGRILLE: return grille();
    case M_GLASS: return glass(part);
    case M_LENS: return headLamp();
    case M_LENSRED: return tailLamp();
    case M_LENSAMBER: return amberLens();
    default: return trimPlastic(Vec3(.2f,.2f,.2f));
    }
}
// Texel density by what is seen: the paint and the trim up close, the
// underside and the hidden flanks under the panels hardly ever.
static float densityFor(int mat) {
    using namespace cc;
    switch (mat) {
    case M_UNDER: case M_BLACKHOLE: return .2f;
    case M_SOFT: case M_SEAT: case M_SEAT2: case M_LINING: case M_ATLAS: return .45f;
    case M_GLASS: return .5f;
    default: return 1;
    }
}

// ------------------------------------------------------------- build --------
static void addPart(const cc::Mesh& m, int part, int atlas, int group) {
    // one TriMesh per material, in material order, so every level adds the same pieces
    for (int mat = 0; mat < 64; ++mat) {
        TriMesh t; std::vector<int32_t> remap(m.v.size(), -1);
        for (size_t k = 0; k+2 < m.i.size(); k += 3) {
            if (m.v[m.i[k]].mat != mat) continue;
            for (int e = 0; e < 3; ++e) { uint32_t q = m.i[k+e]; if (remap[q] < 0) { remap[q] = (int32_t)t.v.size(); FV f; f.p = m.v[q].p; f.n = m.v[q].n; t.v.push_back(f); } t.i.push_back((uint32_t)remap[q]); }
        }
        if (t.i.empty()) continue;
        With k; G.atlas = atlas; G.group = group; G.paint = paintFor(mat, part); G.dens *= densityFor(mat);
        if (debugParts) { float hu = part*.37f + mat*.11f; G.paint = flat(Vec3(.5f+.45f*std::sin(hu*6.28f), .5f+.45f*std::sin(hu*6.28f+2.1f), .5f+.45f*std::sin(hu*6.28f+4.2f)), .5f); }
        addTriMesh(t);
    }
}
static cc::Mesh moved(cc::Mesh m, const Vec3& to) { m.move(to); return m; }
static Warp mirrorX() { return [](const Vec3& p) { return Vec3(-p.x, p.y, p.z); }; }
// The front right wheel's points to corner c: moved, and turned half round on the left.
static Warp toCorner(int c) { Vec3 from = corner(0), to = corner(c); bool left = (c & 1) != 0;
    return [=](const Vec3& p) { Vec3 q = p - from; if (left) q = Vec3(-q.x, q.y, -q.z); return to + q; }; }

static void build() {
    using namespace cc;
    for (int p = 0; p < P_COUNT; ++p) {
        if (p == P_DRIVER || p == P_WHEEL || p == P_WHEELR || p == P_HUB || p == P_HUBR || parts.m[p].empty()) continue;
        addPart(parts.m[p], p, 0, 1);
    }
    if (taxi) {                                     // roof sign on a black foot
        { With k; G.paint = roofSign(); G.warp = at(Vec3(0, roofY + .068f, -.30f)); G.gstep = .03f; addBox(Vec3(.31f, .060f, .075f), .012f, 63, .006f); }
        { With k; G.paint = trimPlastic(Vec3(.16f,.16f,.165f)); G.warp = at(Vec3(0, roofY + .006f, -.30f)); G.gstep = .03f; addBox(Vec3(.34f, .010f, .095f), .006f, 63 - 8); }
    }
    // brakes: modelled at the origin, placed on the right, mirrored to the left
    for (int r = 0; r < 2; ++r) {
        int first = (int)PCS.size(); addPart(moved(parts.m[r ? P_HUBR : P_HUB], corner(r ? 2 : 0)), r ? P_HUBR : P_HUB, 0, 2);
        instancePieces(first, (int)PCS.size() - first, mirrorX());
    }
    // one wheel painted, front right; the other three are copies of it
    int first = (int)PCS.size(); addPart(moved(parts.m[P_WHEEL], corner(0)), P_WHEEL, 1, 2); int n = (int)PCS.size() - first;
    for (int c = 1; c < 4; ++c) instancePieces(first, n, toCorner(c));
}

static void setup() {
    taxi = iparam("taxi", 1, 0, 1, "такси"); debugParts = iparam("debug_parts", 0, 0, 1, "части цветом");
    grimeAmt = param("grime", .6f, 0, 1, "грязь с дороги"); dustAmt = param("dust", .5f, 0, 1, "пыль сверху");
    if (!taxi) bodyCol = Vec3(param("red", .20f, 0, 1), param("green", .24f, 0, 1), param("blue", .30f, 0, 1));
    double t0 = forge::now();
    cc::Builder b; cc::sheetSedan(b.d);
    b.makeField();
    cc::Skin s(b); s.buildBase(.0125f); s.standard(); s.panels();
    cc::LOD = 0; s.run(0); cc::addParts(b, s);
    // the generator has the plates but never put them on: the rear one goes into the recess its cutter
    // makes (floor at z -2.375, y .736..904), the front one onto the bumper face over the lower grille
    auto noseZ = [&](float y) { float z = b.d.zF() + .25f; for (int k = 0; k < 120; ++k) { float v = b.body(Vec3(0, y, z)); if (v < 2e-5f) break; z -= std::max(v*.8f, 1e-4f); } return z; };
    float zLo = noseZ(.37f), zHi = noseZ(.51f);
    cc::addPlate(b, cc::P_PANEL + cc::PA_FBUMP, Vec3(0, .44f, std::max(zLo, zHi) + .006f), std::atan2(zLo - zHi, .14f), false);
    cc::addPlate(b, cc::P_PANEL + cc::PA_RBUMP, Vec3(0, .82f, -2.375f - .0035f), 0, true);
    parts = b.out; design = b.d;
    roofY = b.topYat(0, -.30f);
    // where the plates and the lamps ended up
    Box pf, pr;
    for (int p = 0; p < cc::P_COUNT; ++p) for (const cc::MV& q : parts.m[p].v) {
        if (q.mat == cc::M_PLATE) (q.p.z > 0 ? pf : pr).add(q.p);
        if (p >= cc::P_LENS && p < cc::P_LENS + 4) { Vec3 a(std::fabs(q.p.x), q.p.y, q.p.z); lensBox[(p - cc::P_LENS) < 2 ? 0 : 2].add(a); }
    }
    if (pf.lo.x < pf.hi.x) plateF = (pf.lo + pf.hi)*.5f;
    if (pr.lo.x < pr.hi.x) plateR = (pr.lo + pr.hi)*.5f;
    size_t tris = 0; for (int p = 0; p < cc::P_COUNT; ++p) tris += parts.m[p].i.size()/3;
    printf("[sedan] car generator: %zu triangles, %.2fs; roof %.3f, plates %.2f %.2f %.2f / %.2f %.2f %.2f\n", tris, forge::now()-t0, roofY, plateF.x, plateF.y, plateF.z, plateR.x, plateR.y, plateR.z);
}

static Recipe sedan() {
    Recipe r; r.name = "sedan"; r.setup = setup; r.build = build;
    r.ao.sees = [](int g) { return g; };               // the body and the wheels do not shadow each other
    r.ao.radius = [](const Piece& p) { return p.group == 1 ? .30f : .08f; };
    r.atlases = {{4096, 2048, "tex_sedan", "sedan"}, {2048, 1024, "tex_sedan_wheel", "sedan_wheel"}};
    r.meshFile = "sedan.mesh"; r.partNames = {"body", "wheels"};
    r.view.title = "forge: sedan";
    // yaw 0 looks at the front; shots: the classic three quarters, the side, the back, the wheel, the nose
    r.view.shots = { {"front34", 0, -.70f, .10f, 8.2f, .70f, 30}, {"side", 0, -1.5708f, .04f, 8.6f, .70f, 30}, {"back34", 0, -2.45f, .14f, 8.2f, .75f, 30},
                     {"wheel", 0, -1.25f, .05f, 2.1f, .34f, 30, -.79f, 1.375f}, {"nose", 0, -.35f, .10f, 3.0f, .62f, 30, -.45f, 2.05f}, {"tail", 0, 2.75f, .16f, 3.1f, .80f, 30, .40f, -2.20f},
                     {"roof", 0, -.9f, .75f, 4.0f, 1.25f, 30, 0, -.3f} };
    return r;
}
FORGE_MAIN(sedan)
