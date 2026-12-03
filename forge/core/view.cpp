// view.cpp - see view.h. Stage, light and post settings as the soldier preview had them.
#include "view.h"
#include "draft.h"
#include "../../src/core/Window.h"
#include "../../src/render/Renderer.h"
#include "../../src/render/MeshBuilder.h"
#include "../../src/render/Lighting.h"
#include "../../src/render/DevUI.h"

// floor and a curved backdrop that rises behind it
static void stage(SimpleMeshData& gm, SimpleMeshData& cy, float sc) {
    const int n = 8; for (int z = 0; z <= n; ++z) for (int x = 0; x <= n; ++x) { SimpleVertex v; v.pos = Vec3(lerpf(-12.5f,12.5f,x/(float)n),0,lerpf(-12.5f,12.5f,z/(float)n))*sc; v.nrm = Vec3(0,1,0); v.col = Vec3(.30f,.315f,.345f); v.uv[0]=v.pos.x; v.uv[1]=v.pos.z; v.tan[0]=127; v.tan[1]=v.tan[2]=0; v.tan[3]=127; gm.verts.push_back(v); }
    for (int z = 0; z < n; ++z) for (int x = 0; x < n; ++x) { uint32_t A = z*(n+1)+x,B = A+1,C = A+n+2,D = A+n+1; for (uint32_t k : {A,D,C,A,C,B}) gm.idx.push_back(k); }
    const int nc = 96, m = 24;
    for (int j = 0; j <= m; ++j) for (int i = 0; i <= nc; ++i) { float a = 2*kPi*i/nc, t = j/(float)m; float r0 = 11.f, R = 3.2f; float an = std::min(1.f,t*1.8f)*kPi*.5f; float y = -.02f + (t < .5556f ? R-R*std::cos(an) : R+(t-.5556f)*30.f), rr = r0 + R*std::sin(an); SimpleVertex v; v.pos = Vec3(std::sin(a)*rr,y+.002f,std::cos(a)*rr)*sc; v.nrm = Vec3(-std::sin(a)*std::sin(an),std::cos(an),-std::cos(a)*std::sin(an)); v.col = Vec3(.30f,.315f,.345f); v.tan[0]=127; v.tan[1]=v.tan[2]=0; v.tan[3]=127; cy.verts.push_back(v); }
    for (int j = 0; j < m; ++j) for (int i = 0; i < nc; ++i) { uint32_t A = j*(nc+1)+i,B = A+1,C = A+nc+1,D = C+1; uint32_t tt[2][3] = {{A,B,D},{A,D,C}}; for (auto& q : tt) { Vec3 g = cross(cy.verts[q[1]].pos-cy.verts[q[0]].pos,cy.verts[q[2]].pos-cy.verts[q[0]].pos); bool f = dot(g,cy.verts[q[0]].nrm) < 0; cy.idx.push_back(q[0]); cy.idx.push_back(f?q[2]:q[1]); cy.idx.push_back(f?q[1]:q[2]); } }
}

