// soldier.cpp - the player soldier: uniform, boots, gloves, plate carrier, belt
// kit, scarf, helmet and rifle. Run: forge_soldier -hi -export (see docs/forge).
#include "../../core/forge.h"
#include "../../lib/parts/gear.h"
#include "../../../src/anim/Skeleton.h"
static HumanRig RIG;

static const Vec3 cThread(.60f,.52f,.38f), cRanger(.335f,.320f,.235f), cCoyote(.47f,.385f,.265f), cOrange(.90f,.43f,.12f);
enum { gT = 1, gH = 2, gAL = 4, gAR = 8, gLL = 16, gLR = 32, gGun = 64, gBoot = 128 };

// ---------------------------------------------------------------- weights ---
inline Wfn wTorso() { return chain({{RIG.pelvis,0,0},{RIG.spine1,1.10f,.07f},{RIG.spine2,1.22f,.07f},{RIG.chest,1.34f,.07f},{RIG.neck,1.535f,.03f}}, false); }
inline Wfn wNeck()  { return chain({{RIG.chest,0,0},{RIG.neck,1.525f,.035f},{RIG.head,1.60f,.03f}}, false); }
inline Wfn wArm(int i) { return chain({{RIG.clav[i],0,0},{RIG.upperarm[i],1.475f,.065f},{RIG.lowerarm[i],1.17f,.055f},{RIG.hand[i],.925f,.02f}}, true); }
inline Wfn wLeg(int i) { return chain({{RIG.pelvis,0,0},{RIG.thigh[i],.925f,.075f},{RIG.calf[i],.50f,.06f},{RIG.foot[i],.115f,.035f}}, true); }
inline Wfn wBoot(int i) { return [=](const Vec3& p) { BW w; float a = sst(.085f,.175f,p.y), t = sst(.095f,.145f,p.z)*(1-a); w.b[0]=RIG.foot[i]; w.b[1]=RIG.calf[i]; w.b[2]=RIG.toe[i]; w.w[1]=a; w.w[2]=t; w.w[0]=1-a-t; return w; }; }
// ------------------------------------------------------------------ lofts ---
static Loft LTorso, LLeg[2], LArm[2], LHead, LBoot[2];
inline void makeLofts() {
    LTorso = Loft({ {Vec3(0,.842f,-.004f),.012f,.016f,1,0},{Vec3(0,.852f,-.004f),.050f,.066f,1,0},{Vec3(0,.888f,-.004f),.124f,.106f,.95f,0},{Vec3(0,.94f,-.004f),.168f,.122f,.88f,0},
        {Vec3(0,1.00f,-.002f),.163f,.117f,.88f,0},{Vec3(0,1.06f,0),.155f,.112f,.88f,0},{Vec3(0,1.14f,.002f),.153f,.111f,.88f,0},{Vec3(0,1.24f,.004f),.160f,.117f,.86f,0},
        {Vec3(0,1.34f,.004f),.170f,.123f,.84f,0},{Vec3(0,1.41f,0),.172f,.117f,.82f,0},{Vec3(0,1.455f,-.006f),.150f,.098f,.85f,0},{Vec3(0,1.49f,-.008f),.105f,.078f,.95f,0},
        {Vec3(0,1.52f,-.004f),.070f,.066f,1,0},{Vec3(0,1.56f,.004f),.062f,.063f,1,0} });
    for (int i = 0; i < 2; ++i) {
        float s = i ? 1.f : -1.f, x = s*.095f;
        LLeg[i] = Loft({ {Vec3(s*.080f,.985f,-.002f),.070f,.080f,.9f,0},{Vec3(s*.086f,.95f,-.002f),.096f,.114f,.9f,0},{Vec3(x,.87f,0),.101f,.113f,.95f,0},{Vec3(x,.76f,.002f),.095f,.106f,1,0},
            {Vec3(x,.64f,.004f),.086f,.094f,1,0},{Vec3(x,.56f,.004f),.081f,.087f,1,0},{Vec3(x,.50f,.004f),.079f,.085f,1,0},{Vec3(x,.43f,-.006f),.080f,.088f,1,0},
            {Vec3(x,.34f,-.012f),.080f,.087f,1,0},{Vec3(x,.26f,-.010f),.080f,.086f,1,0},{Vec3(x,.215f,-.008f),.083f,.088f,1,0},{Vec3(x,.192f,-.008f),.078f,.083f,1,0},{Vec3(x,.176f,-.010f),.053f,.060f,1,0},{Vec3(x,.184f,-.008f),.050f,.056f,1,0} });
        LLeg[i].n.resize(13);  LLeg[i] = Loft(LLeg[i].n);
        float ax = s*.175f;
        LArm[i] = Loft({ {Vec3(s*.135f,1.520f,-.004f),.012f,.016f,1,0},{Vec3(s*.145f,1.513f,-.004f),.036f,.042f,.95f,0},{Vec3(s*.160f,1.490f,-.002f),.058f,.064f,.95f,0},{Vec3(s*.172f,1.445f,0),.068f,.075f,.95f,0},
            {Vec3(ax,1.38f,0),.067f,.074f,1,0},{Vec3(ax,1.30f,0),.063f,.069f,1,0},{Vec3(ax,1.23f,0),.059f,.063f,1,0},{Vec3(ax,1.17f,-.002f),.058f,.061f,1,0},{Vec3(ax,1.11f,0),.058f,.061f,1,0},
            {Vec3(ax,1.04f,.002f),.053f,.056f,1,0},{Vec3(ax,.985f,.002f),.046f,.049f,1,0},{Vec3(ax,.950f,.002f),.042f,.046f,1,0},{Vec3(ax,.938f,.002f),.0395f,.043f,1,0},{Vec3(ax,.934f,.002f),.034f,.038f,1,0} });
    }
    LHead = Loft({ {Vec3(0,1.50f,-.002f),.060f,.060f,1,0},{Vec3(0,1.555f,.004f),.060f,.062f,1,0},{Vec3(0,1.582f,.022f),.061f,.078f,.92f,0},{Vec3(0,1.61f,.024f),.068f,.088f,.92f,0},{Vec3(0,1.65f,.018f),.074f,.094f,.95f,0},
        {Vec3(0,1.69f,.012f),.077f,.097f,1,0},{Vec3(0,1.73f,.006f),.078f,.098f,1,0},{Vec3(0,1.77f,.002f),.070f,.090f,1,0},{Vec3(0,1.80f,0),.050f,.066f,1,0},{Vec3(0,1.815f,0),.016f,.022f,1,0} });
    for (int i = 0; i < 2; ++i) {
        float x = i ? .098f : -.098f;
        LBoot[i] = Loft({ {Vec3(x,.232f,-.010f),.050f,.056f,1,0},{Vec3(x,.200f,-.012f),.0505f,.057f,1,.02f},{Vec3(x,.155f,-.012f),.049f,.056f,1,.10f},{Vec3(x,.120f,-.008f),.047f,.067f,.98f,.36f},{Vec3(x,.085f,-.002f),.045f,.090f,.95f,.74f},
            {Vec3(x,.066f,.045f),.046f,.066f,.90f,1.15f},{Vec3(x,.055f,.085f),.049f,.050f,.86f,1.40f},{Vec3(x,.050f,.125f),.051f,.040f,.84f,1.52f},{Vec3(x,.047f,.160f),.047f,.035f,.86f,1.57f},{Vec3(x,.045f,.185f),.035f,.029f,.92f,1.57f},{Vec3(x,.043f,.195f),.018f,.016f,1,1.57f},{Vec3(x,.043f,.199f),.0006f,.0006f,1,1.57f} });
    }
}

