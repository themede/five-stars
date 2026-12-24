// landmarks.h - the arch, the fountain, the statue and what stands round them.
#pragma once
#include "street.h"

// ------------------------------------------------------------ stone kit -----
// A moulding run round a rectangle: profile of (y, offset out), mitred corners.
// sides: bit0 +z, 1 +x, 2 -z, 3 -x. `uncut` gives the long sides a share key each.
static void addMould(float hx, float hz, const Prof& pr0, int sides = 15, float seg = .5f, const char* key = nullptr) {
    Prof pr = thin(pr0); struct R { float y, d, ny, nd, s, e; }; std::vector<R> rows; float len = 0;
    for (size_t i = 0; i+1 < pr.size(); ++i) { float dy = pr[i+1].first-pr[i].first, dd = pr[i+1].second-pr[i].second, l = std::sqrt(dy*dy+dd*dd); if (l < 1e-6f) continue; rows.push_back({pr[i].first,pr[i].second,-dd/l,dy/l,len,1}); len += l; rows.push_back({pr[i+1].first,pr[i+1].second,-dd/l,dy/l,len,1}); }
    for (size_t i = 1; i+1 < rows.size(); i += 2) { float c = rows[i].ny*rows[i+1].ny+rows[i].nd*rows[i+1].nd; if (c > .72f) { float a = rows[i].ny+rows[i+1].ny, b = rows[i].nd+rows[i+1].nd, l = std::sqrt(a*a+b*b); rows[i].ny=rows[i+1].ny=a/l; rows[i].nd=rows[i+1].nd=b/l; rows[i].e=rows[i+1].e=.2f; } }
    for (int f = 0; f < 4; ++f) {
        if (!(sides & (1<<f))) continue; float half = (f&1) ? hz : hx, off = (f&1) ? hx : hz; PUT(ry(f*kPi*.5f)); Share* sh = nullptr; std::string k2 = key ? std::string(key)+((f&1) ? "s" : "l") : std::string(); if (key) sh = new Share(k2);
        int parts = key ? std::max(1,(int)(2*half/1.9f+.5f)) : 1;       // long runs repeat two lengths of the same stone
        for (int pt = 0; pt < parts; ++pt) { Share* s2 = (key && parts > 1) ? new Share(std::string(key)+"r"+(char)('0'+pt%2)) : nullptr;
        float u0 = (float)pt/parts, u1 = (float)(pt+1)/parts; int nu = lodDiv(std::max(1,(int)(2*half/parts/seg)),1); Piece P; P.W = 2*half/parts; P.H = len;
        for (R& r : rows) for (int i = 0; i <= nu; ++i) { float u = (float)i/nu, uu = lerpf(u0,u1,u); Vtx v; float x = (.5f-uu)*2*half; if (pt == 0 && i == 0) x += r.d; if (pt == parts-1 && i == nu) x -= r.d; v.p = Vec3(x,r.y,off+r.d); v.n = Vec3(0,r.ny,r.nd); v.a = u*P.W; v.b = r.s; v.u = u; v.v = r.s/len; v.edge = r.e*.6f; P.v.push_back(v); }
        for (size_t j = 0; j+1 < rows.size(); ++j) { if (rows[j+1].s-rows[j].s < 1e-7f) continue; for (int i = 0; i < nu; ++i) { uint32_t a = (uint32_t)j*(nu+1)+i, b = a+1, c = a+nu+1, d = c+1; for (uint32_t q : {a,b,d,a,d,c}) P.ix.push_back(q); } }
        finalizePiece(P); delete s2; } delete sh;
    }
}
// one dressed block, its face at z = 0, standing proud of a joint
static void block(float cx, float cy, float w, float h, int variant, const char* key, float proud = .05f, float bev = .020f) {
    int cls = w < .48f ? 0 : w < .80f ? 1 : w < 1.1f ? 2 : 3; PUT(mv(cx,cy,-proud)); SHARED(S_((std::string(key)+(char)('a'+cls)).c_str(),variant)); addBox(Vec3(w*.5f-.005f,h*.5f-.005f,proud),bev,31 & ~0x20);
}
// ------------------------------------------------------------ relief kit ----
static float hump(float d, float w, float h) { float k = 1-sq(d/w); return k > 0 ? h*std::sqrt(k) : 0; }
static float leafH(float x, float y, float ox, float oy, float an, float len, float wid, float h) { float dx = x-ox, dy = y-oy, c = std::cos(an), s = std::sin(an), l = dx*c+dy*s, t = -dx*s+dy*c; if (l < 0 || l > len) return 0; float k = l/len, w = wid*std::sin(kPi*std::pow(k,.72f))+1e-4f; float e = std::fabs(t)/w; if (e > 1) return 0; return h*(std::sqrt(1-e*e)*(.55f+.45f*std::sin(kPi*k))-.30f*std::exp(-sq(t/(wid*.16f)))-.10f*std::fabs(std::sin(l/len*18+std::fabs(t)/wid*4))*e); }
static float wreathH(float x, float y, float R, float h, int n = 22) {
    float r = std::sqrt(x*x+y*y); if (r > R*1.35f || r < R*.62f) return 0; float b = hump(r-R,R*.07f,h*.45f);
    for (int i = 0; i < n; ++i) { float a = 2*kPi*(i+.5f)/n; float dir = std::sin(a) > -2 ? (std::cos(a) > 0 ? 1.f : -1.f) : 1; float ta = a+dir*kPi*.5f; for (int k = -1; k <= 1; ++k) { float rr = R*(1+.10f*k); b = std::max(b,leafH(x,y,std::cos(a)*rr,std::sin(a)*rr,ta-dir*k*.55f,R*.42f,R*.095f,h*(k ? .85f : 1.f))); } if (i%3 == 0) { float dx = x-std::cos(a)*R*1.17f, dy = y-std::sin(a)*R*1.17f; b = std::max(b,hump(std::sqrt(dx*dx+dy*dy),R*.045f,h*.8f)); } }
    return b;
}
static float rosetteH(float x, float y, float R, float h) { float r = std::sqrt(x*x+y*y), a = std::atan2(y,x); if (r > R) return 0; auto ring = [&](float R2, int n, float ph, float hh) { float k = std::fabs(std::sin(a*n*.5f+ph)); float edge = R2*(.62f+.38f*std::pow(k,.6f)); if (r > edge) return 0.f; return hh*(.35f+.65f*std::sqrt(std::max(0.f,1-sq(r/edge))))*(.55f+.45f*k)-hh*.25f*std::exp(-sq((k-1)/.06f)); }; float b = ring(R,8,0,h*.6f); b = std::max(b,ring(R*.64f,8,kPi*.5f,h*.85f)); b = std::max(b,hump(r,R*.20f,h)); return b; }
static float starH(float x, float y, float R, int n, float h) { float r = std::sqrt(x*x+y*y), a = std::atan2(y,x)+kPi*.5f; float k = std::fabs(fr(a/(2*kPi)*n+.5f)-.5f)*2; float edge = R*lerpf(1.f,.42f,k); if (r > edge) return 0; return h*(1-r/edge)+h*.12f; }
static float ribbonH(float x, float y, float y0, float amp, float fq, float w, float h, float ph) { float c = y0+amp*std::sin(x*fq+ph); float d = std::fabs(y-c); return d < w ? h*(.5f+.5f*std::cos(x*fq*2+ph))*std::sqrt(1-sq(d/w))+h*.3f : 0; }

static const Vec3 kMarble(.745f,.725f,.685f), kMarbleD(.66f,.64f,.595f), kGran(.50f,.485f,.46f);
static SM archSM() { SM s; s.veins = .55f; s.soot = .55f; s.chips = .42f; s.stain = .75f; s.d.ground = .35f; s.d.dust = .25f; s.d.groundH = .5f; s.d.crev = .75f; return s; }

