// street.h - the furniture of the square. Model space: metres, y = 0 is the ground.
#pragma once
#include "paint.h"

enum { D_FLAT = 0, D_IRON = 1, D_WOOD = 2, D_STONE = 3, D_GRANITE = 4, D_CONCRETE = 5, D_PLASTIC = 6, D_PAPER = 7 };
struct Model { std::string name; Vec3 half, pivot; float dens, gstep, aoR; bool ground; std::function<void()> build; int atlas; };
static std::vector<Model> MODELS;
// the box it replaces: half sizes, and where its centre is in model space
inline void reg(int atlas, const char* n, Vec3 half, Vec3 pivot, float dens, float gstep, std::function<void()> b, float aoR = .30f, bool ground = true) { MODELS.push_back({n,half,pivot,dens,gstep,aoR,ground,b,atlas}); }

static const Vec3 kIronC(.135f,.155f,.145f);
static void mat(const Paint& p, int detail) { G.paint = p; G.detail = detail; }
// closed lathe in world-up, at a place
static void turn(float x, float y, float z, const Prof& p, int segs = 24) { PUT(mv(x,y,z)); PUT(zUp()); addLathe(p,segs); }
static Prof ball(float y, float r, int n = 7) { Prof p; for (int i = 0; i <= n; ++i) { float a = -kPi*.5f+kPi*i/n; p.push_back({y+r*std::sin(a),std::max(0.f,r*std::cos(a))}); } return p; }
static Surf cyl(const std::function<float(float,float)>& r, const std::function<float(float)>& y) { return [=](float u, float v) { float a = 2*kPi*u, R = r(u,v); return Vec3(std::cos(a)*R,y(v),std::sin(a)*R); }; }
// flat bar bent in the zy plane at x
static void casting(float x, const std::vector<std::pair<float,float>>& zy, float hw, float ht, float step = .03f, bool closed = false) {
    std::vector<Vec3> p, o; int n = (int)zy.size();
    for (int i = 0; i < n; ++i) p.push_back(Vec3(x,zy[i].second,zy[i].first));
    for (int i = 0; i < n; ++i) { Vec3 t = p[closed ? (i+1)%n : std::min(n-1,i+1)]-p[closed ? (i+n-1)%n : std::max(0,i-1)]; o.push_back(normalizeSafe(Vec3(0,-t.z,t.y),Vec3(0,1,0))); }
    addSweep(p,o,hw,ht,closed,step,ht*.7f);
}
static void weld(const Vec3& a, const Vec3& dir, float r) { bolt(a,dir,r,r*.5f,8); }

// ================================================================== lamps ===
static void leafRing(float y0, float y1, float r0, float r1, int n, float ph, const char* key) {
    for (int i = 0; i < n; ++i) {
        float a0 = 2*kPi*(i+ph)/n; SHARED(key);
        float H = y1-y0, WA = 2*kPi/n*.96f;
        addGrid(10,12,r0*WA,H*1.15f,false,[=](float u, float v) {
            float s = u*2-1, shape = std::sqrt(std::max(0.f,1-std::pow(v,2.6f)))*(.86f+.14f*std::cos(v*kPi*4)); float a = a0+s*.5f*WA*shape;
            float R = lerpf(r0,r1,v)+.004f+.016f*(1-s*s)*(1-.4f*v)+.030f*std::pow(v,3.f)-.006f*std::exp(-sq(s/.10f)); return Vec3(std::cos(a)*R,y0+H*(v-.10f*std::pow(v,6.f)),std::sin(a)*R); },Disp(),-1.f,.01f);
    }
}
static void lampPark() {
    PM pm; pm.chips = .34f; pm.rust = .30f; pm.thick = 1.4f; mat(painted(kIronC,pm),D_IRON);
    turn(0,0,0,{{0,.0f},{0,.215f},{.030f,.215f},{.042f,.205f},{.048f,.190f},{.105f,.186f},{.125f,.166f},{.150f,.158f},{.300f,.146f},{.335f,.132f},{.350f,.112f},{.362f,.118f},{.385f,.124f},{.408f,.118f},{.420f,.104f},{.46f,.100f},{.56f,.086f},{.66f,.079f},{.70f,.077f}},32);
    leafRing(.150f,.345f,.152f,.120f,10,0,"lampleaf"); leafRing(.425f,.66f,.100f,.080f,8,.5f,"lampleaf2");
    for (int i = 0; i < 4; ++i) { float a = kPi*.25f+i*kPi*.5f; bolt(Vec3(std::cos(a)*.200f,.030f,std::sin(a)*.200f),Vec3(0,1,0),.013f,.012f,6); }
    { // access door with a lock on the base
        With w; PUT(ry(kPi*.5f)); PUT(mv(0,.225f,.146f)); PUT(rx(-.10f)); addBox(Vec3(.042f,.062f,.008f),.004f,31); bolt(Vec3(.026f,0,.008f),Vec3(0,0,1),.006f,.004f,5); }
    turn(0,0,0,{{.70f,.077f},{.71f,.090f},{.725f,.096f},{.74f,.090f},{.75f,.076f}},24);
    addGrid(72,16,2*kPi*.068f,2.78f,true,cyl([](float u, float v) { float f = .5f+.5f*std::cos(2*kPi*u*12), e = sst(0,.02f,v)*sst(1,.98f,v); return lerpf(.074f,.046f,v)-.0085f*std::pow(f,.7f)*e; },[](float v) { return .75f+2.78f*v; }),Disp(),-1.f);
    turn(0,0,0,{{3.53f,.046f},{3.535f,.060f},{3.55f,.066f},{3.565f,.060f},{3.575f,.048f},{3.60f,.044f},{3.64f,.044f},{3.66f,.052f},{3.70f,.056f},{3.74f,.050f},{3.78f,.042f},{3.90f,.040f},{4.00f,.046f},{4.08f,.066f},{4.14f,.102f},{4.18f,.150f},{4.195f,.185f},{4.205f,.196f},{4.225f,.196f},{4.235f,.185f},{4.245f,.165f},{4.245f,0}},32);
    leafRing(3.92f,4.15f,.044f,.105f,6,0,"lampleaf3");
    bar(Vec3(-.30f,3.70f,0),Vec3(.30f,3.70f,0),.0125f,8); for (int s = -1; s <= 1; s += 2) { PUT(mv(s*.30f,3.70f,0)); PUT(zUp()); addLathe(ball(0,.024f),10); }
    for (int i = 0; i < 4; ++i) { float a = i*kPi*.5f+kPi*.25f, c = std::cos(a), s = std::sin(a); addTube({Vec3(c*.045f,3.80f,s*.045f),Vec3(c*.12f,3.86f,s*.12f),Vec3(c*.165f,3.97f,s*.165f),Vec3(c*.13f,4.07f,s*.13f),Vec3(c*.09f,4.02f,s*.09f),Vec3(c*.105f,3.97f,s*.105f)},.0085f,6,false,.02f); }
    // the glass
    { With w; mat(opal(),D_FLAT); G.emis = 1; turn(0,0,0,curve({{4.235f,.150f},{4.30f,.190f},{4.42f,.222f},{4.55f,.226f},{4.68f,.204f},{4.79f,.160f}},5),28); }
    // cage
    for (int i = 0; i < 8; ++i) { float a = i*kPi*.25f, c = std::cos(a), s = std::sin(a); SHARED("lampcage"); auto q = [&](float y, float r) { return Vec3(c*r,y,s*r); }; std::vector<Vec3> p = {q(4.235f,.172f),q(4.30f,.200f),q(4.42f,.232f),q(4.55f,.236f),q(4.68f,.214f),q(4.80f,.175f)}; std::vector<Vec3> o(p.size(),Vec3(c,0,s)); addSweep(p,o,.007f,.005f,false,.03f,.002f); }
    turn(0,0,0,{{4.470f,.2300f},{4.474f,.240f},{4.494f,.240f},{4.498f,.2300f}},32);
    turn(0,0,0,{{4.775f,.12f},{4.775f,.238f},{4.785f,.252f},{4.800f,.256f},{4.815f,.250f},{4.825f,.226f},{4.845f,.205f},{4.885f,.168f},{4.925f,.130f},{4.945f,.118f},{4.955f,.124f},{4.97f,.120f},{4.98f,.095f},{5.01f,.070f},{5.04f,.052f},{5.055f,.034f},{5.065f,.024f},{5.085f,.040f},{5.11f,.047f},{5.135f,.040f},{5.155f,.018f},{5.20f,.010f},{5.26f,0}},28);
    for (int i = 0; i < 8; ++i) { float a = (i+.5f)*kPi*.25f; SHARED("lampfin"); PUT(ry(-a)); PUT(mv(.246f,4.815f,0)); PUT(rx(0)); addExtrude({{-.012f,0,0},{.012f,0,0},{.010f,.022f,.004f},{0,.040f,0},{-.010f,.022f,.004f}},.005f,.0015f); }
}
static void lampStreet() {       // the light is at (0,4.6,0); the pole stands behind it
    PM pm; pm.chips = .3f; pm.rust = .25f; Vec3 c(.20f,.215f,.22f); mat(painted(c,pm),D_IRON); const float px = -1.35f;
    turn(px,0,0,{{0,0},{0,.20f},{.02f,.20f},{.035f,.19f},{.035f,.125f},{.05f,.118f},{.90f,.100f},{.93f,.104f},{.95f,.096f},{.97f,.074f}},24);
    for (int i = 0; i < 4; ++i) { float a = kPi*.25f+i*kPi*.5f; hexBolt(Vec3(px+std::cos(a)*.165f,.035f,std::sin(a)*.165f),Vec3(0,1,0),.020f,.010f); bar(Vec3(px+std::cos(a)*.165f,.04f,std::sin(a)*.165f),Vec3(px+std::cos(a)*.165f,.075f,std::sin(a)*.165f),.009f,6); }
    { PUT(mv(px,.50f,.112f)); addBox(Vec3(.045f,.11f,.006f),.004f,31); bolt(Vec3(0,.085f,.006f),Vec3(0,0,1),.007f,.004f,5); bolt(Vec3(0,-.085f,.006f),Vec3(0,0,1),.007f,.004f,5); }
    addTube({Vec3(px,.95f,0),Vec3(px,2.2f,0),Vec3(px,3.6f,0),Vec3(px,4.35f,0),Vec3(px+.10f,4.80f,0),Vec3(px+.42f,5.02f,0),Vec3(px+.80f,4.98f,0),Vec3(px+1.02f,4.90f,0)},.062f,16,false,.12f,true,[](float t) { return lerpf(1.1f,.62f,t); });
    for (float y : {1.55f,3.1f}) turn(px,y,0,{{-.03f,.066f},{-.028f,.073f},{.028f,.073f},{.03f,.066f}},20);
    { With w; mat(flat(Vec3(.86f,.84f,.78f),.5f),D_PAPER); PUT(mv(px,1.85f,.069f)); addPlate(.075f,.11f); }
    { With w; mat(then(flat(Vec3(.85f,.83f,.78f),.5f),[](const S& s, M& m) { m.c = lerp(m.c,Vec3(.12f,.12f,.13f),textC("07 418",s.a-s.W*.5f,s.b-s.H*.5f,.024f,.11f,.0008f)); }),D_PAPER); PUT(mv(px,1.85f,.070f)); addPlate(.10f,.05f); }
    // head: a flat cobra with fins
    { PUT(mv(-.02f,4.80f,0)); addBox(Vec3(.32f,.060f,.135f),.045f,63); for (int i = 0; i < 9; ++i) { SHARED("cobrafin"); box(-.18f+i*.045f,.066f,0,.004f,.016f,.105f,.002f); } box(-.30f,-.005f,0,.06f,.045f,.06f,.02f); }
    turn(.06f,4.86f,0,{{0,.034f},{.01f,.034f},{.02f,.028f},{.055f,.028f},{.062f,.02f},{.062f,0}},14);
    { With w; mat(opal(Vec3(.88f,.88f,.86f)),D_FLAT); G.emis = 1; PUT(mv(.03f,4.735f,0)); addBox(Vec3(.20f,.016f,.095f),.012f); }
    { With w; PM pr; mat(painted(Vec3(.30f,.30f,.31f),pr),D_IRON); PUT(mv(.03f,4.742f,0)); for (int s = -1; s <= 1; s += 2) { box(0,0,s*.104f,.215f,.014f,.009f,.003f); box(s*.21f,0,0,.009f,.014f,.10f,.003f); } }
}
static void lampBollard() {      // a knee high colour light, its lens at 0.7
    Vec3 c(.19f,.20f,.21f); PM pm; pm.chips = .4f; mat(painted(c,pm),D_IRON);
    turn(0,0,0,{{0,0},{0,.14f},{.015f,.14f},{.022f,.13f},{.03f,.100f},{.05f,.092f},{.56f,.088f},{.57f,.094f},{.585f,.094f},{.595f,.080f}},28);
    for (int i = 0; i < 4; ++i) { float a = i*kPi*.5f+.4f; hexBolt(Vec3(std::cos(a)*.118f,.022f,std::sin(a)*.118f),Vec3(0,1,0),.010f,.006f); }
    { With w; mat(opal(Vec3(.92f,.92f,.92f)),D_FLAT); G.emis = 1; G.tint = 1; turn(0,0,0,{{.590f,.070f},{.60f,.074f},{.79f,.074f},{.80f,.070f}},24); }
    for (int i = 0; i < 4; ++i) { SHARED("bolfin"); turn(0,.632f+i*.042f,0,{{-.004f,.06f},{-.008f,.112f},{-.004f,.116f},{.002f,.112f},{.006f,.06f}},28); }
    for (int i = 0; i < 3; ++i) { float a = i*2*kPi/3; bar(Vec3(std::cos(a)*.092f,.59f,std::sin(a)*.092f),Vec3(std::cos(a)*.092f,.80f,std::sin(a)*.092f),.006f,6); }
    turn(0,0,0,{{.795f,.06f},{.795f,.112f},{.805f,.118f},{.82f,.116f},{.84f,.095f},{.852f,.05f},{.855f,0}},28);
}

// ================================================================== bench ===
static void bench() {
    PM pm; pm.chips = .42f; pm.rust = .45f; pm.thick = 1.5f; mat(painted(kIronC,pm),D_IRON);
    for (int k = 0; k < 3; ++k) {
        float x = (k-1)*1.06f; SHARED("benchend");
        casting(x,{{-.275f,0},{-.235f,.16f},{-.185f,.34f},{-.170f,.45f},{-.195f,.58f},{-.240f,.72f},{-.285f,.845f},{-.300f,.868f}},.021f,.0135f);
        casting(x,{{.285f,0},{.262f,.10f},{.232f,.24f},{.225f,.36f},{.235f,.455f},{.262f,.485f}},.021f,.0135f);
        casting(x,{{-.180f,.452f},{-.05f,.470f},{.10f,.468f},{.235f,.474f}},.021f,.0145f);
        casting(x,{{.205f,.20f},{.10f,.30f},{-.02f,.325f},{-.14f,.28f},{-.20f,.22f}},.013f,.009f);
        casting(x,{{.10f,.30f},{.06f,.37f},{.0f,.385f},{-.045f,.355f},{-.03f,.31f},{.005f,.315f}},.011f,.007f,.02f);
        casting(x,{{-.02f,.325f},{.03f,.40f},{.05f,.455f}},.011f,.008f);
        box(x,.010f,-.275f,.028f,.010f,.045f,.004f); box(x,.010f,.285f,.028f,.010f,.045f,.004f);
        bolt(Vec3(x,.019f,-.300f),Vec3(0,1,0),.009f,.007f,6); bolt(Vec3(x,.019f,.312f),Vec3(0,1,0),.009f,.007f,6);
        if (k != 1) { casting(x,{{-.228f,.655f},{-.12f,.672f},{.04f,.676f},{.18f,.672f},{.262f,.655f},{.292f,.612f},{.272f,.572f},{.240f,.585f},{.246f,.615f}},.024f,.0125f,.025f); casting(x,{{.258f,.485f},{.272f,.53f},{.285f,.59f}},.016f,.010f); casting(x,{{-.02f,.670f},{.02f,.60f},{.0f,.54f},{-.06f,.50f},{-.10f,.47f}},.012f,.008f); }
        else { casting(x,{{.26f,.485f},{.262f,.49f},{.262f,.50f}},.012f,.008f); casting(x,{{-.02f,.50f},{-.021f,.51f},{-.021f,.515f}},.010f,.006f); }
    }
    bar(Vec3(-1.06f,.315f,-.02f),Vec3(1.06f,.315f,-.02f),.010f,8);
    WM wm; wm.grey = .40f; wm.gloss = .30f; wm.crack = .6f; wm.d.drops = .8f; wm.d.dust = .35f; wm.d.ground = 0; wm.d.crev = .5f;
    const Vec3 wc(.44f,.275f,.165f); G.dens *= 1.25f;
    auto slat = [&](float y, float z, float tilt, float w, int v) {
        mat(wood(wc,wm),D_WOOD); SHARED(S_("benchslat",v)); PUT(mv(0,y,z)); PUT(rx(tilt)); addBox(Vec3(1.195f,.0165f,w),.006f);
    };
    for (int i = 0; i < 6; ++i) slat(.5035f-.0028f*sq((i-2.6f)),-.135f+i*.079f,(2.6f-i)*-.012f,.0345f,i%3);
    for (int i = 0; i < 4; ++i) slat(.575f+i*.083f,-.1755f-i*.031f,-1.215f,.0345f,(i+1)%3);
    mat(bareSteel(.42f,.45f,.5f),D_IRON);
    for (int k = 0; k < 3; ++k) { float x = (k-1)*1.06f; for (int i = 0; i < 6; ++i) { SHARED("benchbolt"); bolt(Vec3(x,.519f-.0028f*sq((i-2.6f)),-.135f+i*.079f),Vec3(0,1,0),.0085f,.0035f,10); } for (int i = 0; i < 4; ++i) { SHARED("benchbolt"); bolt(Vec3(x,.581f+i*.083f,-.1600f-i*.031f),normalize(Vec3(0,.35f,.94f)),.0085f,.0035f,10); } }
    { With w; mat(then(brass(.3f),[](const S& s, M& m) { if (s.N.z < .5f) return; float x = s.a-s.W*.5f, y = s.b-s.H*.5f; float t = std::max(textC("SIT A WHILE",x,y-.006f,.0085f,.11f,.0005f),textC("FOR ODA M. WHO FED THE SPARROWS",x,y+.009f,.0050f,.12f,.0004f)); m.h -= t*.0004f; m.c = lerp(m.c,Vec3(.14f,.11f,.08f),t*.85f); m.m *= 1-t*.7f; }),D_IRON); G.dens *= 2.2f; PUT(mv(.40f,.748f,-.222f)); PUT(rx(-1.215f+kPi*.5f)); addBox(Vec3(.062f,.020f,.0015f),.001f); }
}