// ---------------------------------------------------------------- uniform ---
inline Disp legFold(int i) {
    const Loft& L = LLeg[i]; float sd = 3.1f + i*7.7f, s = i ? 1.f : -1.f;
    return [=](float u, float t) {
        Vec3 P = L.P(u,t); float y = P.y, f = 0; float back = .5f+.5f*std::cos(2*kPi*u);
        f += .0075f*std::exp(-sq((y-.475f)/.075f))*foldWave(P, Vec3(.1f,1,.25f), .034f, sd)*(.45f+.75f*back);
        f += .0060f*std::exp(-sq((y-.57f)/.06f))*foldWave(P, Vec3(s*.35f,1,.1f), .040f, sd+4)*(.4f+.6f*back);
        f += .0062f*sst(.36f,.22f,y)*sst(.180f,.215f,y)*foldWave(P, Vec3(.25f*s,1,.35f), .036f, sd+9,2.4f); f += .0050f*sst(.40f,.25f,y)*sst(.180f,.215f,y)*foldWave(P, Vec3(-.7f*s,1,-.5f), .046f, sd+29,2.0f);
        f += .0060f*sst(.45f,.36f,y)*sst(.22f,.30f,y)*foldWave(P, Vec3(.4f*s,1,-.3f), .055f, sd+5);
        f += .0055f*sst(.58f,.68f,y)*sst(.97f,.86f,y)*foldWave(P, Vec3(s*.9f,.75f,.25f), .060f, sd+13);
        f += .0030f*std::exp(-sq((y-.86f)/.07f))*foldWave(P, Vec3(-s*.9f,1,-.3f), .050f, sd+17,2.2f);
        return f*sst(0,.04f,t);
    };
}
inline Disp armFold(int i) {
    const Loft& L = LArm[i]; float sd = 41.f + i*5.3f, s = i ? 1.f : -1.f;
    return [=](float u, float t) {
        Vec3 P = L.P(u,t); float y = P.y, f = 0; float front = .5f-.5f*std::cos(2*kPi*u);
        f += .0075f*std::exp(-sq((y-1.17f)/.065f))*foldWave(P, Vec3(.1f,1,.3f), .027f, sd)*(.45f+.7f*front);
        f += .0050f*std::exp(-sq((y-1.075f)/.06f))*foldWave(P, Vec3(s*.3f,1,-.3f), .032f, sd+3);
        f += .0060f*sst(1.05f,.97f,y)*sst(.93f,.95f,y)*foldWave(P, Vec3(.1f,1,.1f), .020f, sd+6,1.f);
        f += .0055f*sst(1.22f,1.30f,y)*sst(1.47f,1.40f,y)*foldWave(P, Vec3(s*.6f,.8f,.5f), .048f, sd+8);
        return f*sst(0,.12f,t);
    };
}
inline void uniform() {
    { With k; G.group = gT; G.w = wTorso(); Paint hipC = camo(3,.004f); G.paint = [=](const S& q, M& m) { hipC(q,m); seam(q.P.x,m,.0009f); stitch(q.P.x-.004f,q.P.y+q.P.z,m,cThread); stitch(q.P.x+.004f,q.P.y+q.P.z,m,cThread); };
      const Loft& L = LTorso; Disp d = [&](float u, float t) { Vec3 P = L.P(u,t); float hip = sst(.06f,.16f,t)*sst(1.02f,.97f,P.y)*.0012f, mid = sst(1.0f,1.04f,P.y)*sst(1.24f,1.14f,P.y); return hip*foldWave(P,Vec3(.5f,1,.2f),.05f,77) + mid*(.0065f*foldWave(P,Vec3(.35f,1,.25f),.050f,78,2.0f) + .0045f*foldWave(P,Vec3(-.6f,1,-.4f),.060f,79,2.0f) + .006f); };
      float ty = L.tOfY(1.03f); addLoft(L,0,ty,.010f,[=](float u, float v) { return d(u,v*ty); });
      G.paint = camo(5,.004f); addLoft(L,ty-.01f,1,.008f,[=](float u, float v) { return d(u,lerpf(ty-.01f,1.f,v)); },.002f); }
    for (int i = 0; i < 2; ++i) {
        float s = i ? 1.f : -1.f; int grp = i ? gLR : gLL;
        With k; G.group = grp; G.w = wLeg(i);
        Paint base = camo(11+i,.008f); const Loft L = LLeg[i];
        G.paint = [=](const S& q, M& m) {
            base(q,m);
            float out = (i ? .25f : .75f); float da = (q.u-out)*q.W; seam(da,m); stitch(da-.004f,q.b,m,cThread); stitch(da+.004f,q.b,m,cThread);
            float in = (i ? .75f : .25f); float dn = (q.u-in)*q.W; seam(dn,m,.0008f);
            float yk = q.P.y; float fr0 = std::fabs(q.u-.5f)*q.W;      // reinforced knee panel
            if (fr0 < .075f && yk > .37f && yk < .645f) { float e = std::min(.075f-fr0, std::min(yk-.37f,.645f-yk)); m.h += .0009f*sst(0,.0015f,e); stitch(e-.004f, yk+q.a, m, cThread); stitch(e-.008f, yk+q.a, m, cThread); m.c = m.c*(.96f); }
            float hem = q.P.y-.198f; if (hem < .012f) { stitch(hem-.010f,q.a,m,cThread); }
        };
        addLoft(L,0,1,.0075f,legFold(i));
        // cargo pocket with a flap, on the outside of the thigh
        Warp w = L.wrap(i ? .25f : .75f, .70f, .003f);
        Paint pk = edged(camo(21+i,.004f), cThread);
        placed(w, pk, Vec3(0,0,.008f), Vec3(.072f,.085f,.013f), .010f, 63-32, .012f);
        placed(w, edged(camo(25+i,.004f), cThread), Vec3(0,.055f,.0180f), Vec3(.0745f,.0315f,.0060f), .0055f, 63-32, .0035f);
        placed(w, flat(kGear,.5f), Vec3(-.045f,.040f,.0262f), Vec3(.007f,.007f,.002f), .0019f);
        placed(w, flat(kGear,.5f), Vec3( .045f,.040f,.0262f), Vec3(.007f,.007f,.002f), .0019f);
        // knee pad: moulded shell over a padded backing
        Warp kn = L.wrap(.5f,.505f,.002f);
        placed(kn, nylon(cCoyote), Vec3(0,0,.006f), Vec3(.066f,.092f,.010f), .009f, 63-32, .004f);
        Paint shell = polymer(Vec3(.40f,.335f,.235f),.62f,.6f);
        Paint sh2 = [=](const S& q, M& m) { shell(q,m); if (q.W > .06f && q.H > .06f) { float x = (q.u-.5f)*2, y = (q.v-.5f)*2; float g = std::fabs(std::fabs(x)-.52f+.12f*y*y); float gr = 1-sst(.03f,.07f,g); m.h -= .0018f*gr; m.ao *= 1-.4f*gr;
            if (std::fabs(x) < .40f) { float r = fr((y+1)*4.5f); float gv = (1-sst(.10f,.2f,std::fabs(r-.5f)))*sst(.62f,.55f,std::fabs(y)); m.h -= .0016f*gv; m.ao *= 1-.35f*gv; } } };
        placed(kn, sh2, Vec3(0,.004f,.018f), Vec3(.052f,.070f,.010f), .0099f, 63-32, .012f);
        placed(kn, sh2, Vec3(0,.060f,.0175f), Vec3(.040f,.022f,.007f), .0069f, 63-32, .004f);
        ringStrap(L,.565f,.006f,.013f,.0022f,strap(cCoyote*.85f)); ringStrap(L,.445f,.006f,.013f,.0022f,strap(cCoyote*.85f));
        (void)s;
    }
    for (int i = 0; i < 2; ++i) {
        With k; G.group = i ? gAR : gAL; G.w = wArm(i); const Loft L = LArm[i]; Paint base = camo(31+i,.007f);
        G.paint = [=](const S& q, M& m) {
            base(q,m); float da = (q.u-.0f)*q.W; if (da > q.W*.5f) da -= q.W; seam(da-.012f,m,.0008f);
            float y = q.P.y; seam(y-1.452f,m); stitch(y-1.447f,q.a,m,cThread);
            float el = std::min(std::fabs(q.u), 1-std::fabs(q.u))*q.W;        // elbow patch at the back
            if (el < .050f && y > 1.085f && y < 1.255f) { float e = std::min(.050f-el, std::min(y-1.085f,1.255f-y)); m.h += .0009f*sst(0,.0015f,e); stitch(e-.004f,y+q.a,m,cThread); m.c = m.c*.95f; }
            if (y < .962f) { float e = .962f-y; stitch(e-.004f,q.a,m,cThread); m.h += .0007f; }
        };
        addLoft(L,0,1,.0072f,armFold(i));
        Warp w = L.wrap(i ? .25f : .75f, 1.355f, .001f);
        placed(w, edged(camo(41+i,.004f), cThread), Vec3(0,0,.005f), Vec3(.050f,.072f,.008f), .0075f, 63-32, .006f);
        // velcro field with a unit patch
        Paint vel = [=](const S& q, M& m) { m.c = Vec3(.36f,.31f,.22f)*(1+.22f*noise(q.P*1300.f)); m.r = .97f; m.h = .00035f*noise(q.P*1300.f); float e = std::min(std::min(q.a,q.W-q.a),std::min(q.b,q.H-q.b)); stitch(e-.003f,q.a+q.b,m,cThread); };
        placed(w, vel, Vec3(0,.014f,.0150f), Vec3(.040f,.043f,.0018f), .0015f, 63-32, .0015f);
        Paint emb = [=](const S& q, M& m) {
            float x = (q.u-.5f)*2, y = (q.v-.5f)*2; float th = std::sin((q.a+q.b)*2*kPi/.0011f); m.r = .85f; m.h = .00012f*th;
            Vec3 bg(.085f,.085f,.080f), fg(.80f,.75f,.63f); m.c = bg; float e = std::min(1-std::fabs(x),1-std::fabs(y)); if (e < .12f) { m.c = cOrange*.85f; m.h += .0006f; }
            else { float c1 = std::fabs(y+.30f - .75f*(1-std::fabs(x)*1.35f)); float c2 = std::fabs(y+.62f - .75f*(1-std::fabs(x)*1.35f)); if (c1 < .09f || c2 < .09f) { m.c = fg; m.h += .0005f; } float d = std::sqrt(x*x+sq(y-.55f)); if (d < .16f) { m.c = cOrange; m.h += .0005f; } }
            m.c = m.c*(1+.10f*th);
        };
        { With dq; G.dens = 1.7f; placed(w, emb, Vec3(0,.022f,.0185f), Vec3(.029f,.029f,.0016f), .0012f, 31); }
        const char* tag = i ? "KV-07" : "B NEG";
        Paint tp = [=](const S& q, M& m) { float th = std::sin(q.a*2*kPi/.0010f); m.c = Vec3(.10f,.10f,.095f)*(1+.1f*th); m.r = .9f; m.h = .0001f*th; float sz = q.H*.52f, tw = pixTextW(tag,sz); if (q.W > .05f && q.H > .012f && pixText(tag,q.a-(q.W-tw)*.5f,q.b-(q.H-sz)*.5f,sz) > .5f) { m.c = Vec3(.82f,.77f,.64f); m.h += .0004f; } };
        { With dq; G.dens = 2.2f; placed(w, tp, Vec3(0,-.020f,.0180f), Vec3(.034f,.0095f,.0014f), .0010f, 31); }
        ringStrap(L,.972f,.0065f,.010f,.002f,strap(cCoyote*.8f),0,.008f);
    }
}

// ------------------------------------------------------------------ boots ---
inline void boots() {
    for (int i = 0; i < 2; ++i) {
        With k; G.group = gBoot; G.w = wBoot(i); const Loft L = LBoot[i]; float s = i ? 1.f : -1.f, x = L.n[0].c.x;
        Vec3 col(.500f,.400f,.275f); Paint su = suede(col), nyl = nylon(Vec3(.43f,.35f,.245f),0);
        G.paint = [=](const S& q, M& m) {
            float front = std::fabs(q.u-.5f), P = q.v, y = q.P.y, z = q.P.z;
            bool side = y > .105f && front > .13f && front < .36f && y < .205f; if (side) nyl(q,m); else su(q,m);
            float f1 = (front-.13f)*q.W; if (y > .10f) { seam(f1,m); stitch(f1-.004f,q.b,m,cThread); stitch(f1+.004f,q.b,m,cThread); }
            float f2 = (front-.36f)*q.W; if (y > .10f) { seam(f2,m); stitch(f2+.004f,q.b,m,cThread); }
            float tc = z - (.128f - .9f*sq(q.P.x-x)/.05f); if (y < .12f) { seam(tc,m); stitch(tc-.004f,q.a,m,cThread); stitch(tc-.007f,q.a,m,cThread); }
            float hc = z + .020f - .55f*(y-.05f); if (y < .12f && z < .02f) { seam(hc,m); stitch(hc+.004f,q.b,m,cThread); }
            float cl = y-.205f; if (y > .19f) { seam(cl,m); stitch(cl+.004f,q.a,m,cThread); m.h += y > .205f ? .0015f : 0; }
            m.h += .0012f*noise(q.P*38.f)*sst(.07f,.12f,y); float cr = std::exp(-sq((z-.098f)/.016f))*sst(.05f,.08f,y); float w = foldWave(q.P,Vec3(0,.3f,1),.012f,5,.6f); m.h += .0016f*cr*w; m.c = m.c*(1+.10f*cr*w); (void)P;
        };
        addLoft(L,0,1,.0065f,nullptr);
        // tongue gap, eyelets and laces
        Paint lace = [=](const S& q, M& m) { float a = fr(q.a/.0022f+q.b/.004f); m.c = Vec3(.33f,.27f,.185f)*(.75f+.4f*a); m.r = .9f; m.h = .0004f*std::sin(a*kPi); };
        float t0 = L.tOfY(.215f); std::vector<float> ts; for (int j = 0; j < 8; ++j) ts.push_back(lerpf(t0,.625f,j/7.f));
        auto sp = [&](float du, float t, float o) { return L.P(.5f+du,t) + L.N(.5f+du,t)*o; };
        for (size_t j = 0; j < ts.size(); ++j) {
            float w = .085f;
            { With kk; G.paint = steel(Vec3(.30f,.27f,.22f),.45f); for (float sg : {-1.f,1.f}) { Vec3 p = sp(sg*w,ts[j],.0005f), n = L.N(.5f+sg*w,ts[j]); Vec3 tx = normalize(cross(n,Vec3(0,1,.2f))), ty = cross(n,tx); G.warp = frame(p,tx,ty,n); addLathe({{0,.0060f},{.002f,.0058f},{.003f,.0045f},{.0025f,.0025f},{.0005f,.002f}},10); } }
            G.paint = lace; Vec3 a0 = sp(-w,ts[j],.0030f), a1 = sp(w,ts[j],.0030f);
            addCable({a0, sp(-w*.5f,ts[j],.0052f), sp(0,ts[j],.0060f), sp(w*.5f,ts[j],.0052f), a1}, .0021f,.006f);
            if (j+1 < ts.size()) { float tn = ts[j+1]; addCable({a0, sp(-w*.45f,lerpf(ts[j],tn,.3f),.0055f), sp(0,(ts[j]+tn)*.5f,.0078f), sp(w*.45f,lerpf(ts[j],tn,.7f),.0055f), sp(w,tn,.0030f)}, .0021f,.006f);
                addCable({a1, sp(w*.45f,lerpf(ts[j],tn,.3f),.0060f), sp(0,(ts[j]+tn)*.5f,.0100f), sp(-w*.45f,lerpf(ts[j],tn,.7f),.0060f), sp(-w,tn,.0030f)}, .0021f,.006f); }
        }
        // sole: outsole plus a lighter midsole
        std::vector<P2> ft = { {-.026f,-.073f,.030f},{.026f,-.073f,.030f},{.036f,-.02f,.03f},{.034f,.04f,.05f},{.049f,.10f,.05f},{.052f,.14f,.04f},{.033f,.189f,.034f},{-.025f,.194f,.030f},{-.046f,.148f,.04f},{-.047f,.10f,.05f},{-.037f,.04f,.05f},{-.036f,-.02f,.03f} };
        if (i) for (P2& p : ft) p.x = -p.x;
        for (P2& p : ft) { p.x *= .99f; p.y = p.y < 0 ? p.y*1.02f : p.y*1.01f; }
        auto fl = [&](float y, float lift) { return [=](const Vec3& p) { float toe = sst(.11f,.21f,p.y), heel = sst(-.05f,-.08f,p.y); return Vec3(x+p.x, y+p.z+toe*lift+heel*.002f, p.y); }; };
        { With kk; G.warp = fl(.019f,.010f); Paint mid = rubber(Vec3(.40f,.32f,.22f)); G.paint = mid; addExtrude(ft,.0090f,.0035f); }
        { With kk; G.warp = fl(.0065f,.010f); Paint ou = rubber(Vec3(.16f,.13f,.10f));
          G.paint = [=](const S& q, M& m) { ou(q,m); if (q.H < .02f) { float g = fr(q.a/.013f); float gr = sst(.40f,.30f,std::fabs(g-.5f)); m.h -= .0035f*(1-gr); m.ao *= .55f+.45f*gr; m.c = m.c*(.7f+.3f*gr); } };
          for (P2& p : ft) { p.x *= 1.02f; p.y = p.y*1.01f; } addExtrude(ft,.0065f,.0018f); }
        placed(L.wrap(.0f,.195f,.002f), strap(Vec3(.36f,.29f,.2f)), Vec3(0,.018f,.004f), Vec3(.009f,.022f,.002f), .0018f);
        (void)s;
    }
}

