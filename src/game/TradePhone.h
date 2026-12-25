// TradePhone.h - what the handset's bank page shows of the economy. Plain numbers, whole dollars, so the phone needs nothing of Trade.
#pragma once
#include <string>
#include <vector>

namespace pm {
struct PhoneMoney {
    struct Firm { std::string name, note; int left = 0; bool bad = false; };       // left: what yesterday brought
    int account = 0, savings = 0, owed = 0, worth = 0, friday = 0;
    std::string tax, trade;                            // the next form; what one is called at a counter
    std::vector<Firm> firms;
};
} // namespace pm
