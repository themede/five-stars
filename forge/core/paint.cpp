// paint.cpp - see paint.h. The soldier paints are unchanged from the old tools/soldier/paint.h.
#include "paint.h"

Vec3 camoCol(Vec3 P, int seed) {
    Vec3 q = P + Vec3(seed*7.31f, seed*3.17f, seed*11.7f);
    Vec3 w(fbm(q*9.f,3), fbm(q*9.f+Vec3(31,7,2),3), fbm(q*9.f+Vec3(4,53,17),3));
    Vec3 p = q + w*.055f; p.y *= 1.25f;
    Vec3 sand(.725f,.625f,.465f), pale(.815f,.735f,.585f), khaki(.585f,.470f,.315f), olive(.475f,.425f,.290f), bark(.325f,.250f,.165f);
    Vec3 c = lerp(sand, pale, sst(-.10f,.22f,fbm(p*6.f,3)));
    float k = fbm(p*7.5f + Vec3(5,1,9),4);
    c = lerp(c, lerp(khaki, sand, sst(.22f,.05f,k)*.45f), sst(.075f,.10f,k));
    float o = fbm(p*8.5f + Vec3(19,23,3),4);
    c = lerp(c, lerp(olive, khaki, sst(.26f,.12f,o)*.55f), sst(.125f,.145f,o));
    Vec3 tw = p; tw.y *= 2.1f; tw.x *= .8f;
    float b = fbm(tw*19.f + Vec3(2,71,8),3) - .10f*sst(.0f,.25f,fbm(p*4.f,2)+.1f);
    float nearEdge = std::exp(-sq((k-.09f)/.09f)) + std::exp(-sq((o-.13f)/.08f));
    c = lerp(c, bark, sst(.20f,.222f,b + .08f*nearEdge)*.92f);
    float f = fbm(tw*31.f + Vec3(91,2,44),2);
    c = lerp(c, pale, sst(.235f,.26f,f)*.8f*(1-sst(.18f,.25f,b)));
    return c;
}
Paint camo(int seed, float foldAmp, float dirt) {
    return [=](const S& s, M& m) {
        m.c = camoCol(s.P, seed); m.r = .88f; ripstop(s, m);
        float f = clampf(s.d/std::max(1e-4f,foldAmp),-1,1);
        m.c = m.c*(1 + .10f*f); m.c = lerp(m.c, Vec3(.80f,.73f,.61f), .10f*saturate(f));      // sun-faded ridges
        m.h += .00045f*noise(s.P*120.f) + .0009f*noise(s.P*55.f);                               // small crumple
        float wear = fbm(s.P*5.f,4); m.c = m.c*(1 + .10f*wear);
        float dt = dirt*dirtAt(s.P); m.c = lerp(m.c, kDust, dt*.55f); m.r = lerp(m.r,.95f,dt);
        float st = sst(.16f,.34f,fbm(s.P*11.f+Vec3(3,3,3),4)); m.c = lerp(m.c, Vec3(.36f,.29f,.21f), st*.22f*dirt);
    };
}
Paint edged(Paint in, Vec3 thread, float inset) {
    return [=](const S& s, M& m) {
        in(s, m);
        float da = std::min(s.a, s.W-s.a), db = std::min(s.b, s.H-s.b), d = std::min(da,db), al = da < db ? s.b : s.a;
        if (s.W > .03f && s.H > .03f) { stitch(d-inset, al, m, thread); m.h += .0007f*sst(.003f,.0015f,std::fabs(d-inset*.5f)); }
    };
}
Paint nylon(Vec3 col, float tape) {
    return [=](const S& s, M& m) {
        float wa = std::sin(s.a*2*kPi/.0026f), wb = std::sin(s.b*2*kPi/.0026f);
        m.c = col*(1 + .07f*wa*wb + .06f*noise(Vec3(s.a*700,s.b*700,2))); m.r = .84f; m.h = .00010f*wa*wb + .0012f*fbm(s.P*28.f,3);
        m.c = m.c*(1 + .14f*fbm(s.P*9.f,4));
        float da = std::min(s.a, s.W-s.a), db = std::min(s.b, s.H-s.b), d = std::min(da,db), al = da < db ? s.b : s.a;
        if (tape > 0 && s.W > .035f && s.H > .035f) {
            float t = 1 - sst(.0075f,.0082f,d);
            m.c = lerp(m.c, m.c*.80f, t); m.h += t*(.0007f + .00012f*std::sin(al*2*kPi/.0022f)); stitch(d-.0062f, al, m, col*1.25f);
        }
        float w = saturate(s.edge)*sst(-.15f,.35f,fbm(s.P*60.f,3)); m.c = lerp(m.c, col*1.45f + Vec3(.04f,.035f,.03f), w*.35f);
        float dt = sst(.05f,.30f,fbm(s.P*13.f+Vec3(8,8,8),4)); m.c = lerp(m.c, kDust, dt*.20f + .35f*dirtAt(s.P));
    };
}
Paint withMolle(Paint in, Vec3 col, float b0, float rows) { return [=](const S& s, M& m) { in(s,m); molle(s,m,col,b0,rows); }; }
Paint strap(Vec3 col) {
    return [=](const S& s, M& m) {
        float rib = std::sin(s.b*2*kPi/.0022f), edge = std::min(s.a, std::fabs(s.W*.5f-s.a));
        m.c = col*(1 + .09f*rib + .08f*noise(Vec3(s.a*900,s.b*250,7))); m.h = .00014f*rib; m.r = .80f;
        m.c = m.c*(1 + .12f*fbm(s.P*16.f,3)); (void)edge;
        m.c = lerp(m.c, col*1.5f + Vec3(.03f,.03f,.03f), .35f*s.edge*sst(-.1f,.3f,noise(s.P*90.f)));
        m.c = lerp(m.c, kDust, .30f*dirtAt(s.P) + .12f*sst(.1f,.3f,fbm(s.P*20.f,3)));
    };
}
Paint polymer(Vec3 col, float rough, float dust) {
    return [=](const S& s, M& m) {
        float n = noise(s.P*1400.f), n2 = fbm(s.P*70.f,3);
        m.c = col*(1 + .06f*n + .18f*n2); m.r = rough + .10f*n2 + .05f*n; m.h = .00006f*n;
        float w = s.edge*sst(-.08f,.32f,fbm(s.P*85.f,3)); m.c = lerp(m.c, col*2.2f + Vec3(.07f,.07f,.07f), w*.55f); m.r -= .10f*w;
        float sc = noise(Vec3(s.a*60+fbm(s.P*30.f,2)*3, s.b*900, 4)); float scm = sst(.52f,.62f,sc)*sst(.05f,.3f,fbm(s.P*18.f,2));
        m.c = lerp(m.c, col*1.9f+Vec3(.05f,.05f,.05f), scm*.5f); dustOn(s,m,dust);
    };
}
Paint gunmetal(Vec3 col, float rough, float wearAmt) {
    return [=](const S& s, M& m) {
        float n = noise(s.P*1700.f), n2 = fbm(s.P*60.f,3);
        m.c = col*(1 + .05f*n + .16f*n2); m.m = .72f; m.r = rough + .08f*n2 + .03f*n; m.h = .00003f*n;
        float w = wearAmt*s.edge*sst(-.05f,.30f,fbm(s.P*110.f,3)); m.c = lerp(m.c, Vec3(.62f,.61f,.59f), w*.75f); m.m = lerp(m.m,1,w); m.r = lerp(m.r,.28f,w*.7f);
        float sc = noise(Vec3(s.a*40+fbm(s.P*25.f,2)*4, s.b*1100, 9)); float scm = sst(.56f,.64f,sc)*sst(.08f,.3f,fbm(s.P*16.f,2));
        m.c = lerp(m.c, Vec3(.50f,.49f,.47f), scm*.45f*wearAmt); dustOn(s,m,.12f);
    };
}
Paint steel(Vec3 col, float rough) { return [=](const S& s, M& m) { float n = fbm(s.P*120.f,3); m.c = col*(1+.1f*n); m.m = 1; m.r = rough+.08f*n; }; }
Paint rubber(Vec3 col) {
    return [=](const S& s, M& m) {
        m.c = col*(1 + .15f*fbm(s.P*50.f,3)); m.r = .86f; m.h = .00008f*noise(s.P*900.f);
        dustOn(s,m,.55f);
    };
}
Paint suede(Vec3 col) {
    return [=](const S& s, M& m) {
        float g = worley(s.P*420.f), n = fbm(s.P*26.f,5);
        m.c = col*(1 + .20f*n + .08f*noise(s.P*700.f)); m.c = m.c*(1 - .12f*(1-sst(0,.25f,g))); m.r = .90f;
        m.h = .00010f*sst(0,.3f,g) + .00025f*noise(s.P*160.f);
        float sc = sst(.18f,.36f,fbm(s.P*17.f+Vec3(4,9,1),4)); m.c = lerp(m.c, col*.62f, sc*.45f);
        m.c = lerp(m.c, kDust*1.05f, .45f*dirtAt(s.P)*sst(-.2f,.25f,n));
        m.c = lerp(m.c, Vec3(.30f,.24f,.17f), .55f*sst(.055f,.02f,s.P.y + .02f*n));
    };
}
Paint knit(Vec3 col, float pitch) {
    return [=](const S& s, M& m) {
        float x = fr(s.a/pitch), y = fr(s.b/(pitch*.8f) + std::fabs(x-.5f)); float k = std::sin(x*2*kPi)*.5f+.5f;
        m.h = .00022f*k*(.6f+.4f*std::sin(y*2*kPi)); m.c = col*(.86f + .22f*k + .10f*noise(s.P*300.f)); m.r = .95f;
        m.c = m.c*(1 + .16f*fbm(s.P*18.f,3)); dustOn(s,m,.22f);
    };
}
Paint scarfP(float su, float sv) {
    return [=](const S& s, M& m) {
        float x = s.u*su + .12f*noise(s.P*14.f), y = s.v*sv + .12f*noise(s.P*14.f+Vec3(9,9,9));
        Vec3 red(.500f,.190f,.145f), dark(.125f,.100f,.095f), pale(.68f,.57f,.49f);
        float fx = fr(x), fy = fr(y); m.c = red;
        float gx = (1-sst(.13f,.17f,std::fabs(fx-.5f))), gy = (1-sst(.13f,.17f,std::fabs(fy-.5f)));
        float zig = fr(x*4+y*4) < .5f ? 1.f : 0.f;
        m.c = lerp(m.c, dark, std::max(gx,gy)*(.55f+.45f*zig)); m.c = lerp(m.c, dark*.6f, gx*gy);
        float hx = 1-sst(.012f,.03f,std::fabs(fx-.06f)), hy = 1-sst(.012f,.03f,std::fabs(fy-.06f)); m.c = lerp(m.c, pale, std::max(hx,hy)*.55f);
        m.c = m.c*(1 + .12f*std::sin(s.a*2*kPi/.0024f)*std::sin(s.b*2*kPi/.0024f) + .10f*noise(s.P*260.f)); m.r = .93f;
        m.h = .00016f*std::sin(s.a*2*kPi/.0024f)*std::sin(s.b*2*kPi/.0024f) + .0010f*noise(s.P*70.f);
        float f = clampf(s.d/.006f,-1,1); m.c = m.c*(1 + .18f*f); m.c = lerp(m.c, kDust, .16f*sst(0,.35f,fbm(s.P*15.f,4)));
    };
}
Paint glass(Vec3 a, Vec3 b) {
    return [=](const S& s, M& m) { m.c = lerp(a,b,sst(.15f,.95f,s.v)); m.m = .92f; m.r = .07f + .04f*saturate(fbm(s.P*40.f,3)+.2f); };
}
Paint flat(Vec3 c, float r, float mt) { return [=](const S& s, M& m) { m.c = c*(1+.08f*fbm(s.P*90.f,3)); m.r = r; m.m = mt; m.h = .00004f*noise(s.P*900.f); }; }