// ----------------------------------------------------------------- gloves ---
// Built closed around a bar that runs along local Z at (-sx*.036, -.083).
inline void gloves() {
    for (int i = 0; i < 2; ++i) {
        float s = i ? 1.f : -1.f; With k; G.group = i ? gAR : gAL; G.w = chain({{RIG.lowerarm[i],0,0},{RIG.hand[i],.922f,.022f}},true); G.gstep = .009f;
        Vec3 H = RIG.skel.bindWorldPos[RIG.hand[i]]; Vec3 col(.110f,.106f,.100f); Paint kn = knit(col), lea = suede(Vec3(.135f,.125f,.112f));
        Warp base = frame(H, Vec3(s,0,0), Vec3(0,1,0), Vec3(0,0,1));     // local +x = back of the hand
        G.paint = kn; G.warp = base;
        Loft wr({ {Vec3(0,.085f,0),.041f,.044f,1,0},{Vec3(0,.045f,0),.038f,.041f,1,0},{Vec3(0,.015f,0),.031f,.037f,1,0},{Vec3(.002f,-.02f,.002f),.026f,.040f,.9f,0},{Vec3(.004f,-.055f,.002f),.023f,.046f,.85f,0},{Vec3(.004f,-.085f,.001f),.020f,.047f,.82f,0},{Vec3(0,-.102f,0),.015f,.044f,.82f,0},{Vec3(-.003f,-.110f,0),.005f,.030f,1,0} });
        addLoft(wr,0,1,.006f,nullptr);
        // knuckle guard and back panel
        With kk;
        { With q; Paint pg = polymer(kGear,.62f); G.paint = pg; G.warp = comp(base, atRot(Vec3(.024f,-.088f,.002f),0,kPi*.5f,0));
          for (int j = 0; j < 4; ++j) { With qq; G.warp = comp(base, atRot(Vec3(.0225f-.002f*std::fabs(j-1.5f),-.090f+.003f*std::fabs(j-1.5f),.033f-.0215f*j),0,kPi*.5f,.0f)); addBox(Vec3(.0095f,.014f,.0065f),.006f,63,.002f); }
          G.warp = comp(base, atRot(Vec3(.0255f,-.048f,.002f),0,kPi*.5f,0)); G.paint = edged(lea,Vec3(.3f,.28f,.25f),.004f); addBox(Vec3(.030f,.024f,.005f),.0045f,63,.003f); }
        // wrist closure
        { With q; G.paint = strap(Vec3(.075f,.072f,.068f)); std::vector<Vec3> p,o; for (int a = 0; a < 24; ++a) { float u = a/24.f, t = wr.tOfY(.012f); p.push_back(wr.P(u,t)+wr.N(u,t)*.002f); o.push_back(wr.N(u,t)); } addSweep(p,o,.012f,.002f,true,.008f);
          G.warp = comp(base, atRot(Vec3(.036f,.012f,0),0,kPi*.5f,0)); G.paint = flat(Vec3(.12f,.11f,.10f),.9f); addBox(Vec3(.018f,.009f,.0025f),.002f); }
        // fingers
        float bx = .036f, by = -.083f;
        for (int f = 0; f < 4; ++f) {
            float z = .033f - .0220f*f, rad = f == 3 ? .0092f : .0108f, rr = .027f + (f==1?.002f:0) - (f==3?.003f:0);
            std::vector<Vec3> pts; Vec3 c(-bx+.004f, by-.004f, z);
            // knuckle, then round the bar
            pts.push_back(Vec3(.004f,by-.004f,z*1.0f));
            for (int a = 0; a <= 6; ++a) { float an = lerpf(.35f*kPi*-.5f, -1.42f*kPi, a/6.f) ; float r2 = rr*(a==0?1.12f:1.f); pts.push_back(Vec3(c.x + std::cos(an)*r2, c.y + std::sin(an)*r2, z*(1-.02f*a))); }
            std::vector<LN> dummy; G.warp = base; Paint fp = f < 4 ? kn : lea;
            G.paint = [=](const S& q, M& m) { fp(q,m); float j1 = std::exp(-sq((q.v-.36f)/.035f)) + std::exp(-sq((q.v-.66f)/.035f)); m.h += .0008f*j1*std::sin(q.b*2*kPi/.0035f); if (q.v > .70f) { M l; lea(q,l); m = l; } };
            addCable(pts,rad,.0045f);
            { With q; G.paint = lea; G.warp = comp(base, at(pts.back())); addLathe({{-.0f-rad*.95f,.0005f},{-rad*.75f,rad*.66f},{-rad*.25f,rad*.96f},{rad*.25f,rad*.96f},{rad*.75f,rad*.66f},{rad*.95f,.0005f}},12); }
            { With q; G.paint = lea; G.warp = comp(base, at(pts[0])); addLathe({{-rad*1.0f,.0005f},{-rad*.75f,rad*.7f},{0,rad*1.05f},{rad*.75f,rad*.7f},{rad*1.0f,.0005f}},12); }
        }
        // thumb
        { With q; G.warp = base; G.paint = kn; std::vector<Vec3> t = { Vec3(-.004f,-.022f,.030f), Vec3(-.016f,-.040f,.046f), Vec3(-.034f,-.056f,.050f), Vec3(-.054f,-.068f,.046f), Vec3(-.068f,-.080f,.040f) };
          addCable(t,.0120f,.005f); G.paint = lea; G.warp = comp(base, at(t.back())); float rad = .0120f; addLathe({{-rad*.95f,.0005f},{-rad*.75f,rad*.66f},{-rad*.25f,rad*.96f},{rad*.25f,rad*.96f},{rad*.75f,rad*.66f},{rad*.95f,.0005f}},12);
          G.warp = comp(base, at(t[0])); rad = .0135f; addLathe({{-rad*1.0f,.0005f},{-rad*.75f,rad*.7f},{0,rad*1.05f},{rad*.75f,rad*.7f},{rad*1.0f,.0005f}},12); }
    }
}

