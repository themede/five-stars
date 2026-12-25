#include "SoulLegs.h"
#include "FolkBody.h"
#include "MindsRegulars.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::mix;
using folk::unit;
namespace {
constexpr float kFoot = 760.0f;                   // metres nobody walks more of, if there is a train
Vec3 heading(float yaw) { return Vec3(std::sin(yaw), 0, std::cos(yaw)); }
} // namespace

void SoulLegs::init(Souls& souls, const MindsNet& net, const MindsPlaces& places) {
    m_souls = &souls; m_net = &net; m_places = &places;
    m_trips.clear(); m_pool.clear(); m_out.clear(); m_shown.clear();
    m_read = souls.trips(); m_scan = 0;
}

// How near to p the straight way from a to b comes.
static float passes(const Vec3& a, const Vec3& b, const Vec3& p) {
    const Vec3 d(b.x - a.x, 0, b.z - a.z), e(p.x - a.x, 0, p.z - a.z);
    const float l = dot(d, d), t = l > 1.0f ? clampf(dot(e, d) / l, 0.0f, 1.0f) : 0.0f;
    return lengthXZ(e - d * t);
}

bool SoulLegs::fits(int soul, float reach, float& ago) const {
    const Soul& s = m_souls->at(soul);
    if (s.with >= 0) return false;
    const int to = s.going ? s.to : s.place, from = s.going ? s.from : s.was;
    if (to < 0) return false;
    ago = s.going ? 0.0f : (float)(m_souls->now() - s.came);
    const Vec3 b = m_places->at(to).at;
    const bool ends = lengthXZ(b - m_f.eye) < reach, open = !s.going && !mindDoor(m_places->at(to).kind);
    if (open && ends) ago = -1.0f;
    else if (ago > 2.6f || from < 0 || (!ends && passes(m_places->at(from).at, b, m_f.eye) > 0.8f * reach)) return false;
    if (m_out.count(soul)) return false;
    const SoulStep* t = s.plan.now();
    if (t && t->what == SoulDo::Sleep) return false;
    const auto was = m_shown.find(soul);
    return was == m_shown.end() || was->second != (s.going ? s.t0 : s.came);
}

// Who has set out since the last look, from here or for here?
void SoulLegs::update(const MindFeed& f, float clock) {
    if (!m_souls) return;
    m_f = f; m_clock = clock;
    const size_t now = m_souls->trips();
    if (now - m_read > Souls::kTrips) m_read = now - Souls::kTrips;
    for (; m_read < now; ++m_read) {
        const Souls::Trip& t = m_souls->trip(m_read);
        if (t.from < 0 || t.to < 0 || m_out.count(t.soul)) continue;
        if (passes(m_places->at(t.from).at, m_places->at(t.to).at, f.eye) > 112.0f) continue;
        m_trips.push_back({ t.soul, t.from, t.to, f.seconds, t.at });
    }
    if (lengthXZ(f.eye - m_poolEye) > 60.0f) { m_pool.clear(); m_poolEye = f.eye; }
    const int many = (int)m_souls->all().size();
    for (int i = 0; i < 100 && m_pool.size() < 200; ++i) { float ago; m_scan = (m_scan + 1) % (size_t)many; if (fits((int)m_scan, 125.0f, ago)) m_pool.push_back((int)m_scan); }
    while (!m_trips.empty() && (f.seconds - m_trips.front().at > 25.0 || m_trips.size() > 400)) m_trips.pop_front();
    if (m_shown.size() > 4000) m_shown.clear();
}

std::string SoulLegs::says(int soul) const {
    const Errand* e = errand(soul);
    const Soul& s = m_souls->at(soul);
    const SoulAim a = e ? e->aim : s.plan.aim;
    std::string t = soulAimInfo(a).says;
    if (e && a == SoulAim::Visit && m_souls->is(e->who)) t = std::string("to see ") + m_souls->at(e->who).first;
    if (e && a == SoulAim::Meet && m_souls->is(e->who)) t = std::string("to meet ") + m_souls->at(e->who).first;
    if (e && e->to == m_souls->homes()[(size_t)s.home].place && a != SoulAim::Dog && a != SoulAim::Sleep) t = "home";
    if (e && e->late) t += ", and I am late";
    return t;
}

