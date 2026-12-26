// =============================================================================
//  StreetScenesStage.h - what the files that direct the small scenes share.
//
//  Internal to StreetScenes*.cpp. A direction is a function called every frame: it says
//  where everybody of the scene should be and what they should do, puts the things
//  down, and keeps its story in the show's own few numbers. Getting there, going round
//  each other, stepping out of the player's way and leaving are not its business.
//
//  Places are in the axes of the site: x along the pavement, z out from the wall or the
//  kerb, y over the ground at that very place (SceneSite::p). A face of 0 looks along +z, HALF_PI along +x, PI back at the wall.
// =============================================================================
#pragma once
#include "StreetScenes.h"
#include "FolkBody.h"
#include <initializer_list>

namespace pm {

// Orders for one actor, chained: s.man(0, x, z, face).pose(ScenePose::Serve).aim(...)
struct SceneCue {
    SceneActor& a;
    explicit SceneCue(SceneActor& who) : a(who) {}
    SceneCue(const SceneCue&) = default;
    SceneCue& operator=(const SceneCue&) { return *this; }        // new orders for the same one: they are with him already
    SceneCue& act(FolkAct w) { a.pose = ScenePose::Act; a.act = w; return *this; }
    SceneCue& pose(ScenePose p, float level = 0.0f, SceneThing prop = SceneThing::Count) { a.pose = p; a.level = level; if (prop != SceneThing::Count) a.prop = prop; return *this; }
    SceneCue& with(SceneThing p) { a.prop = p; return *this; }
    SceneCue& carry(FolkCarry c) { a.carry = c; return *this; }
    SceneCue& aim(float x, float y, float z) { a.aim = Vec3(x, y, z); return *this; }
    SceneCue& hurry(float v) { a.hurry = v; return *this; }
    SceneCue& up(float y) { a.to.y = y; return *this; }
    SceneCue& strafe() { a.strafe = true; return *this; }
    SceneCue& glued(float y) { a.to.y = y; a.stuck_ = true; return *this; }
    SceneCue& pair(uint32_t p, int role) { a.pair = p; a.role = role; return *this; }
    SceneCue& seat(float high, float table = 0.0f, float tableAt = 0.40f) { a.fit.seat = high; a.fit.table = table; a.fit.tableAt = tableAt; return *this; }
    SceneCue& rest(float r) { a.fit.rest = r; return *this; }
    SceneCue& scale(float s) { if (std::fabs(a.scale - s) > 1e-4f) { a.scale = s; a.off = true; } return *this; }
    bool there() const { return a.arrived(); }
};

struct SceneStage {
    StreetScenes&    town;
    SceneShow&       w;
    const SceneSite& site;
    const SceneFeed& feed;
    float dt;
    bool  warming;                       // played ahead, before anybody sees it
    float t;                             // seconds since it began
    float half, deep, lane;              // of the site
    float tall;                          // how far up one sees from a wall that high

    SceneStage(StreetScenes& c, SceneShow& s, const SceneFeed& f, float dt_, bool warm);

    float rnd(uint32_t n) const { return folk::unit(w.seed, n); }
    int   dice(uint32_t n, int sides) const { return (int)(folk::mix(w.seed, n + 900u) % (uint32_t)sides); }
    // Where a thing done over and over is now, 0..1; `n` shifts one such thing from another.
    float cycle(float period, uint32_t n = 0) const { return wrap01(t / period + folk::unit(w.seed, n + 300u)); }
    static float face(float x, float z, float tx, float tz) { return std::atan2(tx - x, tz - z); }
    // Goes up between a and b, stays, comes down between c and d.
    static float hill(float u, float a, float b, float c, float d) { return smoothstep01((u - a) / (b - a)) * smoothstep01((d - u) / (d - c)); }

    // ---- people ----
    // Somebody at a place. Whoever has never been here stands there at once: a scene is
    // found going on. For whoever has left, the orders go nowhere.
    SceneCue man(int i, float x, float z, float face_);
    SceneActor& who(int i) { return w.cast[(size_t)i]; }
    bool in(int i) const { return i < (int)w.cast.size() && w.cast[(size_t)i].here; }
    bool there(int i) const { return in(i) && w.cast[(size_t)i].arrived(); }
    Vec3 at(int i) const { return site.local(w.cast[(size_t)i].pos); }
    // Off down the pavement, for good. What they do on the way is chained on.
    SceneCue leave(int i, int side = 0);
    // Somebody new instead of who left, from where nobody looks. False: not yet.
    bool enter(int i);
    // The people first..first+n-1 queue from (x, z), each `dx` along from the one before. Tells who has
    // been at the front for `serve` seconds; the caller moves their `step` on from 0.
    int  queue(int first, int n, float x, float z, float dx, float dz, float serve, float face_);
    // Two who talk, 0.9 m apart, about the middle of (x, z) and along `yaw`.
    void talkers(int i, int k, float x, float z, float yaw);
    // A few who have stopped to look at (tx, tz): they stand on a bow round it.
    void ring(int first, int n, float tx, float tz, float r, float from, float to, FolkAct act, float clap = 0.0f);
    // It is played out: everybody goes.
    void end() { if (w.over <= 0.0f && !warming) w.over = 1e-3f; }

