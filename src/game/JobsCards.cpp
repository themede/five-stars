// JobsCards.cpp - high or low with a pack of cards, and two dice against a wall.
//
// The house keeps nothing. An answer that comes up one time in four pays four for
// one, so that over a long evening a player neither wins nor loses: the only thing
// for sale is the evening. tests/jobs_play.cpp counts it over a million hands.
#include "Jobs.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm {
using namespace jobtune;

namespace jobcards {
void Deck::shuffle(JobRand& r) {
    int n = 0;
    for (int suit = 0; suit < 4; ++suit)
        for (int k = 2; k <= 14; ++k) card[n++] = (uint8_t)(suit << 4 | k);
    for (int i = 51; i > 0; --i) std::swap(card[i], card[r.dice(i + 1)]);
    next = 0;
}
void highLowChances(const Deck& d, int shown, float& higher, float& lower, float& same) {
    int hi = 0, lo = 0, eq = 0;
    for (int i = d.next; i < 52; ++i) {
        const int k = rank(d.card[i]);
        (k > rank(shown) ? hi : k < rank(shown) ? lo : eq)++;
    }
    const float n = (float)std::max(d.left(), 1);
    higher = (float)hi / n; lower = (float)lo / n; same = (float)eq / n;
}
float highLowPays(float win, float same) {
    // A pair gives the stake back, so what is at risk is only the rest.
    return win > 0.0f ? (1.0f - same) / win : 0.0f;
}
float diceChance(int answer) { return answer == 1 ? 6.0f / 36.0f : 15.0f / 36.0f; }
float dicePays(int answer) { return 1.0f / diceChance(answer); }
}

namespace {
using namespace jobcards;

class CardsJob : public Job {
    Deck  m_deck;
    int   m_shown = 0, m_won = 0;
    float m_pot = 0.0f, m_wait = 0.0f, m_gone = 0.0f;
    bool  m_sat = false, m_lost = false;

    bool dice() const { return m_offer.variant == 1; }
    void begin(const JobFeed&) override { m.steps = 0; m.table.dice = dice(); }

    void odds() {
        JobTable& t = m.table;
        if (dice()) {
            for (int i = 0; i < 3; ++i) { t.chance[i] = diceChance(i); t.pays[i] = dicePays(i); }
        } else {
            float same;
            highLowChances(m_deck, m_shown, t.chance[0], t.chance[1], same);
            t.chance[2] = same;
            t.pays[0] = highLowPays(t.chance[0], same);
            t.pays[1] = highLowPays(t.chance[1], same);
            t.pays[2] = 0.0f;
        }
        for (int i = 0; i < 3; ++i) if (m_pot * t.pays[i] > (float)kPotMost) t.chance[i] = 0.0f;
        t.pot = m_pot;
        t.stake = m_offer.stake;
        t.mayStop = m_won > 0 && !m_lost;
    }
    void show(int card) {
        JobTable& t = m.table;
        if (t.cards == 8) { for (int i = 0; i < 7; ++i) t.card[i] = t.card[i + 1]; --t.cards; }
        t.card[t.cards++] = card;
        m_shown = card;
    }
    void sit() {
        m_sat = true;
        earn("Stake", -m_offer.stake, true);        // on the table now, whatever becomes of the game
        m_pot = (float)m_offer.stake;
        m.table.live = true;
        if (!dice()) { m_deck.shuffle(m_rng); show(m_deck.draw()); }
        odds();
        say("The stake is down");
    }
    void leave() {
        const int pot = (int)std::floor(m_pot + 0.001f);
        earn("From the table", pot);
        finish(saturate(0.3f + 0.1f * (float)m_won));
        m.reputation = m_won > 1 ? 1 : 0;           // nobody is admired for it
    }
    void play(int answer) {
        JobTable& t = m.table;
        ++t.round;
        bool win = false, same = false;
        const float pays = t.pays[answer];
        if (dice()) {
            t.die[0] = 1 + m_rng.dice(6);
            t.die[1] = 1 + m_rng.dice(6);
            const int sum = t.die[0] + t.die[1];
            win = answer == 0 ? sum < 7 : answer == 1 ? sum == 7 : sum > 7;
        } else {
            const int was = m_shown;
            show(m_deck.draw());
            same = rank(m_shown) == rank(was);
            win = answer == 0 ? rank(m_shown) > rank(was) : rank(m_shown) < rank(was);
        }
        if (same) say("A pair: nothing changes");
        else if (win) {
            m_pot *= pays;
            ++m_won;
            say("Yours. The pot is $" + std::to_string((int)m_pot));
        } else { m_pot = 0.0f; m_lost = true; m_wait = 1.6f; say("Not this time"); }
        odds();
        // Nothing left to ask, or no answer the table will still pay.
        if (!m_lost && t.chance[0] <= 0.0f && t.chance[1] <= 0.0f && (!dice() || t.chance[2] <= 0.0f)) leave();
    }
    void step(const JobFeed& f) override {
        const Vec3 at = stop(0).walk;
        prop(JobThing::Table, at, stop(0).yaw, m_offer.variant);
        aimAt(stop(0), false);
        if (!m_sat) {
            m.objective = (dice() ? "Join the dice at " : "Join the table at ") + stop(0).name;
            m.detail = "Stake $" + std::to_string(m_offer.stake);
            if (hold(f, standsAt(f, at), 1.0f)) sit();
            return;
        }
        m.objective = m_lost ? "The pot is gone" : dice() ? "Under seven, seven, or over?" : "Higher or lower?";
        m.detail = m.table.mayStop ? "next key: take the money" : "";
        if (m_lost) {
            m_wait -= f.dt;
            if (m_wait > 0.0f) return;
            fail(JobFail::LostStake);
            return;
        }
        // Whoever walks off takes the pot along; the others do not run after it.
        m_gone = standsAt(f, at, kTableReach) ? 0.0f : m_gone + f.dt;
        if (m_gone > 3.0f || (f.next && m.table.mayStop)) { leave(); return; }
        const int answers = dice() ? 3 : 2;
        if (f.choice >= 0 && f.choice < answers && m.table.chance[f.choice] > 0.0f) play(f.choice);
    }
    void timeUp() override {}
};
}

std::unique_ptr<Job> makeCardsJob() { return std::make_unique<CardsJob>(); }

} // namespace pm
