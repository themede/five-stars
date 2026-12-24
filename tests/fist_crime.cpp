// =============================================================================
//  fist_crime.cpp - who answers for a fist?
//
//  Two strangers fighting next to an unarmed player used to be the player's
//  crime: every point of health lost in the crowd was reported as his, and he
//  was BUSTED within seconds for standing there. The brawl here is a real one,
//  thrown and landed by the crowd, and it must report nothing. The player's own
//  fists, with the same people around, must still report what they did.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\fist_crime.cpp
//        src\anim\Melee.cpp src\anim\Knockdown.cpp src\anim\Locomotion.cpp
//        src\anim\Skeleton.cpp src\game\Crowd.cpp src\touch\Brush.cpp src\touch\Underfoot.cpp src\touch\BodyShape.cpp src\game\CarContact.cpp
//        src\game\Character.cpp src\game\Physique.cpp src\game\Pedestrian.cpp
//        src\world\Sidewalks.cpp src\world\Roads.cpp src\damage\Wound.cpp
//        src\world\Ground.cpp src\world\Water.cpp
//        src\touch\Fist.cpp src\touch\BodyContact.cpp
//        src\body\BodyTypes.cpp src\body\HitReact.cpp src\anim\BodyPlan.cpp
//        src\game\Wanted.cpp src\audio\Hearing.cpp
//        /Fobuild\tobj\ /Fe:build\fist_crime.exe
// =============================================================================
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "../src/game/FistCrime.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-58s got %.3f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-58s %.3f\n", what, got);
}

static const float kDt = 1.0f / 60.0f;

// The player and a few people, one frame at a time in the order main has it.
struct Street {
    Crowd crowd;
    Wanted wanted;
    HumanRig mesh, rig;
    Physique body = makePhysique(1.79f, 0.0f);
    Character me;
    Knockdown fall;
    Locomotion loco;
    Melee fists;
    FistState aim;
    Pose pose;
    float health = 100.0f;
    int reports = 0;        // crimes the police were told of
    int others = 0;         // blows between other people that took health
    int mine = 0;           // ... and the player's own

    Street(int n, uint32_t seed) {
        mesh.build(); rig.build();
        crowd.init(&mesh, n, seed, 20.0f);
        me.init(Vec3(), 0.0f); me.applyPhysique(body);
        fall.init(&rig, 1u); fall.setBody(body);
        pose.init(rig.skel);
        loco.init(&rig); loco.reset(me.state());
        fists.init(&rig, 2u); fists.setBody(body); fists.cfg.clench = true;
        wanted.reset();
        for (int i = 0; i < n; ++i) put(i, Vec3(6.0f + (float)i, 0.0f, -6.0f));
    }
    void put(int i, const Vec3& at) {
        Actor& a = crowd.actor(i);
        a.ctrl.teleport(at);
        a.loco.reset(a.ctrl.state());
        a.held = true;
    }
    void quarrel(int i, int j) {
        Actor& a = crowd.actor(i); Actor& b = crowd.actor(j);
        a.nerve = b.nerve = 1.0f;
        a.foe = b.entity; b.foe = a.entity;
        a.foeTimer = b.foeTimer = 60.0f;
        a.fleeTimer = b.fleeTimer = 0.0f;
    }
    void step(bool punch, const Vec3& look) {
        CrowdPlayer p;
        p.rig = &rig; p.phys = &body; p.pose = &pose; p.fists = &fists; p.aim = &aim;
        p.yaw = me.state().yaw; p.hands = !fall.active();
        crowd.setPlayerBody(p);
        fists.setTarget(true, look);
        if (punch && p.hands) crowd.playerPunch(true, look);
        me.setAimLock(true, std::atan2(look.x, look.z));
        me.update(Vec3(), 0, kDt);
        crowd.think(kDt, me.state().pos, body.radius());
        crowd.resolve(me, body.radius(), kDt);
        if (fall.active()) {
            fists.reset(); fall.update(kDt, me, pose);
            if (!fall.active()) loco.reset(me.state());
        } else {
            loco.update(me.state(), kDt, pose);
            crowd.playerAim(kDt);
            fists.update(kDt, me.state(), pose);
            crowd.playerReact(kDt);
        }
        crowd.animate(kDt); crowd.touch(kDt);
        crowd.resolveFight(me, fall, fists, body, health);
        for (const PunchHit& h : crowd.punches()) {
            if (h.took <= 0.5f || h.entity == 0) continue;
            if (h.by == 0) ++mine; else ++others;
        }
        reports += reportFists(wanted, crowd);
        wanted.update(kDt, false);
    }
    Vec3 towards(int i) const {
        const Vec3 d = crowd.actor(i).pos() - me.state().pos;
        return normalizeSafe(Vec3(d.x, 0.0f, d.z), Vec3(0, 0, 1));
    }
};

