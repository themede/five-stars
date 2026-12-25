// =============================================================================
//  SoulJudge.h - what they do about what they think of the player.
//
//  SoulYou keeps the account; here it is paid. Somebody who is afraid of him turns round
//  before he gets near. Somebody he has knocked down, who is of the kind that does not
//  leave it at that, comes up to him, and if he has a brother about, brings the brother.
//  Whoever owes him something warns him that there is an officer round the corner; and
//  whoever he has wronged shows the officer which way he went.
//
//  Everybody does such a thing once, and then not again for a good while. Nobody does it
//  who would not know him: another coat is a real help.
// =============================================================================
#pragma once
#include <vector>
#include "SoulTalk.h"

namespace pm {

enum class SoulVerdict : uint8_t { Avoid = 0, Confront, Demand, Warn, Betray, Reward, Call, Count };
const char* soulVerdictName(SoulVerdict v);

struct SoulJudgeFeed {
    double seconds = 0.0;
    Vec3   player, velocity;
    bool   afoot = true, armed = false, quiet = false;
    int    stars = 0;
};

class SoulJudge {
public:
    void init(SoulCity& city, SoulTalk& talk, uint32_t seed = 0x3D6Eu);
    void update(const SoulJudgeFeed& f, float dt);
    const std::vector<ChatOrder>& orders() const { return m_orders; }
    // Shown the way by one who bears him a grudge.
    struct Tip { Vec3 where, by; PoliceLook look; };
    bool  takeTip(Tip& t) { if (m_tips.empty()) return false; t = m_tips.back(); m_tips.pop_back(); return true; }
    int   takeCash() { const int c = m_cash; m_cash = 0; return c; }                      // pressed into his hand
    // What this one would do about him now, and how much he wants to. For the page too.
    float weigh(const SoulNear& n, SoulVerdict v) const;

    struct Counts { int did[(int)SoulVerdict::Count] = {}; } counts;

private:
    struct Busy { int soul; SoulVerdict what; double from, until; int said = 0; int second = -1; };
    void  begin(const SoulNear& n, SoulVerdict v);
    void  goOn(Busy& b);
    void  order(const SoulNear& n, ChatDo what, const Vec3& at, float seconds, float pace, float room);
    float roll() { m_rng ^= m_rng << 13; m_rng ^= m_rng >> 17; m_rng ^= m_rng << 5; return (float)(m_rng >> 8) / 16777216.0f; }
    std::string reason(int soul, bool good) const;
    SoulCity* m_city = nullptr;
    SoulTalk* m_talk = nullptr;
    SoulJudgeFeed m_f;
    uint32_t m_rng = 1, m_number = 0;
    double m_think = 0.0;
    size_t m_turn = 0;
    int    m_cash = 0;
    std::vector<ChatOrder> m_orders;
    std::vector<Busy> m_busy;
    std::vector<std::pair<int, double>> m_had;               // soul, and until when he leaves it at that
    std::vector<Tip> m_tips;
};

} // namespace pm
