#include "Interior.h"
#include <cmath>

namespace pm {

const char* roomKindName(RoomKind k) {
    switch (k) {
        case RoomKind::Street:  return "street";
        case RoomKind::Hideout: return "hideout";
        case RoomKind::Shop:    return "shop";
        case RoomKind::Garage:  return "garage";
        case RoomKind::Club:    return "club";
        default:                return "?";
    }
}

// -------------------------------- Room --------------------------------------
bool Room::contains(const Vec3& p, float pad) const {
    return p.x >= minp.x - pad && p.x <= maxp.x + pad &&
           p.y >= minp.y - pad && p.y <= maxp.y + pad &&
           p.z >= minp.z - pad && p.z <= maxp.z + pad;
}

float Room::volume() const {
    const float dx = maxp.x - minp.x;
    const float dy = maxp.y - minp.y;
    const float dz = maxp.z - minp.z;
    if (dx <= 0.0f || dy <= 0.0f || dz <= 0.0f) return 0.0f;
    return dx * dy * dz;
}

Vec3 Room::center() const {
    return (minp + maxp) * 0.5f;
}

// ------------------------------- Portal -------------------------------------
bool Portal::contains(const Vec3& p, float pad) const {
    const Vec3 d = p - center;
    return std::fabs(d.x) <= half.x + pad &&
           std::fabs(d.y) <= half.y + pad &&
           std::fabs(d.z) <= half.z + pad;
}

bool Portal::near(const Vec3& p, float extra) const {
    const float rx = half.x + extra;
    const float rz = half.z + extra;
    const float dx = p.x - center.x;
    const float dz = p.z - center.z;
    if (dx * dx + dz * dz > rx * rx + rz * rz) return false;
    return std::fabs(p.y - center.y) <= half.y + 0.6f;
}

int Portal::other(int room) const {
    if (room == a) return b;
    if (room == b) return a;
    return -1;
}

bool Portal::links(int ra, int rb) const {
    return (a == ra && b == rb) || (a == rb && b == ra);
}

// ---------------------------- InteriorWorld ---------------------------------
static Room streetRoom() {
    Room r;
    r.kind = RoomKind::Street;
    r.minp = Vec3(-1.0e6f, -1.0e6f, -1.0e6f);
    r.maxp = Vec3( 1.0e6f,  1.0e6f,  1.0e6f);
    r.ambient = 1.0f;
    r.muffle = 0.0f;
    r.weatherSeal = false;
    r.spawn = Vec3();
    r.name = "street";
    return r;
}

void InteriorWorld::reset() {
    m_nRoom = 1;
    m_nPortal = 0;
    m_room = kStreet;
    m_from = kStreet;
    m_changed = false;
    m_haveLast = false;
    m_lastActor = Vec3();
    m_rooms[0] = streetRoom();
}

void InteriorWorld::snap(const Vec3& p) {
    m_from = m_room;
    m_room = contain(p);
    m_changed = (m_from != m_room);
    m_lastActor = p;
    m_haveLast = true;
}

const Room& InteriorWorld::room(int i) const {
    if (i < 0 || i >= m_nRoom) return m_rooms[0];
    return m_rooms[i];
}

const Portal& InteriorWorld::portal(int i) const {
    static Portal dummy;
    if (i < 0 || i >= m_nPortal) return dummy;
    return m_portals[i];
}

Portal& InteriorWorld::portal(int i) {
    static Portal dummy;
    if (i < 0 || i >= m_nPortal) return dummy;
    return m_portals[i];
}

int InteriorWorld::addRoom(const Room& r) {
    if (m_nRoom >= kMaxRooms) return -1;
    const int id = m_nRoom;
    m_rooms[id] = r;
    // A room with a flipped box is an empty room. Swap so contains() works.
    Room& dst = m_rooms[id];
    if (dst.maxp.x < dst.minp.x) { float t = dst.minp.x; dst.minp.x = dst.maxp.x; dst.maxp.x = t; }
    if (dst.maxp.y < dst.minp.y) { float t = dst.minp.y; dst.minp.y = dst.maxp.y; dst.maxp.y = t; }
    if (dst.maxp.z < dst.minp.z) { float t = dst.minp.z; dst.minp.z = dst.maxp.z; dst.maxp.z = t; }
    if (lengthSq(dst.spawn) < 1.0e-8f) dst.spawn = dst.center();
    if (!dst.name || !dst.name[0]) dst.name = roomKindName(dst.kind);
    m_nRoom++;
    return id;
}

int InteriorWorld::addPortal(const Portal& p) {
    if (m_nPortal >= kMaxPortals) return -1;
    if (p.a < 0 || p.b < 0 || p.a >= m_nRoom || p.b >= m_nRoom || p.a == p.b)
        return -1;
    const int id = m_nPortal;
    m_portals[id] = p;
    Portal& d = m_portals[id];
    if (d.half.x < 0.05f) d.half.x = 0.05f;
    if (d.half.y < 0.05f) d.half.y = 0.05f;
    if (d.half.z < 0.05f) d.half.z = 0.05f;

    // From a toward b. The street has no useful centre, so a street portal
    // aims at the interior it serves.
    Vec3 from = (d.a == kStreet) ? d.center : m_rooms[d.a].center();
    Vec3 to   = (d.b == kStreet) ? d.center : m_rooms[d.b].center();
    Vec3 n = to - from;
    n.y = 0.0f;
    d.normal = normalizeSafe(n, Vec3(0, 0, 1));

    if (d.locked) {
        d.openness = 0.0f;
        d.wantOpen = false;
    } else if (d.autoDoor) {
        d.openness = 0.0f;
        d.wantOpen = false;
    } else {
        d.openness = 1.0f;
        d.wantOpen = true;
    }
    m_nPortal++;
    return id;
}

void InteriorWorld::setLocked(int i, bool locked) {
    if (i < 0 || i >= m_nPortal) return;
    m_portals[i].locked = locked;
    if (locked) m_portals[i].wantOpen = false;
}

void InteriorWorld::setWantOpen(int i, bool open) {
    if (i < 0 || i >= m_nPortal) return;
    if (m_portals[i].locked) return;
    m_portals[i].wantOpen = open;
}

int InteriorWorld::contain(const Vec3& p) const {
    int best = kStreet;
    float bestVol = 1.0e30f;
    for (int i = 1; i < m_nRoom; ++i) {
        if (!m_rooms[i].contains(p)) continue;
        const float v = m_rooms[i].volume();
        if (v < bestVol) {
            bestVol = v;
            best = i;
        }
    }
    return best;
}

int InteriorWorld::nearPortal(const Vec3& p, float extra) const {
    int best = -1;
    float bestD = 1.0e30f;
    for (int i = 0; i < m_nPortal; ++i) {
        if (!m_portals[i].near(p, extra)) continue;
        const float d = lengthXZ(p - m_portals[i].center);
        if (d < bestD) { bestD = d; best = i; }
    }
    return best;
}

bool InteriorWorld::canCross(int from, int to, const Vec3& p) const {
    if (from == to) return true;
    for (int i = 0; i < m_nPortal; ++i) {
        const Portal& d = m_portals[i];
        if (!d.links(from, to) || !d.clear()) continue;
        if (d.contains(p, 0.35f)) return true;
    }
    return false;
}

void InteriorWorld::go(int next) {
    if (next == m_room) {
        m_changed = false;
        return;
    }
    m_from = m_room;
    m_room = next;
    m_changed = true;
}

void InteriorWorld::update(float dt, const Vec3& actor) {
    m_changed = false;
    if (dt < 0.0f) dt = 0.0f;
    // A reset, a load, a hospital cut: the body is not in the doorway.
    if (m_haveLast && lengthXZ(actor - m_lastActor) > 12.0f) {
        snap(actor);
        m_changed = (m_from != m_room);
    }
    m_lastActor = actor;
    m_haveLast = true;

    for (int i = 0; i < m_nPortal; ++i) {
        Portal& d = m_portals[i];
        if (d.autoDoor && !d.locked)
            d.wantOpen = d.near(actor, 1.6f);
        if (d.locked) d.wantOpen = false;
        const float goal = d.wantOpen ? 1.0f : 0.0f;
        const float spd = (d.openSpeed > 0.05f) ? d.openSpeed : 2.4f;
        d.openness = moveTowards(d.openness, goal, spd * dt);
    }

    const int cand = contain(actor);
    if (cand != m_room && canCross(m_room, cand, actor))
        go(cand);
}

bool InteriorWorld::linked(int from, int to, int maxHops) const {
    if (from == to) return true;
    if (from < 0 || to < 0 || from >= m_nRoom || to >= m_nRoom) return false;
    if (maxHops < 0) return false;

    bool seen[kMaxRooms] = {};
    int q[kMaxRooms];
    int hops[kMaxRooms];
    int qh = 0, qt = 0;
    q[qt] = from;
    hops[qt] = 0;
    seen[from] = true;
    qt++;

    while (qh < qt) {
        const int r = q[qh];
        const int h = hops[qh];
        qh++;
        if (r == to) return true;
        if (h >= maxHops) continue;
        for (int i = 0; i < m_nPortal; ++i) {
            const Portal& d = m_portals[i];
            if (!d.clear()) continue;
            const int n = d.other(r);
            if (n < 0 || seen[n]) continue;
            seen[n] = true;
            q[qt] = n;
            hops[qt] = h + 1;
            qt++;
        }
    }
    return seen[to];
}

bool InteriorWorld::visible(const Vec3& eye, const Vec3& target, int maxHops) const {
    return linked(contain(eye), contain(target), maxHops);
}

// The low roof already in the yard: centre (-5, 1.90, -9), half XZ 1.5.
// The hideout is the air under it. The door faces the spawn ( +Z ).
void installYardHideout(InteriorWorld& w) {
    Room r;
    r.kind = RoomKind::Hideout;
    r.minp = Vec3(-6.45f, 0.00f, -10.45f);
    r.maxp = Vec3(-3.55f, 1.82f,  -7.55f);
    r.ambient = 0.40f;
    r.muffle = 0.74f;
    r.weatherSeal = true;
    r.spawn = Vec3(-5.0f, 0.0f, -9.0f);
    r.name = "hideout";
    const int id = w.addRoom(r);
    if (id < 0) return;

    Portal p;
    p.a = InteriorWorld::kStreet;
    p.b = id;
    p.center = Vec3(-5.0f, 0.95f, -7.50f);
    p.half = Vec3(0.85f, 0.95f, 0.40f);
    p.autoDoor = true;
    p.locked = false;
    w.addPortal(p);
}

} // namespace pm
