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
