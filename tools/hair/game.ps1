# game.ps1 - pictures of the player's hair from the running game, joined into one sheet.
#   tools\hair\game.ps1 -Exe build_hair\hair.exe -Out build_hair\shots\a -Flags "-woman -hair bob" -Views front,side,back
# Views are named below. One game at a time; each picture is one run of a few seconds.
param([string]$Exe, [string]$Out, [string]$Flags = "", [string]$Views = "front,quarter,side,back", [string]$Shot = "2.5", [int]$Crop = 0, [string]$Name = "sheet")
$ErrorActionPreference = "Stop"
$root = (Resolve-Path "$PSScriptRoot\..\..").Path
$all = @{ front = "-front 0.75 -turn 0"; quarter = "-front 0.75 -turn 35"; left = "-front 0.75 -turn -50"; side = "-front 0.75 -turn 90"; back = "-front 0.9 -turn 180"; near = "-front 0.38 -turn 25"; eye = "-front 0.26 -turn 15"; far = "-front 3.5 -turn 30"; walk = "-front 1.2 -turn 60 -walkdemo"; run = "-front 1.5 -turn 60 -rundemo"; play = "" }
New-Item -ItemType Directory -Force $Out | Out-Null; $Out = (Resolve-Path $Out).Path; $Exe = (Resolve-Path $Exe).Path
Add-Type -AssemblyName System.Drawing
$tiles = @()
foreach ($v in $Views.Split(',')) {
    $work = Join-Path $Out $v; New-Item -ItemType Directory -Force $work | Out-Null; Get-ChildItem $work -Filter *.bmp | Remove-Item
    $line = "$($all[$v]) $Flags -shot $Shot -nohud -nomap"
    $p = Start-Process $Exe -ArgumentList $line -WorkingDirectory $root -PassThru
    if (-not $p.WaitForExit(180000)) { Stop-Process -Id $p.Id; Write-Output "$v took more than three minutes"; continue }
    $bmp = Get-ChildItem $root -Filter "shot*.bmp" | Sort-Object LastWriteTime | Select-Object -Last 1
    if (-not $bmp) { Write-Output "$v left no picture"; continue }
    Move-Item $bmp.FullName (Join-Path $work "shot.bmp") -Force
    $tiles += ,@($v, (Join-Path $work "shot.bmp"))
}
if ($tiles.Count) {
    $first = [System.Drawing.Image]::FromFile($tiles[0][1]); $h = 700; $w = [int]($first.Width*$h/$first.Height); if ($Crop) { $w = [Math]::Min($w, $Crop) }; $first.Dispose()
    $sheet = New-Object System.Drawing.Bitmap ($w*$tiles.Count), $h; $g = [System.Drawing.Graphics]::FromImage($sheet); $g.InterpolationMode = "HighQualityBicubic"; $x = 0
    foreach ($t in $tiles) { $im = [System.Drawing.Image]::FromFile($t[1]); $sw = [int]($im.Height*$w/$h); $sx = [int](($im.Width - $sw)/2)
        $g.DrawImage($im, (New-Object System.Drawing.Rectangle $x, 0, $w, $h), (New-Object System.Drawing.Rectangle $sx, 0, $sw, $im.Height), "Pixel"); $g.DrawString($t[0], (New-Object System.Drawing.Font "Arial", 14), [System.Drawing.Brushes]::White, $x + 6, 6); $im.Dispose(); $x += $w }
    $jpg = Join-Path $Out "$Name.jpg"; $sheet.Save($jpg, [System.Drawing.Imaging.ImageFormat]::Jpeg); $g.Dispose(); $sheet.Dispose(); Write-Output $jpg
}
