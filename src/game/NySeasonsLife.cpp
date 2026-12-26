// The people of the seasons: who is near, who may come and go, what they say. The table
// is in NySeasonsLifeCast.cpp, the shows in ...Ice and ...Night, the player in ...Play.
#include "NySeasonsLifeStage.h"
#include "NySeasonsLifeCars.h"
#include "../world/LandHeight.h"
#include <algorithm>
#include <cmath>

namespace pm {
using namespace seasonlife;
namespace {
constexpr float kGrid = 40.0f, kReach = 78.0f, kSight = 62.0f;
int64_t gridKey(float x, float z) { return ((int64_t)std::floor(x / kGrid) << 32) ^ (int64_t)(uint32_t)(int)std::floor(z / kGrid); }
}

void SeasonScene::clear() {
    people.clear(); things.clear(); pieces.clear(); puffs.clear(); lights.clear(); noise.clear(); bangs.clear(); solids.clear();
}

// ---- the stage -------------------------------------------------------------------------------------------
bool LifeStage::sees(const Vec3& p, float r) const {
    const Vec3  to = p + Vec3(0, .9f + eventland::under(p), 0) - life.m_worldEye;     // relief: up or down the hill, as it is seen
    const float d = length(to);
    if (d > kSight) return false;                            // a figure that far off may be somebody else by now
    if (d < r + 4.0f) return true;
    const float wide = std::acos(clampf(f.cosView, -1, 1)) + std::asin(std::min((r + .4f) / d, 1.0f)) + .06f;
    return wide >= PI || dot(to, f.fwd) > d * std::cos(wide);
}
bool LifeStage::here(uint32_t id, const Vec3& at, bool want, float r) {
    NySeasonsLife::Here& h = life.m_here[id];
    h.seen = life.m_frame;
    if (h.on != want && (life.m_settle || !sees(at, r))) h.on = want;
    return h.on;
}
bool LifeStage::fits(uint32_t id, Vec3& at, float r) {
    NySeasonsLife::Here& h = life.m_here[id];
    h.seen = life.m_frame;
    if (h.fits < 0) {
        const float y = life.m_ground.floor(at.x, at.z, at.y + .45f);
        const Vec3  on(at.x, y, at.z);
        h.fits = std::fabs(y - at.y) < .7f && life.m_ground.free(on, r) && life.m_ground.noPost(on, .35f) ? 1 : 0;
        h.y = y;
    }
    at.y = h.y;
    return h.fits == 1;
}
const std::vector<int>* LifeStage::cell(float x, float z) const {
    const auto it = life.m_grid.find(gridKey(x, z));
    return it == life.m_grid.end() ? nullptr : &it->second;
}
bool LifeStage::paved(const Vec3& p, float inset) const {
    for (const NyBlock* b : life.m_city->allBlocks())
        if (p.x > b->px0 + inset && p.x < b->px1 - inset && p.z > b->pz0 + inset && p.z < b->pz1 - inset) return true;
    return false;
}

SeasonPerson& LifeStage::person(uint32_t id, const Vec3& at, float yaw, SeasonPose pose, FolkAct act) {
    out.people.emplace_back();
    SeasonPerson& p = out.people.back();
    p.id = id;
    p.pose = pose;
    p.body.pos = at; p.body.yaw = yaw; p.body.act = act;
    p.body.seed = mix(id, 71) | 1u;
    p.body.scale = .94f + .10f * unit(id, 72);
    return p;
}
SeasonPerson& LifeStage::child(uint32_t id, const Vec3& at, float yaw, SeasonPose pose, FolkAct act) {
    SeasonPerson& p = person(id, at, yaw, pose, act);
    p.child = true;
    p.body.scale = .62f + .20f * unit(id, 73);
    return p;
}
void LifeStage::walks(SeasonPerson& p, float travel, float speed, bool run) {
    p.body.pose = run ? EventPose::Run : EventPose::Walk;
    p.body.travel = travel; p.body.speed = speed; p.body.settle = 0.0f;
}
void LifeStage::thing(SeasonThing w, const Vec3& at, float yaw, float scale) {
    Mat4 m = matFromQuatPos(Quat::rotY(yaw), at);
    if (scale != 1.0f) for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) m.m[i][j] *= scale;
    out.things.push_back({ w, m });
}
void LifeStage::piece(EventThing w, const Vec3& at, float yaw, float scale) {
    Mat4 m = matFromQuatPos(Quat::rotY(yaw), at);
    if (scale != 1.0f) for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) m.m[i][j] *= scale;
    out.pieces.push_back({ w, m });
}
void LifeStage::puff(const Vec3& at, const Vec3& vel, float size, float alpha, bool wet, float rnd) {
    if (alpha > .004f && close(at, 120.0f)) out.puffs.push_back({ at, vel, size, alpha, wet, rnd });
}
void LifeStage::light(const Vec3& at, const Vec3& col, float power, float range) {
    EventLight e;
    e.pos = at; e.color = col; e.power = power; e.range = range;
    out.lights.push_back(e);
}
void LifeStage::noise(CityVoiceKind k, const Vec3& at, float gain, uint32_t id, int variant) {
    if (gain > .01f && close(at, 120.0f)) out.noise.push_back({ k, variant, at, gain, id });
}
void LifeStage::rope(const Vec3& a, const Vec3& b) {
    const float d = length(b - a);
    if (d < .05f) return;
    const Vec3 z = (b - a) / d, x = normalizeSafe(cross(Vec3(0, 1, 0), z), Vec3(1, 0, 0));
    Mat4 m = matFromQuatPos(quatFromBasis(x, cross(z, x), z), a);
    for (int j = 0; j < 3; ++j) m.m[2][j] *= d;
    out.things.push_back({ SeasonThing::SledRope, m });
}
void LifeStage::drift(SeasonThing w, const Vec3& foot, float spread, float high, int n, float speed, uint32_t seed) {
    for (int i = 0; i < n; ++i) {
        const uint32_t h = mix(seed, 300u + (uint32_t)i);
        const float    life_ = high / speed, u = clock(life_, unit(h, 1)), a = TWO_PI * unit(h, 2) + 1.1f * std::sin(TWO_PI * (2 * u + unit(h, 3)));
        const float    r = spread * std::sqrt(unit(h, 4)) + .35f * std::sin(9 * u);
        const Mat4 m = matFromQuatPos(Quat::rotY(6 * u + 6 * unit(h, 5)) * Quat::rotX(3 * u),
                                      foot + Vec3(r * std::cos(a), high * (1 - u) + .04f, r * std::sin(a)));
        out.things.push_back({ w, m });
    }
}
void LifeStage::ring(const SeasonSquare& q, float out_, int n, uint32_t id, bool want, uint8_t talk, const SeasonThing* hats, int nhats,
                     SeasonPose pose) {
    const Rounded way{ q.hx + out_, q.hz + out_, std::min(2.5f, q.hz) };
    for (int i = 0; i < n; ++i) {
        const uint32_t h = mix(id, (uint32_t)i);
        Vec3  l;
        float yaw;
        way.at(way.length() * ((float)i + .35f * both(h, 1)) / (float)n, l, yaw);
        l = l * (1.0f + .10f * unit(h, 2) * (float)(i & 1));
        Vec3 at = q.p(l.x, 0, l.z);
        if (!here(h, at, want) || !fits(h, at)) continue;
        const Vec3 to = q.at - at;
        const bool kid = unit(h, 3) < .22f;
        SeasonPerson& p =
            kid ? child(h, at, std::atan2(to.x, to.z) + .3f * both(h, 4), pose) : person(h, at, std::atan2(to.x, to.z) + .3f * both(h, 4), pose);
        static const FolkAct doing[6] = { FolkAct::Gaze, FolkAct::Clap, FolkAct::Photo, FolkAct::Stand, FolkAct::ArmsFolded, FolkAct::Clap };
        p.body.act = kid ? FolkAct::Clap : doing[mix(h, 5) % 6u];
        p.talk = talk;
        if (nhats && unit(h, 6) < .6f) p.hat = hats[mix(h, 7) % (uint32_t)nhats];
    }
}

