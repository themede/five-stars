# Keys, mouse and camera on foot

What the player's hands do to the runner and to the picture. The code is
`src/input/FootInput.h` (keys to a direction), `src/input/Keys.h` (what is down),
`src/render/Camera.*` (`onFoot`), and the few lines of `src/main.cpp` that join them.
The proof is `tests/camera_foot.cpp`: the real controller and the real camera at 30, 60 and
144 fps and with uneven frames of 7 to 34 ms.

    node tools/phys/ctest.js camera_foot

Put beside the sources of `a43402a` the same file builds against the old rules: 72 checks
fail there, none here.

## What was wrong, worst first (60 fps)

| | before | now |
|---|---|---|
| S held 4 s, mouse still: his course bends | 833 deg, over two rings | 0 |
| A held 4 s | 417 deg | 36 |
| W+A held 4 s | 208 deg | 25 |
| the view swings by itself, at most | 238 deg/s | 10 deg/s |
| aiming with a wall at the right shoulder: frames with the lens in the wall | 224 of 241 | 0 |
| backing into a wall | 105 of 181 | 0 |
| round the corner of a house | 50 of 157 | 0 |
| an alley a metre wide, looking about | 24 of 480 | 0 |
| sprint into a wall, turn round | 6 of 300 | 0 |
| the arm jumps in one frame, at that corner | 3.29 m | 0.72 m |
| the arm jumps when a lamp post crosses it | 1.86 m | 0.01 m |
| A to D with the fingers 50 ms apart, pace lost over 0.6 s | 10.5 % | 0 |
| W to S with both down for 50 ms | 10.9 % | 0 |
| a flick of the mouse: his order is behind the picture | one frame | 0 |
| W+A, then W for 50 ms, then nothing: the stop turns him | 18 deg | 11 |
| the lens beside him, 30 against 60 fps | 0.13 m | 0.03 m |

### Why

1. **The camera ran after him and he ran after the camera.** It settled behind his back 0.7 s
   after the last mouse move, and his keys are relative to the camera. Now keys only cause a
   drift, 10 deg/s for a sidestep, less on a diagonal, none for somebody running at the lens.
   When something else leads him (P, the walk to the car), the view still falls in behind.
2. **The arm started inside the wall.** The point it hangs from leads the runner and stands
   0.42 m beside him while he aims. A ray that starts in a box finds nothing. Everything is now
   slid out from the body, the one place known to be free.
3. **A ray is thinner than a lens.** The arm is a ball of 0.20 m. It also likes 0.55 m of room
   and looks 0.16 s ahead along the turn of the view and his own motion, so most walls are eased to.
4. **No room behind him.** The arm stopped at 0.35 m whatever was there. Now the lens goes
   beside the head, and above it when that side is walled too.
5. **A passer-by in the ray switched the walls off** (the nearest hit was a person, so there was
   no hit). People do not count now, and a post under 0.45 m wide only matters next to the lens.
6. **No key down for two or three frames was an order to stop.** The last order now stands for
   50 ms if he is moving. Of two opposite keys the later one wins.
7. **The mouse turned the view after the legs had been told where to go.** Now before.
8. A tap shorter than a frame was lost, jump and shot included: `Keys` keeps it for one frame.
9. Through a sight the same hand turned the view as far as without one. It now follows the
   magnification.

## What it costs

Letting go is seen up to 50 ms later: a jog stops in 0.60 m instead of 0.43, a sprint in 2.28
instead of 2.19. Below 1.6 m/s there is no wait. `FootInput::bridge` is the number.

## Looked at and left alone

- From a key to 0.1 m/s: 33 ms at 60 fps, 21 at 144. Half a jog at 267 ms. That is the
  controller's push-off, not the input.
- In sharp corners at a sprint he leaves the middle by at most 0.04 of half a frame.
- The hips rise 5 to 6 cm in a run and that is 0.022 of half a frame on screen. The camera's own
  bob makes it 0.027. It is not in step with the feet. It hides nothing and the camera does not
  follow the hips.
- A hop, stairs, crouching and raising the sights: smooth before, unchanged.

The car's camera is untouched: `onFoot` is false there, and the test sums up its whole path and
compares it with the number the old sources give. Pictures with a locked orbit (`-front`,
`-rundemo -front`, the portrait) keep the old arm as well.

## Still not good

- With his back to a wall, or running along a facade seen from the facade's side, there are 8 cm
  behind him. The lens is beside his head and only a shoulder of his is in the picture. It used to
  be inside the wall or his chest, but he cannot be seen whole without turning the view, and the
  view is what the keys are relative to.
- At 30 fps the arm still comes in by up to 1.3 m in one frame when the view swings fast into a
  wall he touches.
- The arm knows the boxes of the city, not the cars or the tree trunks.
- Aiming with the view turning at 86 deg/s, the shoulders are 8 deg behind at 60 fps
  (`Character`, turnGain and turnRateStand under the aim lock).
- W+A let go one finger after the other still turns him 11 deg: he has begun to turn by then.

## Looking at it

`-keys w2,fwa1.5,l0.5,s2` presses the keys on a timetable, through the same code as a hand:
w a s d, f Shift, o Ctrl, c crouch, x aim, j jump, l and r turn the view at 90 deg/s.
`-at x,z,yawDeg` starts him there. `-sequence n` with `-shot` saves every n-th tick.

    person.exe -nohud -shot 4 -sequence 24 -at -30,-58,0 -keys s4
