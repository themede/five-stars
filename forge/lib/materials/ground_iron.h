// A cast-iron cover in the road. The pattern is our own and carries no letters:
// an eight-pointed star of studs inside a ring of slanted bars.
#pragma once
#include "ground_road.h"

namespace materials { namespace under {

inline void manholeTile(Swatch& sw, int seed) {
    const float L = sw.Lx; const int cast = (int)(L/.0035f), rust = (int)(L/.045f), grit = (int)(L/.008f);
    RoadMix mix; mix.bare = .70f; roadMix(sw, seed, mix);
    even(sw, .3f, .8f, .8f, .8f);
    const float lid = .305f, gap = .0045f, frame = .345f;    // radii: cover, slot round it, frame
    sw.field([&](float x, float y, Swatch::Px& p) {
        float u = x/L, v = y/L, dx = x - L*.5f, dy = y - L*.5f, r = std::sqrt(dx*dx + dy*dy), a = std::atan2(dy, dx);
        float g = noise2(u*cast, v*cast, cast, cast, seed + 1), w = fbmTile(u, v, rust, 3, seed + 2.f), k = noise2(u*grit, v*grit, grit, grit, seed + 3);
        float rag = .0030f*k + .0050f*noise2(u*rust, v*rust, rust, rust, seed + 6);
        if (r > frame + .030f + rag) return;
        if (r > frame) {                                     // a collar of tar poured round the frame
            float m = sst(frame + .030f + rag, frame + .024f + rag, r);
            p.c = lerp(p.c, Vec3(.166f, .166f, .172f)*(1 + .08f*k), m); p.h = lerpf(p.h, p.h*.3f + .0010f*(1 - sst(frame, frame + .03f, r)), m); p.r = lerpf(p.r, .60f + .06f*k, m); return;
        }
        // Height of the casting: 0 is where tyres run, -6 mm the ground of the pattern.
        float d = -1;                                        // distance into the nearest raised part, metres
        auto part = [&](float e) { d = std::max(d, e); };
        if (r > lid + gap) part(std::min(frame - r, r - lid - gap));                                  // frame
        else if (r < lid) {
            part(std::min(lid - r, r - .279f));                                                       // rim of the cover
            if (r > .186f && r < .279f) {                    // ring of 32 slanted bars, two rows leaning against each other
                bool outer = r > .2335f; float r0 = outer ? .2375f : .1910f, r1 = outer ? .2735f : .2295f, mid = (r0 + r1)*.5f;
                const int n = outer ? 40 : 32; float lean = (outer ? 1.f : -1.f)*(r - mid)/mid*.95f, s = (a + lean)/(2*kPi)*n;
                part(std::min((.5f - std::fabs(fr(s) - .5f) - .17f)*2*kPi*r/n*.72f, std::min(r - r0, r1 - r)));
            }
            part(std::min(.1865f - r, r - .1760f));                                                   // band
            if (r < .172f) {                                 // studs: diamonds on a grid turned with the star
                float a8 = std::fabs(fr(a/(kPi/4) + .5f) - .5f)*kPi/4, star = .165f*std::cos(kPi/8*1.9f)/std::cos(kPi/8*1.9f - a8);
                float c = .0245f, X = (dx + dy)*.70711f/c, Y = (dy - dx)*.70711f/c, sx = std::fabs(fr(X + .5f) - .5f), sy = std::fabs(fr(Y + .5f) - .5f);
                float stud = (.40f - std::max(sx, sy))*c, line = .0042f - std::fabs(r - star);
                if (r < star - .009f) part(std::min(stud, star - .009f - r)); 
                part(line);
                if (r > star + .010f) part(std::min(.0065f - std::fabs(std::sqrt(sq(r*std::cos(kPi/8 - a8) - .147f) + sq(r*std::sin(kPi/8 - a8)))), .02f));
            }
        } else d = -.02f;                                    // the slot
        // Two pick holes, across from each other.
        float hole = std::min(std::hypot(std::max(std::fabs(dx) - .010f, 0.f), std::fabs(dy) - .2045f), 9.f);
        bool slot = r > lid && r < lid + gap;
        float up = sst(-.0016f, .0030f, d + .0004f*k), worn = sst(.0006f, .0034f, d)*saturate(.80f + .9f*w);
        float h = -.0043f + .0045f*up + .00016f*g + .0002f*k*(1 - up);
        Vec3 low = lerp(Vec3(.235f, .205f, .180f), Vec3(.330f, .235f, .165f), saturate(.40f + 1.2f*w))*(1 + .22f*k + .10f*g);   // dirt and rust in the ground
        Vec3 top = Vec3(.425f, .412f, .400f)*(1 + .10f*g + .14f*w);                                                             // iron rubbed bright
        p.m = sst(.42f, .58f, up*worn*sst(-.30f, .10f, w + .34f*k + .10f*g));                                    // bare or not: tyres keep the tops bare, rust and dirt hold the rest
        p.c = lerp(low, lerp(Vec3(.255f, .240f, .228f), top, worn), up); p.c = lerp(p.c, Vec3(.505f, .494f, .482f)*(1 + .06f*g + .06f*w), p.m); p.r = lerpf(.90f, lerpf(.64f, .36f + .05f*g - .05f*w, worn), up); p.h = h;
        float pit = std::max(sst(.0095f, .0075f, hole), slot ? 1.f : 0.f);
        if (pit > 0) { p.h = lerpf(p.h, -.0085f, pit); p.c = lerp(p.c, Vec3(.120f, .112f, .102f), pit); p.r = lerpf(p.r, .95f, pit); p.m *= 1 - pit; }
    });
}

} } // namespace materials::under
