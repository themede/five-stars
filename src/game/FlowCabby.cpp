#include "FlowCabby.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm {
namespace {

struct Cabby {
    const char* name; const char* member;
    float talk;                          // how often he takes a chance to speak, 0..1
    float calm;                          // seconds of standing still that cost him all his patience, in minutes
    const char* story[4];
};
const Cabby kWho[] = {
    { "Teodor",  "in a cap", 0.75f, 2.2f,
      { "My brother has a boat. Four metres. He calls it a yacht.", "He took it out in March, by himself, to prove something.", "The coast guard brought it back. He was in the other boat.", "Now it's in my mother's yard. She grows tomatoes in it." } },
    { "Mrs. Okafor", "going to church", 0.55f, 3.5f,
      { "Nineteen years I drive this car. Not this one. One like it.", "In the first week a man left a wedding cake on the seat.", "I drove round to every hall in the borough until I found the bride.", "They made me dance. I had the meter running." } },
    { "Sal", "a grandfather", 0.85f, 1.3f,
      { "You know who built this street? Nobody. It just got left like this.", "My father paved the next one over. By hand, he said.", "I looked it up. He was eleven at the time.", "So either he lied, or that explains the street." } },
    { "Imran", "the student", 0.40f, 2.8f,
      { "I have an exam on Thursday. Bridges.", "Not driving over them. Why they stay up.", "The professor says a bridge wants to fall and you keep changing its mind.", "I think about that every time we stop on one." } },
    { "Lou", "the night owl", 0.25f, 4.0f,
      { "Used to play bass in a hotel.", "Same nine songs, six nights.", "One night I played a tenth.", "So now I drive." } },
};
constexpr int kCabbies = (int)(sizeof kWho / sizeof kWho[0]);

// Three ways to say each. %s is the address.
const char* const kLines[(int)CabNews::Count][3] = {
    { "Where to?", "Get in, get in. Mind the door.", "Evening or morning, whichever it is. Where are we going?" },
    { "%s. All right.", "%s it is.", "%s. I know a way." },
    { "And we stand.", "Nobody moves. Wonderful.", "I could have walked you there by now." },
    { "There we go.", "Finally.", "He found the pedal." },
    { "This light. I have grown old at this light.", "They time these for somebody else.", "Longest red in the city, I swear." },
    { "Whoa. Sorry about that.", "You saw him. Tell me you saw him.", "Belt on back there?" },
    { "Come on, come on.", "It's green! It doesn't get greener!", "Today, please." },
    { "Something's happened up ahead. It's never this bad.", "Look at that. All the way to the corner.", "Everybody picked the same street." },
    { "I'm going round. Trust me.", "We'll take the next one over, it's quicker.", "Forget this. Other way." },
    { "Behind a bus. Of course we are.", "He'll stop again in a minute. They always do.", "I like the bus. Just not in front." },
    { "Watch the bicycle.", "That one has no lights and no fear.", "They come from both sides now." },
    { "Let him by, let him by.", "Somebody's having a worse day than us.", "I pull over. Not everybody pulls over." },
    { "Ooh. That'll be an hour of paperwork.", "Two cars, one lane. You do the sum.", "Anybody hurt? No. Good. Then I can complain." },
    { "Rain. Now everybody forgets how to drive.", "Wet road, so we take it easy.", "First drop and there isn't a free cab in the city. Except me." },
    { "I like it at night. You can hear the engine.", "All the lights go your way after midnight. Nearly all.", "Quiet. It won't last." },
    { "Everybody has to be somewhere at the same minute.", "Coffee first, then opinions.", "Eight o'clock. Pray." },
    { "Halfway, more or less.", "Not far now.", "We're doing well. Don't say it out loud." },
    { "Just up here. Which side do you want?", "%s, coming up.", "I'll let you out by the kerb. Look before you open." },
    { "Here we are.", "%s. Watch the bikes when you open.", "That's us." },
    { "Very kind. Go well.", "You're a good person. Tell nobody.", "Thank you. That's lunch." },
    { "Right. Have a nice day, then.", "Exact change. A mathematician.", "Mm-hm." },
};
// How much each is worth saying, whatever his mood; 1: always.
const float kWorth[(int)CabNews::Count] = { 1, 1, .7f, .35f, .5f, .8f, .9f, .8f, 1, .4f, .5f, .7f, .8f, .5f, .5f, .5f, .3f, .9f, 1, 1, 1 };

} // namespace

void FlowCabby::init(uint32_t seed) { *this = FlowCabby(); m_dice = seed * 2654435769u | 1u; }

const char* FlowCabby::name() const { return kWho[m_who].name; }

void FlowCabby::speak(const std::string& said_) {
    std::string text = said_;                                // a place may stand first: "the marker it is"
    if (!text.empty() && text[0] >= 'a' && text[0] <= 'z') text[0] = (char)(text[0] - 'a' + 'A');
    m_words.text = text; m_words.age = 0.0f; m_words.id = ++m_wordId;
    m_words.lasts = clampf(1.6f + 0.055f * (float)text.size(), 2.2f, 6.0f);
    m_quiet = 0.0f;
}

bool FlowCabby::tell(CabNews what, float chance) {
    const uint32_t bit = 1u << (int)what;
    if ((m_done & bit) || !m_words.text.empty() || m_pause > 0.0f) return false;
    const bool must = kWorth[(int)what] >= 1.0f;
    // Not two remarks on top of each other. What has been let pass once is not brought up again.
    if (!must && m_quiet < 6.0f) return false;
    m_done |= bit;
    if (!must && roll() > chance * kWorth[(int)what] * (0.4f + kWho[m_who].talk) * (0.5f + m_warm)) return false;
    char line[160];
    std::snprintf(line, sizeof line, kLines[(int)what][std::min((int)(roll() * 3.0f), 2)], m_v.where && *m_v.where ? m_v.where : "There");
    speak(line);
    ++said[(int)what];
    return true;
}