static void testSomebodyElsesBrawl() {
    std::printf("[two strangers fight next to the player, 30 s, eight times over]\n");
    int others = 0, mine = 0, reports = 0, stars = 0;
    float heat = 0.0f;
    for (uint32_t seed = 1; seed <= 8; ++seed) {
        Street s(6, seed * 7919u);
        s.put(0, Vec3(-0.4f, 0.0f, 1.3f));
        s.put(1, Vec3(0.4f, 0.0f, 1.3f));
        for (int f = 0; f < 60 * 30; ++f) {
            for (int i = 0; i < 2; ++i)
                if (s.crowd.actor(i).health < 20.0f) s.crowd.actor(i).health = 100.0f;
            s.quarrel(0, 1);
            s.step(false, Vec3(0, 0, 1));
            stars = std::max(stars, s.wanted.stars());
            heat = std::max(heat, s.wanted.heat());
        }
        others += s.others; mine += s.mine; reports += s.reports;
    }
    check(others > 40, "they did hit each other", others);
    check(mine == 0, "the player hit nobody", mine);
    check(reports == 0, "and nothing was reported", reports);
    check(heat <= 0.0f, "no heat at any moment", heat);
    check(stars == 0, "no stars at any moment", stars);
}

static void testSomebodyElsesKill() {
    std::printf("[one stranger finishes another next to the player and a policeman]\n");
    Street s(6, 0x51u);
    s.put(0, Vec3(-0.4f, 0.0f, 1.3f));
    s.put(1, Vec3(0.4f, 0.0f, 1.3f));
    s.wanted.placeCop(Vec3(0.0f, 0.0f, 1.9f), PI);
    int kills = 0;
    for (int f = 0; f < 60 * 20 && kills == 0; ++f) {
        // Somebody with nothing left runs, so it goes once the fist is on its way.
        const Melee& m = s.crowd.actor(0).fists;
        s.crowd.actor(0).health = 100.0f;
        s.crowd.actor(1).health = m.swinging(0) || m.swinging(1) ? 2.0f : 100.0f;
        s.quarrel(0, 1);
        s.step(false, Vec3(0, 0, 1));
        for (const PunchHit& h : s.crowd.punches()) kills += h.fatal ? 1 : 0;
        if (s.wanted.copCount() == 0) s.wanted.placeCop(Vec3(0.0f, 0.0f, 1.9f), PI);
    }
    check(kills > 0, "somebody was killed", kills);
    check(s.reports == 0, "and it is not the player's murder", s.reports);
}

static void testThePlayersOwnFists() {
    std::printf("[the player's own fists]\n");
    struct Case { const char* what; bool cop; float health; Crime crime; };
    const Case cases[] = {
        { "a punch is an assault",          false, 100.0f, Crime::Assault },
        { "a punch that kills is a murder", false, 2.0f,   Crime::Murder },
        { "a policeman hit",                true,  100.0f, Crime::CopHit },
        { "a policeman killed",             true,  2.0f,   Crime::CopKill },
    };
    for (const Case& c : cases) {
        Street s(6, 0x77u);
        for (int i = 0; i < 40; ++i) s.step(false, Vec3(0, 0, 1));
        // A unit leaves when there are no stars, so it is put there every frame.
        const int before = s.mine;
        s.put(0, Vec3(0.1f, 0.0f, 0.72f));
        for (int k = 0; k < 60 * 6 && s.mine == before; ++k) {
            s.wanted.clearCops();
            if (c.cop) s.wanted.placeCop(s.crowd.actor(0).pos() + Vec3(0.3f, 0.0f, 0.3f), PI);
            s.crowd.actor(0).health = c.health;
            s.step(k % 60 == 30, s.towards(0));
        }
        check(s.mine == before + 1 && s.reports == 1, "one punch landed, one crime", s.reports);
        check(s.wanted.lastCrime() == c.crime, c.what, (double)(int)s.wanted.lastCrime());
        check(s.wanted.heat() > crimeHeat(c.crime) * 0.5f, "... and it was heard", s.wanted.heat());
    }
}

// The two of them drift about and fall over, so how often the player gets one of
// them in a single brawl is luck. Of the blows thrown at somebody on his feet and
// within the arm's length most land, over many brawls.
static void testThePlayerJoinsIn() {
    std::printf("[the player hits one of two who are fighting, 24 brawls]\n");
    int others = 0, mine = 0, reports = 0, near = 0, landed = 0;
    for (uint32_t seed = 1; seed <= 24; ++seed) {
        Street s(6, seed * 7919u);
        s.put(0, Vec3(-0.35f, 0.0f, 0.75f));
        s.put(1, Vec3(0.45f, 0.0f, 0.95f));
        bool within = false;
        int before = 0;
        for (int f = 0; f < 60 * 30; ++f) {
            for (int i = 0; i < 2; ++i) s.crowd.actor(i).health = 100.0f;
            s.health = 100.0f;
            s.quarrel(0, 1);
            const bool press = f % 90 == 45;
            if (press) {
                const Actor& a = s.crowd.actor(0);
                within = !s.fall.active() && !a.fall.active() && lengthXZ(a.pos() - s.me.state().pos) < 0.90f;
                before = s.mine;
            }
            s.step(press, s.towards(0));
            if (f % 90 == 44 && within) { ++near; landed += s.mine > before ? 1 : 0; within = false; }
        }
        others += s.others; mine += s.mine; reports += s.reports;
    }
    check(others > 24 * 3, "they went on hitting each other", others);
    check(near > 40, "the player had somebody within reach", near);
    check(landed > near * 7 / 10, "... and hit most of them", landed);
    check(reports == mine, "and only the player's blows were reported", reports);
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    testSomebodyElsesBrawl();
    testSomebodyElsesKill();
    testThePlayersOwnFists();
    testThePlayerJoinsIn();
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
