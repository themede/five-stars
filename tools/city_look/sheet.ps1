# Lays pictures out on one sheet with captions.
#   tools\city_look\sheet.ps1 -Out sheet.png -Cols 2 -W 960 -Pictures a.png,b.png -Captions "before","after"
param([string]$Out, [string[]]$Pictures, [string[]]$Captions = @(), [int]$Cols = 2, [int]$W = 960)
Add-Type -AssemblyName System.Drawing
$first = [System.Drawing.Image]::FromFile((Resolve-Path $Pictures[0]).Path)
$H = [int]($W * $first.Height / $first.Width); $first.Dispose()
$bar = if ($Captions.Count) { [int]($W * 0.045) } else { 0 }
$rows = [int][Math]::Ceiling($Pictures.Count / $Cols)
$sheet = New-Object System.Drawing.Bitmap ($Cols * $W), ($rows * ($H + $bar))
$g = [System.Drawing.Graphics]::FromImage($sheet)
$g.InterpolationMode = 'HighQualityBicubic'; $g.TextRenderingHint = 'AntiAlias'
$g.Clear([System.Drawing.Color]::FromArgb(24, 24, 26))
$font = New-Object System.Drawing.Font 'Segoe UI', ([Math]::Max(8, $bar * 0.5))
for ($i = 0; $i -lt $Pictures.Count; ++$i) {
    $x = ($i % $Cols) * $W; $y = [int][Math]::Floor($i / $Cols) * ($H + $bar)
    $p = [System.Drawing.Image]::FromFile((Resolve-Path $Pictures[$i]).Path)
    $g.DrawImage($p, $x, $y + $bar, $W, $H); $p.Dispose()
    if ($bar -and $i -lt $Captions.Count) { $g.DrawString($Captions[$i], $font, [System.Drawing.Brushes]::White, $x + 8, $y + 2) }
}
$g.Dispose()
if ($Out -match '\.jpe?g$') {
    $enc = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object { $_.MimeType -eq 'image/jpeg' }
    $q = New-Object System.Drawing.Imaging.EncoderParameters 1
    $q.Param[0] = New-Object System.Drawing.Imaging.EncoderParameter ([System.Drawing.Imaging.Encoder]::Quality), 88L
    $sheet.Save($Out, $enc, $q)
} else { $sheet.Save($Out, 'Png') }
$sheet.Dispose()
