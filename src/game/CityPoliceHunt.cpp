// A word with him, and what comes of it when he runs. See CityPoliceWorks.h.
//
// They do not know where he goes, only where they saw him go. The first runs after him,
// the second a little to the side; a third goes round the block; the rest stand where he
// would come out. A man who runs straight on is faster than they are and loses to their
// number; a man who turns corners, goes in somewhere or walks among others gets away.
#include "CityPoliceWorks.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
constexpr int   kWant[6] = { 0, 2, 4, 5, 7, 11 };          // officers for each star
constexpr float kSeenLately = 2.5f;                        // so long after the last sight they still run the right way
constexpr float kReach = 1.15f;                            // an arm
}

int PoliceWorks::hunters() const {
    int n = 0;
    for (const PoliceMan& m : men) n += m.here && m.part != PolicePart::None && m.part != PolicePart::Word && m.health > 0.0f;
    return n;
}
float PoliceWorks::runs(const PoliceMan& m) const {
    if (m.mounted) return 7.2f;
    float v = m.breath > .02f ? lerpf(4.9f, 5.65f, saturate(m.breath * 2.5f)) : 4.3f;
    v *= m.temper == PoliceTemper::Keen ? 1.04f : m.temper == PoliceTemper::Tired ? .95f : 1.0f;
    if (m.role == PoliceRole::Guard) v *= .95f;
    return v * (tuning ? tuning->legs : 1.0f) * (1.0f - .12f * saturate(feed.snow));
}

