// TradeCauses.cpp - what can push the market about. See TradeMarket.h.
#include "TradeMarket.h"
#include "CityEvents.h"

namespace pm {

const std::vector<CauseInfo>& tradeCauses() {
    using G = Good;
    constexpr G none = G::Count;
    constexpr int kFarms = (int)GoodFrom::Farms, kBoats = (int)GoodFrom::Boats, kHarbour = (int)GoodFrom::Harbour, kWorks = (int)GoodFrom::Works,
                  kCity = (int)GoodFrom::City, kRail = (int)GoodFrom::Rail;
    static const std::vector<CauseInfo> all = {
        // ---- roads that shut
        { "docks", "Dockers walk out", "Four hundred men left the piers at noon over a tea break. Coffee, sugar and cloth stay in the holds.",
          "The dockers are back. They have won eight minutes.", "dock strike", kHarbour, { none, none, none, none }, .25f, 1.0f, 4, 11, .8f, 0, 364 },
        { "fog", "Harbour shut by fog", "Nine freighters are anchored off the point, sounding their horns at one another.",
          "The fog has lifted. The harbour is taking ships again.", "fog in the harbour", kHarbour, { none, none, none, none }, .40f, 1.0f, 2, 4, 1.2f, 270, 90 },
        { "rails", "Goods yard at a standstill", "A points failure west of the river has every goods train waiting for one man and his oil can.",
          "Goods trains are running to time, or as near as they ever did.", "goods yard shut", kRail, { none, none, none, none }, .30f, 1.0f, 2, 6, 1.0f, 0, 364 },
        { "gale", "Fishing fleet stays in", "With the wind where it is no skipper will go out, and the one who would has no crew.",
          "The boats are out, and the first of them are back.", "boats kept in", kBoats, { none, none, none, none }, .12f, 1.0f, 2, 5, 1.3f, 240, 110 },
        { "glut", "A sea full of mackerel", "The boats came home so low in the water that people on the pier applauded.",
          "The mackerel have moved on.", "a great catch", kBoats, { none, none, none, none }, 2.0f, 1.0f, 3, 6, 1.0f, 120, 290 },
        { "lorries", "Lorry drivers down tools", "No milk, no greens, nothing green at all. The drivers want a heater in the cab, and it is hard to argue.",
          "The lorries roll. They have heaters.", "lorry strike", kFarms, { none, none, none, none }, .30f, 1.0f, 3, 7, .7f, 0, 364 },
        { "works", "Works go to a three-day week", "The big plant over the river is short of steam. Everything in a packet will be short of a packet.",
          "Steam is up again over the river.", "three-day week", kWorks, { none, none, none, none }, .50f, 1.0f, 6, 14, .6f, 0, 364 },
        { "bakers", "Bakers' oven men on strike", "There is flour and there is yeast. There is nobody who will get up at two to put them together.",
          "Bread again. People queued to smell it.", "bakers' strike", kCity, { G::Bread, none, none, none }, .20f, 1.1f, 2, 5, .8f, 0, 364 },
        { "press", "Presses stopped", "The paper mill has sent the wrong size. Yesterday's news will have to do.",
          "Fresh papers on the stands.", "presses stopped", kCity, { G::Papers, G::Magazines, none, none }, .25f, 1.0f, 1, 3, .7f, 0, 364 },
        { "brewery", "Brewery tests its new vat", "It held for eleven minutes. Several streets smell wonderful.",
          "The old vat is back in use.", "the vat burst", kCity, { G::Beer, none, none, none }, .35f, 1.0f, 4, 9, .6f, 0, 364 },
        // ---- fields and orchards
        { "frost", "Late frost upstate", "It took the blossom in one night. Fruit will be a luxury this month, and greens not much less.",
          "New greens are coming down the river.", "late frost", -1, { G::Fruit, G::Greens, G::Tomatoes, G::Flowers }, .45f, 1.0f, 8, 18, 1.0f, 85, 135 },
        { "drought", "Six weeks without rain", "The farmers have stopped looking at the sky. It only encourages it.",
          "Rain upstate. A farmer was seen to smile.", "drought", -1, { G::Greens, G::Tomatoes, G::Potatoes, G::Milk }, .55f, 1.05f, 10, 22, .8f, 170, 240 },
        { "bumper", "Tomatoes by the lorry load", "The best harvest anybody can remember. Growers are giving them to the pigs, and the pigs are leaving some.",
          "The last of the great harvest is in tins.", "a great harvest", -1, { G::Tomatoes, G::Greens, G::Fruit, none }, 1.7f, 1.0f, 8, 16, 1.0f, 200, 265 },
        { "hens", "Hens have stopped laying", "Something is going round the coops. The hens are said to look perfectly well and to be doing it on purpose.",
          "The hens have thought better of it.", "sick hens", -1, { G::Eggs, G::Chicken, none, none }, .40f, 1.0f, 8, 20, .8f, 0, 364 },
        { "beanblight", "Rust in the coffee hills", "A leaf disease has the growers worried, and the whole of the city's offices rather more so.",
          "New coffee from the other side of the mountain.", "coffee blight", -1, { G::Coffee, none, none, none }, .45f, 1.0f, 10, 25, .7f, 0, 364 },
        { "hogs", "Too many pigs", "Somebody counted wrong in the spring. Bacon will be cheap for as long as nobody counts again.",
          "Pigs are the right number.", "too many pigs", -1, { G::Pork, G::Sausage, none, none }, 1.6f, 1.0f, 8, 18, .8f, 0, 364 },
        { "cattle", "Ranchers hold back", "They say the price of beef is an insult. They are waiting to be insulted less.",
          "The cattle trains are full again.", "ranchers hold back", -1, { G::Beef, none, none, none }, .50f, 1.0f, 7, 15, .7f, 0, 364 },
        { "sugarship", "Two sugar ships at once", "They raced across the ocean and tied. Sugar is being stacked in a dance hall.",
          "The dance hall is a dance hall again.", "two sugar ships", -1, { G::Sugar, none, none, none }, 1.9f, 1.0f, 6, 12, .7f, 0, 364 },
        { "refinery", "Fire at the refinery", "It is out, and nobody was hurt, but there will be queues at the pumps.",
          "The refinery is running.", "refinery fire", -1, { G::Petrol, G::MotorOil, none, none }, .45f, 1.05f, 5, 12, .8f, 0, 364 },
        { "oilglut", "Tankers with nowhere to go", "There is so much petrol about that the harbour has started to lend it out.",
          "The tankers have gone home empty.", "too much petrol", -1, { G::Petrol, G::MotorOil, none, none }, 1.6f, 1.0f, 6, 14, .7f, 0, 364 },
        // ---- what people take into their heads
        { "heat", "The city melts", "Ninety in the shade, and the shade is taken. Anything cold can name its price.",
          "A breeze at last. People are putting their shirts back on.", "heat wave", -1, { G::Ice, G::Water, G::Soda, G::Beer }, 1.0f, 1.65f, 3, 7, 0, 0, 364 },
        { "cold", "Colder than anyone remembers", "The old men say it was colder once. Nobody believes them. Coats, soup and coffee are going fast.",
          "It has thawed. The gutters are running.", "bitter cold", -1, { G::Coffee, G::Tea, G::Cloth, G::Chestnuts }, 1.0f, 1.55f, 3, 7, 0, 0, 364 },
        { "snowed", "City snowed in", "The ploughs are out. So is one of the ploughs that was sent for the ploughs. Lorries from upstate have turned back.",
          "The roads upstate are open.", "roads snowed up", kFarms, { none, none, none, none }, .40f, 1.0f, 1, 3, 0, 0, 364 },
        { "deluge", "Umbrellas at a premium", "It has rained for three days. A man on the avenue was offered his own price for his umbrella, and his seat.",
          "The sun. People are pointing at it.", "days of rain", -1, { G::Umbrellas, G::Coffee, none, none }, 1.0f, 1.80f, 2, 4, 0, 0, 364 },
        { "sniffles", "Half the city has a cold", "The other half is on the bus with it. Chemists report a run on everything that tastes nasty.",
          "The city breathes through its nose again.", "colds about", -1, { G::Medicine, G::Tea, G::Fruit, none }, 1.0f, 1.55f, 7, 16, 1.0f, 310, 80 },
        { "fad", "Everybody wants pickles", "A dancer said on the wireless that she eats nothing else. By lunchtime there was not one to be had downtown.",
          "The dancer has said she never liked pickles.", "a fad", -1, { G::Pickles, none, none, none }, 1.0f, 2.6f, 5, 12, .6f, 0, 364 },
        { "diet", "Doctor says fish", "A book by a thin doctor is in every window. Fishmongers have bought him a drink.",
          "The thin doctor was seen with a chop.", "the fish diet", -1, { G::Fish, G::Greens, none, none }, 1.0f, 1.5f, 8, 18, .6f, 0, 364 },
        { "teetotal", "A dry month", "The preachers have asked for thirty days, and a surprising number of people are trying it out of curiosity.",
          "The dry month is over. It was four days short.", "the dry month", -1, { G::Beer, G::Spirits, G::Wine, none }, 1.0f, .60f, 12, 26, .5f, 0, 50 },
        { "scandal", "Mayor's brother-in-law resigns", "Of what, nobody can say, but the papers are full of it and the papers are sold out.",
          "The mayor's brother-in-law has a new post.", "a scandal", -1, { G::Papers, G::Magazines, none, none }, 1.0f, 1.7f, 3, 7, 1.0f, 0, 364 },
        { "burglars", "A run of burglaries", "They take the radio and leave the television, which has hurt some feelings. Everybody is buying locks and lamps.",
          "Three men and a van have been asked to explain themselves.", "burglaries", -1, { G::Tools, G::Batteries, G::Glass, none }, 1.0f, 1.5f, 5, 12, .7f, 0, 364 },
        // ---- the calendar and the streets
        { "feast", "The week of the great dinner", "Every oven in the city is spoken for. There is a waiting list for potatoes.",
          "Everybody is eating it cold.", "the great dinner", -1, { G::Potatoes, G::Chicken, G::Butter, G::Flour }, 1.15f, 1.45f, 6, 6, 0, 322, 322 },
        { "gifts", "Shops open late for presents", "The avenue is one long queue with parcels in it.",
          "The queues are back, with the same parcels, to change them.", "presents", -1, { G::Records, G::Books, G::Radios, G::Sweets }, 1.2f, 1.75f, 16, 16, 0, 342, 342 },
        { "hearts", "Roses sold by the petal", "It is the fourteenth tomorrow, and a great many people have just remembered.",
          "There are roses in the bins on every corner.", "sweethearts' day", -1, { G::Flowers, G::Sweets, none, none }, 1.1f, 2.3f, 3, 3, 0, 42, 42 },
        { "parade", "Crowds for the parade", "Anything on a stick, in a bun or in a paper cup.", "The sweepers have been through.",
          "the parade", -1, { G::Sausage, G::Soda, G::Sweets, G::Bread }, 1.0f, 1.30f, 1, 1, 0, 0, 364 },
        { "race", "The marathon", "Forty thousand people who will drink anything.", "The last runner is in. He stopped for lunch.",
          "the marathon", -1, { G::Water, G::Fruit, G::Cups, none }, 1.0f, 1.45f, 1, 1, 0, 0, 364 },
        { "fair", "Street fair", "Shut to cars, open to sausages.", "The street has its cars again.",
          "a street fair", -1, { G::Sausage, G::Beer, G::Sweets, G::Pickles }, 1.0f, 1.22f, 1, 1, 0, 0, 364 },
        { "blackout", "Lights out", "Every candle and battery in reach of the dark streets was gone in an hour.", "The lights are on. So, it turns out, was everybody's iron.",
          "the power cut", -1, { G::Batteries, G::Ice, none, none }, 1.0f, 1.9f, 2, 2, 0, 0, 364 },
        { "ballgame", "Home game", "The river of people to the ground was met by a river of beer.", "They lost. The beer did not.",
          "the ball game", -1, { G::Beer, G::Sausage, G::Snacks, none }, 1.0f, 1.25f, 1, 1, 0, 0, 364 },
    };
    return all;
}
int causeByKey(const std::string& key) {
    const std::vector<CauseInfo>& all = tradeCauses();
    for (size_t i = 0; i < all.size(); ++i) if (key == all[i].key) return (int)i;
    return -1;
}

// What the day itself brings on: its weather, its date, what the streets were shut for.
void TradeMarket::look(const TradeDay& d) {
    m_hot = d.degrees > 27.0f ? m_hot + 1 : 0;
    m_cold = d.degrees < -3.0f ? m_cold + 1 : 0;
    m_wet = d.rain > .35f ? m_wet + 1 : 0;
    if (m_hot == 2) begin("heat");
    if (m_cold == 2) begin("cold");
    if (m_wet == 2) begin("deluge");
    if (d.snow > .45f) begin("snowed");
    const int y = TradeDate{ d.day }.yearDay();
    for (const char* k : { "feast", "gifts", "hearts" }) if (y == tradeCauses()[(size_t)causeByKey(k)].first) begin(k);
    const auto on = [&](CityEventKind k) { return (d.events >> (int)k & 1u) != 0; };
    if (on(CityEventKind::Parade)) begin("parade");
    if (on(CityEventKind::Marathon)) begin("race");
    if (on(CityEventKind::StreetFair) || on(CityEventKind::FairNight)) begin("fair");
    if (on(CityEventKind::PowerCut)) begin("blackout");
    if (on(CityEventKind::BallGame)) begin("ballgame");
}

} // namespace pm