// ================================================================= arch ====
static void archAshlar(float w, float y0, float y1, int courses, const char* key, int seed) {   // a wall face in local xy, centred on x
    Rnd R(seed); float h = (y1-y0)/courses; for (int i = 0; i < courses; ++i) { float y = y0+h*(i+.5f); float f = (i&1) ? .40f : .60f; float w1 = w*f; block(-w*.5f+w1*.5f,y,w1,h,R.i(3),key); block(w*.5f-(w-w1)*.5f,y,w-w1,h,R.i(3),key); }
}
static float spandrelH(float x, float y) {       // metres from the springing centre, x >= 0
    float h = 0; { float dx = x-4.95f, dy = y-4.62f; float r = std::sqrt(dx*dx+dy*dy); if (r < .72f) { h = std::max(h,wreathH(dx,dy,.50f,.050f,20)); h = std::max(h,starH(dx,dy,.36f,8,.050f)); if (r > .655f) h = std::max(h,hump(r-.685f,.030f,.030f)); } }
    // three long feathers leaning to the crown, layered
    for (int k = 0; k < 11; ++k) { float t = k/10.f; float ox = 4.30f-.10f*t, oy = 4.95f-1.10f*t; float an = kPi*.965f+.42f*t, len = 2.50f-1.35f*t; float l = leafH(x,y,ox,oy,an,len,.115f,.052f-.018f*t); h = std::max(h,l); }
    for (int k = 0; k < 7; ++k) { float t = k/6.f; float l = leafH(x,y,5.40f-.02f*k,3.98f-.22f*k,-kPi*.52f-.12f*t,.62f,.075f,.036f); h = std::max(h,l); }
    return h;
}
static void arch() {
    const float Z = .82f, XO = 5.93f, XI = 4.17f, XC = 5.05f, HX = .88f, SP = 6.25f, R0 = 4.17f; SM sm = archSM(); Paint mb = marble(kMarble,sm), md = marble(kMarbleD,sm);
    G.gstep = .30f; G.dens *= 1.f;
    Paint joint = [](const S& s, M& m) { float n = fbm(s.P*9.f,4); m.c = Vec3(.36f,.34f,.31f)*(1+.2f*n); m.r = .95f; };
    for (int s = -1; s <= 1; s += 2) {
        Put side(mv(s*XC,0,0)); Put flip(s < 0 ? ry(kPi) : Xf());       // local +x looks outwards from the opening
        // plinth
        mat(md,D_STONE); addMould(1.06f,1.00f,{{0,.19f},{.02f,.195f},{.30f,.195f},{.32f,.185f},{.325f,.13f},{.34f,.128f},{.40f,.145f},{.46f,.128f},{.475f,.10f},{.485f,.095f},{.78f,.085f},{.80f,.085f},{.815f,.10f},{.84f,.115f},{.87f,.105f},{.885f,.07f},{.93f,.02f},{.965f,-.02f},{.965f,-.20f}},15,.35f,"aplinth");
        // quoins on the two broad faces, a framed relief between, ashlar on the ends
        mat(joint,D_STONE); { PUT(mv(0,3.53f,0)); SHARED("acore"); addBox(Vec3(HX-.055f,2.58f,Z-.055f),.01f,0x33); }
        for (int f = 0; f < 2; ++f) {
            PUT(ry(f*kPi)); PUT(mv(0,0,Z)); Rnd R(40+f); mat(mb,D_STONE); const float y0 = .965f, y1 = 6.02f; const int N = 9; float h = (y1-y0)/N;
            for (int i = 0; i < N; ++i) { float y = y0+h*(i+.5f); for (int q = -1; q <= 1; q += 2) { float w = ((i+(q > 0))&1) ? .34f : .26f; block(q*(HX-w*.5f),y,w,h,R.i(3),"aq"); } }
            { mat(mb,D_STONE); SHARED("apanel"); PUT(mv(0,3.49f,-.075f)); addPlate(1.26f,5.06f); }
            { mat(md,D_STONE); SHARED("aframe"); PUT(mv(0,3.49f,-.02f)); auto fr2 = [](float w, float h2) { for (int q = -1; q <= 1; q += 2) { box(q*(w-.045f),0,-.02f,.045f,h2,.035f,.014f); box(0,q*(h2-.045f),-.02f,w-.09f,.045f,.035f,.014f); } }; fr2(.50f,2.36f); }
            { With w; mat(mb,D_STONE); G.dens *= 1.15f; SHARED("atrophy"); PUT(mv(0,3.49f,-.075f)); addRelief(.80f,4.48f,40,200,[](float x, float y) {
                float h = hump(x,.030f,.026f)*(std::fabs(y) < 2.0f ? 1.f : 0.f); float b = 0;
                for (int k = 0; k < 9; ++k) { float yy = -1.95f+k*.36f; for (int q = -1; q <= 1; q += 2) b = std::max(b,leafH(x,y,0,yy,kPi*.5f-q*.95f,.34f,.062f,.034f)); }
                h = std::max(h,b); float d = std::sqrt(x*x+sq(y-.15f)); if (d < .34f) { float e = std::sqrt(sq(x)+sq((y-.15f)*.80f)); h = std::max(h,hump(e,.30f,.065f)); if (e < .20f) h = std::max(h,.050f+starH(x,y-.15f,.17f,6,.034f)); if (std::fabs(e-.245f) < .02f) h -= .012f; }
                { float yy = y-1.72f; h = std::max(h,wreathH(x,yy,.22f,.050f,16)); h = std::max(h,rosetteH(x,yy,.14f,.05f)); }
                { float yy = y+1.42f; float q = std::fabs(x)-.06f; if (std::fabs(yy) < .40f && std::fabs(x) < .30f) { float tw = .30f-.10f*std::fabs(yy); float book = std::fabs(x) < tw*.86f ? .045f*(1-sq(x/tw))+.012f : 0; h = std::max(h,book-.012f*std::exp(-sq(x/.012f))-(std::fabs(fr(yy/.085f)-.5f) < .12f && q > 0 && std::fabs(x) < .2f ? .006f : 0.f)); } }
                h = std::max(h,ribbonH(x,y,-.62f,.045f,11.f,.050f,.034f,.5f)*(std::fabs(x) < .36f ? 1.f : 0.f)); h = std::max(h,ribbonH(x,y,.86f,.05f,10.f,.045f,.034f,2.f)*(std::fabs(x) < .36f ? 1.f : 0.f)); return h; }); }
        }
        for (int f = 0; f < 2; ++f) { PUT(ry(f ? -kPi*.5f : kPi*.5f)); PUT(mv(0,0,HX)); mat(mb,D_STONE); archAshlar(2*Z,.965f,6.02f,9,"ab",60+f); }
        // impost
        mat(md,D_STONE); addMould(HX,Z,{{6.00f,-.05f},{6.00f,.0f},{6.03f,.012f},{6.10f,.014f},{6.11f,.035f},{6.15f,.045f},{6.19f,.062f},{6.23f,.095f},{6.25f,.10f},{6.31f,.105f},{6.33f,.12f},{6.37f,.13f},{6.40f,.12f},{6.41f,.06f},{6.43f,-.05f}},15,.4f,"aimpost");
        // outer end wall above the impost
        { PUT(ry(kPi*.5f)); PUT(mv(0,0,HX)); mat(mb,D_STONE); archAshlar(2*Z,6.43f,11.74f,9,"ab",70); } { mat(joint,D_STONE); PUT(mv(0,9.1f,0)); addBox(Vec3(HX-.055f,2.66f,Z-.06f),.01f,0x01); }
    }
    // vault: thirteen by two coffers with roses
    { const int N = 13; float st = kPi/N; for (int i = 0; i < N; ++i) for (int j = 0; j < 2; ++j) { SHARED(S_("acoffer",(i+j)%2)); mat(mb,D_STONE); float a0 = st*i, zc = j ? Z*.5f : -Z*.5f; const float W = R0*st, H = Z;
        addGrid(30,24,W,H,false,[=](float u, float v) { float a = a0+st*u; return Vec3(std::cos(a)*R0,SP+std::sin(a)*R0,zc+(v-.5f)*H); },[=](float u, float v) { float x = (u-.5f)*W, y = (v-.5f)*H; float ax = std::fabs(x), ay = std::fabs(y); float d = std::min(W*.5f-ax,H*.5f-ay); float h = 0; h -= .050f*sst(.085f,.100f,d); h -= .055f*sst(.150f,.165f,d); h += hump(d-.125f,.018f,.014f); if (d > .17f) h += rosetteH(x,y,.200f,.085f); h -= .014f*(1-sst(.0f,.008f,d)); return h; },1.f,.02f); } }
    // archivolts on both faces
    for (int f = 0; f < 2; ++f) { PUT(mv(0,SP,0)); Put fl(f ? ry(kPi) : Xf()); mat(then(md,[](const S& s, M& m) { float a = s.u*31.f; float d = std::fabs(fr(a)-.5f); float k = 1-sst(.0f,.006f,.5f-d); m.h -= .004f*k; m.c = m.c*(1-.35f*k); float t = hf((int)std::floor(a+.0f),3,3); m.c = m.c*(.95f+.10f*t); }),D_STONE); SHARED("aarchiv");
        addLathe({{Z-.02f,R0},{Z+.030f,R0-.004f},{Z+.045f,R0+.008f},{Z+.048f,R0+.18f},{Z+.050f,R0+.19f},{Z+.070f,R0+.195f},{Z+.074f,R0+.205f},{Z+.078f,R0+.40f},{Z+.080f,R0+.41f},{Z+.100f,R0+.415f},{Z+.112f,R0+.44f},{Z+.135f,R0+.475f},{Z+.165f,R0+.50f},{Z+.170f,R0+.55f},{Z+.160f,R0+.56f},{Z+.110f,R0+.575f},{Z+.02f,R0+.60f},{Z-.04f,R0+.60f}},72,.5f);
        for (int i = 0; i < 62; ++i) { float a = kPi*(i+.5f)/62; SHARED("aegg"); PUT(mv(std::cos(a)*(R0+.447f),std::sin(a)*(R0+.447f),Z+.108f)); PUT(rz(a)); PUT(ry(.7f)); addLathe({{-.018f,.034f},{.0f,.032f},{.014f,.022f},{.022f,0}},8); } }
    // spandrels
    for (int f = 0; f < 2; ++f) for (int s = -1; s <= 1; s += 2) { Put fl(f ? ry(kPi) : Xf()); Put ms(s < 0 ? mirX() : Xf()); SHARED("aspan"); mat(then(mb,[](const S& s2, M& m) { float y = std::fabs(s2.P.y-6.43f)/.59f; float d = std::min(fr(y),1-fr(y))*.59f; float k = (1-sst(.0f,.007f,d)); float x = std::fabs(s2.P.x)/1.25f+((int)y&1)*.5f; float d2 = std::min(fr(x),1-fr(x))*1.25f; k = std::max(k,1-sst(.0f,.007f,d2)); k *= 1-sst(.004f,.012f,s2.d); m.h -= .006f*k; m.c = m.c*(1-.32f*k); m.ao *= 1-.3f*k; float t = hf((int)x,(int)y,5); m.c = m.c*(.96f+.08f*t); }),D_STONE); const float RI = R0+.585f, YM = 11.74f-SP, XM = XO-.0f;
        addGrid(90,30,7.2f,1.75f,false,[=](float u, float v) { float a = lerpf(.037f,kPi*.5f,u), c = std::cos(a), n = std::sin(a); float ro = std::min(XM/std::max(1e-4f,c),YM/std::max(1e-4f,n)); float r = lerpf(RI,ro,v); return Vec3(c*r,SP+n*r,Z); },[=](float u, float v) { float a = lerpf(.037f,kPi*.5f,u), c = std::cos(a), n = std::sin(a); float ro = std::min(XM/std::max(1e-4f,c),YM/std::max(1e-4f,n)); float r = lerpf(RI,ro,v); return spandrelH(c*r,n*r); },1.f,.0f); }
    // keystones: a console with a leaf
    for (int f = 0; f < 2; ++f) { Put fl(f ? ry(kPi) : Xf()); SHARED("akey"); mat(md,D_STONE); PUT(mv(0,0,0)); { PUT(ry(kPi*.5f)); addExtrude({{-.60f,10.02f,.02f},{-1.00f,10.02f,.06f},{-1.07f,10.12f,.06f},{-1.02f,10.26f,.06f},{-.98f,10.40f,.15f},{-1.02f,10.85f,.25f},{-1.12f,11.25f,.25f},{-1.26f,11.45f,.10f},{-1.28f,11.62f,.08f},{-1.18f,11.72f,.02f},{-.60f,11.74f,.01f}},.37f,.02f,3,3); } { PUT(mv(0,11.76f,1.0f)); addBox(Vec3(.43f,.055f,.30f),.015f,31); }
        { PUT(mv(0,10.82f,1.012f)); PUT(rx(-.17f)); addRelief(.60f,1.20f,24,44,[](float x, float y) { float h = leafH(x,y,0,.56f,-kPi*.5f,1.12f,.15f,.07f); for (int k = 0; k < 4; ++k) for (int q = -1; q <= 1; q += 2) h = std::max(h,leafH(x,y,0,.40f-k*.22f,-kPi*.5f+q*.75f,.36f,.065f,.05f)); return h; }); }
        for (int q = -1; q <= 1; q += 2) { PUT(mv(q*.372f,11.50f,1.13f)); PUT(ry(q*kPi*.5f)); addLathe({{0,.11f},{.012f,.105f},{.016f,.08f},{.006f,.07f},{.02f,.05f},{.028f,.03f},{.03f,0}},18); } }
    // architrave, frieze, cornice
    mat(md,D_STONE); addMould(XO,Z,{{11.70f,-.10f},{11.72f,.010f},{11.98f,.012f},{12.00f,.016f},{12.005f,.050f},{12.27f,.052f},{12.28f,.056f},{12.285f,.088f},{12.50f,.090f},{12.51f,.10f},{12.54f,.125f},{12.58f,.150f},{12.61f,.165f},{12.66f,.170f},{12.675f,.160f},{12.69f,.02f},{12.70f,-.05f}},15,.6f,"aarch");
    mat(mb,D_STONE); { const int N = 10; float w = 2*XO/N; for (int f = 0; f < 2; ++f) { PUT(ry(f*kPi)); for (int i = 0; i < N; ++i) { float x = -XO+w*(i+.5f); if (std::fabs(x) < 3.0f) continue; SHARED(S_("afrieze",i&1)); int k = i&1; PUT(mv(x,12.975f,Z+.012f)); addRelief(w,.57f,36,18,[=](float u, float v) { float h = k ? wreathH(u,v,.180f,.048f,18) : rosetteH(u,v,.200f,.055f); h = std::max(h,k ? starH(u,v,.10f,8,.04f) : 0.f); for (int q = -1; q <= 1; q += 2) { h = std::max(h,ribbonH(u-q*.42f,v,.0f,.040f,16.f,.035f,.030f,k*1.5f)*(std::fabs(u) > .27f ? 1.f : 0.f)); } return h; }); } }
      for (int f = 0; f < 2; ++f) { PUT(ry(f ? -kPi*.5f : kPi*.5f)); SHARED("afriezes"); PUT(mv(0,12.975f,XO+.012f)); addRelief(2*Z+.02f,.57f,40,18,[](float u, float v) { float h = rosetteH(u,v,.20f,.055f); for (int q = -1; q <= 1; q += 2) h = std::max(h,leafH(u,v,q*.22f,0,q > 0 ? 0.f : kPi,.44f,.09f,.045f)); return h; }); } }
    // the words over the opening
    { With w; G.dens *= 1.3f; for (int f = 0; f < 2; ++f) { PUT(ry(f*kPi)); const char* T = f ? "THIS SQUARE IS OPEN TO ALL" : "WHAT MANY RAISE NO ONE OWNS"; mat(then(marble(kMarble,sm),[=](const S& s, M& m) { float x = s.a-s.W*.5f, y = s.b-s.H*.5f; float t = textC(T,x,y,.235f,.085f,.004f,true); m.h -= .012f*t; m.c = lerp(m.c,Vec3(.27f,.25f,.22f),t*.78f); m.r = lerp(m.r,.9f,t); m.ao *= 1-.35f*t; }),D_STONE); PUT(mv(0,12.975f,Z+.075f)); addBox(Vec3(3.46f,.275f,.022f),.012f,31); } }
    mat(md,D_STONE); addMould(XO,Z,{{13.24f,.0f},{13.255f,.02f},{13.275f,.06f},{13.30f,.075f},{13.305f,.085f},{13.315f,.085f},{13.32f,.06f},{13.44f,.06f},{13.445f,.16f},{13.46f,.19f},{13.485f,.215f},{13.49f,.36f},{13.495f,.375f},{13.50f,.365f},{13.505f,.40f},{13.63f,.405f},{13.64f,.41f},{13.66f,.43f},{13.69f,.465f},{13.72f,.50f},{13.75f,.515f},{13.775f,.515f},{13.785f,.50f},{13.84f,.10f},{13.86f,-.06f}},15,.6f,"acorn");
    { const float p = .200f; for (int f = 0; f < 4; ++f) { PUT(ry(f*kPi*.5f)); float half = (f&1) ? Z : XO, off = (f&1) ? XO : Z; int n = (int)(2*(half+.14f)/p); for (int i = 0; i < n; ++i) { SHARED(S_("adent",i%3)); float x = -(half+.14f)+2*(half+.14f)*(i+.5f)/n; With w; G.maxLod = 1; box(x,13.380f,off+.095f,.062f,.062f,.052f,.008f,31 & ~0x20); } } }
    // attic
    { mat(mb,D_STONE); const float AX = 5.86f, AZ = .74f; mat(md,D_STONE); addMould(AX,AZ,{{13.80f,.12f},{13.93f,.12f},{13.94f,.11f},{13.97f,.07f},{14.0f,.05f},{14.01f,.0f},{14.02f,-.02f}},15,.6f,"aatb");
      for (int f = 0; f < 2; ++f) { PUT(ry(f*kPi)); PUT(mv(0,0,AZ)); const char* A[2] = {"RAISED BY THE PEOPLE OF THE SQUARE","FOR THOSE WHO CAME WITH NOTHING"}; const char* B[2] = {"STONE BY STONE IN A HARD WINTER","AND LEFT A CITY BEHIND THEM"};
        mat(mb,D_STONE); Rnd R(9); for (int q = -1; q <= 1; q += 2) { for (int i = 0; i < 2; ++i) block(q*5.48f,14.26f+i*.50f,.72f,.50f,R.i(3),"ab"); }
        { With w; G.dens *= 1.1f; mat(then(marble(kMarble,sm),[=](const S& s, M& m) { float x = s.a-s.W*.5f, y = s.b-s.H*.5f; float t = std::max(textC(A[f],x,y-.17f,.200f,.085f,.004f,true),textC(B[f],x,y+.17f,.160f,.085f,.004f,true)); m.h -= .011f*t; m.c = lerp(m.c,Vec3(.27f,.25f,.22f),t*.78f); m.ao *= 1-.35f*t; m.r = lerp(m.r,.9f,t); }),D_STONE); PUT(mv(0,14.51f,-.055f)); addPlate(6.9f,1.0f); }
        mat(md,D_STONE); for (int q = -1; q <= 1; q += 2) { box(0,14.51f+q*.49f,-.028f,3.50f,.030f,.030f,.012f); box(q*3.48f,14.51f,-.028f,.030f,.50f,.030f,.012f); }
        for (int q = -1; q <= 1; q += 2) { mat(mb,D_STONE); SHARED("aattw"); PUT(mv(q*4.31f,14.51f,-.050f)); addRelief(1.60f,1.0f,50,32,[](float x, float y) { float h = wreathH(x,y,.33f,.060f,24); h = std::max(h,starH(x,y,.19f,5,.06f)); for (int q2 = -1; q2 <= 1; q2 += 2) { h = std::max(h,ribbonH(x-q2*.5f,y,-.10f,.07f,9.f,.05f,.035f,1.f)*(std::fabs(x) > .42f && std::fabs(x) < .74f ? 1.f : 0.f)); h = std::max(h,leafH(x,y,q2*.42f,.12f,q2 > 0 ? .25f : kPi-.25f,.34f,.07f,.045f)); } return h; }); }
      }
      for (int f = 0; f < 2; ++f) { PUT(ry(f ? -kPi*.5f : kPi*.5f)); PUT(mv(0,0,AX)); mat(mb,D_STONE); archAshlar(2*AZ,14.01f,15.01f,2,"ab",90+f); }
      mat(joint,D_STONE); { PUT(mv(0,14.5f,0)); addBox(Vec3(AX-.06f,.56f,AZ-.06f),.01f,0x33); }
      mat(md,D_STONE); addMould(AX,AZ,{{15.00f,-.04f},{15.005f,.02f},{15.06f,.025f},{15.08f,.06f},{15.12f,.085f},{15.125f,.13f},{15.22f,.135f},{15.24f,.15f},{15.27f,.145f},{15.29f,.11f},{15.33f,-.10f},{15.36f,-.30f}},15,.6f,"aatc"); { PUT(mv(0,15.34f,0)); addBox(Vec3(AX-.2f,.02f,AZ-.2f),.01f,0x04); } }
}