// ---- a word ----------------------------------------------------------------------------------------------
void PoliceWorks::wordStep() {
    if (stance != PoliceStance::Word) return;
    if (!valid(wordMan) || !man(wordMan).up()) { stance = PoliceStance::Calm; options.clear(); wordMan = -1; return; }
    PoliceMan& m = man(wordMan);
    wordClock += kDt;
    const float away = lengthXZ(you - m.pos), fast = lengthXZ(youVel);
    auto part = [&]() { options.clear(); m.part = PolicePart::None; stance = PoliceStance::Calm; wordMan = -1; m.does = PoliceDo::Nothing; release(m); };
    auto runsOff = [&]() {
        const int id = wordMan;
        options.clear(); m.part = PolicePart::Chase; m.knows = true; wordMan = -1; stance = PoliceStance::Calm;
        file.add(PoliceAct::Flight, 1.0f);
        look.learn(lookOf(std::min(away, 20.0f), feed.driving));
        last = you; lastVel = youVel;
        begin(std::max(2, file.grade()), you);
        say(id, PoliceSay::ChaseOn);
    };
    if (feed.armed) {
        // A weapon in the hand changes the talk.
        if ((armedFor += kDt) > 5.5f && wordStage < 9) { act(PoliceAct::Brandish, you, 1.0f); runsOff(); return; }
        if (armedFor < kDt * 1.5f) { say(m.id, PoliceSay::PocketGun); gesture(m.id, PoliceDo::Halt, 3.0f); options.clear(); }
        m.face = PoliceMan::kYou; if (m.going) halt(m.id);
        m.face = PoliceMan::kYou;
        return;
    }
    if (armedFor > 0.0f) { armedFor = 0.0f; wordClock = 0.0f; if (wordStage == 1) wordStage = 0; }
    switch (wordStage) {
    case 0: {
        if (wordClock < kDt * 1.5f || (wordClock > 7.0f && wordClock < 7.0f + kDt * 1.5f)) say(m.id, feed.driving ? PoliceSay::WordCar : wordClock > 5.0f ? PoliceSay::WordStopAgain : PoliceSay::WordStop);
        const float stop = feed.driving ? 2.7f : 1.9f;
        if (away > stop) follow(m, you, away > 14.0f ? 3.6f : 2.3f, stop * .85f); else { if (m.going) halt(m.id); m.face = PoliceMan::kYou; }
        // He who goes on walking has not heard; he who runs has.
        const bool goes = feed.driving ? feed.carSpeed > 3.0f : fast > 2.6f;
        if (goes && wordClock > 1.6f && away > 5.0f) wordAway += kDt; else wordAway = std::max(0.0f, wordAway - .4f * kDt);
        if (wordAway > (feed.driving ? 6.0f : 2.8f) || away > 55.0f) { if (m.seeing || away < 30.0f) { runsOff(); return; } part(); return; }
        if (wordClock > 40.0f) { part(); return; }
        if (away < stop + .8f && fast < 1.2f && ground.shown(m.eye(), you) > 0.0f) {
            wordStage = 1; wordClock = 0.0f; halt(m.id); m.face = PoliceMan::kYou; say(m.id, PoliceSay::WordWhat);
            options = { "Say you're sorry", "Argue", "Offer him fifty dollars" };
        }
        break;
    }
    case 1: {
        m.face = PoliceMan::kYou;
        if (away > 5.0f) { if (fast > 2.6f || away > 12.0f) { runsOff(); return; } wordStage = 0; wordClock = 0.5f; options.clear(); return; }
        const int c = choice >= 0 ? choice : wordClock > 14.0f ? 0 : -1;
        if (c < 0 || c > 2) break;
        options.clear(); wordClock = 0.0f;
        if (c == 2) {
            sayYou("Maybe fifty dollars would clear this up?");
            wordStage = 5;
        } else {
            sayYou(c == 0 ? "Sorry, officer. It won't happen again." : "Haven't you got anything better to do?");
            // How likely he is to let it go.
            static const float mild[kPoliceTempers] = { .85f, .75f, .65f, .12f, .5f, .45f };
            float p = mild[(int)m.temper] - .30f * (float)std::min(file.warnings, 4) - .25f * (float)std::min(file.arrests, 3);
            if (c == 1) p *= m.temper == PoliceTemper::Funny ? .8f : .3f;
            if (policeAct(wordAct).weight >= .3f) p *= .6f;
            wordStage = rnd() < p ? 2 : 3;
            answer_ = c;
        }
        break;
    }
    case 2: case 3: {
        // First what he thinks of the answer, then what comes of it.
        if (wordClock > 1.4f && wordClock < 1.4f + kDt * 1.5f) say(m.id, answer_ == 1 ? PoliceSay::BackTalk : PoliceSay::Excuse);
        if (wordStage == 3 && wordClock > 1.5f) { m.does = PoliceDo::Pad; }
        if (wordClock > 4.8f) {
            if (wordStage == 2) { say(m.id, file.warnings > 1 ? PoliceSay::WarnLast : PoliceSay::Warn); ++file.warnings; }
            else {
                paidOff = std::max(25, (int)std::lround((float)file.fine() * (answer_ == 1 ? 1.25f : 1.0f) / 5.0f) * 5);
                say(m.id, PoliceSay::Fine);
                ++file.fines;
                const int have = std::min(feed.cash, paidOff);
                if (have > 0) order(PoliceOrder::Pay, (float)have);
                file.owed += paidOff - have;
                tell("Fined $" + std::to_string(paidOff) + (have < paidOff ? ", and $" + std::to_string(paidOff - have) + " of it still owed" : "") + ".");
            }
            const bool broke = wordStage == 3 && feed.cash < paidOff;
            file.clear(); look = PoliceLook();
            wordStage = broke ? 6 : 4; wordClock = 0.0f;
        }
        break;
    }
    case 4: case 6:
        m.face = PoliceMan::kYou;
        if (wordClock > 3.4f && wordClock < 3.4f + kDt * 1.5f) { m.does = PoliceDo::Nothing; say(m.id, wordStage == 6 ? PoliceSay::FineBroke : PoliceSay::WordBye); }
        if (wordClock > 5.5f || away > 9.0f) part();
        break;
    case 5:
        if (wordClock > 1.8f && wordClock < 1.8f + kDt * 1.5f) { say(m.id, PoliceSay::BribeNo); file.add(PoliceAct::Bribe, 1.0f); m.does = PoliceDo::Point; m.aim = you + Vec3(0, 1.2f, 0); m.aims = true; }
        // Whoever turns round now is led away; whoever runs is run after.
        if (away > 6.0f) { runsOff(); return; }
        if (wordClock > 5.0f) { options.clear(); m.aims = false; arrest(m.id); }
        break;
    }
}

