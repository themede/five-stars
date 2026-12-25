// =============================================================================
//  CityPoliceStage.h - what a small scene of the services is played with. Internal.
//
//  A kind of scene is a class: set() finds its place and its people, false when this is
//  no place for it; run() is asked every step. Stages follow each other with go(); first()
//  is true in the first step of one. A scene is over when done() was called and everybody
//  in it has gone where nobody looks.
//
//  An officer may be taken out of any scene when the player is hunted: taken(i) is told,
//  and the rest get on without him or go home.
// =============================================================================
#pragma once
#include "CityPoliceWorks.h"

namespace pm {

class PoliceScene {
public:
    virtual ~PoliceScene() = default;
    int  kind = -1, number = 0;
    bool finished = false;                                 // it came to its own end

    bool begin(PoliceWorks& w, int kind_, int number_, const PolicePlace& at, uint32_t seed_) { W = &w; kind = kind_; number = number_; m_at = at; seed = seed_ | 1u; return set(); }
    void step() {
        m_first = m_fresh; m_fresh = false;
        if (!m_over) run();
        m_clock += PoliceWorks::kDt; age += PoliceWorks::kDt;
        talk();
        if (m_over) clear();
    }
    bool over() const { return m_over; }
    bool gone() const { if (!m_over) return false; for (int i : cast) if (W->valid(i) && W->man(i).scene == number) return false; return true; }
    virtual void taken(int) {}                             // one of the cast was called away
    virtual void dress(EventScene&, float) const {}        // things, water, lamps
    const PolicePlace& at() const { return m_at; }
    void quit() { m_over = true; }
    std::vector<int> cast;
    float age = 0.0f;

protected:
    virtual bool set() = 0;
    virtual void run() = 0;

    PoliceWorks* W = nullptr;
    PolicePlace m_at;
    uint32_t seed = 1;

    // ---- people ----
    int  add(PoliceRole r, const Vec3& p, float yaw, const char* name = nullptr) {
        const int i = W->enlist(r, p, yaw, folk::mix(seed, (uint32_t)cast.size() + 11));
        W->man(i).scene = number;
        if (name) W->man(i).name = name;
        cast.push_back(i);
        return i;
    }
    PoliceMan& m(int i) { return W->man(i); }
    bool mine(int i) const { return W->valid(i) && W->man(i).scene == number; }
    bool there(int i) const { return !mine(i) || W->arrived(i); }
    void walk(int i, const Vec3& to, float pace = 1.3f, float near_ = 0.45f) { if (mine(i)) W->go(i, to, pace, near_); }
    void stand(int i, FolkAct a = FolkAct::Stand) { if (mine(i)) { W->halt(i); m(i).act = a; m(i).pose = EventPose::Folk; } }
    void pose(int i, EventPose p, float level = 0.0f) { if (mine(i)) { m(i).pose = p; m(i).level = level; } }
    void look(int i, int at_) { if (mine(i)) m(i).face = at_; }
    void look(int i, const Vec3& p) { if (mine(i)) W->faceTo(i, p); }
    void does(int i, PoliceDo d, float s = -1.0f) { if (mine(i)) W->gesture(i, d, s); }
    void say(int i, PoliceSay on, float chance = 1.0f) { if (mine(i)) W->say(i, on, chance); }
    bool quiet() const { for (int i : cast) if (W->valid(i) && W->talks(i)) return false; return m_chat == nullptr; }
    float to(int i, int k) const { return lengthXZ(W->man(i).pos - W->man(k).pos); }
    // A place where a body fits, near this one along the street and towards the houses.
    bool spot(float along, float in, Vec3& out, float within = 1.6f) const { out = m_at.p(along, in); out.y = m_at.at.y; return W->ground.settle(out, .32f, within); }
    // Two who talk, a line each in turn. False: they have nothing to say.
    bool chat(int a, int b, uint8_t trade = 0) {
        if (m_chat || !mine(a) || !mine(b)) return false;
        uint8_t now = trade | (W->night() ? policewhen::night : policewhen::day);
        if (W->feed.rain > .2f) now |= policewhen::wet;
        if (W->feed.snow > .2f) now |= policewhen::cold;
        m_chat = W->words.chat(m(a).temper, m(b).temper, now, W->rng);
        m_pair[0] = a; m_pair[1] = b; m_line = 0;
        return m_chat != nullptr;
    }
    void hush() { m_chat = nullptr; }
    // Off, wherever nobody looks: they walk away, and are gone.
    void leave(int i, float pace = 1.35f) {
        if (!mine(i)) return;
        PoliceMan& p = m(i);
        p.does = PoliceDo::Nothing; p.pose = EventPose::Folk; p.act = FolkAct::Stand; p.held = PoliceThing::Count; p.face = -9; p.leaving = true; p.want = pace;
    }

    // ---- stages ----
    void go(int stage_) { m_stage = stage_; m_clock = 0.0f; m_fresh = true; }
    int  stage() const { return m_stage; }
    bool first() const { return m_first; }
    float clock() const { return m_clock; }
    bool after(float s) const { return m_clock >= s; }
    bool every(float s) const { return m_first || std::floor(m_clock / s) != std::floor((m_clock - PoliceWorks::kDt) / s); }
    void done() { m_over = finished = true; }
    float rnd() { return W->rnd(); }
    float rnd(float a, float b) { return W->rnd(a, b); }
    float youAway() const { return lengthXZ(W->you - m_at.at); }

    void lay(PoliceThing t, const Vec3& p, float yaw) const { W->loose.push_back({ t, matFromQuatPos(Quat::rotY(yaw), p) }); }
    static void thing(EventScene& s, EventThing t, const Vec3& p, float yaw, float scale = 1.0f) { s.things.push_back({ t, matScale(Vec3(scale, scale, scale)) * matFromQuatPos(Quat::rotY(yaw), p) }); }

private:
    void talk() {
        if (!m_chat) return;
        if (!mine(m_pair[0]) || !mine(m_pair[1]) || m_line >= (int)m_chat->says.size()) { if (!mine(m_pair[0]) || !mine(m_pair[1]) || (!W->talks(m_pair[0]) && !W->talks(m_pair[1]))) m_chat = nullptr; return; }
        if (W->talks(m_pair[0]) || W->talks(m_pair[1])) return;
        W->say(m_pair[m_line & 1], std::string(m_chat->says[(size_t)m_line]));
        ++m_line;
    }
    void clear();                                          // CityPoliceTown.cpp
    const PoliceChat* m_chat = nullptr;
    int   m_pair[2] = { -1, -1 }, m_line = 0;
    int   m_stage = 0;
    float m_clock = 0.0f;
    bool  m_first = false, m_fresh = true, m_over = false;
};

template <class T> std::unique_ptr<PoliceScene> policeMake() { return std::make_unique<T>(); }
typedef std::vector<PoliceSceneInfo> PoliceSceneList;
void policeScenesBeat(PoliceSceneList& all);               // pairs, posts, riders
void policeScenesKerb(PoliceSceneList& all);               // wardens, tow crews, lorries waved in
void policeScenesCrime(PoliceSceneList& all);              // thieves, fights, paint
void policeScenesPeace(PoliceSceneList& all);              // drunks, children, tourists, buskers
void policeScenesCare(PoliceSceneList& all);               // medics
void policeScenesFire(PoliceSceneList& all);               // firemen

} // namespace pm
