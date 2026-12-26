// DriversFoot.cpp - the door opens and the driver gets out: to look at the dent, to have
// it out with the player or with another driver, to swap papers, to take a photograph, to
// ring somebody; or only to fetch a parcel from the back. See Drivers.h.
#include "Drivers.h"
#include "DriversWords.h"
#include "../world/LandHeight.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
constexpr float kBody = 0.38f;                               // kept off the bodywork
Vec3 rightOf(const Vec3& f) { return Vec3(f.z, 0.0f, -f.x); }

// The nearest car whose box the straight way from a to b goes through: x across it, z along it.
struct Box { Vec3 pos, f, r; float w, l; };
bool cuts(const Box& b, const Vec3& from, const Vec3& to, float grow) {
    const Vec3 p = from - b.pos, d = to - from;
    float t0 = 0.0f, t1 = 1.0f;
    const float at[2] = { dot(p, b.r), dot(p, b.f) }, by[2] = { dot(d, b.r), dot(d, b.f) }, half[2] = { b.w + grow, b.l + grow };
    for (int i = 0; i < 2; ++i) {
        if (std::fabs(by[i]) < 1e-5f) { if (std::fabs(at[i]) > half[i]) return false; continue; }
        float a = (-half[i] - at[i]) / by[i], z = (half[i] - at[i]) / by[i];
        if (a > z) std::swap(a, z);
        t0 = std::max(t0, a); t1 = std::min(t1, z);
        if (t0 > t1) return false;
    }
    return true;
}
}

void Drivers::getOut(Driver& d, const DriverCar& c, bool fault, bool hard, uint32_t with, uint8_t about_) {
    for (const Outing& o : m_out) if (o.car == d.id) return;
    if (d.act != DriverAct::None) end(d);
    begin(d, DriverAct::Out, 0.0f, with ? "has it out with the other one" : about_ == 2 ? "goes to ask whether he is all right" : about_ == 1 ? "goes to say it to his face" : fault ? "has it out with him" : "goes to see what has happened to him");
    Outing o;
    o.car = d.id; o.seed = d.seed; o.kind = d.kind; o.fault = fault; o.hard = hard; o.with = with; o.other = with != 0; o.about = about_;
    place(o, c);
    o.dollars = (int)(20.0f + 30.0f * d.roll() + (hard ? 110.0f : 0.0f) + (c.sort == DriverCarSort::Smart || c.sort == DriverCarSort::Sporty || c.sort == DriverCarSort::Limousine ? 90.0f : 0.0f)
        + (d.kind == DriverKind::Salesman ? 60.0f : 0.0f)) / 5 * 5;
    if (d.kind == DriverKind::Kindly || d.kind == DriverKind::OldHand) o.dollars /= 2;
    m_out.push_back(o);
    ++counts.outs;
}

void Drivers::place(Outing& o, const DriverCar& c) const {
    const Vec3 r = rightOf(c.fwd), down(0, c.high, 0);
    o.door = o.pos = c.pos + c.fwd * (0.15f * c.halfLength) - r * (c.halfWidth + kBody + 0.07f) - down;
    // The dent is where the two met: on the side of the car that faces the other.
    const DriverCar* b = o.with ? carOf(o.with) : nullptr;
    const Vec3 to = (b ? b->pos : m_f.player) - c.pos;
    const float x = dot(to, r), z = dot(to, c.fwd);
    const bool end_ = std::fabs(z) / c.halfLength > std::fabs(x) / c.halfWidth;
    o.look = c.pos - down + (end_ ? c.fwd * ((z > 0.0f ? 1.0f : -1.0f) * (c.halfLength + kBody + 0.25f)) - r * (0.55f * c.halfWidth)
                                  : r * ((x > 0.0f ? 1.0f : -1.0f) * (c.halfWidth + kBody + 0.2f)) + c.fwd * clampf(z, -c.halfLength, c.halfLength));
    // Before the bonnet of a car that stands uphill the street is higher than under its middle.
    for (Vec3* p : { &o.door, &o.look }) p->y += Land::streetAt(p->x, p->z) - Land::streetAt(c.pos.x, c.pos.z);
    o.pos = o.door;
    o.yaw = std::atan2(-r.x, -r.z);
}

