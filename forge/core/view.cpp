// view.cpp - see view.h. Stage, light and post settings as the soldier preview had them.
#include "view.h"
#include "image.h"
#include "../../src/core/Window.h"
#include "../../src/render/Renderer.h"
#include "../../src/render/MeshBuilder.h"

static void packTan(SimpleVertex& v, const Vec3& t, float w) { auto b = [](float x) { return (int8_t)clampf(x*127+(x<0?-.5f:.5f),-127,127); }; v.tan[0]=b(t.x); v.tan[1]=b(t.y); v.tan[2]=b(t.z); v.tan[3]=w<0?-127:127; }
static void posed(int atlas, const ViewPose& vp, SimpleMeshData& md) {
    md.verts.clear(); md.idx.clear(); float N = (float)AT[atlas].N;
    for (Piece& P : PCS) { if (P.atlas != atlas) continue; uint32_t base = (uint32_t)md.verts.size();
        for (Vtx& q : P.v) { SimpleVertex s; Vec3 p = q.p, n = q.n, t = q.t;
            if (!vp.rigid[atlas]) { p = n = t = Vec3(0,0,0); for (int k = 0; k < 4; ++k) { if (q.w.w[k] <= 0) continue; const Mat4& m = vp.bones[q.w.b[k]]; p = p+transformPoint(m,q.p)*q.w.w[k]; Vec3 o = transformPoint(m,Vec3(0,0,0)); n = n+(transformPoint(m,q.n)-o)*q.w.w[k]; t = t+(transformPoint(m,q.t)-o)*q.w.w[k]; } }
            else { const Vec3 &O = vp.o[atlas], &X = vp.x[atlas], &Y = vp.y[atlas], &Z = vp.z[atlas]; p = O+X*q.p.x+Y*q.p.y+Z*q.p.z; n = X*q.n.x+Y*q.n.y+Z*q.n.z; t = X*q.t.x+Y*q.t.y+Z*q.t.z; }
            s.pos = p; s.nrm = normalizeSafe(n,Vec3(0,1,0)); s.col = Vec3(1,1,1); s.uv[0] = (P.px+P.ax(q)/P.AW()*P.pw)/N; s.uv[1] = (P.py+P.ay(q)/P.AH()*P.ph)/N; packTan(s,normalizeSafe(t,Vec3(1,0,0)),q.tw); md.verts.push_back(s); }
        for (uint32_t i : P.ix) md.idx.push_back(base+i); }
}
// floor and a curved backdrop that rises behind it
static void stage(SimpleMeshData& gm, SimpleMeshData& cy, float sc) {
    const int n = 8; for (int z = 0; z <= n; ++z) for (int x = 0; x <= n; ++x) { SimpleVertex v; v.pos = Vec3(lerpf(-12.5f,12.5f,x/(float)n),0,lerpf(-12.5f,12.5f,z/(float)n))*sc; v.nrm = Vec3(0,1,0); v.col = Vec3(.30f,.315f,.345f); v.uv[0]=v.pos.x; v.uv[1]=v.pos.z; v.tan[0]=127; v.tan[1]=v.tan[2]=0; v.tan[3]=127; gm.verts.push_back(v); }
    for (int z = 0; z < n; ++z) for (int x = 0; x < n; ++x) { uint32_t A = z*(n+1)+x,B = A+1,C = A+n+2,D = A+n+1; for (uint32_t k : {A,D,C,A,C,B}) gm.idx.push_back(k); }
    const int nc = 96, m = 24;
    for (int j = 0; j <= m; ++j) for (int i = 0; i <= nc; ++i) { float a = 2*kPi*i/nc, t = j/(float)m; float r0 = 11.f, R = 3.2f; float an = std::min(1.f,t*1.8f)*kPi*.5f; float y = -.02f + (t < .5556f ? R-R*std::cos(an) : R+(t-.5556f)*30.f), rr = r0 + R*std::sin(an); SimpleVertex v; v.pos = Vec3(std::sin(a)*rr,y+.002f,std::cos(a)*rr)*sc; v.nrm = Vec3(-std::sin(a)*std::sin(an),std::cos(an),-std::cos(a)*std::sin(an)); v.col = Vec3(.30f,.315f,.345f); v.tan[0]=127; v.tan[1]=v.tan[2]=0; v.tan[3]=127; cy.verts.push_back(v); }
    for (int j = 0; j < m; ++j) for (int i = 0; i < nc; ++i) { uint32_t A = j*(nc+1)+i,B = A+1,C = A+nc+1,D = C+1; uint32_t tt[2][3] = {{A,B,D},{A,D,C}}; for (auto& q : tt) { Vec3 g = cross(cy.verts[q[1]].pos-cy.verts[q[0]].pos,cy.verts[q[2]].pos-cy.verts[q[0]].pos); bool f = dot(g,cy.verts[q[0]].nrm) < 0; cy.idx.push_back(q[0]); cy.idx.push_back(f?q[2]:q[1]); cy.idx.push_back(f?q[1]:q[2]); } }
}

