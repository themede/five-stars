# Next for the living body: contact and marks

Lines 7 and 8 of section 12 in `PLAN.md`. Description only, nothing of it is built. Starts after the join of all branches.
Numbers marked (m) are from memory and must be looked up before they are used.

## 7. Flesh pressed flat

**Seen when**: buttocks and thighs on a bench, chair or car seat; back and belly of somebody lying; palm on a wall or a table; sole on the
ground; thigh against thigh and arm against flank of a stout body (carriage measured thighs of the obese 54 mm in each other at a walk).

**How.** The vertex shader already has the finished world place of every vertex (`skin()` in `common.hlsli`). A person gets up to four
*pressers*: a plane with a middle, a reach and a hardness, in world space. A vertex that is behind the plane and belongs to flesh is lifted
back onto it; how much may give is the thickness of the soft layer there. What is pressed away comes out as a ring round the place, so
the volume stays. The normal turns to the plane, so the light sees a flat place and not a cut.

    struct Presser { Vec3 at; float reach; Vec3 normal; float give; };      // 32 bytes; four a person, 128 bytes, zero = none
    move = depth * soft(zone, fat) along the normal, at most `give`;   ring = +.35 * depth between 1.0 and 1.6 of the reach

| Presser | Who knows the plane | Gives, ordinary / very stout |
|---|---|---|
| seat | `Rest::feet`, `SeatPlace`; `SeatRig` for cars | 25 / 60 mm; tissue under a seated pelvis loses about half its thickness (m) |
| ground or bed under somebody who lies | the physical fall, `FloorPeople` | 15 / 40 mm |
| wall, table, wheel under a palm | Brush, Climb, hands on the wheel | 3 mm |
| sole | foot plant of `Locomotion` | 5 mm, heel pad about 9 of 18 mm in walking (m), bare feet only |
| own other thigh, own flank | a plane between the two leg bones, from the pose alone | 10 / 35 mm |

**With what exists.** Where a presser holds, the zone of `SoftFlesh` swings less: its `tense` is raised by the pressed share. The rule that
flesh of a lying person hangs at .15 of its weight goes away. The armpit and crotch faults of the mesh are not cured by it.

**Needs from others**: lead: calls that hand over the planes, 128 bytes more in the bone buffer. skin: none, everything goes by bind position.
Wardrobe: nothing, clothes go through the same `skin()`.

**Done when** a stout man on a bench shows no gap and no sinking from the side, the ring is seen, sitting down does not jump in any single
frame (limit 60 mm/s), and tests prove: volume within 10 %, no fold (stretch under .95 together with flesh and muscles), same at 15 and 144 fps.

## 8. Marks of what happened

**Kinds**: bruise, graze, cut, stitched cut and scar, swelling, plaster. Eight marks a person; when a ninth comes the faintest old one goes.

    struct Mark { Vec3 at; uint8_t kind, size, age, seed; };                // bind pose, 16 bytes; eight a person, 128 bytes

`at` in the bind pose is what makes it stay in the right place of the anatomy while the body moves. Whoever hits knows bone and world
point: `at = inverse(bones[b]) * point`, moved onto the skin by the pixel's own distance (a ball, not a decal, so no unwrap is needed).

**Never a red flash.** Nothing about a blow is visible in the frame it lands. A test holds every colour change under .02 a second,
except the line of an open cut, which is thin and dark from the start.

| | after | looks (fair skin; on dark skin darker and with less hue, scaled by `light` as the blush is) |
|---|---|---|
| bruise | 40 s | faint pink swelling, no edge |
| | 1 game hour | red-blue, blotched by `lvNoise3`, sinks some centimetres downwards with the days |
| | day 1 to 3 | blue-violet |
| | day 4 to 7 | green edge, yellow outside (yellow not before 18 hours (m)) |
| | day 10 to 14 | gone |
| graze | 5 s | dull, small dark points; crust on day 1, lighter skin on day 8 |
| cut | at once | dark line 1 to 2 mm, along the lines of the skin on the face; crust, then scar |
| scar | day 14 on | pale, a little shiny, raised .3 mm; stays in the saved game |
| swelling | 2 min | 2 to 5 mm outwards, brow, cheekbone, lip, knuckle; gone in 3 days; the bulge of `muscleBulge` with a place of its own |

**Where people really bruise**: over bone near the skin. Brow, cheekbone, nose, jaw, shin, elbow, knee, hip crest, knuckles of whoever hits:
size and strength times 1.0 there, .5 on muscle, .3 on the belly. The old bruise at .6 of the blow and keep it 1.5 times as long.

**Needs from others**: owner of `Wound.h`: a bind position and a bone in `Wound` (now only zone and side), and wounds that last longer than the
fight. lead: `Save` gets the marks. fitness: nothing. textures: nothing; marks lie over any map.

**Done when** fresh eyes name the kind and the day of six pictures out of eight right in both sexes and two skin tones, nothing changes in the
frame of the blow, marks do not swim when the arm bends, and a saved game brings them back.

## Order and cost
Marks first: they are pixels only, cheap and close to finished parts. Contact second: it needs hands of the lead in six places.
Guess, to be measured: marks .03 ms for a face that fills the picture, contact .03 ms in the shadow cascades for the player.
