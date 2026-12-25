// =============================================================================
//  Interior.h - rooms, and the doors that join them.
//
//  The yard is one volume. A GTA town is not: a shop, a garage, a hideout
//  each has a door, and you are either in one of them or you are outside.
//  Standing in a locked shop's doorway is still the street. Walking through
//  an open one is not. A closed door is a wall for occupancy and for who
//  can see whom - the renderer does not have to grow real walls for that
//  to be true.
//
//  Room 0 is always the street, unbounded. Every other room is an AABB.
//  A portal is a thin box on the shared face. Occupancy only changes when
//  the actor is in an open portal that links the room they are in to the
//  one the AABB would put them in. Teleports (a reset, a load) snap.
//
//  Visibility is a walk of the open-portal graph, not a ray. That is the
//  GTA trick: the back room of a shop is gone from the street until both
//  doors are open, even if the numbers sit in line.
//
//  Units: metres, seconds. Same LH coords as the rest of the engine.
// =============================================================================
#pragma once
#include "../core/Math.h"
#ifdef near
#undef near
#endif
#ifdef far
#undef far
#endif

namespace pm {

enum class RoomKind : int {
    Street = 0,
    Hideout,
    Shop,
    Garage,
    Club,
    Count
};

const char* roomKindName(RoomKind k);

struct Room {
    RoomKind kind = RoomKind::Street;
    Vec3  minp, maxp;
    float ambient = 1.0f;       // fill scale vs the street
    float muffle  = 0.0f;       // 0 = the street, 1 = a sealed cellar
    bool  weatherSeal = false;  // rain and wetness stop at the door
    Vec3  spawn;
    const char* name = "street";

    bool  contains(const Vec3& p, float pad = 0.0f) const;
    float volume() const;
    Vec3  center() const;
};

struct Portal {
    int   a = 0, b = 0;         // room ids, a is usually the street
    Vec3  center;
    Vec3  half;                 // doorway box
    Vec3  normal;               // XZ, from a toward b
    bool  autoDoor = true;      // opens when somebody stands near it
    bool  locked = false;
    float openSpeed = 2.4f;     // openness / s
    float openness = 0.0f;      // 0 closed, 1 open
    bool  wantOpen = false;

    bool clear() const { return !locked && openness >= 0.55f; }
    bool contains(const Vec3& p, float pad = 0.0f) const;
    bool near(const Vec3& p, float extra = 1.6f) const;
    int  other(int room) const;
    bool links(int ra, int rb) const;
};

class InteriorWorld {
public:
    static constexpr int kStreet    = 0;
    static constexpr int kMaxRooms  = 24;
    static constexpr int kMaxPortals = 32;

    InteriorWorld() { reset(); }

    void reset();
    // Occupancy only. Rooms and doors stay. A teleport needs this.
    void snap(const Vec3& p);

    int addRoom(const Room& r);
    int addPortal(const Portal& p);

    int roomCount() const { return m_nRoom; }
    int portalCount() const { return m_nPortal; }
    const Room&   room(int i) const;
    const Portal& portal(int i) const;
    Portal&       portal(int i);

    void setLocked(int portal, bool locked);
    void setWantOpen(int portal, bool open);

    // Smallest interior AABB that contains `p`, or the street.
    int  contain(const Vec3& p) const;

    // One frame. Auto doors move. Occupancy changes only through a
    // clear portal that the actor is standing in.
    void update(float dt, const Vec3& actor);

    int   current() const { return m_room; }
    bool  indoors() const { return m_open || m_room != kStreet; }
    // A room that has real walls and an open way in needs no portal: whoever knows
    // the player is inside its box says so each frame. Null: the rooms above.
    void  setOpenRoom(const Room* r) { m_open = r; }
    const Room& here() const { return m_open ? *m_open : room(m_room); }
    const char* name() const { return here().name; }
    float ambient() const { return here().ambient; }
    float muffle() const { return here().muffle; }
    bool  sealed() const { return here().weatherSeal; }
    Vec3  spawn() const { return here().spawn; }

    bool changed() const { return m_changed; }
    bool entered() const { return m_changed && m_room != kStreet; }
    bool exited()  const { return m_changed && m_from != kStreet && m_room == kStreet; }
    int  fromRoom() const { return m_from; }

    // Open-portal BFS. Same room is always linked. `maxHops` is how many
    // doors a line of sight is allowed to cross.
    bool linked(int from, int to, int maxHops = 3) const;
    bool visible(const Vec3& eye, const Vec3& target, int maxHops = 3) const;

    int  nearPortal(const Vec3& p, float extra = 1.6f) const;

private:
    bool canCross(int from, int to, const Vec3& p) const;
    void go(int next);

    Room   m_rooms[kMaxRooms];
    Portal m_portals[kMaxPortals];
    int    m_nRoom = 0;
    int    m_nPortal = 0;
    int    m_room = 0;
    int    m_from = 0;
    bool   m_changed = false;
    const Room* m_open = nullptr;
    Vec3   m_lastActor;
    bool   m_haveLast = false;
};

// The existing low roof at (-5, -9): a hideout under it, door toward the yard.
void installYardHideout(InteriorWorld& w);

} // namespace pm
