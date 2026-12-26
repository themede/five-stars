# one short full-load run at a time, the hill and the flat city in turn; a run beside another game is thrown away
New-Item -ItemType Directory -Force build_shot\bfoot1 | Out-Null      # needs its assets link: run tools/city/shot.sh bfoot1 once
$root = (Get-Location).Path; $exe = "$root\build_shot\city_look.exe"
Copy-Item build_city\person.exe $exe -Force
function Others { @(Get-Process city_look,person -EA SilentlyContinue | ? { $_.Path -and $_.Path -ne $exe }).Count }
function Busy { $s = & C:\projects\person\tools\load\cap.ps1 -Show | Out-String; $n = [regex]::Matches($s, "(\d+)% \(limit"); (Others) -gt 0 -or [int]$n[0].Groups[1].Value -ge 75 -or [int]$n[1].Groups[1].Value -ge 60 }
$end = (Get-Date).AddMinutes(50)
$jobs = foreach ($r in 1,2) { ,@("foot$r",'424,0,335,0',''); ,@("footF$r",'424,0,335,0','-flat'); ,@("top$r",'424,0,590,180',''); ,@("topF$r",'424,0,590,180','-flat'); if ($r -eq 1) { ,@('fifth','0,0,480,0',''); ,@('fifthF','0,0,480,0','-flat') } }
$env:PM_FULL_LOAD = '1'
foreach ($j in $jobs) {
  for ($try = 0; $try -lt 40 -and (Get-Date) -lt $end; $try++) {
    while ((Busy) -and (Get-Date) -lt $end) { Start-Sleep 2 }
    if ((Get-Date) -ge $end) { break }
    Remove-Item build_shot\bfoot1\bench.txt -EA SilentlyContinue
    $a = "-newyork -afoot -clear -hour 13 -novsync -bench 300 -at $($j[1]) $($j[2])"
    $p = Start-Process $exe -ArgumentList $a -WorkingDirectory "$root\build_shot\bfoot1" -PassThru
    $dirty = $false; $t0 = Get-Date
    while (-not $p.HasExited) { Start-Sleep 1; if ((Others) -gt 0) { $dirty = $true; break }; if (((Get-Date) - $t0).TotalSeconds -gt 200) { break } }
    if (-not $p.HasExited) { Stop-Process -Id $p.Id; Start-Sleep 1 }
    if (-not $dirty -and (Test-Path build_shot\bfoot1\bench.txt)) { "$($j[0]) " + ((Get-Content build_shot\bfoot1\bench.txt | Select-Object -First 5) -join ' '); break }
  }
}
'end'
