# Photographs New York from fixed places, for the before and after of a texture.
#   tools\city_look\ny.ps1 -Out build_look\t\001_before [-Exe build\person.exe] [-Only tenements,brick_wall] [-Hour 13] [-Sky clear]
# All the places are one start of the game. Waits until the card has room (CLAUDE.md).
param([string]$Out, [string]$Exe = 'build\person.exe', [string]$Only = '', [string]$Hour = '13', [string]$Sky = 'clear', [string]$Extra = '', [int]$WaitFor = 3000)
$places = [ordered]@{
  tenements   = '455,1.7,-641,540,7,-645'          # east along a street of brick houses
  brownstones = '-575,1.7,-640,-480,6,-648'        # row houses on the left, warehouses on the right
  avenue      = '-62,1.7,-60,-58,16,60'            # between towers
  midrise     = '-62,1.7,-960,-40,14,-880'
  brick_wall  = '529,1.7,-643.6,532,3.2,-648'      # the wall itself, from the pavement
  brown_wall  = '-461,1.7,-643.6,-458,3.2,-648'
  tower_foot  = '-50,1.7,-110,-46,3.5,-100'
  pavement    = '-68,1.6,-700,-71,0,-696.5'
  road        = '-62,1.6,-705,-59,0,-700'
  trunk       = '3.5,1.7,-464.5,6.5,1.5,-466.5'    # a street tree, close
  crown       = '-268,1.7,561,-262,6,574'
  roofs       = '-200,52,-690,-330,14,-600'
  frame       = '2560,1.7,137,2640,4,127'          # wooden houses of the second borough
  queens      = '1985,1.7,140,2080,7,120'
  quay        = '1985,1.7,690,1988,0.6,730'        # setts and the old tram's rails
  esplanade   = '762,2.9,-790,772,2.2,-740'        # setts of the river walk
  containers  = '845,2.9,-770,860,4,-790'
  court       = '140,1.7,540,160,1,556'            # gravel by the museum
  bags        = '3514,1.6,1620,3518,0.3,1625'      # rubbish on the kerb of the third borough
  under_el    = '702,1.7,-40,705,7,20'             # under the drive on its iron legs
  far_shore   = '776,3,-300,1100,30,-420'          # hills and bridges across the river
  bar         = '-626.0,1.7,244.4,-616,1.2,252'    # rooms, from a corner of each
  bakery      = '179.2,1.7,-592.8,185,1.2,-606'
  barber      = '608.8,1.7,-610.6,615,1.3,-618'
  class       = '607.6,1.8,252.6,615,1.5,261'
  ward        = '582.6,1.8,201.4,592,1.2,210'
  post        = '395.6,1.8,299.0,404,2.2,307'
  ballroom    = '9,1.8,258.6,30,3.2,276'
}
$pick = @($places.Keys | Where-Object { -not $Only -or ($Only -split ',') -contains $_ })
$until = (Get-Date).AddSeconds($WaitFor)
while ((Get-Date) -lt $until) {
  $now = (powershell -NoProfile -ExecutionPolicy Bypass -File "$PSScriptRoot\..\load\cap.ps1" -Show) -join ' '
  if ($now -match 'processor (\d+)%.*card (\d+)%' -and [int]$Matches[1] -lt 75 -and [int]$Matches[2] -lt 60) { break }
  Start-Sleep -Seconds 5
}
$run = "-newyork -at -60,-700,0 -afoot -nohud -notraffic -nodof -res 1600x900 -hz 15 -shot 4 -$Sky -hour $Hour $Extra -cam $(($pick | ForEach-Object { $places[$_] }) -join ';')"
& "$PSScriptRoot\..\rain_shot.ps1" -Exe $Exe -Out $Out -Timeout 240 -WaitFor $WaitFor -Runs @{ v = $run } | Where-Object { $_ -notmatch '\.png$' }
for ($i = 0; $i -lt $pick.Count; ++$i) { if (Test-Path "$Out\v_$i.png") { Move-Item -Force "$Out\v_$i.png" "$Out\$($pick[$i]).png" } }
