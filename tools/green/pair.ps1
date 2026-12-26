# Two folders of shoot.ps1 as pictures to show: the same view, before on the left, after on the right.
#   tools\green\pair.ps1 -Before build_look\before -After build_look\after -Out build_look\pairs [-Names 13_path,rain_edge]
param([string]$Before, [string]$After, [string]$Out, [string]$Names = '', [string]$Left = 'БЫЛО', [string]$Right = 'СТАЛО', [int]$Width = 1200)
Add-Type -AssemblyName System.Drawing
New-Item -ItemType Directory -Force $Out | Out-Null
$root = (Get-Location).Path; $h = [int]($Width * 9 / 16)
foreach ($f in Get-ChildItem $After -Filter *.png | Where-Object { -not $Names -or ($Names -split ',') -contains $_.BaseName }) {
  $old = Join-Path (Resolve-Path $Before) $f.Name
  if (-not (Test-Path $old)) { "$($f.BaseName): no picture from before"; continue }
  $b = New-Object Drawing.Bitmap (2 * $Width + 12), $h
  $g = [Drawing.Graphics]::FromImage($b); $g.InterpolationMode = 'HighQualityBicubic'; $g.TextRenderingHint = 'AntiAlias'; $g.Clear([Drawing.Color]::White)
  $font = New-Object Drawing.Font 'Segoe UI', 26, ([Drawing.FontStyle]::Bold); $x = 0
  foreach ($p in @($old, $Left), @($f.FullName, $Right)) {
    $i = [Drawing.Image]::FromFile($p[0]); $g.DrawImage($i, $x, 0, $Width, $h); $i.Dispose()
    $s = $g.MeasureString($p[1], $font)
    $g.FillRectangle((New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb(170, 0, 0, 0))), $x + 16, 16, $s.Width + 16, $s.Height + 6)
    $g.DrawString($p[1], $font, [Drawing.Brushes]::White, $x + 24, 19); $x += $Width + 12
  }
  $b.Save("$root\$Out\$($f.BaseName).png", 'Png'); $g.Dispose(); $b.Dispose(); "$($f.BaseName).png"
}