// Distance at which every corner of [lo,hi] fits a camera looking from dir at the box centre.
static float fitDist(const Vec3& lo, const Vec3& hi, const Vec3& dir, float fov, float aspect) {
    Vec3 c = (lo+hi)*.5f, fw = dir*-1.f, rg = normalizeSafe(cross(Vec3(0,1,0),fw),Vec3(1,0,0)), up = cross(fw,rg);
    float tv = std::tan(fov*.5f*DEG2RAD), th = tv*aspect, d = .2f;
    for (int k = 0; k < 8; ++k) { Vec3 q((k&1)?hi.x:lo.x,(k&2)?hi.y:lo.y,(k&4)?hi.z:lo.z); q = q-c;
        float x = std::fabs(dot(q,rg)), y = std::fabs(dot(q,up)), z = dot(q,fw); d = std::max(d, std::max(x/th, y/tv) - z); }
    return d*1.12f;
}
std::vector<ViewShot> autoShots(const Vec3& lo, const Vec3& hi, float aspect, float fov) {
    struct A { const char* n; float yaw, pitch; bool ov; } as[] = {
        {"a0_front34", .62f, .20f, false}, {"a1_front", 0, .08f, false}, {"a2_side", 1.5708f, .06f, false}, {"a3_back34", 2.55f, .24f, false},
        {"a4_back", 3.1416f, .10f, false}, {"a5_top", .45f, 1.15f, false}, {"a6_low", -.75f, .02f, false}, {"a7_data", .62f, .42f, true} };
    Vec3 c = (lo+hi)*.5f; std::vector<ViewShot> out;
    for (const A& a : as) { Vec3 dir(std::sin(a.yaw)*std::cos(a.pitch),std::sin(a.pitch),std::cos(a.yaw)*std::cos(a.pitch));
        ViewShot s; s.name = a.n; s.pose = 0; s.yaw = a.yaw; s.pitch = a.pitch; s.fov = fov; s.fx = c.x; s.fy = c.y; s.fz = c.z; s.overlay = a.ov;
        s.dist = fitDist(lo,hi,dir,fov,aspect); if (a.pitch < .05f) s.fy = lo.y+(hi.y-lo.y)*.5f; out.push_back(s); }
    return out;
}
float stageFor(const Vec3& lo, const Vec3& hi) { float r = length(hi-lo)*.5f; return std::max(1.f, r/2.2f); }

