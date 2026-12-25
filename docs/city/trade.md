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
