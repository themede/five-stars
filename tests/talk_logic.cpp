// =============================================================================
//  talk_logic.cpp - do volumes notice a body, and does speech wait for one?
//
//  A trigger that fires twice on the face of a box, a line you can skip the
//  frame it appears, a reply that never writes its flag: those are invisible
//  in a screenshot and they are the whole of this module. They are numbers,
//  so they are tested as numbers.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\talk_logic.cpp
//        src\game\Talk.cpp /I src /Fobuild\tobj\ /Fe:build\talk_logic.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <cstring>
#include "../src/game/Talk.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.4f\n", what, got);
}

static int countKind(const TalkWorld& w, TalkEventKind k) {
    int n = 0;
    for (int i = 0; i < w.eventCount(); ++i)
        if (w.event(i).kind == k) ++n;
    return n;
}

static TalkScript oneLiner(const char* id, const char* text, float hold = 0.20f) {
    TalkScript s;
    TalkWorld::setId(s.id, 32, id);
    s.lineCount = 1;
    TalkWorld::setId(s.lines[0].speaker, 32, "A");
    TalkWorld::setId(s.lines[0].text, 256, text);
    s.lines[0].minHold = hold;
    s.lines[0].cps = 80.0f;
    return s;
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    // -------------------------------------------------------------- flags ---
    {
        std::printf("[flags]\n");
        Flags f;
        check(!f.truth("car"), "a missing flag is false", 0);
        f.set("car", 1);
        check(f.truth("car"), "set makes it true", (double)f.get("car"));
        check(f.add("ammo", 3) == 3, "add on a missing flag starts at 0", 3);
        check(f.add("ammo", 2) == 5, "and then stacks", (double)f.get("ammo"));
        f.set("ammo", 0);
        check(!f.truth("ammo"), "zero is false", (double)f.get("ammo"));
        check(f.count() == 2, "two named slots were used", (double)f.count());
    }

    // -------------------------------------------------------- box enter -----
    {
        std::printf("[box enter / exit]\n");
        TalkWorld w;
        w.clear();
        TriggerDef t = TalkWorld::makeBox("pad", Vec3(0, 0, 4), Vec3(2, 1, 2));
        t.act = TriggerAct::SetFlag;
        TalkWorld::setId(t.actArg, 32, "in_pad");
        w.addTrigger(t);
        w.update(Vec3(0, 0, 0), 0.0f, 0.05f);
        check(!w.flags().truth("in_pad"), "outside does not fire", 0);
        check(countKind(w, TalkEventKind::Enter) == 0, "no enter yet", 0);
        w.clearEvents();
        w.update(Vec3(0, 0, 4), 0.0f, 0.05f);
        check(w.flags().truth("in_pad"), "standing in the box sets the flag",
              (double)w.flags().get("in_pad"));
        check(countKind(w, TalkEventKind::Enter) == 1, "one enter",
              (double)countKind(w, TalkEventKind::Enter));
        w.clearEvents();
        w.update(Vec3(0, 0, 4.05f), 0.0f, 0.05f);
        check(countKind(w, TalkEventKind::Enter) == 0, "staying is not a second enter", 0);
        w.clearEvents();
        w.update(Vec3(0, 0, 20), 0.0f, 0.05f);
        check(countKind(w, TalkEventKind::Exit) == 1, "leaving emits exit", 1);
    }

    // ------------------------------------------------------ hysteresis ------
    {
        std::printf("[hysteresis on the face]\n");
        TalkWorld w;
        w.clear();
        TriggerDef t = TalkWorld::makeBox("edge", Vec3(0, 0, 0), Vec3(1, 1, 1));
        t.hysteresis = 0.25f;
        w.addTrigger(t);
        w.update(Vec3(0.99f, 0, 0), 0.0f, 0.016f);
        check(countKind(w, TalkEventKind::Enter) == 1, "just inside is an enter",
              (double)countKind(w, TalkEventKind::Enter));
        w.clearEvents();
        // Oscillate across the geometric face but stay inside the hysteresis.
        w.update(Vec3(1.10f, 0, 0), 0.0f, 0.016f);
        w.update(Vec3(0.95f, 0, 0), 0.0f, 0.016f);
        w.update(Vec3(1.12f, 0, 0), 0.0f, 0.016f);
        check(countKind(w, TalkEventKind::Exit) == 0, "the face does not chatter",
              (double)countKind(w, TalkEventKind::Exit));
        w.update(Vec3(2.0f, 0, 0), 0.0f, 0.016f);
        check(countKind(w, TalkEventKind::Exit) == 1, "past the margin is a real leave",
              (double)countKind(w, TalkEventKind::Exit));
    }

    // ---------------------------------------------------------- sphere ------
    {
        std::printf("[sphere]\n");
        TalkWorld w;
        w.clear();
        TriggerDef t = TalkWorld::makeDisc("ring", Vec3(0, 0, 0), 3.0f);
        t.act = TriggerAct::SetFlag;
        TalkWorld::setId(t.actArg, 32, "in_ring");
        w.addTrigger(t);
        w.update(Vec3(2.2f, 0, 2.2f), 0.0f, 0.02f);
        check(!w.flags().truth("in_ring"), "outside the disc stays quiet", 0);
        w.update(Vec3(1.0f, 0, 1.0f), 0.0f, 0.02f);
        check(w.flags().truth("in_ring"), "inside the disc fires", 1);
    }

    // -------------------------------------------------------------- once ----
    {
        std::printf("[once does not re-enter]\n");
        TalkWorld w;
        w.clear();
        TriggerDef t = TalkWorld::makeBox("once", Vec3(0, 0, 0), Vec3(2, 1, 2));
        t.mode = TriggerMode::Once;
        t.act = TriggerAct::AddFlag;
        TalkWorld::setId(t.actArg, 32, "hits");
        w.addTrigger(t);
        w.update(Vec3(0, 0, 0), 0.0f, 0.02f);
        w.update(Vec3(10, 0, 0), 0.0f, 0.02f);
        w.update(Vec3(0, 0, 0), 0.0f, 0.02f);
        check(w.flags().get("hits") == 1, "a second visit does not add again",
              (double)w.flags().get("hits"));
    }

    // ----------------------------------------------------------- repeat -----
    {
        std::printf("[repeat after leave + cooldown]\n");
        TalkWorld w;
        w.clear();
        TriggerDef t = TalkWorld::makeBox("rep", Vec3(0, 0, 0), Vec3(2, 1, 2));
        t.mode = TriggerMode::Repeat;
        t.cooldown = 0.20f;
        t.act = TriggerAct::AddFlag;
        TalkWorld::setId(t.actArg, 32, "hits");
        w.addTrigger(t);
        w.update(Vec3(0, 0, 0), 0.0f, 0.02f);
        check(w.flags().get("hits") == 1, "first visit fires", 1);
        w.update(Vec3(10, 0, 0), 0.0f, 0.02f);
        w.update(Vec3(0, 0, 0), 0.0f, 0.02f);
        check(w.flags().get("hits") == 1, "cooldown still holds",
              (double)w.flags().get("hits"));
        for (int i = 0; i < 16; ++i) w.update(Vec3(10, 0, 0), 0.0f, 0.02f);
        w.update(Vec3(0, 0, 0), 0.0f, 0.02f);
        check(w.flags().get("hits") == 2, "after cooldown a new visit fires",
              (double)w.flags().get("hits"));
    }

    // ------------------------------------------------------------ while -----
    {
        std::printf("[while pulses]\n");
        TalkWorld w;
        w.clear();
        TriggerDef t = TalkWorld::makeBox("hum", Vec3(0, 0, 0), Vec3(2, 1, 2));
        t.mode = TriggerMode::While;
        t.period = 0.10f;
        t.act = TriggerAct::AddFlag;
        TalkWorld::setId(t.actArg, 32, "ticks");
        w.addTrigger(t);
        w.update(Vec3(0, 0, 0), 0.0f, 0.02f);
        const int afterEnter = w.flags().get("ticks");
        check(afterEnter == 1, "enter is the first tick", (double)afterEnter);
        for (int i = 0; i < 12; ++i) w.update(Vec3(0, 0, 0), 0.0f, 0.02f);
        check(w.flags().get("ticks") >= 3, "standing still keeps pulsing",
              (double)w.flags().get("ticks"));
    }

    // -------------------------------------------------------------- gates ---
    {
        std::printf("[flag gates]\n");
        TalkWorld w;
        w.clear();
        TriggerDef t = TalkWorld::makeBox("locked", Vec3(0, 0, 0), Vec3(2, 1, 2));
        TalkWorld::setId(t.need, 32, "key");
        t.act = TriggerAct::SetFlag;
        TalkWorld::setId(t.actArg, 32, "opened");
        w.addTrigger(t);
        w.update(Vec3(0, 0, 0), 0.0f, 0.02f);
        check(!w.flags().truth("opened"), "no key, no fire", 0);
        w.flags().set("key", 1);
        w.update(Vec3(0, 0, 0), 0.0f, 0.02f);
        check(w.flags().truth("opened"), "the key arriving while inside fires", 1);

        TalkWorld ban;
        ban.clear();
        TriggerDef b = TalkWorld::makeBox("banned", Vec3(0, 0, 0), Vec3(2, 1, 2));
        TalkWorld::setId(b.forbid, 32, "busy");
        b.act = TriggerAct::SetFlag;
        TalkWorld::setId(b.actArg, 32, "ok");
        ban.addTrigger(b);
        ban.flags().set("busy", 1);
        ban.update(Vec3(0, 0, 0), 0.0f, 0.02f);
        check(!ban.flags().truth("ok"), "a forbid flag blocks the volume", 0);
    }

    // --------------------------------------------------------------- use ----
    {
        std::printf("[use does not auto-fire]\n");
        TalkWorld w;
        w.clear();
        TriggerDef t = TalkWorld::makeBox("npc", Vec3(0, 0, 4), Vec3(2, 1, 2));
        t.fire = TriggerFire::Use;
        t.act = TriggerAct::SetFlag;
        TalkWorld::setId(t.actArg, 32, "spoke");
        TalkWorld::setId(t.prompt, 40, "E  talk");
        w.addTrigger(t);
        w.update(Vec3(0, 0, 4), 0.0f, 0.02f);
        check(!w.flags().truth("spoke"), "walking in is not a conversation", 0);
        check(w.nearUse(), "but the prompt comes up", w.nearUse() ? 1.0 : 0.0);
        check(w.prompt()[0] != 0, "and it has text", (double)w.prompt()[0]);
        check(w.use(), "E fires it", 1);
        check(w.flags().truth("spoke"), "and the action lands", 1);
    }

    // ------------------------------------------------------------ facing ----
    {
        std::printf("[facing]\n");
        TalkWorld w;
        w.clear();
        TriggerDef t = TalkWorld::makeBox("face", Vec3(0, 0, 4), Vec3(2, 1, 2));
        t.fire = TriggerFire::Use;
        t.needFacing = true;
        t.facingDot = 0.35f;
        t.act = TriggerAct::SetFlag;
        TalkWorld::setId(t.actArg, 32, "hi");
        w.addTrigger(t);
        // Standing in the box, looking -Z (yaw = PI), away from the centre
        // which is still +Z of spawn. Body at (0,0,4), centre (0,0,4) - already
        // on the centre, facing always passes. Stand south of centre instead.
        t.center = Vec3(0, 0, 6);
        w.clear();
        w.addTrigger(t);
        w.update(Vec3(0, 0, 5), PI, 0.02f);     // looking -Z, centre is +Z
        check(!w.nearUse(), "looking away is not a use", 0);
        check(!w.use(), "E does nothing when you are facing the wrong way", 0);
        w.update(Vec3(0, 0, 5), 0.0f, 0.02f);   // looking +Z, toward centre
        check(w.nearUse(), "looking at it is a use", 1);
        check(w.use(), "and E then fires", 1);
        check(w.flags().truth("hi"), "the flag lands", 1);
    }

    // -------------------------------------------------------- typewriter ----
    {
        std::printf("[typewriter and hold]\n");
        TalkPlayer p;
        TalkScript s = oneLiner("t", "Hello.", 0.25f);
        s.lines[0].cps = 40.0f;
        p.start(s);
        p.update(0.02f);
        check(p.active(), "a started line is active", 1);
        check(p.shown() < p.total(), "it has not dumped the whole line",
              (double)p.shown());
        check(!p.canAdvance(), "and you cannot skip the hold yet", 0);
        // A period costs extra, so 0.20 s is not enough for "Hello."
        for (int i = 0; i < 8; ++i) p.update(0.02f);
        check(p.shown() < p.total() || p.hold() < 0.25f,
              "either still typing or still holding",
              (double)p.shown() + p.hold());
        p.skip();
        check(p.lineOpen(), "skip reveals the rest", (double)p.shown());
        check(!p.canAdvance(), "hold still blocks the next page", p.hold());
        for (int i = 0; i < 20; ++i) p.update(0.02f);
        check(p.canAdvance(), "then the line is ready", 1);
        check(p.advance(), "advance closes a one-liner", 1);
        check(!p.active(), "and the conversation is over", p.active() ? 1.0 : 0.0);
        check(p.consumeFinished(), "finished is visible once", 1);
        check(!p.consumeFinished(), "and only once", 0);
    }

    // ----------------------------------------------------------- choices ----
    {
        std::printf("[choices write flags]\n");
        TalkWorld w;
        w.clear();
        TalkScript s;
        TalkWorld::setId(s.id, 32, "ask");
        s.lineCount = 1;
        TalkWorld::setId(s.lines[0].speaker, 32, "A");
        TalkWorld::setId(s.lines[0].text, 256, "Go?");
        s.lines[0].minHold = 0.05f;
        s.lines[0].cps = 200.0f;
        s.lines[0].choiceCount = 2;
        TalkWorld::setId(s.lines[0].choices[0].label, 48, "Yes");
        TalkWorld::setId(s.lines[0].choices[0].setFlag, 32, "yes");
        s.lines[0].choices[0].next = -1;
        TalkWorld::setId(s.lines[0].choices[1].label, 48, "No");
        TalkWorld::setId(s.lines[0].choices[1].setFlag, 32, "no");
        s.lines[0].choices[1].next = -1;
        w.addScript(s);
        TriggerDef t = TalkWorld::makeBox("ask", Vec3(0, 0, 0), Vec3(2, 1, 2));
        t.act = TriggerAct::StartTalk;
        TalkWorld::setId(t.actArg, 32, "ask");
        w.addTrigger(t);
        w.update(Vec3(0, 0, 0), 0.0f, 0.02f);
        check(w.talking(), "the volume started the script", 1);
        for (int i = 0; i < 40; ++i) w.update(Vec3(0, 0, 0), 0.0f, 0.02f);
        check(w.player().canAdvance(), "the question is ready", 1);
        check(w.pick(1), "Q / pick(1) takes the second reply", 1);
        check(w.flags().truth("no"), "and writes its flag", 1);
        check(!w.flags().truth("yes"), "the other reply stayed quiet", 0);
        check(!w.talking(), "the talk closed", w.talking() ? 1.0 : 0.0);
        check(w.consumeFinished(), "the world saw the end", 1);
    }

    // -------------------------------------------------------------- demo ----
    {
        std::printf("[demo scene]\n");
        TalkWorld w;
        const Vec3 spawn(0, 0, 0);
        w.loadDemo(spawn);
        check(w.scriptCount() == 2, "welcome and carhint are loaded",
              (double)w.scriptCount());
        check(w.triggerCount() >= 1, "the welcome pad is there",
              (double)w.triggerCount());
        w.update(spawn, 0.0f, 0.02f);
        check(!w.talking(), "spawn itself is not the pad", 0);
        w.update(spawn + Vec3(0, 0, 4.2f), 0.0f, 0.02f);
        check(w.nearUse(), "walking onto the pad offers talk", 1);
        check(w.use(), "E starts welcome", 1);
        check(w.talking(), "and the player is now in a conversation", 1);
        // Fast-forward the three pages and pick "Where is the car?"
        for (int page = 0; page < 2; ++page) {
            w.player().skip();
            for (int i = 0; i < 30; ++i) w.update(spawn + Vec3(0, 0, 4.2f), 0.0f, 0.02f);
            check(w.use(), "E turns the page", (double)page);
        }
        w.player().skip();
        for (int i = 0; i < 30; ++i) w.update(spawn + Vec3(0, 0, 4.2f), 0.0f, 0.02f);
        check(w.pick(1), "asking for the car", 1);
        check(w.flags().truth("wants_car"), "the reply set wants_car", 1);
        // The handshake starts carhint on the next tick.
        w.update(spawn + Vec3(0, 0, 4.2f), 0.0f, 0.02f);
        check(w.talking(), "carhint follows without another walk", 1);
        check(std::strcmp(w.player().id(), "carhint") == 0, "and it is the hint",
              (double)(w.player().id()[0]));
    }

    // ------------------------------------------------------------- height ---
    {
        std::printf("[Y is ignored unless asked]\n");
        TalkWorld w;
        w.clear();
        TriggerDef t = TalkWorld::makeBox("flat", Vec3(0, 8, 0), Vec3(2, 0.4f, 2));
        t.useY = false;
        t.act = TriggerAct::SetFlag;
        TalkWorld::setId(t.actArg, 32, "hit");
        w.addTrigger(t);
        w.update(Vec3(0, 0, 0), 0.0f, 0.02f);
        check(w.flags().truth("hit"), "a roof-high box still sees feet on the street", 1);

        TalkWorld tall;
        tall.clear();
        t.useY = true;
        TalkWorld::setId(t.actArg, 32, "roof");
        tall.addTrigger(t);
        tall.update(Vec3(0, 0, 0), 0.0f, 0.02f);
        check(!tall.flags().truth("roof"), "useY keeps a roof trigger off the street", 0);
        tall.update(Vec3(0, 8, 0), 0.0f, 0.02f);
        check(tall.flags().truth("roof"), "and fires when you are actually up there", 1);
    }

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
