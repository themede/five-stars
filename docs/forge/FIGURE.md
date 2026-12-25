# The whole figure: geometry review (2026-12-25)

Looked at: clay views without maps (`node tools/people_look/body.js <out> man=<resident.mesh>`) and studio frames
(`tools/people_look/look.sh`), man and woman, branch gfx/head. Pictures: `proof/figure/`. Most visible first.

| # | Where | What is wrong | What to do | Size |
|---|---|---|---|---|
| 1 | Proportions | The woman is the man with small changes: half width at 1.35 m 225 against 243 mm, at the waist 219 against 219, same shoes, same jeans, same folds in the same places. Square shoulders in both | One body under the clothes per person (the CC0 MakeHuman body, as with the head): own shoulders, waist, hips, legs; clothes built over it | large |
| 2 | Clothes | Sleeves and legs are straight tubes: no elbow, no knee, no calf, folds are even rings. Trouser ends flare out and stand off the boot | Bend and taper from the body; folds that start at the armpit, elbow, crotch and knee and die out; hem that rests on the boot | large |
| 3 | Shoulder | The sleeve is a separate tube pushed into the torso: a step all round the armhole, seen from every side | Sleeve and torso as one surface, the seam as relief only | medium |
| 4 | Collar and cuffs | Edges are thin as paper and stand off: a finger of air round the wrist, a wide ring round the neck; the skin behind them is dark | Turned edge 2 to 3 mm thick, tighter opening, skin going on inside | small |
| 5 | Hips | The legs begin as two bumps showing through the hem of the shirt; the crotch is a bowl between two tubes; back pockets are flat plates with square corners | Trousers as one piece from the waist, hem lying over it, pockets as relief | medium |
| 6 | Boots | The foot is a smooth sock without vamp, tongue, heel or crease; the sole is a flat board with a gap in the welt and corners in its outline; a needle point on the toe | New boot: heel block, welt closed on the upper, tongue, panels as relief, bend at the ball | medium |
| 7 | Hands | The wrist is a plain cylinder with a visible ring where it meets the hand; dotted stamps for creases on the thumb; both sexes share one hand | Forearm down to the elbow in one surface with the hand, smaller hand for the woman | small |
| 8 | Hair | Flat pale patches in the updo and at the crown, clipped ends at the nape | Stage 5 of HEAD.md | medium |
| 9 | Budget | Hands hold 53,784 triangles on 1,063 cm2 (50 per cm2), clothes 5 per cm2. Woman's hair 214,096. A figure is 397,000 (man) to 509,000 (woman) | Hands to a third, clothes twice as dense where they fold, hair by stage 5 | small |
| 10 | Mesh hygiene | LOD2 of the woman's hands has 4 triangles turned against their normals; about 200 to 400 needle triangles in each figure's clothes and boots | Collapse needles in the export, check in `forge check` | small |

## Order
1. Small and seen at once: 4, 7, 10.
2. The body under the clothes: 1. It decides the shape of 2, 3 and 5, so they come after it.
3. 2, 3 and 5 together, with the clothes session (branch claude/people-clothes-c05044), which owns these files now.
4. 6, then 8 and 9.
