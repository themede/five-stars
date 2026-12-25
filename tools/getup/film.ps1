# Getting up in the game, filmed from a lens near the ground: one contact sheet a case.
#
#   powershell -File tools\getup\film.ps1 -Tag after [-Only front_side,back_side] [-Hz 60] [-More "-oldrise"]
#
# Each case runs in build_getup\film\<tag>\<case>; the sheet is <case>.png beside it.
# A picture's number is seconds from the blow.
param([string]$Exe = "build\person.exe", [string]$Tag, [string]$Only = "", [int]$Hz = 20, [int]$Jobs = 1,
      [string]$More = "", [double]$From = 0.8, [double]$Step = 0.3, [int]$Count = 16, [int]$Every = 3)
$root = (Resolve-Path "$PSScriptRoot\..\..").Path
$Exe = (Resolve-Path $Exe).Path
# the demo, the camera (x right, z ahead of where he stood): beside him, or ahead of him
$side = "~3.6,0.55,{0},0,0.55,{0},40"
$cases = [ordered]@{
    front_side = @("-risedemo 0",   ($side -f "1.0"));    back_side  = @("-risedemo 180", ($side -f "-1.0"))
    left_front = @("-risedemo -90", "~-1.0,0.55,3.6,-1.0,0.55,0,40"); right_front = @("-risedemo 90", "~1.0,0.55,3.6,1.0,0.55,0,40")
    front_ahead = @("-risedemo 0",  "~0.6,0.55,4.6,0,0.5,1.0,40"); back_ahead = @("-risedemo 180", "~0.8,0.55,3.0,0,0.5,-1.0,40")
    front_player = @("-risedemo 0", "");  back_player = @("-risedemo 180", "")
    trip_walk = @("-tripdemo 0,0,0,180", "~-3.6,0.8,-2.2,0,0.8,-2.2,45");  trip_jog = @("-tripdemo 1,0,0,180", "~-4.6,0.8,-5.2,0,0.8,-5.2,50")
    trip_go = @("-tripdemo 1,1,0,180", "");  slip_walk = @("-tripdemo 0,0,1,180", "~-3.6,0.8,-2.2,0,0.8,-2.2,45")
    people = @("-touchdemo 5", "");  wall_trip = @("-walldemo -walltrip", "")
}
$out = "$root\build_getup\film\$Tag"
New-Item -ItemType Directory -Force $out | Out-Null
$want = @($Only -split ',' | Where-Object { $_ })
$todo = @($cases.Keys | Where-Object { $want.Count -eq 0 -or $want -contains $_ })
$running = @()
foreach ($c in $todo) {
    while (@($running | Where-Object { -not $_.HasExited }).Count -ge $Jobs) { Start-Sleep -Milliseconds 200 }
    $d = "$out\$c"
    New-Item -ItemType Directory -Force $d | Out-Null
    Get-ChildItem $d -Filter shot*.bmp | Remove-Item
    $shot = 1.0 + $From + $Step * $Count + 0.3
    $arg = "$($cases[$c][0]) $(if ($cases[$c][1]) { '-cam ' + $cases[$c][1] }) -shot $shot -sequence $Every -hz $Hz -notraffic -fists -nohud -clear -nowild -noalive -village -res 640x480 -quality low -novsync $More"
    $running += Start-Process $Exe -ArgumentList $arg -WorkingDirectory $d -PassThru -WindowStyle Minimized
}
$t0 = Get-Date
foreach ($p in $running) {
    $left = 400000 - ((Get-Date) - $t0).TotalMilliseconds
    if (-not $p.WaitForExit([int][Math]::Max($left, 1000))) { "timed out: $($p.Id)"; Stop-Process -Id $p.Id -Force }
}
Add-Type -AssemblyName System.Drawing
foreach ($c in $todo) {
    $shots = @(Get-ChildItem "$out\$c" -Filter shot*.bmp | Sort-Object { [int]($_.BaseName -replace '\D','') })
    if (-not $shots) { "no frames: $c"; continue }
    $w = 400; $h = 300; $cols = 4
    $sheet = New-Object System.Drawing.Bitmap ($w * $cols), ($h * [Math]::Ceiling($Count / $cols))
    $g = [System.Drawing.Graphics]::FromImage($sheet)
    $g.InterpolationMode = 'HighQualityBicubic'
    $font = New-Object System.Drawing.Font 'Consolas', 13
    for ($k = 0; $k -lt $Count; $k++) {
        $t = $From + $Step * $k
        $fr = [Math]::Min([Math]::Max([int][Math]::Round((1.0 + $t) * $Hz / $Every) - 1, 0), $shots.Count - 1)
        $img = [System.Drawing.Image]::FromFile($shots[$fr].FullName)
        $x = $w * ($k % $cols); $y = $h * [Math]::Floor($k / $cols)
        $g.DrawImage($img, $x, $y, $w, $h)
        $g.DrawString(('{0:0.00}' -f $t), $font, [System.Drawing.Brushes]::Yellow, $x + 4, $y + 4)
        $img.Dispose()
    }
    $sheet.Save("$out\$c.png"); $g.Dispose(); $sheet.Dispose()
    "$c : $($shots.Count) frames"
}
