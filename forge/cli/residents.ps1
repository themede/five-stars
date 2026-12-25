# Run forge\build.bat citizen first. The shipped body and head use separate atlases.
param([ValidateSet('man','woman','both')] [string] $Variant = 'both', [switch] $Base, [switch] $Pedestrian)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot\..\..").Path
$exe = "$root\build\forge\forge_citizen.exe"
foreach ($sex in 0,1) {
    $name = @('man','woman')[$sex]
    if ($Variant -ne 'both' -and $Variant -ne $name) { continue }
    if ($Pedestrian) { $name = 'ped_' + $name }
    $out = if ($Base) { "$root\build\forge\base\$name" } else { "$root\assets\character\$name" }
    $stage = "$root\build\forge\residents\$name"
    if ($Base) { $stage += '_base' }
    New-Item -ItemType Directory -Force -Path $stage | Out-Null
    Push-Location -LiteralPath $stage
    try {
        & $exe -export -set "female=$sex" -set "base=$([int]$Base.IsPresent)" -set "pedestrian=$([int]$Pedestrian.IsPresent)"
        if ($LASTEXITCODE -ne 0) { throw "Could not generate $name" }
        foreach ($part in 'body','head') {
            $src = if ($part -eq 'head') { 'tex_citizen_head' } else { 'tex_citizen' }
            node "$PSScriptRoot\pack.js" $src "$out\$part" "resident_${part}_"
            if ($LASTEXITCODE -ne 0) { throw "Could not pack $name $part" }
        }
        Copy-Item -LiteralPath citizen.mesh -Destination "$out\resident.mesh"
        Get-Content -LiteralPath forge.log
    } finally {
        Pop-Location
    }
}