MindRole SoulLegs::roleOf(const Soul& s, SoulAim aim, int kids) const {
    if (aim == SoulAim::Dog) return MindRole::DogWalker;
    if (kids > 0) return MindRole::Parent;
    if (s.child()) return MindRole::Pupil;
    if (aim == SoulAim::Sport) return MindRole::Jogger;
    if (s.old()) return MindRole::Elder;
    if (aim == SoulAim::Work || aim == SoulAim::Coffee || aim == SoulAim::Eat)
        switch (s.trade) {
        case SoulTrade::Clerk: case SoulTrade::Manager: case SoulTrade::Broker: case SoulTrade::Teacher: return MindRole::Office;
        case SoulTrade::Builder: case SoulTrade::Docker: case SoulTrade::Mechanic: case SoulTrade::Watchman: case SoulTrade::Porter: return MindRole::Worker;
        case SoulTrade::Courier: return MindRole::Courier;
        default: return MindRole::Resident;
        }
    switch (aim) {
    case SoulAim::Groceries: case SoulAim::Clothes: case SoulAim::Errand: case SoulAim::Windows: case SoulAim::Present: return MindRole::Shopper;
    case SoulAim::Drink: return m_f.hour > 21.0f || m_f.hour < 5.0f ? MindRole::Owl : MindRole::Resident;
    case SoulAim::Smoke: case SoulAim::SeekWork: return MindRole::Idler;
    default: return MindRole::Resident;
    }
}

// Not as the dice have it but as they are.
void SoulLegs::dress(MindPerson& p, const Soul& s) const {
    p.woman = s.woman; p.child = s.child(); p.old = s.old();
    p.soul = s.id; p.number = s.regular ? s.id : -1;
    p.nerve = clampf(0.15f + 0.55f * s.trait(PsyTrait::Hurried) + 0.25f * s.trait(PsyTrait::Hot) - 0.35f * s.trait(PsyTrait::Nervy) - (p.child || p.old ? 0.3f : 0.0f), 0.02f, 0.98f);
    p.nosy = s.trait(PsyTrait::Curious);
    p.pace = (p.old ? 0.86f : p.child ? 1.16f : 1.24f) + 0.30f * s.trait(PsyTrait::Hurried) + 0.10f * unit(s.seed, 41) - (s.ill > 0.0f ? 0.18f : 0.0f) - 0.14f * s.sorrow;
    p.dog = p.role == MindRole::DogWalker; p.pram = false;
    if (p.child || p.dog) p.carry = FolkCarry::Free;
}

float SoulLegs::stays(const Soul& s) const {
    if (m_clock <= 1e-6f || s.wake > 1e17) return 60.0f + 60.0f * unit(s.seed, s.stamp);
    return clampf((float)(s.wake - m_souls->now()) / m_clock, 8.0f, 260.0f);
}

// Between two doors there is a street. What somebody does there is up to who they are and to
// whether they have the time; the soul has nothing to do with it.
void SoulLegs::onTheWay(Minds& m, MindPerson& p, const Soul& s, const Vec3& to) const {
    if (p.child || p.dog || p.pram || p.late || s.fear > 0.3f || p.role == MindRole::Jogger) return;
    const uint32_t n = mix(s.seed, s.stamp * 31u + 7u);
    const Vec3 at = p.hidden && !p.plan.empty() ? m_places->at(p.plan.front().place).at : p.pos;
    const float left = lengthXZ(to - at);
    if (left < 45.0f) return;
    const float h = m_f.hour;
    const bool wet = m_f.rain > 0.25f;
    auto stop = [&](MindPlace k, float most, float secs, uint32_t j) {
        const int q = m.some(k, at, 8.0f, std::min(most, left * 0.8f), mix(n, j));
        // Not back the way they came.
        if (q < 0 || lengthXZ(to - m_places->at(q).at) > left + 12.0f) return false;
        m.goTo(p, q, secs);
        return true;
    };
    const float u = unit(n, 1);
    const float hurried = s.trait(PsyTrait::Hurried), vain = s.trait(PsyTrait::Vain), idle = s.trait(PsyTrait::Curious);
    if (s.plan.aim == SoulAim::Work && h < 10.5f) { if (s.money > 8.0f && u < 0.30f * (1.3f - hurried)) stop(MindPlace::Stall, 260.0f, 0.0f, 2); return; }
    if (p.role == MindRole::Shopper) {
        if (u < 0.75f) stop(MindPlace::Window, 160.0f, 7.0f + 14.0f * unit(n, 3), 4);
        return;
    }
    if (p.old && !wet && u < 0.42f) { stop(MindPlace::Bench, 240.0f, 60.0f + 120.0f * unit(n, 5), 6); return; }
    if (u < 0.16f * (0.5f + vain + 0.5f * idle) * (1.2f - hurried)) stop(MindPlace::Window, 160.0f, 6.0f + 12.0f * unit(n, 7), 8);
    else if (u < 0.30f && s.age >= 19 && unit(s.seed, 89) < 0.17f) { if (stop(MindPlace::Nook, 120.0f, 40.0f + 50.0f * unit(n, 9), 10)) { p.plan.back().gesture = MindGesture::Smoke; p.plan.back().act = FolkAct::Stand; } }
    else if (!wet && u > 0.90f && h > 9.0f && h < 20.0f) stop(MindPlace::Bench, 240.0f, 40.0f + 80.0f * unit(n, 11), 12);
    else if (u > 0.84f && s.money > 10.0f && h > 7.0f && h < 19.0f) stop(MindPlace::Stall, 220.0f, 0.0f, 13);
    else if (u > 0.80f) { if (stop(MindPlace::Nook, 120.0f, 15.0f + 30.0f * unit(n, 14), 15)) { p.plan.back().gesture = MindGesture::None; p.plan.back().act = FolkAct::Phone; } }
}

