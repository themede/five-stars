// They have him: the cuffs, the desk, the cell, the street again. And a friendly word. See CityPoliceWorks.h.
#include "CityPoliceWorks.h"
#include <algorithm>
#include <cmath>

namespace pm {

void PoliceWorks::arrest(int by) {
    if (stance >= PoliceStance::Cuffs) return;
    holder = by; grip = 1.0f; custody = 0.0f; deskStage = 0; stunMan = -1; options.clear();
    stance = PoliceStance::Cuffs;
    ++file.arrests; friendCalled = false;
    order(PoliceOrder::Hold); order(PoliceOrder::Disarm, 1.0f);
    guess.clear(); callers.clear(); reports.clear();
    if (!valid(by)) { holder = -1; return; }
    PoliceMan& m = man(by);
    halt(by);
    m.part = PolicePart::Escort; m.face = PoliceMan::kYou; m.does = PoliceDo::Pull; m.doesFor = 2.4f; m.aims = false;
    if (wordMan == by) wordMan = -1;
    say(by, PoliceSay::Cuff);
    onAir(PoliceSay::AirArrest, by, you, youVel, 2.0f);
    // The others come up, stand about and are pleased.
    for (PoliceMan& o : men) if (o.here && o.id != by && o.part != PolicePart::None) {
        o.part = PolicePart::Hold; o.does = PoliceDo::Nothing; o.aims = false;
        if (lengthXZ(o.pos - you) > 5.0f) go(o.id, you, 2.4f, 2.6f + folk::unit(o.seed, 40)); else { halt(o.id); o.face = PoliceMan::kYou; }
    }
}
void PoliceWorks::custodyStep() {
    if (stance < PoliceStance::Cuffs) { fade = std::max(0.0f, fade - kDt / .9f); return; }
    custody += kDt;
    auto at = [&](float s) { return custody >= s && custody < s + kDt * 1.01f; };
    if (stance == PoliceStance::Cuffs) {
        if (at(3.0f) && valid(holder)) { gesture(holder, PoliceDo::Lead); say(holder, PoliceSay::LeadOff); }
        if (custody > 5.2f) fade = std::min(1.0f, fade + kDt / .8f);
        if (fade < 1.0f) return;
        // In the dark: everybody who was after him is done, and he is before the desk.
        for (PoliceMan& m : men) if (m.here && m.part != PolicePart::None) dismiss(m.id);
        level = 0; hunt = 0.0f; blind = 99.0f; copterLeaves = copterUp;
        for (PoliceBlock& b : blocks) if (b.on) b.gone = std::max(b.gone, .01f);
        stance = PoliceStance::Ride; custody = 0.0f; holder = -1;
        order(PoliceOrder::Hours, .4f);
        order(PoliceOrder::Move, 0.0f, desk, deskYaw);
        sergeant = enlist(PoliceRole::Sergeant, clerk, wrapPi(deskYaw + PI), folk::mix(77u, (uint32_t)(feed.day / 3)));
        Vec3 by = desk - Vec3(std::sin(deskYaw), 0, std::cos(deskYaw)) * 1.3f + Vec3(.9f, 0, 0);
        if (!ground.settle(by, .32f, 1.5f)) by = desk + Vec3(1.2f, 0, 0);
        guard = enlist(PoliceRole::Guard, by, deskYaw);
        man(guard).part = PolicePart::Escort; man(guard).act = FolkAct::OnHips; man(sergeant).part = PolicePart::Escort;
        man(sergeant).act = FolkAct::Counter;
        return;
    }
    if (stance == PoliceStance::Ride) {
        if (custody < 1.6f) return;                        // the sound of a car door, a street, a car door
        fade = std::max(0.0f, fade - kDt / .9f);
        if (fade <= 0.0f) { stance = PoliceStance::Desk; custody = 0.0f; deskStage = 0; }
        return;
    }
    if (stance == PoliceStance::Desk) {
        const int all = file.fine() + file.bail() + file.owed, half = (all / 2 + 4) / 5 * 5;
        switch (deskStage) {
        case 0:
            if (at(.4f)) say(sergeant, file.arrests > 1 ? PoliceSay::DeskAgain : PoliceSay::DeskHello);
            if (custody > 4.4f) { say(sergeant, PoliceSay::DeskCharge); deskStage = 1; custody = 0.0f; }
            break;
        case 1:
            if (options.empty() && custody > 1.2f) {
                options.push_back("Pay $" + std::to_string(friendCalled ? half : all) + (file.bail() > 0 ? " in fines and bail" : " in fines"));
                options.push_back("Sit it out: " + std::to_string((int)std::lround(file.hours())) + " hours");
                if (!friendCalled) options.push_back("Telephone a friend");
                options.push_back("Leave some money on the desk");
            }
            if (choice < 0 || choice >= (int)options.size()) break;
            {
                const std::string picked = options[(size_t)choice];
                const int bill = friendCalled ? half : all;
                custody = 0.0f; options.clear();
                if (picked[0] == 'P') {
                    if (feed.cash >= bill) { paidOff = bill; order(PoliceOrder::Pay, (float)bill); say(sergeant, PoliceSay::DeskPay); file.owed = 0; deskStage = 4; }
                    else { say(sergeant, PoliceSay::DeskPoor); deskStage = 2; }
                } else if (picked[0] == 'S') { say(sergeant, PoliceSay::DeskCell); hoursLeft = file.hours(); deskStage = 5; }
                else if (picked[0] == 'T') { sayYou("It's me. Don't ask. How much have you got on you?"); deskStage = 3; }
                else { sayYou("Oh, look. Somebody has left some money here."); deskStage = 6; }
            }
            break;
        case 2: if (custody > 3.2f) { deskStage = 1; custody = 0.0f; } break;
        case 3:                                            // he calls; somebody puts up half
            if (at(4.0f)) { say(sergeant, PoliceSay::DeskFriend); friendCalled = true; order(PoliceOrder::Hours, .5f); }
            if (custody > 7.5f) { deskStage = 1; custody = 0.0f; }
            break;
        case 4: if (custody > 3.2f) { say(sergeant, PoliceSay::DeskBye); deskStage = 7; custody = 0.0f; } break;
        case 5: if (custody > 3.0f) { deskStage = 8; custody = 0.0f; } break;
        case 6:
            if (at(1.8f)) { say(sergeant, PoliceSay::DeskBribe); file.add(PoliceAct::Bribe, 1.0f); }
            if (custody > 5.5f) { deskStage = 1; custody = 0.0f; }
            break;
        case 7: case 8:
            if (custody < (deskStage == 7 ? 2.2f : .5f)) break;
            fade = std::min(1.0f, fade + kDt / .8f);
            if (fade < 1.0f) break;
            if (deskStage == 7) { letGo(); break; }
            stance = PoliceStance::Cell; custody = 0.0f;
            order(PoliceOrder::Move, 0.0f, cell, 0.0f);
            if (valid(guard)) dismiss(guard);
            { Vec3 g = cell + Vec3(1.9f, 0, 1.2f); if (!ground.settle(g, .32f, 2.5f)) g = cell + Vec3(.9f, 0, 0); guard = enlist(PoliceRole::Guard, g, policeYaw(g, cell)); man(guard).part = PolicePart::Escort; }
            break;
        }
        return;
    }
    // ---- the cell: a look at it, a dark while, a look at the morning ----
    if (custody < 5.5f) {
        fade = std::max(0.0f, fade - kDt / .9f);
        if (at(1.8f)) say(guard, PoliceSay::CellTalk);
    } else if (hoursLeft > 0.0f) {
        fade = std::min(1.0f, fade + kDt / 1.0f);
        if (fade >= 1.0f) { order(PoliceOrder::Hours, hoursLeft); hoursLeft = 0.0f; custody = 6.0f; say(guard, PoliceSay::CellWake); }
        else custody = 5.5f;
    } else if (custody > 9.5f) letGo(); 
}
void PoliceWorks::letGo() {
    order(PoliceOrder::Move, 0.0f, street, streetYaw); order(PoliceOrder::Free);
    if (valid(sergeant)) dismiss(sergeant);
    if (valid(guard)) dismiss(guard);
    sergeant = guard = holder = -1;
    // What he was wanted for is settled; what they know him by they keep in a drawer.
    file.clear(); file.lastDay = feed.day; look = PoliceLook(); level = 0; grip = 0.0f; deskStage = 0; options.clear(); friendCalled = false;
    stance = PoliceStance::Calm; blind = 99.0f; coldFor = 0.0f; fade = 1.0f;
    lately.clear(); speech.clear();
    tell("The Forty-seventh Precinct lets you go.");
}

// ---- hello, officer ---------------------------------------------------------------------------------------------
void PoliceWorks::helloStep() {
    hello.clear();
    helloIn = std::max(0.0f, helloIn - kDt);
    if (stance > PoliceStance::Reported || feed.driving || feed.busy || feed.down) { helloMan = -1; return; }
    float least = 2.3f;
    int who = -1;
    for (const PoliceMan& m : men) {
        if (!m.up() || m.role == PoliceRole::Civilian || m.leaving || std::fabs(m.pos.y - you.y) > 1.0f) continue;
        const float d = lengthXZ(m.pos - you) - (m.mounted ? .6f : 0.0f);
        if (d < least && std::fabs(wrapPi(policeYaw(you, m.pos) - youYaw)) < 1.2f) { least = d; who = m.id; }
    }
    if (who < 0) { if (helloIn <= 0.0f) helloMan = -1; return; }
    const PoliceMan& o = man(who);
    hello = o.role == PoliceRole::Medic ? "talk to the medic" : o.role == PoliceRole::Fireman ? "talk to the firefighter" : o.role == PoliceRole::Warden ? "talk to the warden" : o.role == PoliceRole::TowHand ? "talk to the tow crew" : "talk to the officer";
    if (!press) return;
    press = false;
    PoliceMan& m = man(who);
    const bool again = helloMan == who && helloIn > 0.0f;
    m.asked = 0.0f;
    // At work he has no time; between two rounds he has all of it.
    const bool works = m.does != PoliceDo::Nothing || m.part != PolicePart::None;
    say(who, works ? PoliceSay::NotNow : again ? PoliceSay::Directions : file.arrests > 0 && rnd() < .6f ? PoliceSay::HelloKnown : feed.rain > .3f && rnd() < .6f ? PoliceSay::HelloRain : night() && rnd() < .5f ? PoliceSay::HelloLate : PoliceSay::Hello);
    if (!works && !m.mounted) { gesture(who, again ? PoliceDo::Point : PoliceDo::Nothing, again ? 2.4f : -1.0f); if (again) { m.aim = m.pos + Vec3(8.0f, 1.4f, 0); m.aims = true; } }
    m.paused = 5.0f;
    helloMan = who; helloIn = 14.0f;
}

} // namespace pm