// ============================================================== fountain ===
static void fountain() {
    SM so; so.chips = .55f; so.stain = .7f; so.d.ground = .4f; so.d.drops = .4f; so.d.groundH = .2f; Paint gr = granite(kGran,.05f,so); G.gstep = .25f;
    Paint rimP = then(gr,[](const S& s, M& m) { float r = std::sqrt(s.P.x*s.P.x+s.P.z*s.P.z); float in = sst(3.24f,3.14f,r); float wet = in*sst(.66f,.58f,s.P.y+.02f*fbm(s.P*9.f,3)); m.c = lerp(m.c,m.c*.50f,wet*.8f); m.r = lerp(m.r,.28f,wet*.6f); float al = in*std::exp(-sq((s.P.y-.515f)/.035f))*sst(-.2f,.2f,fbm(s.P*14.f,4)); m.c = lerp(m.c,Vec3(.20f,.24f,.13f),al*.7f); float lime = in*std::exp(-sq((s.P.y-.575f)/.020f))*sst(-.1f,.25f,fbm(s.P*22.f,4)); m.c = lerp(m.c,Vec3(.70f,.68f,.63f),lime*.45f); });
    const int N = 20; auto ring = [&](const Prof& p, const char* key, int n, float gap, float ph) { for (int i = 0; i < n; ++i) { SHARED(S_(key,i%3)); PUT(ry(-2*kPi*(i+ph)/n)); PUT(zUp()); addLathe(p,6,1.f/n-gap,.72f); } };
    mat(gr,D_GRANITE); ring({{0,4.36f},{.10f,4.36f},{.128f,4.352f},{.142f,4.335f},{.150f,4.31f},{.152f,3.97f}},"fstepa",N,.0005f,0); ring({{.14f,4.02f},{.27f,4.02f},{.298f,4.012f},{.312f,3.995f},{.320f,3.97f},{.322f,3.60f}},"fstepb",N,.0005f,.5f);
    mat(rimP,D_GRANITE); ring({{.31f,3.655f},{.335f,3.655f},{.350f,3.64f},{.365f,3.600f},{.38f,3.590f},{.580f,3.575f},{.595f,3.59f},{.61f,3.61f},{.625f,3.64f}},"frimw",N,.0005f,0);
    ring({{.620f,3.62f},{.625f,3.70f},{.640f,3.725f},{.665f,3.735f},{.695f,3.73f},{.720f,3.70f},{.732f,3.655f},{.735f,3.60f},{.735f,3.20f},{.728f,3.14f},{.705f,3.105f},{.68f,3.10f},{.655f,3.115f},{.648f,3.15f}},"fcope",N,.0006f,.5f);
    ring({{.655f,3.16f},{.30f,3.16f},{.16f,3.14f},{.12f,3.08f}},"finw",N,0,0);
    // floor: a mosaic of wedges
    { mat([](const S& s, M& m) { float r = std::sqrt(s.P.x*s.P.x+s.P.z*s.P.z), a = std::atan2(s.P.z,s.P.x); float rr = r/.21f; int k = (int)std::floor(rr); int n = std::max(8,(int)(2*kPi*(k+.5f)*.21f/.24f)); float aa = (a/(2*kPi)+.5f)*n+(k&1)*.5f; int q = (int)std::floor(aa); float d = std::min(std::min(fr(rr),1-fr(rr))*.21f,std::min(fr(aa),1-fr(aa))*2*kPi*r/n); float t = hf(k,q,3); Vec3 c = lerp(Vec3(.30f,.36f,.36f),Vec3(.46f,.48f,.44f),t); if (k%5 == 2) c = lerp(Vec3(.20f,.28f,.32f),Vec3(.28f,.36f,.38f),t); c = c*(1+.15f*fbm(s.P*14.f,4)); float j = sst(.002f,.007f,d); m.c = lerp(Vec3(.24f,.23f,.20f),c,j); m.r = .5f; m.h = .003f*j; float sl = sst(.0f,.35f,fbm(s.P*2.6f,4)); m.c = lerp(m.c,Vec3(.22f,.21f,.14f),sl*.5f); Cell co = cells(s.P*9.f); if (hf(co.id,8,8) < .10f) { float cd = 1-sst(.085f,.105f,co.d1); m.c = lerp(m.c,hf(co.id,1,1) < .5f ? Vec3(.52f,.34f,.22f) : Vec3(.60f,.60f,.58f),cd); m.m = cd*.9f; m.r = lerp(m.r,.4f,cd); m.h += cd*.002f; } },D_STONE); G.dens *= .8f; addGrid(64,10,6.2f,6.2f,true,[](float u, float v) { float a = 2*kPi*u, r = lerpf(.02f,3.10f,v); return Vec3(std::cos(a)*r,.12f,std::sin(a)*r); },Disp(),-1.f); G.dens /= .8f; }
    // a drowned ring with the nozzles
    mat(rimP,D_GRANITE); ring({{.12f,2.36f},{.30f,2.36f},{.335f,2.345f},{.35f,2.31f},{.35f,2.12f},{.335f,2.08f},{.30f,2.06f},{.12f,2.06f}},"flip",12,.0008f,0);
    for (int i = 0; i < 12; ++i) { With w; mat(brass(.6f),D_IRON); SHARED("fnoz"); float a = 2*kPi*(i+.5f)/12; PUT(mv(std::cos(a)*2.2f,.35f,std::sin(a)*2.2f)); PUT(ry(-a)); PUT(rz(.35f)); PUT(zUp()); addLathe({{0,.045f},{.02f,.045f},{.03f,.028f},{.15f,.022f},{.20f,.026f},{.215f,.024f},{.215f,.012f},{.15f,.010f}},14); }
    // centre: octagonal plinth, baluster, two bowls
    SM sc = archSM(); sc.soot = .3f; sc.stain = .9f; Paint mb = then(marble(Vec3(.69f,.67f,.625f),sc),[](const S& s, M& m) { float ru = sst(.0f,.3f,runs(s.P,22.f,.04f)); m.c = lerp(m.c,Vec3(.34f,.37f,.27f),ru*.45f*sst(1.6f,.4f,s.P.y)); float wet = sst(-.15f,.15f,fbm(s.P*3.f,3)+.15f); m.r = lerp(m.r,.30f,wet*.6f); m.c = m.c*(1-.18f*wet); });
    mat(mb,D_STONE); G.gstep = .12f; turn(0,0,0,{{.12f,.80f},{.22f,.80f},{.25f,.78f},{.27f,.72f},{.30f,.70f}},8);
    for (int i = 0; i < 8; ++i) { SHARED(S_("fpl",i&1)); PUT(ry(2*kPi*(i+.5f)/8)); PUT(mv(0,.43f,.585f)); addRelief(.50f,.27f,20,12,[](float x, float y) { return rosetteH(x,y,.10f,.03f)+.012f*(1-sst(.0f,.012f,std::min(.25f-std::fabs(x),.135f-std::fabs(y))-.02f)); }); }
    turn(0,0,0,{{.55f,.66f},{.57f,.69f},{.60f,.69f},{.62f,.66f},{.63f,.60f},{.65f,.50f},{.68f,.36f},{.70f,.30f},{.72f,.32f},{.75f,.32f},{.77f,.28f},{.80f,.235f},{.90f,.20f},{1.02f,.215f},{1.14f,.235f},{1.22f,.215f},{1.27f,.17f},{1.30f,.165f},{1.32f,.19f},{1.35f,.19f},{1.36f,.17f}},40);
    // gadrooned bowl
    addGrid(96,18,2*kPi*.75f,1.1f,true,cyl([](float u, float v) { float r = lerpf(.17f,1.02f,std::pow(std::sin(v*kPi*.5f),.85f)); float f = std::pow(std::fabs(std::sin(2*kPi*u*14)),.7f); return r*(1-.045f*(1-f)*sst(.05f,.2f,v)*sst(.97f,.80f,v)); },[](float v) { return 1.36f+.30f*std::pow(v,1.5f); }),Disp(),-1.f);
    turn(0,0,0,{{1.65f,1.00f},{1.665f,1.035f},{1.69f,1.05f},{1.72f,1.045f},{1.735f,1.02f},{1.735f,.98f},{1.70f,.94f},{1.62f,.80f},{1.56f,.50f},{1.55f,.14f}},56);
    turn(0,0,0,{{1.55f,.15f},{1.58f,.17f},{1.62f,.16f},{1.65f,.12f},{1.78f,.09f},{1.88f,.10f},{1.95f,.115f},{2.00f,.09f},{2.02f,.085f}},24);
    addGrid(56,10,2*kPi*.3f,.45f,true,cyl([](float u, float v) { float r = lerpf(.085f,.44f,std::pow(std::sin(v*kPi*.5f),.85f)); float f = std::pow(std::fabs(std::sin(2*kPi*u*9)),.7f); return r*(1-.05f*(1-f)*sst(.05f,.2f,v)*sst(.97f,.80f,v)); },[](float v) { return 2.02f+.14f*std::pow(v,1.5f); }),Disp(),-1.f);
    turn(0,0,0,{{2.155f,.435f},{2.165f,.455f},{2.18f,.46f},{2.195f,.45f},{2.20f,.42f},{2.17f,.38f},{2.14f,.20f},{2.14f,.06f}},36); { With w; mat(bronze(.7f),D_IRON); turn(0,0,0,{{2.13f,.07f},{2.16f,.075f},{2.20f,.05f},{2.26f,.035f},{2.34f,.045f},{2.40f,.05f},{2.43f,.035f},{2.45f,.03f},{2.45f,.015f},{2.40f,.012f}},18); }
    for (int i = 0; i < 4; ++i) { With w; mat(bronze(.75f),D_IRON); SHARED("fmask"); PUT(ry(2*kPi*i/4)); PUT(mv(0,1.10f,.235f)); addRelief(.22f,.26f,22,24,[](float x, float y) { float r = std::sqrt(sq(x/.095f)+sq(y/.115f)); float h = r < 1 ? .055f*std::sqrt(1-r*r) : 0; h += hump(std::sqrt(sq(std::fabs(x)-.035f)+sq(y-.03f)),.018f,.010f)*(r < 1); h += hump(x,.012f,.016f)*(y < .04f && y > -.025f ? 1.f : 0.f); h -= hump(std::sqrt(sq(x)+sq((y+.055f)*1.2f)),.028f,.03f)*(r < 1); for (int k = 0; k < 9; ++k) { float a = kPi*.1f+k*kPi*.1f*1.0f+.0f; h = std::max(h,leafH(x,y,std::cos(a)*.085f,std::sin(a)*.10f,a,.06f,.018f,.03f)); } return h; }); }
}

