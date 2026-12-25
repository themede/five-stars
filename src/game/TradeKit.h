// =============================================================================
//  TradeKit.h - what every file of the city's economy counts with.
//
//  Money is whole cents in 64 bits: a wage of $31.25 a day for a year comes out to
//  the cent, and nothing is lost to rounding when a loan is paid off. The purse of
//  the game holds whole dollars; Trade.cpp is the only place where one becomes the
//  other.
//
//  Chance is a TradeRand with its state in the open, so that it can be saved: a game
//  loaded at nine in the morning has the same day before it as the one that went on.
//
//  What is kept is lines of words. A line that makes no sense is passed over, a
//  number that cannot be is pulled into its limits, and a word nobody knows belongs
//  to a newer game.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace pm {

using Cents = int64_t;
constexpr Cents kDollar = 100;
constexpr Cents kMostCents = 100000000000ll;           // a thousand million dollars: nobody has more
inline constexpr Cents dollars(double d) { return (Cents)(d * 100.0 + (d < 0 ? -0.5 : 0.5)); }
inline Cents clampCents(Cents c) { return c < -kMostCents ? -kMostCents : c > kMostCents ? kMostCents : c; }
// A share of a sum, to the nearest cent.
Cents shareOf(Cents sum, double share);
std::string tradeMoney(Cents c, bool withCents = false);      // "$1,240" or "-$3.50"
std::string tradeCount(double n);                             // "1,240"
std::string tradePercent(double share, bool sign = false);    // "12%", "+12%"

struct TradeRand {
    uint32_t s = 0x7ADEu;
    TradeRand() = default;
    explicit TradeRand(uint32_t seed);
    uint32_t next();
    float unit();                                     // 0 <= x < 1
    float in(float a, float b) { return a + (b - a) * unit(); }
    int   dice(int n) { return n <= 1 ? 0 : (int)(next() % (uint32_t)n); }
    bool  chance(float p) { return unit() < p; }
    float bell();                                     // about 0, one wide, never past 3.5
    int   poisson(float mean);                        // how many come when `mean` are expected
};
uint32_t tradeMix(uint32_t h);
uint32_t tradeKey(const char* text);                  // the same text, the same number, for ever

// ---- days ---------------------------------------------------------------------
// The city's day 0 is a Monday and stands 290 days into the year (see kYearStart in main.cpp).
constexpr int kTradeYearStart = 290;
struct TradeDate {
    int day = 0;
    int yearDay() const { return ((day + kTradeYearStart) % 365 + 365) % 365; }
    int weekday() const { return (day % 7 + 7) % 7; }          // 0 is Monday
    bool weekend() const { return weekday() >= 5; }
    int month() const;                                // 0..11
    int dayOfMonth() const;                           // 1..31
    // Warmth of the season: -1 in the middle of January, 1 in the middle of July.
    float warmth() const;
};
const char* tradeWeekday(int weekday);
std::string tradeDateText(int day);                   // "Tue 14 Oct"

// ---- text that is kept -------------------------------------------------------------
class TradeWriter {
public:
    TradeWriter& line(const char* word);
    TradeWriter& num(int64_t v);
    TradeWriter& real(double v, int digits = 4);
    TradeWriter& word(const std::string& w);           // one word; spaces become underlines
    TradeWriter& rest(const std::string& t);           // the rest of the line as it is
    const std::string& text();
private:
    void close();
    std::string m_text;
    bool m_open = false;
};
class TradeReader {
public:
    explicit TradeReader(const std::string& text) : m_text(text) {}
    bool next();                                      // to the next line that has a word on it
    void again() { m_again = true; }                  // the next next() gives the same line once more
    bool is(const char* word) const { return m_word == word; }
    const std::string& word() const { return m_word; }
    bool more() const { return m_at < m_line.size(); }
    // A number inside its limits. What is missing or no number gives `otherwise`.
    int64_t num(int64_t lo, int64_t hi, int64_t otherwise = 0);
    double  real(double lo, double hi, double otherwise = 0);
    bool    flag() { return num(0, 1) != 0; }
    std::string token();                              // underlines are spaces again
    std::string rest();
private:
    bool raw(std::string& out);
    const std::string& m_text;
    size_t m_pos = 0, m_at = 0;
    std::string m_line, m_word;
    bool m_again = false;
};

// ---- a run of days, for the figures ------------------------------------------------
// The last N values of something, the newest last.
template <int N> struct TradeTrail {
    float v[N] = {};
    int   n = 0;
    void add(float x) {
        if (n == N) { for (int i = 1; i < N; ++i) v[i - 1] = v[i]; v[N - 1] = x; }
        else v[n++] = x;
    }
    float last() const { return n ? v[n - 1] : 0.0f; }
    float back(int k) const { return k < n ? v[n - 1 - k] : (n ? v[0] : 0.0f); }
    float mean(int over) const {
        const int k = over < n ? over : n;
        float s = 0;
        for (int i = 0; i < k; ++i) s += v[n - 1 - i];
        return k ? s / (float)k : 0.0f;
    }
    void put(TradeWriter& w) const { w.num(n); for (int i = 0; i < n; ++i) w.real(v[i], 2); }
    void get(TradeReader& r, double lo, double hi) {
        n = (int)r.num(0, N);
        for (int i = 0; i < n; ++i) v[i] = (float)r.real(lo, hi);
    }
};

} // namespace pm
