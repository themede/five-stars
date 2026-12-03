// =============================================================================
//  Spawner.h - keeping a place populated after the first day.
//
//  Wildlife::populate paints a town once. Talk fires when you walk in. A car
//  can wipe the pigeons off a square and nothing puts them back. A nest that
//  stays empty is scenery; a nest that restocks is a place.
//
//  This module does not know what a pigeon is. It owns a budget: how many
//  may be live, how fast they come back, how close to the viewer they may
//  appear, and when a wave is done. The caller reads SpawnEvent and creates
//  the body. `setLive` is the census - count what is actually there each
//  frame - so a streamed-away animal opens a slot without this file having
//  to hear about death.
//
//  Units: metres, seconds. Same LH coords as the rest. Height is ignored
//  for the viewer test; a slope is still a nest.
// =============================================================================
#pragma once
#include <cstdint>
#include "../core/Math.h"

namespace pm {

struct SpawnSpec {
    Vec3  pos;
    float radius   = 4.0f;     // scatter disk, metres
    int   kind     = 0;        // caller's enum (Species, item id, ...)
    int   maxLive  = 3;
    int   burst    = 1;        // how many one pulse may emit
    float cooldown = 6.0f;     // seconds between pulses
    float delay    = 0.0f;     // wait before the first pulse
    float minView  = 9.0f;     // do not pop in under the camera
    float maxView  = 70.0f;    // do not restock an empty horizon
    float behind   = 0.20f;    // skip a pulse if the viewer is closer than
                               // this * maxView AND looking at the nest
    int   quota    = 0;        // 0 = refill forever; else total emits
    float yaw      = 0.0f;     // facing hint for whatever is born
    bool  enabled  = true;
};

struct SpawnEvent {
    int   point = -1;
    int   kind  = 0;
    Vec3  pos;
    float yaw = 0.0f;
};

class SpawnWorld {
public:
    void init(uint32_t seed = 1u);
    void clear();

    int  add(const SpawnSpec& s);
    int  count() const { return m_n; }
    const SpawnSpec& spec(int i) const { return m_pt[i].spec; }

    void setEnabled(int i, bool on);
    void setLive(int i, int n);        // census: what is actually there
    int  live(int i) const;
    int  emitted(int i) const;
    bool exhausted(int i) const;       // quota reached
    float coolLeft(int i) const;

    // A body the caller created from a token, then lost. Only needed when
    // nobody is calling setLive - tests, or a one-shot wave.
    void release(int i, int n = 1);

    void update(float dt, const Vec3& viewPos, const Vec3& viewFwd);

    bool consume(SpawnEvent& out);
    int  pending() const { return m_qn; }

    static constexpr int kMaxPoints = 32;
    static constexpr int kMaxQueue  = 24;

private:
    struct Point {
        SpawnSpec spec;
        int   live = 0;
        int   emitted = 0;
        float cool = 0.0f;
        bool  started = false;
    };

    float rnd01();
    Vec3  scatter(const SpawnSpec& s);
    bool  viewerBlocks(const Point& p, const Vec3& viewPos, const Vec3& viewFwd) const;
    void  push(const SpawnEvent& e);

    Point m_pt[kMaxPoints];
    int   m_n = 0;
    SpawnEvent m_q[kMaxQueue];
    int   m_qn = 0;
    uint32_t m_rng = 1u;
};

} // namespace pm
