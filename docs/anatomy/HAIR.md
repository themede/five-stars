# Strand hair

Sessions anat-hair (25 December 2026) and people-hair (26 December 2026). Step 6 of `PLAN.md` section 7. Every hair is a thin curve, moved and drawn on the
graphics card by our own code. The techniques are published ones (sources in section 9); no code or data was taken.

The player wears it since 26 December: hair, brows, lashes, beard. The old cards (`forge/lib/portrait/groom.inl`, moved by
`src/anim/HairMotion.h`) are what is seen from far away, and everywhere with `-nostrands`. Kept from `HairMotion`: a jump of the head (respawn, cut into a car) is a reset and not a blow.

## 1. In one picture

```
forge: head mesh -> roots -> guides -> style that holds itself  =>  <name>.hair
game, once a frame, compute:   guides move -> hairs are made from them -> light grid
game, every pass:              shadow maps, prepass, scene draw the same points
```

| File | What |
| --- | --- |
| `src/hair/HairAsset.h/.cpp` | the format, reading and writing, roots laid on a mesh |
| `src/hair/HairKernel.h` | makes C++ out of the motion below |
| `src/hair/HairCards.h/.cpp` | the same styles as cards, three levels, for crowds |
| `shaders/hair_sim.hlsli` | **the motion, one text for both sides**: the shader and the C++ test compile the same file |
| `shaders/hair_cs.hlsl` | compute: motion, hairs from guides, light grid |
| `shaders/hair.hlsl` | drawing and hair light |
| `shaders/hair_face.hlsl` | compute: brows, lashes and beard ride on the moving face |
| `src/render/StrandHair.h/.cpp` | buffers, dispatches, draws, timing, the colours |
| `src/game/HeadHair.h/.cpp` | all the hair of one head: what is worn, hat, wet, near or far; used by the game and the viewer |
| `forge/lib/hair/head.h` | reads a finished head, finds its marks |
| `forge/lib/hair/grow.h` | growth, locks, the style that holds itself |
| `forge/lib/hair/styles.h` | the styles, as short directions |
| `tools/hair/grow.cpp`, `tools/hair/look.cpp`, `tools/hair/hair.bat` | grow a style; look at it in the engine |
| `tests/hair_strands.cpp` | the test of the motion, over all styles |
| `tests/hair_cards.cpp`, `tools/hair/cards.bat` | the test of the cards |
| `tools/hair/game.ps1` | many pictures of the player's hair from one run of the game |

**In the game.** Clothes page (Tab): H style, J beard, K colour; kept in the save. Flags: `-hairstyle`, `-haircolour`, `-beard`
(`none` for a shaved one), `-nostrands`. `-turns 0,90:0.5,180:0.7:22` with `-front` and `-shot`: a picture for every
"degrees[:metres[:hour]]" in one run.

**Styles.** Men: crop, quiff, buzz, swept, curls. Women: bob, waves, ponytail, pixie, ringlets. Both: brows, lashes. Men: stubble, beard,
moustache. Eleven colours. They live in `assets/character/<who>/hair/`. To add one: a function in `styles.h`, its name in `styleList()`.
**After any change of a head: `hair.bat build grow`, `hair.bat grow`** (20 s for everything).

## 2. Data

* **Root** = triangle of the skin mesh + place in it. Styles are measured from the marks of the head
  (eyes, ears, crown, chin, hair line), never from fixed coordinates.
* **Guide**: 16 points, evenly spaced, in the space of the head bone. About 2000. Only guides are simulated.
* **Hair**: 32 bytes: root, three guides and their shares, length, tint, how far it keeps to its lock. Order is shuffled, so the
  first n hairs are an even sample of the head: that is what the levels of detail rest on.
* **Solids**: distance grids of the head (moves with the head bone) and of neck and shoulders (moves with the chest bone).

## 3. Motion

Positions are kept relative to the head bone, along the axes of the world: weight and wind act straight, and the size of the
world coordinates never enters. The frame is cut into steps of at most 1/120 s (15 fps: 8 steps, 144 fps: 1).

One step for one guide, root to tip:
1. weight and air, the drag solved implicitly; inner hairs are sheltered;
2. **bending**: every segment wants its rest direction as turned by the segment before it (keeps locks and curls in any
   position of the head); a weaker pull to the rest place, strong at the root and nearly nothing at the tip;
3. **solids**: hard at the skin, soft up to the thickness of the hair lying below, so the style keeps its volume;
4. **length**: all segments of a guide at once (a tridiagonal system, two rounds), then one sweep that makes it exact.

5. **shoulders**: hair lying on cloth is held by friction, or it would tremble there for ever.