// To where the soul is, or is going; or to the train that goes there.
bool SoulLegs::lead(Minds& m, MindPerson& p, int soul, int to, bool there) {
    const Soul& s = m_souls->at(soul);
    if (to < 0) return false;
    const MindSpot& t = m_places->at(to);
    if (!there) {
        const MindSpotOn on = m_net->locate(p.hidden && !p.plan.empty() ? m_places->at(p.plan.front().place).at : p.pos, 9.0f);
        const bool ground = on.good() && t.on.good() && m_net->piece(on.strip) == m_net->piece(t.on.strip);
        const Vec3 d = t.at - p.pos;
        if (ground) onTheWay(m, p, s, t.at);
        if (!ground || std::fabs(d.x) + std::fabs(d.z) > kFoot) {
            const Vec3 at = p.hidden && !p.plan.empty() ? m_places->at(p.plan.front().place).at : p.pos;
            const int piece = on.good() ? m_net->piece(on.strip) : -1;
            int q = p.dog ? -1 : m_places->pick(MindPlace::Stairs, at, 6.0f, 700.0f, m_f.hour, mix(s.seed, 4), piece);
            if (q < 0) q = m_places->pick(MindPlace::Stop, at, 6.0f, 700.0f, m_f.hour, mix(s.seed, 5), piece);
            if (q < 0) return false;
            m.goTo(p, q);
            p.plan.back().last = true;
            return true;
        }
    }
    const size_t from = p.plan.size();
    m.goTo(p, to, stays(s));
    if (mindDoor(t.kind)) {
        p.plan.pop_back();                                    // nobody comes out of there again but as somebody else's errand
        p.plan.back().last = true;
        const SoulAim a = s.plan.aim;
        p.plan.back().buys = p.plan.back().buys && (a == SoulAim::Groceries || a == SoulAim::Clothes || a == SoulAim::Present || a == SoulAim::Errand);
    } else if (there) p.plan.erase(p.plan.begin() + (long long)from);
    if (s.plan.aim == SoulAim::Smoke) p.plan.back().gesture = MindGesture::Smoke;
    return true;
}

