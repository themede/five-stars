#include "NyHomesThings.h"
#include <algorithm>
#include <cstring>

namespace pm {
namespace {
using S = HomeSort;
using C = HomeCoat;
using G = HomeGift;
using A = HomeAward;

constexpr unsigned bit(HomeSlotKind k) { return 1u << (int)k; }
constexpr unsigned kBed = bit(HomeSlotKind::Bed), kSofa = bit(HomeSlotKind::Sofa), kSide = bit(HomeSlotKind::Side), kWall = bit(HomeSlotKind::Wall),
                   kTop = bit(HomeSlotKind::Top), kTable = bit(HomeSlotKind::Table), kCorner = bit(HomeSlotKind::Corner), kChair = bit(HomeSlotKind::Chair),
                   kRug = bit(HomeSlotKind::Rug);

// In the order of the ids. Add at the end.
const HomeThing kThings[] = {
    // name, what is said of it, sort, price, comfort, where, width, height, depth, coat, gift, award
    { "Mattress on the floor", "It came with the room, or nearly.", S::Beds, 40, 1, kBed, 1.05f, .40f, 2.02f, C::Cloth, G::Sleep, A::None },
    { "Folding cot", "Canvas on a steel frame. It has been to a war.", S::Beds, 75, 1.5f, kBed, .90f, .62f, 2.00f, C::Metal, G::Sleep, A::None },
    { "Iron bedstead", "Black bars and brass knobs. It tells the whole house when you turn over.", S::Beds, 260, 4, kBed, 1.50f, 1.25f, 2.12f, C::Cloth, G::Sleep, A::None },
    { "Platform bed", "Low, square and quiet.", S::Beds, 420, 5, kBed, 1.70f, .85f, 2.14f, C::Cloth, G::Sleep, A::None },
    { "Sleigh bed", "Curled at both ends. Two men and a curse to get it upstairs.", S::Beds, 780, 6.5f, kBed, 1.70f, 1.10f, 2.16f, C::Wood, G::Sleep, A::None },
    { "Four-poster", "With curtains, for whoever has something to shut out.", S::Beds, 1450, 8, kBed, 1.70f, 2.08f, 2.14f, C::Cloth, G::Sleep, A::None },
    { "Bunk bed", "The top one is yours if you are quick.", S::Beds, 310, 3.5f, kBed, 1.05f, 1.75f, 2.06f, C::Paint, G::Sleep, A::None },
    { "Buttoned bed", "A headboard like the inside of a jewel box.", S::Beds, 980, 7.5f, kBed, 1.74f, 1.35f, 2.16f, C::Cloth, G::Sleep, A::None },

    { "Two-seat sofa", "One of you, and one of whoever it is.", S::Seats, 290, 3.5f, kSofa, 1.55f, .84f, .86f, C::Cloth, G::None, A::None },
    { "Long sofa", "Long enough to sleep on after an argument.", S::Seats, 520, 5, kSofa, 2.20f, .85f, .92f, C::Cloth, G::None, A::None },
    { "Chesterfield", "Buttons, rolled arms, and the smell of a club that would not have you.", S::Seats, 1150, 7, kSofa, 2.15f, .78f, .94f, C::Leather, G::None, A::None },
    { "Daybed", "A bed by night, a mess by day.", S::Seats, 340, 4, kSofa, 2.05f, .82f, .90f, C::Cloth, G::Sleep, A::None },
    { "Crate sofa", "Four pallets and some cushions. It was free, once.", S::Seats, 95, 2, kSofa, 1.90f, .74f, .88f, C::Cloth, G::None, A::None },
    { "Chaise", "For fainting on.", S::Seats, 640, 5, kSofa, 1.80f, .92f, .74f, C::Cloth, G::Calm, A::None },
    { "Wing chair", "Keeps the draught off and the conversation out.", S::Seats, 360, 4, kChair, .75f, 1.12f, .78f, C::Leather, G::Calm, A::None },
    { "Kitchen chair", "Four legs and a back. There is always one.", S::Seats, 28, 1, kChair, .44f, .90f, .48f, C::Paint, G::None, A::None },
    { "Bentwood chair", "From a coffee house that closed.", S::Seats, 65, 1.5f, kChair, .44f, .92f, .50f, C::Wood, G::None, A::None },
    { "Rocking chair", "Someone's grandmother's. It still rocks a while after you get up.", S::Seats, 180, 3, kChair, .60f, 1.08f, .78f, C::Wood, G::Calm, A::None },
    { "Lounge chair", "Bent ply and leather. You will not get up again.", S::Seats, 890, 6, kChair, .75f, .92f, .79f, C::Leather, G::Calm, A::None },
    { "Beanbag", "It has taken the shape of someone else.", S::Seats, 45, 2, kChair | kCorner, .62f, .60f, .62f, C::Cloth, G::None, A::None },
    { "Bar stool", "It turns.", S::Seats, 55, 1, kChair | kCorner, .40f, .78f, .40f, C::Leather, G::None, A::None },
    { "Folding garden chair", "Slats, and a pinch for the careless.", S::Seats, 35, 1.2f, kChair, .48f, .84f, .55f, C::Paint, G::None, A::None },

    { "Coffee table", "For feet, chiefly.", S::Tables, 120, 2, kTable, 1.10f, .42f, .58f, C::Wood, G::None, A::None },
    { "Glass coffee table", "Shows every finger.", S::Tables, 310, 3, kTable, 1.15f, .52f, .65f, C::Metal, G::None, A::None },
    { "Trunk", "Labels of eleven ships, none of them yours.", S::Tables, 160, 2.5f, kTable, .99f, .50f, .58f, C::Leather, G::Hiding, A::None },
    { "Drop-leaf table", "Folds away when nobody comes.", S::Tables, 140, 2, kTable, 1.05f, .85f, .72f, C::Wood, G::None, A::None },
    { "Enamel kitchen table", "A red line round a white top. Cold on the elbows.", S::Tables, 110, 2, kTable, 1.10f, .86f, .72f, C::Paint, G::Cooking, A::None },
    { "Round table", "Nobody sits at the head of it.", S::Tables, 230, 2.5f, kTable, .80f, .92f, .80f, C::Wood, G::None, A::None },
    { "Trestle table", "A door on two horses, planed.", S::Tables, 190, 2.5f, kTable, 1.30f, .96f, .78f, C::Wood, G::None, A::None },
    { "Long oak table", "Eight could eat here. Eight never have.", S::Tables, 560, 4, kTable, 1.72f, 1.03f, .95f, C::Wood, G::Cooking, A::None },
    { "Card table", "Green cloth, one short leg, and a folded matchbook.", S::Tables, 85, 1.8f, kTable, .80f, .76f, .80f, C::Wood, G::None, A::None },
    { "Pedal sewing machine", "A table now. The treadle still goes.", S::Tables, 210, 2.5f, kTable | kSide, .95f, 1.02f, .46f, C::Wood, G::None, A::None },

    { "Tall bookcase", "Six shelves. Two of them read.", S::Storage, 260, 3.5f, kSide, 1.00f, 2.05f, .32f, C::Wood, G::Calm, A::None },
    { "Low bookcase", "The top is where the keys go.", S::Storage, 140, 2.5f, kSide, 1.30f, .90f, .32f, C::Wood, G::Calm, A::None },
    { "Chest of drawers", "The third one sticks.", S::Storage, 180, 2, kSide, .95f, 1.02f, .46f, C::Wood, G::Hiding, A::None },
    { "Painted dresser", "Plates above, everything else below.", S::Storage, 320, 3, kSide, 1.25f, 1.95f, .45f, C::Paint, G::Cooking, A::None },
    { "Steel lockers", "Three, from a school. One has a name in it.", S::Storage, 130, 1.5f, kSide, .95f, 1.85f, .46f, C::Metal, G::Hiding, A::None },
    { "Filing cabinet", "Four drawers of nothing in order.", S::Storage, 90, 1, kSide | kCorner, .47f, 1.32f, .62f, C::Metal, G::Hiding, A::None },
    { "Roll-top desk", "Thirty small drawers and one you find in the second year.", S::Storage, 690, 4.5f, kSide, 1.30f, 1.17f, .64f, C::Wood, G::Hiding, A::None },
    { "Sideboard", "Long, low, with doors that slide.", S::Storage, 480, 4, kSide, 1.60f, 1.01f, .45f, C::Wood, G::None, A::None },
    { "Drinks cabinet", "Open it and it lights up.", S::Storage, 390, 3.5f, kSide, .90f, 1.30f, .42f, C::Wood, G::Calm, A::None },
    { "Coat stand", "It looks like somebody, at night.", S::Storage, 60, 1, kCorner, .56f, 1.80f, .56f, C::Wood, G::None, A::None },
    { "Milk crates", "Six of them, borrowed.", S::Storage, 20, .8f, kSide, 1.02f, 1.02f, .34f, C::Paint, G::None, A::None },

    { "Standing lamp", "A shade with a fringe and a chain to pull.", S::Lamps, 95, 2.5f, kCorner, .46f, 1.62f, .46f, C::Shade, G::Calm, A::None },
    { "Arc lamp", "Leans over you like a nurse.", S::Lamps, 280, 3.5f, kCorner, .61f, 1.96f, .61f, C::Metal, G::Calm, A::None },
    { "Paper lantern", "A moon on a stick.", S::Lamps, 40, 2, kCorner, .46f, 1.50f, .46f, C::None, G::Calm, A::None },
    { "Tripod lamp", "Once lit a studio.", S::Lamps, 220, 3, kCorner, .60f, 1.66f, .60f, C::Shade, G::Calm, A::None },
    { "Table lamp", "A china foot and a pleated shade.", S::Lamps, 45, 1.5f, kTop, .30f, .48f, .30f, C::Shade, G::Calm, A::None },
    { "Desk lamp", "Two arms and three springs.", S::Lamps, 55, 1.5f, kTop, .30f, .48f, .32f, C::Metal, G::None, A::None },
    { "Glass dragonfly lamp", "Forty pieces of coloured glass, one replaced.", S::Lamps, 460, 4, kTop, .34f, .50f, .34f, C::None, G::Calm, A::None },
    { "Lava lamp", "It is doing it again.", S::Lamps, 50, 2, kTop, .14f, .42f, .14f, C::Paint, G::Calm, A::None },
    { "Neon sign", "It says OPEN. Nobody ever turned it off.", S::Lamps, 240, 3, kWall, 1.05f, .42f, .10f, C::Paint, G::None, A::None },
    { "String of bulbs", "Twelve, and one is always out.", S::Lamps, 25, 1.8f, kWall, 1.18f, .50f, .10f, C::None, G::Calm, A::None },

    { "Rag rug", "Everybody's old shirts, going round.", S::Rugs, 45, 1.5f, kRug, 1.40f, .03f, 1.40f, C::Weave, G::None, A::None },
    { "Persian carpet", "From somewhere else, by way of a fire sale.", S::Rugs, 680, 5, kRug, 2.00f, .03f, 1.48f, C::Weave, G::Calm, A::None },
    { "Striped runner", "Points at the door.", S::Rugs, 80, 1.8f, kRug, 1.95f, .03f, .75f, C::Weave, G::None, A::None },
    { "Chequered rug", "You will move diagonally.", S::Rugs, 150, 2.4f, kRug, 1.92f, .03f, 1.44f, C::Weave, G::None, A::None },
    { "Round shag rug", "Things have been lost in it.", S::Rugs, 130, 2.4f, kRug, 1.50f, .05f, 1.50f, C::Weave, G::None, A::None },
    { "Sunburst rug", "Straight out of a cinema foyer.", S::Rugs, 260, 3.2f, kRug, 2.00f, .03f, 1.48f, C::Weave, G::None, A::None },

    { "Rubber plant", "Thrives on neglect. You will get on.", S::Plants, 35, 2, kCorner, .60f, 1.45f, .60f, C::Pot, G::Calm, A::None },
    { "Parlour palm", "Waves at the radiator.", S::Plants, 70, 2.5f, kCorner, .62f, 1.70f, .62f, C::Pot, G::Calm, A::None },
    { "Tall cactus", "Do not back into it.", S::Plants, 55, 1.8f, kCorner, .52f, 1.52f, .40f, C::Pot, G::None, A::None },
    { "Lemon tree", "One lemon, so far.", S::Plants, 120, 3, kCorner, .62f, 1.60f, .62f, C::Pot, G::Calm, A::None },
    { "Snake plant", "Swords, in a pot.", S::Plants, 25, 1.5f, kCorner | kTop, .30f, .54f, .30f, C::Pot, G::None, A::None },
    { "Pot of geraniums", "Red, whatever the month.", S::Plants, 12, 1.2f, kTop, .34f, .36f, .30f, C::Pot, G::Calm, A::None },
    { "Kitchen herbs", "Basil, thyme, and one that did not make it.", S::Plants, 15, 1.2f, kTop, .52f, .26f, .16f, C::Pot, G::Cooking, A::None },
    { "Little pine", "A hundred years old and as high as a bottle.", S::Plants, 190, 3, kTop, .46f, .40f, .30f, C::Pot, G::Calm, A::None },

    { "Bridge at evening", "Somebody painted it from the ferry, quickly.", S::Pictures, 140, 2.5f, kWall, 1.10f, .75f, .05f, C::Frame, G::None, A::None },
    { "Water towers", "Four of them, like people waiting.", S::Pictures, 110, 2, kWall, .80f, .62f, .05f, C::Frame, G::None, A::None },
    { "Squares and one circle", "It is worth more than the wall it hangs on, they say.", S::Pictures, 420, 3.5f, kWall, .90f, .90f, .05f, C::Frame, G::None, A::None },
    { "Portrait of an aunt", "Not yours. She watches the door.", S::Pictures, 90, 2, kWall, .60f, .78f, .05f, C::Frame, G::None, A::None },
    { "Boats in fog", "Mostly fog.", S::Pictures, 160, 2.5f, kWall, 1.18f, .60f, .05f, C::Frame, G::Calm, A::None },
    { "Map of the two boroughs", "With the coffee ring where the ferry is.", S::Pictures, 60, 2, kWall, 1.00f, .80f, .05f, C::Frame, G::None, A::None },
    { "Prize-fight poster", "Friday, eight rounds. The names have run.", S::Pictures, 35, 1.5f, kWall, .56f, .80f, .05f, C::Frame, G::None, A::None },
    { "Three small prints", "A pear, a pear, a different pear.", S::Pictures, 75, 2, kWall, 1.15f, .46f, .05f, C::Frame, G::None, A::None },
    { "Large drips", "He used a stick.", S::Pictures, 950, 5, kWall, 1.38f, .80f, .05f, C::Frame, G::None, A::None },
    { "Round mirror", "Makes the room twice as empty.", S::Pictures, 85, 2, kWall, .75f, .75f, .06f, C::Frame, G::None, A::None },

    { "Coffee pot", "Eight sides. It talks when it is ready.", S::Kitchen, 30, 1.5f, kTop, .24f, .26f, .16f, C::Metal, G::Cooking, A::None },
    { "Toaster", "Two slices, one side at a time.", S::Kitchen, 35, 1.2f, kTop, .34f, .24f, .20f, C::Paint, G::Cooking, A::None },
    { "Copper pans", "On a rail, largest to least.", S::Kitchen, 190, 3, kWall, 1.10f, .62f, .10f, C::None, G::Cooking, A::None },
    { "Stand mixer", "Weighs what a child weighs.", S::Kitchen, 160, 2.5f, kTop, .26f, .38f, .34f, C::Paint, G::Cooking, A::None },
    { "Bowl of fruit", "The oranges are real.", S::Kitchen, 14, 1, kTop, .36f, .24f, .34f, C::Pot, G::Cooking, A::None },
    { "Knife block", "Five, and a gap.", S::Kitchen, 70, 1.5f, kTop, .16f, .32f, .24f, C::Wood, G::Cooking, A::None },
    { "Kitchen clock", "Four minutes fast, on purpose.", S::Kitchen, 28, 1.5f, kWall, .36f, .36f, .06f, C::Paint, G::None, A::None },

    { "Record player", "In its own case. The record goes round as long as you like.", S::Music, 210, 4, kTop, .44f, .40f, .34f, C::Leather, G::Music, A::None },
    { "Gramophone", "The horn came off a different one.", S::Music, 380, 4.5f, kTop, .46f, .55f, .34f, C::Metal, G::Music, A::None },
    { "Upright piano", "Middle C sticks in August.", S::Music, 1250, 7, kSide, 1.48f, 1.25f, .62f, C::Wood, G::Music, A::None },
    { "Guitar on a stand", "Three chords live in it.", S::Music, 170, 3, kCorner, .44f, 1.12f, .42f, C::Wood, G::Music, A::None },
    { "Double bass", "The only thing here taller than the rent.", S::Music, 890, 5, kCorner, .62f, 1.88f, .50f, C::Wood, G::Music, A::None },
    { "Drum kit", "The neighbours have been told.", S::Music, 520, 4, kTable, 1.28f, 1.24f, .82f, C::Paint, G::Music, A::None },
    { "Valve radio", "It warms up first, like people.", S::Music, 95, 2.5f, kTop, .46f, .34f, .24f, C::Wood, G::Music, A::None },
    { "Saxophone", "On a hook, waiting for eleven o'clock.", S::Music, 340, 3, kWall, .34f, .78f, .12f, C::None, G::Music, A::None },

    { "Aquarium", "Seven fish. They go round, and so will your thoughts.", S::Curios, 420, 6, kSide, 1.12f, 1.32f, .42f, C::Wood, G::Calm, A::None },
    { "Train set", "A loop, a tunnel, a town. It runs.", S::Curios, 560, 6, kTable, 1.30f, .98f, .78f, C::Paint, G::Calm, A::None },
    { "Grandfather clock", "It was here before the house was.", S::Curios, 760, 5, kSide | kCorner, .50f, 2.00f, .30f, C::Wood, G::Calm, A::None },
    { "Globe", "With two countries that no longer are.", S::Curios, 150, 2.5f, kTop | kCorner, .30f, .44f, .30f, C::Wood, G::None, A::None },
    { "Telescope", "For the stars. Of course for the stars.", S::Curios, 330, 4, kCorner, .61f, 1.55f, .61f, C::Metal, G::Calm, A::None },
    { "Typewriter", "The e is worn away.", S::Curios, 120, 2, kTop, .40f, .24f, .33f, C::Paint, G::None, A::None },
    { "Ship in a bottle", "Nobody will tell you how.", S::Curios, 85, 2, kTop, .42f, .20f, .16f, C::Wood, G::None, A::None },
    { "Pinball table", "Three balls. It remembers the best score, and whose.", S::Curios, 980, 6, kSide, .68f, 1.72f, .66f, C::Paint, G::Calm, A::None },
    { "Cat on a cushion", "It chose you. There is no returning it.", S::Curios, 60, 5, kChair | kCorner, .52f, .32f, .44f, C::Cloth, G::Calm, A::None },

    { "Pool cup", "For a frame won at the tables.", S::Trophies, 0, 3, kTop, .24f, .42f, .20f, C::None, G::None, A::Pool },
    { "Marble king", "For beating the best board in the park.", S::Trophies, 0, 4, kTop, .20f, .46f, .20f, C::None, G::None, A::Chess },
    { "Dartboard with a note", "Checked out, and somebody signed it.", S::Trophies, 0, 3, kWall, .60f, .60f, .10f, C::None, G::None, A::Darts },
    { "Signed ball", "From the round nobody believed.", S::Trophies, 0, 3, kTop, .28f, .32f, .28f, C::None, G::None, A::Hoop },
    { "The big one, stuffed", "It was longer. It is always longer.", S::Trophies, 0, 3.5f, kWall, .95f, .42f, .13f, C::None, G::None, A::Fish },
    { "Cab roof light", "Off duty, for good.", S::Trophies, 0, 3, kTop, .52f, .24f, .20f, C::None, G::None, A::Cab },
    { "Courier's bag", "On the nail where it was hung the last day.", S::Trophies, 0, 2.5f, kWall, .52f, .74f, .14f, C::None, G::None, A::Parcels },
    { "Silver wheel", "First over the bridge.", S::Trophies, 0, 4, kTop, .34f, .44f, .16f, C::None, G::None, A::Race },
    { "Case of finds", "Everything the city had dropped.", S::Trophies, 0, 4, kWall, .98f, .62f, .08f, C::None, G::None, A::Finds },
    { "Framed front page", "You are in the photograph, at the edge.", S::Trophies, 0, 5, kWall, .62f, .82f, .05f, C::None, G::None, A::Story },
};
constexpr int kCount = (int)(sizeof kThings / sizeof kThings[0]);

const HomeLook kLooks[(int)HomeCoat::Count][kHomeLooks] = {
    { { "as it is", { .5f, .5f, .5f }, { .3f, .3f, .3f } }, { "as it is", { .5f, .5f, .5f }, { .3f, .3f, .3f } }, { "as it is", { .5f, .5f, .5f }, { .3f, .3f, .3f } }, { "as it is", { .5f, .5f, .5f }, { .3f, .3f, .3f } } },
    { { "moss", { .13f, .19f, .09f }, { .40f, .34f, .18f } }, { "rust", { .42f, .12f, .05f }, { .60f, .47f, .29f } }, { "midnight", { .045f, .075f, .17f }, { .44f, .46f, .48f } }, { "oatmeal", { .53f, .47f, .36f }, { .22f, .28f, .27f } } },
    { { "oak", { .42f, .26f, .12f }, { .30f, .18f, .08f } }, { "walnut", { .17f, .090f, .045f }, { .11f, .058f, .030f } }, { "cherry", { .33f, .105f, .050f }, { .22f, .068f, .034f } }, { "ebony", { .040f, .034f, .031f }, { .10f, .085f, .070f } } },
    { { "white", { .66f, .65f, .60f }, { .50f, .06f, .04f } }, { "red", { .50f, .055f, .035f }, { .68f, .63f, .50f } }, { "sea green", { .17f, .39f, .33f }, { .67f, .63f, .52f } }, { "yellow", { .70f, .47f, .07f }, { .12f, .13f, .14f } } },
    { { "tan", { .38f, .19f, .075f }, { .24f, .12f, .05f } }, { "oxblood", { .20f, .030f, .026f }, { .13f, .020f, .018f } }, { "black", { .035f, .033f, .033f }, { .09f, .085f, .08f } }, { "bottle green", { .035f, .10f, .055f }, { .025f, .065f, .035f } } },
    { { "steel", { .42f, .44f, .46f }, { .20f, .21f, .22f } }, { "brass", { .55f, .39f, .13f }, { .32f, .22f, .08f } }, { "black iron", { .045f, .047f, .050f }, { .16f, .16f, .17f } }, { "army green", { .14f, .17f, .09f }, { .30f, .31f, .24f } } },
    { { "cream", { .72f, .62f, .42f }, { .52f, .36f, .11f } }, { "red", { .58f, .10f, .05f }, { .05f, .05f, .05f } }, { "green", { .14f, .36f, .20f }, { .52f, .36f, .11f } }, { "blue", { .14f, .26f, .48f }, { .60f, .60f, .58f } } },
    { { "clay", { .48f, .20f, .10f }, { .40f, .16f, .08f } }, { "white glaze", { .68f, .68f, .64f }, { .10f, .20f, .42f } }, { "blue glaze", { .06f, .17f, .36f }, { .60f, .60f, .56f } }, { "black", { .05f, .05f, .052f }, { .40f, .30f, .12f } } },
    { { "madder", { .34f, .050f, .040f }, { .60f, .48f, .30f } }, { "indigo", { .050f, .090f, .22f }, { .58f, .55f, .47f } }, { "forest", { .070f, .16f, .090f }, { .62f, .53f, .31f } }, { "ash", { .20f, .20f, .20f }, { .62f, .60f, .55f } } },
    { { "gilt", { .56f, .40f, .13f }, { .34f, .23f, .07f } }, { "black", { .040f, .040f, .042f }, { .10f, .10f, .10f } }, { "pine", { .52f, .36f, .19f }, { .38f, .25f, .13f } }, { "white", { .68f, .67f, .63f }, { .50f, .49f, .46f } } },
};
}

int homeThings() { return kCount; }
const HomeThing& homeThing(int id) { return kThings[std::min(std::max(id, 0), kCount - 1)]; }
const HomeLook& homeLook(HomeCoat c, int look) { return kLooks[(int)c][std::min(std::max(look, 0), kHomeLooks - 1)]; }
int homeFind(const char* name) {
    for (int i = 0; i < kCount; ++i) if (!std::strcmp(kThings[i].name, name)) return i;
    return -1;
}
bool homeClash(const HomePlaced& a, const HomePlaced& b) {
    if (a.home != b.home || a.slot == b.slot) return a.home == b.home;
    const HomePlan& p = homePlan(a.home);
    Vec3 lo[2], hi[2];
    int i = 0;
    for (const HomePlaced* q : { &a, &b }) {
        HomeSlot s = p.slots[(size_t)q->slot];
        const HomeThing& t = homeThing(q->thing);
        if (s.kind == HomeSlotKind::Rug) return false;
        s.w = t.w; s.d = t.d; s.h = t.h;
        s.box(lo[i], hi[i]); ++i;
    }
    const float e = .01f;
    return lo[0].x < hi[1].x - e && lo[1].x < hi[0].x - e && lo[0].y < hi[1].y - e && lo[1].y < hi[0].y - e && lo[0].z < hi[1].z - e && lo[1].z < hi[0].z - e;
}
const char* homeSortName(HomeSort s) {
    static const char* const n[(int)HomeSort::Count] = { "Beds", "Seats", "Tables", "Storage", "Lamps", "Rugs", "Plants", "Pictures", "Kitchen", "Music", "Curios", "Trophies" };
    return n[(int)s];
}

} // namespace pm
