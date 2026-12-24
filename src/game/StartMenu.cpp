#include "StartMenu.h"
#include "../core/Math.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
const UiColor kInk(0.94f, 0.96f, 0.98f), kDim(0.60f, 0.66f, 0.74f), kGold(0.96f, 0.68f, 0.26f);

// A skyline at dusk, made of nothing but rectangles: three rows of towers, each
// paler with distance, a few lit windows, and the bridge.
void backdrop(DevUI& ui, float w, float h, float time) {
    const int bands = 48;
    for (int i = 0; i < bands; ++i) {
        const float t = (float)i / (float)(bands - 1);
        ui.fillRect(0, h * (float)i / bands, w, h / bands + 1.0f,
                    UiColor(lerpf(0.030f, 0.300f, t * t), lerpf(0.045f, 0.165f, t * t), lerpf(0.095f, 0.170f, t)));
    }
    const float ground = h * 0.86f;
    auto rnd = [](uint32_t n) { n = (n ^ (n >> 13)) * 0x5bd1e995u; n ^= n >> 15; return (float)(n & 0xffff) / 65535.0f; };
    for (int row = 0; row < 3; ++row) {
        const float shade = 0.150f - 0.055f * (float)row;
        const UiColor wall(shade * 0.95f, shade, shade * 1.35f);
        const float wide = w / (34.0f - 8.0f * (float)row);
        uint32_t id = 977u * (uint32_t)(row + 1);
        for (float x = -0.3f * wide; x < w; ++id) {
            const float bw = wide * (0.62f + 0.75f * rnd(id * 7u));
            const float mid = std::exp(-sq((x / w - 0.62f) / 0.26f));
            const float bh = h * (0.10f + 0.10f * rnd(id * 13u) + (0.36f - 0.10f * (float)row) * mid * (0.35f + 0.65f * rnd(id * 29u)));
            const float top = ground - bh;
            ui.fillRect(x, top, bw * 0.94f, h - top, wall);
            if (rnd(id * 31u) < 0.45f) ui.fillRect(x + bw * 0.18f, top - h * 0.022f, bw * 0.55f, h * 0.023f, wall);
            if (rnd(id * 37u) < 0.12f) ui.fillRect(x + bw * 0.45f, top - h * 0.075f, 2.0f, h * 0.076f, wall);
            if (row > 0) {
                const float cw = std::max(3.0f, bw / 9.0f), ch = cw * 1.5f;
                int n = 0;
                for (float yy = top + ch; yy < ground - ch; yy += ch * 1.55f)
                    for (float xx = x + cw * 0.6f; xx < x + bw * 0.94f - cw; xx += cw * 1.45f, ++n) {
                        const float r = rnd(id * 131u + (uint32_t)n * 17u);
                        if (r > 0.17f) continue;
                        const float on = 0.55f + 0.25f * std::sin(time * 0.35f + r * 90.0f);
                        ui.fillRect(xx, yy, cw * 0.62f, ch * 0.62f, UiColor(0.95f, 0.72f, 0.38f, 0.60f * on));
                    }
            }
            x += bw;
        }
    }
    ui.fillRect(0, ground, w, h - ground, UiColor(0.022f, 0.030f, 0.045f));
}
}

StartMenu::Box StartMenu::itemBox(int i, float w, float h, const DevUI& ui) const {
    const float s = std::max(ui.scale(), 0.75f), line = ui.lineHeight();
    const float ih = 2.0f * line + 20.0f * s, gap = 8.0f * s;
    const float all = (float)items.size() * (ih + gap);
    return { w * 0.07f, std::max(h * 0.52f - 0.5f * all, h * 0.24f) + (float)i * (ih + gap), std::min(w * 0.44f, 620.0f * s), ih };
}

int StartMenu::update(const DevUIInput& in, float w, float h, const DevUI& ui) {
    const int n = (int)items.size();
    if (n == 0) return -1;
    auto step = [&](int d) {
        for (int k = 0; k < n; ++k) {
            selected = (selected + d + n) % n;
            if (items[(size_t)selected].enabled) break;
        }
    };
    if (in.navDown) step(1);
    if (in.navUp) step(-1);
    for (int i = 0; i < n; ++i) {
        const Box b = itemBox(i, w, h, ui);
        if (in.mouseX < b.x || in.mouseX > b.x + b.w || in.mouseY < b.y || in.mouseY > b.y + b.h) continue;
        if (!items[(size_t)i].enabled) continue;
        selected = i;
        if (in.mouseClicked) return i;
    }
    return in.navActivate && items[(size_t)selected].enabled ? selected : -1;
}

void StartMenu::draw(DevUI& ui, float w, float h, float time) const {
    backdrop(ui, w, h, time);
    const float s = std::max(ui.scale(), 0.75f), line = ui.lineHeight();
    const float x = w * 0.07f;
    ui.fillRect(x, h * 0.12f, 44.0f * s, 4.0f * s, kGold);
    ui.textAt(x, h * 0.12f + 14.0f * s, L"PERSON", kInk);
    ui.textAt(x, h * 0.12f + 14.0f * s + line * 1.15f, L"Choose where to start", kDim);
    for (int i = 0; i < (int)items.size(); ++i) {
        const MenuItem& it = items[(size_t)i];
        const Box b = itemBox(i, w, h, ui);
        const bool on = i == selected && it.enabled;
        ui.fillRect(b.x, b.y, b.w, b.h, on ? UiColor(0.13f, 0.17f, 0.24f, 0.96f) : UiColor(0.045f, 0.058f, 0.080f, 0.88f));
        if (on) ui.fillRect(b.x, b.y, 4.0f * s, b.h, kGold);
        const float a = it.enabled ? 1.0f : 0.45f;
        ui.textAt(b.x + 18.0f * s, b.y + 8.0f * s, it.title.c_str(), UiColor(kInk.r, kInk.g, kInk.b, a));
        ui.textAt(b.x + 18.0f * s, b.y + 11.0f * s + line, it.line.c_str(), UiColor(kDim.r, kDim.g, kDim.b, a));
        if (!it.hint.empty()) ui.textRight(b.x + b.w - 14.0f * s, b.y + 8.0f * s, it.hint.c_str(), on ? kGold : kDim);
    }
    ui.textAt(x, h - 2.2f * line, L"Up / Down or mouse: choose      Enter: start      Esc: quit", kDim);
}

void drawLoading(DevUI& ui, float w, float h, const wchar_t* place, const wchar_t* what, float done) {
    backdrop(ui, w, h, 0.0f);
    const float s = std::max(ui.scale(), 0.75f), line = ui.lineHeight();
    const float x = w * 0.07f, y = h * 0.90f, bw = w * 0.86f;
    ui.textAt(x, y - line * 1.4f, place, kInk);
    ui.textRight(x + bw, y - line * 1.4f, what, kDim);
    ui.fillRect(x, y, bw, 5.0f * s, UiColor(0.12f, 0.15f, 0.20f));
    ui.fillRect(x, y, bw * saturate(done), 5.0f * s, kGold);
}

} // namespace pm
