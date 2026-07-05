#Requires -Version 5.1
<#
.SYNOPSIS
    Workbench prep: sync addon set, feature profile F00 (WorldSim off), PMC HQ layer.

.EXAMPLE
    .\scripts\Apply-WorkbenchFeatureBaseline.ps1
    .\scripts\Apply-WorkbenchFeatureBaseline.ps1 -ClearCache
#>
[CmdletBinding()]
param(
    [switch]$ClearCache
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$repoRoot = Split-Path -Parent $PSScriptRoot
$gprojScript = Join-Path $PSScriptRoot 'Use-HCIOpsBAddonGproj.ps1'
$setupScript = Join-Path $PSScriptRoot 'Setup-Workbench.ps1'
$profileScript = Join-Path $PSScriptRoot 'Set-HCIOpsBFeatureProfile.ps1'
$layerScript = Join-Path $PSScriptRoot 'Try-WorkbenchLayer.ps1'
$resolveScript = Join-Path $PSScriptRoot 'Resolve-FactionsBRoot.ps1'

foreach ($name in @('ArmaReforgerServer', 'ArmaReforgerSteam', 'ArmaReforgerWorkbench')) {
    if (Get-Process -Name $name -ErrorAction SilentlyContinue) {
        throw "Close $name first."
    }
}

Write-Host ''
Write-Host 'HCIOpsB Workbench — feature baseline (F00)' -ForegroundColor Cyan
Write-Host '==========================================' -ForegroundColor Cyan

& $gprojScript -Variant Full
& $profileScript -Profile F00

$setupArgs = @{
    ProjectRoot = $repoRoot
}
if ($ClearCache) { $setupArgs['ClearCache'] = $true }
& $setupScript @setupArgs

. $resolveScript
$extraAddons = @(
    (Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforgerWorkbench\addons')
)
$modsPaths = Join-Path $PSScriptRoot 'mods.paths.json'
if (Test-Path -LiteralPath $modsPaths) {
    $json = Get-Content -LiteralPath $modsPaths -Raw | ConvertFrom-Json
    foreach ($prop in @('gameAddonsDir', 'workbenchAddonsDir')) {
        $val = $json.$prop
        if ($val) { $extraAddons += $val }
    }
}
Sync-HCIFactionsBWorkbenchLinks -ProjectRoot $repoRoot -AddonsDirs $extraAddons | Out-Null

Write-Host ''
Write-Host 'Ready for Workbench:' -ForegroundColor Green
Write-Host '  1. Close Workbench completely, reopen' -ForegroundColor DarkGray
Write-Host '  2. F7 HCIFactionsB, F7 HCIOpsB' -ForegroundColor DarkGray
Write-Host '  3. Open Worlds/MP/HOB_WorthyIslands.ent -> F5 -> J' -ForegroundColor DarkGray
Write-Host '  Profile F00: WorldSim OFF, amenities OFF, PMC HQ @ ~1871/2850' -ForegroundColor DarkGray
Write-Host ''
Write-Host 'Enable next feature:' -ForegroundColor Yellow
Write-Host '  .\scripts\Set-HCIOpsBFeatureProfile.ps1 -Profile F01' -ForegroundColor DarkGray
Write-Host '  .\scripts\Set-HCIOpsBFeatureProfile.ps1 -Next' -ForegroundColor DarkGray
Write-Host '  .\scripts\Set-HCIOpsBFeatureProfile.ps1 -List' -ForegroundColor DarkGray