// Distance at which every corner of [lo,hi] fits a camera looking from dir at c.
static float fitDist(const Vec3& lo, const Vec3& hi, const Vec3& c, const Vec3& dir, float fov, float aspect) {
    Vec3 fw = dir*-1.f, rg = normalizeSafe(cross(Vec3(0,1,0),fw),Vec3(1,0,0)), up = cross(fw,rg);
    float tv = std::tan(fov*.5f*DEG2RAD), th = tv*aspect, d = .2f;
    for (int k = 0; k < 8; ++k) { Vec3 q((k&1)?hi.x:lo.x,(k&2)?hi.y:lo.y,(k&4)?hi.z:lo.z); q = q-c;
        float x = std::fabs(dot(q,rg)), y = std::fabs(dot(q,up)), z = dot(q,fw); d = std::max(d, std::max(x/th, y/tv) - z); }
    return d*1.12f;
}
static Vec3 viewDir(float yaw, float pitch) { return Vec3(std::sin(yaw)*std::cos(pitch), std::sin(pitch), std::cos(yaw)*std::cos(pitch)); }
static ViewShot framed(const char* name, float yaw, float pitch, const Vec3& lo, const Vec3& hi, float aspect, float fov) {
    Vec3 c = (lo+hi)*.5f; ViewShot s; s.name = name; s.pose = 0; s.yaw = yaw; s.pitch = pitch; s.fov = fov; s.fx = c.x; s.fy = c.y; s.fz = c.z;
    s.dist = fitDist(lo, hi, c, viewDir(yaw, pitch), fov, aspect); return s;
}
std::vector<ViewShot> autoShots(const Vec3& lo, const Vec3& hi, float aspect, float fov, const Vec3* focus) {
    std::vector<ViewShot> out = { framed("front34", .62f, .20f, lo, hi, aspect, fov), framed("front", 0, .08f, lo, hi, aspect, fov), framed("side", 1.5708f, .06f, lo, hi, aspect, fov),
                                  framed("back34", 2.55f, .24f, lo, hi, aspect, fov) };
    // close-up: a third of the thing's size around the focus, from the front three quarter
    Vec3 sz = hi - lo, f = focus ? *focus : Vec3(lo.x + sz.x*.70f, lo.y + sz.y*.72f, hi.z - sz.z*.15f); float r = std::max(.05f, std::max(sz.x, std::max(sz.y, sz.z)) * .17f);
    Vec3 cl = f - Vec3(r,r,r), ch = f + Vec3(r,r,r); ViewShot c = framed("close", .45f, .18f, cl, ch, aspect, fov); c.fx = f.x; c.fy = f.y; c.fz = f.z; out.push_back(c);
    return out;
}
std::vector<ViewShot> sheetShots(const std::vector<ViewShot>& own, const Vec3& lo, const Vec3& hi, float aspect, bool hasThing, const float lodDist[3], int levels, const Vec3* focus) {
    const float fov = 30; std::vector<ViewShot> out = own.empty() ? autoShots(lo, hi, aspect, fov, focus) : own;
    ViewShot b = framed("backlit", 2.8f, .10f, lo, hi, aspect, fov); b.light = kBacklit; out.push_back(b);
    ViewShot n = framed("night", .62f, .16f, lo, hi, aspect, fov); n.light = kNight; out.push_back(n);
    ViewShot f = framed("far15", .62f, .12f, lo, hi, aspect, fov); f.dist = std::max(15.f, f.dist);
    int lv = 0; for (int k = 1; k < levels && k < 3; ++k) if (lodDist[k] > 0 && f.dist >= lodDist[k]) lv = k; f.lod = lv;
    char nm[32]; snprintf(nm, sizeof nm, "far%.0f_lod%d", f.dist, lv); f.name = nm; out.push_back(f);
    if (hasThing) { ViewShot d = framed("data", .62f, .42f, lo, hi, aspect, fov); d.overlay = true; out.push_back(d); }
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

static std::wstring wide(const std::string& s) {
    if (s.empty()) return std::wstring(); int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0'); MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n); return w;
}
static void toSimple(const DMesh& m, SimpleMeshData& md) {
    md.verts.resize(m.v.size()); md.idx = m.ix;
    for (size_t i = 0; i < m.v.size(); ++i) { const DVtx& q = m.v[i]; SimpleVertex& s = md.verts[i]; s.pos = q.p; s.nrm = q.n; s.col = Vec3(1,1,1); s.uv[0] = q.uv[0]; s.uv[1] = q.uv[1]; for (int k = 0; k < 4; ++k) s.tan[k] = q.tan[k]; }
}

struct Viewer::Impl {
    Window win; Renderer gfx; DevUI ui; bool open = false, uiOk = false;
    std::vector<SurfaceTexture> st; std::vector<std::vector<GpuMesh>> meshes, lods; GpuMesh ground, cyc;
    float stageSc = 1; Vec3 lo, hi; ThingData thing; bool hasThing = false; bool loaded = false;
    std::vector<ViewShot> shots;
    // live camera
    float yaw = .62f, pitch = .2f, dist = 3, fov = 30; Vec3 foc; int light = kDay; bool data = false; double t = 0;
    void release() { for (auto& p : meshes) for (GpuMesh& g : p) g.release(); for (auto& p : lods) for (GpuMesh& g : p) g.release(); meshes.clear(); lods.clear();
        for (SurfaceTexture& s : st) s.release(); st.clear(); ground.release(); cyc.release(); loaded = false; }
    void draw(const ViewShot& s, float dt) {
        win.beginFrame(); t += dt;
        Vec3 foc(s.fx,s.fy,s.fz), dir = viewDir(s.yaw, s.pitch), eye = foc+dir*s.dist; float asp = (float)win.width()/win.height();
        Mat4 V = matLookAtLH(eye,foc,Vec3(0,1,0)), PJ = matPerspectiveLH(s.fov*DEG2RAD,asp,.1f*stageSc,300*stageSc); Vec3 fw = normalize(foc-eye), rg = normalize(cross(Vec3(0,1,0),fw)), upv = cross(fw,rg);
        FrameConstants fc; fc.viewProj = V*PJ; fc.camPos[0]=eye.x; fc.camPos[1]=eye.y; fc.camPos[2]=eye.z; fc.camPos[3]=0;
        fc.camRight[0]=rg.x; fc.camRight[1]=rg.y; fc.camRight[2]=rg.z; fc.camRight[3]=std::tan(s.fov*.5f*DEG2RAD)*asp; fc.camUp[0]=upv.x; fc.camUp[1]=upv.y; fc.camUp[2]=upv.z; fc.camUp[3]=std::tan(s.fov*.5f*DEG2RAD); fc.camFwd[0]=fw.x; fc.camFwd[1]=fw.y; fc.camFwd[2]=fw.z;
        Vec3 ld; gfx.clearLights(); gfx.post().sceneEV = 0;
        if (s.light == kNight) {
            LightingState L = evaluateLighting(23.f); applyLightingTo(fc.lightDir, fc.lightColor, fc.sky, fc.fog, L); fc.fog[0] = 200; fc.fog[1] = 900; gfx.post().sceneEV = L.exposureHint;
            ld = Vec3(fc.lightDir[0], fc.lightDir[1], fc.lightDir[2]);
            Vec3 c = (lo+hi)*.5f, sz = hi-lo; PunctualLight P; P.position = Vec3(c.x - sz.x*.35f - .6f, hi.y + 1.9f, c.z + sz.z*.5f + 1.1f); P.range = 9*stageSc; P.color = Vec3(1,.78f,.52f); P.intensity = 26; gfx.addLight(P);
        } else {
            float ka = s.yaw+(s.yaw > 0 ? .65f : -.55f)*.9f; if (std::fabs(s.yaw) > 1.8f) ka = s.yaw-.6f; ld = normalize(Vec3(std::sin(ka)*.80f,.78f,std::cos(ka)*.80f));
            if (s.light == kBacklit) ld = normalize(Vec3(-dir.x, 0, -dir.z)*.85f + Vec3(0,.42f,0));
            fc.lightDir[0]=ld.x; fc.lightDir[1]=ld.y; fc.lightDir[2]=ld.z; fc.lightDir[3]=1.0f; fc.lightColor[0]=1.55f; fc.lightColor[1]=1.47f; fc.lightColor[2]=1.34f; fc.lightColor[3]=.85f; fc.fog[0]=200; fc.fog[1]=900; fc.sky[0]=.46f; fc.sky[1]=.50f; fc.sky[2]=.56f;
            PunctualLight L; L.position = Vec3(1.9f,2.4f,-1.9f)*stageSc; L.range = 9*stageSc; L.color = Vec3(1,.93f,.82f); L.intensity = s.light == kBacklit ? 5.f : 16.f; gfx.addLight(L);
            L.position = Vec3(-2.6f,1.7f,-1.2f)*stageSc; L.color = Vec3(.72f,.84f,1); L.intensity = s.light == kBacklit ? 3.f : 10.f; gfx.addLight(L);
        }
        gfx.setFrameConstants(fc);
        CascadeView cv; cv.camPos = eye; cv.camFwd = fw; cv.camRight = rg; cv.camUp = upv; cv.tanHalfFovY = std::tan(s.fov*.5f*DEG2RAD); cv.aspect = asp; cv.nearZ = .3f; cv.farZ = std::max(14*stageSc, s.dist*1.6f); cv.lightDir = ld; gfx.fitShadowCascades(cv);
        int lv = (s.lod > 0 && s.lod < (int)lods.size() + 1 && !lods.empty()) ? s.lod : 0; int pose = std::min(s.pose, (int)meshes.size()-1);
        const std::vector<GpuMesh>& M = lv ? lods[lv-1] : meshes[pose];
        auto things = [&](bool sh) { Material m; m.roughness = .8f; gfx.setMaterial(m); for (size_t a = 0; a < M.size(); ++a) { gfx.setSurface(&st[a]); gfx.drawStatic(M[a],Mat4::identity(),Vec3(1,1,1),sh); } gfx.setSurface(nullptr); };
        auto floorD = [&](bool sh) { Material m; m.roughness = .7f; m.detailStrength = 0; gfx.setMaterial(m); gfx.drawStatic(ground,Mat4::identity(),Vec3(.55f,.55f,.55f),sh); if (!sh) gfx.drawStatic(cyc,Mat4::identity(),Vec3(.55f,.55f,.55f),sh); };
        for (int c = 0; c < kShadowCascades; ++c) { gfx.beginShadowPass(c); things(true); } gfx.prepareSpotShadows(eye);
        gfx.beginDepthPrepass(); floorD(true); things(true); gfx.endDepthPrepass(); gfx.beginScenePass(); gfx.drawSky(); floorD(false); things(false);
        if (s.overlay && hasThing) { gfx.lineClear(); drawThing(gfx, thing, stageSc); gfx.lineFlush(false); }
        gfx.present(false, dt);
    }
};

Viewer::Viewer() : m(new Impl) {}
Viewer::~Viewer() { close(); delete m; }
int Viewer::width() const { return m->win.width(); }
int Viewer::height() const { return m->win.height(); }
bool Viewer::open(const std::string& title, int w, int h, std::string& err) {
    if (m->open) return true;
    if (!m->win.create(wide(title).c_str(), w, h)) { err = "cannot open the window"; return false; }
    m->win.setClickToCapture(false);
    if (!m->gfx.init(m->win.hwnd(), m->win.width(), m->win.height())) { err = "renderer: " + m->gfx.lastError(); m->win.destroy(); return false; }
    PostSettings& p = m->gfx.post(); p.motionBlur = false; p.dof = false; p.grain = 0; p.autoExposure = true; p.exposureComp = .35f; p.contrast = 1.0f; p.saturation = 1.0f;
    m->gfx.ao().radius = .25f; m->gfx.ao().intensity = 1.4f; m->gfx.ao().contactLen = .08f;
    m->uiOk = m->ui.init(m->gfx.device(), m->gfx.device(), m->gfx.shaderDir());
    m->open = true; return true;
}
void Viewer::close() { if (!m->open) return; m->release(); if (m->uiOk) m->ui.shutdown(); m->gfx.setOverlay(nullptr, nullptr); m->gfx.shutdown(); m->win.destroy(); m->open = false; }

bool Viewer::load(const Draft& d, std::string& err) {
    std::vector<SurfaceTexture> st(d.atlases);
    for (int k = 0; k < d.atlases; ++k) { SurfaceMaps mp; std::string e; if (!findSurfaceMaps(d.mapDirs[k], mp, e) || (mp.tilesPerMetre = -1, !st[k].load(m->gfx.device(), m->gfx.device(), mp, e))) { for (SurfaceTexture& s : st) s.release(); err = "maps: " + e; return false; } }
    m->release(); m->st = std::move(st);
    for (auto& p : d.pose) { std::vector<GpuMesh> row; for (const DMesh& dm : p) { SimpleMeshData md; toSimple(dm, md); row.push_back(m->gfx.createSimpleMesh(md.verts, md.idx)); } m->meshes.push_back(row); }
    for (size_t l = 1; l < d.lod.size(); ++l) { std::vector<GpuMesh> row; for (const DMesh& dm : d.lod[l]) { SimpleMeshData md; toSimple(dm, md); row.push_back(m->gfx.createSimpleMesh(md.verts, md.idx)); } m->lods.push_back(row); }
    float sc = stageFor(d.lo, d.hi); if (sc != m->stageSc || !m->ground.vb) { SimpleMeshData gm, cy; stage(gm, cy, sc); m->ground = m->gfx.createSimpleMesh(gm.verts, gm.idx); m->cyc = m->gfx.createSimpleMesh(cy.verts, cy.idx); }
    m->stageSc = sc; m->lo = d.lo; m->hi = d.hi; m->hasThing = d.hasThing; m->thing = d.thing; m->loaded = true;
    return true;
}
void Viewer::setShots(const std::vector<ViewShot>& s) {
    bool first = m->shots.empty(); m->shots = s;
    if (first && !s.empty()) { m->yaw = s[0].yaw; m->pitch = s[0].pitch; m->dist = s[0].dist; m->fov = s[0].fov; m->foc = Vec3(s[0].fx, s[0].fy, s[0].fz); }
}

bool Viewer::shot(const ViewShot& s, Image& out, int frames) {
    if (!m->open || !m->loaded) return false;
    // Settled fast: exposure adapts at once, and the TAA history is a plain
    // average of the jittered frames since the reset (feedback 1 - 1/n), so 16
    // frames give 16 samples per pixel instead of the 70+ the default 0.94 needs.
    PostSettings& p = m->gfx.post(); float up = p.adaptUp, down = p.adaptDown, fb = p.taaFeedback;
    p.adaptUp = p.adaptDown = 400.f; m->gfx.setOverlay(nullptr, nullptr); m->gfx.postfx().resetHistory();
    for (int f = 0; f < frames; ++f) { if (!m->win.pumpMessages()) { p.adaptUp = up; p.adaptDown = down; p.taaFeedback = fb; return false; }
        p.taaFeedback = std::min(fb, 1.f - 1.f/(f+1)); m->draw(s, 1/60.f); }
    p.adaptUp = up; p.adaptDown = down; p.taaFeedback = fb;
    std::vector<uint8_t> rgba; gpu::Device* dev = m->gfx.device();
    if (!dev->backbuffer() || !dev->readPixels(dev->backbuffer(), rgba)) return false;
    int w = (int)dev->backbuffer()->width(), h = (int)dev->backbuffer()->height(); out = Image(w, h, 3);
    for (size_t i = 0, n = (size_t)w*h; i < n; ++i) { out.px[i*3] = rgba[i*4]; out.px[i*3+1] = rgba[i*4+1]; out.px[i*3+2] = rgba[i*4+2]; }
    return true;
}

bool Viewer::frame(const std::vector<std::string>& status, const std::vector<std::string>& errors, int* key) {
    if (key) *key = 0; if (!m->open) return false;
    if (!m->win.pumpMessages()) return false;
    Window& w = m->win;
    if (w.keyDown(VK_LBUTTON) && !(m->uiOk && m->ui.wantsMouse())) { m->yaw -= w.mouseDX()*.006f; m->pitch = clampf(m->pitch + w.mouseDY()*.005f, -.15f, 1.45f); }
    if (w.keyDown(VK_RBUTTON)) { Vec3 dir = viewDir(m->yaw, m->pitch), fw = dir*-1.f, rg = normalizeSafe(cross(Vec3(0,1,0),fw),Vec3(1,0,0)), up = cross(fw,rg); float k = m->dist*.0012f; m->foc = m->foc - rg*(w.mouseDX()*k) + up*(w.mouseDY()*k); }
    if (w.wheel() != 0) m->dist = clampf(m->dist * std::pow(.88f, w.wheel()), .05f, 400.f);
    for (int i = 0; i < 9; ++i) if (w.keyPressed('1'+i) && i < (int)m->shots.size()) { const ViewShot& s = m->shots[i]; m->yaw = s.yaw; m->pitch = s.pitch; m->dist = s.dist; m->fov = s.fov; m->foc = Vec3(s.fx,s.fy,s.fz); m->light = s.light; m->data = s.overlay; }
    if (w.keyPressed('L')) m->light = (m->light + 1) % 3;
    if (w.keyPressed('D')) m->data = !m->data;
    if (key) { if (w.keyPressed('R')) *key = 'R'; else if (w.keyPressed('S')) *key = 'S'; else if (w.keyPressed(VK_ESCAPE)) *key = 27; }
    if (m->uiOk) {
        DevUIInput in; in.mouseX = w.mouseX(); in.mouseY = w.mouseY();
        m->ui.begin(w.width(), w.height(), in);
        float y = 8, lh = m->ui.lineHeight() + 2, wd = 0; for (const std::string& s : status) wd = std::max(wd, m->ui.measureText(wide(s).c_str()));
        if (!status.empty()) m->ui.fillRect(4, 4, wd + 12, lh*status.size() + 8, UiColor(0,0,0,.55f));
        for (const std::string& s : status) { m->ui.textAt(10, y, wide(s).c_str(), UiColor(.92f,.94f,.98f)); y += lh; }
        if (!errors.empty()) { float ey = y + 10, ew = 0; for (const std::string& s : errors) ew = std::max(ew, m->ui.measureText(wide(s).c_str()));
            m->ui.fillRect(4, ey - 4, ew + 12, lh*errors.size() + 8, UiColor(.25f,0,0,.8f));
            for (const std::string& s : errors) { m->ui.textAt(10, ey, wide(s).c_str(), UiColor(1,.55f,.5f)); ey += lh; } }
        m->ui.textAt(10, (float)w.height() - lh - 6, L"mouse: left orbit, right pan, wheel zoom   1-9 shots  L light  D data  R rebuild  S sheet  Esc quit", UiColor(.75f,.78f,.84f));
        m->ui.end(); m->gfx.setOverlay([](void* u, int ww, int hh) { ((DevUI*)u)->render(ww, hh); }, &m->ui);
    }
    if (m->loaded) { ViewShot s; s.name = "live"; s.pose = 0; s.yaw = m->yaw; s.pitch = m->pitch; s.dist = m->dist; s.fov = m->fov; s.fx = m->foc.x; s.fy = m->foc.y; s.fz = m->foc.z; s.light = m->light; s.overlay = m->data; m->draw(s, 1/60.f); }
    else { m->win.beginFrame(); m->gfx.beginScenePass(); m->gfx.drawSky(); m->gfx.present(false, 1/60.f); }
    return true;
}

bool Viewer::grab(Image& out) {
    if (!m->open) return false; std::vector<uint8_t> rgba; gpu::Device* dev = m->gfx.device();
    if (!dev->backbuffer() || !dev->readPixels(dev->backbuffer(), rgba)) return false;
    int w = (int)dev->backbuffer()->width(), h = (int)dev->backbuffer()->height(); out = Image(w, h, 3);
    for (size_t i = 0, n = (size_t)w*h; i < n; ++i) { out.px[i*3] = rgba[i*4]; out.px[i*3+1] = rgba[i*4+1]; out.px[i*3+2] = rgba[i*4+2]; }
    return true;
}

void draftSoup(const Draft& d, int level, Soup& out) {
    out = Soup(); const std::vector<DMesh>& row = (level > 0 && level < (int)d.lod.size()) ? d.lod[level] : d.pose[0];
    for (const DMesh& m : row) { uint32_t b = (uint32_t)out.p.size(); for (const DVtx& v : m.v) out.p.push_back(v.p); for (uint32_t i : m.ix) out.ix.push_back(b + i); }
}

Image sheetImage(const Draft& d, const std::vector<std::string>& names, const std::vector<Image>& renders, const std::vector<std::string>& head) {
    Sheet sh; int rw = renders.empty() ? 1000 : renders[0].w, rh = renders.empty() ? 1250 : renders[0].h;
    sh.tileW = 360; sh.tileH = (int)(360.f*rh/rw); int n = (int)renders.size() + (int)d.tiles.size(); sh.cols = n <= 12 ? 4 : n <= 15 ? 5 : 6;
    for (size_t i = 0; i < renders.size(); ++i) sh.add(renders[i], i < names.size() ? names[i] : "");
    for (const DTile& t : d.tiles) sh.add(fitted(t.im, sh.tileW, sh.tileH), t.name);
    for (const std::string& s : head) { sh.notes.push_back(s); sh.noteLevel.push_back(-1); }
    for (const std::string& s : d.notes) { sh.notes.push_back(s); sh.noteLevel.push_back(-2); }
    for (const CheckLine& l : d.report.lines) { char b[16]; snprintf(b, sizeof b, "%-5s", Report::levelName(l.level)); sh.notes.push_back(std::string(b) + " " + l.name + ": " + l.text); sh.noteLevel.push_back(l.level == kNA ? -1 : l.level); }
    if (!d.params.empty()) { std::string s = "knobs:"; char b[96];
        for (const Param& p : d.params) { if (p.integer) snprintf(b, sizeof b, " %s=%d [%d..%d]%s", p.key.c_str(), (int)p.value, (int)p.lo, (int)p.hi, p.set ? "*" : ""); else snprintf(b, sizeof b, " %s=%g [%g..%g]%s", p.key.c_str(), p.value, p.lo, p.hi, p.set ? "*" : ""); s += b; }
        sh.notes.push_back(s); sh.noteLevel.push_back(-1); }
    return sh.compose();
}
