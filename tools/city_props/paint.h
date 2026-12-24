// paint.h - the materials of the street. Colours are sRGB, heights are metres.
#pragma once
#include "core.h"
#include "font.h"

inline Vec3 rgb(float r, float g, float b) { return Vec3(r, g, b); }
inline Vec3 grey(float v) { return Vec3(v, v, v); }
inline float lum(const Vec3& c) { return c.x*.3f + c.y*.59f + c.z*.11f; }
static const Vec3 kDust(.56f,.52f,.45f), kSoot(.15f,.145f,.14f), kRustD(.27f,.155f,.095f), kRustL(.52f,.30f,.15f), kDrop(.83f,.82f,.78f), kGrime(.21f,.19f,.165f);

// coverage of a filled box / circle in piece metres, antialiased
inline float fillBox(float x, float y, float hx, float hy, float aa = .0012f) { return (1-sst(hx-aa,hx+aa,std::fabs(x)))*(1-sst(hy-aa,hy+aa,std::fabs(y))); }
inline float sdRBox(float x, float y, float hx, float hy, float r) { float qx = std::fabs(x)-hx+r, qy = std::fabs(y)-hy+r; return std::sqrt(sq(std::max(qx,0.f))+sq(std::max(qy,0.f)))+std::min(std::max(qx,qy),0.f)-r; }
inline float cov(float sd, float aa = .0012f) { return 1-sst(-aa,aa,sd); }
inline float runs(const Vec3& P, float f, float stretch = .07f, int o = 4) { return fbm(Vec3(P.x*f, P.y*f*stretch, P.z*f), o); }

// ---------------------------------------------------------------- dirt kit ---
struct Dirt { float ground = .5f, dust = .4f, crev = .6f, drops = 0, soot = 0; float groundH = .22f; };
inline void dirty(const S& s, M& m, const Dirt& d) {
    float n = fbm(s.P*9.f,4), up = saturate(s.N.y);
    float g = d.ground*sst(d.groundH,0.f,s.P.y + n*.14f); m.c = lerp(m.c, kGrime, g*.75f); m.r = lerp(m.r,.93f,g);
    float splash = d.ground*sst(.10f,.30f,fbm(s.P*46.f,3))*sst(d.groundH*1.7f,0.f,s.P.y); m.c = lerp(m.c, kDust*.8f, splash*.5f);
    float u = d.dust*up*up*(.35f+.65f*sst(-.25f,.25f,n)); m.c = lerp(m.c, kDust, u*.55f); m.r = lerp(m.r,.95f,u*.7f); m.m *= 1-u*.6f;
    float c = d.crev*sst(.85f,.30f,s.ao*m.ao); m.c = lerp(m.c, kGrime*.8f, c*.7f); m.r = lerp(m.r,.92f,c*.6f); m.m *= 1-c*.5f;
    if (d.soot > 0) { float k = d.soot*sst(-.1f,.35f,n + (.6f-s.ao)*.5f); m.c = lerp(m.c, kSoot, k*.6f); }
    if (d.drops > 0 && up > .25f) {
        Cell q = cells(Vec3(s.P.x*13.f+fbm(s.P*40.f,2)*.5f, s.P.y*13.f, s.P.z*13.f)); float k = (hf(q.id,3,9) < .16f*d.drops) ? 1-sst(.16f,.23f,q.d1+noise(s.P*120.f)*.1f) : 0;
        m.c = lerp(m.c, lerp(kDrop, Vec3(.35f,.34f,.30f), sst(.09f,.0f,q.d1)*.6f), k*.9f); m.r = lerp(m.r,.8f,k); m.m *= 1-k; m.h += k*.0006f; }
}

