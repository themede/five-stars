#include "TimesScreens.h"
#include "../render/MeshBuilder.h"

namespace pm {
bool TimesScreens::create(Renderer& gfx, const City& city, const std::string& assets, std::string& error) {
    release();
    if (city.screens().empty()) return true;
    SimpleMeshData batch[CityScreen::sheets];
    for (const CityScreen& led : city.screens()) {
        // Keep the artwork close to its native aspect. Tall blades and long
        // marquees are panel arrays, each with independent creative.
        const int nx = std::max(1, int(led.width / led.height + .35f));
        const int ny = std::max(1, int(led.height / led.width + .35f));
        const Vec3 up(0,1,0), right = cross(led.normal, up);
        for (int x=0; x<nx; ++x) for (int y=0; y<ny; ++y) {
            int id = (led.variant + 3*x + 5*y) % CityScreen::posters;
            SimpleMeshData& m = batch[id/4];
            uint32_t i = uint32_t(m.verts.size());
            for (int j=0; j<4; ++j) {
                SimpleVertex v{};
                const float u = (j==1 || j==2) ? 1.f : 0.f, t = j>=2 ? 1.f : 0.f;
                v.pos = led.center + right * (((x+u)/nx-.5f)*led.width)
                                  + up * ((.5f-(y+t)/ny)*led.height);
                v.nrm = led.normal;
                v.col = Vec3(1);
                v.tan[0] = int8_t(right.x*127);
                v.tan[2] = int8_t(right.z*127);
                v.tan[3] = 127;
                v.uv[0] = (id%2)*.5f + .008f + .484f*u;
                v.uv[1] = ((id/2)%2)*.5f + .008f + .484f*t;
                m.verts.push_back(v);
            }
            m.idx.insert(m.idx.end(), {i,i+1,i+2,i,i+2,i+3});
        }
    }
    for (int i=0; i<CityScreen::sheets; ++i) {
        SurfaceMaps maps;
        maps.tilesPerMetre = -1;
        maps.albedo = assets+"\\materials\\screens\\screen"+std::to_string(i)+".png";
        if (!sheets[i].load(gfx.device(),gfx.context(),maps,error)) { release(); return false; }
        if (batch[i].idx.empty()) continue;
        panels[i] = gfx.createSimpleMesh(batch[i].verts,batch[i].idx);
        if (!panels[i].vb || !panels[i].ib) { release(); error="screen mesh allocation"; return false; }
    }
    return true;
}

void TimesScreens::draw(Renderer& gfx, bool depth, float night, float seconds) const {
    if (depth && !gfx.inDepthPrepass()) return;
    Material m;
    m.roughness=.35f;
    m.finish=StreetFinish::Led;
    m.emissive=lerpf(1.32f,.68f,night);
    for (int i=0; i<CityScreen::sheets; ++i) if (panels[i].vb) {
        if (!depth) {
            gfx.setMaterial(m);
            gfx.setSurface(&sheets[CityScreen::activePoster(i*4,seconds)/4]);
        }
        gfx.drawStatic(panels[i],Mat4::identity(),Vec3(1),depth);
    }
    if (!depth) gfx.setSurface(nullptr);
}

void TimesScreens::release() {
    for (int i=0;i<CityScreen::sheets;++i) { panels[i].release(); sheets[i].release(); }
}
}
