// Who is out at this hour, and what they are up to.
//
// A plan is a short list: to a place, something done there, on to the next, and at the
// end a door, a stair or a bus. Whoever is seen for a minute shows a minute of it.
#include "Minds.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::mix;
using folk::unit;
namespace {
float wrapHour(float h) { return h - 24.0f * std::floor(h / 24.0f); }
// A hill of `wide` hours to either side of `at`.
float about(float h, float at, float wide) {
    float d = std::fabs(wrapHour(h) - at);
    d = std::min(d, 24.0f - d);
    return smoothstep01(1.0f - d / wide);
}
float between(float h, float a, float b) {
    h = wrapHour(h);
    if (b > 24.0f && h < b - 24.0f) h += 24.0f;
    return saturate((h - a) * 2.0f) * saturate((b - h) * 2.0f);
}
} // namespace

const char* mindRoleName(MindRole r) {
    static const char* const k[(int)MindRole::Count] = { "resident", "office", "worker", "shopper", "parent", "pupil", "nanny", "couple", "friends", "tourist", "jogger", "dogwalker", "courier", "elder", "owl", "idler" };
    return k[(int)r];
}
const char* mindDoName(MindDo d) {
    static const char* const k[] = { "go", "round", "enter", "leave", "down", "up", "queue", "sit", "stay", "bus", "meet" };
    return k[(int)d];
}

// How the street divides among them. What is near counts too: no clerks where there are
// no offices, no strollers with prams on the piers.
MindRole Minds::roleNow(uint32_t n) const {
    const float h = m_f.hour, dry = saturate(1.0f - 1.4f * m_f.rain), warm = saturate((m_f.degrees + 2.0f) / 14.0f);
    const bool workday = m_f.day % 7 < 5;
    auto have = [&](MindPlace k, float full) { return saturate((float)m_here[(int)k].size() / full); };
    const float offices = have(MindPlace::Office, 8.0f), works = have(MindPlace::Works, 8.0f), homes = have(MindPlace::House, 25.0f), shops = have(MindPlace::Shop, 5.0f) + 0.5f * have(MindPlace::Window, 6.0f);
    const float sights = have(MindPlace::Sight, 6.0f), bars = have(MindPlace::Bar, 1.5f), benches = have(MindPlace::Bench, 6.0f);
    const float rush = std::max({ about(h, 8.5f, 1.9f), about(h, 17.6f, 2.2f) }), lunch = about(h, 12.7f, 1.6f), day = between(h, 8.0f, 19.0f), evening = about(h, 20.3f, 4.0f), late = between(h, 22.5f, 28.5f);
    float w[(int)MindRole::Count] = {};
    auto set = [&](MindRole r, float v) { w[(int)r] = std::max(v, 0.0f); };
    set(MindRole::Resident, (0.10f + 0.5f * between(h, 6.0f, 23.0f)) * (0.35f + 0.9f * homes));
    set(MindRole::Office, (workday ? 1.0f : 0.18f) * (0.25f + offices) * (1.25f * rush + 1.3f * lunch + 0.45f * between(h, 8.5f, 18.5f)));
    set(MindRole::Worker, (workday ? 1.0f : 0.4f) * (0.15f + works) * (1.0f * about(h, 6.8f, 1.6f) + 0.7f * about(h, 16.2f, 1.6f) + 0.5f * lunch + 0.2f * day));
    set(MindRole::Shopper, (workday ? 0.8f : 1.4f) * (0.2f + shops) * (0.8f * between(h, 9.5f, 20.0f) + 0.5f * about(h, 17.5f, 2.0f)));
    set(MindRole::Parent, homes * (workday ? 0.75f * std::max(about(h, 8.1f, 0.9f), about(h, 15.2f, 1.0f)) : 0.0f) + 0.16f * day * dry);
    set(MindRole::Pupil, workday ? 0.7f * homes * std::max(about(h, 8.0f, 0.8f), about(h, 15.3f, 1.5f)) : 0.15f * day);
    set(MindRole::Nanny, 0.28f * homes * dry * warm * between(h, 9.0f, 18.0f));
    set(MindRole::Couple, (0.12f * day + 0.75f * evening) * (0.4f + 0.6f * dry));
    set(MindRole::Friends, 0.14f * day + 0.65f * evening + 0.25f * lunch);
    set(MindRole::Tourist, (0.10f + 1.1f * sights) * between(h, 9.0f, 21.5f) * (0.3f + 0.7f * dry));
    set(MindRole::Jogger, 0.30f * dry * (std::max(about(h, 6.8f, 1.7f), 0.8f * about(h, 18.6f, 1.8f)) + 0.08f * day) * (0.5f + 0.5f * benches));
    set(MindRole::DogWalker, 0.34f * homes * std::max({ about(h, 7.3f, 1.6f), about(h, 18.4f, 2.2f), 0.6f * about(h, 22.2f, 1.4f), 0.25f * day }));
    set(MindRole::Courier, (workday ? 0.26f : 0.10f) * between(h, 8.0f, 19.5f));
    set(MindRole::Elder, 0.30f * (0.3f + homes) * between(h, 8.5f, 18.5f) * (0.4f + 0.6f * dry));
    set(MindRole::Owl, (0.3f + bars) * (0.8f * about(h, 22.8f, 2.6f) + 1.1f * late) + 0.10f * about(h, 3.5f, 2.5f));
    set(MindRole::Idler, 0.18f * between(h, 8.0f, 25.0f));
    float all = 0.0f;
    for (float v : w) all += v;
    float u = unit(n, 61) * all;
    for (int i = 0; i < (int)MindRole::Count; ++i) { u -= w[i]; if (u <= 0.0f && w[i] > 0.0f) return (MindRole)i; }
    return MindRole::Resident;
}