// ------------------------------------------------------------------- iron ---
struct PM { float chips = .5f, rust = .5f, thick = 1, rough = .42f, fade = .4f; Dirt d; bool run = true; };
// paint laid on steel or cast iron, coat over coat
inline Paint painted(Vec3 col, PM o = PM()) {
    return [=](const S& s, M& m) {
        float n = fbm(s.P*5.5f,4), f = noise(s.P*420.f);
        m.c = col*(1 + .10f*n + .02f*f); m.r = o.rough + .12f*fbm(s.P*26.f,3) + .03f*f; m.m = 0;
        m.h = (.00022f*noise(s.P*95.f) + .00008f*noise(s.P*260.f))*o.thick;              // brush and orange peel
        float sun = o.fade*saturate(s.N.y*.6f+.45f)*sst(-.2f,.3f,n); m.c = lerp(m.c, Vec3(.62f,.61f,.58f)*lum(col)*1.25f+col*.45f, sun*.30f); m.r += .10f*sun;
        // an old coat shows where the new one wore
        float e = saturate(s.edge + (1-sst(.0f,.006f,s.border()))*.45f);
        float wn = fbm(s.P*52.f,4) + .30f*fbm(s.P*11.f+Vec3(7,1,3),3);
        float w = wn + e*.34f;
        float under = sst(.30f,.335f, w + (o.chips-.5f)*.22f), chip = sst(.365f,.39f, w + (o.chips-.5f)*.22f);
        m.c = lerp(m.c, col*.62f+Vec3(.10f,.085f,.07f), under*.75f); m.h -= .00016f*under*o.thick;
        Vec3 ru = lerp(kRustD, kRustL, sst(-.2f,.25f,fbm(s.P*130.f,3))); Vec3 metal = lerp(Vec3(.30f,.29f,.28f), ru, saturate(o.rust*1.3f));
        m.c = lerp(m.c, metal, chip); m.r = lerp(m.r, lerpf(.48f,.88f,o.rust), chip); m.m = lerp(0.f, .75f*(1-o.rust), chip); m.h -= .00028f*chip*o.thick;
        if (o.run) {
            float r = runs(s.P,34.f,.045f) + .5f*runs(s.P+Vec3(5,0,9),90.f,.03f,2); float src = sst(.10f,.36f,fbm(s.P*Vec3(6,3,6).x+Vec3(1,2,3),3)+.12f);
            float k = o.rust*sst(.16f,.42f,r)*src*(1-saturate(s.N.y)); m.c = lerp(m.c, lerp(kRustL,col,.25f), k*.60f); m.r = lerp(m.r,.8f,k*.6f);
            float sc = sst(.30f,.48f,noise(Vec3(s.P.x*110.f,s.P.y*7.f,s.P.z*110.f)))*sst(.0f,.2f,fbm(s.P*4.f,2)); m.c = m.c*(1-.10f*sc);
        }
        dirty(s,m,o.d);
    };
}
// galvanised: spangle, white rust, dull grey
inline Paint galv(float bright = .50f, float rust = .25f, Dirt d = Dirt()) {
    return [=](const S& s, M& m) {
        Cell q = cells(s.P*75.f + Vec3(fbm(s.P*60.f,2),0,0)); float sp = hf(q.id,1,7);
        float n = fbm(s.P*8.f,4); m.c = grey(bright)*(.90f+.16f*sp)*(1+.10f*n); m.c = mulv(m.c,Vec3(.98f,1.f,1.02f)); m.m = .82f; m.r = .46f+.10f*sp+.08f*n; m.h = .00003f*noise(s.P*700.f);
        float wr = sst(.12f,.34f,fbm(s.P*17.f+Vec3(4,4,4),4)); m.c = lerp(m.c,Vec3(.62f,.63f,.62f),wr*.35f); m.r = lerp(m.r,.8f,wr*.5f); m.m -= .35f*wr;
        float e = saturate(s.edge+(1-sst(0,.004f,s.border()))*.6f); float r = sst(.30f,.42f,fbm(s.P*40.f,4)+e*.25f+(rust-.3f)*.4f); Vec3 ru = lerp(kRustD,kRustL,sst(-.2f,.2f,fbm(s.P*110.f,3))); m.c = lerp(m.c,ru,r*.85f); m.r = lerp(m.r,.88f,r); m.m *= 1-r*.9f;
        float k = rust*sst(.14f,.40f,runs(s.P,40.f,.05f))*(1-saturate(s.N.y)); m.c = lerp(m.c,kRustL,k*.45f); m.m *= 1-k*.5f; m.r = lerp(m.r,.8f,k*.5f);
        dirty(s,m,d);
    };
}
inline Paint rusty(float d0 = .5f) {
    return [=](const S& s, M& m) { float n = fbm(s.P*28.f,5), f = fbm(s.P*150.f,3); m.c = lerp(kRustD,kRustL,sst(-.25f,.3f,n+f*.4f)); m.c = m.c*(1+.25f*f); m.r = .90f; m.m = .05f; m.h = .0006f*n+.0003f*f; Dirt d; d.ground = d0; dirty(s,m,d); };
}
inline Paint bareSteel(float g = .55f, float rough = .32f, float dirtAmt = .3f) {
    return [=](const S& s, M& m) { float n = fbm(s.P*60.f,3); float sc = noise(Vec3(s.la()*50.f,s.lc()*900.f,s.seed)); m.c = grey(g)*(1+.06f*n+.05f*sc); m.m = 1; m.r = rough+.08f*n+.06f*sc; Dirt d; d.ground = dirtAmt; d.dust = dirtAmt; dirty(s,m,d); };
}
inline Paint bronze(float patina = .5f) {
    return [=](const S& s, M& m) {
        float n = fbm(s.P*7.f,5), f = fbm(s.P*60.f,3); Vec3 b = lerp(Vec3(.30f,.205f,.125f),Vec3(.40f,.285f,.165f),sst(-.3f,.3f,n)); m.c = b*(1+.15f*f); m.m = .85f; m.r = .42f+.12f*f; m.h = .0003f*f+.0002f*noise(s.P*300.f);
        float up = saturate(s.N.y*.7f+.35f), k = patina*sst(-.10f,.32f, fbm(s.P*11.f+Vec3(8,1,4),5) + (up-.5f)*.35f + runs(s.P,26.f,.05f)*.55f); Vec3 ve = lerp(Vec3(.285f,.42f,.36f),Vec3(.42f,.56f,.48f),sst(-.2f,.25f,f)); m.c = lerp(m.c,ve,k*.85f); m.m = lerp(m.m,.05f,k); m.r = lerp(m.r,.82f,k);
        float hi = saturate(s.edge)*sst(-.1f,.2f,f); m.c = lerp(m.c,Vec3(.56f,.42f,.25f),hi*.5f*(1-k)); m.r -= .12f*hi;
        float dk = sst(.8f,.3f,s.ao); m.c = lerp(m.c,Vec3(.10f,.10f,.09f),dk*.75f); m.m *= 1-dk*.6f; m.r = lerp(m.r,.85f,dk*.7f);
        Dirt d; d.ground = 0; d.dust = .15f; d.crev = .2f; d.drops = .5f; dirty(s,m,d);
    };
}
inline Paint brass(float wear = .4f) { return [=](const S& s, M& m) { float n = fbm(s.P*40.f,4); m.c = lerp(Vec3(.62f,.47f,.24f),Vec3(.36f,.26f,.15f),sst(-.1f,.3f,n+wear*.2f-.1f)); m.m = .95f; m.r = .34f+.18f*n; Dirt d; d.ground = .2f; d.crev = .9f; dirty(s,m,d); }; }

