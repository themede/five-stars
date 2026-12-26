// CityMapDraw.cpp - the big map, painted. See CityMap.h.
#include "CityMap.h"
#include "../render/DevUI.h"
#include "../world/Roads.h"
#include <algorithm>
#include <cmath>
#include <cwchar>

namespace pm {
namespace {
// Paper by day would glare over a night street, so the map is dark: land a shade
// above the water, roads lighter the more they carry, highways the one warm line.
const UiColor kSea(0.055f, 0.115f, 0.165f), kLand(0.115f, 0.125f, 0.140f);
const UiColor kBlock(0.195f, 0.205f, 0.222f), kTall(0.275f, 0.288f, 0.315f);
const UiColor kPark(0.115f, 0.235f, 0.150f), kRock(0.200f, 0.215f, 0.195f);
const UiColor kYard(0.140f, 0.145f, 0.150f), kPath(0.26f, 0.31f, 0.24f);
const UiColor kStreet(0.40f, 0.42f, 0.45f), kAvenue(0.60f, 0.62f, 0.66f);
const UiColor kHighway(0.95f, 0.66f, 0.24f), kRamp(0.74f, 0.52f, 0.22f), kCasing(0.05f, 0.055f, 0.065f);
const UiColor kRoute(0.30f, 0.72f, 1.00f), kMark(0.98f, 0.30f, 0.42f);
const UiColor kText(0.90f, 0.93f, 0.97f), kTextDim(0.62f, 0.67f, 0.74f), kShade(0.0f, 0.0f, 0.0f, 0.55f);

UiColor areaColor(MapAreaKind k) {
    switch (k) {
    case MapAreaKind::Water: return kSea;
    case MapAreaKind::Block: return kBlock;
    case MapAreaKind::Tall:  return kTall;
    case MapAreaKind::Park:  return kPark;
    case MapAreaKind::Rock:  return kRock;
    case MapAreaKind::Yard:  return kYard;
    case MapAreaKind::Path:  return kPath;
    default:                 return kLand;
    }
}
std::wstring wide(const char* s) {
    std::wstring w;
    for (; s && *s; ++s) w += (wchar_t)(unsigned char)*s;
    return w;
}
struct Pen {
    DevUI& ui;
    float w, h;
    bool on(float x0, float y0, float x1, float y1, float m) const {
        return std::max(x0, x1) > -m && std::min(x0, x1) < w + m && std::max(y0, y1) > -m && std::min(y0, y1) < h + m;
    }
    void shadowed(float x, float y, const std::wstring& s, const UiColor& c) {
        ui.textAt(x + 1, y + 1, s.c_str(), UiColor(0, 0, 0, 0.8f * c.a));
        ui.textAt(x, y, s.c_str(), c);
    }
};
struct Box { float x0, y0, x1, y1; };
bool room(std::vector<Box>& taken, const Box& b) {
    for (const Box& t : taken)
        if (b.x0 < t.x1 && b.x1 > t.x0 && b.y0 < t.y1 && b.y1 > t.y0) return false;
    taken.push_back(b);
    return true;
}
}

void CityMap::draw(DevUI& ui, float w, float h, const Vec3& player, float yaw, const Vec3& car, bool driving) const {
    if (!m_open) return;
    Pen pen{ ui, w, h };
    const float s = std::max(ui.scale(), 0.75f), z = m_zoom, line = ui.lineHeight();
    if (!m_model) ui.fillRect(0, 0, w, h, kSea);

    for (const MapArea& a : m_areas) {
        if (m_model) break;
        float x0, y0, x1, y1;
        toScreen(Vec3(a.x0, 0, a.z1), x0, y0);
        toScreen(Vec3(a.x1, 0, a.z0), x1, y1);
        x0 = std::max(x0, 0.0f); y0 = std::max(y0, 0.0f);
        x1 = std::min(x1, w); y1 = std::min(y1, h);
        if (x1 > x0 && y1 > y0) ui.fillRect(x0, y0, x1 - x0, y1 - y0, areaColor(a.kind));
    }

    // Roads from the least to the most: what matters lies on top.
    auto stroke = [&](const RoadLink& L, const UiColor& c, float width) {
        auto seg = [&](const Vec3& a, const Vec3& b) {
            float x0, y0, x1, y1;
            toScreen(a, x0, y0);
            toScreen(b, x1, y1);
            if (pen.on(x0, y0, x1, y1, width)) ui.line2(x0, y0, x1, y1, c, width);
        };
        if (L.shape < 0) { seg(m_roads->node(L.a).pos, m_roads->node(L.b).pos); return; }
        const RoadShape& S = m_roads->shape(L.shape);
        const size_t step = z > 1.2f ? 1 : 3;
        for (size_t i = 0; i + 1 < S.p.size(); i += step) seg(S.p[i], S.p[std::min(i + step, S.p.size() - 1)]);
    };
    const RoadClass order[4] = { RoadClass::Street, RoadClass::Avenue, RoadClass::Ramp, RoadClass::Highway };
    if (m_roads && !m_model)
        for (RoadClass k : order)
            for (int pass = 0; pass < 2; ++pass)
                for (int i = 0; i < m_roads->linkCount(); ++i) {
                    const RoadLink& L = m_roads->link(i);
                    if (L.cls != k) continue;
                    const bool fast = k == RoadClass::Highway || k == RoadClass::Ramp;
                    const float least = k == RoadClass::Highway ? 4.0f : k == RoadClass::Avenue ? 2.4f : 1.3f;
                    const float width = std::max(least * s, 2.0f * L.halfWidth() * z * (fast ? 1.0f : 0.92f));
                    if (pass == 0) { if (fast) stroke(L, kCasing, width + 2.6f * s); continue; }
                    stroke(L, k == RoadClass::Highway ? kHighway : k == RoadClass::Ramp ? kRamp
                              : k == RoadClass::Avenue ? kAvenue : kStreet, width);
                }

    for (size_t i = 0; !m_model && i + 1 < m_route.size(); ++i) {
        float x0, y0, x1, y1;
        toScreen(m_route[i], x0, y0);
        toScreen(m_route[i + 1], x1, y1);
        if (pen.on(x0, y0, x1, y1, 8)) ui.line2(x0, y0, x1, y1, kRoute, 4.0f * s);
    }

    // ---- names ----------------------------------------------------------
    std::vector<Box> taken;
    const float barTop = h - 2.4f * line;
    taken.push_back({ 0, barTop, w, h });
    taken.push_back({ 0, 0, w, 2.2f * line });
    // Signs keep their place; what is written beside them gives way like the names do.
    struct Sign { const MapPlace* p; float x, y; bool on, said; };
    std::vector<Sign> signs;
    const float sr = 0.52f * line;
    for (const std::vector<MapPlace>* some : { &m_today, &m_places })
        for (const MapPlace& p : *some) {
            Sign g{ &p, 0, 0, some == &m_today, false };
            toScreen(p.pos, g.x, g.y);
            if (!pen.on(g.x, g.y, g.x, g.y, 0) || !room(taken, { g.x - sr - 1, g.y - sr - 1, g.x + sr + 1, g.y + sr + 1 })) continue;
            signs.push_back(g);
        }
    auto beside = [&] {
        for (Sign& g : signs) {
            // What is for sale is no news: only close up.
            if (z < (g.on && g.p->glyph == '!' ? 0.0f : g.on ? 1.4f : 0.9f)) continue;
            const float tw = ui.measureText(wide(g.p->text.c_str()).c_str());
            g.said = room(taken, { g.x + sr + 3, g.y - 0.5f * line, g.x + sr + 7 + tw, g.y + 0.5f * line });
        }
    };
    for (int rank = 0; rank < 3; ++rank) {
        if (rank == 1) beside();
        for (const MapName& n : m_names) {
            if (n.rank != rank || (rank == 1 && z < 0.42f) || (rank == 2 && z < 1.2f)) continue;
            float x, y;
            toScreen(n.pos, x, y);
            const std::wstring t = wide(n.text.c_str());
            const float tw = ui.measureText(t.c_str());
            if (!pen.on(x, y, x, y, 0) || !room(taken, { x - 0.5f * tw - 4, y - line, x + 0.5f * tw + 4, y + line })) continue;
            pen.shadowed(x - 0.5f * tw, y - 0.5f * line, t, rank == 0 ? kText : UiColor(0.72f, 0.84f, 0.78f));
        }
    }
    // A road says its name where the road crosses the view, once per name.
    if (m_roads) {
        std::vector<char> said((size_t)std::max(m_roads->nameCount(), 1), 0);
        for (int c = 3; c >= 0; --c)
            for (int i = 0; i < m_roads->linkCount(); ++i) {
                const RoadLink& L = m_roads->link(i);
                if (L.cls != order[c] || L.cls == RoadClass::Ramp || L.name < 0 || said[(size_t)L.name]) continue;
                if (L.cls == RoadClass::Avenue && z < 0.55f) continue;
                if (L.cls == RoadClass::Street && z < 1.1f) continue;
                const Vec3 mid = L.shape >= 0 ? m_roads->shape(L.shape).at(0.5f * L.length, 0)
                                              : (m_roads->node(L.a).pos + m_roads->node(L.b).pos) * 0.5f;
                float x, y;
                toScreen(mid, x, y);
                if (x < 60 || y < 40 || x > w - 60 || y > barTop - 20) continue;
                const std::wstring t = wide(m_roads->streetName(i));
                const float tw = ui.measureText(t.c_str());
                const Box b{ x - 0.5f * tw - 5, y - 0.5f * line - 1, x + 0.5f * tw + 5, y + 0.5f * line + 1 };
                if (!room(taken, b)) continue;
                said[(size_t)L.name] = 1;
                const bool fast = L.cls == RoadClass::Highway;
                ui.fillRect(b.x0, b.y0, b.x1 - b.x0, b.y1 - b.y0,
                            fast ? UiColor(0.10f, 0.27f, 0.20f, 0.95f) : UiColor(0.07f, 0.08f, 0.095f, 0.78f));
                if (fast) ui.strokeRect(b.x0, b.y0, b.x1 - b.x0, b.y1 - b.y0, UiColor(0.85f, 0.9f, 0.87f, 0.8f), 1.0f);
                ui.textAt(b.x0 + 5, b.y0 + 1, t.c_str(), fast ? UiColor(0.94f, 0.97f, 0.95f) : kText);
            }
    }

    // ---- places, the car, the marker, the player ------------------------
    auto blob = [&](float x, float y, float r, const UiColor& c) {
        ui.fillRect(x - r - 1.5f, y - r - 1.5f, 2 * r + 3, 2 * r + 3, UiColor(0, 0, 0, 0.75f));
        ui.fillRect(x - r, y - r, 2 * r, 2 * r, c);
    };
    for (const Sign& g0 : signs) {
        const MapPlace& p = *g0.p;
        const bool on = g0.on;                             // in its own colour
        const float x = g0.x, y = g0.y, r = sr;
        ui.fillRect(x - r - 1, y - r - 1, 2 * r + 2, 2 * r + 2, UiColor(0, 0, 0, 0.7f));
        ui.fillRect(x - r, y - r, 2 * r, 2 * r, on ? UiColor(1.0f, 0.62f, 0.22f) : UiColor(0.80f, 0.84f, 0.90f));
        const wchar_t g[2] = { (wchar_t)(unsigned char)p.glyph, 0 };
        ui.textAt(x - 0.5f * ui.measureText(g), y - 0.5f * line, g, UiColor(0.08f, 0.10f, 0.13f));
        if (g0.said) pen.shadowed(x + r + 5, y - 0.5f * line, wide(p.text.c_str()), kTextDim);
    }
    float x, y;
    if (!driving) { toScreen(car, x, y); blob(x, y, 4.0f * s, UiColor(0.98f, 0.82f, 0.30f)); }
    if (m_marked) {
        toScreen(m_marker, x, y);
        const float r = 8.0f * s;
        ui.line2(x, y, x, y - 2.6f * r, UiColor(0, 0, 0, 0.8f), 4.5f * s);
        ui.line2(x, y, x, y - 2.6f * r, kMark, 2.5f * s);
        ui.fillRect(x - 1, y - 2.6f * r - 1, 1.7f * r + 2, 1.1f * r + 2, UiColor(0, 0, 0, 0.8f));
        ui.fillRect(x, y - 2.6f * r, 1.7f * r, 1.1f * r, kMark);
    }
    toScreen(player, x, y);
    {
        // An arrow that points where the player looks.
        const float r = 12.0f * s;
        const float face = yaw - m_yaw;
        auto tip = [&](float a, float d, float& px, float& py) { px = x + std::sin(face + a) * d; py = y - std::cos(face + a) * d; };
        float fx, fy, lx, ly, rx, ry, bx, by;
        tip(0, r, fx, fy); tip(2.45f, r, rx, ry); tip(-2.45f, r, lx, ly); tip(PI, 0.35f * r, bx, by);
        for (int p = 0; p < 2; ++p) {
            const UiColor c = p ? UiColor(1, 1, 1) : UiColor(0, 0, 0, 0.85f);
            const float t = (p ? 2.6f : 6.0f) * s;
            ui.line2(fx, fy, lx, ly, c, t); ui.line2(lx, ly, bx, by, c, t);
            ui.line2(bx, by, rx, ry, c, t); ui.line2(rx, ry, fx, fy, c, t);
            if (p) ui.line2(fx, fy, bx, by, c, 5.0f * s);
        }
    }

    // ---- the frame ------------------------------------------------------
    ui.fillRect(0, 0, w, 1.9f * line, UiColor(0.04f, 0.05f, 0.065f, 0.90f));
    ui.textAt(18 * s, 0.45f * line, L"MAP", kText);
    wchar_t text[160];
    if (m_marked) {
        const float left = m_routeLen;
        if (left >= 1000) std::swprintf(text, 160, L"Marker: %.1f km by road", left * 0.001f);
        else std::swprintf(text, 160, L"Marker: %.0f m by road", left);
        ui.textRight(w - 18 * s, 0.45f * line, text, kRoute);
    } else ui.textRight(w - 18 * s, 0.45f * line, L"Click anywhere to set a marker", kTextDim);

    ui.fillRect(0, barTop + 0.5f * line, w, h - barTop, UiColor(0.04f, 0.05f, 0.065f, 0.90f));
    ui.textAt(18 * s, h - 1.45f * line, m_model
        ? L"Drag or WASD: move    Right button: turn and tilt    Wheel or Q/E: zoom    R: north up    Space: centre on you    X: clear marker    V or Esc: close"
        : L"Drag or WASD: move    Wheel or Q/E: zoom    Space: centre on you    X: clear marker    V or Esc: close", kTextDim);
    // The scale: a round number of metres about a tenth of the screen long.
    const float steps[] = { 20, 50, 100, 200, 500, 1000 };
    float bar = steps[0];
    for (float k : steps) if (k * z < 0.14f * w) bar = k;
    const float bx1 = w - 18 * s, bx0 = bx1 - bar * z, by = h - 0.75f * line;
    std::swprintf(text, 160, L"%.0f m", bar);
    ui.fillRect(bx0, by, bx1 - bx0, 2 * s, kText);
    ui.fillRect(bx0, by - 5 * s, 2 * s, 7 * s, kText);
    ui.fillRect(bx1 - 2 * s, by - 5 * s, 2 * s, 7 * s, kText);
    ui.textRight(bx0 - 8 * s, h - 1.45f * line, text, kText);
    // North.
    const float nx = w - 34 * s, ny = 3.6f * line;
    ui.fillRect(nx - 16 * s, ny - 20 * s, 32 * s, 40 * s + line * 0.4f, kShade);
    auto needle = [&](float ax, float ay, float bx, float by) {
        const float c = std::cos(m_yaw), t = std::sin(m_yaw);
        ui.line2(nx + (ax * c + ay * t) * s, ny + (ay * c - ax * t) * s, nx + (bx * c + by * t) * s, ny + (by * c - bx * t) * s, kText, 2 * s);
    };
    needle(0, 14, 0, -12);
    needle(0, -14, -6, -4);
    needle(0, -14, 6, -4);
    ui.textAt(nx - 0.5f * ui.measureText(L"N"), ny + 12 * s, L"N", kText);
}

} // namespace pm
