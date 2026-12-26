// UiMarks.cpp - the icons as paths, and the few lines that turn a path into pixels.
#include "UiMarks.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace pm {
namespace {

// M x y: go there. L, H, V: a line. C: a cubic. Z: back to where it began.
// O x y r: a circle. R x y w h r: a box with round corners. D x y r: a dot.
const char* const kPath[uimark::kCount] = {
    /* Pin       */ "M12 21C12 21 5 14.6 5 9.8C5 6 8.1 3 12 3C15.9 3 19 6 19 9.8C19 14.6 12 21 12 21Z O12 9.8 2.4",
    /* Clock     */ "O12 12 8.6 M12 7.2V12L15.2 14",
    /* Coin      */ "R3 6.5 18 11 2.2 O12 12 2.4 D6.4 12 1 D17.6 12 1",
    /* Heart     */ "M12 19.6C12 19.6 4 15 4 9.4C4 6.7 6 5 8.2 5C9.9 5 11.3 5.9 12 7.4C12.7 5.9 14.1 5 15.8 5C18 5 20 6.7 20 9.4C20 15 12 19.6 12 19.6Z",
    /* Car       */ "M4 16.5V12.6L5.8 7.4C6 6.8 6.5 6.5 7.1 6.5H16.9C17.5 6.5 18 6.8 18.2 7.4L20 12.6V16.5Z M4.4 11.6H19.6 D7.6 14.2 1.1 D16.4 14.2 1.1 M6 16.8V18.6 M18 16.8V18.6",
    /* Walk      */ "O13 4.6 1.6 M12.6 9L10.6 14L13.6 16.4L14.2 20.6 M10.8 13.6L9.4 17.4L6.8 20.4 M8 12.4L9.2 9.4L12.8 8.4L14.6 11.2L17.2 12.2",
    /* Phone     */ "R7 2.8 10 18.4 2.4 M10.8 18.2H13.2",
    /* Map       */ "M3.6 6.4L9 4.2L15 6.8L20.4 4.6V17.6L15 19.8L9 17.2L3.6 19.4Z M9 4.4V17 M15 7V19.6",
    /* Journal   */ "M5 4.6C5 3.9 5.5 3.4 6.2 3.4H19V17.4H6.6C5.7 17.4 5 18 5 18.9C5 19.8 5.7 20.5 6.6 20.5H19 M5 18.8V4.8 M9 7.8H15",
    /* Sliders   */ "M4 7H13.4 M18 7H20 O15.7 7 2.2 M4 17H6 M10.6 17H20 O8.3 17 2.2",
    /* Keys      */ "R2.8 6 18.4 12 2.2 D6.8 10 .9 D10.3 10 .9 D13.8 10 .9 D17.3 10 .9 M8.2 14.4H15.8",
    /* Save      */ "M6.5 3.8H17.5V20.2L12 16.2L6.5 20.2Z",
    /* Load      */ "M3.6 18V6.4C3.6 5.7 4.1 5.2 4.8 5.2H9L11 7.6H19.2C19.9 7.6 20.4 8.1 20.4 8.8V18C20.4 18.7 19.9 19.2 19.2 19.2H4.8C4.1 19.2 3.6 18.7 3.6 18Z",
    /* Leave     */ "M13.4 4.2H5.4V19.8H13.4 M10 12H20 M16.4 8.2L20.2 12L16.4 15.8",
    /* Play      */ "M8 5.4L18.6 12L8 18.6Z",
    /* Home      */ "M4 11.4L12 4.4L20 11.4 M6.2 10V19.4H17.8V10 M10.2 19.2V14.2H13.8V19.2",
    /* TurnLeft  */ "M17.5 20V13C17.5 11.3 16.2 10 14.5 10H5.4 M10 5L5 10L10 15",
    /* TurnRight */ "M6.5 20V13C6.5 11.3 7.8 10 9.5 10H18.6 M14 5L19 10L14 15",
    /* Straight  */ "M12 20.4V4.4 M6.2 10L12 4.2L17.8 10",
    /* Flag      */ "M6 21V4 M6 4.6H18L15 8.8L18 13H6",
    /* Warning   */ "M12 4.4L20.8 19.4H3.2Z M12 10V14 D12 16.8 .9",
    /* Check     */ "M4.8 12.6L10 17.6L19.4 6.8",
    /* Cross     */ "M6 6L18 18 M18 6L6 18",
    /* Left      */ "M14.6 5.6L8.4 12L14.6 18.4",
    /* Right     */ "M9.4 5.6L15.6 12L9.4 18.4",
    /* Up        */ "M5.6 14.6L12 8.4L18.4 14.6",
    /* Down      */ "M5.6 9.4L12 15.6L18.4 9.4",
    /* Sound     */ "M4 9.4V14.6H7.6L12.4 18.8V5.2L7.6 9.4Z M15.8 9C17.4 10.6 17.4 13.4 15.8 15 M18.4 6.4C21.4 9.4 21.4 14.6 18.4 17.6",
    /* Eye       */ "M2.8 12C5 7.8 8.2 5.8 12 5.8C15.8 5.8 19 7.8 21.2 12C19 16.2 15.8 18.2 12 18.2C8.2 18.2 5 16.2 2.8 12Z O12 12 2.8",
    /* Screen    */ "R3 4.4 18 12 1.8 M9 20H15 M12 16.8V19.8",
    /* Wheel     */ "O12 12 8.6 O12 12 2.2 M3.8 11L9.8 11.6 M20.2 11L14.2 11.6 M12 14.2V20.4",
    /* Frame     */ "M4 9V6C4 4.9 4.9 4 6 4H9 M15 4H18C19.1 4 20 4.9 20 6V9 M20 15V18C20 19.1 19.1 20 18 20H15 M9 20H6C4.9 20 4 19.1 4 18V15 D12 12 1.3",
    /* Radio     */ "R3.4 9 17.2 11 2 M6.6 8.8L16.6 4 O8.6 14.5 2.4 M14.4 12.8H17.6 M14.4 16.2H17.6",
    /* Bus       */ "R4.6 3.6 14.8 14.8 2.2 M4.8 12H19.2 D8.2 15.2 1 D15.8 15.2 1 M7.4 18.6V20.6 M16.6 18.6V20.6",
    /* Train     */ "M8 3.6H16C18 3.6 19 4.8 19 6.6V14.4C19 16.2 18 17.4 16 17.4H8C6 17.4 5 16.2 5 14.4V6.6C5 4.8 6 3.6 8 3.6Z M5.2 10.6H18.8 D8.8 14 1 D15.2 14 1 M8.6 17.8L6.4 20.8 M15.4 17.8L17.6 20.8",
    /* Boat      */ "M3.6 14.6H20.4L18.2 19.6H5.8Z M12 14.4V4L17.8 12H12",
    /* Siren     */ "M6.4 17V12.6C6.4 9.5 8.9 7 12 7C15.1 7 17.6 9.5 17.6 12.6V17 M4.2 20H19.8V17H4.2Z M12 2.8V4 M4.4 5.6L5.4 6.6 M19.6 5.6L18.6 6.6",
    /* Round     */ "M9 20V10C9 6.8 10.4 4.8 12 3.4C13.6 4.8 15 6.8 15 10V20Z M9 16.4H15",
    /* Wrench    */ "M20.2 7.4C20.8 9.4 20.2 11.6 18.6 12.8C17.2 13.8 15.6 14 14.2 13.4L7.6 20C6.8 20.8 5.4 20.8 4.6 20C3.8 19.2 3.8 17.8 4.6 17L11.2 10.4C10.4 8.6 10.8 6.4 12.4 5C13.8 3.8 15.6 3.4 17.2 3.9L14.2 7L17 9.8Z",
    /* Person    */ "O12 7.6 3.6 M4.8 20.2C5.2 16.4 8.2 14 12 14C15.8 14 18.8 16.4 19.2 20.2",
    /* Talk      */ "M5.4 4.6H18.6C19.7 4.6 20.4 5.3 20.4 6.4V14.2C20.4 15.3 19.7 16 18.6 16H11.6L7 20V16H5.4C4.3 16 3.6 15.3 3.6 14.2V6.4C3.6 5.3 4.3 4.6 5.4 4.6Z",
    /* Trophy    */ "M7.4 4H16.6V9.4C16.6 12.2 14.6 14.2 12 14.2C9.4 14.2 7.4 12.2 7.4 9.4Z M7.2 5.8H4.2C4.2 8.6 5.4 10.2 7.6 10.4 M16.8 5.8H19.8C19.8 8.6 18.6 10.2 16.4 10.4 M12 14.4V18.6 M8.2 20H15.8",
    /* Lamp      */ "M9.4 17.4H14.6 M10.2 20.4H13.8 M9.4 17C9.4 14.6 6.4 13.4 6.4 9.4C6.4 6.2 8.9 3.6 12 3.6C15.1 3.6 17.6 6.2 17.6 9.4C17.6 13.4 14.6 14.6 14.6 17",
    /* Bag       */ "M5.4 8.4H18.6L19.6 20.2H4.4Z M8.8 10.8V7.2C8.8 5.3 10.2 3.8 12 3.8C13.8 3.8 15.2 5.3 15.2 7.2V10.8",
    /* Work      */ "R3.4 7.6 17.2 12 1.8 M9 7.4V5.6C9 4.9 9.5 4.4 10.2 4.4H13.8C14.5 4.4 15 4.9 15 5.6V7.4 M3.6 12.6H20.4 M12 11.4V13.8",
    /* Hospital  */ "R3.8 3.8 16.4 16.4 2.6 M12 8V16 M8 12H16",
    /* Bin       */ "M4.6 6.8H19.4 M9.2 6.4V4.2H14.8V6.4 M6.4 7L7.4 20.2H16.6L17.6 7 M10.4 10.6V16.6 M13.6 10.6V16.6",
    /* Reload    */ "M19.6 12C19.6 16.2 16.2 19.6 12 19.6C7.8 19.6 4.4 16.2 4.4 12C4.4 7.8 7.8 4.4 12 4.4C14.8 4.4 17 5.6 18.6 7.8 M19.2 3.8V8.2H14.8",
    /* Link      */ "O6.4 12 2.6 O17.6 6 2.6 O17.6 18 2.6 M8.8 10.8L15.2 7.2 M8.8 13.2L15.2 16.8",
    /* Globe     */ "O12 12 8.6 M3.6 12H20.4 M12 3.6C9.4 6 8.2 8.8 8.2 12C8.2 15.2 9.4 18 12 20.4C14.6 18 15.8 15.2 15.8 12C15.8 8.8 14.6 6 12 3.6",
    /* Call      */ "M6.2 4.2L9 4L10.6 8.2L8.6 9.8C9.6 12 11.8 14.3 14.2 15.4L15.8 13.4L20 15L19.8 17.8C19.7 19 18.7 19.9 17.5 19.8C10.6 19.2 4.8 13.4 4.2 6.5C4.1 5.3 5 4.3 6.2 4.2Z",
    /* Cab       */ "M4 17V13L5.8 8.4C6 7.8 6.5 7.5 7.1 7.5H16.9C17.5 7.5 18 7.8 18.2 8.4L20 13V17Z M9.4 7.3V4.6H14.6V7.3 M4.4 12.4H19.6 D7.6 14.7 1.1 D16.4 14.7 1.1 M6 17.2V19 M18 17.2V19",
    /* Paper     */ "M4 5H17V17.4C17 18.8 18 19.6 19 19.6H6C4.9 19.6 4 18.8 4 17.6Z M17 9H20.4V18C20.4 18.9 19.8 19.6 19 19.6 M7 8.4H14 M7 12H10.4V15.8H7Z M12.8 12H14 M12.8 15.6H14",
    /* Bank      */ "M3.8 9.2L12 4L20.2 9.2Z M6 9.6V16.6 M10 9.6V16.6 M14 9.6V16.6 M18 9.6V16.6 M3.8 19.6H20.2",
    /* Note      */ "M5 3.8H19V14.6L13.6 20.2H5Z M13.6 20V14.6H18.8 M8.4 8.4H15.6 M8.4 12H13",
    /* Camera    */ "M3.4 8.4C3.4 7.5 4 6.9 4.9 6.9H7.6L9.2 4.6H14.8L16.4 6.9H19.1C20 6.9 20.6 7.5 20.6 8.4V17.6C20.6 18.5 20 19.1 19.1 19.1H4.9C4 19.1 3.4 18.5 3.4 17.6Z O12 12.8 3.6",
    /* Bird      */ "M20.8 8.8L17.8 7.6C17.2 5.6 15.2 4.8 13.6 5.6C12.2 6.3 11.8 7.6 11.6 9L3.4 14.6C6.4 17.4 10.4 18 13.4 16.6C16.4 15.2 17.8 12.4 17.8 9.8Z D14.9 8.2 .9 M10.4 17.4V20.6 M13.8 16.6V20.6",
    /* Watch     */ "O12 13.6 7 M12 6.4V3.4 M9.8 3.4H14.2 M12 9.8V13.6H14.8",
    /* Cloud     */ "M7 18.4C4.6 18.4 3 16.8 3 14.7C3 12.7 4.5 11.2 6.4 11C6.9 8.2 9.2 6.4 11.9 6.4C14.7 6.4 17 8.3 17.5 11C19.5 11.1 21 12.7 21 14.6C21 16.7 19.4 18.4 17.2 18.4Z",
    /* Food      */ "M4.4 10.6C4.4 7 7.6 5 12 5C16.4 5 19.6 7 19.6 10.6Z M3.8 14C5.2 12.8 6.6 15.2 8 14C9.4 12.8 10.6 15.2 12 14C13.4 12.8 14.6 15.2 16 14C17.4 12.8 18.8 15.2 20.2 14 M4.6 17.4H19.4C19.4 18.8 18.6 19.4 17.4 19.4H6.6C5.4 19.4 4.6 18.8 4.6 17.4Z",
    /* Cup       */ "M5 9.4H16.4V16C16.4 18 15 19.4 13 19.4H8.4C6.4 19.4 5 18 5 16Z M16.6 11H18.2C19.6 11 20.6 12 20.6 13.3C20.6 14.6 19.6 15.6 18.2 15.6H16.6 M8.6 6.4V4.2 M12.6 6.4V4.2",
    /* Shirt     */ "M8.8 4.4L3.6 7.2L5.4 11.4L7.4 10.6V19.8H16.6V10.6L18.6 11.4L20.4 7.2L15.2 4.4C14.8 6 13.6 6.9 12 6.9C10.4 6.9 9.2 6 8.8 4.4Z",
    /* Scissors  */ "O6.8 17 2.6 O17.2 17 2.6 M8.4 14.9L16.8 3.8 M15.6 14.9L7.2 3.8",
    /* Weights   */ "M8 12H16 M6.6 6.6V17.4 M17.4 6.6V17.4 M3.6 9V15 M20.4 9V15",
    /* Ticket    */ "M3.6 7H20.4V10C19.2 10.2 18.4 11 18.4 12C18.4 13 19.2 13.8 20.4 14V17H3.6V14C4.8 13.8 5.6 13 5.6 12C5.6 11 4.8 10.2 3.6 10Z M13.6 9.6V10.6 M13.6 13.4V14.4",
    /* Music     */ "O7.4 17.4 2.6 O17 15.4 2.6 M10 17.2V6.2L19.6 4.2V15.2",
    /* Gift      */ "M4.4 11H19.6V20H4.4Z M3.4 7.4H20.6V11H3.4Z M12 7.4V20 M12 7.2C9.8 7.2 8 6.2 8 4.9C8 3.2 10.8 3 12 7.2C13.2 3 16 3.2 16 4.9C16 6.2 14.2 7.2 12 7.2Z",
    /* Chart     */ "M4 4.4V19.6H20 M8.4 16V12.4 M12.4 16V8.4 M16.4 16V10.6",
    /* Erase     */ "M8.6 5.6H19C19.9 5.6 20.6 6.3 20.6 7.2V16.8C20.6 17.7 19.9 18.4 19 18.4H8.6L3.4 12Z M11 9.6L15.8 14.4 M15.8 9.6L11 14.4",
    /* Plus      */ "M12 5V19 M5 12H19",
    /* Minus     */ "M5 12H19",
    /* Umbrella  */ "M3.6 13C4 8 7.6 4.8 12 4.8C16.4 4.8 20 8 20.4 13Z M12 4.8V3.4 M12 13V18.6C12 21 8.6 21 8.6 18.6",
};

struct P { float x, y; };
struct Seg { P a, b; };
struct Dot { P c; float r; };

struct Drawing {
    std::vector<Seg> line;
    std::vector<Dot> dot;
    P at{}, from{};
    void to(P q) { line.push_back({ at, q }); at = q; }
    void curve(P b, P c, P d) {
        const P a = at;
        for (int i = 1; i <= 10; ++i) {
            const float t = (float)i / 10.0f, u = 1.0f - t;
            const float k0 = u * u * u, k1 = 3 * u * u * t, k2 = 3 * u * t * t, k3 = t * t * t;
            to({ k0 * a.x + k1 * b.x + k2 * c.x + k3 * d.x, k0 * a.y + k1 * b.y + k2 * c.y + k3 * d.y });
        }
    }
    void arc(P c, float r, float a0, float a1, int n) {
        for (int i = 1; i <= n; ++i) {
            const float a = a0 + (a1 - a0) * (float)i / (float)n;
            to({ c.x + r * std::cos(a), c.y + r * std::sin(a) });
        }
    }
};

Drawing read(const char* p) {
    Drawing d;
    auto num = [&]() {
        while (*p == ' ' || *p == ',') ++p;
        char* end = nullptr;
        const float v = std::strtof(p, &end);
        p = end;
        return v;
    };
    constexpr float kPi = 3.14159265f;
    while (*p) {
        const char op = *p++;
        switch (op) {
        case 'M': d.at.x = num(); d.at.y = num(); d.from = d.at; break;
        case 'L': { P q; q.x = num(); q.y = num(); d.to(q); break; }
        case 'H': d.to({ num(), d.at.y }); break;
        case 'V': d.to({ d.at.x, num() }); break;
        case 'C': { P b, c, e; b.x = num(); b.y = num(); c.x = num(); c.y = num(); e.x = num(); e.y = num(); d.curve(b, c, e); break; }
        case 'Z': d.to(d.from); break;
        case 'O': { P c; c.x = num(); c.y = num(); const float r = num(); d.at = { c.x + r, c.y }; d.arc(c, r, 0, 2 * kPi, 28); break; }
        case 'D': { P c; c.x = num(); c.y = num(); d.dot.push_back({ c, num() }); break; }
        case 'R': {
            const float x = num(), y = num(), w = num(), h = num(), r = num();
            d.at = { x + r, y };
            d.to({ x + w - r, y }); d.arc({ x + w - r, y + r }, r, -kPi / 2, 0, 5);
            d.to({ x + w, y + h - r }); d.arc({ x + w - r, y + h - r }, r, 0, kPi / 2, 5);
            d.to({ x + r, y + h }); d.arc({ x + r, y + h - r }, r, kPi / 2, kPi, 5);
            d.to({ x, y + r }); d.arc({ x + r, y + r }, r, kPi, 1.5f * kPi, 5);
            break;
        }
        default: break;
        }
    }
    return d;
}

float distance2(const P& p, const Seg& s) {
    const float dx = s.b.x - s.a.x, dy = s.b.y - s.a.y, px = p.x - s.a.x, py = p.y - s.a.y;
    const float len = dx * dx + dy * dy, t = len > 0.0f ? std::min(std::max((px * dx + py * dy) / len, 0.0f), 1.0f) : 0.0f;
    const float ex = px - dx * t, ey = py - dy * t;
    return ex * ex + ey * ey;
}
}

void rasterMark(wchar_t mark, int px, std::vector<uint8_t>& cover) {
    cover.assign((size_t)(px * px), 0);
    const int i = (int)mark - (int)uimark::kFirst;
    if (i < 0 || i >= uimark::kCount || px <= 0) return;
    const Drawing d = read(kPath[i]);
    const float unit = (float)px / 24.0f, half = std::max(0.95f * unit, 0.75f);        // never thinner than a pixel and a half
    for (int y = 0; y < px; ++y)
        for (int x = 0; x < px; ++x) {
            const P p{ ((float)x + 0.5f) / unit, ((float)y + 0.5f) / unit };
            float near2 = 1e9f;
            for (const Seg& s : d.line) near2 = std::min(near2, distance2(p, s));
            float c = 0.5f + half - std::sqrt(near2) * unit;
            for (const Dot& q : d.dot) {
                const float r = std::sqrt((p.x - q.c.x) * (p.x - q.c.x) + (p.y - q.c.y) * (p.y - q.c.y));
                c = std::max(c, 0.5f + (q.r - r) * unit);
            }
            cover[(size_t)(y * px + x)] = (uint8_t)(std::min(std::max(c, 0.0f), 1.0f) * 255.0f + 0.5f);
        }
}

} // namespace pm
