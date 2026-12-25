// What stays of a day. Two dozen things at the most, the faintest making room for the next;
// what has happened again counts as one thing that happened twice, and fades more slowly.
#include "Soul.h"
#include <algorithm>
#include <cmath>

namespace pm {

const char* soulWhatName(SoulWhat w) {
    static const char* const k[] = { "found it shut", "it was sold out", "was stood up", "met", "missed a date", "was late", "was praised", "was told off", "got the job", "lost the job", "was paid", "was out of money", "lent money", "borrowed money", "got it back", "never got it back", "quarrelled", "made it up",
        "kissed", "parted", "married", "moved", "fell ill", "got well", "gave a present", "got a present", "ate well", "ate badly", "made a friend", "saw a crime", "saw a crash", "saw a fire", "saw a fight", "was hurt", "was robbed",
        "helped somebody", "was helped", "was threatened", "was greeted", "was insulted", "heard news", "got wet", "was at a party", "won", "lost", "had a birthday", "lost somebody", "got a rise", "had a first day", "was lonely", "had a good day", "had a bad day" };
    static_assert(sizeof k / sizeof *k == (size_t)kSoulWhats, "a name for each thing remembered");
    return w < SoulWhat::Count ? k[(int)w] : "?";
}

float soulFades(SoulWhat w) {
    // Days until half of it is gone.
    switch (w) {
    case SoulWhat::Wed: case SoulWhat::Death: return 300.0f;
    case SoulWhat::Parted: case SoulWhat::Fired: case SoulWhat::Moved: case SoulWhat::Robbed: case SoulWhat::Threatened: case SoulWhat::Hurt: return 40.0f;
    case SoulWhat::Kissed: case SoulWhat::Hired: case SoulWhat::NotRepaid: case SoulWhat::SawCrime: case SoulWhat::SawFight: case SoulWhat::WasHelped: case SoulWhat::NewFriend: return 20.0f;
    case SoulWhat::Quarrel: case SoulWhat::MadeUp: case SoulWhat::Lent: case SoulWhat::Borrowed: case SoulWhat::StoodUp: case SoulWhat::GotGift: case SoulWhat::Raise: case SoulWhat::Party: case SoulWhat::Birthday: case SoulWhat::SawFire: case SoulWhat::SawCrash: return 9.0f;
    case SoulWhat::Paid: case SoulWhat::Greeted: case SoulWhat::Wet: case SoulWhat::GoodMeal: case SoulWhat::BadMeal: case SoulWhat::Sold: return 1.5f;
    default: return 4.0f;
    }
}
float soulLeft(const SoulMemory& m, double now) {
    return m.weight * std::exp2(-(float)((now - m.at) / 24.0) / (soulFades(m.what) * (1.0f + 0.35f * (float)std::min<int>(m.times - 1, 8))));
}

void Souls::remember(Soul& s, SoulWhat w, float feel, float weight, int who, int place, float amount) {
    constexpr size_t kMost = 24;
    // The mood of the hour goes into it.
    s.joy = clampf(s.joy + 0.18f * feel * weight, 0.0f, 1.0f);
    for (SoulMemory& m : s.memories)
        if (m.what == w && m.who == who && (place < 0 || m.place == place)) {
            const float left = soulLeft(m, m_now);
            m.weight = std::min(1.0f, weight + 0.5f * left);
            m.feel = clampf(0.5f * m.feel + 0.6f * feel, -1.0f, 1.0f);
            if (m.times < 255 && m_now - m.at > 0.3) ++m.times;
            m.at = m_now; m.amount = amount; m.told = false;
            return;
        }
    SoulMemory n;
    n.what = w; n.who = who; n.place = place; n.amount = amount; n.at = m_now; n.feel = clampf(feel, -1.0f, 1.0f); n.weight = clampf(weight, 0.0f, 1.0f);
    if (s.memories.size() < kMost) { s.memories.push_back(n); return; }
    size_t worst = 0;
    float least = 1e9f;
    for (size_t i = 0; i < s.memories.size(); ++i) { const float l = soulLeft(s.memories[i], m_now); if (l < least) { least = l; worst = i; } }
    if (n.weight >= least) s.memories[worst] = n;
}

void Souls::happens(int soul, SoulWhat what, float feel, float weight, int who, int place, float amount) {
    if (is(soul)) { Soul& s = m_all[(size_t)soul]; pass(s); remember(s, what, feel, weight, who, place, amount); }
}

void Souls::shake(int soul, float fear, float anger) {
    if (!is(soul)) return;
    Soul& s = m_all[(size_t)soul];
    pass(s);
    s.fear = clampf(s.fear + fear, 0.0f, 1.0f); s.anger = clampf(s.anger + anger, 0.0f, 1.0f);
}

} // namespace pm
