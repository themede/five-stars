# Photographs the ten walls of Midtown from fixed places.
#   tools\city_look\shoot.ps1 -Out build\shots\after [-Materials C:\other\assets\materials\] [-Exe build\person.exe]
param([string]$Out, [string]$Materials = '', [string]$Exe = 'build\person.exe', [string]$Only = '', [string]$Extra = '')
$views = [ordered]@{
  brick = '72,1.7,-163,80,4.6,-154.5'; brownstone = '-89,1.7,-199,-81,4.6,-190.5'; glazedtile = '-89,1.7,-127,-81,4.6,-118.5'
  castconcrete = '71,1.7,17,79,4.6,25.5'; brickpaint = '-119,1.7,125,-112,4.6,133.5'; plaster = '-61,1.7,-160,-53,4.6,-169.5'
  limestone = '-73,1.7,-195,-76,3.4,-190.5'; door = '80.8,1.65,-157.9,80.8,1.6,-154.5'; storefront = '74,1.6,-158.2,72.3,1.6,-154.5'
  iron = '80.8,1.9,-157.4,80.8,3.1,-155.2'; street = '60,1.7,-164,100,9,-150'
  brick_near = '82.5,7.6,-158.4,81.6,7.5,-154.5'; brownstone_near = '-78.5,7.6,-194.4,-79.4,7.5,-190.5'; glazedtile_near = '-78.5,9.6,-122.4,-79.4,9.5,-118.5'
  castconcrete_near = '82,7.6,21.6,81,7.5,25.5'; brickpaint_near = '-109.7,7.6,129.6,-110.6,7.5,133.5'; plaster_near = '-54,7.6,-165.6,-53,7.5,-169.5'
  brick_close = '84,7.4,-156.1,82,7.3,-154.5'; brownstone_close = '-77,7.4,-192.1,-79,7.3,-190.5'; plaster_close = '-52,7.4,-167.9,-54,7.3,-169.5'
  brickpaint_close = '-108,7.4,131.9,-110,7.3,133.5'; castconcrete_close = '83.5,7.4,23.9,81.5,7.3,25.5'; glazedtile_close = '-77,9.2,-120.1,-79,9.1,-118.5'
  limestone_near = '-74.4,3.5,-193,-75.2,3.4,-190.5'; roofs = '-60,34,-60,40,14,30'
}
$pick = @($views.Keys | Where-Object { -not $Only -or ($Only -split ',') -contains $_ })
$cam = '0,1.7,-60,-16,14,-20;' + (($pick | ForEach-Object { $views[$_] }) -join ';')
$args2 = "-times -clear -nohud -notraffic -hour 14 -res 1600x900 -shot 3 -cam `"$cam`" $Extra"
if ($Materials) { $args2 += " -materials $Materials" }
& "$PSScriptRoot\..\rain_shot.ps1" -Exe $Exe -Out $Out -Timeout 150 -Runs @{ v = $args2 } | Where-Object { $_ -notmatch '\.png$' }
for ($i = 0; $i -lt $pick.Count; ++$i) { if (Test-Path "$Out\v_$($i + 1).png") { Move-Item -Force "$Out\v_$($i + 1).png" "$Out\$($pick[$i]).png" } }

