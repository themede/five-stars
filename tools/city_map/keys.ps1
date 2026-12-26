# Opens and closes the map with its key in a running game and takes a picture at
# every step (F12): street, map just opened, map, street again. The keys go to the
# game's own window, so whoever works at the computer is not disturbed.
param([string]$Out = 'scratch\keys', [string]$Exe = 'build\person.exe', [int]$Key = 0x56, [string]$Extra = '')
Add-Type -AssemblyName System.Drawing
Add-Type 'using System; using System.Runtime.InteropServices; public class PmWin { [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l); }'
$root = (Resolve-Path "$PSScriptRoot\..\..").Path
$exe = (Resolve-Path $Exe).Path
New-Item -ItemType Directory -Force "$Out\run" | Out-Null
$cwd = (Resolve-Path "$Out\run").Path
Get-ChildItem $cwd -Filter *.bmp | Remove-Item
if (-not (Test-Path "$cwd\assets")) { New-Item -ItemType Junction -Path "$cwd\assets" -Target "$root\assets" | Out-Null }
$p = Start-Process $exe -ArgumentList "-newyork -clear -hour 14 -res 1280x720 -realtime $Extra" -WorkingDirectory $cwd -PassThru
function Send-Key([int]$vk) {
  [void][PmWin]::PostMessage($p.MainWindowHandle, 0x100, [IntPtr]$vk, [IntPtr]1); Start-Sleep -Milliseconds 90
  [void][PmWin]::PostMessage($p.MainWindowHandle, 0x101, [IntPtr]$vk, [IntPtr]0); Start-Sleep -Milliseconds 90
}
function Wait-Picture([int]$n) {
  for ($t = 0; $t -lt 130; ++$t) {                       # asked again: the first seconds of a run are loading
    if ((Get-ChildItem $cwd -Filter *.bmp).Count -ge $n) { return $true }
    if ($p.HasExited) { return $false }
    $p.Refresh(); Send-Key 0x7B; Start-Sleep -Milliseconds 700
  }
  $false
}
$ok = Wait-Picture 1
Start-Sleep -Seconds 1
Get-ChildItem $cwd -Filter *.bmp | Remove-Item
Send-Key 0x7B; Send-Key $Key; Send-Key 0x7B; Start-Sleep -Seconds 2; Send-Key 0x7B
Send-Key $Key; Start-Sleep -Milliseconds 1200; Send-Key 0x7B; Start-Sleep -Milliseconds 500
"alive: $(-not $p.HasExited)"
if (-not $p.HasExited) { [void]$p.CloseMainWindow(); if (-not $p.WaitForExit(15000)) { $p.Kill(); 'did not close by itself' } }
"exit: $($p.ExitCode)"
$i = 0
foreach ($b in Get-ChildItem $cwd -Filter *.bmp | Sort-Object LastWriteTime) {
  $img = [System.Drawing.Image]::FromFile($b.FullName); $img.Save("$((Resolve-Path $Out).Path)\key_$i.png", 'Png'); $img.Dispose(); "key_$i.png"; ++$i
}
if (Test-Path "$cwd\vk_validation.txt") { Get-Content "$cwd\vk_validation.txt" -Tail 4 }
