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
