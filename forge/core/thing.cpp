// thing.cpp - see thing.h.
#include "thing.h"
#include <sstream>

ThingData THING;

void mass(float kg) { THING.mass = kg; }
void sound(const std::string& m) { THING.sound = m; }
void collideBox(const std::string& m, const Vec3& c, const Vec3& h, const Quat& r) { Shape3 s; s.kind = Shape3::Box; s.material = m; s.a = c; s.b = h; s.rot = r; THING.collision.push_back(s); }
void collideCapsule(const std::string& m, const Vec3& a, const Vec3& b, float r) { Shape3 s; s.kind = Shape3::Capsule; s.material = m; s.a = a; s.b = b; s.r = r; THING.collision.push_back(s); }
void collideSphere(const std::string& m, const Vec3& c, float r) { Shape3 s; s.kind = Shape3::Sphere; s.material = m; s.a = c; s.r = r; THING.collision.push_back(s); }
void collideHull(const std::string& m, const std::vector<Vec3>& p) { Shape3 s; s.kind = Shape3::Hull; s.material = m; s.pts = p; THING.collision.push_back(s); }
void edgeLine(const Vec3& a, const Vec3& b) { THING.edges.push_back({a, b}); }
void socket(const std::string& n, const std::string& k, const Vec3& p, const Quat& r) { THING.sockets.push_back({n, k, p, r}); }
void action(const std::string& k, const Vec3& p, const Vec3& f, float r, const std::string& s) { Action a; a.kind = k; a.pos = p; a.facing = f; a.radius = r; a.socket = s; THING.actions.push_back(a); }

static void v3(FILE* f, const Vec3& v) { fprintf(f, " %.5f %.5f %.5f", v.x, v.y, v.z); }
static void q4(FILE* f, const Quat& q) { fprintf(f, " %.6f %.6f %.6f %.6f", q.x, q.y, q.z, q.w); }
bool writeThing(const std::string& path, const ThingData& t, const std::vector<std::string>& extra) {
    FILE* f = nullptr; if (fopen_s(&f, path.c_str(), "w") || !f) return false;
    fprintf(f, "thing 1\nname %s\n", t.name.c_str());
    for (const std::string& s : extra) fprintf(f, "%s\n", s.c_str());
    fprintf(f, "mass %.3f\nsound %s\n", t.mass, t.sound.c_str());
    for (const Shape3& s : t.collision) {
        switch (s.kind) {
            case Shape3::Box: fprintf(f, "box %s", s.material.c_str()); v3(f, s.a); v3(f, s.b); q4(f, s.rot); break;
            case Shape3::Capsule: fprintf(f, "capsule %s", s.material.c_str()); v3(f, s.a); v3(f, s.b); fprintf(f, " %.5f", s.r); break;
            case Shape3::Sphere: fprintf(f, "sphere %s", s.material.c_str()); v3(f, s.a); fprintf(f, " %.5f", s.r); break;
            case Shape3::Hull: fprintf(f, "hull %s %zu", s.material.c_str(), s.pts.size()); for (const Vec3& p : s.pts) v3(f, p); break;
        }
        fprintf(f, "\n");
    }
    for (auto& e : t.edges) { fprintf(f, "edge"); v3(f, e.first); v3(f, e.second); fprintf(f, "\n"); }
    for (const Socket& s : t.sockets) { fprintf(f, "socket %s %s", s.name.c_str(), s.kind.c_str()); v3(f, s.pos); q4(f, s.rot); fprintf(f, "\n"); }
    for (const Action& a : t.actions) { fprintf(f, "action %s", a.kind.c_str()); v3(f, a.pos); v3(f, a.facing); fprintf(f, " %.4f %s\n", a.radius, a.socket.empty() ? "-" : a.socket.c_str()); }
    fclose(f); return true;
}