// ------------------------------------------------------- outdoor materials ---
Paint wood(Vec3 col, Vec3 grain, float weather, int seed) {
    Vec3 g = normalizeSafe(grain, Vec3(1,0,0)), e1 = normalizeSafe(cross(g, std::fabs(g.y) < .9f ? Vec3(0,1,0) : Vec3(1,0,0)), Vec3(0,0,1)), e2 = cross(g, e1);
    // every board is cut from a different place in its log
    float ox = .04f + .09f*hf(seed,1,7), oy = -.06f + .12f*hf(seed,2,7); Vec3 so(seed*7.1f, seed*3.3f, -seed*5.7f);
    return [=](const S& s, M& m) {
        float u = dot(s.P,g), x = dot(s.P,e1) + ox, y = dot(s.P,e2) + oy;
        float r = std::sqrt(x*x + y*y) + .005f*fbm(Vec3(u*2.5f, x*14, y*14) + so, 3) + .0025f*std::sin(u*1.7f + seed);
        float ring = fr(r/.0045f), late = sst(.55f,.85f,ring)*(1 - sst(.93f,1.f,ring));
        float fib = noise(Vec3(u*30, x*1100, y*1100) + so), fib2 = noise(Vec3(u*8, x*260, y*260) + so*1.3f);
        float pore = sst(.45f,.75f,noise(Vec3(u*70, x*2600, y*2600) + so));
        m.c = col*(1 - .26f*late + .07f*fib + .10f*fib2 - .18f*pore*(1-late)); m.r = .60f + .08f*fib2;
        m.h = .00003f*fib - .00004f*pore + weather*.00022f*late;               // weather eats the soft early wood
        // drying checks: thin splits running with the grain
        float ck = noise(Vec3(u*5, x*330, y*330) + so*.7f), crack = (1 - sst(0,.035f,std::fabs(ck)))*sst(.15f,.45f,fbm(Vec3(u*3, x*40, y*40) + so, 2))*weather;
        m.h -= .0007f*crack; m.ao *= 1 - .6f*crack;
        // silver grey where sun and rain reach, darker in pores and splits
        float up = saturate(s.N.y*.5f + .5f), wg = weather*saturate((.45f + .45f*up)*sst(-.35f,.35f,fbm(s.P*7.f + so, 3) + .25f));
        Vec3 grey = Vec3(.47f,.45f,.42f)*(1 - .22f*late + .10f*fib2);
        m.c = lerp(m.c, grey, wg); m.r = lerp(m.r, .82f, wg); m.c = m.c*(1 - .55f*crack);
        m.c = lerp(m.c, col*1.12f, s.edge*.30f*weather);                         // hands and seats rub the edges back to wood
        float endg = sst(.70f,.92f,std::fabs(dot(s.N, g))); m.c = m.c*(1 - .32f*endg); m.r = lerp(m.r, .9f, endg);
        dustOn(s, m, .12f);
    };
}
Paint castIron(Vec3 paint, float chips) {
    return [=](const S& s, M& m) {
        float skin = fbm(s.P*380.f, 3), peel = noise(s.P*1700.f);
        m.c = paint*(1 + .06f*skin + .03f*peel); m.r = .40f + .07f*skin; m.m = 0; m.h = .00012f*skin + .000025f*peel;
        float cn = fbm(s.P*48.f + Vec3(3,1,2), 4) + s.edge*.38f;
        float chip = chips*sst(.60f,.64f,cn), rust = chips*sst(.46f,.60f,cn + .08f*noise(s.P*600.f))*(1 - chip);
        m.c = lerp(m.c, Vec3(.34f,.16f,.075f)*(1 + .3f*noise(s.P*900.f)), rust*.55f); m.r = lerp(m.r, .75f, rust*.6f);
        m.c = lerp(m.c, Vec3(.15f,.14f,.13f)*(1 + .25f*skin), chip); m.m = lerp(m.m, .55f, chip); m.r = lerp(m.r, .58f, chip); m.h -= .00014f*chip;
        // rain runs rust down from the chips
        float run = chips*sst(.50f,.62f,fbm(Vec3(s.P.x*160, s.P.y*9, s.P.z*160), 3))*sst(-.1f,.4f,cn)*(1 - chip);
        m.c = lerp(m.c, Vec3(.30f,.15f,.07f), run*.25f);
        dustOn(s, m, .22f);
    };
}
Paint galvanized(float rough) {
    return [=](const S& s, M& m) {
        float sp = worley(s.P*260.f), n = fbm(s.P*90.f, 3);
        m.c = Vec3(.77f,.78f,.79f)*(1 + .08f*(sp - .5f) + .08f*n); m.m = 1;      // sRGB: zinc reflects about 0.55 to 0.6 m.r = rough + .10f*(sp - .5f) + .06f*n; m.h = .00002f*sp;
        dustOn(s, m, .25f);
    };
}