// Round whatever stands between, corner by corner. True once there.
bool Drivers::walkTo(Outing& o, const Vec3& to, float pace, float dt, const DriverCar& c) {
    const Vec3 all = to - o.pos;
    const float left = lengthXZ(all);
    if (left < 0.18f) { o.speed = 0.0f; o.tries = 0; return true; }
    Vec3 next = to;
    float first = 1e9f;
    for (const DriverCar& k : m_f.cars) {
        if (std::fabs(k.pos.y - c.pos.y) > 3.0f || lengthXZ(k.pos - o.pos) > left + 4.0f || lengthXZ(k.pos - o.pos) > 14.0f) continue;
        const Box b{ k.pos, k.fwd, rightOf(k.fwd), k.halfWidth, k.halfLength };
        if (!cuts(b, o.pos, to, kBody - 0.10f)) continue;
        const float near_ = lengthXZ(k.pos - o.pos);
        if (near_ >= first) continue;
        first = near_;
        // The way by whichever corner makes it shortest, of those that can be walked to.
        float best = 1e9f;
        for (int n = 0; n < 4; ++n) {
            const Vec3 q = b.pos + b.r * ((n & 1 ? 1.0f : -1.0f) * (b.w + kBody + 0.05f)) + b.f * ((n & 2 ? 1.0f : -1.0f) * (b.l + kBody + 0.05f));
            const float here = lengthXZ(q - o.pos);
            if (here < 0.12f || cuts(b, o.pos, q, kBody - 0.12f)) continue;
            const float far_ = here + lengthXZ(to - q) + (cuts(b, q, to, kBody - 0.12f) ? 2.0f * b.w : 0.0f);
            if (far_ < best) { best = far_; next = Vec3(q.x, o.pos.y, q.z); }
        }
    }
    const Vec3 way = next - o.pos;
    const float far_ = std::max(lengthXZ(way), 1e-4f), step = std::min(pace * dt, far_);
    const float land = Land::streetAt(o.pos.x, o.pos.z);
    o.pos = o.pos + Vec3(way.x, 0, way.z) * (step / far_);
    o.pos.y += Land::streetAt(o.pos.x, o.pos.z) - land;
    o.pos.y += (Land::over(to) - Land::over(o.pos)) * std::min(1.0f, 4.0f * dt);
    o.speed = pace; o.travel += step;
    const float yaw = std::atan2(way.x, way.z);
    o.yaw = wrapPi(o.yaw + clampf(wrapPi(yaw - o.yaw), -7.0f * dt, 7.0f * dt));
    return false;
}

void Drivers::finish(Outing& o, DriverDeed deed, int dollars) {
    if (o.settled) return;
    o.settled = true;
    if (m_endings.size() < 32) m_endings.push_back({ o.car, deed, dollars, o.pos });
    const auto i = m_all.find(o.car);
    if (!o.other) {
        if (deed == DriverDeed::Paid || deed == DriverDeed::Papers || deed == DriverDeed::Forgiven) { ++m_name[deed == DriverDeed::Forgiven ? 2 : 0]; if (i != m_all.end()) { i->second.grudge = 0.0f; i->second.heat *= 0.5f; } }
        else ++m_name[1];
    }
    if (deed == DriverDeed::Paid) ++counts.paid;
    if (deed == DriverDeed::Papers) ++counts.papers;
}