bool readThing(const std::string& path, ThingData& t, std::vector<std::string>& extra, std::string& err) {
    FILE* f = nullptr; if (fopen_s(&f, path.c_str(), "r") || !f) { err = path + " is missing"; return false; }
    t = ThingData(); extra.clear(); char buf[8192]; int ln = 0; bool head = false;
    auto V = [](std::istringstream& s) { Vec3 v; s >> v.x >> v.y >> v.z; return v; };
    auto Q = [](std::istringstream& s) { Quat q; s >> q.x >> q.y >> q.z >> q.w; return q; };
    while (fgets(buf, sizeof buf, f)) {
        ++ln; std::string line(buf); while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) line.pop_back(); if (line.empty()) continue;
        std::istringstream s(line); std::string k; s >> k;
        if (k == "thing") { int v = 0; s >> v; if (v != 1) { err = "unknown thing version"; fclose(f); return false; } head = true; }
        else if (k == "name") s >> t.name;
        else if (k == "mass") s >> t.mass;
        else if (k == "sound") s >> t.sound;
        else if (k == "box") { Shape3 q; q.kind = Shape3::Box; s >> q.material; q.a = V(s); q.b = V(s); q.rot = Q(s); t.collision.push_back(q); }
        else if (k == "capsule") { Shape3 q; q.kind = Shape3::Capsule; s >> q.material; q.a = V(s); q.b = V(s); s >> q.r; t.collision.push_back(q); }
        else if (k == "sphere") { Shape3 q; q.kind = Shape3::Sphere; s >> q.material; q.a = V(s); s >> q.r; t.collision.push_back(q); }
        else if (k == "hull") { Shape3 q; q.kind = Shape3::Hull; size_t n = 0; s >> q.material >> n; for (size_t i = 0; i < n; ++i) q.pts.push_back(V(s)); t.collision.push_back(q); }
        else if (k == "edge") { Vec3 a = V(s), b = V(s); t.edges.push_back({a, b}); }
        else if (k == "socket") { Socket q; s >> q.name >> q.kind; q.pos = V(s); q.rot = Q(s); t.sockets.push_back(q); }
        else if (k == "action") { Action a; s >> a.kind; a.pos = V(s); a.facing = V(s); s >> a.radius >> a.socket; if (a.socket == "-") a.socket.clear(); t.actions.push_back(a); }
        else extra.push_back(line);
        if (s.fail()) { err = path + ": line " + std::to_string(ln) + " is malformed"; fclose(f); return false; }
    }
    fclose(f);
    if (!head) { err = path + ": no 'thing 1' header"; return false; }
    return true;
}

std::vector<std::string> checkThing(const ThingData& t, const Vec3& lo, const Vec3& hi) {
    std::vector<std::string> out; char b[256];
    if (!(t.mass > 0)) out.push_back("mass is not set");
    if (t.collision.empty()) out.push_back("no collision shape");
    Vec3 l = lo - Vec3(.05f,.05f,.05f), h = hi + Vec3(.05f,.05f,.05f);
    auto inside = [&](const Vec3& p) { return p.x >= l.x && p.y >= l.y && p.z >= l.z && p.x <= h.x && p.y <= h.y && p.z <= h.z; };
    for (size_t i = 0; i < t.collision.size(); ++i) { const Shape3& s = t.collision[i]; bool ok = true;
        if (s.kind == Shape3::Box) { Vec3 r = Vec3(std::fabs(s.b.x), std::fabs(s.b.y), std::fabs(s.b.z)); if (!inside(s.a - r) || !inside(s.a + r)) ok = std::fabs(s.rot.w) < .999f; }   // rotated boxes: corner test skipped
        else if (s.kind == Shape3::Hull) { for (const Vec3& p : s.pts) ok = ok && inside(p); }
        else ok = inside(s.a) && (s.kind != Shape3::Capsule || inside(s.b));
        if (!ok) { snprintf(b, sizeof b, "collision shape %zu sticks out of the bounds", i); out.push_back(b); } }
    for (const Action& a : t.actions) {
        if (!a.socket.empty()) { bool f = false; for (const Socket& s : t.sockets) f = f || s.name == a.socket; if (!f) out.push_back("action " + a.kind + " uses missing socket " + a.socket); }
        if (std::fabs(length(a.facing) - 1) > .01f) out.push_back("action " + a.kind + ": facing is not a unit vector");
        else if (std::fabs(a.facing.y) > .5f) out.push_back("action " + a.kind + ": facing points up or down");
    }
    return out;
}