// ---------------------------------------------------------- plate carrier ---
inline void carrier() {
    With k; G.group = gT; G.w = rigid(RIG.chest); Vec3 col = cRanger;
    // bags: wide at the ribs, cut away for the rifle stock at the top
    for (int back = 0; back < 2; ++back) {
        Warp w0 = LTorso.wrap(back ? .0f : .5f, 1.315f, .002f);
        Warp w = [=](const Vec3& p) { float c = sst(.045f,.165f,p.y); return w0(Vec3(p.x*(1-.36f*c), p.y, p.z)); };
        Paint bag = withMolle(nylon(col), col*1.12f, .012f, back ? 5.f : 2.f);
        if (back) { Paint b0 = bag; bag = [=](const S& q, M& m) { b0(q,m); }; }
        placed(w, bag, Vec3(0,0,.018f), Vec3(.142f,.160f,.021f), .017f, 63-32, .008f);
        if (back) { // hydration carrier, drag handle
            placed(w, withMolle(nylon(col*.96f), col*1.08f, .03f, 3), Vec3(0,-.020f,.052f), Vec3(.085f,.110f,.020f), .016f, 63-32, .012f);
            placed(w, strap(col*.8f), Vec3(0,.140f,.046f), Vec3(.050f,.011f,.005f), .004f);
            Paint pt = [=](const S& q, M& m) { nylon(Vec3(.10f,.10f,.095f),0)(q,m); float sz = q.H*.5f; const char* t = "KV-07"; float tw = pixTextW(t,sz); if (q.W > .05f && q.H > .012f && pixText(t,q.a-(q.W-tw)*.5f,q.b-(q.H-sz)*.5f,sz) > .5f) { m.c = Vec3(.80f,.75f,.62f); m.h += .0004f; } };
            placed(w, pt, Vec3(0,.050f,.085f), Vec3(.055f,.016f,.002f), .0015f);
        }
    }
    for (int i = 0; i < 2; ++i) {   // shoulder straps with pads
        float s = i ? 1.f : -1.f; With q; G.paint = strap(col*.92f);
        std::vector<Vec3> p = { Vec3(s*.086f,1.425f,.150f), Vec3(s*.092f,1.470f,.120f), Vec3(s*.098f,1.510f,.070f), Vec3(s*.100f,1.527f,.010f), Vec3(s*.098f,1.512f,-.060f), Vec3(s*.092f,1.470f,-.110f), Vec3(s*.086f,1.425f,-.140f) };
        std::vector<Vec3> o = { Vec3(0,.3f,1), Vec3(s*.05f,.6f,.8f), Vec3(s*.15f,.9f,.4f), Vec3(s*.2f,1,0), Vec3(s*.15f,.9f,-.4f), Vec3(s*.05f,.6f,-.8f), Vec3(0,.3f,-1) }; for (Vec3& v : o) v = normalize(v);
        addSweep(p,o,.024f,.004f,false,.010f,.0035f);
        std::vector<Vec3> p2(p.begin()+1,p.end()-1), o2(o.begin()+1,o.end()-1); for (size_t j = 0; j < p2.size(); ++j) p2[j] = p2[j]+o2[j]*.006f;
        G.paint = nylon(col); addSweep(p2,o2,.031f,.0085f,false,.009f,.008f);
        Warp bw = frame(p[0]+Vec3(0,.018f,.006f), Vec3(-1,0,0), normalize(Vec3(0,1,-.5f)), normalize(Vec3(0,.5f,1))); buckle(bw, Vec3(0,0,.002f), .026f, .014f);
    }
    { // cummerbund
        With q; G.w = wTorso(); Loft L = LTorso; float ta = L.tOfY(1.145f), tb = L.tOfY(1.300f); Paint cb = withMolle(nylon(col*.97f), col*1.10f, .010f, 3);
        G.paint = cb; addLoft(L,ta,tb,.012f,[](float,float v) { return .004f + .010f*std::pow(saturate(1-sq(2*v-1)),.35f); },.004f);
    }
    // front: three open rifle pouches with magazines, bungee tabs
    Warp f0 = LTorso.wrap(.5f,1.23f,.030f);
    G.w = rigid(RIG.chest); G.w = wTorso();
    for (int j = -1; j <= 1; ++j) {
        Vec3 c(j*.084f,-.015f,.030f); Paint pn = nylon(col*1.03f);
        placed(f0, withMolle(pn, col*1.12f, .020f, 1), c, Vec3(.0395f,.066f,.019f), .010f, 63-32, .004f);
        Paint mg = polymer(j == 0 ? Vec3(.30f,.25f,.18f) : Vec3(.075f,.074f,.072f),.60f);
        magBody(f0, c + Vec3(-.0f,.050f,.004f), .031f, .0115f, .052f, mg);
        placed(f0, strap(Vec3(.06f,.06f,.06f)), c + Vec3(0,.072f,.021f), Vec3(.0045f,.030f,.0018f), .0015f);
        placed(f0, polymer(cOrange,.55f,.2f), c + Vec3(0,.108f,.018f), Vec3(.0075f,.014f,.0035f), .003f);
    }
    // admin panel above the magazines
    Warp f1 = LTorso.wrap(.5f,1.385f,.035f);
    placed(f1, nylon(col*1.02f), Vec3(0,-.012f,.012f), Vec3(.082f,.034f,.012f), .009f, 63-32, .004f);
    Paint velc = [=](const S& q, M& m) { m.c = col*.85f*(1+.25f*noise(q.P*1300.f)); m.r = .97f; m.h = .0004f*noise(q.P*1300.f); };
    placed(f1, velc, Vec3(-.030f,-.012f,.027f), Vec3(.045f,.024f,.0015f), .0012f);
    Paint nm = [=](const S& q, M& m) { nylon(Vec3(.085f,.085f,.080f),0)(q,m); float sz = q.H*.5f; const char* t = "NORD-4"; float tw = pixTextW(t,sz); if (q.W > .05f && q.H > .012f && pixText(t,q.a-(q.W-tw)*.5f,q.b-(q.H-sz)*.5f,sz) > .5f) { m.c = Vec3(.80f,.75f,.62f); m.h += .0004f; } };
    { With dq; G.dens = 2.2f; placed(f1, nm, Vec3(-.030f,-.004f,.0295f), Vec3(.040f,.0115f,.0015f), .0012f, 31); }
    Paint bar = [=](const S& q, M& m) { m.c = fr((q.a+q.b)/.010f) < .5f ? cOrange*.9f : Vec3(.07f,.07f,.07f); m.r = .85f; };
    placed(f1, bar, Vec3(-.030f,-.028f,.0295f), Vec3(.040f,.0055f,.0013f), .0010f);
    // chemlights, shears, marker
    for (int j = 0; j < 2; ++j) { With q; G.paint = flat(j ? Vec3(.75f,.28f,.05f) : Vec3(.20f,.42f,.16f),.25f); G.warp = comp(f1, atRot(Vec3(.036f+.017f*j,-.030f,.028f),-kPi*.5f,0,0)); addLathe({{0,.0005f},{0,.006f},{.058f,.006f},{.062f,.004f},{.066f,.004f},{.066f,.0005f}},14); }
    // radio on the left side (viewer's right), antenna, PTT and lead
    Warp rd = LTorso.wrap(.865f,1.30f,.030f);
    pouch(rd, col, Vec3(0,-.01f,.026f), Vec3(.036f,.072f,.024f), 0, false);
    placed(rd, polymer(kGear,.55f), Vec3(0,.085f,.026f), Vec3(.029f,.032f,.017f), .005f);
    { With q; G.paint = polymer(kGear,.5f); for (float dx : {-.016f,.010f}) { G.warp = comp(rd, atRot(Vec3(dx,.117f,.026f),-kPi*.5f,0,0)); addLathe({{0,.0085f},{.012f,.0085f},{.014f,.007f},{.014f,.0005f}},14); }
      Vec3 b = rd(Vec3(-.016f,.128f,.026f)); Vec3 d = normalize(Vec3(-.14f,1,-.06f)); G.paint = rubber(Vec3(.05f,.05f,.05f)); G.warp = nullptr; addCable({b,b+d*.05f,b+d*.11f,b+d*.18f},.0048f,.02f); addCable({b+d*.17f,b+d*.21f,b+d*.25f},.0030f,.02f); }
    Vec3 ptt = f1(Vec3(.075f,.046f,.020f));
    placed(f1, polymer(kGear,.5f), Vec3(.075f,.046f,.012f), Vec3(.016f,.022f,.010f), .006f);
    placed(f1, polymer(cOrange,.45f,.1f), Vec3(.075f,.050f,.023f), Vec3(.008f,.008f,.003f), .0025f);
    { With q; G.paint = rubber(Vec3(.05f,.05f,.05f)); Vec3 a = rd(Vec3(.008f,.118f,.030f)); addCable({a, a+Vec3(.005f,.03f,.0f), Vec3(-.118f,1.500f,-.075f), Vec3(-.124f,1.536f,-.030f), Vec3(-.125f,1.545f,.020f), Vec3(-.120f,1.530f,.070f), Vec3(-.106f,1.492f,.128f), ptt+Vec3(-.006f,.046f,.012f), ptt+Vec3(-.003f,.030f,.004f), ptt+Vec3(-.003f,.018f,-.002f)},.0026f,.006f);
      addCable({ptt+Vec3(.006f,.016f,-.002f), ptt+Vec3(.007f,.032f,.005f), ptt+Vec3(.004f,.056f,.012f), Vec3(-.096f,1.503f,.122f), Vec3(-.108f,1.540f,.090f), Vec3(-.114f,1.585f,.050f), Vec3(-.112f,1.645f,.015f)},.0028f,.008f); }
    // right side: frag pouch and tourniquet
    Warp rs = LTorso.wrap(.315f,1.24f,.020f);
    pouch(rs, col, Vec3(0,-.005f,.028f), Vec3(.034f,.055f,.026f), .040f, true);
}

// -------------------------------------------------------- belt and holster ---
inline void belt() {
    With k; G.group = gT; G.w = rigid(RIG.pelvis); Vec3 col = cRanger*.95f; const Loft& L = LTorso;
    { With q; float ta = L.tOfY(.972f), tb = L.tOfY(1.030f); Paint b = nylon(col); G.paint = [=](const S& s, M& m) { b(s,m); float f = s.v; if (f > .30f && f < .70f) { float rib = std::sin(s.a*2*kPi/.0020f); m.h += .0016f; m.c = Vec3(.065f,.065f,.064f)*(1+.12f*rib); m.h += .0001f*rib; } };
      addLoft(L,ta,tb,.010f,[](float,float v) { return .010f*std::pow(saturate(1-sq(2*v-1)),.3f); },.006f); }
    Warp f = L.wrap(.5f,1.001f,.016f); buckle(f, Vec3(0,0,.004f), .030f, .021f); placed(f, steel(Vec3(.22f,.22f,.22f),.4f), Vec3(0,0,.0105f), Vec3(.011f,.011f,.002f), .0015f);
    { Warp w = L.wrap(.585f,.99f,.016f); for (int j = 0; j < 2; ++j) { Vec3 c(-.002f+j*.046f,-.012f,.018f); placed(w, polymer(kGear,.6f), c, Vec3(.0195f,.046f,.015f), .006f); magBody(w, c+Vec3(0,.030f,0), .0135f,.0095f,.034f, gunmetal(Vec3(.16f,.16f,.165f),.45f)); } }
    { Warp w = L.wrap(.405f,.985f,.016f); pouch(w, col, Vec3(0,-.012f,.022f), Vec3(.042f,.048f,.021f), .036f, true); }
    { Warp w = L.wrap(.84f,.98f,.016f); pouch(w, col, Vec3(0,-.010f,.028f), Vec3(.055f,.056f,.027f), .045f, true);
      Paint cr = [=](const S& q, M& m) { nylon(Vec3(.10f,.10f,.095f),0)(q,m); float x = std::fabs(q.u-.5f), y = std::fabs(q.v-.5f); if ((x < .14f && y < .40f) || (y < .14f && x < .40f)) { m.c = Vec3(.62f,.12f,.09f); m.h += .0004f; } }; placed(w, cr, Vec3(0,-.022f,.0605f), Vec3(.016f,.016f,.0015f), .0012f); }
    { Warp w = L.wrap(.02f,.985f,.016f); pouch(w, col*.97f, Vec3(0,-.008f,.030f), Vec3(.070f,.050f,.028f), .040f, true); }
    { Warp w = L.wrap(.17f,.975f,.016f); pouch(w, col, Vec3(0,-.02f,.026f), Vec3(.044f,.070f,.024f), .036f, true); }
    // drop holster on the right thigh
    With q; G.group = gLR; G.w = chain({{RIG.pelvis,0,0},{RIG.thigh[1],.93f,.06f}},true);
    const Loft& R = LLeg[1]; Warp w = R.wrap(.275f,.80f,.004f);
    placed(w, nylon(col), Vec3(.002f,.015f,.006f), Vec3(.060f,.072f,.006f), .005f, 63-32, .002f);
    placed(w, strap(col*.85f), Vec3(0,.135f,.010f), Vec3(.018f,.070f,.0025f), .002f);
    ringStrap(R,.835f,.008f,.015f,.0025f,strap(col*.85f)); ringStrap(R,.755f,.008f,.015f,.0025f,strap(col*.85f));
    buckle(R.wrap(.48f,.835f,.010f), Vec3(0,0,0), .022f, .016f); buckle(R.wrap(.48f,.755f,.010f), Vec3(0,0,0), .022f, .016f);
    Warp hw0 = comp(w, atRot(Vec3(.004f,.012f,.030f),0,0,-.12f)); Warp hw = [=](const Vec3& p) { return hw0(Vec3(-p.x,p.y,p.z)); };
    { With h; G.paint = polymer(kGear,.60f,.3f); std::vector<P2> hp = { {-.026f,.055f,.006f},{.030f,.055f,.006f},{.030f,.010f,.010f},{.020f,-.015f,.015f},{.019f,-.105f,.010f},{-.022f,-.105f,.010f},{-.026f,-.02f,.02f} }; G.warp = hw; addExtrude(hp,.0185f,.007f);
      for (int j = 0; j < 3; ++j) { With h2; G.paint = steel(Vec3(.25f,.25f,.25f),.4f); G.warp = comp(hw, at(Vec3(j==0?-.015f:.012f, j==0?.04f:(j==1?.03f:-.085f), .0180f))); addLathe({{0,.0042f},{.0015f,.004f},{.0018f,.0020f},{.0008f,.0018f},{.0008f,.0003f}},10); }
      G.paint = gunmetal(Vec3(.15f,.15f,.155f),.42f); G.warp = comp(hw, at(Vec3(.000f,.066f,0))); addBox(Vec3(.0245f,.016f,.0125f),.004f);
      std::vector<P2> gp = { {.000f,.052f,.004f},{.028f,.052f,.006f},{.052f,.075f,.008f},{.094f,.118f,.006f},{.066f,.145f,.006f},{.022f,.090f,.012f},{.004f,.084f,.004f} };
      Paint gpA = polymer(Vec3(.06f,.06f,.06f),.7f); G.paint = [=](const S& s2, M& m) { gpA(s2,m); float g = std::max(0.f,std::sin(s2.a*2*kPi/.0026f))*std::max(0.f,std::sin(s2.b*2*kPi/.0026f)); m.h += .0006f*g; m.c = m.c*(1+.2f*g); }; G.warp = hw; addExtrude(gp,.0150f,.006f); }
    { With h; G.paint = strap(Vec3(.07f,.07f,.07f)); Vec3 a = hw(Vec3(.0f,.02f,.020f)), b = hw(Vec3(.028f,.085f,.022f)), c = hw(Vec3(.03f,.092f,-.018f)); Vec3 o = normalize(hw(Vec3(0,0,1))-hw(Vec3(0,0,0))); addSweep({a,lerp(a,b,.6f)+o*.004f,b,c},{o,o,normalize(o+Vec3(0,1,0)),Vec3(0,1,0)},.010f,.0016f,false,.008f); }
}

