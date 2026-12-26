# The minds of New York (stream `minds`)

Nine thousand residents with a home, work, money, needs, ties and a plan; what they know and whom
they tell; what they say; what they do together; what they do about the player. In the street they
are the same people `Minds` moves and `Psyche` gives reactions to.

## Files

| Files | What |
|---|---|
| `Soul.*`, `SoulAims`, `SoulPlan`, `SoulDates`, `SoulDo`, ... | the residents: an event queue over 9,000 people, aims of several steps that fail and are planned again, money, jobs, dates, quarrels, a week that differs |
| `SoulLegs.*`, `SoulKnownFrom.h` | residents get bodies in `Minds` near the player (keys `0x53000000 + soul`); about a fifth of the street stay strangers |
| `SoulKnow.*` | facts and beliefs: seen, heard, passed on, changed on the way, forgotten |
| `SoulYou.*`, `SoulWitness.*` | who knows the player and by what (face, coat, car); what a witness really saw, for `CityPolice::told` |
| `SoulCity.*` | owns the above; made on a thread, saved under "souls" |
| `SoulSay*`, `SoulTalk*` | 836 moulds for sentences, filled from what the speaker knows; pairs, telephone, muttering, the player's menu |
| `SoulCrowd.*` | gatherings with a cause: vigil, protest, watch, feast. Called when enough people believe the same fact and mind it; whoever has not heard does not come. Also makes way for stretcher bearers |
| `SoulJudge.*` | the player's account is paid: they avoid him, have it out with him (with a brother if one is near), ask for their money, warn him of an officer, point him out to one, give him something, call their children in |

In files that were here before: up to three under one awning in the rain, sooner for the old and for
children (`MindsCompany.cpp`); when it is under 9 degrees nobody comes out in a figure that has no
winter clothes, and a resident keeps the same look from corner to corner (`MindsFolk.cpp`).

`NyPatches` (`src/world/NyDetail.h`) holds its cells in a deque. It was a vector, and the far shore
wrote into a mesh that had been moved and freed.

## Flags for looking at it

    -nosouls                     strangers only
    -meet <s>[,1]                put the player before a resident (1: before two who talk), print the page about them
    -gather vigil|protest|watch|feast    those about come together before the player

`;` talks, digits choose.

## Tests

`soul_town`, `soul_know`, `soul_witness`, `soul_city`, `soul_crowd`, `minds_rain`, and the older
`minds_*`, `psyche_*`, `chatter*`. `minds_life <part>` runs one part, so the parts can run side by side.

## Measured (2026-12-25, a busy machine)

| What | A frame |
|---|---|
| the residents: lives, bodies, knowledge, what they see (`SoulCity`) | 0.035..0.041 ms |
| talk | 0.001..0.002 ms |
| gatherings and judgement of the player | 0.002..0.004 ms |
| for comparison, all of `Minds` with 60..330 people in the street | 0.02..0.39 ms |

The limit was 0.3 ms added; it is about 0.05. Making the residents takes 4..5 s on a thread of its own.
A save grows by 186 kB. Of 9,001 residents about 2,100 are out at eight in the morning and 2 at three
at night; no child under thirteen is out alone after nine in the evening. Two who meet have 595 new
lines out of 600 in the first 120 talks. In a shower 7 stand under awnings, in a downpour 32.

## Faults that were known before

- "told to hurry" in `minds_life`, 6 of 10: those who did not hurry stood at a red light. The test counts
  them out now; all parts are green.
- `minds_net`, "the places are found quickly": a limit of wall time, red before this work and still
  red on a busy machine.
- `minds_town` ended once with code 139: the memory checker (`/fsanitize=address`) found the harbour
  writing into freed memory while the district was built, which fits a rare crash there, and a
  resident waiting at a date he no longer had. Both mended; nothing more is found at spots 0, 1, 3, 5
  and 8. That the first was *the* crash of that day cannot be proved.
- People not dressed for the cold: figures without winter clothes stay in below 9 degrees. More
  winter clothes are for the wardrobe.

## Missing

- 30,000 lines were planned; there are about 9,700 with the tests. What the task names is there. More of
  the same would have been length, not thought.
- A gathering calls the player neither to join nor to speak, and nobody carries signs: there is no prop
  for a sign in the hands of `Minds`.
- `SoulJudge` does not open or shut doors to the player, nor hide him; for that the shops (`trade`) have
  to ask `SoulYou::regard`.
- Confronting him ends in words. A fist would have to come from `Psyche` and the fighting.
- A dismissal that brings a protest needs sixty who know of it; it is rare in a quiet week.

## Looked at in the game

A street at noon, a talk with an old lady (menu, answer), and a protest at East 22nd Street after the merge
with main: seven stand together and answer whoever calls. Not looked at: people under awnings in the rain, a
quarrel or a warning to the player, loading a save. Those are covered by tests only (`minds_rain`,
`soul_crowd`, `soul_city`).
