# game.ps1 - pictures of the player's hair from the running game, joined into one sheet.
#   tools\hair\game.ps1 -Exe build\hairgame.exe -Name woman -Flags "-woman -hairstyle bob" -Turns "0,35,90,180,20:0.38"
# Loading is most of what a picture costs, so all views come from ONE run: each of
# -Turns is "degrees[:metres[:hour]]". Without -Turns the flags must say what is filmed.
param([string]$Exe = "build\hairgame.exe", [string]$Name = "hair", [string]$Flags = "", [string]$Turns = "0,35,90,180", [string]$Shot = "3", [int]$Wide = 520, [int]$Tall = 620, [int]$Seconds = 110, [switch]$SheetOnly)
$ErrorActionPreference = "Stop"
$root = (Resolve-Path "$PSScriptRoot\..\..").Path; $out = Join-Path $root "build\shots"; New-Item -ItemType Directory -Force $out | Out-Null
if (-not $SheetOnly) {
    Get-ChildItem $root -Filter "$($Name)_*.bmp" | Remove-Item
    $line = "$Flags -nohud -nomap -shotas $($Name)_"; if ($Turns) { $line = "-front 0.75 -turns $Turns -shot $Shot $line" }
    $p = Start-Process (Join-Path $root $Exe) -ArgumentList $line -WorkingDirectory $root -PassThru
    if (-not $p.WaitForExit($Seconds*1000)) { Stop-Process -Id $p.Id; Write-Output "$Name took more than $Seconds s" }
}
Add-Type -AssemblyName System.Drawing
$all = @(Get-ChildItem $root -Filter "$($Name)_*.bmp" | Sort-Object Name); if (-not $all.Count) { Write-Output "$Name left no picture"; exit 1 }
$cols = [Math]::Min(5, $all.Count); $rows = [Math]::Ceiling($all.Count/$cols)
$sheet = New-Object System.Drawing.Bitmap ($Wide*$cols), ($Tall*$rows); $g = [System.Drawing.Graphics]::FromImage($sheet); $g.InterpolationMode = "HighQualityBicubic"
for ($i = 0; $i -lt $all.Count; ++$i) { $im = [System.Drawing.Image]::FromFile($all[$i].FullName); $sw = [Math]::Min($im.Width, [int]($im.Height*$Wide/$Tall)); $sx = [int](($im.Width - $sw)/2)
    $g.DrawImage($im, (New-Object System.Drawing.Rectangle (($i % $cols)*$Wide), ([Math]::Floor($i/$cols)*$Tall), $Wide, $Tall), (New-Object System.Drawing.Rectangle $sx, 0, $sw, $im.Height), "Pixel"); $im.Dispose() }
$to = Join-Path $out "$Name.png"; $sheet.Save($to, [System.Drawing.Imaging.ImageFormat]::Png); $g.Dispose(); $sheet.Dispose(); Write-Output "$to $($all.Count) pictures"