// ------------------------------------------------------------------ scarf ---
inline void scarf() {
    With k; G.group = gT; G.w = wNeck();
    struct R { float y, rx, rz, cz, mr, tx, tz; }; R rs[] = { {1.512f,.108f,.104f,.010f,.036f,.10f,.03f},{1.540f,.094f,.098f,.014f,.033f,.16f,-.05f},{1.562f,.082f,.092f,.018f,.027f,.20f,.06f},{1.500f,.088f,.112f,.030f,.032f,.34f,-.10f} };
    int id = 0;
    for (R& r : rs) {
        float sd = 13.f*++id; R q = r;
        Surf b = [=](float u, float v) {
            float a = 2*kPi*u, c = 2*kPi*v; float mr = q.mr*(1 + .22f*std::sin(a*2+sd) + .12f*std::sin(a*3-sd*2));
            Vec3 d(std::sin(a),0,-std::cos(a)); float y = q.y - q.tx*.11f*(-std::cos(a)) + q.tz*.06f*std::sin(a) + .006f*std::sin(a*3+sd);
            Vec3 ctr(d.x*q.rx, y, d.z*q.rz + q.cz); Vec3 up(0,1,0); Vec3 out = normalize(d + up*.15f);
            return ctr + out*(std::cos(c)*mr*.80f) + up*(std::sin(c)*mr*.95f);
        };
        Disp dsp = [=](float u, float v) {
            float a = 2*kPi*u, c = 2*kPi*v; Vec3 P = b(u,v); float tw = c*3 + a*(3+id%2) + 3.0f*fbm(P*13.f+Vec3(sd,0,0),3);
            float f = std::pow(.5f+.5f*std::sin(tw),1.5f)-.4f; float g = std::pow(.5f+.5f*std::sin(c*5 - a*2 + 4*fbm(P*19.f+Vec3(0,sd,0),2)),1.6f)-.38f; return .0085f*f + .0045f*g + .0025f*noise(P*45.f);
        };
        G.paint = scarfP(2*kPi*(q.rx+q.rz)*.5f/.030f, 2*kPi*q.mr/.030f);
        addGrid(110,34,2*kPi*(q.rx+q.rz)*.5f,2*kPi*q.mr,true,b,dsp,1);
        // settle the side: outward from the ring centre
        Piece& P = PCS.back(); float o = 0; for (size_t i = 0; i < P.v.size(); i += 37) { Vec3 d = P.v[i].p - Vec3(0,q.y,q.cz); Vec3 c0 = normalizeSafe(Vec3(d.x,0,d.z),Vec3(0,0,1)); float vv = P.v[i].v; Vec3 out = normalize(c0+Vec3(0,.15f,0)); o += dot(P.v[i].n, out*std::cos(2*kPi*vv) + Vec3(0,std::sin(2*kPi*vv),0)); }
        if (o < 0) flipPiece(P);
    }
    // bib: hangs over the top of the carrier, gathered to a point
    { With q; G.w = wNeck(); G.paint = scarfP(.26f/.030f,.17f/.030f);
      for (int side = 0; side < 2; ++side) {
        Surf b = [=](float u, float v) { float x = (u-.5f)*2, wd = lerpf(.112f,.030f,std::pow(v,1.1f)); float y = 1.535f - .135f*v - .018f*(1-x*x)*(1-v)*0; float z = .118f + .052f*std::sin(v*1.75f) - .075f*x*x*(1-.55f*v); return Vec3(x*wd, y, z - side*.006f); };
        Disp d = [=](float u, float v) { float x = (u-.5f)*2; Vec3 P = b(u,v); float ph = x*(7-2.5f*v) + 2.4f*fbm(P*12.f,3); float e = sst(0,.10f,u)*sst(1,.90f,u); return ((.5f+.5f*std::sin(ph*1.9f))*.011f + .004f*foldWave(P,Vec3(x*.8f,1,0),.028f,3))*(.35f+.65f*e)*(side ? -1.f : 1.f); };
        addGrid(44,30,.25f,.17f,false,b,d,1); faceOutward(Vec3(0,0,side ? -1.f : 1.f));
      }
    }
}

