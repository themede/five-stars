# Trade: money in the city (stream `trade`)

Branch `claude/elastic-fermat-5dfd2d`, on top of 23c7849. Everything is play money inside the game.

## What the player finds

- **Nineteen businesses and eight flats** that can be had: four food carts, four news stands, four
  delis, three bars, two garages, two cab firms. They stand at real doors and on real pavement; the
  map shows them with `$`. F opens the page.
- **The page** (`TradeDesk`): what passes the door and who, a seller one haggles with, a loan or not,
  and once it is his: today, goods and prices, people, fittings, contracts, the books, and whoever
  wants a word. The same page is the bank's counter, the tax form, a flat, the auction.
- **A shift** behind any counter: ten customers, each wants something put together, counted, noticed
  or answered. It pays a wage and tips and is the career: Nobody yet .. Manager, by trade. Whoever is
  known at the work is asked less for the business.
- **In every shop**: prices that follow the market, discounts promised by people on the street
  (the known gap, mended), being known at the counter, a baker's last two hours, and "Ask for less".
- **Handset**: the bank app has the account, what is owed, what yesterday brought at each place, and
  the tax form's date; the paper prints strikes, frosts, sales and the auction's best lot.

## How it works

| File | What |
|---|---|
| `TradeKit` | cents, dates, a save format that survives nonsense, random numbers |
| `TradeGoods`, `TradeMarket`, `TradeCauses` | goods, their stores and price, and why: weather, strikes, events, seasons |
| `TradeShelves` | every shop's shelf, van, price card and memory of the player (`ShopQuotes`) |
| `TradeBank`, `TradeTax` | account, savings, bonds, loans, trust; sales tax, quarterly form, audits |
| `TradeFirm`, `TradeWares`, `TradeStaff` | a business by the hour: customers, queue, stock, wages, wear; people of character |
| `TradeSites`, `TradeFlats`, `TradeTown` | where they are; tenants; the clock over all of it, buying, selling |
| `TradeMatters*` | fifty things that come to the door: rivals, inspectors, landlords, regulars, critics, rackets, staff |
| `TradeDeals` | haggling, the Saturday auction and its curios, supply contracts |
| `TradeWork` | the shift and the career |
| `TradeScene`, `NyTradeThings` | who stands and queues there, 36 models, taxis at the kerb, crates at dawn |
| `TradeDesk*`, `TradePhone` | the page; the numbers for the handset |
| `Trade` | the one object the game holds |

Hooks in `src/main.cpp` are marked `// trade:`. Saved under the key `trade`; a save without it gets a
new economy on the day it is.

For a try-out: `-tradedemo 1,21,1003` gives money and these places with people in them.
Numbers: carts 1-4, news stands 11-14, delis 21-24, bars 31-33, garages 41-42, cabs 51-52, flats
1001-1008. `trade_scene` prints where each one is.

To see them all in one run (loading is most of the wait): `-tradetour bank,auction,31w,1003 -sequence 1000000`
goes from one to the next, presses the keys a player would and takes pictures; `31w` stays for the
whole shift. The auction needs a Saturday between 14 and 18: `-day 295 -hour 14.6`.

## Measured

- **A year in 24 cities with four sorts of owner** (`trade_year`). At the end: who only works shifts has
  about $10,400; who runs a place with care $338,000; who takes everything on offer $464,000; who never
  looks at it $80,000. The price index stays between 0.98 and 1.07, one good between 0.44 and 3.40 of
  its usual price. Nothing runs away, nothing goes negative that must not.
- **A save**: 56.5 KB at most after a year; loaded again it goes on to the same cent.
- **Time**: 0.0012-0.0014 ms a frame; the dearest single step of a year 6.1 ms on a
  quiet computer. On a crowded one (three games at once) single steps of up to 125 ms were seen, at any hour.
- **The page**: 9,053 random presses over 12 pages without a fault; every button is reached by the arrows.
- **Asking for less**: 6,400 times; strangers get it 725 times, friends 2,280 times, 10 % off on average.
- **Haggling**: who knows how pays 82 % of what is asked, who says yes at once 100 %; who is only stubborn
  comes away with nothing five times in six.
- **Auctions**: 60 Saturdays, 70 of 360 lots won at seven tenths of the guess; curios cost $12,120 and are
  worth $13,217. **Contracts**: three businesses made $40,944 with them and $29,491 without, in half a year.
- **A career**: forty shifts bring $509 to who guesses, $1,747 and Shift leader to who is mostly right,
  $2,234 and Manager to who always is.

## Seen in the running game (2026-12-25)

One or more of every kind was opened with F at its own place: carts, news stands, delis, bars, garages,
cab firms, flats (owned and not), the bank, the auction. A whole shift was worked in a bar (ten customers, $31 in hand)
and begun at an own cart. That found what no test had:

- the page opened but was not drawn (an older branch in `main.cpp` caught it first);
- the bank and the auction were never offered, and a shift in a bar ended at once, because being
  indoors counted as being busy;
- a statement was dated a day behind;
- figures on the right did not end in one line, because letters were counted, not measured.

## Tests

`trade_market`, `trade_bank`, `trade_firm`, `trade_things`, `trade_matters`, `trade_town`, `trade_shops`,
`trade_deals`, `trade_desk`, `trade_scene`, `trade_year`. All but the last two take seconds:
`bash tools/city/quick.sh 'src/game/Trade*.cpp src/game/Shops.cpp src/game/ShopMenu.cpp src/world/NyTradeThings.cpp src/game/PhoneApps*.cpp' trade_desk`.

## Missing

- **Fewer lines than asked**: about 9,350 of the 30,000 (7,850 of them in the game, 1,360 in tests). What was asked for is there; the rest would
  have been more of the same.
- Shop interiors do not change with the fittings bought or the stock on the shelf.
- Staff behind the counter of delis and bars are the city's own people, not the ones hired.
- Taxis of a cab firm stand at the kerb; they do not drive fares through the traffic.
- Cars for repair in the garages are the garage's own scenery, not the ones in the books.
- Nobody the player deals with is a resident with a home and a day (`minds`): regulars live only here.
- `-tradedemo` right after a new game shows no past figures: the first ones come at midnight.

Last run of all (2026-12-25, night): the eleven above, `shops`, `ny_shops`, `homes_game`, `phone_apps` and
`jobs_board` 0 failed. `jobs_play` 2 failed: the hardest job takes 99.7 % of its time (known, in
NEW_YORK.md) and 6 jobs an ordinary hand could not finish. No file it is built from was changed here.