// gameplay data as lines
static void axisCircle(Renderer& g, const Vec3& c, const Vec3& ax, float r, const Vec3& col) {
    Vec3 u = normalizeSafe(cross(ax, std::fabs(ax.y) < .9f ? Vec3(0,1,0) : Vec3(1,0,0)),Vec3(1,0,0)), v = cross(ax,u); const int n = 28;
    for (int i = 0; i < n; ++i) { float a0 = 2*kPi*i/n, a1 = 2*kPi*(i+1)/n; g.line(c+u*(std::cos(a0)*r)+v*(std::sin(a0)*r), c+u*(std::cos(a1)*r)+v*(std::sin(a1)*r), col); }
}
static void drawThing(Renderer& g, const ThingData& t, float sc) {
    const Vec3 cCol(.2f,2.4f,2.6f), eCol(3.f,2.6f,.2f), aCol(.4f,3.f,.5f);
    for (const Shape3& s : t.collision) {
        if (s.kind == Shape3::Box) { Vec3 p[8]; for (int k = 0; k < 8; ++k) p[k] = s.a + rotate(s.rot, Vec3((k&1)?s.b.x:-s.b.x,(k&2)?s.b.y:-s.b.y,(k&4)?s.b.z:-s.b.z));
            for (int k = 0; k < 8; ++k) for (int b = 1; b < 8; b <<= 1) if (!(k&b)) g.line(p[k],p[k|b],cCol); }
        else if (s.kind == Shape3::Capsule) { Vec3 ax = normalizeSafe(s.b-s.a,Vec3(0,1,0)); axisCircle(g,s.a,ax,s.r,cCol); axisCircle(g,s.b,ax,s.r,cCol);
            Vec3 u = normalizeSafe(cross(ax, std::fabs(ax.y) < .9f ? Vec3(0,1,0) : Vec3(1,0,0)),Vec3(1,0,0)), v = cross(ax,u);
            for (Vec3 o : {u,u*-1.f,v,v*-1.f}) g.line(s.a+o*s.r, s.b+o*s.r, cCol);
            axisCircle(g,s.a-ax*(s.r*.7f),ax,s.r*.71f,cCol); axisCircle(g,s.b+ax*(s.r*.7f),ax,s.r*.71f,cCol); }
        else if (s.kind == Shape3::Sphere) { axisCircle(g,s.a,Vec3(1,0,0),s.r,cCol); axisCircle(g,s.a,Vec3(0,1,0),s.r,cCol); axisCircle(g,s.a,Vec3(0,0,1),s.r,cCol); }
        else { for (size_t i = 0; i < s.pts.size(); ++i) { g.lineCross(s.pts[i], .03f*sc, cCol); for (size_t j = i+1; j < s.pts.size(); ++j) g.line(s.pts[i], s.pts[j], cCol, .25f); } }
    }
    for (auto& e : t.edges) { g.line(e.first, e.second, eCol); g.lineCross(e.first,.03f*sc,eCol); g.lineCross(e.second,.03f*sc,eCol); }
    for (const Socket& s : t.sockets) { float L = .12f*sc; Vec3 p = s.pos; g.line(p,p+rotate(s.rot,Vec3(L,0,0)),Vec3(3,.3f,.3f)); g.line(p,p+rotate(s.rot,Vec3(0,L,0)),Vec3(.3f,3,.3f)); g.line(p,p+rotate(s.rot,Vec3(0,0,L)),Vec3(.4f,.6f,3.2f)); }
    for (const Action& a : t.actions) { Vec3 gp(a.pos.x, .01f, a.pos.z); axisCircle(g,gp,Vec3(0,1,0),a.radius,aCol); g.line(gp,a.pos,aCol);
        Vec3 f = normalizeSafe(Vec3(a.facing.x,0,a.facing.z),Vec3(0,0,1)), r = cross(Vec3(0,1,0),f), tip = gp+f*(a.radius*1.3f);
        g.line(gp,tip,aCol); g.line(tip,tip-f*(a.radius*.35f)+r*(a.radius*.25f),aCol); g.line(tip,tip-f*(a.radius*.35f)-r*(a.radius*.25f),aCol);
        for (const Socket& s : t.sockets) if (s.name == a.socket) g.line(a.pos, s.pos, aCol, .5f); }
}