void Rounded::at(float s, Vec3& p, float& yaw) const {
    const float a = 2.0f * (hx - r), b = 2.0f * (hz - r), c = HALF_PI * r, len[4] = { b, a, b, a };
    s = s - length() * std::floor(s / length());
    // Up the right side, back along the top, down the left, and home: a quarter circle after each.
    static const Vec3 dir[4] = { { 0, 0, 1 }, { -1, 0, 0 }, { 0, 0, -1 }, { 1, 0, 0 } },
                      side[4] = { { 1, 0, 0 }, { 0, 0, 1 }, { -1, 0, 0 }, { 0, 0, -1 } };
    for (int i = 0; i < 4; ++i) {
        const float half = .5f * len[i], off = i & 1 ? hz : hx;
        if (s < len[i]) { p = side[i] * off + dir[i] * (s - half); yaw = std::atan2(dir[i].x, dir[i].z); return; }
        s -= len[i];
        if (s < c) {
            const float q = s / r;
            const Vec3  mid = side[i] * (off - r) + dir[i] * half, d = dir[i] * std::cos(q) - side[i] * std::sin(q);
            p = mid + side[i] * (r * std::cos(q)) + dir[i] * (r * std::sin(q));
            yaw = std::atan2(d.x, d.z);
            return;
        }
        s -= c;
    }
    p = Vec3(hx, 0, -hz + r); yaw = 0;
}