// =================================================================== bins ===
static void binSlats() {        // .56 x .96 x .56, steel slats round a liner
    PM pm; pm.chips = .45f; pm.rust = .55f; Vec3 c(.155f,.245f,.175f); mat(painted(c,pm),D_IRON);
    turn(0,0,0,{{0,0},{0,.19f},{.012f,.196f},{.045f,.196f},{.052f,.188f},{.052f,0}},28);
    for (int i = 0; i < 4; ++i) { float a = i*kPi*.5f+.78f; turn(std::cos(a)*.15f,0,std::sin(a)*.15f,{{0,.016f},{-.0f,.018f},{.01f,.018f}},8); }
    for (int i = 0; i < 30; ++i) {
        float a = 2*kPi*i/30, cs = std::cos(a), sn = std::sin(a); SHARED(S_("binslat",i%3));
        auto q = [&](float y, float r) { return Vec3(cs*r,y,sn*r); }; std::vector<Vec3> p = {q(.045f,.196f),q(.16f,.203f),q(.40f,.215f),q(.62f,.226f),q(.76f,.238f),q(.86f,.258f),q(.915f,.276f)}; std::vector<Vec3> o; for (size_t k = 0; k < p.size(); ++k) o.push_back(normalize(Vec3(cs,k > 4 ? -.35f : 0.f,sn))); addSweep(p,o,.0125f,.0028f,false,.07f,.0015f); }
    for (float y : {.17f,.50f,.78f}) { float r = y < .3f ? .208f : y < .6f ? .224f : .244f; std::vector<Vec3> p; for (int i = 0; i < 24; ++i) { float a = 2*kPi*i/24; p.push_back(Vec3(std::cos(a)*r,y,std::sin(a)*r)); } addTube(p,.0065f,7,true,.045f); }
    { std::vector<Vec3> p; for (int i = 0; i < 28; ++i) { float a = 2*kPi*i/28; p.push_back(Vec3(std::cos(a)*.280f,.925f,std::sin(a)*.280f)); } addTube(p,.0125f,10,true,.04f); }
    { With w; mat(then(painted(Vec3(.72f,.71f,.66f),pm),[](const S& s, M& m) { float x = s.a-s.W*.5f, y = s.b-s.H*.5f; float t = std::max(textC("LITTER",x,y-.018f,.040f,.12f),textC("KEEP THE SQUARE KIND",x,y+.034f,.0135f,.11f)); m.c = lerp(m.c,Vec3(.10f,.20f,.13f),t*.9f); }),D_IRON); G.dens *= 1.5f; addGrid(14,4,.26f,.17f,false,[](float u, float v) { float a = kPi*.5f+(.5f-u)*1.13f; float R = .2325f; return Vec3(std::cos(a)*R,.56f+v*.17f,std::sin(a)*R); },Disp(),1.f,.006f); }
    { With w; G.paint = [](const S& s, M& m) { float f = fbm(s.P*16.f,4), g = noise(s.P*90.f); m.c = grey(.135f)*(1+.25f*f); m.r = .34f+.12f*g; m.h = .004f*f+.001f*g; }; G.detail = D_PLASTIC; // the bag, folded over the rim
      addGrid(48,14,1.4f,.75f,true,cyl([](float u, float v) { float w = .010f*std::sin(u*2*kPi*9+v*6)+.007f*std::sin(u*2*kPi*17+2); float r = v < .12f ? lerpf(.298f,.288f,v/.12f) : lerpf(.270f,.205f,(v-.12f)/.88f); return r+w*(v < .12f ? .6f : 1.f); },[](float v) { return v < .12f ? lerpf(.86f,.945f,v/.12f) : lerpf(.945f,.50f,(v-.12f)/.88f); }),Disp(),1.f); }
    // what people left
    { With w; G.paint = [](const S& s, M& m) { float f = fbm(s.P*22.f,4); m.c = Vec3(.16f,.155f,.15f)*(1+.3f*f); m.r = .55f; m.h = .006f*f; }; G.detail = D_PAPER; turn(0,.62f,0,{{0,.235f},{.02f,.19f},{.05f,.10f},{.06f,0}},18); }
    { With w; mat(then(flat(Vec3(.84f,.81f,.74f),.7f),[](const S& s, M& m) { float k = fillBox(s.v-.45f,0,.14f,1); m.c = lerp(m.c,Vec3(.46f,.20f,.14f),k); m.c = m.c*(1+.1f*fbm(s.P*40.f,3)); }),D_PAPER); PUT(mv(.07f,.70f,.05f)); PUT(rz(-.7f)); PUT(zUp()); addLathe({{-.06f,0},{-.06f,.030f},{.06f,.042f},{.062f,.044f},{.065f,.042f},{.065f,.036f},{-.04f,.026f}},16); }
    { With w; mat(flat(Vec3(.20f,.34f,.24f),.14f),D_FLAT); PUT(mv(-.09f,.70f,-.03f)); PUT(rz(.9f)); PUT(zUp()); addLathe({{-.11f,0},{-.11f,.030f},{.02f,.030f},{.06f,.022f},{.085f,.012f},{.12f,.012f},{.122f,.014f},{.13f,.013f},{.13f,0}},16); }
    for (int i = 0; i < 4; ++i) { With w; mat([=](const S& s, M& m) { float f = fbm(s.P*35.f,4); m.c = (i == 2 ? Vec3(.70f,.58f,.40f) : Vec3(.80f,.78f,.73f))*(1+.18f*f); m.r = .9f; m.h = .005f*f; },D_PAPER); float a = 1.1f+i*1.7f; PUT(mv(std::cos(a)*.13f,.685f+.015f*i,std::sin(a)*.13f)); PUT(rx(a)); PUT(ry(i*2.1f)); SHARED(i == 2 ? "binpaperb" : "binpaper"); addBox(Vec3(.052f,.034f,.045f),.028f,63,.004f); }
    { With w; mat([](const S& s, M& m) { m.c = Vec3(.76f,.75f,.71f)*(1+.06f*fbm(s.P*30.f,3)); m.r = .9f; float ln = fr(s.b/.011f); float k = (1-sst(.35f,.45f,ln))*(s.a > .015f && s.a < s.W-.015f ? 1.f : 0.f)*(noise(Vec3(s.a*160.f,std::floor(s.b/.011f),1)) > -.25f ? 1.f : .25f); m.c = lerp(m.c,Vec3(.25f,.25f,.26f),k*.65f); m.h = .003f*fbm(s.P*12.f,3); },D_PAPER); PUT(mv(-.02f,.745f,.09f)); PUT(rx(-.5f)); PUT(rz(.4f)); addBox(Vec3(.14f,.016f,.085f),.010f); }
}
static void wheelie() {         // .64 x 1.04 x .64
    Dirt d; d.ground = .7f; Vec3 c(.235f,.270f,.165f); mat(plastic(c,.50f,.8f,d),D_PLASTIC);
    G.warp = [](const Vec3& p) { float t = saturate(p.y/.92f), k = lerpf(.78f,1.f,t); return Vec3(p.x*k,p.y,p.z*lerpf(.80f,1.f,t)+.02f*t); };
    { G.paint = then(plastic(c,.50f,.8f,d),[](const S& s, M& m) { float x = s.a-s.W*.5f, y = s.b; if (s.W < .3f || s.H < .5f) return; float st = textC("CITY 1140-B",x,y-.60f,.052f,.12f,.002f); st *= sst(-.4f,-.05f,fbm(s.P*60.f,3)); m.c = lerp(m.c,Vec3(.74f,.74f,.68f),st*.85f); sticker(s,m,s.W*.70f,.36f,.075f,.045f,.10f,Vec3(.78f,.74f,.30f),Vec3(.12f,.12f,.12f),"NO ASHES","HOT LOADS BURN",.35f); if (s.N.z > .5f) tag(s,m,s.W*.38f,.28f,.24f,Vec3(.13f,.13f,.17f),11); });
      PUT(mv(0,.50f,0)); addBox(Vec3(.262f,.42f,.270f),.045f,63); }
    G.paint = plastic(c,.50f,.8f,d);
    for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 3; ++i) { SHARED("wrib"); box(s*.264f,.50f,-.13f+i*.13f,.006f,.30f,.014f,.005f); }
    box(0,.915f,0,.292f,.030f,.300f,.012f); box(0,.885f,0,.278f,.012f,.287f,.006f);
    G.warp = nullptr;
    { Put t(mv(0,.958f,.02f)); G.paint = then(plastic(c*.92f,.50f,.7f,d),[](const S& s, M& m) { if (s.N.y < .6f) return; float x = s.a-s.W*.5f, y = s.b-s.H*.5f; float k = textC("KEEP SHUT",x,y,.05f,.13f,.002f); m.h += k*.0014f; }); addBox(Vec3(.300f,.026f,.305f),.022f,63,.030f); G.paint = plastic(c*.92f,.50f,.7f,d); box(0,-.012f,.305f,.20f,.012f,.016f,.006f); }
    bar(Vec3(-.20f,.94f,-.315f),Vec3(.20f,.94f,-.315f),.014f,10); for (int s = -1; s <= 1; s += 2) { box(s*.21f,.93f,-.295f,.022f,.035f,.035f,.008f); }
    { With w; mat(rubber(.14f,.6f),D_PLASTIC); for (int s = -1; s <= 1; s += 2) { SHARED("wwheel"); PUT(mv(s*.262f,.11f,-.215f)); PUT(ry(kPi*.5f*s)); addLathe({{-.028f,0},{-.028f,.080f},{-.024f,.098f},{-.016f,.108f},{.016f,.108f},{.024f,.098f},{.028f,.080f},{.020f,.062f},{.016f,.03f},{.030f,.026f},{.030f,0}},22); } bar(Vec3(-.26f,.11f,-.215f),Vec3(.26f,.11f,-.215f),.011f,8); }
    G.paint = plastic(c,.50f,.8f,d); box(0,.045f,.10f,.17f,.045f,.08f,.02f);
}
static void dumpster() {        // 1.10 x .84 x .80, a small steel skip with lids
    PM pm; pm.chips = .62f; pm.rust = .75f; pm.rough = .50f; pm.d.ground = .8f; Vec3 c(.185f,.265f,.225f); Paint base = painted(c,pm);
    Paint face = then(base,[](const S& s, M& m) { m.h += .0035f*fbm(s.P*3.1f,2)+.0018f*fbm(s.P*8.f+Vec3(5,5,5),2); if (s.W < .6f || s.N.y > .4f) return; if (s.N.z > .4f) { stencil(s,m,"BRODY CARTING",s.W*.5f,s.H*.60f,.072f,Vec3(.78f,.77f,.70f)); stencil(s,m,"NO PARKING",s.W*.5f,s.H*.26f,.034f,Vec3(.78f,.77f,.70f)); sticker(s,m,s.W*.84f,s.H*.32f,.070f,.050f,-.12f,Vec3(.80f,.46f,.16f),Vec3(.10f,.10f,.10f),"NIGHT OWL","FM 88.4",.5f); tag(s,m,s.W*.22f,s.H*.40f,.30f,Vec3(.62f,.66f,.70f),5,.009f); } else if (s.N.z < -.4f) { tag(s,m,s.W*.40f,s.H*.5f,.46f,Vec3(.13f,.13f,.15f),23,.012f); } });
    mat(face,D_IRON);
    // body: sloped front
    { PUT(ry(kPi*.5f)); G.gstep = .09f; addExtrude({{-.345f,.10f,.02f},{.345f,.10f,.02f},{.385f,.70f,.02f},{-.385f,.80f,.02f}},.515f,.006f,3,8); }
    mat(base,D_IRON);
    for (int i = 0; i < 5; ++i) { float x = -.44f+i*.22f; SHARED("dribf"); PUT(mv(x,.40f,.372f)); PUT(rx(-.066f)); addBox(Vec3(.022f,.28f,.014f),.004f,31); }
    for (int s = -1; s <= 1; s += 2) { for (int i = 0; i < 3; ++i) { SHARED("dribs"); box(s*.520f,.44f,-.22f+i*.22f,.012f,.27f,.020f,.004f); } box(s*.545f,.46f,0,.034f,.052f,.30f,.006f); box(s*.55f,.46f,0,.016f,.030f,.305f,.003f); }
    { PUT(ry(kPi*.5f)); addExtrude({{.36f,.69f,.004f},{.41f,.69f,.004f},{.41f,.735f,.004f},{-.40f,.835f,.004f},{-.40f,.79f,.004f}},.535f,.004f); }
    { With w; Dirt d; d.dust = .5f; d.drops = .5f; mat(plastic(Vec3(.150f,.155f,.155f),.55f,.9f,d),D_PLASTIC);
      for (int s = -1; s <= 1; s += 2) { SHARED("dlid"); PUT(mv(s*.272f,.792f,.005f)); PUT(rx(.123f)); addGrid(18,14,.53f,.82f,false,[](float u, float v) { float x = (.5f-u)*.53f, z = (v-.5f)*.82f; float rib = .010f*sst(.35f,.5f,std::fabs(fr(u*4)-.5f))*sst(.02f,.10f,v)*sst(.98f,.90f,v); return Vec3(x,.018f+.012f*(1-sq(2*u-1))+rib-.004f*sst(.94f,1.f,v),z); },Disp(),1.f,.02f); addBox(Vec3(.265f,.014f,.41f),.008f); box(0,.020f,.395f,.10f,.010f,.014f,.004f); } }
    bar(Vec3(-.55f,.842f,-.375f),Vec3(.55f,.842f,-.375f),.012f,8);
    { With w; PM p2 = pm; p2.rust = .95f; p2.chips = .8f; mat(painted(Vec3(.13f,.13f,.13f),p2),D_IRON); for (int s = -1; s <= 1; s += 2) for (int t = -1; t <= 1; t += 2) { box(s*.42f,.085f,t*.27f,.055f,.010f,.055f,.004f); } box(0,.10f,.27f,.50f,.012f,.03f,.004f); box(0,.10f,-.27f,.50f,.012f,.03f,.004f); }
    for (int s = -1; s <= 1; s += 2) for (int t = -1; t <= 1; t += 2) { With w; SHARED("dcast"); PUT(mv(s*.42f,0,t*.27f)); mat(rusty(),D_IRON); for (int q = -1; q <= 1; q += 2) box(q*.026f,.055f,0,.004f,.032f,.026f,.002f); mat(rubber(),D_PLASTIC); PUT(mv(0,.042f,0)); PUT(ry(kPi*.5f)); addLathe({{-.020f,0},{-.020f,.034f},{-.014f,.042f},{.014f,.042f},{.020f,.034f},{.020f,0}},16); }
}
static void cone() {            // .24 x .36 x .24
    Dirt d; d.ground = .9f; d.groundH = .10f; Vec3 o(.80f,.315f,.095f);
    Paint p = then(plastic(o,.52f,.9f,d),[](const S& s, M& m) { float y = s.P.y; float k = std::max(fillBox(y-.255f,0,.026f,1,.001f),fillBox(y-.165f,0,.020f,1,.001f)); if (std::sqrt(s.P.x*s.P.x+s.P.z*s.P.z) > .10f) k = 0; Vec3 rf = Vec3(.74f,.74f,.72f)*(1+.10f*fbm(s.P*40.f,3)); float hx = cells(Vec3(s.a*280.f,s.b*280.f,0)).d2-cells(Vec3(s.a*280.f,s.b*280.f,0)).d1; rf = rf*(.92f+.10f*sst(0,.25f,hx)); float w = sst(.10f,.28f,fbm(s.P*42.f,4)); m.c = lerp(m.c,lerp(rf,Vec3(.42f,.40f,.37f),w*.5f),k*(1-.4f*sst(.2f,.35f,fbm(s.P*70.f,3)))); m.r = lerp(m.r,.35f,k); });
    G.gstep = .04f; mat(p,D_PLASTIC); addGrid(40,22,2*kPi*.075f,.335f,true,cyl([](float, float v) { return lerpf(.092f,.026f,sst(0,.02f,v)*v)+.016f*std::exp(-v*18); },[](float v) { return .026f+v*.334f; }),Disp(),-1.f);
    turn(0,0,0,{{.352f,.026f},{.360f,.025f},{.362f,.020f},{.350f,.014f},{.20f,.010f},{.20f,0}},24);
    { With w; mat(rubber(.15f,.6f),D_PLASTIC); G.gstep = .04f; PUT(mv(0,.013f,0)); PUT(rx(-kPi*.5f)); addExtrude(rrect(.120f,.120f,.030f),.013f,.006f); }
    for (int s = -1; s <= 1; s += 2) for (int t = -1; t <= 1; t += 2) { With w; mat(rubber(.15f,.6f),D_PLASTIC); SHARED("conefoot"); box(s*.085f,.028f,t*.085f,.018f,.004f,.018f,.003f); }
}