void FlowCabby::answer(bool friendly) {
    m_warm = clampf(m_warm + (friendly ? 0.3f : -0.5f), 0.0f, 1.0f);
    if (friendly && m_story >= 0 && m_words.text.empty()) m_quiet = 100.0f;
}

void FlowCabby::paid(float fare, float given) {
    m_words.text.clear();
    m_done &= ~((1u << (int)CabNews::Tip) | (1u << (int)CabNews::NoTip));
    tell(given > fare * 1.05f ? CabNews::Tip : CabNews::NoTip, 1.0f);
}

void FlowCabby::update(const CabRideView& v, float dt) {
    m_v = v;
    if (!m_words.text.empty() && (m_words.age += dt) > m_words.lasts) { m_words.text.clear(); m_pause = 0.6f; }
    m_pause = std::max(m_pause - dt, 0.0f);
    m_quiet += dt; m_horn = std::max(m_horn - dt, 0.0f);
    if (v.cab != m_cab) {
        m_cab = v.cab;
        m_who = (int)((v.cab * 2654435769u) >> 16) % kCabbies;
        m_story = -1; m_line = 0; m_patience = 1.0f; m_warm = 0.5f; m_done = 0; m_words.text.clear(); m_quiet = 100.0f;
    }
    if (v.aboard && !m_was) { m_done = 0; m_still = m_red = m_ride = 0.0f; m_line = 0; m_story = -1; m_quiet = 100.0f; tell(CabNews::Hello, 1.0f); }
    if (!v.aboard && m_was) m_story = -1;
    m_was = v.aboard;

    // Standing at a light is the city's fault; standing at nothing is somebody's.
    const bool still = v.speed < 0.4f && !v.arrived;
    if (still) { m_still += dt; if (v.red) m_red += dt; }
    else if (v.speed > 2.0f) {
        if (m_still > 25.0f && v.aboard) tell(CabNews::Moving, 1.0f);
        m_still = m_red = 0.0f;
        m_done &= ~(1u << (int)CabNews::Horn);
    }
    m_patience = clampf(m_patience + dt * (still && v.hired ? (v.red ? -0.25f : -1.0f) / (60.0f * kWho[m_who].calm) : 0.012f), 0.0f, 1.0f);
    if (still && !v.red && m_still > 5.0f && m_patience < 0.45f && m_horn <= 0.0f && roll() < dt * 0.25f * (1.0f - m_patience)) {
        m_horn = 0.35f + 0.6f * (1.0f - m_patience);
        if (v.aboard) tell(CabNews::Horn, 1.0f);
    }
    if (!v.aboard) return;
    m_ride += dt;
    if (v.arrived) { tell(CabNews::There, 1.0f); return; }
    if (m_ride > 1.2f && *v.where) tell(CabNews::Off, 1.0f);
    // What matters more comes first.
    if (v.braking > 4.5f && v.speed > 2.0f) tell(CabNews::Brake, 1.0f);
    if (v.siren) tell(CabNews::Siren, 1.0f);
    if (v.crash) tell(CabNews::Crash, 1.0f);
    if (v.detour) tell(CabNews::OtherWay, 1.0f);
    if (v.progress > 0.88f) tell(CabNews::Near, 1.0f);
    if (m_still > 32.0f && !v.red) tell(CabNews::Jam, 1.0f);
    if (m_still > 14.0f && !v.red) tell(CabNews::Stuck, 1.0f);
    if (m_red > 20.0f) tell(CabNews::LongRed, 1.0f);
    if (v.cyclist) tell(CabNews::Cyclist, 1.0f);
    if (v.busAhead && m_still > 6.0f) tell(CabNews::Bus, 1.0f);
    if (m_ride > 12.0f) {
        if (v.rain > 0.25f) tell(CabNews::Rain, 1.0f);
        if (v.hour > 23.0f || v.hour < 4.5f) tell(CabNews::Night, 1.0f);
        if (v.hour > 7.3f && v.hour < 9.4f) tell(CabNews::Morning, 1.0f);
        if (v.progress > 0.45f && v.progress < 0.6f) tell(CabNews::Halfway, 1.0f);
    }
    // The story: between other things, while the road leaves him the time, to somebody who seems to mind it little.
    const bool room = m_words.text.empty() && m_pause <= 0.0f && v.braking < 1.5f && v.progress < 0.85f;
    if (m_story < 0 && room && m_ride > 22.0f && m_quiet > 14.0f) m_story = roll() < kWho[m_who].talk ? 1 : 0;
    if (m_story == 1 && room && m_line < 4 && m_quiet > (m_line ? 3.5f : 14.0f) && m_warm > 0.15f) speak(kWho[m_who].story[m_line++]);
}

bool FlowCabby::person(EventPerson& p, float cg) const {
    if (m_v.pos.y < -100.0f || m_cab == 0) return false;
    const float s = std::sin(m_v.yaw), c = std::cos(m_v.yaw);
    const Vec3 h = seat();
    p = EventPerson();
    // His hip on the cushion, his feet on the floor of the car.
    p.pos = m_v.pos + Vec3(c * h.x + s * h.z, cg - 0.36f, -s * h.x + c * h.z);
    p.yaw = m_v.yaw; p.seed = m_cab * 7919u | 1u; p.member = kWho[m_who].member;
    p.act = FolkAct::SitTable;
    p.fit.seat = cg + h.y - (cg - 0.36f) + 0.16f; p.fit.table = 0.56f; p.fit.tableAt = 0.36f; p.fit.sway = 0.4f;
    return true;
}

} // namespace pm
