<#
  cap.ps1 - keeps this computer usable while sessions build and test.

    powershell -NoProfile -ExecutionPolicy Bypass -File tools\load\cap.ps1           this whole session, once
    ... cap.ps1 -Parent                                                              only the calling shell (build.bat)
    ... cap.ps1 -Show                                                                change nothing, print the load now

  Everything of ours runs on the same 70% of the cores and below normal
  priority (what the user has open goes first), so any number of
  sessions together stay there; the rest, with what Windows itself does, is what
  keeps the total under 75%. Children inherit the cores of their parent: one
  call covers every build, test and game the session starts afterwards, and
  what it has running already is moved too. Only this session's own tree is
  touched. The graphics card is held by the game itself: src/gpu/LoadGuard.h.
#>
param([switch]$Parent, [switch]$Show)
$ErrorActionPreference = 'Stop'

if ($Show) {
    $cpu = (Get-CimInstance Win32_PerfFormattedData_PerfOS_Processor -Filter "Name='_Total'").PercentProcessorTime
    "processor $cpu% (limit 75)"
    if (Get-Command nvidia-smi -ErrorAction SilentlyContinue) {
        "graphics card $(nvidia-smi --query-gpu=utilization.gpu --format=csv,noheader,nounits)% (limit 70)"
    }
    exit 0
}

# The same count as LoadGuard.h: the lowest 70% of the cores.
$all = (Get-CimInstance Win32_ComputerSystem).NumberOfLogicalProcessors
if ($all -gt 62) { 'more than 62 processors: not capped'; exit 0 }
$keep = [math]::Max(1, [math]::Floor($all * 0.7))
$mask = ([int64]1 -shl $keep) - 1

$procs = @{}; $kids = @{}
foreach ($p in Get-CimInstance Win32_Process -Property ProcessId, ParentProcessId, Name, ExecutablePath, CreationDate) {
    $procs[[int]$p.ProcessId] = $p
    if (!$kids.ContainsKey([int]$p.ParentProcessId)) { $kids[[int]$p.ParentProcessId] = @() }
    $kids[[int]$p.ParentProcessId] += $p
}
$top = [int]$procs[$PID].ParentProcessId
if (!$Parent) {
    # The nearest claude.exe above is this session's own; the one above it is
    # the desktop app with every other session, and is left alone.
    $at = $top; $found = 0
    while ($at -and $procs.ContainsKey($at)) {
        if ($procs[$at].Name -eq 'claude.exe') {
            if ($procs[$at].ExecutablePath -notlike '*\WindowsApps\*') { $found = $at }
            break
        }
        $at = [int]$procs[$at].ParentProcessId
    }
    if ($found) { $top = $found } else { 'no session process above: capping the calling shell only' }
}

$todo = @($top); $done = 0
while ($todo.Count) {
    $id = $todo[0]; $todo = @($todo | Select-Object -Skip 1)
    try {
        $p = Get-Process -Id $id
        $p.ProcessorAffinity = [IntPtr]$mask
        if ($p.PriorityClass -eq 'Normal') { $p.PriorityClass = 'BelowNormal' }
        ++$done
    } catch { }
    # A process id is used again after its owner ends: a child is younger than its parent.
    foreach ($k in $kids[$id]) { if ($procs[$id] -and $k.CreationDate -ge $procs[$id].CreationDate) { $todo += [int]$k.ProcessId } }
}
if (!$Parent) { "session capped to $keep of $all cores ($done processes); it holds for everything it starts from now on" }
