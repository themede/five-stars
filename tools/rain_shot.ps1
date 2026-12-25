# Photographs several runs of the game at once, each in a folder of its own, so
# that their shotNNN.bmp do not overwrite each other. Leaves <name>_N.png in -Out.
#   tools\rain_shot.ps1 -Exe build\person.exe -Out build\shots -Runs @{ storm='-storm -shot 6'; dry='-clear -shot 6' }
# Several views in one run: -cam x,y,z,tx,ty,tz;x,y,z,... (see main.cpp). The card is
# shared with other sessions: one game at a time by default, and only once there is
# room for it. A run that never reaches its first frame means a full card, not a bug.
param([string]$Exe = 'build\person.exe', [string]$Out = 'build\shots', [hashtable]$Runs, [int]$Timeout = 100, [int]$AtOnce = 1, [int]$FreeMB = 3000, [int]$WaitFor = 900)
Add-Type -AssemblyName System.Drawing
$root = (Resolve-Path "$PSScriptRoot\..").Path
$exe = (Resolve-Path $Exe).Path
New-Item -ItemType Directory -Force $Out | Out-Null
$Out = (Resolve-Path $Out).Path
$names = @($Runs.Keys | Sort-Object)
for ($at = 0; $at -lt $names.Count; $at += $AtOnce) {
    $live = @()
    $until = (Get-Date).AddSeconds($WaitFor)
    while ($true) {
        $m = (& nvidia-smi --query-gpu=memory.free --format=csv,noheader,nounits) -as [int]
        if (-not $m -or $m -ge $FreeMB) { break }
        if ((Get-Date) -gt $until) { "no room on the card: $m MB free"; exit 2 }
        Start-Sleep -Seconds 5
    }
    foreach ($n in $names[$at..([Math]::Min($at + $AtOnce, $names.Count) - 1)]) {
        $cwd = Join-Path $Out "run_$n"
        New-Item -ItemType Directory -Force $cwd | Out-Null
        Get-ChildItem $cwd -Filter *.bmp | Remove-Item
        if (-not (Test-Path "$cwd\assets")) { New-Item -ItemType Junction -Path "$cwd\assets" -Target "$root\assets" | Out-Null }
        $live += [pscustomobject]@{ Name = $n; Cwd = $cwd; P = Start-Process $exe -ArgumentList $Runs[$n] -WorkingDirectory $cwd -PassThru }
        Start-Sleep -Milliseconds 700
    }
    $end = (Get-Date).AddSeconds($Timeout)
    foreach ($r in $live) {
        $left = [int][Math]::Max(1, ($end - (Get-Date)).TotalMilliseconds)
        if (-not $r.P.WaitForExit($left)) { $r.P.Kill(); "$($r.Name): stopped after $Timeout s" } else { "$($r.Name): exit $($r.P.ExitCode)" }
        $i = 0
        foreach ($b in Get-ChildItem $r.Cwd -Filter *.bmp | Sort-Object Name) {
            $img = [System.Drawing.Image]::FromFile($b.FullName); $png = Join-Path $Out "$($r.Name)_$i.png"; $img.Save($png, 'Png'); $img.Dispose(); $png; ++$i
        }
    }
}
