#pragma once
#include "City.h"
#include "../render/Renderer.h"
#include "../render/Surface.h"
namespace pm {
class TimesScreens {
public:
    bool create(Renderer& gfx, const City& city, const std::string& assets, std::string& error);
    void draw(Renderer& gfx, bool depth, float night, float seconds) const;
    void release();
    const SurfaceTexture& posterSheet(int i) const { return sheets[i]; }
private:
    GpuMesh panels[CityScreen::sheets];
    SurfaceTexture sheets[CityScreen::sheets];
};
}