// ================================================================= crates ===
static void plank(float cx, float cy, float cz, float hx, float hy, float hz, int v, const char* k = "plank", float r = .004f) {
    // boards of one family share their faces: the long axis decides which
    PUT(mv(cx,cy,cz)); SHARED(S_(k,v));
    if (hx >= hy && hx >= hz) { if (hy >= hz) addBox(Vec3(hx,hy,hz),r); else { PUT(rx(kPi*.5f)); addBox(Vec3(hx,hz,hy),r); } }
    else if (hy >= hx && hy >= hz) { PUT(rz(kPi*.5f)); if (hx >= hz) addBox(Vec3(hy,hx,hz),r); else { PUT(rx(kPi*.5f)); addBox(Vec3(hy,hz,hx),r); } }
    else { PUT(ry(kPi*.5f)); if (hy >= hx) addBox(Vec3(hz,hy,hx),r); else { PUT(rx(kPi*.5f)); addBox(Vec3(hz,hx,hy),r); } }
}
static void crate(Vec3 h, int boards, float frameW, const char* stamp, const char* key, Vec3 col, int seed) {
    WM wm; wm.grey = .35f; wm.crack = .7f; wm.d.ground = .5f; Paint wp = wood(col,wm);
    auto nailed = [=](const S& s, M& m) { wp(s,m); if (s.C() < .03f) return; float e = std::min(s.la(),s.L()-s.la()); for (int k = -1; k <= 1; k += 2) nailAt(e-.028f,s.lc()-s.C()*.5f-k*s.C()*.24f,m); };
    Rnd R(seed); mat(nailed,D_WOOD);
    const float t = .012f;
    auto side = [&](const Xf& x, float w, float hh) {      // local xy plane, outward +z
        PUT(x); float bw = 2*hh/boards; for (int i = 0; i < boards; ++i) plank(0,-hh+bw*(i+.5f),-t-.020f+R.r(-.002f,.002f),w-.006f,bw*.5f-.0025f,t,R.i(4),key);
        for (int s = -1; s <= 1; s += 2) plank(s*(w-frameW),0,-t+.004f,frameW,hh,t+.004f,R.i(3),"crframe");
        for (int s = -1; s <= 1; s += 2) plank(0,s*(hh-frameW),-t+.004f,w-2*frameW-.001f,frameW,t+.004f,R.i(3),"crframe");
        float dx = w-2*frameW, dy = hh-2*frameW; PUT(mv(0,0,-t+.001f)); PUT(rz(std::atan2(dy,dx)*(R.f() < .5f ? 1 : -1))); plank(0,0,0,std::sqrt(dx*dx+dy*dy)-frameW*.55f,frameW*.82f,t+.001f,R.i(3),"crframe"); };
    side(mv(0,0,h.z),h.x,h.y); side(ry(kPi)*mv(0,0,h.z),h.x,h.y); side(ry(kPi*.5f)*mv(0,0,h.x),h.z-.028f,h.y); side(ry(-kPi*.5f)*mv(0,0,h.x),h.z-.028f,h.y);
    { PUT(mv(0,h.y,0)); PUT(rx(-kPi*.5f)); int nb = std::max(3,(int)(boards*h.z/h.y+.5f)); float bw = 2*(h.z-.004f)/nb; for (int i = 0; i < nb; ++i) plank(0,-h.z+.004f+bw*(i+.5f),-t+R.r(-.003f,.0f),h.x-.004f,bw*.5f-.003f,t,R.i(4),key); }
    { PUT(mv(0,-h.y,0)); plank(0,t,0,h.x-.01f,t,h.z-.01f,0,"crbottom"); }
    // stencilled plate over the boards
    if (stamp) { With w; mat(then(wood(lerp(col,Vec3(.62f,.52f,.36f),.3f),wm),[=](const S& s, M& m) { if (s.W < .12f) return; stencil(s,m,stamp,s.W*.5f,s.H*.62f,s.H*.26f,Vec3(.14f,.12f,.11f)); stencil(s,m,"FRAGILE",s.W*.5f,s.H*.26f,s.H*.20f,Vec3(.46f,.16f,.12f)); for (int a = 0; a < 2; ++a) for (int b = 0; b < 2; ++b) nailAt(s.a-(a ? s.W-.012f : .012f),s.b-(b ? s.H-.012f : .012f),m,.003f); }),D_WOOD); PUT(mv(-h.x*.10f,h.y*.18f,h.z+.010f)); PUT(rz(.04f)); addBox(Vec3(std::min(.16f,h.x*.42f),std::min(.085f,h.y*.22f),.005f),.002f); }
    // corner irons
    { With w; PM pm; pm.chips = .7f; pm.rust = .8f; mat(painted(Vec3(.16f,.16f,.16f),pm),D_IRON); float cw = std::min(.05f,h.x*.11f); for (int s = -1; s <= 1; s += 2) for (int u = -1; u <= 1; u += 2) for (int q = -1; q <= 1; q += 2) { SHARED("criron"); Put c1(mv(s*h.x,u*h.y,q*h.z)); Xf m; m.x = Vec3((float)-s,0,0); m.y = Vec3(0,(float)-u,0); m.z = Vec3(0,0,(float)-q); Put c2(m); box(cw*.5f,cw*.5f,-.004f,cw*.5f+.003f,cw*.5f+.003f,.0025f,.0015f); box(-.004f,cw*.5f,cw*.5f,.0025f,cw*.5f+.003f,cw*.5f+.003f,.0015f); bolt(Vec3(cw*.5f,cw*.5f,-.0065f),Vec3(0,0,-1),.006f,.003f,6); bolt(Vec3(-.0065f,cw*.5f,cw*.5f),Vec3(-1,0,0),.006f,.003f,6); } }
}
static void cardboardBox() {    // .56 cube
    G.gstep = .08f; const float h = .27f; Vec3 c(.545f,.415f,.275f);
    G.warp = [](const Vec3& p) { float n1 = fbm(p*3.1f+Vec3(2,1,7),2)*.016f; Vec3 q = p; q.x += n1*(p.x > 0 ? 1.f : .6f); q.z += fbm(p*2.7f+Vec3(9,4,4),2)*.014f; float cr = sst(.22f,.0f,length(p-Vec3(.27f,.27f,.27f))); q = q-normalize(Vec3(1,1,1))*cr*.045f; return q; };
    mat(cardboard(c,0),D_PAPER); G.paint = cardboard(c,2);
    PUT(mv(0,.27f,0)); addBox(Vec3(h,h-.006f,h),.007f,0x30,.004f); G.paint = then(cardboard(c,0),[](const S& s, M& m) { sticker(s,m,s.W*.66f,s.H*.60f,.095f,.065f,.05f,Vec3(.80f,.79f,.75f),Vec3(.14f,.14f,.15f),"FRAGILE","LIFT WITH TWO",.2f); }); addBox(Vec3(h,h-.006f,h),.007f,0x03,.004f); G.paint = cardboard(c,0); addBox(Vec3(h,h-.006f,h),.007f,0x08);
    for (int s = -1; s <= 1; s += 2) { PUT(mv(0,h,s*h*.5f)); PUT(rx(s*.022f)); addBox(Vec3(h-.003f,.0035f,h*.5f-.002f),.002f); }
    { With w; G.paint = [](const S& s, M& m) { m.c = Vec3(.64f,.53f,.34f)*(1+.05f*fbm(s.P*30.f,3)); m.r = .26f+.1f*fbm(s.P*60.f,3); m.h = .0004f*fbm(s.P*50.f,3); }; G.detail = D_FLAT; box(0,h+.0055f,0,h-.004f,.0008f,.026f,.0005f); for (int s = -1; s <= 1; s += 2) box(s*(h+.0030f),h-.045f,0,.0008f,.050f,.026f,.0005f); }
}
static void barrel() {          // .44 x .92 x .44
    WM wm; wm.grey = .28f; wm.crack = .6f; wm.gloss = .15f; wm.d.ground = .6f; Vec3 c(.36f,.235f,.14f); Paint wp = wood(c,wm);
    const int N = 18; auto R = [](float v) { return .172f+.046f*std::sin(kPi*lerpf(.08f,.92f,v)); };
    for (int i = 0; i < N; ++i) { SHARED(S_("stave",i%4)); mat(wp,D_WOOD); float a0 = 2*kPi*i/N, w = 2*kPi/N; addGrid(4,14,.072f,.90f,false,[=](float u, float v) { float s = u*2-1, a = a0+s*.5f*w; float r = R(v)-.0045f*std::pow(std::fabs(s),6.f)+.0012f*std::sin(i*5.f); return Vec3(std::cos(a)*r,.01f+v*.90f,std::sin(a)*r); },Disp(),-1.f,.004f); }
    PM pm; pm.chips = .6f; pm.rust = .85f; mat(painted(Vec3(.17f,.165f,.16f),pm),D_IRON);
    for (float y : {.045f,.15f,.30f,.62f,.77f,.875f}) { SHARED(y < .4f ? S_("hoop",(int)(y*100)) : S_("hoop",(int)((.92f-y)*100))); float r0 = R((y-.024f)/.9f)+.0012f, r1 = R((y+.024f)/.9f)+.0012f; turn(0,y,0,{{-.022f,r0},{-.020f,r0+.0035f},{.020f,r1+.0035f},{.022f,r1}},36); }
    for (float y : {.045f,.15f,.30f,.62f,.77f,.875f}) { float a = y*31.f, r = R(y/.9f)+.004f; for (int k = 0; k < 2; ++k) { float b = a+k*.09f; SHARED("hoopriv"); bolt(Vec3(std::cos(b)*r,y,std::sin(b)*r),Vec3(std::cos(b),0,std::sin(b)),.0060f,.003f,8); } }
    for (int e = 0; e < 2; ++e) { With w; mat(wp,D_WOOD); PUT(mv(0,e ? .02f : .895f,0)); for (int i = 0; i < 5; ++i) { float z = -.132f+i*.066f, hw = std::sqrt(std::max(.001f,sq(.170f)-sq(std::fabs(z)+.030f))); SHARED(S_("barhead",i%3)); box(0,0,z,hw,.009f,.0322f,.003f); } }
    { With w; mat(then(wp,[](const S&, M& m) { m.c = m.c*.7f; }),D_WOOD); PUT(mv(0,.46f,R(.5f)-.002f)); addLathe({{0,.030f},{.012f,.027f},{.014f,.02f},{.014f,0}},14); }
}
static void milkCrate() {       // .44 cube, lattice
    Dirt d; d.ground = .6f; Vec3 c(.56f,.185f,.140f); Paint p = plastic(c,.48f,.8f,d); mat(p,D_PLASTIC); const float h = .215f;
    for (int f = 0; f < 4; ++f) { PUT(ry(f*kPi*.5f)); PUT(mv(0,.22f,h-.006f));
        for (int i = 0; i < 9; ++i) { SHARED("mcv"); box(-.172f+i*.043f,-.02f,0,.0055f,.175f,.0055f,.002f); }
        for (int i = 0; i < 6; ++i) { SHARED("mch"); box(0,-.185f+i*.052f,0,.205f,.0050f,.0065f,.002f); }
        { SHARED("mctop"); for (int s = -1; s <= 1; s += 2) box(s*.143f,.150f,0,.067f,.062f,.0085f,.004f); box(0,.196f,0,.080f,.016f,.0085f,.004f); box(0,.102f,0,.080f,.012f,.0085f,.004f); }
        { SHARED("mcrim"); box(0,.207f,.002f,.215f,.010f,.011f,.004f); box(0,-.208f,.001f,.213f,.010f,.009f,.004f); }
        { With w; G.paint = then(p,[](const S& s, M& m) { if (s.W < .2f) return; float k = textC("HUDSON DAIRY",s.a-s.W*.5f,s.b-s.H*.5f,.030f,.13f,.0012f); m.h += k*.0016f; m.c = m.c*(1+.10f*k); }); SHARED("mclab"); box(0,-.03f,.006f,.125f,.028f,.003f,.002f); } }
    for (int f = 0; f < 4; ++f) { PUT(ry(f*kPi*.5f)); SHARED("mccor"); PUT(mv(h-.012f,.22f,h-.012f)); PUT(rx(-kPi*.5f)); addExtrude(rrect(.016f,.016f,.010f),.213f,.003f); }
    for (int i = 0; i < 7; ++i) { SHARED("mcb"); box(-.168f+i*.056f,.014f,0,.005f,.006f,.200f,.002f); box(0,.014f,-.168f+i*.056f,.200f,.0055f,.005f,.002f); }
}
static void pallet() {          // 1.2 x .144 x 1.0
    WM wm; wm.grey = .55f; wm.crack = .9f; wm.d.ground = .7f; wm.d.groundH = .12f; Paint wp = wood(Vec3(.52f,.40f,.26f),wm); mat([=](const S& s, M& m) { wp(s,m); if (s.C() < .06f) return; for (float t : {.03f,.5f,.97f}) for (int k = -1; k <= 1; k += 2) nailAt(s.la()-t*s.L(),s.lc()-s.C()*.5f-k*.022f,m); },D_WOOD); Rnd R(5);
    for (int i = 0; i < 7; ++i) plank(0,.133f+R.r(-.001f,.001f),-.450f+i*.150f,.60f,.011f,.049f,R.i(4),"palb");
    for (int i = 0; i < 3; ++i) plank((i-1)*.55f,.111f,0,.049f,.011f,.50f,R.i(3),"pals");
    for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) { SHARED(S_("palk",(i+j)%2)); box((i-1)*.55f,.061f,(j-1)*.44f,.048f,.039f,.058f,.004f); }
    for (int j = 0; j < 3; ++j) plank(0,.011f,(j-1)*.44f,.60f,.011f,.049f,R.i(4),"palb");
}

// ================================================================ hydrant ===
static void hydrant() {         // .28 x .96, the outlets stand out of the box
    PM pm; pm.chips = .58f; pm.rust = .5f; pm.thick = 2.2f; pm.rough = .40f; pm.d.ground = .6f; Vec3 c(.535f,.150f,.115f); Paint red = painted(c,pm); mat(red,D_IRON);
    turn(0,0,0,{{0,0},{0,.152f},{.006f,.160f},{.034f,.160f},{.040f,.152f},{.040f,.118f},{.052f,.112f},{.080f,.108f},{.120f,.104f},{.560f,.100f},{.580f,.106f},{.590f,.114f},{.600f,.134f},{.604f,.142f},{.632f,.142f},{.636f,.134f},{.636f,.124f},{.650f,.122f},{.664f,.130f},{.690f,.130f},{.696f,.122f}},36);
    for (int i = 0; i < 8; ++i) { float a = (i+.5f)*kPi*.25f; { SHARED("hbolt"); hexBolt(Vec3(std::cos(a)*.138f,.040f,std::sin(a)*.138f),Vec3(0,1,0),.0135f,.008f); } { SHARED("hbolt2"); hexBolt(Vec3(std::cos(a)*.128f,.636f,std::sin(a)*.128f),Vec3(0,1,0),.0095f,.007f); } }
    // bonnet with ribs
    addGrid(64,14,2*kPi*.11f,.20f,true,cyl([](float u, float v) { float r = .122f*std::pow(std::max(0.f,1-std::pow(v,2.3f)),.5f)*.80f+.030f*(1-v)+.0f; r = lerpf(.124f,.034f,sst(0,1,v)*.35f+.65f*std::pow(v,1.7f)); float f = std::pow(.5f+.5f*std::cos(2*kPi*u*8),5.f); return r+.0075f*f*sst(0,.12f,v)*sst(1.f,.75f,v); },[](float v) { return .694f+.155f*std::sin(v*kPi*.5f); }),Disp(),-1.f);
    turn(0,0,0,{{.845f,.044f},{.850f,.052f},{.868f,.052f},{.874f,.044f},{.880f,.030f},{.882f,.0f}},24);
    { With w; mat(bareSteel(.36f,.45f,.6f),D_IRON); PUT(mv(0,.915f,0)); PUT(rx(-kPi*.5f)); addExtrude(ngon(5,.024f,.002f),.038f,.003f); }
    // outlets: two hose, one pumper, with caps and chain
    auto outlet = [&](float ang, float y, float r, const char* key) { SHARED(key); PUT(mv(0,y,0)); PUT(ry(ang)); mat(red,D_IRON); addLathe({{.06f,r*1.06f},{.098f,r*1.05f},{.104f,r*1.28f},{.116f,r*1.28f},{.120f,r*1.02f},{.130f,r*1.02f}},24);
        PM p2 = pm; p2.chips = .70f; mat(painted(Vec3(.60f,.585f,.54f),p2),D_IRON); addLathe({{.128f,r*.98f},{.130f,r*1.16f},{.150f,r*1.18f},{.160f,r*1.10f},{.166f,r*.80f},{.172f,r*.46f},{.172f,0}},24); for (int i = 0; i < 10; ++i) { float a = 2*kPi*i/10; box(std::cos(a)*r*1.14f,std::sin(a)*r*1.14f,.141f,.004f,.004f,.010f,.002f); } { PUT(mv(0,0,.184f)); addExtrude(ngon(5,r*.36f,.002f),.014f,.002f); } };
    outlet(kPi*.5f,.475f,.044f,"hout"); outlet(-kPi*.5f,.475f,.044f,"hout"); outlet(0,.425f,.062f,"houtp");
    { With w; PM pc; pc.chips = .9f; pc.rust = .8f; mat(painted(Vec3(.30f,.28f,.26f),pc),D_IRON); for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 9; ++i) { float t = i/8.f; Vec3 a(s*.150f,.44f,0), b(s*.060f,.395f,.090f); Vec3 p = lerp(a,b,t)-Vec3(0,.085f*std::sin(t*kPi),0); Vec3 q = lerp(a,b,t+.02f)-Vec3(0,.085f*std::sin((t+.02f)*kPi),0); SHARED("hlink"); PUT(zTo(p,q-p)); PUT(rz(i&1 ? kPi*.5f : 0)); std::vector<Vec3> L; for (int k = 0; k < 8; ++k) { float an = 2*kPi*k/8; L.push_back(Vec3(std::cos(an)*.006f,0,std::sin(an)*.0105f)); } addTube(L,.0022f,5,true,.006f); } }
    { With w; mat(then(red,[](const S& s, M& m) { float k = textC("VULCAN 1921",s.u*2*kPi*.1f-.16f,s.b-.02f,.026f,.14f,.001f); (void)k; }),D_IRON); }
    { With w; G.paint = then(red,[](const S& s, M& m) { float x = s.a-s.W*.5f, y = s.b-s.H*.5f; float k = std::max(textC("OLDERMAN",x,y-.014f,.018f,.13f,.001f),textC("FOUNDRY 1931",x,y+.014f,.013f,.13f,.001f)); m.h += k*.0018f; m.c = lerp(m.c,m.c*1.15f+Vec3(.05f,.04f,.04f),k*.5f); }); addGrid(14,4,.14f,.075f,false,[](float u, float v) { float a = kPi*1.5f+(.5f-u)*1.36f; return Vec3(std::cos(a)*.1035f,.28f+v*.075f,std::sin(a)*.1035f); },Disp(),1.f,.004f); }
}

