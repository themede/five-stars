# Rules for every session

## Do not overload the computer (the user's rule, 2026-12-25)

All sessions together: **processor at most 75%, graphics card at most 70%.** The user
works on this computer while sessions run on it.

1. **First command of a session**, before any build or test:

   ```
   powershell -NoProfile -ExecutionPolicy Bypass -File C:\projects\person\tools\load\cap.ps1
   ```

   It keeps the session and everything it starts on 60% of the cores, the same ones for
   all sessions; the rest is for the user's own programs. Run it again after the app or the session was restarted. Do not undo it
   (no `start /affinity`, no raised priority).
2. **Look before something heavy** (a full build, a test suite, the game):
   `cap.ps1 -Show`. If the card is at 60% or more, or the processor at 75%, wait for the
   others or do something light meanwhile.
3. **One game or viewer at a time per session**, closed when the picture is taken. The
   game holds the card under 70% itself (`src/gpu/LoadGuard.h`); a branch without that
   file must merge `origin/main` first, and until then never run with `-novsync`.
4. One build or one test suite at a time per session. Module tests can go to the laptop.
5. `PM_FULL_LOAD=1` turns the game's limit off. Only for measuring frame time, one short
   run at a time.

## Fewer pictures (the user's rule, 2026-12-26)

Sessions crawl because of pictures nobody needed. One picture of New York takes 80-120 s,
nearly all of it loading, and holds the graphics card that all sessions share.

1. **A picture only answers "does it look right".** Positions, sizes, counts, physics,
   text, "is it still there", "does it start": a test or a printed number, not a picture.
2. **Not after every edit.** Collect the changes, then look once. Normal for one task: one
   run before, one run after, and one more only if the second showed a fault. Before a run,
   know which question it answers; if there is none, do not start it.
3. **One run for all views.** `-cam "a;b;c"` takes every view in a single `-shot` run, and
   `@13` at the end of a view sets its hour. Never start the game once per angle or hour.
4. **The smallest thing that shows it**: a viewer with the one object rather than the whole
   city, `-res 960x540`, `-sequence` only for movement.
5. **On the laptop, not on this card**, while it answers. Here only what the laptop cannot do.
6. No pictures of what did not change, none just for the record or after a merge that did
   not touch your part. Frame time is measured only when the change can cost frame time.

Pictures the user asks for are always fine, and so is one last look before the work is
handed over.
