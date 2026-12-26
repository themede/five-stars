#include "TradeKit.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace pm {

Cents shareOf(Cents sum, double share) { return (Cents)std::llround((double)sum * share); }

static std::string grouped(int64_t n) {
    std::string t = std::to_string(n);
    for (int i = (int)t.size() - 3; i > 0; i -= 3) t.insert((size_t)i, ",");
    return t;
}
std::string tradeMoney(Cents c, bool withCents) {
    const Cents a = c < 0 ? -c : c;
    std::string t = c < 0 ? "-$" : "$";
    if (withCents) {
        char b[8];
        std::snprintf(b, sizeof b, ".%02d", (int)(a % 100));
        return t + grouped(a / 100) + b;
    }
    const int64_t whole = (a + 50) / 100;
    return (whole == 0 ? "$" : t) + grouped(whole);
}
std::string tradeCount(double n) { return (n < -0.5 ? "-" : "") + grouped((int64_t)std::llround(std::fabs(n))); }
std::string tradePercent(double share, bool sign) {
    const int p = (int)std::lround(share * 100.0);
    return (sign && p > 0 ? "+" : "") + std::to_string(p) + "%";
}

// ================================= chance =====================================
uint32_t tradeMix(uint32_t h) {
    h ^= h >> 16; h *= 0x85EBCA6Bu;
    h ^= h >> 13; h *= 0xC2B2AE35u;
    return h ^ (h >> 16);
}
uint32_t tradeKey(const char* text) {
    uint32_t h = 2166136261u;
    for (; *text; ++text) h = (h ^ (uint8_t)*text) * 16777619u;
    return tradeMix(h);
}
TradeRand::TradeRand(uint32_t seed) : s(tradeMix(seed + 0x9E3779B9u)) { if (!s) s = 1; }
uint32_t TradeRand::next() {
    if (!s) s = 1;
    s ^= s << 13; s ^= s >> 17; s ^= s << 5;
    return s;
}
float TradeRand::unit() { return (float)(next() >> 8) * (1.0f / 16777216.0f); }
float TradeRand::bell() {
    // Six dice are near enough to a bell, and have ends.
    float t = 0;
    for (int i = 0; i < 6; ++i) t += unit();
    return (t - 3.0f) * 1.41421f;
}
int TradeRand::poisson(float mean) {
    if (!(mean > 0.0f)) return 0;
    if (mean > 40.0f) return std::max(0, (int)std::lround(mean + bell() * std::sqrt(mean)));
    const float stop = std::exp(-mean);
    float p = unit();
    int n = 0;
    while (p > stop && n < 200) { p *= unit(); ++n; }
    return n;
}

// ================================== days ======================================
static const int kMonthDays[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
int TradeDate::month() const {
    int d = yearDay(), m = 0;
    while (m < 11 && d >= kMonthDays[m]) d -= kMonthDays[m++];
    return m;
}
int TradeDate::dayOfMonth() const {
    int d = yearDay(), m = 0;
    while (m < 11 && d >= kMonthDays[m]) d -= kMonthDays[m++];
    return d + 1;
}
float TradeDate::warmth() const { return -std::cos(((float)yearDay() - 15.0f) * 6.2831853f / 365.0f); }
const char* tradeWeekday(int weekday) {
    static const char* const names[7] = { "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun" };
    return names[(weekday % 7 + 7) % 7];
}
std::string tradeDateText(int day) {
    static const char* const months[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
    const TradeDate d{ day };
    return std::string(tradeWeekday(d.weekday())) + " " + std::to_string(d.dayOfMonth()) + " " + months[d.month()];
}

// ================================== text ======================================
void TradeWriter::close() { if (m_open) m_text += '\n'; m_open = false; }
TradeWriter& TradeWriter::line(const char* word) { close(); m_text += word; m_open = true; return *this; }
TradeWriter& TradeWriter::num(int64_t v) { m_text += ' '; m_text += std::to_string(v); return *this; }
TradeWriter& TradeWriter::real(double v, int digits) {
    if (!std::isfinite(v)) v = 0;
    char b[64];
    std::snprintf(b, sizeof b, " %.*f", digits, v);
    m_text += b;
    return *this;
}
TradeWriter& TradeWriter::word(const std::string& w) {
    m_text += ' ';
    if (w.empty()) m_text += '_';
    for (char c : w) m_text += (c == ' ' || c == '\n' || c == '\r' || c == '\t') ? '_' : c;
    return *this;
}
TradeWriter& TradeWriter::rest(const std::string& t) {
    m_text += ' ';
    for (char c : t) m_text += (c == '\n' || c == '\r') ? ' ' : c;
    return *this;
}
const std::string& TradeWriter::text() { close(); return m_text; }

bool TradeReader::next() {
    if (m_again) { m_again = false; m_at = m_word.size(); return true; }
    while (m_pos < m_text.size()) {
        size_t end = m_text.find('\n', m_pos);
        if (end == std::string::npos) end = m_text.size();
        m_line.assign(m_text, m_pos, end - m_pos);
        m_pos = end + 1;
        if (!m_line.empty() && m_line.back() == '\r') m_line.pop_back();
        m_at = 0;
        if (raw(m_word)) return true;
    }
    m_line.clear(); m_word.clear(); m_at = 0;
    return false;
}
bool TradeReader::raw(std::string& out) {
    while (m_at < m_line.size() && m_line[m_at] == ' ') ++m_at;
    const size_t from = m_at;
    while (m_at < m_line.size() && m_line[m_at] != ' ') ++m_at;
    out.assign(m_line, from, m_at - from);
    return !out.empty();
}
int64_t TradeReader::num(int64_t lo, int64_t hi, int64_t otherwise) {
    std::string t;
    if (!raw(t)) return otherwise;
    char* end = nullptr;
    const long long v = std::strtoll(t.c_str(), &end, 10);
    if (end == t.c_str() || *end) return otherwise;
    return std::min<int64_t>(std::max<int64_t>(v, lo), hi);
}
double TradeReader::real(double lo, double hi, double otherwise) {
    std::string t;
    if (!raw(t)) return otherwise;
    char* end = nullptr;
    const double v = std::strtod(t.c_str(), &end);
    if (end == t.c_str() || *end || !std::isfinite(v)) return otherwise;
    return std::min(std::max(v, lo), hi);
}
std::string TradeReader::token() {
    std::string t;
    raw(t);
    if (t == "_") return "";
    for (char& c : t) if (c == '_') c = ' ';
    return t;
}
std::string TradeReader::rest() {
    if (m_at < m_line.size() && m_line[m_at] == ' ') ++m_at;
    std::string t = m_line.substr(std::min(m_at, m_line.size()));
    m_at = m_line.size();
    return t;
}

} // namespace pm
