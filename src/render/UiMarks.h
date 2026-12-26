// =============================================================================
//  UiMarks.h - the game's own icons.
//
//  Each is a line drawing on a 24 x 24 grid, two units thick with round ends, written
//  as a path in UiMarks.cpp. DevUI rasterises them into its glyph atlas at the size
//  they are used at, so they are as sharp as the letters beside them and cost one quad.
//
//  All of them were drawn for this game: none comes from a font or an icon set.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>

namespace pm {

// A character of UiFont::Mark and UiFont::MarkLarge.
namespace uimark {
constexpr wchar_t kFirst = 0xE000;
enum : wchar_t {
    None = 0,
    Pin = 0xE000, Clock, Coin, Heart, Car, Walk, Phone, Map, Journal, Sliders,
    Keys, Save, Load, Leave, Play, Home, TurnLeft, TurnRight, Straight, Flag,
    Warning, Check, Cross, Left, Right, Up, Down, Sound, Eye, Screen,
    Wheel, Frame, Radio, Bus, Train, Boat, Siren, Round, Wrench, Person,
    Talk, Trophy, Lamp, Bag, Work, Hospital, Bin, Reload, Link, Globe,
    Call, Cab, Paper, Bank, Note, Camera, Bird, Watch, Cloud, Food,
    Cup, Shirt, Scissors, Weights, Ticket, Music, Gift, Chart, Erase, Plus,
    Minus,
    Umbrella,
    End
};
constexpr int kCount = (int)End - (int)kFirst;
}

// The coverage of one mark, `px` by `px`, one byte a pixel.
void rasterMark(wchar_t mark, int px, std::vector<uint8_t>& cover);

} // namespace pm
