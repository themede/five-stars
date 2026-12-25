// incidents_look.h - a moment of an incident as a picture.
#pragma once
#include "incidents_bot.h"
#include "../src/game/CityEventsStage.h"
#include "../src/world/NyEventThings.h"

namespace pm {
struct IncidentEye {
    IncidentsThings things; NyEventThings events; NyAnimals animals; FolkProps props; FolkMesh mesh[2]; std::map<int, WagonModel> wagons;
    bool ready = false;
    IncidentEye() { ready = mesh[0].load("assets/character/ped_man/resident.mesh") && mesh[1].load("assets/character/ped_woman/resident.mesh"); }
    void append(NyPart& out, const NyMover& m) const { for (const NyModel& q : m.models) for (const Mat4& a : q.at) FolkMesh::append(out, q.part, a); }
    // Everything of the scene, as the game hands it to its painters.
    void draw(NyPart& out, const Incidents& in, double seconds, const Vec3& eye) {
        const EventScene& s = in.scene();
        things.show(in.things()); append(out, things);
        events.show(s.things); append(out, events);
        animals.clear(); for (const AnimalPose& a : in.animals()) animals.add(a); append(out, animals);
        for (const EventWagon& w : s.wagons) {
            const int id = (int)w.kind * 8 + w.look;
            if (!wagons.count(id)) wagons[id] = makeWagon(w.kind, w.look);
            for (const WagonPiece& q : wagons[id].pieces) { std::vector<Mat4> a; poseWagon(q, w.state, a); for (const Mat4& x : a) FolkMesh::append(out, q.part, x); }
        }
        std::vector<EventPiece> held;
        for (const EventPerson& e : s.people) {
            if (length(e.pos - eye) > 60) continue;
            FolkPose pose; held.clear();
            eventPose(e, seconds, pose, held);
            const Mat4 place = folkPlace(e.pos, e.yaw);
            const uint32_t c = folk::mix(e.seed, 5);
            mesh[e.seed >> 3 & 1].draw(out, pose, place, Vec3(.12f + .5f * folk::unit(c, 1), .12f + .45f * folk::unit(c, 2), .12f + .5f * folk::unit(c, 3)));
            mesh[0].things(out, pose, place, props);
            for (const EventPiece& h : held) FolkMesh::append(out, events.models[(size_t)h.what].part, h.at * place);
        }
        for (const EventPuff& q : s.puffs) nymesh::ball(out.of(NySkin::Plaster), q.pos, Vec3(1, 1, 1) * (.35f * q.size), Vec3(.75f, .77f, .78f), 4, 6);
    }
};
} // namespace pm