// ---- once ------------------------------------------------------------------------------------------------------
void NySeasonsLife::init(const NySeasons& s, const NewYork& city, const RoadNet& net, const StandTops& tops, const NyDetail* detail, uint32_t seed) {
    m_ground.init(city, net, tops, detail);
    m_city = &city;
    m_seed = seed;
    m_squares = s.squares();
    m_grid.clear(); m_actors.clear(); m_singers.clear(); m_here.clear();
    const std::vector<SeasonPlace>& all = s.places();
    int trees = 0, lights = 0;
    for (size_t i = 0; i < all.size(); ++i) {
        const SeasonPlace& p = all[i];
        if (!rowsOf(p.item).empty() || p.item == SeasonItem::CrownLeaves || p.item == SeasonItem::SledTrack || p.item == SeasonItem::FirLot)
            m_grid[gridKey(p.pos.x, p.pos.z)].push_back((int)i);
        if (p.item == SeasonItem::SingersSteps) m_singers.push_back((int)i);
        if (p.item == SeasonItem::GreatTree && trees < 2) m_tree[trees++] = (int)i;
        if (p.item == SeasonItem::GreatLights && lights < 2) m_lights[lights++] = (int)i;
    }
    // A square's tree is the one that stands at its head.
    for (int q = 0; q < 2; ++q) {
        const SeasonSquare& k = m_squares.rink[q];
        auto nearer = [&](int (&v)[2]) {
            if (q == 0 && v[0] >= 0 && v[1] >= 0 && length(all[(size_t)v[1]].pos - k.at) < length(all[(size_t)v[0]].pos - k.at))
                std::swap(v[0], v[1]);
        };
        nearer(m_tree); nearer(m_lights);
        m_switch[q] = k.p(-k.hx * .62f, 0, k.hz + 2.1f);
        if (k.good) m_ground.settle(m_switch[q], .4f, 3.0f);
    }
    rounds(s);
}

// Children go from door to door along one side of a street: chains of stoops with a
// pumpkin on them, a dozen metres apart at the most.
void NySeasonsLife::rounds(const NySeasons& s) {
    m_rounds.clear();
    const std::vector<SeasonPlace>& all = s.places();
    std::vector<int> doors;
    for (size_t i = 0; i < all.size(); ++i) if (all[i].item == SeasonItem::StoopPumpkins) doors.push_back((int)i);
    auto line = [&](int i) {
        const SeasonPlace& p = all[(size_t)i];
        return (int)std::lround(dot(p.pos, p.fwd()) * 2.0f) * 8 + (int)std::lround(p.yaw / HALF_PI + 4.0f) % 4;
    };
    auto along = [&](int i) { const SeasonPlace& p = all[(size_t)i]; return dot(p.pos, p.right()); };
    std::sort(doors.begin(), doors.end(), [&](int a, int b) { const int x = line(a), y = line(b); return x != y ? x < y : along(a) < along(b); });
    Round r;
    auto close_ = [&] {
        if (r.doors.size() >= 2) { r.seed = mix((uint32_t)r.doors[0], 881); m_rounds.push_back(r); }
        r = Round{};
    };
    for (int d : doors) {
        const SeasonPlace& p = all[(size_t)d];
        Vec3 at = p.p(0, 0, 3.0f);
        if (!m_ground.free(at, .5f)) { close_(); continue; }
        if (!r.doors.empty() &&
            (line(d) != line(r.doors.back()) || length(at - r.at.back()) > 26.0f || !m_ground.line(r.at.back(), at, .45f) || r.doors.size() >= 5))
            close_();
        r.doors.push_back(d); r.at.push_back(at); r.yaw.push_back(p.yaw + PI);
    }
    close_();
}