int runViewer(const ViewSetup& vsIn, FILE* lg) {
    ViewSetup vs = vsIn;
    Window win; std::wstring title(vs.title.begin(), vs.title.end());
    if (!win.create(title.c_str(),vs.width,vs.height)) return 1;
    Renderer gfx; if (!gfx.init(win.hwnd(),win.width(),win.height())) { fprintf(lg,"init: %s\n",gfx.lastError().c_str()); return 1; }
    fprintf(lg,"window %dx%d\n",win.width(),win.height()); fflush(lg);
    std::vector<SurfaceTexture> st(vs.atlases);
    for (int k = 0; k < vs.atlases; ++k) { SurfaceMaps m; std::string e; if (!findSurfaceMaps(vs.mapDirs[k],m,e) || (m.tilesPerMetre = -1, !st[k].load(gfx.device(),gfx.context(),m,e))) { fprintf(lg,"surface: %s\n",e.c_str()); return 1; } }
    Vec3 blo, bhi; piecesBounds(blo, bhi);
    if (vs.shots.empty()) { vs.shots = autoShots(blo, bhi, (float)win.width()/win.height()); vs.stage = stageFor(blo, bhi); }
    SimpleMeshData gm, cy; stage(gm, cy, vs.stage);
    GpuMesh ground = gfx.createSimpleMesh(gm.verts,gm.idx), cyc = gfx.createSimpleMesh(cy.verts,cy.idx);
    std::vector<std::vector<GpuMesh>> meshes(vs.poses, std::vector<GpuMesh>(vs.atlases));
    for (int k = 0; k < vs.poses; ++k) { ViewPose vp; if (vs.pose) vs.pose(k, vp); else for (int a = 0; a < kMaxAtlases; ++a) { vp.rigid[a] = true; vp.o[a] = Vec3(0,0,0); vp.x[a] = Vec3(1,0,0); vp.y[a] = Vec3(0,1,0); vp.z[a] = Vec3(0,0,1); } for (int a = 0; a < vs.atlases; ++a) { SimpleMeshData md; posed(a,vp,md); meshes[k][a] = gfx.createSimpleMesh(md.verts,md.idx); } }
    gfx.post().motionBlur = false; gfx.post().dof = false; gfx.post().grain = 0; gfx.post().autoExposure = true; gfx.post().exposureComp = .35f; gfx.post().contrast = 1.0f; gfx.post().saturation = 1.0f; gfx.ao().radius = .25f; gfx.ao().intensity = 1.4f; gfx.ao().contactLen = .08f;
    const float step = 1/60.f; float t = 0; Vec3 ld = normalize(Vec3(-.50f,.80f,.62f));
    Sheet sheet; sheet.cols = std::min(5, (int)vs.shots.size()); sheet.tileW = 360; sheet.tileH = (int)(360.f*win.height()/win.width());   // the window may come up smaller than asked
    sheet.notes = vs.notes;
    for (size_t si = 0; si < vs.shots.size(); ++si) {
        if (vs.only >= 0 && (int)si != vs.only) continue; const ViewShot& s = vs.shots[si];
        for (int f = 0; f < (si == 0 || vs.only >= 0 ? 110 : 70); ++f) {
            if (!win.pumpMessages()) return 0; win.beginFrame(); t += step;
            Vec3 foc(s.fx,s.fy,s.fz); { float ka = s.yaw+(s.yaw > 0 ? .65f : -.55f)*.9f; if (std::fabs(s.yaw) > 1.8f) ka = s.yaw-.6f; ld = normalize(Vec3(std::sin(ka)*.80f,.78f,std::cos(ka)*.80f)); } Vec3 dir(std::sin(s.yaw)*std::cos(s.pitch),std::sin(s.pitch),std::cos(s.yaw)*std::cos(s.pitch)); Vec3 eye = foc+dir*s.dist; float asp = (float)win.width()/win.height();
            Mat4 V = matLookAtLH(eye,foc,Vec3(0,1,0)), PJ = matPerspectiveLH(s.fov*DEG2RAD,asp,.1f*vs.stage,300*vs.stage); Vec3 fw = normalize(foc-eye), rg = normalize(cross(Vec3(0,1,0),fw)), upv = cross(fw,rg);
            CascadeView cv; cv.camPos = eye; cv.camFwd = fw; cv.camRight = rg; cv.camUp = upv; cv.tanHalfFovY = std::tan(s.fov*.5f*DEG2RAD); cv.aspect = asp; cv.nearZ = .3f; cv.farZ = 14*vs.stage; cv.lightDir = ld; gfx.fitShadowCascades(cv);
            FrameConstants fc; fc.viewProj = V*PJ; fc.camPos[0]=eye.x; fc.camPos[1]=eye.y; fc.camPos[2]=eye.z; fc.camPos[3]=0; fc.lightDir[0]=ld.x; fc.lightDir[1]=ld.y; fc.lightDir[2]=ld.z; fc.lightDir[3]=1.0f; fc.lightColor[0]=1.55f; fc.lightColor[1]=1.47f; fc.lightColor[2]=1.34f; fc.lightColor[3]=.85f; fc.fog[0]=200; fc.fog[1]=900; fc.sky[0]=.46f; fc.sky[1]=.50f; fc.sky[2]=.56f;
            fc.camRight[0]=rg.x; fc.camRight[1]=rg.y; fc.camRight[2]=rg.z; fc.camRight[3]=cv.tanHalfFovY*asp; fc.camUp[0]=upv.x; fc.camUp[1]=upv.y; fc.camUp[2]=upv.z; fc.camUp[3]=cv.tanHalfFovY; fc.camFwd[0]=fw.x; fc.camFwd[1]=fw.y; fc.camFwd[2]=fw.z; gfx.setFrameConstants(fc);
            gfx.clearLights();
            { PunctualLight L; L.position = Vec3(1.9f,2.4f,-1.9f); L.range = 9; L.color = Vec3(1,.93f,.82f); L.intensity = 16; gfx.addLight(L); L.position = Vec3(-2.6f,1.7f,-1.2f); L.color = Vec3(.72f,.84f,1); L.intensity = 10; gfx.addLight(L); }
            auto things = [&](bool sh) { Material m; m.roughness = .8f; gfx.setMaterial(m); for (int a = 0; a < vs.atlases; ++a) { gfx.setSurface(&st[a]); gfx.drawStatic(meshes[s.pose][a],Mat4::identity(),Vec3(1,1,1),sh); } gfx.setSurface(nullptr); };
            auto floorD = [&](bool sh) { Material m; m.roughness = .7f; m.detailStrength = 0; gfx.setMaterial(m); gfx.drawStatic(ground,Mat4::identity(),Vec3(.55f,.55f,.55f),sh); if (!sh) gfx.drawStatic(cyc,Mat4::identity(),Vec3(.55f,.55f,.55f),sh); };
            for (int c = 0; c < kShadowCascades; ++c) { gfx.beginShadowPass(c); things(true); } gfx.prepareSpotShadows(eye);
            gfx.beginDepthPrepass(); floorD(true); things(true); gfx.endDepthPrepass(); gfx.beginScenePass(); gfx.drawSky(); floorD(false); things(false);
            if (s.overlay && vs.thing) { gfx.lineClear(); drawThing(gfx, *vs.thing, vs.stage); gfx.lineFlush(false); }
            gfx.present(false,step);
        }
        std::wstring nm(s.name.begin(), s.name.end()); nm += L".bmp"; gfx.saveScreenshot(nm.c_str());
        Image im; if (readBmp(s.name + ".bmp", im)) sheet.add(im, s.name); else fprintf(lg,"cannot read back %s.bmp\n",s.name.c_str());
    }
    if (!sheet.tiles.empty()) writePng(vs.sheet, sheet.compose());
    win.destroy(); return 0;
}
