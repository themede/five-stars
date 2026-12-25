# The man's and the woman's own body (2026-12-25, branch gfx/body)

Answer to point 1 of `FIGURE.md`: until now the woman was the man with small changes. The clothes are NOT moved
onto these bodies yet; what the game ships is unchanged (compared vertex by vertex).

* `tools/people_look/fit_body.js` takes the CC0 MakeHuman body, gives it the shape of a man or a woman, stands it on
  the joints of the reference rig with the arms down, brings it to the girths below and joins it to the fitted head
  on the same ring of vertices. Out: `forge/lib/people/makehuman/<who>.body`, four people.
* `forge/recipes/person/mesh_body.h` subdivides it, runs the forearm into the hand's own field, gives it bones, skin
  and the sports kit. The body is a dressmaker's dummy under the kit on purpose.
* See it: `SET="-set base=1" FORGE_DRAFT=1 bash tools/people_look/look.sh <name> export "body,torso,neck"`;
  the old body of ovals: `-set fieldbody=1`. Bent joints in clay: `node tools/people_look/bend.js <mesh> <png>`.

| Girth, cm | hips | waist | chest | upper arm | forearm | thigh | calf | ankle |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| man | 96 | 79.5 | 100.5 | 31.8 | 28.5 | 57.5 | 37.2 | 22.3 |
| woman | 100 | 70 | 91.5 | 27.5 | 24.5 | 59.5 | 37.2 | 22.2 |

Both are 1.79 m, the height of the rig. The numbers were chosen for the two leads, looking at the measured ones in
`src/anim/BodyPlan.cpp`: he is athletic, she is slim.

Tests on the undressed export (`-set base=1`), all four people:

* `soldier_hold <mesh>`: passes. Its neck check now also accepts a head that shares at least 40 vertices with the body.
* `body_fit_logic build_people/exp -only <who>` still fails, and so do the shipped dressed man and woman (4 checks each; the two pedestrians were not compared).
  The bodies fail the same kinds of checks: gaps 5.2 mm on the man's neck (shipped 8.8) and 6.2 mm in the woman's
  armpit (shipped 3.1), long edges, stretch of the unwrap on a two year old (neck). New for the man: a shader normal
  1.03 deg off against 1.00 allowed. Turned over triangles: 7 on the man's head as shipped, 3 on ped_man's neck.
* On the stout (BMI 30 and more) up to 37 small triangles between the thighs turn over. Only printed, not checked.
* `body_plan_girth` and `hand_pose` pass, but they do not read the new bodies.

Checked: neck seam 0.01 mm at the near level, 0.9 mm at the middle one; no triangle between bones of the two sides;
elbows, knees, hips and shoulders bent (`proof/body`). Not checked: the bodies inside the game, children through `BodyFit`.

Known: a deep fold in the armpit with the arms straight up; a hair-thin line at the wrist; at the far level the neck
ring moves up to 9 mm to meet the head.

## Moving the clothes onto them

1. Merge with the clothes branch: both change `resident_body.h`, `citizen.cpp` and `hands.h`. Its `base=2` (plain
   underwear, bare feet) becomes a kit of `mesh_body.h`; the bodies are barefoot already.
2. `forge/recipes/person/wardrobe/wbody.h` describes the old body as fields (`torsoField`, `legField`, `armField`,
   `trunkField`). Replace their insides, not their names: signed distance to the triangles of `meshBody::part`, held
   in the pose the garments are cut in (arms 35 degrees out, legs apart), sampled once into a grid of 4 mm.
3. `tools/wardrobe/body.sh`, then `BODY=1 tools/wardrobe/make.sh` for the 141 garments. Look first at waistbands,
   the woman's hips, collars (the neck stands elsewhere) and shoes (the foot is new).
4. The baked clothes of pedestrians are lofts in `citizen.cpp`; they follow only after the wardrobe does.
