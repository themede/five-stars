// folk_fit.h - something for every act to sit on, lean on, reach for.
#pragma once
#include "../src/game/FolkPose.h"
namespace pm {
inline FolkFit folkFitFor(FolkAct a) {
    FolkFit f;
    switch (a) {
    case FolkAct::SitTable: case FolkAct::SitEat: case FolkAct::SitDrink: case FolkAct::SitRead: case FolkAct::SitType: f.table = 0.75f; f.tableAt = 0.25f; break;
    case FolkAct::SitStool: f.seat = 0.76f; f.table = 1.06f; f.tableAt = 0.28f; f.rest = 0.28f; break;
    case FolkAct::SitSteps: f.seat = 0.34f; break;
    case FolkAct::Buckets: f.seat = 0.375f; break;
    case FolkAct::Counter: case FolkAct::Wipe: case FolkAct::Till: case FolkAct::Cook: f.table = 1.0f; f.tableAt = 0.30f; break;
    case FolkAct::Shelf: f.table = 1.45f; f.tableAt = 0.50f; break;
    case FolkAct::Barber: f.table = 1.22f; f.tableAt = 0.35f; break;
    case FolkAct::Kneel: f.seat = 0.16f; f.table = 0.92f; f.tableAt = 0.26f; break;
    case FolkAct::Strap: f.hold = Vec3(0.12f, 1.86f, 0.22f); f.sway = 1.0f; break;
    case FolkAct::Pole: f.hold = Vec3(0.30f, 1.25f, 0.32f); f.sway = 1.0f; break;
    default: break;
    }
    return f;
}
} // namespace pm
