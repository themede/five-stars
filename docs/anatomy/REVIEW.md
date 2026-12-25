# Two rounds of review for every part (the user, 25 December)

The user's order: every session reviews its part, corrects it, reviews again, corrects again, and only then reports.
Skin maps are left out: `anat-textures` works on them apart.

**Before the first round** merge `anat/whole` into your branch: all regions, face, skin, carriage, fitness and living are
joined there. All eight people tried (man, woman, bodybuilder, runner, very stout, 75 years, seeds 3 and 5) pass `tools\anatomy\test.bat`.
`BodyShape` of `src/anim` is now called `FigureShape`.

**One round**
1. *Look.* Your part on the whole person, not alone: `forge\build.bat libs`, `forge\build.bat anatomy_skin`, then
   `build\forge\forge.exe look anatomy_skin --nolod --set real=1 [--set female=1] [--set figure=N] [--set seed=N] [--set age=N]`;
   muscles with `look anatomy --nolod --set layer=1 --set region=N`; face with `tools\anatomy\face_look.bat out.png -shots all -skin [-f]`.
   One `--set` before every knob. At least: man, woman, figures 1, 4 and 7, age 75, two seeds; near and at 15 m.
2. *Review by fresh eyes.* Give the pictures and the code to a subagent that does not know your opinion: what is not human here,
   what is wrong by anatomy, where does the code break at the ends of its range? Compare with published sizes, and name the source.
3. *List* the faults by how much a player sees them. Correct from the top. A green test does not close a fault that is seen.
4. *Prove*: tests green for both sexes, the same cameras before and after.

**Second round**: the same again with a new reviewer, on the corrected part.

Own files only; a fault in another part goes to its session or to the lead. Load rule of `CLAUDE.md`: `cap.ps1` first, `-Show` before heavy
work, one build and one picture at a time (nine sessions share the computer). Commit after each round on your own branch, do not push.
Report: what each round found, what is corrected, what is still bad, with before and after pictures in `docs/anatomy/proof/<part>/`.
