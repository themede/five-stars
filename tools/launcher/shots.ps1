# Photographs New York for the launcher's background. Waits for a free graphics card first.
#   tools\launcher\shots.ps1 -Out build\shots\ny [-Only dry,wet,dusk] [-Exe build\person.exe]
# The chosen ones go to launcher\public with pick.ps1. In use now:
#   pick.ps1 build\shots\ny "avenue_rain:338,0,1582" "skyline_dusk:300,90,1440" avenue_high "skyline:560,130,1280"
# New York takes three minutes to load and about 5 GB of the card's memory. On the pavement
# people walk into the picture and stand too bright under the lamps: from above is safer.
# #high after a place takes it with every ray traced (needs an RTX card) and holds until the next #: ny-1 is taken so.
param([string]$Out = 'build\shots\ny', [string]$Exe = 'build\person.exe', [string]$Only = '', [int]$WaitMinutes = 20)
$dry = [ordered]@{
  avenue_dusk = '-50,2.1,-40,-62,16,-330@19.3'; avenue_high = '-60,26,60,-60,22,-330@19.0'
  bridge = '960,7,120,1330,34,245@18.8'; skyline = '1180,14,40,300,70,-60@19.2'
}
$wet = [ordered]@{
  avenue_rain = '-51,1.9,-120,-62,12,-400@21.3#high'; corner_rain = '-44,1.8,-70,-90,7,-100@21.3#off'
}
$dusk = [ordered]@{
  skyline_dusk = '980,9,-40,300,75,-90@17.6'; skyline_late = '980,9,-40,300,75,-90@18.1'; avenue_blue = '-60,17,40,-60,14,-330@17.8'
}
$sets = @{ dusk = @($dusk, '-cloudy'); dry = @($dry, '-cloudy'); wet = @($wet, '-rain') }
foreach ($name in 'dry','wet','dusk') {
  if ($Only -and ($Only -split ',') -notcontains $name) { continue }
  $end = (Get-Date).AddMinutes($WaitMinutes)
  while ((Get-Date) -lt $end) {
    $gpu = [int](nvidia-smi --query-gpu=utilization.gpu --format=csv,noheader,nounits | Select-Object -First 1)
    if ($gpu -lt 60) { break }
    Start-Sleep 5
  }
  if ($gpu -ge 60) { "the card stayed busy ($gpu%): $name not taken"; continue }
  $views, $weather = $sets[$name]
  $list = ($views.Values) -join ';'
  & "$PSScriptRoot\..\rain_shot.ps1" -Exe $Exe -Out $Out -Timeout 420 -FreeMB 5000 -WaitFor 1500 -Runs @{ $name = "-newyork $weather -nohud -afoot -quality high -res 1920x1080 -shot 5 -cam $list" }
  $keys = @($views.Keys)
  for ($i = 0; $i -lt $keys.Count; ++$i) { if (Test-Path "$Out\$($name)_$i.png") { Move-Item -Force "$Out\$($name)_$i.png" "$Out\$($keys[$i]).png" } }
}
