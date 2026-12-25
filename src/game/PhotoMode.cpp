// PhotoMode.cpp - the camera in the hand, and the album. See PhotoMode.h. The panel is in
// PhotoModeDraw.cpp, the judge in PhotoModeJudge.cpp.
#include "PhotoMode.h"
#include <algorithm>
#include <cstdlib>
#include <sstream>

namespace pm {

// ---- the lens -----------------------------------------------------------------------
void PhotoCamera::basis(Vec3& right, Vec3& up) const {
    const Vec3 f = forward(), r(std::cos(yaw), 0, -std::sin(yaw)), u = cross(f, r);
    const float c = std::cos(roll), s = std::sin(roll);
    right = r * c + u * s;
    up = u * c - r * s;
}
bool PhotoCamera::project(const Vec3& p, float aspect, float& x, float& y, float& depth) const {
    Vec3 r, u;
    basis(r, u);
    const Vec3 d = p - eye;
    depth = dot(d, forward());
    if (depth < 0.05f) return false;
    const float t = 12.0f / mm;
    x = dot(d, r) / (depth * t * aspect);
    y = dot(d, u) / (depth * t);
    return true;
}

const std::vector<PhotoFilter>& photoFilters() {
    static const std::vector<PhotoFilter> all = {
        { "As it is", 0, 1, 1, 0, 0 },                  { "Evening edition", -.10f, 1.28f, 0, .050f, 0 },   { "Soft monochrome", .15f, .90f, 0, .020f, .05f },
        { "Faded print", .20f, .82f, .70f, .030f, .03f }, { "Neon", -.15f, 1.18f, 1.45f, 0, .10f },         { "Wet pavement", -.30f, 1.22f, .75f, .010f, .04f },
        { "Holiday slide", .10f, 1.12f, 1.35f, .015f, .02f }, { "Newsroom, pushed", .35f, 1.45f, 0, .090f, 0 }, { "Dream", .30f, .78f, 1.05f, 0, .22f },
        { "Tin roof", -.05f, 1.32f, .55f, .025f, 0 },   { "Late show", -.55f, 1.15f, 1.10f, .040f, .08f },  { "Clean and bright", .40f, .95f, 1.15f, -.020f, 0 } };
    return all;
}
const char* photoFrameName(PhotoFrame f) {
    static const char* const n[(int)PhotoFrame::Count] = { "None", "White border", "Strip of film", "Wide screen", "Square", "Postcard", "Front page" };
    return n[(int)f];
}
const std::vector<const char*>& photoPoses() {
    static const std::vector<const char*> all = { "As you were", "Arms folded", "Hands in pockets", "Leaning on it", "Looking up", "Waving somebody down", "Pointing at it", "Reading the paper", "Coffee in hand",
                                                  "Hat in the wind", "Mid stride", "Sitting on the kerb", "Shrugging", "Both arms up", "Taking a bow", "Taking a picture back" };
    return all;
}
const std::vector<const char*>& photoFaces() {
    static const std::vector<const char*> all = { "Your own", "A smile", "A laugh", "Surprised", "Not impressed", "Thinking about it", "Eyes closed", "Squinting", "Worried", "Shouting" };
    return all;
}

// What the settings come to in the engine's words. The lens is worked out as a lens: how
// wide the hole is decides how large a point far behind the subject gets on the film.
PhotoLook PhotoMode::look() const {
    const PhotoFilter& q = photoFilters()[(size_t)m_filter];
    PhotoLook l;
    l.exposureComp = m_exposure + q.exposure;
    l.contrast *= q.contrast; l.saturation *= q.saturation;
    l.grain = std::fmax(l.grain + q.grain, 0.0f);
    l.bloomStrength = std::fmin(l.bloomStrength + q.bloom, 0.4f);
    const float d = std::fmax(m_focus > 0.0f ? m_focus : m_since, 0.3f), f = m_cam.mm * 0.001f;
    l.focusDist = m_focus;
    const float blur = (m_cam.mm / m_stop) * (f / std::fmax(d - f, 0.1f)) / 36.0f;
    l.maxCoc = clampf(blur, 0.0004f, 0.022f);
    const float sharp = f * f / (m_stop * 0.00003f);       // from here on everything is sharp with the far end in focus
    l.focusRange = clampf(2.0f * d * d / sharp, 0.15f, 80.0f);
    l.dof = l.maxCoc > 0.0006f;
    return l;
}

// ---- moving -------------------------------------------------------------------------------
namespace {
float way(const PhotoFeed& f, const Vec3& a, const Vec3& b, float r) {
    if (!f.trace) return 1.0f;
    const float t = f.trace(a, b, r);
    return std::isfinite(t) ? saturate(t) : 0.0f;
}
float ground(const PhotoFeed& f, const Vec3& p) { const float y = f.floor ? f.floor(p) : 0.0f; return std::isfinite(y) ? y : 0.0f; }
}

void PhotoMode::open(const PhotoFeed& f) {
    m_open = true; m_hidden = false; m_judged = false;
    m_page = Page::Lens; m_line = m_top = 0;
    m_hour = -1.0f; m_sky = -1; m_pose = m_face = 0;
    m_exposure = m_focus = 0.0f; m_shutter = 0; m_told = m_flash = 0.0f;
    m_home = f.player + Vec3(0, 1.45f, 0);
    m_cam = PhotoCamera{};
    m_cam.yaw = std::isfinite(f.yaw) ? wrapPi(f.yaw) : 0.0f; m_cam.pitch = std::isfinite(f.pitch) ? clampf(f.pitch, -1.45f, 1.45f) : 0.0f;
    m_cam.mm = clampf(12.0f / std::tan(clampf(f.fov, 0.1f, 2.4f) * 0.5f), 14.0f, 200.0f);
    // From the head outwards to where the game's camera was: that way is known to be free,
    // whatever the game's own camera thought of the walls.
    const Vec3 to = f.eye - m_home;
    const float len = std::fmin(length(to), kReach);
    m_cam.eye = m_home;
    if (len > 0.05f && std::isfinite(len)) {
        const Vec3 dir = to / length(to);
        m_cam.eye = m_home + dir * std::fmax(way(f, m_home, m_home + dir * len, kBall) * len - 0.02f, 0.0f);
    }
    m_first = m_cam;
    m_since = 5.0f;
}

void PhotoMode::move(const PhotoFeed& f, const PhotoInput& in, float dt) {
    auto fine = [](float v) { return std::isfinite(v) ? v : 0.0f; };
    const float slow = 35.0f / std::fmax(m_cam.mm, 35.0f);        // a long lens turns gently
    m_cam.yaw = wrapPi(m_cam.yaw + clampf(fine(in.lookX), -1.5f, 1.5f) * slow);
    m_cam.pitch = clampf(m_cam.pitch + clampf(fine(in.lookY), -1.5f, 1.5f) * slow, -1.50f, 1.50f);
    m_cam.roll = clampf(m_cam.roll + clampf(fine(in.turn), -1.0f, 1.0f) * 0.7f * dt, -1.0472f, 1.0472f);
    const Vec3 flat(std::sin(m_cam.yaw), 0, std::cos(m_cam.yaw)), side(std::cos(m_cam.yaw), 0, -std::sin(m_cam.yaw));
    Vec3 want = side * fine(in.moveRight) + flat * fine(in.moveAhead) + Vec3(0, fine(in.moveUp), 0);
    want = clampLength(want, 1.0f) * ((in.fast ? 7.0f : 2.2f) * dt);
    if (lengthSq(want) < 1e-12f) return;
    // Straight, then along whatever was in the way.
    for (int pass = 0; pass < 4; ++pass) {
        const Vec3 part = pass == 0 ? want : pass == 1 ? Vec3(want.x, 0, 0) : pass == 2 ? Vec3(0, 0, want.z) : Vec3(0, want.y, 0);
        Vec3 to = m_cam.eye + part;
        to = m_home + clampLength(to - m_home, kReach);
        to.y = std::fmax(to.y, ground(f, to) + kBall + 0.02f);
        const float len = length(to - m_cam.eye);
        if (len < 1e-5f) continue;
        const float free = way(f, m_cam.eye, to, kBall);
        if (free >= 1.0f) { m_cam.eye = to; if (pass == 0) return; continue; }
        const float go = free * len - 0.02f;
        if (go > 0.0f) { m_cam.eye += (to - m_cam.eye) * (go / len); if (pass == 0) want = want * (1.0f - go / len); }
    }
}

// ---- one picture ------------------------------------------------------------------------------
void PhotoMode::shoot(const PhotoFeed& f, float aspect) {
    PhotoFeed now = f;                            // as it was asked to look
    if (m_hour >= 0.0f) now.hour = m_hour;
    if (m_sky >= 0) now.sky = m_sky;
    std::vector<PhotoThing> without;
    if (!m_player && f.things) { for (const PhotoThing& t : *f.things) if (t.doing != "you") without.push_back(t); now.things = &without; }
    if (m_frame == PhotoFrame::Square) aspect = 1.0f;
    m_verdict = judgePhoto(now, m_cam, aspect);
    m_judged = true;
    m_earned = -1; m_earnedStars = 0;
    PhotoShot s;
    int best = -1;
    for (int i = 0; i < (int)photoSubjects().size(); ++i) {
        const int n = photoStars(i, now, m_cam, m_verdict), more = n - album.stars[(size_t)i];
        if (n > s.stars) { s.stars = n; s.subject = i; }
        if (more > best && more > 0) { best = more; m_earned = i; m_earnedStars = n; }
        album.stars[(size_t)i] = std::max(album.stars[(size_t)i], n);
    }
    s.title = m_verdict.title; s.points = m_verdict.points; s.hour = now.hour; s.sky = now.sky; s.day = day;
    s.horizon = clampf(-std::tan(m_cam.pitch) * m_cam.mm / 12.0f, -4.0f, 4.0f);
    for (const PhotoSeen& q : m_verdict.seen) if (s.marks.size() < 8) s.marks.push_back({ (int)q.kind, q.x, q.y, q.wide, q.high });
    char name[48];
    std::snprintf(name, sizeof name, "photo_%d_%02d%02d_%d", day, (int)now.hour % 24, (int)(std::fmod(now.hour, 1.0f) * 60.0f), ++m_number);
    s.file = name;
    m_wrote = !save || save(s.file);
    if (!m_wrote) s.file.clear();
    album.shots.insert(album.shots.begin(), s);
    if ((int)album.shots.size() > PhotoAlbum::kMost) album.shots.pop_back();
    m_told = 9.0f; m_flash = 1.0f;
}

PhotoAct PhotoMode::frame(DevUI& ui, const PhotoFeed& f, const PhotoInput& in, float w, float h, float dt) {
    if (!m_open) return PhotoAct::None;
    dt = clampf(dt, 0.0f, 0.1f);
    JobPen p(ui, w, h, trace);
    PhotoAct act = PhotoAct::None;
    if (in.back && m_shutter == 0) {
        if (m_page == Page::Quest) { m_page = Page::Lens; m_line = m_top = 0; }
        else { m_open = false; return PhotoAct::Closed; }
    }
    if (in.reset) { const float mm = m_first.mm; m_cam = m_first; m_cam.mm = mm; }
    if (in.hide) m_hidden = !m_hidden;
    if (m_page != Page::Quest && m_shutter == 0) move(f, in, dt);
    // How far it is to what the middle of the picture shows.
    const Vec3 end = m_cam.eye + m_cam.forward() * 300.0f;
    m_since = std::fmax(way(f, m_cam.eye, end, 0.02f) * 300.0f, 0.3f);
    if (in.focusHere) m_focus = m_since;
    m_told = std::fmax(m_told - dt, 0.0f);
    m_flash = std::fmax(m_flash - 5.0f * dt, 0.0f);
    // The picture is written off the screen, so the panel has to have been gone for two frames.
    if (m_shutter > 0 && --m_shutter == 0) { shoot(f, w / std::fmax(h, 1.0f)); act = PhotoAct::Snapped; }
    else if (in.snap && m_shutter == 0 && m_page != Page::Quest) m_shutter = 3;
    if (m_page != Page::Quest) paint(p);
    if (m_shutter > 0) return act;
    if (act == PhotoAct::Snapped) return act;
    if (m_flash > 0.0f) p.fill(0, 0, w, h, UiColor(1, 1, 1, 0.45f * m_flash));
    if (!m_hidden) panel(p, f, in, dt);
    if (m_told > 0.0f && m_judged && m_page != Page::Quest) told(p);
    return act;
}

// ---- the album ------------------------------------------------------------------------------------
PhotoAlbum::PhotoAlbum() : stars(photoSubjects().size(), 0) {}
int PhotoAlbum::found() const { int n = 0; for (int s : stars) n += s > 0; return n; }
int PhotoAlbum::total() const { int n = 0; for (int s : stars) n += s; return n; }

std::string PhotoAlbum::save() const {
    std::string s = "person-photos " + std::to_string(kVersion) + "\n";
    char b[256];
    for (size_t i = 0; i < stars.size(); ++i)
        if (stars[i]) { std::snprintf(b, sizeof b, "star %s %d\n", photoSubjects()[i].key, stars[i]); s += b; }
    for (const PhotoShot& q : shots) {
        std::snprintf(b, sizeof b, "shot %d %d %d %d %.3f %.3f %s %s\n", q.points, q.day, q.sky, q.stars, (double)q.hour, (double)q.horizon,
                      q.subject >= 0 ? photoSubjects()[(size_t)q.subject].key : "-", q.file.empty() ? "-" : q.file.c_str());
        s += b;
        s += "title " + q.title + "\n";
        for (const PhotoShot::Mark& m : q.marks) { std::snprintf(b, sizeof b, "mark %d %.3f %.3f %.3f %.3f\n", m.kind, (double)m.x, (double)m.y, (double)m.w, (double)m.h); s += b; }
    }
    return s + "end\n";
}

namespace {
bool take(std::istringstream& in, float lo, float hi, float& out) {
    std::string w;
    if (!(in >> w)) return false;
    char* end = nullptr;
    const double v = std::strtod(w.c_str(), &end);
    if (end == w.c_str() || *end || !std::isfinite(v)) return false;
    out = clampf((float)std::fmin(std::fmax(v, -1e9), 1e9), lo, hi);
    return true;
}
bool take(std::istringstream& in, int lo, int hi, int& out) { float v; if (!take(in, (float)lo, (float)hi, v)) return false; out = (int)v; return true; }
int subjectOf(const std::string& key) {
    for (size_t i = 0; i < photoSubjects().size(); ++i) if (key == photoSubjects()[i].key) return (int)i;
    return -1;
}
std::string cleaned(const std::string& t, size_t most) {
    std::string s;
    for (char c : t) if (c >= 32 && c < 127 && s.size() < most) s += c;
    return s;
}
}
bool PhotoAlbum::load(const std::string& text, std::string& error) {
    error.clear();
    std::istringstream in(text);
    std::string line, word;
    PhotoAlbum a;
    bool head = false, open = false;              // open: the last shot can still be added to
    int lines = 0;
    while (std::getline(in, line) && ++lines < 4000) {
        std::istringstream l(line.substr(0, 400));
        if (!(l >> word)) continue;
        if (!head) {
            int v = 0;
            if (word != "person-photos" || !take(l, 0, 1000000, v) || v < 1) { error = "not an album"; return false; }
            if (v > kVersion) { error = "the album is from a newer game"; return false; }
            head = true;
            continue;
        }
        if (word == "end") break;
        std::string key, file;
        if (word == "star") { int n = 0; if (l >> key && subjectOf(key) >= 0 && take(l, 0, 3, n)) a.stars[(size_t)subjectOf(key)] = n; }
        else if (word == "shot") {
            PhotoShot q;
            open = false;
            if ((int)a.shots.size() < kMost && take(l, 0, 100, q.points) && take(l, 1, 1000000, q.day) && take(l, 0, 7, q.sky) && take(l, 0, 3, q.stars) && take(l, 0.0f, 24.0f, q.hour) && take(l, -4.0f, 4.0f, q.horizon) && l >> key >> file) {
                q.subject = subjectOf(key);
                // A name and nothing but a name: it may be handed to the disk.
                for (char& c : file) if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) c = '_';
                q.file = file == "_" ? "" : file.substr(0, 60);
                q.title = "A picture";
                a.shots.push_back(q);
                open = true;
            }
        } else if (word == "title" && open) { const std::string t = cleaned(line.size() > 6 ? line.substr(6) : "", 90); if (!t.empty()) a.shots.back().title = t; }
        else if (word == "mark" && open && a.shots.back().marks.size() < 8) {
            PhotoShot::Mark m;
            if (take(l, 0, (int)PhotoKind::Count - 1, m.kind) && take(l, -1.0f, 1.0f, m.x) && take(l, -1.0f, 1.0f, m.y) && take(l, 0.0f, 1.0f, m.w) && take(l, 0.0f, 1.0f, m.h)) a.shots.back().marks.push_back(m);
        }
    }
    if (!head) { error = "not an album"; return false; }
    *this = a;
    return true;
}

} // namespace pm