// =========================================================== boxes on feet ===
static Paint newsFront(int kind) { return [=](const S& s, M& m) {           // today's paper behind glass
    float x = s.a-s.W*.5f, y = s.b-s.H*.5f; Vec3 p = Vec3(.74f,.72f,.66f)*(1+.05f*fbm(s.P*60.f,3)); float H2 = s.H*.5f, W2 = s.W*.5f;
    const char* name = kind ? "VILLAGE LEDGER" : "THE DAILY SQUARE"; const char* head = kind ? "RENT TALKS STALL" : "PIGEONS RETURN"; float ink = textC(name,x,y-H2*.80f,s.H*.095f,.12f,.0007f,true); ink = std::max(ink,cov(std::fabs(y-H2*.64f)-.0010f,.0005f)*.9f); ink = std::max(ink,textC(head,x,y-H2*.44f,s.H*.085f,.15f,.0007f));
    float img = fillBox(x+W2*.30f,y+H2*.04f,W2*.60f,H2*.30f,.0006f); float ph = .45f+.9f*fbm(Vec3(x*22.f,y*22.f,(float)kind*7.f),4)+.35f*sst(.0f,-.10f,y+H2*.10f); p = lerp(p,grey(clampf(ph,.16f,.72f)),img*.95f);
    auto colm = [&](float cx, float cw, float y0, float y1) { if (std::fabs(x-cx) > cw || y < y0 || y > y1) return 0.f; float l = fr(y/.0052f); float wd = noise(Vec3(x*420.f,std::floor(y/.0052f)*3.1f,(float)kind)); return (l < .48f && wd > -.22f) ? .8f : .0f; };
    ink = std::max(ink,colm(W2*.64f,W2*.27f,-H2*.92f,H2*.32f)); ink = std::max(ink,colm(-W2*.62f,W2*.28f,-H2*.92f,-H2*.34f)); ink = std::max(ink,colm(0,W2*.26f,-H2*.92f,-H2*.34f));
    m.c = lerp(p,Vec3(.17f,.17f,.175f),ink*.85f); m.r = .16f; float g = sst(.030f,0.f,s.border()); m.c = lerp(m.c,m.c*.55f,g); float gr = sst(.05f,.35f,runs(s.P,24.f,.1f)); m.c = lerp(m.c,kDust*.8f,gr*.22f); m.r = lerp(m.r,.5f,gr*.5f); }; }
static void newsbox() {         // .44 x 1.10 x .64
    PM pm; pm.chips = .42f; pm.rust = .45f; Vec3 c(.145f,.225f,.420f); Paint blue = painted(c,pm); Vec3 wh(.80f,.79f,.74f);
    Paint sideP = then(blue,[=](const S& s, M& m) { if (s.W < .35f || s.H < .5f || std::fabs(s.N.x) < .7f) return; float x = s.a-s.W*.5f, y = s.b; float band = fillBox(y-s.H*.46f,0,.105f,9,.001f); m.c = lerp(m.c,wh*(1+.06f*fbm(s.P*30.f,3)),band*.95f*sst(.36f,.30f,fbm(s.P*50.f,4))); float t = std::max(textC("DAILY",x,y-s.H*.46f-.045f,.085f,.13f,.0016f),textC("SQUARE",x,y-s.H*.46f+.050f,.085f,.13f,.0016f)); m.c = lerp(m.c,Vec3(.145f,.205f,.40f),t*band); stencil(s,m,"25 CENTS",s.W*.5f,s.H*.24f,.034f,wh); if (s.N.x > 0) { sticker(s,m,s.W*.28f,s.H*.80f,.075f,.048f,.2f,Vec3(.16f,.16f,.17f),Vec3(.85f,.70f,.25f),"RADIO ROOF","ALL NIGHT",.45f); tag(s,m,s.W*.66f,s.H*.15f,.26f,Vec3(.80f,.80f,.80f),41); } else { tag(s,m,s.W*.40f,s.H*.82f,.34f,Vec3(.12f,.12f,.14f),17,.008f); sticker(s,m,s.W*.74f,s.H*.70f,.045f,.045f,-.3f,Vec3(.62f,.20f,.17f),Vec3(.85f,.82f,.75f),"NO","MORE",.6f); } });
    mat(sideP,D_IRON);
    { PUT(ry(kPi*.5f)); addExtrude({{-.300f,.20f,.016f},{.300f,.20f,.016f},{.300f,.86f,.016f},{.215f,1.075f,.020f},{-.300f,1.075f,.020f}},.205f,.010f,3,4); }
    mat(blue,D_IRON);
    // door frame, the window and the paper
    box(0,.545f,.305f,.180f,.295f,.012f,.005f); { With w; mat(newsFront(0),D_FLAT); G.dens *= 1.6f; PUT(mv(0,.600f,.318f)); addPlate(.290f,.360f); }
    { With w; mat(blue,D_IRON); for (int s = -1; s <= 1; s += 2) { box(s*.156f,.600f,.321f,.012f,.195f,.005f,.002f); box(0,.600f+s*.190f,.321f,.168f,.012f,.005f,.002f); } }
    { With w; mat(bareSteel(.62f,.26f,.3f),D_IRON); box(0,.315f,.323f,.120f,.034f,.006f,.003f); addTube({Vec3(-.105f,.335f,.326f),Vec3(-.10f,.335f,.356f),Vec3(-.06f,.335f,.366f),Vec3(.06f,.335f,.366f),Vec3(.10f,.335f,.356f),Vec3(.105f,.335f,.326f)},.0085f,10,false,.02f); for (int s = -1; s <= 1; s += 2) bar(Vec3(s*.17f,.25f,.312f),Vec3(s*.17f,.31f,.312f),.009f,8); }
    // coin mechanism on the slope
    { With w; PUT(mv(.06f,.975f,.262f)); PUT(rx(-.377f)); mat(bareSteel(.55f,.30f,.4f),D_IRON); addBox(Vec3(.100f,.085f,.022f),.008f); G.paint = then(flat(Vec3(.15f,.15f,.155f),.4f),[](const S& s, M& m) { float x = s.a-s.W*.5f, y = s.b-s.H*.5f; m.c = lerp(m.c,Vec3(.82f,.80f,.72f),std::max(textC("25\'",x-.02f,y-.02f,.030f,.13f,.0008f),textC("QUARTERS ONLY",x,y+.030f,.0085f,.12f,.0006f))); float sl = fillBox(x+.045f,y-.015f,.0026f,.016f,.0006f); m.h -= sl*.004f; m.c = lerp(m.c,grey(.11f),sl); }); box(0,.01f,.0235f,.078f,.058f,.002f,.001f); mat(bareSteel(.5f,.3f),D_IRON); bolt(Vec3(-.072f,-.062f,.022f),Vec3(0,0,1),.012f,.012f,16); }
    { With w; mat(then(blue,[=](const S& s, M& m) { if (s.N.z > -.7f || s.W < .3f) return; float x = s.a-s.W*.5f; float t = std::max(textC("READ",x,s.b-s.H*.62f,.10f,.13f,.0016f),textC("ALL ABOUT IT",x,s.b-s.H*.44f,.040f,.12f,.0014f)); m.c = lerp(m.c,wh,t*.9f); sticker(s,m,s.W*.35f,s.H*.20f,.09f,.06f,.08f,Vec3(.76f,.66f,.24f),Vec3(.13f,.13f,.13f),"ROOM","TO LET - CALL MAE",.4f); }),D_IRON); box(0,.62f,-.306f,.185f,.36f,.006f,.003f); }
    mat(painted(Vec3(.14f,.145f,.15f),pm),D_IRON); turn(0,.04f,0,{{0,.075f},{.02f,.055f},{.15f,.050f},{.165f,.07f}},20); box(0,.022f,0,.150f,.020f,.190f,.010f); for (int s = -1; s <= 1; s += 2) for (int t = -1; t <= 1; t += 2) hexBolt(Vec3(s*.115f,.042f,t*.155f),Vec3(0,1,0),.012f,.007f); box(0,.195f,0,.16f,.012f,.22f,.006f);
    { With w; mat(blue,D_IRON); box(0,1.083f,-.045f,.215f,.012f,.262f,.006f); }
}
static void mailbox() {         // .50 x 1.25 x .50
    PM pm; pm.chips = .36f; pm.rust = .4f; Vec3 c(.115f,.215f,.185f); Paint green = painted(c,pm); Vec3 gold(.66f,.55f,.28f);
    mat(then(green,[=](const S& s, M& m) { if (s.H < .4f || s.W < .35f) return; float x = s.a-s.W*.5f; if (s.N.z > .7f) { float t = std::max(textC("CITY POST",x,s.b-s.H*.46f,.060f,.12f,.0015f),cov(std::fabs(sdRBox(x,s.b-s.H*.46f,.175f,.055f,.02f))-.0022f)); m.c = lerp(m.c,gold,t*.9f); } else if (std::fabs(s.N.x) > .7f) { float r = std::sqrt(sq(x)+sq(s.b-s.H*.52f)); float t = cov(std::fabs(r-.105f)-.006f); t = std::max(t,textC("CP",x,s.b-s.H*.52f,.085f,.15f,.0015f)); m.c = lerp(m.c,gold,t*.85f); if (s.N.x > 0) sticker(s,m,s.W*.3f,s.H*.2f,.06f,.04f,.3f,Vec3(.75f,.74f,.70f),Vec3(.5f,.16f,.13f),"HELLO","MY NAME IS",.5f); else tag(s,m,s.W*.5f,s.H*.22f,.30f,Vec3(.75f,.75f,.75f),77); } }),D_IRON);
    { PUT(ry(kPi*.5f)); addExtrude({{-.235f,.18f,.012f},{.235f,.18f,.012f},{.235f,.98f,.05f},{.215f,1.12f,.14f},{.0f,1.245f,.30f},{-.215f,1.12f,.14f},{-.235f,.98f,.05f}},.235f,.012f,3,5); }
    mat(green,D_IRON);
    for (int s = -1; s <= 1; s += 2) for (int t = -1; t <= 1; t += 2) { SHARED("mbleg"); PUT(mv(s*.205f,.09f,t*.205f)); addBox(Vec3(.024f,.09f,.024f),.006f); box(0,-.082f,0,.040f,.008f,.040f,.003f); }
    for (int s = -1; s <= 1; s += 2) { PUT(ry(kPi*.5f*0)); box(s*.238f,.60f,0,.005f,.40f,.215f,.003f,0x03); }
    // the drawer
    { PUT(mv(0,1.045f,.224f)); PUT(rx(-.30f)); addBox(Vec3(.180f,.075f,.014f),.007f); { With w; mat(bareSteel(.6f,.3f,.3f),D_IRON); addTube({Vec3(-.10f,.045f,.014f),Vec3(-.095f,.045f,.040f),Vec3(.095f,.045f,.040f),Vec3(.10f,.045f,.014f)},.007f,8,false,.02f); } box(0,-.085f,.004f,.185f,.010f,.02f,.004f); }
    { With w; mat(then(flat(Vec3(.80f,.79f,.75f),.5f),[](const S& s, M& m) { float x = s.a-s.W*.5f, y = s.b-s.H*.5f; float t = textC("COLLECTION",x,y-.050f,.016f,.13f,.0006f); for (int i = 0; i < 4; ++i) { const char* L[] = {"MON-FRI  9:00","MON-FRI 13:30","SAT     11:00","SUN   NEVER"}; t = std::max(t,textC(L[i],x,y-.018f+i*.022f,.0105f,.11f,.0005f)); } m.c = lerp(m.c,Vec3(.12f,.14f,.16f),t); Dirt d; dirty(s,m,d); }),D_PAPER); G.dens *= 1.5f; PUT(mv(0,.79f,.2375f)); addPlate(.17f,.14f); }
    { With w; mat(bareSteel(.5f,.35f,.4f),D_IRON); bolt(Vec3(.17f,.30f,.236f),Vec3(0,0,1),.016f,.010f,14); for (int i = 0; i < 2; ++i) bar(Vec3(-.205f,.28f+i*.36f,.238f),Vec3(-.205f,.36f+i*.36f,.238f),.010f,8); }
    box(0,.46f,.236f,.205f,.235f,.004f,.002f);
}
static void meter() {           // post .08, head .20 x .24 x .16 at 1.18
    mat(galv(.46f,.30f),D_IRON); turn(0,0,0,{{0,0},{0,.085f},{.012f,.085f},{.018f,.075f},{.022f,.036f},{.05f,.031f},{1.02f,.030f},{1.03f,.036f},{1.06f,.036f},{1.07f,.03f}},18); for (int i = 0; i < 3; ++i) { float a = i*2*kPi/3; hexBolt(Vec3(std::cos(a)*.062f,.016f,std::sin(a)*.062f),Vec3(0,1,0),.009f,.005f); }
    PM pm; pm.chips = .4f; pm.rust = .3f; Vec3 c(.235f,.245f,.255f); mat(painted(c,pm),D_IRON); G.dens *= 1.3f;
    // two-sided head: body, hood
    { PUT(mv(0,1.175f,0)); addExtrude({{-.075f,-.115f,.02f},{.075f,-.115f,.02f},{.098f,-.02f,.02f},{.098f,.04f,.05f},{.0f,.160f,.12f},{-.098f,.04f,.05f},{-.098f,-.02f,.02f}},.070f,.012f); }
    turn(0,0,0,{{1.03f,.034f},{1.045f,.055f},{1.065f,.060f}},20);
    for (int s = 0; s < 2; ++s) { PUT(ry(s*kPi)); PUT(mv(0,1.175f,.070f)); SHARED("meterface");
        { With w; mat(then(darkGlass(Vec3(.20f,.215f,.20f),.3f),[](const S& s, M& m) { float x = s.a-s.W*.5f, y = s.b-s.H*.30f; float r = std::sqrt(x*x+y*y), an = std::atan2(y,x); m.c = lerp(m.c,Vec3(.66f,.65f,.58f),cov(r-.066f)*sst(.0f,.004f,s.b)); float tick = (std::fabs(fr(an/(kPi/12)+.5f)-.5f) < .10f && r > .050f && r < .062f && y > 0) ? 1.f : 0.f; m.c = lerp(m.c,Vec3(.12f,.12f,.12f),tick); float red = (an > .2f && an < .9f && r > .040f && r < .048f) ? 1.f : 0.f; m.c = lerp(m.c,Vec3(.60f,.16f,.12f),red); float nd = std::fabs(x*std::sin(2.1f)-y*std::cos(2.1f)); if (r < .050f && (x*std::cos(2.1f)+y*std::sin(2.1f)) > 0) m.c = lerp(m.c,Vec3(.55f,.12f,.10f),cov(nd-.0018f,.0006f)); m.c = lerp(m.c,Vec3(.15f,.15f,.15f),textC("2 HOURS",x,y-.028f,.009f,.13f,.0004f)); }),D_FLAT); PUT(mv(0,.050f,.001f)); addExtrude({{-.068f,-.030f,.006f},{.068f,-.030f,.006f},{.068f,.02f,.03f},{0,.085f,.07f},{-.068f,.02f,.03f}},.003f,.001f,1); }
        { With w; mat(bareSteel(.55f,.30f,.4f),D_IRON); box(0,-.050f,.004f,.052f,.030f,.004f,.003f); G.paint = flat(grey(.11f),.5f); box(-.022f,-.050f,.008f,.0020f,.013f,.0008f,.0004f); mat(brass(.2f),D_IRON); bolt(Vec3(.022f,-.050f,.007f),Vec3(0,0,1),.013f,.010f,14); box(.022f,-.050f,.020f,.004f,.016f,.005f,.002f); }
        { With w; G.paint = then(flat(Vec3(.78f,.75f,.66f),.5f),[](const S& s, M& m) { m.c = lerp(m.c,Vec3(.13f,.13f,.14f),textC("PAY HERE",s.a-s.W*.5f,s.b-s.H*.5f,.010f,.13f,.0005f)); }); PUT(mv(0,-.094f,.0712f)); addPlate(.075f,.018f); } }
}
static void payphone() {        // .80 x 2.10 x .55
    PM pm; pm.chips = .4f; pm.rust = .35f; Paint stl = painted(Vec3(.30f,.31f,.32f),pm); mat(stl,D_IRON);
    for (int s = -1; s <= 1; s += 2) box(s*.355f,1.04f,-.02f,.026f,1.04f,.11f,.012f);
    box(0,.035f,-.02f,.39f,.035f,.16f,.012f); box(0,2.02f,0,.400f,.080f,.265f,.020f);
    for (int s = -1; s <= 1; s += 2) { PUT(mv(s*.372f,1.52f,.045f)); PUT(ry(kPi*.5f)); addExtrude({{-.19f,-.36f,.03f},{.06f,-.36f,.03f},{.16f,.20f,.06f},{.16f,.42f,.02f},{-.19f,.42f,.02f}},.010f,.004f); }
    { With w; mat(then(flat(Vec3(.14f,.22f,.40f),.35f),[](const S& s, M& m) { if (std::fabs(s.N.z) < .6f && std::fabs(s.N.x) < .6f) return; if (s.H > .2f) return; float t = textC("PUBLIC PHONE",s.a-s.W*.5f,s.b-s.H*.5f,.055f,.12f,.0015f); if (s.W < .4f) t = textC("PHONE",s.a-s.W*.5f,s.b-s.H*.5f,.055f,.12f,.0015f); m.c = lerp(m.c,Vec3(.85f,.84f,.80f),t); Dirt d; dirty(s,m,d); }),D_PLASTIC); box(0,2.02f,0,.404f,.060f,.269f,.004f,0x33); }
    // back panel with a poster on the street side
    box(0,1.20f,-.065f,.335f,.80f,.012f,.004f);
    { With w; G.dens *= 1.2f; mat([](const S& s, M& m) { float x = s.a-s.W*.5f, y = s.b-s.H*.5f; m.c = lerp(Vec3(.80f,.62f,.28f),Vec3(.62f,.26f,.18f),saturate(s.v)); float sun = std::sqrt(sq(x)+sq(y-.14f)); m.c = lerp(m.c,Vec3(.86f,.80f,.62f),cov(sun-.15f,.002f)); float hill = y+.16f-.06f*std::sin(x*9.f)-.03f*std::sin(x*23.f+1); m.c = lerp(m.c,Vec3(.16f,.20f,.26f),cov(hill,.002f)); for (int i = 0; i < 9; ++i) { float bx = -.26f+i*.065f, bh = .06f+.12f*hf(i,4,4); m.c = lerp(m.c,Vec3(.12f,.14f,.19f),fillBox(x-bx,y+.16f-bh*.5f,.026f,bh*.5f+.04f,.0015f)); } m.c = lerp(m.c,Vec3(.88f,.86f,.80f),textC("STAY OUT LATE",x,y+.33f,.052f,.12f,.0014f)); m.c = lerp(m.c,Vec3(.85f,.83f,.76f),textC("CORNELIA STREET CINEMA",x,y+.43f,.026f,.11f,.0012f)); m.r = .30f; float tr = sst(.22f,.25f,fbm(s.P*7.f,4)+sst(.06f,0.f,s.border())*.25f); m.c = lerp(m.c,Vec3(.66f,.64f,.60f),tr); m.r = lerp(m.r,.8f,tr); Dirt d; dirty(s,m,d); tag(s,m,s.W*.6f,s.H*.35f,.4f,Vec3(.1f,.1f,.12f),61,.010f); },D_PAPER); PUT(mv(0,1.20f,-.079f)); PUT(ry(kPi)); addPlate(.60f,1.10f); }
    // the telephone
    { PUT(mv(0,1.42f,0)); mat(bareSteel(.46f,.38f,.4f),D_IRON); addBox(Vec3(.165f,.270f,.055f),.012f); G.paint = flat(Vec3(.14f,.14f,.15f),.45f); box(.04f,.02f,.056f,.105f,.225f,.006f,.004f);
      for (int r = 0; r < 4; ++r) for (int q = 0; q < 3; ++q) { With w; const char* K[] = {"1","2","3","4","5","6","7","8","9","*","0","+"}; const char* k = K[r*3+q]; G.paint = then(bareSteel(.64f,.3f,.2f),[=](const S& s, M& m) { if (s.N.z > .7f) m.c = lerp(m.c,Vec3(.12f,.12f,.13f),textC(k,s.a-s.W*.5f,s.b-s.H*.5f,.011f,.13f,.0004f)); }); G.dens *= 1.6f; box(.040f+(q-1)*.034f,.070f-r*.030f,.064f,.0125f,.0110f,.004f,.002f); }
      { With w; mat(then(flat(Vec3(.78f,.77f,.72f),.4f),[](const S& s, M& m) { float x = s.a-s.W*.5f, y = s.b-s.H*.5f; m.c = lerp(m.c,Vec3(.15f,.2f,.35f),std::max(textC("LOCAL 25\'",x,y-.012f,.014f,.12f,.0005f),textC("DIAL 0 FOR HELP",x,y+.014f,.0075f,.12f,.0004f))); }),D_PAPER); G.dens *= 1.6f; PUT(mv(.04f,.19f,.0625f)); addPlate(.17f,.07f); }
      mat(bareSteel(.52f,.3f),D_IRON); box(.11f,.135f,.064f,.020f,.026f,.004f,.002f); box(.04f,-.135f,.066f,.050f,.032f,.008f,.006f); G.paint = flat(grey(.11f),.6f); box(.04f,-.140f,.0745f,.036f,.020f,.001f,.0005f);
      // handset on the hook
      { With w; mat(plastic(Vec3(.135f,.135f,.14f),.30f,.6f),D_PLASTIC); addTube({Vec3(-.115f,.215f,.085f),Vec3(-.122f,.16f,.100f),Vec3(-.122f,.02f,.104f),Vec3(-.122f,-.05f,.100f),Vec3(-.115f,-.10f,.085f)},.017f,12,false,.02f); for (int s = -1; s <= 1; s += 2) { PUT(mv(-.115f,s < 0 ? -.10f : .215f,.076f)); addLathe({{-.018f,0},{-.018f,.026f},{-.008f,.032f},{.006f,.030f},{.014f,.018f},{.014f,0}},16); } box(-.122f,.08f,.062f,.022f,.05f,.010f,.006f); }
      { With w; mat(bareSteel(.50f,.42f,.3f),D_IRON); std::vector<Vec3> p; for (int i = 0; i <= 16; ++i) { float t = i/16.f; p.push_back(Vec3(-.115f+.10f*t,-.125f-.30f*std::sin(t*kPi)-.14f*t,.085f-.02f*t)); } addTube(p,.0075f,8,false,.02f); } }
    box(0,1.10f,.03f,.335f,.014f,.10f,.006f); box(0,.95f,-.05f,.32f,.10f,.006f,.003f);
    { With w; mat(flat(Vec3(.42f,.38f,.20f),.8f),D_PAPER); box(.10f,1.145f,.05f,.10f,.030f,.07f,.006f); }
}
static void poleSign(const std::vector<std::function<void()>>& faces, float h) {
    mat(galv(.48f,.25f),D_IRON); std::vector<P2> u = {{-.030f,-.016f,.004f},{.030f,-.016f,.004f},{.030f,-.010f,.002f},{.018f,-.010f,.002f},{.018f,.016f,.004f},{-.018f,.016f,.004f},{-.018f,-.010f,.002f},{-.030f,-.010f,.002f}};
    { PUT(mv(0,h*.5f,0)); PUT(rx(-kPi*.5f)); addExtrude(u,h*.5f,.002f,3,4); }
    for (int i = 0; i < 22; ++i) { With w; G.maxLod = 0; mat(flat(grey(.12f),.8f),D_FLAT); SHARED("phole"); PUT(mv(0,.25f+i*(h-.4f)/21,.0165f)); addLathe({{0,.0045f},{.0004f,0}},8); }
    for (auto& f : faces) f();
}
static void parkingSign() {     // .30 x 2.30 x .10
    poleSign({[] { With w; G.dens *= 1.2f; mat([](const S& s, M& m) { float x = s.a-s.W*.5f, y = s.b-s.H*.5f; m.c = Vec3(.82f,.82f,.79f); Vec3 red(.56f,.14f,.11f); float sd = sdRBox(x,y,s.W*.5f,s.H*.5f,.03f); m.c = lerp(m.c,red,cov(std::fabs(sd+.012f)-.0035f)); if (std::fabs(s.N.z) > .7f) { float r = std::sqrt(sq(x)+sq(y-.105f)); m.c = lerp(m.c,red,cov(std::fabs(r-.066f)-.0085f)); m.c = lerp(m.c,grey(.13f),textC("P",x,y-.105f,.085f,.14f)); float sl = std::fabs((x)*.7071f+(y-.105f)*.7071f); if (r < .066f) m.c = lerp(m.c,red,cov(sl-.0065f)); float t = textC("NO STANDING",x,y+.005f,.026f,.12f); t = std::max(t,textC("8AM TO 6PM",x,y+.050f,.024f,.12f)); t = std::max(t,textC("EXCEPT SUNDAY",x,y+.090f,.018f,.12f)); m.c = lerp(m.c,red,t); float ar = cov(std::fabs(y+.145f)-.005f)*(std::fabs(x) < .10f ? 1.f : 0.f); float hd = cov(std::fabs(y+.145f)-(.118f-std::fabs(x))*.7f)*(std::fabs(x) > .085f && std::fabs(x) < .118f ? 1.f : 0.f); m.c = lerp(m.c,red,std::max(ar,hd)); }
          m.r = .42f; m.c = m.c*(1+.05f*fbm(s.P*12.f,3)); if (s.N.z < 0) { m.c = grey(.50f)*(1+.08f*fbm(s.P*14.f,4)); m.m = .75f; m.r = .5f; } else { float bx = std::fabs(x), by = std::fabs(std::fabs(y)-.19f); nailAt(bx,by,m,.006f); sticker(s,m,s.W*.70f,s.H*.12f,.045f,.030f,.2f,Vec3(.15f,.15f,.16f),Vec3(.8f,.8f,.8f),"KOI","",.5f); }
          Dirt d; d.ground = 0; d.dust = .2f; dirty(s,m,d); float e = saturate(s.edge+(1-sst(0,.006f,s.border()))); float ch = sst(.30f,.36f,fbm(s.P*40.f,4)+e*.2f); m.c = lerp(m.c,kRustL,ch*.8f); m.m = lerp(m.m,.1f,ch); m.r = lerp(m.r,.85f,ch); },D_FLAT); PUT(mv(0,2.02f,.0205f)); addExtrude(rrect(.150f,.225f,.03f),.0025f,.001f); }},2.30f);
}
static void streetSign() {      // two blades on a pole, 2.9 high
    mat(painted(Vec3(.17f,.19f,.185f)),D_IRON); turn(0,0,0,{{0,0},{0,.085f},{.02f,.085f},{.04f,.06f},{.06f,.042f},{.9f,.040f},{.92f,.046f},{.94f,.038f},{2.70f,.034f},{2.72f,.044f},{2.75f,.044f},{2.76f,.03f},{2.79f,.034f},{2.83f,.030f},{2.86f,.012f},{2.88f,0}},20);
    auto blade = [](float y, float yaw, const char* t, const char* sub, const char* key) { With w; G.dens *= 1.1f; mat([=](const S& s, M& m) { float x = s.a-s.W*.5f, y2 = s.b-s.H*.5f; Vec3 g(.115f,.260f,.180f); m.c = g*(1+.08f*fbm(s.P*9.f,3)); m.r = .40f; if (std::fabs(s.N.x)+std::fabs(s.N.z) > .6f && s.W > .3f) { float sd = sdRBox(x,y2,s.W*.5f-.008f,s.H*.5f-.008f,.016f); m.c = lerp(m.c,Vec3(.82f,.83f,.80f),cov(std::fabs(sd)-.0020f)); m.c = lerp(m.c,Vec3(.84f,.85f,.82f),std::max(textC(t,x-.03f,y2,.082f,.115f,.0014f),textC(sub,x+s.W*.42f,y2+.028f,.030f,.12f,.0012f))); } Dirt d; d.ground = 0; d.dust = .3f; dirty(s,m,d); float e = saturate(s.edge+(1-sst(0,.006f,s.border()))); float ch = sst(.32f,.37f,fbm(s.P*40.f,4)+e*.2f); m.c = lerp(m.c,Vec3(.55f,.55f,.54f),ch*.8f); m.m = lerp(m.m,.7f,ch); },D_FLAT); (void)key; PUT(mv(0,y,0)); PUT(ry(yaw)); PUT(mv(.40f,0,0)); addBox(Vec3(.36f,.085f,.006f),.004f); mat(galv(),D_IRON); box(-.375f,0,0,.030f,.060f,.016f,.004f); };
    blade(2.56f,0,"WAVERLY PL","100",""); blade(2.40f,kPi*.5f,"UNIVERSITY PL","12","");
}

