// The cars at the kerbs for the tests of the seasons: they stand before anything is hung up,
// and come and go by the hour. Include after the town.
#pragma once
#include "../src/game/NySeasonsLifeCars.h"

struct KerbCars {
    CurbCars      curb;
    SeasonCarSnow snow;
    void survey(const Town& t, NySeasons& s) { curb.survey(t.city, t.net); s.park(SeasonCarSnow::kerbs(curb)); }
    void at(const Vec3& eye, const Vec3& look, int day, float hour, float cap, float dt = 1 / 30.0f, int times = 1) {
        CurbFeed f; f.day = day; f.hour = hour; f.eye = eye; f.look = look; f.player = eye;
        for (int i = 0; i < times; ++i) { curb.update(f, dt); snow.update(curb, eye, cap, day); }
    }
    // The cars themselves, as they are seen from here.
    void show(std::vector<NyPart>& to, const Vec3& eye, float reach) const {
        NyPart q;
        for (size_t i = 0; i < curb.places().size(); ++i) {
            const float d = lengthXZ(curb.places()[i].at - eye);
            if (d > reach) continue;
            const CurbCar c = curb.carAt((int)i);
            if (c.here) appendNyCar(q.of(NySkin::Metal), makeNyCar(c.model, d < 25 ? 1 : 2, c.look), curb.pose((int)i, c).world(), c.paint);
        }
        to.push_back(std::move(q));
        for (const SeasonPatch* p : snow.patches()) {
            NyPart n = p->part;
            for (SimpleMeshData& m : n.skin)
                for (SimpleVertex& v : m.verts) {
                    if (p->moves) v.pos = transformPoint(p->at, v.pos);
                    v.pos.y -= p->drop;
                }
            to.push_back(std::move(n));
        }
    }
};
