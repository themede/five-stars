#include "Minimap.h"
#include "../world/Roads.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {

bool alwaysShown(MapMarkKind k) {
    return k == MapMarkKind::You || k == MapMarkKind::Car || k == MapMarkKind::Cop;
}

UiColor markColor(MapMarkKind k) {
    switch (k) {
    case MapMarkKind::You:     return UiColor(0.45f, 0.92f, 1.00f, 1.0f);
    case MapMarkKind::Car:     return UiColor(1.00f, 0.72f, 0.28f, 1.0f);
    case MapMarkKind::Traffic: return UiColor(0.92f, 0.92f, 0.78f, 0.95f);
    case MapMarkKind::Wreck:   return UiColor(0.95f, 0.28f, 0.22f, 1.0f);
    case MapMarkKind::Cop:     return UiColor(0.28f, 0.48f, 1.00f, 1.0f);
    default:                   return UiColor(0.70f, 0.78f, 0.62f, 0.90f);
    }
}

} // namespace

void Minimap::draw(DevUI& ui, float x, float y, float size) const {
    if (size < 24.0f) return;
    const float r = size * 0.5f;
    const float cx = x + r, cy = y + r;

    // Square well, then concentric fills so the rim reads as a compass rose
    // rather than a window onto the rest of the HUD.
    ui.fillRect(x, y, size, size, settings.classes ? UiColor(0.075f, 0.085f, 0.105f, 0.86f) : UiColor(0.03f, 0.04f, 0.05f, 0.55f));
    const int rings = 14;
    for (int i = settings.classes ? -1 : rings; i >= 0; --i) {
        const float t = (float)i / (float)rings;
        const float s = size * t;
        const float a = lerpf(0.78f, 0.22f, t);
        ui.fillRect(cx - s * 0.5f, cy - s * 0.5f, s, s,
                    UiColor(0.05f, 0.07f, 0.09f, a * 0.35f));
    }
    ui.strokeRect(x, y, size, size, UiColor(0.38f, 0.46f, 0.55f, 0.85f), 1.5f);

    rebuildCache();
    const UiColor roadCol(0.42f, 0.48f, 0.40f, 0.85f);
    const bool fogOn = settings.fog && revealedCells() > 0;
    if (settings.classes) {
        const float ppm = size * 0.5f / std::max(settings.range, 1.0f);
        const int order[4] = { (int)RoadClass::Street, (int)RoadClass::Avenue, (int)RoadClass::Ramp, (int)RoadClass::Highway };
        const UiColor col[4] = { UiColor(0.42f, 0.45f, 0.49f, 0.95f), UiColor(0.60f, 0.63f, 0.68f, 0.95f),
                                 UiColor(0.76f, 0.54f, 0.24f, 1.0f), UiColor(0.96f, 0.68f, 0.26f, 1.0f) };
        for (int k = 0; k < 4; ++k)
            for (int pass = k < 2 ? 1 : 0; pass < 2; ++pass)
                for (const RoadSeg& s : m_cachedRoads) {
                    if (s.cls != order[k]) continue;
                    float ax, ay, bx, by;
                    if (!worldToMap(s.a, x, y, size, ax, ay) || !worldToMap(s.b, x, y, size, bx, by)) continue;
                    const float w = std::max(2.0f * s.half * ppm, 1.6f);
                    ui.line2(ax, ay, bx, by, pass ? col[k] : UiColor(0.04f, 0.05f, 0.06f, 1.0f), pass ? w : w + 2.5f);
                }
    }
    if (m_route)
        for (size_t i = 0; i + 1 < m_route->size(); ++i) {
            const Vec3 &p = (*m_route)[i], &q = (*m_route)[i + 1];
            Vec3 a, b;
            if (!clipToDisc(p, q, a, b)) {
                if (lengthXZ(p - m_origin) > settings.range * 3.0f && i > 4) break;
                continue;
            }
            float ax, ay, bx, by;
            if (worldToMap(a, x, y, size, ax, ay) && worldToMap(b, x, y, size, bx, by))
                ui.line2(ax, ay, bx, by, UiColor(0.30f, 0.72f, 1.0f, 0.95f), 4.0f);
        }
    if (m_marker) {
        float dx, dy;
        worldToDisc(*m_marker, dx, dy);
        const float d = std::sqrt(dx * dx + dy * dy), k = d > 0.94f ? 0.94f / d : 1.0f;
        const float mx = cx + dx * k * r, my = cy - dy * k * r;
        ui.fillRect(mx - 6, my - 6, 12, 12, UiColor(0, 0, 0, 0.8f));
        ui.fillRect(mx - 4.5f, my - 4.5f, 9, 9, UiColor(0.98f, 0.30f, 0.42f, 1.0f));
    }
    for (size_t i = 0; !settings.classes && i < m_cachedRoads.size(); ++i) {
        const Vec3 mid = (m_cachedRoads[i].a + m_cachedRoads[i].b) * 0.5f;
        if (fogOn && !revealed(mid)) continue;
        float ax, ay, bx, by;
        if (!worldToMap(m_cachedRoads[i].a, x, y, size, ax, ay)) continue;
        if (!worldToMap(m_cachedRoads[i].b, x, y, size, bx, by)) continue;
        ui.line2(ax, ay, bx, by, roadCol, 1.6f);
    }

    if (!settings.classes) {
        ui.line2(cx - 5.0f, cy, cx + 5.0f, cy, UiColor(0.55f, 0.60f, 0.55f, 0.35f), 1.0f);
        ui.line2(cx, cy - 5.0f, cx, cy + 5.0f, UiColor(0.55f, 0.60f, 0.55f, 0.35f), 1.0f);
    }

    for (size_t i = 0; i < m_marks.size(); ++i) {
        const MapMark& m = m_marks[i];
        if (settings.fog && !alwaysShown(m.kind) && !revealed(m.pos) && revealedCells() > 0)
            continue;
        float mx, my;
        if (!worldToMap(m.pos, x, y, size, mx, my)) continue;
        const UiColor col = markColor(m.kind);
        const float s = (m.kind == MapMarkKind::You) ? 5.0f
                      : (m.kind == MapMarkKind::Cop) ? 4.0f
                      : (m.kind == MapMarkKind::Car || m.kind == MapMarkKind::Wreck) ? 3.5f
                      : 2.2f;
        if (settings.classes && m.kind == MapMarkKind::You) {
            // The same arrow as on the big map.
            const float face = settings.rotate ? wrapPi(m.yaw - m_yaw) : m.yaw, R = 9.0f;
            auto at = [&](float a, float d, float& px, float& py) { px = mx + std::sin(face + a) * d; py = my - std::cos(face + a) * d; };
            float fx, fy, lx, ly, rx, ry;
            at(0, R, fx, fy); at(2.45f, R, rx, ry); at(-2.45f, R, lx, ly);
            for (int p = 0; p < 2; ++p) {
                const UiColor c = p ? UiColor(1, 1, 1, 1) : UiColor(0, 0, 0, 0.9f);
                const float t = p ? 2.6f : 5.5f;
                ui.line2(fx, fy, lx, ly, c, t); ui.line2(fx, fy, rx, ry, c, t); ui.line2(mx, my, fx, fy, c, t);
            }
            continue;
        }
        ui.fillRect(mx - s * 0.5f, my - s * 0.5f, s, s, col);

        if (m.kind == MapMarkKind::You || m.kind == MapMarkKind::Car ||
            m.kind == MapMarkKind::Cop) {
            float face = m.yaw;
            if (settings.rotate) face = wrapPi(m.yaw - m_yaw);
            const float fx = std::sin(face);
            const float fy = -std::cos(face);
            ui.line2(mx, my, mx + fx * 8.0f, my + fy * 8.0f, col, 1.8f);
        }
    }

    const wchar_t* tip = settings.rotate ? L"^" : L"N";
    ui.textAt(cx - ui.charWidth() * 0.5f, y + 3.0f, tip,
              UiColor(0.85f, 0.88f, 0.70f, 0.9f));
}

} // namespace pm
