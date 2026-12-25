// The folk of the pavements led by minds. Folk keeps what it is good at - who wears what,
// bones, props, drawing - and gives up its rings: see Folk::update.
//
// The two members this needs in Folk are switched on by PM_FOLK_FOLLOWS in Folk.h, so
// this file is an empty one until they are there.
#include "Folk.h"
#ifdef PM_FOLK_FOLLOWS
#include "MindsStage.h"
#include "Townsfolk.h"
#include "FolkBody.h"
#include "../world/NewYork.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
// Whom one takes them for by their clothes.
TownsfolkPlace dressedFor(const MindBody& b, TownsfolkPlace here) {
    switch (b.role) {
    case MindRole::Office: case MindRole::Owl: return b.role == MindRole::Owl ? TownsfolkPlace::Night : TownsfolkPlace::Downtown;
    case MindRole::Worker:  return TownsfolkPlace::Works;
    case MindRole::Jogger:  return TownsfolkPlace::Gym;
    case MindRole::Tourist: case MindRole::Shopper: return TownsfolkPlace::Shops;
    case MindRole::Parent: case MindRole::Pupil: case MindRole::Nanny: return TownsfolkPlace::Homes;
    default: return b.number >= 0 ? TownsfolkPlace::Homes : here;       // whoever one meets again looks the same everywhere
    }
}
} // namespace

void Folk::follow(const FolkFeed& f, float dt) {
    MindsStage& s = *stage;
    const std::vector<MindBody>& bodies = s.minds()->bodies();
    m_eyeWas = f.eye; m_hourWas = f.hour;
    s.begin(f.eye, f.seconds, dt);
    if (m_props) m_props->clear();
    for (auto& p : m_people) p->wanted = false;

    for (const MindBody& one : bodies) {
        const auto had = m_by.find(one.key);
        Person* p = had == m_by.end() ? nullptr : had->second;
        const bool first = !p || p->life != one.life;
        if (!p) {
            std::unique_ptr<Person> n;
            if (m_spare.empty()) n = std::make_unique<Person>();
            else { n = std::move(m_spare.back()); m_spare.pop_back(); }
            p = n.get();
            m_by[one.key] = p;
            m_people.push_back(std::move(n));
        }
        if (first) {
            p->key = one.key; p->life = one.life; p->path = -1; p->hall = -1; p->rides = false; p->job = FolkJob::Stand; p->town = -1; p->seen = false;
            dress(*p, one.seed);
            p->look = (p->look & ~1) | (one.woman ? 1 : 0);
            p->who.scale = one.scale;
            if (town && town->built()) {
                TownsfolkMoment m;
                m.degrees = f.degrees; m.rain = f.rain; m.hour = one.number >= 0 ? 12.0f : f.hour; m.walks = true; m.sex = one.woman ? 1 : 0;
                m.place = dressedFor(one, m_city ? Townsfolk::placeOf(FolkHall::Street, FolkJob::Stand, FolkAct::Stand, Townsfolk::zoneAt(*m_city, one.pos)) : TownsfolkPlace::Shops);
                // Children are children and the old are old: ask until it is so.
                int look = 0;
                for (uint32_t k = 0; k < 60; ++k) {
                    look = town->lookFor(k ? folk::mix(one.seed, 960u + k) : one.seed, m);
                    const tfolk::TfFigure& g = town->memberOf(look).who.fig;
                    // ... and whoever has nothing for the cold in the cupboard stays at home when it is cold.
                    const bool thin = f.degrees < 9.0f && k < 30 && one.role != MindRole::Jogger && !town->memberOf(look).has[Townsfolk::Cold];
                    if (!thin && g.child == one.child && (g.child || k > 30 || (g.age > 60.0f) == one.old)) break;
                    if (one.child && k == 20) m.place = TownsfolkPlace::Park;
                }
                // A resident one has seen is the same one round the next corner: until the weather is another, or the day.
                if (one.soul >= 0) {
                    static const auto stale = [](const FolkPinned& q, const FolkFeed& g) { return std::fabs(q.degrees - g.degrees) > 7.0f || (q.rain > 0.22f) != (g.rain > 0.22f) || std::fabs(q.hour - g.hour) > 9.0f || g.seconds - q.at > 2400.0; };
                    const auto pin = m_pinned.find(one.soul);
                    if (pin != m_pinned.end() && !stale(pin->second, f)) { look = pin->second.look; pin->second.at = f.seconds; }
                    else {
                        if (m_pinned.size() > 3000) m_pinned.clear();
                        m_pinned[one.soul] = { look, f.degrees, f.rain, f.hour, f.seconds };
                    }
                }
                p->town = look;
                p->who.scale = town->stature(look, one.seed);
            }
        }
        p->wanted = true;
        MindBody b = one;
        b.scale = p->who.scale;
        if (p->town >= 0 && (b.carry == FolkCarry::Bag || b.carry == FolkCarry::Case) && town->bagged(p->town)) b.carry = FolkCarry::Free;
        p->pos = b.pos; p->yaw = b.yaw; p->speed = b.speed; p->walks = b.walks; p->act = b.act; p->fit = b.fit; p->carry = b.carry;
        p->who.pair = b.pair; p->who.role = b.part;
        p->away = b.away;
        const bool look_ = looked(f, p->pos) || p->away > farOff;
        // The further, the fewer pictures a second; behind the back, hardly any.
        const uint32_t each = first ? 1u : !look_ ? (p->away < 12.0f ? 3u : 8u) : p->away < 26.0f ? 1u : p->away < 55.0f ? (b.walks ? 2u : 3u) : b.walks ? 3u : 5u;
        const bool due = (m_frame + p->key) % each == 0 || first;
        MindsStage::Actor& a = s.play(b, due);
        if (due) {
            p->place = a.place;
            p->bones.resize((size_t)kHumanSkinBoneCount);
            folkBones(a.pose, m_mesh, p->place, p->bones.data());
            p->pose = a.pose;
        }
        p->seen = true;
        if (m_props && p->away < 55.0f && look_)
            for (int k = 0; k < p->pose.items; ++k) m_props->add(p->pose.item[k].prop, matFromQuatPos(p->pose.item[k].rot, p->pose.item[k].pos) * p->place);
    }
    s.end();
    for (size_t i = 0; i < m_people.size();) {
        if (m_people[i]->wanted) { ++i; continue; }
        m_by.erase(m_people[i]->key);
        m_spare.push_back(std::move(m_people[i]));
        m_people[i] = std::move(m_people.back());
        m_people.pop_back();
    }
}

} // namespace pm
#endif
