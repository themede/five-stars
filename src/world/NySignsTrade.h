// =============================================================================
//  NySignsTrade.h - who keeps shop in New York: seventy trades, what each hangs
//  over the door, puts in the window and stands on the pavement, and the names.
//
//  Every name is invented. Each carries the tongue it is in, so a quarter can be
//  Italian on one avenue and Korean on the next without anybody writing a list.
// =============================================================================
#pragma once
#include "NySignsKit.h"

namespace pm {
namespace nysign {

// How the board over the window is made.
enum class Make : int { Painted, Channel, Box, Neon, Gilt, Enamel, Count };
// What stands behind the glass.
enum class Dress : int { Shelves, Bottles, Bread, Cakes, Hats, Shoes, Books, Hams, Fish, Fruit, Jewels, Dolls, Toys, Phones, Flowers, Records,
    Frames, Lamps, Music, Tools, Curtain, Heads, Blinds, Jars, Rolls, Pots, Count };
// What stands in front of it.
enum class Goods : int { None, Fruit, Flowers, Books, Rack, Barrels, Tables, Board, Hardware, Records, Toys, Plants, Fish, Pole, Papers, Gum, Rugs,
    Chairs, Luggage, Cycles, Count };

struct Trade {
    const char* key;                  // what it is, for tests and for the map
    Make  make;
    Look  look;
    Vec3  board, ink;
    Tube  tube;                       // the neon in the window or on the blade
    Dress dress;
    Goods goods;
    unsigned where;                   // quarters it is found in, bits of Quarter
    float night;                      // how likely it is still lit at eleven
    const char* what;                 // the word for it, on the awning
    const char* says;                 // small lettering for the glass, parted by |
    const char* names;                // parted by |, "x:" in front for the tongue
};
enum Quarter : unsigned { Fine = 1, Plain = 2, Poor = 4, Works = 8, Theatre = 16, Everywhere = 31 };

const std::vector<Trade>& trades();
struct ShopName { std::string name; char tongue; };
std::vector<ShopName> namesOf(const Trade& t);
std::vector<std::string> wordsOf(const char* list);       // split at |
int  nameCount();                                         // all of them together

// The tongues a quarter speaks, most spoken first: 'e' is always among them.
const char* tonguesAt(float x, float z);
// The k-th shop along a street: a trade its quarter wants, unlike its neighbours'.
struct Shop { int trade; std::string name; uint32_t seed; };
class Directory {
public:
    Shop next(Quarter q, float x, float z, float wide);
    int  used(int trade) const { return m_count[(size_t)trade]; }
    size_t different() const;                              // names given out at least once
private:
    std::vector<int> m_count, m_last;
    std::vector<std::vector<int>> m_named;
    uint32_t m_seed = 20251u;
};

} // namespace nysign
} // namespace pm