// ---- the hunt ----------------------------------------------------------------------------------------------
void PoliceWorks::begin(int level_, const Vec3& at) {
    if (stance >= PoliceStance::Cuffs) return;
    if (stance == PoliceStance::Word) { options.clear(); if (valid(wordMan)) man(wordMan).part = PolicePart::Chase; wordMan = -1; }
    const bool fresh = stance != PoliceStance::Hunt && stance != PoliceStance::Search;
    level = std::max(fresh ? 0 : level, level_);
    if (!fresh) return;
    last = at;
    stance = PoliceStance::Search;
    hunt = searchFor = 0.0f; blind = 3.0f; thinkIn = 0.0f; cry = 0.0f; grip = 0.0f; gripMan = -1; coldFor = 0.0f;
    reinforceIn = 6.0f; rideIn = 1.0f; stunIn = 0.0f; stunMan = -1;
    for (const PoliceMan& m : men) if (m.up() && m.knows && m.seeing) { stance = PoliceStance::Hunt; blind = 0.0f; last = you; lastVel = youVel; }
    // Whoever is near leaves what he is at: the nearer, the likelier.
    for (PoliceMan& m : men) {
        if (!m.up() || !policeOfficer(m.role) || m.part != PolicePart::None || m.role == PoliceRole::Guard) continue;
        const float away = lengthXZ(m.pos - at);
        if (away > 130.0f || hunters() >= std::min(kWant[level] + 1, tuning->most)) continue;
        leaveScene(m.id);
        m.part = PolicePart::Comb; m.clock = 0.0f; m.leaving = false; m.breath = 1.0f;
    }
    guessBegin();
    for (const PoliceMan& m : men) if (m.here && m.part != PolicePart::None) { onAir(stance == PoliceStance::Hunt ? PoliceSay::AirSee : PoliceSay::AirAnswer, m.id, at, lastVel); break; }
}
void PoliceWorks::release(PoliceMan& m) {
    m.part = PolicePart::None; m.does = PoliceDo::Nothing; m.aims = false; m.face = -9; m.knows = false; m.notice = 0.0f;
    if (m.scene >= 0) return;
    if (m.going) halt(m.id);
    m.leaving = true; m.want = 1.35f;
}
void PoliceWorks::standDown(bool caught) {
    if (!caught) {
        int who = -1;
        for (const PoliceMan& m : men) if (m.here && m.part != PolicePart::None) who = m.id;
        onAir(PoliceSay::AirOff, -1, last, lastVel, 1.0f);
        if (who >= 0) say(who, PoliceSay::GiveUp);
        tell("They have given up looking for you.");
    }
    for (PoliceMan& m : men) if (m.here && m.part != PolicePart::None && m.id != holder) release(m);
    level = 0; hunt = 0.0f; stance = PoliceStance::Calm; guess.clear(); blind = 99.0f; coldFor = 0.0f; stunMan = -1; grip = 0.0f; armedFor = 0.0f;
    copterLeaves = copterUp;
    for (PoliceBlock& b : blocks) if (b.on) b.gone = std::max(b.gone, .01f);
}
void PoliceWorks::reinforce() {
    const int want = std::min(kWant[std::clamp(level, 0, 5)], tuning->most);
    if ((reinforceIn -= kDt) <= 0.0f) {
        reinforceIn = rnd(7.0f, 11.0f) - .5f * (float)level;
        // Those who were told where he is running come from there, not from behind him.
        const bool ahead_ = blind < 2.5f && rnd() < .55f;
        const Vec3 on = last + lastVel * (ahead_ ? rnd(6.0f, 13.0f) : 1.0f);
        // Out of a side street, two at a time, where nobody was looking.
        for (int tries = 0; tries < 9 && hunters() < want; ++tries) {
            Vec3 at;
            if (!walk->randomSpot(on, ahead_ ? 0.0f : 40.0f, ahead_ ? 45.0f : 95.0f, rng, at) || !ground.settle(at, .32f, 1.2f) || !mayCome(at)) continue;
            // Down in the subway they come by the stairs as everybody does.
            for (int k = 0; k < (hunters() + 1 < want ? 2 : 1); ++k) {
                Vec3 p = at + Vec3((float)k * .9f, 0, 0);
                if (!ground.settle(p, .32f, .8f)) break;
                const int id = enlist(PoliceRole::Beat, p, policeYaw(p, last));
                man(id).part = PolicePart::Comb; man(id).breath = rnd(.6f, 1.0f);
                if (k == 0) onAir(PoliceSay::AirAnswer, id, p, lastVel, .8f);
            }
            break;
        }
    }
    if (level >= 2 && (rideIn -= kDt) <= 0.0f) { rideIn = level >= 4 ? 16.0f : 28.0f; callCar(WagonKind::PoliceCar, last); }
    for (int i = 0; i < feed.carCount && hunters() < want + 2; ++i) {
        const PolicePatrol& c = feed.cars[i];
        if ((c.kind == WagonKind::PoliceCar || c.kind == WagonKind::PoliceVan) && (c.atScene || c.speed < .4f) && lengthXZ(c.pos - last) < 48.0f) crewOut(c, 2);
    }
}
bool PoliceWorks::ahead(const PoliceMan& m, Vec3& out) const {
    const float fast = std::max(lengthXZ(lastVel), 2.5f), legs = 5.2f;
    const Vec3 way = normalizeSafe(Vec3(lastVel.x, 0, lastVel.z), Vec3());
    float best = 1e9f;
    for (const Vec3& c : corners) {
        const Vec3 d = c - last;
        const float his = lengthXZ(d);
        if (his < 14.0f || his > 85.0f || dot(d, way) < .55f * his) continue;
        const float mine = lengthXZ(c - m.pos) * 1.25f / legs;
        if (mine > his * 1.15f / fast - .5f) continue;
        // Nobody else has it already.
        bool taken = false;
        for (const PoliceMan& o : men) taken |= o.here && o.id != m.id && o.part == PolicePart::Ahead && lengthSq(o.post - c) < sq(9.0f);
        const float cost = his * (1.6f - dot(d, way) / his);
        if (!taken && cost < best) { best = cost; out = c; }
    }
    return best < 1e8f;
}
void PoliceWorks::assign() {
    // Where he can come out, when he is in somewhere.
    if (youRoom >= 0 || last.y < -.8f) { doors_.clear(); ground.exits(last, doors_); } else doors_.clear();
    static thread_local std::vector<std::pair<float, int>> order_;
    order_.clear();
    for (PoliceMan& m : men) if (m.up() && m.part != PolicePart::None && m.part != PolicePart::Word && m.part != PolicePart::Escort)
        order_.push_back({ lengthXZ(m.pos - last) + 2.0f * std::fabs(m.pos.y - last.y) - (m.part == PolicePart::Chase ? 3.0f : 0.0f), m.id });
    std::sort(order_.begin(), order_.end());
    const bool fresh = blind < kSeenLately;
    size_t door = 0;
    int n = 0, flanks = 0;
    for (const auto& o : order_) {
        PoliceMan& m = man(o.second);
        const PolicePart was = m.part;
        if (feed.armed && fresh && level < 6) m.part = n < 1 && armedFor > 2.0f ? PolicePart::Chase : PolicePart::Hold;       // one goes near enough for the stunner
        else if (fresh) {
            Vec3 at;
            if (n == 0) m.part = PolicePart::Chase;
            else if (n == 1 && doors_.empty()) m.part = PolicePart::Second;
            else if (door < doors_.size() && n >= 1) { while (door < doors_.size() && lengthXZ(doors_[door] - last) < 3.0f) ++door; if (door < doors_.size()) { m.part = PolicePart::Exit; m.post = doors_[door++]; } else m.part = PolicePart::Second; }
            else if (was == PolicePart::Ahead && lengthXZ(m.post - last) > 6.0f && dot(m.post - last, lastVel) > 0.0f) {}
            else if (o.first > 12.0f && ahead(m, at)) { m.part = PolicePart::Ahead; m.post = at; }
            else if (flanks < 2 && o.first > 7.0f) { m.part = PolicePart::Flank; m.side = flanks++ ? 1.0f : -1.0f; }
            else m.part = PolicePart::Second;
        } else if (door < doors_.size() && n >= 2) { m.part = PolicePart::Exit; m.post = doors_[door++]; }
        else if (was != PolicePart::Comb) { m.part = PolicePart::Comb; m.clock = 99.0f; }
        if (m.part != was) {
            m.clock = m.part == PolicePart::Comb ? 99.0f : 0.0f;
            if (m.part != PolicePart::Chase && m.part != PolicePart::Hold && m.does == PoliceDo::Stunner) m.does = PoliceDo::Nothing;
            if (m.part == PolicePart::Flank) say(m.id, PoliceSay::Flank, .5f);
            if (m.part == PolicePart::Ahead) say(m.id, PoliceSay::Block, .4f);
        }
        ++n;
    }
}
void PoliceWorks::play(PoliceMan& m) {
    const float away = lengthXZ(you - m.pos), v = runs(m);
    // Where he thinks he is: where he sees him, or where he was last and a little on.
    const Vec3 at = blind < .25f ? you : last + lastVel * std::min(blind, 1.2f);
    const bool hard = m.speed > 4.4f;
    m.breath = clampf(m.breath + (hard ? -kDt / 14.0f : kDt / 9.0f), 0.0f, 1.0f);
    m.clock += kDt;
    if (m.does == PoliceDo::Torch || (night() && (m.part == PolicePart::Comb || m.part == PolicePart::Exit) && m.does == PoliceDo::Nothing)) {
        m.does = m.part == PolicePart::Comb || m.part == PolicePart::Exit || m.part == PolicePart::Ahead ? PoliceDo::Torch : PoliceDo::Nothing;
        const float a = m.yaw + .7f * m.lookYaw;
        m.aim = m.pos + Vec3(std::sin(a) * 9.0f, .3f, std::cos(a) * 9.0f); m.aims = m.does == PoliceDo::Torch;
    }
    switch (m.part) {
    case PolicePart::Chase: case PolicePart::Second: {
        const float near_ = feed.armed ? 5.5f : feed.driving ? 1.9f : .55f;
        Vec3 to = at;
        if (m.part == PolicePart::Second) {
            // Beside the first, so that a turn to that side ends in his arms.
            const Vec3 way = normalizeSafe(Vec3(at.x - m.pos.x, 0, at.z - m.pos.z), Vec3(0, 0, 1));
            if (away > 3.0f) { const Vec3 s = at + Vec3(way.z, 0, -way.x) * (folk::unit(m.seed, 31) < .5f ? 1.6f : -1.6f); if (ground.line(at, s)) to = s; }
        } else if (away > 5.0f && blind < .25f && lengthXZ(youVel) > 2.0f) {
            const Vec3 s = at + youVel * std::min(away * .06f, .8f);              // not at his heels but where he will be
            if (ground.line(at, s)) to = s;
        }
        if (away > near_ || blind > .25f) follow(m, to, v, near_);
        else { if (m.going) halt(m.id); m.face = PoliceMan::kYou; }
        if (blind > .3f && !m.going && m.lost) m.part = PolicePart::Comb;
        break;
    }
    case PolicePart::Flank: {
        const Vec3 way = normalizeSafe(Vec3(lastVel.x, 0, lastVel.z), m.fwd());
        const Vec3 side(way.z, 0, -way.x);
        Vec3 to = at + way * std::min(14.0f, away * .8f) + side * (9.0f * m.side);
        if (away < 8.0f || !ground.settle(to, .32f, 2.0f)) to = at;
        follow(m, to, v, 1.0f);
        break;
    }
    case PolicePart::Ahead: case PolicePart::Exit: {
        const float to = lengthXZ(m.post - m.pos);
        if (blind < .3f && away < 11.0f && m.seeing) { follow(m, at, v, .55f); break; }                // here he comes
        if (to > 1.2f) follow(m, m.post, v, .9f);
        else {
            if (m.going) halt(m.id);
            m.face = -9; m.turnTo = policeYaw(m.pos, last);
            if (m.does == PoliceDo::Nothing && m.part == PolicePart::Ahead && blind < 2.0f) gesture(m.id, PoliceDo::Halt, 1.5f);
        }
        break;
    }
    case PolicePart::Hold: {
        // In a ring, each at his own place on it, talking to him over an arm's length of air.
        const float a = policeYaw(at, m.pos) + (folk::unit(m.seed, 32) - .5f) * .5f;
        Vec3 to = at + Vec3(std::sin(a), 0, std::cos(a)) * 8.5f;
        if (std::fabs(away - 8.5f) > 2.0f || !m.seeing) { if (ground.settle(to, .32f, 2.0f)) follow(m, to, v, .8f); else follow(m, at, v, 6.0f); }
        else { if (m.going) halt(m.id); m.face = PoliceMan::kYou; m.does = PoliceDo::Stunner; m.aim = you + Vec3(0, 1.1f, 0); m.aims = true; }
        break;
    }
    case PolicePart::Comb: {
        // From one likely place to the next; a word with somebody on the way.
        if ((!m.going && m.clock > 1.6f) || m.clock > 22.0f) {
            Vec3 to;
            m.clock = 0.0f;
            if (guessBest(m, to)) go(m.id, to, hunt < 12.0f || lengthXZ(to - m.pos) > 30.0f ? std::min(v, 4.4f) : 2.4f, 1.0f);
            m.post = to;
            say(m.id, rnd() < .5f ? PoliceSay::Comb : rnd() < .5f ? PoliceSay::CombJoke : PoliceSay::CombAsk, .35f);
        }
        break;
    }
    default: break;
    }
}
void PoliceWorks::huntStep() {
    if (stance != PoliceStance::Hunt && stance != PoliceStance::Search) return;
    hunt += kDt;
    armedFor = feed.armed && seenNow ? armedFor + kDt : std::max(0.0f, armedFor - kDt);
    const bool was = stance == PoliceStance::Hunt;
    int first_ = -1;
    float least = 1e9f;
    for (const PoliceMan& m : men) if (m.up() && m.part != PolicePart::None) if (const float d = lengthXZ(m.pos - last); d < least) { least = d; first_ = m.id; }
    if (seenNow) {
        if (!was) {
            stance = PoliceStance::Hunt; searchFor = 0.0f; guess.clear();
            for (const PoliceMan& m : men) if (m.knows && m.seeing && m.up()) {
                say(m.id, PoliceSay::Spotted);
                onAir(feed.driving ? PoliceSay::AirCar : PoliceSay::AirSee, m.id, you, youVel);
                break;
            }
            thinkIn = 0.0f;
        }
        // Officers who only watched join in when it runs past them.
        for (PoliceMan& m : men) if (m.up() && m.knows && m.part == PolicePart::None && policeOfficer(m.role) && m.role != PoliceRole::Guard && !m.leaving) { leaveScene(m.id); m.part = PolicePart::Chase; m.breath = 1.0f; }
    } else if (was && blind > 3.5f) {
        stance = PoliceStance::Search; searchFor = 0.0f;
        guessBegin();
        if (first_ >= 0) { say(first_, PoliceSay::Lost); onAir(PoliceSay::AirLost, first_, last, lastVel); }
        if (last.y < -.8f) onAir(PoliceSay::AirSubway, first_, last, lastVel); else if (youRoom >= 0) onAir(PoliceSay::AirShop, first_, last, lastVel);
        else onAir(PoliceSay::AirArea, -1, last, lastVel);
    }
    if ((thinkIn -= kDt) <= 0.0f) { thinkIn = .4f; assign(); }
    for (PoliceMan& m : men) if (m.up() && m.part != PolicePart::None && m.part != PolicePart::Word && m.part != PolicePart::Escort) play(m);
    reinforce();

    // They shout, and tell the others, and run out of breath.
    if ((cry -= kDt) <= 0.0f && first_ >= 0) {
        cry = rnd(3.0f, 6.0f);
        PoliceMan& m = man(first_);
        if (stance == PoliceStance::Hunt) {
            if (feed.armed) say(first_, armedFor > 8.0f ? PoliceSay::DropGunLast : PoliceSay::DropGun);
            else if (feed.driving) say(first_, PoliceSay::CarRun);
            else if (m.breath < .15f) say(first_, PoliceSay::Puff);
            else if (std::fabs(you.y - m.pos.y) > 1.5f) say(first_, PoliceSay::Stairs);
            else if (youNear > 5) say(first_, PoliceSay::Crowd);
            else say(first_, hunt < 6.0f ? PoliceSay::Stop : PoliceSay::ChaseOn);
            if (rnd() < .45f) onAir(feed.driving ? PoliceSay::AirCarSee : PoliceSay::AirChase, first_, you, youVel);
        } else {
            cry = rnd(9.0f, 16.0f);
            if (rnd() < .6f) onAir(rnd() < .75f ? PoliceSay::AirSearch : PoliceSay::AirNothing, rnd() < .75f ? first_ : -1, man(first_).pos, lastVel);
        }
    }

    // ---- a hand on him ----
    int hands = 0;
    float nearest = 1e9f;
    const float arm = feed.driving ? 2.5f : kReach;
    const float fast = feed.driving ? feed.carSpeed : lengthXZ(youVel);
    for (PoliceMan& m : men) {
        if (!m.up() || !m.knows || m.part == PolicePart::None || m.mounted) continue;
        const float d = lengthXZ(m.pos - you);
        if (d > arm || std::fabs(m.pos.y - you.y) > .9f || (feed.armed && !feed.down) || (feed.driving && fast > 1.5f)) continue;
        if (!ground.sees(m.pos + Vec3(0, 1.1f, 0), you + Vec3(0, 1.1f, 0)) && !feed.driving) continue;
        ++hands; m.does = PoliceDo::Pull; m.doesFor = .3f;
        if (d < nearest) { nearest = d; gripMan = m.id; }
    }
    if (hands) {
        // One can be shaken off by whoever keeps running; two hardly, and nobody from the ground.
        float rate = (hands == 1 ? .9f : 1.5f) * tuning->grip;
        if (feed.driving) rate *= .7f;
        if (feed.down) rate *= 2.2f; else if (fast > 3.0f) rate *= .55f;
        if (grip <= 0.0f && valid(gripMan)) say(gripMan, PoliceSay::Gotcha);
        grip += rate * kDt;
        if (grip >= 1.0f) { arrest(gripMan); return; }
    } else {
        if (grip > .5f && fast > 3.0f && valid(gripMan) && !resisted) { resisted = true; file.add(PoliceAct::Resist, 1.0f); level = std::max(level, file.grade()); say(gripMan, PoliceSay::Loose); }
        grip = std::max(0.0f, grip - 1.3f * kDt);
        if (grip <= 0.0f) resisted = false;
    }

    // ---- the stunner: seen coming, and missed by whoever keeps moving ----
    stunIn -= kDt;
    if (stunMan >= 0) {
        if (!valid(stunMan) || !man(stunMan).up() || feed.driving || feed.down) { if (valid(stunMan)) man(stunMan).does = PoliceDo::Nothing; stunMan = -1; }
        else {
            PoliceMan& m = man(stunMan);
            const float d = lengthXZ(m.pos - you);
            m.does = PoliceDo::Stunner; m.aim = you + Vec3(0, 1.1f, 0); m.aims = true;
            stunAim += kDt;
            if (d > 9.0f || !m.seeing) { stunMan = -1; m.does = PoliceDo::Nothing; stunIn = 2.0f; }
            else if (stunAim > 1.2f) {
                const Vec3 dir = normalizeSafe(Vec3(you.x - m.pos.x, 0, you.z - m.pos.z), Vec3(0, 0, 1));
                const float across = std::fabs(cross(dir, youVel).y);
                const bool hit = rnd() < clampf(.95f - .06f * across - .055f * lengthXZ(youVel) - .03f * d, .12f, .95f);
                if (hit) { order(PoliceOrder::Stun, 1.0f, you, 0.0f, dir * 95.0f); say(m.id, PoliceSay::StunHit); }
                stunIn = hit ? 14.0f : 8.0f;
                m.doesFor = .5f; stunMan = -1;
            }
        }
    } else if (stunIn <= 0.0f && (armedFor > 3.0f || (level >= 2 && hunt > (level == 2 ? 38.0f : level == 3 ? 26.0f : level == 4 ? 20.0f : 12.0f))) && !feed.driving && !feed.down && grip <= 0.0f) {
        for (PoliceMan& m : men) if (m.up() && m.knows && m.seeing && !m.mounted && m.part != PolicePart::None && lengthXZ(m.pos - you) < 7.0f && std::fabs(m.pos.y - you.y) < 1.5f) {
            stunMan = m.id; stunAim = 0.0f; say(m.id, PoliceSay::StunWarn); break;
        }
    }
}

} // namespace pm
