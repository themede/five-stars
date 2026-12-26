// MinimapDraw.cpp - the small map, painted. The ground, the streets by what they carry,
// the way to the marker in the one blue of the screen, and on top only what matters to
// him: himself, his car, the police, the others who play. Walkers are not drawn at all
// and passing cars are faint, or the map is a swarm.
#include "Minimap.h"
#include "../world/Roads.h"
#include "Look.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
const UiColor kSea(0.065f, 0.140f, 0.205f), kLand(0.120f, 0.132f, 0.156f), kYard(0.150f, 0.163f, 0.190f);
const UiColor kHouse(0.225f, 0.241f, 0.275f), kTower(0.285f, 0.304f, 0.343f), kPark(0.125f, 0.275f, 0.180f), kRock(0.210f, 0.230f, 0.210f);
const UiColor kStreet(0.470f, 0.492f, 0.532f), kAvenue(0.640f, 0.660f, 0.700f), kFast(0.780f, 0.700f, 0.560f);

UiColor ground(MapAreaKind k) {
    switch (k) {
    case MapAreaKind::Water: return kSea;
    case MapAreaKind::Yard:  return kYard;
    case MapAreaKind::Block: return kHouse;
    case MapAreaKind::Tall:  return kTower;
    case MapAreaKind::Park: case MapAreaKind::Path: return kPark;
    case MapAreaKind::Rock:  return kRock;
    default:                 return kLand;
    }
}
} // namespace

