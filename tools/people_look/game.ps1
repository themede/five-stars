# The player photographed in the running game: face, half figure, whole figure, from behind, by day and by night,
# always from the same lenses, so two builds or two people can be laid side by side.
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\people_look\game.ps1 -Exe build\person.exe -Tag before [-Who man,woman] [-Views face,half] [-Hours 14,21.5] [-More "-newpeople"]
# Pictures: build_look\<tag>\<who>_<view>_<hour>.png
param([string]$Exe = "build\person.exe", [string]$Tag = "now", [string]$Who = "man,woman", [string]$Views = "", [string]$Hours = "14,21.5", [string]$More = "", [string]$Place = "-newyork", [string]$Shot = "2.5", [string]$Res = "1280x960")
$root = (Resolve-Path "$PSScriptRoot\..\..").Path; $Exe = (Resolve-Path $Exe).Path
# metres from the player's feet, z out of the chest: eye, target, degrees
$all = [ordered]@{ face = "~0.06,1.67,0.95,0,1.645,0,24"; quarter = "~0.62,1.68,0.74,0,1.645,0,24"; side = "~0.96,1.67,0.10,0,1.645,0,24"
    half = "~0.45,1.50,1.75,0,1.32,0,34"; whole = "~0.9,1.35,3.4,0,0.93,0,36"; back = "~-0.9,1.45,-3.3,0,0.93,0,36" }
$names = if ($Views) { $Views -split ',' } else { @($all.Keys) }
$out = "$root\build_look\$Tag"; New-Item -ItemType Directory -Force $out | Out-Null
Add-Type -AssemblyName System.Drawing
foreach ($w in $Who -split ',') {
    $d = "$out\run_$w"; New-Item -ItemType Directory -Force $d | Out-Null; Get-ChildItem $d -Filter *.bmp | Remove-Item
    $list = @('first'); $cam = @($all['whole']); foreach ($h in $Hours -split ',') { foreach ($v in $names) { $list += "${w}_${v}_$h"; $cam += $all[$v] + "@$h" } }
    # the first picture of a run is taken before the lens has moved, so it is thrown away
    $arg = "$Place -$w -shot $Shot -nohud -nopoint -notraffic -res $Res -cam `"$($cam -join ';')`" $More"
    $p = Start-Process $Exe -ArgumentList $arg -WorkingDirectory $d -PassThru -WindowStyle Minimized
    if (-not $p.WaitForExit(240000)) { "timed out: $w"; Stop-Process -Id $p.Id -Force; continue }
    $shots = @(Get-ChildItem $d -Filter *.bmp | Sort-Object LastWriteTime, Name)
    "$w $($shots.Count) of $($list.Count) pictures, exit $($p.ExitCode)"
    for ($i = 0; $i -lt [Math]::Min($shots.Count, $list.Count); ++$i) { $b = [System.Drawing.Image]::FromFile($shots[$i].FullName); if ($list[$i] -ne 'first') { $b.Save("$out\$($list[$i]).png", [System.Drawing.Imaging.ImageFormat]::Png) }; $b.Dispose() }
    Get-ChildItem $d -Filter *.bmp | Remove-Item
}