// ============================================================ bikes, racks ===
static void bikeRack() {        // a hoop with a bicycle chained to it: 1.80 x 1.05 x .60
    mat(galv(.46f,.35f),D_IRON);
    addTube({Vec3(-.36f,0,0),Vec3(-.36f,.45f,0),Vec3(-.36f,.66f,0),Vec3(-.31f,.79f,0),Vec3(-.18f,.85f,0),Vec3(.18f,.85f,0),Vec3(.31f,.79f,0),Vec3(.36f,.66f,0),Vec3(.36f,.45f,0),Vec3(.36f,0,0)},.024f,14,false,.05f); for (int s = -1; s <= 1; s += 2) { turn(s*.36f,0,0,{{0,.0f},{0,.070f},{.008f,.070f},{.012f,.03f}},18); for (int i = 0; i < 3; ++i) { float a = i*2*kPi/3+.5f; hexBolt(Vec3(s*.36f+std::cos(a)*.052f,.010f,std::sin(a)*.052f),Vec3(0,1,0),.008f,.004f); } }
    PUT(mv(0,0,.115f)); PUT(rx(-.085f)); G.dens *= 1.2f;
    const float R = .335f, ax = .51f; Vec3 rear(-ax,R,0), front(ax+.03f,R,0), bb(-.06f,.285f,0), seat(-.21f,.80f,0), headT(.335f,.80f,0), headB(.365f,.69f,0);
    PM pm; pm.chips = .45f; pm.rust = .5f; pm.rough = .30f; pm.d.ground = .2f; Vec3 teal(.16f,.33f,.35f); mat(painted(teal,pm),D_IRON);
    bar(bb,lerp(bb,seat,.95f),.0145f,12); bar(lerp(bb,seat,.90f),headT+Vec3(-.008f,-.02f,0),.0150f,12); bar(bb,headB,.0165f,12); bar(headT+Vec3(-.008f,.03f,0),headB+Vec3(.004f,-.02f,0),.0180f,12); { PUT(zTo(bb-Vec3(0,0,.036f),Vec3(0,0,1))); addLathe({{0,0},{0,.021f},{.072f,.021f},{.072f,0}},14); }
    for (int s = -1; s <= 1; s += 2) { addTube({bb+Vec3(-.02f,0,s*.022f),lerp(bb,rear,.35f)+Vec3(0,.008f,s*.040f),rear+Vec3(0,0,s*.056f)},.0088f,8,false,.06f); addTube({lerp(bb,seat,.90f)+Vec3(0,0,s*.014f),lerp(seat,rear,.4f)+Vec3(0,0,s*.044f),rear+Vec3(0,0,s*.056f)},.0072f,8,false,.06f); addTube({headB+Vec3(.004f,-.015f,s*.030f),headB+Vec3(.03f,-.12f,s*.048f),front+Vec3(-.02f,.10f,s*.050f),front+Vec3(0,0,s*.050f)},.0105f,8,false,.05f); box(rear.x,rear.y,s*.056f,.014f,.014f,.0035f,.002f); box(front.x,front.y,s*.050f,.012f,.012f,.0035f,.002f); }
    box(headB.x+.004f,headB.y-.018f,0,.016f,.012f,.040f,.006f);
    auto wheel = [&](const Vec3& c) { PUT(mv(c)); std::vector<Vec3> p; for (int i = 0; i < 36; ++i) { float a = 2*kPi*i/36; p.push_back(Vec3(std::cos(a)*(R-.020f),std::sin(a)*(R-.020f),0)); } { With w; SHARED("btyre"); mat(rubber(.135f,.35f),D_PLASTIC); addTube(p,.0185f,9,true,.05f); } std::vector<Vec3> q, o; for (int i = 0; i < 36; ++i) { float a = 2*kPi*i/36; q.push_back(Vec3(std::cos(a)*(R-.044f),std::sin(a)*(R-.044f),0)); o.push_back(Vec3(std::cos(a),std::sin(a),0)); } { With w; SHARED("brim"); mat(bareSteel(.60f,.28f,.3f),D_IRON); addSweep(q,o,.0115f,.0085f,true,.05f,.003f); }
        { With w; SHARED("bhub"); mat(bareSteel(.55f,.3f,.3f),D_IRON); PUT(mv(0,0,-.045f)); addLathe({{0,0},{0,.010f},{.015f,.010f},{.017f,.022f},{.022f,.022f},{.024f,.012f},{.066f,.012f},{.068f,.022f},{.073f,.022f},{.075f,.010f},{.09f,.010f},{.09f,0}},12); }
        for (int i = 0; i < 28; ++i) { With w; G.maxLod = 1; SHARED("bspoke"); mat(bareSteel(.60f,.3f,.2f),D_IRON); float a = 2*kPi*i/28, b = a+(i&2 ? .55f : -.55f); bar(Vec3(std::cos(b)*.020f,std::sin(b)*.020f,(i&1) ? .024f : -.024f),Vec3(std::cos(a)*(R-.048f),std::sin(a)*(R-.048f),0),.0012f,4); } };
    wheel(rear); wheel(front);
    // cranks, chain, pedals
    { With w; mat(bareSteel(.50f,.34f,.4f),D_IRON); { PUT(mv(bb.x,bb.y,.046f)); addLathe({{-.002f,0},{-.002f,.088f},{.002f,.092f},{.004f,.088f},{.004f,.060f},{.001f,.058f},{.001f,.030f},{.008f,.026f},{.008f,0}},28); } flat4(bb+Vec3(0,0,.055f),bb+Vec3(.13f,-.11f,.055f),Vec3(.65f,.76f,0),.005f,.010f); flat4(bb+Vec3(0,0,-.055f),bb+Vec3(-.13f,.11f,-.055f),Vec3(.65f,.76f,0),.005f,.010f); mat(rubber(.15f),D_PLASTIC); for (int s = -1; s <= 1; s += 2) { Vec3 p = bb+Vec3(.13f*s,-.11f*s,s*.105f); box(p.x,p.y,p.z,.045f,.011f,.042f,.005f); }
      mat(rusty(.2f),D_IRON); for (int s = -1; s <= 1; s += 2) flat4(bb+Vec3(0,s*.086f,.047f),rear+Vec3(0,s*.034f,.047f),Vec3(0,1,0),.0030f,.0040f,.001f); { PUT(mv(rear.x,rear.y,.047f)); addLathe({{-.004f,0},{-.004f,.034f},{.004f,.034f},{.004f,0}},18); } }
    // saddle, bars, grips
    { With w; mat(bareSteel(.62f,.25f,.3f),D_IRON); bar(lerp(bb,seat,.92f),seat+Vec3(-.025f,.09f,0),.0125f,10); bar(headT+Vec3(-.008f,.02f,0),headT+Vec3(-.022f,.10f,0),.0125f,10); bar(headT+Vec3(-.022f,.095f,0),headT+Vec3(.06f,.105f,0),.011f,10); addTube({headT+Vec3(-.10f,.175f,-.29f),headT+Vec3(-.02f,.170f,-.25f),headT+Vec3(.055f,.125f,-.12f),headT+Vec3(.062f,.105f,0),headT+Vec3(.055f,.125f,.12f),headT+Vec3(-.02f,.170f,.25f),headT+Vec3(-.10f,.175f,.29f)},.011f,10,false,.03f); mat(rubber(.14f,.2f),D_PLASTIC); for (int s = -1; s <= 1; s += 2) bar(headT+Vec3(-.14f,.177f,s*.305f),headT+Vec3(-.045f,.174f,s*.265f),.0155f,10); }
    { With w; mat([](const S& s, M& m) { m.c = Vec3(.25f,.145f,.085f)*(1+.2f*fbm(s.P*30.f,4)); m.r = .52f; m.h = .0003f*fbm(s.P*160.f,3); float e = saturate(s.edge); m.c = lerp(m.c,Vec3(.40f,.27f,.18f),e*.4f); },D_PLASTIC); Loft L({{Vec3(0,-.125f,0),.075f,.018f,1,0},{Vec3(0,-.09f,.012f),.072f,.030f,.9f,0},{Vec3(0,-.02f,.012f),.052f,.028f,.9f,0},{Vec3(0,.06f,.004f),.026f,.022f,.9f,0},{Vec3(0,.145f,-.004f),.016f,.014f,1,0}}); PUT(mv(seat+Vec3(-.025f,.115f,0))); PUT(ry(kPi*.5f)); PUT(rx(kPi*.5f)); addLoft(L,0,1,.016f); }
    { With w; mat(painted(Vec3(.24f,.25f,.26f),pm),D_IRON); std::vector<Vec3> p; for (int i = 0; i < 12; ++i) { float a = 2*kPi*i/12; p.push_back(Vec3(-.36f+std::cos(a)*.045f,.52f+std::sin(a)*.12f,-.055f+.070f*std::cos(a+1.2f))); } addTube(p,.0085f,8,true,.03f); box(-.36f,.40f,-.04f,.028f,.036f,.016f,.008f); }
}

