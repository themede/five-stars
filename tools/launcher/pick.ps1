# Cuts the chosen photographs for the launcher: launcher\public\ny-N.jpg, 1920 x 1080.
#   tools\launcher\pick.ps1 build\shots\ny "avenue_rain:338,0,1582" "skyline:560,130,1280"
# After the name: the left edge, the top edge and the width of what is kept, always 16:9.
param([string]$From, [Parameter(ValueFromRemainingArguments)][string[]]$Pictures)
Add-Type -AssemblyName System.Drawing
$to = (Resolve-Path "$PSScriptRoot\..\..\launcher\public").Path
$jpeg = [Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object MimeType -eq 'image/jpeg'
$quality = New-Object Drawing.Imaging.EncoderParameters 1
$quality.Param[0] = New-Object Drawing.Imaging.EncoderParameter ([Drawing.Imaging.Encoder]::Quality), 84L
$n = 0
foreach ($p in $Pictures) {
  $name, $cut = $p -split ':'
  [int]$x, [int]$y, [int]$w = $(if ($cut) { $cut -split ',' } else { 0, 0, 1920 })
  $in = [Drawing.Image]::FromFile((Resolve-Path "$From\$name.png").Path)
  $out = New-Object Drawing.Bitmap 1920, 1080
  $g = [Drawing.Graphics]::FromImage($out)
  $g.InterpolationMode = 'HighQualityBicubic'
  $g.DrawImage($in, (New-Object Drawing.Rectangle 0, 0, 1920, 1080), $x, $y, $w, [int]($w * 9 / 16), 'Pixel')
  $out.Save("$to\ny-$((++$n)).jpg", $jpeg, $quality)
  $g.Dispose(); $out.Dispose(); $in.Dispose()
  "ny-$n.jpg: $name, $([int]((Get-Item "$to\ny-$n.jpg").Length / 1KB)) KB"
}
