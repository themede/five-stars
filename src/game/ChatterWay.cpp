#include "ChatterWay.h"
#include "CityMap.h"
#include "../world/LandHeight.h"
#include "../world/NewYork.h"
#include "../world/Roads.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>

namespace pm {
namespace {

const char* const kCount[] = { "no", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve" };
std::string blocks(int n) {
    n = std::max(n, 1);
    return (n <= 12 ? std::string(kCount[n]) : std::to_string(n)) + (n == 1 ? " block" : " blocks");
}
std::string titled(const char* capitals) {
    std::string o;
    bool first = true;
    for (const char* c = capitals; *c; ++c) { o += first ? *c : (char)std::tolower((unsigned char)*c); first = *c == ' '; }
    return o;
}
bool shouted(const char* t) { for (; *t; ++t) if (*t >= 'a' && *t <= 'z') return false; return true; }
bool beyond(const Vec3& p) { return p.x > 1640.0f; }

// The way round here people call the points of the compass.
std::string heading(const Vec3& d, bool kings) {
    if (std::fabs(d.z) >= std::fabs(d.x)) return kings ? (d.z > 0 ? "north, away from the beach" : "south, towards the beach") : (d.z > 0
        ? "uptown" : "downtown");
    return kings ? (d.x > 0 ? "east, away from the water" : "west, towards the water") : (d.x > 0 ? "east, towards the river"
        : "west, away from the river");
}
int handOf(const Vec3& in, const Vec3& out) {                    // left handed: x is right of z
    const float s = in.z * out.x - in.x * out.z;
    return s > 0.0f ? 1 : -1;
}
const char* hand(int t) { return t < 0 ? "left" : "right"; }
} // namespace

void ChatterWay::init(const NewYork& city, const RoadNet& net, const CityMap& map) {
    m_net = &net; m_map = &map;
    m_places.clear(); m_marked = false;
    for (const NyLabel& l : city.labels()) {
        if (!l.text || !l.text[0] || l.rank == 0) continue;
        if (l.pos.x > ny::kShoreX + 130.0f && !beyond(l.pos)) continue;                // out in the river
        ChatPlace p;
        p.pos = Vec3(l.pos.x, Land::streetAt(l.pos.x, l.pos.z), l.pos.z);              // relief: roads are asked for at their true height
        p.name = l.text;
        const size_t n = std::strlen(l.text);
        if (shouted(l.text)) { p.kind = ChatPlace::Subway; p.name = titled(l.text) + " station"; p.say = "the subway at " + titled(l.text); }
        else if (n > 7 && !std::strcmp(l.text + n - 7, " Street") && std::isdigit((unsigned char)l.text[0])) { p.kind = ChatPlace::El;
            p.name = "The El, " + p.name; p.say = "the El at " + std::string(l.text); }
        else {
            const std::string t = p.name;
            if (t.find("Pier") != std::string::npos || t.find("Dock") != std::string::npos ||
                t.find("Ferry") != std::string::npos) p.kind = ChatPlace::Pier;
            const bool bare = t.compare(0, 4, "Pier") == 0 || t.compare(0, 4, "The ") == 0 || t.compare(0, 3, "St ") == 0 ||
                t.find("Green") != std::string::npos ||
                              t.find("Plaza") != std::string::npos || t.find("Park") != std::string::npos || t.find("Square") != std::string::npos ||
                                  t.find("Sky Tours") == 0;
            p.say = bare ? (t.compare(0, 4, "The ") == 0 ? "the " + t.substr(4) : t) : "the " + t;
        }
        // Two stations of one name on two lines, a label twice: the nearer one is meant anyway.
        bool twice = false;
        for (const ChatPlace& o : m_places) twice |= o.name == p.name && lengthXZ(o.pos - p.pos) < 60.0f;
        if (!twice) m_places.push_back(p);
    }
}

void ChatterWay::setMarker(bool on, const Vec3& pos) {
    if (m_marked) m_places.pop_back();
    m_marked = on && std::isfinite(pos.x + pos.z);
    if (!m_marked) return;
    ChatPlace p;
    p.name = "The mark on my map"; p.say = "that place on your map"; p.pos = Vec3(pos.x, Land::streetAt(pos.x, pos.z), pos.z);
    m_places.push_back(p);
}

std::vector<int> ChatterWay::suggest(const Vec3& from, int most) const {
    std::vector<std::pair<float, int>> by[2];                    // stations, everything else
    for (size_t i = 0; i < m_places.size(); ++i) {
        const ChatPlace& p = m_places[i];
        const float d = lengthXZ(p.pos - from);
        if (m_marked && i + 1 == m_places.size()) continue;
        if (d < 45.0f || beyond(p.pos) != beyond(from)) continue;
        by[p.kind == ChatPlace::Subway || p.kind == ChatPlace::El ? 0 : 1].push_back({ d, (int)i });
    }
    std::vector<int> out;
    if (m_marked && most > 0) out.push_back((int)m_places.size() - 1);
    for (auto& v : by) std::sort(v.begin(), v.end());
    bool have[2] = { false, false };
    for (const auto& s : by[0]) {
        const bool el = m_places[(size_t)s.second].kind == ChatPlace::El;
        if (!have[el] && (int)out.size() < most) { have[el] = true; out.push_back(s.second); }
    }
    for (const auto& s : by[1]) if ((int)out.size() < most) out.push_back(s.second);
    return out;
}

std::string ChatterWay::street(const Vec3& p) const {
    if (!m_net || !std::isfinite(p.x + p.y + p.z)) return "";
    const int l = m_net->nearestLink(p, 14.0f);
    if (l < 0 || m_net->link(l).fast()) return "";
    const char* n = m_net->streetName(l);
    return n ? n : "";
}

ChatRoute ChatterWay::find(const Vec3& from, const Vec3& to) const {
    ChatRoute r;
    if (!m_net || !m_map || !std::isfinite(from.x + from.y + from.z + to.x + to.y + to.z)) return r;
    if (lengthXZ(to - from) < 22.0f) { r.found = r.here = true; return r; }
    if (beyond(from) != beyond(to)) { r.river = true; return r; }
    r.kings = beyond(from);
    std::vector<int> ways;
    float s0 = 0, s1 = 0;
    if (!m_map->findPath(from, 0.0f, false, to, ways, s0, s1) || ways.empty()) return r;
    const RoadNet& net = *m_net;
    auto dirOf = [&](int way) { return net.link(way / 2).dir * (way & 1 ? -1.0f : 1.0f); };
    auto cross_ = [&](int way) {                                  // the junction at the end of it has other streets
        const RoadLink& l = net.link(way / 2);
        const RoadNode& n = net.node(way & 1 ? l.a : l.b);
        int others = 0;
        for (int k = 0; k < n.legs; ++k) { const RoadLink& o = net.link(n.leg[k]); others += !o.fast() && std::fabs(dot(o.dir, l.dir)) < 0.7f; }
        return others > 0;
    };
    Vec3 last;
    for (size_t i = 0; i < ways.size(); ++i) {
        const RoadLink& l = net.link(ways[i] / 2);
        const float len = ways.size() == 1 ? std::fabs(s1 - s0) : i == 0 ? l.length - s0 : i + 1 == ways.size() ? s1 : l.length;
        const char* name = net.streetName(ways[i] / 2);
        const Vec3 d = dirOf(ways[i]);
        r.metres += len;
        // A step along the first or the last street that is no more than the width of a junction is no leg.
        if ((i == 0 || i + 1 == ways.size()) && len < 14.0f && ways.size() > 1) { if (i + 1 == ways.size() && !r.legs.empty()) break; else continue; }
        const bool on = !r.legs.empty() && r.legs.back().street == (name ? name : "") && dot(d, last) > 0.7f;
        if (!on) {
            ChatLeg g;
            g.street = name ? name : ""; g.dir = d;
            if (!r.legs.empty() && std::fabs(dot(d, last)) < 0.7f) g.turn = handOf(last, d);
            r.legs.push_back(g);
        }
        ChatLeg& g = r.legs.back();
        g.metres += len;
        // The last stretch counts as a block only when most of one is walked.
        if (i + 1 < ways.size() ? cross_(ways[i]) : len > 30.0f && g.blocks == 0) ++g.blocks;
        last = d;
    }
    if (r.legs.empty()) { r.here = r.found = true; return r; }
    // Which hand it is on at the end.
    const ChatLeg& g = r.legs.back();
    const RoadLink& e = net.link(ways.back() / 2);
    const Vec3 a = net.node(e.a).pos, off = to - a;
    const float aside = g.dir.z * off.x - g.dir.x * off.z;
    const float s = clampf(dot(off, e.dir), 0.0f, e.length);
    r.off = lengthXZ(off - e.dir * s);
    const bool further = dot(off - e.dir * s, g.dir) > std::fabs(aside);          // past the end of the street
    r.side = further || std::fabs(aside) < 4.0f || std::fabs(dot(dirOf(ways.back()), g.dir)) < 0.7f ? 0 : aside > 0 ? 1 : -1;
    r.found = true;
    return r;
}

ChatRoute ChatterWay::twisted(ChatRoute r) {
    // Every corner after the wrong one is a mirror image, too: it all sounds right.
    for (ChatLeg& g : r.legs) if (g.turn) {
        g.turn = -g.turn;
        g.dir = g.dir * -1.0f;
        r.side = -r.side;
        return r;
    }
    if (!r.legs.empty()) { r.legs[0].dir = r.legs[0].dir * -1.0f; r.side = -r.side; }
    return r;
}

std::vector<std::string> ChatterWay::words(const ChatRoute& given, const std::string& what, const Vec3& look, bool wrong, uint32_t seed) const {
    std::vector<std::string> out;
    if (!given.found || given.here || given.legs.empty()) return out;
    const ChatRoute r = wrong ? twisted(given) : given;
    // Where the first leg goes, from where the asker stands.
    const ChatLeg& f = r.legs[0];
    const Vec3 l = normalizeSafe(Vec3(look.x, 0, look.z), Vec3(0, 0, 1));
    const float ahead = dot(f.dir, l), side = l.z * f.dir.x - l.x * f.dir.z;
    const char* where = ahead > 0.7f ? "straight ahead of you" : ahead < -0.7f ? "behind you, so turn round" : side > 0 ? "to your right"
        : "to your left";
    const std::string on = f.street.empty() ? "Walk" : (seed & 1u ? "Take " : "Go along ") + f.street;
    out.push_back(on + " " + heading(f.dir, r.kings) + ". That is " + where + ".");
    // Whoever has to remember more than three turns remembers none.
    std::string s;
    const size_t told = std::min(r.legs.size(), (size_t)4);
    if (r.legs.size() == 1) s = f.blocks > 0 ? "Keep on for " + blocks(f.blocks) + "." : "It is only a few steps.";
    else s = "Go " + blocks(f.blocks) + ",";
    for (size_t i = 1; i < told; ++i) {
        const ChatLeg& g = r.legs[i];
        const std::string into = g.street.empty() ? "there" : "on " + g.street;
        std::string t = g.turn ? std::string(i == 1 ? "then " : "Then ") + hand(g.turn) + " " + into : std::string(i == 1 ? "then straight on "
            : "Then straight on ") + into;
        if (g.blocks > 0 && (i + 1 < told || g.blocks > 1)) t += ", for " + blocks(g.blocks);
        t += ".";
        if (!s.empty() && s.size() + t.size() > 88) { out.push_back(s); s = t; if (i == 1) s[0] = 'T'; }
        else s += s.empty() ? t : " " + t;
    }
    if (!s.empty()) out.push_back(s);
    if (r.legs.size() > told) out.push_back("After that, ask again. Nobody keeps more than three corners in the head.");
    else {
        std::string name = what.empty() ? "It" : what;
        name[0] = (char)std::toupper((unsigned char)name[0]);
        // Some places lie well away from any street: across the grass, out on the pier.
        if (r.off > 45.0f) out.push_back("From there walk on" + (r.side ? std::string(" to your ") + hand(r.side)
            : std::string("")) + ": " + what + " is about " + std::to_string((int)(r.off / 25.0f + 0.5f) * 25) + " metres off.");
        else out.push_back(name + " is " + (r.side ? std::string("on your ") + hand(r.side) : "right in front of you") + ".");
    }
    return out;
}

} // namespace pm
