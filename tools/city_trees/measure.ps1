# What the street trees and the fallen leaves cost the card: with them and without by turns
# within one start of the game, so whatever else runs on the machine weighs on both.
#   tools\city_trees\measure.ps1 [-Exe build\person.exe] [-Views street,crown] [-Extra '-firsttrees'] [-Frames 360]
# -firsttrees: the older pack (assets\city\trees). It lifts the game's own limit on the card
# for those seconds: one run at a time (CLAUDE.md).
param([string]$Exe = 'build\person.exe', [string]$Views = 'street,crown,rows', [int]$Frames = 360, [string]$Season = '-clear -day 300 -hour 13', [string]$Extra = '', [int]$WaitFor = 600)
$places = @{ street = '455,1.7,-641,540,7,-645'; crown = '3.5,1.7,-464.5,9,6,-470'; rows = '-575,1.7,-640,-480,6,-648' }
$root = (Resolve-Path "$PSScriptRoot\..\..").Path; $game = (Resolve-Path $Exe).Path
$cwd = "$root\build_look\measure"; New-Item -ItemType Directory -Force $cwd | Out-Null
if (-not (Test-Path "$cwd\assets")) { New-Item -ItemType Junction -Path "$cwd\assets" -Target "$root\assets" | Out-Null }
foreach ($v in $Views -split ',') {
  $until = (Get-Date).AddSeconds($WaitFor); $room = $false
  while ((Get-Date) -lt $until) {
    $now = (powershell -NoProfile -ExecutionPolicy Bypass -File "$root\tools\load\cap.ps1" -Show) -join ' '
    $free = (& nvidia-smi --query-gpu=memory.free --format=csv,noheader,nounits) -as [int]      # the city wants six gigabytes of it
    if ($free -ge 7000 -and $now -match 'processor (\d+)%.*card (\d+)%' -and [int]$Matches[1] -lt 75 -and [int]$Matches[2] -lt 40) { $room = $true; break }
    Start-Sleep -Seconds 5
  }
  if (-not $room) { "${v}: not measured, others had the card for $WaitFor s"; continue }
  if (Test-Path "$cwd\bench.txt") { Remove-Item "$cwd\bench.txt" }
  $env:PM_GFX_PROFILE = '1'; $env:PM_FULL_LOAD = '1'
  $p = Start-Process $game -ArgumentList "-newyork -at -60,-700,0 -afoot -nohud -notraffic -nodof -res 1600x900 -novsync -bench $Frames -treecost $Season $Extra -cam $($places[$v])" -WorkingDirectory $cwd -PassThru
  $env:PM_GFX_PROFILE = $null; $env:PM_FULL_LOAD = $null
  if (-not $p.WaitForExit(240000)) { $p.Kill(); "${v}: stopped after 240 s"; continue }
  if (-not (Test-Path "$cwd\bench.txt")) { "${v}: no report, exit $($p.ExitCode)"; continue }
  $used, $given = foreach ($k in 'driver_usage_peak_mib', 'driver_budget_mib') { [double]((Select-String -Path "$cwd\bench.txt" -Pattern "^$k ([\d.]+)").Matches[0].Groups[1].Value) }
  "${v} ${Extra}: $(if ($given -lt $used) { "NOT VALID, $given MB of room for $used" })"
  Select-String -Path "$cwd\bench.txt" -Pattern '^(tree|pictures_mib|driver_usage|driver_budget|median_ms)' | ForEach-Object { '   ' + $_.Line }
}