// ---- twice a second: who there could be near ------------------------------------------------------------------------
void NySeasonsLife::gather(const NySeasons& s, const SeasonLifeFeed& f) {
    m_actors.clear();
    const std::vector<SeasonPlace>& all = s.places();
    LifeStage st(*this, s, f);
    for (float x = f.eye.x - kReach; x < f.eye.x + kReach + kGrid; x += kGrid)
        for (float z = f.eye.z - kReach; z < f.eye.z + kReach + kGrid; z += kGrid) {
            const auto cell = m_grid.find(gridKey(x, z));
            if (cell == m_grid.end()) continue;
            for (int i : cell->second) {
                const SeasonPlace& p = all[(size_t)i];
                if (lengthXZ(p.pos - f.eye) > kReach) continue;
                const std::vector<int>& mine = rowsOf(p.item);
                if (mine.empty()) continue;
                const bool up = s.isUp(i) && (p.item != SeasonItem::CarSnow || (cars && cars->stands(p.seed)));
                for (int r : mine) {
                    const Row& w = rows()[(size_t)r];
                    const uint32_t id = mix((uint32_t)i * 160u + (uint32_t)r, m_seed) | 1u;
                    // The thing gone, or another day's throw of the dice: whoever is in sight still stays till he looks away.
                    Actor a;
                    a.stays = up && unit(id, 400u + (uint32_t)m_day) <= w.share;
                    if (!a.stays) {
                        const auto was = m_here.find(id);
                        if (was == m_here.end() || !was->second.on) continue;
                    }
                    a.place = i;
                    a.row = r;
                    a.id = id;
                    a.at = p.p(w.bits & ByWidth ? w.x * p.size.x : w.x, 0, w.z);
                    a.yaw = p.yaw + w.yaw;
                    // Once for all: is there a floor, and room on it? What belongs to the thing itself needs no asking.
                    Here& h = m_here[id];
                    h.seen = m_frame;
                    if (h.fits < 0) {
                        const Vec3 mid = w.bits & Runs ? p.pos : a.at;
                        const float y = m_ground.floor(mid.x, mid.z, p.pos.y + .45f);
                        bool ok = y > p.pos.y - .7f && y < p.pos.y + .5f;
                        if (ok && (w.bits & Shelf)) ok = !m_ground.blocked(Vec3(mid.x, y + .9f, mid.z));
                        else if (ok)
                            ok = m_ground.free(Vec3(mid.x, y, mid.z), .27f) && m_ground.noPost(mid, .30f) && (p.pos.y > 2.0f || st.paved(mid));
                        if (ok && (w.bits & Runs))
                            for (int k = 0; k < 8 && ok; ++k) {
                                const Vec3 c = p.p(w.x * std::sin(.785f * (float)k), 0, w.z * std::cos(.785f * (float)k));
                                ok = m_ground.free(c, .3f) && m_ground.noPost(c, .3f) && st.paved(c, .3f);
                            }
                        h.fits = ok ? 1 : 0;
                    }
                    if (h.fits != 1) continue;
                    const float y = m_ground.floor(a.at.x, a.at.z, p.pos.y + .45f);
                    a.at.y = y > p.pos.y - .7f && y < p.pos.y + .5f ? y : p.pos.y;
                    m_actors.push_back(a);
                }
            }
        }
    // Two lines of two things may want the same square foot: the first has it.
    // And where the singers' listeners stand nobody waits for a bun.
    std::vector<char> out(m_actors.size(), 0);
    for (size_t i = 0; i < m_actors.size(); ++i) for (size_t j = 0; j < m_actors.size(); ++j)
        if (m_actors[i].place != m_actors[j].place && m_actors[j].id < m_actors[i].id && lengthSq(m_actors[i].at - m_actors[j].at) < .36f) out[i] = 1;
    for (int k : m_singers) {
        const SeasonPlace& p = all[(size_t)k];
        if (lengthXZ(p.pos - f.eye) > kReach + 6.0f) continue;
        for (size_t i = 0; i < m_actors.size(); ++i) {
            const Vec3 l = m_actors[i].at - p.pos;
            if (std::fabs(dot(l, p.right())) < 3.4f && dot(l, p.fwd()) > .4f && dot(l, p.fwd()) < 4.5f) out[i] = 1;
        }
    }
    // Along the boards of a rink they stand elbow to elbow already.
    for (const SeasonSquare& q : m_squares.rink) if (q.good) for (size_t i = 0; i < m_actors.size(); ++i) {
        if (all[(size_t)m_actors[i].place].set != SeasonSet::Holiday) continue;
        const Vec3 d = m_actors[i].at - q.at, l(dot(d, q.p(1, 0, 0) - q.at), 0, dot(d, q.p(0, 0, 1) - q.at));
        if (std::fabs(l.x) < q.hx + 1.15f && std::fabs(l.z) < q.hz + 1.15f) out[i] = 1;
    }
    size_t n = 0;
    for (size_t i = 0; i < m_actors.size(); ++i) if (!out[i]) m_actors[n++] = m_actors[i];
    m_actors.resize(n);
}