void Minimap::draw(DevUI& ui, float x, float y, float size) const {
    if (size < 24.0f) return;
    const look::Pen p(ui);
    const float s = p.s, r = size * 0.5f, cx = x + r, cy = y + r, round = 12.0f * s;
    const float ppm = r / std::max(settings.range, 1.0f);
    // World to pixels, also for what lies past the frame.
    const float ca = settings.rotate ? std::cos(m_yaw) : 1.0f, sa = settings.rotate ? std::sin(m_yaw) : 0.0f;
    auto put = [&](float wx, float wz, float& mx, float& my) {
        const float dx = wx - m_origin.x, dz = wz - m_origin.z;
        mx = cx + (dx * ca - dz * sa) * ppm;
        my = cy - (dx * sa + dz * ca) * ppm;
    };
    auto line = [&](const Vec3& a, const Vec3& b, float w, const UiColor& c) {
        float ax, ay, bx, by;
        put(a.x, a.z, ax, ay);
        put(b.x, b.z, bx, by);
        ui.line2(ax, ay, bx, by, c, w);
    };

    rebuildCache();
    const bool fogOn = settings.fog && revealedCells() > 0;
    p.soft({ x, y + 2.0f * s, size, size }, round, 16.0f * s, UiColor(0, 0, 0, 0.42f));
    p.fill({ x, y, size, size }, m_ground && !m_ground->empty() ? kSea : kLand, round);
    ui.frameTo(x, y, size, size, round);

    for (const MapArea* a : m_near) {
        // A box at any angle is a line as thick as the box is deep.
        const float mz = 0.5f * (a->z0 + a->z1);
        if (fogOn && a->kind != MapAreaKind::Land) continue;
        line(Vec3(a->x0, 0, mz), Vec3(a->x1, 0, mz), (a->z1 - a->z0) * ppm, ground(a->kind));
    }
    const int order[4] = { (int)RoadClass::Street, (int)RoadClass::Avenue, (int)RoadClass::Ramp, (int)RoadClass::Highway };
    const UiColor col[4] = { kStreet, kAvenue, kFast, kFast };
    for (int k = 0; k < 4; ++k)
        for (const RoadSeg& q : m_cachedRoads) {
            if (settings.classes ? q.cls != order[k] : k > 0) continue;
            if (fogOn && !revealed((q.a + q.b) * 0.5f)) continue;
            const float w = std::max(2.0f * q.half * ppm, 2.2f * s);
            if (k >= 2) line(q.a, q.b, w + 2.0f * s, kLand);
            line(q.a, q.b, w, col[k]);
        }

    if (m_route)
        for (int pass = 0; pass < 2; ++pass)
            for (size_t i = 0; i + 1 < m_route->size(); ++i) {
                const Vec3 &a = (*m_route)[i], &b = (*m_route)[i + 1];
                if (i > 4 && lengthXZ(a - m_origin) > settings.range * 3.0f) break;
                line(a, b, (pass ? 4.2f : 7.4f) * s, pass ? look::kWay : UiColor(0.03f, 0.06f, 0.10f, 1.0f));
            }

    // What moves. An arrowhead points where its owner does.
    auto arrow = [&](float mx, float my, float yaw, float R, const UiColor& c) {
        const float face = settings.rotate ? wrapPi(yaw - m_yaw) : yaw, fx = std::sin(face), fy = -std::cos(face);
        const float nx = mx + fx * R, ny = my + fy * R, bx = mx - fx * 0.38f * R, by = my - fy * 0.38f * R;
        const float lx = mx - fx * 0.78f * R - fy * 0.74f * R, ly = my - fy * 0.78f * R + fx * 0.74f * R;
        const float rx = mx - fx * 0.78f * R + fy * 0.74f * R, ry = my - fy * 0.78f * R - fx * 0.74f * R;
        for (int pass = 0; pass < 2; ++pass) {
            const UiColor k = pass ? c : UiColor(0.02f, 0.025f, 0.035f, 1.0f);
            const float t = (pass ? 1.4f : 5.0f) * s;
            ui.line2(nx, ny, lx, ly, k, t); ui.line2(lx, ly, bx, by, k, t); ui.line2(bx, by, rx, ry, k, t); ui.line2(rx, ry, nx, ny, k, t);
            ui.tri(nx, ny, lx, ly, bx, by, k);
            ui.tri(nx, ny, bx, by, rx, ry, k);
        }
    };
    auto dot = [&](float mx, float my, float d, const UiColor& c) {
        const float o = d + 3.0f * s;
        p.fill({ mx - 0.5f * o, my - 0.5f * o, o, o }, UiColor(0.02f, 0.025f, 0.035f, 0.9f), 0.5f * o);
        p.fill({ mx - 0.5f * d, my - 0.5f * d, d, d }, c, 0.5f * d);
    };
    // Kept a little inside the frame: what is further away is shown on the rim, in its direction.
    auto onRim = [&](float& mx, float& my) {
        const float lim = r - 9.0f * s, dx = mx - cx, dy = my - cy, far_ = std::max(std::fabs(dx), std::fabs(dy));
        if (far_ > lim) { mx = cx + dx * lim / far_; my = cy + dy * lim / far_; }
        return far_ > lim;
    };
    const MapMark* you = nullptr;
    for (const MapMark& m : m_marks) {
        if (m.kind == MapMarkKind::You) { you = &m; continue; }
        if (m.kind == MapMarkKind::Person) continue;
        if (fogOn && m.kind != MapMarkKind::Car && m.kind != MapMarkKind::Cop && !revealed(m.pos)) continue;
        float mx, my;
        put(m.pos.x, m.pos.z, mx, my);
        if (m.kind == MapMarkKind::Traffic || m.kind == MapMarkKind::Wreck) {
            // To scale, as a car lies in the street.
            const Vec3 f(std::sin(m.yaw) * 2.2f, 0, std::cos(m.yaw) * 2.2f);
            line(m.pos - f, m.pos + f, std::max(2.0f * ppm, 2.0f * s), m.kind == MapMarkKind::Wreck ? look::faded(look::kBad, 0.85f) : UiColor(0.80f, 0.82f, 0.86f, 0.55f));
            continue;
        }
        const bool away = onRim(mx, my);
        if (m.kind == MapMarkKind::Cop) {
            if (!away) dot(mx, my, 7.0f * s, UiColor(0.36f, 0.52f, 1.0f));
        } else if (m.kind == MapMarkKind::Player) {
            if (!away) arrow(mx, my, m.yaw, 6.0f * s, look::kGood);
        } else if (lengthXZ(m.pos - m_origin) > 4.0f) {      // his own car, unless he sits in it
            dot(mx, my, away ? 5.0f * s : 8.0f * s, look::kLamp);
        }
    }
    if (m_marker) {
        float mx, my;
        put(m_marker->x, m_marker->z, mx, my);
        onRim(mx, my);
        dot(mx, my, 10.0f * s, look::kWay);
        p.fill({ mx - 2.0f * s, my - 2.0f * s, 4.0f * s, 4.0f * s }, UiColor(1, 1, 1, 1), 2.0f * s);
    }
    if (you) {
        float mx, my;
        put(you->pos.x, you->pos.z, mx, my);
        arrow(mx, my, you->yaw, 8.5f * s, UiColor(1, 1, 1, 1));
    }
    ui.noFrame();
    p.outline({ x, y, size, size }, UiColor(1, 1, 1, 0.16f), round, p.hair());

    // North, on the edge it lies on.
    if (settings.rotate) {
        float nx, ny;
        put(m_origin.x, m_origin.z + 4.0f * settings.range, nx, ny);
        onRim(nx, ny);
        const wchar_t* n = language() == Lang::Russian ? L"\u0421" : L"N";
        p.text(UiFont::Caption, nx - 0.5f * p.width(UiFont::Caption, n), ny - 0.5f * p.line(UiFont::Caption), n, look::kSoft, look::kOnStreet);
    }
}

} // namespace pm