// ------------------------------------------------------------------- wood ---
struct WM { float grey = .4f, crack = .5f, knots = .5f, gloss = 0, paint = 0; Vec3 paintCol = Vec3(.8f,.8f,.8f); Dirt d; };
inline Paint wood(Vec3 col, WM o = WM()) {
    return [=](const S& s, M& m) {
        float l = s.la(), c = s.lc(), sd = (float)(s.seed%97)*3.17f;
        float bend = fbm(Vec3(l*1.6f,c*5.f,sd),3)*.018f;
        // knots pull the grain round themselves
        float kn = 1, ring = 0; { float kx = l*1.9f, ky = c*7.f; int ix = (int)std::floor(kx), iy = (int)std::floor(ky); for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) { if (hf(ix+i,iy+j,s.seed*7+5) > .16f*o.knots) continue; float dx = (kx-(ix+i+.2f+.6f*hf(ix+i,iy+j,3)))/1.9f, dy = (ky-(iy+j+.2f+.6f*hf(ix+i,iy+j,9)))/7.f; float dd = std::sqrt(sq(dx*.55f)+dy*dy)/(.009f+.008f*hf(ix+i,iy+j,17)); if (dd < kn*8) { kn = std::min(kn,dd); ring = std::max(ring,std::exp(-sq(dd*.6f))); bend += .010f*std::exp(-sq(dd*.5f))*signf(dy); } } }
        float q = (c+bend)*1.f; float rings = fbm(Vec3(q*46.f,l*.9f,sd),3); float late = sst(.0f,.30f,rings);
        float fib = noise(Vec3(q*620.f,l*13.f,sd)), fib2 = noise(Vec3(q*230.f,l*5.f,sd+9));
        Vec3 w = col*(1+.10f*fib+.10f*fib2); w = lerp(w, mulv(col,Vec3(.66f,.60f,.54f)), late*.55f);
        w = lerp(w, mulv(col,Vec3(.42f,.34f,.28f)), ring*.8f);
        float up = saturate(s.N.y*.6f+.5f), gw = saturate(o.grey*(.55f+.6f*sst(-.25f,.25f,fbm(s.P*3.5f+Vec3(sd,0,0),3))+.25f*up)); Vec3 gc = Vec3(.50f,.475f,.435f)*(1+.16f*fib+.14f*fib2)*(1-.30f*late); w = lerp(w,gc,gw*.80f);
        m.r = lerpf(.80f,.40f,o.gloss)+.06f*fib; m.h = .00022f*fib2+.00012f*fib-.00035f*late*(.3f+.7f*gw); m.m = 0;
        if (o.paint > 0) { float pn = fbm(Vec3(l*10.f,c*60.f,sd+3),4)+.4f*fbm(s.P*14.f,3); float e = saturate(s.edge*.6f+(1-sst(0,.008f,s.border()))*.5f); float k = 1-sst(.10f,.16f,pn-o.paint*.42f+.16f+e*.18f); Vec3 pc = o.paintCol*(1+.07f*fib2+.06f*fbm(s.P*9.f,3)); w = lerp(w,pc,k); m.r = lerp(m.r,.58f,k); m.h = m.h*(1-.5f*k)+.00018f*k; }
        // drying cracks, most of them at the ends
        float endD = std::min(l, s.L()-l); float ce = o.crack*(.35f+.9f*sst(.22f,0.f,endD)); float cr = noise(Vec3((c+bend)*75.f,l*1.4f,sd+21)); float ck = (1-sst(.0f,.055f,std::fabs(cr)))*sst(.62f,.40f,.9f-ce*.5f+.25f*noise(Vec3(l*6.f,c*30.f,sd)))*sst(.02f,.12f,ce);
        m.h -= .0013f*ck; w = lerp(w,Vec3(.12f,.095f,.075f),ck*.75f); m.ao *= 1-.45f*ck;
        w = lerp(w, w*1.18f+Vec3(.03f,.03f,.025f), saturate(s.edge)*.35f*sst(-.1f,.25f,fbm(s.P*60.f,2)));
        m.c = w; dirty(s,m,o.d);
    };
}
// nail heads on a regular pitch along a board: call inside a paint
inline void nailAt(float dx, float dy, M& m, float r = .0038f) { float d = std::sqrt(dx*dx+dy*dy); float k = 1-sst(r*.8f,r,d); m.c = lerp(m.c,Vec3(.26f,.20f,.16f),k); m.m = lerp(m.m,.6f,k); m.r = lerp(m.r,.6f,k); m.h -= .0007f*(1-sst(r*.7f,r*1.6f,d))-.0004f*k; }