float NySeasonsLife::ballHeight(int day, float hour) const {
    const int y = seasonYearDay(day);
    if (seasonShare(SeasonSet::YearEnd, day) <= 0.0f) return -1.0f;
    // Up in the evening, down in the last half hour of the year, and there it stays.
    if (y == 363) return 2.6f;
    if (y != 364) return 2.6f;
    if (hour < 17.0f) return 2.6f;
    if (hour < 18.0f) return lerpf(2.6f, 14.2f, smoothstep01(hour - 17.0f));
    if (hour < 23.5f) return 14.2f;
    return lerpf(14.2f, 2.6f, saturate((hour - 23.5f) * 2.0f));
}

// ---- every frame ---------------------------------------------------------------------------------------------------------
void NySeasonsLife::update(NySeasons& s, const SeasonLifeFeed& world, float dt) {
    ++m_frame;
    m_scene.clear();
    if (!m_city) return;
    // relief: all of it is played on the flat plan the seasons were laid out on; raise() puts it on the hill.
    SeasonLifeFeed f = world;
    for (Vec3* p : { &f.eye, &f.player, &f.home }) p->y -= Land::floorAt(p->x, p->z);
    m_worldEye = world.eye;
    const float jump = std::fabs(f.hour + 24.0f * (float)(f.day - m_day) - m_hour);
    m_settle = m_day < -999999 || jump > .75f || length(f.eye - m_eye) > 60.0f;
    if (m_day != f.day) m_asked.clear();
    m_day = f.day; m_hour = f.hour; m_eye = f.eye;
    m_gathered += dt;
    if (m_settle || m_gathered > .5f) { m_gathered = 0.0f; gather(s, f); }
    LifeStage st(*this, s, f);

    for (const Actor& a : m_actors) {
        const Row&         w = rows()[(size_t)a.row];
        const SeasonPlace& p = s.places()[(size_t)a.place];
        const bool         wet = f.rain > .35f && p.set != SeasonSet::Snow && !(w.bits & Shelf);
        const bool         shut = w.at == SeasonItem::VoteSign && st.yday != 308;           // the day itself
        Vec3  at = a.at;
        float yaw = a.yaw;
        if (!st.here(a.id, w.bits & Runs ? p.pos : at, a.stays && st.between(w.from, w.to) && !wet && !shut, w.bits & Runs ? 3.0f : 1.2f)) continue;
        SeasonPerson* q;
        if (w.bits & Runs) {                                 // round and round
            const float r = .5f * (w.x + w.z), speed = 2.5f + .5f * unit(a.id, 2), s_ = (float)std::fmod(f.seconds * speed, 4000.0 * TWO_PI * r),
                        u = s_ / r + 6 * unit(a.id, 3);
            at = p.p(w.x * std::sin(u), 0, w.z * std::cos(u));
            at.y = a.at.y;
            const Vec3 d = p.right() * (w.x * std::cos(u)) - p.fwd() * (w.z * std::sin(u));
            yaw = std::atan2(d.x, d.z);
            q = &(w.bits & Kid ? st.child(a.id, at, yaw) : st.person(a.id, at, yaw));
            LifeStage::walks(*q, s_, speed, true);
        } else {
            q = &(w.bits & Kid ? st.child(a.id, at, yaw + .12f * both(a.id, 4), w.pose, w.act)
                               : st.person(a.id, at, yaw + .12f * both(a.id, 4), w.pose, w.act));
            if (folkSits(w.act))
                q->body.fit.seat = w.at == SeasonItem::DeckChairs                                  ? .36f
                                   : w.at == SeasonItem::SkateHut || w.at == SeasonItem::LongTable ? .46f
                                                                                                   : .45f;
            if (w.at == SeasonItem::LongTable || w.at == SeasonItem::CafeParasol) q->body.fit.table = .75f;
        }
        if (w.at == SeasonItem::IceVan && (w.bits & Shelf)) q->body.pos.y += .50f;        // the floor of the van
        q->hand = w.hand;
        q->talk = (uint8_t)p.set;
        if (w.hat != SeasonThing::Count && (w.hat > SeasonThing::Antlers || unit(a.id, 5) < .7f)) q->hat = w.hat;
        if (w.pose == SeasonPose::Pat) q->aim = Vec3(0, .55f + .35f * unit(a.id, 6), .55f);
        if (w.pose == SeasonPose::Point || w.pose == SeasonPose::Squirt) q->aim = Vec3(.1f, 1.2f, 2.0f);
        if (w.pose == SeasonPose::Throw || w.pose == SeasonPose::Scoop) q->k = std::min(1.0f, 3.2f * st.clock(4.2, unit(a.id, 7)));
        // The ball that has been thrown flies on to where the others stand.
        if (w.pose == SeasonPose::Throw) {
            const float c = st.clock(4.2, unit(a.id, 7)) * 4.2f, fly = (c - .97f) / .8f;
            if (fly > 0 && fly < 1) {
                const Vec3 d(std::sin(yaw), 0, std::cos(yaw)), from = at + Vec3(0, 1.62f * q->body.scale, 0) + d * .4f,
                                                               to = at + d * (6.4f + both(a.id, 8)) + Vec3(d.z, 0, -d.x) * both(a.id, 9);
                st.piece(EventThing::Snowball, lerp(from, to + Vec3(0, .3f, 0), fly) + Vec3(0, 3.4f * fly * (1 - fly), 0));
            }
        }
        if (q->dress == SeasonDress::ByWeather && p.set == SeasonSet::Snow) q->dress = SeasonDress::Thick;
        if (p.set == SeasonSet::Harbour) q->dress = SeasonDress::Light;
        if (w.hand == SeasonThing::Sparkler) st.light(at + Vec3(0, 1.4f, 0), Vec3(1, .75f, .35f), 2.0f + st.clock(.13, unit(a.id, 3)), 5.0f);
        if (w.hand == SeasonThing::SaltCart) {
            q->hand = SeasonThing::Count;
            st.thing(SeasonThing::SaltCart, at + Vec3(std::sin(yaw), 0, std::cos(yaw)) * .95f, yaw);
        }
    }

    // ---- the shows, wherever they are near ----
    const bool rinkUp[2] = { m_tree[0] >= 0 && s.isUp(m_tree[0]), m_tree[1] >= 0 && s.isUp(m_tree[1]) };
    for (int q = 0; q < 2; ++q) if (m_squares.rink[q].good && rinkUp[q] && st.close(m_squares.rink[q].at, 130.0f)) {
        ice(st, m_squares.rink[q], q, !st.between(10.0f, 23.0f));
        lighting(st, m_squares.rink[q], q, m_litSquare == q ? m_count : -1.0f, m_litSquare == q ? m_lit : 1e9f, m_switch[q]);
    }
    carols(st);
    if (m_squares.mast.good) lastNight(st, ballHeight(f.day, f.hour));
    if (m_squares.lunar.good && seasonShare(SeasonSet::Lunar, f.day) > 0) dragon(st, m_ride.on && m_ride.body.pose == SeasonPose::Pole);
    procession(st);
    crews(st);
    weatherPlay(st);

    // ---- from door to door ----
    if (seasonShare(SeasonSet::Pumpkins, f.day) >= 1.0f && st.yday >= 302) for (const Round& r : m_rounds) {
        const float far_ = lengthXZ(r.at[0] - f.eye);
        if (far_ > 130.0f) continue;
        const int   n = (int)r.doors.size();
        const float walk = 1.05f, stand = 11.0f;
        // There and back again: at each door a while, between them a walk.
        std::vector<float> until;
        float all = 0;
        for (int i = 0; i < 2 * (n - 1); ++i) {
            const int a = i < n ? i : 2 * (n - 1) - i, b = i + 1 < n ? i + 1 : 2 * (n - 1) - i - 1;
            all += stand + length(r.at[(size_t)b] - r.at[(size_t)a]) / walk;
            until.push_back(all);
        }
        const float t = st.clock(all, unit(r.seed, 1)) * all;
        int leg = 0;
        while (leg + 1 < (int)until.size() && t > until[(size_t)leg]) ++leg;
        const int   a = leg < n ? leg : 2 * (n - 1) - leg, b = leg + 1 < n ? leg + 1 : 2 * (n - 1) - leg - 1;
        const float in = t - (leg ? until[(size_t)leg - 1] : 0.0f), d = length(r.at[(size_t)b] - r.at[(size_t)a]),
                    gone = clampf((in - stand) * walk, 0, d);
        const Vec3  dir = (r.at[(size_t)b] - r.at[(size_t)a]) / std::max(d, .01f), mid = r.at[(size_t)a] + dir * gone;
        const bool  standing = in < stand;
        // A step or two to turn round in, before the door and away from it.
        const int   back = leg ? leg - 1 : 2 * (n - 1) - 1, from = back < n ? back : 2 * (n - 1) - back;
        const Vec3  came = r.at[(size_t)a] - r.at[(size_t)from];
        const float door = r.yaw[(size_t)a], go = std::atan2(dir.x, dir.z), was = std::atan2(came.x, came.z);
        auto turn = [](float x, float y, float k) { return x + std::remainder(y - x, TWO_PI) * smoothstep01(k); };
        const bool  turning = in < 1.6f || (standing && in > stand - 1.6f);
        const float face = !standing ? go : in < 1.6f ? turn(was, door, in / 1.6f) : turn(door, go, (in - stand + 1.6f) / 1.6f);
        const Vec3  fw(std::sin(face), 0, std::cos(face)), rt(fw.z, 0, -fw.x);
        static const SeasonThing hats[8] = { SeasonThing::WitchHat,    SeasonThing::PumpkinHead, SeasonThing::SkullFace, SeasonThing::PirateHat,
                                             SeasonThing::SpaceHelmet, SeasonThing::SharkHood,   SeasonThing::FoxFace,   SeasonThing::CatEars };
        static const SeasonThing cloaks[8] = { SeasonThing::Cape,     SeasonThing::Count, SeasonThing::Bones, SeasonThing::Count,
                                               SeasonThing::RobotBox, SeasonThing::Count, SeasonThing::Count, SeasonThing::Wings };
        const int kids = 3 + (int)(r.seed % 3u);
        for (int i = 0; i <= kids; ++i) {
            const uint32_t id = mix(r.seed, 20u + (uint32_t)i);
            const bool     adult = i == kids;
            const Vec3     off = adult ? rt * .9f - fw * 1.0f : rt * (.62f * ((float)(i % 3) - 1.0f)) - fw * (.62f * (float)(i / 3));
            const Vec3     at = mid + off;
            if (!st.here(id, at, st.between(16.5f, 21.5f) && f.rain < .35f)) continue;
            SeasonPerson& p = adult ? st.person(id, at, face, SeasonPose::HoldUp)
                                    : st.child(id, at, face, standing && !turning && i == 1 ? SeasonPose::Knock : SeasonPose::HoldLow);
            p.talk = (uint8_t)SeasonSet::Pumpkins;
            if (!standing || turning) LifeStage::walks(p, gone + (turning ? .8f * in : .8f * stand) + 40.0f * unit(id, 2), turning ? .7f : walk);
            if (adult) { p.hand = SeasonThing::HandLantern; continue; }
            p.hand = p.pose == SeasonPose::Knock ? SeasonThing::Count : SeasonThing::PumpkinPail;
            if (p.pose == SeasonPose::Knock) p.other = SeasonThing::PumpkinPail;
            const uint32_t look = mix(id, 6) % 9u;
            if (look == 8) p.cloak = SeasonThing::GhostSheet;
            else { p.hat = hats[look]; p.cloak = cloaks[look]; }
        }
    }
    // Whoever opens: on the top step, with a bowl.
    for (const Round& r : m_rounds) for (size_t i = 0; i < r.doors.size(); ++i) {
        if (seasonShare(SeasonSet::Pumpkins, f.day) < 1.0f || st.yday < 302 || lengthXZ(r.at[i] - f.eye) > 70.0f) continue;
        const SeasonPlace& p = s.places()[(size_t)r.doors[i]];
        const uint32_t     id = mix(r.seed, 60u + (uint32_t)i);
        Vec3 at = p.p(.0f, 0, .62f);
        at.y = m_ground.floor(at.x, at.z, 1.6f);
        if (at.y < -.5f || unit(id, 1) > .8f || !st.here(id, at, st.between(16.8f, 21.8f))) continue;
        SeasonPerson& q = st.person(id, at, p.yaw, SeasonPose::HoldBoth);
        q.hand = SeasonThing::CandyBowl;
        q.talk = (uint8_t)SeasonSet::Pumpkins;
        if (unit(id, 2) < .5f) q.hat = SeasonThing::WitchHat;
        st.light(at + Vec3(0, 2.1f, 0) + p.fwd() * .3f, Vec3(1, .70f, .38f), 1.6f, 6.0f);
    }

    play(s, st, dt);
    raise();
    talk(f, dt);
    m_settle = false;
    if ((m_frame & 1023u) == 0)
        for (auto it = m_here.begin(); it != m_here.end();) it = m_frame - it->second.seen > 900u ? m_here.erase(it) : std::next(it);
}

