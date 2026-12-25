# Strand hair

Session anat-hair, 25 December 2026. Step 6 of `PLAN.md` section 7. Every hair is a thin curve, moved and drawn on the
graphics card by our own code. The techniques are published ones (sources in section 9); no code or data was taken.

It replaces `src/anim/HairMotion.h` (one offset for the whole head), the cards of `forge/lib/portrait/groom.inl` and the
painted tile of `forge/lib/materials/organic_hair.h`. Those stay in the game until the new hair is better in its frames.
Kept from `HairMotion`: a jump of the head (respawn, cut into a car) is a reset and not a blow.

## 1. In one picture

```
forge: head mesh -> roots -> guides -> style that holds itself  =>  <name>.hair
game, once a frame, compute:   guides move -> hairs are made from them -> light grid
game, every pass:              shadow maps, prepass, scene draw the same points
```

| File | What |
| --- | --- |
| `src/hair/HairAsset.h/.cpp` | the format, reading and writing, roots laid on a mesh |
| `src/hair/HairSolid.h/.cpp` | head and trunk as distance grids, made from a mesh |
| `shaders/hair_sim.hlsli` | **the motion, one text for both sides**: the shader and the C++ test compile the same file |
| `shaders/hair_cs.hlsl` | compute: motion, hairs from guides, light grid |
| `shaders/hair.hlsl` | drawing and hair light |
| `src/render/StrandHair.h/.cpp` | buffers, dispatches, draws, timing |
| `forge/lib/hair/grow.h` | hair line, parting, growth, locks, the style that holds itself |
| `tools/hair/grow.cpp`, `tools/hair/look.cpp`, `tools/hair/hair.bat` | grow a style; look at it in the engine |
| `tests/hair_strands.cpp` | the test of the motion |

## 2. Data

* **Root** = triangle of the skin mesh + place in it. The mesh of anat-skin has the same numbering for every person, so a root
  finds its place on any head. Nothing is kept in fixed coordinates.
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

All stiffness is given as compliance (XPBD), so the look does not change with the frame rate. Nothing is an explicit spring.

**A style that holds itself.** A drawn style sags as soon as weight acts. The forge runs the same motion until it rests, compares
with the drawing, corrects the rest directions and repeats.

## 4. Drawing

* A strip facing the camera, 24 points a hair. Never thinner than about a pixel; what is too wide is taken back as coverage.
* Coverage picks samples of the 4x multisampling by a random number per hair, pixel and frame; TAA averages. No sorting.
* The prepass writes depth with that coverage. The scene pass only shades samples whose depth is equal: hidden hair costs nothing,
  and occlusion, depth of field and TAA see the hair.
* **Light on a hair**: first reflection, light through the hair, second (coloured, shifted the other way) reflection, plus an
  approximation of light passed from hair to hair.
* **Hair on hair**: a grid of 64^3 cells round the head holds how much hair is in each; marched towards the sun and in eight
  directions. The head is solid in it. Read once per point.
* **Hair on skin**: hairs are drawn into the shadow maps (fewer and thicker), and lie in the prepass for ambient occlusion.

## 5. Levels of detail

The number of hairs falls smoothly with distance and their width grows so that the covered area stays. No steps, no swap.
Measured budget and the far shape: stage 2.

## 6. Budget for stage 1

One head filling a third of a 1080p screen: at most 2.0 ms on the RTX 5070 for everything together. Measured with timestamps round
the hair alone; the result is in section 8.

## 7. Tests

`tests/hair_strands.cpp` runs the shared text on the processor: length kept, no NaN, 15, 30, 60 and 144 fps, a jerked head, a teleport, wind of
25 m/s, 8 km from the origin, nothing inside the head, rest pose holds. `look.exe -check` runs the same on the card and compares.

## 8. Results

(filled in at the end of stage 1)

## 9. Sources

Read or known from the literature, written again by us: Marschner et al. 2003 (light on a hair); Karis 2016 (its cheap form); Zinke et al. 2008
(light from hair to hair); Han and Harada 2012 (keeping local shape); Macklin et al. 2016 (XPBD); Wyman and McGuire 2017 (hashed coverage).