    // ---- things ----
    void thing(SceneThing k, float x, float y, float z, float yaw = 0.0f, float pitch = 0.0f, float roll = 0.0f, float scale = 1.0f);
    void thingAt(SceneThing k, const Mat4& local);             // any transform in the site's axes
    void span(SceneThing k, const Vec3& a, const Vec3& b, float thick);
    void solid(float x, float z, float hx, float hz, float high) { w.boxes.push_back({ x, z, hx, hz, high }); }
    // A door standing open: `open` 0..1. Drawn only while it is not shut.
    void door(float x, float open);

    // ---- what is heard, said, given ----
    void noise(CityVoiceKind k, float x, float y, float z, float gain, int variant = 0, uint32_t n = 0);
    // One of these every so often, over the head of i.
    void say(int i, std::initializer_list<const char*> lines, float every, uint32_t n = 0);
    void offer(int n, const char* text, float x, float z, int cash, int health, const char* thanks, float radius = 1.6f);
    float took(int n) const { return w.used[n]; }              // seconds since
    void puff(float x, float y, float z, const Vec3& vel, float size, float alpha, bool wet, float rnd_);
    // A thin stream of them.
    void smoke(float x, float y, float z, float size, float alpha, int n = 3, bool wet = false);
    void light(float x, float y, float z, const Vec3& col, float power, float range);
    bool night() const { return feed.hour < 6.6f || feed.hour > 18.6f; }
};

namespace streetscene {
using folk::mix;
using folk::unit;
using folk::both;
typedef void (*Direct)(SceneStage& s);
Direct direction(SceneKind k);                                 // StreetScenesList.cpp

#define PM_SCENE(name) void direct##name(SceneStage& s);
PM_SCENE(HotDogs) PM_SCENE(Halal) PM_SCENE(Coffee) PM_SCENE(Chestnuts) PM_SCENE(Ices) PM_SCENE(Fruit) PM_SCENE(Tamales) PM_SCENE(Soup) PM_SCENE(Bakery)
PM_SCENE(Shine) PM_SCENE(News) PM_SCENE(Books) PM_SCENE(Flowers) PM_SCENE(Sunglasses) PM_SCENE(Scarves) PM_SCENE(Umbrellas) PM_SCENE(Moon) PM_SCENE(Firs) PM_SCENE(Palms)
PM_SCENE(RoadDrill) PM_SCENE(Cradle) PM_SCENE(ShopWindow) PM_SCENE(Warden) PM_SCENE(Posters) PM_SCENE(SignLadder) PM_SCENE(Sweeping) PM_SCENE(ShutterUp) PM_SCENE(ShutterDown)
PM_SCENE(Rubbish) PM_SCENE(Hosing) PM_SCENE(Painter)
PM_SCENE(Movers) PM_SCENE(Parcels) PM_SCENE(Puncture) PM_SCENE(Oranges) PM_SCENE(HatChase) PM_SCENE(Papers) PM_SCENE(School) PM_SCENE(Joggers) PM_SCENE(Skaters) PM_SCENE(FirCarriers) PM_SCENE(Doorman)
PM_SCENE(Portrait) PM_SCENE(Breakers) PM_SCENE(Statue) PM_SCENE(Magician) PM_SCENE(Bubbles) PM_SCENE(Reporter) PM_SCENE(Couple) PM_SCENE(Juggler) PM_SCENE(Carols)
PM_SCENE(Chess) PM_SCENE(CardTrick) PM_SCENE(Dominoes) PM_SCENE(DoubleDutch) PM_SCENE(Hopscotch) PM_SCENE(WallBall) PM_SCENE(Chairs)
PM_SCENE(Tourists) PM_SCENE(Preacher) PM_SCENE(Petition) PM_SCENE(Quarrel) PM_SCENE(Smokers) PM_SCENE(OldFriends) PM_SCENE(LostKeys) PM_SCENE(Proposal) PM_SCENE(BellRinger)
PM_SCENE(ClubQueue) PM_SCENE(NightSingers) PM_SCENE(AwningHuddle) PM_SCENE(BlownUmbrella) PM_SCENE(HydrantOpen) PM_SCENE(PuddleJump)
#undef PM_SCENE

// The three files of poses; each says whether it knew the pose.
struct SceneHands {
    folk::Body& b;
    std::vector<SceneHeld>& held;
    Vec3 aim;                                                  // body space, on the reference body
    float level;
    SceneThing prop;
    void put(SceneThing w, const Vec3& at, const Quat& q) const { if (w != SceneThing::Count) held.push_back({ w, matFromQuatPos(q, at * b.out.scale) }); }
    // In a fist, as FolkProp things are: y along the thumb and leant to the fingers by `along`, z out of the palm.
    void inHand(SceneThing w, int side, float along = 0.0f, const Vec3& off = Vec3()) const;
    void grip(int side, const Vec3& bar, const Vec3& axis) const { b.grip(side, bar, axis, b.easy(side)); }
};
bool poseArms(const SceneHands& h, ScenePose p);               // StreetScenesPose.cpp: over legs that are there already
bool poseSpot(const SceneHands& h, ScenePose p);               // StreetScenesPoseSpot.cpp
bool poseShow(const SceneHands& h, ScenePose p);               // StreetScenesPoseShow.cpp
}
} // namespace pm
