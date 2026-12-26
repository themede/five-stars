# What the grown ground of the park costs, in one start of the game a place.
#   tools\green\measure.ps1 [-Exe build\person.exe] [-Views path,lawn] [-Frames 480]
# -greencost: it is drawn for twelve frames and left out for twelve, so whatever else
# runs on the machine weighs on both alike. Left out, nothing stands in its place, not
# even the flat lawn there used to be, so the number is a little too high.
# It lifts the game's own limit on the card for those few seconds: one run at a time.
param([string]$Exe = 'build\person.exe', [string]$Views = 'path,lawn', [int]$Frames = 480, [string]$Extra = '-clear -hour 13', [int]$WaitFor = 900)
$places = @{ path = '-195,1.7,480,-190,0.2,500'; lawn = '-240,1.7,560,-225,0.2,580'; wide = '-150,9,640,-215,0,560'; edge = '-192.6,1.1,497,-190.9,0.1,499.4' }
$root = (Resolve-Path "$PSScriptRoot\..\..").Path; $game = (Resolve-Path $Exe).Path; $cap = "$root\tools\load\cap.ps1"
$cwd = "$root\build_look\measure"; New-Item -ItemType Directory -Force $cwd | Out-Null
if (-not (Test-Path "$cwd\assets")) { New-Item -ItemType Junction -Path "$cwd\assets" -Target "$root\assets" | Out-Null }
foreach ($v in $Views -split ',') {
  $until = (Get-Date).AddSeconds($WaitFor)
  while ((Get-Date) -lt $until) {
    $now = (powershell -NoProfile -ExecutionPolicy Bypass -File $cap -Show) -join ' '
    if ($now -match 'processor (\d+)%.*card (\d+)%' -and [int]$Matches[1] -lt 75 -and [int]$Matches[2] -lt 40) { break }
    Start-Sleep -Seconds 5
  }
  if (Test-Path "$cwd\bench.txt") { Remove-Item "$cwd\bench.txt" }
  $env:PM_GFX_PROFILE = '1'; $env:PM_FULL_LOAD = '1'
  $p = Start-Process $game -ArgumentList "-newyork -at -60,-700,0 -afoot -nohud -notraffic -nodof -res 1600x900 -novsync -bench $Frames -greencost $Extra -cam $($places[$v])" -WorkingDirectory $cwd -PassThru
  $env:PM_GFX_PROFILE = $null; $env:PM_FULL_LOAD = $null
  if (-not $p.WaitForExit(240000)) { $p.Kill(); "${v}: stopped after 240 s"; continue }
  "${v}:"
  Select-String -Path "$cwd\bench.txt" -Pattern '^(green|driver_usage|median_ms)' -ErrorAction SilentlyContinue | ForEach-Object { '   ' + $_.Line }
}
