// The scenes: their names, the ground they need, their hours, seasons and quarters, and who
// directs them. Everything that decides what is met where is in this one table.
#include "StreetScenesStage.h"

namespace pm {
namespace {
constexpr int W = SceneWall, K = SceneKerb, D = SceneDoor;
constexpr SceneSky Any = SceneSky::Any, Dry = SceneSky::Dry, Wet = SceneSky::Rain;
constexpr uint8_t All = 127, Work = 31, End = 96, Sat = 32, Sun = 64;
constexpr int16_t Y0 = 0, Y1 = 364;
// Days of the year: 60 the first of March, 121 May, 152 June, 244 September, 305 November, 335 December.
const SceneInfo kInfo[] = {
    // name                  anchor  len   deep   from   to    w   offices old brown works kings  sky  days  year        cast
    { "hot dog cart",        K,     6.0f, 1.75f, 10.0f, 23.0f, 1.3f, { 9, 6, 2, 4, 6 }, Any, All,       Y0, Y1,      9, "a cart with a parasol, a queue that moves up, people eating beside it" },
    { "halal cart",          K,     7.0f, 2.00f, 11.0f,  3.0f, 1.2f, { 9, 6, 1, 4, 5 }, Any, All,       Y0, Y1,      9, "rice and lamb from a lit box, eaten out of foam on one's feet" },
    { "coffee cart",         K,     5.0f, 1.75f,  5.5f, 11.0f, 1.8f, { 9, 6, 4, 8, 6 }, Any, Work,      Y0, Y1,      8, "coffee and rolls, everybody in a hurry" },
    { "chestnut cart",       K,     3.4f, 1.50f, 11.0f, 21.0f, 1.3f, { 7, 4, 3, 2, 4 }, Any, All,       305, 59,     5, "chestnuts over coals, hands held to the warmth" },
    { "ices",                K,     3.4f, 1.50f, 11.0f, 20.5f, 1.5f, { 5, 7, 7, 3, 8 }, Dry, All,       121, 273,    6, "an ice trike with children round it" },
    { "fruit stand",         W,     5.0f, 1.75f,  7.5f, 20.0f, 1.4f, { 3, 9, 5, 2, 9 }, Any, All,       Y0, Y1,      6, "tiers of fruit being picked over and weighed" },
    { "tamale lady",         W|K,   3.4f, 1.25f,  5.5f, 11.0f, 1.1f, { 3, 7, 2, 8, 8 }, Any, All,       Y0, Y1,      5, "a steaming pot in a pram, and those who know her" },
    { "soup table",          W,     7.0f, 1.75f, 18.0f, 22.5f, .8f,  { 4, 6, 2, 6, 5 }, Any, All,       Y0, Y1,     10, "volunteers ladle soup for a line of people" },
    { "bread delivery",      D|W,   3.4f, 1.25f,  4.5f,  7.8f, 1.6f, { 5, 7, 6, 4, 8 }, Any, All,       Y0, Y1,      3, "a rack of loaves comes to a door that opens" },

    { "shoe shine",          W,     3.4f, 1.50f,  7.5f, 18.5f, 1.1f, { 9, 2, 0, 1, 2 }, Dry, Work,      Y0, Y1,      3, "a customer high on the chair, the cloth going" },
    { "news seller",         K|W,   3.4f, 1.00f,  6.0f, 19.0f, 1.3f, { 9, 6, 3, 4, 6 }, Any, All,       Y0, Y1,      4, "a paper held up, the headline called" },
    { "book table",          W|K,   5.0f, 1.50f, 10.0f, 20.0f, 1.0f, { 5, 7, 8, 2, 6 }, Dry, All,       Y0, Y1,      6, "secondhand books, spines up, read standing" },
    { "flower stand",        W,     5.0f, 1.50f,  8.0f, 21.0f, 1.0f, { 6, 6, 7, 1, 6 }, Any, All,       Y0, Y1,      5, "buckets of roses, somebody buying too many" },
    { "sunglasses",          W|K,   3.4f, 1.25f, 10.0f, 20.0f, 1.0f, { 8, 6, 2, 1, 6 }, Dry, All,       91, 304,     5, "tried on before a mirror the size of a hand" },
    { "scarves",             W|K,   3.4f, 1.25f, 10.0f, 20.0f, 1.1f, { 8, 6, 2, 2, 6 }, Any, All,       305, 90,     5, "scarves and woollen caps on a rail" },
    { "umbrella seller",     W|K,   3.4f, 1.00f,  7.0f, 23.0f, 3.5f, { 9, 7, 4, 3, 6 }, Wet, All,       Y0, Y1,      5, "out of nowhere at the first drop" },
    { "telescope",           K,     3.4f, 1.50f, 20.5f,  1.5f, 1.0f, { 4, 4, 7, 2, 6 }, Dry, All,       Y0, Y1,      6, "the moon for a dollar" },
    { "fir trees for sale",  W,     5.0f, 1.75f,  9.0f, 22.0f, 5.0f, { 4, 7, 9, 2, 9 }, Any, All,       335, 358,    7, "firs on a rail, one being netted, a couple who cannot agree" },
    { "palm reader",         W,     3.4f, 1.25f, 14.0f,  0.5f, .7f,  { 3, 7, 5, 1, 7 }, Dry, All,       Y0, Y1,      3, "a candle, a cloth, a hand held open" },

    { "road drill",          K,     7.0f, 2.00f,  7.0f, 17.0f, 1.3f, { 7, 6, 4, 7, 5 }, Any, Work,      Y0, Y1,      6, "a slab broken up, one drilling, one digging, one with a flag, one looking on" },
    { "cradle",              W,     5.0f, 1.25f,  8.0f, 17.5f, 1.4f, { 9, 0, 0, 2, 0 }, Dry, Work,      Y0, Y1,      3, "window cleaners on two cables, a man below keeping people off" },
    { "shop window washer",  W,     3.4f, 1.25f,  6.5f, 11.5f, 1.2f, { 6, 8, 3, 2, 8 }, Dry, All,       Y0, Y1,      1, "a pole, a bucket and long wet strokes" },
    { "traffic warden",      K,     3.4f, 1.00f,  8.0f, 19.0f, 1.1f, { 7, 7, 6, 4, 7 }, Any, Work|Sat,  Y0, Y1,      2, "a ticket being written, its owner running up" },
    { "poster pasters",      W,     3.4f, 1.00f, 21.0f,  6.5f, 1.5f, { 2, 7, 1, 9, 5 }, Dry, All,       Y0, Y1,      2, "one pastes, one keeps an eye open" },
    { "sign on a ladder",    W,     3.4f, 1.50f,  8.0f, 18.0f, 1.0f, { 5, 8, 4, 3, 8 }, Dry, Work|Sat,  Y0, Y1,      3, "bulbs changed one by one, the ladder held" },
    { "sweeping shopkeeper", W,     3.4f, 1.00f,  6.5f, 10.5f, 1.5f, { 2, 9, 4, 2, 9 }, Dry, All,       Y0, Y1,      2, "the pavement swept, a neighbour talked to" },
    { "shutter going up",    W,     3.4f, 1.00f,  6.7f,  8.2f, 6.0f, { 3, 9, 2, 3, 9 }, Any, All,       Y0, Y1,      1, "the day begins with a rattle" },
    { "shutter coming down", W,     3.4f, 1.00f, 19.6f, 21.2f, 6.0f, { 3, 9, 2, 3, 9 }, Any, All,       Y0, Y1,      1, "and ends with one" },
    { "rubbish put out",     K,     3.4f, 1.00f, 19.5f,  1.0f, 1.6f, { 5, 8, 8, 5, 7 }, Any, Work,      Y0, Y1,      1, "black bags carried to the kerb, one after another" },
    { "pavement hosed",      W|D,   5.0f, 1.25f,  5.5f,  9.0f, 1.4f, { 7, 4, 6, 1, 3 }, Dry, All,       60, 334,     2, "a porter washes his front down, others step round it" },
    { "railings painted",    W,     5.0f, 1.25f,  8.0f, 17.0f, 1.2f, { 1, 3, 9, 1, 5 }, Dry, Work,      74, 304,     2, "green paint, and somebody who has to touch it" },

    { "movers",              D|W,   7.0f, 1.75f,  8.0f, 18.5f, 1.2f, { 3, 8, 8, 2, 7 }, Dry, All,       Y0, Y1,      5, "a sofa, a piano, a mirror carried in, boxes on the pavement" },
    { "parcels",             D|W,   3.4f, 1.25f,  8.0f, 21.0f, 1.4f, { 7, 7, 8, 5, 7 }, Any, All,       Y0, Y1,      2, "a trolley of boxes at a door, a bell rung, a name signed" },
    { "puncture",            W|K,   3.4f, 1.25f, 10.0f, 23.0f, .9f,  { 6, 7, 4, 4, 7 }, Any, All,       Y0, Y1,      2, "a rider and his wheel, the dinner getting cold" },
    { "spilt oranges",       W|K,   5.0f, 1.50f,  9.0f, 20.0f, .8f,  { 5, 8, 7, 2, 8 }, Dry, All,       Y0, Y1,      4, "a bag gives way and everybody helps" },
    { "hat in the wind",     W|K,   7.0f, 1.50f,  9.0f, 19.0f, .5f,  { 7, 5, 6, 2, 5 }, Any, All,       Y0, Y1,      3, "always a yard ahead of its owner" },
    { "papers in the wind",  W|K,   7.0f, 1.50f,  8.5f, 18.0f, .5f,  { 9, 2, 1, 2, 1 }, Dry, Work,      Y0, Y1,      4, "a whole contract over the pavement" },
    { "school class",        W|K,   7.0f, 1.50f,  8.8f, 15.0f, 1.3f, { 3, 6, 8, 1, 7 }, Dry, Work,      244, 175,   14, "in pairs, hand in hand, a teacher at each end" },
    { "joggers",             W|K,   5.0f, 1.25f,  5.8f, 20.5f, .7f,  { 3, 4, 8, 3, 6 }, Dry, All,       Y0, Y1,      4, "stretching at a wall, off round the block, back again" },
    { "skateboarders",       W|K,   7.0f, 1.75f, 14.0f, 22.0f, .8f,  { 6, 6, 1, 9, 6 }, Dry, All,       60, 334,     5, "the same jump again until it is landed" },
    { "tree carriers",       W|K,   5.0f, 1.25f, 10.0f, 21.0f, 2.2f, { 3, 7, 9, 1, 8 }, Any, All,       335, 358,    2, "a fir in a net, carried home by two, put down to rest" },
    { "doorman",             D,     4.4f, 1.25f,  7.0f,  1.0f, 2.0f, { 9, 1, 6, 0, 1 }, Any, All,       Y0, Y1,      3, "a cab whistled for, luggage on a brass cart" },

    { "portrait artist",     W|K,   5.0f, 1.75f, 11.0f, 21.0f, 1.0f, { 7, 5, 6, 1, 5 }, Dry, All,       60, 334,     7, "a face in charcoal, everybody comparing" },
    { "breakers",            W,     7.0f, 2.25f, 13.0f, 22.5f, 1.3f, { 8, 8, 1, 4, 7 }, Dry, All,       60, 334,    13, "cardboard, a radio and a ring of people clapping" },
    { "living statue",       W|K,   3.4f, 1.50f, 11.0f, 20.0f, .8f,  { 8, 3, 3, 1, 4 }, Dry, All,       60, 334,     5, "moves only for coins" },
    { "magician",            W,     5.0f, 1.75f, 12.0f, 21.5f, .9f,  { 8, 5, 3, 1, 6 }, Dry, All,       60, 334,     9, "a coin out of somebody's ear" },
    { "bubble man",          W|K,   5.0f, 1.75f, 11.0f, 18.5f, .8f,  { 5, 5, 7, 1, 7 }, Dry, All,       60, 304,     7, "bubbles as big as the children after them" },
    { "television reporter", W|K,   5.0f, 2.00f,  7.0f, 23.5f, .7f,  { 9, 3, 2, 3, 3 }, Any, All,       Y0, Y1,      6, "a camera, a lamp, the same sentence four times" },
    { "wedding pictures",    W|K,   5.0f, 2.00f, 10.0f, 19.5f, .8f,  { 6, 3, 8, 5, 5 }, Dry, All,       91, 304,     4, "a photographer who is never content" },
    { "juggler",             W,     5.0f, 1.75f, 12.0f, 21.0f, .8f,  { 6, 5, 3, 1, 7 }, Dry, All,       60, 334,     8, "three, four, five, and one dropped on purpose" },
    { "carol singers",       W,     5.0f, 1.50f, 16.0f, 22.0f, 3.5f, { 7, 5, 8, 1, 6 }, Any, All,       335, 358,    9, "four with books and a lantern" },

    { "chess for money",     W|K,   5.0f, 1.75f, 10.0f, 23.5f, 1.1f, { 5, 8, 6, 2, 7 }, Dry, All,       60, 334,     7, "two boards, a clock slapped, advice for nothing" },
    { "card trick",          W,     5.0f, 1.50f, 11.0f, 19.5f, 1.0f, { 9, 5, 0, 2, 5 }, Dry, All,       Y0, Y1,      7, "three cards on a box, a friend who always wins, one who looks out" },
    { "dominoes",            W,     3.4f, 1.75f, 13.0f, 23.5f, 1.4f, { 0, 9, 2, 3, 9 }, Dry, All,       91, 304,     6, "four old men and a table that takes a beating" },
    { "double dutch",        W|K,   7.0f, 1.75f, 12.0f, 20.0f, 1.2f, { 0, 9, 6, 1, 9 }, Dry, All,       91, 304,     6, "two ropes, one jumper, everybody counting" },
    { "hopscotch",           W,     5.0f, 1.25f, 12.0f, 19.5f, 1.2f, { 0, 8, 9, 0, 9 }, Dry, All,       74, 304,     4, "chalk squares and a stone" },
    { "wall ball",           W,     3.4f, 1.75f, 12.0f, 20.5f, 1.1f, { 0, 9, 5, 5, 9 }, Dry, All,       60, 334,     3, "a rubber ball against a wall, for hours" },
    { "chairs outside",      W,     5.0f, 1.50f, 11.0f, 23.5f, 1.4f, { 0, 9, 7, 1, 9 }, Dry, All,       105, 288,    5, "folding chairs, a radio, everything known about everybody" },

    { "lost tourists",       W|K,   3.4f, 1.25f,  9.0f, 21.5f, 1.3f, { 9, 5, 5, 2, 4 }, Any, All,       Y0, Y1,      3, "a map upside down, a local who knows better" },
    { "preacher",            W|K,   5.0f, 1.75f, 10.0f, 21.0f, .9f,  { 8, 8, 1, 3, 7 }, Dry, All,       Y0, Y1,      6, "on a box, the hour is late, be kind" },
    { "petition",            W|K,   5.0f, 1.50f, 10.0f, 20.0f, 1.0f, { 7, 6, 8, 2, 7 }, Dry, All,       Y0, Y1,      5, "clipboards, and people who are late for something" },
    { "quarrel",             W|K,   3.4f, 1.25f, 11.0f,  2.0f, .7f,  { 4, 7, 5, 4, 6 }, Any, All,       Y0, Y1,      3, "a couple, all of it out loud, and then not" },
    { "smokers",             D|W,   3.4f, 1.00f,  8.5f, 22.0f, 1.3f, { 9, 5, 2, 8, 4 }, Any, All,       Y0, Y1,      4, "by the office door, five minutes" },
    { "old friends",         W|K,   3.4f, 1.25f,  8.0f, 23.0f, .9f,  { 6, 7, 7, 4, 7 }, Dry, All,       Y0, Y1,      2, "after eleven years, in the middle of the pavement" },
    { "lost keys",           K,     3.4f, 1.25f,  8.0f, 23.0f, .7f,  { 5, 7, 5, 3, 6 }, Any, All,       Y0, Y1,      3, "through the grating, fished for with gum on a string" },
    { "proposal",            W|K,   5.0f, 1.75f, 11.0f, 23.0f, .35f, { 6, 3, 7, 1, 5 }, Dry, All,       Y0, Y1,      7, "down on one knee; strangers clap" },
    { "bell ringer",         W,     3.4f, 1.25f, 10.0f, 21.0f, 3.0f, { 9, 5, 3, 1, 6 }, Any, All,       326, 358,    3, "a red kettle and a hand bell" },
    { "club queue",          W|D,   7.0f, 1.50f, 21.5f,  3.5f, 2.6f, { 4, 6, 0, 9, 5 }, Any, 16|Sat|Sun, Y0, Y1,    11, "a rope, a bouncer, a blue sign, a line that hardly moves" },
    { "night singers",       W|K,   5.0f, 1.50f, 22.5f,  4.0f, 1.6f, { 5, 8, 2, 6, 6 }, Any, All,       Y0, Y1,      3, "arm in arm, all of them out of tune" },
    { "under an awning",     W,     5.0f, 1.50f,  7.0f, 23.5f, 4.0f, { 9, 9, 7, 5, 9 }, Wet, All,       Y0, Y1,      7, "strangers pressed together, waiting for it to stop" },
    { "blown umbrella",      W|K,   3.4f, 1.25f,  7.0f, 23.0f, 2.2f, { 8, 7, 7, 5, 7 }, Wet, All,       Y0, Y1,      2, "inside out, fought with, given up" },
    { "open hydrant",        K,     7.0f, 1.75f, 12.0f, 20.0f, 2.2f, { 0, 9, 6, 2, 9 }, Dry, All,       166, 243,    8, "children in the spray of it" },
    { "puddle",              K,     3.4f, 1.25f,  8.0f, 20.0f, 1.8f, { 2, 6, 8, 1, 8 }, Wet, All,       Y0, Y1,      2, "a child, a puddle, a parent who gives in" },
};
static_assert(sizeof kInfo / sizeof kInfo[0] == (size_t)kSceneKinds, "one line for each scene, in the order of SceneKind");
}
const SceneInfo& sceneInfo(SceneKind k) { return kInfo[(size_t)k]; }

namespace streetscene {
Direct direction(SceneKind k) {
#define PM_SCENE(name) direct##name,
    static const Direct all[] = {
        PM_SCENE(HotDogs) PM_SCENE(Halal) PM_SCENE(Coffee) PM_SCENE(Chestnuts) PM_SCENE(Ices) PM_SCENE(Fruit) PM_SCENE(Tamales) PM_SCENE(Soup) PM_SCENE(Bakery)
        PM_SCENE(Shine) PM_SCENE(News) PM_SCENE(Books) PM_SCENE(Flowers) PM_SCENE(Sunglasses) PM_SCENE(Scarves) PM_SCENE(Umbrellas) PM_SCENE(Moon) PM_SCENE(Firs) PM_SCENE(Palms)
        PM_SCENE(RoadDrill) PM_SCENE(Cradle) PM_SCENE(ShopWindow) PM_SCENE(Warden) PM_SCENE(Posters) PM_SCENE(SignLadder) PM_SCENE(Sweeping) PM_SCENE(ShutterUp) PM_SCENE(ShutterDown)
        PM_SCENE(Rubbish) PM_SCENE(Hosing) PM_SCENE(Painter)
        PM_SCENE(Movers) PM_SCENE(Parcels) PM_SCENE(Puncture) PM_SCENE(Oranges) PM_SCENE(HatChase) PM_SCENE(Papers) PM_SCENE(School) PM_SCENE(Joggers) PM_SCENE(Skaters) PM_SCENE(FirCarriers) PM_SCENE(Doorman)
        PM_SCENE(Portrait) PM_SCENE(Breakers) PM_SCENE(Statue) PM_SCENE(Magician) PM_SCENE(Bubbles) PM_SCENE(Reporter) PM_SCENE(Couple) PM_SCENE(Juggler) PM_SCENE(Carols)
        PM_SCENE(Chess) PM_SCENE(CardTrick) PM_SCENE(Dominoes) PM_SCENE(DoubleDutch) PM_SCENE(Hopscotch) PM_SCENE(WallBall) PM_SCENE(Chairs)
        PM_SCENE(Tourists) PM_SCENE(Preacher) PM_SCENE(Petition) PM_SCENE(Quarrel) PM_SCENE(Smokers) PM_SCENE(OldFriends) PM_SCENE(LostKeys) PM_SCENE(Proposal) PM_SCENE(BellRinger)
        PM_SCENE(ClubQueue) PM_SCENE(NightSingers) PM_SCENE(AwningHuddle) PM_SCENE(BlownUmbrella) PM_SCENE(HydrantOpen) PM_SCENE(PuddleJump) };
#undef PM_SCENE
    static_assert(sizeof all / sizeof all[0] == (size_t)kSceneKinds, "a direction for each");
    return all[(size_t)k];
}
}
} // namespace pm