// ------------------------------------------------------------------ stone ---
struct SM { float veins = .5f, soot = .4f, chips = .5f, stain = .5f; float rough = .62f; Dirt d; };
inline Paint marble(Vec3 col, SM o = SM()) {
    return [=](const S& s, M& m) {
        Vec3 P = s.P+Vec3((float)(s.seed%53)*1.7f,(float)(s.seed%31)*2.3f,0); Vec3 w(fbm(P*2.2f,4),fbm(P*2.2f+Vec3(9,3,1),4),fbm(P*2.2f+Vec3(2,8,5),4));
        float cloud = fbm(P*1.7f+w*1.2f,5); m.c = col*(1+.14f*cloud); m.c = lerp(m.c, mulv(col,Vec3(.86f,.88f,.91f)), sst(-.05f,.3f,cloud)*.6f);
        float v1 = 1-sst(0,.045f,std::fabs(fbm(P*2.6f+w*2.2f,4))), v2 = 1-sst(0,.03f,std::fabs(fbm(P*6.5f+w*1.6f+Vec3(3,3,3),4)));
        m.c = lerp(m.c, mulv(col,Vec3(.62f,.64f,.68f)), o.veins*(v1*.55f*sst(-.3f,.2f,cloud)+v2*.28f));
        float sg = noise(s.P*900.f); m.c = m.c*(1+.03f*sg); m.r = o.rough+.10f*cloud+.05f*sg; m.h = .00005f*sg+.00035f*fbm(s.P*40.f,3);
        // weathered: pits, broken arrises, rain runs
        float pit = sst(.28f,.44f,fbm(s.P*85.f,3)); m.h -= .0007f*pit; m.c = m.c*(1-.22f*pit); m.ao *= 1-.3f*pit;
        float e = saturate(s.edge+(1-sst(0,.010f,s.border()))*.5f), ch = sst(.30f,.40f,fbm(s.P*26.f,4)+e*.28f+(o.chips-.5f)*.2f); m.h -= .0030f*ch*e; m.c = lerp(m.c,col*1.08f,ch*.35f*e);
        float ru = sst(.05f,.40f,runs(s.P,13.f,.05f)); m.c = lerp(m.c, mulv(m.c,Vec3(.66f,.63f,.57f)), o.stain*ru*.55f);
        float ox = sst(.10f,.40f,fbm(s.P*3.1f+Vec3(41,2,7),4)); m.c = lerp(m.c, mulv(m.c,Vec3(1.f,.93f,.80f)), o.stain*ox*.5f);
        float sh = o.soot*sst(.95f,.25f,s.ao*m.ao+.18f*fbm(s.P*18.f,3)); m.c = lerp(m.c, kSoot*1.3f, sh*.72f); m.r = lerp(m.r,.9f,sh);
        dirty(s,m,o.d);
    };
}
inline Paint granite(Vec3 col, float polish = 0, SM o = SM()) {
    return [=](const S& s, M& m) {
        Cell a = cells(s.P*210.f), b = cells(s.P*420.f+Vec3(5,5,5)); float ka = hf(a.id,2,5), kb = hf(b.id,7,1);
        Vec3 c = col*(1+.10f*fbm(s.P*3.f,4)); c = lerp(c, col*1.30f+Vec3(.04f,.04f,.04f), ka > .62f ? .65f : 0.f); c = lerp(c, mulv(col,Vec3(1.08f,.96f,.90f)), (ka > .40f && ka < .55f) ? .6f : 0.f); c = lerp(c, col*.35f, kb > .80f ? .8f : 0.f);
        m.c = c; m.r = lerpf(.80f,.22f,polish)+.06f*ka; m.h = (1-polish)*(.00012f*ka+.0005f*fbm(s.P*70.f,3));
        float e = saturate(s.edge+(1-sst(0,.012f,s.border()))*.5f), ch = sst(.30f,.40f,fbm(s.P*24.f,4)+e*.26f+(o.chips-.5f)*.2f); m.h -= .003f*ch*e; m.c = lerp(m.c,col*1.2f,ch*.4f*e); m.r = lerp(m.r,.8f,ch*e);
        float ru = sst(.05f,.40f,runs(s.P,12.f,.06f)); m.c = lerp(m.c, m.c*.62f, o.stain*ru*.5f); float st = sst(.05f,.35f,fbm(s.P*4.3f+Vec3(4,4,9),4)); m.c = lerp(m.c, mulv(m.c,Vec3(.80f,.76f,.68f)), o.stain*st*.6f);
        dirty(s,m,o.d);
    };
}
inline Paint concrete(Vec3 col, float pores = .5f, float stain = .5f, Dirt d = Dirt(), float chips = .5f) {
    return [=](const S& s, M& m) {
        float n = fbm(s.P*3.2f+Vec3((float)(s.seed%41),0,0),5), f = fbm(s.P*30.f,4), g = noise(s.P*520.f); m.c = col*(1+.16f*n+.07f*f+.04f*g); m.r = .86f+.06f*f; m.h = .0004f*f+.00010f*g+.0008f*n;
        Cell q = cells(s.P*70.f); float hole = hf(q.id,5,5) < .20f*pores ? 1-sst(.10f+.14f*hf(q.id,1,2),.16f+.16f*hf(q.id,1,2),q.d1) : 0; m.h -= .0018f*hole; m.c = m.c*(1-.45f*hole); m.ao *= 1-.5f*hole;
        float e = saturate(s.edge+(1-sst(0,.02f,s.border()))*.55f), ch = sst(.28f,.36f,fbm(s.P*17.f,4)+e*.30f+(chips-.5f)*.22f); Cell ag = cells(s.P*95.f); Vec3 agc = lerp(Vec3(.44f,.41f,.37f),Vec3(.60f,.57f,.52f),hf(ag.id,4,4)); m.c = lerp(m.c,lerp(agc,col*.8f,sst(.30f,.42f,ag.d1)),ch*e); m.h += ch*e*(-.0045f+.0016f*sst(.45f,.2f,ag.d1));
        float ru = sst(.02f,.38f,runs(s.P,11.f,.05f)); m.c = lerp(m.c, m.c*.60f, stain*ru*.55f); float wh = sst(.22f,.40f,runs(s.P+Vec3(7,0,3),16.f,.09f)); m.c = lerp(m.c,Vec3(.70f,.69f,.66f),stain*wh*.30f);
        float cr = std::fabs(fbm(s.P*1.9f+Vec3(fbm(s.P*9.f,3)*.35f,0,0)+Vec3(13,5,(float)(s.seed%17)),4)); float ck = (1-sst(.0f,.006f,cr))*sst(.0f,.15f,fbm(s.P*1.1f+Vec3(2,9,2),2)); m.h -= .0016f*ck; m.c = m.c*(1-.45f*ck);
        dirty(s,m,d);
    };
}
// terrazzo / cast stone for tables
inline Paint terrazzo(Vec3 col) { return [=](const S& s, M& m) { Cell a = cells(s.P*110.f); float k = hf(a.id,3,3); Vec3 ch = k < .4f ? Vec3(.62f,.60f,.56f) : k < .7f ? Vec3(.40f,.37f,.34f) : Vec3(.70f,.66f,.58f); m.c = lerp(col,ch,(1-sst(.22f,.34f,a.d1))*.85f); m.c = m.c*(1+.08f*fbm(s.P*5.f,4)); m.r = .48f+.12f*fbm(s.P*14.f,3); m.h = -.0002f*sst(.28f,.36f,a.d1); SM o; float e = saturate(s.edge+(1-sst(0,.014f,s.border()))*.5f), c2 = sst(.30f,.40f,fbm(s.P*22.f,4)+e*.28f); m.h -= .004f*c2*e; m.c = lerp(m.c,col*.9f,c2*e); m.r = lerp(m.r,.85f,c2*e); Dirt d; d.drops = .6f; d.dust = .25f; dirty(s,m,d); }; }

