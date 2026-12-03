// =============================================================================
//  Debris.h - everything that has come off something and is now on its own.
//
//  A door that has been torn off, a windscreen's worth of glass and the chunks
//  of a smashed fence are the same problem: a small rigid box tumbling to the
//  ground and settling there. So they are all one system, and the only thing
//  that differs is the mesh the game draws for each piece.
//
//  The solver is deliberately a per-CORNER impulse solver rather than a sphere
//  bouncing at its centre. That single decision is what makes a door land flat,
//  rock once and stop, instead of rolling away like a ball: with eight contact
//  points, resting on a face is a stable state that falls out of the maths, and
//  toppling over an edge does too.
//
//  Pieces also hit EACH OTHER, and they hit the world boxes by their corners
//  the same way they hit the ground. The pair solve is SAT between the two
//  oriented boxes: a door lands on a pile of timber instead of hovering on a
//  bounding sphere, and two crates can stack. Breaking other barriers is
//  BreakableWorld's job.
//
//  Nothing in here knows what a car is. It takes boxes, gravity and a ground
//  height, and hands back transforms.
// =============================================================================
#pragma once
#include <vector>
#include <cstdint>
#include "../core/Math.h"
#include "../vehicle/Chassis.h"    // SolidBox - the same solids everything else uses

namespace pm {

enum class DebrisKind : uint8_t {
    Panel,   // bodywork: heavy, dull, does not bounce
    Shard,   // glass: light, skitters, fades out fast
    Chunk,   // masonry, timber, whatever a barrier was made of
    Trim     // mirrors, lamps, plastic
};

// Ground under a piece, so debris settles on the terrain and not on a plane at
// zero. The same signature the mesh builder and the weather module use.
using DebrisGroundFn = float (*)(void* user, float x, float z);
// Extra acceleration besides gravity. Dry land returns zero; water returns
// Archimedes minus the gravity Debris already applies, plus drag in the
// current. Same idea Water::buoyancyAccel already publishes for a crate.
using DebrisBuoyancyFn = Vec3 (*)(void* user, const Vec3& pos, const Vec3& vel,
                                  float mass, const Vec3& half);
// A piece that has just gone under. Energy is the same 0..3 Water::splash
// already takes for a body or a hull.
using DebrisSplashFn = void (*)(void* user, const Vec3& pos, float energy);

// A solid that is moving this frame: the player's car, a taxi. Oriented
// in the body's own frame, not the fat AABB the trace world uses, and
// the surface velocity includes spin so a crate on the bonnet is carried
// instead of hanging in the air when the car drives off.
struct MovingHull {
    Vec3  center;
    Vec3  half;
    Quat  rot = Quat::identity();
    Vec3  vel;
    Vec3  angVel;
    float mass = 1350.0f;
};

struct DebrisPiece {
    Vec3  pos;
    Quat  rot = Quat::identity();
    Vec3  vel, angVel;
    Vec3  half = Vec3(0.2f, 0.05f, 0.2f);   // collision box AND what is drawn
    float mass = 8.0f;
    float restitution = 0.16f;
    float friction    = 0.62f;
    float age = 0.0f, life = 0.0f;          // life <= 0: it stays for ever
    DebrisKind kind = DebrisKind::Chunk;
    int   meshId  = -1;     // which mesh the game should draw (-1 = a plain box)
    int   source  = -1;     // panel index / prop index it came off
    Vec3  tint = Vec3(1, 1, 1);
    float still = 0.0f;                     // seconds spent barely moving: when to sleep
    bool  resting = false;
    bool  active  = false;
    // A crate that lives in this pool for the whole session. Recycle never
    // takes a pinned piece: a long demolition must not eat the bin you just
    // shoved to make room for another shard of fence.
    bool  pinned  = false;
    bool  wet     = false;      // last frame was under: splash fires on the edge
    bool  onHull  = false;      // sat on a moving solid this step: do not sleep
    // The bumper already threw this piece this frame. The hull is the
    // same car: one more contact would be the same hit twice.
    bool  skipHull = false;

    Mat4 matrix() const { return matFromQuatPos(rot, pos); }
    float fade() const {                    // 1 while it lives, 0 as it goes
        if (life <= 0.0f) return 1.0f;
        const float left = life - age;
        return left > 1.2f ? 1.0f : saturate(left / 1.2f);
    }
};

class DebrisSystem {
public:
    void init(uint32_t seed = 0x0DEBB15u, int capacity = 256);
    void clear();

