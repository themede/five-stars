# Films the car knocking things down, one run of the game for all of them, and lays each
# out on a sheet of its own; what each cost the car and the frame is in numbers.txt.
#   tools\street\film.ps1 -Scenes 'hydrant,50;lamp,50,-0.85;cone,50,0,1' -Out build\street
# A scene: kind (src/world/StreetKinds.cpp), km/h, metres off the middle (0.85: the wing),
# view (0 from the side, 1 from behind the car), which place (0 the best, 1 the next...).
# -Materials: a folder of baked tiles, where this checkout has none of its own.
param([string]$Scenes = 'signal,50;hydrant,50;bin,50;lamp,50;lantern,50;cone,50;hydrant,50,-0.85', [string]$Out = 'build\street', [string]$Exe = 'build\person.exe',
      [string]$Materials = '', [float]$Each = 2.6, [int]$Frames = 9, [float]$Hour = 14, [int]$Hz = 60, [string]$Extra = '', [int]$Timeout = 540)
Add-Type -AssemblyName System.Drawing
$root = (Resolve-Path "$PSScriptRoot\..\..").Path
$ic = [Globalization.CultureInfo]::InvariantCulture
New-Item -ItemType Directory -Force $Out | Out-Null
$Out = (Resolve-Path $Out).Path
$run = Join-Path $Out 'run'
New-Item -ItemType Directory -Force $run | Out-Null
Get-ChildItem $run -Filter *.bmp | Remove-Item
if (-not (Test-Path "$run\assets")) { New-Item -ItemType Junction -Path "$run\assets" -Target "$root\assets" | Out-Null }
# The computer is shared (CLAUDE.md): not while the card or the processor is full.
for ($i = 0; $i -lt 60; ++$i) {
    $gpu = (& nvidia-smi --query-gpu=utilization.gpu --format=csv,noheader,nounits) -as [int]
    $cpu = (Get-CimInstance Win32_Processor | Measure-Object LoadPercentage -Average).Average
    if ($gpu -lt 60 -and $cpu -lt 75) { break }
    Start-Sleep 5
}
$list = @($Scenes -split ';')
$every = [int][Math]::Max(1, [Math]::Floor($Each * $Hz / $Frames))
$a = [string]::Format($ic, '-newyork -clear -nohud -notraffic -hour {0} -res 960x540 -hz {1} -shot {2} -sequence {3} -knockfor {4} -knockdemo {5} {6}', $Hour, $Hz, ($Each * $list.Count), $every, $Each, $Scenes, $Extra)
if ($Materials) { $a += " -materials $Materials" }
$p = Start-Process (Resolve-Path $Exe).Path -ArgumentList $a -WorkingDirectory $run -PassThru -RedirectStandardError "$run\err.txt"
if (-not $p.WaitForExit($Timeout * 1000)) { $p.Kill(); "stopped after $Timeout s" }
Get-Content "$run\err.txt" | Select-String '^knock' | ForEach-Object { $_.Line } | Tee-Object "$Out\numbers.txt"
$f = @(Get-ChildItem $run -Filter shot*.bmp | Sort-Object Name)
"$($f.Count) frames"
$per = $Each * $Hz / $every; $w = 640; $h = 360
for ($s = 0; $s -lt $list.Count; ++$s) {
    $from = [int][Math]::Ceiling($s * $per); $to = [Math]::Min([int][Math]::Ceiling(($s + 1) * $per), $f.Count)
    if ($from -ge $to) { continue }
    $sheet = New-Object Drawing.Bitmap (3 * $w), ([int][Math]::Ceiling(($to - $from) / 3) * $h)
    $g = [Drawing.Graphics]::FromImage($sheet)
    for ($i = $from; $i -lt $to; ++$i) { $img = [Drawing.Image]::FromFile($f[$i].FullName); $g.DrawImage($img, (($i - $from) % 3) * $w, [Math]::Floor(($i - $from) / 3) * $h, $w, $h); $img.Dispose() }
    $g.Dispose()
    $sheet.Save((Join-Path $Out ("{0:00}_{1}.png" -f $s, ($list[$s] -replace '[^a-z0-9.-]', '_'))), 'Png'); $sheet.Dispose()
}