int Minds::some(MindPlace k, const Vec3& at, float least, float most, uint32_t n) const {
    const MindSpotOn on = m_net.locate(at, 9.0f);
    return m_places.pick(k, at, least, most, m_f.hour, n, on.good() ? m_net.piece(on.strip) : -1);
}

// Where somebody goes in the end.
int Minds::home(MindPerson& p, const Vec3& from, uint32_t n) const {
    const float u = unit(n, 1);
    float stairs = 0.40f, stop = 0.16f;
    switch (p.role) {
    case MindRole::Resident: case MindRole::Nanny: case MindRole::DogWalker: case MindRole::Elder: case MindRole::Jogger: stairs = 0.08f; stop = 0.06f; break;
    case MindRole::Office: case MindRole::Tourist: stairs = 0.60f; stop = 0.20f; break;
    case MindRole::Parent: stairs = 0.15f; stop = 0.10f; break;
    default: break;
    }
    if (p.pram || p.dog) stairs = stop = 0.0f;
    int q = -1;
    if (u < stairs) q = some(MindPlace::Stairs, from, 15.0f, 520.0f, mix(n, 2));
    else if (u < stairs + stop) q = some(MindPlace::Stop, from, 15.0f, 420.0f, mix(n, 3));
    if (q < 0) q = some(MindPlace::House, from, 25.0f, 420.0f, mix(n, 4));
    if (q < 0) q = some(MindPlace::Office, from, 25.0f, 700.0f, mix(n, 5));
    if (q < 0) q = some(MindPlace::Works, from, 25.0f, 900.0f, mix(n, 6));
    if (q < 0) q = some(MindPlace::House, from, 0.0f, 1500.0f, mix(n, 7));
    return q;
}

void Minds::goTo(MindPerson& p, int place, float secs) {
    if (place < 0) return;
    const MindSpot& s = m_places.at(place);
    MindTask go;
    go.place = place;
    p.plan.push_back(go);
    MindTask t;
    t.place = place; t.secs = secs;
    const uint32_t n = mix(p.seed, 700u + (uint32_t)p.plan.size());
    if (mindDoor(s.kind)) {
        t.what = MindDo::Enter;
        t.buys = s.kind == MindPlace::Shop || (s.kind == MindPlace::Eatery && secs < 50.0f);
        p.plan.push_back(t);
        MindTask out;
        out.what = MindDo::Leave; out.place = place;
        p.plan.push_back(out);
        return;
    }
    switch (s.kind) {
    case MindPlace::Stairs: t.what = MindDo::Down; t.last = true; break;
    case MindPlace::Stop:   t.what = MindDo::Bus; t.last = true; if (secs <= 0.0f) t.secs = 60.0f + 60.0f * unit(n, 1); break;
    case MindPlace::Bench: {
        t.what = MindDo::Sit;
        static const FolkAct kSit[] = { FolkAct::Sit, FolkAct::SitPhone, FolkAct::SitPaper, FolkAct::SitCrossed, FolkAct::SitBook, FolkAct::SitPhone };
        t.act = p.old && unit(n, 2) < 0.3f ? FolkAct::SitDoze : p.child ? FolkAct::Sit : kSit[mix(n, 3) % 6u];
        break;
    }
    case MindPlace::Stall: t.what = MindDo::Queue; t.buys = true; break;
    case MindPlace::Window: {
        t.what = MindDo::Stay;
        static const FolkAct kLook[] = { FolkAct::Gaze, FolkAct::Pockets, FolkAct::Stand, FolkAct::OnHips, FolkAct::ArmsFolded };
        t.act = kLook[mix(n, 4) % 5u];
        break;
    }
    case MindPlace::Sight: t.what = MindDo::Stay; t.act = p.role == MindRole::Tourist || unit(n, 5) < 0.4f ? FolkAct::Photo : FolkAct::Gaze; break;
    default: {
        t.what = MindDo::Stay;
        const float u = unit(n, 6);
        if (p.child) t.act = FolkAct::Stand;
        else if (p.role != MindRole::Pupil && u < 0.38f) t.gesture = MindGesture::Smoke;
        else t.act = u < 0.62f ? FolkAct::Phone : u < 0.75f ? FolkAct::Call : u < 0.92f ? FolkAct::Lean : FolkAct::ArmsFolded;
        break;
    }
    }
    p.plan.push_back(t);
}