    void setGround(float y) { m_groundY = y; m_groundFn = nullptr; }
    void setGroundFn(DebrisGroundFn fn, void* user) { m_groundFn = fn; m_groundUser = user; }
    void setBuoyancyFn(DebrisBuoyancyFn fn, void* user) {
        m_buoyFn = fn;
        m_buoyUser = user;
    }
    void setSplashFn(DebrisSplashFn fn, void* user) {
        m_splashFn = fn;
        m_splashUser = user;
    }
    void setBlocks(const std::vector<SolidBox>* b) { m_blocks = b; }
    // Things that move and are not in `blocks`: the player's car, a taxi.
    // Same SolidBox the chassis already uses. Re-pointed every frame.
    void setHulls(const MovingHull* h, int n) { m_hulls = h; m_hullN = n; }
    void setGravity(float g) { m_gravity = g; }
    void setWind(const Vec3& w) { m_wind = w; }

    // Returns the index of the piece, or -1 if it was dropped. The oldest
    // sleeping piece is recycled before anything live is thrown away, so a long
    // demolition derby loses the first fence it flattened, never the door that
    // just came off.
    int spawn(const DebrisPiece& p);

    // A pane's worth of glass: `count` shards thrown out of a rectangle lying
    // in the plane of (u, v) at `center`, with `burst` m/s of outward speed.
    void spawnShards(const Vec3& center, const Vec3& u, const Vec3& v,
                     const Vec3& normal, float burst, int count, const Vec3& tint);

    void update(float dt);

    // Wake a piece and put an impulse through a world point. The same entry
    // a body, a bumper and a round all use: kilograms metres per second, at
    // the place they actually touched, so an off-centre hit spins it.
    void impulse(int i, const Vec3& j, const Vec3& at);
    void wake(int i);

    int count() const { return (int)m_pieces.size(); }
    int live() const;
    // Active and not asleep - the number a HUD wants. live() also counts a
    // crate sitting on its mark, which is honest and not interesting.
    int moving() const;
    // Pair contacts resolved on the last update(). Tests read this; the game
    // does not have to.
    int lastPairHits() const { return m_lastPairHits; }
    // Impulse the hulls took from debris this update(), so a dumpster
    // hitting the wing is Newton's third law, not a ghost.
    Vec3  hullImpulse(int i) const;
    Vec3  hullPoint(int i) const;
    float hullEnergy(int i) const;
    const DebrisPiece& piece(int i) const { return m_pieces[i]; }
    DebrisPiece&       piece(int i)       { return m_pieces[i]; }

    float rnd01();
    float rndSigned() { return rnd01() * 2.0f - 1.0f; }

private:
    float groundAt(float x, float z) const;
    void  stepPiece(DebrisPiece& p, float dt);
    void  contact(DebrisPiece& p, const Vec3& worldPoint, const Vec3& normal,
                  float penetration, float dt, const Vec3& surf = Vec3(),
                  int hull = -1);
    void  collidePieces();
    void  hitSolid(DebrisPiece& p, const SolidBox& b, float dt,
                   const Vec3& surf = Vec3(), int hull = -1);
    void  hitHull(DebrisPiece& p, const MovingHull& h, float dt, int hull);
    void  wakeOnHulls();
    void  wake(DebrisPiece& p);

    std::vector<DebrisPiece> m_pieces;
    const std::vector<SolidBox>* m_blocks = nullptr;
    const MovingHull* m_hulls = nullptr;
    int               m_hullN = 0;
    std::vector<Vec3>  m_hullJ;
    std::vector<Vec3>  m_hullAt;
    std::vector<float> m_hullE;
    DebrisGroundFn m_groundFn = nullptr;
    void*    m_groundUser = nullptr;
    DebrisBuoyancyFn m_buoyFn = nullptr;
    void*    m_buoyUser = nullptr;
    DebrisSplashFn m_splashFn = nullptr;
    void*    m_splashUser = nullptr;
    float    m_groundY = 0.0f;
    float    m_gravity = -9.81f;
    Vec3     m_wind;
    int      m_capacity = 256;
    int      m_lastPairHits = 0;
    uint32_t m_rng = 0x0DEBB15u;
};

} // namespace pm
