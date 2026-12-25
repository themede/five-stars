# People run into in the game, filmed: one contact sheet per case, always from the
# same lens, so that two builds can be laid side by side (docs/touch/bump.md).
#
#   powershell -File tools\bump\film.ps1 -Exe build\person.exe -Tag after [-Only jog_front,sprint_back] [-Hz 60] [-Sheets]
#
# -Sheets makes the sheets again from frames that are there.
# Each case runs in its own folder build_bump\film\<tag>\<case> (frames, touchdemo.txt),
# the sheets land in build_bump\film\<tag>\<case>.png. A frame's number is its time
# from the first contact, s.
param([string]$Exe, [string]$Tag, [string[]]$Only = @(), [int]$Hz = 60, [int]$Jobs = 2, [string]$More = "", [switch]$Sheets,
      [double[]]$At = @(-0.10, 0.0, 0.05, 0.10, 0.2, 0.3, 0.45, 0.6, 0.8, 1.0, 1.4, 2.0))
$root = (Resolve-Path "$PSScriptRoot\..\..").Path
$Exe = (Resolve-Path $Exe).Path
if ($Only.Count -eq 1) { $Only = $Only[0] -split ',' }
# gait, which way he is turned, his own speed, off the line, people
$cases = [ordered]@{
    brush_walk   = "0,0,0,0.42,1";   walk_front   = "0,0,0,0,1";     walk_side   = "0,90,0,0,1";   walk_back   = "0,180,0,0,1"
    jog_front    = "1,0,0,0,1";      jog_side     = "1,90,0,0,1";    jog_back    = "1,180,0,0,1"
    sprint_front = "2,0,0,0,1";      sprint_side  = "2,90,0,0,1";    sprint_back = "2,180,0,0,1"
    jog_walker   = "1,0,1.4,0,1";    sprint_walker = "2,180,1.4,0,1"; jog_crowd  = "1,0,0,0,9";    sprint_crowd = "2,0,0,0,9"
}
$out = "$root\build_bump\film\$Tag"
New-Item -ItemType Directory -Force $out | Out-Null
$todo = @($cases.Keys | Where-Object { $Only.Count -eq 0 -or $Only -contains $_ })
$running = @()
foreach ($c in $(if ($Sheets) { @() } else { $todo })) {
    while (@($running | Where-Object { -not $_.HasExited }).Count -ge $Jobs) { Start-Sleep -Milliseconds 300 }
    $d = "$out\$c"
    New-Item -ItemType Directory -Force $d | Out-Null
    Get-ChildItem $d -Filter shot*.bmp | Remove-Item
    $shot = 5.6
    $arg = "-touchdemo 6 -bump $($cases[$c]) -shot $shot -sequence 3 -hz $Hz -notraffic -fists -nohud -clear -nowild -res 960x540 -quality medium -novsync $More"
    $running += Start-Process $Exe -ArgumentList $arg -WorkingDirectory $d -PassThru -WindowStyle Minimized
}
$t0 = Get-Date
foreach ($p in $running) {
    $left = 900000 - ((Get-Date) - $t0).TotalMilliseconds
    if (-not $p.WaitForExit([int][Math]::Max($left, 1000))) { "timed out: $($p.Id)"; Stop-Process -Id $p.Id -Force }
}
Add-Type -AssemblyName System.Drawing
foreach ($c in $todo) {
    $d = "$out\$c"
    $rows = Get-Content "$d\touchdemo.txt" | Select-Object -Skip 1
    if (-not $rows) { "no trace: $c"; continue }
    # The contact: the first frame they are near and the one run into moves, or 0.42 m apart.
    # Never that near: the frame they were nearest in.
    $ci = 0; $near = 99.0; $met = $false
    for ($i = 0; $i -lt $rows.Count; $i++) {
        $f = $rows[$i] -split '\|'
        if ([double]$f[3] -lt 0.50 -or ([double]$f[3] -lt 1.0 -and ($f[1].Trim() -split '\s+')[0] -ne '0')) { $ci = $i; $met = $true; break }
        if ([double]$f[3] -lt $near) { $near = [double]$f[3]; $nearest = $i }
    }
    if (-not $met) { $ci = $nearest }
    $shots = @(Get-ChildItem $d -Filter shot*.bmp | Sort-Object { [int]($_.BaseName -replace '\D','') })
    $w = 384; $h = 288; $cols = 4; $n = $At.Count
    $sheet = New-Object System.Drawing.Bitmap ($w * $cols), ($h * [Math]::Ceiling($n / $cols))
    $g = [System.Drawing.Graphics]::FromImage($sheet)
    $g.InterpolationMode = 'HighQualityBicubic'
    $font = New-Object System.Drawing.Font 'Consolas', 13
    # The trace starts with the demo and so do the frames.
    for ($k = 0; $k -lt $n; $k++) {
        $fr = [int][Math]::Round(($ci + $At[$k] * $Hz) / 3)
        $fr = [Math]::Min([Math]::Max($fr, 0), $shots.Count - 1)
        $img = [System.Drawing.Image]::FromFile($shots[$fr].FullName)
        $x = ($k % $cols) * $w; $y = [Math]::Floor($k / $cols) * $h
        $ch = $img.Height * 0.86; $cw = $ch * $w / $h
        $src = New-Object System.Drawing.RectangleF (($img.Width - $cw) / 2), ($img.Height * 0.09), $cw, $ch
        $dst = New-Object System.Drawing.RectangleF $x, $y, $w, $h
        $g.DrawImage($img, $dst, $src, 'Pixel')
        $g.DrawString(("{0:+0.00;-0.00;0.00} s" -f $At[$k]), $font, [System.Drawing.Brushes]::Yellow, $x + 4, $y + 4)
        $img.Dispose()
    }
    $g.Dispose(); $sheet.Save("$out\$c.png", 'Png'); $sheet.Dispose()
    "$c contact at row $ci of $($rows.Count), $($shots.Count) frames"
}
