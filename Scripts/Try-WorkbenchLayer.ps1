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
    [ValidateSet('edit', 'f5bare', 'full', 'spawntest', 'playable', 'worldsim', 'worldsim-standalone')]
    [string]$Test = 'edit',

    [switch]$ClearCache
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$ProjectRoot = Split-Path -Parent $PSScriptRoot
$layerDir = Join-Path $ProjectRoot 'Worlds\MP\HOB_WorthyIslands_Layers'
$layerTarget = Join-Path $layerDir 'default.layer'
$layerSource = Join-Path $layerDir "default.layer.$Test"

if (-not (Test-Path -LiteralPath $layerSource)) {
    throw "Missing layer variant: $layerSource"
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
    Write-Host '  Plain MP spawn test — GameMode_Plain, HFB_PMC only, no GM / no runtime services' -ForegroundColor DarkGray
}
elseif ($Test -eq 'playable') {
    Write-Host '  Join-debug — GM, no RuntimeGameModeServices' -ForegroundColor DarkGray
}
elseif ($Test -eq 'worldsim') {
    Write-Host '  WorldSim VPS — GM + deferred RuntimeGameModeServices' -ForegroundColor DarkGray
}
elseif ($Test -eq 'worldsim-standalone') {
    Write-Host '  WorldSim offline — STANDALONE integration, no VPS API' -ForegroundColor DarkGray
}
else {
    Write-Host '  Legacy full layer (may hang Workbench around 4%)' -ForegroundColor Yellow
}
Write-Host ''
Write-Host 'Close Workbench, reopen HOB_WorthyIslands.ent, F7 HCIOpsB, then F5.' -ForegroundColor Yellow
Write-Host 'If editor asks to save default.layer after reopen -> NO (discard cached fat layer).' -ForegroundColor DarkGray
