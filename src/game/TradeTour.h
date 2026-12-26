// TradeTour.h - goes round the businesses by itself, for pictures: `-tradetour 1,21,bank,auction,1003 -sequence 1000000`.
// "31w" stays for the whole shift and answers, every third time wrongly.
// Loading is most of what a photograph costs, so one run looks at all of them, with the keys a player has.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>
#include "Trade.h"

namespace pm {
class TradeTour {
public:
    struct Act { bool go = false, shot = false, work = false, over = false; int key = 0; Vec3 at; float yaw = 0; };
    void start(const std::string& list) {
        for (size_t i = 0; i < list.size();) { const size_t k = std::min(list.find(',', i), list.size()); m_stop.push_back(list.substr(i, k - i)); i = k + 1; }
    }
    bool on() const { return m_at < m_stop.size(); }
    const std::string& stop() const { return m_stop[m_at]; }
    Act step(float dt, const Trade& t) {
        Act a;
        if (!on()) return a;
        const float was = m_t; m_t += dt;
        auto at = [&](float s) { return was < s && m_t >= s; };
        const TradeSpot* s = t.town.sites.find(std::atoi(stop().c_str()));
        const bool shop = s && !s->shop.empty(), firm = s && !s->isFlat;
        if (was == 0) {
            a.go = true;
            if (stop() == "bank") a.at = t.bankAt();
            else if (stop() == "auction") a.at = t.auctionAt();
            else if (s) {                                  // before the counter, a step aside from whoever is being served
                a.yaw = s->inside ? s->yaw : s->yaw + 3.14159265f;
                a.at = s->at - Vec3(std::sin(a.yaw), 0, std::cos(a.yaw)) * (s->inside ? 0.0f : .5f) - (s->inside ? Vec3() : s->along * .9f);
            }
        }
        a.shot = at(2.5f) || at(3.6f) || (shop && at(4.6f)) || (firm && (at(5.6f) || at(7.4f))) || (m_after > 0 && at(m_after + .5f));
        if (at(2.7f)) a.key = 'F';
        if (shop && at(3.8f)) a.key = 0x25;                // left: the owner
        if (firm && (at(4.9f) || at(5.1f))) a.key = 0x09;  // on to the people
        if (at(5.9f)) a.key = 0x1B;
        a.work = firm && at(6.3f);
        const bool stay = firm && stop().back() == 'w' && (m_t < 9 || t.work.on());
        if (stay && t.work.on() && t.work.number() != m_turn && !t.work.between()) { m_turn = t.work.number(); m_think = 1.2f; }
        if (stay && m_think > 0 && (m_think -= dt) <= 0) {
            a.key = '1' + (t.work.turn().right + (m_turn % 3 == 0)) % t.work.turn().n;
            a.shot = m_turn < 4;
        }
        if (stay) m_after = m_t + 1.0f;
        if (m_t > (firm ? std::max(7.8f, m_after + 1.0f) : 6.3f)) { m_t = m_after = 0; m_turn = -1; ++m_at; a.over = !on(); }
        return a;
    }
private:
    std::vector<std::string> m_stop;
    size_t m_at = 0;
    int    m_turn = -1;
    float  m_t = 0, m_think = 0, m_after = 0;
};
} // namespace pm