void Drivers::outings(float dt) {
    m_figures.clear();
    m_offer = DriverOffer();
    for (size_t n = 0; n < m_out.size();) {
        Outing& o = m_out[n];
        o.clock += dt; o.since += dt;
        const DriverCar* c = carOf(o.car);
        const auto di = m_all.find(o.car);
        // The car is gone with somebody else in it, or towed. They stand there a while and look after it.
        if (!c || di == m_all.end()) {
            if (!o.gone) { o.gone = true; o.since = 0.0f; o.speed = 0.0f; o.stance = DriverStance::HeadShake; }
            if (o.since > 40.0f || lengthXZ(o.pos - m_f.player) > 60.0f) { m_out.erase(m_out.begin() + (long long)n); continue; }
            if (o.since > 3.0f) o.stance = DriverStance::Call;
            m_figures.push_back({ o.car, o.seed, o.kind, o.pos, o.yaw, o.speed, o.travel, o.since, o.stance });
            ++n; continue;
        }
        Driver& d = di->second;
        // Nobody steps out of what still rolls: it would run them down.
        if (!o.stood) {
            const Vec3 was = o.door;
            place(o, *c);
            o.stood = (o.clock > 0.7f && lengthXZ(o.door - was) < 0.15f * dt) || o.clock > 8.0f;
            if (!o.stood) { ++n; continue; }
            o.since = 0.0f;
        }
        const DriverWays& w = driverWays(o.kind);
        auto go = [&](Outing::Step s) { o.step = s; o.since = 0.0f; o.speed = 0.0f; };
        auto pose = [&](DriverStance s) { o.stance = s; o.speed = 0.0f; };
        auto face = [&](const Vec3& p) { const Vec3 e = p - o.pos; if (lengthXZ(e) > 0.1f) o.yaw = wrapPi(o.yaw + clampf(wrapPi(std::atan2(e.x, e.z) - o.yaw), -5.0f * dt, 5.0f * dt)); };
        const float him = lengthXZ(m_f.player - o.pos);
        const DriverCar* b = o.other ? carOf(o.with) : nullptr;
        const Driver* bd = o.other ? driver(o.with) : nullptr;
        Outing* theirs = nullptr;
        if (o.other) for (Outing& k : m_out) if (k.car == o.with) theirs = &k;
        // Shots, or a gun held in their face: papers are only paper.
        const bool scared = (m_f.seconds - d.bangAt < 2.0) || (m_f.armed && him < 9.0f && !o.other);
        if (scared && o.step != Outing::Back && o.step != Outing::In) { o.refused = true; d.fright = 1.0f; go(Outing::Back); finish(o, DriverDeed::DroveOff, 0); ++counts.droveOff; say(d, (int)DriverOn::Shots, DriverTone::Loud, 0.0f, 24.0f); }
        const float walk = d.fright > 0.8f && o.step == Outing::Back ? 3.4f : 1.25f + 0.55f * d.heat;

        switch (o.step) {
        case Outing::Door:
            pose(DriverStance::Hips);
            if (o.since > 0.7f) go(o.about ? Outing::Near : Outing::Look);
            break;
        case Outing::Look:
            if (o.tries == 0 && !walkTo(o, o.look, walk, dt, *c)) { o.stance = DriverStance::Walk; if (o.since > 9.0f) { o.tries = 1; o.since = 0.0f; } break; }
            if (o.tries == 0) { o.tries = 1; o.since = 0.0f; if (!o.errand) say(d, (int)DriverOn::MyCar, d.temper > 0.6f ? DriverTone::Loud : DriverTone::Mutter, 0.0f, 20.0f); }
            face(c->pos);
            pose(o.errand ? DriverStance::Kneel : o.since < 1.3f ? DriverStance::Hips : DriverStance::Kneel);
            if (o.since > (o.errand ? 3.2f : 2.6f)) { o.tries = 0; if (o.errand) { o.settled = true; go(Outing::Back); } else go(Outing::Near); }
            break;
        case Outing::Near: {
            // Up to the player; or, of two drivers, the one with the smaller number goes and the other lets him come.
            if (o.other) {
                if (!b || !theirs || !bd) { finish(o, DriverDeed::DroveOff, 0); go(Outing::Photo); break; }
                if (theirs->step < Outing::Near) { pose(DriverStance::Folded); face(theirs->pos); break; }
                const Vec3 e = o.pos - theirs->pos;
                const bool comes = o.car < o.with;
                if (!comes || lengthXZ(e) < 1.35f) { face(theirs->pos); pose(DriverStance::Hips); if (lengthXZ(e) < 1.6f || o.since > 14.0f) go(Outing::Argue); break; }
                if (walkTo(o, theirs->pos + normalizeSafe(Vec3(e.x, 0, e.z), Vec3(1, 0, 0)) * 1.25f, walk, dt, *c)) go(Outing::Argue);
                o.stance = DriverStance::Walk;
                break;
            }
            const float far_ = lengthXZ(m_f.player - o.door);
            if (far_ > 16.0f || (m_f.driving && lengthXZ(m_f.playerVel) > 3.0f) || o.since > 14.0f) { o.refused = !o.about; go(o.about ? Outing::Back : Outing::Photo); break; }          // he goes. So the number plate, then
            const Vec3 e = o.pos - m_f.player;
            const float reach = m_f.driving ? m_f.playerWide + 1.0f : 1.45f;
            if (lengthXZ(e) < reach + 0.35f) { go(Outing::Argue); break; }
            const Vec3 to = m_f.driving ? m_f.player - rightOf(m_f.playerFwd) * reach : m_f.player + normalizeSafe(Vec3(e.x, 0, e.z), Vec3(1, 0, 0)) * reach;
            walkTo(o, Vec3(to.x, o.door.y + (Land::streetAt(to.x, to.z) - Land::streetAt(o.door.x, o.door.z)), to.z), walk, dt, *c);
            o.stance = DriverStance::Walk;
            break;
        }
        case Outing::Argue: {
            face(o.other && theirs ? theirs->pos : m_f.player);
            const float beat = 2.9f;
            // Their hands talk while the mouth does, and rest while the other one's turn is.
            const bool mine = !o.other || (((int)(o.since / beat)) & 1) == (o.car < o.with ? 0 : 1);
            pose(!mine ? (o.beat & 1 ? DriverStance::Folded : DriverStance::Hips) : d.temper > 0.45f || d.heat > 0.5f ? DriverStance::Shout : DriverStance::Talk);
            if ((int)(o.since / beat) >= o.beat) {
                ++o.beat;
                if (mine) say(d, (int)(o.other ? (o.car < o.with ? DriverOn::Other : DriverOn::OtherBack) : o.about == 2 ? DriverOn::Concern : o.about == 1 ? DriverOn::ToHisFace : o.fault ? DriverOn::Argue : DriverOn::Sorry), o.fault || d.temper > 0.6f ? DriverTone::Loud : DriverTone::Plain, 0.0f, 24.0f);
            }
            if (o.other) {
                const int beats = 3 + (int)(3.0f * std::max(d.temper, bd ? bd->temper : 0.0f));
                if (o.beat > beats || !theirs || theirs->step > Outing::Argue) go(Outing::Papers);
                break;
            }
            if (o.about) {                                   // nothing to settle: three sentences, or until he has gone off the road
                if (o.about == 2) pose(o.since < 1.0f ? DriverStance::Hips : DriverStance::Talk);
                if (o.beat > (o.about == 2 ? 3 : 2 + (int)(3.0f * d.temper)) || him > 4.5f) { o.settled = true; d.heat *= 0.7f; go(Outing::Back); }
                break;
            }
            if (him > 9.0f) { o.refused = true; go(Outing::Photo); break; }                    // turned his back on them
            if (o.since < 1.2f) break;
            m_offer.id = o.car; m_offer.dollars = o.dollars;
            const std::string sum = std::to_string(o.dollars) + " dollars";
            const std::string who = o.kind == DriverKind::Cabbie ? "The cabbie" : "The driver";
            if (o.fault) { m_offer.prompt = who + " wants " + sum + " for the damage"; m_offer.choices = { "Pay " + sum, "Swap papers", "It was your fault" }; }
            else { m_offer.prompt = who + " is sorry and offers " + sum; m_offer.choices = { "Take the " + sum, "Swap papers", "Never mind" }; }
            const int pick_ = m_choice;
            if (pick_ == 0) { finish(o, DriverDeed::Paid, o.fault ? o.dollars : -o.dollars); say(d, (int)DriverOn::PaidWell, DriverTone::Plain, 0.0f, 16.0f); go(Outing::Back); }
            else if (pick_ == 1) go(Outing::Papers);
            else if (pick_ == 2 && !o.fault) { finish(o, DriverDeed::Forgiven, 0); say(d, (int)DriverOn::PaidWell, DriverTone::Kind, 0.0f, 16.0f); go(Outing::Back); }
            else if (pick_ == 2 || o.since > 16.0f) { o.refused = true; say(d, (int)DriverOn::Refused, DriverTone::Loud, 0.0f, 24.0f); go(w.papers > 0.4f || o.hard ? Outing::Photo : Outing::Back); if (o.step == Outing::Back) finish(o, DriverDeed::Refused, 0); }
            if (o.step != Outing::Argue) m_offer = DriverOffer();
            break;
        }
        case Outing::Papers:
            face(o.other && theirs ? theirs->pos : m_f.player);
            pose(DriverStance::Papers);
            if (o.beat != 99) { o.beat = 99; if (!o.other || o.car < o.with) say(d, (int)DriverOn::Papers, DriverTone::Plain, 0.0f, 18.0f); }
            if (o.since > 4.2f || (!o.other && him > 8.0f)) { finish(o, DriverDeed::Papers, 0); go(Outing::Back); }
            break;
        case Outing::Photo:
            face(o.other && b ? b->pos : m_f.player);
            pose(DriverStance::Photo);
            if (o.beat != 98) { o.beat = 98; ++counts.photos; }
            if (o.since > 2.6f) go(d.kind == DriverKind::Kindly || d.kind == DriverKind::Music ? Outing::Back : Outing::Call);
            if (o.step == Outing::Back) finish(o, DriverDeed::Refused, 0);
            break;
        case Outing::Call:
            pose(DriverStance::Call);
            if (o.beat != 97) { o.beat = 97; say(d, (int)DriverOn::CallLaw, DriverTone::Plain, 0.0f, 18.0f); }
            if (o.since > 6.0f) { finish(o, o.hard || w.papers > 0.7f ? DriverDeed::CalledPolice : DriverDeed::Refused, 0); go(Outing::Back); }
            break;
        case Outing::Back:
            if (walkTo(o, o.door, walk, dt, *c)) { go(Outing::In); break; }
            o.stance = DriverStance::Walk;
            if (o.since > 16.0f) go(Outing::In);             // boxed in: the other door will do
            break;
        case Outing::In: {
            face(c->pos);
            pose(DriverStance::Hips);
            if (o.since < 0.6f) break;
            const bool o_about = o.about != 0, errand = o.errand, angry = o.refused && !o.other;
            const Vec3 at = o.pos;
            m_out.erase(m_out.begin() + (long long)n);
            d.papersDone = true;
            if (!errand && d.act == DriverAct::Out) {
                end(d);
                d.honkRest = 1.0f;
                if (!angry && !o_about) say(d, (int)DriverOn::DriveOff, DriverTone::Mutter, 0.0f, 12.0f);
                else if (m_f.driving && lengthXZ(at - m_f.player) < 70.0f && d.roll() < w.follows && m_acts[(int)DriverAct::Tail] < 1) { begin(d, DriverAct::Tail, 25.0f, "it is not over for him"); ++counts.tails; }
            }
            continue;
        }
        }
        m_figures.push_back({ o.car, o.seed, o.kind, o.pos, o.yaw, o.speed, o.travel, o.since, o.stance });
        ++n;
    }
}

} // namespace pm
