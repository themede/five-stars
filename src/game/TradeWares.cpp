// TradeWares.cpp - what each kind of business sells, needs and costs. See TradeFirm.h.
#include "TradeFirm.h"
#include <algorithm>

namespace pm {
namespace {
using G = Good;
Recipe of(std::initializer_list<GoodPart> l) {
    Recipe r;
    int n = 0;
    for (const GoodPart& p : l) if (n < Recipe::kParts) r.part[n++] = p;
    return r;
}
const FirmInfo kFirm[kFirmKinds] = {
    { "cart", "Food cart", "Two square metres of steel, a parasol and an onion smell that does the talking.",
      950, 45, 160, 15.5f, { 0,0,0,0,0,.05f, .25f,.55f,.60f,.35f,.45f,.90f, 1.0f,.95f,.55f,.45f,.50f,.70f, .75f,.60f,.50f,.45f,.40f,.20f },
      .95f, .75f, WorkRole::Cook, 2, 8, 20, 1.6f, .006f, 0, 0, 0, "", "customers" },
    { "stand", "News stand", "A green box with the whole world in it, and small change.",
      1700, 60, 120, 17, { .10f,.05f,.02f,.02f,.10f,.35f, .80f,1.0f,1.0f,.70f,.45f,.45f, .60f,.50f,.40f,.45f,.60f,.85f, .75f,.45f,.35f,.30f,.25f,.18f },
      .70f, .35f, WorkRole::Counter, 1, 6, 20, 6.0f, .002f, 0, 0, 0, "", "customers" },
    { "bodega", "Bodega", "Open when the rest is shut. Has one of everything, and a cat.",
      8800, 150, 420, 20, { .35f,.22f,.15f,.10f,.12f,.25f, .60f,.95f,1.0f,.65f,.50f,.65f, .90f,.80f,.55f,.60f,.75f,.90f, 1.0f,.95f,.85f,.75f,.60f,.45f },
      1.05f, .20f, WorkRole::Counter, 2, 6, 24, 5.0f, .003f, 0, 0, 0, "", "customers" },
    { "bar", "Bar", "Sixteen stools, and on each of them somebody who has been there since it was cheaper.",
      15500, 230, 900, 17.5f, { .75f,.55f,.40f,.20f,0,0, 0,0,0,0,.05f,.15f, .35f,.30f,.20f,.25f,.40f,.70f, .80f,.80f,.90f,1.0f,1.0f,.90f },
      1.35f, .12f, WorkRole::Barkeep, 3, 14, 3, 9.0f, .003f, 0, 0, 0, "", "guests" },
    { "garage", "Repair shop", "Three lifts, a calendar, and a noise nobody has found yet.",
      13200, 190, 520, 3.4f, { 0,0,0,0,0,0, .30f,.85f,1.0f,.90f,.70f,.60f, .55f,.60f,.65f,.70f,.80f,.85f, .50f,.20f,.10f,0,0,0 },
      .55f, .0f, WorkRole::Mechanic, 4, 7, 19, 12.0f, .005f, 2, 5, 90000, "lift", "cars" },
    { "cabs", "Cab firm", "A telephone, a map with pins in it, and as many yellow cars as one can keep on the road.",
      11800, 120, 700, 13, { .75f,.60f,.45f,.30f,.25f,.35f, .55f,.95f,1.0f,.75f,.60f,.60f, .70f,.70f,.60f,.65f,.75f,.95f, 1.0f,.95f,.90f,.90f,.95f,.90f },
      1.05f, -.45f, WorkRole::Driver, 6, 0, 0, 4.0f, .007f, 2, 8, 190000, "cab", "fares" },
};

const std::vector<Ware> kWares[kFirmKinds] = {
    {   // ---- cart
        { "dog", "Hot dog, onions", of({ { G::Sausage, .20f }, { G::Bread, .085f }, { G::Pickles, .02f }, { G::Cups, .015f } }), 300, 4.4f, { .8f, .4f, 1.2f, 1.1f }, -.05f, 0, 1.2f, -1, .10f },
        { "pretzel", "Warm pretzel", of({ { G::Flour, .025f }, { G::Butter, .03f }, { G::Cups, .01f } }), 200, 1.8f, { .6f, .8f, .9f, .9f }, -.1f, 0, .6f, -1, .22f },
        { "can", "Can of soda", of({ { G::Soda, .10f }, { G::Ice, .05f } }), 175, 1.6f, { .5f, .4f, 1.1f, .9f }, .55f, -.1f, .4f, -1, .42f },
        { "water", "Cold water", of({ { G::Water, .12f }, { G::Ice, .05f } }), 150, 1.1f, { .4f, .6f, 1.0f, .7f }, .8f, -.2f, .4f, -1, .25f },
        { "coffee", "Coffee in a paper cup", of({ { G::Coffee, .045f }, { G::Milk, .04f }, { G::Cups, .02f } }), 175, 2.2f, { .8f, 2.4f, .6f, .4f }, -.45f, .1f, .8f, 1, .22f },
        { "roll", "Egg on a roll", of({ { G::Eggs, .17f }, { G::Bread, .085f }, { G::Cheese, .06f }, { G::Cups, .01f } }), 425, 1.9f, { .5f, 2.2f, .3f, .1f }, -.1f, 0, 1.8f, 0, .02f },
        { "chestnut", "Chestnuts, a cone", of({ { G::Chestnuts, .28f }, { G::Cups, .01f } }), 350, 1.3f, { .4f, .2f, .8f, 1.6f }, -.95f, -.1f, .8f, 2, .10f },
        { "ice", "Lemon ice", of({ { G::Ice, .20f }, { G::Sugar, .03f }, { G::Fruit, .02f }, { G::Cups, .015f } }), 225, 1.2f, { .2f, .1f, 1.0f, 1.2f }, 1.1f, -.4f, .5f, 3, .12f },
        { "platter", "Chicken over rice", of({ { G::Chicken, .40f }, { G::Noodles, .03f }, { G::Greens, .02f }, { G::Cups, .03f } }), 700, 2.6f, { 1.2f, 0, 1.4f, 1.2f }, 0, 0, 2.4f, 4, 0 },
    },
    {   // ---- news stand
        { "paper", "Morning paper", of({ { G::Papers, .055f } }), 75, 5.0f, { .5f, 2.0f, .6f, .5f }, -.05f, -.1f, .3f, -1, .15f },
        { "magazine", "Magazine", of({ { G::Magazines, .11f } }), 325, 1.4f, { .5f, .7f, 1.0f, 1.2f }, -.05f, .1f, .6f, -1, .12f },
        { "gum", "Gum and mints", of({ { G::Sweets, .035f } }), 60, 1.8f, { 1, 1, 1, 1 }, 0, 0, .3f, -1, .50f },
        { "bar", "Chocolate bar", of({ { G::Sweets, .06f } }), 110, 1.6f, { .8f, .6f, 1.1f, 1.2f }, -.1f, 0, .3f, -1, .30f },
        { "smokes", "Cigarettes", of({ { G::Tobacco, .10f } }), 380, 2.3f, { 1.4f, 1.0f, .9f, 1.1f }, 0, 0, .5f, -1, .10f },
        { "battery", "Batteries", of({ { G::Batteries, .11f } }), 250, .5f, { .5f, .7f, 1, 1 }, -.1f, .1f, .4f, -1, .03f },
        { "brolly", "Umbrella", of({ { G::Umbrellas, .085f } }), 550, .25f, { .5f, 1, 1, 1 }, 0, 9.0f, .5f, -1, 0 },
        { "map", "Map for visitors", of({ { G::Magazines, .07f } }), 275, .7f, { .1f, .8f, 1.3f, .7f }, .2f, 0, 1.0f, -1, .02f },
        { "cold", "Bottle of water", of({ { G::Water, .12f } }), 175, 1.0f, { .4f, .6f, 1.1f, .8f }, .8f, -.2f, .3f, 1, .20f },
        { "ticket", "Lottery slip", of({ { G::Papers, .004f } }), 100, 1.7f, { .4f, .9f, .9f, 1.2f }, 0, 0, .5f, 3, .25f },
    },
    {   // ---- bodega
        { "bec", "Bacon, egg and cheese", of({ { G::Bread, .085f }, { G::Eggs, .17f }, { G::Pork, .15f }, { G::Cheese, .08f } }), 600, 2.2f, { .9f, 2.4f, .5f, .3f }, 0, 0, 2.2f, -1, .02f },
        { "hero", "Hero, cold cuts", of({ { G::Bread, .17f }, { G::Pork, .40f }, { G::Cheese, .15f }, { G::Tomatoes, .015f } }), 875, 1.7f, { .6f, .1f, 1.9f, .9f }, 0, 0, 2.2f, -1, .02f },
        { "coffee", "Coffee, regular", of({ { G::Coffee, .05f }, { G::Milk, .06f }, { G::Cups, .02f } }), 175, 2.4f, { 1.0f, 2.2f, .7f, .4f }, -.35f, .1f, .5f, -1, .35f },
        { "beer", "Bottles of beer", of({ { G::Beer, .055f } }), 725, 1.7f, { 1.4f, 0, .4f, 1.9f }, .35f, 0, .5f, -1, .08f },
        { "milk", "Milk and eggs", of({ { G::Milk, .5f }, { G::Eggs, .5f } }), 340, 1.4f, { .5f, 1.1f, .7f, 1.3f }, 0, 0, .5f, -1, .10f },
        { "tins", "Tins and packets", of({ { G::Tins, .15f }, { G::Noodles, .03f } }), 450, 1.5f, { .7f, .3f, .7f, 1.5f }, -.1f, .1f, .8f, -1, .14f },
        { "crisps", "Crisps and sweets", of({ { G::Snacks, .10f }, { G::Sweets, .03f } }), 220, 1.9f, { 1.3f, .4f, 1.0f, 1.3f }, 0, 0, .4f, -1, .35f },
        { "soda", "Soda and water", of({ { G::Soda, .11f }, { G::Water, .05f } }), 210, 1.9f, { .9f, .5f, 1.2f, 1.1f }, .5f, -.1f, .4f, -1, .35f },
        { "soap", "Soap and matches", of({ { G::Soap, .16f } }), 310, .8f, { .4f, .6f, .8f, 1.1f }, 0, 0, .5f, -1, .06f },
        { "fruit", "Fruit off the crate", of({ { G::Fruit, .06f } }), 160, 1.0f, { .3f, .9f, 1.1f, 1.0f }, .25f, -.1f, .5f, 1, .14f },
        { "flowers", "A bunch of flowers", of({ { G::Flowers, .45f } }), 850, .5f, { .5f, .3f, .7f, 1.6f }, .1f, -.1f, .8f, 2, .01f },
        { "tamale", "Hot tamales", of({ { G::Pork, .22f }, { G::Flour, .03f }, { G::Oil, .01f } }), 325, 1.2f, { 1.0f, .8f, 1.4f, 1.0f }, -.25f, 0, .8f, 3, .10f },
    },
    {   // ---- bar
        { "lager", "Draught lager", of({ { G::Beer, .015f } }), 575, 5.0f, { 1.1f, .3f, .9f, 1.0f }, .25f, 0, .7f, -1, .75f },
        { "whiskey", "Whiskey", of({ { G::Spirits, .020f } }), 875, 2.1f, { 1.4f, .1f, .5f, 1.0f }, -.2f, .05f, .7f, -1, .40f },
        { "wine", "Glass of wine", of({ { G::Wine, .023f } }), 800, 1.2f, { .7f, 0, .8f, 1.2f }, 0, 0, .7f, -1, .32f },
        { "soft", "Club soda, lime", of({ { G::Soda, .05f }, { G::Fruit, .008f } }), 250, .8f, { .5f, 1, 1, .8f }, .3f, 0, .5f, -1, .14f },
        { "nuts", "Peanuts", of({ { G::Snacks, .08f } }), 225, .5f, { 1, .2f, .7f, 1 }, 0, 0, .3f, -1, .32f },
        { "pastrami", "Pastrami on rye", of({ { G::Beef, .75f }, { G::Bread, .17f }, { G::Pickles, .05f } }), 1175, 1.4f, { .4f, 0, 2.6f, 1.2f }, 0, 0, 3.0f, 0, .10f },
        { "cocktail", "Cocktail with a name", of({ { G::Spirits, .024f }, { G::Fruit, .015f }, { G::Ice, .05f }, { G::Sugar, .01f } }), 1200, 1.3f, { 1.5f, 0, .2f, 1.1f }, .15f, 0, 2.2f, 1, .24f },
        { "stout", "Pint of stout", of({ { G::Beer, .019f } }), 725, 1.3f, { 1.0f, .1f, .7f, 1.0f }, -.35f, .05f, 1.1f, 2, .45f },
        { "stew", "Bowl of stew", of({ { G::Beef, .40f }, { G::Potatoes, .03f }, { G::Greens, .01f }, { G::Bread, .085f } }), 850, .9f, { .3f, 0, 1.9f, 1.3f }, -.6f, .1f, 1.2f, 0, .08f },
    },
    {   // ---- garage
        { "oil", "Oil change", of({ { G::MotorOil, .36f }, { G::Parts, .05f } }), 2600, 3.0f, { 0, 1, 1, 1 }, 0, 0, 38, -1, .16f },
        { "tyre", "New tyre", of({ { G::Tyres, 1.0f } }), 4900, 2.0f, { 0, 1, 1, 1 }, -.1f, .05f, 24, -1, .10f },
        { "tune", "Tune-up", of({ { G::Parts, .22f } }), 5600, 1.7f, { 0, 1.1f, 1, .8f }, 0, 0, 75, -1, .06f },
        { "brakes", "Brakes", of({ { G::Parts, .55f } }), 9400, 1.3f, { 0, 1, 1, 1 }, 0, .1f, 95, -1, .05f },
        { "glass", "Window glass", of({ { G::Glass, 1.0f } }), 5800, .7f, { 0, 1, 1, 1 }, 0, 0, 50, -1, 0 },
        { "dent", "Dents and paint", of({ { G::Paint, .55f }, { G::Tools, .03f } }), 14800, .9f, { 0, 1, 1, 1 }, .1f, 0, 190, 0, 0 },
        { "engine", "Engine out", of({ { G::Parts, 2.2f }, { G::MotorOil, .40f } }), 34500, .35f, { 0, 1, 1, 1 }, -.1f, 0, 420, 1, 0 },
        { "winter", "Winter check", of({ { G::MotorOil, .12f }, { G::Batteries, .20f } }), 3400, .9f, { 0, 1, 1, 1 }, -1.2f, 0, 35, -1, .10f },
    },
    {   // ---- cabs
        { "short", "Short hop", of({ { G::Petrol, .30f } }), 640, 5.2f, { .9f, 1.1f, 1.1f, 1.0f }, -.15f, .5f, 24, -1, 0 },
        { "cross", "Across town", of({ { G::Petrol, .75f } }), 1350, 2.8f, { 1.0f, 1.0f, 1.0f, 1.0f }, -.05f, .35f, 46, -1, 0 },
        { "bridge", "Over the bridge", of({ { G::Petrol, 1.60f } }), 2450, 1.2f, { 1.7f, .7f, .7f, 1.1f }, 0, .2f, 76, -1, 0 },
        { "field", "To the airfield", of({ { G::Petrol, 2.40f } }), 3700, .8f, { .4f, 1.6f, 1.1f, .8f }, .1f, 0, 104, -1, 0 },
        { "account", "Company account", of({ { G::Petrol, .90f } }), 2050, 1.0f, { .1f, 1.5f, 1.6f, .7f }, 0, .1f, 44, 0, 0 },
        { "wheel", "Wheelchair fare", of({ { G::Petrol, .60f } }), 1300, .5f, { .4f, 1.3f, 1.2f, .8f }, 0, .1f, 46, 2, 0 },
    },
};

const std::vector<Gear> kGear[kFirmKinds] = {
    {
        { "griddle", "Griddle", "Eggs. The queue at seven in the morning is a different queue.", 24000, .10f, .02f, .03f, 0, 0, 60 },
        { "urn", "Coffee urn", "Eleven gallons, a brass tap, and it sings.", 16000, .02f, .02f, .04f, 0, 0, 45 },
        { "roaster", "Chestnut drum", "A drum with holes, a tray of coals. One smells it before one sees it.", 9000, 0, .02f, .05f, 0, 0, 20 },
        { "chest", "Ice chest", "Keeps cold what should be cold. Lemon ice in July.", 13500, 0, .04f, .02f, .5f, 0, 30 },
        { "rice", "Second burner", "Chicken over rice, and people who come from ten streets away for it.", 31000, .04f, .04f, .08f, 0, 0, 80 },
        { "canopy", "Canopy", "Nobody queues in the rain. Under this they do.", 11000, 0, 0, .07f, 0, 0, 0 },
        { "lights", "String of lamps", "Forty small ones. In the evening it looks like a holiday.", 6500, 0, 0, .06f, 0, .05f, 25 },
        { "box", "Bolted cash box", "The old one was a biscuit tin.", 5500, 0, 0, 0, 0, .30f, 0 },
    },
    {
        { "rack", "Turning rack", "Magazines at the height of the eye. They sell themselves.", 11000, .08f, .03f, .05f, .5f, 0, 0 },
        { "cooler", "Cold case", "Water, cold, two steps from the subway.", 21000, 0, .03f, .05f, 0, 0, 90 },
        { "heater", "Heater", "For the one inside. He will be in a better mood from November to March.", 7000, .06f, .05f, .01f, 0, 0, 70 },
        { "slips", "Lottery machine", "It hums, it prints, it brings the same forty people every day.", 26000, .02f, 0, .10f, 0, 0, 40 },
        { "lamp", "Lit sign", "NEWS. One word, and it is enough.", 12500, 0, 0, .09f, 0, .05f, 50 },
        { "shutter", "Steel shutter", "It comes down at night like a full stop.", 14500, 0, 0, 0, 0, .35f, 0 },
        { "radio", "Radio", "The ball game. People stop, and people who stop buy gum.", 4500, 0, .05f, .04f, 0, 0, 10 },
    },
    {
        { "slicer", "New slicer", "Thin as paper, and twice as fast.", 34000, .16f, .05f, 0, 0, 0, 30 },
        { "crates", "Fruit stand outside", "Colour on the pavement. The awning comes with it.", 27000, 0, .05f, .10f, 0, 0, 0 },
        { "buckets", "Flower buckets", "For those who have forgotten something.", 12000, 0, .02f, .05f, 0, 0, 0 },
        { "steamer", "Tamale steamer", "Senora Ruiz brings them at six. By two they are gone.", 18500, .02f, .05f, .06f, 0, 0, 55 },
        { "fridge", "Wall of cold cases", "Everything that turns, turns later.", 62000, .03f, .06f, .03f, 2.0f, 0, 180 },
        { "mirror", "Round mirrors", "One sees the back of the shop from the till, and is seen seeing it.", 8500, 0, 0, 0, 0, .25f, 0 },
        { "safe", "Floor safe", "Under the third tile. Everybody thinks it is under the second.", 23000, 0, 0, 0, 0, .40f, 0 },
        { "neon", "Neon in the window", "OPEN, in red, and it means it.", 19000, 0, 0, .10f, 0, .05f, 70 },
        { "till", "A till that adds", "No more arithmetic aloud.", 29500, .14f, .02f, 0, 0, .10f, 15 },
    },
    {
        { "kitchen", "Kitchen", "Four burners and a window to pass things through.", 86000, 0, .06f, .10f, 1.0f, 0, 190 },
        { "shakers", "Cocktail bar", "Ice, lemons, and somebody who takes it seriously.", 47000, .02f, .06f, .10f, 0, 0, 40 },
        { "stout", "Stout tap", "It takes two minutes to pour, and nobody has ever minded.", 26000, 0, .04f, .06f, 0, 0, 20 },
        { "jukebox", "Jukebox", "A hundred and sixty songs, of which three are played.", 39000, 0, .05f, .12f, 0, 0, 45 },
        { "darts", "Dart board and lamp", "League night is Tuesday. Tuesday used to be dead.", 9500, 0, .02f, .06f, 0, 0, 10 },
        { "neon", "Neon sign", "The name, in blue, with one letter that flickers. Leave it.", 34000, 0, 0, .12f, 0, 0, 85 },
        { "booths", "Leather booths", "People who sit softly stay for another.", 68000, .06f, .10f, .08f, 0, 0, 0 },
        { "door", "Heavy door", "With a small window in it, and a bolt that can be heard.", 21000, 0, 0, 0, 0, .35f, 0 },
        { "cellar", "Cellar cooling", "Beer at the temperature beer would choose.", 44000, .03f, .08f, 0, 4.0f, 0, 120 },
    },
    {
        { "booth", "Paint booth", "Dents, and the colour to go over them.", 118000, 0, .05f, .12f, 0, 0, 160 },
        { "hoist", "Engine hoist", "For when it is not the spark plugs.", 74000, .05f, .03f, .08f, 0, 0, 40 },
        { "scope", "Test bench", "It draws a green line, and the line knows what is wrong.", 59000, .15f, .08f, .03f, 0, 0, 60 },
        { "air", "Air tools", "A wheel off in nine seconds. The street will hear of it.", 36000, .20f, 0, .02f, 0, 0, 70 },
        { "sign", "Painted wall", "A car four metres high with a smile on it.", 18000, 0, 0, .12f, 0, 0, 0 },
        { "bench", "Waiting room", "Three chairs, coffee, last year's magazines.", 13000, 0, .08f, .05f, 0, 0, 30 },
        { "fence", "Fence and dog", "The dog is called Sergeant and is a coward. Nobody knows.", 16500, 0, 0, 0, 0, .40f, 90 },
        { "racks", "Parts racks", "Every box has a number, and what is in it is what it says.", 21000, .08f, .02f, 0, 6.0f, .05f, 0 },
    },
    {
        { "ledger", "Account book", "Firms that pay at the end of the month, and do pay.", 38000, 0, .02f, .10f, 0, 0, 0 },
        { "radio", "Radio in every cab", "No more telephone boxes. A cab that has just let somebody out hears of the next one.", 96000, .24f, .03f, .06f, 0, .10f, 110 },
        { "ramp", "Ramp and straps", "Few firms have it. Those who need it tell one another.", 27000, 0, .05f, .06f, 0, 0, 0 },
        { "meter", "New meters", "They tick where everybody can see it.", 33000, .02f, .05f, 0, 0, .35f, 0 },
        { "wash", "Wash bay", "A clean cab is a dollar more on the tip and a name that gets about.", 24000, 0, .10f, .04f, 0, 0, 45 },
        { "pump", "Pump in the yard", "Petrol by the tanker, at the tanker's price.", 58000, .04f, 0, 0, 10.0f, 0, 20 },
        { "cards", "Cards in every hotel", "Somebody at the desk who says our name first.", 16000, 0, 0, .13f, 0, 0, 0 },
    },
};
}

const FirmInfo& firmInfo(FirmKind k) { return kFirm[std::min(std::max((int)k, 0), kFirmKinds - 1)]; }
const std::vector<Ware>& firmWares(FirmKind k) { return kWares[std::min(std::max((int)k, 0), kFirmKinds - 1)]; }
const std::vector<Gear>& firmGear(FirmKind k) { return kGear[std::min(std::max((int)k, 0), kFirmKinds - 1)]; }
FirmKind firmByKey(const std::string& key) {
    for (int i = 0; i < kFirmKinds; ++i) if (key == kFirm[i].key) return (FirmKind)i;
    return FirmKind::Count;
}
const char* costName(Cost c) {
    static const char* const n[kCosts] = { "Goods", "Wages", "Rent", "Power", "Repairs", "Thrown away", "Dues and fees", "Leaflets", "Missing", "Other" };
    return n[std::min(std::max((int)c, 0), kCosts - 1)];
}

} // namespace pm
