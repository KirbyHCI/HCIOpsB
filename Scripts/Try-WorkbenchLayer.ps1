#Requires -Version 5.1
<#
.SYNOPSIS
    Swap HOB_WorthyIslands default.layer for Workbench load tests.

.EXAMPLE
    .\scripts\Try-WorkbenchLayer.ps1 f5bare
    .\scripts\Try-WorkbenchLayer.ps1 f5bare -ClearCache
#>
[CmdletBinding()]
param(
    [Parameter(Position = 0)]
    [ValidateSet('edit', 'f5bare', 'spawntest', 'playable', 'worldsim', 'worldsim-standalone', 'playtest-local', 'vanilla-bastard', 'vanilla-core', 'feature-baseline', 'workbench-full', 'playtest-vps', 'playtest-standalone')]
    [string]$Test = 'edit',

    [switch]$ClearCache
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$ProjectRoot = Split-Path -Parent $PSScriptRoot
$layerDir = Join-Path $ProjectRoot 'Worlds\MP\HOB_WorthyIslands_Layers'
$layerTarget = Join-Path $layerDir 'default.layer'
$layerSource = Join-Path $layerDir "default.layer.$Test"

function Test-HCIOpsBCustomPmcHqLayer {
    param([string]$LayerPath)

    if (-not (Test-Path -LiteralPath $LayerPath)) { return $false }
    $text = Get-Content -LiteralPath $LayerPath -Raw
    if ($text -match 'coords 1242 0\.875 3176') { return $false }
    if ($text -match 'HOB_Spawn_PMC' -and $text -match 'coords 18[0-9]{2}\.') { return $true }
    if ($text -match 'HOB_QuartermasterDesk' -and $text -match 'coords 18[0-9]{2}\.') { return $true }
    return $false
}

if (-not (Test-Path -LiteralPath $layerSource)) {
    throw "Missing layer variant: $layerSource"
}

if ($Test -eq 'playtest-local' -and (Test-HCIOpsBCustomPmcHqLayer -LayerPath $layerTarget)) {
    Write-Host ''
    Write-Host "Layer NOT swapped: default.layer already has your PMC HQ (~187x/285x)." -ForegroundColor Yellow
    Write-Host '  To force template copy, move default.layer aside first.' -ForegroundColor DarkGray
    exit 0
}

Copy-Item -LiteralPath $layerSource -Destination $layerTarget -Force

if ($ClearCache) {
    foreach ($profileDir in @(
        (Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforgerWorkbench\profile')
        (Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforger\profile')
    )) {
        foreach ($name in @('resourceDatabase.rdb', 'resourceDatabase.rdb.backup')) {
            $cachePath = Join-Path $profileDir $name
            if (Test-Path -LiteralPath $cachePath) {
                Remove-Item -LiteralPath $cachePath -Force
            }
        }
    }
    Write-Host 'Workbench resource cache cleared.' -ForegroundColor Green
}

Write-Host ''
Write-Host "Layer set to: $Test" -ForegroundColor Cyan
if ($Test -eq 'edit') {
    Write-Host '  Terrain only — safe for world editor open (no GameMode catalog scan)' -ForegroundColor DarkGray
}
elseif ($Test -eq 'f5bare') {
    Write-Host '  GM + AI + perception + PMC spawn; HOB services spawn at runtime (~1.5s after F5)' -ForegroundColor DarkGray
}
elseif ($Test -eq 'spawntest') {
    Write-Host '  Spawn test — vanilla CIV direct spawn (Editor game mode shell, no GM grant)' -ForegroundColor DarkGray
}
elseif ($Test -eq 'playable') {
    Write-Host '  Join-debug — GM, no RuntimeGameModeServices' -ForegroundColor DarkGray
}
elseif ($Test -eq 'playtest-local') {
    Write-Host '  Local playtest — amenities + fleet, WorldSim deferred, no AC layer refs' -ForegroundColor DarkGray
}
elseif ($Test -eq 'worldsim') {
    Write-Host '  WorldSim VPS — GM + deferred RuntimeGameModeServices' -ForegroundColor DarkGray
}
elseif ($Test -eq 'worldsim-standalone') {
    Write-Host '  WorldSim offline — STANDALONE integration, no VPS API' -ForegroundColor DarkGray
}
elseif ($Test -eq 'vanilla-bastard') {
    Write-Host '  Vanilla bastard — FIA spawn, vanilla assets, local WorldSim' -ForegroundColor DarkGray
}
elseif ($Test -eq 'vanilla-core') {
    Write-Host '  Vanilla core — HCIOpsB scripts only, FIA spawn, no HCIFactionsB compile' -ForegroundColor DarkGray
}
elseif ($Test -eq 'feature-baseline') {
    Write-Host '  Feature baseline — PMC HQ, WorldSim OFF (run Set-HCIOpsBFeatureProfile.ps1 F00)' -ForegroundColor DarkGray
}
elseif ($Test -eq 'playtest-vps') {
    Write-Host '  VPS playtest layer — dedicated server with WorldSim poll' -ForegroundColor DarkGray
}
elseif ($Test -eq 'playtest-standalone') {
    Write-Host '  Local playtest — STANDALONE WorldSim, no VPS poll' -ForegroundColor DarkGray
}
elseif ($Test -eq 'workbench-full') {
    Write-Host '  Workbench full stack — PMC HQ + amenities, WorldSim poll OFF (Apply-WorkbenchFullStack.ps1)' -ForegroundColor DarkGray
}
Write-Host ''
Write-Host 'Close Workbench, reopen HOB_WorthyIslands.ent, F7 HCIOpsB, then F5.' -ForegroundColor Yellow
Write-Host 'If editor asks to save default.layer after reopen -> NO (discard cached fat layer).' -ForegroundColor DarkGray
