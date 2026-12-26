# What the grown ground of the park costs, or the city's many tiles, in one start of the game a place.
#   tools\green\measure.ps1 [-Exe build\person.exe] [-Views path,lawn] [-Frames 240]
#   tools\green\measure.ps1 -Cost tile -Views street,avenue,roofs,hall     every kind in its own tile, or all in the first eight
# -greencost: twelve frames without it, twelve with the ground, with grass, with all; what else
# runs on the machine weighs on all alike. Left out, nothing stands in its place, not
# even the flat lawn there used to be, so the number is a little too high.
# It lifts the game's own limit on the card for those few seconds: one run at a time.
param([string]$Exe = 'build\person.exe', [string]$Views = 'path,lawn', [int]$Frames = 240, [string]$Extra = '-clear -hour 13', [int]$WaitFor = 900, [string]$Cost = 'green')
$places = @{ path = '-195,1.7,480,-190,0.2,500'; lawn = '-240,1.7,560,-225,0.2,580'; wide = '-150,9,640,-215,0,560'; edge = '-192.6,1.1,497,-190.9,0.1,499.4'
  walk = '2900,2.0,-735,2930,0.4,-730'; graves = '2830,1.7,1146,2838,0.1,1130'; quay = '1966,1.7,62,1955,0.2,76'; gardens = '2218,1.7,-262,2230,0.3,-268'
  street = '455,1.7,-641,540,7,-645'; avenue = '-62,1.7,-60,-58,16,60'; roofs = '-200,52,-690,-330,14,-600'; hall = '9,1.8,258.6,30,3.2,276' }
$root = (Resolve-Path "$PSScriptRoot\..\..").Path; $game = (Resolve-Path $Exe).Path; $cap = "$root\tools\load\cap.ps1"
$cwd = "$root\build_look\measure"; New-Item -ItemType Directory -Force $cwd | Out-Null
if (-not (Test-Path "$cwd\assets")) { New-Item -ItemType Junction -Path "$cwd\assets" -Target "$root\assets" | Out-Null }
foreach ($v in $Views -split ',') {
  $until = (Get-Date).AddSeconds($WaitFor)
  while ((Get-Date) -lt $until) {
    $now = (powershell -NoProfile -ExecutionPolicy Bypass -File $cap -Show) -join ' '
    # The city wants six gigabytes of the card. With less free it is moved in and out of
    # the card all the time, and that is what would be measured.
    $free = (& nvidia-smi --query-gpu=memory.free --format=csv,noheader,nounits) -as [int]
    if ($free -ge 7000 -and $now -match 'processor (\d+)%.*card (\d+)%' -and [int]$Matches[1] -lt 75 -and [int]$Matches[2] -lt 40) { break }
    Start-Sleep -Seconds 5
  }
  if (Test-Path "$cwd\bench.txt") { Remove-Item "$cwd\bench.txt" }
  $env:PM_GFX_PROFILE = '1'; $env:PM_FULL_LOAD = '1'
  $p = Start-Process $game -ArgumentList "-newyork -at -60,-700,0 -afoot -nohud -notraffic -nodof -res 1600x900 -novsync -bench $Frames -$($Cost)cost $Extra -cam $($places[$v])" -WorkingDirectory $cwd -PassThru
  $env:PM_GFX_PROFILE = $null; $env:PM_FULL_LOAD = $null
  if (-not $p.WaitForExit(240000)) { $p.Kill(); "${v}: stopped after 240 s"; continue }
  $used, $room = foreach ($k in 'driver_usage_peak_mib', 'driver_budget_mib') { [double]((Select-String -Path "$cwd\bench.txt" -Pattern "^$k ([\d.]+)").Matches[0].Groups[1].Value) }
  "${v}: $(if ($room -lt $used) { "NOT VALID, $room MB of room for $used" })"
  Select-String -Path "$cwd\bench.txt" -Pattern '^(green|tile|city_draws|pictures_mib|driver_usage|median_ms)' -ErrorAction SilentlyContinue | ForEach-Object { '   ' + $_.Line }
}