// Round a corner, far down the street, or behind the player's back; rather where they come from.
bool SoulLegs::edge(Minds& m, MindPerson& p, const Vec3& from, const Vec3& to, bool fresh) const {
    if (m.m_near.empty()) return false;
    const uint32_t n = mix(p.seed, 0xE0u + m.m_frame);
    const float way = lengthXZ(to - from);
    float best = -1e9f;
    int at = -1; float where = 0.0f; Vec3 q; bool back = false;
    for (uint32_t k = 0, good = 0; k < 18 && good < 5; ++k) {
        const uint32_t r = mix(n, k);
        const int i = m.m_near[r % m.m_near.size()];
        const MindStrip& w = m_net->strip(i);
        if (w.kind == MindGround::Crossing || w.kind == MindGround::Joint || w.long_ < 4.0f || m_net->pieceLong(m_net->piece(i)) < 1000.0f) continue;
        const float s = 1.0f + (w.long_ - 2.0f) * unit(r, 2);
        const MindRoom room = w.roomAt(s);
        const Vec3 c = w.at(s, lerpf(-room.left, room.right, 0.1f + 0.8f * unit(r, 3)));
        if (lengthXZ(c - m_f.eye) > m.reach + 12.0f || (!fresh && m.looked(c)) || !m_net->free(c, 0.26f) || m.keptOut(c, 0.4f)) continue;
        if (m_f.afoot && lengthXZ(c - m_f.player) < 1.4f) continue;
        bool full = false;
        m.nearTo(c, [&](const MindPerson& o) { full |= &o != &p && lengthXZ(o.pos - c) < 0.85f; });
        if (full) continue;
        ++good;
        // On the way there, and with some of it left.
        const float detour = lengthXZ(c - from) + lengthXZ(to - c) - way, left = lengthXZ(to - c);
        const float v = -detour + (left < 25.0f ? left - 60.0f : 0.0f) + 25.0f * w.busy + 30.0f * unit(r, 4);
        if (v > best) { best = v; at = i; where = s; q = c; back = dot(to - c, w.dir) < 0.0f; }
    }
    if (at < 0) return false;
    (void)where;
    const MindStrip& w = m_net->strip(at);
    p.pos = q; p.block = w.block;
    p.yaw = std::atan2(w.dir.x, w.dir.z) + (back ? PI : 0.0f);
    return true;
}

void SoulLegs::company(Minds& m, MindPerson& boss, const std::vector<int>& who) {
    int i = 0;
    const uint32_t key = boss.key;
    for (int id : who) {
        const Soul& s = m_souls->at(id);
        if (m.find(keyOf(id))) continue;
        MindPerson* p = m.find(key);
        if (s.age < 2) { p->pram = true; p->carry = FolkCarry::Free; p->pace = std::min(p->pace, 1.2f); m_out[id] = { SoulAim::None, -1, -1, boss.soul, m_f.seconds, false }; m_pramOf[boss.soul] = id; continue; }
        MindPerson* c = m.born(p->role, s.seed);
        p = m.find(key);
        m.m_by.erase(c->key);
        c->key = keyOf(id); m.m_by[c->key] = c;
        dress(*c, s);
        c->dog = false; c->carry = FolkCarry::Free; c->bags = 0;
        m.dress(*c);
        ++i; ++counts.company;
        c->boss = key; c->rank = i; c->step = p->step + 1; c->pace = p->pace;
        c->lane = i % 2 ? -1.0f : 1.0f;
        c->hidden = p->hidden; c->inside = p->inside; c->block = p->block;
        c->yaw = p->yaw; c->vel = p->vel; c->want = p->want; c->clock = p->clock - 0.8f * (float)i; c->pos = p->pos;
        if (!p->hidden) {
            const Vec3 d = heading(p->yaw), r(d.z, 0, -d.x);
            const Vec3 to[4] = { p->pos + r * (0.7f * c->lane), p->pos - d * (0.9f * (float)i), p->pos + d * (0.8f * (float)i), p->pos - r * (0.7f * c->lane) };
            for (const Vec3& q : to) {
                bool full = !m_net->free(q, 0.25f) || !m_net->paved(q, 0.15f);
                for (uint32_t k : p->crew) if (const MindPerson* o = m.find(k)) full |= lengthXZ(o->pos - q) < 0.45f;
                if (!full) { c->pos = q; break; }
            }
        }
        p->crew.push_back(c->key);
        if (i == 1 && s.age < 9 && !p->pram && !p->dog) { c->hand = key; p->hand = c->key; if (p->carry == FolkCarry::Case || p->carry == FolkCarry::Phone) p->carry = FolkCarry::Free; }
        const auto e = m_out.find(boss.soul);
        m_out[id] = e != m_out.end() ? e->second : Errand();
    }
}