// ------------------------------------------------------------------- head ---
inline void head() {
    With k; G.group = gH; G.w = wNeck(); G.dens = 1.5f;
    { With q; Paint kn = knit(Vec3(.135f,.128f,.118f),.0024f); G.paint = kn; const Loft& L = LHead; addLoft(L,0,1,.008f,[&](float u, float t) { Vec3 P = L.P(u,t); return .0022f*foldWave(P,Vec3(0,1,.2f),.022f,8)*sst(1.66f,1.58f,P.y); }); }
    G.w = rigid(RIG.head);
    // ---- half mask ----
    Warp m0 = LHead.wrap(.5f,1.628f,.002f);
    auto sculpt = [=](const Vec3& p) { float ax = std::fabs(p.x); float nose = std::exp(-sq(p.x/.016f))*sst(-.02f,.036f,p.y)*.022f; float mouth = std::exp(-sq(p.x/.036f))*std::exp(-sq((p.y+.012f)/.026f))*.013f; float jaw = std::exp(-sq((ax-.052f)/.018f))*.004f; return nose+mouth+jaw; };
    Warp mw = [=](const Vec3& p) { float cut = sst(.0f,.10f,std::fabs(p.x)); float y = p.y*(1-.30f*cut) + .012f*cut; float kz = sst(-.004f,.006f,p.z); return m0(Vec3(p.x,y,p.z + sculpt(p)*kz)); };
    Paint mp = polymer(Vec3(.112f,.112f,.114f),.52f,.15f);
    Paint mask = [=](const S& q, M& m) {
        mp(q,m); if (q.W < .05f || q.H < .05f) return; float x = q.a-q.W*.5f, y = q.b-q.H*.5f, ax = std::fabs(x);
        float g = std::fabs(ax - (.030f + .25f*(y+.02f))); float gr = 1-sst(.0012f,.0024f,g); m.h -= .0016f*gr; m.ao *= 1-.5f*gr;
        if (ax > .010f && ax < .030f && y > -.030f && y < .006f) { float r = fr((y+.03f)/.0082f + ax*8); float sl = (1-sst(.18f,.30f,std::fabs(r-.5f))); m.h -= .0030f*sl; m.ao *= 1-.8f*sl; m.c = m.c*(1-.6f*sl); }
        if (ax > .055f && ax < .090f && y > -.024f && y < .020f) { float hx = fr(x/.0085f + (std::fmod(std::floor(y/.0075f),2.f))*.5f)-.5f, hy = fr(y/.0075f)-.5f; float d = std::sqrt(hx*hx+hy*hy); float hole = 1-sst(.26f,.36f,d); m.h -= .0025f*hole; m.ao *= 1-.8f*hole; m.c = m.c*(1-.65f*hole); }
        float sc = std::min(std::fabs(ax-.047f),1.f); float d2 = std::sqrt(sq(sc)+sq(y-.024f)); if (d2 < .0030f) { m.c = Vec3(.30f,.30f,.30f); m.m = 1; m.r = .35f; m.h += .0008f; }
    };
    { With q; G.gstep = .0055f; placed(mw, mask, Vec3(0,0,.006f), Vec3(.106f,.047f,.0060f), .0055f, 63-32); }
    placed(mw, polymer(Vec3(.05f,.05f,.052f),.5f,.1f), Vec3(0,-.014f,.017f), Vec3(.013f,.013f,.0075f), .005f);
    { With q; G.paint = polymer(kGear,.45f,.1f); for (float sx : {-1.f,1.f}) { G.warp = comp(mw, atRot(Vec3(sx*.058f,-.020f,.012f),0,sx*.35f,0)); addLathe({{-.004f,.0185f},{.010f,.0185f},{.014f,.0165f},{.014f,.0125f},{.011f,.0115f},{.011f,.0005f}},24);
        With qq; G.paint = polymer(cOrange*.9f,.5f,.1f); G.warp = comp(mw, atRot(Vec3(sx*.058f,-.020f,.012f),0,sx*.35f,0)); addLathe({{.0110f,.0105f},{.0128f,.0100f},{.0128f,.0075f},{.0115f,.0070f}},24); } }
    // ---- goggles ----
    Warp g0 = LHead.wrap(.5f,1.697f,.004f);
    { With q; G.gstep = .006f; std::vector<Vec3> p,o; int n = 40; Paint fr0 = polymer(Vec3(.105f,.105f,.105f),.55f,.2f);
      auto rr = [](float t, float& x, float& y) { float a = 2*kPi*t; float c = std::cos(a), s = std::sin(a); x = .083f*signf(c)*std::pow(std::fabs(c),.55f); y = .0345f*signf(s)*std::pow(std::fabs(s),.60f); y -= .010f*std::exp(-sq(x/.018f))*(y < 0 ? -1.2f : 0.f); y += .004f*(1-sq(x/.083f)); };
      for (int i = 0; i < n; ++i) { float x,y; rr(i/(float)n,x,y); p.push_back(g0(Vec3(x,y,.017f))); Vec3 in = g0(Vec3(0,0,.017f)); Vec3 nz = normalize(g0(Vec3(x,y,.018f))-g0(Vec3(x,y,.016f))); o.push_back(normalize(nz + normalize(p.back()-in)*.4f)); }
      G.paint = fr0; addSweep(p,o,.0065f,.0135f,true,.005f,.004f);
      Surf L = [=](float u, float v) { float r = v, x,y; rr(u,x,y); float b = .012f*(1-r*r); return g0(Vec3(x*r*1.0f,y*r,.019f+b)); };
      With qq; Paint gl = glass(Vec3(.95f,.42f,.06f),Vec3(.42f,.07f,.02f)); G.paint = [=](const S& s2, M& m) { m.c = lerp(Vec3(1.f,.72f,.26f),Vec3(.80f,.34f,.10f),sst(1.665f,1.725f,s2.P.y)); m.c = lerp(m.c, Vec3(.55f,.22f,.30f), .45f*sst(.035f,.085f,std::fabs(s2.P.x))); m.m = .95f; m.r = .06f+.05f*saturate(fbm(s2.P*60.f,3)+.15f); };
      addGrid(48,10,.21f,.045f,true,L,nullptr,1); faceOutward(Vec3(0,0,1));
      for (int j = 0; j < 5; ++j) placed(g0, polymer(Vec3(.05f,.05f,.05f),.6f,.1f), Vec3((j-2)*.026f,.0415f,.016f), Vec3(.0085f,.0030f,.007f), .0025f); }
    // ---- helmet ----
    Vec3 hc(0,1.722f,-.002f); float RX = .121f, RY = .118f, RZ = .146f;
    auto rimY = [](float u) { float a = std::fabs(fr(u+.5f)-.5f)*2;   // 0 back .. 1 front
        float side = std::exp(-sq((a-.46f)/.20f)); float y = lerpf(1.655f,1.752f,sst(.10f,.95f,a)); y = lerpf(y,1.752f,side*.95f); return y; };
    Surf hs = [=](float u, float v) {
        float a = 2*kPi*u; float dz = -std::cos(a), dx = std::sin(a); float cm = clampf((rimY(u)-hc.y)/RY,-.95f,.95f); float ph = v*std::acos(cm);
        float sp = std::sin(ph), cp = std::cos(ph); float sq1 = 1 + .025f*sq(std::sin(2*a))*sp; return hc + Vec3(dx*RX*sp*sq1, RY*cp, dz*RZ*sp*sq1);
    };
    auto hN = [=](float u, float v) { float e = .004f; Vec3 n = cross(hs(u+e,v)-hs(u-e,v), hs(u,std::min(1.f,v+e))-hs(u,std::max(0.f,v-e))); n = normalizeSafe(n,Vec3(0,1,0)); if (dot(n,hs(u,v)-hc) < 0) n = n*-1.f; return n; };
    auto onH = [=](float u, float v, float yscale) { return [=](const Vec3& p) { float vv = v - p.y*yscale; float rr2 = std::max(.02f, std::sin(vv*1.7f)*.133f); float uu = u + p.x/(2*kPi*rr2); return hs(fr(uu),saturate(vv)) + hN(fr(uu),clampf(vv,.02f,.98f))*p.z; }; };
    { With q; Paint cv = camo(61,.004f,.2f);
      G.paint = [=](const S& s2, M& m) { cv(s2,m); float a = s2.u; for (float sx : {.08f,.42f,.58f,.92f}) { float d = (a-sx)*s2.W*std::sin(std::min(1.f,s2.v+.05f)*1.55f); if (std::fabs(d) < .02f) { seam(d,m,.0009f); stitch(d-.004f,s2.b,m,cThread); stitch(d+.004f,s2.b,m,cThread); } }
          float e = (1-s2.v)*s2.H; stitch(e-.010f,s2.a,m,cThread);  };
      Surf hx = [=](float u, float v) { if (v < .93f) return hs(u,v/.93f*1.0f); float k2 = (v-.93f)/.07f; return hs(u,1) - hN(u,.98f)*(.011f*k2) + Vec3(0,-.003f*std::sin(k2*kPi),0); };
      Disp dp = [=](float u, float v) { Vec3 P = hs(u,v); return v < .9f ? .0016f*foldWave(P,Vec3(.5f,1,.4f),.05f,21)*sst(.9f,.75f,v) : 0.f; };
      addGrid(88,40,2*kPi*.13f,.215f,true,hx,dp,1); faceAwayFrom(hc);
      { With ql; G.paint = flat(Vec3(.10f,.098f,.09f),.95f); Surf in = [=](float u, float v) { return hs(u,v) - hN(u,clampf(v,.02f,.98f))*.0105f; }; addGrid(40,14,2*kPi*.12f*.4f,.2f*.4f,true,in,nullptr,1); faceToward(hc);
        placed(LHead.wrap(0.f,1.690f,.002f), nylon(Vec3(.12f,.118f,.11f),0), Vec3(0,0,.014f), Vec3(.062f,.040f,.016f), .012f, 63-32, .004f); }
      // edge trim
      std::vector<Vec3> p,o; for (int i = 0; i < 64; ++i) { float u = i/64.f; Vec3 n = hN(u,.98f); p.push_back(hs(u,1)-n*.004f+Vec3(0,-.001f,0)); o.push_back(normalize(n-Vec3(0,.2f,0))); } G.paint = rubber(Vec3(.085f,.080f,.070f)); addSweep(p,o,.0045f,.0078f,true,.008f,.004f);
    }
    Paint vel = [=](const S& q, M& m) { m.c = Vec3(.36f,.31f,.225f)*(1+.25f*noise(q.P*1300.f)); m.r = .97f; m.h = .0004f*noise(q.P*1300.f); float e = std::min(std::min(q.a,q.W-q.a),std::min(q.b,q.H-q.b)); stitch(e-.003f,q.a+q.b,m,cThread); };
    placed(onH(0.f,.60f,5.2f), vel, Vec3(0,0,.0012f), Vec3(.045f,.030f,.0016f), .0012f);
    for (float uu : {.16f,.84f}) placed(onH(uu,.45f,5.2f), vel, Vec3(0,0,.0012f), Vec3(.036f,.024f,.0016f), .0012f);
    // shroud and lamp at the brow
    Warp sh = onH(.5f,.80f,5.2f);
    placed(sh, polymer(kGear,.5f), Vec3(0,.004f,.005f), Vec3(.026f,.028f,.0055f), .004f);
    placed(sh, gunmetal(Vec3(.15f,.15f,.155f),.45f), Vec3(0,.002f,.0125f), Vec3(.015f,.019f,.005f), .003f);
    placed(sh, polymer(Vec3(.03f,.03f,.03f),.6f,0), Vec3(0,.002f,.0170f), Vec3(.0085f,.012f,.002f), .001f);
    for (float sx : {-1.f,1.f}) { With q; G.paint = steel(Vec3(.22f,.22f,.22f),.4f); G.warp = comp(sh, at(Vec3(sx*.020f,.024f,.0105f))); addLathe({{0,.0035f},{.0012f,.0033f},{.0013f,.0005f}},10); }
    // side rails
    for (int i = 0; i < 2; ++i) {
        float uc = i ? .25f : .75f; Warp r = onH(uc,.83f,5.0f); Paint rp = polymer(kGear,.52f,.3f);
        placed(r, rp, Vec3(0,.006f,.0055f), Vec3(.082f,.0125f,.0060f), .0035f);
        placed(r, polymer(kGear*.6f,.6f,.1f), Vec3(0,.006f,.0105f), Vec3(.066f,.0048f,.0025f), .0012f);
        for (int j = 0; j < 7; ++j) placed(r, rp, Vec3(-.060f+.020f*j,.006f,.0120f), Vec3(.0042f,.0110f,.0030f), .0012f);
        for (float bx : {-.074f,.074f}) { With q; G.paint = steel(Vec3(.25f,.25f,.25f),.4f); G.warp = comp(r, at(Vec3(bx,.006f,.0112f))); addLathe({{0,.0040f},{.0012f,.0038f},{.0013f,.0005f}},10); }
        placed(onH(uc,.74f,5.f), strap(Vec3(.07f,.07f,.07f)), Vec3((i?1.f:-1.f)*.035f,.004f,.0030f), Vec3(.022f,.0075f,.0025f), .002f);
        placed(onH(uc,.72f,5.f), polymer(cOrange,.5f,.1f), Vec3((i?1.f:-1.f)*.006f,.006f,.0045f), Vec3(.013f,.0030f,.0022f), .0015f);
        // headset
        With q; float s = i ? 1.f : -1.f; Vec3 ec(s*.104f,1.688f,-.006f); Warp e = frame(ec, Vec3(0,0,-s), Vec3(0,1,0), Vec3(s,0,0));
        placed(e, rubber(Vec3(.05f,.05f,.05f)), Vec3(0,0,-.010f), Vec3(.033f,.041f,.014f), .012f, 63-32);
        Paint cup0 = polymer(Vec3(.075f,.074f,.070f),.50f,.2f); Paint cup = [=](const S& q2, M& m) { cup0(q2,m); if (q2.W > .05f && q2.H > .05f) { float x = std::fabs(q2.u-.5f)*q2.W, y = std::fabs(q2.v-.5f)*q2.H; float d = std::max(x-.019f,y-.026f); float g = 1-sst(.0010f,.0020f,std::fabs(d)); m.h -= .0014f*g; m.ao *= 1-.5f*g; } };
        placed(e, cup, Vec3(0,0,.009f), Vec3(.0285f,.0365f,.0135f), .009f, 63-32, .004f);
        placed(e, polymer(kGear,.45f,.1f), Vec3(0,.004f,.026f), Vec3(.016f,.022f,.0035f), .003f);
        placed(e, polymer(cOrange,.5f,.1f), Vec3(0,-.005f,.0292f), Vec3(.0105f,.0026f,.0014f), .001f);
        for (float by : {.010f,.018f}) { With q2; G.paint = polymer(kGear,.5f,.1f); G.warp = comp(e, at(Vec3(0,by,.029f))); addLathe({{0,.0045f},{.002f,.0043f},{.0022f,.0005f}},12); }
        placed(e, gunmetal(Vec3(.18f,.18f,.18f),.45f), Vec3(0,.050f,.006f), Vec3(.0065f,.020f,.0030f), .002f);
        placed(e, polymer(kGear,.5f,.2f), Vec3(0,.066f,.008f), Vec3(.014f,.010f,.008f), .004f);
        { With q2; G.paint = rubber(Vec3(.045f,.045f,.045f)); Vec3 a = ec+Vec3(s*.010f,-.036f,-.004f); addCable({a, a+Vec3(0,-.03f,-.01f), a+Vec3(-s*.015f,-.07f,-.02f), a+Vec3(-s*.03f,-.11f,-.015f)},.0030f,.01f); }
        // chin strap
        std::vector<Vec3> p,o; float uu = i ? .30f : .70f; Vec3 p0 = hs(uu,.99f)-hN(uu,.98f)*.010f; float us[5] = { i?.33f:.67f, i?.36f:.64f, i?.40f:.60f, i?.45f:.55f, .5f }; float ys[5] = { 1.665f,1.625f,1.592f,1.578f,1.572f };
        p.push_back(p0); o.push_back(Vec3(s,0,.3f)); for (int j = 0; j < 5; ++j) { float t = LHead.tOfY(ys[j]); Vec3 n = LHead.N(us[j],t); p.push_back(LHead.P(us[j],t)+n*(.0165f)); o.push_back(n); } for (Vec3& v : o) v = normalize(v);
        G.paint = strap(Vec3(.085f,.080f,.070f)); addSweep(p,o,.0085f,.0015f,false,.008f);
        // goggle strap along the helmet flank
        std::vector<Vec3> gp,go; float ust0[6] = { i?.40f:.60f, i?.35f:.65f, i?.28f:.72f, i?.18f:.82f, i?.09f:.91f, 0.f }; (void)ust0; { Vec3 e0 = r(Vec3((i?1.f:-1.f)*.080f,.004f,.0105f)), e1 = r(Vec3((i?1.f:-1.f)*.066f,.005f,.0150f)); Vec3 nn = normalize(e1-hc); Vec3 ga0 = g0(Vec3((i?-1.f:1.f)*.086f,.004f,.016f)); gp.push_back(lerp(ga0,e0,.55f)+Vec3(s*.006f,0,.002f)); gp.push_back(e0+nn*.002f); gp.push_back(e1+nn*.001f); for (int j = 0; j < 3; ++j) go.push_back(normalize(Vec3(s,.15f,.25f))); }
        Vec3 ga = g0(Vec3((i?-1.f:1.f)*.084f,.003f,.014f)); gp.insert(gp.begin(), ga); go.insert(go.begin(), normalize(Vec3(s,0,.35f)));
        G.paint = strap(Vec3(.060f,.058f,.056f)); addSweep(gp,go,.0105f,.0018f,false,.006f);
    }
    // boom mic on the left
    { With q; G.paint = rubber(Vec3(.05f,.05f,.05f)); Vec3 a(-.112f,1.668f,.012f); addCable({a, Vec3(-.112f,1.640f,.050f), Vec3(-.098f,1.618f,.090f), Vec3(-.066f,1.606f,.122f), Vec3(-.040f,1.604f,.136f)},.0026f,.008f);
      G.paint = rubber(Vec3(.035f,.035f,.035f)); G.warp = atRot(Vec3(-.046f,1.604f,.134f),0,1.1f,0); addLathe({{-.004f,.0005f},{-.002f,.006f},{.006f,.0078f},{.018f,.0078f},{.025f,.006f},{.027f,.0005f}},14); }
    // counterweight pouch at the back, strobe on top
    Warp bk = onH(0.f,.83f,5.2f); placed(bk, nylon(cRanger*1.05f), Vec3(0,0,.012f), Vec3(.044f,.022f,.0125f), .007f, 63-32, .004f); placed(bk, polymer(kGear,.5f), Vec3(0,.0f,.027f), Vec3(.026f,.011f,.005f), .003f);
    Warp tp = onH(.06f,.30f,5.f); placed(tp, polymer(kGear,.5f,.2f), Vec3(0,0,.008f), Vec3(.020f,.013f,.008f), .006f); placed(tp, flat(Vec3(.75f,.72f,.66f),.2f), Vec3(.006f,0,.016f), Vec3(.009f,.009f,.004f), .0035f);
}