// ================================================================ statue ===
static void statue() {          // plinth 1.8 x 1.9, figure to 4.5
    SM sm = archSM(); sm.soot = .35f; sm.d.ground = .6f; Paint gr = granite(Vec3(.47f,.445f,.42f),.12f,sm); mat(gr,D_GRANITE); G.gstep = .22f;
    addMould(.80f,.80f,{{0,.10f},{.12f,.10f},{.135f,.09f},{.14f,.05f},{.26f,.05f},{.275f,.04f},{.30f,.02f},{.33f,.0f},{.345f,-.04f},{.36f,-.075f}},15,.3f,"stb");
    for (int k = 0; k < 4; ++k) { PUT(ry(k*kPi*.5f)); SHARED(S_("stdado",k&1)); PUT(mv(0,.95f,.725f)); addPlate(1.45f,1.22f); }
    for (int k = 0; k < 4; ++k) { PUT(ry(k*kPi*.5f)); SHARED("stfr"); for (int q = -1; q <= 1; q += 2) { box(q*.64f,.95f,.728f,.035f,.52f,.018f,.008f); box(0,.95f+q*.485f,.728f,.605f,.035f,.018f,.008f); } }
    addMould(.80f,.80f,{{1.54f,-.08f},{1.56f,-.055f},{1.60f,-.03f},{1.64f,.0f},{1.66f,.045f},{1.67f,.05f},{1.69f,.09f},{1.79f,.095f},{1.81f,.09f},{1.84f,.06f},{1.88f,-.10f},{1.895f,-.30f},{1.895f,-.36f}},15,.3f,"stc");
    addMould(.44f,.44f,{{1.88f,.04f},{1.98f,.04f},{2.0f,.03f},{2.02f,.0f},{2.14f,.0f},{2.17f,.02f},{2.20f,.03f},{2.215f,.02f},{2.22f,-.05f},{2.22f,-.43f}},15,.3f,"std");
    for (int k = 0; k < 2; ++k) { With w; G.dens *= 1.3f; PUT(ry(k*kPi)); mat(then(bronze(.45f),[=](const S& s, M& m) { if (s.N.z*(k ? -1 : 1) < .5f) return; float x = s.a-s.W*.5f, y = s.b-s.H*.5f; float t = k ? std::max(textC("SHE CARRIED THE LIGHT",x,y-.06f,.050f,.10f,.0012f,true),textC("SO THE REST COULD WALK",x,y+.05f,.050f,.10f,.0012f,true)) : std::max(textC("THE LAMPLIGHTER",x,y-.10f,.070f,.10f,.0012f,true),std::max(textC("CAST BY FRIENDS OF THE SQUARE",x,y+.03f,.034f,.10f,.001f,true),textC("MCMXXVI",x,y+.13f,.040f,.10f,.001f,true))); m.h += .003f*t; m.c = lerp(m.c,Vec3(.55f,.42f,.26f),t*.6f); m.r = lerp(m.r,.32f,t*.6f); float rim = sst(.016f,.010f,s.border()); m.h += .003f*rim; }),D_IRON); PUT(mv(0,.95f,.735f)); addBox(Vec3(.46f,.27f,.012f),.006f,31); for (int q = -1; q <= 1; q += 2) for (int e = -1; e <= 1; e += 2) { SHARED("stbolt"); bolt(Vec3(q*.43f,e*.24f,.012f),Vec3(0,0,1),.013f,.008f,10); } }
    // the figure: a cloak, a hood, a raised lantern, a pole. Faces -z... the model faces +z
    Paint br = bronze(.55f); mat(br,D_IRON); G.gstep = .05f; { PUT(mv(0,2.245f,0)); PUT(zUp()); addLathe({{-.03f,.40f},{.0f,.40f},{.02f,.385f},{.03f,.35f},{.035f,0}},32); }
    Loft L({{Vec3(0,2.27f,.01f),.335f,.300f,.95f,0},{Vec3(0,2.36f,.01f),.325f,.290f,.95f,0},{Vec3(0,2.62f,.0f),.285f,.262f,1,0},{Vec3(0,2.95f,-.01f),.250f,.238f,1,0},{Vec3(0,3.25f,-.02f),.228f,.215f,1,0},{Vec3(0,3.52f,-.02f),.232f,.200f,.95f,0},{Vec3(0,3.74f,-.015f),.255f,.188f,.9f,0},{Vec3(0,3.88f,-.01f),.238f,.172f,.9f,0},{Vec3(0,3.98f,.0f),.172f,.150f,.95f,0},{Vec3(0,4.06f,.01f),.118f,.128f,1,0}});
    addLoft(L,0,1,.030f,[](float u, float v) { float y = v; float am = lerpf(.040f,.010f,sst(0,.75f,y)); float ph = u*2*kPi; float f = std::sin(ph*9+2.4f*std::sin(y*3.f+ph)+1.5f*noise(Vec3(std::cos(ph)*1.6f,y*2.2f,std::sin(ph)*1.6f))); f = f > 0 ? std::pow(f,.7f) : -std::pow(-f,1.4f)*.8f; float d = am*f; d += .012f*noise(Vec3(std::cos(ph)*3,y*9,std::sin(ph)*3)); float front = std::exp(-sq((u-.5f)/.035f)); d -= .050f*front*sst(.98f,.85f,y); float hem = .015f*sst(.05f,0,y); float belt = std::exp(-sq((y-.60f)/.015f)); d = d*(1-.6f*belt)-.012f*belt; return d+hem; });
    // hood: open in front
    addGrid(44,22,.9f,.62f,false,[](float u, float v) { float a = (u-.5f)*2*kPi*.80f; float y = lerpf(4.00f,4.50f,v); float rx2 = lerpf(.150f,.165f,std::sin(v*kPi*.62f))*std::sqrt(std::max(0.f,1-std::pow(v,5.f)))+.004f, rz = rx2*1.08f; float fl = .02f*std::pow(std::fabs(u*2-1),6.f); return Vec3(-std::sin(a)*(rx2+fl),y+.02f*std::cos(a)*-1.f*v,-std::cos(a)*(rz+fl)-.005f+.03f*v); },[](float u, float v) { float a = (u-.5f)*2*kPi; return .008f*std::sin(v*14+a*2)*(1-v)+.006f*noise(Vec3(std::cos(a)*4,v*5,std::sin(a)*4)); },-1.f);
    addGrid(40,16,.9f,.6f,false,[](float u, float v) { float a = (u-.5f)*2*kPi*.80f; float y = lerpf(4.02f,4.485f,v); float rx2 = (lerpf(.150f,.165f,std::sin(v*kPi*.62f))*std::sqrt(std::max(0.f,1-std::pow(v,5.f)))+.004f)*.91f, rz = rx2*1.06f; return Vec3(-std::sin(a)*rx2,y+.02f*std::cos(a)*-1.f*v,-std::cos(a)*rz-.005f+.03f*v); },Disp(),1.f);
    { Loft F({{Vec3(0,4.045f,.045f),.050f,.050f,1,0},{Vec3(0,4.09f,.056f),.062f,.066f,1,0},{Vec3(0,4.16f,.056f),.079f,.086f,1,0},{Vec3(0,4.24f,.052f),.088f,.094f,1,0},{Vec3(0,4.32f,.044f),.086f,.092f,1,0},{Vec3(0,4.40f,.03f),.064f,.075f,1,0},{Vec3(0,4.44f,.02f),.02f,.03f,1,0}}); addLoft(F,0,1,.014f,[](float u, float v) { float a = (u-.5f)*.55f, y = 4.045f+v*.40f; float d = 0; d += hump(std::sqrt(sq(a/.030f)+sq((y-4.215f)/.045f)),1,.024f)*(y < 4.25f ? 1.f : .6f); for (int s = -1; s <= 1; s += 2) { d -= hump(std::sqrt(sq((a-s*.062f)/.040f)+sq((y-4.255f)/.022f)),1,.014f); d += hump(std::sqrt(sq((a-s*.062f)/.050f)+sq((y-4.285f)/.016f)),1,.008f); d += hump(std::sqrt(sq((a-s*.085f)/.045f)+sq((y-4.20f)/.035f)),1,.006f); } d += hump(std::sqrt(sq(a/.055f)+sq((y-4.150f)/.010f)),1,.007f); d += hump(std::sqrt(sq(a/.050f)+sq((y-4.132f)/.011f)),1,.008f); d += hump(std::sqrt(sq(a/.06f)+sq((y-4.085f)/.025f)),1,.010f); return d; }); }
    // mantle over the shoulders
    addGrid(64,16,1.6f,.55f,true,[](float u, float v) { float a = 2*kPi*u; float k = v; float y = lerpf(4.04f,3.50f+.05f*std::cos(a),k); float rx2 = lerpf(.125f,.315f,std::pow(k,.62f)), rz = lerpf(.135f,.235f,std::pow(k,.62f)); return Vec3(std::cos(a)*rx2,y,std::sin(a)*rz-.01f); },[](float u, float v) { float a = 2*kPi*u; return (.004f+.020f*v)*std::sin(a*11+std::sin(a*3)*1.5f)+.01f*noise(Vec3(std::cos(a)*3,v*4,std::sin(a)*3)); },1.f);
    // right arm forward and up with the lantern, left hand on the pole
    auto limb = [](const std::vector<Vec3>& p, float r0, float r1, int seed) { std::vector<Vec3> o(p.size(),Vec3(0,1,0)); addTube(p,r0,16,false,.03f,true,[=](float t) { return lerpf(1.f,r1/r0,t)*(1+.08f*std::sin(t*21+seed)+.10f*noise(Vec3(t*9,(float)seed,0))); }); };
    limb({Vec3(.20f,3.78f,.02f),Vec3(.30f,3.60f,.09f),Vec3(.33f,3.50f,.20f),Vec3(.30f,3.60f,.36f),Vec3(.27f,3.72f,.48f)},.088f,.050f,3); limb({Vec3(-.20f,3.78f,.02f),Vec3(-.31f,3.58f,.06f),Vec3(-.33f,3.42f,.13f),Vec3(-.30f,3.38f,.25f),Vec3(-.27f,3.40f,.33f)},.088f,.050f,9);
    for (int s = 0; s < 2; ++s) { Vec3 c = s ? Vec3(-.265f,3.405f,.37f) : Vec3(.265f,3.75f,.52f); PUT(mv(c)); addBox(Vec3(.034f,.044f,.030f),.022f); for (int i = 0; i < 4; ++i) { float y = .030f-i*.020f; addTube({Vec3(s ? -.030f : .030f,y,0),Vec3(s ? -.020f : .020f,y,.034f),Vec3(s ? .012f : -.012f,y,.040f),Vec3(s ? .030f : -.030f,y,.024f)},.0105f,7,false,.015f); } }
    bar(Vec3(-.255f,2.27f,.40f),Vec3(-.255f,4.62f,.39f),.019f,12); turn(-.255f,4.60f,.39f,ball(.0f,.045f),12); for (float y : {2.31f,3.1f,4.2f}) turn(-.255f,y,.395f,{{-.02f,.02f},{-.016f,.028f},{.016f,.028f},{.02f,.02f}},12);
    { PUT(mv(.265f,3.46f,.52f)); addTube({Vec3(-.05f,.17f,0),Vec3(-.045f,.23f,0),Vec3(0,.27f,0),Vec3(.045f,.23f,0),Vec3(.05f,.17f,0)},.007f,7,false,.02f); PUT(zUp()); addLathe({{-.12f,0},{-.12f,.075f},{-.10f,.078f},{-.095f,.066f},{-.09f,.066f}},6); addLathe({{.11f,.066f},{.115f,.085f},{.125f,.085f},{.16f,.045f},{.175f,.02f},{.19f,0}},6); for (int i = 0; i < 6; ++i) { float a = 2*kPi*i/6; bar(Vec3(std::cos(a)*.064f,std::sin(a)*.064f,-.10f),Vec3(std::cos(a)*.064f,std::sin(a)*.064f,.12f),.006f,5); } { With w; mat(opal(Vec3(.80f,.72f,.55f)),D_FLAT); G.emis = .6f; addLathe({{-.09f,.050f},{.11f,.050f}},12); } }
}

