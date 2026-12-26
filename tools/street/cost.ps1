# What the street costs a frame: the same picture with nothing fallen (the car stands at
# 0 km/h), with seven things down, and with the whole of it switched off. Twice each, in turn.
# own_mcycles: the main thread's own work in a frame. Trust it, and not the ms, when others use the computer.
#   tools\street\cost.ps1 [-Materials C:\other\assets\materials\]
param([string]$Out = 'build\street_cost', [string]$Exe = 'build\person.exe', [string]$Materials = '', [int]$Frames = 400, [int]$Times = 2, [int]$WaitFor = 900, [string]$Only = '')
$root = (Resolve-Path "$PSScriptRoot\..\..").Path
New-Item -ItemType Directory -Force $Out | Out-Null
$Out = (Resolve-Path $Out).Path
if (-not (Test-Path "$Out\assets")) { New-Item -ItemType Junction -Path "$Out\assets" -Target "$root\assets" | Out-Null }
$env:PM_FULL_LOAD = '1'                     # one short run at a time: CLAUDE.md
$view = '-cam -44,2.3,-90,-52,1.3,-89'
$runs = [ordered]@{ standing = '-knockdemo cone,0'; fallen = '-knockdemo cone,50'; off_view = "-nostreetphys -car $view"; on_view = "-car $view" }
for ($t = 0; $t -lt $Times; ++$t) { foreach ($n in $runs.Keys) {
    if ($Only -and ($Only -split ',') -notcontains $n) { continue }
    # Worth nothing while somebody else has the card: wait for it, else say so and stop.
    $until = (Get-Date).AddSeconds($WaitFor); $calm = 0
    while ($calm -lt 3) {
        $u, $m = (& nvidia-smi --query-gpu=utilization.gpu,memory.free --format=csv,noheader,nounits) -split ', '
        if ([int]$u -lt 25 -and [int]$m -gt 6500) { ++$calm } else { $calm = 0 }
        if ((Get-Date) -gt $until) { "the card is not free: $u%, $m MB left"; Remove-Item Env:PM_FULL_LOAD; exit 2 }
        Start-Sleep 2
    }
    Remove-Item "$Out\bench.txt" -ErrorAction SilentlyContinue
    $a = "-newyork -clear -nohud -notraffic -hour 14 -res 1600x900 -novsync -knockfor 1000 -bench $Frames $($runs[$n])"
    if ($Materials) { $a += " -materials $Materials" }
    $p = Start-Process (Resolve-Path $Exe).Path -ArgumentList $a -WorkingDirectory $Out -PassThru -RedirectStandardError "$Out\err_$n.txt"
    if (-not $p.WaitForExit(150000)) { $p.Kill(); "${n}: stopped" } elseif (Test-Path "$Out\bench.txt") { "${n}: " + ((Get-Content "$Out\bench.txt" | Where-Object { $_ -match '^(median|p95|own|street)' }) -join ' | ') }
} }
Remove-Item Env:PM_FULL_LOAD