// From where they are. The door they come out of, if any, has been put in front already.
bool Minds::plan(MindPerson& p, int from) {
    const float h = m_f.hour;
    const uint32_t n = mix(p.seed, 501u);
    Vec3 at = from >= 0 ? m_places.at(from).at : p.pos;
    const size_t before = p.plan.size();
    auto go = [&](int place, float secs = 0.0f) {
        if (place < 0 || (from >= 0 && place == from && p.plan.size() == before)) return false;
        goTo(p, place, secs);
        at = m_places.at(place).at;
        return true;
    };
    auto u = [&](uint32_t k) { return unit(n, k); };
    // The last one: in, and gone.
    auto finish = [&](int place) {
        if (place < 0) return false;
        if (!go(place)) return false;
        MindTask& t = p.plan.back();
        if (t.what == MindDo::Leave) { p.plan.pop_back(); p.plan.back().buys = false; }
        p.plan.back().last = true;
        return true;
    };
    auto homeward = [&] { return finish(home(p, at, mix(n, 90))); };
    const bool wet = m_f.rain > 0.3f;

    switch (p.role) {
    case MindRole::Office: {
        const bool out = from >= 0 && m_places.at(from).kind == MindPlace::Office;
        if (h < 10.5f && h > 4.0f && !out) {                                // to work, a coffee on the way
            p.late = h > 8.8f && u(1) < 0.45f;
            if (!p.late && u(2) < 0.36f) { if (u(3) < 0.55f || !go(some(MindPlace::Eatery, at, 10.0f, 260.0f, mix(n, 4)), 25.0f + 20.0f * u(5))) go(some(MindPlace::Stall, at, 8.0f, 240.0f, mix(n, 6))); }
            if (finish(some(MindPlace::Office, at, 30.0f, 650.0f, mix(n, 7)))) return true;
        } else if (h >= 10.5f && h < 15.2f) {                               // lunch, or a smoke, or a meeting elsewhere
            const float k = u(1);
            if (k < 0.36f) go(some(MindPlace::Eatery, at, 10.0f, 300.0f, mix(n, 2)), 90.0f + 240.0f * u(3));
            else if (k < 0.60f) { go(some(MindPlace::Stall, at, 8.0f, 260.0f, mix(n, 4))); if (!wet) go(some(MindPlace::Bench, at, 5.0f, 260.0f, mix(n, 5)), 50.0f + 120.0f * u(6)); }
            else if (k < 0.72f) go(some(MindPlace::Nook, at, 2.0f, 40.0f, mix(n, 7)), 50.0f + 80.0f * u(8));
            else if (k < 0.84f) go(some(MindPlace::Shop, at, 10.0f, 300.0f, mix(n, 9)), 40.0f + 50.0f * u(10));
            if (finish(out && k < 0.84f ? from : some(MindPlace::Office, at, 40.0f, 600.0f, mix(n, 11)))) return true;
        } else {                                                            // home, not always by the shortest way
            const float k = u(1);
            if (k < 0.16f) go(some(MindPlace::Shop, at, 10.0f, 300.0f, mix(n, 2)), 40.0f + 60.0f * u(3));
            else if (k < 0.26f) go(some(MindPlace::Bar, at, 10.0f, 400.0f, mix(n, 4)), 300.0f);
            else if (k < 0.33f) go(some(MindPlace::Stall, at, 8.0f, 200.0f, mix(n, 5)));
        }
        return homeward();
    }
    case MindRole::Worker: {
        if (h > 11.0f && h < 14.0f) {
            if (u(1) < 0.5f) go(some(MindPlace::Stall, at, 8.0f, 300.0f, mix(n, 2))); else go(some(MindPlace::Eatery, at, 10.0f, 400.0f, mix(n, 3)), 120.0f + 200.0f * u(4));
            if (u(5) < 0.5f) go(some(MindPlace::Nook, at, 3.0f, 80.0f, mix(n, 6)), 60.0f + 60.0f * u(7));
            if (finish(some(MindPlace::Works, at, 15.0f, 700.0f, mix(n, 8)))) return true;
        } else if (h < 11.0f && h > 4.0f) {
            if (u(1) < 0.3f) go(some(MindPlace::Stall, at, 8.0f, 200.0f, mix(n, 2)));
            if (finish(some(MindPlace::Works, at, 30.0f, 800.0f, mix(n, 3)))) return true;
        } else if (u(1) < 0.3f) go(some(MindPlace::Bar, at, 10.0f, 400.0f, mix(n, 2)), 300.0f);
        return homeward();
    }
    case MindRole::Shopper: {
        const int many = 2 + (int)(3.0f * u(1));
        for (int i = 0; i < many; ++i) {
            const uint32_t k = 10u + 8u * (uint32_t)i;
            if (u(k) < 0.6f) go(some(MindPlace::Window, at, 4.0f, 140.0f, mix(n, k + 1)), 8.0f + 14.0f * u(k + 2));
            go(some(MindPlace::Shop, at, 8.0f, 220.0f, mix(n, k + 3)), 30.0f + 70.0f * u(k + 4));
        }
        if (!wet && u(5) < 0.35f) go(some(MindPlace::Bench, at, 5.0f, 200.0f, mix(n, 6)), 40.0f + 60.0f * u(7));
        else if (u(5) < 0.55f) go(some(MindPlace::Eatery, at, 8.0f, 250.0f, mix(n, 8)), 120.0f + 120.0f * u(9));
        return homeward();
    }
    case MindRole::Parent: case MindRole::Pupil: {
        const bool there = h < 11.0f;
        if (there && m_f.day % 7 < 5 && finish(some(MindPlace::School, at, 25.0f, 700.0f, mix(n, 1)))) return true;
        if (!there) {
            if (u(2) < 0.35f && !wet) go(some(MindPlace::Bench, at, 10.0f, 400.0f, mix(n, 3)), 60.0f + 90.0f * u(4));
            else if (u(2) < 0.60f) go(some(MindPlace::Stall, at, 8.0f, 260.0f, mix(n, 5)));
            else if (u(2) < 0.80f) go(some(MindPlace::Shop, at, 8.0f, 260.0f, mix(n, 6)), 40.0f + 50.0f * u(7));
        }
        return homeward();
    }
    case MindRole::Nanny: case MindRole::DogWalker: case MindRole::Jogger: {
        if (p.role == MindRole::Nanny && u(4) < 0.45f) {                     // something for supper, and in
            if (u(5) < 0.5f) go(some(MindPlace::Shop, at, 8.0f, 200.0f, mix(n, 6)), 40.0f + 40.0f * u(7));
            if (finish(some(MindPlace::House, at, 15.0f, 220.0f, mix(n, 8)))) return true;
        }
        MindTask r;
        r.what = MindDo::Round;
        r.metres = p.role == MindRole::Jogger ? 900.0f + 900.0f * u(1) : p.role == MindRole::Nanny ? 420.0f + 400.0f * u(1) : 320.0f + 420.0f * u(1);
        p.plan.push_back(r);
        if (p.role == MindRole::Nanny && !wet) go(some(MindPlace::Bench, at, 5.0f, 350.0f, mix(n, 2)), 70.0f + 90.0f * u(3));
        if (from >= 0 && mindDoor(m_places.at(from).kind) && finish(from)) return true;
        return homeward();
    }
    case MindRole::Couple: {
        const float k = u(1);
        if (k < 0.35f) go(some(MindPlace::Eatery, at, 15.0f, 400.0f, mix(n, 2)), 300.0f);
        else if (k < 0.72f && !wet) { if (u(3) < 0.4f) go(some(MindPlace::Stall, at, 8.0f, 200.0f, mix(n, 4))); go(some(MindPlace::Bench, at, 10.0f, 500.0f, mix(n, 5)), 90.0f + 120.0f * u(6)); }
        else if (k < 0.9f) go(some(MindPlace::Window, at, 5.0f, 250.0f, mix(n, 7)), 10.0f + 12.0f * u(8));
        if (h > 18.0f && u(9) < 0.4f) go(some(MindPlace::Bar, at, 10.0f, 500.0f, mix(n, 10)), 300.0f);
        return homeward();
    }
    case MindRole::Friends: {
        const float k = u(1);
        if (h > 17.0f || h < 4.0f) go(some(k < 0.5f ? MindPlace::Bar : MindPlace::Eatery, at, 15.0f, 500.0f, mix(n, 2)), 300.0f);
        else if (k < 0.4f) go(some(MindPlace::Eatery, at, 10.0f, 400.0f, mix(n, 3)), 200.0f);
        else if (k < 0.7f) go(some(MindPlace::Shop, at, 8.0f, 300.0f, mix(n, 4)), 60.0f + 40.0f * u(5));
        else if (!wet) go(some(MindPlace::Bench, at, 8.0f, 400.0f, mix(n, 6)), 80.0f + 80.0f * u(7));
        return homeward();
    }
    case MindRole::Tourist: {
        const int many = 2 + (int)(2.99f * u(1));
        for (int i = 0; i < many; ++i) {
            const uint32_t k = 10u + 4u * (uint32_t)i;
            go(some(MindPlace::Sight, at, 12.0f, 420.0f, mix(n, k)), 14.0f + 22.0f * u(k + 1));
            if (u(k + 2) < 0.18f) go(some(MindPlace::Stall, at, 6.0f, 160.0f, mix(n, k + 3)));
        }
        if (u(2) < 0.3f) go(some(MindPlace::Hall, at, 10.0f, 500.0f, mix(n, 3)), 400.0f);
        else if (u(2) < 0.6f) go(some(MindPlace::Eatery, at, 10.0f, 350.0f, mix(n, 4)), 240.0f);
        else if (!wet) go(some(MindPlace::Bench, at, 5.0f, 300.0f, mix(n, 5)), 60.0f + 60.0f * u(6));
        return homeward();
    }
    case MindRole::Courier: {
        const int many = 3 + (int)(3.99f * u(1));
        for (int i = 0; i < many; ++i) {
            const uint32_t k = 10u + 4u * (uint32_t)i;
            const float d = u(k);
            go(some(d < 0.4f ? MindPlace::Office : d < 0.75f ? MindPlace::House : MindPlace::Shop, at, 12.0f, 240.0f, mix(n, k + 1)), 9.0f + 14.0f * u(k + 2));
            if (p.plan.size() > before + 1) p.plan[p.plan.size() - 2].buys = false;
        }
        return homeward();
    }
    case MindRole::Elder: {
        if (!wet && u(1) < 0.65f) go(some(MindPlace::Bench, at, 5.0f, 260.0f, mix(n, 2)), 100.0f + 200.0f * u(3));
        if (u(4) < 0.5f) go(some(MindPlace::Shop, at, 5.0f, 200.0f, mix(n, 5)), 50.0f + 50.0f * u(6));
        else if (u(4) < 0.65f) go(some(MindPlace::Church, at, 10.0f, 500.0f, mix(n, 7)), 400.0f);
        else if (u(4) < 0.80f) go(some(MindPlace::Stall, at, 6.0f, 200.0f, mix(n, 8)));
        return homeward();
    }
    case MindRole::Owl: {
        if (u(1) < 0.7f) go(some(MindPlace::Bar, at, 8.0f, 600.0f, mix(n, 2)), 300.0f);
        if (u(3) < 0.35f) go(some(MindPlace::Nook, at, 2.0f, 60.0f, mix(n, 4)), 50.0f + 70.0f * u(5));
        if (u(6) < 0.3f) go(some(MindPlace::Bar, at, 20.0f, 600.0f, mix(n, 7)), 300.0f);
        return homeward();
    }
    case MindRole::Idler: {
        go(some(MindPlace::Nook, at, 2.0f, 160.0f, mix(n, 1)), 60.0f + 120.0f * u(2));
        if (u(3) < 0.4f) go(some(MindPlace::Stall, at, 5.0f, 200.0f, mix(n, 4)));
        if (u(5) < 0.5f) go(some(MindPlace::Nook, at, 15.0f, 260.0f, mix(n, 6)), 60.0f + 100.0f * u(7));
        return homeward();
    }
    default: {
        const float k = u(1);
        if (k < 0.32f) go(some(MindPlace::Shop, at, 8.0f, 320.0f, mix(n, 2)), 40.0f + 60.0f * u(3));
        else if (k < 0.46f) go(some(MindPlace::Eatery, at, 8.0f, 320.0f, mix(n, 4)), 30.0f + 150.0f * u(5));
        else if (k < 0.58f) go(some(MindPlace::Stall, at, 6.0f, 260.0f, mix(n, 6)));
        else if (k < 0.66f && !wet) go(some(MindPlace::Bench, at, 6.0f, 300.0f, mix(n, 7)), 60.0f + 80.0f * u(8));
        return homeward();
    }
    }
}

} // namespace pm
