# The player keeps his feet, filmed (docs/touch/bump.md): bumps and somebody lying from
# behind the player, a wall, and a blow to the face from the side.
#
#   powershell -File tools\bump\steady.ps1 -Exe build\person.exe -Tag after [-Only wall,blow] [-Jobs 3]
#
# Frames and a sheet a case in build_bump\steady\<tag>.
param([string]$Exe, [string]$Tag, [string[]]$Only = @(), [int]$Jobs = 3)
$root = (Resolve-Path "$PSScriptRoot\..\..").Path
$Exe = (Resolve-Path $Exe).Path
if ($Only.Count -eq 1) { $Only = $Only[0] -split ',' }
# arguments, s of the first picture, s between pictures
$cases = [ordered]@{
    jog_one      = @("-touchdemo 6 -bump 1,0,0,0,1 -herocam", 2.6, 0.15);   sprint_one   = @("-touchdemo 6 -bump 2,0,0,0,1 -herocam", 2.6, 0.15)
    jog_group    = @("-touchdemo 6 -bump 1,0,0,0,9 -herocam", 2.6, 0.2);    sprint_group = @("-touchdemo 6 -bump 2,0,0,0,9 -herocam", 2.6, 0.2)
    lying        = @("-touchdemo 4 -wallgait 2 -herocam", 2.0, 0.12)
    wall         = @("-walldemo 0 -wallgait 2 -wallview 60", 1.6, 0.12)
    blow         = @("-touchdemo 3", 2.55, 0.1)
}
Add-Type -AssemblyName System.Drawing
$todo = @($cases.Keys | Where-Object { $Only.Count -eq 0 -or $Only -contains $_ })
$running = @()
foreach ($c in $todo) {
    while (@($running | Where-Object { -not $_.HasExited }).Count -ge $Jobs) { Start-Sleep -Milliseconds 300 }
    $d = "$root\build_bump\steady\$Tag\$c"
    New-Item -ItemType Directory -Force $d | Out-Null
    Get-ChildItem $d -Filter shot*.bmp | Remove-Item
    $end = $cases[$c][1] + 12 * $cases[$c][2]
    $running += Start-Process $Exe -ArgumentList "$($cases[$c][0]) -shot $end -sequence 3 -hz 60 -notraffic -fists -nohud -clear -nowild -res 960x540 -quality low -novsync" -WorkingDirectory $d -PassThru -WindowStyle Minimized
}
$t0 = Get-Date
foreach ($p in $running) {
    if (-not $p.WaitForExit([int][Math]::Max(500000 - ((Get-Date) - $t0).TotalMilliseconds, 1000))) { "timed out: $($p.Id)"; Stop-Process -Id $p.Id -Force }
}
foreach ($c in $todo) {
    $d = "$root\build_bump\steady\$Tag\$c"
    $shots = @(Get-ChildItem $d -Filter shot*.bmp | Sort-Object { [int]($_.BaseName -replace '\D','') })
    if ($shots.Count -lt 10) { "no frames: $c"; continue }
    $end = $cases[$c][1] + 12 * $cases[$c][2]
    $w = 480; $h = 270
    $sheet = New-Object System.Drawing.Bitmap ($w * 4), ($h * 3)
    $g = [System.Drawing.Graphics]::FromImage($sheet)
    $font = New-Object System.Drawing.Font 'Consolas', 13
    for ($k = 0; $k -lt 12; $k++) {
        $t = $cases[$c][1] + $k * $cases[$c][2]
        $fr = [Math]::Max(0, $shots.Count - 1 - [int][Math]::Round(($end - $t) * 20))      # the last frame is at -shot
        $img = [System.Drawing.Image]::FromFile($shots[$fr].FullName)
        $x = ($k % 4) * $w; $y = [Math]::Floor($k / 4) * $h
        $g.DrawImage($img, $x, $y, $w, $h)
        $g.DrawString(("{0:0.00} s" -f $t), $font, [System.Drawing.Brushes]::Yellow, $x + 4, $y + 4)
        $img.Dispose()
    }
    $g.Dispose(); $sheet.Save("$root\build_bump\steady\${Tag}_$c.jpg", 'Jpeg'); $sheet.Dispose()
    "$c $($shots.Count) frames"
}
