# Lays pictures side by side: sheet.ps1 -Out sheet.jpg -Cols 4 -W 480 -Files a.png,b.png,... (a name is written on each)
param([string]$Out, [int]$Cols = 4, [int]$W = 480, [string]$Files, [int]$Quality = 88)
Add-Type -AssemblyName System.Drawing
$f = @($Files -split ',' | ForEach-Object { Get-Item $_ }); $first = [System.Drawing.Image]::FromFile($f[0].FullName); $H = [int]($W*$first.Height/$first.Width); $first.Dispose()
$rows = [int][Math]::Ceiling($f.Count/$Cols); $bmp = New-Object System.Drawing.Bitmap ($W*$Cols), ($H*$rows); $g = [System.Drawing.Graphics]::FromImage($bmp); $g.InterpolationMode = 'HighQualityBicubic'
$font = New-Object System.Drawing.Font 'Segoe UI', 11; $i = 0
foreach ($p in $f) { $im = [System.Drawing.Image]::FromFile($p.FullName); $x = ($i % $Cols)*$W; $y = [int][Math]::Floor($i/$Cols)*$H; $g.DrawImage($im, $x, $y, $W, $H); $im.Dispose(); $t = $p.Directory.Name + '/' + $p.BaseName; $g.FillRectangle([System.Drawing.Brushes]::Black, $x, $y, 8*$t.Length, 20); $g.DrawString($t, $font, [System.Drawing.Brushes]::White, $x+2, $y); $i++ }
$c = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object MimeType -eq 'image/jpeg'; $e = New-Object System.Drawing.Imaging.EncoderParameters 1; $e.Param[0] = New-Object System.Drawing.Imaging.EncoderParameter ([System.Drawing.Imaging.Encoder]::Quality), ([long]$Quality); $bmp.Save($Out, $c, $e)
