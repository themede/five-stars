// From tools/people of the city sessions (wip/city-sessions, 1 December), our own code;
// moved into the forge in namespace pp. Changed: no vertex weights (the forge weights
// pieces from the recipe), the few helpers it took from its core.h are below, the
// scalp line stops at the jaw and the stubble has a knob.
// facepaint.h - the four face maps: men, older men, women, older women. Each is
// painted over one reference skull; every other face shares its unwrap, so the
// brow, the lips and the stubble land on the features of any blend.
#pragma once
#include "head.h"

namespace pp {

struct FaceTex { Vec3 c = Vec3(1,1,1); float mask = 0, r = .5f, h = 0, ao = 1; };   // h in centimetres

inline void paintSkinBase(const Vec3& q, FaceTex& t, float scale = 1) {
    // broad blotches, then the fine grain every skin has
    float a = fbm(q*.45f*scale,3), b = fbm(q*1.6f*scale+Vec3(7,3,1),3), c = noise(q*9.f*scale);
    t.c = mulv(t.c, Vec3(1+.035f*a+.03f*b, 1-.015f*a+.045f*b, 1-.03f*a+.05f*b));
    t.c = t.c*(1+.02f*c);
    float p = worleyD(q*10.5f*scale); t.h += -.0030f*sst(.45f,.15f,p) + .0016f*noise(q*19.f*scale) + .0022f*noise(q*7.f*scale);
    t.r += .035f*b;
}
inline FaceTex paintFace(const Skull& sk, const Vec3& q, bool old, float freckles, float makeup, float stubble = 1) {
    FaceTex t; const FaceP& f = sk.f; float ax = std::fabs(q.x); paintSkinBase(q,t);
    auto tint = [&](const Vec3& m, float w) { t.c = mulv(t.c, lerp(Vec3(1,1,1),m,saturate(w))); };
    float front = sst(1.f,5.f,q.z);
    // blood near the surface
    tint(Vec3(1.07f,.90f,.89f), front*.85f*std::exp(-sq((ax-4.1f)/1.9f)-sq((q.y+3.0f)/1.7f)));
    tint(Vec3(1.07f,.89f,.88f), .85f*std::exp(-sq(ax/1.6f)-sq((q.y+3.9f+f.noseL)/1.0f)));
    tint(Vec3(1.05f,.92f,.91f), front*.6f*std::exp(-sq(ax/1.8f)-sq((q.y+9.6f)/1.3f)));
    tint(Vec3(1.03f,1.01f,.97f), front*.5f*sst(3.f,5.f,q.y));
    tint(Vec3(1.06f,.93f,.91f), sst(5.6f,6.6f,ax)*sst(2.f,-1.f,q.y)*.5f);
    // round the eye
    Vec3 e(ax-sk.eC.x,q.y-sk.eC.y,q.z-sk.eC.z); float er = std::sqrt(sq(e.x/2.1f)+sq(e.y/1.25f));
    if (q.z > 4) {
        tint(Vec3(.95f,.86f,.85f), .75f*sst(1.25f,.45f,er));
        tint(Vec3(.90f,.87f,.92f), (old ? .75f : .45f)*std::exp(-sq((e.y+1.05f-.12f*e.x)/.42f)-sq((e.x+.15f)/1.3f)));
        tint(Vec3(.93f,.86f,.86f), .55f*std::exp(-sq((ax-1.75f)/.5f)-sq((q.y-.15f)/.7f)));
        if (makeup > 0) tint(Vec3(.72f,.64f,.62f), makeup*.8f*std::exp(-sq((e.y-.62f-.15f*e.x)/.42f)-sq(e.x/1.35f)));
        if (makeup > 0) tint(Vec3(1.09f,.82f,.82f), makeup*.55f*std::exp(-sq((ax-4.6f)/1.3f)-sq((q.y+2.5f)/1.0f)));
    }
    // ---- lips
    {
        float W = sk.mw(), s = ax/W;
        if (s < 1.06f && q.z > 5) {
            float st = std::min(s,1.f), up = sk.lipTop(st), lo = sk.lipBot(st), y = q.y;
            float n = .05f*noise(q*6.f); float in = std::min(sst(up+.07f+n,up-.07f+n,y), sst(lo-.08f+n,lo+.08f+n,y))*sst(1.04f,.96f,s);
            Vec3 lip = f.sex ? Vec3(1.06f,.64f,.65f) : Vec3(1.0f,.74f,.73f); if (makeup > 0) lip = lerp(lip,Vec3(1.02f,.42f,.45f),makeup*.8f);
            lip = lip*(y > sk.yl(st) ? .93f : 1.02f); t.c = lerp(t.c, mulv(t.c,lip), in);
            float lines = noise(Vec3(q.x*11.f+.8f*noise(q*3.f),q.y*1.3f,1)); t.h += in*(.010f*lines-.004f); t.c = t.c*(1+in*.06f*lines); t.r = lerp(t.r, makeup > 0 ? .30f : .38f, in*.9f);
            t.c = lerp(t.c, mulv(t.c,Vec3(.50f,.36f,.36f)), std::exp(-sq((y-sk.yl(st))/.06f))*sst(1.05f,.98f,s));
            // the pale roll just outside the border
            float bd = std::exp(-sq((y-up-.12f)/.09f))*sst(.8f,.4f,s); tint(Vec3(1.05f,1.03f,1.02f), bd*.6f); t.h += .008f*bd;
        }
    }
    // ---- roughness: oil on the T, dry on the cheeks
    t.r -= .10f*std::exp(-sq(ax/1.9f))*sst(-5.5f,-3.f,q.y)*front; t.r -= .05f*std::exp(-sq(ax/3.f)-sq((q.y-4.f)/2.f))*front; t.r += .03f*std::exp(-sq((ax-4.4f)/1.6f)-sq((q.y+3.5f)/2.f));
    // ---- pores where they show
    {
        float w = front*(std::exp(-sq(ax/1.7f)-sq((q.y+3.4f)/1.6f)) + .75f*std::exp(-sq((ax-2.9f)/1.1f)-sq((q.y+3.0f)/1.5f)) + .4f*std::exp(-sq(ax/2.6f)-sq((q.y-4.f)/1.8f)));
        float p = worleyD(q*8.5f+Vec3(3,9,1)); float hole = sst(.36f,.10f,p); t.h -= .0075f*hole*saturate(w); t.c = t.c*(1-.05f*hole*saturate(w));
    }
    // ---- age
    float ag = old ? 1.f : .18f;
    {
        float fore = front*sst(2.6f,3.4f,q.y)*sst(6.2f,5.2f,q.y)*sst(5.2f,3.f,ax); float yw = q.y+.22f*std::sin(q.x*.9f)+.12f*noise(q*.8f); float l = std::pow(.5f+.5f*std::sin(yw*5.6f+.6f),7.f);
        t.h -= ag*.040f*fore*l; t.c = t.c*(1-ag*.07f*fore*l);
        float gl = std::exp(-sq((ax-.55f-.1f*(q.y-2))/.10f))*sst(.9f,1.6f,q.y)*sst(3.2f,2.2f,q.y); t.h -= ag*.045f*gl;
        Vec3 o(ax-(sk.eC.x+1.45f),q.y-.1f,0); float rr = length(o), an = std::atan2(o.y,o.x); float cf = sst(.25f,.6f,rr)*sst(2.2f,1.1f,rr)*sst(1.1f,.6f,std::fabs(an))*(q.z > 2 ? 1.f : 0.f); float ln = std::pow(.5f+.5f*std::cos(an*9.f+.8f*noise(q*1.4f)),4.f); t.h -= ag*.032f*cf*ln; t.c = t.c*(1-ag*.06f*cf*ln);
        float und = std::exp(-sq((e.y+.95f)/.5f)-sq(e.x/1.4f))*(q.z > 4 ? 1.f : 0.f); t.h -= ag*.018f*und*std::pow(.5f+.5f*std::sin((e.y-.18f*e.x*e.x)*13.f),3.f);
        float nk = sst(-11.2f,-12.2f,q.y)*sst(-1,2,q.z); float nl = std::pow(.5f+.5f*std::sin(q.y*2.5f+.5f*std::sin(q.x*.7f)+.7f*noise(q*.5f)),10.f); t.h -= (.25f+.75f*ag)*.045f*nk*nl; t.c = t.c*(1-.06f*(.4f+.6f*ag)*nk*nl);
        if (old) { float id; float sp = worleyD(q*.95f+Vec3(5,5,2),&id); float m = sst(.17f,.10f,sp+.03f*noise(q*6.f))*(id > .62f ? 1.f : 0.f); tint(Vec3(.80f,.71f,.64f), m*.75f); t.c = t.c*(1+.05f*fbm(q*2.2f,3)); }
        for (int i = 0; i < 2; ++i) { float ny = std::exp(-sq((e.y-.30f-.10f*i)/.02f))*std::exp(-sq(e.x/.9f))*(q.z > 4 ? 1.f : 0.f); t.h -= .010f*ny; }
    }
    if (freckles > 0) { float id; float sp = worleyD(q*3.6f+Vec3(1,2,3),&id); float w = front*(std::exp(-sq((ax-3.f)/2.4f)-sq((q.y+2.6f)/1.6f))); float m = sst(.30f,.16f,sp+.05f*noise(q*12.f))*(id > .35f ? 1.f : 0.f); tint(Vec3(.80f,.66f,.55f), freckles*w*m); }
    { float id; float sp = worleyD(q*.42f+Vec3(8,1,4),&id); float m = sst(.052f,.032f,sp)*(id > .55f ? 1.f : 0.f); tint(Vec3(.42f,.30f,.25f), m*.8f); t.h += .012f*m; }       // a mole or two
    // ---- hair in the skin
    {
        float al, br = browMask(sk,q,al);
        if (br > 0) { float sg = q.x < 0 ? -1.f : 1.f; float an = lerpf(1.25f,.10f,sst(0,.45f,al)); float lx = q.x*sg; float c = std::cos(an), s = std::sin(an); float along = lx*c+q.y*s, across = -lx*s+q.y*c; float n = noise(Vec3(across*15.f,along*2.2f,3+sg))*.7f+noise(Vec3(across*31.f,along*4.f,9+sg))*.45f; float m = br*sst(-.22f,.30f,n+(br-.55f)*.55f); t.mask = std::max(t.mask,m*.95f); t.h += .010f*m; t.r = lerp(t.r,.6f,m); }
        float bm = beardMask(sk,q);
        if (bm > 0) { float d = worleyD(q*9.5f+Vec3(2,2,2)); float dots = sst(.42f,.14f,d); float n = .5f+.5f*fbm(q*1.2f,2); float m = bm*(.32f+.50f*dots)*(f.sex ? .25f : 1.f)*(.75f+.5f*n)*stubble; t.mask = std::max(t.mask,saturate(m)); t.h += .006f*dots*bm*(f.sex ? 0.f : 1.f)*stubble; }
        float sc = scalpLine(sk,q)+.28f*fbm(q*1.6f,3)+.16f*noise(q*5.f); float m = sst(-.28f,.42f,sc);
        if (m > 0) { float d = worleyD(q*8.f+Vec3(5,5,5)); m *= .55f+.45f*sst(.5f,.15f,d); t.mask = std::max(t.mask,m); t.r = lerp(t.r,.62f,m); }
    }
    // a coarse eye for the level that has no eyeball
    if (q.z > 6) {
        float X = ax-sk.eC.x, Y = q.y-sk.eC.y; Y -= X*f.tilt*1.1f; float tt = clampf((X+.06f)/(1.40f*f.eyeW),-1,1); float up = sk.lidUp(tt), lo = sk.lidLo(tt); float in = std::min(sst(up+.05f,up-.05f,Y),sst(lo-.05f,lo+.05f,Y))*(std::fabs(X+.06f) < 1.40f*f.eyeW ? 1.f : 0.f);
        if (in > 0) { float rr = std::sqrt(sq(ax-sk.eC.x)+sq(q.y)); Vec3 ec = rr < .58f ? Vec3(.12f,.10f,.09f) : Vec3(.95f,1.10f,1.18f); t.c = lerp(t.c,ec,in); t.r = lerp(t.r,.25f,in); t.mask *= 1-in; }
        // lash line
        float ll = std::exp(-sq((Y-up)/.045f))*(std::fabs(tt) < .97f ? 1.f : 0.f); t.c = t.c*(1-(f.sex ? .70f : .55f)*ll); float l2 = std::exp(-sq((Y-lo)/.04f))*(std::fabs(tt) < .95f ? 1.f : 0.f); t.c = t.c*(1-.22f*l2);
    }
    t.r = clampf(t.r,.28f,.8f); return t;
}
inline float sdfAO(const Skull& sk, const Vec3& q, const Vec3& n) {
    float o = 0, w = 1; for (int i = 1; i <= 5; ++i) { float h = .10f*i*i*.6f+.06f; float d = sk.sdf(q+n*h); o += std::max(0.f,h-d)*w/h; w *= .62f; } return clampf(1-.62f*o,0,1);
}
} // namespace pp
