// =============================================================================
//  TowerPuzzles.h - the games of wit in the towers, without a screen: a safe's dial, a
//  dealer's desk, a sack of mail, a case with one false witness, an order of dishes, a
//  story for the paper. Each is made from a number, so a test can play it.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace pm {

struct TowerDice {
    uint32_t s = 1;
    explicit TowerDice(uint32_t seed) : s(seed * 2654435761u | 1u) { n(2); }
    int   n(int m) { s = s * 1664525u + 1013904223u; return m > 1 ? (int)((s >> 9) % (uint32_t)m) : 0; }
    float f() { return (float)n(1 << 20) / (float)(1 << 20); }
};

// Three figures from 0 to 5. After each try: how many stand right, how many are in it elsewhere.
struct TowerSafe {
    int  code[3] = { 0, 0, 0 }, tried = 0;
    std::string log;
    bool open = false;
    static constexpr int kTries = 7;
    void make(uint32_t seed);
    bool enter(const int d[3]);              // false: no more tries, the bolt has dropped
};

// Six shares. Prices are a walk with a drift that the tape gives away half a minute early.
struct TowerMarket {
    struct Share { const char* name; float price, was, drift, hold; int own = 0; int paid = 0; };
    std::vector<Share> all;
    std::string tape;
    int  spent = 0;                          // what the player has put in and not yet taken out
    void make(uint32_t seed);
    void tick(float dt);
    int  buy(int i, int cash);               // money moved: negative when it is paid
    int  sell(int i);
    int  worth() const;
private:
    TowerDice m_g{ 5 };
    float m_next = 0;
};

// Letters for the storeys of a tower: the name is on the envelope, the number is not.
struct TowerMail {
    struct Letter { std::string to; int right = 0; int offer[4] = { 0, 0, 0, 0 }; };
    std::vector<Letter> sack;
    size_t at = 0;
    int    good = 0;
    void make(int tower, uint32_t seed, int letters);
    bool put(int which);                     // was it right
    bool done() const { return at >= sack.size(); }
};

// Four people and an evening. Everybody says where they were and whom they saw; one lies.
struct TowerCase {
    std::string title, about;
    std::vector<std::string> said;           // by witness
    int liar = 0;
    std::string why;                         // for the end
    void make(uint32_t seed);
};

// Dishes called over the pass, to be sent out in the same order.
struct TowerOrder {
    std::vector<int> want;
    size_t at = 0;
    static const char* dish(int i);
    static constexpr int kDishes = 6;
    void make(uint32_t seed, int length);
    std::string called() const;
    bool send(int dish);                     // the next one? A wrong one begins the order again
    bool done() const { return at >= want.size(); }
};

// Notes from the street, some of them true. Three go into the paper.
struct TowerStory {
    struct Note { std::string text; bool truth; int weight; bool used = false; };
    std::vector<Note> notes;
    int  used = 0, value = 0, wrong = 0;
    void make(uint32_t seed, const std::vector<std::string>& today);
    void use(int i);
    bool done() const { return used >= 3; }
};

} // namespace pm
