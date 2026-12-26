# The interface

One look for every screen the player meets, and the parts it is made of.
Stage 1 (2026-12-26): the screen during play, the pause menu, the settings, the small map.
Stage 2: the start menu, new game, saves, loading. Stage 3: the phone, the shops, the bank, the trade desk.

## The look: a street lamp

A dark street, one warm lamp. The world is the picture; the interface is a few words on it.

- **One accent.** Lamp amber means "you are here": the chosen row, the key to press, the thing
  in hand. Never decoration. Everything else is warm white at three strengths.
- **Meanings.** Blue is the way (route, turn, marker, messages). Green is gained or good. Red is
  lost or bad. The police are red and blue light. No other colours.
- **Little while playing.** What has not changed for a while steps back (Settings, HUD, "Quiet
  screen"). Full health has no bar. No boxes in the street: words carry a soft dark edge and stand
  on the picture itself; only what must be read at length gets a plate.
- **Plates are glass**: the picture behind, blurred and darkened, a hairline of light, round corners.
- **Coming and going**: a short fade with a small slide from the edge the thing lives on, 0.2 s,
  eased. "Menus without motion" turns the slide off.
- **No sound** of its own yet.

### Letters

Bahnschrift, asked for by name from Windows and not shipped; Segoe UI where it is missing.
Sizes at 800 lines, times `DevUI::scale()`:

| Face | Size | For |
|---|---|---|
| Display | 34 | where you are in the menu, "Out cold" |
| Figure | 46 | the speed (digits and capitals only) |
| Head | 21 | menu items, titles, money, ammunition |
| TextStrong | 16, semi-bold | values, tabs, names |
| Text | 16 | everything that is read |
| Caption | 13.5 | labels, key caps |
| Mark / MarkLarge | 18 / 30 | our own icons |

`scale = max(display scaling, height / 800) * text size`, held so that a page always fits.

### Space

18 from the edge of the screen; 22 inside a page, 14 inside a plate or row; 8 between tiles, 2
between rows; corners 9, small ones 5, the map 12.

### Where things stand during play

| Place | What |
|---|---|
| top left | street, clock, district; under it one line per system (radio, bus, ...) |
| top middle | the police; under it the next turn |
| top right | money, the task in hand, notices, one under another (`DevUI::dock`) |
| lower middle | what a key does here; speech over it |
| bottom left | the small map, health under it |
| bottom right | ammunition or speed; a hint over it |

## The shared parts

- `src/render/DevUI.*` - faces, `put()` with a soft edge, `glass()`, `fillSoft()`, `fillFade()`,
  `clipTo()`, `frameTo()` (lines and turned boxes cut to a round frame), `dock()` (who is stacked
  in which corner).
- `src/render/UiMarks.*` - the icons, drawn by us as strokes; add one there.
- `src/game/Look.*` - colours, sizes and the parts: `Pen` (text, flow, glass, lampRow, key caps and
  prompts, meter, toggle, slider, scroll bar) and whole pieces: `card` (task), `notice`, `speech`,
  `offer`. A new screen should need nothing that is not here.
- `src/game/PagePen.*` - for pages laid out in letter cells (phone, trade desk): the same parts under
  short names, `phrase()` (translates a sentence put together from pieces) and `pageink::*`.
- `src/game/TaskLook.h` - a story's state as a task card.

Every line goes through `look::say()`, that is `tr()`: a new line needs its Russian in
`src/core/LangMenu.h` (menus, hints, play), `src/core/LangGoods.h` (phone, shops, trade, bank) or
`src/core/Lang.h`; `node tests/lang_coverage.js` names
what is missing. `Settings, Accessibility, Language` chooses; before it, Windows does.

## The screens

| Screen | Drawn by | State |
|---|---|---|
| During play | `HudDraw.cpp`, `StreetHud.h`, `WastedDraw.cpp` | new |
| Small map | `Minimap*.cpp` | new |
| Task cards, speech, messages | `Look.cpp` via Story, Tales, Job, Talk, Chatter screens | new |
| Hints and notices | `PauseMenuDraw.cpp` | new |
| Pause, settings, journal, save, load, questions | `PauseMenu.cpp`, `PauseMenuDraw.cpp` | new |
| Chapter cards, the hands game, job summary, job table | Story, Tales, JobBoard | old look: stage 4 |
| Big map | `CityMap*` | its own session |
| Start menu, new game, loading | `StartMenu.cpp` | new |
| Settings and saves at the start | the pause menu's own pages (`PauseMenu::pagesOnly`) | new |
| Phone and its notices | `PhoneApps*`, `PhoneAppsPen.*` | new |
| Shops | `ShopMenu.cpp` | new |
| Businesses, flats, auction, bank | `TradeDesk*` | new |
| Homes, wardrobe, job board, towers, games | | stage 4 |

### Phone, counter, desk

- The phone stands at the right edge and the street stays visible. Rows are cards, the chosen one has
  the lamp; an icon has a colour because it is a thing to find, not a state. Its notices stack with the rest.
- A counter: the list on the left, what the thing does on the right, one lamp button.
- The desk: pocket and bank always at the top right. One full lamp button per page, for what the page
  is for; chosen neighbours get a lamp outline only; what cannot be taken back is red.
- A page that would not fit is drawn smaller as a whole (`DevUI::shrink`), letters included.

Still open: letters, news and what people say on these pages, and the names of places, are English only.
Stories, jobs and tales are written in English only, so a Russian player reads their
text in English inside Russian screens; the wardrobe has no English.

Behind the start menu and the loading hangs a photograph of the district, taken in the game:
`assets/ui/start_*.jpg`, made again by `tools/ui/backdrops.sh`. `DevUI::picture()` shows it, and
`dropPictures()` lets it go once the city stands. Without the file there is a plain dusk.

## Looking at a screen

Without the game or the card, over a photographed street:

    bash tools/city/test.sh ui_look                          # builds it; needs build_city/all.lib (tools/city/lib.sh)
    build_test/ui_look/ui_look.exe drive street.png 1920 1080 build_shot/look ru

Scenes: `parts foot armed drive down`, and the menu: `root display game hud sound controls comfort
journal0..3 save load quit key`; before the game: `start first new host visit startload startset loading`
(give `assets/ui/start_newyork.jpg` as the street);
`phone0..15` (an `a` after it is one press deeper), `banner`, `shop0..`, `desk0..6 deskbank0..2 desksale deskflat deskauction`.

In the game (every pixel kept, `build_shot/ui_<name>/`):

    bash tools/ui/shot.sh foot   -newyork -at 0,0,0 -afoot -clear -hour 13 -shot 3
    bash tools/ui/shot.sh wheel  -newyork -at 0,0,0 -car -press W@1 -clear -hour 17 -shot 4
    bash tools/ui/shot.sh pause  -newyork -at 0,0,0 -afoot -pause 5 -shot 6
    ... -pause 5 -page 3 -press E@6;E@7 -shotfrom 5.5 -sequence 60 -shot 12      # through the settings

    CITY_ASSETS=$PWD/assets bash tools/ui/shot.sh start -menu 2 [-page 1..4]     # new game, saves, settings, loading

`-lang en|ru` sets the language, `SETTINGS="..."` in the environment writes a settings.txt first.

Cost: `-gpulog -bench 400` writes `gpu_timings.txt`; the `overlay` line is the interface.

Tests: `hud`, `pause_menu`, `start_menu`, `settings`, `journal`, `minimap`, `devui_panel`, `phone_apps`, `shops`, `trade_desk`, the story, tale, job and
chatter screens. `tests/ui_words.h` answers what a screen says and whether anything lies over anything.

After a change of `DevUI.h` build the game and run `tools/city/lib.sh` before any test: they link
the objects of the game, and an old class layout gives nonsense.
