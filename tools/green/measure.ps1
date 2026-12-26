# What the grown ground of the park costs: the same place with it (new) and without (old).
#   tools\green\measure.ps1 [-Exe build\person.exe] [-Views path,lawn] [-Frames 300] [-Kinds old,new,old,new]
# One line a run: graphics card and whole frame in ms, video memory in MB, draw calls.
# It lifts the game's own limit on the card for those few seconds, so one run at a time
# and only on a quiet card: other people's work on it lands in the numbers.
param([string]$Exe = 'build\person.exe', [string]$Views = 'path,lawn', [int]$Frames = 300, [string]$Kinds = 'old,new', [string]$Extra = '-clear -hour 13', [int]$WaitFor = 900)
$places = @{ path = '-195,1.7,480,-190,0.2,500'; lawn = '-240,1.7,560,-225,0.2,580'; wide = '-150,9,640,-215,0,560'; edge = '-192.6,1.1,497,-190.9,0.1,499.4' }
$root = (Resolve-Path "$PSScriptRoot\..\..").Path; $game = (Resolve-Path $Exe).Path; $cap = "$root\tools\load\cap.ps1"
$cwd = "$root\build_look\measure"; New-Item -ItemType Directory -Force $cwd | Out-Null
if (-not (Test-Path "$cwd\assets")) { New-Item -ItemType Junction -Path "$cwd\assets" -Target "$root\assets" | Out-Null }
function Read-Number($file, $name) { $l = Select-String -Path "$cwd\$file" -Pattern "^$name ([\d.]+)" -ErrorAction SilentlyContinue | Select-Object -First 1; if ($l) { [double]$l.Matches[0].Groups[1].Value } else { -1 } }
foreach ($v in $Views -split ',') { foreach ($k in $Kinds -split ',') {
  $until = (Get-Date).AddSeconds($WaitFor)
  while ((Get-Date) -lt $until) {
    $now = (powershell -NoProfile -ExecutionPolicy Bypass -File $cap -Show) -join ' '
    if ($now -match 'processor (\d+)%.*card (\d+)%' -and [int]$Matches[1] -lt 75 -and [int]$Matches[2] -lt 25) { break }
    Start-Sleep -Seconds 6
  }
  foreach ($f in 'bench.txt', 'gfx_profile.txt') { if (Test-Path "$cwd\$f") { Remove-Item "$cwd\$f" } }
  $env:PM_GFX_PROFILE = '1'; $env:PM_FULL_LOAD = '1'
  $p = Start-Process $game -ArgumentList "-newyork -at -60,-700,0 -afoot -nohud -notraffic -nodof -res 1600x900 -novsync -bench $Frames $Extra -cam $($places[$v]) $(if ($k -eq 'old') { '-oldground' })" -WorkingDirectory $cwd -PassThru
  $env:PM_GFX_PROFILE = $null; $env:PM_FULL_LOAD = $null
  if (-not $p.WaitForExit(240000)) { $p.Kill(); "$v ${k}: stopped after 240 s"; continue }
  '{0} {1}: card {2:n2} ms, frame {3:n2} ms (median {4:n2}, p95 {5:n2}), memory {6:n0} MB, draws {7:n0}' -f $v, $k, (Read-Number gfx_profile.txt gpu_ms), (Read-Number bench.txt avg_ms), (Read-Number bench.txt median_ms), (Read-Number bench.txt p95_ms), (Read-Number bench.txt driver_usage_peak_mib), (Read-Number gfx_profile.txt draws)
  Select-String -Path "$cwd\bench.txt" -Pattern '^green:' -ErrorAction SilentlyContinue | ForEach-Object { '   ' + $_.Line }
} }
