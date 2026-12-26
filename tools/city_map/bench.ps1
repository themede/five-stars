# Frame time of the map from one place, or of the street without -View. Short: one run.
#   tools\city_map\bench.ps1 [-View 40,-120,1.3,25,45]
# Reads the graphics time too: on a busy computer the wall time says little.
param([string]$View = '', [string]$Exe = 'build\person.exe', [int]$Frames = 60, [string]$Size = '1920x1080')
$root = (Resolve-Path "$PSScriptRoot\..\..").Path
$dir = "$root\scratch\bench"
New-Item -ItemType Directory -Force $dir | Out-Null
if (-not (Test-Path "$dir\assets")) { New-Item -ItemType Junction -Path "$dir\assets" -Target "$root\assets" | Out-Null }
Get-ChildItem $dir -File | Remove-Item
$env:PM_FULL_LOAD = '1'; $env:PM_GFX_PROFILE = '1'
$how = if ($View) { "-mapview $View" } else { '' }
$w = [Diagnostics.Stopwatch]::StartNew()
$p = Start-Process (Resolve-Path $Exe).Path -ArgumentList "-newyork -clear -hour 14 -res $Size -novsync -bench $Frames $how" -WorkingDirectory $dir -PassThru
if (-not $p.WaitForExit(200000)) { $p.Kill(); 'stopped after 200 s' }
"run took $([int]$w.Elapsed.TotalSeconds) s"
if (Test-Path "$dir\bench.txt") { Get-Content "$dir\bench.txt" -TotalCount 5 }
if (Test-Path "$dir\gfx_profile.txt") { Get-Content "$dir\gfx_profile.txt" -Tail 4 }
