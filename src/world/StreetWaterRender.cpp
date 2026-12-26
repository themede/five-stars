// StreetWater on the graphics card: two bytes a cell, the window as a torus.
#include "StreetWater.h"
#include "../gpu/Gfx.h"
#include <algorithm>
#include <cmath>

namespace pm {

bool StreetWater::createTexture(gpu::Device* dev) {
    gpu::TextureDesc td;
    td.width = td.height = (uint32_t)kN;
    td.format = VK_FORMAT_R8G8_UNORM;
    m_dev = dev;
    m_tex = dev->createTexture(td);
    m_dirty = true;
    return m_tex != nullptr;
}

void StreetWater::release() {
    if (m_tex) { m_tex->release(); m_tex = nullptr; }
}

void StreetWater::upload() {
    if (!m_tex || !m_dirty || m_site.empty()) return;
    m_dirty = false;
    // The square root keeps half a millimetre apart from none.
    const float k = 1.0f / settings.maxMM;
    for (int o = 0; o < kN * kN; ++o) {
        const float mm = cellMM(o);
        m_bytes[(size_t)o * 2] = mm > 0.0f ? (uint8_t)(std::sqrt(saturate(mm * k)) * 255.0f + 0.5f) : 0;
        // A stream is never smooth, but not foam either: that begins at 0.3 in the shader.
        const float run = m_site[o].run ? 60.0f * (float)m_site[o].run / 255.0f * saturate(mm - 1.0f) : 0.0f;
        m_bytes[(size_t)o * 2 + 1] = std::max(m_stir[o], (uint8_t)run);
    }
    m_dev->updateTexture(m_tex, 0, m_bytes.data());
}

} // namespace pm
