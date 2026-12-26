# Photographs the street trees and the fallen leaves of New York from fixed places.
#   tools\city_trees\shoot.ps1 -Out build_look\before [-Exe build\person.exe] [-Sets autumn,rain,summer,bare] [-Only street,crown]
# A set is one start of the game: autumn (day 300, by day, at dusk and at night), rain, summer
# (day 200), bare (day 326, the last leaves). Leaves <set>_<view>.png. One game at a time, and
# only once the computer has room for it (CLAUDE.md).
param([string]$Out, [string]$Exe = 'build\person.exe', [string]$Sets = 'autumn,rain,summer', [string]$Only = '', [string]$Extra = '', [int]$WaitFor = 900)
$places = [ordered]@{
  street = '455,1.7,-641,540,7,-645'           # houses on both sides, trees along the kerb
  rows   = '-575,1.7,-640,-480,6,-648'
  trunk  = '3.5,1.7,-464.5,6.5,1.5,-466.5'
  crown  = '3.5,1.7,-464.5,9,6,-470'
  kerb   = '470.3,1.65,-633.6,472.8,0,-635.9'       # what lies in the gutter (tests/ny_leaves.cpp lists such places)
  pit    = '483.4,1.3,-632.9,485.3,0.1,-634.7'      # and in the pit of a tree
  heap   = '-218.7,1.5,437.2,-216.3,0.2,434.6'
  sacks  = '514.6,1.4,-887.4,513.3,0.4,-885.2'
  wall   = '407,1.4,-873.8,405.2,0.1,-871.7'
  park   = '-268,1.7,561,-262,6,574'
}
$runs = @{ autumn = @('-clear -day 300', '13'); rain = @('-rain -day 300', '14'); summer = @('-clear -day 200', '13'); bare = @('-clear -day 326', '13') }
$pick = @($places.Keys | Where-Object { -not $Only -or ($Only -split ',') -contains $_ })
foreach ($s in $Sets -split ',') {
  $shots = @($pick | ForEach-Object { [pscustomobject]@{ Name = "${s}_$_"; Cam = "$($places[$_])@$($runs[$s][1])" } })
  if ($s -eq 'autumn') {
    foreach ($v in $pick | Where-Object { 'street', 'crown' -contains $_ }) {
      $shots += [pscustomobject]@{ Name = "dusk_$v"; Cam = "$($places[$v])@17.2" }
      $shots += [pscustomobject]@{ Name = "night_$v"; Cam = "$($places[$v])@21.5" }
    }
  }
  $until = (Get-Date).AddSeconds($WaitFor)
  while ((Get-Date) -lt $until) {
    $now = (powershell -NoProfile -ExecutionPolicy Bypass -File "$PSScriptRoot\..\load\cap.ps1" -Show) -join ' '
    if ($now -match 'processor (\d+)%.*card (\d+)%' -and [int]$Matches[1] -lt 75 -and [int]$Matches[2] -lt 60) { break }
    Start-Sleep -Seconds 5
  }
  $run = "-newyork -at -60,-700,0 -afoot -nohud -notraffic -nodof -res 1600x900 -hz 15 -shot 4 $($runs[$s][0]) -hour $($runs[$s][1]) $Extra -cam $(($shots.Cam) -join ';')"
  & "$PSScriptRoot\..\rain_shot.ps1" -Exe $Exe -Out $Out -Timeout 240 -Runs @{ $s = $run } | Where-Object { $_ -notmatch '\.png$' }
  for ($i = 0; $i -lt $shots.Count; ++$i) { if (Test-Path "$Out\${s}_$i.png") { Move-Item -Force "$Out\${s}_$i.png" "$Out\$($shots[$i].Name).png" } }
}