bool SoulLegs::give(Minds& m, int soul, int from, int to, bool fresh, SoulAim aim, int who) {
    const Soul& s = m_souls->at(soul);
    if (m.find(keyOf(soul)) || m_out.count(soul)) return false;
    // Those who are with them, now or a moment ago.
    std::vector<int> along;
    for (int o : m_souls->homes()[(size_t)s.home].who) if (m_souls->at(o).with == soul && !m_out.count(o)) along.push_back(o);
    const MindSpot& b = m_places->at(to);
    const bool near_ = from >= 0 && lengthXZ(m_places->at(from).at - m_f.eye) < m.reach, round = from == to || aim == SoulAim::Dog || aim == SoulAim::Walk;
    const bool ends = lengthXZ(b.at - m_f.eye) < m.reach;

    MindPerson* p = m.born(roleOf(s, aim, (int)along.size()), s.seed);
    m.m_by.erase(p->key);
    p->key = keyOf(soul); m.m_by[p->key] = p;
    dress(*p, s);
    m.dress(*p);
    auto no = [&] { m.forget(*p); m.m_people.pop_back(); m_out.erase(soul); ++counts.refused; return false; };
    auto finish = [&] {
        if (round && mindDoor(b.kind) && (aim == SoulAim::Dog || aim == SoulAim::Walk || aim == SoulAim::Sport)) {
            MindTask r;
            r.what = MindDo::Round; r.metres = (aim == SoulAim::Sport ? 900.0f : 340.0f) * (0.7f + 0.8f * unit(s.seed, s.stamp));
            p->plan.push_back(r);
        }
        if (!lead(m, *p, soul, to, false)) return false;
        Errand e;
        e.aim = aim; e.from = from; e.to = to; e.who = who; e.at = m_souls->now();
        e.late = aim == SoulAim::Work && m_souls->late(soul) > 0.05f;
        p->late = e.late;
        m_out[soul] = e;
        const uint32_t key = p->key;
        m.setOff(*p);
        p = m.find(key);
        if (!along.empty()) company(m, *p, along);
        ++counts.cast;
        return true;
    };
    // Out of the door, if it is one that is here.
    if (near_ && mindDoor(m_places->at(from).kind) && (!fresh || unit(p->seed, 7) < 0.25f)) {
        double& at = m.m_doorAt[from];
        const double when = std::max(m_f.seconds, at + 1.3);
        if (when > m_f.seconds + 9.0) return no();
        at = when;
        MindTask t;
        t.what = MindDo::Leave; t.place = from;
        p->plan.push_back(t);
        p->clock = -(float)(when - m_f.seconds);
        p->hidden = true; p->inside = from; p->pos = m_places->at(from).in;
        ++counts.doors;
        return finish() || no();
    }
    // Up from the train.
    if (ends && !near_ && from >= 0 && !fresh) {
        SoulBy by = SoulBy::Foot;
        m_souls->ground().way(from, to, &by);
        const int up = by == SoulBy::Train ? m_souls->ground().at(to).stairs : -1;
        if (up >= 0 && lengthXZ(m_places->at(up).at - m_f.eye) < m.reach) {
            double& at = m.m_doorAt[up];
            const double when = std::max(m_f.seconds, at + 0.95);
            if (when < m_f.seconds + 9.0) {
                at = when;
                MindTask t;
                t.what = MindDo::Up; t.place = up;
                p->plan.push_back(t);
                p->clock = -(float)(when - m_f.seconds);
                p->hidden = true; p->inside = -1; p->pos = m_places->at(up).in;
                ++counts.stairs;
                return finish() || no();
            }
        }
    }
    if (!edge(m, *p, from >= 0 ? m_places->at(from).at : b.at, b.at, fresh)) return no();
    ++counts.edge;
    return finish() || no();
}

// The street all at once: those who are here in the open, then the latest to come by, whom
// one might as well still see on their way. When that is not enough, from a little further off.
void SoulLegs::gather(float reach) {
    m_pool.clear();
    m_shown.clear();
    std::vector<std::pair<float, int>> l;
    for (const Soul& s : m_souls->all()) {
        float ago;
        if (fits(s.id, reach, ago)) l.push_back({ ago, s.id });
        else if (fits(s.id, 3.0f * reach, ago)) l.push_back({ 3.0f + ago, s.id });
    }
    std::sort(l.begin(), l.end());
    for (const auto& a : l) m_pool.push_back(a.second);
    m_poolEye = m_f.eye;
}