// ================================================================= fences ===
static Paint ironFence() { PM pm; pm.chips = .40f; pm.rust = .42f; pm.thick = 1.2f; pm.d.drops = .3f; return painted(Vec3(.120f,.135f,.128f),pm); }
static void finial(float x, float y, float z, const char* key) { SHARED(key); turn(x,y,z,{{0,.008f},{.004f,.015f},{.012f,.017f},{.020f,.012f},{.026f,.008f},{.034f,.014f},{.055f,.0235f},{.075f,.021f},{.11f,.0105f},{.15f,0}},10); }
static void fencePanel() {      // between two posts, 3.4 long, on a granite kerb .36 x .32
    { With w; SM sm; sm.stain = .7f; sm.d.ground = .8f; sm.d.drops = .5f; mat(granite(Vec3(.46f,.445f,.42f),0,sm),D_GRANITE); G.gstep = .14f; for (int i = 0; i < 3; ++i) { SHARED(S_("kerb",i)); PUT(mv(-1.1333f+i*1.1333f,.16f,0)); PUT(ry(kPi*.5f)); addExtrude({{-.18f,-.16f,.01f},{.18f,-.16f,.01f},{.18f,.10f,.02f},{.145f,.160f,.02f},{-.145f,.160f,.02f},{-.18f,.10f,.02f}},.5640f,.008f,3,5); } }
    mat(ironFence(),D_IRON); const int N = 26; const float L = 3.4f;
    for (float y : {.46f,1.30f,1.44f}) { SHARED("frail"); flat4(Vec3(-L*.5f,y,0),Vec3(L*.5f,y,0),Vec3(0,1,0),.020f,.0065f,.003f); }
    for (int i = 0; i < N; ++i) { float x = -L*.5f+L*(i+.5f)/N; { SHARED(S_("picket",i%3)); flat4(Vec3(x,.36f,0),Vec3(x,1.53f,0),Vec3(0,0,1),.0085f,.0085f,.002f); } finial(x,1.53f,0,"fspear"); if (i+1 < N) { With w2; G.maxLod = 1; float xm = x+L*.5f/N; SHARED("fring"); std::vector<Vec3> p, o; for (int k = 0; k < 12; ++k) { float a = 2*kPi*k/12; p.push_back(Vec3(xm+std::cos(a)*.054f,1.37f+std::sin(a)*.054f,0)); o.push_back(Vec3(std::cos(a),std::sin(a),0)); } addSweep(p,o,.0085f,.004f,true,.04f,.002f); } { With w2; G.maxLod = 1; SHARED("fcollar"); box(x,.66f,0,.013f,.011f,.013f,.004f); } }
    for (int s = -1; s <= 1; s += 2) { turn(s*.8f,.30f,0,{{0,.026f},{.03f,.026f},{.045f,.018f}},10); bar(Vec3(s*.8f,.30f,0),Vec3(s*.8f,.46f,0),.014f,8); }
}
static void fencePost() {       // .12 x 1.90
    mat(ironFence(),D_IRON); box(0,.80f,0,.045f,.80f,.045f,.006f); box(0,.36f,0,.060f,.035f,.060f,.010f); box(0,.34f,0,.052f,.02f,.052f,.004f); for (float y : {.46f,1.30f,1.44f}) box(0,y,0,.052f,.016f,.052f,.006f); box(0,1.60f,0,.058f,.018f,.058f,.008f);
    turn(0,1.615f,0,{{0,.050f},{.012f,.040f},{.030f,.026f},{.045f,.030f},{.055f,.042f},{.085f,.060f},{.115f,.062f},{.150f,.048f},{.175f,.026f},{.185f,.020f},{.195f,.026f},{.21f,.024f},{.235f,.014f},{.29f,0}},18);
    for (int k = 0; k < 4; ++k) { PUT(ry(k*kPi*.5f)); SHARED("fpp"); PUT(mv(0,.98f,.0455f)); addExtrude(rrect(.026f,.24f,.012f),.004f,.003f,1); }
}
static void gateLeaf() {        // hinged at x = 0, 2.9 wide, 2.2 high, folded open along the fence
    mat(ironFence(),D_IRON); const float W = 2.9f; for (float x : {.03f,W-.03f}) { SHARED("gstile"); flat4(Vec3(x,.10f,0),Vec3(x,x < 1 ? 1.95f : 1.60f,0),Vec3(0,0,1),.022f,.022f,.004f); }
    for (float y : {.13f,.55f,1.30f,1.44f}) { SHARED("grail"); flat4(Vec3(.03f,y,0),Vec3(W-.03f,y,0),Vec3(0,1,0),.020f,.010f,.003f); }
    { std::vector<Vec3> p, o; for (int i = 0; i <= 12; ++i) { float t = i/12.f; p.push_back(Vec3(.03f+t*(W-.06f),1.95f-.37f*std::sin(t*kPi*.5f),0)); o.push_back(Vec3(0,1,0)); } addSweep(p,o,.020f,.008f,false,.1f,.003f); }
    const int N = 22; for (int i = 0; i < N; ++i) { float t = (i+.5f)/N, x = .03f+t*(W-.06f), y = 1.95f-.37f*std::sin(t*kPi*.5f); { SHARED(S_("picket",i%3)); flat4(Vec3(x,.13f,0),Vec3(x,y+.04f,0),Vec3(0,0,1),.0085f,.0085f,.002f); } finial(x,y+.04f,0,"fspear"); if (i+1 < N) { With w2; G.maxLod = 1; SHARED("fring"); float xm = x+.5f*(W-.06f)/N; std::vector<Vec3> p, o; for (int k = 0; k < 12; ++k) { float a = 2*kPi*k/12; p.push_back(Vec3(xm+std::cos(a)*.054f,1.37f+std::sin(a)*.054f,0)); o.push_back(Vec3(std::cos(a),std::sin(a),0)); } addSweep(p,o,.0085f,.004f,true,.04f,.002f); } }
    // scrolls between the low rails
    for (int i = 0; i < 6; ++i) for (int s = -1; s <= 1; s += 2) { float cx = .27f+i*.472f; SHARED("gscroll"); std::vector<Vec3> p, o; for (int k = 0; k <= 22; ++k) { float t = k/22.f, a = t*kPi*3.1f, r = .150f*(1-t*.80f); p.push_back(Vec3(cx+s*(.02f+.16f-r*std::cos(a)*.95f-.16f*t*.1f)*.62f,.34f+r*std::sin(a),0)); } for (int k = 0; k <= 22; ++k) { Vec3 t = p[std::min(22,k+1)]-p[std::max(0,k-1)]; o.push_back(normalizeSafe(Vec3(-t.y,t.x,0),Vec3(0,1,0))); } addSweep(p,o,.0085f,.0045f,false,.03f,.002f); }
    for (float y : {.30f,1.62f}) { turn(-.005f,y,0,{{-.05f,0},{-.05f,.026f},{.05f,.026f},{.05f,0}},12); } { With w; mat(bareSteel(.4f,.45f,.6f),D_IRON); box(W-.06f,.95f,0,.050f,.080f,.026f,.006f); }
}
static void plankFence() {      // 2.0 x 1.24 x .12
    WM wm; wm.grey = .62f; wm.crack = .9f; wm.knots = 1; wm.paint = .30f; wm.paintCol = Vec3(.44f,.47f,.45f); wm.d.ground = .8f; wm.d.groundH = .35f; Paint wp = wood(Vec3(.43f,.31f,.20f),wm); mat([=](const S& s, M& m) { wp(s,m); if (s.C() < .08f) return; for (float y : {.22f,.98f}) for (int k = -1; k <= 1; k += 2) nailAt(s.la()-y,s.lc()-s.C()*.5f-k*.040f,m,.0045f); },D_WOOD); Rnd R(9); G.gstep = .2f;
    const int N = 13; float w = 2.0f/N; for (int i = 0; i < N; ++i) { float x = -1+w*(i+.5f), h = .60f+R.r(-.020f,.015f), t = R.r(-.006f,.006f); int v = R.i(5); SHARED(S_("fplank",v)); PUT(mv(x,h+.010f,.030f+R.r(-.003f,.003f))); PUT(rz(t)); PUT(rz(kPi*.5f)); addExtrude({{-h,-w*.5f+.003f,.003f},{h-.030f,-w*.5f+.003f,.003f},{h,-w*.5f+.033f,.003f},{h,w*.5f-.033f,.003f},{h-.030f,w*.5f-.003f,.003f},{-h,w*.5f-.003f,.003f}},.0115f,.003f); }
    WM w2 = wm; w2.paint = 0; mat(wood(Vec3(.43f,.31f,.20f),w2),D_WOOD); for (float y : {.22f,.98f}) { SHARED("frailw"); box(0,y,-.012f,1.0f,.045f,.030f,.005f); }
}
static void timberPost() {      // .14 x 1.60
    WM wm; wm.grey = .6f; wm.crack = 1; wm.knots = 1; wm.d.ground = .8f; wm.d.groundH = .4f; mat(wood(Vec3(.40f,.29f,.19f),wm),D_WOOD); G.gstep = .2f; PUT(mv(0,.80f,0)); PUT(rx(-kPi*.5f)); addExtrude(rrect(.066f,.066f,.010f),.80f,.018f,3,6);
}
static void guardrail() {       // 3.1 x .44 x .14, centre at .55
    G.gstep = .25f; Paint g = galv(.50f,.55f); mat(then(g,[](const S& s, M& m) { float sc = noise(Vec3(s.P.x*3.f,s.P.y*160.f,2))+.3f*noise(Vec3(s.P.x*9.f,s.P.y*420.f,4)); float k = sst(.34f,.50f,sc)*sst(-.05f,.20f,fbm(Vec3(s.P.x*1.2f,s.P.y*3.f,0),3)); m.c = lerp(m.c,Vec3(.30f,.29f,.28f),k*.6f); m.c = lerp(m.c,Vec3(.48f,.15f,.12f),k*sst(.1f,.3f,fbm(s.P*2.f+Vec3(4,4,4),3))*.6f); }),D_IRON);
    auto prof = [](float v) { float t = v*2-1; float z = .034f*std::cos(t*2*kPi*1.0f)+.0f; z = .036f*(std::cos(t*kPi*2)); float y = t*.205f; if (std::fabs(t) > .93f) z = lerpf(z,-.028f,(std::fabs(t)-.93f)/.07f); return Vec3(0,y,z); };
    for (int s = 0; s < 2; ++s) { SHARED("wbeam"); addGrid(14,40,3.10f,.60f,false,[=](float u, float v) { Vec3 p = prof(v); return Vec3((.5f-u)*3.10f*(s ? -1 : 1),.55f+p.y,p.z+.024f+(s ? -.003f : .0f)); },Disp(),s ? 1.f : -1.f,.01f); }
    for (int i = 0; i < 2; ++i) { float x = (i ? 1 : -1)*1.02f; SHARED("gpost"); PUT(mv(x,.36f,-.065f)); box(0,0,-.036f,.050f,.40f,.004f,.002f); box(0,0,.036f,.050f,.40f,.004f,.002f); box(0,0,0,.004f,.40f,.036f,.001f); }
    for (int i = 0; i < 2; ++i) { With w; float x = (i ? 1 : -1)*1.02f; WM wm; wm.grey = .5f; mat(wood(Vec3(.36f,.27f,.18f),wm),D_WOOD); SHARED("gblock"); box(x,.55f,-.018f,.060f,.14f,.016f,.004f); }
    for (float x : {-1.42f,-1.02f,1.02f,1.42f}) for (int s = -1; s <= 1; s += (std::fabs(x) > 1.2f ? 2 : 3)) { With w; mat(galv(.42f,.5f),D_IRON); SHARED("gbolt"); bolt(Vec3(x,.55f+(std::fabs(x) > 1.2f ? s*.075f : 0.f),-.008f+(std::fabs(x) > 1.2f ? .034f : 0.f)),Vec3(0,0,1),.017f,.008f,10); }
    for (float x : {-.45f,.45f}) { With w; mat(then(plastic(Vec3(.80f,.46f,.12f),.25f,.4f),[](const S& s, M& m) { m.c = m.c*(.9f+.2f*sst(0,.2f,worley(s.P*160.f))); }),D_FLAT); PUT(mv(x,.55f,-.004f)); addBox(Vec3(.040f,.026f,.010f),.005f); }
}
static void chainLink() {       // 2.40 x 1.80, posts and mesh
    mat(galv(.47f,.35f),D_IRON); for (int s = -1; s <= 1; s += 2) { SHARED("clpost"); bar(Vec3(s*1.17f,0,0),Vec3(s*1.17f,1.80f,0),.030f,14); turn(s*1.17f,1.80f,0,{{0,.034f},{.01f,.034f},{.03f,.022f},{.04f,0}},14); } bar(Vec3(-1.17f,1.76f,0),Vec3(1.17f,1.76f,0),.020f,12); bar(Vec3(-1.17f,.10f,0),Vec3(1.17f,.10f,0),.007f,8);
    for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 5; ++i) { With w; mat(galv(.44f,.5f),D_IRON); SHARED("clband"); turn(s*1.17f,.22f+i*.35f,0,{{-.012f,.032f},{-.010f,.036f},{.010f,.036f},{.012f,.032f}},14); }
    { With w; G.cut = true; G.dens *= 1.6f; mat([](const S& s, M& m) { const float p = .057f; float u = (s.a+s.b)/p, v = (s.a-s.b)/p; float du = std::fabs(fr(u)-.5f)*p*.7071f, dv = std::fabs(fr(v)-.5f)*p*.7071f; float kink = .0f; float d = std::min(du,dv)-kink; m.alpha = 1-sst(.0026f,.0040f,d); m.c = grey(.46f)*(1+.2f*fbm(s.P*20.f,3)); m.m = .8f; m.r = .46f; m.h = (du < dv ? .0016f : .0008f)*(1-sst(0,.003f,d)); float r = sst(.10f,.30f,fbm(s.P*4.f,4)); m.c = lerp(m.c,kRustL*.9f,r*.8f); m.m *= 1-r; m.r = lerp(m.r,.85f,r); },D_FLAT); for (int i = 0; i < 4; ++i) for (int j = 0; j < 3; ++j) { SHARED("clmesh"); PUT(mv(-.855f+i*.57f,.365f+j*.57f,0)); addCard(.57f,.57f,true); } }
}

