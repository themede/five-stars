// TalesProps.cpp - where the tales' things stand and who their people are.
#include "TalesProps.h"
#include "TalesThings.h"

namespace pm {

namespace {
// By the look of the cast, which is no more than a number there: one of the townsfolk
// each, so that somebody is the same person every time they are met.
struct Dressed { int look; const char* member; float scale; };
const Dressed kDressed[] = {
    { 30, "a grandfather", .99f }, { 31, "the singer", .98f }, { 32, "from the islands", 1.03f }, { 33, "with a violin lesson", .93f }, { 34, "the broker", 1.0f }, { 35, "the librarian", .95f },
    { 36, "the bird watcher", 1.02f }, { 37, "the designer", .94f }, { 38, "the partner", 1.01f }, { 39, "going to church", .93f }, { 40, "the regular", .98f }, { 41, "with groceries", .92f }, { 42, "the deacon", 1.0f },
    { 43, "the big woman", .95f }, { 44, "the banker", 1.0f }, { 45, "a grandmother", .91f }, { 46, "the bird watcher", 1.0f }, { 47, "the lawyer", .97f }, { 48, "the big man", 1.06f }, { 50, "the junior", .98f },
    { 52, "in denim", 1.0f }, { 54, "in linen", 1.0f }, { 49, "a schoolgirl", .77f }, { 51, "the nurse", .94f }, { 53, "a mother", .95f }, { 55, "the analyst", .95f }, { 56, "with a cane once", .95f }, { 58, "in a cap", 1.0f },
    { 60, "in a dinner jacket", 1.03f }, { 57, "at the till", .93f }, { 59, "his grandmother", .90f }, { 61, "with a mop", .94f }, { 62, "behind the counter", 1.0f }, { 64, "tall and thin", 1.06f }, { 66, "with a broom", .98f },
    { 63, "on the night shift", .95f }, { 65, "the other guard", .95f }, { 68, "the guard", 1.02f }, { 70, "the barber", .97f }, { 72, "the cook", 1.0f }, { 74, "the gallerist", 1.0f }, { 76, "the student", 1.0f },
    { 67, "in printed cloth", .94f }, { 69, "expecting nobody", .95f }, { 78, "the doorman", .99f }, { 80, "the programmer", 1.0f }, { 82, "a father", 1.0f }, { 84, "the night owl", 1.0f }, { 71, "all in black", .96f },
    { 73, "in a headscarf", .94f }, { 75, "the site engineer", .97f }, { 86, "the gardener", 1.0f }, { 88, "the painter", 1.0f }, { 90, "the barista", 1.0f }, { 77, "the director", .96f }, { 79, "in a yellow mac", .95f },
    { 92, "the doctor", 1.01f }, { 94, "the tourist", 1.0f }, { 96, "a grandfather", .97f }, { 98, "the courier", 1.0f }, { 81, "the pastry cook", .95f }, { 83, "a grandmother", .90f }, { 100, "the waiter", 1.0f },
    { 102, "the cook", .96f }, { 104, "the cyclist", 1.0f }, { 106, "the partner", 1.02f }, { 85, "the professor", .96f }, { 87, "the student of art", .95f }, { 108, "the docker", 1.0f }, { 110, "the banker", .97f },
    { 112, "the deacon", 1.0f }, { 114, "the drummer", 1.0f }, { 89, "the sculptor", .97f }, { 91, "with headphones", .93f }, { 93, "the dancer", .95f }, { 95, "in a kameez", .96f }, { 116, "the gallerist", 1.03f }, { 118, "in a broad hat", .97f }, { 120, "the guard", .99f }, { 122, "the tourist", .97f },
};
const Dressed* dressed(int look) {
    for (const Dressed& d : kDressed) if (d.look == look) return &d;
    return nullptr;
}
}

FolkAct TaleProps::act(const std::string& name) {
    for (int i = 0; i < kFolkActs; ++i) if (name == folkActName((FolkAct)i)) return (FolkAct)i;
    return FolkAct::Stand;
}

TaleProps::TaleProps() {
    models.resize((size_t)kTaleThings);
    for (int i = 1; i < kTaleThings; ++i) taleModel((TaleThing)i, models[(size_t)i].part);
}

void TaleProps::show(const TaleState& s, float dt) {
    m_props = s.props;
    m_people.clear();
    for (Walker& w : m_walkers) w.seen = false;
    for (const TaleProp& p : m_props) {
        if (p.car || p.thing != TaleThing::None || p.act == "window") continue;        // heard from a window, and not seen
        EventPerson e;
        e.pos = p.pos;
        e.yaw = p.yaw;
        e.seed = (uint32_t)(p.look * 8 + 1);              // its low bits choose the plain bodies' sex: even looks are men
        if (const Dressed* d = dressed(p.look)) { e.member = d->member; e.scale = d->scale; }
        e.act = act(p.act);

        // Whoever moves has walked there: the legs follow from the ground covered.
        size_t i = 0;
        while (i < m_walkers.size() && (m_walkers[i].seen || m_walkers[i].look != p.look)) ++i;
        if (i == m_walkers.size()) { Walker w; w.look = p.look; w.pos = p.pos; m_walkers.push_back(w); }
        Walker& w = m_walkers[i];
        w.seen = true;
        const float moved = lengthXZ(p.pos - w.pos);
        w.pos = p.pos;
        if (dt > 1e-4f && moved < 2.0f) {                 // further in one frame: put somewhere else
            w.travel += moved;
            w.speed = lerpf(w.speed, moved / dt, saturate(dt * 6.0f));
        } else if (moved >= 2.0f) w.speed = 0.0f;
        if (w.speed > 0.25f) { e.pose = w.speed > 2.7f ? EventPose::Run : EventPose::Walk; e.travel = w.travel; e.speed = w.speed; e.act = FolkAct::Stand; }
        m_people.push_back(e);
    }
    for (size_t i = m_walkers.size(); i-- > 0;) if (!m_walkers[i].seen) m_walkers.erase(m_walkers.begin() + (std::ptrdiff_t)i);
}

void TaleProps::update(double seconds, float, const Vec3&) {
    for (NyModel& m : models) m.at.clear();
    for (const TaleProp& p : m_props) {
        if (p.car || p.thing == TaleThing::None) continue;
        const bool mark = p.thing == TaleThing::Marker;   // turns, and floats a little
        const float turn = mark ? (float)std::fmod(seconds * 1.1, (double)TWO_PI) : p.yaw;
        const Vec3 at = p.pos + Vec3(0, mark ? .05f * (float)std::sin(seconds * 2.0) : 0.0f, 0);
        models[(size_t)p.thing].at.push_back(matFromQuatPos(Quat::rotY(turn), at));
    }
}

} // namespace pm