bool SoulLegs::cast(Minds& m, uint32_t n, bool fresh) {
    if (!m_souls) return false;
    if (fresh && m.m_frame != m_filled) { m_filled = m.m_frame; m_f = m.m_f; m_trips.clear(); gather(m.reach); }
    if (unit(n, 0x51u) < strangers) { ++counts.strangers; return false; }
    for (int t = 0; t < 6 && !fresh && !m_trips.empty(); ++t) {
        const Trip a = m_trips.front();
        m_trips.pop_front();
        const Soul& s = m_souls->at(a.soul);
        if (s.with >= 0) continue;
        // By now they may be there already: then that is where the body is going.
        m_shown[a.soul] = s.going ? s.t0 : s.came;
        if (give(m, a.soul, a.from, a.to, false, s.plan.aim, s.plan.who)) return true;
    }
    for (int t = 0; t < 5 && !m_pool.empty(); ++t) {
        const int o = m_pool.front();
        m_pool.pop_front();
        const Soul& s = m_souls->at(o);
        if (s.with >= 0 || m_out.count(o)) continue;
        const int to = s.going ? s.to : s.place, from = s.going ? s.from : s.was;
        if (to < 0) continue;
        m_shown[o] = s.going ? s.t0 : s.came;
        const MindSpot& b = m_places->at(to);
        if (!s.going && !mindDoor(b.kind) && b.kind != MindPlace::Stairs && b.kind != MindPlace::Stop) {
            // On the bench, before the window: there already, if nobody sees them come.
            if ((!fresh && m.looked(b.at)) || lengthXZ(b.at - m_f.eye) > m.reach || m.holder(to, 0) || m.keptOut(b.at, 0.3f)) { if (give(m, o, from, to, fresh, s.plan.aim, s.plan.who)) return true; continue; }
            bool full = false;
            m.nearTo(b.at, [&](const MindPerson& k) { full |= lengthXZ(k.pos - b.at) < 0.8f; });
            if (full) continue;
            std::vector<int> along;
            for (int k : m_souls->homes()[(size_t)s.home].who) if (m_souls->at(k).with == o && !m_out.count(k)) along.push_back(k);
            MindPerson* p = m.born(roleOf(s, s.plan.aim, (int)along.size()), s.seed);
            m.m_by.erase(p->key);
            p->key = keyOf(o); m.m_by[p->key] = p;
            dress(*p, s);
            m.dress(*p);
            p->pos = b.at; p->yaw = b.yaw(); p->block = m_net->blockAt(p->pos);
            lead(m, *p, o, to, true);
            m_out[o] = { s.plan.aim, from, to, s.plan.who, m_souls->now(), false };
            if (!along.empty()) company(m, *p, along);
            ++counts.there; ++counts.cast;
            return true;
        }
        if (give(m, o, from, to, fresh, s.plan.aim, s.plan.who)) return true;
    }
    return false;
}

bool SoulLegs::next(Minds& m, MindPerson& p) {
    const int soul = p.soul;
    if (!m_souls || soul < 0) return false;
    const Soul& s = m_souls->at(soul);
    ++counts.next;
    const int to = s.going ? s.to : s.with >= 0 ? m_souls->homes()[(size_t)s.home].place : s.place;
    if (to < 0) return false;
    Errand& e = m_out[soul];
    const bool there = lengthXZ(m_places->at(to).at - p.pos) < 1.2f && !s.going;
    e.from = e.to; e.to = to; e.aim = s.plan.aim; e.who = s.plan.who; e.at = m_souls->now(); e.late = s.plan.aim == SoulAim::Work && m_souls->late(soul) > 0.05f;
    m_shown[soul] = s.going ? s.t0 : s.came;
    p.late = e.late;
    return lead(m, p, soul, to, there && !mindDoor(m_places->at(to).kind));
}

void SoulLegs::gone(const MindPerson& p) {
    if (p.soul < 0) return;
    m_out.erase(p.soul);
    const auto k = m_pramOf.find(p.soul);
    if (k != m_pramOf.end()) { m_out.erase(k->second); m_pramOf.erase(k); }
}

bool SoulLegs::knows(uint32_t a, uint32_t b, float& warm) const {
    const int x = soulOf(a), y = soulOf(b);
    if (x < 0 || y < 0) return false;
    const SoulTie* t = m_souls->tie(x, y);
    const SoulTie* u = t ? m_souls->tie(y, x) : nullptr;
    if (!t || !u) return false;
    warm = 0.5f * (t->like + u->like) + 0.3f * std::max(t->close, u->close) - std::max(t->sore, u->sore);
    return true;
}

void SoulLegs::met(uint32_t a, uint32_t b, float seconds) {
    const int x = soulOf(a), y = soulOf(b);
    if (x < 0 || y < 0) return;
    ++counts.chats;
    m_met[m_metN++ % kMets] = { m_souls->speak(x, y, clampf(seconds / 240.0f, 0.03f, 0.3f), true), m_f.seconds, seconds };
}

} // namespace pm
