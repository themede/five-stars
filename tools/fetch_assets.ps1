# Download the CC0 PBR scans this engine ships. ambientCG, 1K PNG.
# Re-runnable: existing files are skipped.
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$dl = Join-Path $root "assets\_dl"
New-Item -ItemType Directory -Force -Path $dl | Out-Null

$packs = @(
    @{ Id = "Asphalt031";     Dir = "asphalt031";     KeepGL = $true  }
    @{ Id = "Fabric062";      Dir = "fabric062";      KeepGL = $true  }
    @{ Id = "Fabric077";      Dir = "fabric077";      KeepGL = $true  }
    @{ Id = "Leather011";     Dir = "leather011";     KeepGL = $true  }
    @{ Id = "Bricks092";      Dir = "bricks092";      KeepGL = $false }
    @{ Id = "Concrete034";    Dir = "concrete034";    KeepGL = $false }
    @{ Id = "Wood048";        Dir = "wood048";        KeepGL = $false }
    @{ Id = "Metal032";       Dir = "metal032";       KeepGL = $false }
    @{ Id = "Rubber004";      Dir = "rubber004";      KeepGL = $false }
    @{ Id = "PaintedMetal012";Dir = "paintedmetal012";KeepGL = $false }
    @{ Id = "Ground037";      Dir = "ground037";      KeepGL = $false }
    @{ Id = "Grass001";       Dir = "grass001";       KeepGL = $false }
    @{ Id = "Facade018A";     Dir = "facade018a";     KeepGL = $false }
    @{ Id = "Plaster001";     Dir = "plaster001";     KeepGL = $false }
    @{ Id = "PavingStones070";Dir = "pavingstones070";KeepGL = $false }
    @{ Id = "Leaf001";        Dir = "leaf001";        KeepGL = $false }
    @{ Id = "Bark001";        Dir = "bark001";        KeepGL = $false }
    @{ Id = "Plastic001";     Dir = "plastic001";     KeepGL = $false }
    @{ Id = "Rock023";        Dir = "rock023";        KeepGL = $false }
)

function HasColor([string]$dir) {
    return (Get-ChildItem -Path $dir -Filter "*Color*.png" -ErrorAction SilentlyContinue |
            Where-Object { $_.Name -notmatch "preview" } |
            Select-Object -First 1)
}

foreach ($p in $packs) {
    $dest = Join-Path $root ("assets\" + $p.Dir)
    New-Item -ItemType Directory -Force -Path $dest | Out-Null
    if (HasColor $dest) {
        Write-Host ("skip  " + $p.Id + " (already in " + $p.Dir + ")")
        continue
    }

    $zip = Join-Path $dl ($p.Id + "_1K-PNG.zip")
    $url = "https://ambientcg.com/get?file=" + $p.Id + "_1K-PNG.zip"
    Write-Host ("get   " + $p.Id + " <- " + $url)
    if (-not (Test-Path $zip) -or (Get-Item $zip).Length -lt 10000) {
        & curl.exe -L --fail --retry 3 --retry-delay 2 -A "person-engine/1.0" -o $zip $url
        if ($LASTEXITCODE -ne 0) { throw ("download failed: " + $p.Id) }
    }

    $tmp = Join-Path $dl ($p.Id + "_unpack")
    if (Test-Path $tmp) { Remove-Item -Recurse -Force $tmp }
    Expand-Archive -Path $zip -DestinationPath $tmp -Force

    $keep = @("Color", "NormalDX", "Roughness", "AmbientOcclusion", "Metallic")
    if ($p.KeepGL) { $keep += "NormalGL" }

    Get-ChildItem -Path $tmp -Recurse -Filter "*.png" | ForEach-Object {
        $n = $_.Name
        $hit = $false
        foreach ($k in $keep) {
            if ($n -match [regex]::Escape($k)) { $hit = $true; break }
        }
        if ($hit) {
            Copy-Item -Force $_.FullName (Join-Path $dest $_.Name)
        }
    }
    Remove-Item -Recurse -Force $tmp
    Write-Host ("ok    " + $p.Id + " -> assets\" + $p.Dir)
}

# Kenney Car Kit (CC0). The chassis is still the lofted fallback; these
# glTFs are the look. Skip if the sports sedan is already in place.
$cars = Join-Path $root "assets\cars"
New-Item -ItemType Directory -Force -Path $cars | Out-Null
$need = @(
    "hatchback-sports.glb", "sedan-sports.glb", "sedan.glb",
    "suv.glb", "van.glb", "race-future.glb"
)
$missing = @($need | Where-Object { -not (Test-Path (Join-Path $cars $_)) })
if ($missing.Count -eq 0) {
    Write-Host "skip  Kenney Car Kit (already in assets/cars)"
} else {
    $zip = Join-Path $dl "kenney_car-kit.zip"
    $url = "https://opengameart.org/sites/default/files/kenney_car-kit_3.1.zip"
    Write-Host ("get   Kenney Car Kit <- " + $url)
    if (-not (Test-Path $zip) -or (Get-Item $zip).Length -lt 10000) {
        & curl.exe -L --fail --retry 3 --retry-delay 2 -A "person-engine/1.0" -o $zip $url
        if ($LASTEXITCODE -ne 0) { throw "download failed: Kenney Car Kit" }
    }
    $tmp = Join-Path $dl "kenney_unpack"
    if (Test-Path $tmp) { Remove-Item -Recurse -Force $tmp }
    Expand-Archive -Path $zip -DestinationPath $tmp -Force
    Get-ChildItem -Path $tmp -Recurse -Filter "*.glb" | ForEach-Object {
        if ($need -contains $_.Name) {
            Copy-Item -Force $_.FullName (Join-Path $cars $_.Name)
        }
    }
    Remove-Item -Recurse -Force $tmp
    Write-Host "ok    Kenney Car Kit -> assets/cars"
}

Write-Host "done"
