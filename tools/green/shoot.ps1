# Photographs Hamilton Green, the park of New York, from fixed places.
#   tools\green\shoot.ps1 -Out build_look\before [-Exe build\person.exe] [-Sky dry,rain,snow] [-Views path,lawn] [-Hours 13,17.6]
# Leaves <hour>_<view>.png for the dry run and <sky>_<view>.png for the others. All the
# hours of a sky are one start of the game: loading is most of what a picture costs.
# One game at a time, and only once the computer has room for it (CLAUDE.md).
param([string]$Out, [string]$Exe = 'build\person.exe', [string]$Sky = 'dry,rain', [string]$Views = '', [string]$Hours = '13,17.6', [string]$Extra = '', [int]$WaitFor = 900)
$places = [ordered]@{
  path  = '-195,1.7,480,-190,0.2,500'; lawn = '-240,1.7,560,-225,0.2,580'; edge = '-192.6,1.1,497,-190.9,0.1,499.4'
  hedge = '-193.4,1.3,505,-190.6,0.7,508.5'; pond = '-268,1.7,561,-258,0.1,574'; wide = '-150,9,640,-215,0,560'
  low   = '-236,0.35,548,-228,0.25,560'; ring = '-296,1.7,470,-299.5,0.1,480'
  front = '2,1.7,-464.5,12,0.5,-468.9'       # a clipped hedge in front of a landmark
}
$pick = @($places.Keys | Where-Object { -not $Views -or ($Views -split ',') -contains $_ })
$cap = "$PSScriptRoot\..\load\cap.ps1"
foreach ($s in $Sky -split ',') {
  $until = (Get-Date).AddSeconds($WaitFor)
  while ((Get-Date) -lt $until) {
    $now = (powershell -NoProfile -ExecutionPolicy Bypass -File $cap -Show) -join ' '
    if ($now -match 'processor (\d+)%.*card (\d+)%' -and [int]$Matches[1] -lt 75 -and [int]$Matches[2] -lt 60) { break }
    Start-Sleep -Seconds 6
  }
  $shots = @()
  foreach ($h in $(if ($s -eq 'dry') { $Hours -split ',' } else { '14' })) {
    foreach ($v in $pick) { $shots += [pscustomobject]@{ Name = $(if ($s -eq 'dry') { "${h}_$v" } else { "${s}_$v" }); Cam = "$($places[$v])@$h" } }
  }
  $run = "-newyork -at -60,-700,0 -afoot -nohud -notraffic -nodof -res 1600x900 -hz 15 -shot 4 $(if ($s -eq 'dry') { '-clear' } else { "-$s" }) $Extra -cam $(($shots.Cam) -join ';')"        # no quotes: the game would keep them
  # 15 steps a second: the same pictures for a quarter of the frames
  & "$PSScriptRoot\..\rain_shot.ps1" -Exe $Exe -Out $Out -Timeout 200 -Runs @{ $s = $run } | Where-Object { $_ -notmatch '\.png$' }
  for ($i = 0; $i -lt $shots.Count; ++$i) { if (Test-Path "$Out\${s}_$i.png") { Move-Item -Force "$Out\${s}_$i.png" "$Out\$($shots[$i].Name).png" } }
}
