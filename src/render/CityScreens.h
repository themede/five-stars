// =============================================================================
//  CityScreens.h - the lit screens of the city: textures, quads, light.
//
//  init() once, with the panels buildNySigns lists; update() once a frame before
//  anything is drawn; draw() in the depth prepass and in the colour pass.
//  At most two pictures (300 thousand pixels) go to the card in one frame.
// =============================================================================
#pragma once
#include "CityScreensAir.h"
#include "Renderer.h"
#include "Surface.h"

namespace pm {

class CityScreens {
public:
    bool init(Renderer& gfx, const std::vector<CityScreenPanel>& panels, std::string& error);
    void update(Renderer& gfx, const CityScreensFeed& feed, const Vec3& eye);
    // `night` 0..1 as TimesScreens takes it.
    void draw(Renderer& gfx, bool depth, float night) const;
    // The roof sign of a cab, both faces of it; `world` stands on the middle of the roof.
    void drawTaxi(Renderer& gfx, const Mat4& world, int cab, bool depth, float night) const;
    // The light of the nearest large ones on the pavement.
    int  lights(Renderer& gfx, const Vec3& eye, float dark, int most = 4) const;
    void release();
    double paintMs() const { return m_air.paintMs(); }
    static constexpr int kChannels = CityScreensAir::kChannels;

private:
    void ink(Renderer& gfx, int channel, float night) const;
    CityScreensAir m_air;
    std::vector<CityScreenPanel> m_panels;
    std::vector<int>             m_channel;
    SurfaceTexture m_tex[kChannels];
    GpuMesh m_quads[kChannels], m_cab[2];
    bool    m_shown[kChannels] = {};           // has a picture and somebody to see it
    bool    m_painted[kChannels] = {};
    double  m_cabs = -10;                      // when a roof sign was last drawn
    mutable bool m_cabDrawn = false;
};

} // namespace pm