// ------------------------------------------------------------------ bricks ---
inline Paint brickwork(float course, float len, Vec3 tint, float around) {      // a horizontal, b vertical, metres; around: run of the wall, so a corner ends on a half brick
    (void)around;
    return [=](const S& s, M& m) {
        float y = s.b/course; int row = (int)std::floor(y); float x = s.a/len + ((row & 1) ? .5f : 0); int col = (int)std::floor(x); float fx = fr(x)*len, fy = fr(y)*course; const float j = .0052f;
        float d = std::min(std::min(fx,len-fx),std::min(fy,course-fy)) + .0018f*fbm(s.P*70.f,3); float br = sst(j*.75f,j*1.25f,d);
        float k = hf(col,row,s.seed), k2 = hf(col,row,s.seed+7); Vec3 c = lerp(mulv(tint,Vec3(.72f,.66f,.66f)),mulv(tint,Vec3(1.22f,1.14f,1.05f)),k); if (k2 > .86f) c = lerp(c,Vec3(.20f,.15f,.14f),.7f); c = c*(1+.16f*fbm(s.P*28.f,4)+.06f*noise(s.P*300.f));
        Vec3 mo = Vec3(.52f,.49f,.44f)*(1+.18f*fbm(s.P*24.f,3)+.10f*noise(s.P*400.f));
        m.c = lerp(mo,c,br); m.r = lerpf(.95f,.82f,br); float bump = fbm(s.P*45.f,3); m.h = br*(.0050f+.0016f*(k-.5f)+.0007f*bump)-(1-br)*.0010f*noise(s.P*260.f); m.ao *= lerpf(.72f,1.f,sst(j*.3f,j*2.4f,d));
        float e = saturate(s.edge+(1-sst(0,.010f,s.border()))*.6f), ch = sst(.28f,.38f,fbm(s.P*24.f,4)+e*.26f); m.h -= .004f*ch*e; m.c = lerp(m.c,mulv(tint,Vec3(1.25f,1.12f,1.0f)),ch*e*.6f);
        float ef = sst(.20f,.42f,fbm(s.P*5.5f+Vec3(5,1,2),4)); m.c = lerp(m.c,Vec3(.74f,.71f,.67f),ef*.22f*br); Dirt d2; d2.ground = .7f; d2.soot = .35f; d2.groundH = .3f; dirty(s,m,d2);
    };
}
// ------------------------------------------------------- plastic, rubber, card ---
inline Paint plastic(Vec3 col, float rough = .46f, float scuff = .5f, Dirt d = Dirt()) {
    return [=](const S& s, M& m) {
        float n = fbm(s.P*4.f,4), g = noise(s.P*600.f); m.c = col*(1+.08f*n+.02f*g); m.r = rough+.08f*n+.03f*g; m.h = .00005f*g;
        float sun = saturate(s.N.y*.7f+.3f)*sst(-.2f,.3f,n); m.c = lerp(m.c,col*.75f+Vec3(.18f,.18f,.18f),sun*.28f); m.r += .12f*sun;
        float e = saturate(s.edge+(1-sst(0,.010f,s.border()))*.35f); float w = sst(.18f,.36f,fbm(s.P*46.f,4)+e*.24f)*scuff; m.c = lerp(m.c,col*.80f+Vec3(.16f,.16f,.155f),w*.55f); m.r = lerp(m.r,.75f,w*.6f); m.h -= .00015f*w;
        float sc = noise(Vec3(s.a*38.f+fbm(s.P*20.f,2)*3.f,s.b*520.f,s.seed)); float sm = sst(.44f,.58f,sc)*sst(.0f,.25f,fbm(s.P*7.f,3))*scuff; m.c = lerp(m.c,col*.7f+Vec3(.22f,.22f,.22f),sm*.45f); m.h -= .0001f*sm;
        dirty(s,m,d);
    };
}
inline Paint rubber(float v = .13f, float dust = .5f) { return [=](const S& s, M& m) { m.c = grey(v)*(1+.18f*fbm(s.P*40.f,3)); m.r = .84f; m.h = .00008f*noise(s.P*700.f); Dirt d; d.dust = dust; d.ground = .4f; dirty(s,m,d); }; }
inline Paint flat(Vec3 c, float r, float mt = 0, float vary = .06f) { return [=](const S& s, M& m) { m.c = c*(1+vary*fbm(s.P*60.f,3)); m.r = r; m.m = mt; m.h = .00003f*noise(s.P*700.f); }; }
inline Paint darkGlass(Vec3 c = Vec3(.10f,.12f,.13f), float grimeAmt = .4f) { return [=](const S& s, M& m) { m.c = c; m.r = .06f+.05f*saturate(fbm(s.P*30.f,3)+.2f); float d = s.border(); float g = grimeAmt*(sst(.05f,0.f,d)*.8f+sst(.05f,.35f,runs(s.P,18.f,.08f))*.6f); m.c = lerp(m.c,kDust*.8f,g*.55f); m.r = lerp(m.r,.7f,g); }; }
inline Paint opal(Vec3 c = Vec3(.90f,.88f,.82f)) { return [=](const S& s, M& m) { float n = fbm(s.P*9.f,3); m.c = c*(1+.04f*n); m.r = .24f+.06f*n; float g = sst(.05f,.35f,runs(s.P,30.f,.08f))*.35f+sst(.9f,.3f,s.ao)*.3f; m.c = lerp(m.c,Vec3(.50f,.47f,.40f),g*.5f); m.r = lerp(m.r,.6f,g*.6f); }; }
inline Paint cardboard(Vec3 col, int kind) {
    return [=](const S& s, M& m) {
        float n = fbm(s.P*5.f,4), g = noise(Vec3(s.a*500.f,s.b*60.f,s.seed)); float fl = std::sin(s.b*2*kPi/.0075f); m.c = col*(1+.07f*n+.03f*g+.012f*fl); m.r = .92f; m.h = .00012f*fl+.0007f*n;
        float e = saturate(s.edge+(1-sst(0,.012f,s.border()))*.6f), w = sst(.12f,.30f,fbm(s.P*34.f,4)+e*.25f); m.c = lerp(m.c,col*1.22f+Vec3(.03f,.03f,.02f),w*.5f); m.h += w*.0004f;
        float st = sst(.14f,.17f,fbm(s.P*3.3f+Vec3(2,7,1),4)), ring = st*(1-sst(.17f,.22f,fbm(s.P*3.3f+Vec3(2,7,1),4))); m.c = lerp(m.c,col*.70f,st*.45f+ring*.3f);
        float x = s.a-s.W*.5f, y = s.b-s.H*.5f;
        if (kind == 1) { float k = fillBox(x,y,s.W*.6f,.028f,.0008f); m.c = lerp(m.c,Vec3(.66f,.55f,.36f),k*.85f); m.r = lerp(m.r,.30f,k); m.h += k*.0002f; }
        if (kind == 2) { float ink = std::max(textC("HALLORAN & SONS",x,y+.085f,.040f,.11f),textC("DRY GOODS",x,y+.02f,.030f,.10f)); ink = std::max(ink,textC("THIS SIDE UP",x,y-.11f,.026f,.10f)); for (int i = -1; i <= 1; i += 2) { float ax = x-i*.17f, ay = y+.07f; float ar = std::max(fillBox(ax,ay,.010f,.05f),(ay > -.075f+.09f && ay < .075f) ? cov(std::fabs(ax)-(.075f-ay)*.6f) : 0.f); ink = std::max(ink,ar); } float fade = sst(-.35f,.0f,fbm(s.P*60.f,3)); m.c = lerp(m.c,Vec3(.16f,.15f,.17f),ink*.75f*fade); }
        Dirt d; d.ground = .35f; d.dust = .2f; dirty(s,m,d);
    };
}
// ----------------------------------------------------------------- graphics ---
// a sticker: rounded rectangle with words, torn and sun bleached
inline void sticker(const S& s, M& m, float cx, float cy, float hx, float hy, float ang, Vec3 bg, Vec3 fg, const char* t1, const char* t2 = "", float torn = .3f) {
    float x = s.a-cx, y = s.b-cy, c = std::cos(ang), sn = std::sin(ang); float X = x*c+y*sn, Y = -x*sn+y*c; if (std::fabs(X) > hx*1.3f || std::fabs(Y) > hy*1.3f) return;
    float sd = sdRBox(X,Y,hx,hy,std::min(hx,hy)*.22f); float k = cov(sd); float tr = sst(.16f,.20f,fbm(Vec3(X*40.f,Y*40.f,cx*31.f),4)+torn*.30f-.12f+sst(-.02f,.0f,sd)*.12f); k *= 1-tr; if (k <= 0) { m.c = lerp(m.c,m.c*1.12f+Vec3(.05f,.05f,.05f),cov(sd)*tr*.35f); return; }
    Vec3 col = bg; float rim = cov(std::fabs(sd+.004f)-.0011f); col = lerp(col,fg,rim*.8f); float two = t2[0] ? 1.f : 0.f;
    float sz = std::min(hy*(two > 0 ? .62f : 1.0f), hx*1.7f/std::max(.01f,textW(t1,1.f))); col = lerp(col,fg,textC(t1,X,Y-(two > 0 ? hy*.28f : 0),sz,.11f,.0009f));
    if (two > 0) { float s2 = std::min(hy*.36f, hx*1.7f/std::max(.01f,textW(t2,1.f))); col = lerp(col,fg,textC(t2,X,Y+hy*.46f,s2,.10f,.0009f)); }
    col = col*(1+.10f*fbm(s.P*50.f,3)); m.c = lerp(m.c,col,k); m.r = lerp(m.r,.48f,k); m.m *= 1-k; m.h += k*.00025f;
}
// spray through a stencil: soft edge, thin paint
inline void stencil(const S& s, M& m, const char* t, float cx, float cy, float size, Vec3 col, float ang = 0, float amount = .8f) {
    float x = s.a-cx, y = s.b-cy, c = std::cos(ang), sn = std::sin(ang); float X = x*c+y*sn, Y = -x*sn+y*c; float k = textC(t,X,Y,size,.115f,.0022f); if (k <= 0) return; k *= amount*sst(-.42f,-.05f,fbm(s.P*70.f,3)+.12f*fbm(s.P*12.f,2)); m.c = lerp(m.c,col,k); m.r = lerp(m.r,.6f,k*.7f); m.m *= 1-k;
}
// a marker tag: one looping line of nobody's handwriting
inline void tag(const S& s, M& m, float cx, float cy, float w, Vec3 col, int seed, float line = .006f) {
    float x = (s.a-cx)/w, y = (s.b-cy)/w; if (x < -.65f || x > .65f || y < -.4f || y > .4f) return; float best = 9, px = 0, py = 0;
    for (int i = 0; i <= 90; ++i) { float t = i/90.f; float q = t*2*kPi*(2.6f+.7f*hf(seed,1,1)); float X = -.46f+.92f*t+.10f*std::sin(q*1.0f+hf(seed,2,2)*6), Y = .16f*std::sin(q*1.7f+hf(seed,3,3)*6)+.09f*std::sin(q*3.1f+hf(seed,4,4)*6)*(1-t*.4f); if (i) { float dx = X-px, dy = Y-py, l2 = dx*dx+dy*dy, u = saturate(((x-px)*dx+(y-py)*dy)/std::max(1e-9f,l2)); best = std::min(best,std::sqrt(sq(x-px-dx*u)+sq(y-py-dy*u))); } px = X; py = Y; }
    { float u = saturate((x+.48f)/.96f); float yy = -.25f-.03f*std::sin(u*3.f); best = std::min(best,(x > -.5f && x < .5f) ? std::fabs(y-yy) : 9.f); }
    float k = cov(best*w-line*.5f,.0014f); k *= .75f+.25f*sst(-.3f,.2f,fbm(s.P*40.f,2)); m.c = lerp(m.c,col,k*.85f); m.r = lerp(m.r,.45f,k*.6f); m.m *= 1-k;
}
inline Paint then(Paint a, Paint b) { return [=](const S& s, M& m) { a(s,m); b(s,m); }; }