// ============================================================== hard stuff ===
static void brickPier() {       // .44 x 1.90
    G.gstep = .12f; mat(brickwork(.0715f,.22f,Vec3(.42f,.235f,.175f),1.6f),D_STONE); PUT(mv(0,0,0)); { Put p(mv(0,.895f,0)); addBox(Vec3(.205f,.795f,.205f),.008f,0x33); } SM sm; sm.stain = .8f; sm.d.drops = .8f; mat(marble(Vec3(.56f,.53f,.47f),sm),D_STONE); box(0,.05f,0,.220f,.05f,.220f,.012f); box(0,1.715f,0,.222f,.028f,.222f,.010f); { PUT(mv(0,1.743f,0)); PUT(rx(-kPi*.5f)); addLathe({{0,.31f},{.03f,.31f},{.10f,.155f},{.157f,.0f}},4); } box(0,1.755f,0,.220f,.014f,.220f,.006f);
}
static void concBlock() {       // 1.10 cube
    Dirt d; d.ground = .8f; d.groundH = .35f; d.drops = .4f; Paint cp = concrete(Vec3(.52f,.505f,.48f),.8f,.8f,d,.65f); G.gstep = .18f;
    Paint face = then(cp,[](const S& s, M& m) { if (std::fabs(s.N.y) > .6f) return; float y = s.b-s.H*.5f, x = s.a-s.W*.5f; float wear = sst(.26f,.12f,fbm(s.P*9.f,4)+.15f*fbm(s.P*60.f,2)); float band = fillBox(y-.0f,0,.11f,9,.002f); float st = fr((x+y)/.22f) < .5f ? 1.f : 0.f; m.c = lerp(m.c,lerp(Vec3(.17f,.165f,.16f),Vec3(.70f,.54f,.14f),st),band*wear*.85f); m.r = lerp(m.r,.6f,band*wear); if (s.N.z > 0) stencil(s,m,"1400 KG",s.W*.5f,s.H*.20f,.060f,Vec3(.16f,.16f,.16f),0,.7f); if (s.N.x > .5f) tag(s,m,s.W*.5f,s.H*.76f,.55f,Vec3(.20f,.16f,.30f),29,.016f); });
    mat(face,D_CONCRETE); box(0,.50f,0,.55f,.50f,.55f,.035f,0x3F);
    mat(cp,D_CONCRETE); for (int s = -1; s <= 1; s += 2) for (int t = -1; t <= 1; t += 2) { SHARED("cstud"); PUT(mv(s*.26f,1.0f,t*.26f)); PUT(zUp()); addLathe({{-.01f,.150f},{.0f,.145f},{.080f,.118f},{.095f,.100f},{.10f,.08f},{.10f,0}},20); }
    { With w; mat(rusty(.2f),D_IRON); addTube({Vec3(-.075f,.97f,0),Vec3(-.075f,1.03f,0),Vec3(-.05f,1.085f,0),Vec3(0,1.10f,0),Vec3(.05f,1.085f,0),Vec3(.075f,1.03f,0),Vec3(.075f,.97f,0)},.014f,8,false,.03f); }
}
static void jersey() {          // 2.0 x .80 x .60
    Dirt d; d.ground = .8f; d.groundH = .35f; Paint cp = concrete(Vec3(.53f,.52f,.495f),.7f,.8f,d,.6f); G.gstep = .16f; mat(then(cp,[](const S& s, M& m) { float ty = sst(.18f,.36f,noise(Vec3(s.P.x*1.3f,s.P.y*30.f,s.P.z > 0 ? 3.f : 8.f)))*sst(.55f,.25f,s.P.y)*sst(.05f,.15f,s.P.y); m.c = lerp(m.c,grey(.19f),ty*.6f); if (s.H > 1.5f) { } }),D_CONCRETE);
    { PUT(ry(kPi*.5f)); addExtrude({{-.30f,0,.01f},{.30f,0,.01f},{.30f,.075f,.02f},{.155f,.255f,.05f},{.085f,.80f,.02f},{-.085f,.80f,.02f},{-.155f,.255f,.05f},{-.30f,.075f,.02f}},.985f,.012f,3,10); }
    for (int s = -1; s <= 1; s += 2) { With w; mat(rusty(.2f),D_IRON); for (float y : {.22f,.62f}) { SHARED("jloop"); addTube({Vec3(s*.97f,y,-.05f),Vec3(s*1.015f,y,-.04f),Vec3(s*1.03f,y,0),Vec3(s*1.015f,y,.04f),Vec3(s*.97f,y,.05f)},.010f,6,false,.03f); } }
    for (int s = -1; s <= 1; s += 2) { With w; mat(flat(grey(.12f),.9f),D_FLAT); SHARED("jslot"); box(s*.5f,.030f,.2985f,.16f,.030f,.003f,.001f); box(s*.5f,.030f,-.2985f,.16f,.030f,.003f,.001f); }
    for (int s = -1; s <= 1; s += 2) { With w; mat(plastic(Vec3(.80f,.44f,.12f),.22f,.4f),D_FLAT); SHARED("jref"); box(s*.6f,.815f,0,.045f,.020f,.012f,.004f); }
    { With w; mat([](const S& s, M& m) { float x = s.a-s.W*.5f, y = s.b-s.H*.5f; float st = fr((x+y*.8f)/.16f) < .5f ? 1.f : 0.f; m.c = lerp(Vec3(.78f,.77f,.74f),Vec3(.78f,.33f,.10f),st); m.r = .4f; Dirt d; dirty(s,m,d); float w2 = sst(.18f,.30f,fbm(s.P*20.f,4)); m.c = lerp(m.c,Vec3(.5f,.48f,.45f),w2*.6f); },D_FLAT); SHARED("jstripe"); PUT(mv(0,.56f,.1185f)); PUT(rx(-.128f)); addPlate(.60f,.14f); }
}
static void bollard() {         // .30 x .90, turned granite
    SM sm; sm.chips = .7f; sm.stain = .8f; sm.d.ground = .8f; sm.d.drops = .7f; mat(granite(Vec3(.45f,.435f,.415f),.15f,sm),D_GRANITE);
    turn(0,0,0,{{0,0},{0,.150f},{.02f,.152f},{.10f,.150f},{.12f,.140f},{.13f,.128f},{.145f,.124f},{.60f,.112f},{.615f,.118f},{.63f,.128f},{.66f,.130f},{.675f,.122f},{.69f,.112f},{.72f,.108f},{.75f,.120f},{.79f,.128f},{.83f,.118f},{.865f,.090f},{.888f,.050f},{.895f,0}},36);
    { With w; mat(ironFence(),D_IRON); turn(0,0,0,{{.635f,.129f},{.637f,.134f},{.655f,.134f},{.657f,.129f}},32); for (int s = -1; s <= 1; s += 2) { PUT(mv(s*.140f,.645f,0)); std::vector<Vec3> p; for (int i = 0; i < 10; ++i) { float a = 2*kPi*i/10; p.push_back(Vec3(std::cos(a)*.024f,std::sin(a)*.024f,0)); } addTube(p,.006f,7,true,.02f); } }
}
static void planter() {         // 1.10 x .64 x 1.10 with box and geraniums
    SM sm; sm.chips = .6f; sm.stain = .8f; sm.d.ground = .8f; sm.d.drops = .5f; mat(granite(Vec3(.47f,.45f,.42f),0,sm),D_GRANITE); G.gstep = .15f;
    for (int k = 0; k < 4; ++k) { PUT(ry(k*kPi*.5f)); SHARED(S_("plside",k%2));
        addGrid(12,14,1.06f,.70f,false,[](float u, float v) { float t = v; float y = t*.60f, z = t < .12f ? .525f : t < .18f ? lerpf(.525f,.485f,(t-.12f)/.06f) : t < .82f ? lerpf(.470f,.500f,(t-.18f)/.64f) : t < .88f ? lerpf(.500f,.548f,(t-.82f)/.06f) : .548f; return Vec3((.5f-u)*2*z,y,z); },Disp(),-1.f,.015f);
        { PUT(mv(0,.33f,.485f)); PUT(rx(-.055f)); addExtrude(rrect(.34f,.135f,.01f),.010f,.006f,1); }
        { PUT(mv(0,.620f,0)); addGrid(10,3,1.08f,.16f,false,[](float u, float v) { float z = lerpf(.548f,.440f,v); return Vec3((.5f-u)*2*z,.0f+.020f*std::sin(v*kPi),z); },Disp(),-1.f,.01f); addGrid(10,3,.88f,.10f,false,[](float u, float v) { return Vec3((.5f-u)*2*.440f,-.1f*v,.440f); },Disp(),1.f); }
        { PUT(mv(0,.61f,.548f)); addPlate(1.096f,.022f); } }
    { With w; mat([](const S& s, M& m) { float n = fbm(s.P*18.f,5); m.c = Vec3(.20f,.145f,.105f)*(1+.4f*n+.2f*noise(s.P*120.f)); m.r = .96f; m.h = .012f*n+.004f*noise(s.P*80.f); Cell c = cells(s.P*38.f); if (hf(c.id,2,2) < .25f) m.c = lerp(m.c,Vec3(.34f,.26f,.18f),1-sst(.15f,.30f,c.d1)); },D_STONE); addGrid(14,14,.9f,.9f,false,[](float u, float v) { float x = (.5f-u)*.89f, z = (v-.5f)*.89f; return Vec3(x,.560f+.050f*(1-sq(x/.45f))*(1-sq(z/.45f))+.02f*fbm(Vec3(x*6,0,z*6),3),z); },Disp(),-1.f*-1.f); }
    // foliage: clumps of cut cards round a ball, and flower heads
    { With w; G.cut = true; G.dens *= 1.0f; Rnd R(77);
      Paint leaf = [](const S& s, M& m) { float x = s.u*2-1, y = s.v; float a = 0; Vec3 col(.13f,.22f,.075f); for (int i = 0; i < 11; ++i) { float ox = -.75f+1.5f*hf(i,s.seed%7,1), oy = .08f+.62f*hf(i,s.seed%7,2), an = (hf(i,s.seed%7,3)-.5f)*1.6f, len = .20f+.14f*hf(i,s.seed%7,4); float dx = x-ox, dy = y-oy, c = std::cos(an), n = std::sin(an); float lx = dx*c+dy*n*1.0f, ly = -dx*n+dy*c; float t = saturate(ly/len); float w2 = .13f*std::sin(kPi*std::min(1.f,t*.95f+.02f)); if (ly > 0 && ly < len && std::fabs(lx) < w2) { a = 1; float k = hf(i,5,5); col = lerp(Vec3(.105f,.200f,.070f),Vec3(.215f,.330f,.110f),k); col = col*(1+.25f*(1-std::fabs(lx)/w2)-.12f); if (std::fabs(lx) < .012f) col = col*1.25f; m.h = .002f*(1-std::fabs(lx)/w2); } } float st = cov(std::fabs(x+.15f*std::sin(y*4.f))-.02f,.02f)*(y < .6f ? 1.f : 0.f); if (st > .5f && a < .5f) { a = 1; col = Vec3(.17f,.15f,.08f); } m.alpha = a; m.c = col; m.r = .58f; };
      mat(leaf,D_FLAT); for (int i = 0; i < 84; ++i) { float a = R.r(0,2*kPi), e = R.r(.05f,1.25f), r = R.r(.20f,.36f); Vec3 d(std::cos(a)*std::cos(e),std::sin(e)*.82f,std::sin(a)*std::cos(e)); Vec3 p = Vec3(0,.60f,0)+Vec3(d.x*r*1.12f,d.y*r*1.1f,d.z*r*1.12f); SHARED(S_("plleaf",i%3)); Xf x; x.o = p; x.z = normalize(d+Vec3(R.r(-.5f,.5f),R.r(-.3f,.5f),R.r(-.5f,.5f))); Vec3 up = normalize(Vec3(d.x*.4f,1,d.z*.4f)); x.x = normalize(cross(up,x.z)); x.y = cross(x.z,x.x); PUT(x); addCard(.20f,.20f,true); }
      Paint fl = [](const S& s, M& m) { float x = s.u*2-1, y = s.v*2-1; float r = std::sqrt(x*x+y*y), an = std::atan2(y,x); float pet = .62f+.30f*std::fabs(std::cos(an*2.5f)); m.alpha = r < pet ? 1.f : 0.f; Vec3 c2(.60f,.18f,.20f); m.c = lerp(c2*1.15f,c2*.55f,sst(.5f,.05f,r)); m.c = lerp(m.c,Vec3(.72f,.60f,.25f),1-sst(.10f,.16f,r)); m.r = .6f; };
      mat(fl,D_FLAT); for (int i = 0; i < 30; ++i) { float a = R.r(0,2*kPi), e = R.r(.35f,1.4f), r = R.r(.34f,.42f); Vec3 d(std::cos(a)*std::cos(e),std::sin(e)*.82f,std::sin(a)*std::cos(e)); Vec3 p = Vec3(0,.61f,0)+Vec3(d.x*r*1.1f,d.y*r*1.1f,d.z*r*1.1f); SHARED("plflower"); Xf x; x.o = p; x.z = normalize(d+Vec3(R.r(-.4f,.4f),.5f,R.r(-.4f,.4f))); x.x = normalize(cross(Vec3(.1f,1,.2f),x.z)); x.y = cross(x.z,x.x); PUT(x); addCard(.062f,.062f,true); } }
}
static void chessTable() {      // 1.40 x .76 x 1.40
    mat(concrete(Vec3(.50f,.48f,.45f),.5f,.7f),D_CONCRETE); G.gstep = .16f; box(0,.06f,0,.36f,.06f,.36f,.025f); { PUT(zUp()); addLathe({{.10f,.26f},{.12f,.24f},{.16f,.20f},{.30f,.165f},{.52f,.175f},{.62f,.23f},{.66f,.29f},{.69f,.32f}},32); }
    Vec3 stone(.49f,.465f,.43f); Paint tz = terrazzo(stone);
    mat(then(tz,[](const S& s, M& m) { if (s.N.y < .7f) return; float x = s.a-s.W*.5f, y = s.b-s.H*.5f; const float q = .070f; float ox = x/q+4, oy = y/q+4; if (ox > -.12f && ox < 8.12f && oy > -.12f && oy < 8.12f) { bool in = ox > 0 && ox < 8 && oy > 0 && oy < 8; if (in) { int i = (int)ox, j = (int)oy; float d = std::min(std::min(fr(ox),1-fr(ox)),std::min(fr(oy),1-fr(oy)))*q; bool dark = ((i+j)&1) != 0; float cl = fbm(s.P*24.f+Vec3((float)i*7,0,(float)j*5),4); Vec3 c2 = dark ? Vec3(.165f,.160f,.155f)*(1+.5f*cl) : Vec3(.68f,.655f,.60f)*(1+.16f*cl); float jn = sst(.0f,.0014f,d); m.c = lerp(Vec3(.36f,.34f,.31f),c2,jn); m.r = lerpf(.8f,.34f+.12f*cl,jn); m.h -= .0006f*(1-jn); float chp = sst(.30f,.36f,fbm(s.P*40.f,4)+(1-sst(0,.010f,d))*.12f); m.c = lerp(m.c,Vec3(.52f,.50f,.46f),chp*.7f); m.h -= chp*.0010f; } else { m.c = Vec3(.50f,.38f,.22f); m.m = .8f; m.r = .42f; } } for (int k = 0; k < 4; ++k) { } Dirt d; d.drops = .7f; d.ground = 0; d.dust = .18f; dirty(s,m,d); }),D_STONE);
    { PUT(mv(0,.715f,0)); G.dens *= 1.1f; addBox(Vec3(.69f,.045f,.69f),.028f); }
    { With w; G.dens *= 1.0f; const Prof pawn = {{0,.0f},{0,.0155f},{.005f,.016f},{.008f,.012f},{.014f,.0085f},{.026f,.0065f},{.030f,.010f},{.033f,.007f},{.040f,.0105f},{.047f,.0085f},{.052f,0}}; const Prof king = {{0,0},{0,.019f},{.006f,.020f},{.010f,.014f},{.020f,.010f},{.052f,.008f},{.056f,.013f},{.060f,.009f},{.070f,.0125f},{.082f,.015f},{.086f,.010f},{.092f,.003f},{.104f,.003f},{.104f,0}}; const Prof rook = {{0,0},{0,.0185f},{.006f,.019f},{.010f,.013f},{.018f,.0105f},{.040f,.0095f},{.044f,.014f},{.058f,.0145f},{.058f,.009f},{.052f,.009f},{.052f,0}};
      struct Pc { int i, j, k, c; }; const Pc P[] = {{0,0,2,0},{4,0,1,0},{5,1,0,0},{6,1,0,0},{7,2,0,0},{3,3,0,0},{2,5,0,1},{4,4,0,1},{6,6,0,1},{7,5,0,1},{5,7,2,1},{6,7,1,1}};
      for (auto& q : P) { WM wm; wm.grey = .1f; wm.gloss = .5f; mat(wood(q.c ? Vec3(.17f,.12f,.09f) : Vec3(.62f,.49f,.32f),wm),D_WOOD); SHARED(S_(q.c ? "chb" : "chw",q.k)); turn((q.i-3.5f)*.070f,.760f,(q.j-3.5f)*.070f,q.k == 0 ? pawn : q.k == 1 ? king : rook,14); } }
}
static void stool() {           // .44 cube
    WM wm; wm.grey = .4f; wm.gloss = .15f; wm.crack = .7f; wm.d.ground = .5f; mat(wood(Vec3(.40f,.26f,.16f),wm),D_WOOD); Rnd R(3);
    for (int i = 0; i < 4; ++i) plank(0,.422f,-.165f+i*.110f,.218f,.016f,.0525f,i%3,"stt",.005f);
    for (int s = -1; s <= 1; s += 2) for (int t = -1; t <= 1; t += 2) plank(s*.180f,.203f,t*.180f,.024f,.203f,.024f,(s+t)&1,"stl",.005f);
    for (int s = -1; s <= 1; s += 2) { plank(s*.180f,.365f,0,.012f,.036f,.156f,0,"sta"); plank(0,.365f,s*.180f,.156f,.036f,.012f,1,"sta"); plank(s*.180f,.11f,0,.010f,.018f,.156f,0,"stb"); }
}

