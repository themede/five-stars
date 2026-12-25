# Four rounds of review for every part (the user, 25 December)

The user's order, late on 25 December: **stop at four rounds** (first two, then ten were asked for). After each round correct, then tell everybody;
rounds already done count. Skin maps are left out: `anat-textures` works on them apart.

**Before the first round** merge `anat/whole` into your branch: all regions, face, skin, carriage, fitness and living are
joined there. `BodyShape` of `src/anim` is now called `FigureShape`.

## The rounds
Each has one question, so the rounds do not find the same thing again. **Rounds 1 to 4 are the work.** 5 to 10 are no longer ordered: whoever
is inside one finishes what is begun and stops. They stay here as questions for the look at the whole person.

| Round | Question | People to look at |
| --- | --- | --- |
| 1 | **Gross faults**: what is not human at first sight, from all sides, on the whole person? | man, woman |
| 2 | **Anatomy**: is each form in its place, of the right size and direction? Against published tables, source named | man, woman |
| 3 | **Borders** with the neighbours: steps, gaps, wings, folds where two parts meet | man, woman, figure 4 |
| 4 | **The woman** for herself: what is still a man made smaller? | women of figures 1, 2, 4, 6 |
| 5 | **Figures**: thin, stout, very stout, bodybuilder, and the way between them | figures 1 to 7, both sexes |
| 6 | **Different people**: told apart, all believable, no copies | 12 seeds, extreme seeds |
| 7 | **Age**: 20, 45, 75 years | both sexes |
| 8 | **Movement**: bent, raised, tense, sitting, crouching, running; for the face: open mouth, blink, smile | man, woman, figures 4 and 7 |
| 9 | **Code and cost**: ends of the range, bad input, build time, triangles, memory, 15 to 144 fps | all |
| 10 | **Everything again** by a new reviewer who knows only the pictures; compare with round 1 | all |

Parts without a mesh (fitness, carriage, living) ask the same questions of their rules, movement and picture.

## One round
1. **Look** at your part on the whole person: `forge\build.bat libs`, `forge\build.bat anatomy_skin`, then
   `build\forge\forge.exe look anatomy_skin --nolod --set real=1 [--set female=1] [--set figure=N] [--set seed=N] [--set age=N]`;
   muscles with `look anatomy --nolod --set layer=1 --set region=N`; face with `tools\anatomy\face_look.bat out.png -shots all -skin [-f]`.
   One `--set` before every knob. Reuse pictures; build only what the question needs.
2. **Review**: a subagent that has not seen your opinion gets the pictures, the question and the matter of the last rounds that is still open.
   One reviewer a round is enough. It names place, picture, what is right in nature, and weight: heavy, middle, light.
3. **Correct** heavy and middle faults, from the most seen. A green test does not close a fault that is seen. Never make up a fault to fill a round:
   "nothing heavy found" is a good result, write it down and go on.
4. **Prove**: tests green for both sexes, the same cameras before and after. Commit.
5. **Tell everybody**: add the round to YOUR file `C:\projects\person\.claude\anatomy-rounds\<part>.md` (skull, face, trunk, arm, leg, skin,
   fitness, carriage, living): commit, what was found, what is corrected, what is open, **which marks, names or borders moved** and who has to act.
   At the start of every round read the files of the others, and merge the branch of a neighbour whose change touches you.
   Send a message only when a neighbour must act before going on; do not answer thanks or receipts.

Section 12 of `PLAN.md` lists what is to be added; do the lines marked **now** that name your part, inside the round that asks about it.

## Rules
Own files only. Load rule of `CLAUDE.md`: `cap.ps1` first, `-Show` before heavy work, one build and one picture at a time: nine sessions share
the computer, so wait your turn. Do not push. If a fault comes back a third time, stop patching it: say why and propose another way.
Report to the lead after round 4 (or when stuck): what got better, what is still bad, before and after in `docs/anatomy/proof/<part>/`.

## After that
The lead joins all branches, looks over the whole person once with the questions 5 to 10, corrects what is heavy, then the game, then shows the user.
