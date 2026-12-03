// From tools/city_cars of the city sessions (wip/city-sessions, 1 December), our own code;
// moved into the forge unchanged except for namespace cc.
// cars.h - the design sheets. Original shapes; every number is ours.
#pragma once
#include "skin.h"
namespace cc {

inline float bump(float x, float c, float w) { float t = (x-c)/w; return std::exp(-t*t); }
// a swage line: a crease with a rounded crest, softer above than below
inline float crease(float y, float yc, float up, float down, float e) { float t = y-yc; t = t > 0 ? t/up : -t/down; float r = std::sqrt(t*t+e*e); return smax(0.f, 1.f-r, .25f); }

// ------------------------------------------------------------------ sedan ---
inline void sheetSedan(Design& d) {
    d.name = "sedan"; d.wb = 2.75f; d.FO = .92f; d.RO = 1.05f; d.W = 1.83f; d.H = 1.45f; d.clr = .15f; d.R = .32f; d.tw = .215f; d.tF = 1.58f; d.tR = 1.57f;
    d.plan = Curve({ {-2.44f,.790f},{-2.2f,.850f},{-1.7f,.897f},{-.9f,.915f},{.3f,.913f},{1.2f,.905f},{1.75f,.880f},{2.05f,.840f},{2.32f,.760f} });
    d.beltY = Curve({ {-2.44f,.955f},{-2.0f,.985f},{-1.3f,.985f},{-.4f,.960f},{.5f,.930f},{1.1f,.895f},{1.6f,.840f},{2.0f,.765f},{2.32f,.665f} });
    d.topY  = Curve({ {-2.44f,1.045f},{-2.2f,1.075f},{-1.75f,1.075f},{-1.2f,1.02f},{0,.99f},{.7f,.995f},{.95f,.985f},{1.3f,.955f},{1.7f,.900f},{2.05f,.820f},{2.32f,.690f} });
    d.botY  = Curve({ {-2.44f,.270f},{-2.1f,.215f},{-1.5f,.180f},{-.8f,.170f},{.8f,.170f},{1.6f,.175f},{2.1f,.180f},{2.32f,.215f} });
    d.sec   = Curve({ {0,.925f},{.08f,.962f},{.30f,.992f},{.55f,1.0f},{.80f,.992f},{1.0f,.955f},{1.25f,.86f} });
    d.noseZ = Curve({ {.15f,2.215f},{.25f,2.265f},{.40f,2.295f},{.55f,2.290f},{.68f,2.245f},{.80f,2.12f},{.95f,1.85f} });
    d.tailZ = Curve({ {.15f,-2.33f},{.28f,-2.395f},{.45f,-2.425f},{.62f,-2.425f},{.80f,-2.40f},{.95f,-2.385f},{1.10f,-2.40f} });
    d.roofY = Curve({ {-2.1f,1.05f},{-1.4f,1.35f},{-.9f,1.430f},{-.35f,1.453f},{.1f,1.440f},{.5f,1.36f},{1.0f,1.20f} });
    d.ghW   = Curve({ {-2.2f,.74f},{-1.7f,.785f},{-.9f,.825f},{0,.835f},{.8f,.815f},{1.2f,.79f} });
    d.wsBase = V2(.96f,.965f); d.wsTop = V2(.18f,1.405f); d.rwBase = V2(-1.93f,1.06f); d.rwTop = V2(-1.05f,1.405f);
    d.kBelt = Curve({ {-2.2f,.10f},{-1.5f,.09f},{-1.0f,.03f},{.6f,.02f},{1.1f,.03f} });
    d.sideAdd = { [](float y, float z) { float yc = .745f+.045f*(-z)*.35f; return .016f*crease(y,yc,.10f,.22f,.10f)*sst(-2.3f,-1.6f,z)*(1-sst(1.5f,2.0f,z)); },
                  [](float y, float z) { return -.014f*bump(y,.47f,.12f)*sst(-1.1f,-.7f,z)*(1-sst(.7f,1.1f,z)); },
                  [](float y, float z) { return .012f*bump(y,.245f,.05f)*sst(-1.2f,-.9f,z)*(1-sst(.9f,1.2f,z)); } };
    for (int f = 0; f < 2; ++f) { float zc = f ? 1.375f : -1.375f; d.sideAdd.push_back([zc](float y, float z) { float r = std::sqrt(sq(z-zc)+sq(y-.32f)); return .013f*(1-sst(.375f,.56f,r))*sst(.10f,.30f,y); }); }
    d.topAdd = { [](float x, float z) { float ax = std::fabs(x); return .010f*crease(ax,.40f+.10f*saturate((1.9f-z)/1.0f),.10f,.06f,.15f)*sst(.9f,1.2f,z)*(1-sst(1.9f,2.15f,z)); } };
    d.hoodHalf = Curve({ {.7f,.735f},{1.2f,.725f},{1.7f,.690f},{2.1f,.62f},{2.3f,.55f} }); d.hoodFront = 2.135f; d.hoodBow = .30f; d.hoodBack = 1.005f; d.hoodMinY = .62f;
    d.bootKind = 0; d.bootHalf = Curve({ {.5f,.55f},{.75f,.60f},{.95f,.66f},{1.1f,.68f} }); d.bootFront = -1.985f; d.bootLow = .70f;
    d.zB = -.17f; d.zD0 = .93f; d.zDr = -1.12f;
    d.fBump = [](const Vec3& p) { float line = .600f-.04f*(2.3f-p.z); float s = smax(1.72f+.10f*(p.y-.5f)-p.z, p.y-line, .02f); return s; };
    d.rBump = [](const Vec3& p) { float s = smax(p.z+1.775f, p.y-.655f, .03f); return s; };
    d.head = { {'f',.435f,.655f,.02f},{'f',.60f,.612f,.03f},{'f',.72f,.600f,.04f},{'s',1.90f,.655f,.03f},{'s',1.80f,.735f,.015f},{'f',.66f,.720f,.05f},{'f',.50f,.700f,.03f} };
    d.tail = { {'f',.50f,.800f,.03f},{'f',.70f,.780f,.04f},{'s',-2.10f,.800f,.03f},{'s',-2.00f,.885f,.02f},{'s',-2.12f,.935f,.03f},{'f',.66f,.925f,.05f},{'f',.50f,.905f,.03f} };
    { Cutter c; c.view = 0; c.s = Shape({ P3(-.40f,.690f,.035f),P3(-.33f,.520f,.04f),P3(.33f,.520f,.04f),P3(.40f,.690f,.035f) }); c.at = 2.13f; c.k = .012f; d.cuts.push_back(c); }
    { Cutter c; c.view = 0; c.s = Shape({ P3(-.46f,.405f,.03f),P3(-.40f,.300f,.03f),P3(.40f,.300f,.03f),P3(.46f,.405f,.03f) }); c.at = 2.15f; c.k = .012f; d.cuts.push_back(c); }
    { Cutter c; c.view = 0; c.s = Shape({ P3(.57f,.455f,.03f),P3(.60f,.330f,.03f),P3(.74f,.345f,.03f),P3(.75f,.455f,.04f) }); c.at = 2.08f; c.k = .010f; c.sym = true; d.cuts.push_back(c); }
    { Cutter c; c.view = 1; c.s = Shape({ P3(-.29f,.905f,.03f),P3(-.27f,.735f,.03f),P3(.27f,.735f,.03f),P3(.29f,.905f,.03f) }); c.at = -2.375f; c.k = .010f; d.cuts.push_back(c); }
}
} // namespace cc