// =============================================================== the yard ===
static void cabin() {           // 1.2 x 2.4 x 1.2, a site privy in moulded plastic
    Dirt d; d.ground = .8f; d.groundH = .5f; Vec3 c(.16f,.31f,.34f), w2(.70f,.69f,.65f); Paint pl = plastic(c,.46f,.7f,d); G.gstep = .18f; G.dens *= .56f;
    Paint ribbed = then(pl,[](const S& s, M& m) { if (s.H < 1.5f || s.W < .5f) return; float f = fr(s.a/.095f); float rb = sst(.0f,.22f,f)*sst(.5f,.28f,f); float e = sst(.03f,.06f,s.border()); m.h += .0075f*rb*e; m.ao *= 1-.25f*e*(1-sst(0,.12f,std::min(f,1-f))); });
    mat(ribbed,D_PLASTIC); for (int k = 1; k < 4; ++k) { PUT(ry(k*kPi*.5f)); PUT(mv(0,1.19f,.545f)); addBox(Vec3(.500f,.98f,.016f),.010f,31); }
    mat(pl,D_PLASTIC); for (int k = 0; k < 4; ++k) { PUT(ry(k*kPi*.5f)); SHARED("cbcor"); PUT(mv(.535f,1.19f,.535f)); PUT(rx(-kPi*.5f)); addExtrude(rrect(.052f,.052f,.030f),1.0f,.01f,3,8); }
    for (int k = 0; k < 4; ++k) { PUT(ry(k*kPi*.5f)); SHARED(S_("cbtrim",k ? 1 : 0)); box(0,.235f,.550f,.50f,.045f,.028f,.012f); box(0,2.16f,.550f,.50f,.045f,.030f,.012f); }
    // door
    { PUT(mv(0,1.20f,.550f)); mat(then(plastic(lerp(c,w2,.12f),.46f,.8f,d),[=](const S& s, M& m) { if (s.W < .5f || s.N.z < .5f) return; float x = s.a-s.W*.5f, y = s.b; for (int i = 0; i < 2; ++i) { float sd = sdRBox(x,y-(i ? 1.28f : .50f),.30f,i ? .36f : .30f,.06f); float p = cov(sd,.006f); m.h -= .006f*p; m.ao *= 1-.2f*cov(std::fabs(sd)-.006f,.004f); } sticker(s,m,s.W*.5f,1.40f,.17f,.11f,0,Vec3(.82f,.81f,.77f),Vec3(.12f,.20f,.22f),"RELIEF CO.","CALL PORTER 7-1140",.15f); sticker(s,m,s.W*.5f,1.16f,.13f,.05f,0,Vec3(.15f,.30f,.45f),Vec3(.85f,.85f,.82f),"HARD HATS","",.2f); tag(s,m,s.W*.46f,.62f,.45f,Vec3(.13f,.13f,.15f),91,.013f); tag(s,m,s.W*.62f,.30f,.30f,Vec3(.62f,.2f,.2f),37,.010f); }),D_PLASTIC); addBox(Vec3(.42f,.90f,.020f),.014f,31);
      With w; mat(bareSteel(.5f,.35f,.4f),D_IRON); box(-.34f,-.02f,.026f,.040f,.075f,.012f,.006f); G.paint = then(flat(Vec3(.16f,.42f,.22f),.4f),[](const S&, M&) {}); box(-.34f,.035f,.039f,.028f,.012f,.002f,.001f); mat(bareSteel(.45f,.4f),D_IRON); bar(Vec3(-.34f,-.07f,.045f),Vec3(-.34f,.01f,.045f),.009f,8); for (float y : {-.7f,0.f,.7f}) box(.415f,y,.018f,.026f,.06f,.010f,.004f); }
    // vents, roof
    for (int k = 1; k < 4; k += 2) { PUT(ry(k*kPi*.5f)); for (int i = 0; i < 6; ++i) { SHARED("cbvent"); PUT(mv(0,1.86f+i*.038f,.565f)); PUT(rx(.5f)); addBox(Vec3(.20f,.015f,.006f),.004f); } }
    { With w; mat(then(plastic(Vec3(.74f,.74f,.72f),.40f,.5f,d),[](const S&, M&) {}),D_PLASTIC); box(0,2.225f,0,.590f,.028f,.590f,.018f); G.gstep = .10f; addGrid(16,16,1.12f,1.12f,false,[](float u, float v) { float x = (.5f-u)*1.12f, z = (v-.5f)*1.12f, k = (1-std::pow(std::fabs(u*2-1),3.f))*(1-std::pow(std::fabs(v*2-1),3.f)); return Vec3(x,2.245f+.130f*k+.006f*std::cos(x*36.f)*k,z); },Disp(),1.f); bar(Vec3(.40f,2.20f,-.40f),Vec3(.40f,2.40f,-.40f),.045f,14); }
    { With w; WM wm; wm.grey = .5f; mat(wood(Vec3(.36f,.27f,.18f),wm),D_WOOD); for (int s = -1; s <= 1; s += 2) plank(s*.42f,.05f,0,.05f,.05f,.60f,0,"cbskid"); mat(plastic(Vec3(.22f,.23f,.23f),.6f,.6f,d),D_PLASTIC); box(0,.15f,0,.585f,.050f,.585f,.02f); }
}
static void pillar(Vec3 h, const char* key, const char* mark) {   // formwork concrete, rebar on top
    Dirt d; d.ground = .8f; d.groundH = .5f; d.drops = .3f; Paint cp = concrete(Vec3(.50f,.485f,.46f),.8f,.85f,d,.6f); G.dens *= .46f; G.gstep = .30f;
    const float lift = 1.2f; int n = std::max(2,(int)(2*h.y/lift+.5f)); float lh = 2*h.y/n;
    Paint form = then(cp,[=](const S& s, M& m) { float y = s.b, x = s.a-s.W*.5f; float b = fr(y/.145f); float brd = hf((int)std::floor(y/.145f),s.seed,3); m.c = m.c*(.94f+.12f*brd); float ln = 1-sst(.0f,.028f,std::min(b,1-b)); m.h += -.0012f*ln+.0010f*(brd-.5f)+.0004f*noise(Vec3(s.a*9.f,s.b*300.f,s.seed)); m.c = m.c*(1-.12f*ln); for (int i = -1; i <= 1; i += 2) for (int j = 0; j < 2; ++j) { float dx = x-i*s.W*.27f, dy = y-s.H*(j ? .75f : .25f), r = std::sqrt(dx*dx+dy*dy); float k = 1-sst(.015f,.019f,r); m.h -= .012f*k; m.c = lerp(m.c,grey(.20f),k*.8f); m.ao *= 1-.5f*k; float ds = sst(.010f,.0f,std::fabs(dx+.004f*noise(Vec3(y*20.f,0,i*1.f))))*sst(0.f,.02f,-dy)*sst(.5f,.05f,-dy); m.c = lerp(m.c,kRustL*.9f,ds*.35f); } });
    for (int i = 0; i < n; ++i) { SHARED(S_((std::string("pl")+key).c_str(),i%2)); mat(form,D_CONCRETE); PUT(mv(0,lh*(i+.5f),0)); PUT(ry(i*kPi*.5f)); addBox(Vec3(h.x,lh*.5f-.004f,h.z),.022f,0x33); }
    mat(cp,D_CONCRETE); for (int i = 1; i < n; ++i) box(0,lh*i,0,h.x-.010f,.008f,h.z-.010f,.004f,0x33); { PUT(mv(0,2*h.y-.02f,0)); addBox(Vec3(h.x-.004f,.020f,h.z-.004f),.015f,0x04); }
    { With w; mat(rusty(.0f),D_IRON); Rnd R(4); int q = 0; for (float t : {-.72f,-.24f,.24f,.72f}) for (int e = 0; e < 4; ++e) { float x = e < 2 ? t*h.x : (e == 2 ? .78f : -.78f)*h.x, z = e < 2 ? (e ? .78f : -.78f)*h.z : t*h.z; if (e >= 2 && std::fabs(t) > .5f) continue; SHARED(S_("rebar",q++%2)); float b = R.r(-.05f,.05f), b2 = R.r(-.05f,.05f); addTube({Vec3(x,2*h.y-.03f,z),Vec3(x+b*.3f,2*h.y+.12f,z+b2*.3f),Vec3(x+b,2*h.y+.26f,z+b2)},.0105f,6,false,.08f); } }
    { With w; PM pm; mat([=](const S& s, M& m) { m.c = Vec3(.74f,.72f,.64f); m.r = .6f; float x = s.a-s.W*.5f, y = s.b-s.H*.5f; m.c = lerp(m.c,Vec3(.15f,.15f,.16f),textC(mark,x,y,.11f,.13f,.002f)); m.c = lerp(m.c,Vec3(.15f,.15f,.16f),cov(std::fabs(sdRBox(x,y,s.W*.5f-.012f,s.H*.5f-.012f,.01f))-.003f)); Dirt d2; dirty(s,m,d2); float t = sst(.20f,.26f,fbm(s.P*11.f,4)); m.c = lerp(m.c,Vec3(.48f,.465f,.44f),t); },D_PAPER); SHARED(S_("plmark",(int)mark[0])); PUT(mv(0,1.55f,h.z+.0025f)); addPlate(.30f,.20f); }
}
static void canopyRoof() {      // 3.0 x .30 x 3.0, centre 1.90: joists and tin
    WM wm; wm.grey = .6f; wm.crack = .8f; mat(wood(Vec3(.40f,.29f,.19f),wm),D_WOOD); const float y0 = 1.75f; G.gstep = .4f; G.dens *= .6f;
    for (int s = -1; s <= 1; s += 2) { plank(s*1.44f,y0+.075f,0,.035f,.075f,1.46f,s+1,"cnb"); } for (int i = 0; i < 6; ++i) plank(0,y0+.065f,-1.40f+i*.56f,1.40f,.060f,.030f,i%3,"cnj");
    for (int i = 0; i < 5; ++i) plank(-1.2f+i*.6f,y0+.150f,0,.035f,.016f,1.46f,i%3,"cnp");
    Paint tin = galv(.46f,.75f); mat(tin,D_IRON); for (int i = 0; i < 4; ++i) { SHARED(S_("cntin",i%2)); float x0 = -1.5f+i*.75f; for (int f = 0; f < 2; ++f) addGrid(60,6,.80f,3.0f,false,[=](float u, float v) { float x = (f ? u : 1-u)*.79f; float z = (v-.5f)*3.0f; return Vec3(x0+x-.02f,y0+.185f+.010f*std::cos(x/.076f*2*kPi)+.006f*(i&1)+.003f*std::sin(z*2.f+i)-(f ? 0.f : .0f)-(f ? .002f : 0.f),z); },Disp(),f ? -1.f : -1.f,.0f); }
    for (int i = 0; i < 5; ++i) for (int k = 0; k < 8; ++k) { With w; G.maxLod = 0; mat(rusty(0),D_IRON); SHARED("cnscrew"); bolt(Vec3(-1.2f+i*.6f,y0+.196f,-1.35f+k*.386f),Vec3(0,1,0),.011f,.006f,6); }
}
static void heavyPost() {       // .40 x 1.80 x .40
    WM wm; wm.grey = .6f; wm.crack = 1; wm.knots = 1; wm.d.ground = .8f; wm.d.groundH = .4f; G.gstep = .25f; mat(wood(Vec3(.38f,.275f,.18f),wm),D_WOOD); for (int s = -1; s <= 1; s += 2) for (int t = -1; t <= 1; t += 2) { SHARED(S_("hvp",(s+1)/2+(t+1)/2*1)); PUT(mv(s*.098f,.90f,t*.098f)); PUT(rx(-kPi*.5f)); addExtrude(rrect(.096f,.096f,.012f),.90f,.012f,3,5); }
    PM pm; pm.chips = .7f; pm.rust = .9f; mat(painted(Vec3(.15f,.15f,.15f),pm),D_IRON); for (float y : {.30f,1.50f}) for (int k = 0; k < 4; ++k) { PUT(ry(k*kPi*.5f)); SHARED("hvband"); box(0,y,.1985f,.203f,.030f,.005f,.002f); for (int s = -1; s <= 1; s += 2) hexBolt(Vec3(s*.1f,y,.203f),Vec3(0,0,1),.018f,.008f); }
    box(0,.012f,0,.21f,.012f,.21f,.004f);
}
static void deck() {            // 4.0 x .50 x 4.0 timber platform
    WM wm; wm.grey = .58f; wm.crack = .8f; wm.knots = .8f; wm.d.dust = .6f; Paint wp = wood(Vec3(.42f,.30f,.195f),wm); G.gstep = .5f; G.dens *= .62f; mat([=](const S& s, M& m) { wp(s,m); if (s.C() < .1f || s.L() < 3) return; for (float t : {.03f,.35f,.65f,.97f}) for (int k = -1; k <= 1; k += 2) nailAt(s.la()-t*s.L(),s.lc()-s.C()*.5f-k*.045f,m,.005f); },D_WOOD); Rnd R(21);
    const int N = 24; for (int i = 0; i < N; ++i) plank(R.r(-.006f,.006f),.480f+R.r(-.002f,.001f),-2+4.f*(i+.5f)/N,1.99f,.019f,2.f/N-.004f,R.i(6),"dkb",.005f);
    for (int s = -1; s <= 1; s += 2) { for (int k = 0; k < 3; ++k) { plank(0,.075f+k*.155f,s*1.965f,1.97f,.074f,.020f,(k+s+1)%3,"dks"); plank(s*1.965f,.075f+k*.155f,0,.020f,.074f,1.94f,(k+s+2)%3,"dks"); } }
    for (int s = -1; s <= 1; s += 2) for (int t = -1; t <= 1; t += 2) plank(s*1.93f,.24f,t*1.93f,.05f,.235f,.05f,0,"dkp"); for (int i = 0; i < 5; ++i) plank(0,.40f,-1.6f+i*.8f,1.93f,.06f,.03f,i%2,"dks2");
}

static void registerStreet() {
    auto C = [](float hy) { return Vec3(0,hy,0); };
    reg(0,"lamp_park",Vec3(.07f,1.55f,.07f),C(1.55f),.9f,.10f,lampPark,.22f);
    reg(0,"lamp_street",Vec3(.07f,2.5f,.07f),C(2.5f),.8f,.15f,lampStreet,.25f);
    reg(0,"lamp_bollard",Vec3(.14f,.43f,.14f),C(.43f),1.f,.10f,lampBollard,.15f);
    reg(0,"bench",Vec3(1.20f,.26f,.30f),C(.26f),1.f,.20f,bench,.25f);
    reg(0,"bin",Vec3(.28f,.48f,.28f),C(.48f),1.f,.10f,binSlats,.25f);
    reg(0,"wheelie",Vec3(.32f,.52f,.32f),C(.52f),.85f,.09f,wheelie,.25f);
    reg(0,"dumpster",Vec3(.55f,.42f,.40f),C(.42f),.95f,.10f,dumpster,.25f);
    reg(0,"cone",Vec3(.12f,.18f,.12f),C(.18f),1.4f,.05f,cone,.15f);
    reg(0,"crate",Vec3(.38f,.38f,.38f),C(.38f),1.f,.16f,[] { PUT(mv(0,.38f,0)); crate(Vec3(.38f,.38f,.38f),6,.045f,"PIER 40","crboard",Vec3(.50f,.365f,.225f),31); },.2f);
    reg(0,"crate_small",Vec3(.28f,.28f,.28f),C(.28f),1.f,.14f,[] { PUT(mv(0,.28f,0)); crate(Vec3(.28f,.28f,.28f),4,.040f,"NO 7","crboard",Vec3(.46f,.335f,.21f),32); },.2f);
    reg(0,"crate_wide",Vec3(1.2f,.6f,1.2f),C(.6f),.7f,.4f,[] { PUT(mv(0,.6f,0)); crate(Vec3(1.2f,.6f,1.2f),6,.075f,"GENERATOR","crboardL",Vec3(.49f,.36f,.23f),33); },.3f);
    reg(0,"crate_big",Vec3(1,1,1),C(1),.7f,.4f,[] { PUT(mv(0,1,0)); crate(Vec3(1,1,1),9,.075f,"PRESS NO 2","crboardL",Vec3(.49f,.36f,.23f),34); },.3f);
    reg(0,"cardboard",Vec3(.28f,.28f,.28f),C(.28f),1.f,.09f,cardboardBox,.2f);
    reg(0,"barrel",Vec3(.22f,.46f,.22f),C(.46f),1.2f,.10f,barrel,.2f);
    reg(0,"milk_crate",Vec3(.22f,.22f,.22f),C(.22f),1.2f,.10f,milkCrate,.15f);
    reg(0,"pallet",Vec3(.6f,.072f,.5f),C(.072f),.9f,.3f,pallet,.15f);
    reg(0,"hydrant",Vec3(.14f,.42f,.14f),C(.42f),1.5f,.06f,hydrant,.2f);
    reg(0,"newsbox",Vec3(.22f,.55f,.32f),C(.55f),1.1f,.10f,newsbox,.25f);
    reg(0,"mailbox",Vec3(.25f,.625f,.25f),C(.625f),.9f,.10f,mailbox,.25f);
    reg(0,"meter",Vec3(.04f,.55f,.04f),C(.55f),1.2f,.10f,meter,.2f);
    reg(0,"payphone",Vec3(.40f,1.05f,.27f),C(1.05f),.75f,.14f,payphone,.25f);
    reg(0,"sign_parking",Vec3(.15f,1.15f,.05f),C(1.15f),1.f,.15f,parkingSign,.15f);
    reg(0,"sign_street",Vec3(.05f,1.45f,.05f),C(1.45f),1.f,.15f,streetSign,.15f);
    reg(0,"bike_rack",Vec3(.90f,.53f,.30f),C(.53f),1.f,.10f,bikeRack,.2f);
    reg(0,"fence_panel",Vec3(1.55f,.16f,.18f),C(.16f),1.f,.25f,fencePanel,.15f);
    reg(0,"fence_post",Vec3(.06f,.95f,.06f),C(.95f),1.2f,.15f,fencePost,.15f);
    reg(0,"gate_leaf",Vec3(1.45f,1.1f,.05f),Vec3(1.45f,1.1f,0),1.f,.25f,gateLeaf,.15f);
    reg(0,"fence_plank",Vec3(1.0f,.62f,.06f),C(.62f),.9f,.2f,plankFence,.2f);
    reg(0,"fence_timber_post",Vec3(.07f,.80f,.07f),C(.80f),.9f,.2f,timberPost,.2f);
    reg(0,"guardrail",Vec3(1.55f,.22f,.07f),C(.55f),.8f,.2f,guardrail,.2f);
    reg(0,"chain_link",Vec3(1.2f,.9f,.03f),C(.9f),.8f,.3f,chainLink,.15f);
    reg(0,"brick_pier",Vec3(.22f,.95f,.22f),C(.95f),.9f,.12f,brickPier,.2f);
    reg(0,"concrete_block",Vec3(.55f,.55f,.55f),C(.55f),.8f,.18f,concBlock,.25f);
    reg(0,"jersey",Vec3(1.0f,.40f,.30f),C(.40f),.8f,.16f,jersey,.25f);
    reg(0,"bollard",Vec3(.15f,.45f,.15f),C(.45f),1.1f,.10f,bollard,.2f);
    reg(0,"planter",Vec3(.55f,.32f,.55f),C(.32f),.9f,.14f,planter,.3f);
    reg(0,"chess_table",Vec3(.70f,.38f,.70f),C(.38f),.8f,.16f,chessTable,.35f);
    reg(0,"stool",Vec3(.22f,.22f,.22f),C(.22f),1.f,.14f,stool,.2f);
    reg(0,"cabin",Vec3(.6f,1.2f,.6f),C(1.2f),1.f,.18f,cabin,.3f);
    reg(0,"pillar_a",Vec3(.5f,1.8f,.5f),C(1.8f),1.f,.3f,[] { pillar(Vec3(.5f,1.8f,.5f),"a","C2"); },.4f);
    reg(0,"pillar_b",Vec3(.8f,2.4f,.8f),C(2.4f),.9f,.3f,[] { pillar(Vec3(.8f,2.4f,.8f),"b","D4"); },.4f);
    reg(0,"pillar_c",Vec3(.6f,1.6f,.6f),C(1.6f),1.f,.3f,[] { pillar(Vec3(.6f,1.6f,.6f),"a","B1"); },.4f);
    reg(0,"canopy",Vec3(1.5f,.15f,1.5f),C(1.9f),1.f,.4f,canopyRoof,.3f);
    reg(0,"post_heavy",Vec3(.2f,.9f,.2f),C(.9f),.7f,.25f,heavyPost,.25f);
    reg(0,"deck",Vec3(2,.25f,2),C(.25f),1.f,.5f,deck,.2f);
}