Afterwards locks are kept from passing through each other: the forge writes down for every point two points of other locks, and it stays on the
side of them it was drawn on. A hat is a field of distances round the head (`Wardrobe::hatField`); hair is pressed under it.

All stiffness is given as compliance (XPBD), so the look does not change with the frame rate. Nothing is an explicit spring.

**A style that holds itself.** A drawn style sags as soon as weight acts. The forge runs the same motion until it rests, compares
with the drawing, corrects the rest directions and repeats.

## 4. Drawing

* A strip facing the camera, 24 points a hair. Never thinner than about a pixel; what is too wide is taken back as coverage.
* Coverage picks samples of the 4x multisampling by a number that differs per hair and pixel and turns evenly with the frame; TAA averages. No sorting.
* The prepass writes depth with that coverage. The scene pass only shades samples whose depth is equal: hidden hair costs nothing,
  and occlusion, depth of field and TAA see the hair.
* **Light on a hair**: first reflection, light through the hair, second (coloured, shifted the other way) reflection, plus an
  approximation of light passed from hair to hair.
* **Hair on hair**: a grid of 64^3 cells round the head holds how much hair is in each; marched towards the sun and in eight
  directions. The head is solid in it. Read once per point.
* **Hair on skin**: hairs are drawn into the shadow maps (fewer and thicker), and lie in the prepass for ambient occlusion.

## 5. Levels of detail

* The further the head, the fewer and thicker the hairs: 61 thousand of a full style at 0.75 m, 30 at 2 m, 12 at 5 m, 5 at 12 m. Very far away the player has the old cards.
* The two longest styles, waves and ringlets, have about 40 % fewer hairs, each thicker, to stay inside the budget.
* **Crowds**: `makeHairCards(asset, level, headBind, headBone, out)` makes ordinary skinned cards out of the same style file:
  about 3000, 750 or 225 triangles in 2 to 18 ms, no card time of their own. Nothing in the game calls it yet; the street people belong to another stream.

## 6. Budget

`hair_look time -gpulog`, 1920 x 1061, 4x multisampling, strands against the old cards, 26 December 2026. Compute, shadow maps, prepass and scene together, ms:

| Style | 0.75 m (a third of the screen) | 2 m | 5 m | 12 m |
| --- | --- | --- | --- | --- |
| crop | 1.0 | 0.5 | 0.1 | 0.1 |
| quiff and beard | 1.0 | 0.4 | 0.1 | 0.0 |
| bob | 1.5 | 0.5 | 0.3 | 0.2 |
| waves | 1.7 | 0.6 | 0.3 | 0.2 |
| ringlets | 1.9 | 0.8 | 0.3 | 0.2 |

The target was 2.0. Stage 1 (one bob) took 2.1. In the game (waves, 0.55 m) the drawing passes went from 2.5 to 3.4 ms, compute not counted.
Memory on the card: 24 to 31 MB a head. The other styles were not timed.

## 7. Tests

* `hair_strands`: every style standing, turning, running and stopping, in wind of 25 m/s, falling and landing, jumping across the map, 10 km from the
  origin, at 15 to 144 frames a second: 187 good. Limits are by share of the guides: up to 3 % may be deeper than 4 mm in the head or 8 mm in the trunk.
* `hair_cards`: outline of the cards against the strands from four sides. Waves and ringlets have limits of their own, a little wider:
  their ends are ragged and cards cannot follow that (longer and shorter cards were measured, both are worse).
* `hair_look check`: the card's motion against the processor's. Styles that touch nothing agree within a few mm for 90 frames. Long hair that slides off a shoulder does
  not: a rounding decides to which side it falls. Waves agree exactly for 3 frames, 14 % of the points are apart after 90. So waves and ringlets are compared over 25.
* `-vkvalidate`: no messages, in the viewer and in the game.

## 8. Results and what is weak

Pictures from the running game are in `proof/hair/game_*.jpg`. Looked at: all ten styles by day, New York by day and at night, standing, walking, running, storm, cap and beanie, inside a car.

* Waves after a hard run may lie up to 3 cm inside the shoulders for a moment (1.6 % of the guides).
* Hats press hair down as a field round the head; hoods that are up were not tried.
* The stubble painted on the man's face stays when he shaves or wears a moustache only: it is part of the skin map.
* Ends on the forehead of very light hair, and the edge of a buzz cut, are harder than real ones.
* Wet hair is darker and heavier, but does not drip or stick to the skin.

## 9. Sources

Read or known from the literature, written again by us: Marschner et al. 2003 (light on a hair); Karis 2016 (its cheap form); Zinke et al. 2008
(light from hair to hair); Han and Harada 2012 (keeping local shape); Macklin et al. 2016 (XPBD); Wyman and McGuire 2017 (hashed coverage).
