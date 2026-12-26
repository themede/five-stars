# Photographs the big map from fixed places, all in one run of the game.
#   tools\city_map\shots.ps1 -Out scratch\map [-Only near,top] [-Extra '-marker 200,300']
# A view is x,z,pixels a metre,turned,tilted (degrees; 86 looks almost straight down).
param([string]$Out = 'scratch\map', [string]$Exe = 'build\person.exe', [string]$Only = '', [string]$Extra = '', [string]$Hour = '14')
$views = [ordered]@{
  whole = '1000,0,0.45,0,60'; midtown = '40,-120,1.3,25,45'; near = '60,-150,4,-30,38'
  bridge = '1000,240,1.2,60,35'; kings = '2300,60,1.1,-40,50'; top = '100,0,1.0,0,86'; park = '-190,520,2.2,20,42'
}
$pick = @($views.Keys | Where-Object { -not $Only -or ($Only -split ',') -contains $_ })
$list = ($pick | ForEach-Object { $views[$_] }) -join ';'
& "$PSScriptRoot\..\rain_shot.ps1" -Exe $Exe -Out $Out -Timeout 150 -Runs @{ v = "-newyork -clear -notraffic -hour $Hour -res 1600x900 -shot 1.5 -mapview $list $Extra" } |
  Where-Object { $_ -notmatch '\.png$' }
for ($i = 0; $i -lt $pick.Count; ++$i) { if (Test-Path "$Out\v_$i.png") { Move-Item -Force "$Out\v_$i.png" "$Out\$($pick[$i]).png"; "$Out\$($pick[$i]).png" } }
