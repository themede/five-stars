// HomesScreenPen.h - private to HomesScreen*.cpp: ShopMenu's ink, and words.
#pragma once
#include <string>
#include "../render/DevUI.h"

namespace pm {
namespace homeink {
const UiColor kInk(0.94f, 0.96f, 0.98f), kDim(0.60f, 0.66f, 0.74f), kGold(0.96f, 0.68f, 0.26f);
const UiColor kGood(0.47f, 0.80f, 0.52f), kBad(0.93f, 0.42f, 0.34f), kRow(0.045f, 0.058f, 0.080f, 0.88f), kRowOn(0.13f, 0.17f, 0.24f, 0.96f);
constexpr int kAll = 1000000;
}
std::string homeMoney(int dollars);          // $1,250
std::string homeHour(float hour);            // 6:30
} // namespace pm