// ================================================================= others ==
static void wingWall() {        // 16.4 x 1.1 x .56
    SM sm = archSM(); sm.soot = .25f; sm.stain = .9f; sm.d.ground = .9f; sm.d.drops = .6f; Paint mb = marble(kMarbleD,sm); const float L = 8.2f; G.gstep = .25f; mat([](const S& s, M& m) { m.c = Vec3(.34f,.32f,.29f)*(1+.2f*fbm(s.P*9.f,3)); m.r = .95f; },D_STONE); box(0,.52f,0,L-.03f,.46f,.195f,.01f,0x33);
    mat(mb,D_STONE); const int N = 14; float w = 2*L/N; for (int f = 0; f < 2; ++f) { PUT(ry(f*kPi)); Rnd R(5+f); for (int i = 0; i < N; ++i) { float x = -L+w*(i+.5f); { SHARED(S_("wwbase",i%3)); box(x,.10f,.12f,w*.5f-.005f,.10f,.140f,.022f,31 & ~0x20 & ~0x08); } } for (int c = 0; c < 2; ++c) { float off = c ? w*.5f : 0; for (int i = 0; i < N+(c ? 1 : 0); ++i) { float x0 = std::max(-L,-L+w*i-off), x1 = std::min(L,-L+w*(i+1)-off); PUT(mv(0,0,.235f)); block((x0+x1)*.5f,.35f+c*.315f,x1-x0,.315f,R.i(3),"wwb",.05f,.024f); } } }
    for (int f = 0; f < 2; ++f) { PUT(ry(f ? -kPi*.5f : kPi*.5f)); PUT(mv(0,0,L)); block(0,.51f,.46f,.63f,f,"wwend"); }
    for (int i = 0; i < N; ++i) { SHARED(S_("wwcope",i%3)); PUT(mv(-L+w*(i+.5f),.97f,0)); PUT(ry(kPi*.5f)); addExtrude({{-.255f,-.14f,.01f},{.255f,-.14f,.01f},{.280f,-.11f,.02f},{.280f,-.03f,.03f},{.18f,.085f,.08f},{0,.130f,.15f},{-.18f,.085f,.08f},{-.280f,-.03f,.03f},{-.280f,-.11f,.02f}},w*.5f-.003f,.008f,3,4); }
}
static void gatePier() {        // .44 x 2.5 stone pier with a ball
    SM sm = archSM(); sm.d.ground = .8f; sm.stain = .8f; mat(marble(kMarbleD,sm),D_STONE); G.gstep = .2f; addMould(.20f,.20f,{{0,.035f},{.28f,.035f},{.30f,.025f},{.32f,.0f},{.335f,-.01f}},15,.3f,"gpb"); for (int c = 0; c < 4; ++c) { SHARED(S_("gpblk",c%2)); PUT(mv(0,.55f+c*.40f,0)); PUT(ry(c*kPi*.5f)); addBox(Vec3(.195f,.195f,.195f),.018f,0x33); } mat([](const S&, M& m) { m.c = grey(.34f); m.r = .95f; },D_STONE); box(0,1.15f,0,.180f,.83f,.180f,.005f,0x33);
    mat(marble(kMarbleD,sm),D_STONE); addMould(.20f,.20f,{{1.945f,-.02f},{1.95f,.01f},{1.98f,.02f},{2.0f,.05f},{2.03f,.07f},{2.09f,.072f},{2.11f,.06f},{2.16f,-.02f},{2.17f,-.10f},{2.17f,-.2f}},15,.3f,"gpc"); turn(0,0,0,{{2.16f,.12f},{2.19f,.12f},{2.20f,.09f},{2.22f,.075f},{2.25f,.09f},{2.28f,.135f},{2.33f,.170f},{2.39f,.180f},{2.45f,.168f},{2.50f,.130f},{2.54f,.07f},{2.555f,0}},28);
    { With w; mat(ironFence(),D_IRON); for (float y : {.45f,1.65f}) for (int s = -1; s <= 1; s += 2) { SHARED("gphinge"); box(s*.21f,y,0,.02f,.03f,.02f,.004f); } }
}
static void flagpole() {        // 9.2 m, granite base, the square's own colours
    SM sm; sm.d.ground = .6f; mat(granite(Vec3(.46f,.44f,.42f),.05f,sm),D_GRANITE); G.gstep = .25f; turn(0,0,0,{{0,.62f},{.16f,.62f},{.18f,.60f},{.185f,.50f},{.36f,.48f},{.38f,.46f},{.385f,.33f},{.40f,.31f},{.41f,0}},8);
    mat(bronze(.5f),D_IRON); turn(0,0,0,{{.40f,.22f},{.44f,.22f},{.46f,.19f},{.52f,.15f},{.62f,.13f},{.66f,.14f},{.70f,.12f},{.74f,.085f}},24); mat(painted(Vec3(.72f,.72f,.70f)),D_IRON); G.dens *= .5f; addTube({Vec3(0,.70f,0),Vec3(0,3.5f,0),Vec3(0,6.5f,0),Vec3(0,9.05f,0)},.075f,18,false,.6f,true,[](float t) { return lerpf(1.f,.55f,t); }); G.dens *= 2.f; { With w; mat(brass(.1f),D_IRON); turn(0,9.12f,0,ball(0,.10f,9),18); turn(0,9.0f,0,{{0,.05f},{.02f,.07f},{.04f,.05f}},14); }
    { With w; mat(flat(Vec3(.70f,.68f,.62f),.9f),D_FLAT); addTube({Vec3(.085f,1.5f,.02f),Vec3(.09f,5.f,.02f),Vec3(.065f,8.95f,.02f)},.006f,5,false,1.f); mat(bareSteel(),D_IRON); box(.085f,1.5f,0,.014f,.07f,.012f,.005f); }
    { With w; G.dens *= .7f; G.paint = [](const S& s, M& m) { float x = s.u, y = s.v; Vec3 c = y > .66f ? Vec3(.15f,.28f,.24f) : y > .33f ? Vec3(.78f,.75f,.66f) : Vec3(.56f,.25f,.17f); float px = (x-.36f)*1.6f, py = (y-.495f)*1.0f; float ar = cov(std::max(std::fabs(px)-.135f,std::fabs(py)-.135f),.004f)*(1-cov(std::max(std::fabs(px)-.065f,std::max(-.2f-py,py-.05f)),.004f)*(py < .05f ? 1.f : 0.f)); ar *= 1-(std::sqrt(px*px+sq(py-.05f)) < .065f ? 1.f : 0.f); c = lerp(c,Vec3(.15f,.26f,.22f),ar); m.c = c*(1+.05f*fbm(s.P*9.f,3)+.02f*noise(Vec3(s.a*300,s.b*300,1))); m.r = .88f; m.h = .0003f*std::sin(s.a*900)*std::sin(s.b*900); float hem = sst(.03f,.02f,s.border()); m.c = m.c*(1-.10f*hem); }; G.detail = 8; for (int f = 0; f < 2; ++f) { SHARED("flag"); addGrid(36,16,2.1f,1.25f,false,[=](float u, float v) { float x = u*2.1f, y = v*1.25f; float z = .10f*std::sin(x*3.2f-.6f+y*.5f)*sst(0,.5f,x)+.05f*std::sin(x*7.f+y*2.f)*sst(0,.8f,x); return Vec3(.06f+x*.94f,7.62f+y-.20f*x*x*.35f,z+(f ? -.001f : .001f)); },Disp(),f ? -1.f : 1.f); } }
}
static void ringBench() {       // a quarter of the plaza's ring: radius 9, 34 degrees, slats on granite
    SM sm; sm.d.ground = .8f; sm.d.drops = .6f; sm.chips = .6f; const float R = 9.0f, A = .29f; const int N = 3; G.gstep = .2f; mat(granite(Vec3(.48f,.46f,.44f),.05f,sm),D_GRANITE); // the origin is the middle of the seat; the plaza's centre is at -z
    auto at = [&](float a) { return mv(std::sin(a)*R,0,std::cos(a)*R-R)*ry(a); };
    for (int i = 0; i < N; ++i) { SHARED(S_("rbk",i%2)); PUT(at((i-2)*A/(N-1)*.92f)); addBox(Vec3(.001f,.001f,.001f),.0001f,0); PUT(mv(0,.20f,0)); PUT(ry(kPi*.5f)); addExtrude({{-.24f,-.20f,.012f},{.24f,-.20f,.012f},{.24f,-.12f,.02f},{.17f,-.04f,.05f},{.18f,.13f,.03f},{.24f,.19f,.012f},{-.24f,.19f,.012f},{-.18f,.13f,.03f},{-.17f,-.04f,.05f},{-.24f,-.12f,.02f}},.16f,.010f); }
    WM wm; wm.grey = .45f; wm.gloss = .25f; wm.d.drops = .6f; mat(wood(Vec3(.42f,.27f,.165f),wm),D_WOOD); const int M = 17; for (int i = 0; i < M; ++i) { SHARED(S_("rbs",i%4)); PUT(at(((i+.5f)/M-.5f)*A)); PUT(mv(0,.427f,0)); PUT(ry(kPi*.5f)); addBox(Vec3(.27f,.020f,R*A/M*.5f-.006f),.007f); } mat(galv(.4f,.4f),D_IRON); for (int s = -1; s <= 1; s += 2) { std::vector<Vec3> p; for (int i = 0; i <= 12; ++i) { float a = (i/12.f-.5f)*A*.98f; p.push_back(Vec3(std::sin(a)*(R+s*.15f),.398f,std::cos(a)*(R+s*.15f)-R)); } addTube(p,.012f,6,false,.3f); }
}

static void registerLandmarks() {
    reg(1,"arch",Vec3(6.45f,7.665f,1.15f),Vec3(0,7.665f,0),.60f,.3f,arch,1.6f);
    reg(1,"fountain",Vec3(4.36f,1.22f,4.36f),Vec3(0,1.22f,0),.62f,.25f,fountain,.6f);
    reg(1,"statue",Vec3(.90f,2.27f,.90f),Vec3(0,2.27f,0),.95f,.2f,statue,.5f);
    reg(1,"wing_wall",Vec3(8.2f,.55f,.28f),Vec3(0,.55f,0),.60f,.25f,wingWall,.35f);
    reg(1,"gate_pier",Vec3(.22f,1.28f,.22f),Vec3(0,1.28f,0),.75f,.2f,gatePier,.3f);
    reg(1,"flagpole",Vec3(.62f,4.6f,.62f),Vec3(0,4.6f,0),.65f,.25f,flagpole,.4f);
    reg(1,"bench_ring",Vec3(1.31f,.224f,.33f),Vec3(0,.224f,-.2f),.70f,.2f,ringBench,.3f);
}
