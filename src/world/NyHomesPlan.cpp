#include "NyHomesPlan.h"
#include <algorithm>
#include <cmath>

namespace pm {

const char* homeSlotName(HomeSlotKind k) {
    static const char* const n[(int)HomeSlotKind::Count] = { "bed", "sofa", "against the wall", "on the wall", "on a shelf", "table", "corner", "chair", "rug" };
    return n[(int)k];
}

void HomeSlot::box(Vec3& lo, Vec3& hi) const {
    const float s = turn == 1 ? 1.0f : turn == 3 ? -1.0f : 0.0f, c = turn == 0 ? 1.0f : turn == 2 ? -1.0f : 0.0f;
    const float z0 = homeSlotBacked(kind) ? 0.0f : -.5f * d, z1 = z0 + d;
    lo = Vec3(1e9f, at.y, 1e9f); hi = Vec3(-1e9f, at.y + h, -1e9f);
    for (float x : { -.5f * w, .5f * w }) for (float z : { z0, z1 }) {
        const float X = at.x + x * c + z * s, Z = at.z - x * s + z * c;
        lo.x = std::min(lo.x, X); hi.x = std::max(hi.x, X);
        lo.z = std::min(lo.z, Z); hi.z = std::max(hi.z, Z);
    }
}

const HomeSpot& HomePlan::spot(HomeSpotKind k) const {
    for (const HomeSpot& s : spots) if (s.kind == k) return s;
    return spots.front();
}
bool HomePlan::holds(const Vec3& p, float more) const {
    for (const HomeRoomPlan& r : rooms)
        if (p.x > r.lo.x - more && p.x < r.hi.x + more && p.z > r.lo.z - more && p.z < r.hi.z + more && p.y > r.lo.y - .6f && p.y < r.hi.y) return true;
    return false;
}


bool homeSlotView(const HomePlan& p, int slot, Vec3& eye, Vec3& look) {
    if (slot < 0 || slot >= (int)p.slots.size()) return false;
    const HomeSlot& s = p.slots[(size_t)slot];
    const HomeRoomPlan& r = p.rooms[(size_t)s.room];
    Vec3 lo, hi;
    s.box(lo, hi);
    // Of a tall place the lower part: what is put there stands on the floor.
    const Vec3 mid((lo.x + hi.x) * .5f, std::min((lo.y + hi.y) * .5f, lo.y + .75f), (lo.z + hi.z) * .5f);
    const float yaw = HALF_PI * (float)s.turn;
    const Vec3 out(std::sin(yaw), 0, std::cos(yaw));
    const float floor = s.kind == HomeSlotKind::Wall || s.kind == HomeSlotKind::Top ? r.lo.y : s.at.y, up = floor + std::min(1.7f, r.hi.y - floor - .25f);
    float best = -1e9f;
    if (s.seen) { eye = s.eye; best = 0; }
    for (int i = 0; i <= 8 && !s.seen; ++i)
        for (int j = 0; j <= 8; ++j) {
            const Vec3 e(lerpf(r.lo.x + .45f, r.hi.x - .45f, (float)i / 8), up, lerpf(r.lo.z + .45f, r.hi.z - .45f, (float)j / 8));
            const Vec3 d = e - mid;
            const float far_ = lengthXZ(d);
            if (far_ < 1.0f) continue;
            const float front = (d.x * out.x + d.z * out.z) / far_;
            // Three metres off, half from the side, and not inside a bookcase.
            float mark = -std::fabs(far_ - 3.4f) + (homeSlotBacked(s.kind) ? 1.6f * std::min(front, .85f) : 0.0f);
            for (const HomeSlot& q : p.slots) {
                if (q.h < 1.4f || &q == &s || q.kind == HomeSlotKind::Wall) continue;
                Vec3 a, b;
                q.box(a, b);
                if (e.y > b.y || e.y < a.y) continue;
                if (e.x > a.x - .35f && e.x < b.x + .35f && e.z > a.z - .35f && e.z < b.z + .35f) mark -= 6.0f;
            }
            if (mark > best) { best = mark; eye = e; }
        }
    const Vec3 d = mid - eye;
    const float turn = -.26f, c = std::cos(turn), n = std::sin(turn);
    look = eye + Vec3(d.x * c + d.z * n, d.y, d.z * c - d.x * n);
    return best > -1e8f;
}

namespace {
using K = HomeSlotKind;
using P = HomeSpotKind;

// Writes a plan down in the home's own metres.
struct Maker {
    HomePlan p;
    int now = 0;
    Maker(HomeKind kind, const char* name, const char* address, const char* line, const Vec3& origin) {
        p.kind = kind; p.name = name; p.address = address; p.line = line; p.origin = origin;
    }
    void room(const char* n, float x0, float x1, float z0, float z1, float high, float y = 0.0f, bool out = false) {
        now = (int)p.rooms.size();
        p.rooms.push_back({ n, p.origin + Vec3(x0, y, z0), p.origin + Vec3(x1, y + high, z1), out });
    }
    void slot(K k, const char* n, float x, float z, int turn, float w, float d, float h, float y = 0.0f, bool ledge = false) {
        HomeSlot s;
        s.kind = k; s.name = n; s.at = p.origin + Vec3(x, y, z); s.turn = turn; s.w = w; s.d = d; s.h = h; s.room = now; s.ledge = ledge;
        p.slots.push_back(s);
    }
    void bed(const char* n, float x, float z, int t, float w = 1.75f, float y = 0) { slot(K::Bed, n, x, z, t, w, 2.18f, 2.1f, y); }
    void sofa(const char* n, float x, float z, int t, float y = 0) { slot(K::Sofa, n, x, z, t, 2.32f, 1.0f, 1.15f, y); }
    void side(const char* n, float x, float z, int t, float w = 1.6f, float d = .5f, float y = 0) { slot(K::Side, n, x, z, t, w, d, 2.15f, y); }
    void wall(const char* n, float x, float y, float z, int t, float w = 1.4f, float h = 1.0f) { slot(K::Wall, n, x, z, t, w, .14f, h, y); }
    void top(const char* n, float x, float y, float z, int t, bool ledge, float w = .56f, float d = .34f, float h = .55f) { slot(K::Top, n, x, z, t, w, d, h, y, ledge); }
    void table(const char* n, float x, float z, int t, float w = 1.3f, float d = .82f, float y = 0) { slot(K::Table, n, x, z, t, w, d, 1.35f, y); }
    void corner(const char* n, float x, float z, float y = 0) { slot(K::Corner, n, x, z, 0, .62f, .62f, 2.0f, y); }
    void chair(const char* n, float x, float z, int t, float y = 0) { slot(K::Chair, n, x, z, t, .76f, .80f, 1.2f, y); }
    void rug(const char* n, float x, float z, float w = 2.6f, float d = 1.75f, float y = 0) { slot(K::Rug, n, x, z, 0, w, d, .05f, y); }
    void eye(float x, float y, float z) { p.slots.back().seen = true; p.slots.back().eye = p.origin + Vec3(x, y, z); }
    void spot(P k, float x, float z, int looks, float y = 0) { p.spots.push_back({ k, p.origin + Vec3(x, y, z), HALF_PI * (float)(looks == 3 ? -1 : looks) }); }
    void view(const char* n, const Vec3& eye, const Vec3& look) { p.views.push_back({ n, p.origin + eye, p.origin + look }); }
    // World coordinates: out there nobody counts from the home's corner.
    void street(float x, float y, float z, int looks) { p.street = Vec3(x, y, z); p.streetYaw = HALF_PI * (float)(looks == 3 ? -1 : looks); }
};

// One room on the roof of a tenement facing the park, and the roof in front of it.
HomePlan walkup() {
    Maker m(HomeKind::Walkup, "Rooftop room", "Eighth Avenue at the Green", "One room built on a tenement roof, five flights up. The park is across the avenue.", Vec3(-357.3f, 14.45f, 521.5f));
    m.room("Rooftop room", .25f, 10.75f, .25f, 7.75f, 2.7f);
    m.bed("by the chimney wall", 4.15f, 7.75f, 2);
    m.sofa("beside the kitchen", 8.3f, .25f, 0);
    m.table("before the sofa", 8.2f, 2.75f, 0);
    m.side("facing the door", .25f, 4.4f, 1, 1.5f); m.eye(3.6f, 1.65f, 3.7f);
    m.side("between the windows", 9.0f, 7.75f, 2, 1.4f);
    m.corner("by the terrace window", 10.38f, 7.38f);
    m.corner("at the end of the sofa", 10.35f, .65f);
    m.chair("at the north window", 7.0f, 6.5f, 2);
    m.chair("across the table", 9.62f, 2.8f, 3);
    m.rug("in the middle", 5.6f, 4.6f);
    m.wall("over the sofa", 8.3f, 1.35f, .25f, 0);
    m.top("on the shelf over the sofa", 9.6f, 1.2f, .25f, 0, true);
    m.wall("over the bed", 4.15f, 1.55f, 7.75f, 2, 1.4f, .95f);
    m.wall("on the bathroom wall", 1.5f, 1.2f, 2.85f, 0, 1.2f);
    m.top("on the counter", 6.0f, .92f, .25f, 0, false);
    m.top("on the shelf by the bed", 5.62f, 1.25f, 7.75f, 2, true);
    m.room("Bathroom", .25f, 2.75f, .25f, 2.75f, 2.7f);
    m.room("Tar beach", 11.0f, 14.1f, 0, 8.0f, 2.2f, 0, true);
    m.corner("at the south end of the roof", 13.4f, .6f);
    m.chair("on the roof", 12.6f, 6.9f, 1); m.eye(12.0f, 1.65f, 3.9f);
    m.spot(P::Door, 1.05f, 6.9f, 3); m.spot(P::Kitchen, 4.7f, 1.35f, 2); m.spot(P::Wardrobe, 2.3f, 6.6f, 0);
    m.spot(P::Stash, 5.65f, 6.95f, 0); m.spot(P::Desk, 1.0f, 5.75f, 3); m.spot(P::Bath, 1.75f, 1.9f, 3);
    m.p.lift = true;
    m.p.inside = m.p.spots[0].at;
    m.street(-341.6f, 0, 531.2f, 3);
    m.view("from the avenue", Vec3(38, -10, -16), Vec3(6, 1, 4));
    m.view("over the park", Vec3(12.2f, 1.65f, 5.0f), Vec3(80, -6, 34));
    m.view("down the avenue", Vec3(13.2f, 1.65f, 4.0f), Vec3(26, -5, -60));
    m.view("the room", Vec3(1.0f, 1.65f, 5.9f), Vec3(9, .8f, 3.0f));
    return m.p;
}

// The top floor of a tenement on Third Avenue: every room opens into the next, and
// the trains go by below the front windows.
HomePlan railroad() {
    Maker m(HomeKind::Railroad, "Railroad flat", "Third Avenue, over the El", "Four rooms in a row and a bathtub in the kitchen. The trains pass below the front windows.", Vec3(443.3f, 17.25f, -343.3f));
    m.room("Front parlour", .25f, 5.15f, .25f, 7.05f, 2.75f);
    m.sofa("along the south wall", 2.9f, .25f, 0);
    m.table("before the sofa", 2.75f, 2.45f, 0, 1.3f, .8f);
    m.chair("at the front window", 1.2f, 2.55f, 1);
    m.side("by the north wall", 1.5f, 7.05f, 2, 1.6f);
    m.side("next to the bedroom", 3.75f, 7.05f, 2, 1.6f, .64f);
    m.corner("in the window corner", .68f, .68f);
    m.corner("by the bedroom wall", 4.75f, .66f);
    m.rug("in the parlour", 2.75f, 3.6f, 2.5f);
    m.wall("over the sofa", 2.9f, 1.35f, .25f, 0);
    m.top("on the shelf by the sofa", 1.65f, 1.2f, .25f, 0, true);
    m.wall("on the bedroom wall", 5.15f, 1.2f, 2.6f, 3, 1.2f);
    m.room("Bedroom", 5.25f, 9.3f, .25f, 7.05f, 2.75f);
    m.bed("in the bedroom", 7.1f, .25f, 0);
    m.side("at the foot of the bed", 9.3f, 3.2f, 3, 1.4f, .46f);
    m.corner("beside the bed", 5.65f, .65f);
    m.chair("in the bedroom", 5.8f, 3.3f, 1);
    m.wall("over the bed", 7.1f, 1.55f, .25f, 0, 1.4f, .95f);
    m.room("Kitchen", 9.4f, 14.4f, .25f, 7.05f, 2.75f);
    m.table("in the kitchen", 12.4f, 3.05f, 0, 1.2f, .8f);
    m.chair("at the kitchen table", 11.35f, 3.05f, 1);
    m.chair("across the kitchen table", 13.45f, 3.05f, 3);
    m.top("on the counter", 12.1f, .92f, .25f, 0, false);
    m.top("over the bathtub", 13.5f, 1.45f, .25f, 0, true);
    m.room("Back room", 14.5f, 19.9f, .25f, 7.05f, 2.75f);
    m.side("in the back room", 17.1f, .25f, 0, 1.6f, .64f);
    m.side("by the bathroom", 19.9f, 2.6f, 3, 1.5f);
    m.table("in the back room", 17.0f, 2.85f, 0);
    m.chair("in the back room", 15.45f, 2.85f, 1);
    m.corner("in the back corner", 14.9f, .66f);
    m.wall("on the kitchen wall", 14.5f, 1.3f, 2.4f, 1);
    m.room("Bathroom", 20.0f, 22.05f, .25f, 7.05f, 2.75f);
    m.spot(P::Door, 10.55f, 6.25f, 0); m.spot(P::Kitchen, 11.0f, 1.35f, 2); m.spot(P::Wardrobe, 8.45f, 5.95f, 0);
    m.spot(P::Stash, 5.8f, 6.35f, 0); m.spot(P::Desk, 11.75f, 6.3f, 0); m.spot(P::Bath, 13.5f, 1.5f, 2);
    m.p.lift = true;
    m.p.inside = m.p.spots[0].at;
    m.street(441.8f, 0, -330.0f, 1);
    m.view("from across the avenue", Vec3(-26, -13, -20), Vec3(4, 0, 6));
    m.view("over the elevated", Vec3(1.0f, 1.65f, 3.6f), Vec3(-30, -14, 26));
    m.view("across the roofs", Vec3(6.9f, 1.6f, 5.6f), Vec3(14, 1, 60));
    m.view("room after room", Vec3(.9f, 1.65f, 5.6f), Vec3(16, 1.1f, 4.6f));
    return m.p;
}

// The middle one of three brownstones on the lawn below the bridge: the floor up
// the stoop, and the garden behind it, which ends at the river.
HomePlan brownstone() {
    Maker m(HomeKind::Brownstone, "Parlour floor", "Quay Street, Ropewalk Heights", "The parlour floor of a brownstone, up the stoop, with a garden down to the river.", Vec3(1946.0f, 1.56f, 393.1f));
    m.room("Kitchen", .3f, 3.8f, .3f, 6.5f, 3.3f);
    m.table("in the kitchen", 1.75f, 4.0f, 0, 1.3f, .8f);
    m.chair("at the kitchen table", 1.75f, 3.0f, 0);
    m.top("on the counter", 3.0f, .92f, 6.5f, 2, false);
    m.room("Back parlour", 3.9f, 7.95f, .3f, 6.5f, 3.3f);
    m.bed("in the back parlour", 6.3f, .3f, 0); m.eye(7.3f, 1.65f, 5.6f);
    m.corner("beside the bed", 7.6f, .7f);
    m.wall("over the bed", 6.3f, 1.6f, .3f, 0);
    m.wall("on the bathroom wall", 5.2f, 1.5f, 4.6f, 2, .9f, .8f);
    m.room("Front parlour", 8.1f, 13.7f, .3f, 4.95f, 3.3f);
    m.sofa("facing the fire", 10.55f, 4.95f, 2);
    m.table("before the fire", 10.7f, 2.75f, 0, 1.3f, .8f);
    m.chair("by the fire", 9.35f, .98f, 1);
    m.chair("at the front window", 12.75f, 2.9f, 3);
    m.side("by the folding doors", 8.1f, 4.15f, 1, 1.4f);
    m.corner("in the window corner", 13.3f, .7f);
    m.rug("on the hearth", 10.7f, 2.6f);
    m.wall("over the sofa", 10.55f, 1.6f, 4.95f, 2, 1.8f);
    m.top("on the shelf by the sofa", 9.2f, 1.25f, 4.95f, 2, true);
    m.wall("over the mantel", 10.9f, 1.85f, .3f, 0, 1.3f, 1.0f);
    m.top("on the mantel", 10.5f, 1.185f, .3f, 0, false, .56f, .30f, .5f);
    m.room("Hall", 8.1f, 13.7f, 5.05f, 6.5f, 3.3f);
    m.wall("in the hall", 10.6f, 1.3f, 6.5f, 2);
    m.room("Bathroom", 3.9f, 6.2f, 4.75f, 6.5f, 3.3f);
    m.room("Garden", -16.0f, -.0f, .1f, 6.7f, 4.0f, -1.5f, true);
    m.table("in the garden", -8.6f, 3.4f, 1, 1.3f, .82f, -1.5f);
    m.chair("in the garden", -8.6f, 1.9f, 0, -1.5f);
    m.chair("across the garden table", -8.6f, 4.9f, 2, -1.5f);
    m.corner("at the garden's end", -15.0f, 1.0f, -1.5f);
    m.spot(P::Door, 12.8f, 5.78f, 1); m.spot(P::Kitchen, 1.5f, 5.35f, 0); m.spot(P::Wardrobe, 4.5f, 1.5f, 2);
    m.spot(P::Stash, 12.15f, 1.05f, 2); m.spot(P::Desk, 2.4f, 1.1f, 2); m.spot(P::Bath, 5.1f, 5.4f, 0);
    m.p.inside = m.p.spots[0].at;
    m.street(1974.0f, 0, 398.95f, 3);
    m.view("from the street", Vec3(33, .3f, -8), Vec3(12, 3, 4));
    m.view("over the river", Vec3(-1.6f, 1.65f, 4.5f), Vec3(-80, 0, -40));
    m.view("the garden", Vec3(-15.0f, .2f, 5.4f), Vec3(0, 1.5f, 3.0f));
    m.view("the front parlour", Vec3(8.6f, 1.65f, 2.3f), Vec3(13, .9f, 2.9f));
    return m.p;
}

// The top of a warehouse on the quay: one great room with a sleeping gallery.
HomePlan loft() {
    Maker m(HomeKind::Loft, "Warehouse loft", "The Cooperage, on the quay", "One great room under steel windows, with a gallery to sleep on. The whole river lies before it.", Vec3(1919.4f, 16.5f, 686.0f));
    m.room("Loft", .3f, 17.7f, .3f, 14.7f, 4.9f);
    m.sofa("before the windows", 7.2f, 7.5f, 3);
    m.table("between sofa and windows", 4.7f, 7.5f, 1);
    m.chair("by the south window", 3.2f, 5.6f, 0);
    m.chair("by the north window", 3.2f, 9.4f, 2);
    m.rug("before the windows", 5.0f, 7.5f, 2.6f, 1.8f);
    m.table("for eating", 9.8f, 11.4f, 0, 1.75f, 1.0f);
    m.chair("at the west end of the table", 8.4f, 11.4f, 1);
    m.chair("at the east end of the table", 11.2f, 11.4f, 3);
    m.side("in the north-west corner", 2.3f, 14.7f, 2, 1.8f, .66f);
    m.side("by the lift", 13.0f, 14.7f, 2, 1.8f, .66f);
    m.side("next to that", 15.6f, 14.7f, 2, 1.8f, .5f);
    m.corner("in the south-west corner", .75f, .75f);
    m.corner("under the gallery", 12.6f, 7.4f);
    m.wall("on the lift wall", 17.7f, 1.3f, 13.75f, 3, 1.4f, 1.2f);
    m.wall("between the north windows", 12.95f, 2.3f, 14.7f, 2, 1.8f, 1.2f);
    m.top("on the counter", 17.7f, .92f, 4.2f, 3, false); m.eye(14.6f, 1.65f, 6.2f);
    m.top("on the brick ledge", .3f, 1.0f, 5.2f, 1, true);
    m.bed("on the gallery", 17.7f, 4.2f, 3, 1.75f, 2.55f); m.eye(13.3f, 4.2f, 6.6f);
    m.side("on the gallery", 14.9f, .3f, 0, 1.6f, .5f, 2.55f); m.eye(14.2f, 4.2f, 3.6f);
    m.corner("by the bed", 17.3f, 2.6f, 2.55f);
    m.top("on the gallery shelf", 16.3f, 3.7f, .3f, 0, true); m.eye(14.2f, 4.2f, 3.0f);
    m.chair("at the gallery rail", 12.86f, 6.9f, 3, 2.55f); m.eye(15.0f, 4.2f, 5.4f);
    m.rug("on the gallery", 14.1f, 4.2f, 2.0f, 1.5f, 2.55f); m.eye(13.0f, 4.2f, 6.6f);
    m.wall("over the bed", 17.7f, 4.0f, 4.2f, 3, 1.4f, .8f); m.eye(13.6f, 4.2f, 5.6f);
    m.room("Bathroom", 14.3f, 17.7f, .3f, 3.4f, 2.3f);
    m.spot(P::Door, 16.4f, 11.6f, 1); m.spot(P::Kitchen, 16.5f, 5.3f, 1); m.spot(P::Wardrobe, 16.4f, 6.95f, 1, 2.55f);
    m.spot(P::Stash, 7.75f, 13.9f, 0); m.spot(P::Desk, 16.9f, 9.2f, 1); m.spot(P::Bath, 15.7f, 2.0f, 1);
    m.p.lift = true;
    m.p.inside = m.p.spots[0].at;
    m.street(1917.9f, 0, 693.4f, 1);
    m.view("from the quay", Vec3(-15, -14.5f, -14), Vec3(5, 1, 7));
    m.view("the river and the towers", Vec3(1.6f, 1.65f, 7.2f), Vec3(-300, -4, 30));
    m.view("over the warehouse roofs", Vec3(3.0f, 1.65f, 2.2f), Vec3(-90, 6, -440));
    m.view("from the gallery", Vec3(12.6f, 4.2f, 2.0f), Vec3(3, .8f, 9.5f));
    m.view("the great room", Vec3(16.0f, 1.65f, 11.6f), Vec3(4, 1.4f, 5.0f));
    return m.p;
}

// Moored at a finger pier in Gravel Basin.
HomePlan houseboat() {
    Maker m(HomeKind::Houseboat, "Houseboat", "Gravel Basin, east pier", "Eighteen metres of old barge with a cabin on it. The river comes in at the kitchen window.", Vec3(2038.0f, .45f, -318.6f));
    m.room("Saloon", 7.05f, 14.48f, .47f, 5.53f, 2.3f);
    m.sofa("along the south side", 10.0f, .47f, 0);
    m.table("in the saloon", 9.9f, 2.45f, 0, 1.2f, .74f);
    m.side("by the after door", 12.75f, .47f, 0, 1.6f, .46f);
    m.chair("in the saloon", 11.6f, 2.75f, 3);
    m.rug("in the saloon", 9.9f, 2.5f, 2.4f, 1.6f);
    m.corner("aft", 14.1f, .85f);
    m.wall("on the after bulkhead", 14.48f, 1.15f, 2.6f, 3, 1.2f, .85f);
    m.top("on the shelf by the after door", 14.48f, 1.15f, 3.6f, 3, true);
    m.wall("on the fore bulkhead", 7.05f, 1.2f, 2.9f, 1, .9f, .8f);
    m.top("on the counter", 11.05f, .92f, 5.53f, 2, false);
    m.room("Cabin", 3.32f, 6.95f, .47f, 5.53f, 2.3f);
    m.bed("in the cabin", 5.1f, 5.53f, 2, 1.7f);
    m.corner("beside the bunk", 3.75f, 5.1f);
    m.top("by the fore door", 3.32f, 1.25f, 2.75f, 1, true, .5f, .28f, .5f);
    m.room("Heads", 7.05f, 8.55f, 3.75f, 5.53f, 2.3f);
    m.room("Fore deck", 0, 3.2f, 0, 6.0f, 2.2f, 0, true);
    m.chair("on the fore deck", 1.6f, 3.9f, 3);
    m.room("After deck", 14.6f, 18.0f, 0, 6.0f, 2.2f, 0, true);
    m.corner("on the after deck", 17.3f, .75f);
    m.spot(P::Door, 13.8f, 4.75f, 1); m.spot(P::Kitchen, 9.9f, 4.35f, 0); m.spot(P::Wardrobe, 5.75f, 1.6f, 2);
    m.spot(P::Stash, 13.4f, 3.5f, 2); m.spot(P::Desk, 12.35f, 4.7f, 0); m.spot(P::Bath, 7.85f, 4.35f, 0);
    m.p.inside = m.p.spots[0].at;
    m.street(2060.5f, 0, -311.0f, 3);
    m.view("from the quay", Vec3(26, 3.2f, 17), Vec3(8, .8f, 3));
    m.view("out of the basin", Vec3(2.2f, 1.65f, 2.2f), Vec3(-300, 6, 60));
    m.view("over the counter", Vec3(9.9f, 1.6f, 4.4f), Vec3(4, 2.5f, 60));
    m.view("the saloon", Vec3(14.0f, 1.65f, 4.6f), Vec3(8, .8f, 1.5f));
    return m.p;
}

HomePlan overShop() {
    Maker m(HomeKind::OverShop, "Flat over the shop", "Larkin Avenue at Ropewalk", "Three rooms over a shop on Larkin Avenue. The market wakes up under the front windows.", Vec3(2552.4f, 7.15f, 757.7f));
    m.room("Living room", .25f, 6.95f, .25f, 7.4f, 2.75f);
    m.sofa("along the south wall", 3.8f, .25f, 0);
    m.table("before the sofa", 3.8f, 2.45f, 0, 1.3f, .8f);
    m.chair("at the front window", 1.45f, 2.55f, 1);
    m.chair("by the corner window", 1.45f, 5.35f, 1);
    m.side("beside the sofa", 5.85f, .25f, 0, 1.6f, .64f);
    m.side("by the north wall", 1.35f, 7.4f, 2, 1.6f);
    m.corner("in the window corner", .7f, .7f);
    m.rug("in the living room", 3.8f, 3.0f);
    m.wall("over the sofa", 3.8f, 1.35f, .25f, 0);
    m.top("on the shelf by the sofa", 2.7f, 1.2f, .25f, 0, true);
    m.wall("on the kitchen wall", 6.95f, 1.2f, 2.9f, 3, 1.2f);
    m.room("Kitchen", 7.05f, 11.3f, .25f, 7.4f, 2.75f);
    m.table("in the kitchen", 9.2f, 3.0f, 0, 1.3f, .8f);
    m.chair("at the kitchen table", 7.95f, 3.0f, 1);
    m.chair("across the kitchen table", 10.45f, 3.0f, 3);
    m.top("on the counter", 10.4f, .92f, .25f, 0, false);
    m.room("Bedroom", 11.4f, 15.7f, .25f, 7.4f, 2.75f);
    m.bed("in the bedroom", 13.5f, .25f, 0);
    m.side("by the bathroom wall", 15.7f, 3.4f, 3, 1.4f, .48f);
    m.corner("beside the bed", 11.85f, .66f);
    m.chair("in the bedroom", 14.9f, 6.75f, 2);
    m.wall("over the bed", 13.5f, 1.55f, .25f, 0, 1.4f, .95f);
    m.top("on the bedroom shelf", 11.4f, 1.2f, 3.6f, 1, true);
    m.room("Bathroom", 15.8f, 17.95f, .25f, 7.4f, 2.75f);
    m.spot(P::Door, 8.55f, 6.6f, 0); m.spot(P::Kitchen, 8.9f, 1.35f, 2); m.spot(P::Wardrobe, 12.35f, 6.3f, 0);
    m.spot(P::Stash, 12.15f, 2.75f, 3); m.spot(P::Desk, 10.25f, 6.65f, 0); m.spot(P::Bath, 16.8f, 2.6f, 2);
    m.p.lift = true;
    m.p.inside = m.p.spots[0].at;
    m.street(2559.0f, 0, 772.3f, 2);
    m.view("from the corner", Vec3(-22, -5.4f, 26), Vec3(6, 0, 5));
    m.view("down Larkin Avenue", Vec3(1.0f, 1.65f, 3.7f), Vec3(-60, -6, 2));
    m.view("up the side street", Vec3(3.5f, 1.65f, 6.2f), Vec3(1, -5, 60));
    m.view("the living room", Vec3(6.4f, 1.65f, 5.1f), Vec3(1.8f, .9f, 1.8f));
    return m.p;
}

// Boards, a porch before and a balcony behind, on the open ground by the boardwalk.
HomePlan porch() {
    const float up = 3.0f;
    Maker m(HomeKind::Porch, "House with a porch", "Breakwater Avenue", "A wooden house of two floors. A porch to the street, a balcony to the sea, the fairground next door.", Vec3(2695.0f, .54f, -688.0f));
    m.room("Living room", .2f, 7.6f, 5.4f, 10.3f, 2.7f);
    m.sofa("along the west wall", .2f, 7.8f, 1);
    m.table("before the sofa", 2.45f, 7.8f, 1, 1.3f, .8f);
    m.chair("across from the sofa", 4.0f, 7.8f, 3);
    m.side("by the kitchen wall", 2.6f, 5.4f, 0, 1.8f, .66f);
    m.corner("in the front corner", .62f, 9.85f);
    m.corner("by the front door", 5.35f, 9.85f);
    m.rug("in the living room", 2.9f, 7.8f, 2.6f, 1.8f);
    m.wall("over the sofa", .2f, 1.35f, 7.8f, 1);
    m.top("on the shelf by the sofa", .2f, 1.2f, 6.7f, 1, true);
    m.room("Kitchen", .2f, 8.8f, .2f, 5.3f, 2.7f);
    m.table("in the kitchen", 4.7f, 2.9f, 0, 1.4f, .85f);
    m.chair("at the kitchen table", 4.7f, 1.85f, 0);
    m.chair("across the kitchen table", 4.7f, 3.95f, 2);
    m.side("by the west wall", .2f, 3.7f, 1, 1.5f, .46f);
    m.wall("on the stair wall", 7.6f, 1.2f, 5.3f, 2, 1.1f, .9f);
    m.top("on the counter", 3.3f, .92f, .2f, 0, false);
    m.room("Bedroom", .2f, 6.0f, .2f, 5.3f, 2.6f, up);
    m.bed("in the sea bedroom", .2f, 2.75f, 1, 1.75f, up);
    m.side("by the inner wall", 2.55f, 5.3f, 2, 1.5f, .5f, up);
    m.corner("beside the bed", .62f, 4.85f, up);
    m.corner("by the balcony door", 5.6f, .65f, up);
    m.rug("in the sea bedroom", 3.7f, 2.7f, 2.2f, 1.6f, up);
    m.wall("over the bed", .2f, up + 1.5f, 2.75f, 1, 1.4f, .9f);
    m.room("Front room", .2f, 7.45f, 5.4f, 10.3f, 2.6f, up);
    m.sofa("in the front room", 3.6f, 5.4f, 0, up);
    m.table("in the front room", 3.6f, 7.75f, 0, 1.4f, .85f, up);
    m.side("by the west wall upstairs", .2f, 8.3f, 1, 1.6f, .5f, up);
    m.chair("in the front room", 5.55f, 7.9f, 3, up);
    m.corner("upstairs, over the street", 7.0f, 9.85f, up);
    m.wall("over the upstairs sofa", 3.6f, up + 1.35f, 5.4f, 0);
    m.top("on the shelf upstairs", 2.4f, up + 1.2f, 5.4f, 0, true);
    m.room("Bathroom", 6.1f, 8.8f, .2f, 3.6f, 2.6f, up);
    m.room("Porch", .0f, 9.0f, 10.5f, 12.9f, 2.2f, 0, true);
    m.chair("on the porch", 2.0f, 11.5f, 0);
    m.chair("on the porch, east", 4.1f, 11.5f, 0);
    m.room("Balcony", 2.6f, 6.4f, -1.6f, 0, 2.2f, up, true);
    m.spot(P::Door, 6.75f, 9.7f, 0); m.spot(P::Kitchen, 1.6f, 1.35f, 2); m.spot(P::Wardrobe, 4.6f, 4.2f, 0, up);
    m.spot(P::Stash, 2.4f, 4.6f, 0); m.spot(P::Desk, 8.0f, 2.9f, 1); m.spot(P::Bath, 7.9f, 1.9f, 1, up);
    m.p.inside = m.p.spots[0].at;
    m.street(2701.75f, 0, -672.0f, 2);
    m.view("from the avenue", Vec3(-8, 1.2f, 26), Vec3(5, 2.6f, 8));
    m.view("the sea from the balcony", Vec3(4.2f, up + 1.65f, -1.0f), Vec3(-20, 0, -200));
    m.view("the fairground", Vec3(3.0f, up + 1.65f, -1.2f), Vec3(-300, 8, -60));
    m.view("the porch", Vec3(8.3f, 1.65f, 11.7f), Vec3(0, 1.0f, 11.9f));
    m.view("the living room", Vec3(6.6f, 1.65f, 6.3f), Vec3(1.0f, .9f, 8.6f));
    return m.p;
}

HomePlan penthouse() {
    Maker m(HomeKind::Penthouse, "Penthouse", "Green Street South", "Glass from wall to wall, a terrace, and nothing between it and the park.", Vec3(-203.9f, 24.3f, 377.6f));
    m.room("Living room", .25f, 9.2f, .25f, 9.15f, 3.1f);
    m.sofa("along the west wall", .25f, 6.5f, 1);
    m.table("before the sofa", 2.5f, 6.5f, 1);
    m.chair("facing the sofa", 4.1f, 6.5f, 3);
    m.rug("before the sofa", 2.9f, 6.5f, 2.6f, 1.8f);
    m.table("by the kitchen", 2.7f, 3.0f, 0, 1.75f, 1.0f);
    m.chair("at the west end of the table", 1.25f, 3.0f, 1); m.eye(3.6f, 1.65f, 5.2f);
    m.chair("at the east end of the table", 4.15f, 3.0f, 3); m.eye(2.0f, 1.65f, 5.4f);
    m.side("on the bedroom wall", 9.2f, 7.0f, 3, 1.8f, .66f);
    m.side("by the lift", 9.2f, 2.55f, 3, 1.6f, .5f);
    m.corner("at the west window", .7f, 8.7f);
    m.wall("over the sofa", .25f, 1.5f, 6.5f, 1, 1.8f, 1.2f);
    m.top("on the shelf by the sofa", .25f, 1.25f, 5.1f, 1, true);
    m.top("on the counter", 3.95f, .92f, .25f, 0, false);
    m.room("Bedroom", 9.3f, 14.45f, 4.0f, 9.15f, 3.1f);
    m.bed("in the bedroom", 12.2f, 4.0f, 0);
    m.side("on the east wall", 14.45f, 7.5f, 3, 1.6f, .5f);
    m.corner("beside the bed", 14.05f, 4.4f);
    m.chair("at the bedroom window", 12.4f, 8.45f, 0);
    m.rug("beside the bed", 11.8f, 7.1f, 2.4f, 1.5f);
    m.wall("over the bed", 12.2f, 1.6f, 4.0f, 0, 1.8f);
    m.top("in the bedroom", 13.40f, .7f, 4.0f, 0, true, .5f, .34f, .5f);
    m.room("Bathroom", 9.3f, 14.45f, .25f, 3.9f, 3.1f);
    m.room("Terrace", 0, 15.3f, 9.4f, 13.4f, 2.6f, 0, true);
    m.table("on the terrace", 3.0f, 11.6f, 0); m.eye(5.1f, 1.65f, 10.8f);
    m.chair("on the terrace", 1.7f, 11.6f, 1); m.eye(4.6f, 1.65f, 10.3f);
    m.chair("across the terrace table", 4.3f, 11.6f, 3);
    m.corner("at the west end of the terrace", .55f, 12.9f);
    m.corner("at the east end of the terrace", 14.6f, 12.8f);
    m.spot(P::Door, 6.95f, 1.2f, 2); m.spot(P::Kitchen, 2.3f, 1.35f, 2); m.spot(P::Wardrobe, 10.5f, 7.5f, 3);
    m.spot(P::Stash, 8.45f, 1.05f, 2); m.spot(P::Desk, 5.35f, 1.05f, 2); m.spot(P::Bath, 12.4f, 2.2f, 2);
    m.p.lift = true;
    m.p.inside = m.p.spots[0].at;
    m.street(-190.0f, 0, 393.0f, 2);
    m.view("from the park", Vec3(4, -21, 62), Vec3(7, 0, 8));
    m.view("the park from the terrace", Vec3(8.0f, 1.65f, 11.6f), Vec3(20, -16, 120));
    m.view("along the park's edge", Vec3(13.5f, 1.65f, 11.8f), Vec3(120, -4, 70));
    m.view("the living room", Vec3(8.4f, 1.65f, 4.4f), Vec3(1.4f, .8f, 6.9f));
    return m.p;
}
}

const HomePlan& homePlan(HomeKind k) {
    static const HomePlan all[kHomes] = { walkup(), railroad(), brownstone(), loft(), houseboat(), overShop(), porch(), penthouse() };
    return all[std::min(std::max((int)k, 0), kHomes - 1)];
}

} // namespace pm