void NySeasonsLife::raise() {
    m_shown = m_ride;
    if (!Land::street) return;
    // By what is underfoot, as he was put down on the plan: who only takes a pose does not move by a hair.
    for (Vec3* p : { &m_shown.pos, &m_shown.body.body.pos }) p->y += Land::floorAt(p->x, p->z);
    for (SeasonPerson& p : m_scene.people) eventland::lift(p.body);
    for (SeasonPieceAt& p : m_scene.things) { if (p.what == SeasonThing::SledRope) eventland::liftSpan(p.at); else eventland::lift(p.at); }
    for (EventPiece& p : m_scene.pieces) { if (eventland::spans(p.what)) eventland::liftSpan(p.at); else eventland::lift(p.at); }
    for (EventPuff& p : m_scene.puffs) eventland::lift(p.pos);
    for (EventLight& p : m_scene.lights) eventland::lift(p.pos);
    for (EventNoise& p : m_scene.noise) eventland::lift(p.pos);
    for (EventBang& p : m_scene.bangs) eventland::lift(p.pos);
    for (EventSolid& p : m_scene.solids) eventland::lift(p);
}

void NySeasonsLife::talk(const SeasonLifeFeed& f, float dt) {
    for (size_t i = 0; i < m_speech.size();) { if ((m_speech[i].left -= dt) <= 0) { m_speech[i] = m_speech.back(); m_speech.pop_back(); } else ++i; }
    m_quiet -= dt;
    if (m_quiet > 0 || !m_speech.empty()) return;
    const SeasonPerson* who = nullptr;
    float best = 5.0f;
    for (const SeasonPerson& p : m_scene.people) {
        const float d = lengthXZ(p.body.pos - f.player);
        if (p.talk < kSeasonSets && d < best && p.id != m_said) {
            best = d;
            who = &p;
        }
    }
    if (!who) return;
    m_said = who->id;
    const char* s = line(who->talk, mix(who->id, (uint32_t)(f.seconds / 7.0)));
    m_speech.push_back({ s, who->body.pos + Vec3(0, 1.95f * who->body.scale, 0), 2.2f + .055f * (float)std::char_traits<char>::length(s) });
    m_quiet = 7.0f;
}

} // namespace pm
