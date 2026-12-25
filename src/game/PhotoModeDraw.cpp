// PhotoModeDraw.cpp - the panel, the frames round the picture and the list of subjects.
// See PhotoMode.h.
//
// At its smallest the screen holds 92 letters by 27 lines (Settings::overlayScale). The
// panel takes 38 letters on the left and leaves the rest to the picture.
#include "PhotoMode.h"

namespace pm {
using namespace jobink;
namespace {
constexpr int kPages = (int)PhotoMode::Page::Count;
const char* const kPageName[kPages] = { "Lens", "Light", "People", "Print", "Quest" };
const float kStops[] = { 1.4f, 2.0f, 2.8f, 4.0f, 5.6f, 8.0f, 11.0f, 16.0f, 22.0f };
const float kLenses[] = { 14, 18, 24, 28, 35, 50, 70, 85, 105, 135, 200 };
const char* const kSky[] = { "Clear", "Cloudy", "Overcast", "Fog", "Rain", "Storm", "Snow", "Blizzard" };
const char* const kGrid[] = { "None", "Thirds", "Cross", "Diagonals" };
const UiColor kHair(1.0f, 1.0f, 1.0f, 0.28f);

// The nearest of a list, and a step along it.
template <size_t N> float stepped(const float (&list)[N], float now, int by) {
    int at = 0;
    for (int i = 0; i < (int)N; ++i) if (std::fabs(list[i] - now) < std::fabs(list[at] - now)) at = i;
    return list[(size_t)std::min(std::max(at + by, 0), (int)N - 1)];
}
template <size_t N> float place(const float (&list)[N], float now) {
    for (size_t i = 0; i + 1 < N; ++i) if (now <= list[i + 1]) return ((float)i + saturate((now - list[i]) / (list[i + 1] - list[i]))) / (float)(N - 1);
    return 1.0f;
}
int around(int v, int by, int n) { return ((v + by) % n + n) % n; }

void star(JobPen& p, float cx, float cy, float r, const UiColor& c, bool full) {
    for (int i = 0; i < 5; ++i) {
        const float a = TWO_PI * (float)i / 5.0f, b = TWO_PI * (float)((i + 2) % 5) / 5.0f;
        p.stroke(cx + r * std::sin(a), cy - r * std::cos(a), cx + r * std::sin(b), cy - r * std::cos(b), c, full ? std::fmax(0.34f * r, 1.5f) : 1.0f);
    }
}
void starRow(JobPen& p, float x, float y, int n) {
    for (int i = 0; i < 3; ++i) star(p, x + p.line * (0.45f + 0.95f * (float)i), y + 0.52f * p.line, 0.40f * p.line, i < n ? kGold : kFaint, i < n);
}
}

void PhotoMode::paint(JobPen& p) const {
    const float w = p.w, h = p.h;
    const UiColor black(0.012f, 0.012f, 0.014f, 1), white(0.95f, 0.945f, 0.92f, 1);
    float x0 = 0, y0 = 0, x1 = w, y1 = h;                  // what is left for the picture
    const auto border = [&](float side, float top, float bottom, const UiColor& c) {
        p.fill(0, 0, w, top, c); p.fill(0, h - bottom, w, bottom, c);
        p.fill(0, top, side, h - top - bottom, c); p.fill(w - side, top, side, h - top - bottom, c);
        x0 = side; x1 = w - side; y0 = top; y1 = h - bottom;
    };
    const float m = 0.035f * h;
    switch (m_frame) {
    case PhotoFrame::White: border(m, m, m, white); break;
    case PhotoFrame::Film: {
        border(0, 2.0f * m, 2.0f * m, black);
        const float hole = 0.8f * m, step = 1.9f * m;
        const int n = (int)(w / step);
        for (int i = 0; i < n; ++i) for (float y : { 0.6f * m, h - 1.4f * m }) p.fill(0.5f * (w - step * (float)n) + step * (float)i + 0.5f * (step - hole), y, hole, hole, UiColor(0.75f, 0.72f, 0.66f, 1));
        break;
    }
    case PhotoFrame::Wide: { const float bar = std::fmax(0.5f * (h - w / 2.39f), 0.0f); if (bar > 0.0f) border(0, bar, bar, black); else { const float side = 0.5f * (w - h * 2.39f); border(side, 0, 0, black); } break; }
    case PhotoFrame::Square: { const float side = 0.5f * (w - h); if (side > 0.0f) border(side, 0, 0, black); break; }
    case PhotoFrame::Postcard:
        border(m, m, 3.6f * m, white);
        if (!m_verdict.title.empty() || m_shutter > 0) p.stroke(m, h - 0.9f * m, w - m, h - 0.9f * m, UiColor(0.75f, 0.42f, 0.34f, 1), 2);
        for (int i = 0; i < 3; ++i) p.stroke(w - 5.0f * m, h - (1.5f + 0.5f * (float)i) * m, w - 1.4f * m, h - (1.5f + 0.5f * (float)i) * m, UiColor(0.35f, 0.40f, 0.52f, 1), 1);
        break;
    case PhotoFrame::Paper: {
        const UiColor sheet(0.84f, 0.83f, 0.79f, 1), ink(0.12f, 0.12f, 0.13f, 1);
        border(1.6f * m, 4.2f * m, 3.2f * m, sheet);
        p.stroke(1.6f * m, 0.7f * m, w - 1.6f * m, 0.7f * m, ink, 3); p.stroke(1.6f * m, 3.4f * m, w - 1.6f * m, 3.4f * m, ink, 1);
        for (int i = 0; i < 4; ++i) for (int k = 0; k < 3; ++k) {      // columns nobody reads
            const float cw = (w - 3.2f * m) / 4.0f, x = 1.6f * m + cw * (float)i;
            p.fill(x, h - (2.6f - 0.8f * (float)k) * m, cw * (k == 2 ? 0.55f : 0.92f), 0.22f * m, UiColor(0.45f, 0.44f, 0.42f, 1));
        }
        for (int i = 0; i < 9; ++i) p.fill(0.5f * w + ((float)i - 4.5f) * 2.0f * m, 1.2f * m, (i % 3 == 1 ? 1.2f : 1.6f) * m, 1.7f * m, ink);
        break;
    }
    default: break;
    }
    if (hidden()) return;
    const float pw = x1 - x0, ph = y1 - y0;
    if (m_grid == 1) for (int i = 1; i < 3; ++i) { p.stroke(x0 + pw * (float)i / 3, y0, x0 + pw * (float)i / 3, y1, kHair, 1); p.stroke(x0, y0 + ph * (float)i / 3, x1, y0 + ph * (float)i / 3, kHair, 1); }
    else if (m_grid == 2) { p.stroke(x0 + 0.5f * pw, y0, x0 + 0.5f * pw, y1, kHair, 1); p.stroke(x0, y0 + 0.5f * ph, x1, y0 + 0.5f * ph, kHair, 1); }
    else if (m_grid == 3) { p.stroke(x0, y0, x1, y1, kHair, 1); p.stroke(x0, y1, x1, y0, kHair, 1); }
    const float c = 0.018f * h, cx = 0.5f * w, cy = 0.5f * (y0 + y1);      // where it focuses
    for (int i = 0; i < 4; ++i) {
        const float sx = i & 1 ? 1.0f : -1.0f, sy = i & 2 ? 1.0f : -1.0f;
        p.stroke(cx + sx * c, cy + sy * c, cx + sx * 0.45f * c, cy + sy * c, m_focus > 0 ? kDim : kGold, 1.5f);
        p.stroke(cx + sx * c, cy + sy * c, cx + sx * c, cy + sy * 0.45f * c, m_focus > 0 ? kDim : kGold, 1.5f);
    }
}

void PhotoMode::panel(JobPen& p, const PhotoFeed& f, const PhotoInput& in, float dt) {
    (void)dt;
    const float L = p.line, C = p.cell, pad = 1.2f * C, bw = 38.0f * C, rowH = 1.75f * L;
    const float x = 1.5f * C, top = 0.8f * L;
    const DevUIInput& u = in.ui;
    const bool moved = std::fabs(u.mouseX - m_mx) + std::fabs(u.mouseY - m_my) > 0.5f;
    m_mx = u.mouseX; m_my = u.mouseY;

    if (in.nextPage) { m_page = (Page)around((int)m_page, 1, kPages); m_line = m_top = 0; }
    // The tabs, wherever we are.
    const float tabs = 1.6f * L, tw = bw / (float)kPages;
    for (int i = 0; i < kPages; ++i)
        if (u.mouseClicked && jobInside(u, x + tw * (float)i, top, tw, tabs)) { m_page = (Page)i; m_line = m_top = 0; }

    struct Row { std::string name, value; float share; int id; };      // share < 0: a choice, no bar
    enum { Mm = 0, Focus, Stop, Tilt, Expose, Hour, Sky, Plain, You, Pose, Face, Filter, Frame, Grid, Hide };
    std::vector<Row> rows;
    const float hour = m_hour >= 0 ? m_hour : f.hour;
    switch (m_page) {
    case Page::Lens:
        rows = { { "Lens", jobText("%.0f mm", (double)m_cam.mm), place(kLenses, m_cam.mm), Mm },
                 { "Focus", m_focus > 0 ? jobText("%.1f m", (double)m_focus) : jobText("the middle, %s", m_since < 299 ? jobText("%.1f m", (double)m_since).c_str() : "far"), m_focus > 0 ? std::sqrt(std::fmin(m_focus / 200.0f, 1.0f)) : 0.0f, Focus },
                 { "Aperture", jobText("f/%.*f", m_stop < 10 ? 1 : 0, (double)m_stop), place(kStops, m_stop), Stop },
                 { "Tilt", jobText("%+.0f deg", (double)(m_cam.roll * RAD2DEG)), 0.5f + 0.5f * m_cam.roll / 1.0472f, Tilt },
                 { "Exposure", jobText("%+.1f", (double)m_exposure), 0.5f + m_exposure / 6.0f, Expose } };
        break;
    case Page::Light:
        rows = { { "Hour", jobHour(hour), hour / 24.0f, Hour }, { "Sky", kSky[(size_t)std::min(std::max(m_sky >= 0 ? m_sky : f.sky, 0), 7)], -1, Sky },
                 { "Exposure", jobText("%+.1f", (double)m_exposure), 0.5f + m_exposure / 6.0f, Expose }, { "As it was", m_hour >= 0 || m_sky >= 0 ? "Enter" : "it is", -1, Plain } };
        break;
    case Page::People:
        rows = { { "You", m_player ? "in the picture" : "stepped aside", -1, You }, { "Pose", photoPoses()[(size_t)m_pose], -1, Pose }, { "Face", photoFaces()[(size_t)m_face], -1, Face } };
        break;
    case Page::Print:
        rows = { { "Filter", photoFilters()[(size_t)m_filter].name, -1, Filter }, { "Frame", photoFrameName(m_frame), -1, Frame }, { "Grid", kGrid[m_grid], -1, Grid }, { "Hide all this", "H", -1, Hide } };
        break;
    default: break;
    }
    const auto tabRow = [&] {
        for (int i = 0; i < kPages; ++i) {
            p.fill(x + tw * (float)i, top, tw, tabs, i == (int)m_page ? kPicked : kBar);
            p.middle(x + tw * ((float)i + 0.5f), top + 0.3f * L, kPageName[i], i == (int)m_page ? kInk : kDim);
        }
    };
    if (m_page == Page::Quest) {
        const float hh = p.h - top - tabs - 0.8f * L;
        p.fill(0, 0, p.w, p.h, UiColor(0.02f, 0.025f, 0.035f, 0.72f));
        tabRow();
        quest(p, in, x, top + tabs, std::fmin(p.w - 2.0f * x, 100.0f * C), hh);
        return;
    }

    const int n = (int)rows.size();
    if (u.navDown) m_line = around(m_line, 1, n);
    if (u.navUp) m_line = around(m_line, -1, n);
    m_line = std::min(m_line, n - 1);
    const float y0 = top + tabs, bh = 0.5f * L + rowH * (float)n + 0.3f * L;
    int by = (int)u.navRight - (int)u.navLeft;
    bool press = u.navActivate;
    float to = -1.0f;                                       // a share the mouse asks for
    for (int i = 0; i < n; ++i) {
        const float y = y0 + 0.4f * L + rowH * (float)i;
        if (!jobInside(u, x, y, bw, rowH)) continue;
        if (moved || u.mouseClicked) m_line = i;
        if (u.wheel != 0 && m_line == i) by += u.wheel > 0 ? 1 : -1;
        if (rows[(size_t)i].share >= 0 && u.mouseDown && u.mouseX >= x + pad) to = saturate((u.mouseX - x - pad) / (bw - 2 * pad));
        else if (u.mouseClicked) { if (rows[(size_t)i].id == Plain || rows[(size_t)i].id == Hide) press = true; else by += u.mouseX > x + 0.5f * bw ? 1 : -1; }
    }
    const int id = rows[(size_t)m_line].id;
    const float coarse = u.navFast ? 5.0f : 1.0f;
    if (by || press || to >= 0.0f) switch (id) {
    case Mm:     m_cam.mm = to >= 0 ? 14.0f * std::pow(200.0f / 14.0f, to) : stepped(kLenses, m_cam.mm, by); break;
    case Focus:
        if (press) m_focus = m_focus > 0 ? 0.0f : m_since;
        else if (to >= 0) m_focus = to < 0.02f ? 0.0f : std::fmax(200.0f * to * to, 0.3f);
        else { m_focus = (m_focus > 0 ? m_focus : m_since) * std::pow(1.08f, (float)by * coarse); m_focus = m_focus < 0.3f ? 0.0f : std::fmin(m_focus, 200.0f); }
        break;
    case Stop:   m_stop = to >= 0 ? kStops[(size_t)std::lround(to * 8.0f)] : stepped(kStops, m_stop, by); break;
    case Tilt:   m_cam.roll = press ? 0.0f : to >= 0 ? (std::fabs(to - 0.5f) < 0.02f ? 0.0f : (2 * to - 1) * 1.0472f) : clampf(m_cam.roll + DEG2RAD * (float)by * coarse, -1.0472f, 1.0472f); break;
    case Expose: m_exposure = press ? 0.0f : to >= 0 ? std::round((6 * to - 3) * 10) / 10 : clampf(m_exposure + 0.1f * (float)by * coarse, -3.0f, 3.0f); break;
    case Hour:   m_hour = to >= 0 ? std::fmin(std::round(to * 96.0f) / 4.0f, 23.75f) : press ? -1.0f : std::fmod(hour + 0.25f * (float)by * coarse + 24.0f, 24.0f); break;
    case Sky:    m_sky = press ? -1 : around(m_sky >= 0 ? m_sky : f.sky, by, 8); break;
    case Plain:  if (press) { m_hour = -1.0f; m_sky = -1; } break;
    case You:    m_player = !m_player; break;
    case Pose:   m_pose = press ? 0 : around(m_pose, by, (int)photoPoses().size()); break;
    case Face:   m_face = press ? 0 : around(m_face, by, (int)photoFaces().size()); break;
    case Filter: m_filter = press ? 0 : around(m_filter, by, (int)photoFilters().size()); break;
    case Frame:  m_frame = press ? PhotoFrame::None : (PhotoFrame)around((int)m_frame, by, (int)PhotoFrame::Count); break;
    case Grid:   m_grid = press ? 1 : around(m_grid, by, 4); break;
    case Hide:   if (press) { m_hidden = true; return; } break;
    }

    tabRow();
    p.fill(x, y0, bw, bh, kBack);
    for (int i = 0; i < n; ++i) {
        const Row& r = rows[(size_t)i];
        const float y = y0 + 0.4f * L + rowH * (float)i;
        const bool on = i == m_line;
        if (on) p.fill(x, y, bw, rowH - 0.1f * L, kPicked);
        p.text(x + pad, y + 0.18f * L, r.name, on ? kInk : kDim);
        const float room = bw - 2 * pad - p.width(r.name) - 2 * C;
        const std::string v = p.fit(r.share < 0 && on && r.id != Plain && r.id != Hide ? "< " + r.value + " >" : r.value, room);
        p.right(x + bw - pad, y + 0.18f * L, v, on ? kGold : kInk);
        if (r.share >= 0) {
            const float bx = x + pad, wide = bw - 2 * pad, yy = y + 1.35f * L;
            p.fill(bx, yy, wide, 2.0f * p.s, kTrough);
            p.fill(bx + saturate(r.share) * (wide - 3 * p.s), yy - 2 * p.s, 3 * p.s, 6 * p.s, on ? kGold : kDim);
        }
    }
    // What the keys do, on two short lines at the foot.
    const std::string a = "WASD move  Q E down up  mouse look  Z X tilt", b = "Space take it  F focus here  R go back  H hide  Tab page  Esc leave";
    const float wide = p.width(b) + 2 * pad, hy = p.h - 3.3f * L;
    p.fill(x, hy, wide, 2.7f * L, kBack);
    p.text(x + pad, hy + 0.25f * L, a, kDim);
    p.text(x + pad, hy + 1.35f * L, b, kDim);
}

void PhotoMode::quest(JobPen& p, const PhotoInput& in, float x, float y, float w, float h) {
    const std::vector<PhotoSubject>& all = photoSubjects();
    const DevUIInput& u = in.ui;
    const float L = p.line, C = p.cell, pad = 1.2f * C, rowH = 1.4f * L, head = 1.9f * L, foot = 4.6f * L;
    const int n = (int)all.size(), shown = std::max((int)((h - head - foot) / rowH), 1);
    m_line += (int)u.navDown - (int)u.navUp + ((int)u.navRight - (int)u.navLeft) * shown;
    m_line = std::min(std::max(m_line, 0), n - 1);
    if (u.navDown || u.navUp || u.navLeft || u.navRight) { if (m_line < m_top) m_top = m_line; if (m_line >= m_top + shown) m_top = m_line - shown + 1; }
    m_top = std::min(std::max(m_top - (int)std::lround(u.wheel * 3.0f), 0), std::max(n - shown, 0));
    for (int i = 0; i < shown && m_top + i < n; ++i) if (u.mouseClicked && jobInside(u, x, y + head + rowH * (float)i, w, rowH)) m_line = m_top + i;
    p.fill(x, y, w, h, kBack);
    p.text(x + pad, y + 0.4f * L, "THINGS WORTH A PICTURE", kGold);
    p.right(x + w - pad, y + 0.4f * L, jobText("%d of %d, %d stars of %d", album.found(), n, album.total(), 3 * n), kDim);
    for (int i = 0; i < shown && m_top + i < n; ++i) {
        const int k = m_top + i;
        const float ry = y + head + rowH * (float)i;
        const int got = album.stars[(size_t)k];
        p.fill(x + 0.5f * C, ry, w - C, rowH - 0.1f * L, k == m_line ? kPicked : kRow);
        p.text(x + pad, ry + 0.15f * L, all[(size_t)k].title, got ? kInk : kDim, w - 2 * pad - 4.0f * L);
        starRow(p, x + w - pad - 3.2f * L, ry + 0.12f * L, got);
    }
    if (n > shown) {
        const float by = y + head, bh = rowH * (float)shown;
        p.fill(x + w - 3 * p.s, by, 2 * p.s, bh, kTrough);
        p.fill(x + w - 3 * p.s, by + bh * (float)m_top / (float)n, 2 * p.s, bh * (float)shown / (float)n, kDim);
    }
    const PhotoSubject& s = all[(size_t)m_line];
    const float fy = y + h - foot + 0.3f * L;
    p.stroke(x + pad, fy, x + w - pad, fy, kTrough, 1);
    const float used = p.block(x + pad, fy + 0.3f * L, w - 2 * pad, 2, s.hint, kInk);
    p.block(x + pad, fy + 0.3f * L + used, w - 2 * pad, 2, std::string("One star for having it, one for a clean picture, one more ") + s.third + ".", kDim);
}

// The verdict: at the right, where the panel is not.
void PhotoMode::told(JobPen& p) const {
    const float L = p.line, C = p.cell, pad = 1.2f * C, w = 42.0f * C, x = p.w - w - 1.5f * C;
    const std::vector<std::string> title = p.wrap(m_verdict.title, w - 2 * pad - 5 * C, 2), word = p.wrap(m_verdict.word, w - 2 * pad, 3);
    const bool star_ = m_earned >= 0;
    const std::vector<std::string> won = star_ ? p.wrap(photoSubjects()[(size_t)m_earned].title, w - 2 * pad - 3.4f * L, 2) : std::vector<std::string>{};
    const float bars = 4.0f * 1.15f * L;
    const float h = 0.8f * L + 1.15f * L * (float)(title.size() + word.size()) + bars + 0.6f * L + (star_ ? 1.15f * L * (float)won.size() + 0.5f * L : 0) + (m_wrote ? 0 : 1.15f * L);
    float y = 0.8f * L;
    p.fill(x, y, w, h, kBack);
    p.fill(x, y, w, 2 * p.s, kGold);
    y += 0.4f * L;
    p.right(x + w - pad, y, jobText("%d", m_verdict.points), m_verdict.points >= 75 ? kGood : m_verdict.points >= 50 ? kGold : kInk);
    for (const std::string& t : title) { p.text(x + pad, y, t, kInk); y += 1.15f * L; }
    y += 0.2f * L;
    const struct { const char* name; float v; } bar[4] = { { "Place", m_verdict.place }, { "Level", m_verdict.level }, { "Light", m_verdict.light }, { "Room", m_verdict.space } };
    for (const auto& b : bar) { p.text(x + pad, y, b.name, kDim); p.bar(x + pad + 7 * C, y + 0.42f * L, w - 2 * pad - 7 * C, 0.25f * L, b.v, kWay); y += 1.15f * L; }
    y += 0.2f * L;
    for (const std::string& t : word) { p.text(x + pad, y, t, kDim); y += 1.15f * L; }
    if (star_) {
        y += 0.2f * L;
        float yy = y;
        for (const std::string& t : won) { p.text(x + pad, yy, t, kGold); yy += 1.15f * L; }
        starRow(p, x + w - pad - 3.0f * L, y, m_earnedStars);
        y = yy;
    }
    if (!m_wrote) p.text(x + pad, y, "The file could not be written.", kBad);
}

// Not the picture itself: DevUI has no textures. What stood where, in five flat shapes.
void photoSketch(JobPen& p, const PhotoShot& s, float x, float y, float w, float h) {
    const bool dark = s.hour < 5.5f || s.hour > 19.8f, low = !dark && (s.hour < 7.8f || s.hour > 17.0f);
    const float grey = s.sky >= 2 ? 0.6f : 0.0f;
    auto mix = [&](UiColor c) { const float g = (c.r + c.g + c.b) / 3.0f; return UiColor(lerpf(c.r, g, grey), lerpf(c.g, g, grey), lerpf(c.b, g, grey), 1); };
    const UiColor up = mix(dark ? UiColor(.05f, .07f, .14f) : low ? UiColor(.62f, .42f, .36f) : UiColor(.36f, .54f, .74f));
    const UiColor down = mix(dark ? UiColor(.07f, .07f, .08f) : UiColor(.27f, .27f, .28f));
    const float hy = clampf(y + 0.5f * h * (1.0f - s.horizon), y, y + h);
    for (int i = 0; i < 4; ++i) {                          // paler towards the horizon
        const float a = (hy - y) * (float)i / 4.0f, k = 1.0f + 0.13f * (float)i;
        p.fill(x, y + a, w, (hy - y) / 4.0f + 0.5f, UiColor(up.r * k, up.g * k, up.b * k, 1));
    }
    p.fill(x, hy, w, y + h - hy, down);
    static const UiColor ink[(int)PhotoKind::Count] = { { .20f, .21f, .25f, 1 }, { .80f, .55f, .36f, 1 }, { .60f, .58f, .54f, 1 }, { .85f, .66f, .16f, 1 }, { .48f, .54f, .58f, 1 }, { .70f, .74f, .78f, 1 } };
    for (const PhotoShot::Mark& m : s.marks) {             // the largest came first, so it lies behind
        const float cx = x + 0.5f * w * (1 + m.x), cy = y + 0.5f * h * (1 - m.y), hw = 0.5f * w * m.w, hh = 0.5f * h * m.h;
        const float x0 = std::fmax(cx - hw, x), x1 = std::fmin(cx + hw, x + w), y0 = std::fmax(cy - hh, y), y1 = std::fmin(cy + hh, y + h);
        const UiColor& c = ink[(size_t)m.kind];
        if (m.kind == (int)PhotoKind::Person && y1 - y0 > 6) {
            const float head = 0.18f * (y1 - y0), mx = 0.5f * (x0 + x1);
            p.fill(mx - 0.5f * head, y0, head, head, c);
            p.fill(x0, y0 + head, x1 - x0, y1 - y0 - head, UiColor(.30f, .22f, .26f, 1));
        } else p.fill(x0, y0, x1 - x0, y1 - y0, c);
        if (m.kind == (int)PhotoKind::Landmark && x1 - x0 > 8 && y1 - y0 > 8)
            for (int i = 0; i < 9; ++i) p.fill(lerpf(x0, x1, 0.18f + 0.26f * (float)(i % 3)), lerpf(y0, y1, 0.15f + 0.27f * (float)(i / 3)), 0.10f * (x1 - x0), 0.08f * (y1 - y0), dark ? UiColor(.95f, .80f, .45f, 1) : UiColor(.42f, .47f, .53f, 1));
    }
    p.edge(x, y, w, h, UiColor(0.9f, 0.9f, 0.88f, 1), 1.0f);
}

} // namespace pm
