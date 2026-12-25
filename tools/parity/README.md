# Parity D3D11 → Vulkan

`parity.ps1` captures the same five frames and the same frame time measurement on two
exes (base and candidate) and puts them side by side with the numbers.

```
powershell -NoProfile -ExecutionPolicy Bypass -File tools\parity\parity.ps1 -Baseline build_parity_dx\person.exe -Candidate build_vk\person.exe -Out C:\Temp\parity_vk
powershell -NoProfile -ExecutionPolicy Bypass -File tools\parity\parity.ps1 -Baseline build_parity_dx\person.exe -Noise
```

- Each exe is copied to `<Out>\stage\a|b\pm_a.exe|pm_b.exe` together with the `shaders`
  folder and the dlls next to it (another session kills `person.exe` by name, and the
  shaders get frozen this way); `<Out>\stage\assets` is a junction to `assets`.
- The `-Out` path must not contain `-`: flags are searched for as a substring of the
  whole command line. The default is `%TEMP%\pm_parity`; two sessions at once use
  different `-Out`.
- Output: `shots\a_<view>.png`, `side_<view>.png` (base on the left, candidate on the
  right), `diff_<view>.png` (|a−b| × 4), `montage.png` (all views: base | candidate |
  diff), `report.txt`.
- Numbers per view: mean |a−b| for the R, G, B channels (0..255), maximum channel
  difference, share of pixels where the difference is over 8.
- `-Noise` — the base against itself (two copies): the noise floor.
- `-Views park,car`, `-NoShots`, `-NoBench`, `-Frames 600`, `-Runs 3`, `-Gain 4`.

## Five views

A 1440×810 window, the world runs at a fixed step of 1/60, the mouse has no effect.

| view | command line |
|---|---|
| park from behind the player's back | `person.exe -shot 3 -nodof -cam 0,2.2,-77.2,0,1.3,-66` |
| corner of a building | `person.exe -shot 3 -nodof -cam -36,1.7,-30,-46,5,-41` |
| car | `person.exe -shot 3 -nodof -car -cam 19.5,1.6,-38,24.5,0.7,-33.5` |
| passer-by up close | `person.exe -shot 3 -nodof -nosoldier -cam 0.9,1.45,-71.6,0,1.15,-74,50` |
| fountain | `person.exe -shot 3 -nodof -cam 6.5,2.6,-60,0,0.4,-66` |

The BMP (`shot000.bmp`) is written into the working folder.

## Frame time

`person.exe -bench 600 -novsync -cam 0,2.2,-77.2,0,1.3,-66` — 120 warm-up frames are not
counted, then 600 frames from present to present; it writes `bench.txt` (`frames`,
`avg_ms`, `p95_ms`, `max_ms`) into the working folder and exits.
The world step is the same 1/60, so every run draws the same frames.
Depth of field is on (the full pipeline). The script does 3 runs per exe interleaved
(a, b, a, b…) and takes the median.

## D3D11 base and noise floor (2026-12-03)

Build: the tree at `78f18fd` + the `-bench` flag, D3D11 (`PM_VULKAN` off), Release,
`build_parity_dx`. RTX 5070, Core Ultra 7 265KF, other sessions were working in
parallel.

Noise (the same exe twice):

| view | mean R/G/B | max | > 8 |
|---|---|---|---|
| park | 0.000 / 0.000 / 0.000 | 1 | 0 % |
| building | 0.000 / 0.000 / 0.000 | 0 | 0 % |
| car | 0.000 / 0.000 / 0.000 | 3 | 0 % |
| passer-by | 0.000 / 0.000 / 0.000 | 0 | 0 % |
| fountain | 0.000 / 0.000 / 0.000 | 0 | 0 % |

A repeat matches to within 0–3 levels in isolated pixels. So everything where the
candidate has max above 3 or a non-zero share of > 8 is a real difference.

D3D11 frame time, median of three: **avg 5.11 ms, p95 5.67 ms (~196 fps)**; a second
copy of the same exe: avg 5.12, p95 5.57. Individual runs are 4.90–5.15 ms, that is, a
difference of less than ~0.3 ms (~5 %) is noise.

The base is comparable only with builds no older than `78f18fd`: the `CBAO` slot was
fixed there (b6 → b10); because of it every frame used to be 30 % darker.

## Result: Vulkan against D3D11 (2026-12-03)

Base `build_dx` (D3D11, the tree up to `a8a465b`), candidate `build_vk` (`01f1c4b`,
Vulkan only).

| view | mean R/G/B | max | > 8 |
|---|---|---|---|
| park | 0.773 / 0.770 / 0.774 | 55 | 1.7 % |
| building | 0.580 / 0.683 / 0.609 | 46 | 1.0 % |
| car | 0.446 / 0.552 / 0.455 | 48 | 1.3 % |
| passer-by | 0.997 / 1.007 / 1.038 | 52 | 2.5 % |
| fountain | 1.183 / 1.188 / 1.280 | 68 | 3.3 % |

Vulkan noise (`-Noise`): 0 on all views. The difference is real but without structure:
±1–2 levels almost everywhere (fxc and dxc round differently) and more on the scans whose
mips are built not by the driver but by `vkCmdBlitImage`. Frame time, 5 runs interleaved,
median: D3D11 avg 5.18 / p95 5.67 ms, Vulkan 5.02 / 5.46 ms.
Shots and the difference mask: `docs/forge/proof/vulkan.md`.