// ------------------------------------------------------------------ rifle ---
// local: x right, y up, z toward the muzzle; origin where the grip meets the receiver
inline Warp gx(const Vec3& o) { return frame(o, Vec3(0,0,1), Vec3(0,1,0), Vec3(1,0,0)); }   // profile (z,y) extruded over x
inline void gbox(const Paint& p, const Vec3& c, const Vec3& h, float r, float rx = 0, float ry = 0, float rz = 0) { With k; G.paint = p; G.warp = atRot(c,rx,ry,rz); addBox(h,r); }
inline void rail(const Paint& p, const Vec3& c0, const Vec3& dir, const Vec3& up, float len, float hw) {
    Vec3 sx = normalize(cross(up,dir)); With k; G.paint = p; G.gstep = .05f;
    G.warp = frame(c0+dir*(len*.5f), sx, up, dir); addBox(Vec3(hw*.78f,.0022f,len*.5f),.0006f,63-8);
    int n = (int)(len/.0100f); for (int i = 0; i < n; ++i) { G.warp = frame(c0+dir*(.0050f+i*.0100f)+up*.0040f, sx, up, dir); addBox(Vec3(hw,.0024f,.0027f),.0007f,63-8); }
}
inline void rifle() {
    With k; G.atlas = 1; G.group = gGun; G.w = nullptr; G.gstep = .02f;
    Paint alu = gunmetal(Vec3(.205f,.205f,.210f),.42f), pol = polymer(Vec3(.105f,.105f,.105f),.58f,.25f), stl = gunmetal(Vec3(.235f,.235f,.238f),.36f,1.2f);
    auto marked = [](Paint b, const char* t, float fx, float fy, float sz) { return Paint([=](const S& q, M& m) { b(q,m); if (pixText(t,q.a-fx*q.W,q.b-fy*q.H,sz) > .5f) { m.c = lerp(m.c,Vec3(.72f,.71f,.68f),.75f); m.h -= .0002f; } }); };
    { With q; G.warp = gx(Vec3(0,0,0)); G.paint = marked(alu,"KV-15",.40f,.36f,.0075f);
      addExtrude({ {-.058f,.026f,.004f},{.088f,.026f,.004f},{.092f,.004f,.003f},{.088f,-.030f,.004f},{.028f,-.034f,.006f},{.020f,-.010f,.008f},{-.010f,-.010f,.006f},{-.030f,-.012f,.010f},{-.060f,.000f,.008f} },.0125f,.0022f);
      G.paint = marked(alu,"M5.56",.52f,.30f,.006f); addExtrude({ {-.066f,.026f,.003f},{.100f,.026f,.003f},{.100f,.062f,.008f},{.0f,.064f,.006f},{-.066f,.062f,.010f} },.0160f,.0060f);
      G.paint = stl; addExtrude({ {.012f,.032f,.003f},{.066f,.032f,.003f},{.066f,.051f,.003f},{.012f,.051f,.003f} },.0167f,.0005f);
      G.paint = pol; G.warp = gx(Vec3(.0145f,0,0)); addExtrude({ {.010f,.026f,.002f},{.068f,.026f,.002f},{.068f,.0315f,.002f},{.010f,.0315f,.002f} },.0030f,.0008f); }
    // forward assist, charging handle, pins, selector, catch
    { With q; G.paint = stl; G.warp = atRot(Vec3(.014f,.044f,-.034f),0,kPi*.75f,0); addLathe({{0,.0075f},{.016f,.0075f},{.018f,.006f},{.018f,.0003f}},14); }
    gbox(alu, Vec3(0,.060f,-.070f), Vec3(.024f,.0045f,.008f), .002f); gbox(alu, Vec3(0,.060f,-.055f), Vec3(.009f,.0050f,.012f), .002f);
    for (float sx : {-1.f,1.f}) {
        for (Vec3 c : { Vec3(0,.013f,-.044f), Vec3(0,.013f,.074f), Vec3(0,.004f,.000f), Vec3(0,.004f,.016f) }) { With q; G.paint = stl; G.warp = atRot(Vec3(sx*.0122f,c.y,c.z),0,sx*kPi*.5f,0); addLathe({{0,.0038f},{.0010f,.0037f},{.0012f,.0020f},{.0005f,.0018f},{.0005f,.0002f}},12); }
        gbox(pol, Vec3(sx*.0150f,.014f,-.018f), Vec3(.0025f,.0030f,.0110f), .0014f, 0,0,0);
    }
    gbox(stl, Vec3(-.0140f,.010f,.040f), Vec3(.0020f,.0100f,.0055f), .0012f); gbox(stl, Vec3(.0140f,-.004f,.034f), Vec3(.0025f,.0045f,.0045f), .0015f);
    // trigger and guard
    { With q; G.paint = alu; std::vector<Vec3> p = { Vec3(0,-.010f,.028f), Vec3(0,-.034f,.026f), Vec3(0,-.041f,.014f), Vec3(0,-.041f,-.004f), Vec3(0,-.032f,-.016f), Vec3(0,-.012f,-.018f) }, o; for (Vec3& v : p) o.push_back(normalize(v-Vec3(0,-.012f,.006f))); addSweep(p,o,.0062f,.0015f,false,.005f,.001f); }
    { With q; G.paint = stl; addCable({ Vec3(0,-.006f,.006f), Vec3(0,-.018f,.0035f), Vec3(0,-.030f,.0085f) },.0030f,.004f); }
    // pistol grip
    { With q; G.warp = gx(Vec3(0,0,0)); Paint g = pol; G.paint = [=](const S& s, M& m) { g(s,m); if (s.H > .05f && s.W > .05f) { float a = std::max(0.f,std::sin((s.a+s.b)*2*kPi/.0030f)), b = std::max(0.f,std::sin((s.a-s.b)*2*kPi/.0030f)); m.h += .0007f*a*b; m.c = m.c*(1+.25f*a*b); } };
      addExtrude({ {-.034f,-.006f,.006f},{-.012f,-.008f,.004f},{-.014f,-.034f,.012f},{-.022f,-.060f,.020f},{-.030f,-.100f,.006f},{-.062f,-.104f,.008f},{-.056f,-.060f,.03f},{-.050f,-.026f,.016f},{-.058f,-.006f,.010f} },.0145f,.0070f); }
    // magazine, gently curved
    { With q; G.warp = gx(Vec3(0,0,0)); Paint mp = polymer(Vec3(.070f,.069f,.066f),.58f,.2f);
      G.paint = [=](const S& s, M& m) { mp(s,m); if (s.W > .08f || s.H > .08f) { float y = (s.W > s.H && s.H > .03f) ? s.b : s.b; if (s.H > .05f && y > .012f && y < s.H*.62f) { float r = fr(y/.017f); float g = sst(.14f,.22f,std::fabs(r-.5f)); float in = sst(.004f,.007f,std::min(s.a,s.W-s.a)); m.h -= .0016f*(1-g)*in; m.ao *= 1-.3f*(1-g)*in; } } };
      addExtrude({ {.030f,-.018f,.002f},{.084f,-.018f,.002f},{.087f,-.070f,.06f},{.094f,-.112f,.05f},{.108f,-.158f,.004f},{.052f,-.172f,.004f},{.040f,-.126f,.05f},{.033f,-.075f,.06f} },.0112f,.0035f);
      G.paint = polymer(cOrange*.85f,.55f,.2f); G.paint = pol; addExtrude({ {.050f,-.160f,.003f},{.112f,-.147f,.003f},{.116f,-.160f,.004f},{.052f,-.176f,.004f} },.0135f,.0030f); }
    // handguard: eight sided, slotted
    { With q; G.warp = frame(Vec3(0,.044f,.258f), Vec3(1,0,0), Vec3(0,1,0), Vec3(0,0,1)); Paint a = alu;
      G.paint = [=](const S& s, M& m) { a(s,m); if (s.H > .2f) { float fa = s.u*8; float f = fr(fa+.5f)-.5f; float z = fr((s.b-.016f)/.040f)*.040f; bool rng = s.b > .016f && s.b < s.H-.016f; float x = f*s.W/8; float dx = std::max(std::fabs(z-.018f)-.0125f,0.f); float d = std::sqrt(dx*dx+x*x); if (rng) { float sl = 1-sst(.0030f,.0036f,d); m.h -= .0032f*sl; m.ao *= 1-.85f*sl; m.c = m.c*(1-.75f*sl); m.m = lerp(m.m,.1f,sl); m.r = lerp(m.r,.8f,sl); float rim = std::exp(-sq((d-.0042f)/.0007f)); m.c = lerp(m.c,Vec3(.4f,.4f,.39f),.25f*rim); } } };
      float w = .0215f, h = .0255f, c = .0105f; addExtrude({ {-w+c,h,.003f},{w-c,h,.003f},{w,h-c,.003f},{w,-h+c,.003f},{w-c,-h,.003f},{-w+c,-h,.003f},{-w,-h+c,.003f},{-w,h-c,.003f} },.158f,.0025f); }
    rail(alu, Vec3(0,.0635f,-.060f), Vec3(0,0,1), Vec3(0,1,0), .474f, .0106f);
    // barrel, gas block, muzzle device
    { With q; G.paint = stl; G.warp = at(Vec3(0,.044f,0)); addLathe({{.40f,.0105f},{.468f,.0100f},{.470f,.0088f},{.520f,.0088f}},20);
      Paint b = stl; G.paint = [=](const S& s, M& m) { b(s,m); float z = s.v; for (float c : {.26f,.44f,.62f}) { float dz = std::fabs(z-c)*s.H; float f = fr(s.u*4)-.5f; float dx = std::fabs(f)*s.W/4; float sl = 1-sst(.0f,.0012f,std::max(dz-.0030f,dx-.0048f)); m.h -= .003f*sl; m.ao *= 1-.9f*sl; m.c = m.c*(1-.85f*sl); } };
      addLathe({{.512f,.0088f},{.514f,.0125f},{.522f,.0125f},{.524f,.0115f},{.566f,.0115f},{.568f,.0130f},{.578f,.0130f},{.580f,.0110f},{.580f,.0042f},{.572f,.0040f}},24); }
    gbox(stl, Vec3(0,.050f,.428f), Vec3(.0115f,.0160f,.0130f), .004f);
    // buffer tube and stock
    { With q; G.paint = alu; G.warp = at(Vec3(0,.044f,0)); addLathe({{-.235f,.0005f},{-.235f,.0148f},{-.068f,.0148f},{-.066f,.0185f},{-.058f,.0185f}},22); }
    { With q; G.warp = gx(Vec3(0,0,0)); G.paint = pol; addExtrude({ {-.130f,.064f,.006f},{-.284f,.066f,.010f},{-.292f,.030f,.010f},{-.296f,-.054f,.010f},{-.268f,-.062f,.010f},{-.252f,-.030f,.020f},{-.205f,.004f,.030f},{-.150f,.020f,.010f},{-.128f,.026f,.006f} },.0175f,.0065f);
      G.paint = rubber(Vec3(.045f,.045f,.045f)); addExtrude({ {-.280f,.072f,.006f},{-.298f,.072f,.008f},{-.307f,.010f,.030f},{-.308f,-.058f,.008f},{-.290f,-.066f,.006f} },.0165f,.0055f);
      G.paint = [=](const S& s, M& m) { pol(s,m); m.c = m.c*.7f; }; addExtrude({ {-.262f,.020f,.006f},{-.276f,.018f,.006f},{-.278f,-.030f,.006f},{-.262f,-.026f,.006f} },.0180f,.0004f); }
    gbox(pol, Vec3(0,.068f,-.215f), Vec3(.0150f,.0060f,.060f), .005f);
    // optic: open emitter sight on a riser, with a flip-up magnifier-free deck
    { Vec3 o(0,.072f,.048f); gbox(alu, o+Vec3(0,.010f,0), Vec3(.0150f,.0095f,.0300f), .003f); gbox(alu, o+Vec3(0,.023f,0), Vec3(.0185f,.0060f,.0320f), .003f);
      With q; G.warp = at(o+Vec3(0,.046f,0)); G.paint = alu; addExtrude({ {-.0195f,-.022f,.003f},{.0195f,-.022f,.003f},{.0205f,.012f,.010f},{.012f,.024f,.008f},{-.012f,.024f,.008f},{-.0205f,.012f,.010f} },.0290f,.0030f);
      Paint gl = [=](const S& s, M& m) { m.c = lerp(Vec3(.10f,.16f,.30f),Vec3(.45f,.16f,.30f),s.v); m.m = .9f; m.r = .06f; };
      G.paint = gl; G.warp = at(o+Vec3(0,.047f,.0292f)); addBox(Vec3(.0145f,.0170f,.0012f),.0010f); G.warp = at(o+Vec3(0,.047f,-.0292f)); addBox(Vec3(.0145f,.0170f,.0012f),.0010f);
      for (float zz : {.0300f,-.0300f}) { With q2; G.paint = alu; G.warp = nullptr; std::vector<Vec3> p,ou; Vec3 c = o+Vec3(0,.047f,zz); float a[8][2] = {{-.0165f,-.019f},{.0165f,-.019f},{.0182f,-.002f},{.0165f,.014f},{.009f,.0205f},{-.009f,.0205f},{-.0165f,.014f},{-.0182f,-.002f}}; for (auto& v : a) { p.push_back(c+Vec3(v[0],v[1],0)); ou.push_back(normalize(Vec3(v[0],v[1],0))); } addSweep(p,ou,.0030f,.0022f,true,.004f,.0012f); }
      With q3; G.paint = stl; G.warp = atRot(o+Vec3(.0200f,.040f,.006f),0,kPi*.5f,0); addLathe({{0,.0085f},{.006f,.0085f},{.0075f,.0075f},{.0075f,.0005f}},18); }
    // laser unit, flashlight, hand stop, rear sight
    { Vec3 o(0,.0800f,.355f); gbox(polymer(Vec3(.235f,.200f,.145f),.55f,.3f), o, Vec3(.0265f,.0125f,.0420f), .004f); gbox(pol, o+Vec3(-.012f,.004f,.043f), Vec3(.0085f,.0075f,.0030f), .002f);
      for (float xx : {-.013f,.012f}) { With q; G.paint = [=](const S& s, M& m) { m.c = s.v > .55f ? Vec3(.35f,.05f,.05f) : Vec3(.06f,.06f,.06f); m.r = .25f; m.m = .5f; }; G.warp = at(o+Vec3(xx,.001f,.038f)); addLathe({{0,.0085f},{.010f,.0085f},{.010f,.0065f},{.007f,.0060f},{.007f,.0003f}},18); }
      gbox(polymer(cOrange,.5f,.1f), o+Vec3(.010f,.0128f,-.012f), Vec3(.0060f,.0016f,.0060f), .001f); gbox(pol, o+Vec3(-.010f,.0135f,.006f), Vec3(.0070f,.0025f,.0120f), .0015f); }
    { With q; G.paint = alu; G.warp = at(Vec3(.0345f,.052f,.330f)); addLathe({{0,.0005f},{0,.0100f},{.004f,.0110f},{.052f,.0110f},{.058f,.0140f},{.086f,.0140f},{.088f,.0125f},{.082f,.0118f},{.080f,.0005f}},22); gbox(alu, Vec3(.0265f,.050f,.365f), Vec3(.0060f,.0070f,.0140f), .002f); }
    gbox(pol, Vec3(0,.013f,.300f), Vec3(.0110f,.0070f,.0300f), .004f); gbox(pol, Vec3(0,.004f,.322f), Vec3(.0100f,.0110f,.0065f), .004f, .25f);
    gbox(alu, Vec3(0,.076f,-.042f), Vec3(.0125f,.0065f,.0110f), .002f); gbox(alu, Vec3(0,.090f,-.046f), Vec3(.0100f,.0100f,.0022f), .0015f); gbox(alu, Vec3(0,.076f,.398f), Vec3(.0125f,.0065f,.0095f), .002f);
    for (float sx : {-1.f,1.f}) gbox(alu, Vec3(sx*.0085f,.091f,.398f), Vec3(.0020f,.0120f,.0050f), .001f); gbox(stl, Vec3(0,.089f,.398f), Vec3(.0012f,.0090f,.0012f), .0006f);
    // sling plate
    { With q; G.paint = steel(Vec3(.2f,.2f,.2f),.4f); std::vector<Vec3> p,o; for (int i = 0; i < 12; ++i) { float a = 2*kPi*i/12; p.push_back(Vec3(-.020f+std::cos(a)*.009f*.3f,.018f+std::sin(a)*.011f,-.066f+std::cos(a)*.010f)); o.push_back(Vec3(0,std::sin(a),std::cos(a))); } addSweep(p,o,.0018f,.0018f,true,.004f); }
}


