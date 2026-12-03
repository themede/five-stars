// =============================================================================
//  cover.cpp - does a wall actually hide a body?
//
//  Hearing already knew whether a bang reached an ear. Until Cover existed,
//  a shed was furniture: standing in front of it and standing behind it were
//  the same number. Everything measured here is a number, not a screenshot.
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c tests\cover.cpp ^
//         /Fobuild\tobj\cover_test.obj
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c src\ai\Cover.cpp ^
//         /Fobuild\tobj\Cover_mod.obj
//      cl /nologo build\tobj\cover_test.obj build\tobj\Cover_mod.obj ^
//         /Fe:build\cover.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/ai/Cover.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-50s got %.3f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-50s %.3f\n", what, got);
}

static CoverBox wallAt(float z, float hx, float hy, float hz) {
    CoverBox b;
    b.center = Vec3(0.0f, hy, z);
    b.half   = Vec3(hx, hy, hz);
    return b;
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    CoverThreat gun;
    gun.pos = Vec3(0.0f, 0.0f, 8.0f);
    gun.eye = 1.55f;

    std::printf("[open air]\n");
    {
        const CoverProbe p = coverProbe(Vec3(0, 0, -4), 1.0f, &gun, 1, nullptr, 0);
        check(p.grade == CoverGrade::Exposed, "no walls is exposed", (double)p.grade);
        check(p.quality < 0.05f, "and the quality is zero", p.quality);
        check(!p.inside, "standing in the open is not inside", p.inside ? 1.0 : 0.0);
    }

    CoverBox shed = wallAt(0.0f, 3.0f, 1.40f, 0.18f);   // 2.8 m tall fence/shed wall

    std::printf("[a shed wall]\n");
    {
        const CoverProbe behind = coverProbe(Vec3(0, 0, -1.2f), 1.0f, &gun, 1, &shed, 1);
        const CoverProbe front  = coverProbe(Vec3(0, 0,  1.2f), 1.0f, &gun, 1, &shed, 1);
        const CoverProbe side   = coverProbe(Vec3(5, 0, -1.2f), 1.0f, &gun, 1, &shed, 1);
        check(behind.grade == CoverGrade::Full, "behind the shed is full cover",
              (double)behind.grade);
        check(behind.quality > 0.85f, "and the number says hidden", behind.quality);
        check(front.grade == CoverGrade::Exposed, "in front of it is not",
              (double)front.grade);
        check(side.grade == CoverGrade::Exposed, "around the end is not",
              (double)side.grade);
        check(behind.box == 0, "it names the wall that hid you", (double)behind.box);
    }

    std::printf("[a kerb]\n");
    {
        CoverBox kerb = wallAt(0.0f, 2.0f, 0.08f, 0.15f);
        const CoverProbe p = coverProbe(Vec3(0, 0, -1.0f), 1.0f, &gun, 1, &kerb, 1);
        check(p.grade == CoverGrade::Exposed, "a kerb is not cover", (double)p.grade);
        check(coverOpen(Vec3(0, 1.55f, 8), Vec3(0, 1.25f, -1), &kerb, 1) > 0.99f,
              "and the chest ray ignores it",
              coverOpen(Vec3(0, 1.55f, 8), Vec3(0, 1.25f, -1), &kerb, 1));
    }

    std::printf("[low wall, stance]\n");
    {
        // 0.90 m wall. Standing chest at 1.25 looks over it. Crouched a metre
        // behind it does not: the ray ducks into the volume. Crouched eight
        // metres behind it does again, because the ray clears the top.
        CoverBox low = wallAt(0.0f, 3.0f, 0.45f, 0.12f);   // top = 0.90
        const CoverProbe stand   = coverProbe(Vec3(0, 0, -1.0f), 1.0f, &gun, 1, &low, 1);
        const CoverProbe crouch  = coverProbe(Vec3(0, 0, -1.0f), 0.5f, &gun, 1, &low, 1);
        const CoverProbe farDuck = coverProbe(Vec3(0, 0, -8.0f), 0.5f, &gun, 1, &low, 1);
        check(stand.quality < 0.20f, "standing looks over 90 cm", stand.quality);
        check(crouch.quality > 0.35f, "crouched a metre back does not", crouch.quality);
        check(farDuck.quality < crouch.quality,
              "crouched far behind is seen over the top", farDuck.quality);
    }

    std::printf("[inside the solid]\n");
    {
        const CoverProbe in = coverProbe(Vec3(0, 0, 0), 1.0f, &gun, 1, &shed, 1);
        check(in.inside, "a sample in the wall is inside", in.inside ? 1.0 : 0.0);
        check(in.quality < 0.05f, "and that is not cover", in.quality);
    }

    std::printf("[same room]\n");
    {
        CoverBox room;
        room.center = Vec3(0.0f, 1.5f, 0.0f);
        room.half   = Vec3(5.0f, 1.5f, 5.0f);
        const float open = coverOpen(Vec3(-1, 1.5f, -1), Vec3(1, 1.5f, 1), &room, 1);
        check(open > 0.99f, "two eyes in the same box share a room", open);
    }

    std::printf("[two threats]\n");
    {
        CoverThreat a = gun;
        CoverThreat b = gun;
        b.pos = Vec3(0.0f, 0.0f, -8.0f);          // the other side of the wall
        CoverThreat both[2] = { a, b };
        const CoverProbe one = coverProbe(Vec3(0, 0, -1.2f), 1.0f, &a, 1, &shed, 1);
        const CoverProbe two = coverProbe(Vec3(0, 0, -1.2f), 1.0f, both, 2, &shed, 1);
        check(one.grade == CoverGrade::Full, "one gun, hidden", (double)one.grade);
        check(two.grade == CoverGrade::Exposed, "a second gun on the far side flanks",
              (double)two.grade);
        check(two.quality < 0.10f, "so the min quality collapses", two.quality);
    }

    std::printf("[wide window]\n");
    {
        CoverBox post = wallAt(0.0f, 0.08f, 1.40f, 0.08f);  // a 16 cm pole
        CoverThreat wide = gun;
        wide.radius = 0.0f;
        const CoverProbe thin = coverProbe(Vec3(0, 0, -1.2f), 1.0f, &wide, 1, &post, 1);
        wide.radius = 1.60f;
        const CoverProbe flank = coverProbe(Vec3(0, 0, -1.2f), 1.0f, &wide, 1, &post, 1);
        check(thin.quality > 0.80f, "a post hides a single ray", thin.quality);
        check(flank.quality < thin.quality,
              "a wide stance looks around it", flank.quality);
    }

    std::printf("[slots and occupancy]\n");
    {
        // A real shed, not a fence: volume enough that more than one back
        // corner is actually behind the solid from the gun.
        CoverBox hut;
        hut.center = Vec3(0.0f, 1.40f, 0.0f);
        hut.half   = Vec3(2.00f, 1.40f, 1.20f);
        CoverField field;
        field.setBoxes(&hut, 1);
        field.setThreat(gun.pos, gun.eye);
        const int n = field.buildSlots(0.48f);
        check(n >= 6, "a shed grows face and corner slots", (double)n);

        int hidden = 0, exposed = 0;
        float bestQ = 0.0f;
        int   back  = -1;
        for (int i = 0; i < field.slotCount(); ++i) {
            const CoverSlot& s = field.slotAt(i);
            if (s.quality >= 0.85f) { ++hidden; if (s.quality >= bestQ) { bestQ = s.quality; back = i; } }
            else ++exposed;
        }
        check(hidden >= 1, "at least one slot is behind the wall", (double)hidden);
        check(exposed >= 1, "and the threat-facing side is thrown away", (double)exposed);
        check(back >= 0 && field.slotAt(back).pos.z < 0.0f,
              "the best slot is on the far side (z < 0)",
              back >= 0 ? field.slotAt(back).pos.z : 99.0);

        const Vec3 seeker(4.0f, 0.0f, 6.0f);
        const int a = field.pick(seeker, 1, 20.0f, 1.0f);
        const int b = field.pick(seeker, 2, 20.0f, 1.0f);
        check(a >= 0, "the first seeker finds cover", (double)a);
        check(b >= 0, "the second seeker also finds cover", (double)b);
        check(a != b, "they do not share a corner", (double)(a == b ? 1 : 0));
        check(field.slotAt(a).reserved == 1, "first claim sticks",
              (double)field.slotAt(a).reserved);
        check(field.slotAt(b).reserved == 2, "second claim sticks",
              (double)field.slotAt(b).reserved);

        const int again = field.pick(seeker, 1, 20.0f, 1.0f);
        check(again == a, "the same occupant keeps their slot", (double)again);

        field.release(1);
        check(field.slotAt(a).reserved == -1, "release frees the corner",
              (double)field.slotAt(a).reserved);
    }

    std::printf("[pick prefers hide over a short run into the open]\n");
    {
        // A crate next to the muzzle: standing behind it is cover, but it
        // sits on the threat's toes and the score throws it away.
        CoverBox nearOpen;
        nearOpen.center = Vec3(2.4f, 1.10f, 8.0f);
        nearOpen.half   = Vec3(0.45f, 1.10f, 0.45f);
        CoverBox farHide  = wallAt(0.0f, 3.0f, 1.40f, 0.18f);
        CoverBox two[2]   = { nearOpen, farHide };
        CoverField field;
        field.setBoxes(two, 2);
        field.setThreat(gun.pos, gun.eye);
        field.buildSlots(0.48f);
        const int i = field.pick(Vec3(6, 0, 7), 7, 22.0f, 1.0f);
        check(i >= 0, "there is a slot worth taking", (double)i);
        if (i >= 0) {
            check(field.slotAt(i).quality > 0.80f,
                  "and it is actually hidden", field.slotAt(i).quality);
            check(field.slotAt(i).pos.z < 1.0f,
                  "behind the far wall, not next to the gun",
                  field.slotAt(i).pos.z);
        }
    }

    std::printf("[hanging roof]\n");
    {
        CoverBox roof;
        roof.center = Vec3(0.0f, 3.2f, 0.0f);
        roof.half   = Vec3(2.0f, 0.15f, 2.0f);
        const CoverProbe p = coverProbe(Vec3(0, 0, 0), 1.0f, &gun, 1, &roof, 1);
        check(p.grade == CoverGrade::Exposed, "a roof you walk under is not cover",
              (double)p.grade);
        CoverField field;
        field.setBoxes(&roof, 1);
        check(field.buildSlots() == 0, "and it grows no slots",
              (double)field.slotCount());
    }

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
