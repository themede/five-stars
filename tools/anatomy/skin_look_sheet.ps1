# Sheets of the skin variants: rows are the ways, columns the views. Pictures come from skin_look.
#   powershell -File tools\anatomy\skin_look_sheet.ps1 -Who woman|man|tones [-Size 640] [-KeepOld: do not draw the first row again] [-Out docs\anatomy\proof\maps]
param([string]$Who = 'woman', [int]$Size = 640, [switch]$KeepOld, [string]$Out = 'docs\anatomy\proof\maps')
Add-Type -AssemblyName System.Drawing
Set-Location "$PSScriptRoot\..\.."
$tmp = 'build\forge\skin_look\tiles'; New-Item -ItemType Directory -Force $tmp, $Out | Out-Null
$names = @{ was = 'СЕЙЧАС: старая текстура'; ours = 'A: всё нарисовано нами'; scan = 'B: рельеф со скана кожи'; photo = 'C: очищенное фото'; mix = 'D: смесь (фото + скан + наше)' }
$cells = @(); $cols = 4
if ($Who -eq 'tones') {
    foreach ($w in 'ours','scan','photo','mix') { foreach ($c in @(@('-f','-light','soft'), @('-light','soft'), @('-f','-dark'), @('-dark'))) { $cells += ,@($w, $c, ($names[$w] + $(if ($c -contains 'soft') { ', мягкий свет' } else { ', тёмная кожа' }))) } }
} else {
    $sex = @(); if ($Who -eq 'woman') { $sex = @('-f') }
    foreach ($w in 'was','ours','scan','photo','mix') { foreach ($v in 'front','quarter','eye','cheek') { $t = ''; if ($v -eq 'front') { $t = $names[$w] }; $cells += ,@($w, ($sex + @('-view', $v)), $t) } }
}
$rows = [math]::Ceiling($cells.Count/$cols); $b = New-Object Drawing.Bitmap ($cols*$Size), ($rows*$Size); $g = [Drawing.Graphics]::FromImage($b); $g.TextRenderingHint = 'AntiAlias'; $font = New-Object Drawing.Font 'Segoe UI Semibold', ($Size/27), 'Regular', 'Pixel'; $back = New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb(170,0,0,0))
for ($i = 0; $i -lt $cells.Count; $i++) {
    $f = "$tmp\${Who}_$i.png"; $a = $cells[$i][1]; if (-not ($KeepOld -and $cells[$i][0] -eq 'was' -and (Test-Path $f))) { & build\forge\skin_look.exe $f -way $cells[$i][0] -size $Size @a | Select-String 'all|FAIL|what|no view|photo:|scan:' | ForEach-Object { $_.Line } }
    $m = [Drawing.Image]::FromFile((Resolve-Path $f)); $x = ($i % $cols)*$Size; $y = [math]::Floor($i/$cols)*$Size; $g.DrawImage($m, $x, $y, $Size, $Size); $m.Dispose()
    if ($cells[$i][2]) { $z = $g.MeasureString($cells[$i][2], $font); $g.FillRectangle($back, $x, $y, $z.Width + 16, $z.Height + 8); $g.DrawString($cells[$i][2], $font, [Drawing.Brushes]::White, $x + 8, $y + 4) }
}
$enc = [Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object { $_.MimeType -eq 'image/jpeg' }; $p = New-Object Drawing.Imaging.EncoderParameters 1; $p.Param[0] = New-Object Drawing.Imaging.EncoderParameter ([Drawing.Imaging.Encoder]::Quality), ([long]90)
$b.Save("$PWD\$Out\variants_$Who.jpg", $enc, $p); "$Out\variants_$Who.jpg"
