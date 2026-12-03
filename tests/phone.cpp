// =============================================================================
//  phone.cpp - does a missed ring stay missed, and a pin land after a call?
//
//  Talk already owns a volume. These checks are why a phone is a module:
//  a closed brick still rings, a hot contact refuses, a finished call can
//  drop a waypoint, and a second ring while you are talking is busy.
//  Numbers, not an LCD.
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phone.cpp ^
//         src\game\Phone.cpp /Fobuild\tobj\ /Fe:build\phone.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/game/Phone.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-52s got %.3f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-52s %.3f\n", what, got);
}

static bool same(const char* a, const char* b) {
    if (!a || !b) return a == b;
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}

static void step(Phone& p, float seconds, int stars) {
    const float dt = 1.0f / 60.0f;
    int n = (int)(seconds / dt + 0.5f);
    for (int i = 0; i < n; ++i) p.update(dt, stars);
}

static PhoneContact named(const char* name, bool pin, int maxStars, float talk) {
    PhoneContact c;
    c.name = name;
    c.pin = Vec3(22.0f, 0.0f, 0.0f);
    c.dropsPin = pin;
    c.maxStars = maxStars;
    c.talkFor = talk;
    c.canCall = true;
    return c;
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    std::printf("[the book]\n");
    Phone p;
    p.reset();
    check(p.addContact(named("Mechanic", true, 5, 3.0f)) == 0, "mechanic is slot 0", 0.0);
    check(p.addContact(named("Informant", true, 1, 2.5f)) == 1, "informant is slot 1", 1.0);
    check(p.addContact(named("Hospital", false, 5, 2.0f)) == 2, "hospital is slot 2", 2.0);
    check(p.contactCount() == 3, "three names in the book", (double)p.contactCount());
    check(same(p.contact(0).name, "Mechanic"), "slot 0 keeps its name", 1.0);

    std::printf("[closed brick]\n");
    check(p.phase() == PhonePhase::Closed, "starts in the pocket",
          (double)p.phase());
    check(!p.callSelected(), "cannot dial from a closed phone", 0.0);
    check(p.phase() == PhonePhase::Closed, "a failed dial leaves it closed",
          (double)p.phase());

    std::printf("[open, cycle, call]\n");
    check(p.open(), "opens", 1.0);
    check(p.phase() == PhonePhase::Idle, "open is idle", (double)p.phase());
    p.cycle(1);
    check(p.selected() == 1, "cycle lands on the informant", (double)p.selected());
    p.cycle(-1);
    check(p.selected() == 0, "and back to the mechanic", (double)p.selected());
    check(p.callSelected(), "dial starts", 1.0);
    check(p.phase() == PhonePhase::Dialing, "phase is dialing",
          (double)p.phase());
    check(!p.callSelected(), "a second dial is busy", 0.0);
    check(p.lastHang() == PhoneHang::Busy, "busy is recorded",
          (double)p.lastHang());

    step(p, 1.0f, 0);
    check(p.phase() == PhonePhase::Call, "the connect lands", (double)p.phase());
    check(p.other() == 0, "you are talking to the mechanic", (double)p.other());
    check(p.callT() < 0.20f, "the call has just begun", p.callT());

    Vec3 pin;
    check(!p.consumePin(pin), "no pin mid-call", 0.0);
    step(p, 3.2f, 0);
    check(p.phase() == PhonePhase::Idle, "they hung up when they were done",
          (double)p.phase());
    check(p.lastHang() == PhoneHang::Done, "hang is done", (double)p.lastHang());
    check(p.consumePin(pin), "a finished mechanic call drops a pin", 1.0);
    check(std::fabs(pin.x - 22.0f) < 0.01f, "the pin is the bay", pin.x);
    check(!p.consumePin(pin), "the pin is consumed once", 0.0);

    std::printf("[hangup cuts the pin]\n");
    p.callSelected();
    step(p, 1.0f, 0);
    check(p.phase() == PhonePhase::Call, "connected again", (double)p.phase());
    check(p.hangup(), "you cut it", 1.0);
    check(p.lastHang() == PhoneHang::Hangup, "hangup is recorded",
          (double)p.lastHang());
    check(!p.consumePin(pin), "cutting them off does not send a pin", 0.0);

    std::printf("[hot contact refuses]\n");
    p.cycle(1);
    check(p.selected() == 1, "informant selected", (double)p.selected());
    p.update(0.0f, 3);
    check(!p.callSelected(), "three stars and they will not pick up", 0.0);
    check(p.lastHang() == PhoneHang::Rejected, "rejected",
          (double)p.lastHang());
    check(p.phase() == PhonePhase::Idle, "you stay on the idle screen",
          (double)p.phase());

    std::printf("[incoming]\n");
    Phone q;
    q.reset();
    q.addContact(named("Mechanic", true, 5, 2.0f));
    check(q.ring(0), "a closed phone still rings", 1.0);
    check(q.phase() == PhonePhase::Ringing, "phase is ringing",
          (double)q.phase());
    check(q.prompt()[0] == 'i', "prompt says incoming", (double)q.prompt()[0]);
    check(q.answer(), "you pick up", 1.0);
    check(q.phase() == PhonePhase::Call, "answered is a call",
          (double)q.phase());
    step(q, 2.2f, 0);
    check(q.lastHang() == PhoneHang::Done, "they finish talking",
          (double)q.lastHang());
    check(q.consumePin(pin), "an answered incoming can still drop a pin", 1.0);

    std::printf("[missed]\n");
    Phone r;
    r.reset();
    r.addContact(named("Hospital", false, 5, 2.0f));
    r.ring(0);
    step(r, 4.5f, 0);
    check(r.phase() == PhonePhase::Closed, "a missed ring does not open the phone",
          (double)r.phase());
    check(r.lastHang() == PhoneHang::Missed, "it is missed",
          (double)r.lastHang());
    check(r.missed(), "missed() agrees", (double)r.missed());

    std::printf("[decline]\n");
    Phone d;
    d.reset();
    d.addContact(named("Hospital", false, 5, 2.0f));
    d.ring(0);
    check(d.decline(), "you refuse the ring", 1.0);
    check(d.lastHang() == PhoneHang::Declined, "declined",
          (double)d.lastHang());
    check(d.phase() == PhonePhase::Closed, "decline leaves it in the pocket",
          (double)d.phase());

    std::printf("[busy incoming]\n");
    Phone b;
    b.reset();
    b.addContact(named("A", false, 5, 5.0f));
    b.addContact(named("B", false, 5, 5.0f));
    b.open();
    b.callSelected();
    step(b, 1.0f, 0);
    check(b.phase() == PhonePhase::Call, "on a line", (double)b.phase());
    check(!b.ring(1), "a second ring is refused", 0.0);
    check(b.lastHang() == PhoneHang::Busy, "busy", (double)b.lastHang());
    check(b.phase() == PhonePhase::Call, "the first call is still up",
          (double)b.phase());

    std::printf("[toggle]\n");
    Phone t;
    t.reset();
    t.addContact(named("A", false, 5, 2.0f));
    check(t.toggle(), "toggle opens", 1.0);
    check(t.opened(), "opened", (double)t.opened());
    check(t.toggle(), "toggle closes", 1.0);
    check(!t.opened(), "closed again", (double)t.opened());
    t.ring(0);
    check(!t.toggle(), "toggle does not eat a ring", 0.0);
    check(t.phase() == PhonePhase::Ringing, "still ringing",
          (double)t.phase());

    std::printf("[stars rise mid-dial]\n");
    Phone hot;
    hot.reset();
    hot.addContact(named("Informant", false, 1, 2.0f));
    hot.open();
    hot.update(0.0f, 0);
    check(hot.callSelected(), "they pick up when it is quiet", 1.0);
    step(hot, 0.3f, 4);
    check(hot.lastHang() == PhoneHang::Rejected, "heat during dial dumps the call",
          (double)hot.lastHang());

    std::printf("\n--- demo: mechanic rings, you pick up, pin lands ---\n");
    Phone demo;
    demo.reset();
    demo.addContact(named("Mechanic", true, 5, 2.4f));
    demo.ring(0);
    std::printf("  %s  (%s)\n", demo.prompt(), phonePhaseName(demo.phase()));
    demo.answer();
    const float dt = 1.0f / 60.0f;
    for (int i = 0; i < 200; ++i) {
        demo.update(dt, 0);
        if (demo.phase() == PhonePhase::Idle) {
            Vec3 at;
            const bool got = demo.consumePin(at);
            std::printf("  done at %.2fs  hang %s  pin %s (%.1f, %.1f)\n",
                        (i + 1) * dt, phoneHangName(demo.lastHang()),
                        got ? "yes" : "no", at.x, at.z);
            break;
        }
    }

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