// ------------------------------------------------------------- preview pose ---
// Two poses for the sheet: 0 walking at low ready, 1 standing. The rifle is a
// rigid part held in a frame; the arms reach it by two-bone IK.
static Vec3 gunO, gunX, gunY, gunZ;
static void setPose(Pose& p, int kind) {
    const Skeleton& sk = RIG.skel; p.init(sk); p.resetToBind(sk); p.computeWorld(sk);
    bool walk = kind == 0;
    p.localPos[RIG.pelvis] = sk.bones[RIG.pelvis].bindLocalPos + Vec3(0, walk ? -.045f : -.012f, 0);
    p.localRot[RIG.pelvis] = Quat::rotY(walk ? -.10f : -.18f) * Quat::rotX(.04f);
    p.localRot[RIG.spine1] = Quat::rotX(.05f); p.localRot[RIG.spine2] = Quat::rotY(walk ? .06f : .04f) * Quat::rotX(.05f); p.localRot[RIG.chest] = Quat::rotY(walk ? .08f : .10f) * Quat::rotX(.02f);
    p.localRot[RIG.neck] = Quat::rotX(-.06f) * Quat::rotY(walk ? -.12f : -.05f); p.localRot[RIG.head] = Quat::rotY(walk ? -.22f : -.06f) * Quat::rotX(-.02f); p.computeWorld(sk);
    auto leg = [&](int i, Vec3 ankle, float pitch, float yaw, float toe) {
        solveTwoBoneIK(p, sk, RIG.thigh[i], RIG.calf[i], ankle, Vec3(i ? .18f : -.18f,0,1), RIG.thighLen, RIG.calfLen, 1); p.computeWorld(sk);
        p.setWorldRot(sk, RIG.foot[i], Quat::rotY(yaw)*Quat::rotX(pitch)); p.localRot[RIG.toe[i]] = Quat::rotX(toe); p.computeWorld(sk); };
    if (walk) { leg(0, Vec3(-.085f,.104f,.330f), -.20f, -.12f, .0f); leg(1, Vec3(.095f,.195f,-.330f), .72f, .16f, -.50f); }
    else      { leg(0, Vec3(-.150f,.088f,.130f), 0, -.22f, 0); leg(1, Vec3(.150f,.088f,-.130f), 0, .42f, 0); }
    // low ready, muzzle to the left and a little down
    gunZ = normalize(walk ? Vec3(-.42f,-.20f,1.f) : Vec3(-.62f,-.30f,1.f)); Vec3 up = normalize(Vec3(-.10f,1,0)); gunX = normalize(cross(up,gunZ)); gunY = cross(gunZ,gunX);
    gunO = walk ? Vec3(.120f,1.195f,.270f) : Vec3(.135f,1.150f,.255f);
    auto G2 = [&](Vec3 l) { return gunO + gunX*l.x + gunY*l.y + gunZ*l.z; };
    auto arm = [&](int i, Vec3 grip, Vec3 hx, Vec3 hy, Vec3 hz, Vec3 pole) {      // hand axes: x right-of-bind, y up the hand, z thumb side
        float s = i ? 1.f : -1.f; Vec3 off(-s*.036f,-.083f,0); Vec3 wrist = grip - (hx*off.x + hy*off.y + hz*off.z);
        Vec3 sh = p.worldPos[RIG.upperarm[i]]; float L1 = .28f, L2 = .25f; Vec3 d = wrist-sh; float dl = std::min(length(d),(L1+L2)*.995f); Vec3 u = normalize(d); Vec3 v = normalize(pole-u*dot(pole,u));
        float ca = clampf((L1*L1+dl*dl-L2*L2)/(2*L1*dl),-1,1), sa = std::sqrt(1-ca*ca); Vec3 mid = sh+u*(L1*ca)+v*(L1*sa), end = sh+u*dl;
        p.setWorldRot(sk, RIG.upperarm[i], boneLook(normalize(mid-sh), v*-1.f)); p.computeWorld(sk);
        Vec3 fd = normalize(end-mid); Vec3 f1 = normalize(v*-1.f - fd*dot(v*-1.f,fd)), f2 = normalize(hz-fd*dot(hz,fd)); p.setWorldRot(sk, RIG.lowerarm[i], boneLook(fd, normalize(f1*.55f+f2*.45f))); p.computeWorld(sk);
        p.setWorldRot(sk, RIG.hand[i], quatFromBasis(hx,hy,hz)); p.computeWorld(sk);
    };
    { Vec3 ax = normalize(gunY*1.f + gunZ*.28f), fx = gunX; Vec3 hy = normalize(cross(ax,fx)); fx = cross(hy,ax); arm(1, G2(Vec3(0,-.048f,-.030f)), fx, hy, ax, Vec3(.75f,-.75f,-.45f)); }   // right hand on the grip
    { Vec3 hz = gunZ, hx = normalize(gunY*.85f + gunX*.5f); Vec3 hy = cross(hz,hx); arm(0, G2(Vec3(0,.036f,.225f)), hx, hy, hz, Vec3(-.65f,-.85f,-.1f)); }       // left hand under the handguard
}

// ----------------------------------------------------------------- recipe ---
static Recipe soldier() {
    Recipe r; r.name = "soldier";
    r.setup = [] { RIG.build(); makeLofts(); };
    r.build = [] { uniform(); boots(); gloves(); carrier(); belt(); scarf(); head(); rifle(); };
    // who occludes whom: arms only themselves, legs the torso and boots too
    r.ao.sees = [](int g) { switch (g) { case gT: return gT|gH; case gH: return gH|gT; case gAL: return (int)gAL; case gAR: return (int)gAR; case gLL: return gLL|gT|gBoot; case gLR: return gLR|gT|gBoot; case gBoot: return gBoot|gLL|gLR; default: return g; } };
    r.ao.radius = [](const Piece& P) { return P.group == gGun ? .06f : .16f; };
    r.atlases = { {4096, 2048, "tex_soldier", "soldier"}, {2048, 1024, "tex_rifle", "soldier"} };
    r.meshFile = "soldier.mesh"; r.partNames = { "body", "rifle" };
    r.view.title = "soldier"; r.view.poses = 2;
    r.view.pose = [](int k, ViewPose& vp) {
        Pose p; setPose(p, k); p.skinningMatrices(RIG.skel, vp.bones);
        vp.rigid[1] = true; vp.o[1] = gunO; vp.x[1] = gunX; vp.y[1] = gunY; vp.z[1] = gunZ;
    };
    r.view.shots = { {"s0_front",0,-.62f,.05f,5.25f,.915f,22}, {"s1_side",0,.75f,.05f,5.25f,.915f,22,.06f,.10f}, {"s2_back",0,2.60f,.06f,5.25f,.915f,22},
                     {"s3_torso",0,-.45f,.06f,2.7f,1.33f,20}, {"s4_head",0,-.55f,.02f,1.35f,1.625f,20}, {"s5_rifle",0,.55f,.10f,2.0f,1.22f,20,-.05f,.30f},
                     {"s6_boots",0,-.75f,.12f,2.4f,.28f,20}, {"s7_stand",1,-.50f,.05f,5.25f,.915f,22}, {"s8_back2",1,2.75f,.05f,2.9f,1.30f,20}, {"s9_legs",0,.65f,.05f,2.5f,.74f,20} };
    return r;
}
FORGE_MAIN(soldier)
