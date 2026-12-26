// What was done becomes a call, a call becomes what the police know; and the radio. See CityPoliceWorks.h.
#include "CityPoliceWorks.h"
#include <algorithm>
#include <cmath>

namespace pm {

// ---- words said and sent --------------------------------------------------------------------------
PoliceSlots PoliceWorks::slots(const Vec3& at, const Vec3& way) const {
    PoliceSlots s;
    s.push_back({ "street", ground.street(at) });
    s.push_back({ "corner", ground.corner(at) });
    s.push_back({ "way", lengthXZ(way) > .4f ? ground.heading(way) : "nowhere much" });
    s.push_back({ "look", look.any() ? policeDescribe(look) : std::string("a man, nothing more") });
    return s;
}
void PoliceWorks::say(int id, const std::string& text) {
    if (text.empty() || !valid(id)) return;
    PoliceSpeech s{ man(id).name, text, man(id).pos + Vec3(0, 1.75f, 0), PoliceWords::lasts(text), false, id };
    for (PoliceSpeech& o : speech) if (o.man == id && !o.yours) { o = s; return; }
    speech.push_back(s);
}
void PoliceWorks::say(int id, PoliceSay on, float chance) {
    if (!valid(id) || (chance < 1.0f && rnd() > chance)) return;
    PoliceMan& m = man(id);
    PoliceSlots s = slots(m.pos, youVel);
    const size_t last_ = m.name.find_last_of(' ');
    s.push_back({ "name", last_ == std::string::npos ? m.name : m.name.substr(last_ + 1) });
    s.push_back({ "unit", m.unit });
    if (on == PoliceSay::WordCar) for (auto& k : s) if (k.first == std::string("look")) k.second = policePaint(feed.carPaint);
    if (on == PoliceSay::WordWhat) s.push_back({ "what", policeAct(wordAct).name });
    if (on >= PoliceSay::DeskHello && on <= PoliceSay::CellWake) {
        s.push_back({ "what", file.words(3) });
        s.push_back({ "n", std::to_string((int)std::lround(file.hours())) });
    }
    if (on == PoliceSay::Fine || on == PoliceSay::DeskPay) s.push_back({ "cash", std::to_string(paidOff) });
    if (on == PoliceSay::StopFine || on == PoliceSay::TicketWrite) s.push_back({ "cash", std::to_string(35 + 5 * dice(12)) });
    say(id, words.say(on, m.temper, rng, s));
}
void PoliceWorks::sayYou(const std::string& text) {
    for (PoliceSpeech& s : speech) if (s.yours) { s.text = text; s.left = PoliceWords::lasts(text); s.pos = you + Vec3(0, 1.75f, 0); return; }
    speech.push_back({ "You", text, you + Vec3(0, 1.75f, 0), PoliceWords::lasts(text), true, -1 });
}
bool PoliceWorks::talks(int id) const {
    for (const PoliceSpeech& s : speech) if (s.man == id && !s.yours && s.left > .2f) return true;
    return false;
}
void PoliceWorks::onAir(PoliceSay on, int id, const Vec3& at, const Vec3& way, float wait, PoliceAct a) {
    // Nobody talks over a queue: what is not urgent is left unsaid.
    if (air.size() > 5 && on != PoliceSay::AirManDown && on != PoliceSay::AirArrest) return;
    PoliceSlots s = slots(at, way);
    if (a != PoliceAct::Count) s.push_back({ "what", policeAct(a).said });
    PoliceTemper temper = PoliceTemper::Dry;
    std::string who = "Central";
    Vec3 from;
    if (valid(id)) { temper = man(id).temper; who = man(id).name; from = man(id).pos; s.push_back({ "unit", man(id).unit }); }
    else s.push_back({ "unit", on >= PoliceSay::AirCopterUp && on <= PoliceSay::AirCopterLost ? "Copter Two" : "Four David" });
    const std::string text = words.say(on, temper, rng, s);
    if (!text.empty()) air.push_back({ who, text, wait, PoliceWords::lasts(text), from });
}
void PoliceWorks::voices(float dt) {
    for (PoliceSpeech& s : speech) {
        s.left -= dt;
        if (s.yours) s.pos = you + Vec3(0, 1.75f, 0);
        else if (valid(s.man)) s.pos = man(s.man).pos + Vec3(0, man(s.man).mounted ? 2.6f : 1.8f, 0);
    }
    speech.erase(std::remove_if(speech.begin(), speech.end(), [](const PoliceSpeech& s) { return s.left <= 0.0f || s.man == -2; }), speech.end());
    // One voice at a time on the air, a breath between.
    for (PoliceRadioLine& r : radio) r.left -= dt;
    radio.erase(std::remove_if(radio.begin(), radio.end(), [](const PoliceRadioLine& r) { return r.left <= 0.0f; }), radio.end());
    airQuiet += dt;
    if (!air.empty() && radio.empty() && airQuiet > .5f) {
        PoliceAir& a = air.front();
        if ((a.wait -= dt) <= 0.0f) { radio.push_back({ a.who, a.text, a.left, 0.0f }); air.pop_front(); airQuiet = 0.0f; idleIn = std::max(idleIn, 18.0f); }
    } else if (!radio.empty()) airQuiet = 0.0f;
    // It is heard from the set on a shoulder near by.
    float nearest = 1e9f;
    for (const PoliceMan& m : men) if (m.here && !m.aboard && m.role != PoliceRole::Civilian) nearest = std::min(nearest, lengthXZ(m.pos - you));
    for (int i = 0; i < feed.carCount; ++i) if (feed.cars[i].kind == WagonKind::PoliceCar) nearest = std::min(nearest, lengthXZ(feed.cars[i].pos - you) * 1.2f);
    const float ear = saturate(1.0f - (nearest - 3.0f) / 11.0f);
    for (PoliceRadioLine& r : radio) r.near_ = ear;
    // A quiet hour has its own talk.
    if (stance <= PoliceStance::Reported && air.empty() && radio.empty() && (idleIn -= dt) <= 0.0f) {
        idleIn = rnd(35.0f, 80.0f);
        int who = -1;
        float least = 60.0f;
        for (const PoliceMan& m : men) if (m.up() && policeOfficer(m.role)) if (const float d = lengthXZ(m.pos - you); d < least) { least = d; who = m.id; }
        if (who >= 0) {
            Vec3 at = corners.empty() ? you : corners[(size_t)dice((int)corners.size())];
            onAir(PoliceSay::AirIdle, -1, at, Vec3());
            if (rnd() < .8f) onAir(PoliceSay::AirIdleAnswer, who, at, Vec3(), .6f);
        }
    }
}

// ---- something was done ------------------------------------------------------------------------------
PoliceLook PoliceWorks::lookOf(float away, bool wheels) const {
    PoliceLook l;
    l.sure = saturate(1.1f - away / 45.0f) * (night() ? .75f : 1.0f);
    if (feed.driving || wheels) {
        l.car = true; l.paint = feed.carPaint & 7;
        if (away < 16.0f) l.plate = feed.carPlate;
    }
    if (!feed.driving && l.sure > .15f) l.coat = feed.coat;
    l.face = !feed.driving && away < 6.0f;
    return l;
}
void PoliceWorks::act(PoliceAct a, const Vec3& where_, float severity) {
    if (stance >= PoliceStance::Cuffs && a != PoliceAct::Bribe) return;
    const PoliceActInfo& info = policeAct(a);
    // One brawl is one assault, however many blows; worse than it was is told again.
    const float same = a == PoliceAct::Shot ? 2.5f : a == PoliceAct::Murder || a == PoliceAct::KillOfficer ? .1f : 6.0f;
    for (Lately& l : lately) if (l.act == a && t - l.t < same && lengthXZ(l.where - where_) < 25.0f) { l.t = t; return; }
    lately.push_back({ a, where_, t });
    if (lately.size() > 24) lately.erase(lately.begin());

    PoliceReport r;
    r.act = a; r.severity = severity; r.where = where_; r.heading = youVel;
    float nearest = 1e9f, heard = 1e9f;
    int who = -1, ear = -1;
    for (const PoliceMan& m : men) {
        if (!m.up() || !policeOfficer(m.role)) continue;
        const float away = lengthXZ(m.pos - you), to = lengthXZ(m.pos - where_);
        const bool behind = std::fabs(wrapPi(policeYaw(m.pos, you) - m.yaw)) > 1.9f && away > 5.0f && info.heard < 5.0f;
        if (!behind && away < sightRange(m) * 1.1f && away < nearest && ground.shown(m.eye(), you) > 0.0f) { nearest = away; who = m.id; }
        if (to < info.heard && to < heard) { heard = to; ear = m.id; }
    }
    bool car = false;
    for (int i = 0; i < feed.carCount && who < 0; ++i) {
        const PolicePatrol& c = feed.cars[i];
        if (c.kind != WagonKind::PoliceCar && c.kind != WagonKind::PoliceVan) continue;
        const float away = lengthXZ(c.pos - you);
        if (away < 42.0f && away < nearest && std::fabs(wrapPi(policeYaw(c.pos, you) - c.yaw)) < 1.4f && ground.shown(c.pos + Vec3(0, 1.3f, 0), you) > 0.0f) { nearest = away; car = true; }
    }
    if (a == PoliceAct::HitOfficer || a == PoliceAct::KillOfficer || a == PoliceAct::Resist || a == PoliceAct::Flight || a == PoliceAct::Bribe) {
        // Done to one of them. A dead man reports nothing, but his partner and the street do.
        if (who < 0 && a != PoliceAct::KillOfficer) nearest = 3.0f, car = true;
    }
    if (who >= 0 || car) {
        r.seen = true; r.look = lookOf(nearest, info.wheels); r.in = .35f; r.where = you;
        if (who >= 0) { man(who).knows = man(who).seeing = true; man(who).notice = 1.0f; }
        reports.push_back(r);
        return;
    }
    if (ear >= 0) { r.in = 1.5f; reports.push_back(r); return; }
    witness(a, where_, severity);
}
void PoliceWorks::witness(PoliceAct a, const Vec3& where_, float severity) {
    const PoliceActInfo& info = policeAct(a);
    if (info.call <= 0.0f) return;
    const float reach = night() ? 24.0f : 38.0f;
    int rang = 0;
    for (const PoliceCaller& c : callers) if (!c.over && c.what.act == a) ++rang;
    const int most = info.grade >= 4 ? 3 : 2;
    for (int i = 0; i < feed.peopleCount && rang < most; ++i) {
        const PolicePasser& p = feed.people[i];
        const float away = lengthXZ(p.pos - you), to = lengthXZ(p.pos - where_);
        if (p.hurt || std::fabs(p.pos.y - you.y) > 14.0f) continue;
        if (p.soul >= 0 && testify && *testify) {
            // Somebody with a mind of his own: he has made it up already.
            if (away > 60.0f && to > info.heard) continue;
            PoliceCaller c;
            c.what.act = a; c.what.severity = severity; c.what.where = where_; c.what.heading = youVel;
            Vec3 at = landUp(c.what.where);                      // relief: his mind lives in the game
            if (!(*testify)(p.soul, a, c.what.look, at)) continue;
            c.what.where = landDown(at);
            c.pos = p.pos; c.seed = folk::mix(rng, (uint32_t)i); c.dial = rnd(3.0f, 6.0f); c.talk = rnd(5.0f, 9.0f);
            callers.push_back(c);
            ++rang;
            continue;
        }
        const bool sees = away < reach && ground.shown(p.pos + Vec3(0, 1.6f, 0), you) > 0.0f, hears = to < info.heard;
        if (!sees && !hears) continue;
        // Most think that somebody else will.
        if (rnd() > info.call * (sees ? .45f : .16f) * (tuning ? tuning->callers : 1.0f)) continue;
        PoliceCaller c;
        c.pos = p.pos; c.seed = folk::mix(rng, (uint32_t)i);
        c.dial = rnd(3.0f, 6.0f); c.talk = rnd(5.0f, 9.0f);
        c.what.act = a; c.what.severity = severity; c.what.where = where_; c.what.heading = youVel;
        if (sees) c.what.look = lookOf(away * 1.2f, info.wheels); else c.what.where += Vec3(rnd(-18, 18), 0, rnd(-18, 18));
        callers.push_back(c);
        ++rang;
    }
    // Behind the windows there are people too, though they see less.
    if (!rang && info.heard > 40.0f && youRoom < 0 && rnd() < info.call * .7f) {
        PoliceCaller c;
        c.pos = where_ + Vec3(rnd(-25, 25), 6.0f, rnd(-25, 25)); c.dial = rnd(6.0f, 12.0f); c.talk = rnd(6.0f, 10.0f); c.seed = folk::mix(rng, 5u);
        c.what.act = a; c.what.severity = severity; c.what.where = where_ + Vec3(rnd(-22, 22), 0, rnd(-22, 22)); c.said = 9;
        callers.push_back(c);
    }
    if (!callers.empty() && stance == PoliceStance::Calm) stance = PoliceStance::Reported;
}

// ---- it is known now --------------------------------------------------------------------------------------
void PoliceWorks::known(const PoliceReport& r) {
    const PoliceActInfo& info = policeAct(r.act);
    file.add(r.act, r.severity);
    look.learn(r.look);
    coldFor = 0.0f;
    lastCall = info.said;
    const int grade = std::max(1, file.grade());
    const bool after = stance == PoliceStance::Hunt || stance == PoliceStance::Search;
    if (after) {
        if (grade > level) { level = grade; reinforceIn = std::min(reinforceIn, 1.0f); if (level >= 3) onAir(PoliceSay::AirCall, -1, r.where, r.heading, 0.0f, r.act); }
        // A fresh word on where he is: everybody goes there.
        if (!seenNow && !r.seen && blind > 6.0f) { last = r.where; lastVel = r.heading; blind = 3.0f; guessBegin(); onAir(PoliceSay::AirCall, -1, r.where, r.heading, 0.0f, r.act); }
        if (r.act == PoliceAct::Brandish || r.act == PoliceAct::Shot) onAir(PoliceSay::AirArmed, -1, r.where, r.heading);
        return;
    }
    if (info.grade >= 2 || grade >= 3) {
        last = r.where; lastVel = r.heading;
        if (!r.seen) {
            onAir(r.look.any() ? PoliceSay::AirCall : PoliceSay::AirCallFar, -1, r.where, r.heading, 0.0f, r.act);
            if (r.look.any()) onAir(PoliceSay::AirLook, -1, r.where, r.heading);
        }
        begin(grade, r.where);
        if (r.act == PoliceAct::KillOfficer || r.act == PoliceAct::HitOfficer) onAir(PoliceSay::AirManDown, -1, r.where, r.heading);
        return;
    }
    // A small thing: whoever saw it has a word with him, unless something is already being talked about.
    if (r.seen && stance != PoliceStance::Word && !feed.busy) {
        float least = 45.0f;
        wordMan = -1;
        for (const PoliceMan& m : men) if (m.up() && policeOfficer(m.role) && !m.leaving && m.role != PoliceRole::Guard) if (const float d = lengthXZ(m.pos - you); d < least) { least = d; wordMan = m.id; }
        if (wordMan < 0) return;
        wordAct = r.act; wordStage = 0; wordClock = wordAway = 0.0f;
        leaveScene(wordMan);
        man(wordMan).part = PolicePart::Word;
        stance = PoliceStance::Word;
    } else if (!r.seen) onAir(PoliceSay::AirCallFar, -1, r.where, r.heading, 0.0f, r.act);
}

void PoliceWorks::deskWork() {
    for (PoliceCaller& c : callers) {
        c.clock += kDt;
        const bool street_ = c.said < 9;
        if (street_ && c.clock > c.dial * .6f && c.said == 0) { ++c.said; }
        // He who is threatened puts the telephone away.
        if (street_ && feed.armed && lengthXZ(c.pos - you) < 6.0f && c.clock < c.dial + c.talk * .7f && ground.shown(c.pos + Vec3(0, 1.6f, 0), you) > 0.0f) {
            c.over = true;
            const std::string text = words.say(PoliceSay::CallerScared, PoliceTemper::Kind, rng, slots(c.pos, youVel));
            if (!text.empty()) speech.push_back({ "A passer-by", text, c.pos + Vec3(0, 1.75f, 0), PoliceWords::lasts(text), false, -3 });
            continue;
        }
        static const PoliceSay part[] = { PoliceSay::CallerHello, PoliceSay::CallerSees, PoliceSay::CallerWhere, PoliceSay::CallerEnd };
        if (street_ && c.said <= 4 && c.clock > c.dial + c.talk * .24f * (float)(c.said - 1)) {
            if (lengthXZ(c.pos - you) < 30.0f) {
                PoliceSlots s = slots(c.pos, c.what.heading);
                s.push_back({ "what", policeAct(c.what.act).said });
                for (auto& k : s) if (k.first == std::string("look")) k.second = policeDescribe(c.what.look);
                const std::string text = words.say(part[c.said - 1], (PoliceTemper)(c.seed % (uint32_t)kPoliceTempers), rng, s);
                speech.erase(std::remove_if(speech.begin(), speech.end(), [&](const PoliceSpeech& o) { return o.man == -3 && lengthSq(o.pos - c.pos - Vec3(0, 1.75f, 0)) < .1f; }), speech.end());
                if (!text.empty()) speech.push_back({ "A passer-by", text, c.pos + Vec3(0, 1.75f, 0), PoliceWords::lasts(text), false, -3 });
            }
            ++c.said;
        }
        if (c.clock >= c.dial + c.talk) {
            c.over = true;
            PoliceReport r = c.what;
            r.in = rnd(2.0f, 4.0f);
            // The second caller about the same thing adds to what is known, no new crime.
            bool same = false;
            for (PoliceReport& o : reports) if (o.act == r.act) { ++o.callers; o.look.learn(r.look); same = true; }
            if (!same) reports.push_back(r);
        }
    }
    callers.erase(std::remove_if(callers.begin(), callers.end(), [](const PoliceCaller& c) { return c.over; }), callers.end());
    for (size_t i = 0; i < reports.size();) {
        if ((reports[i].in -= kDt) > 0.0f) { ++i; continue; }
        const PoliceReport r = reports[i];
        reports.erase(reports.begin() + (std::ptrdiff_t)i);
        if (stance < PoliceStance::Cuffs) known(r);
    }
    if (stance == PoliceStance::Reported && callers.empty() && reports.empty()) stance = PoliceStance::Calm;
    // The case grows cold: small things in minutes, the great ones not so soon.
    if (stance <= PoliceStance::Reported && !file.charges.empty()) {
        coldFor += kDt;
        const int g = file.grade();
        if (coldFor > (g <= 1 ? 180.0f : g <= 3 ? 480.0f : 900.0f)) { file.clear(); look = PoliceLook(); coldFor = 0.0f; }
        else for (const PoliceMan& m : men) {
            // Somebody who has the description meets somebody who fits it.
            if (!m.knows || !m.seeing || !m.up() || lengthXZ(m.pos - you) > 14.0f || !wouldKnow(lengthXZ(m.pos - you)) || !look.any() || feed.busy) continue;
            if (g >= 2) { onAir(PoliceSay::AirKnown, m.id, m.pos, youVel); say(m.id, PoliceSay::SameMan); last = you; begin(g, you); }
            break;
        }
    }
}

} // namespace pm
